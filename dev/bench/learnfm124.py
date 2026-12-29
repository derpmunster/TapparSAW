#!/usr/bin/env python3
"""What many FM basses and bells have in common (1.24, the owner's rule of 2026-12-29: learn a sound from many recordings, never from one).
Source: "Timbre Audio Dataset (DX7-clone synthesizer)", zenodo 4677102, CC BY 4.0: 31,000 players' sounds at A440, held 3 s, at up to 127 velocities. The first 200 MB of
five of its files are enough (curl -r 0-262143999; tar complains about the end). Nothing of it ships; only these medians are used.
    python3 -I dev/bench/learnfm124.py <folder dx7>"""
import os, re, subprocess, sys
import numpy as np
from concurrent.futures import ThreadPoolExecutor
D = sys.argv[1]; SR = 44100; F0 = 440.
KINDS = {"bells": r"bell|chime|glock|celest|vibe|marimb|tubul|gong|xylo|kalimb", "basses": r"bass"}
def load(p):
    b = subprocess.run(["ffmpeg", "-v", "error", "-i", p, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True).stdout
    return np.frombuffer(b, np.float32).astype(float)
def spec(x, at, ms):
    n = int(SR * ms / 1000); a = int(SR * at); s = x[a:a + n]
    if len(s) < n: return None
    m = np.abs(np.fft.rfft(s * np.hanning(n), 8 * n)); return np.fft.rfftfreq(8 * n, 1 / SR), m
def centroid(x, at, ms):
    q = spec(x, at, ms)
    if q is None or q[1].max() < 1e-5: return np.nan
    f, m = q; k = f > 60; return (f[k] * m[k] ** 2).sum() / (m[k] ** 2).sum() / F0
def peaks(x, at, ms, floor=-45):
    f, m = spec(x, at, ms); top = m.max(); k = np.flatnonzero((m[1:-1] > m[:-2]) & (m[1:-1] >= m[2:]) & (m[1:-1] > top * 10 ** (floor / 20))) + 1
    return [(f[i] / F0, 20 * np.log10(m[i] / top)) for i in k if f[i] > 60]
def fall(x, lo, hi): # dB a second of a band, 0.15 to 1.5 s
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); X[(f < lo) | (f >= hi)] = 0; y = np.fft.irfft(X, len(x)); n = int(.05 * SR)
    e = np.array([np.sqrt((y[i:i + n] ** 2).mean()) for i in range(0, int(2.9 * SR) - n, n)]); d = 20 * np.log10(np.maximum(e, 1e-7)); t = np.arange(len(d)) * .05
    k = (t > .1) & (t < 1.5) & (d > d.max() - 55); return -np.polyfit(t[k], d[k], 1)[0] if k.sum() > 5 else np.nan
def one(folder):
    fs = sorted(os.listdir(f"{D}/{folder}")); v = np.array([int(re.search(r"(\d+)", f).group(1)) for f in fs if f.endswith(".ogg")])
    if not len(v): return None
    x = {w: load(f"{D}/{folder}/{fs[int(np.abs(v - w).argmin())]}") for w in (30, 100)}; h = x[100]
    if len(h) < 3 * SR or np.abs(h).max() < 1e-3: return None
    on = int(np.flatnonzero(np.abs(h) > .05 * np.abs(h).max())[0]); h = h[max(0, on - 40):]; s = x[30]; on = int(np.flatnonzero(np.abs(s) > .05 * np.abs(s).max())[0]); s = s[max(0, on - 40):]
    p = peaks(h, .03, 120); e = np.array([10 ** (d / 10) for _, d in p]); r = np.array([q for q, _ in p]); half = np.abs(r * 2 - np.round(r * 2)) < .04; whole = np.abs(r - np.round(r)) < .02
    env = np.abs(h[:int(.4 * SR)]); env = np.maximum.accumulate(env); return dict(name=folder, up=np.flatnonzero(env > .9 * env.max())[0] / SR * 1000, c0=centroid(h, 0, 25), c1=centroid(h, .1, 50), c5=centroid(h, .5, 100), c15=centroid(h, 1.5, 100), soft0=centroid(s, 0, 25),
        soft1=centroid(s, .1, 50), low=fall(h, 60, 1.5 * F0), mid=fall(h, 1.5 * F0, 5 * F0), high=fall(h, 5 * F0, 20 * F0), harm=e[half].sum() / e.sum(), odd=e[whole & (np.round(r) % 2 == 1)].sum() / max(e[whole].sum(), 1e-9), n=len(p),
        lead=r[e.argmax()], peaks=p)
for kind, pat in KINDS.items():
    names = [d for d in sorted(os.listdir(D)) if re.search(pat, re.split(r"(?i)syx-", d)[-1], re.I)]
    with ThreadPoolExecutor(4) as ex: rows = [q for q in ex.map(one, names) if q]
    print(f"== {kind}: {len(rows)} sounds; quartiles (25, 50, 75 %)")
    for k, t in dict(up="up to 90 % after ms", c0="center of the first 25 ms, in f0", c1="at .1 s", c5="at .5 s", c15="at 1.5 s", soft0="played softly, first 25 ms", soft1="softly, at .1 s", low="fall under 1.5 f0, dB/s", mid="fall 1.5 to 5 f0", high="fall over 5 f0",
                     harm="share on whole and half multiples", odd="odd share of the whole ones", n="partials within 45 dB", lead="loudest partial, in f0").items():
        a = np.array([q[k] for q in rows], float); print(f"  {t:38s}", *(f"{z:7.2f}" for z in np.nanpercentile(a, (25, 50, 75))))
    hist = np.zeros(400)
    for q in rows:
        for z in {int(round(r * 10)) for r, d in q["peaks"] if d > -25 and r < 20}: hist[z] += 1
    top = np.argsort(-hist)[:26]; print("  partials (in f0) that most have within 25 dB:", ", ".join(f"{z / 10:g} ({int(100 * hist[z] / len(rows))}%)" for z in sorted(top)))
