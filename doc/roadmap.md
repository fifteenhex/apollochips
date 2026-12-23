<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# Roadmap

Nothing is built yet. The order of work (23 Dec 2026):

1. `doc/dn3500.md`: the DN3500's memory map, every Apollo-specific
   register, the interrupt levels, DMA and the display, each fact with
   the document page or the boot PROM address that settles it.
2. The DN3500's Apollo logic as blocks with testbenches and mutation
   suites.
3. A DN3500 machine in smol68k (68030 build) that runs the boot PROM,
   then Domain/OS.
