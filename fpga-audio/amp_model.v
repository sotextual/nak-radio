// Test only. Pretends to be the MAX98357A: listens to the three wires, rebuilds
// the samples, and complains if the timing breaks the datasheet's limits.
`timescale 1ns/1ps
module amp_model (
    input  wire        bclk, lrc, din,
    output reg  [15:0] left, right,
    output reg         got_frame  // flips each time a full left + right pair arrives
);
    integer errors = 0;
    integer bits = 0;
    reg [15:0] word = 0;
    reg last_lrc = 0;
    reg in_sync = 0;     // becomes 1 at the first left sample
    realtime rose = 0, fell = 0, data_changed = 0;

    initial got_frame = 0;

    task fail(input [8*40-1:0] why);
        begin
            errors = errors + 1;
            if (errors <= 5) $display("  FAIL at %0t: %0s", $realtime, why);
        end
    endtask

    always @(posedge bclk) begin
        if ($realtime - data_changed < 10) fail("din or lrc set up under 10 ns");
        if (fell > 0 && $realtime - fell < 15) fail("bclk low for under 15 ns");
        rose = $realtime;

        // The bit that arrives as lrc switches is still the last bit of the old word.
        word = {word[14:0], din};
        bits = bits + 1;
        if (lrc != last_lrc) begin
            if (in_sync && bits != 16) fail("a sample was not 16 bits long");
            if (in_sync && lrc) left = word;
            if (in_sync && !lrc) begin
                right = word;
                got_frame = !got_frame;
            end
            if (!lrc) in_sync = 1;
            bits = 0;
        end
        last_lrc = lrc;
    end

    always @(negedge bclk) begin
        if (rose > 0 && $realtime - rose < 15) fail("bclk high for under 15 ns");
        fell = $realtime;
    end

    always @(din or lrc) begin
        if (rose > 0 && $realtime - rose < 10) fail("din or lrc held under 10 ns");
        data_changed = $realtime;
    end
endmodule
