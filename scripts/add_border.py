#!/usr/bin/env python3
"""Adds a solid border around PNG screenshots, for the README.

    python3 scripts/add_border.py <in.png> <out.png> [width] [colour]

width is in pixels (default 6), colour a hex RGB (default 000000, black).
Uses only the standard library: it reads 8-bit RGB or RGBA PNGs (what the
emulator and Edge save), undoes PNG's row filters, adds the border, and
writes an unfiltered PNG back.
"""

import struct
import sys
import zlib

SIGNATURE = b"\x89PNG\r\n\x1a\n"


def read_chunks(data):
    if not data.startswith(SIGNATURE):
        raise ValueError("not a PNG file")
    pos = len(SIGNATURE)
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos:pos + 8])
        yield kind, data[pos + 8:pos + 8 + length]
        pos += 12 + length


def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def decode(path):
    """Returns (width, height, channels, rows): rows are bytearrays of pixels."""
    data = open(path, "rb").read()
    idat = b""
    for kind, body in read_chunks(data):
        if kind == b"IHDR":
            width, height, depth, colour_type, _, _, interlace = struct.unpack(">IIBBBBB", body)
            if depth != 8 or colour_type not in (2, 6) or interlace:
                raise ValueError("only 8-bit, non-interlaced RGB or RGBA PNGs are supported")
            channels = 3 if colour_type == 2 else 4
        elif kind == b"IDAT":
            idat += body
    raw = zlib.decompress(idat)
    stride = width * channels
    rows = []
    previous = bytearray(stride)
    pos = 0
    for _ in range(height):
        kind = raw[pos]
        line = bytearray(raw[pos + 1:pos + 1 + stride])
        pos += 1 + stride
        for i in range(stride):
            left = line[i - channels] if i >= channels else 0
            up = previous[i]
            up_left = previous[i - channels] if i >= channels else 0
            if kind == 1:
                line[i] = (line[i] + left) & 0xFF
            elif kind == 2:
                line[i] = (line[i] + up) & 0xFF
            elif kind == 3:
                line[i] = (line[i] + (left + up) // 2) & 0xFF
            elif kind == 4:
                line[i] = (line[i] + paeth(left, up, up_left)) & 0xFF
        rows.append(line)
        previous = line
    return width, height, channels, rows


def chunk(kind, body):
    return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))


def encode(path, width, height, channels, rows):
    raw = b"".join(b"\x00" + bytes(row) for row in rows)
    colour_type = 2 if channels == 3 else 6
    header = struct.pack(">IIBBBBB", width, height, 8, colour_type, 0, 0, 0)
    with open(path, "wb") as f:
        f.write(SIGNATURE + chunk(b"IHDR", header) +
                chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def add_border(src, dst, border=6, colour="000000"):
    width, height, channels, rows = decode(src)
    pixel = bytes.fromhex(colour) + (b"\xff" if channels == 4 else b"")
    new_width = width + 2 * border
    edge = bytearray(pixel * new_width)
    side = bytearray(pixel * border)
    out = [bytearray(edge) for _ in range(border)]
    out += [side + row + side for row in rows]
    out += [bytearray(edge) for _ in range(border)]
    encode(dst, new_width, height + 2 * border, channels, out)


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    add_border(sys.argv[1], sys.argv[2],
               int(sys.argv[3]) if len(sys.argv) > 3 else 6,
               sys.argv[4] if len(sys.argv) > 4 else "000000")
