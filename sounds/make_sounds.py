"""Procedural fight sounds (stdlib only) -> WAV for Unreal import.
punch/kick/block/hit thumps, round bell, crowd ambience loop, KO sting.
No sampled/copyrighted audio. Run: python3 sounds/make_sounds.py
"""
import math
import random
import struct
import wave
from pathlib import Path

OUT = Path(__file__).resolve().parent
SR = 44100
random.seed(7)


def write(name, samples):
    peak = max(1e-6, max(abs(s) for s in samples))
    gain = 0.92 / peak
    frames = b"".join(struct.pack("<h", int(max(-1, min(1, s * gain)) * 32767))
                       for s in samples)
    with wave.open(str(OUT / name), "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes(frames)
    print(name, round(len(samples) / SR, 2), "s")


def thump(dur, f0, f1, noise_amt, decay):
    n = int(dur * SR)
    out, phase, lp = [], 0.0, 0.0
    for i in range(n):
        t = i / SR
        f = f0 + (f1 - f0) * (i / n)
        phase += 2 * math.pi * f / SR
        env = math.exp(-t * decay)
        noise = random.uniform(-1, 1)
        lp += 0.25 * (noise - lp)
        out.append(env * (math.sin(phase) + noise_amt * lp))
    return out


def bell(dur=1.4):
    n = int(dur * SR)
    partials = [(1568, 1.0), (2093, 0.6), (2637, 0.4), (3520, 0.25)]
    out = []
    for i in range(n):
        t = i / SR
        env = math.exp(-t * 3.2)
        strike = math.exp(-t * 90) * random.uniform(-0.6, 0.6)
        out.append(env * sum(a * math.sin(2 * math.pi * f * t)
                             for f, a in partials) + strike)
    return out


def crowd(dur=8.0):
    """Filtered noise swell, loopable-ish (crossfade ends)."""
    n = int(dur * SR)
    out, lp1, lp2 = [], 0.0, 0.0
    for i in range(n):
        t = i / SR
        swell = 0.65 + 0.35 * math.sin(2 * math.pi * 0.13 * t) \
            + 0.18 * math.sin(2 * math.pi * 0.71 * t + 1.3)
        noise = random.uniform(-1, 1)
        lp1 += 0.06 * (noise - lp1)
        lp2 += 0.012 * (noise - lp2)
        out.append(swell * (lp1 * 1.6 + lp2 * 2.2))
    fade = SR // 2
    for i in range(fade):
        k = i / fade
        out[i] = out[i] * k + out[n - fade + i] * (1 - k) * 0.0 + out[i] * 0
        out[n - fade + i] *= k
    return out


def sting(dur=1.6):
    """KO sting: descending synth brass-ish notes."""
    notes = [(392, 0.0), (370, 0.28), (349, 0.56), (262, 0.9)]
    n = int(dur * SR)
    out = [0.0] * n
    for freq, start in notes:
        s0 = int(start * SR)
        for i in range(s0, n):
            t = (i - s0) / SR
            env = math.exp(-t * 2.6) * min(1.0, t * 40)
            out[i] += env * (math.sin(2 * math.pi * freq * t)
                             + 0.4 * math.sin(4 * math.pi * freq * t)
                             + 0.15 * math.sin(6 * math.pi * freq * t))
    return out


if __name__ == "__main__":
    write("punch.wav", thump(0.22, 180, 55, 0.9, 26))
    write("kick.wav", thump(0.30, 130, 42, 0.7, 20))
    write("block.wav", thump(0.16, 320, 140, 1.4, 34))
    write("hit.wav", thump(0.26, 240, 70, 1.1, 22))
    write("whiff.wav", thump(0.18, 900, 300, 2.2, 16))
    write("bell.wav", bell())
    write("crowd.wav", crowd())
    write("ko.wav", sting())
    print("DONE sounds")
