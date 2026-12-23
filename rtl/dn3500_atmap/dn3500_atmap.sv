// dn3500_atmap.sv - the DN3500's DMA address translation map: 1024
// sixteen-bit entries at 0x17000-0x177FF, each "a physical page number,
// bits <25:10>", which the AT-bus DMA controllers and external bus
// masters reach main memory through (Handbook addendum 019411-A00
// section 4.2.1.4, p. 3, which names the DS3500; Technical Reference
// 008778-03 p. 1-1, 2-14; doc/dn3500.md).
//
// THE TWO HALVES, as the DN3500 PROM uses them:
//   entries 0-511    the 512 KB bus-master window: a bus master's
//                    address A18..10 is the entry (PROM 0x3128, 0x7ef6)
//   entries 512-     the 8237s': an 8-bit channel's A15..10 (one of 64
//                    entries, addendum) or a 16-bit channel's A16..10
//                    (one of 128) added to 512; the PROM's floppy and
//                    tape transfers stay inside 8237 address 0-0x3FF and
//                    write their page to 0x17400, entry 512 (PROM 0x33be,
//                    0x37ac). That both widths start at 512 is
//                    unverified.
// The physical address is the entry, then the bus address's A9..0: 26
// bits (the addendum).
//
// THE MAP IS ALSO PLAIN RAM: the PROM's no-memory loop keeps its stack
// and exception vectors in it (PROM 0x637e-0x64fc), so all 16 bits are
// stored and read back, a byte at a time if written so.
//
// THE CPU PORT is a 16-bit port after dn3500_decode (`idx` the entry,
// data on D31..16, `be[3]` the even byte = entry bits 15..8); `dout` is
// combinational. THE TRANSLATION PORT takes one request (`x_req`, one
// clock) and answers on the next clock (`x_done`, `x_pa`); a request on
// the clock the CPU writes the same entry sees the old entry.
//
// SPDX-License-Identifier: GPL-2.0-or-later

`default_nettype none

module dn3500_atmap (
    input  var logic        clk,
    input  var logic        rst,

    // ---- the CPU port ----------------------------------------------------
    input  var logic        cs,
    input  var logic        rd,
    input  var logic        wr,
    input  var logic [9:0]  idx,
    input  var logic [3:0]  be,
    input  var logic [31:0] din,
    output var logic [31:0] dout,
    output var logic        dout_oe,

    // ---- translation -----------------------------------------------------
    input  var logic        x_req,
    input  var logic [1:0]  x_src,   // 0: 8-bit DMA, 1: 16-bit DMA, 2: bus master
    input  var logic [18:0] x_addr,  // the AT bus's byte address
    output var logic        x_done,
    output var logic [25:0] x_pa
);
    logic [15:0] map [1024];

    // the entry a translation reads
    logic [9:0] xi;
    always_comb begin
        unique case (x_src)
            2'd0:    xi = 10'd512 + {4'd0, x_addr[15:10]};
            2'd1:    xi = 10'd512 + {3'd0, x_addr[16:10]};
            default: xi = {1'b0, x_addr[18:10]};
        endcase
    end

    always_ff @(posedge clk) begin
        x_done <= 1'b0;
        if (rst) begin
            x_pa <= '0;
        end else if (x_req) begin
            x_pa   <= {map[xi], x_addr[9:0]};
            x_done <= 1'b1;
        end
    end

    // the CPU's writes, a byte lane at a time (the map is not reset: it is
    // RAM, and the PROM writes what it uses)
    always_ff @(posedge clk) begin
        if (cs && wr) begin
            if (be[3]) map[idx][15:8] <= din[31:24];
            if (be[2]) map[idx][7:0]  <= din[23:16];
        end
    end

    always_comb begin
        dout    = {map[idx], 16'h0};
        dout_oe = cs && rd;
    end

    wire _unused = &{1'b0, be[1:0], din[15:0], 1'b0};
endmodule

`default_nettype wire
