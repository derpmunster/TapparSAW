"""Makes Cutoff close a draft's top again: python3 dev/run-dnb/open.py <in> <out> [rounds]
The judge found on 2027-01-02 that the knob hardly changed the brightness of most drafts: a wave or envelope swung the filter over 8 kHz in any case, and the distortion behind it made the top anew. This searches, sound by sound and near where the designer put them,
Cutoff, what moves it, the distortion, the filter's own drive, the compressor and two EQ bands, until the top and bite are on target AND the top falls by 7 dB when Cutoff goes down an octave and by 18 for two. Sounds it cannot help keep what they had; the last column is what is left to miss (0: nothing)."""
import os, random, re, sys; root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path.insert(0, root + '/dev/bench'); import dnb, numpy as np
src, dst = sys.argv[1:3]; rounds = int(sys.argv[3]) if len(sys.argv) > 3 else 6; dnb.BEATS = 4; dnb.N = int(4 * 60 / 174 * dnb.SR); R = random.Random(3)
head, S, sub = [], {}, False; lines = open(src, encoding='utf-8').read().rstrip('\n').split('\n')
for l in lines:
    if l[0] == '#': sub = l.startswith('# subs')
    elif not sub: n, *kv = l.split('|'); S[n] = [x.split('=', 1) for x in kv]
def text(n, d): return n + '|' + '|'.join(f'{a}={b}' for a, b in d.items())
def parts(x): f, M, Q = dnb.spectra(x); T = M + Q; z = lambda a, b: T[(f >= a) & (f < b)].sum(); return dnb.db(np.array([z(2500, 8000), z(800, 2500), z(200, 18000)])), dnb.db(z(20, 18000))
def score(n, d, a, b, c):
    slow = re.search(r'horn|reese|tide|silo|quarry|sail|undertow|bellows|giant|siren|lighthouse|ships|cargo|comb|floorboard', n, re.I); (p, t), (q, _), (r, _) = a, b, c; top, bite = p[0] - t, p[1] - t; out = lambda v, lo, hi: max(0, lo - v, v - hi)
    return out(top, -28.5 if slow else -23, -13) + out(bite, -17.3, -8.7) + 1.2 * max(0, 7 - (p[0] - q[0])) + .6 * max(0, 18 - (p[0] - r[0])) + .5 * max(0, (p[2] - r[2]) - 16)
def moved(d, far):
    d = dict(d); f = lambda k, df: float(d.get(k, df)); g = lambda s: R.gauss(0, s * far)
    def put(k, v, lo, hi): d[k] = round(min(hi, max(lo, v)), 3)
    if R.random() < .8: d['Cutoff'] = round(min(5000, max(450, f('Cutoff', 2000) * 2 ** g(.6))))
    for i in '23':
        for to, am in ((f'L{i}To', f'L{i}Amt'), (f'L{i}To2', f'L{i}Amt2')):
            if d.get(to) in ('4',) and R.random() < .6: v = f(am, 0); put(am, v * 2 ** g(.5), *sorted((np.sign(v) * .15, np.sign(v) * .6)))
    if R.random() < .5: put('FEnv', f('FEnv', 0) * 2 ** g(.5), -.5, .5)
    if R.random() < .7: put('DistMix', f('DistMix', 0) * 2 ** (g(.8) - .3 * far), .1, .6)
    if R.random() < .5: put('DistDrive', f('DistDrive', .4) * 2 ** g(.4), .15, .8)
    if R.random() < .5: put('FDrive', f('FDrive', .15) + g(.25), 0, .8)
    if R.random() < .6: put('E2G', f('E2G', 0) + g(2.5), -2, 8)
    if R.random() < .6: d['EHiF'] = 3500; put('EHiG', f('EHiG', 0) + g(3), 0, 8)
    if R.random() < .3: put('Reso', f('Reso', .15) + g(.12), .03, .5)
    if R.random() < .4: put('C3Up', f('C3Up', .6) + g(.25), 0, .8)
    return d
best = {n: (None, dict(kv)) for n, kv in S.items()}; tmp = dst + '.tmp'; os.environ['SYNTHS117'] = os.path.abspath(tmp); first = {}
for r in range(rounds + 1):
    C = [(n, d if i < 0 else moved(d, 1.3 if r < 3 else .7)) for n, (s, d) in best.items() if s is None or s > .3 for i in (range(-1, 0) if r == 0 else range(10))]
    if not C: break
    open(tmp, 'w').write('\n'.join(text(f'Init@t{i}', d) for i, (n, d) in enumerate(C)) + '\n'); X = dnb.play([(f'Init@t{i}', 31, 1, [('Cutoff', max(20, float(d['Cutoff']) * m))]) for i, (n, d) in enumerate(C) for m in (1, .5, .25)])
    for i, (n, d) in enumerate(C):
        s = score(n, d, *(parts(x) for x in X[3 * i:3 * i + 3]))
        if best[n][0] is None: first[n] = s
        if best[n][0] is None or s < best[n][0]: best[n] = (s, d)
    print('round', r, 'missing in the middle %.1f, still missing %d' % (np.median([b[0] for b in best.values()]), sum(b[0] > .3 for b in best.values())), flush=True)
os.remove(tmp); open(dst, 'w', encoding='utf-8').write('\n'.join(text(l.split('|')[0], best[l.split('|')[0]][1]) if l.split('|')[0] in best else l for l in lines) + '\n')
for n, (s, d) in best.items(): print('%-24s %5.1f -> %4.1f' % (n[5:], first[n], s))
