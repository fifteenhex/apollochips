# dn3500.mk - the DN3500's decode, system registers, translation map and
# node ID PROM (rtl/dn3500_*) as apollochips_dn3500.h.
# SPDX-License-Identifier: GPL-2.0-or-later
MODELS += dn3500_decode dn3500_sysregs dn3500_atmap dn3500_nodeid
SHIMS  += dn3500
TESTS  += test_dn3500
SRC_dn3500_decode  := $(RTL)/dn3500_decode/dn3500_decode_pkg.sv $(RTL)/dn3500_decode/dn3500_decode.sv
TOP_dn3500_decode  := dn3500_decode
PAR_dn3500_decode  :=
SRC_dn3500_sysregs := $(RTL)/dn3500_decode/dn3500_decode_pkg.sv $(RTL)/dn3500_sysregs/dn3500_sysregs.sv
TOP_dn3500_sysregs := dn3500_sysregs
PAR_dn3500_sysregs :=
SRC_dn3500_atmap   := $(RTL)/dn3500_atmap/dn3500_atmap.sv
TOP_dn3500_atmap   := dn3500_atmap
PAR_dn3500_atmap   :=
SRC_dn3500_nodeid  := $(RTL)/dn3500_nodeid/dn3500_nodeid.sv
TOP_dn3500_nodeid  := dn3500_nodeid
PAR_dn3500_nodeid  :=
