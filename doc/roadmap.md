<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# Roadmap

Built (23 Dec 2026): the DN3500's decode, system registers, translation
map and node ID (README's table). The order of work:

1. `doc/dn3500.md`: the DN3500's memory map, every Apollo-specific
   register, the interrupt levels, DMA and the display, each fact with
   the document page or the boot PROM address that settles it.
2. The DN3500's Apollo logic as blocks with testbenches and mutation
   suites.
3. A DN3500 machine in smol68k (68030 build) that runs the boot PROM,
   then Domain/OS.

Next here: the display controllers (the PROM's console falls back to
SIO1 without one, so Domain/OS can boot as a server first), then the
DN3000's own decode (I/O block at 0x8000, its DMMU) and the DN4000's
(the 68851, the virtual cache and the task alias register).
