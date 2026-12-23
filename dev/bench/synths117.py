#!/usr/bin/env python3
"""Checks every synth preset the way a producer would (1.17, the plan for the days away): plays it with synths117.cpp and measures
how it holds up. One row a preset, tab separated, for dev/bench/synths117_rank.py and for comparing a suggestion with the preset as it is.
  python3 dev/bench/synths117.py <out.tsv> [names...]           SYNTHS117=<file of changes> plays changed presets
Columns: loud (LUFS, chord or note held), peak (what six hard keys reach over the point where the limiter starts, dB), mono (what is lost
in mono, dB), lowmono (the same under 200 Hz), hollow (the band that suffers most in mono against the rest, dB), wide (side against mid,
dB), vel and velbright (soft to hard: dB, octaves of brightness), move and swell (slow movement while a chord is held: octaves, dB),
flutter (fast wobble of the level, dB), hits (how much eight equal stabs differ, dB), lowkey and highkey (an octave down and up, dB
against the middle), dirt (what the distortion adds, dB, as dev/bench/dist.cpp), wet (hall and echo against the dry sound, dB), tail (s until 30 dB
down), tap (a 10 ms tap against a held note, dB), rise (ms to 90 % of the loudest 10 ms), punch (the first 50 ms against the rest, dB), and
the balance: share of each band in dB (b80 b200 b500 b2k b5k b10k b18k), bright (centre of the spectrum, Hz), slope (dB an octave from 1 to 16 kHz, each octave's sum; a bare saw has -3)."""
import subprocess, sys, os, numpy as np
from multiprocessing import Pool
from scipy.signal import lfilter
SR = 48000; TAKES = [11, 2, 2, 4, 2, 2, 2, 2, 2, 1]; N = sum(TAKES) * SR
EDGES = [20, 80, 200, 500, 2000, 5000, 10000, 18000]
COLS = ['loud', 'peak', 'mono', 'lowmono', 'hollow', 'wide', 'vel', 'velbright', 'move', 'swell', 'flutter', 'hits', 'lowkey', 'highkey', 'dirt', 'wet', 'tail', 'tap', 'rise', 'punch', 'b80', 'b200', 'b500', 'b2k', 'b5k', 'b10k', 'b18k', 'bright', 'slope']
def kw(x):  # K weighting (ITU-R BS.1770) at 48 kHz
    y = lfilter([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, .73248077421585], x, axis=0)
    return lfilter([1, -2, 1], [1, -1.99004745483398, .99007225036621], y, axis=0)
