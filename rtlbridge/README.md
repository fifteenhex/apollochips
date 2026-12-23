<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# rtlbridge

The apollochips blocks verilated into one static library,
`build/libapollochips.a`, with a plain C header per block
(`apollochips_<block>.h`), for an emulator to link. Built and smoke-tested
with `make` and `make check`. The build is retrochips' and sunchips'
(`Makefile`); each block adds a `<block>.mk` fragment.

`dn3500.mk`: the DN3500's decode, system registers, translation map and
node ID PROM as `apollochips_dn3500.h` (`test_dn3500.c` is its smoke test).
