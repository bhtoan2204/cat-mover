#!/usr/bin/env python3
"""Pack PNGs of different sizes into one Windows .ico.

Usage: make_ico.py out.ico 16.png 32.png 48.png 256.png
"""
import struct
import sys

out_path, pngs = sys.argv[1], sys.argv[2:]
images = []
for p in pngs:
    data = open(p, "rb").read()
    w, h = struct.unpack(">II", data[16:24])
    images.append((w, h, data))

out = struct.pack("<HHH", 0, 1, len(images))
offset = 6 + 16 * len(images)
for w, h, data in images:
    out += struct.pack("<BBBBHHII", w % 256, h % 256, 0, 0, 1, 32, len(data), offset)
    offset += len(data)
for _, _, data in images:
    out += data
open(out_path, "wb").write(out)
