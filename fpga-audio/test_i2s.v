// Checks i2s_sender against the pretend amplifier. Run with: make test
`timescale 1ns/1ps
module test_i2s;
    parameter HALF_BIT = 4;
    localparam FRAMES = 1000;
    localparam CLKS_PER_FRAME = 32 * 2 * HALF_BIT;  // 32 bits per frame

    reg clk = 0, reset = 1, valid = 0;
    reg [15:0] left = 0, right = 0;
    wire ready, bclk, lrc, din, underrun, got_frame;
    wire [15:0] heard_left, heard_right;

    // Run clk at exactly 44,100 frames a second: 11.2896 MHz when HALF_BIT is 4.
    always #(1.0e9 / 44100 / CLKS_PER_FRAME / 2) clk = !clk;

    i2s_sender #(.HALF_BIT(HALF_BIT)) sender (
        .clk(clk), .reset(reset), .left(left), .right(right), .valid(valid),
        .ready(ready), .bclk(bclk), .lrc(lrc), .din(din), .underrun(underrun));
    amp_model amp (.bclk(bclk), .lrc(lrc), .din(din),
        .left(heard_left), .right(heard_right), .got_frame(got_frame));

    reg [31:0] sent [0:FRAMES-1];
    integer i, n, heard = 0, underruns = 0, silent = 0, checks = 0, failures = 0;
    reg expect_silence = 0;
    realtime last_frame = 0, period;

    task check(input ok, input [8*48-1:0] what);
        begin
            checks = checks + 1;
            if (!ok) begin
                failures = failures + 1;
                if (failures <= 10) $display("  FAIL at %0t: %0s", $realtime, what);
            end
        end
    endtask

    always @(posedge clk) if (!reset && underrun) underruns = underruns + 1;

    // Every frame the amplifier hears must be the next one we sent.
    always @(got_frame) if ($realtime > 0) begin
        if (expect_silence) begin
            silent = silent + 1;
            check({heard_left, heard_right} === 32'd0, "gap was not silent");
        end else begin
            check({heard_left, heard_right} === sent[heard], "samples do not match");
            heard = heard + 1;
        end
        if (last_frame > 0) begin
            period = $realtime - last_frame;
            check(period > 22674 && period < 22678, "frame rate is not 44,100 Hz");
        end
        last_frame = $realtime;
    end

    // Offer one pair and hold it until the sender takes it.
    task send(input [31:0] pair);
        begin
            @(negedge clk);
            {left, right} = pair;
            valid = 1;
            while (!ready) @(negedge clk);
            @(negedge clk);
            valid = 0;
            {left, right} = 32'hDEADBEEF;  // must not leak into the sound
        end
    endtask

    initial begin
        if ($test$plusargs("wave")) begin
            $dumpfile("i2s.vcd");
            $dumpvars(0, test_i2s);
        end
        // Easy patterns first, then the extremes, then random samples.
        sent[0] = 32'hA5C3_0F96;
        sent[1] = 32'h8000_7FFF;  // lowest and highest possible values
        sent[2] = 32'h7FFF_8000;
        sent[3] = 32'h0001_FFFF;  // 1 and -1
        sent[4] = 32'hFFFF_0000;
        for (i = 5; i < FRAMES; i = i + 1) sent[i] = $random;

        repeat (4) @(negedge clk);
        reset = 0;
        for (n = 0; n < FRAMES; n = n + 1) send(sent[n]);
        wait (heard == FRAMES);
        $display("1. %0d frames arrived in order", heard);
        check(underruns == 0, "underrun while samples were waiting");

        // Stop sending: the amplifier should get silence, not noise.
        expect_silence = 1;
        repeat (4) @(got_frame);
        check(underruns >= 4, "underrun was not reported");
        $display("2. %0d empty frames were silent", silent);

        // Reset in the middle of a frame, then start again.
        repeat (CLKS_PER_FRAME / 2 + 7) @(negedge clk);
        reset = 1;
        repeat (4) @(negedge clk);
        check(ready && !bclk, "reset did not clear the sender");
        amp.in_sync = 0;  // the cut-off frame doesn't count
        expect_silence = 0;
        heard = 0;
        last_frame = 0;
        reset = 0;
        for (n = 0; n < 5; n = n + 1) send(sent[n]);
        wait (heard == 5);
        $display("3. sound came back after a reset in the middle of a frame");

        failures = failures + amp.errors;
        if (failures) begin
            $display("FAILED: %0d problems", failures);
            $fatal;
        end
        $display("PASSED: %0d checks, and every bclk edge met the datasheet timing", checks);
        $finish;
    end

    initial begin
        #50_000_000 $display("FAILED: the test got stuck");
        $fatal;
    end
endmodule
