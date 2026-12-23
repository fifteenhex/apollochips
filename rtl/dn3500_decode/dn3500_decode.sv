// dn3500_decode.sv - the Apollo DN3500 physical address decode.
//
// Combinational: a physical byte address in, which device answers, its
// port width, the register it selects and, for the AT-compatible bus,
// the bus address, out. The 68030 sizes its own cycles from the port
// width (DSACK), so a host or CPU model does the dynamic bus sizing: an
// 8-bit port is on D31..24, a 16-bit port on D31..16.
//
// The map (doc/dn3500.md "Physical memory map"): the DS4000's 64 MB map
// (Technical Reference 008778-03 Table 2-8, p. 2-19) as the DN3500 boot
// PROM uses it.
//
//   0x0000000-0x000FFFF  boot PROM
//   0x0010000-0x0017FFF  the I/O block, 256-byte windows:
//      0x100 status  0x101 control  0x102 cache control/status
//      0x104 SIO 1   0x105 SIO 2    0x108 timer  0x109 calendar
//      0x10C DMA 1   0x10D DMA 2    0x110 PIC 1  0x111 PIC 2
//      0x112 node ID 0x113 parity page  0x116 master request
//      0x164 selective clears   0x170-0x177 address translation map
//   0x0040000-0x005FFFF  AT-bus I/O space (the Apollo translation below)
//   0x0080000-0x0FFFFFF  AT-bus memory space (graphics, option ROMs)
//   0x1000000-0x2FFFFFF  main memory (the board decides what is fitted)
//
// Everything else misses (DEV_NONE): a bus error. The PROM requires one
// at 0x30000 (PROM 0x66fe). A31..26 not zero misses too (unverified:
// the board may alias its 64 MB map instead; doc/dn3500.md).
//
// REGISTER SELECTS, as the PROM shows the board decodes them
// (doc/dn3500.md): SCN2681 A4..1 (both byte lanes; a window repeats
// every 0x20), MC6840 A3..1, MC146818 A5..0, 8237A #1 A3..0, #2 A4..1,
// 8259A A0, node ID A4..1, selective clears A3..1, the map A10..1.
//
// THE AT-BUS I/O TRANSLATION (Engineering Handbook p. 12-2, Technical
// Reference Table 2-9): each 8 bytes of I/O space is one 1 KiB page of
// CPU space. Port bits 2..0 are A2..0, port bits 9..3 are A16..10 and
// port bits 15..10 are A9..4; A3 is not decoded (unverified).
//
// SPDX-License-Identifier: GPL-2.0-or-later

