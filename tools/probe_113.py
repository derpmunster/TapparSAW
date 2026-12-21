#!/usr/bin/env python3
"""Measures the probe set of the 1.13 guitar run (tools/probe_113.cpp) for dev/LEDGER-113.md.
    python3 tools/probe_113.py <dir> [<dir of the baseline>]      # a table per file; with a second folder, the change against it
Single notes (n_*): attack to 90 % of the peak in ms, the centroid over 60 to 260 ms in Hz, the halo (energy between the partials,
dB under the partials) at .15 to .4 s, .4 to .8 s and .8 to 1.6 s, the peak (the files are 6 dB down, the peaks are given at full scale). Chords (c_*): the level while held and the ring .1 to
.5 s after the strings are let go (dB under the held level). Parts (p_*): RMS, peak, crest, and how much the level moves bar to bar.
"""
import os, sys, wave
import numpy as np

def load(p):
    w = wave.open(p); n, ch = w.getnframes(), w.getnchannels(); x = np.frombuffer(w.readframes(n), dtype=np.int16).reshape(-1, ch) / 32768.
    return x.mean(axis=1), w.getframerate()

def db(x): return 20 * np.log10(np.abs(x) + 1e-9)

def halo(m, sr, f0, frames=((.15, .4), (.4, .8), (.8, 1.6)), B=3e-5):
    out = []
    for a, d in frames:
        s = m[int(a * sr):int((a + d) * sr)]; N = len(s)
        if N < 256: out.append(np.nan); continue
        w = np.hanning(N); S = np.abs(np.fft.rfft(s * w)) * 2 / w.sum(); fr = np.fft.rfftfreq(N, 1 / sr); E = S ** 2; mask = np.zeros(len(fr), bool)
        for n in range(1, 17):
            f = n * f0 * np.sqrt(1 + B * n * n)
            if f > 16000: break
            mask |= np.abs(fr - f) < max(1.5 * sr / N, .03 * f0)
        band = (fr > .5 * f0) & (fr < 16.5 * f0)
        part, between = E[mask & band].sum(), E[~mask & band].sum()
        out.append(10 * np.log10(between / (part + 1e-20) + 1e-20))
    return out

def centroid(m, sr, a, z):
    s = m[int(a * sr):int(z * sr)]; w = np.hanning(len(s)); S = np.abs(np.fft.rfft(s * w)); fr = np.fft.rfftfreq(len(s), 1 / sr)
    return float((S * fr).sum() / (S.sum() + 1e-12))

def note(m, sr):
    env = np.abs(m); pk = env.max(); t0 = int(np.argmax(env > .02 * pk)); t90 = int(np.argmax(env > .9 * pk))
    on = int(.05 * sr); f0 = 329.63
    return {"attack_ms": (t90 - t0) * 1000 / sr, "centroid": centroid(m, sr, (on + .06 * sr) / sr, (on + .26 * sr) / sr), "halo": halo(m[on:], sr, f0), "peak": pk * 2,
            "late_db": float(db(np.sqrt(np.mean(m[int(on + .8 * sr):int(on + 1.0 * sr)] ** 2)))) - float(db(np.sqrt(np.mean(m[int(on + .1 * sr):int(on + .3 * sr)] ** 2))))}

def chord(m, sr):
    on, off = .05, 1.61
    held = float(db(np.sqrt(np.mean(m[int((off - .5) * sr):int(off * sr)] ** 2)))); ring = float(db(np.sqrt(np.mean(m[int((off + .1) * sr):int((off + .5) * sr)] ** 2))))
    late = float(db(np.sqrt(np.mean(m[int((off + .5) * sr):int((off + 1.0) * sr)] ** 2))))
    return {"held_db": held + 6.02, "ring_db": ring - held, "late_db": late - held, "peak": float(np.abs(m).max()) * 2}

def part(m, sr):
    body = m[:len(m) - int(2.0 * sr)]; rms = float(db(np.sqrt(np.mean(body ** 2)))) + 6.02; pk = float(np.abs(body).max()) * 2
    n = 8; seg = len(body) // n; bars = [float(db(np.sqrt(np.mean(body[i * seg:(i + 1) * seg] ** 2)))) for i in range(n)]
    return {"rms_db": rms, "peak": pk, "crest_db": db(pk) - rms, "bar_swing_db": max(bars) - min(bars), "last_vs_first_db": bars[-1] - bars[0]}

def measure(d):
    res = {}
    for f in sorted(os.listdir(d)):
        if not f.endswith(".wav"): continue
        m, sr = load(os.path.join(d, f)); k = f[:-4]
        res[k] = note(m, sr) if f.startswith("n_") else chord(m, sr) if f.startswith("c_") else part(m, sr)
    return res

def fmt(k, r, b=None):
    def d(key, i=None):
        v = r[key] if i is None else r[key][i]
        if b is None or k not in b: return "%7.1f" % v
        o = b[k][key] if i is None else b[k][key][i]; return "%7.1f (%+5.1f)" % (v, v - o)
    if k.startswith("n_"): return "%-28s attack %s ms  centroid %s Hz  halo %s %s %s dB  late %s dB  peak %s" % (k, d("attack_ms"), d("centroid"), d("halo", 0), d("halo", 1), d("halo", 2), d("late_db"), d("peak"))
    if k.startswith("c_"): return "%-28s held %s dB  ring %s dB  late %s dB  peak %s" % (k, d("held_db"), d("ring_db"), d("late_db"), d("peak"))
    return "%-28s rms %s dB  peak %s  crest %s dB  bar swing %s dB  last-first %s dB" % (k, d("rms_db"), d("peak"), d("crest_db"), d("bar_swing_db"), d("last_vs_first_db"))

if __name__ == "__main__":
    cur = measure(sys.argv[1]); base = measure(sys.argv[2]) if len(sys.argv) > 2 else None
    for k, r in cur.items(): print(fmt(k, r, base))
