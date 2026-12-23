// tb_dn3500_sysregs.cpp - the DN3500's status and control registers,
// parity page, master request and selective clears, and the interrupt
// level they make, against their sources.
//
//     make check-dn3500_sysregs
//
// The bit layouts are the Engineering Handbook's (002398-04 p. 12-8, the
// DN3000's CSR, at 0x10000/0x10100 on a DN3500); the DN3500's own uses
// are the boot PROM's (PROM 0xADDR is its PC); the selective clears are
// the 1991 addendum's (p. 1). doc/dn3500.md has each; none was obtained
// by running the core.
//
// SPDX-License-Identifier: GPL-2.0-or-later
#include "Vdn3500_sysregs.h"
#include "verilated.h"
#include <cstdint>
#include <cstdio>

enum { STATUS = 3, CTRL = 4, CACHE = 5, SIO1 = 6, PARPPN = 15, MREQ = 16, SELCLR = 17 };

static Vdn3500_sysregs *top;
static int fails, checks;

static void clk() { top->clk = 0; top->eval(); top->clk = 1; top->eval(); }
static void idle() {
    top->cs = 0; top->rd = 0; top->wr = 0;
    top->ev_cto = top->ev_iot = top->ev_mto = top->ev_dto = top->ev_uto = top->ev_fpt = 0;
    top->perr = 0; top->perr_dma = 0; top->perr_io = 0;
}
static void ck(const char *w, uint64_t got, uint64_t want) {
    checks++;
    if (got == want) printf("  ok   %-60s %llx\n", w, (unsigned long long)got);
    else { printf("  FAIL %-60s %llx, want %llx\n", w, (unsigned long long)got, (unsigned long long)want); fails++; }
}
// a write of the lanes in be, data on the 68030's lanes
static void wr(int dev, int idx, unsigned be, uint32_t d) {
    top->cs = 1; top->wr = 1; top->rd = 0; top->dev = dev; top->idx = idx; top->be = be; top->din = d;
    clk(); idle(); clk();
}
static uint32_t rd(int dev, int idx = 0, int *oe = nullptr) {
    top->cs = 1; top->rd = 1; top->wr = 0; top->dev = dev; top->idx = idx; top->be = 0xF;
    top->eval();
    uint32_t v = top->dout;
    if (oe) *oe = top->dout_oe;
    clk(); idle(); top->eval();
    return v;
}
static unsigned status() { return rd(STATUS) >> 16; }
static void pulse(unsigned char &sig) { sig = 1; clk(); sig = 0; clk(); }
static void parity(unsigned lanes, unsigned ppn, int dma = 0) {
    top->perr = 1; top->perr_lanes = lanes; top->perr_ppn = ppn; top->perr_dma = dma;
    clk(); idle(); clk();
}
// a write strobe left up for one clock with nothing else
static void wr1(int dev, int idx, unsigned be) {
    top->cs = 1; top->wr = 1; top->rd = 0; top->dev = dev; top->idx = idx; top->be = be; top->din = 0;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    top = new Vdn3500_sysregs;
    idle(); top->normal_mode = 0; top->pic_int = 0;
    top->rst = 1; clk(); clk(); top->rst = 0; clk();

    printf("after reset (EH p. 12-8; bit 15 per MAME, unverified)\n");
    ck("status: bit 15 only, service mode", status(), 0x8000);
    ck("no interrupt", top->ipl, 0);
    top->normal_mode = 1; top->eval();
    ck("status bit 0 = 1 in normal mode (PROM 0x6344)", status() & 1, 1);
    top->normal_mode = 0; top->eval();
    ck("status bit 0 = 0 in service mode", status() & 1, 0);

    printf("the control register (EH p. 12-8)\n");
    wr(CTRL, 0, 0xC, 0xff000000);       // PROM 0x633c: move.w #$ff00,$10100
    ck("LEDs 0xff after the PROM's first write", top->leds, 0xff);
    ck("control low byte 0", rd(CTRL) >> 16, 0xff00);
    wr(CTRL, 0, 0x4, 0x00080000);       // PROM 0x744e: move.b #8,$10101
    ck("force parity (bit 3) from a byte at 0x10101", top->force_parity, 1);
    ck("...the LEDs untouched", top->leds, 0xff);
    wr(CTRL, 0, 0x4, 0x00010000);       // PROM 0x746c: move.b #1,$10101
    ck("NME (bit 0)", top->nme, 1);
    ck("...force parity off again", top->force_parity, 0);
    wr(CTRL, 0, 0x8, 0x5a000000);       // a byte write of the LEDs at 0x10100
    ck("LEDs from a byte at 0x10100", top->leds, 0x5a);
    ck("...NME kept", top->nme, 1);
    wr(CTRL, 0, 0x4, 0x00f60000);
    ck("bit 1: reset on-board devices", top->reset_devs, 1);
    ck("bit 2: FP owner trap enable", top->fp_trap_en, 1);
    ck("bits 7:4 stored, read back", (rd(CTRL) >> 16) & 0xff, 0xf6);
    wr(CTRL, 0, 0x4, 0x00010000);

    printf("the status register's events (EH p. 12-8)\n");
    pulse(top->ev_cto); ck("cto: bit 8", status(), 0x8100);
    pulse(top->ev_iot); ck("iot: bit 1", status(), 0x8102);
    pulse(top->ev_mto); ck("mto: bit 13", status(), 0xa102);
    pulse(top->ev_dto); ck("dto: bit 11", status(), 0xa902);
    pulse(top->ev_uto); ck("uto: bit 12", status(), 0xb902);
    pulse(top->ev_fpt); ck("fp owner trap: bit 2", status(), 0xb906);
    ck("timeouts raise no interrupt", top->ipl, 0);
    wr(STATUS, 0, 0xC, 0);              // PROM 0x7464: clr.w $10000
    ck("a word write clears every latched bit", status(), 0x8000);
    top->pic_int = 1; top->eval();
    ck("the PICs' INT is status bit 3", status(), 0x8008);
    ck("...and level 6 (unverified level)", top->ipl, 6);
    wr(STATUS, 0, 0xC, 0);
    ck("bit 3 is the INT itself, not latched: a write leaves it", status(), 0x8008);
    top->pic_int = 0; top->eval();
    ck("INT gone, bit 3 gone", status(), 0x8000);

    printf("parity (PROM 0x7440-0x74b8)\n");
    wr(CTRL, 0, 0x4, 0x00000000);
    parity(0xF, 0x0402);                // a bad-parity long read at 0x100a000
    ck("pe3:pe0 = 0xF after a bad long read (PROM 0x74a0)", (status() >> 4) & 0xF, 0xF);
    ck("no level 7 with NME clear", top->ipl, 0);
    ck("nmi low", top->nmi, 0);
    wr(CTRL, 0, 0x4, 0x00010000);
    ck("NME set with the flag latched: level 7 (PROM 0x7474)", top->ipl, 7);
    ck("nmi high", top->nmi, 1);
    top->pic_int = 1; top->eval();
    ck("level 7 above the PICs' level 6", top->ipl, 7);
    top->pic_int = 0; top->eval();
    ck("the page latched (0x11300)", rd(PARPPN) >> 16, 0x0402);
    parity(0x2, 0x0777);
    ck("a second error ORs its byte", (status() >> 4) & 0xF, 0xF);
    ck("...and leaves the first page", rd(PARPPN) >> 16, 0x0402);
    wr1(STATUS, 0, 0x4); clk(); idle(); clk();   // PROM 0x7440: clr.w $10001 -> a byte at 0x10001...
    ck("a byte write at 0x10001 clears it", (status() >> 4) & 0xF, 0);
    ck("...and level 7 goes", top->ipl, 0);
    parity(0x8, 0x0123);
    wr1(STATUS, 0, 0x8); clk(); idle(); clk();   // ...and the byte at 0x10002
    ck("a byte write at 0x10002 clears it too", (status() >> 4) & 0xF, 0);
    parity(0x1, 0x0abc);
    ck("one byte: pe0 (D7..0)", (status() >> 4) & 0xF, 0x1);
    ck("a new page after the clear", rd(PARPPN) >> 16, 0x0abc);
    top->perr = 1; top->perr_lanes = 0x2; top->perr_ppn = 0x0bcd; wr1(STATUS, 0, 0xC);
    clk(); idle(); clk();
    ck("an error on the clock that clears a latched one: its own byte", (status() >> 4) & 0xF, 0x2);
    ck("...and its own page", rd(PARPPN) >> 16, 0x0bcd);
    wr(STATUS, 0, 0xC, 0);
    parity(0xF, 0x0111, 1);
    ck("a DMA parity error: pdm (bit 10), not pe", status() & 0x04F0, 0x0400);
    ck("...is level 7 with NME", top->ipl, 7);
    wr(STATUS, 0, 0xC, 0);
    pulse(top->perr_io);
    ck("IO_CH_CK: pio (bit 9)", status() & 0x0200, 0x0200);
    ck("...is level 7 with NME (TR p. 3-4)", top->ipl, 7);
    wr(STATUS, 0, 0xC, 0);
    ck("cleared", status(), 0x8000);

    printf("an event and a clear on the same clock: the event stands\n");
    top->ev_cto = 1; wr1(STATUS, 0, 0xC); clk(); idle(); clk();
    ck("cto set on the clearing clock survives", status() & 0x100, 0x100);
    wr(STATUS, 0, 0xC, 0);
    top->perr = 1; top->perr_lanes = 0x4; top->perr_ppn = 0x0555; wr1(STATUS, 0, 0xC);
    clk(); idle(); clk();
    ck("a parity error on the clearing clock survives", (status() >> 4) & 0xF, 0x4);
    ck("...with its page", rd(PARPPN) >> 16, 0x0555);
    wr(STATUS, 0, 0xC, 0);

    printf("the selective clears (addendum p. 1)\n");
    pulse(top->ev_fpt); pulse(top->ev_cto); pulse(top->ev_iot); parity(0x4, 0x0200);
    ck("set up: fp, cto, iot, pe2", status(), 0x8146);
    wr(SELCLR, 2, 0xC, 0);              // 0x16404
    ck("0x16404 clears the FPU trap only", status(), 0x8142);
    wr(SELCLR, 3, 0xC, 0);              // 0x16406
    ck("0x16406 clears the parity flag only", status(), 0x8102);
    parity(0x4, 0x0300);
    wr(SELCLR, 4, 0xC, 0);              // 0x16408
    ck("0x16408 clears the bus error status only", status(), 0x8040);
    ck("...the page kept", rd(PARPPN) >> 16, 0x0300);
    pulse(top->ev_fpt); pulse(top->ev_mto);
    wr1(SELCLR, 5, 0xC); top->eval();
    ck("0x1640a: the graphics trap clear strobe", top->clr_gtrap, 1);
    clk(); idle(); top->eval();
    ck("...one clock", top->clr_gtrap, 0);
    ck("0x1640a leaves the status alone", status(), 0xa044);
    wr1(SELCLR, 1, 0xC); top->eval();
    ck("0x16402 is no clear", top->clr_gtrap, 0);
    clk(); idle(); clk();
    ck("...and clears nothing", status(), 0xa044);
    wr1(SELCLR, 0, 0xC); top->eval();
    ck("0x16400 strobes the graphics clear too", top->clr_gtrap, 1);
    clk(); idle(); clk();
    ck("0x16400 clears everything (PROM 0x168c)", status(), 0x8000);
    ck("selective clears are write-only: a read is 0", rd(SELCLR, 0), 0);

    printf("the master request register (TR p. 2-14; PROM 0x3138)\n");
    wr(MREQ, 0, 0x8, 0x40000000);
    ck("0x40 for the controller at 0x1a0", top->mreq, 0x40);
    ck("read back (unverified)", rd(MREQ) >> 24, 0x40);
    wr(MREQ, 0, 0x8, 0x00000000);
    ck("cleared (PROM 0x31a8)", top->mreq, 0);

    printf("the cache control/status register (never used by the PROM)\n");
    ck("reads 0xff (unverified)", rd(CACHE) >> 24, 0xff);

    printf("who answers\n");
    int oe = 0;
    rd(STATUS, 0, &oe); ck("a status read answers", oe, 1);
    rd(CTRL, 0, &oe);   ck("a control read answers", oe, 1);
    rd(PARPPN, 0, &oe); ck("a parity page read answers", oe, 1);
    rd(MREQ, 0, &oe);   ck("a master request read answers", oe, 1);
    rd(CACHE, 0, &oe);  ck("a cache register read answers", oe, 1);
    rd(SIO1, 0, &oe);   ck("another device's read does not", oe, 0);
    top->cs = 1; top->wr = 1; top->rd = 0; top->dev = STATUS; top->eval();
    ck("a write does not drive the bus", top->dout_oe, 0);
    idle(); clk();
    top->cs = 0; top->rd = 1; top->dev = STATUS; top->eval();
    ck("no chip select, no answer", top->dout_oe, 0);
    idle(); clk();
    pulse(top->ev_cto);
    top->cs = 0; top->wr = 1; top->dev = STATUS; clk(); idle(); clk();
    ck("a write strobe without chip select clears nothing", status() & 0x100, 0x100);
    wr(STATUS, 0, 0xC, 0);

    printf("reset\n");
    pulse(top->ev_cto); wr(CTRL, 0, 0xC, 0x12ff0000); wr(MREQ, 0, 0x8, 0x02000000);
    parity(0xF, 0x0999);
    top->rst = 1; clk(); top->rst = 0; clk();
    ck("status cleared by reset", status(), 0x8000);
    ck("control cleared by reset", rd(CTRL) >> 16, 0);
    ck("master request cleared by reset", top->mreq, 0);
    ck("parity page cleared by reset", rd(PARPPN) >> 16, 0);

    printf("tb_dn3500_sysregs: %d checks, %d failed\n", checks, fails);
    delete top;
    return fails ? 1 : 0;
}
