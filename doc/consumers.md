<!-- SPDX-License-Identifier: GPL-2.0-or-later -->
# How a machine repository uses apollochips

As retrochips (read its `doc/consumers.md`): a git submodule (url
`/workspace/git/apollochips.git`), compiling the RTL in place. Each
`rtl/<block>/block.mk` is the file list; `make -s srclist B=<block>`
prints it. Add `rtl/apollochips.vlt` to a Verilator run that lints these
files.

`rtlbridge/` builds `libapollochips.a`; an emulator that links another
verilated library should build these sources into that one instead, so
that one copy of the Verilator runtime is linked.

## Current consumers

| Repository | How                                                                     |
| ---------- | ----------------------------------------------------------------------- |
| (none yet) | smol68k's DN3500 machine is the first (branch `intern-dn3500-20261223`) |
