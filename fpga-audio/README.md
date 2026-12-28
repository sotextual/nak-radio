# Radio sound in Verilog

A small project for learning Verilog, the language used to design circuits for FPGAs (chips whose wiring you choose yourself). It follows one job from the Nak radio down to the hardware.

In the radio, the ESP32's built-in I2S hardware sends sound to the MAX98357A amplifier when the code calls `amp.write()`. This is a circuit that does the same job, with volume and mute controls in front.

**Status:** it works in simulation. It has not run on a real FPGA or a real amplifier, and the radio does not use it.

## Run it

On a Mac with [Homebrew](https://brew.sh):

```
brew install icarus-verilog
make test
```

Icarus Verilog is a free simulator: it runs a circuit on your computer, so no board is needed. `make test` should end with `PASSED`.

| Command | What it does |
|---|---|
| `make test` | Sends 1,000 pairs of samples to a pretend amplifier and checks every bit, at three clock speeds |
| `make wav` | Plays a tune that gets quieter in four steps, checks every sample, and saves what the amplifier hears as `heard.wav` (about 30 seconds) |
| `make wav FILE=story.wav LEVEL=102` | Plays the first 2 seconds of your own 16-bit WAV at one volume, here about 40% |
| `make wave` | Records every wire to `i2s.vcd`. Open it in [Surfer](https://app.surfer-project.org/), a waveform viewer that runs in the browser |
| `make mute` | Checks the mute control with every possible sample |
| `make wav MUTE=1` | Plays the tune with the second half muted |
| `make volume` | Checks the volume control with 10,006 samples and levels |

## How Verilog differs from Arduino code

Arduino code is a list of steps. Verilog describes parts that all exist at once.

- A **clock** is a wire that flips between 0 and 1 at a steady speed.
- A **register** (`reg`) holds a value and updates it when the clock rises.
- `always @(posedge clk)` means "each time the clock rises, do this". There are four of these blocks in `i2s_sender.v`, and they all run at the same moment.
- `<=` means "take this value at the clock edge". Every register reads the old values first, then they all change together. So `a <= b; b <= a;` swaps them.
- `assign` is a permanent wire connection, not a step.

## What goes down the wires

![One frame of sound on the three wires](waveform.png)

This is one frame from the simulation: one left sample and one right sample.

- **bclk** ticks once per bit. The amplifier reads `din` each time bclk rises.
- **lrc** says which side is playing: 0 for left, 1 for right.
- **din** carries the sample, highest bit first.

Two details matter most:

1. **lrc switches one bit early.** That is the I2S rule. If you miss it, every sample is shifted by one bit and the sound is badly distorted.
2. **din changes when bclk falls, not when it rises.** The amplifier needs din steady for 10 ns before and after bclk rises. Changing it half a bit earlier gives about 354 ns.

The speed follows from the sound: 44,100 frames a second x 32 bits = 1,411,200 bits a second.

## How the circuit is built

`radio_sound.v` joins everything together:

```
samples and level -> volume -> mute -> i2s_sender -> amplifier
```

It holds no logic of its own. It only names the parts and says which wire goes where, like a wiring table. Left and right each get their own copy of the volume and mute controls, and all of them work at the same time.

`i2s_sender.v` has four parts:

1. **Divider.** Counts clock ticks and flips bclk every `HALF_BIT` of them. With `HALF_BIT` at 4, the clock must be 1,411,200 x 8 = 11.2896 MHz.
2. **Bit counter.** Tracks the position in the frame, from 0 to 31, and sets lrc.
3. **Waiting register.** Holds the next pair of samples, so there is no gap between frames. `ready` is 1 when it is empty. The sender takes a pair when `valid` and `ready` are both 1. This is the hardware version of `amp.write()` waiting when its memory is full.
4. **Shift register.** Loads 32 bits, then slides one out per bclk.

If no sample arrives in time, the circuit sends silence and raises `underrun` for one clock.

## How it is tested

`amp_model.v` pretends to be the amplifier. It sees only the three wires, rebuilds the samples from them, and checks the timing limits in the [MAX98357A datasheet](https://www.analog.com/media/en/knowledge-bundles/max98357a-max98357b.md). `test_i2s.v` compares what it heard with what was sent. It also checks the frame rate, silence when samples stop, and a reset in the middle of a frame.

## The volume control

`volume.v` turns the sound down. The radio does this in software with `sample * VOLUME_PERCENT / 100`. It sits before the sender, so each sample is already quieter when the sender stores it.

The circuit computes `out = in * level / 256`. A level of 128 is half volume, and 102 is about the radio's 40%. It has no clock: it is only wires and a multiplier, so `out` follows `in` after a tiny delay.

**The inputs**

```verilog
input  wire signed [15:0] in,
input  wire        [7:0]  level,
```

`in` is like an `int16_t`: it can be negative, because a speaker moves both ways. `level` is like a `uint8_t`, from 0 to 255.

**Line 1: make level safe to multiply**

```verilog
wire signed [8:0] signed_level = {1'b0, level};
```

`{ }` joins wires together, and `1'b0` is a single 0 bit. So this puts a 0 in front of level, making it 9 bits. In a signed number the top bit means "negative". Without the extra 0, a level of 128 would be read as -128.

`signed` matters too. If either side of a Verilog multiply is unsigned, both are treated as unsigned, and a sample of -1000 would be read as 64536.

**Line 2: multiply**

```verilog
wire signed [24:0] product = in * signed_level;
```

A 16-bit number times a 9-bit number can need 16 + 9 = 25 bits. In Arduino code you would use an `int32_t` for the same reason. In Verilog you choose the exact width.

**Line 3: divide by 256**

```verilog
assign out = product[23:8];
```

This keeps wires 23 down to 8 and ignores the lowest 8. In decimal, dropping the last two digits divides by 100. In binary, dropping the last eight divides by 256. It costs nothing, because no circuit is needed to ignore a wire. Bit 24 can be ignored because level is always under 256, so the result always fits in 16 bits.

**Try one by hand.** With `in = 1000` and `level = 128`, the product is 128,000, and 128,000 / 256 = 500. Half volume.

**What each piece prevents**

| Without it | What goes wrong |
|---|---|
| The extra 0 | Levels from 128 up count as negative, so the sound is flipped |
| `signed` | Negative samples turn into large positive ones |
| 25 bits for the product | The top bits are lost, so even 1000 at half volume comes out wrong |

## The mute control

`mute_control.v` has one line of logic:

```verilog
assign out = mute ? 0 : in;
```

Read it as "if mute is on, send 0, otherwise send the sound". The `? :` shortcut is the same as in Arduino code.

The difference is what it becomes. In Arduino code, this line runs when the program reaches it. Here it is a **multiplexer**, a switch made of gates that is always connected: `mute` picks which of two inputs reaches `out`.

Sending 0 keeps bclk and lrc running, so the amplifier stays in step and the sound comes back at once when mute turns off. Switching straight to 0 can make a small click, which a real product would avoid by fading out quickly.

## Moving to a real board

- **Clock.** Boards come with clocks such as 12 or 27 MHz, which don't divide evenly to 11.2896 MHz. A PLL, a block in the FPGA that makes new clock speeds, gets close.
- **Pins.** A short file says which FPGA pin goes to which wire.
- **Sound source.** The first test can be a tone made inside the FPGA. Later, the ESP32 could send it samples over SPI.

The circuit is small. Yosys, a free tool that turns Verilog into FPGA parts, fits all of it in 52 lookup tables, 75 registers and 2 built-in multipliers on a Lattice iCE40 UltraPlus.
