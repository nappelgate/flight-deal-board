"""Save what the board is showing: python tools/screenshot.py out.png [--qr] [--port COM3]

Needs pyserial and Pillow. Does not restart the board."""
import argparse
import time

import serial
from PIL import Image


def grab(port, out, qr):
    s = serial.Serial()
    s.port, s.baudrate, s.timeout = port, 115200, 5
    s.dtr = s.rts = False  # either line can restart the board
    s.open()
    s.reset_input_buffer()
    if qr:
        s.write(b"q")
        time.sleep(1.5)
    s.write(b"s")
    end = time.time() + 45
    while True:
        line = s.readline()
        if line.startswith(b"SCREEN "):
            break
        if time.time() > end:
            raise SystemExit("no answer from the board")
        if line:
            print(line.decode(errors="replace").rstrip())
    w, h = map(int, line.split()[1:])
    s.baudrate = 921600
    raw = bytearray()
    while len(raw) < w * h * 3:
        run = s.read(3)
        if len(run) != 3 or not run[0]:
            raise SystemExit("the picture was cut short")
        c = run[1] | run[2] << 8
        raw += bytes(((c >> 11) * 255 // 31, (c >> 5 & 63) * 255 // 63, (c & 31) * 255 // 31)) * run[0]
    s.baudrate = 115200
    time.sleep(0.6)
    if qr:
        s.write(b"c")
        s.flush()
    s.close()
    Image.frombytes("RGB", (w, h), bytes(raw)).save(out)


a = argparse.ArgumentParser()
a.add_argument("out")
a.add_argument("--qr", action="store_true", help="open the booking code first")
a.add_argument("--port", default="COM3")
a = a.parse_args()
grab(a.port, a.out, a.qr)
