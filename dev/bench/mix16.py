#!/usr/bin/env python3
"""Looks at a rendered WAV the way a meter bridge would, since nobody listens here: per time slice the level (dB RMS), the peak,
the spectral centroid and the share of energy per band (sub <60, low 60-200, mid 200-2k, high 2k-8k, air >8k), and the side/mid ratio.
Usage: python3 dev/bench/mix16.py file.wav [slices]. With STEMS: python3 dev/bench/mix16.py --stems folder  (level of every track per 8 bars)."""
import sys, wave, numpy as np, os
def load(f):
    w = wave.open(f); x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float32).reshape(-1, 2) / 32768; return x
def db(v): return 20 * np.log10(max(v, 1e-9))
def look(x, n):
    L = len(x) // n; print(' t(s)   rms   peak  cent(Hz)  sub  low  mid high  air  side')
    for i in range(n):
        p = x[i * L:(i + 1) * L]; m = p.mean(1); sp = np.abs(np.fft.rfft(m * np.hanning(len(m)))) ** 2; fr = np.fft.rfftfreq(len(m), 1 / 48000); tot = sp.sum() + 1e-20
        band = lambda a, b: 100 * sp[(fr >= a) & (fr < b)].sum() / tot
        print('%5.1f %6.1f %6.1f %8.0f  %3.0f  %3.0f  %3.0f  %3.0f  %3.0f  %4.2f' % (i * L / 48000, db(np.sqrt((p ** 2).mean())), db(np.abs(p).max()), (sp * fr).sum() / tot, band(0, 60), band(60, 200), band(200, 2000), band(2000, 8000), band(8000, 30000),
                                                                      np.sqrt(((p[:, 0] - p[:, 1]) ** 2).mean() / (((p[:, 0] + p[:, 1]) ** 2).mean() + 1e-20))))
if sys.argv[1] == '--stems':
    d = sys.argv[2]; lines = open(d + '/tracks.txt').read().split('\n'); bpm = float(lines[0]); seg = int(48000 * 60 / bpm * 32); rows = []
    for l in lines[1:]:
        i, name = l.split(' ', 1)
        if not os.path.exists('%s/%s.f32' % (d, i)): continue
        x = np.fromfile('%s/%s.f32' % (d, i), dtype=np.float32).reshape(-1, 2); n = len(x) // seg
        rows.append((name, [db(np.sqrt((x[k * seg:(k + 1) * seg] ** 2).mean())) for k in range(n)]))
    print('%-22s' % 'per 8 bars' + ''.join('%5d' % (k * 8) for k in range(len(rows[0][1]))))
    for name, v in rows: print('%-22s' % name[:22] + ''.join('%5.0f' % a if a > -90 else '    .' for a in v))
else:
    x = load(sys.argv[1]); look(x, int(sys.argv[2]) if len(sys.argv) > 2 else 12)
