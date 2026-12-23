#!/usr/bin/env bash
# mutants-dn3500_decode.sh - put decode defects back; tb_dn3500_decode
# must fail on each.
#
# The defects a decode grows: a window one slot out, a device on the
# wrong window, a register select on the wrong address bits (the PROM
# uses both byte lanes and the 0x20 repeat), the AT translation's fields
# crossed or shifted, a region boundary off by one, the upper address
# bits ignored, a port width wrong.
#
# SPDX-License-Identifier: GPL-2.0-or-later
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
. tb/mutlib.sh

MUT_TOP=dn3500_decode
MUT_TB=tb/tb_dn3500_decode.cpp
MUT_SRC="dn3500_decode/dn3500_decode_pkg.sv dn3500_decode/dn3500_decode.sv"
MUT_INC="dn3500_decode"
F=dn3500_decode/dn3500_decode.sv
mut_init

# ---- regions ----
mutate "PROM 32 KiB" $F '
s = s.replace("if (addr[25:16] == 10\x27h000)", "if (addr[25:15] == 11\x27h000)")'
mutate "RAM from 0x2000000" $F '
s = s.replace("addr[25:24] == 2\x27b01 || addr[25:24] == 2\x27b10", "addr[25:24] == 2\x27b10")'
mutate "RAM up to 0x3ffffff" $F '
s = s.replace("addr[25:24] == 2\x27b01 || addr[25:24] == 2\x27b10", "addr[25:24] != 2\x27b00")'
mutate "upper address bits ignored" $F '
s = s.replace("wire hi0 = (addr[31:26] == 6\x27d0);", "wire hi0 = 1\x27b1;")'
mutate "only A31 checked" $F '
s = s.replace("wire hi0 = (addr[31:26] == 6\x27d0);", "wire hi0 = !addr[31];")'
mutate "I/O block 64 KiB" $F '
s = s.replace("addr[25:15] == 11\x27h002", "addr[25:16] == 10\x27h001")'
mutate "AT I/O from 0x60000" $F '
s = s.replace("addr[25:17] == 9\x27h002", "addr[25:17] == 9\x27h003")'
mutate "AT I/O 0x40000-0x7ffff" $F '
s = s.replace("addr[25:17] == 9\x27h002", "addr[25:18] == 8\x27h01")'
mutate "AT memory from 0x100000" $F '
s = s.replace("addr[23:19] != 5\x27d0", "addr[23:20] != 4\x27d0")'
mutate "AT memory catches 0x30000" $F '
s = s.replace("addr[23:19] != 5\x27d0", "addr[23:17] != 7\x27d0")'

# ---- the I/O block ----
mutate "status and control windows swapped" $F '
s = s.replace("7\x27h00: dev = DEV_STATUS;", "7\x27h00: dev = DEV_CTRL;").replace("7\x27h01: dev = DEV_CTRL;", "7\x27h01: dev = DEV_STATUS;")'
mutate "SIO2 at 0x10600" $F '
s = s.replace("7\x27h05: dev = DEV_SIO2;", "7\x27h06: dev = DEV_SIO2;")'
mutate "timer at 0x10a00" $F '
s = s.replace("7\x27h08: dev = DEV_TIMER;", "7\x27h0A: dev = DEV_TIMER;")'
mutate "DMA2 at 0x10e00" $F '
s = s.replace("7\x27h0D: dev = DEV_DMA2;", "7\x27h0E: dev = DEV_DMA2;")'
mutate "PICs swapped" $F '
s = s.replace("7\x27h10: dev = DEV_PIC1;", "7\x27h10: dev = DEV_PIC2;").replace("7\x27h11: dev = DEV_PIC2;", "7\x27h11: dev = DEV_PIC1;")'
mutate "node ID at 0x11300" $F '
s = s.replace("7\x27h12: dev = DEV_NODEID;", "7\x27h14: dev = DEV_NODEID;")'
mutate "master request at 0x11700" $F '
s = s.replace("7\x27h16: dev = DEV_MREQ;", "7\x27h17: dev = DEV_MREQ;")'
mutate "selective clears at 0x16500" $F '
s = s.replace("7\x27h64: dev = DEV_SELCLR;", "7\x27h65: dev = DEV_SELCLR;")'
mutate "task alias answers" $F '
s = s.replace("7\x27h02: dev = DEV_CACHE;", "7\x27h02, 7\x27h03: dev = DEV_CACHE;")'
mutate "map only 1 KiB" $F '
s = s.replace("7\x27h74, 7\x27h75, 7\x27h76, 7\x27h77: dev = DEV_ATM;", "7\x27h7F: dev = DEV_ATM;")'
mutate "map runs to 0x17fff" $F '
s = s.replace("7\x27h74, 7\x27h75, 7\x27h76, 7\x27h77: dev = DEV_ATM;", "7\x27h74, 7\x27h75, 7\x27h76, 7\x27h77, 7\x27h78: dev = DEV_ATM;")'

