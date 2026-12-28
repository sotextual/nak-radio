// Sends silence when mute is 1. Otherwise, sends the sound through.
`timescale 1ns/1ps

module mute_control (
    input  wire signed [15:0] in,
    input  wire               mute,
    output wire signed [15:0] out
);
    // A multiplexer: mute picks which of two inputs reaches out.
    assign out = mute ? 0 : in;
endmodule
