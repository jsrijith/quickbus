#!/usr/bin/env python3
"""Draws QuickBus's launcher icon: a bus seen from the front, as a black
line drawing on a transparent background, in the style of the watch's own
launcher icons.

    python3 scripts/menu_icon.py resources/images/menu_icon.png

25 x 25 pixels, the most the SDK allows for a menu icon. Uses only the
standard library.
"""

import struct
import sys
import zlib

SIZE = 25
INK = (0, 0, 0, 255)
CLEAR = (0, 0, 0, 0)
CORNERS = {0: [], 1: [(0, 0)], 2: [(0, 0), (1, 0), (0, 1)],
           3: [(0, 0), (1, 0), (2, 0), (0, 1), (0, 2)]}


def draw():
    p = [[CLEAR] * SIZE for _ in range(SIZE)]

    def rect(x0, y0, x1, y1, c=INK):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                p[y][x] = c

    def rounded(x0, y0, x1, y1, r, c=INK):
        rect(x0, y0, x1, y1, c)
        for dx, dy in CORNERS[r]:
            for x, y in ((x0 + dx, y0 + dy), (x1 - dx, y0 + dy),
                         (x0 + dx, y1 - dy), (x1 - dx, y1 - dy)):
                p[y][x] = CLEAR

    def outline(x0, y0, x1, y1, r, width):
        rounded(x0, y0, x1, y1, r)
        rounded(x0 + width, y0 + width, x1 - width, y1 - width, max(r - 1, 0), CLEAR)

    outline(3, 1, 21, 20, 3, 2)          # body
    rect(6, 4, 18, 4)                    # destination sign
    outline(5, 6, 19, 13, 1, 1)          # windscreen
    rect(5, 13, 19, 13)
    rect(6, 16, 7, 17)                   # headlights
    rect(17, 16, 18, 17)
    rect(10, 17, 14, 17)                 # grille
    rect(5, 21, 8, 23)                   # wheels
    rect(16, 21, 19, 23)
    rect(1, 5, 2, 9)                     # mirrors
    rect(22, 5, 23, 9)
    p[5][2] = CLEAR
    p[5][22] = CLEAR
    return p


def write_png(path, pixels):
    raw = b"".join(b"\x00" + b"".join(bytes(px) for px in row) for row in pixels)

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    header = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)  # 8-bit RGBA
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
                chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    write_png(sys.argv[1], draw())
