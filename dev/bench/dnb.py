"""The targets for drum and bass basses, all in one table (2027-01-02). Plays each sound through dev/listening/play.cpp, built as /tmp/listening-play by pairs.py.

    SYNTHS117=<changes file> python3 dev/bench/dnb.py [-macros | -load | -mix "<phrase>"] [names...]        "Init@Name", "Name@new" or a preset's name; none: every sound of the changes file. Names of subs begin with sub: ("sub:Pure Sub"); in a changes file a line "# subs" makes the rest subs

Held notes on E1 G1 A1 D2 E2 A2, hard, and G1 soft
With -macros: what the eight macros and the mod wheel do. With -mix: a phrase of dev/listening/phrases.py beside its drums. What a column means:
  low body bite top air   power of 90-250, 250-800, 800-2500, 2500-8000, 8000-15000 Hz on G1, dB against all of it (20 Hz to 18 kHz)
  <30    power under 30 Hz          sub    how far the sub's tone (the strongest under 130 Hz) differs over the six keys, dB; ! when it falls while the line climbs
  side   sides against middle under 120 Hz     mono   what is lost when both sides are added, dB over 150 Hz and up
  front  ms until what lies over 200 Hz (a sub: all of it) is at 70 % of its level    punch   first 60 ms against the rest, dB    crest   peak against average
  move   how much the bands from 200 Hz to 8 kHz rise and fall, dB       soft   how much darker a soft note is, dB in bite and top
  dry    what the sound keeps under 90 Hz with Low end at 0, dB against with it
A * is a target missed. The targets are in `dev/run-dnb/README.md`."""
import os, re, subprocess, sys, tempfile, numpy as np
SR = 48000; KEYS = (28, 31, 33, 38, 40, 45); BEATS = 6; db = lambda x: 10 * np.log10(np.maximum(x, 1e-14))
BANDS = dict(low=(90, 250), body=(250, 800), bite=(800, 2500), top=(2500, 8000), air=(8000, 15000))
def play(rows, env=None):  # [(version, key, velocity, [(setting, value)])]
    with tempfile.TemporaryDirectory() as d:
        t = []
        for i, (n, k, v, kn) in enumerate(rows): t += [f'clip {d}/{i}.f32 174 {n}', f'n 0 {BEATS} {v} {k}'] + [f'k -1 99 {s} {x} {x}' for s, x in kn] + [f'end {BEATS} .3']
        subprocess.run(['/tmp/listening-play'], input='\n'.join(t).encode(), check=True, env=dict(os.environ, **(env or {})))
        return [np.fromfile(f'{d}/{i}.f32', np.float32).reshape(-1, 2).astype(float) for i in range(len(rows))]
N = int(BEATS * 60 / 174 * SR)
def spectra(x):
    a = x[2400:2400 + N]; w = np.hanning(len(a)); m, s = a.mean(1), (a[:, 0] - a[:, 1]) / 2
    return np.fft.rfftfreq(len(a), 1 / SR), np.abs(np.fft.rfft(m * w)) ** 2, np.abs(np.fft.rfft(s * w)) ** 2
