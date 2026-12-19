#!/usr/bin/env python3
"""Measures a drum hit: how its level and its spectrum change over time. Used to compare NiilBongo's sounds with
recordings of real drums (CC0 ones from VSCO 2 CE; they are measured, never shipped).

    python3 niilbongo/dev/measure.py a.wav [b.wav ...]
"""
import subprocess, sys
import numpy as np

SR = 48000
BANDS = [(90, 180), (180, 355), (355, 710), (710, 1400), (1400, 2800), (2800, 5600), (5600, 11200), (11200, 20000)]
WINS = [(0, .02), (.02, .1), (.1, .3), (.3, 1), (1, 2), (2, 4)]

def load(path):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True).stdout
    x = np.frombuffer(raw, dtype=np.float32).astype(np.float64)
    pk = np.max(np.abs(x)); i = int(np.argmax(np.abs(x) > .02 * pk))  # start at the onset
    return x[max(0, i - 24):], pk

def spec(x):
    w = np.hanning(len(x)); X = np.fft.rfft(x * w)
    return np.fft.rfftfreq(len(x), 1 / SR), np.abs(X) ** 2 / np.sum(w ** 2)

def report(path):
    x, pk = load(path)
    print(f"== {path.split('/')[-1]}   {len(x) / SR:.2f} s   peak {20 * np.log10(pk + 1e-12):.1f} dB")
    fr = 480; e = np.array([np.sqrt(np.mean(x[i:i + fr] ** 2)) for i in range(0, len(x) - fr, fr)]); e_db = 20 * np.log10(e / np.max(e) + 1e-9)
    def below(db):
        idx = np.where(e_db > db)[0]; return (idx[-1] + 1) * fr / SR if len(idx) else 0
    print(f"   level is down 20 dB after {below(-20):.2f} s, 40 dB after {below(-40):.2f} s, 60 dB after {below(-60):.2f} s")
    print("   window (ms)   " + "".join(f"{int((a * b) ** .5):>7}" for a, b in BANDS) + "   centroid  flat>2k   level")
    ref = None; first = None
    for t0, t1 in WINS:
        seg = x[int(t0 * SR):int(t1 * SR)]
        if len(seg) < (t1 - t0) * SR * .6: break
        f, P = spec(seg); tot = np.sum(P)
        row = [10 * np.log10(np.sum(P[(f >= lo) & (f < hi)]) + 1e-20) for lo, hi in BANDS]
        lvl = 10 * np.log10(np.mean(seg ** 2) + 1e-20)
        if ref is None: ref = max(row); first = lvl
        m = (f >= 2000) & (f < 16000); flat = np.exp(np.mean(np.log(P[m] + 1e-20))) / np.mean(P[m])
        print(f"   {t0 * 1000:5.0f}-{t1 * 1000:<5.0f}  " + "".join(f"{r - ref:7.1f}" for r in row) + f"   {np.sum(f * P) / tot:7.0f}   {flat:.2f}   {lvl - first:6.1f}")
    n, hop = 2048, 512
    if len(x) > n * 2:
        S = np.abs(np.fft.rfft(np.array([x[i:i + n] * np.hanning(n) for i in range(0, len(x) - n, hop)]), axis=1)) ** 2; f = np.fft.rfftfreq(n, 1 / SR)
        line = "   30 dB down (s)"
        for lo, hi in BANDS:
            env = 10 * np.log10(np.sum(S[:, (f >= lo) & (f < hi)], axis=1) + 1e-20); p = int(np.argmax(env)); b = np.where(env[p:] < env[p] - 30)[0]
            line += f"{(b[0] * hop / SR if len(b) else float('nan')):7.2f}"
        print(line)
        # the first moments: when each band reaches its peak (a cymbal's highs bloom after the stick lands)
        S2 = np.abs(np.fft.rfft(np.array([x[i:i + 256] * np.hanning(256) for i in range(0, min(len(x) - 256, SR // 4), 48)]), axis=1)) ** 2; f2 = np.fft.rfftfreq(256, 1 / SR)
        line = "   peak at (ms)  "
        for lo, hi in BANDS:
            m = (f2 >= lo) & (f2 < hi)
            line += f"{(int(np.argmax(np.sum(S2[:, m], axis=1))) * 48 / SR * 1000 if m.any() else float('nan')):7.0f}"
        print(line)
    seg = x[int(.15 * SR):int(1.0 * SR)]
    if len(seg) > SR * .5:  # resolved modes: narrow peaks that stand 10 dB above their neighbourhood
        f, P = spec(seg); m = (f >= 150) & (f < 4000); Pd = 10 * np.log10(P[m] + 1e-20); fm = f[m]; k = int(100 / (f[1] - f[0])); peaks = []
        for i in range(k, len(Pd) - k):
            if Pd[i] == np.max(Pd[i - 3:i + 4]) and Pd[i] > np.median(Pd[i - k:i + k]) + 10: peaks.append((fm[i], Pd[i]))
        top = sorted(peaks, key=lambda p: -p[1])[:14]
        print(f"   {len(peaks)} clear peaks between 150 Hz and 4 kHz; strongest at " + " ".join(f"{p[0]:.0f}" for p in sorted(top)))

for p in sys.argv[1:]: report(p)
