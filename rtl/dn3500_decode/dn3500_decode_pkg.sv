// dn3500_decode_pkg.sv - the device codes dn3500_decode puts out.
// The numbering is the C bridge's too (apollochips_dn3500.h); append,
// never renumber. Modules refer to them as dn3500_decode_pkg::DEV_*
// (yosys reads scoped package names but not `import`).
//
// SPDX-License-Identifier: GPL-2.0-or-later

package dn3500_decode_pkg;
    localparam logic [4:0] DEV_NONE   = 5'd0;   // nothing answers: a bus error
    localparam logic [4:0] DEV_PROM   = 5'd1;   // boot PROM, 64 KiB
    localparam logic [4:0] DEV_RAM    = 5'd2;   // main memory
    localparam logic [4:0] DEV_STATUS = 5'd3;   // CPU status register
    localparam logic [4:0] DEV_CTRL   = 5'd4;   // CPU control register
    localparam logic [4:0] DEV_CACHE  = 5'd5;   // cache control/status register
    localparam logic [4:0] DEV_SIO1   = 5'd6;   // SCN2681 #1 (keyboard, SIO1)
    localparam logic [4:0] DEV_SIO2   = 5'd7;   // SCN2681 #2 (SIO2, SIO3)
    localparam logic [4:0] DEV_TIMER  = 5'd8;   // MC6840
    localparam logic [4:0] DEV_CAL    = 5'd9;   // MC146818
    localparam logic [4:0] DEV_DMA1   = 5'd10;  // 8237A #1, channels 0-3
    localparam logic [4:0] DEV_DMA2   = 5'd11;  // 8237A #2, channels 4-7
    localparam logic [4:0] DEV_PIC1   = 5'd12;  // 8259A master
    localparam logic [4:0] DEV_PIC2   = 5'd13;  // 8259A slave
    localparam logic [4:0] DEV_NODEID = 5'd14;  // network ID PROM
    localparam logic [4:0] DEV_PARPPN = 5'd15;  // latch-page-on-parity-error register
    localparam logic [4:0] DEV_MREQ   = 5'd16;  // master request register
    localparam logic [4:0] DEV_SELCLR = 5'd17;  // selective clear locations
    localparam logic [4:0] DEV_ATM    = 5'd18;  // DMA address translation map
    localparam logic [4:0] DEV_ATIO   = 5'd19;  // AT-compatible bus I/O space
    localparam logic [4:0] DEV_ATMEM  = 5'd20;  // AT-compatible bus memory space
endpackage
