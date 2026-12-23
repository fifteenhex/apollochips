// dn3500_nodeid.sv - the DN3500's network ID PROM at 0x11200: sixteen
// bytes on the even addresses, the node ID in bytes 1-3 (byte 0 zero)
// and byte 15 the 8-bit sum of bytes 0-14 (doc/dn3500.md).
//
// Sources: the DN3500 boot PROM, which reads bytes 0-3 with MOVEP.L
// (PROM 0x6466), requires byte 15 to equal the sum of bytes 0-14 (PROM
// 0x6460-0x648a, 0x8218) and takes the ID from bytes 1-3 with byte 0
// zero (PROM 0x3f48-0x3f80). The DN3000 kept the same bytes on its ring
// board (Engineering Handbook p. 12-29: Node_ID3..0, then
// Node_ID_CHECKSUM). What bytes 4-14 hold is unverified (0 here).
//
// The part is a factory-programmed PROM. Here it is sixteen registers
// that reset to NODE_ID's image and that a host may load a byte at a
// time (`h_we`), as a board's own PROM would be programmed; the host is
// responsible for the checksum of what it loads.
//
// An 8-bit port after dn3500_decode: `idx` is A4..1, the byte is on
// D31..24, `dout` is combinational.
//
// SPDX-License-Identifier: GPL-2.0-or-later

`default_nettype none

module dn3500_nodeid #(
    parameter logic [23:0] NODE_ID = 24'h012345
) (
    input  var logic        clk,
    input  var logic        rst,

    input  var logic        cs,
    input  var logic        rd,
    input  var logic [3:0]  idx,
    output var logic [31:0] dout,
    output var logic        dout_oe,

    input  var logic        h_we,
    input  var logic [3:0]  h_idx,
    input  var logic [7:0]  h_data
);
    localparam logic [7:0] SUM = NODE_ID[23:16] + NODE_ID[15:8] + NODE_ID[7:0];

    logic [7:0] b [16];

    always_ff @(posedge clk) begin
        if (rst) begin
            for (int i = 0; i < 16; i++) b[i] <= 8'h00;
            b[1]  <= NODE_ID[23:16];
            b[2]  <= NODE_ID[15:8];
            b[3]  <= NODE_ID[7:0];
            b[15] <= SUM;
        end else if (h_we)
            b[h_idx] <= h_data;
    end

    assign dout    = {b[idx], 24'h0};
    assign dout_oe = cs && rd;
endmodule

`default_nettype wire
