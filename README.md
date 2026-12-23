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

| Block            | Function                                                                     | Core | Testbench | Mutants  | Bridge | Doc                            |
| ---------------- | ---------------------------------------------------------------------------- | ---- | --------- | -------- | ------ | ------------------------------ |
| `dn3500_decode`  | the DN3500's physical address decode, register selects, AT I/O translation   | yes  | 95 checks | 37 of 37 | yes    | [doc/dn3500.md](doc/dn3500.md) |
| `dn3500_sysregs` | CPU status/control, parity page, master request, selective clears, IPL       | yes  | 81 checks | 47 of 47 | yes    | [doc/dn3500.md](doc/dn3500.md) |
| `dn3500_atmap`   | the DMA address translation map (1024 entries; also plain RAM)               | yes  | 1057      | 19 of 19 | yes    | [doc/dn3500.md](doc/dn3500.md) |
| `dn3500_nodeid`  | the network ID PROM                                                          | yes  | 64 checks | 10 of 10 | yes    | [doc/dn3500.md](doc/dn3500.md) |
| display          | mono 1280x1024 and colour controllers (Engineering Handbook p. 12-16..12-22) | no   | --        | --       | no     | [doc/dn3500.md](doc/dn3500.md) |

**What the blocks have run**, inside smol68k's DN3500 machine (its
`docs/dn3500.md`; Verilator, epyc, 23 Dec): the DN3500 boot PROM to its
`>` prompt and through its self-test, and the SR10.4 boot cartridge's
standalone Domain/OS kernel to its banner, "Domain/OS kernel(7), revision
10.4, February 14, 1992", with the 68030's PMMU on and the 8259A pair
delivering its interrupts.

[doc/dn3500.md](doc/dn3500.md) is the DN3500's memory map and every
Apollo register on it, each fact with the document page or the boot
PROM address that settles it. No pin tables: no DN3500 schematic or
gate-array data sheet exists on bitsavers; the DN3500's Apollo logic
is gate arrays and PALs whose pinouts are not documented. Every figure
is from simulation; nothing has been compared with a real DN3500.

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
