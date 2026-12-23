// tb_dn3500_nodeid.cpp - the DN3500's network ID PROM, against the boot
// PROM's checks of it (PROM 0x6460-0x648a, 0x3f48-0x3f80; doc/dn3500.md).
//
//     make check-dn3500_nodeid
//
// SPDX-License-Identifier: GPL-2.0-or-later
#include "Vdn3500_nodeid.h"
#include "verilated.h"
#include <cstdint>
#include <cstdio>

static Vdn3500_nodeid *top;
static int fails, checks;

static void clk() { top->clk = 0; top->eval(); top->clk = 1; top->eval(); }
static void ck(const char *w, uint64_t got, uint64_t want) {
    checks++;
    if (got == want) printf("  ok   %-56s %llx\n", w, (unsigned long long)got);
    else { printf("  FAIL %-56s %llx, want %llx\n", w, (unsigned long long)got, (unsigned long long)want); fails++; }
}
static unsigned rd(unsigned i) {
    top->cs = 1; top->rd = 1; top->idx = i; top->eval();
    unsigned v = top->dout >> 24;
    checks++;
    if (!top->dout_oe || (top->dout & 0xFFFFFF)) { printf("  FAIL byte %u: not on D31..24 alone\n", i); fails++; }
    top->cs = 0; top->rd = 0; top->eval();
    return v;
}
// the PROM's test: the sum of bytes 0-14 is byte 15 (PROM 0x6474: add.b)
static unsigned sum14() { unsigned s = 0; for (unsigned i = 0; i < 15; i++) s += rd(i); return s & 0xff; }

int main(int argc, char **argv) {
    Verilated::commandArgs(argc, argv);
    top = new Vdn3500_nodeid;
    top->cs = 0; top->rd = 0; top->h_we = 0;
    top->rst = 1; clk(); top->rst = 0; clk();

    printf("the reset image (NODE_ID 0x012345)\n");
    ck("byte 0 is 0 (PROM 0x3f60)", rd(0), 0x00);
    ck("byte 1 the ID's high byte", rd(1), 0x01);
    ck("byte 2", rd(2), 0x23);
    ck("byte 3 the ID's low byte", rd(3), 0x45);
    ck("MOVEP.L of bytes 0-3 is the ID (PROM 0x6466)", (rd(0) << 24) | (rd(1) << 16) | (rd(2) << 8) | rd(3), 0x00012345);
    ck("bytes 4-14 read 0 (unverified)", rd(4) | rd(9) | rd(14), 0);
    ck("byte 15 = the 8-bit sum of 0-14 (PROM 0x6488)", rd(15), sum14());
    ck("...which is 0x69", rd(15), 0x69);

    printf("a host's programming\n");
    const uint8_t id[16] = { 0, 0x5f, 0xe2, 0x81, 0,0,0,0,0,0,0,0,0,0,0, 0 };
    unsigned s = 0;
    for (int i = 0; i < 15; i++) s += id[i];
    for (int i = 0; i < 16; i++) {
        top->h_we = 1; top->h_idx = i; top->h_data = (i == 15) ? (s & 0xff) : id[i];
        clk();
    }
    top->h_we = 0; clk();
    ck("byte 1 as loaded", rd(1), 0x5f);
    ck("byte 3 as loaded", rd(3), 0x81);
    ck("the loaded checksum holds", rd(15), sum14());
    top->h_we = 1; top->h_idx = 7; top->h_data = 0xaa; clk(); top->h_we = 0; clk();
    ck("one byte loaded alone", rd(7), 0xaa);
    ck("...its neighbours untouched", rd(6) | rd(8), 0);
    top->cs = 1; top->rd = 0; top->eval();
    ck("no read, no answer", top->dout_oe, 0);
    top->cs = 0; top->rd = 1; top->eval();
    ck("no chip select, no answer", top->dout_oe, 0);
    top->rd = 0;

    printf("tb_dn3500_nodeid: %d checks, %d failed\n", checks, fails);
    delete top;
    return fails ? 1 : 0;
}
