"""Convert voice messages into WAV files the radio can play.

Name each recording with its moment first, such as "bedtime goodnight.m4a".
The moments are: morning, homework, miss you, proud, story, song, bedtime, surprise.
Usage: python prepare_recordings.py <folder with recordings> <output folder>
Needs ffmpeg installed.
"""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

AUDIO = {".m4a", ".mp3", ".opus", ".ogg", ".aac", ".wav", ".amr", ".mp4", ".flac"}
# The same names, in the same order, as kMoments in story_radio/stations.h.
MOMENTS = ["morning", "homework", "miss you", "proud", "story", "song", "bedtime", "surprise"]
STARTS_WITH_MOMENT = re.compile(rf"({'|'.join(MOMENTS)})(?![a-z])", re.IGNORECASE)


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    source, target = Path(sys.argv[1]), Path(sys.argv[2])
    if not source.is_dir():
        sys.exit(f"Folder not found: {source}")
    if source.resolve() == target.resolve():
        sys.exit("Use a different output folder, so your originals stay untouched.")
    target.mkdir(parents=True, exist_ok=True)

    written = set()
    failed = False
    for path in sorted(source.iterdir()):
        if path.suffix.lower() not in AUDIO:
            continue
        if not STARTS_WITH_MOMENT.match(path.stem):
            print(f"Skipped {path.name}: start its name with one of: {', '.join(MOMENTS)}")
            continue
        out = target / f"{path.stem}.wav"
        if out in written:
            print(f"Skipped {path.name}: another recording has the same name")
            continue
        # Stage on the destination filesystem so a failed encode leaves no partial WAV.
        with tempfile.TemporaryDirectory(dir=target) as staging:
            encoded = Path(staging) / "recording.wav"
            # loudnorm evens out quiet and loud recordings; -ac 1 makes them mono.
            result = subprocess.run(
                ["ffmpeg", "-nostdin", "-loglevel", "error", "-i", str(path), "-vn",
                 "-af", "loudnorm=I=-16:TP=-1.5", "-ac", "1", "-ar", "44100",
                 "-c:a", "pcm_s16le", str(encoded)])
            if result.returncode:
                failed = True
                print(f"Failed: {path.name}")
                continue
            encoded.replace(out)
        written.add(out)
        print(f"Ready: {out.name}")
    print(f"{len(written)} recording(s) ready in {target}")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
