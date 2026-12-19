#!/usr/bin/env python3
"""Turns a hummed or sung recording into notes: YIN pitch per 10 ms, voiced frames by level and clarity, then note segments.
Usage: ffmpeg -i in.m4a -ac 1 -ar 16000 -f f32le v.f32; python3 dev/bench/hum.py v.f32   (prints time, length, MIDI pitch with cents, level)"""
import sys, numpy as np
x = np.fromfile(sys.argv[1], dtype=np.float32); sr = 16000; W = 1024; hop = 160; lo, hi = int(sr / 700), int(sr / 65)
f0 = []; lev = []; clar = []
for i in range(0, len(x) - 2 * W, hop):
    a = x[i:i + 2 * W].astype(np.float64); a = a - a.mean(); lev.append(10 * np.log10((a ** 2).mean() + 1e-12))
    d = np.array([((a[:W] - a[t:t + W]) ** 2).sum() for t in range(hi + 2)]); c = d * np.arange(len(d)) / (np.cumsum(d) + 1e-12); c[0] = 1
    t = None
    for k in range(lo, hi):
        if c[k] < .15 and c[k] <= c[k + 1]: t = k; break
    if t is None: t = lo + int(np.argmin(c[lo:hi]))
    y0, y1, y2 = c[t - 1], c[t], c[t + 1]; den = y0 - 2 * y1 + y2; tt = t + (.5 * (y0 - y2) / den if abs(den) > 1e-12 else 0)
    f0.append(sr / tt); clar.append(1 - c[t])
f0 = np.array(f0); lev = np.array(lev); clar = np.array(clar); midi = 69 + 12 * np.log2(f0 / 440); voiced = (clar > .6) & (lev > lev.max() - 35)
np.save(sys.argv[1] + '.npy', np.stack([midi, lev, clar, voiced]))
# segments: a new note when the pitch moves more than 0.7 semitone from the running median of the note, or voicing breaks for 50 ms+
notes = []; cur = []; gap = 0
def close():
    global cur
    if len(cur) >= 8: p = np.array([midi[j] for j in cur]); notes.append((cur[0] * .01, len(cur) * .01, float(np.median(p[len(p) // 5:] if len(p) > 10 else p)), float(lev[cur].mean())))
    cur = []
for j in range(len(midi)):
    if voiced[j]:
        if cur and abs(midi[j] - np.median([midi[q] for q in cur[-12:]])) > .7 and len(cur) >= 5: close()
        cur.append(j); gap = 0
    else:
        gap += 1
        if gap > 5: close()
close()
for t, l, p, v in notes: print('%6.2f %5.2f  %6.2f  %s%+3.0fc  %5.1f dB' % (t, l, p, ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B'][int(round(p)) % 12] + str(int(round(p)) // 12 - 1), 100 * (p - round(p)), v))
