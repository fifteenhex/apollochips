#!/usr/bin/env bash
# mutants-dn3500_sysregs.sh - put status/control defects back;
# tb_dn3500_sysregs must fail on each.
#
# The defects this glue grows: a status bit in the wrong place, a latched
# bit that does not latch or a live one that does, a clear that misses a
# byte lane or a bit group, the control register's bytes crossed, the
# parity interrupt without its enable or at the wrong level, the page
# latch overwritten by a later error, a register that answers writes or
# answers for another device.
#
# SPDX-License-Identifier: GPL-2.0-or-later
set -uo pipefail
cd "$(dirname "${BASH_SOURCE[0]}")/.."
. tb/mutlib.sh

MUT_TOP=dn3500_sysregs
MUT_TB=tb/tb_dn3500_sysregs.cpp
MUT_SRC="dn3500_decode/dn3500_decode_pkg.sv dn3500_sysregs/dn3500_sysregs.sv"
MUT_INC="dn3500_decode dn3500_sysregs"
F=dn3500_sysregs/dn3500_sysregs.sv
mut_init

# ---- the status register's layout ----
mutate "bit 15 reads 0" $F '
s = s.replace("parameter logic       STATUS15 = 1\x27b1", "parameter logic       STATUS15 = 1\x27b0")'
mutate "mode switch inverted" $F '
s = s.replace("pe, pic_int, fpt, iot, normal_mode};", "pe, pic_int, fpt, iot, !normal_mode};")'
mutate "mto and uto swapped" $F '
s = s.replace("{STATUS15, 1\x27b0, mto, uto,", "{STATUS15, 1\x27b0, uto, mto,")'
mutate "pdm and pio swapped" $F '
s = s.replace("dto, pdm, pio, cto,", "dto, pio, pdm, cto,")'
mutate "parity lanes reversed" $F '
s = s.replace("else          pe  <= (clr_par ? 4\x27h0 : pe) | perr_lanes;", "else          pe  <= (clr_par ? 4\x27h0 : pe) | {perr_lanes[0], perr_lanes[1], perr_lanes[2], perr_lanes[3]};")'
mutate "fp and iot swapped" $F '
s = s.replace("pe, pic_int, fpt, iot, normal_mode};", "pe, pic_int, iot, fpt, normal_mode};")'
mutate "interrupt pending latched" $F '
s = s.replace("pe, pic_int, fpt, iot, normal_mode};", "pe, ip_q, fpt, iot, normal_mode};").replace("    logic [3:0]  pe;", "    logic [3:0]  pe;\n    logic        ip_q;\n    always_ff @(posedge clk) if (rst || clr_all) ip_q <= 1\x27b0; else if (pic_int) ip_q <= 1\x27b1;")'

# ---- latching ----
mutate "cto not latched" $F '
s = s.replace("if (ev_cto) cto <= 1\x27b1;", "")'
mutate "iot not latched" $F '
s = s.replace("if (ev_iot) iot <= 1\x27b1;", "")'
mutate "dto not latched" $F '
s = s.replace("if (ev_dto) dto <= 1\x27b1;", "")'
mutate "parity bytes replaced, not ORed" $F '
s = s.replace("else          pe  <= (clr_par ? 4\x27h0 : pe) | perr_lanes;", "else          pe  <= perr_lanes;")'
mutate "DMA parity counted as CPU parity" $F '
s = s.replace("if (perr_dma) pdm <= 1\x27b1;\n                else", "if (perr_dma) pdm <= 1\x27b1;\n                if (1\x27b1)")'
mutate "IO_CH_CK ignored" $F '
s = s.replace("if (perr_io) pio <= 1\x27b1;", "")'
mutate "a clear beats an event on the same clock" $F '
s = s.replace("            if (ev_mto) mto <= 1\x27b1;", "            if (ev_mto && !clr_bus) mto <= 1\x27b1;").replace("            if (ev_cto) cto <= 1\x27b1;", "            if (ev_cto && !clr_bus) cto <= 1\x27b1;")'

# ---- clearing ----
mutate "status clear only from the even byte" $F '
s = s.replace("wire w_status = cs && wr && dev == DEV_STATUS;", "wire w_status = cs && wr && dev == DEV_STATUS && be[3];")'
mutate "status clear only from the odd byte" $F '
s = s.replace("wire w_status = cs && wr && dev == DEV_STATUS;", "wire w_status = cs && wr && dev == DEV_STATUS && be[2];")'
mutate "status clear without chip select" $F '
s = s.replace("wire w_status = cs && wr && dev == DEV_STATUS;", "wire w_status = wr && dev == DEV_STATUS;")'
mutate "status clear leaves parity" $F '
s = s.replace("wire clr_par  = clr_all  ||", "wire clr_par  =")'
mutate "status clear leaves the FPU trap" $F '
s = s.replace("wire clr_fpt  = clr_all  ||", "wire clr_fpt  =")'
mutate "FPU trap clear at 0x16406" $F '
s = s.replace("(w_sel && idx == 10\x27d2);", "(w_sel && idx == 10\x27d3);")'
mutate "parity clear at 0x16408" $F '
s = s.replace("wire clr_par  = clr_all  || (w_sel && idx == 10\x27d3);", "wire clr_par  = clr_all  || (w_sel && idx == 10\x27d4);")'
mutate "bus error clear misses cto" $F '
s = s.replace("mto <= 1\x27b0; uto <= 1\x27b0; dto <= 1\x27b0; cto <= 1\x27b0; iot <= 1\x27b0;", "mto <= 1\x27b0; uto <= 1\x27b0; dto <= 1\x27b0; iot <= 1\x27b0;")'
mutate "bus error clear also clears parity" $F '
s = s.replace("wire clr_par  = clr_all  || (w_sel && idx == 10\x27d3);", "wire clr_par  = clr_all  || (w_sel && (idx == 10\x27d3 || idx == 10\x27d4));")'
mutate "graphics clear not from clear-all" $F '
s = s.replace("assign clr_gtrap = w_sel && (idx == 10\x27d0 || idx == 10\x27d5);", "assign clr_gtrap = w_sel && idx == 10\x27d5;")'
mutate "graphics clear from any selective write" $F '
s = s.replace("assign clr_gtrap = w_sel && (idx == 10\x27d0 || idx == 10\x27d5);", "assign clr_gtrap = w_sel;")'

