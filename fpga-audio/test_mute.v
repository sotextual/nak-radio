// Checks mute_control.v. Run with: make mute
`timescale 1ns/1ps
module test_mute;
    reg signed [15:0] in;
    reg mute;
    wire signed [15:0] out;
    integer i, wrong_on = 0, wrong_off = 0;

    mute_control dut (.in(in), .mute(mute), .out(out));

    initial begin
        // Try every possible sample, with mute on and off.
        for (i = -32768; i <= 32767; i = i + 1) begin
            in = i;
            mute = 1;
            #1 if (out !== 0) wrong_on = wrong_on + 1;
            mute = 0;
            #1 if (out !== in) wrong_off = wrong_off + 1;
        end
        if (wrong_on) $display("NOT YET: with mute on, %0d samples were not silent", wrong_on);
        if (wrong_off) $display("NOT YET: with mute off, %0d samples were changed", wrong_off);
        if (wrong_on || wrong_off) $fatal;
        $display("PASSED: the mute control works");
        $finish;
    end
endmodule