def db(x): return 10 * np.log10(np.maximum(x, 1e-14))
def psd(x):  # power spectrum of each channel, averaged
    W = 8192; n = max(1, (len(x) - W) // (W // 2) + 1); w = np.hanning(W)[:, None]; o = 0
    for k in range(n): o = o + np.abs(np.fft.rfft(x[k * W // 2:k * W // 2 + W] * w, axis=0)) ** 2
    return o / n
FQ = np.fft.rfftfreq(8192, 1 / SR)
def bands(P): return np.array([P[(FQ >= a) & (FQ < b)].sum() for a, b in zip(EDGES, EDGES[1:])])
def centre(x):  # brightness: centre of the amplitude spectrum on a log scale
    a = np.sqrt(psd(x).sum(1)); m = FQ > 40; return 2 ** ((a[m] * np.log2(FQ[m])).sum() / (a[m].sum() + 1e-20))
def dirt(a, c):
    A, C = kw(a), kw(c); g = (A * C).sum() / ((C * C).sum() + 1e-20); return db(((A - g * C) ** 2).sum()) - db((A * A).sum())
def measure(x, one):
    T = np.split(x, np.cumsum([t * SR for t in TAKES])[:-1]); a0 = int(.05 * SR); r = {}
    h = T[0]; body = h[a0 + SR // 2:a0 + 4 * SR]; K = kw(h); e = (K ** 2).sum(1)
    r['loud'] = -.691 + db(e[a0 + SR // 2:a0 + 4 * SR].mean())
    r['peak'] = 20 * np.log10(np.abs(T[6]).max() + 1e-9) + 18
    Pl, Pm, Ps = psd(body), psd(body.mean(1, keepdims=True)), psd((body[:, :1] - body[:, 1:]) / 2); bs, bm = bands(Pl.sum(1)), 2 * bands(Pm[:, 0])
    kb = kw(body); r['mono'] = db(2 * (kb.mean(1) ** 2).mean()) - db((kb ** 2).sum(1).mean()); loss = db(bm) - db(bs); real = db(bs) > db(bs.sum()) - 25
    r['lowmono'] = db(bm[:2].sum()) - db(bs[:2].sum()) if real[:2].any() else 0; r['hollow'] = min((loss - r['mono'])[real].min(), 0); r['wide'] = db(Ps.sum()) - db(Pm.sum())
    lo = [db((kw(T[k])[a0:a0 + int(1.45 * SR)] ** 2).sum(1).mean()) for k in (1, 2, 4, 5)]; mid = db((kw(h)[a0:a0 + int(1.45 * SR)] ** 2).sum(1).mean()); c = [centre(T[k][a0:a0 + int(1.45 * SR)]) for k in (1, 2)]
    r['vel'] = lo[1] - lo[0]; r['velbright'] = np.log2(c[1] / c[0]); r['lowkey'] = lo[2] - mid; r['highkey'] = lo[3] - mid
    hop = SR // 20; w = h[a0 + SR // 2:a0 + int(7.9 * SR)]; n = len(w) // hop - 1; F = np.array([np.abs(np.fft.rfft(w[k * hop:(k + 2) * hop].mean(1) * np.hanning(2 * hop))) for k in range(n)]); fq = np.fft.rfftfreq(2 * hop, 1 / SR); m = fq > 40
    cen = (F[:, m] * np.log2(fq[m])).sum(1) / (F[:, m].sum(1) + 1e-20); lev = db(np.array([(K[a0 + SR // 2 + k * hop:a0 + SR // 2 + (k + 2) * hop] ** 2).sum() for k in range(n)])); sm = np.ones(8) / 8
    cs, ls = np.convolve(cen, sm, 'valid'), np.convolve(lev, sm, 'valid'); on = ls > ls.max() - 25; r['move'] = np.percentile(cs[on], 95) - np.percentile(cs[on], 5); r['swell'] = np.percentile(ls[on], 95) - np.percentile(ls[on], 5)
    q = min(len(lev), len(ls) + 4); r['flutter'] = float(np.std((lev[4:4 + len(ls)] - ls[:len(lev[4:4 + len(ls)])])[on[:len(lev[4:4 + len(ls)])]]))
    b = int(.46875 * SR); st = kw(T[3]); hits = [db((st[a0 + k * b:a0 + k * b + b // 2] ** 2).sum()) for k in range(8)]; r['hits'] = max(hits[1:]) - min(hits[1:])
    first = T[0][:2 * SR]; r['dirt'] = dirt(first[a0:], T[7][a0:]); d = kw(T[8])[a0:]; f = kw(first)[a0:]; g = (d * f).sum() / ((d * d).sum() + 1e-20); r['wet'] = db(((f - g * d) ** 2).sum()) - db(((g * d) ** 2).sum())
    up = a0 + int(7.95 * SR); ref = db(e[up - SR // 2:up].mean()); step = SR // 50; t = [db(e[up + k * step:up + (k + 1) * step].mean()) for k in range(147)]; under = [k for k in range(147) if max(t[k:]) < ref - 30]; r['tail'] = (under[0] if under else 147) * .02
    ten = SR // 100; lv = np.array([(T[2][a0 + k * ten:a0 + (k + 1) * ten] ** 2).sum() for k in range(140)]); top = lv.max(); r['rise'] = float(np.argmax(lv >= .9 * top) * 10); r['punch'] = db(lv[:5].mean()) - db(lv[20:60].mean())
    held = np.array([(K[a0 + k * ten:a0 + (k + 1) * ten] ** 2).sum() for k in range(100)]).max(); kt = kw(T[9]); r['tap'] = db(np.array([(kt[a0 + k * ten:a0 + (k + 1) * ten] ** 2).sum() for k in range(90)]).max()) - db(held)
    B = db(bs) - db(bs.sum())
    for n_, v in zip(COLS[20:27], B): r[n_] = v
    r['bright'] = centre(body); P = Pl.sum(1); r['slope'] = np.polyfit(range(4), [db(P[(FQ >= f0) & (FQ < 2 * f0)].sum()) for f0 in (1000, 2000, 4000, 8000)], 1)[0]
    return [r[c_] for c_ in COLS]
def build():  # the big tables are compiled once, the rest when something in the engine changed
    O = '/tmp/synths117-o/'; os.makedirs(O, exist_ok=True); src = ['engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', 'dev/bench/synths117.cpp']; heads = max(os.path.getmtime('engine/' + f) for f in os.listdir('engine') if f.endswith('.h')); jobs = []
    for s in src:
        o = O + os.path.basename(s) + '.o'; need = max(os.path.getmtime(s), max(heads, os.path.getmtime('dev/bench/versions117.h')) if 'bench' in s else os.path.getmtime('engine/Imprint.h'))
        if not os.path.exists(o) or os.path.getmtime(o) < need: jobs.append(subprocess.Popen(['g++', '-std=c++17', '-O3', '-march=native', '-w', '-I.', '-c', s, '-o', o]))
    assert all(j.wait() == 0 for j in jobs)
    if jobs or not os.path.exists('/tmp/synths117'): subprocess.run('g++ %s*.o -lpthread -o /tmp/synths117' % O, shell=True, check=True)
def lane(a):
    k, names = a; p = subprocess.Popen(['/tmp/synths117', str(k), '4'] + names, stdout=subprocess.PIPE); out = []
    while True:
        head = p.stdout.readline().decode()
        if not head: break
        i, name, cat, seq, sub, one, n = head.rstrip('\n').split('|'); raw = p.stdout.read(int(n) * 8); x = np.frombuffer(raw, np.float32).reshape(-1, 2).astype(np.float64); assert len(x) == N, (name, len(x))
        out.append([int(i), name, int(cat), int(seq), sub] + measure(x, one == '1'))
    assert p.wait() == 0; return out
if __name__ == '__main__':
    build()
    with Pool(4) as pool: rows = sorted(sum(pool.map(lane, [(k, sys.argv[2:]) for k in range(4)]), []))
    with open(sys.argv[1], 'w') as f:
        f.write('\t'.join(['nr', 'name', 'cat', 'seq', 'sub'] + COLS) + '\n')
        for r in rows: f.write('\t'.join([str(v) for v in r[:5]] + ['%.2f' % v for v in r[5:]]) + '\n')
    print(len(rows), 'presets measured')