# ---- the control register ----
mutate "control bytes crossed" $F '
s = s.replace("if (be[3]) ctl_q[15:8] <= din[31:24];\n                if (be[2]) ctl_q[7:0]  <= din[23:16];", "if (be[3]) ctl_q[7:0]  <= din[31:24];\n                if (be[2]) ctl_q[15:8] <= din[23:16];")'
mutate "control word write only" $F '
s = s.replace("if (be[3]) ctl_q[15:8] <= din[31:24];\n                if (be[2]) ctl_q[7:0]  <= din[23:16];", "if (be[3] && be[2]) ctl_q <= din[31:16];")'
mutate "force parity from bit 4" $F '
s = s.replace("assign force_parity = ctl_q[3];", "assign force_parity = ctl_q[4];")'
mutate "NME from bit 1" $F '
s = s.replace("assign nme          = ctl_q[0];", "assign nme          = ctl_q[1];")'
mutate "LEDs inverted" $F '
s = s.replace("assign leds         = ctl_q[15:8];", "assign leds         = ~ctl_q[15:8];")'
mutate "control reads 0" $F '
s = s.replace("DEV_CTRL:   begin dout = {ctl_q, 16\x27h0};", "DEV_CTRL:   begin dout = 32\x27h0;")'

# ---- interrupts ----
mutate "level 7 without NME" $F '
s = s.replace("assign nmi          = nme && par_any;", "assign nmi          = par_any;")'
mutate "DMA parity not level 7" $F '
s = s.replace("wire par_any = |pe || pio || pdm;", "wire par_any = |pe || pio;")'
mutate "IO_CH_CK not level 7" $F '
s = s.replace("wire par_any = |pe || pio || pdm;", "wire par_any = |pe || pdm;")'
mutate "timeouts raise level 7" $F '
s = s.replace("wire par_any = |pe || pio || pdm;", "wire par_any = |pe || pio || pdm || cto;")'
mutate "PICs at level 5" $F '
s = s.replace("pic_int ? 3\x27d6 : 3\x27d0;", "pic_int ? 3\x27d5 : 3\x27d0;")'
mutate "PICs above parity" $F '
s = s.replace("assign ipl          = nmi ? 3\x27d7 : pic_int ? 3\x27d6 : 3\x27d0;", "assign ipl          = pic_int ? 3\x27d6 : nmi ? 3\x27d7 : 3\x27d0;")'

# ---- the page latch ----
mutate "page overwritten by every error" $F '
s = s.replace("if (perr && (!par_any || clr_par)) ppn_q <= perr_ppn;", "if (perr) ppn_q <= perr_ppn;")'
mutate "page not taken after a clear" $F '
s = s.replace("if (perr && (!par_any || clr_par)) ppn_q <= perr_ppn;", "if (perr && !par_any) ppn_q <= perr_ppn;")'
mutate "page not reset" $F '
s = s.replace("            ppn_q  <= 16\x27h0;\n", "")'

# ---- the other registers ----
mutate "master request from D23..16" $F '
s = s.replace("if (cs && wr && dev == DEV_MREQ && be[3]) mreq_q <= din[31:24];", "if (cs && wr && dev == DEV_MREQ) mreq_q <= din[23:16];")'
mutate "master request not reset" $F '
s = s.replace("            mreq_q <= 8\x27h0;\n", "")'
mutate "cache register reads 0" $F '
s = s.replace("parameter logic [7:0] CACHE_RD = 8\x27hFF", "parameter logic [7:0] CACHE_RD = 8\x27h00")'
mutate "selective clears read back the status" $F '
s = s.replace("DEV_SELCLR: begin dout = 32\x27h0; ", "DEV_SELCLR: begin dout = {status, 16\x27h0}; ")'
mutate "answers on writes" $F '
s = s.replace("if (cs && rd) begin\n            unique case (dev)", "if (cs && (rd || wr)) begin\n            unique case (dev)")'
mutate "answers for every device" $F '
s = s.replace("default:    begin dout = 32\x27h0;                 dout_oe = 1\x27b0; end", "default:    begin dout = 32\x27h0;                 dout_oe = 1\x27b1; end")'
mutate "control not reset" $F '
s = s.replace("            ctl_q  <= 16\x27h0;\n", "")'

mut_done
