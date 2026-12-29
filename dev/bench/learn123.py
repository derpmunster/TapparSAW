"""What many recordings of a real analog synth have in common (1.23), the owner's rule since 2026-12-29: learn a sound from many recordings, never from one.

    python3 dev/bench/learn123.py <folder of wavs named ..._preset_NN_KK_NOTE.wav>     WaivOps SYN-SE1 (zenodo 13993751, CC BY 4.0): 40 sounds of a three-oscillator synth with a ladder filter, 25 keys each
    python3 dev/bench/learn123.py --drafts <changes file> name ...                     the same numbers for drafts of ours, played on the same keys

One line for a sound, the middle value of its keys, so what one key or one take has falls out: attack (ms to -3 dB), level at .1/.3/1 s against the loudest (dB), how high its partials
reach at 30 ms/.15/.6 s (in partials: the highest one within 12 dB of a saw's), sub (under the key's own tone against it, dB), beat (how much the level of partials 2 to 6 moves, dB), side (dB against the middle)."""
import glob, os, re, sys, subprocess, tempfile, numpy as np
from scipy.io import wavfile
from concurrent.futures import ProcessPoolExecutor
N = {n: i for i, n in enumerate('C C# D D# E F F# G G# A A# B'.split())}
def load(f):
    r, x = wavfile.read(f); x = x.astype(float) / (32768 if x.dtype == np.int16 else 1); return r, x if x.ndim > 1 else np.stack([x, x], 1)
def look(r, x, key):
    m = x.mean(1); s = (x[:, 0] - x[:, 1]) / 2; f = 440 * 2 ** ((key - 69) / 12); w = int(.01 * r); on = np.argmax(np.abs(m) > .02 * np.abs(m).max()); m, s = m[on:], s[on:]
    e = np.sqrt(np.convolve(m ** 2, np.ones(4 * w) / (4 * w))[::w] + 1e-12); d = 20 * np.log10(e / e.max()); at = lambda t: d[min(int(t * 100) + 2, len(d) - 1)]
    def partials(t, L=.08):
        a = int(t * r); y = m[a:a + int(L * r)]; q = d[int(t * 100):int((t + L) * 100)]
        if not len(q) or q.min() < -25: return None  # the note is over: what is left is hall and hiss
        if len(y) < L * r * .9 or np.abs(y).max() < 1e-4: return None
        S = np.abs(np.fft.rfft(y * np.hanning(len(y)), 1 << 16)); hz = r / (1 << 16); g = lambda q: S[int(q * .97 / hz):int(q * 1.03 / hz) + 2].max(); return np.array([g(f * n) for n in range(1, min(60, int(.45 * r / f)))]), g(f / 2)
    def reach(p):
        if p is None: return np.nan
        a = 20 * np.log10(p[0] * np.arange(1, len(p[0]) + 1) + 1e-9); a -= a[:4].max(); ok = np.where(a > -12)[0]; return ok.max() + 1
    P = [partials(t) for t in (.02, .15, .6)]; sub = 20 * np.log10(P[1][1] / P[1][0][0]) if P[1] else np.nan
    B = [partials(t, .06) for t in np.arange(.02, 1.0, .03)]; B = [20 * np.log10(b[0][1:6] + 1e-9) for b in B if b]; beat = np.nan
    if len(B) > 6: B = np.array(B); t = np.arange(len(B)); beat = np.median([np.std(B[:, k] - np.polyval(np.polyfit(t, B[:, k], 2), t)) for k in range(5)])
    return [10 * (np.argmax(d > -3)), at(.1), at(.3), at(1.), *[reach(p) for p in P], sub, beat, 10 * np.log10((s ** 2).mean() / (m ** 2).mean() + 1e-9)]
def one(a): f, k = a; r, x = load(f); return look(r, x, k)
HEAD = ' att   .1s   .3s    1s | reach 20ms .15 .6s |  sub  beat  side'
def show(n, v): v = np.nanmedian(np.array(v, float), 0); print('%-22s %4.0f %5.1f %5.1f %5.1f | %5.0f %5.0f %5.0f | %5.1f %4.1f %5.1f' % (n[:22], *v))
if __name__ == '__main__':
    print(' ' * 22 + HEAD); import warnings; warnings.simplefilter('ignore')
    if sys.argv[1] == '--drafts':
        os.chdir(os.path.dirname(os.path.abspath(__file__)) + '/../..'); sys.path[:0] = ['dev/listening', 'dev/bench']; import pairs; pairs.player(); keys = [36, 40, 43, 48, 52, 55, 60]
        for k in keys: pairs.PHRASES[f'l{k}'] = (120, 4, .5, [(0, 3, k, .85)], [])
        T = tempfile.mkdtemp(); names = sys.argv[3:]; X = pairs.render([(f'Init@{n}', f'l{k}') for n in names for k in keys], sys.argv[2], T)
        for i, n in enumerate(names): show(n, [look(48000, X[i * len(keys) + j], k) for j, k in enumerate(keys)])
    else:
        F = sorted(glob.glob(sys.argv[1] + '/*.wav')); K = [(f, int(m[2]) * 12 + 12 + N[m[1]]) for f in F for m in [re.search(r'_([A-G]#?)(\d)\.wav$', f)]]
        with ProcessPoolExecutor() as p: V = list(p.map(one, K, chunksize=20))
        G = {}
        for f, v in zip(F, V): G.setdefault(re.search(r'preset_(\d+)', f)[1], []).append(v)
        for g in G: show(g, G[g])
        A = np.array([np.nanmedian(np.array(v, float), 0) for v in G.values()]); [print('%-22s ' % q + ' '.join('%6.1f' % x for x in np.nanpercentile(A, c, axis=0))) for q, c in (('a quarter under', 25), ('the middle', 50), ('three quarters under', 75))]
