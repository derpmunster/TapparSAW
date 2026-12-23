"""1.16: the 67 acoustic piano presets through the nine checks of the prompt (the pianos' own; the guitars have guitars116.py). Measures, then says what fails.

    python3 dev/bench/pianos116.py <table.tsv> [--hear]        needs /tmp/p116k (pianos116.cpp) and /tmp/play116 (play116.cpp); --hear also asks the listening program (YAMNet, see realsolo.py)
    python3 dev/bench/pianos116.py <table.tsv> --check         only says again what a table holds

 1 the overtones stand still in every register (pianos116.cpp, `swimP`: 1.0 cents below C3, .6 to B3, .7 to C5), without room and echo        2 low fifths and octaves are clear: a chord sounds nothing its notes don't sound alone, and no more low middle than recorded pianos (110 to 330 Hz against 330 to 3000 on C2, F sharp 2, C3: -9 to +9 dB)
 3 fingers, felt and mechanism fit the microphones' place, and the place fits the name        4 soft to loud it gets brighter the way a real piano does        5 two equal strokes are close and never the same
 6 the pedal rings through all the strings and clears when it comes up        7 one room: the farther the microphones, the more of it        8 within 1 dB of its neighbours in loudness        9 the listening program hears a piano, never an electric one, low, middle, high"""
import csv, json, os, statistics as st, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
import numpy as np
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), 'tools']
BENCH, PLAY, W = os.environ.get('BENCH', '/tmp/p116k'), os.environ.get('PLAY', '/tmp/play116'), os.environ.get('PIANOS_TMP', '/tmp/work/p116/five')
SR = 48000
UP = int(os.environ.get('SHIFT', 0))  # SHIFT=2: the whole table on other keys, for a second round that is not the first one again
WOBBLE, FORCE = [k + UP for k in (26, 33, 40, 47, 50, 53, 57, 60, 64, 67, 71, 79)], [k + UP for k in (36, 48, 60, 72)]
STILL = '53=0 49=0 45=0'  # no room, no echo, no chorus: an echo is a second stroke, and a long hall moves like any hall
def wav(f):
    b = open(f, 'rb').read(); return np.frombuffer(b[44:], '<f4').reshape(-1, 2).astype(float)
def heard(*a):
    f = play(*a); x = wav(f); os.remove(f); return x
def bench(*a, **env): return list(csv.DictReader(subprocess.run([BENCH, *map(str, a)], capture_output=True, text=True, env=dict(os.environ, NONOISE='1', **env)).stdout.split('\n'), delimiter='\t'))
def play(name, events, tag, tail=2, set_=''):
    """The file of a preset that plays these events; `heard` reads and removes it (67 presets fill a disk)."""
    e, o = f'{W}/{tag}.txt', f"{W}/{tag}_{name.replace(' ', '_')}{'_' + set_.replace(' ', '_').replace('=', '-') if set_ else ''}.wav"
    if not os.path.exists(e) or open(e).read() != events: open(e, 'w').write(events)
    subprocess.run([PLAY, name, e, o, str(tail)], env=dict(os.environ, SET=set_), check=True); return o
def db(x): return 10 * np.log10((np.asarray(x) ** 2).mean() + 1e-15)
def ev(L): return '\n'.join(f'{t:.4f} {w} {k} {v:.3f}' for t, w, k, v in sorted(L)) + '\n'
CHORD = lambda ks, at, off, v: [(at + .002 * i, 'on', k + UP, v) for i, k in enumerate(ks)] + [(off, 'off', k + UP, 0) for k in ks]
def growl(x, at, alone, to):
    """What a chord sounds between 25 and 2000 Hz that none of its notes sounds alone, dB against all of it: no string plays that, only something bent makes it. `at`: where the chord starts, `alone`: where each of its notes starts."""
    n = int(to * SR); w = np.hanning(n)[:, None]; P = lambda t: (abs(np.fft.rfft(x[int((t + .3) * SR):int((t + .3) * SR) + n] * w, axis=0)) ** 2).sum(1); f = np.fft.rfftfreq(n, 1 / SR); ok = (f > 25) & (f < 2000); r = int(5 / f[1])
    c, s = P(at), sum(P(t) for t in alone); wide = np.lib.stride_tricks.sliding_window_view(np.pad(s, r), 2 * r + 1).max(1); return 10 * np.log10(np.maximum(0, c - 4 * wide)[ok].sum() / c[ok].sum() + 1e-9)
