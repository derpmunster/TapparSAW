"""Our electric guitars against real players' raw signals (1.14). Listening tests found the driven guitars "like MIDI files"; a sound
font's single notes, which 1.12 and 1.13 were fitted to, are steady and all alike, so nothing there showed it. These recordings do:
they are the plugged-in guitar (and for two of them the amp) that people publish for training amp models, real riffs and solos.
Measuring only: nothing of them ships.

  python3 dev/bench/realguitar.py get                     fetches them into /tmp/real (150 MB)
  python3 dev/bench/realguitar.py lead ours.wav ...       held notes, one note against the next, the pick, fades, the string's stiffness
  python3 dev/bench/realguitar.py riff ours.wav ...       tone, how low the gaps are, how fast a stop is, what is left between two notes

Ours: dev/bench/riff.cpp plays a phrase through a preset; GUITAR_DI=1 gives the guitar's own output, before amp and speaker.
Lines marked "amp" are the same signal through our Lead amp (dev/bench/ampwav.cpp built to /tmp/ampwav), real and ours alike.
"""
import os, subprocess, sys, urllib.request
import numpy as np, soundfile as sf

D = '/tmp/real/'; GH = 'https://raw.githubusercontent.com/'
SRC = {'ts9.wav': GH + 'GuitarML/PedalNetRT/master/data/ts9_test1_in_FP32.wav',                      # solos at 61.8-87, 101-107, 149-173 s
       'pedalnet.wav': GH + 'teddykoker/pedalnet/master/data/in.wav',                                # a riff at 79-127, lines at 190-240 s
       'ht1.wav': GH + 'Alec-Wright/Automated-GuitarAmpModelling/main/Data/train/ht1-input.wav',     # a riff at 1-21, lines at 22-150, palm mutes at 271-297 s
       'ht1amp.wav': GH + 'Alec-Wright/Automated-GuitarAmpModelling/main/Data/train/ht1-target.wav'} # the same, from a real driven amp
LEAD = [('ts9.wav', 61.8, 87), ('ts9.wav', 101, 107), ('ts9.wav', 149, 173)]

def load(p, a=0, b=None):
    x, sr = sf.read(p if os.path.sep in p else D + p); x = x if x.ndim == 1 else x.mean(1); return x[int(a * sr):int(b * sr) if b else None], sr
def env(x, sr, ms=3):
    n = int(ms * .001 * sr); k = len(x) // n; return 10 * np.log10((x[:k * n].reshape(k, n) ** 2).mean(1) + 1e-12), n / sr
def amp(x, sr):
    x = x / np.sqrt(np.mean(x ** 2) + 1e-12) * 10 ** (-24 / 20); a, b = f'/tmp/rg{os.getpid()}.in', f'/tmp/rg{os.getpid()}.out'; x.astype(np.float32).tofile(a)
    subprocess.run(['/tmp/ampwav', a, b, '6', '20', '.73', '.4', '1'], check=True); y = np.fromfile(b, dtype=np.float32).astype(float); os.remove(a); os.remove(b); return y
def track(x, sr, hop=220, N=2048, fmin=78, fmax=1200):
    """Pitch by normalised autocorrelation: Hz, how sure (0 to 1), level in dB, the step in seconds."""
    k = (len(x) - N) // hop; F, C, E = np.zeros(k), np.zeros(k), np.zeros(k); lo, hi = int(sr / fmax), int(sr / fmin); L = np.arange(hi + 2)
    for s in range(0, k, 2000):
        f = x[np.arange(s, min(k, s + 2000))[:, None] * hop + np.arange(N)[None]]; f = f - f.mean(1, keepdims=True); E[s:s + len(f)] = (f ** 2).mean(1)
        r = np.fft.irfft(abs(np.fft.rfft(f, 2 * N, axis=1)) ** 2, axis=1)[:, :hi + 2]; c = np.cumsum(f ** 2, 1); m = c[:, N - 1 - L] + c[:, -1:] - np.concatenate([np.zeros((len(f), 1)), c], 1)[:, L]; n = 2 * r / (m + 1e-12)
        for i, q in enumerate(n):
            pk = np.nonzero((q[1:-1] > q[:-2]) & (q[1:-1] >= q[2:]))[0] + 1; pk = pk[(pk >= lo) & (pk <= hi)]
            if len(pk) == 0: continue
            j = pk[np.argmax(q[pk] >= .9 * q[pk].max())]; a, b, d = q[j - 1], q[j], q[j + 1]; F[s + i] = sr / (j + .5 * (a - d) / (a - 2 * b + d + 1e-12)); C[s + i] = b
    return F, C, 10 * np.log10(E + 1e-12), hop / sr
