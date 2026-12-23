// dn3500_sysregs.sv - the Apollo DN3500's own registers in the I/O block
// and its interrupt priority: the CPU status and control registers, the
// cache control/status register, the latch-page-on-parity-error
// register, the master request register and the selective clear
// locations (doc/dn3500.md).
//
// Sources: the Engineering Handbook's DN3000 chapter (002398-04 p. 12-8:
// the status and control registers' bits; p. 12-27: the parity page
// register), the 1991 Handbook addendum (019411-A00 p. 1: the selective
// clear locations), the Technical Reference (008778-03 p. 2-14: the
// master request register; p. 3-3/3-4: the level-7 parity interrupt) and
// the DN3500 boot PROM (MD7C rev 8.00), which settles where the DN3500
// differs from the DN3000. What none of them settles is listed in
// doc/dn3500.md "Unverified".
//
// THE PORT. One access per strobe (`rd`/`wr`, one clock), after
// dn3500_decode: `dev` and `idx` are the decode's, and the data are on
// the 68030's lanes after its dynamic bus sizing -- the 16-bit registers
// on D31..16 (`be[3]` = D31..24, the even byte), the 8-bit ones on
// D31..24. `dout` is combinational; `dout_oe` says this block is
// answering a read.
//
// STATUS (0x10000, read; EH p. 12-8):
//   15 1 (unverified: MAME's DN3500)  14 0
//   13 mto  AT memory-space timeout    12 uto  coprocessor bus timeout
//   11 dto  AT DMA timeout             10 pdm  parity error during DMA
//    9 pio  AT I/O parity (IO_CH_CK)    8 cto  CPU timeout (no memory)
//  7:4 pe3:pe0 parity error, by byte (pe3 = D31..24)
//    3 0    the DN3000's ip (the 8259s' INT) is not here on the DN3500:
//           MAME has it "DN3000 only", and SR10.4's AEGIS treats a set bit 3
//           as a hardware error (doc/dn3500.md, the status register)
//    2 fp   floating-point owner trap
//    1 iot  AT I/O-cycle timeout
//    0 nm   1 = normal mode, 0 = service mode (the switch)
// Bits 13:4 and 2:1 latch their events; any write to the register clears
// them ("To clear bus timeouts or parity conditions from status
// register, write to the status register", EH p. 12-8), whichever byte:
// the PROM's misaligned clear at 0x10001 (PROM 0x7440) arrives as two
// byte writes.
//
// CONTROL (0x10100, write; EH p. 12-8):
//  15:8 LEDs, 1 = off   7:4 stored (EH: force parity per byte)
//     3 force bad parity on every byte written (the DN3500 PROM's use,
//       PROM 0x744e)   2 FP owner trap enable   1 reset on-board devices
//     0 NME: the level-7 parity interrupt enable
// Reads return the last value written (unverified).
//
// LEVEL 7 is a parity error (pe, pio or pdm latched) while NME is set
// (EH p. 12-8: "Non-maskable interrupts must be enabled to receive parity
// errors"; PROM 0x746c). LEVEL 6 is the interrupt controllers' INT
// (unverified: doc/dn3500.md "Interrupts").
//
// SELECTIVE CLEARS (0x16400 + 2*idx, write): idx 0 everything, 2 the FPU
// trap, 3 the parity flags and the page latch, 4 the bus error status
// (mto, uto, dto, cto, iot), 5 the graphics trap (`clr_gtrap`, the
// display's). Which bits each clears is inferred from the names.
//
// PARITY PAGE (0x11300, read): PA 25:10 of the first parity error since
// the parity flags were last clear (EH p. 12-27 gives 14 bits for the
// DN3000's 24-bit space; the DN3500's 26 bits need 16: unverified).
//
// SPDX-License-Identifier: GPL-2.0-or-later

