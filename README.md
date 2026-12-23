<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# apollochips

SystemVerilog recreations of the logic in Apollo Domain workstations
that is **Apollo's own** -- the control and status registers, the
address decode and AT-bus interface, the DMA address translation map,
the interrupt glue, the node ID and the display controllers -- starting
with the DN3500 ("Cougar II", MC68030 + MC68882). The catalogue parts on
the same boards (SCN2681, MC6840, MC146818, 8259A, 8237A) and the AT-bus
controller boards (OMTI-8621, SC-499, 3C505) belong in retrochips.

It follows retrochips' and sunchips' method: a tested synchronous core
per block, a testbench whose every expectation comes from a document or
the boot PROM, a mutation suite that proves the testbench can fail, a C
model an emulator can link (`rtlbridge/`), and docs that keep gaps
(missing behaviour) apart from unverified facts (modelled behaviour no
document confirms).

## State

No blocks yet; see [doc/roadmap.md](doc/roadmap.md).

## Building and testing

Needs `verilator` (5.x) and `yosys`. The documents are in
`/workspace/files/apollochips-refs/` (see its README).

```
make check      lint, then every testbench
make mutants    put known defects back; every one must fail its testbench
make area       yosys cell and flop counts
make pins       re-run every pin-table extraction
make -C rtlbridge check    the C library and its smoke tests
```

See [AGENTS.md](AGENTS.md) for the procedure.

## Licence

**GNU General Public License version 2 or later** (GPL-2.0-or-later);
see `LICENSE` and the SPDX line in every file. The build skeleton
(`Makefile`, `tb/mutlib.sh`, `tools/pins.sh`, `rtlbridge/Makefile`) is
taken from sunchips and retrochips, which are GPL-2.0-or-later by the
same project. MAME (BSD-3-Clause), Linux (GPL-2.0) and QEMU
(GPL-2.0-or-later) are read as references for what software expects;
nothing is copied from them.
