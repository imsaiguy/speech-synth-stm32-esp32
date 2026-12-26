"""Talk to the TTGO speech synthesizer.

  python say.py                    interactive: type English, the board speaks
                                   (phonemes go in [brackets])
  python say.py --wav out.wav "HH AX L OW1"
                                   fetch the audio and save it as a WAV file
"""
import sys
import time
import wave

import serial

PORT = "COM19"


def fetch(port, text):
    port.reset_input_buffer()
    port.write(("/d " + text + "\r").encode())
    while True:
        line = port.readline()
        if not line:
            raise RuntimeError("no reply from the board")
        if line.startswith(b"PCM "):
            break
        if line.startswith(b"unknown"):
            raise ValueError(line.decode().strip())
    count = int(line.split()[1])
    # Long phrases take a while, so read in pieces. (Changing port.timeout
    # in the middle of a transfer loses bytes on Windows.)
    data = b""
    while len(data) < count * 2:
        piece = port.read(min(4096, count * 2 - len(data)))
        if not piece:
            break
        data += piece
    if len(data) != count * 2:
        raise RuntimeError("audio was cut short")
    port.readline()
    return data


def read_reply(port):
    while True:
        line = port.readline()
        if not line:
            return
        print(line.decode(errors="replace").rstrip())
        if line.strip() == b"ok" or line.startswith(b"unknown"):
            return


def main():
    port = serial.Serial()
    port.port, port.baudrate, port.timeout = PORT, 115200, 5
    port.dtr = port.rts = False          # do not reset the ESP32 on open
    port.open()
    time.sleep(0.5)
    with port:
        if sys.argv[1:2] == ["--wav"]:
            data = fetch(port, sys.argv[3])
            with wave.open(sys.argv[2], "wb") as w:
                w.setnchannels(1)
                w.setsampwidth(2)
                w.setframerate(16000)
                # DAC range is about +/-2000; scale up for the PC
                samples = memoryview(data).cast("h")
                w.writeframes(b"".join(
                    (s * 16).to_bytes(2, "little", signed=True) for s in samples))
            print("saved", sys.argv[2])
            return
        print("Type English (or [phonemes]), /h for help, Ctrl+C to quit.")
        while True:
            port.write((input("> ") + "\r").encode())
            read_reply(port)


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        pass
