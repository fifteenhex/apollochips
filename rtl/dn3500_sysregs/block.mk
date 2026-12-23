# DN3500 status/control, parity page, master request, selective clears.
# SPDX-License-Identifier: GPL-2.0-or-later
BLOCKS += dn3500_sysregs
SRC_dn3500_sysregs := $(COMMON) rtl/dn3500_decode/dn3500_decode_pkg.sv rtl/dn3500_sysregs/dn3500_sysregs.sv
