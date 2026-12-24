#!/usr/bin/env python3
"""Measures CC0 piano recordings for the 1.11 piano models (Grand, Upright; Felt follows from them). Nothing of the recordings
ships: these numbers set the model's curves in engine/Models.h (Piano), and the summary is kept in dev/HISTORY.md.

For each take (one key, one loudness): the pitch, the stretch of the partials (B in f_n = n f0 sqrt(1 + B n^2)), each partial's
level at the attack (the strongest in the first 150 ms, dB under full scale) and how fast it falls early (0.15 to 1 s) and late
(1.5 to 5 s, the aftersound of the strings that swing the other way), and how long the whole note takes to fall 20 and 40 dB.

Recordings: VCSL by Versilian Studios (CC0), github.com/sgossner/VCSL: the Steinway B grand (no pedal, close, three loudnesses)
and the Yamaha upright (three loudnesses). Run from the repository root:
    python3 tools/piano_111.py [cache folder]     # downloads about 70 takes one at a time, deletes each after measuring
"""
import json, os, subprocess, sys, urllib.parse, wave
import numpy as np

VCSL = "https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/"
GRAND = [VCSL + "Grand Piano, Steinway B/NoSus/JHPiano_NoSus_Close_%s_vl%d_rr1.wav" % (n, v) for n in ("A#0", "F#1", "C2", "F#2", "C3", "F#3", "C4", "F#4", "C5", "F#5", "C6", "F#6", "C7") for v in (2, 3, 4)]
UPRIGHT = [VCSL + "Upright Piano, Yamaha/Sustains/Upright1_Sus_%s_vl%d_rr1.wav" % (n, v) for n in ("C1", "C2", "C3", "C4", "C5", "C6") for v in (1, 2, 3)]


def load(path):
    w = wave.open(path); n, ch, sw, sr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate(); b = w.readframes(n)
    if sw == 3:
        a = np.frombuffer(b, dtype=np.uint8).reshape(-1, 3).astype(np.int32); x = a[:, 0] | (a[:, 1] << 8) | (a[:, 2] << 16); x = np.where(x >= 1 << 23, x - (1 << 24), x) / float(1 << 23)
    elif sw == 2: x = np.frombuffer(b, dtype=np.int16) / 32768.0
    else: x = np.frombuffer(b, dtype=np.int32) / 2.0 ** 31
    return x.reshape(-1, ch).mean(axis=1), sr


def spectrum(x, sr, at, N):
    seg = x[at:at + N]
    if len(seg) < N: seg = np.pad(seg, (0, N - len(seg)))
    return np.abs(np.fft.rfft(seg * np.hanning(N), 4 * N)) / (N / 4)  # zero-padded four times; a full-scale sine reads about 1


def peak(F, sr, N4, hz, width):
    lo, hi = int((hz - width) * N4 / sr), int((hz + width) * N4 / sr) + 1
    if lo < 1 or hi >= len(F): return 0.0, hz
    i = lo + int(np.argmax(F[lo:hi])); return float(F[i]), i * sr / N4


