// Turns the sound down: out = in * level / 256, rounded down.
//
// The radio does this in software: sample * VOLUME_PERCENT / 100. Dividing by
// 100 takes a lot of hardware, but dividing by 256 is free, because it only
// means picking different wires. 40% is about level = 102.
`timescale 1ns/1ps

module volume (
    input  wire signed [15:0] in,
    input  wire        [7:0]  level,  // 0 is silent, 255 is almost full volume
    output wire signed [15:0] out
);
    // The added 0 keeps level positive once it is treated as signed.
    wire signed [8:0]  signed_level = {1'b0, level};
    wire signed [24:0] product = in * signed_level;  // 16 + 9 bits always fits

    assign out = product[23:8];  // drop the low 8 bits: divide by 256
endmodule