def one(n):
    r = {}
    # 2: low fifths and octaves, held; and one chord to set against recorded notes (C2, F sharp 2, C3)
    L = [((36, 43, 48), 0.), ((33, 40, 45), 14.), ((29, 36, 41), 28.), ((31, 38, 43), 42.)]; x = heard(n, ev([e for ks, t in L for q in (CHORD(ks, t, t + 2.6, .7), *(CHORD((k,), t + 3.5 * (i + 1), t + 3.5 * (i + 1) + 2.6, .7) for i, k in enumerate(ks))) for e in q]), 'low5', .5, '53=0 49=0'); r['growl'] = max(growl(x, t, [t + 3.5 * (i + 1) for i in range(3)], 2.) for _, t in L)
    x = heard(n, ev(CHORD((36, 42, 48), 0, 2, .7)), 'mud', .2); r['mud'] = mud(x[:int(1.5 * SR)])
    # 6: a chord under the pedal, let go after a second, the pedal up after three; and the same chord held by the fingers. Without room and echo: 53 = RvMix, 49 = DlMix
    c = (48, 55, 64); a = ev(CHORD(c, 0, 1, .6) + [(.3, 'pedal', 1, 0), (3., 'pedal', 0, 0)]); b = ev(CHORD(c, 0, 3, .6)); dry = '53=0 49=0 190=0'; p, h = heard(n, a, 'ped', 2.2, dry), heard(n, b, 'held', 2.2, dry); g = lambda x, s, t: db(x[int(s * SR):int(t * SR)])
    r['rings'] = g(p, 2.4, 2.95) - g(h, 2.4, 2.95); r['clears'] = g(p, 3.6, 3.8) - g(p, 2.7, 2.95); r['others'] = db(p[int(.6 * SR):int(2.9 * SR)] - h[int(.6 * SR):int(2.9 * SR)]) - g(h, .6, 2.9)
    # 7: a short chord with its room and without
    s = ev(CHORD((48, 60, 64, 67), 0, .2, .7)); w, d = heard(n, s, 'room', 2.5), heard(n, s, 'room', 2.5, '53=0'); k = min(len(w), len(d)); r['room'] = db(w[:k] - d[:k]) - db(d[:k]); e = lambda t: g(w, t, t + .1); r['left1s'] = e(1.2) - e(0)
    # 9: for the listening program
    for t in ('low', 'middle', 'high'): play(n, open(f'{W}/{t}_chords.txt').read(), t + '_chords', 2.5)
    return r
def mud(x):
    f = np.fft.rfftfreq(len(x), 1 / SR); P = sum(abs(np.fft.rfft(x[:, c])) ** 2 for c in range(x.shape[1])); q = lambda a, b: P[(f >= a) & (f < b)].sum(); return 10 * np.log10(q(110, 330) / q(330, 3000))