def measure(path):
    x, sr = load(path); a = np.abs(x); on = int(np.argmax(a > .1 * a.max())); x = x[max(0, on - 64):]
    N = 16384; F = spectrum(x, sr, int(.05 * sr), N); N4 = 4 * N
    # the fundamental: the strongest lowest peak that has partials above it
    best, f0 = -1, 0
    for k in range(int(20 * N4 / sr), int(4500 * N4 / sr)):
        if F[k] < .02 * F.max() or F[k] < F[k - 1] or F[k] < F[k + 1]: continue
        hz = k * sr / N4; s = sum(peak(F, sr, N4, hz * j, hz * .03)[0] for j in (1, 2, 3, 4))
        if s > best * 1.6 or (best > 0 and s > best * .5 and hz < f0 * .55): best, f0 = s, hz
    _, f0 = peak(F, sr, N4, f0, f0 * .03)
    # partials: walk up, each found near where the stretch so far puts it
    parts = [(1, f0)]; B = 0.0
    for n in range(2, 61):
        guess = n * f0 * np.sqrt(1 + B * n * n)
        if guess > min(9000, sr * .45): break
        m, hz = peak(F, sr, N4, guess, min(f0 * .25, guess * .02 + 2))
        if m < 1e-5: continue
        parts.append((n, hz))
        if len(parts) >= 4:
            ns = np.array([p[0] for p in parts], float); r = np.array([p[1] for p in parts]) / (ns * f0)
            B = max(0.0, float(np.polyfit(ns ** 2, r ** 2 - 1, 1)[0])) if len(parts) > 4 else B
    # levels over time: frames of 4096 (8192 low down) every 23 ms
    M = 8192 if f0 < 120 else 4096; hop = 1024; frames = (len(x) - M) // hop
    times = np.arange(frames) * hop / sr; tracks = {}
    win = np.hanning(M); X = np.lib.stride_tricks.sliding_window_view(x, M)[::hop][:frames] * win
    S = np.abs(np.fft.rfft(X, axis=1)) / (M / 4)
    for n, hz in parts:
        lo, hi = int(hz * (1 - .012) * M / sr) - 1, int(hz * (1 + .012) * M / sr) + 2
        if hi >= S.shape[1]: continue
        tracks[n] = (hz, 20 * np.log10(S[:, max(1, lo):hi].max(axis=1) + 1e-9))
    floor = np.percentile(20 * np.log10(S[-max(1, frames // 10):, :].max(axis=1) + 1e-9), 50)
    out = []
    for n, (hz, d) in sorted(tracks.items()):
        first = d[times < .15]; top = float(first.max()) if len(first) else float(d.max())
        def rate(a, b):
            sel = (times >= a) & (times <= b) & (d > floor + 6)
            return float(np.polyfit(times[sel], d[sel], 1)[0]) if sel.sum() > 8 else None
        out.append({"n": n, "hz": round(hz, 2), "db": round(top, 1), "early": rate(.15, 1.0), "late": rate(1.5, 5.0)})
    env = 20 * np.log10(np.sqrt(np.convolve(x ** 2, np.ones(441) / 441, mode="valid")[::441]) + 1e-9); t = np.arange(len(env)) / 100; ip = int(np.argmax(env))
    def fall(by):
        below = np.where(env[ip:] < env[ip] - by)[0]; return round(float(t[ip + below[0]] - t[ip]), 2) if len(below) else None
    return {"f0": round(f0, 2), "B": float("%.3g" % B), "peak": round(float(env[ip]), 1), "fall20": fall(20), "fall40": fall(40), "partials": out}


def main():
    cache = sys.argv[1] if len(sys.argv) > 1 else "/tmp/piano_111"; os.makedirs(cache, exist_ok=True); keep = os.path.join(cache, "measured.json")
    out = json.load(open(keep)) if os.path.exists(keep) else {}
    for url in GRAND + UPRIGHT:
        name = url.rsplit("/", 1)[1]
        if name in out: continue
        f = os.path.join(cache, "take.wav"); head, tail = url.split("master/")
        if subprocess.run(["curl", "-sf", "-o", f, head + "master/" + urllib.parse.quote(tail)]).returncode: print("could not fetch", name, file=sys.stderr); continue
        m = measure(f); os.remove(f); out[name] = m; json.dump(out, open(keep, "w"))
        p = m["partials"]; print(name, m["f0"], "B %.2g" % m["B"], "peak", m["peak"], "fall", m["fall20"], m["fall40"], "partials", len(p),
                                 "H1..6", [q["db"] for q in p[:6]], "early", [None if q["early"] is None else round(q["early"], 1) for q in p[:6]], file=sys.stderr)


if __name__ == "__main__":
    main()
