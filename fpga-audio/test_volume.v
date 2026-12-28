// Checks volume.v. Run with: make volume
`timescale 1ns/1ps
module test_volume;
    reg signed [15:0] in;
    reg [7:0] level;
    wire signed [15:0] out;
    integer i, exact, want, failures = 0;

    volume dut (.in(in), .level(level), .out(out));

    task try_it(input signed [15:0] sample, input [7:0] amount);
        begin
            in = sample;
            level = amount;
            #1;
            exact = in * $signed({24'd0, level});
            want = (exact - (((exact % 256) + 256) % 256)) / 256;  // round down
            if (out !== want) begin
                failures = failures + 1;
                if (failures <= 5)
                    $display("  in=%0d level=%0d: got %0d, want %0d", in, level, out, want);
            end
        end
    endtask

    initial begin
        try_it(1000, 128);
        try_it(-1000, 128);
        try_it(-1, 1);
        try_it(32767, 255);
        try_it(-32768, 255);
        try_it(-32768, 0);
        for (i = 0; i < 10000; i = i + 1) try_it($random, $random);
        if (failures) $display("NOT YET: %0d of 10006 tries were wrong", failures);
        else $display("PASSED: the volume control works");
        if (failures) $fatal;
        $finish;
    end
endmodule