def measure(names, model, mics, cat, own, hear):
    import pieces_116 as P
    for t in ('low', 'middle', 'high'): open(f'{W}/{t}_chords.txt', 'w').write('\n'.join('%.4f %s %d %.3f' % (a, w, k if w == 'pedal' else k + UP, v) for a, w, k, v in P.play(t + ' chords')) + '\n')
    R = {n: dict(name=n, model=model[n], mics=mics[n], cat=cat[n], own=own[n]) for n in names}
    for r in bench('presets', .7, ','.join(map(str, WOBBLE)), SET=STILL): R[r['name']].setdefault('sw', []).append((float(r['key']), float(r['swimP'])))
    soft, loud = bench('presets', .4, ','.join(map(str, FORCE))), bench('presets', 1, ','.join(map(str, FORCE)))
    for a, b in zip(soft, loud): R[a['name']].setdefault('br', []).append(float(b['cen']) / float(a['cen'])); R[a['name']].setdefault('dy', []).append(float(b['loud']) - float(a['loud']))
    for l in subprocess.run([BENCH, 'loud'], capture_output=True, text=True).stdout.split('\n'):
        if l: n, a, b = l.split('\t'); R[n]['loud'], R[n]['peak'] = float(a), float(b)
    with ThreadPoolExecutor(4) as ex:
        for n, r in zip(names, ex.map(one, names)): R[n].update(r)
        S = dict(zip(names, ex.map(lambda n: bench('strokes', n, .7, 4, 48 + UP, 72 + UP, 12), names)))
        N = dict(zip(names, ex.map(lambda n: [r for r in csv.DictReader(subprocess.run([BENCH, 'keys', n, '.7', str(55 + UP), str(65 + UP), '5'], capture_output=True, text=True).stdout.split('\n'), delimiter='\t')], names)))
    for n, r in R.items():
        d, e = [], []
        for k in (str(48 + UP), str(60 + UP), str(72 + UP)):
            q = [s for s in S[n] if s['key'] == k]
            for i in range(len(q)):
                for j in range(i): o = [abs(float(q[i][f'lev{h}']) - float(q[j][f'lev{h}'])) for h in range(2, 8) if float(q[i][f'lev{h}']) > -45]; d.append(st.mean(o) if o else 0); e.append(abs(float(q[i]['loud']) - float(q[j]['loud'])))
        r['same_ov'], r['same_loud'] = st.median(d), max(e); r['keyup'] = st.mean(float(q['release']) for q in N[n])
        for t, a, b in (('wob_low', 0, 47), ('wob_mid', 48, 59), ('wob_c4', 60, 72), ('wob_top', 73, 108)): v = [x for k, x in r['sw'] if a <= k <= b]; r[t], r[t + 'x'] = st.median(v), max(v)
        r['bright'], r['dyn'] = st.median(r.pop('br')), st.median(r.pop('dy')); del r['sw']
    if hear:
        import guitars116_hear as H
        from multiprocessing import Pool
        F = [f"{W}/{t}_chords_{n.replace(' ', '_')}.wav" for n in names for t in ('low', 'middle', 'high')]; ix = {c: i for i, c in enumerate(H.classifier()[0])}
        with Pool(4) as pool: M = [m for _, m in pool.map(H.one, F, chunksize=4)]
        for i, n in enumerate(names):
            for j, t in enumerate(('low', 'mid', 'high')): m = M[3 * i + j]; R[n]['p_' + t], R[n]['e_' + t] = float(m[ix['Piano']]), float(m[ix['Electric piano']]); k = np.argsort(-m); R[n]['top_' + t] = next(c for c in (H.classifier()[0][q] for q in k) if c not in ('Music', 'Musical instrument', 'Keyboard (musical)'))
    return R
if __name__ == '__main__':
    table = sys.argv[1]; from pianos116_check import report
    if '--check' not in sys.argv:
        from rows_116 import Rows
        rows = Rows(); names = [n for n in rows.names if rows.model(n) in (4, 5, 6)]; model = {n: rows.model(n) for n in names}; mics = {n: int(rows.num(n, 'Mics') if rows.get(n) and any(k == 'Mics' for k, _ in rows.r[n]['set']) else 2) for n in names}
        cat = {n: rows.r[n]['cat'] for n in names}; own = {n: int(rows.r[n]['seq'] != '0') for n in names}  # own: it plays by itself
        R = measure(names, model, mics, cat, own, '--hear' in sys.argv); keys = list(dict.fromkeys(k for r in R.values() for k in r))
        with open(table, 'w') as f: print('\t'.join(keys), file=f); [print('\t'.join(f'{r.get(k, ""):.3f}' if isinstance(r.get(k), float) else str(r.get(k, '')) for k in keys), file=f) for r in R.values()]
    report(table)
