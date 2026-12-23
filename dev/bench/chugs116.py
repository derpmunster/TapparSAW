"""1.16: what a player's hand does from one stroke to the next on a driven riff, measured on the guitar's own signal before the amp: recorded metal and
rock playing (IDMT-SMT-Guitar, for measuring only) beside our own.
    python3 -I dev/bench/chugs116.py a.wav b.wav ...       one line a file, and the middle of all of them
Columns: strokes a second | muted: how many of the strokes are palm-muted (gone by 12 dB after a tenth of a second) | ring: dB down after a tenth of a second,
middle stroke | level and bright: how far two strokes in a row on the same note lie apart, dB | all: loudness from the 10th to the 90th stroke, dB | grid: ms off
the sixteenths, the spread | low, mid, high: where the sound of a muted stroke is, dB of 60-250, 250-1000 and 1000-5000 Hz against the whole"""
import re, sys, wave
import numpy as np
def load(p):
    b = open(p, 'rb').read(); fmt = np.frombuffer(b[20:22], '<u2')[0]; sr = int(np.frombuffer(b[24:28], '<u4')[0]); ch = int(np.frombuffer(b[22:24], '<u2')[0]); bits = int(np.frombuffer(b[34:36], '<u2')[0]); at = b.find(b'data') + 8
    if fmt == 3: x = np.frombuffer(b[at:at + (len(b) - at) // 4 * 4], '<f4').astype(float)
    elif bits == 16: x = np.frombuffer(b[at:at + (len(b) - at) // 2 * 2], '<i2') / 32768.
    else: r = np.frombuffer(b[at:at + (len(b) - at) // 3 * 3], 'u1').reshape(-1, 3); x = ((r[:, 0].astype(np.int32) << 8 | r[:, 1].astype(np.int32) << 16 | r[:, 2].astype(np.int32) << 24) >> 8) / 8388608.
    return x.reshape(-1, ch).mean(1) if ch > 1 else x, sr
def onsets(x, sr):
    H = int(.004 * sr); N = 1024; w = np.hanning(N); F = (len(x) - N) // H; S = np.abs(np.fft.rfft(np.stack([x[i * H:i * H + N] * w for i in range(F)]), axis=1)); S = np.log10(S[:, 3:240] + 1e-3 * np.percentile(S, 99.5))
    d = np.maximum(0, S[3:] - S[:-3]).mean(1); d = np.concatenate([[0] * 3, d]); k = np.array([np.median(d[max(0, i - 40):i + 40]) for i in range(len(d))]); out = []; hot = k + max(.035, .22 * np.percentile(d, 98))
    for i in range(4, len(d) - 4):
        if d[i] > hot[i] and d[i] == d[max(0, i - 8):i + 9].max() and (not out or i - out[-1] > 12): out.append(i)
    on = []
    for i in out: # the stroke itself: the steepest rise of the level nearby
        a = max(0, i * H + N // 2 - int(.025 * sr)); b = min(len(x), a + int(.045 * sr)); e = np.convolve(x[a:b] ** 2, np.ones(66) / 66, 'same'); g = np.log(e[66:] + 1e-9) - np.log(e[:-66] + 1e-9); on.append(a + int(np.argmax(g)) + 40)
    return on
def db(v): return 10 * np.log10(v + 1e-12)
def pitch(y, sr):
    y = y - y.mean(); n = len(y); f = np.fft.rfft(y, 2 * n); c = np.fft.irfft(np.abs(f) ** 2)[:n]; c = c / (c[0] + 1e-12) / (1 - np.arange(n) / n * .8); lo, hi = int(sr / 420), min(n - 2, int(sr / 62)); k = lo + int(np.argmax(c[lo:hi])); return sr / k if c[k] > .55 else 0
def look(p):
    x, sr = load(p); x = x / (np.percentile(np.abs(x), 99.9) + 1e-9); m = re.search(r'(\d+)BPM', p); bpm = float(m[1]) if m else 0; on = onsets(x, sr); R = []
    for i, a in enumerate(on):
        b = on[i + 1] if i + 1 < len(on) else len(x); L = db(np.mean(x[a:a + int(.05 * sr)] ** 2)); T = db(np.mean(x[a + int(.085 * sr):a + int(.115 * sr)] ** 2)) if b - a > .115 * sr else None; y = x[a + int(.002 * sr):a + int(.06 * sr)]
        if L < -38 or len(y) < .05 * sr: continue
        s = np.abs(np.fft.rfft(y * np.hanning(len(y)), 8192)) ** 2; f = np.fft.rfftfreq(8192, 1 / sr); band = lambda lo, hi: db(s[(f >= lo) & (f < hi)].sum() / s[(f >= 50) & (f < 6000)].sum())
        R.append(dict(at=a / sr, lev=L, ring=None if T is None else T - L, f0=pitch(x[a + int(.008 * sr):a + int(.085 * sr)], sr), hi=band(1000, 5000), mid=band(250, 1000), lo=band(60, 250), gap=(b - a) / sr))
    if len(R) < 6: return None
    ring = np.array([r['ring'] for r in R if r['ring'] is not None]); muted = [r for r in R if r['ring'] is not None and r['ring'] < -12]; same = [(q, r) for q, r in zip(R, R[1:]) if q['f0'] and r['f0'] and abs(1200 * np.log2(q['f0'] / r['f0'])) < 45 and q['ring'] is not None and r['ring'] is not None and abs(q['ring'] - r['ring']) < 9]
    lev = np.array([r['lev'] for r in R]); o = dict(rate=len(R) / (R[-1]['at'] - R[0]['at']), muted=100. * len(muted) / max(1, len(ring)), ring=np.median(ring) if len(ring) else np.nan, level=np.median([abs(q['lev'] - r['lev']) for q, r in same]) if len(same) > 5 else np.nan, bright=np.median([abs(q['hi'] - r['hi']) for q, r in same]) if len(same) > 5 else np.nan, all=np.percentile(lev, 90) - np.percentile(lev, 10))
    if bpm: # against a grid of sixteenths that is let drift with the player: the middle of the eight strokes around
        g = 15 / bpm; t = np.array([r['at'] for r in R]); best = min((np.mean(np.abs((t - o0 + g / 2) % g - g / 2)), o0) for o0 in np.linspace(0, g, 40)); e = (t - best[1] + g / 2) % g - g / 2; e = e - np.array([np.median(e[max(0, i - 8):i + 9]) for i in range(len(e))]); o['grid'] = 1000 * np.std(e[np.abs(e) < .035])
    else: o['grid'] = np.nan
    for k in ('lo', 'mid', 'hi'): o[k] = np.median([r[k] for r in muted]) if len(muted) > 4 else np.nan
    return o
if __name__ == '__main__':
    K = ['rate', 'muted', 'ring', 'level', 'bright', 'all', 'grid', 'lo', 'mid', 'hi']; print('%-34s' % 'file' + ''.join('%8s' % k for k in K)); A = []
    for p in sys.argv[1:]:
        o = look(p)
        if o: A.append([o[k] for k in K]); print('%-34s' % p.split('/')[-1][:34] + ''.join('%8.1f' % o[k] for k in K))
    if len(A) > 1: print('%-34s' % 'middle' + ''.join('%8.1f' % v for v in np.nanmedian(np.array(A), 0)))
