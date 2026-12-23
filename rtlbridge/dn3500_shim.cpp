/*
 * dn3500_shim.cpp - apollochips_dn3500.h over the verilated dn3500_decode,
 * dn3500_sysregs, dn3500_atmap and dn3500_nodeid.
 *
 * Plumbing only. Each port cycle is one clock of the registered blocks;
 * the dynamic bus sizing below is the 68030's (MC68030 UM 7.2.1): an
 * operand is split into cycles of the port's width, the first at the
 * operand's address, each cycle's bytes on the port's high lanes.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "apollochips_dn3500.h"
#include "Vdn3500_decode.h"
#include "Vdn3500_sysregs.h"
#include "Vdn3500_atmap.h"
#include "Vdn3500_nodeid.h"
#include "verilated.h"

struct ApollochipsDn3500 {
    Vdn3500_decode *d;
    Vdn3500_sysregs *r;
    Vdn3500_atmap *m;
    Vdn3500_nodeid *n;
    uint32_t node_id;
};

static void idle(ApollochipsDn3500 *s) {
    Vdn3500_sysregs *r = s->r;
    r->cs = 0; r->rd = 0; r->wr = 0; r->be = 0;
    r->ev_cto = r->ev_iot = r->ev_mto = r->ev_dto = r->ev_uto = r->ev_fpt = 0;
    r->perr = 0; r->perr_dma = 0; r->perr_io = 0;
    s->m->cs = 0; s->m->rd = 0; s->m->wr = 0; s->m->x_req = 0;
    s->n->cs = 0; s->n->rd = 0; s->n->h_we = 0;
}
static void edge(ApollochipsDn3500 *s) {
    s->r->clk = 0; s->m->clk = 0; s->n->clk = 0;
    s->r->eval(); s->m->eval(); s->n->eval();
    s->r->clk = 1; s->m->clk = 1; s->n->clk = 1;
    s->r->eval(); s->m->eval(); s->n->eval();
    idle(s);
    s->r->eval(); s->m->eval(); s->n->eval();
}

ApollochipsDn3500 *apollochips_dn3500_new(uint32_t node_id) {
    ApollochipsDn3500 *s = new ApollochipsDn3500();
    s->d = new Vdn3500_decode;
    s->r = new Vdn3500_sysregs;
    s->m = new Vdn3500_atmap;
    s->n = new Vdn3500_nodeid;
    s->node_id = node_id & 0xFFFFFF;
    s->r->normal_mode = 0; s->r->pic_int = 0;
    idle(s);
    apollochips_dn3500_reset(s);
    return s;
}

void apollochips_dn3500_free(ApollochipsDn3500 *s) {
    s->d->final(); s->r->final(); s->m->final(); s->n->final();
    delete s->d; delete s->r; delete s->m; delete s->n; delete s;
}

void apollochips_dn3500_reset(ApollochipsDn3500 *s) {
    s->r->rst = 1; s->m->rst = 1; s->n->rst = 1;
    edge(s); edge(s);
    s->r->rst = 0; s->m->rst = 0; s->n->rst = 0;
    edge(s);
    /* the node ID PROM: the ID in bytes 1-3, byte 15 the sum */
    uint8_t b[16] = { 0 };
    b[1] = s->node_id >> 16; b[2] = s->node_id >> 8; b[3] = s->node_id;
    unsigned sum = 0;
    for (int i = 0; i < 15; i++) sum += b[i];
    b[15] = (uint8_t)sum;
    for (int i = 0; i < 16; i++) apollochips_dn3500_nodeid_load(s, i, b[i]);
}

void apollochips_dn3500_decode(ApollochipsDn3500 *s, uint32_t addr, ApollochipsDn3500Decode *o) {
    s->d->addr = addr; s->d->eval();
    o->dev = s->d->dev; o->port = s->d->port; o->idx = s->d->idx;
    o->atio = s->d->atio; o->atmem = s->d->atmem;
}

static int is_mine(int dev) {
    switch (dev) {
    case APOLLO_DEV_STATUS: case APOLLO_DEV_CTRL: case APOLLO_DEV_CACHE:
    case APOLLO_DEV_PARPPN: case APOLLO_DEV_MREQ: case APOLLO_DEV_SELCLR:
    case APOLLO_DEV_ATM: case APOLLO_DEV_NODEID:
        return 1;
    }
    return 0;
}

/* one port cycle: n bytes (1, 2 or 4) at addr, on the port's high lanes */
static uint32_t cycle(ApollochipsDn3500 *s, uint32_t addr, int n, int we, uint32_t lanes, unsigned be) {
    ApollochipsDn3500Decode dc;
    apollochips_dn3500_decode(s, addr, &dc);
    uint32_t v = 0;
    if (dc.dev == APOLLO_DEV_ATM) {
        s->m->cs = 1; s->m->rd = !we; s->m->wr = we; s->m->idx = dc.idx; s->m->be = be; s->m->din = lanes;
        s->m->eval(); v = s->m->dout;
    } else if (dc.dev == APOLLO_DEV_NODEID) {
        s->n->cs = 1; s->n->rd = !we; s->n->idx = dc.idx & 15; s->n->eval(); v = s->n->dout;
    } else {
        s->r->cs = 1; s->r->rd = !we; s->r->wr = we; s->r->dev = dc.dev; s->r->idx = dc.idx;
        s->r->be = be; s->r->din = lanes; s->r->eval(); v = s->r->dout;
    }
    edge(s);
    (void)n;
    return v;
}

