#!/usr/bin/env bash
# mutants-dn3500_atmap.sh - put translation map defects back;
# tb_dn3500_atmap must fail on each.
#
# SPDX-License-Identifier: GPL-2.0-or-later
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
. tb/mutlib.sh

MUT_TOP=dn3500_atmap
MUT_TB=tb/tb_dn3500_atmap.cpp
MUT_SRC="dn3500_atmap/dn3500_atmap.sv"
MUT_INC="dn3500_atmap"
F=dn3500_atmap/dn3500_atmap.sv
mut_init

mutate "8237 entries from 256" $F '
s = s.replace("2\x27d0:    xi = 10\x27d512 +", "2\x27d0:    xi = 10\x27d256 +")'
mutate "16-bit DMA index A15..10" $F '
s = s.replace("{3\x27d0, x_addr[16:10]}", "{4\x27d0, x_addr[15:10]}")'
mutate "8-bit DMA index A16..10" $F '
s = s.replace("{4\x27d0, x_addr[15:10]};", "{3\x27d0, x_addr[16:10]};")'
mutate "bus master index A17..10" $F '
s = s.replace("default: xi = {1\x27b0, x_addr[18:10]};", "default: xi = {2\x27b0, x_addr[17:10]};")'
mutate "bus master window in the upper half" $F '
s = s.replace("default: xi = {1\x27b0, x_addr[18:10]};", "default: xi = {1\x27b1, x_addr[18:10]};")'
mutate "page offset A8..0" $F '
s = s.replace("x_pa   <= {map[xi], x_addr[9:0]};", "x_pa   <= {map[xi], 1\x27b0, x_addr[8:0]};")'
mutate "entry bit 15 lost" $F '
s = s.replace("x_pa   <= {map[xi], x_addr[9:0]};", "x_pa   <= {1\x27b0, map[xi][14:0], x_addr[9:0]};")'
mutate "done held" $F '
s = s.replace("    always_ff @(posedge clk) begin\n        x_done <= 1\x27b0;", "    always_ff @(posedge clk) begin")'
mutate "done never" $F '
s = s.replace("            x_done <= 1\x27b1;", "            x_done <= 1\x27b0;")'
mutate "translation combinational into the next" $F '
s = s.replace("x_pa   <= {map[xi], x_addr[9:0]};", "x_pa   <= {map[xi ^ 10\x27d1], x_addr[9:0]};")'
mutate "byte lanes crossed" $F '
s = s.replace("if (be[3]) map[idx][15:8] <= din[31:24];\n            if (be[2]) map[idx][7:0]  <= din[23:16];", "if (be[3]) map[idx][7:0]  <= din[23:16];\n            if (be[2]) map[idx][15:8] <= din[31:24];")'
mutate "word writes only" $F '
s = s.replace("if (be[3]) map[idx][15:8] <= din[31:24];\n            if (be[2]) map[idx][7:0]  <= din[23:16];", "if (be[3] || be[2]) map[idx] <= din[31:16];")'
mutate "high byte not stored" $F '
s = s.replace("if (be[3]) map[idx][15:8] <= din[31:24];", "")'
mutate "write without chip select" $F '
s = s.replace("if (cs && wr) begin", "if (wr) begin")'
mutate "entry index A9..1 (512 entries)" $F '
s = s.replace("dout    = {map[idx], 16\x27h0};", "dout    = {map[{1\x27b0, idx[8:0]}], 16\x27h0};").replace("if (be[3]) map[idx][15:8]", "if (be[3]) map[{1\x27b0, idx[8:0]}][15:8]").replace("if (be[2]) map[idx][7:0]", "if (be[2]) map[{1\x27b0, idx[8:0]}][7:0]")'
mutate "answers writes" $F '
s = s.replace("dout_oe = cs && rd;", "dout_oe = cs;")'
mutate "answers without chip select" $F '
s = s.replace("dout_oe = cs && rd;", "dout_oe = rd;")'
mutate "read on the low lanes" $F '
s = s.replace("dout    = {map[idx], 16\x27h0};", "dout    = {16\x27h0, map[idx]};")'
mutate "a write and a translation of one entry: the new value" $F '
s = s.replace("x_pa   <= {map[xi], x_addr[9:0]};", "x_pa   <= {(cs && wr && idx == xi) ? din[31:16] : map[xi], x_addr[9:0]};")'

mut_done
