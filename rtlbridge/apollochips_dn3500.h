/*
 * apollochips_dn3500.h - the Apollo DN3500's address decode, CPU status
 * and control registers, parity page, master request register,
 * selective clears, DMA address translation map and network ID PROM
 * (rtl/dn3500_*), verilated, as one C object an emulator can drive.
 *
 * ACCESSES BY PHYSICAL ADDRESS. read() and write() take a physical
 * address and a size of 1, 2 or 4. The decode says which device answers
 * and how wide its port is; for a register in this object the shim
 * splits the access into port cycles as the 68030's dynamic bus sizing
 * does (an 8-bit port sees one byte per cycle on D31..24, a 16-bit port a
 * word or a byte on D31..16, at successive addresses), and returns
 *   APOLLOCHIPS_DN3500_OK     done here (*val set for a read)
 *   APOLLOCHIPS_DN3500_OTHER  another device answers (the DUARTs, the
 *                             timer, the calendar, the DMA and interrupt
 *                             controllers, the AT bus, memory): decode()
 *                             says which; the host handles it
 *   APOLLOCHIPS_DN3500_BERR   nothing answers: the status register's CPU
 *                             timeout bit is set; the host raises a bus
 *                             error
 * decode() alone is cheap enough to use for the whole map.
 *
 * INTERRUPTS. The host reports the master 8259A's INT with set_pic_int()
 * and parity errors with parity(); ipl() is the level the 68030 sees (7
 * the parity interrupt, autovectored; 6 the 8259A pair, vectored by
 * them). Timeouts the host detects itself (AT bus) go in with event().
 *
 * DMA. translate() is the map: a bus address from an 8-bit or 16-bit
 * 8237 channel or an external bus master, to a 26-bit physical address.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#ifndef APOLLOCHIPS_DN3500_H
#define APOLLOCHIPS_DN3500_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ApollochipsDn3500 ApollochipsDn3500;

/* devices, as rtl/dn3500_decode/dn3500_decode_pkg.sv numbers them */
enum {
    APOLLO_DEV_NONE = 0, APOLLO_DEV_PROM, APOLLO_DEV_RAM, APOLLO_DEV_STATUS,
    APOLLO_DEV_CTRL, APOLLO_DEV_CACHE, APOLLO_DEV_SIO1, APOLLO_DEV_SIO2,
    APOLLO_DEV_TIMER, APOLLO_DEV_CAL, APOLLO_DEV_DMA1, APOLLO_DEV_DMA2,
    APOLLO_DEV_PIC1, APOLLO_DEV_PIC2, APOLLO_DEV_NODEID, APOLLO_DEV_PARPPN,
    APOLLO_DEV_MREQ, APOLLO_DEV_SELCLR, APOLLO_DEV_ATM, APOLLO_DEV_ATIO,
    APOLLO_DEV_ATMEM,
};

enum { APOLLOCHIPS_DN3500_OK = 0, APOLLOCHIPS_DN3500_OTHER = 1, APOLLOCHIPS_DN3500_BERR = 2 };

/* status events for event() */
enum {
    APOLLO_EV_CTO = 0,   /* CPU timeout (status bit 8) */
    APOLLO_EV_IOT,       /* AT I/O-cycle timeout (bit 1) */
    APOLLO_EV_MTO,       /* AT memory-space timeout (bit 13) */
    APOLLO_EV_DTO,       /* AT DMA timeout (bit 11) */
    APOLLO_EV_UTO,       /* coprocessor bus timeout (bit 12) */
    APOLLO_EV_FPT,       /* FP owner trap (bit 2) */
    APOLLO_EV_IOCHK,     /* IO_CH_CK from the AT bus (bit 9) */
};

/* translation sources */
enum { APOLLO_X_DMA8 = 0, APOLLO_X_DMA16 = 1, APOLLO_X_MASTER = 2 };

/* what a physical address reaches */
typedef struct {
    int      dev;       /* APOLLO_DEV_* */
    int      port;      /* 0: 8-bit, 1: 16-bit, 2: 32-bit */
    unsigned idx;       /* the register or map entry it selects */
    unsigned atio;      /* the AT-bus I/O port (APOLLO_DEV_ATIO) */
    unsigned atmem;     /* the AT-bus memory address (APOLLO_DEV_ATMEM) */
} ApollochipsDn3500Decode;

ApollochipsDn3500 *apollochips_dn3500_new(uint32_t node_id);
void apollochips_dn3500_free(ApollochipsDn3500 *s);
void apollochips_dn3500_reset(ApollochipsDn3500 *s);

void apollochips_dn3500_decode(ApollochipsDn3500 *s, uint32_t addr, ApollochipsDn3500Decode *d);
int  apollochips_dn3500_read(ApollochipsDn3500 *s, uint32_t addr, int size, uint32_t *val);
int  apollochips_dn3500_write(ApollochipsDn3500 *s, uint32_t addr, int size, uint32_t val);

/* the mode switch: 1 = normal (boot), 0 = service (the MD prompt) */
void apollochips_dn3500_set_normal(ApollochipsDn3500 *s, int normal);
void apollochips_dn3500_set_pic_int(ApollochipsDn3500 *s, int level);
void apollochips_dn3500_event(ApollochipsDn3500 *s, int ev);
/* a read found bad parity in these byte lanes (bit 3 = D31..24) at this
 * physical address; dma = 1 for a DMA cycle */
void apollochips_dn3500_parity(ApollochipsDn3500 *s, unsigned lanes, uint32_t pa, int dma);
int  apollochips_dn3500_ipl(ApollochipsDn3500 *s);

/* the control register's outputs */
unsigned apollochips_dn3500_leds(ApollochipsDn3500 *s);         /* as written, 1 = off */
int apollochips_dn3500_force_parity(ApollochipsDn3500 *s);
int apollochips_dn3500_nme(ApollochipsDn3500 *s);
unsigned apollochips_dn3500_mreq(ApollochipsDn3500 *s);

/* the DMA address translation map */
uint32_t apollochips_dn3500_translate(ApollochipsDn3500 *s, int src, uint32_t bus_addr);

/* program a byte of the node ID PROM (0-15; byte 15 is the checksum) */
void apollochips_dn3500_nodeid_load(ApollochipsDn3500 *s, unsigned idx, uint8_t v);

#ifdef __cplusplus
}
#endif
#endif
