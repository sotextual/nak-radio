// The whole circuit: samples go through the volume and mute controls, then to the amplifier.
`timescale 1ns/1ps

module radio_sound #(
    parameter HALF_BIT = 4
) (
    input  wire        clk,
    input  wire        reset,
    input  wire [15:0] left,
    input  wire [15:0] right,
    input  wire [7:0]  level,  // this and mute can change at any time
    input  wire        mute,   // 1 for silence
    input  wire        valid,
    output wire        ready,
    output wire        bclk,
    output wire        lrc,
    output wire        din,
    output wire        underrun
);
    wire [15:0] quiet_left, quiet_right;  // after the volume control
    wire [15:0] final_left, final_right;  // after the mute control

    // Two copies of the same circuit, one per side, both working at once.
    volume left_volume  (.in(left),  .level(level), .out(quiet_left));
    volume right_volume (.in(right), .level(level), .out(quiet_right));

    mute_control left_mute  (.in(quiet_left),  .mute(mute), .out(final_left));
    mute_control right_mute (.in(quiet_right), .mute(mute), .out(final_right));

    i2s_sender #(.HALF_BIT(HALF_BIT)) sender (
        .clk(clk), .reset(reset),
        .left(final_left), .right(final_right), .valid(valid), .ready(ready),
        .bclk(bclk), .lrc(lrc), .din(din), .underrun(underrun));
endmodule
