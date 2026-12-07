#!/usr/bin/env python3
"""Trim/normalise a mono 16-bit WAV for use as resources/meow.wav.

Usage: prep_meow.py in.wav out.wav
Source used: "Meow of a Siamese cat - freemaster2.wav" (Wikimedia Commons, CC0).
"""
import array, sys, wave

src, dst = sys.argv[1], sys.argv[2]
with wave.open(src) as w:
    assert w.getnchannels() == 1 and w.getsampwidth() == 2, "expected mono 16-bit"
    rate = w.getframerate()
    s = array.array("h")
    s.frombytes(w.readframes(w.getnframes()))

peak = max(abs(x) for x in s) or 1
thr = peak * 0.02
a = next(i for i, x in enumerate(s) if abs(x) > thr)
b = len(s) - next(i for i, x in enumerate(reversed(s)) if abs(x) > thr)
a = max(0, a - int(rate * 0.02))
b = min(len(s), b + int(rate * 0.05))
s = s[a:b]
fade = int(rate * 0.03)
gain = 0.92 * 32767 / peak
out = array.array("h")
for i, x in enumerate(s):
    g = gain
    if i < fade: g *= i / fade
    if len(s) - i < fade: g *= (len(s) - i) / fade
    out.append(max(-32768, min(32767, int(x * g))))
with wave.open(dst, "wb") as w:
    w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
    w.writeframes(out.tobytes())
print("peak", peak, "->", max(abs(x) for x in out), "dur %.2fs" % (len(out) / rate))