def onsets(x, sr, rise=5, floor=20):
    e, h = env(x, sr); top = np.percentile(e, 99); k = int(.012 / h); d = e[k:] - e[:-k]; o = []; i = 0
    while i < len(d) - 2:
        if d[i] > rise and e[min(len(e) - 1, i + k)] > top - floor and d[i] == d[max(0, i - 10):i + 10].max(): o.append((i + k // 2) * h); i += int(.06 / h)
        else: i += 1
    return o
def held(x, sr, lo=61.5, hi=79, least=.16):
    """Where one pitch (vibrato and small bends included) is held: start and end in seconds."""
    F, C, E, h = track(x, sr); P = 69 + 12 * np.log2(np.maximum(F, 1) / 440); ok = (C > .8) & (P > lo) & (P < hi) & (E > E.max() - 22); o = []; i = 0
    while i < len(P):
        if not ok[i]: i += 1; continue
        j = i
        while j + 1 < len(P) and ok[j + 1] and abs(P[j + 1] - P[j]) < .6: j += 1
        if (j - i) * h > least: o.append((i * h + .025, j * h + .02))
        i = j + 1
    return o

# ---- a lead ----------------------------------------------------------------------------------------------------------------------
BANDS = [90, 300, 600, 1000, 1600, 2600, 4200, 7000]
def bands(x, sr, at, ms):
    n = int(ms * .001 * sr); i = int(at * sr) - n // 2
    if i < 0 or i + n > len(x): return None
    S = abs(np.fft.rfft(x[i:i + n] * np.hanning(n), 4096)) ** 2; f = np.fft.rfftfreq(4096, 1 / sr); return np.array([S[(f >= a) & (f < b)].sum() for a, b in zip(BANDS[:-1], BANDS[1:])])
def unsteady(x, sr, seg):
    """How much each band of a held note wavers around its own smooth fade, in dB, 8 to 16 times a second. A dead steady note is what makes an amp sound like an organ."""
    N, H, R = 1024, 110, []; f = np.fft.rfftfreq(N, 1 / sr); fr = sr / H
    for a, b in seg:
        y = x[int(a * sr):int(b * sr)]; k = (len(y) - N) // H
        if k < 24: continue
        S = abs(np.fft.rfft(y[np.arange(N)[None] + H * np.arange(k)[:, None]] * np.hanning(N), axis=1)) ** 2; E = np.stack([S[:, (f >= u) & (f < v)].sum(1) for u, v in zip(BANDS[:-1], BANDS[1:])], 1); Q = 10 * np.log10(np.maximum(E / E.sum(1).max(), 1e-7)); t = np.arange(k); w = np.hanning(k); g = np.fft.rfftfreq(k, 1 / fr)
        R.append([np.sqrt((abs(np.fft.rfft((q - np.polyval(np.polyfit(t, q, 2 if k < 60 else 3), t)) * w)) ** 2 / (w ** 2).sum() / k * 2)[(g >= 8) & (g < 16)].sum()) for q in Q.T])
    return np.median(R, 0) if R else np.full(len(BANDS) - 1, np.nan)
def spread(x, sr):
    """One note against the next: brightness of the first 50 ms (the pitch's own share taken out), loudness, cents off the pitch."""
    F, C, E, h = track(x, sr, hop=110, N=1536); P = 69 + 12 * np.log2(np.maximum(F, 1) / 440); o = onsets(x, sr, 4, 26) + [len(x) / sr]; f = np.fft.rfftfreq(8192, 1 / sr); R = []
    for a, b in zip(o[:-1], o[1:]):
        g = [j for j in range(int((a + .035) / h), int((min(b, a + .5) - .03) / h)) if j < len(P) and C[j] > .85]
        if b - a < .09 or len(g) < 4 or np.ptp(P[g]) > 1.2: continue
        p = np.median(P[g][:max(4, len(g) // 3)]); s = x[int(a * sr):int(a * sr) + int(.05 * sr)]; S = abs(np.fft.rfft(s * np.hanning(len(s)), 8192)) ** 2
        R.append((p, 10 * np.log10(S[(f > 1600) & (f < 6000)].sum() / S[(f > 70) & (f < 1600)].sum() + 1e-9), 10 * np.log10((s ** 2).mean() + 1e-12), 100 * (p - round(p))))
    R = np.array(R); return (np.std(R[:, 1] - np.polyval(np.polyfit(R[:, 0], R[:, 1], 1), R[:, 0])), np.std(R[:, 2]), np.std(R[:, 3])) if len(R) > 5 else (np.nan,) * 3
def pick(x, sr):
    """The note 10 ms after the pick, band by band, against the same note settled at 150 ms, all against the settled note's whole level."""
    F, C, E, h = track(x, sr); R = []
    for t in onsets(x, sr):
        j = int((t + .05) / h); q, c = F[j:j + int(.12 / h)], C[j:j + int(.12 / h)]
        if len(q) < 8 or c.min() < .75 or 12 * np.log2(q.max() / q.min()) > .8: continue
        a, r = bands(x, sr, t + .01, 12), [bands(x, sr, t + u, 12) for u in (.13, .15, .17)]
        if a is not None and all(v is not None for v in r): m = np.mean(r, 0); R.append(10 * np.log10((a + 1e-12) / (np.maximum(m, 1e-7 * m.sum()) + 1e-12)))
    return np.median(R, 0) if R else np.full(len(BANDS) - 1, np.nan)
def partials(x, sr, a, b, K=9):
    y = x[int(a * sr):int(b * sr)]; N, H = 1536, 110; k = (len(y) - N) // H
    if k < 20: return None
    F, C, _, _ = track(y, sr, hop=H, N=N, fmin=100); k = min(k, len(F)); f = np.median(F[C > .8]) if (C > .8).any() else 0
    if f <= 0: return None
    ok = (C > .8) & (abs(np.log2(np.maximum(F, 1) / f)) < .25); ff = np.interp(np.arange(len(F)), np.nonzero(ok)[0], F[ok]); ff = np.convolve(np.pad(ff, 4, 'edge'), np.ones(9) / 9, 'valid'); t = np.arange(N) / sr; w = np.blackman(N)
    return f, np.array([[20 * np.log10(abs(np.sum(y[i * H:i * H + N] * w * np.exp(-2j * np.pi * n * ff[i] * np.sqrt((1 + 8e-5 * n * n) / (1 + 8e-5)) * t))) + 1e-9) for n in range(1, K + 1)] for i in range(k)]), np.ptp(np.percentile(1200 * np.log2(ff[:k] / f), [10, 90]))
def fades(x, sr):
    """dB a second each partial loses in held notes above C4 that a finger shakes or bends."""
    R = []
    for a, b in held(x, sr, 60, 80, .3):
        q = partials(x, sr, a + .05, min(b, a + .95))
        if q is None or q[2] < 30: continue
        p = q[1]; R.append([-np.polyfit(np.arange(len(v)) * 110 / sr, v, 1)[0] if v[:len(v) // 2].min() > p.max() - 48 else np.nan for v in p.T])
    return np.nanmedian(R, 0) if R else np.full(9, np.nan)
def stiffness(x, sr):
    """How stretched the partials are (B in 1e-5) in the stillest stretch of each held note. Real leads sit on thick plain strings high up the neck: 20 to 60."""
    F, C, E, h = track(x, sr); P = 69 + 12 * np.log2(np.maximum(F, 1) / 440); o = []
    for a, b in held(x, sr, 57, 80, .2):
        q = P[int(a / h):int(b / h)]; L = int(.18 / h); s = min(range(0, max(1, len(q) - L), 2), key=lambda u: np.ptp(q[u:u + L]))
        if len(q) < L or np.ptp(q[s:s + L]) > .12: continue
        y = x[int((a + s * h) * sr):int((a + (s + L) * h) * sr)]; S = abs(np.fft.rfft(y * np.hanning(len(y)), 1 << 18)); f = np.fft.rfftfreq(1 << 18, 1 / sr); f0, B = 440 * 2 ** ((np.median(q[s:s + L]) - 69) / 12), 5e-5
        for _ in range(3):
            n = np.arange(1, 11); c = n * f0 * np.sqrt((1 + B * n * n) / (1 + B)); g = [(f > u - 12) & (f < u + 12) for u in c]; j = [np.argmax(np.where(m, S, 0)) for m in g]; fr, am = f[j], S[j]; ok = am > am.max() * 10 ** (-45 / 20)
            if ok.sum() < 5: break
            u, v = np.polyfit(n[ok] ** 2., (fr[ok] / n[ok]) ** 2, 1, w=n[ok] * 1.); B = max(u / v, 0); f0 = np.sqrt(v * (1 + B))
        else: o.append(B * 1e5)
    return np.percentile(o, [25, 50, 75]) if len(o) > 2 else np.full(3, np.nan)
def lead(name, x, sr, drive=True, lo=61.5):
    r = lambda v, d=1: ' '.join(f'{u:5.{d}f}' for u in v); seg = held(x, sr, lo); print(f'== {name}: {len(seg)} held notes')
    print(f'   wavers 8-16 Hz, dB, bands from {BANDS[:-1]}: raw {r(unsteady(x, sr, seg), 2)}' + (f' | amp {r(unsteady(amp(x, sr), sr, seg), 2)}' if drive else ''))
    print('   note to note: brightness %.1f dB, loudness %.1f dB, pitch %.1f cents' % spread(x, sr))
    print(f'   10 ms after the pick against settled, dB: {r(pick(x, sr))}\n   shaken notes fade, dB a second per partial: {r(fades(x, sr), 0)}\n   stiffness B in 1e-5, quartiles: {r(stiffness(x, sr), 0)}')

# ---- a riff ----------------------------------------------------------------------------------------------------------------------
def riff(name, x, sr):
    N = 4096; k = (len(x) - N) // 2048; S = abs(np.fft.rfft(x[np.arange(N)[None] + 2048 * np.arange(k)[:, None]] * np.hanning(N), axis=1)) ** 2; l = 10 * np.log10(S.sum(1) + 1e-12); S = S[l > l.max() - 25].mean(0); f = np.fft.rfftfreq(N, 1 / sr); B = 60 * 2 ** (np.arange(16) / 2); t = np.array([10 * np.log10(S[(f >= a) & (f < b)].sum() + 1e-15) for a, b in zip(B[:-1], B[1:])])
    e, h = env(x, sr, 5); e = e - np.percentile(e, 95); falls = []; i = 0
    while i < len(e) - 4: # from -5 to -20 dB
        if e[i] > -5 >= e[i + 1]:
            j = i + 1
            while j < len(e) and -20 < e[j] < 0: j += 1
            if j < len(e) and e[j] <= -20: falls.append((j - i) * h * 1000)
            i = j
        else: i += 1
    e3, h3 = env(x, sr, 3); J = [] # joins: how far the level dips between two picks, and for how long it is 6 dB down
    for t0 in onsets(x, sr, 5, 22):
        s = int(t0 / h3); b = np.median(e3[max(0, s - int(.09 / h3)):max(1, s - int(.045 / h3))]) if s > 30 else -99; w = e3[max(0, s - int(.045 / h3)):s + 4]
        if b > np.percentile(e3, 99) - 25 and len(w) and w.min() < b - 3: J.append((w.min() - b, (w < b - 6).sum() * h3 * 1000))
    J = np.array(J) if J else np.zeros((1, 2)); p = lambda v, q: ' '.join(f'{u:4.0f}' for u in np.percentile(v, q))
    print(f'{name:26s} half octaves from 60 Hz {" ".join(f"{u:4.0f}" for u in t - t.max())} | level at 1 5 10 25 50 % {p(e, [1, 5, 10, 25, 50])} | stops, ms {p(falls, [25, 50, 75]) if falls else "-"} | dips dB {p(J[:, 0], [10, 25, 50, 75, 90])}, ms {p(J[:, 1], [25, 50, 75])}')

if __name__ == '__main__':
    what, files = sys.argv[1] if len(sys.argv) > 1 else '', sys.argv[2:]
    if what == 'get':
        os.makedirs(D, exist_ok=True)
        for n, u in SRC.items(): os.path.exists(D + n) or urllib.request.urlretrieve(u, D + n); print(n, os.path.getsize(D + n))
    elif what == 'lead':
        drive = os.path.exists('/tmp/ampwav'); lead('real: TS9 solos', np.concatenate([load(*q)[0] for q in LEAD]), 44100, drive); lead('real: Pedalnet lines, lower', load('pedalnet.wav', 190, 240)[0], 44100, drive, 45)
        for p in files: lead(p, *load(os.path.abspath(p)), drive)
    elif what == 'riff':
        for n, p, a, b in (('real raw riff', 'ht1.wav', 1, 21), ('real amp, riff', 'ht1amp.wav', 1, 21), ('real amp, palm mutes', 'ht1amp.wav', 271, 297), ('real amp, lines', 'ht1amp.wav', 22, 150)): riff(n, *load(p, a, b))
        for p in files: riff(p.split('/')[-1], *load(os.path.abspath(p)))
    else: print(__doc__)
