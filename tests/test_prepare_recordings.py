"""Exercise the converter's file handling without ffmpeg or personal recordings."""
import contextlib
import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from tools import prepare_recordings


class ConversionTests(unittest.TestCase):
    def test_only_successful_conversions_replace_the_ready_file(self):
        for previous, status in ((True, 1), (False, 1), (True, 0)):
            with self.subTest(previous=previous, status=status), tempfile.TemporaryDirectory() as tmp:
                source = Path(tmp, "originals")
                source.mkdir()
                original = source / "story one.m4a"
                original.write_bytes(b"original")
                ready = Path(tmp, "ready")
                ready.mkdir()
                output = ready / "story one.wav"
                if previous:
                    output.write_bytes(b"good")

                def convert(args):
                    Path(args[-1]).write_bytes(b"partial" if status else b"new")
                    return subprocess.CompletedProcess(args, status)

                with patch("sys.argv", ["prepare_recordings.py", str(source), str(ready)]), \
                        patch("subprocess.run", side_effect=convert), \
                        contextlib.redirect_stdout(io.StringIO()), self.assertRaises(SystemExit) as exit:
                    prepare_recordings.main()

                self.assertEqual(exit.exception.code, status)
                self.assertEqual(original.read_bytes(), b"original")
                self.assertEqual(list(ready.iterdir()), [output] if previous else [])
                if previous:
                    self.assertEqual(output.read_bytes(), b"good" if status else b"new")