`default_nettype none

module dn3500_sysregs #(
    parameter logic       STATUS15 = 1'b1,     // status bit 15 (unverified)
    parameter logic [7:0] CACHE_RD = 8'hFF     // what 0x10200 reads (unverified)
) (
    input  var logic        clk,
    input  var logic        rst,

    // ---- the CPU port ----------------------------------------------------
    input  var logic        cs,
    input  var logic        rd,
    input  var logic        wr,
    input  var logic [4:0]  dev,
    input  var logic [9:0]  idx,
    input  var logic [3:0]  be,
    input  var logic [31:0] din,
    output var logic [31:0] dout,
    output var logic        dout_oe,

    // ---- the board -------------------------------------------------------
    input  var logic        normal_mode,  // the mode switch: 1 = normal
    input  var logic        pic_int,      // the master 8259A's INT
    // events, one clock each
    input  var logic        ev_cto,       // CPU timeout: nothing answered
    input  var logic        ev_iot,       // AT I/O-cycle timeout
    input  var logic        ev_mto,       // AT memory-space timeout
    input  var logic        ev_dto,       // AT DMA timeout
    input  var logic        ev_uto,       // coprocessor bus timeout
    input  var logic        ev_fpt,       // FP owner trap
    input  var logic        perr,         // a read found bad parity
    input  var logic [3:0]  perr_lanes,   // which bytes (3 = D31..24)
    input  var logic [15:0] perr_ppn,     // PA 25:10 of the read
    input  var logic        perr_dma,     // ...and it was a DMA cycle
    input  var logic        perr_io,      // IO_CH_CK from the AT bus

    output var logic [7:0]  leds,         // control 15:8 as written (1 = off)
    output var logic        force_parity, // control bit 3
    output var logic        fp_trap_en,   // control bit 2
    output var logic        reset_devs,   // control bit 1
    output var logic        nme,          // control bit 0
    output var logic [7:0]  mreq,         // the master request register
    output var logic        clr_gtrap,    // one clock: the graphics trap clear
    output var logic        nmi,          // level 7 is asserted
    output var logic [2:0]  ipl
);
    localparam logic [4:0] DEV_STATUS = dn3500_decode_pkg::DEV_STATUS;
    localparam logic [4:0] DEV_CTRL   = dn3500_decode_pkg::DEV_CTRL;
    localparam logic [4:0] DEV_CACHE  = dn3500_decode_pkg::DEV_CACHE;
    localparam logic [4:0] DEV_PARPPN = dn3500_decode_pkg::DEV_PARPPN;
    localparam logic [4:0] DEV_MREQ   = dn3500_decode_pkg::DEV_MREQ;
    localparam logic [4:0] DEV_SELCLR = dn3500_decode_pkg::DEV_SELCLR;

    logic [15:0] ctl_q;
    logic        mto, uto, dto, pdm, pio, cto, fpt, iot;
    logic [3:0]  pe;
    logic [15:0] ppn_q;
    logic [7:0]  mreq_q;

    wire w_status = cs && wr && dev == DEV_STATUS;
    wire w_sel    = cs && wr && dev == DEV_SELCLR;
    wire clr_all  = w_status || (w_sel && idx == 10'd0);
    wire clr_fpt  = clr_all  || (w_sel && idx == 10'd2);
    wire clr_par  = clr_all  || (w_sel && idx == 10'd3);
    wire clr_bus  = clr_all  || (w_sel && idx == 10'd4);
    assign clr_gtrap = w_sel && (idx == 10'd0 || idx == 10'd5);

    wire par_any = |pe || pio || pdm;

    always_ff @(posedge clk) begin
        if (rst) begin
            ctl_q  <= 16'h0;
            mto <= 1'b0; uto <= 1'b0; dto <= 1'b0; pdm <= 1'b0;
            pio <= 1'b0; cto <= 1'b0; fpt <= 1'b0; iot <= 1'b0;
            pe     <= 4'h0;
            ppn_q  <= 16'h0;
            mreq_q <= 8'h0;
        end else begin
            // the control register, a byte at a time
            if (cs && wr && dev == DEV_CTRL) begin
                if (be[3]) ctl_q[15:8] <= din[31:24];
                if (be[2]) ctl_q[7:0]  <= din[23:16];
            end
            if (cs && wr && dev == DEV_MREQ && be[3]) mreq_q <= din[31:24];

            // status: a clear, then this clock's events on top of it
            if (clr_bus) begin
                mto <= 1'b0; uto <= 1'b0; dto <= 1'b0; cto <= 1'b0; iot <= 1'b0;
            end
            if (clr_fpt) fpt <= 1'b0;
            if (clr_par) begin
                pe <= 4'h0; pio <= 1'b0; pdm <= 1'b0;
            end
            if (ev_mto) mto <= 1'b1;
            if (ev_uto) uto <= 1'b1;
            if (ev_dto) dto <= 1'b1;
            if (ev_cto) cto <= 1'b1;
            if (ev_iot) iot <= 1'b1;
            if (ev_fpt) fpt <= 1'b1;
            if (perr) begin
                if (perr_dma) pdm <= 1'b1;
                else          pe  <= (clr_par ? 4'h0 : pe) | perr_lanes;
            end
            if (perr_io) pio <= 1'b1;
            // the page of the first error since the flags were clear
            if (perr && (!par_any || clr_par)) ppn_q <= perr_ppn;
        end
    end

    wire [15:0] status = {STATUS15, 1'b0, mto, uto, dto, pdm, pio, cto,
                          pe, 1'b0, fpt, iot, normal_mode};

    always_comb begin
        dout    = 32'h0;
        dout_oe = 1'b0;
        if (cs && rd) begin
            unique case (dev)
                DEV_STATUS: begin dout = {status, 16'h0};       dout_oe = 1'b1; end
                DEV_CTRL:   begin dout = {ctl_q, 16'h0};        dout_oe = 1'b1; end
                DEV_CACHE:  begin dout = {CACHE_RD, 24'h0};     dout_oe = 1'b1; end
                DEV_PARPPN: begin dout = {ppn_q, 16'h0};        dout_oe = 1'b1; end
                DEV_MREQ:   begin dout = {mreq_q, 24'h0};       dout_oe = 1'b1; end
                DEV_SELCLR: begin dout = 32'h0;                 dout_oe = 1'b1; end
                default:    begin dout = 32'h0;                 dout_oe = 1'b0; end
            endcase
        end
    end

    assign leds         = ctl_q[15:8];
    assign force_parity = ctl_q[3];
    assign fp_trap_en   = ctl_q[2];
    assign reset_devs   = ctl_q[1];
    assign nme          = ctl_q[0];
    assign mreq         = mreq_q;
    assign nmi          = nme && par_any;
    assign ipl          = nmi ? 3'd7 : pic_int ? 3'd6 : 3'd0;

    wire _unused = &{1'b0, idx[9:3], be[1:0], din[15:0], ctl_q[7:4], 1'b0};
endmodule

`default_nettype wire
