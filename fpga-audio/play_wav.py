"""Play a WAV through the simulated circuit and save what the amplifier hears.

Usage: python3 play_wav.py [recording.wav] [--level 0-255] [--mute]
With no file it makes a short tune. With no level the sound gets quieter in four
steps: almost full, a half, a quarter and an eighth. With --mute the second half
is silent. Only the first 2 seconds are played, because simulating every clock
tick is far slower than real sound. Writes heard.wav.
"""
import argparse
import array
import math
import subprocess
import sys
import wave

SECONDS = 2
STEPS = [255, 128, 64, 32]


def make_tune(path, rate=44100):
    """Four notes, with a different one in each ear to catch swapped channels."""
    samples = array.array("h")
    for left, right in [(262, 523), (330, 659), (392, 784), (523, 1047)]:
        length = int(rate * SECONDS / 4)
        for i in range(length):
            fade = math.sin(math.pi * i / length)  # no clicks between notes
            for pitch in (left, right):
                samples.append(int(12000 * fade * math.sin(2 * math.pi * pitch * i / rate)))
    save(path, samples, rate)


def save(path, samples, rate):
    if sys.byteorder == "big":
        samples = samples[:]
        samples.byteswap()
    with wave.open(path, "wb") as f:
        f.setnchannels(2)
        f.setsampwidth(2)
        f.setframerate(rate)
        f.writeframes(samples.tobytes())


def load(path):
    with wave.open(path, "rb") as f:
        if f.getsampwidth() != 2 or f.getnchannels() > 2:
            sys.exit("Needs a 16-bit WAV. tools/prepare_recordings.py makes them.")
        rate, channels = f.getframerate(), f.getnchannels()
        samples = array.array("h", f.readframes(rate * SECONDS))
    if sys.byteorder == "big":
        samples.byteswap()
    if channels == 1:  # the radio also sends mono to both sides
        samples = array.array("h", [s for s in samples for _ in range(2)])
    return samples, rate


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("wav", nargs="?")
    parser.add_argument("--level", type=int, choices=range(256), metavar="0-255")
    parser.add_argument("--mute", action="store_true")
    args = parser.parse_args()

    path = args.wav or "tune.wav"
    if not args.wav:
        make_tune(path)
    samples, rate = load(path)
    if not samples:
        sys.exit("That WAV has no sound in it.")

    pairs = len(samples) // 2
    expected = array.array("h")
    with open("samples.hex", "w") as f:
        for i in range(pairs):
            left, right = samples[2 * i], samples[2 * i + 1]
            level = STEPS[i * len(STEPS) // pairs] if args.level is None else args.level
            mute = args.mute and i >= pairs // 2
            f.write(f"{left & 0xFFFF:04x}{right & 0xFFFF:04x}{level:02x}{int(mute)}\n")
            expected.append(0 if mute else left * level // 256)  # // rounds down, like the circuit
            expected.append(0 if mute else right * level // 256)

    print(f"Simulating {pairs} pairs of samples, please wait...")
    subprocess.run(["iverilog", "-g2012", "-o", "play_wav.vvp",
                    "play_wav.v", "radio_sound.v", "volume.v", "mute_control.v",
                    "i2s_sender.v", "amp_model.v"], check=True)
    subprocess.run(["vvp", "-n", "play_wav.vvp"], check=True, stdout=subprocess.DEVNULL)

    heard = array.array("h")
    with open("heard.hex") as f:
        for line in f:
            for part in (line[:4], line[4:8]):
                value = int(part, 16)
                heard.append(value - 65536 if value > 32767 else value)
    save("heard.wav", heard, rate)

    if heard != expected:
        sys.exit("FAILED: the amplifier heard something different.")
    print("PASSED: every sample is right. Listen to heard.wav.")


if __name__ == "__main__":
    main()
