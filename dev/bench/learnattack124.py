#!/usr/bin/env python3
"""What the attacks of many bottles, flutes, wooden bars, glasses and plucked strings have in common (1.24's Noise types; the owner's rule: from many recordings, never from one).
CC0 recordings that freesound124.py finds; nothing of them ships, only these medians are used.
    python3 -I dev/bench/learnattack124.py <folder with bottle, breath, wood, glass, pluck>"""
import os, subprocess, sys
import numpy as np
D = sys.argv[1]; SR = 44100
def load(p): return np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", p, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True).stdout, np.float32).astype(float)
def env(x, ms=3): n = int(SR * ms / 1000); c = np.cumsum(np.r_[0, x ** 2]); return np.sqrt(np.maximum((c[n:] - c[:-n]) / n, 1e-14))
def spec(x, at, ms): n = int(SR * ms / 1000); s = x[max(0, int(at)):][:n]; s = np.pad(s, (0, n - len(s))); return np.fft.rfftfreq(8 * n, 1 / SR), np.abs(np.fft.rfft(s * np.hanning(n), 8 * n))
def onset(x): # the first stroke that is within 12 dB of the loudest
    e = env(x); top = e.max(); k = np.flatnonzero(e > top * .25)[0]; j = k
    while j > 0 and e[j] > top * .03: j -= 1
    return j
def peaks(f, m, floor=-40, lo=90): top = m[f > lo].max(); k = np.flatnonzero((m[1:-1] > m[:-2]) & (m[1:-1] >= m[2:]) & (m[1:-1] > top * 10 ** (floor / 20))) + 1; return [(f[i], 20 * np.log10(m[i] / top)) for i in k if f[i] > lo]
def level(x, fr, at, ms=30): # of one partial, dB
    n = int(SR * ms / 1000); s = x[int(at):][:n]
    if len(s) < n: return -120
    return 20 * np.log10(abs((s * np.hanning(n) * np.exp(-2j * np.pi * fr * np.arange(n) / SR)).sum()) / n * 4 + 1e-7)
def decay(x, fr, o): # ms to fall by 60 dB, from the first 30 dB
    t = np.arange(.015, 1.2, .01); y = np.array([level(x, fr, o + a * SR) for a in t]); k = np.argmax(y[:6]); e = k + np.argmax(y[k:] < y[k] - 25) if (y[k:] < y[k] - 25).any() else len(y)
    if e - k < 3: return 60 / 25 * (e - k) * 10
    s = -np.polyfit(t[k:e], y[k:e], 1)[0]; return 60000 / max(s, 1)
def struck(kind):
    for p in sorted(os.listdir(f"{D}/{kind}")):
        x = load(f"{D}/{kind}/{p}")
        if len(x) < 4000 or abs(x).max() < 1e-3: continue
        o = onset(x); f, m = spec(x, o + .004 * SR, 80); q = peaks(f, m); low = [a for a in q if a[1] > -26]; f0 = low[0][0]; q = sorted(q, key=lambda a: -a[1])[:7]; q.sort()
        e = env(x)[o:]; r = np.argmax(e[:int(.2 * SR)]) / SR * 1000; T = np.argmax(e[np.argmax(e):] < e.max() * .1) / SR * 1000
        print(f"{p[:-4]:>8} f0 {f0:6.0f}  rise {r:5.1f} ms  -20 dB in {T:5.0f} ms  " + "  ".join(f"{a / f0:.2f}:{d:.0f}/{decay(x, a, o):.0f}" for a, d in q))
def blown(kind):
    for p in sorted(os.listdir(f"{D}/{kind}")):
        x = load(f"{D}/{kind}/{p}")
        if len(x) < 8000 or abs(x).max() < 1e-3: continue
        o = onset(x); e = env(x, 10)[o:]; hold = np.sort(e)[int(len(e) * .8)]; r = np.argmax(e > hold * .9) / SR * 1000
        f, m = spec(x, o + r / 1000 * SR, 200); k = (f > 90) & (f < 3000); f0 = f[k][np.argmax(m[k])]
        def noise(at, ms): # what is left of the spectrum without the harmonics, in bands of octaves around f0
            f, m = spec(x, o + at * SR, ms); w = 6000 / ms; keep = np.ones(len(f), bool)
            for h in range(1, 40): keep &= abs(f - h * f0) > w
            P = m ** 2; T = P[~keep].sum(); return [10 * np.log10(P[keep & (f > a) & (f <= b)].sum() / T + 1e-9) for a, b in ((100, 500), (500, 1000), (1000, 2000), (2000, 4000), (4000, 8000), (8000, 16000))]
        h = [level(x, f0 * i, o + (r / 1000 + .05) * SR, 100) for i in (1, 2, 3, 4)]
        pit = [];
        for at in (0, .03, .06, .1, .2): g, mm = spec(x, o + at * SR, 60); kk = (g > f0 * .75) & (g < f0 * 1.3); pit.append(1200 * np.log2(g[kk][np.argmax(mm[kk])] / f0))
        print(f"{p[:-4]:>8} f0 {f0:5.0f} rise {r:4.0f} ms  harmonics {' '.join(f'{a - h[0]:.0f}' for a in h[1:])}  noise first 40 ms {' '.join(f'{a:.0f}' for a in noise(0, 40))}  later {' '.join(f'{a:.0f}' for a in noise(.35, 120))}  cents {' '.join(f'{a:.0f}' for a in pit)}")
for k in ("bottle", "breath"): print("==", k); blown(k)
for k in ("wood", "glass", "pluck"): print("==", k); struck(k)
