#!/usr/bin/env bash
# mutants-dn3500_nodeid.sh - put node ID PROM defects back;
# tb_dn3500_nodeid must fail on each.
#
# SPDX-License-Identifier: GPL-2.0-or-later
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
. tb/mutlib.sh

MUT_TOP=dn3500_nodeid
MUT_TB=tb/tb_dn3500_nodeid.cpp
MUT_SRC="dn3500_nodeid/dn3500_nodeid.sv"
MUT_INC="dn3500_nodeid"
F=dn3500_nodeid/dn3500_nodeid.sv
mut_init

mutate "checksum an XOR" $F '
s = s.replace("NODE_ID[23:16] + NODE_ID[15:8] + NODE_ID[7:0];", "NODE_ID[23:16] ^ NODE_ID[15:8] ^ NODE_ID[7:0];")'
mutate "checksum in byte 14" $F '
s = s.replace("b[15] <= SUM;", "b[14] <= SUM;")'
mutate "ID from byte 0" $F '
s = s.replace("b[1]  <= NODE_ID[23:16];\n            b[2]  <= NODE_ID[15:8];\n            b[3]  <= NODE_ID[7:0];", "b[0]  <= NODE_ID[23:16];\n            b[1]  <= NODE_ID[15:8];\n            b[2]  <= NODE_ID[7:0];")'
mutate "ID bytes little-endian" $F '
s = s.replace("b[1]  <= NODE_ID[23:16];", "b[1]  <= NODE_ID[7:0];").replace("b[3]  <= NODE_ID[7:0];", "b[3]  <= NODE_ID[23:16];")'
mutate "unused bytes all ones" $F '
s = s.replace("for (int i = 0; i < 16; i++) b[i] <= 8\x27h00;", "for (int i = 0; i < 16; i++) b[i] <= 8\x27hFF;")'
mutate "byte on D23..16" $F '
s = s.replace("assign dout    = {b[idx], 24\x27h0};", "assign dout    = {8\x27h0, b[idx], 16\x27h0};")'
mutate "host load ignored" $F '
s = s.replace("        end else if (h_we)\n            b[h_idx] <= h_data;", "        end")'
mutate "host load to the wrong byte" $F '
s = s.replace("b[h_idx] <= h_data;", "b[h_idx ^ 4\x27d1] <= h_data;")'
mutate "answers without a read" $F '
s = s.replace("assign dout_oe = cs && rd;", "assign dout_oe = cs;")'
mutate "answers without chip select" $F '
s = s.replace("assign dout_oe = cs && rd;", "assign dout_oe = rd;")'

mut_done