def over(x, lo): X = np.fft.rfft(x); X[np.fft.rfftfreq(len(x), 1 / SR) < lo] = 0; return np.fft.irfft(X, len(x))
def rms(x, ms): n = int(ms * SR / 1000); c = np.concatenate([[0], np.cumsum(x ** 2)]); return np.sqrt(np.maximum(0, c[n:] - c[:-n]) / n)
def measure(x, sub, low):
    f, M, S = spectra(x); T = M + S; z = lambda A, lo, hi: A[(f >= lo) & (f < hi)].sum(); tot = z(T, 20, 18000); r = {k: db(z(T, *b) / tot) for k, b in BANDS.items()}; r['<30'] = db(z(T, 15, 30) / tot)
    r['side'] = db(z(S, 20, 120) / z(M, 20, 120)); r['mono'] = -db(z(M, 150, 18000) / z(T, 150, 18000)); m = x[2400:2400 + N].mean(1)
    e = rms(m if sub else over(m, 200), 20 if sub else 4); lv = np.median(e[int(.06 * SR):int(.25 * SR)]); r['front'] = np.argmax(e > .7 * lv) / SR * 1000
    r['punch'] = 20 * np.log10(rms(m, 12)[:int(.05 * SR)].max() / np.sqrt((m[int(.15 * SR):int(.8 * SR)] ** 2).mean() + 1e-12)); r['crest'] = 20 * np.log10(np.abs(x).max() / np.sqrt((m ** 2).mean()))
    W = 2048; j = range(4800, N - W, 720); F = np.array([np.abs(np.fft.rfft(m[i:i + W] * np.hanning(W))) ** 2 for i in j]); ff = np.fft.rfftfreq(W, 1 / SR); c = 200 * 2 ** (np.arange(17) / 3)
    D = np.array([db(F[:, (ff >= a / 1.12) & (ff < max(a * 1.12, a / 1.12 + 24))].sum(1)) for a in c]).T; keep = D.mean(0) > D.mean(0).max() - 40; r['move'] = D[:, keep].std(0).mean(); g = lambda q: q if q > 0 else 0
    z2 = (f > 30) & (f < 130); r['_f'] = f[z2][T[z2].argmax()]; r['_l'] = db(z(M, 30, 130)) ; r['peak'] = 20 * np.log10(np.abs(x).max()); return r
COLS = ['low', 'body', 'bite', 'top', 'air', '<30', 'sub', 'side', 'mono', 'front', 'punch', 'crest', 'move', 'soft', 'dry', 'peak']
def missed(k, v, sub, name):
    slow = re.search(r'horn|reese', name, re.I)
    if k == '<30': return v > -25
    if k == 'sub': return abs(v) > 1.5
    if k == 'side': return v > -30
    if k == 'mono': return v > (.5 if sub else 1.5)
    if sub: return False
    if k == 'top': return not (-30 if slow else -24) <= v <= -12
    if k == 'bite': return not -18 <= v <= -8
    if k == 'front': return v > 10 and not slow
    return False
def table(names):
    rows = []
    for n, s in names: rows += [(n, k, 1, []) for k in KEYS] + [(n, 31, .5, []), (n, 31, 1, [('LowEnd', 0)])]
    X = play(rows); out = []
    for i, (n, s) in enumerate(names):
        q = [measure(x, s, 0) for x in X[i * 8:i * 8 + 8]]; r = dict(q[1]); lv = np.array([a['_l'] for a in q[:6]]); r['sub'] = lv.max() - lv.min(); fs = [a['_f'] for a in q[:6]]; r['fall'] = any(b < a * .9 for a, b in zip(fs, fs[1:]))
        t = lambda a: np.logaddexp(a['bite'] * .2303, a['top'] * .2303) / .2303; r['soft'] = t(q[6]) - t(q[1]); r['dry'] = q[7]['_l'] - q[1]['_l']; r['name'] = n; r['is'] = s; out.append(r)
    return out
MACROS = ('XTone', 'XWeight', 'XAttack', 'XLength', 'XWidth', 'XMotion', 'XGrit', 'XSpace')
def shape(x):  # a picture of the sound: third octaves over 12 pieces of the note and its end, dB, sides apart
    a = x[2400:2400 + N + 9600]; n = len(a) // 14; w = np.hanning(n)[:, None]; f = np.fft.rfftfreq(n, 1 / SR); c = 40 * 2 ** (np.arange(26) / 3); P = []
    for q in (a.mean(1), (a[:, 0] - a[:, 1]) / 2): F = np.abs(np.fft.rfft(np.stack([q[i * n:(i + 1) * n] for i in range(14)], 1) * w, axis=0)) ** 2; P.append(np.stack([F[(f >= z / 1.13) & (f < z * 1.13)].sum(0) for z in c]))
    P = db(np.array(P)); return np.maximum(P, P.max() - 50)
def macros(names):  # how far each macro moves the sound at its two ends, dB on average, and the peak it ends with
    rows = [(n, 31, 1, []) for n, _ in names] + [(n, 31, 1, [(m, v)]) for n, _ in names for m in MACROS for v in (-1, 1)] + [(n, 31, 1, [('Wheel', 1)]) for n, _ in names]; X = play(rows); L = len(names)
    print('%-26s' % 'change at -100 / +100 %', *('%11s' % m[1:] for m in MACROS), '      Wheel')
    for i, (n, _) in enumerate(names):
        o = shape(X[i]); g = lambda x: '%4.1f%s' % (np.abs(shape(x) - o).mean(), '!' if np.abs(x).max() > 1.0 else ' '); q = X[L + i * 16:L + i * 16 + 16]
        print('%-26s' % n.split('@')[-1][:26], *('%5s/%5s' % (g(q[2 * k]), g(q[2 * k + 1])) for k in range(8)), ' ', g(X[L + L * 16 + i]))
