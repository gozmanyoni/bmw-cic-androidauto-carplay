#!/usr/bin/env python3
"""Draw the icon before each row of the Phones page (phone.png, src/plugin/cpl_phones_hmi.h): the outline of a plain
smartphone, white on transparent, RGBA. Drawn here from rounded rectangles at build time; no Pillow needed.

Usage: python3 cpl/tools/phone_icon.py OUT.png
"""
import struct
import sys
import zlib
from pathlib import Path

SIZE = 40
# HmiMain puts the picture's middle about 6 lines above the text's, and the highlight cuts what is in its first 4 lines:
# so the phone stands at the bottom, where its middle is the text's.
TOP = 10
SUB = 8       # samples per pixel, each way
# (left, top, right, bottom, corner radius, drawn or cut out), one over the other
SHAPES = ((11, TOP, 29, SIZE, 4, True),            # the case
          (13.5, TOP + 2.5, 26.5, SIZE - 2.5, 1.5, False),
          (17.5, SIZE - 6.5, 22.5, SIZE - 4.5, 1, True))   # a mark at the lower edge of the screen


def inside(x, y, shape):
    left, top, right, bottom, r, _ = shape
    if not (left <= x <= right and top <= y <= bottom):
        return False
    dx = max(left + r - x, x - (right - r), 0)
    dy = max(top + r - y, y - (bottom - r), 0)
    return dx * dx + dy * dy <= r * r


def covered(x, y):
    on = False
    for shape in SHAPES:
        if inside(x, y, shape):
            on = shape[5]
    return on


def alpha():
    """SIZE rows of SIZE alpha values: how much of each pixel the phone covers."""
    steps = [(i + 0.5) / SUB for i in range(SUB)]
    return [[sum(covered(x + i, y + j) for i in steps for j in steps) * 255 // (SUB * SUB) for x in range(SIZE)]
            for y in range(SIZE)]


def png():
    def chunk(kind, data):
        return struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    raw = b''.join(b'\0' + b''.join(bytes((255, 255, 255, a)) for a in row) for row in alpha())
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', SIZE, SIZE, 8, 6, 0, 0, 0)) +
            chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def write(path):
    Path(path).write_bytes(png())


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit(__doc__)
    write(sys.argv[1])
