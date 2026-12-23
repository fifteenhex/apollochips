/*
 * test_dn3500.c - smoke test of apollochips_dn3500.h: the library links
 * and its plumbing (sizing, the device answers, the map, the node ID)
 * does what the header says. The blocks' behaviour is their testbenches'.
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include "apollochips_dn3500.h"
#include <stdio.h>
#include <time.h>

static int fails, checks;
static void ck(const char *w, unsigned long got, unsigned long want) {
    checks++;
    if (got == want) printf("  ok   %-52s %lx\n", w, got);
    else { printf("  FAIL %-52s %lx, want %lx\n", w, got, want); fails++; }
}

int main(void) {
    ApollochipsDn3500 *s = apollochips_dn3500_new(0x0abcde);
    ApollochipsDn3500Decode d;
    uint32_t v = 0;

    apollochips_dn3500_decode(s, 0x0004d000, &d);
    ck("decode: the Winchester's port", d.atio, 0x1a0);
    ck("an SCN2681 register is another device's", apollochips_dn3500_read(s, 0x10401, 1, &v), APOLLOCHIPS_DN3500_OTHER);
    ck("0x30000 is a bus error", apollochips_dn3500_read(s, 0x30000, 1, &v), APOLLOCHIPS_DN3500_BERR);
    apollochips_dn3500_read(s, 0x10000, 2, &v);
    ck("...and sets CPU timeout in the status", v & 0x100, 0x100);
    apollochips_dn3500_write(s, 0x10000, 2, 0);
    apollochips_dn3500_set_normal(s, 1);
    apollochips_dn3500_read(s, 0x10000, 2, &v);
    ck("status after a clear, normal mode", v, 0x8001);
    apollochips_dn3500_read(s, 0x10001, 1, &v);
    ck("a byte read at 0x10001 is the low byte", v, 0x01);
    apollochips_dn3500_write(s, 0x10100, 2, 0xff00);
    ck("LEDs from a word write", apollochips_dn3500_leds(s), 0xff);
    apollochips_dn3500_write(s, 0x10101, 1, 0x01);
    ck("NME from a byte at 0x10101", apollochips_dn3500_nme(s), 1);
    apollochips_dn3500_parity(s, 0xf, 0x0100a000, 0);
    ck("a parity error: level 7", apollochips_dn3500_ipl(s), 7);
    apollochips_dn3500_read(s, 0x11300, 2, &v);
    ck("its page", v, 0x0100a000 >> 10);
    apollochips_dn3500_write(s, 0x16400, 2, 0);
    ck("clear all: level 0", apollochips_dn3500_ipl(s), 0);
    apollochips_dn3500_write(s, 0x17400, 2, 0x0402);
    ck("an 8-bit DMA through entry 512", apollochips_dn3500_translate(s, APOLLO_X_DMA8, 0x1ff), (0x402u << 10) | 0x1ff);
    apollochips_dn3500_write(s, 0x17000, 4, 0x12345678);
    apollochips_dn3500_read(s, 0x17000, 4, &v);
    ck("a long write and read of the map (two words)", v, 0x12345678);
    ck("a bus master through entry 1", apollochips_dn3500_translate(s, APOLLO_X_MASTER, 0x400), 0x5678u << 10);
    apollochips_dn3500_read(s, 0x11200, 4, &v);
    ck("node ID bytes 0,0,1,1 by long read (even lanes)", v, 0x00000a0a);
    apollochips_dn3500_read(s, 0x11202, 1, &v);
    ck("node ID byte 1", v, 0x0a);
    apollochips_dn3500_read(s, 0x1121e, 1, &v);
    ck("node ID checksum", v, (0x0a + 0xbc + 0xde) & 0xff);
    apollochips_dn3500_set_pic_int(s, 1);
    ck("the PICs: level 6", apollochips_dn3500_ipl(s), 6);

    clock_t t0 = clock();
    for (int i = 0; i < 100000; i++) apollochips_dn3500_read(s, 0x10000, 2, &v);
    double ns = (double)(clock() - t0) / CLOCKS_PER_SEC * 1e9 / 100000;
    printf("  cost: %.0f ns per status read\n", ns);

    apollochips_dn3500_free(s);
    printf("test_dn3500: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
