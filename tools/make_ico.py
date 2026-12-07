#!/usr/bin/env python3
"""Wrap a 256x256 PNG into a Windows .ico (PNG-compressed entry)."""
import struct, sys

png = open(sys.argv[1], "rb").read()
out = struct.pack("<HHH", 0, 1, 1)
out += struct.pack("<BBBBHHII", 0, 0, 0, 0, 1, 32, len(png), 22)  # 0 = 256px
open(sys.argv[2], "wb").write(out + png)
