// tb_dn3500_decode.cpp - the DN3500 address decode, against its sources.
//
//     make check-dn3500_decode
//
// Every address below is one the DN3500 boot PROM touches (cited as PROM
// 0xADDR, its own PC) or a boundary of the DS4000 map in the Technical
// Reference (Table 2-8 p. 2-19, Table 2-9 p. 2-20), the 1991 Handbook
// addendum (Table 2-5) or the Engineering Handbook's DN3000 chapter
// (p. 12-1, 12-2); doc/dn3500.md has each. None was obtained by running
// the core.
//
// SPDX-License-Identifier: GPL-2.0-or-later
#include "Vdn3500_decode.h"
#include "verilated.h"
#include <cstdint>
#include <cstdio>

enum { NONE, PROM, RAM, STATUS, CTRL, CACHE, SIO1, SIO2, TIMER, CAL, DMA1, DMA2,
       PIC1, PIC2, NODEID, PARPPN, MREQ, SELCLR, ATM, ATIO, ATMEM };
enum { P8, P16, P32 };

static Vdn3500_decode *top;
static int fails, checks;

// a device, its port width and the register it selects
static void ck(const char *w, uint32_t a, int dev, int port, int idx = 0) {
    top->addr = a; top->eval();
    checks++;
    if (top->dev == dev && (dev == NONE || top->port == port) && top->idx == idx)
        printf("  ok   %-52s %08x\n", w, a);
    else {
        printf("  FAIL %-52s %08x: dev %d port %d idx %d, want dev %d port %d idx %d\n",
               w, a, top->dev, top->port, top->idx, dev, port, idx);
        fails++;
    }
}
// an AT-bus I/O address and the port it reaches
static void io(const char *w, uint32_t a, unsigned port) {
    top->addr = a; top->eval();
    checks++;
    if (top->dev == ATIO && top->port == P16 && top->atio == port)
        printf("  ok   %-52s %08x -> port %03x\n", w, a, port);
    else {
        printf("  FAIL %-52s %08x: dev %d atio %03x, want port %03x\n", w, a, top->dev, top->atio, port);
        fails++;
    }
}
static void mem(const char *w, uint32_t a) {
    top->addr = a; top->eval();
    checks++;
    if (top->dev == ATMEM && top->port == P16 && top->atmem == (a & 0xFFFFFF))
        printf("  ok   %-52s %08x\n", w, a);
    else {
        printf("  FAIL %-52s %08x: dev %d atmem %06x\n", w, a, top->dev, top->atmem);
        fails++;
    }
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    top = new Vdn3500_decode;

    printf("the boot PROM and main memory (Table 2-8)\n");
    ck("reset vectors", 0x00000000, PROM, P32);
    ck("reset PC 0x633c", 0x0000633c, PROM, P32);
    ck("ROM write at 5 (PROM 0x2c1c)", 0x00000005, PROM, P32);
    ck("last PROM byte", 0x0000ffff, PROM, P32);
    ck("RAM base, reset SSP 0x01000180", 0x01000180, RAM, P32);
    ck("sizing probe 0x1400000 (PROM 0x77e6)", 0x01400000, RAM, P32);
    ck("sizing probe 0x2c00000", 0x02c00000, RAM, P32);
    ck("last byte of 32 MB", 0x02ffffff, RAM, P32);
    ck("0x3000000: not used (Table 2-8)", 0x03000000, NONE, P8);
    ck("0x3ffffff", 0x03ffffff, NONE, P8);

    printf("the I/O block (Table 2-8, the PROM's accesses)\n");
    ck("status 0x10000 (PROM 0x7464)", 0x00010000, STATUS, P16);
    ck("status, mode switch byte 0x10001 (PROM 0x6344)", 0x00010001, STATUS, P16);
    ck("control 0x10100 (PROM 0x633c)", 0x00010100, CTRL, P16);
    ck("control low byte 0x10101 (PROM 0x744e)", 0x00010101, CTRL, P16);
    ck("cache control/status 0x10200", 0x00010200, CACHE, P8);
    ck("0x10300 task alias: not on a DN3500", 0x00010300, NONE, P8);
    ck("SIO1 MR1A 0x10400", 0x00010400, SIO1, P8, 0);
    ck("SIO1 odd lane 0x10401 (PROM 0x2908)", 0x00010401, SIO1, P8, 0);
    ck("SIO1 IPCR/ACR at +8 (PROM 0x6586)", 0x00010408, SIO1, P8, 4);
    ck("SIO1 channel B CSR 0x10413", 0x00010413, SIO1, P8, 9);
    ck("SIO1 IP 0x1041a (PROM 0x6356)", 0x0001041a, SIO1, P8, 13);
    ck("SIO1 start counter 0x1041d (PROM 0x6582)", 0x0001041d, SIO1, P8, 14);
    ck("SIO2 0x10500", 0x00010500, SIO2, P8, 0);
    ck("SIO2 repeat at 0x10521 (PROM 0x23ce)", 0x00010521, SIO2, P8, 0);
    ck("SIO2 repeat CSR 0x10523", 0x00010523, SIO2, P8, 1);
    ck("SIO2 repeat CTUR 0x1052d", 0x0001052d, SIO2, P8, 6);
    ck("6840 CR1 0x10801 (PROM 0x603e)", 0x00010801, TIMER, P8, 0);
    ck("6840 CR2 0x10803 (PROM 0x6408)", 0x00010803, TIMER, P8, 1);
    ck("6840 T1 MSB buffer 0x10805", 0x00010805, TIMER, P8, 2);
    ck("6840 T1 LSB latch 0x10807", 0x00010807, TIMER, P8, 3);
    ck("6840 T3 LSB 0x1080f", 0x0001080f, TIMER, P8, 7);
    ck("146818 seconds 0x10900", 0x00010900, CAL, P8, 0);
    ck("146818 RAM byte 0x10 (PROM 0x6426)", 0x00010910, CAL, P8, 0x10);
    ck("146818 NVRAM 0x1092b (PROM 0x1784)", 0x0001092b, CAL, P8, 0x2b);
    ck("146818 last RAM byte 0x1093f", 0x0001093f, CAL, P8, 0x3f);
    ck("DMA1 command 0x10c08 (PROM 0x2b3c)", 0x00010c08, DMA1, P8, 8);
    ck("DMA1 master clear 0x10c0d", 0x00010c0d, DMA1, P8, 13);
    ck("DMA1 mask all 0x10c0f", 0x00010c0f, DMA1, P8, 15);
    ck("DMA2 command 0x10d10", 0x00010d10, DMA2, P8, 8);
    ck("DMA2 single mask 0x10d14", 0x00010d14, DMA2, P8, 10);
    ck("DMA2 master clear 0x10d1a (PROM 0x2b5c)", 0x00010d1a, DMA2, P8, 13);
    ck("DMA2 mask all 0x10d1e", 0x00010d1e, DMA2, P8, 15);
    ck("PIC1 ICW1 0x11000 (PROM 0x2412)", 0x00011000, PIC1, P8, 0);
    ck("PIC1 ICW2 0x11001", 0x00011001, PIC1, P8, 1);
    ck("PIC2 0x11100", 0x00011100, PIC2, P8, 0);
    ck("PIC2 0x11101", 0x00011101, PIC2, P8, 1);
    ck("node ID byte 0 0x11200 (PROM 0x6466)", 0x00011200, NODEID, P8, 0);
    ck("node ID byte 3 0x11206", 0x00011206, NODEID, P8, 3);
    ck("node ID checksum 0x1121e (PROM 0x6480)", 0x0001121e, NODEID, P8, 15);
    ck("latch page on parity 0x11300", 0x00011300, PARPPN, P16);
    ck("0x11400 memory present: DS5500 only", 0x00011400, NONE, P8);
    ck("master request 0x11600 (PROM 0x3138)", 0x00011600, MREQ, P8);
    ck("0x12000 cache RAM: DS4000 only", 0x00012000, NONE, P8);
    ck("clear all 0x16400 (PROM 0x168c)", 0x00016400, SELCLR, P16, 0);
    ck("clear FPU trap 0x16404", 0x00016404, SELCLR, P16, 2);
    ck("clear parity 0x16406", 0x00016406, SELCLR, P16, 3);
    ck("clear bus error 0x16408", 0x00016408, SELCLR, P16, 4);
    ck("clear graphics trap 0x1640a", 0x0001640a, SELCLR, P16, 5);
    ck("ATM entry 0 0x17000 (PROM 0x3128)", 0x00017000, ATM, P16, 0);
    ck("ATM entry 2 0x17004 (PROM 0x7efe)", 0x00017004, ATM, P16, 2);
    ck("ATM entry 512 0x17400 (PROM 0x37ac)", 0x00017400, ATM, P16, 512);
    ck("ATM last entry 0x177fe", 0x000177fe, ATM, P16, 1023);
    ck("0x17800: past the map", 0x00017800, NONE, P8);
    ck("0x10600: a hole in the block", 0x00010600, NONE, P8);
    ck("0x18000: past the block", 0x00018000, NONE, P8);
    ck("0x30000 must miss (PROM 0x66fe)", 0x00030000, NONE, P8);
    ck("0x3ffff", 0x0003ffff, NONE, P8);

    printf("the AT-bus I/O translation (EH p. 12-2, Table 2-9)\n");
    io("Winchester 0x1a0 at 0x4d000 (PROM 0x2a2c)", 0x0004d000, 0x1a0);
    io("Winchester status 0x1a1", 0x0004d001, 0x1a1);
    io("Winchester config 0x1a2", 0x0004d002, 0x1a2);
    io("Winchester 2 0x1a8 at 0x4d400", 0x0004d400, 0x1a8);
    io("tape 0x200 at 0x50000 (EH p. 12-4)", 0x00050000, 0x200);
    io("tape DMA go 0x202", 0x00050002, 0x202);
    io("ring 0x220 at 0x51000 (EH p. 12-29)", 0x00051000, 0x220);
    io("ring 0x320 at 0x59000", 0x00059000, 0x320);
    io("802.3 0x300 at 0x58000", 0x00058000, 0x300);
    io("mono graphics 0x3b1 at 0x5d801 (PROM 0x28ca)", 0x0005d801, 0x3b1);
    io("colour graphics 0x3d1 at 0x5e801", 0x0005e801, 0x3d1);
    io("graphics +0x400 = port +8: 0x3d8 at 0x5ec00", 0x0005ec00, 0x3d8);
    io("floppy 0x3f0 at 0x5f800", 0x0005f800, 0x3f0);
    io("floppy 0x3f7 at 0x5f807", 0x0005f807, 0x3f7);
    io("SPE serial 2 0x2f8 at 0x57c00", 0x00057c00, 0x2f8);
    io("port 0x7f8 (A15..10 in A9..4) at 0x5fc10", 0x0005fc10, 0x7f8);
    io("A3 not decoded: 0x4d008 is 0x1a0", 0x0004d008, 0x1a0);
    io("last of the space 0x5ffff", 0x0005ffff, 0xffff);
    ck("0x60000: not used", 0x00060000, NONE, P8);
    ck("0x7ffff", 0x0007ffff, NONE, P8);

    printf("AT-bus memory (Table 2-8)\n");
    mem("0x80000 (driver ROM scan start, PROM 0xf7e)", 0x00080000);
    mem("colour frame buffer 0xa0000 (PROM 0x28ca)", 0x000a0000);
    mem("0x100000 (PROM 0xf7e)", 0x00100000);
    mem("mono frame buffer 0xfa0000", 0x00fa0000);
    mem("last AT byte 0xffffff", 0x00ffffff);

    printf("above the 64 MB map\n");
    ck("0x4000000", 0x04000000, NONE, P8);
    ck("0xfff90000 (PROM 0xfba)", 0xfff90000, NONE, P8);
    ck("0x81000000 (no alias of RAM)", 0x81000000, NONE, P8);

    printf("tb_dn3500_decode: %d checks, %d failed\n", checks, fails);
    delete top;
    return fails ? 1 : 0;
}