# ---- register selects ----
mutate "SIO register from A3..0" $F '
s = s.replace("DEV_NODEID:              idx = {6\x27d0, addr[4:1]};", "DEV_NODEID:              idx = {6\x27d0, addr[3:0]};")'
mutate "register select A5..1: no 0x20 repeat" $F '
s = s.replace("DEV_NODEID:              idx = {6\x27d0, addr[4:1]};", "DEV_NODEID:              idx = {5\x27d0, addr[5:1]};")'
mutate "timer register from A2..0" $F '
s = s.replace("DEV_TIMER, DEV_SELCLR:   idx = {7\x27d0, addr[3:1]};", "DEV_TIMER, DEV_SELCLR:   idx = {7\x27d0, addr[2:0]};")'
mutate "calendar A4..0 only" $F '
s = s.replace("idx = {4\x27d0, addr[5:0]};", "idx = {5\x27d0, addr[4:0]};")'
mutate "DMA1 on A4..1 like DMA2" $F '
s = s.replace("DEV_DMA1:                idx = {6\x27d0, addr[3:0]};", "DEV_DMA1:                idx = {6\x27d0, addr[4:1]};")'
mutate "DMA2 on A3..0 like DMA1" $F '
s = s.replace("DEV_SIO1, DEV_SIO2, DEV_DMA2,", "DEV_SIO1, DEV_SIO2,").replace("DEV_DMA1:                idx", "DEV_DMA1, DEV_DMA2:      idx")'
mutate "PIC A0 from A1" $F '
s = s.replace("idx = {9\x27d0, addr[0]};", "idx = {9\x27d0, addr[1]};")'
mutate "map entry from A9..0" $F '
s = s.replace("DEV_ATM:                 idx = addr[10:1];", "DEV_ATM:                 idx = addr[9:0];")'

# ---- the AT translation ----
mutate "translation: A3 decoded" $F '
s = s.replace("assign atio  = {addr[9:4], addr[16:10], addr[2:0]};", "assign atio  = {addr[9:4], addr[15:9], addr[2:0]};")'
mutate "translation: high fields crossed" $F '
s = s.replace("assign atio  = {addr[9:4], addr[16:10], addr[2:0]};", "assign atio  = {addr[16:11], addr[10:4], addr[2:0]};")'
mutate "translation: low three bits lost" $F '
s = s.replace("assign atio  = {addr[9:4], addr[16:10], addr[2:0]};", "assign atio  = {addr[9:4], addr[16:10], 3\x27d0};")'
mutate "AT memory address 20 bits" $F '
s = s.replace("assign atmem = addr[23:0];", "assign atmem = {4\x27d0, addr[19:0]};")'

# ---- port widths ----
mutate "status 8-bit" $F '
s = s.replace("DEV_STATUS, DEV_CTRL, DEV_PARPPN, DEV_SELCLR,", "DEV_CTRL, DEV_PARPPN, DEV_SELCLR,")'
mutate "map 8-bit" $F '
s = s.replace("DEV_ATM, DEV_ATIO, DEV_ATMEM:                       port = 2\x27d1;", "DEV_ATIO, DEV_ATMEM:                                port = 2\x27d1;")'
mutate "DUART 16-bit" $F '
s = s.replace("DEV_ATM, DEV_ATIO, DEV_ATMEM:", "DEV_ATM, DEV_ATIO, DEV_ATMEM, DEV_SIO1:")'
mutate "PROM 16-bit" $F '
s = s.replace("DEV_PROM, DEV_RAM:                                  port = 2\x27d2;", "DEV_RAM:                                            port = 2\x27d2;\n            DEV_PROM:                                           port = 2\x27d1;")'

mut_done
