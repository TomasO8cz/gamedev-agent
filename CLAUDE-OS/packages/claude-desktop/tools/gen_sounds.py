#!/usr/bin/env python3
"""Synthesize the CLAUDE OS sound theme (soft sine chimes, 48 kHz mono WAV).

Usage: gen_sounds.py OUTDIR      Deterministic: same input -> same bytes.
Names follow the freedesktop sound naming specification.
"""
import math
import struct
import sys
import wave
from pathlib import Path

RATE = 48000
PEAK = 0.30  # about -10 dBFS, deliberately quiet


def tone(freq: float, start: float, dur: float, gain: float = 1.0):
    return (freq, start, dur, gain)


def render(notes, length: float) -> bytes:
    n = int(length * RATE)
    buf = [0.0] * n
    for freq, start, dur, gain in notes:
        s0 = int(start * RATE)
        for i in range(int(dur * RATE)):
            j = s0 + i
            if j >= n:
                break
            t = i / RATE
            attack = min(1.0, t / 0.008)
            env = attack * math.exp(-t * 5.5 / dur)
            v = math.sin(2 * math.pi * freq * t) + 0.25 * math.sin(4 * math.pi * freq * t) \
                + 0.08 * math.sin(6 * math.pi * freq * t)
            buf[j] += gain * env * v
    m = max(1e-9, max(abs(x) for x in buf))
    tail = int(0.01 * RATE)  # 10 ms fade-out avoids clicks
    for k in range(tail):
        buf[n - 1 - k] *= k / tail
    return b"".join(struct.pack("<h", int(32767 * PEAK * x / m)) for x in buf)


# note frequencies
C5, D5, E5, G5, A5, C6, E6, G4, A4, F4, D4 = 523.25, 587.33, 659.25, 783.99, 880.0, 1046.5, 1318.5, 392.0, 440.0, 349.23, 293.66

SOUNDS = {
    "desktop-login": ([tone(G4, 0, .9), tone(C5, .12, .9), tone(E5, .24, .9), tone(G5, .36, 1.0, .8)], 1.4),
    "desktop-logout": ([tone(G5, 0, .8, .8), tone(E5, .12, .8), tone(C5, .24, .8), tone(G4, .36, 1.0)], 1.4),
    "message-new-instant": ([tone(E6, 0, .35, .7), tone(C6, .09, .45)], 0.6),
    "message": ([tone(C6, 0, .35, .7), tone(G5, .09, .45)], 0.6),
    "dialog-information": ([tone(C6, 0, .4)], 0.5),
    "dialog-warning": ([tone(A4, 0, .35), tone(A4, .18, .45)], 0.7),
    "dialog-error": ([tone(E5, 0, .3), tone(C5, .14, .3), tone(G4, .28, .5)], 0.9),
    "bell": ([tone(A5, 0, .25)], 0.3),
    "complete": ([tone(C5, 0, .3), tone(G5, .1, .5)], 0.7),
    "device-added": ([tone(G4, 0, .25), tone(D5, .1, .35)], 0.5),
    "device-removed": ([tone(D5, 0, .25), tone(G4, .1, .35)], 0.5),
    "power-plug": ([tone(C5, 0, .25), tone(E5, .08, .35)], 0.5),
    "power-unplug": ([tone(E5, 0, .25), tone(C5, .08, .35)], 0.5),
    "audio-volume-change": ([tone(A5, 0, .07)], 0.09),
    "battery-low": ([tone(F4, 0, .35), tone(D4, .16, .5)], 0.8),
}


def main() -> None:
    out = Path(sys.argv[1]) / "stereo"
    out.mkdir(parents=True, exist_ok=True)
    for name, (notes, length) in SOUNDS.items():
        with wave.open(str(out / f"{name}.wav"), "wb") as w:
            w.setnchannels(1)
            w.setsampwidth(2)
            w.setframerate(RATE)
            w.writeframes(render(notes, length))


if __name__ == "__main__":
    main()
