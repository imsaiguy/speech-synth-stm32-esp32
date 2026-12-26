"""Capture the board's Gettysburg Address recital as gettysburg.wav."""
import re
import wave
from pathlib import Path

import serial

from say import PORT, fetch

here = Path(__file__).parent
pieces = re.findall(r'^\s+"(.*)",\s*$', (here / "gettysburg.h").read_text(), re.M)

with serial.Serial(PORT, 115200, timeout=5) as port, \
        wave.open(str(here / "gettysburg.wav"), "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(16000)
    for i, text in enumerate(pieces, 1):
        samples = memoryview(fetch(port, text)).cast("h")
        w.writeframes(b"".join(
            (s * 16).to_bytes(2, "little", signed=True) for s in samples))
        print(f"{i}/{len(pieces)}", flush=True)
    print("seconds:", round(w.getnframes() / 16000))
