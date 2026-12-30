<img src=".github/banner.svg" width="100%" alt="Nak. A radio that plays a parent’s recorded messages to their child. Still being built.">

# Nak, a story radio

*Nak* is short for *anak*, what a Filipino parent calls their child. It is a working name.

After a long day, a parent working abroad may have the energy to call but not to tell a story. This radio holds the stories that calls leave out. The parent records one whenever they have the energy, and the child turns the dial and hears it whenever they want.

The dial has eight moments, such as a story or bedtime. New stories play first, and a long one that was interrupted carries on where it stopped, until the radio is unplugged.

The light is on while there is a message the child has not heard. The heart button says "I heard this one", and the light blinks back. Hearts are saved on the card until a later version can send them to the parent.

Version 1 uses an ESP32-S3 on USB power, a knob, an amplifier with a speaker, a microSD card, a push button and an LED. The [case](case/) is a 3D design with printable parts. The [design system](design-system/README.md) explains the look: two equal circles, one for the voice and one for the hand, joined by a line.

**Status:** the code passes 52 simulated checks and compiles for the ESP32-S3 with Espressif's own tools (board package 3.3.4), using 13% of the program space. It has not run on real parts yet. The case has not been printed, and it uses typical part sizes, so measure your parts first.

## Wiring

Unplug USB before changing any wire.

| Part | Pin on the part | ESP32-S3 |
|---|---|---|
| Knob (seen from the shaft side, pins down) | left pin | GND |
| Knob | middle pin | GPIO 4 |
| Knob | right pin | 3V3 |
| Heart button | one leg | GPIO 5 |
| Heart button | the leg diagonally opposite | GND |
| Light (LED) | long leg, through a 220 to 330 ohm resistor | GPIO 6 |
| Light (LED) | short leg | GND |
| microSD board | 3V3 (or VCC) | 3V3 |
| microSD board | GND | GND |
| microSD board | CS | GPIO 10 |
| microSD board | MOSI (or DI, CMD) | GPIO 11 |
| microSD board | CLK (or SCK) | GPIO 12 |
| microSD board | MISO (or DO, D0) | GPIO 13 |
| Amplifier | VIN | 5V |
| Amplifier | GND | GND |
| Amplifier | BCLK | GPIO 15 |
| Amplifier | LRC | GPIO 16 |
| Amplifier | DIN | GPIO 17 |
| Amplifier | GAIN and SD | leave empty |
| Speaker | both wires | the amplifier's + and - |

- **Never connect the knob to 5V.** The ESP32-S3's pins only accept 3.3V.
- **Always use the resistor with the light.** Without it, too much current flows through the LED and the pin.
- The heart button needs no resistor. The code turns on one inside the chip (`INPUT_PULLUP`) that holds the pin high until the button joins it to GND.
- **Never connect a speaker wire to GND.** The amplifier drives both wires.
- **Avoid GPIO 35, 36 and 37.** This board uses them for its built-in memory.
- The amplifier's SD pin means "shutdown". It has nothing to do with the SD card.
- If the dial runs backwards, swap the knob's two outer wires.

## Recordings

1. Name each one with its moment first, such as `bedtime goodnight.m4a`. The moments, from left to right on the dial, are `morning`, `homework`, `miss you`, `proud`, `story`, `song`, `bedtime` and `surprise`. Several messages can share a moment. New ones play first, then the rest in name order.
2. Install ffmpeg, then run `python tools/prepare_recordings.py recordings ready`.
3. Format the microSD card as FAT32 and copy the files from `ready` onto it, not inside a folder.

## Upload

1. In the Arduino IDE, install the "esp32" board package by Espressif, version 3.0 or newer.
2. Open `story_radio/story_radio.ino` and choose the board **ESP32S3 Dev Module**. Under **Tools**, set PSRAM to **OPI PSRAM** and Flash Size to **16MB**.
3. Upload, then open the Serial Monitor at 115200. It should list how many messages each moment has.
4. If the monitor stays blank on the port marked USB, turn on **Tools > USB CDC On Boot** and upload again, or use the port marked UART or COM.

Connect one part at a time: the card first (the messages appear in the monitor), then the knob ("Tuned to" changes as you turn it), then the amplifier and speaker, then the button and light.

If the amplifier is silent, check that the ESP32-S3's 5V pin really carries 5V, since some low-cost boards ship with it disconnected from USB. Powering the amplifier from 3V3 also works, more quietly.

## How it works

- **I2S** is a three-wire link that carries digital sound: one wire ticks for every bit (BCLK), one marks left or right (LRC), and one carries the samples (DIN).
- **DMA** is hardware that feeds I2S from memory by itself, so sound continues while the code reads the card. `amp.write()` waits when that memory is full, which sets the speed of the main loop.
- **Smoothing** averages the knob's noisy readings.
- **Hysteresis** makes the knob go slightly past a border before the moment changes, so a knob resting on a border does not flicker.
- **Debounce** waits 150 ms for the knob to settle, so sweeping past moments does not start each one. The heart button uses the same idea, with 30 ms.
- **Memory on the card:** `heard.txt` and `hearts.txt` list the messages that were played to the end and the ones that got a heart. Delete both files to start over.

## Choices worth explaining

| Choice | Why | What it costs |
|---|---|---|
| Send silence instead of stopping the sound link | The amplifier would repeat its last scrap of sound | A little power, all the time |
| Keep empty moments on the dial | "Bedtime" stays in the same place as messages come and go | An empty moment plays static |
| Append to `heard.txt` instead of rewriting it | A pulled plug can cut off the last line, not the whole list | The file only grows |
| Keep the place in a long story in memory, not on the card | Saving it while a story plays could make the sound skip | Unplugging loses the place |
| Test with a pretend knob, card and amplifier | Finds logic mistakes in seconds, without hardware | Says nothing about noise, heat or loudness |

## Printing the case

- The files in `case/` need a bed at least 18 cm wide.
- Print the body and cover in deep blue, and the face in sky blue. Print the dial in blue, and change to white at 15.2 mm.
- The body needs one small support, inside the opening for the heart. Trim it so the heart slides freely.
- Have someone qualified check the design before it is used, above all by a child.

## Not in the code yet

The [on-screen version](prototype/index.html) opens in a browser. It tests four ideas that the radio's code does not have: a 3 second pause after each message, a heart that rests when the dial has moved on, a slow pulse when the new message is on another word, and a way to play a message again.

## The sound circuit in Verilog

[fpga-audio](fpga-audio/README.md) is a separate learning project: a circuit that does the ESP32's job of sending sound to the amplifier. It is tested in simulation only, and the radio does not use it.

## Earlier versions

In the first idea, the dial picked a year and played recordings from it. The first case was red, with the heart on the front. A press could slide it, so the heart moved to the top.

## Test without hardware

This runs the real sketch with a pretend knob, card and amplifier (Mac or Linux):

    g++ -std=c++17 -x c++ -Itests/fakes tests/test_radio.cpp -o test_radio && ./test_radio

`.github/workflows/check.yml` runs these tests, compiles for the ESP32-S3 and simulates the Verilog circuit on each push.
