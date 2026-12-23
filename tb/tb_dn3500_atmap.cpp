// tb_dn3500_atmap.cpp - the DN3500's DMA address translation map,
// against the Handbook addendum (019411-A00 section 4.2.1.4, p. 3) and
// the DN3500 boot PROM's use of it (PROM 0xADDR is its PC);
// doc/dn3500.md has each. None of the expectations was obtained by
// running the core.
//
//     make check-dn3500_atmap
//
// SPDX-License-Identifier: GPL-2.0-or-later
#include "Vdn3500_atmap.h"
#include "verilated.h"
#include <cstdint>
#include <cstdio>

static Vdn3500_atmap *top;
static int fails, checks;

static void clk() { top->clk = 0; top->eval(); top->clk = 1; top->eval(); }
static void idle() { top->cs = 0; top->rd = 0; top->wr = 0; top->x_req = 0; }
static void ck(const char *w, uint64_t got, uint64_t want) {
    checks++;
    if (got == want) printf("  ok   %-62s %llx\n", w, (unsigned long long)got);
    else { printf("  FAIL %-62s %llx, want %llx\n", w, (unsigned long long)got, (unsigned long long)want); fails++; }
}
// a CPU write of entry i (be: 0xC word, 0x8 even byte, 0x4 odd byte)
static void wr(unsigned i, unsigned be, uint16_t v) {
    top->cs = 1; top->wr = 1; top->rd = 0; top->idx = i; top->be = be; top->din = (uint32_t)v << 16;
    clk(); idle(); clk();
}
static uint16_t rd(unsigned i) {
    top->cs = 1; top->rd = 1; top->wr = 0; top->idx = i; top->be = 0xC; top->eval();
    uint16_t v = top->dout >> 16;
    int oe = top->dout_oe;
    clk(); idle(); top->eval();
    checks++;
    if (!oe) { printf("  FAIL a read of entry %u did not answer\n", i); fails++; }
    return v;
}
// a translation: source 0 8-bit DMA, 1 16-bit DMA, 2 bus master
static int x_lat;
static uint32_t xl(int src, uint32_t a) {
    top->x_req = 1; top->x_src = src; top->x_addr = a; top->eval();
    clk(); top->x_req = 0; top->eval();
    x_lat = 1;
    if (!top->x_done) { x_lat = -1; return 0xFFFFFFFFu; }
    uint32_t pa = top->x_pa;
    clk(); top->eval();
    if (top->x_done) x_lat = -2;      // done held more than one clock
    return pa;
}

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    top = new Vdn3500_atmap;
    idle(); top->rst = 1; clk(); clk(); top->rst = 0; clk();

    printf("the map as RAM (PROM 0x637e-0x64fc keeps its stack and vectors in it)\n");
    wr(0, 0xC, 0x0000);
    wr(2, 0xC, 0x6504);                  // a vector: the low word of 0x00006504
    wr(3, 0xC, 0xbeef);
    ck("a word reads back", rd(2), 0x6504);
    ck("all 16 bits stored", rd(3), 0xbeef);
    wr(3, 0x8, 0x1200);                  // a byte at the even address
    ck("an even byte writes bits 15:8 only", rd(3), 0x12ef);
    wr(3, 0x4, 0x0034);                  // a byte at the odd address
    ck("an odd byte writes bits 7:0 only", rd(3), 0x1234);
    top->cs = 0; top->wr = 1; top->idx = 3; top->be = 0xC; top->din = 0xdead0000;
    clk(); idle(); clk();
    ck("a write strobe without chip select writes nothing", rd(3), 0x1234);
    wr(1023, 0xC, 0xa5a5);
    ck("the last entry (0x177fe)", rd(1023), 0xa5a5);
    ck("...and the first is apart from it", rd(0), 0x0000);
    for (unsigned i = 0; i < 1024; i++) wr(i, 0xC, (uint16_t)(i * 0x9e37 + 1));
    unsigned bad = 0;
    for (unsigned i = 0; i < 1024; i++) if (rd(i) != (uint16_t)(i * 0x9e37 + 1)) bad++;
    ck("1024 distinct entries, an address pattern", bad, 0);
    top->cs = 1; top->rd = 0; top->wr = 1; top->eval();
    ck("a write does not drive the bus", top->dout_oe, 0);
    idle(); top->rd = 1; top->eval();
    ck("no chip select, no answer", top->dout_oe, 0);
    idle(); clk();

    printf("the 8237s' entries from 512 (PROM 0x33be, 0x37ac)\n");
    wr(512, 0xC, 0x0402);               // the tape's buffer at 0x1008800 >> 10
    uint32_t pa = xl(0, 0x01ff);
    ck("8-bit DMA at 0x1ff: entry 512, then A9..0", pa, (0x0402u << 10) | 0x1ff);
    ck("...answered on the next clock, for one clock", x_lat, 1);
    wr(513, 0xC, 0x0777);
    ck("8-bit DMA at 0x0400: entry 513 (A15..10 = 1)", xl(0, 0x0400), (0x0777u << 10) | 0);
    wr(512 + 63, 0xC, 0x0ab0);
    ck("8-bit DMA at 0xffff: entry 575, the last of 64", xl(0, 0xffff), (0x0ab0u << 10) | 0x3ff);
    ck("8-bit DMA ignores A18..16", xl(0, 0x70000 | 0xffff), (0x0ab0u << 10) | 0x3ff);
    wr(512 + 127, 0xC, 0x3fff);
    ck("16-bit DMA at 0x1fffe: entry 639, the last of 128", xl(1, 0x1fffe), (0x3fffu << 10) | 0x3fe);
    ck("16-bit DMA at 0x0400: entry 513", xl(1, 0x0400), (0x0777u << 10));
    ck("16-bit DMA at 0x10000: entry 576 (A16 counts)", xl(1, 0x10000), ((uint32_t)(uint16_t)(576 * 0x9e37 + 1) << 10));

    printf("the bus-master window, entries 0-511 (PROM 0x3128, 0x7ef6)\n");
    wr(0, 0xC, 0x4004);                 // PROM 0x7ef6: ATM = 0x4004
    wr(1, 0xC, 0x4005);
    ck("bus master at 0x00010: entry 0", xl(2, 0x00010), (0x4004u << 10) | 0x10);
    ck("bus master at 0x00400: entry 1", xl(2, 0x00400), (0x4005u << 10));
    wr(511, 0xC, 0xffff);
    ck("bus master at 0x7ffff: entry 511, 26 bits out", xl(2, 0x7ffff), 0x3ffffffu);

    printf("the CPU and a translation on one clock\n");
    wr(514, 0xC, 0x1111);
    top->cs = 1; top->wr = 1; top->idx = 514; top->be = 0xC; top->din = 0x22220000;
    top->x_req = 1; top->x_src = 0; top->x_addr = 0x0800; top->eval();
    clk(); idle(); top->eval();
    ck("the translation sees the old entry", top->x_pa, (0x1111u << 10));
    clk();
    ck("...and the write lands", rd(514), 0x2222);

    printf("reset\n");
    top->rst = 1; clk(); top->rst = 0; clk();
    ck("the map is RAM: reset leaves it", rd(514), 0x2222);
    ck("no translation pending after reset", top->x_done, 0);

    printf("tb_dn3500_atmap: %d checks, %d failed\n", checks, fails);
    delete top;
    return fails ? 1 : 0;
}
