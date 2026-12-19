#!/usr/bin/env python3
"""What does a knob really do to a preset? Nobody listens here, so the demo songs choose their automation from this: a preset plays
one note per quarter second while one knob travels its range, and per note the brightness (spectral centroid) and the level are measured.
Prints the travel in octaves, the level range in dB, and the part of the range where most of the change happens.
Usage: python3 dev/bench/knob16.py "Preset" key [Param lo hi ...]   (default: a set of usual knobs). Needs /tmp/render_16 (tools/demo_16.py builds it)."""
import subprocess, numpy as np, re, os, sys
src = open('engine/Params.h').read(); IDS = [x.strip() for x in re.sub(r'//.*', '', src[src.index('enum Param {') + 12:src.index('NumParams')]).split(',') if x.strip()]; P = {n: i for i, n in enumerate(IDS)}
RATIO = ('Cutoff', 'FDec', 'ADec', 'ARel', 'AAtt', 'MSpeed')
USUAL = [('Cutoff', 100, 12000), ('Reso', 0, .7), ('FEnv', 0, 1), ('FDec', 60, 1500), ('MAmount', 0, 1), ('MShift', -12, 12), ('MStrike', 0, 1), ('MBody', 0, 1), ('O1Detune', .03, .6), ('DistMix', 0, .8), ('PhMix', 0, .7), ('ChMix', 0, .7)]
def probe(preset, key, param, lo, hi, n=24, extra=''):
    geo = param in RATIO; L = ['song 240 %d -15' % (n + 2), 'track 0 0 0 %s%s' % (preset, extra)] + ['note 0 %d .85 %d 0.8' % (i, key) for i in range(n)] + ['ramp 0 0 %d %d %g %g %d' % (n, P[param], lo, hi, geo)]
    f = '/tmp/knob16.%d' % os.getpid(); open(f + '.txt', 'w').write('\n'.join(L) + '\n'); os.makedirs(f, exist_ok=True)
    subprocess.run(['/tmp/render_16', f + '.txt', f + '.wav', f], check=True, capture_output=True)
    x = np.fromfile(f + '/0.f32', dtype=np.float32).reshape(-1, 2).mean(1); hop = 12000; fr = np.fft.rfftfreq(hop, 1 / 48000); c = []; l = []
    for i in range(n):
        w = x[i * hop:(i + 1) * hop]; sp = np.abs(np.fft.rfft(w * np.hanning(hop))); c.append(np.log2((sp * fr).sum() / (sp.sum() + 1e-20) + 1e-9)); l.append(10 * np.log10((w ** 2).mean() + 1e-12))
    c = np.array(c); l = np.array(l); val = [lo * (hi / lo) ** ((i + .5) / n) if geo else lo + (hi - lo) * (i + .5) / n for i in range(n)]
    ok = l > l.max() - 10; cs = np.where(ok, c, np.nan); a, b = np.nanmin(cs), np.nanmax(cs); travel = b - a
    inside = [i for i in range(n) if ok[i] and a + .1 * travel <= c[i] <= a + .9 * travel] or [0, n - 1]
    return travel, l[ok].max() - l[ok].min(), val[max(0, min(inside) - 1)], val[min(n - 1, max(inside) + 1)], c[ok][-1] - c[ok][0]
if __name__ == '__main__':
    preset, key = sys.argv[1], int(sys.argv[2]); a = sys.argv[3:]; todo = [(a[i], float(a[i + 1]), float(a[i + 2])) for i in range(0, len(a), 3)] or USUAL
    for param, lo, hi in todo:
        t, d, x0, x1, way = probe(preset, key, param, lo, hi); print('%-16s %-9s brightness travels %4.1f oct (%+.1f from low to high), level %4.1f dB, most of it between %g and %g' % (preset[:16], param, t, way, d, round(x0, 3), round(x1, 3)))
