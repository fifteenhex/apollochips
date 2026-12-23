# DN3500 physical address decode. SPDX-License-Identifier: GPL-2.0-or-later
BLOCKS += dn3500_decode
SRC_dn3500_decode := $(COMMON) rtl/dn3500_decode/dn3500_decode_pkg.sv rtl/dn3500_decode/dn3500_decode.sv
