#!/usr/bin/env python3
"""How much does every sound in a song move? Nobody listens here, so this measures it: for each stem the brightness (spectral centroid)
in half-beat windows (centroid of the amplitude spectrum, which follows the ear better than the power one), and per 8 bars how far it travels (octaves between the 10th and 90th percentile of the windows that sound).
A track that reads under about 1 octave sounds static next to one that reads 2 or 3.
Usage: python3 dev/bench/move16.py <stem folder>   (render with STEMS=folder python3 tools/demo_16.py ...)"""
import sys, os, numpy as np
d = sys.argv[1]; lines = open(d + '/tracks.txt').read().split('\n'); bpm = float(lines[0]); hop = int(48000 * 60 / bpm / 2); seg = 64; rows = []
for l in lines[1:]:
    i, name = l.split(' ', 1)
    if not os.path.exists('%s/%s.f32' % (d, i)): continue
    x = np.fromfile('%s/%s.f32' % (d, i), dtype=np.float32).reshape(-1, 2).mean(1); n = len(x) // hop
    if n < seg: continue
    w = x[:n * hop].reshape(n, hop) * np.hanning(hop); sp = np.abs(np.fft.rfft(w, axis=1)); e = (sp ** 2).sum(1); fr = np.fft.rfftfreq(hop, 1 / 48000); c = (sp * fr).sum(1) / (sp.sum(1) + 1e-20)
    out = []
    for k in range(n // seg):
        cc = c[k * seg:(k + 1) * seg]; ee = e[k * seg:(k + 1) * seg]; on = ee > max(ee.max() * 1e-3, 1e-9)
        out.append(np.log2(np.percentile(cc[on], 90) / np.percentile(cc[on], 10)) if on.sum() > 8 else None)
    rows.append((name, out))
print('%-22s' % 'octaves per 8 bars' + ''.join('%5d' % (k * 8) for k in range(len(rows[0][1]))))
for name, v in rows: print('%-22s' % name[:22] + ''.join('    .' if a is None else '%5.1f' % a for a in v))
