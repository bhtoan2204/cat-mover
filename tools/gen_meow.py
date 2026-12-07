#!/usr/bin/env python3
"""Synthesises resources/meow.wav (additive source + moving formants).

Usage: python3 tools/gen_meow.py [output.wav]
"""
import math
import random
import struct
import sys
import wave

RATE = 22050
DUR = 0.95


def lerp(points, t):
    """Piecewise-linear interpolation over [(time, value), ...]."""
    if t <= points[0][0]:
        return points[0][1]
    for (t0, v0), (t1, v1) in zip(points, points[1:]):
        if t <= t1:
            return v0 + (v1 - v0) * (t - t0) / (t1 - t0)
    return points[-1][1]


# "m-i-a-ow": pitch rises, then falls; vowel formants glide.
PITCH = [(0.0, 330), (0.18, 420), (0.38, 700), (0.62, 600), (0.95, 330)]
F1 = [(0.0, 280), (0.15, 330), (0.40, 900), (0.70, 600), (0.95, 420)]
F2 = [(0.0, 900), (0.15, 2500), (0.40, 1700), (0.70, 1000), (0.95, 850)]
F3 = [(0.0, 2500), (0.95, 2800)]
AMP = [(0.0, 0.0), (0.06, 0.35), (0.16, 0.8), (0.40, 1.0), (0.75, 0.7), (0.95, 0.0)]


def main(out):
    random.seed(7)
    n = int(RATE * DUR)
    phase = 0.0
    samples = []
    for i in range(n):
        t = i / RATE
        vib = 1.0 + 0.012 * math.sin(2 * math.pi * 6.5 * t)
        f0 = lerp(PITCH, t) * vib
        phase += 2 * math.pi * f0 / RATE
        f1, f2, f3 = lerp(F1, t), lerp(F2, t), lerp(F3, t)
        s = 0.0
        h = 1
        while h * f0 < 4500:
            f = h * f0
            g = (1.0 / (1 + ((f - f1) / 130) ** 2)
                 + 0.6 / (1 + ((f - f2) / 220) ** 2)
                 + 0.25 / (1 + ((f - f3) / 300) ** 2)
                 + 0.04) / h ** 0.7
            s += g * math.sin(h * phase)
            h += 1
        s += random.uniform(-1, 1) * 0.02  # a little breath
        samples.append(s * lerp(AMP, t))
    peak = max(abs(x) for x in samples) or 1.0
    with wave.open(out, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b"".join(struct.pack("<h", int(x / peak * 0.85 * 32767)) for x in samples))


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "resources/meow.wav")