`default_nettype none

module dn3500_decode
(
    input  var logic [31:0] addr,
    output var logic [4:0]  dev,
    output var logic [1:0]  port,    // 0: 8-bit, 1: 16-bit, 2: 32-bit
    output var logic [9:0]  idx,     // the register (or map entry) selected
    output var logic [15:0] atio,    // the AT-bus I/O port, for DEV_ATIO
    output var logic [23:0] atmem    // the AT-bus memory address, for DEV_ATMEM
);
    localparam logic [4:0] DEV_NONE   = dn3500_decode_pkg::DEV_NONE;
    localparam logic [4:0] DEV_PROM   = dn3500_decode_pkg::DEV_PROM;
    localparam logic [4:0] DEV_RAM    = dn3500_decode_pkg::DEV_RAM;
    localparam logic [4:0] DEV_STATUS = dn3500_decode_pkg::DEV_STATUS;
    localparam logic [4:0] DEV_CTRL   = dn3500_decode_pkg::DEV_CTRL;
    localparam logic [4:0] DEV_CACHE  = dn3500_decode_pkg::DEV_CACHE;
    localparam logic [4:0] DEV_SIO1   = dn3500_decode_pkg::DEV_SIO1;
    localparam logic [4:0] DEV_SIO2   = dn3500_decode_pkg::DEV_SIO2;
    localparam logic [4:0] DEV_TIMER  = dn3500_decode_pkg::DEV_TIMER;
    localparam logic [4:0] DEV_CAL    = dn3500_decode_pkg::DEV_CAL;
    localparam logic [4:0] DEV_DMA1   = dn3500_decode_pkg::DEV_DMA1;
    localparam logic [4:0] DEV_DMA2   = dn3500_decode_pkg::DEV_DMA2;
    localparam logic [4:0] DEV_PIC1   = dn3500_decode_pkg::DEV_PIC1;
    localparam logic [4:0] DEV_PIC2   = dn3500_decode_pkg::DEV_PIC2;
    localparam logic [4:0] DEV_NODEID = dn3500_decode_pkg::DEV_NODEID;
    localparam logic [4:0] DEV_PARPPN = dn3500_decode_pkg::DEV_PARPPN;
    localparam logic [4:0] DEV_MREQ   = dn3500_decode_pkg::DEV_MREQ;
    localparam logic [4:0] DEV_SELCLR = dn3500_decode_pkg::DEV_SELCLR;
    localparam logic [4:0] DEV_ATM    = dn3500_decode_pkg::DEV_ATM;
    localparam logic [4:0] DEV_ATIO   = dn3500_decode_pkg::DEV_ATIO;
    localparam logic [4:0] DEV_ATMEM  = dn3500_decode_pkg::DEV_ATMEM;

    wire hi0 = (addr[31:26] == 6'd0);

    always_comb begin
        dev = DEV_NONE;
        if (hi0) begin
            if (addr[25:16] == 10'h000)
                dev = DEV_PROM;
            else if (addr[25:15] == 11'h002) begin
                // 0x10000-0x17FFF: the I/O block, 256-byte windows
                unique case (addr[14:8])
                    7'h00: dev = DEV_STATUS;
                    7'h01: dev = DEV_CTRL;
                    7'h02: dev = DEV_CACHE;
                    7'h04: dev = DEV_SIO1;
                    7'h05: dev = DEV_SIO2;
                    7'h08: dev = DEV_TIMER;
                    7'h09: dev = DEV_CAL;
                    7'h0C: dev = DEV_DMA1;
                    7'h0D: dev = DEV_DMA2;
                    7'h10: dev = DEV_PIC1;
                    7'h11: dev = DEV_PIC2;
                    7'h12: dev = DEV_NODEID;
                    7'h13: dev = DEV_PARPPN;
                    7'h16: dev = DEV_MREQ;
                    7'h64: dev = DEV_SELCLR;
                    7'h70, 7'h71, 7'h72, 7'h73,
                    7'h74, 7'h75, 7'h76, 7'h77: dev = DEV_ATM;
                    default: dev = DEV_NONE;
                endcase
            end else if (addr[25:17] == 9'h002)
                dev = DEV_ATIO;                         // 0x40000-0x5FFFF
            else if (addr[25:24] == 2'b00 && addr[23:19] != 5'd0)
                dev = DEV_ATMEM;                        // 0x80000-0xFFFFFF
            else if (addr[25:24] == 2'b01 || addr[25:24] == 2'b10)
                dev = DEV_RAM;                          // 0x1000000-0x2FFFFFF
        end
    end

    always_comb begin
        unique case (dev)
            DEV_PROM, DEV_RAM:                                  port = 2'd2;
            DEV_STATUS, DEV_CTRL, DEV_PARPPN, DEV_SELCLR,
            DEV_ATM, DEV_ATIO, DEV_ATMEM:                       port = 2'd1;
            default:                                            port = 2'd0;
        endcase
    end

    always_comb begin
        idx = 10'd0;
        unique case (dev)
            DEV_SIO1, DEV_SIO2, DEV_DMA2,
            DEV_NODEID:              idx = {6'd0, addr[4:1]};
            DEV_TIMER, DEV_SELCLR:   idx = {7'd0, addr[3:1]};
            DEV_CAL:                 idx = {4'd0, addr[5:0]};
            DEV_DMA1:                idx = {6'd0, addr[3:0]};
            DEV_PIC1, DEV_PIC2:      idx = {9'd0, addr[0]};
            DEV_ATM:                 idx = addr[10:1];
            default:                 idx = 10'd0;
        endcase
    end

    assign atio  = {addr[9:4], addr[16:10], addr[2:0]};
    assign atmem = addr[23:0];
endmodule

`default_nettype wire
