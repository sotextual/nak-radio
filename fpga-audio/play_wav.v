// Test only. Sends samples.hex through radio_sound and writes down what the
// pretend amplifier hears in heard.hex. play_wav.py runs this for you.
`timescale 1ns/1ps
module play_wav;
    reg clk = 0, reset = 1, valid = 0;
    reg [43:0] line = 0;  // left, right, level, mute
    wire ready, bclk, lrc, din, underrun, got_frame;
    wire [15:0] left, right;
    integer in_file, out_file, sent = 0, heard = 0;
    reg done = 0;

    always #88.577 clk = !clk;  // 5.6448 MHz, 128 x 44,100: fewer clocks, faster test

    radio_sound #(.HALF_BIT(2)) sound (
        .clk(clk), .reset(reset), .left(line[43:28]), .right(line[27:12]),
        .level(line[11:4]), .mute(line[0]), .valid(valid),
        .ready(ready), .bclk(bclk), .lrc(lrc), .din(din), .underrun(underrun));
    amp_model amp (.bclk(bclk), .lrc(lrc), .din(din),
        .left(left), .right(right), .got_frame(got_frame));

    always @(got_frame) if ($realtime > 0 && !(done && heard == sent)) begin
        $fdisplay(out_file, "%h%h", left, right);
        heard = heard + 1;
    end

    initial begin
        in_file = $fopen("samples.hex", "r");
        out_file = $fopen("heard.hex", "w");
        repeat (4) @(negedge clk);
        reset = 0;
        while ($fscanf(in_file, "%h", line) == 1) begin
            sent = sent + 1;
            valid = 1;
            while (!ready) @(negedge clk);
            @(negedge clk);
            valid = 0;
        end
        done = 1;
        wait (heard == sent);
        $fclose(out_file);
        if (amp.errors) $fatal;
        $finish;
    end
endmodule