static int access(ApollochipsDn3500 *s, uint32_t addr, int size, int we, uint32_t *val) {
    ApollochipsDn3500Decode dc;
    apollochips_dn3500_decode(s, addr, &dc);
    if (dc.dev == APOLLO_DEV_NONE) {
        s->r->ev_cto = 1; edge(s);
        return APOLLOCHIPS_DN3500_BERR;
    }
    if (!is_mine(dc.dev)) return APOLLOCHIPS_DN3500_OTHER;
    uint8_t b[4] = { 0, 0, 0, 0 };
    if (we) for (int i = 0; i < size; i++) b[i] = (uint8_t)(*val >> (8 * (size - 1 - i)));
    uint8_t out[4] = { 0, 0, 0, 0 };
    int i = 0;
    while (i < size) {
        uint32_t a = addr + i;
        apollochips_dn3500_decode(s, a, &dc);
        if (dc.port == 1 && !(a & 1) && size - i >= 2) {
            uint32_t lanes = ((uint32_t)b[i] << 24) | ((uint32_t)b[i + 1] << 16);
            uint32_t r = cycle(s, a, 2, we, lanes, 0xC);
            out[i] = r >> 24; out[i + 1] = r >> 16;
            i += 2;
        } else if (dc.port == 1) {
            uint32_t lanes = ((uint32_t)b[i] << 24) | ((uint32_t)b[i] << 16);
            uint32_t r = cycle(s, a, 1, we, lanes, (a & 1) ? 0x4 : 0x8);
            out[i] = (a & 1) ? (uint8_t)(r >> 16) : (uint8_t)(r >> 24);
            i += 1;
        } else {
            uint32_t r = cycle(s, a, 1, we, (uint32_t)b[i] << 24, 0x8);
            out[i] = r >> 24;
            i += 1;
        }
    }
    if (!we) {
        uint32_t v = 0;
        for (int k = 0; k < size; k++) v = (v << 8) | out[k];
        *val = v;
    }
    return APOLLOCHIPS_DN3500_OK;
}

int apollochips_dn3500_read(ApollochipsDn3500 *s, uint32_t addr, int size, uint32_t *val) {
    return access(s, addr, size, 0, val);
}
int apollochips_dn3500_write(ApollochipsDn3500 *s, uint32_t addr, int size, uint32_t val) {
    return access(s, addr, size, 1, &val);
}

void apollochips_dn3500_set_normal(ApollochipsDn3500 *s, int normal) { s->r->normal_mode = !!normal; s->r->eval(); }
void apollochips_dn3500_set_pic_int(ApollochipsDn3500 *s, int level) { s->r->pic_int = !!level; s->r->eval(); }
void apollochips_dn3500_event(ApollochipsDn3500 *s, int ev) {
    switch (ev) {
    case APOLLO_EV_CTO: s->r->ev_cto = 1; break;
    case APOLLO_EV_IOT: s->r->ev_iot = 1; break;
    case APOLLO_EV_MTO: s->r->ev_mto = 1; break;
    case APOLLO_EV_DTO: s->r->ev_dto = 1; break;
    case APOLLO_EV_UTO: s->r->ev_uto = 1; break;
    case APOLLO_EV_FPT: s->r->ev_fpt = 1; break;
    case APOLLO_EV_IOCHK: s->r->perr_io = 1; break;
    default: return;
    }
    edge(s);
}
void apollochips_dn3500_parity(ApollochipsDn3500 *s, unsigned lanes, uint32_t pa, int dma) {
    s->r->perr = 1; s->r->perr_lanes = lanes & 15; s->r->perr_ppn = (pa >> 10) & 0xFFFF;
    s->r->perr_dma = !!dma;
    edge(s);
}
int apollochips_dn3500_ipl(ApollochipsDn3500 *s) { s->r->eval(); return s->r->ipl; }
unsigned apollochips_dn3500_leds(ApollochipsDn3500 *s) { return s->r->leds; }
int apollochips_dn3500_force_parity(ApollochipsDn3500 *s) { return s->r->force_parity; }
int apollochips_dn3500_nme(ApollochipsDn3500 *s) { return s->r->nme; }
unsigned apollochips_dn3500_mreq(ApollochipsDn3500 *s) { return s->r->mreq; }

uint32_t apollochips_dn3500_translate(ApollochipsDn3500 *s, int src, uint32_t bus_addr) {
    s->m->x_req = 1; s->m->x_src = src & 3; s->m->x_addr = bus_addr & 0x7FFFF;
    edge(s);
    return s->m->x_pa;
}

void apollochips_dn3500_nodeid_load(ApollochipsDn3500 *s, unsigned idx, uint8_t v) {
    s->n->h_we = 1; s->n->h_idx = idx & 15; s->n->h_data = v;
    edge(s);
}