def mix(names, phrase):  # with drums, for the one who judges. phone: what is left of the loudness with everything under 200 Hz cut; kick and snare: drums against bass where they hit, 45-110 Hz and 1.5-6 kHz
    sys.path[:0] = [os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'listening')]; import pairs; from phrases import PHRASES
    bpm, beats, tail, _, _, rows = PHRASES[phrase]; loop = [r for r in rows if r[0].startswith('drums/')][0]; (a, n, less, _), = loop[2]; f = SR * 60 / bpm; os.environ['ALONE'] = '1'
    with tempfile.TemporaryDirectory() as d: X = pairs.render([(m, phrase) for m, _ in names], os.environ.get('SYNTHS117', '/dev/null'), d)
    print('%-26s %7s %7s %7s %7s' % (phrase, 'phone', 'kick', 'snare', 'peak'))
    for (m, _), x in zip(names, X):
        x = x * 10 ** ((-16 - pairs.lufs(x)) / 20); b = x * pairs.kicked(len(x), 60 / bpm, [(a, a + n, True)], less); dr = pairs.drums(loop[0], a, n, bpm, len(x)) * loop[1]; l = int(.05 * SR); r = []
        for hits, lo, hi, long in (((0, 2.5), 45, 110, .07), ((1, 3), 1500, 6000, .06)):
            e = [[], []]
            for bar in range(a, a + n, 4):
                for h in hits:
                    i = l + int((bar + h) * f); 
                    for k, y in enumerate((dr, b)): s = y[i:i + int(long * SR)].mean(1); S = np.abs(np.fft.rfft(s, 9600)) ** 2; q = np.fft.rfftfreq(9600, 1 / SR); e[k].append(S[(q >= lo) & (q < hi)].sum())
            r.append(db(np.mean(e[0]) / np.mean(e[1])))
        y = np.stack([over(x[:, c], 200) for c in (0, 1)], -1); print('%-26s %7.1f %7.1f %7.1f %7.1f' % (m.split('@')[-1][:26], pairs.lufs(y) - pairs.lufs(x), *r, 20 * np.log10(np.abs(x).max())))
def load(names):  # one key held for 24 s, how much of one core it takes, the middle of three tries
    import time
    with tempfile.TemporaryDirectory() as d:
        for n, _ in names:
            T = []
            for _ in range(3): t = time.time(); subprocess.run(['/tmp/listening-play'], input=f'clip {d}/a.f32 120 {n}\nn 0 48 1 31\nend 48 0'.encode(), check=True); T.append(time.time() - t)
            print('%-26s %5.2f %%' % (n.split('@')[-1][:26], 100 * sorted(T)[1] / 24))
def show(out):
    print('%-26s' % '', *('%7s' % c for c in COLS))
    for r in out:
        short = r['name'].split('@')[-1] if r['name'].startswith('Init@') else r['name']
        print('%-26s' % short[:26], *(('%6.1f' % r[c]) + ('!' if c == 'sub' and r['fall'] else '*' if missed(c, r[c], r['is'], short) else ' ') for c in COLS))
if __name__ == '__main__':
    a = sys.argv[1:]; what = a.pop(0) if a and a[0] in ('-macros', '-mix', '-load') else ''; phrase = a.pop(0) if what == '-mix' else ''; names = [(n[4:], True) if n.startswith('sub:') else (n, False) for n in a]
    if not names:
        s = False
        for l in open(os.environ['SYNTHS117'], encoding='utf-8'):
            if l.startswith('# subs'): s = True
            elif l.startswith('# solo'): s = False
            elif '|' in l and l[0] != '#': names.append((l.split('|')[0], s))
    load(names) if what == '-load' else macros(names) if what == '-macros' else mix(names, phrase) if what == '-mix' else show(table(names))
