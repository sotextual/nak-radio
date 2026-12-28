// Sends 16-bit stereo sound to the radio's MAX98357A amplifier over I2S.
//
// This does in hardware what amp.write() asks the ESP32's I2S block to do.
// The amplifier reads din when bclk rises, so everything here changes when
// bclk falls. That leaves half a bit of time for the wires to settle.
`timescale 1ns/1ps

module i2s_sender #(
    parameter HALF_BIT = 4  // clk cycles in half a bclk cycle, 2 or more
) (
    input  wire        clk,
    input  wire        reset,

    // A pair of samples is taken on any clk edge where valid and ready are both 1.
    input  wire [15:0] left,
    input  wire [15:0] right,
    input  wire        valid,
    output wire        ready,

    output reg         bclk,     // ticks once per bit
    output reg         lrc,      // 0 = left, 1 = right
    output wire        din,      // the sound, highest bit first
    output reg         underrun  // 1 for one clk when no sample arrived in time
);
    // Divider: makes one tick every HALF_BIT clocks.
    reg [$clog2(HALF_BIT)-1:0] divider;
    wire tick = (divider == HALF_BIT - 1);
    wire bclk_falls = tick && bclk;

    always @(posedge clk) begin
        if (reset) begin
            divider <= 0;
            bclk    <= 0;
        end else if (tick) begin
            divider <= 0;
            bclk    <= !bclk;
        end else begin
            divider <= divider + 1;
        end
    end

    // Position in the 32-bit frame: 0-15 are the left sample, 16-31 the right.
    reg  [4:0] bit_index;
    wire [4:0] next_index  = bit_index + 5'd1;  // 31 wraps around to 0
    wire       frame_starts = bclk_falls && (next_index == 0);

    always @(posedge clk) begin
        if (reset) begin
            bit_index <= 30;
            lrc       <= 1;
        end else if (bclk_falls) begin
            bit_index <= next_index;
            // I2S rule: lrc switches one bit before the new sample starts.
            lrc <= (next_index >= 15) && (next_index != 31);
        end
    end

    // One waiting pair of samples, so the sender never pauses between frames.
    reg [31:0] waiting;
    reg        waiting_full;
    assign ready = !waiting_full;

    always @(posedge clk) begin
        if (reset)
            waiting_full <= 0;
        else if (valid && ready) begin
            waiting      <= {left, right};
            waiting_full <= 1;
        end else if (frame_starts)
            waiting_full <= 0;
    end

    // Shift register: loads a pair, then slides one bit out at a time.
    reg [31:0] shift;
    assign din = shift[31];

    always @(posedge clk) begin
        underrun <= 0;
        if (reset)
            shift <= 0;
        else if (frame_starts) begin
            shift    <= waiting_full ? waiting : 32'd0;  // silence if nothing waits
            underrun <= !waiting_full;
        end else if (bclk_falls)
            shift <= {shift[30:0], 1'b0};
    end
endmodule
