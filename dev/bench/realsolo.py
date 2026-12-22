"""A real player's line, written down and played again by our guitar, and what a sound classifier hears (1.14). Measuring only.

  python3 dev/bench/realsolo.py write ts9.wav 61.8 87 /tmp/line.txt     every pick of a passage of the recordings (realguitar.py get): when, how loud,
                                                                        when it is stopped, its pitch every 5 ms. dev/bench/replay.cpp plays the file
  python3 dev/bench/realsolo.py hears a.wav b.wav@4@12 ...              YAMNet's strongest classes for a file, or for seconds 4 to 12 of it

YAMNet (Google, Apache 2.0) learned 521 kinds of sound from real recordings: it calls real players' solos through our Lead amp .11 to .19
"Electric guitar", and called the leads of 1.13 .05 with "Video game music" beside it. A guide, not a target: whole bands without drums score
low whoever plays them. `hears` fetches it to /tmp/yam and needs `pip install ai-edge-litert scipy soundfile`.
"""
import csv, os, sys, urllib.request
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from realguitar import env, load, track

# ---- picks: a jump across the whole spectrum at once, whatever the note's own period --------------------------------------------------
def flux(x, sr, N=512, H=64):
    k = (len(x) - N) // H; S = np.zeros((k, N // 2 + 1), np.float32); w = np.hanning(N)
    for s in range(0, k, 4000): ix = np.arange(s, min(k, s + 4000)); S[s:s + len(ix)] = abs(np.fft.rfft(x[ix[:, None] * H + np.arange(N)[None]] * w, axis=1))
    f = np.fft.rfftfreq(N, 1 / sr); B = [300, 600, 1000, 1500, 2200, 3000, 4000, 5500, 7500]
    E = np.stack([10 * np.log10((S[:, (f >= a) & (f < b)] ** 2).sum(1) + 1e-10) for a, b in zip(B[:-1], B[1:])], 1); E = np.maximum(E, np.percentile(E, 99, axis=0) - 52)
    g = int(.009 * sr / H); c = np.cumsum(np.r_[np.zeros((1, E.shape[1])), E], 0); m = (c[g:] - c[:-g]) / g; r = np.zeros(k)  # smooth over a low note's period, then the rise
    r[g:len(m)] = np.maximum(m[g:] - m[:-g], -3).mean(1)[:max(0, len(m) - g)]; return r, H / sr
def events(x, sr, thr=5.5):
    """(when picked, when stopped, the pitch every 5 ms or None, dB under the loudest) for every pick."""
    r, h = flux(x, sr); q = int(.008 / h); G = []
    for i in range(len(r)):
        if r[i] > 3.5 and r[i] == r[max(0, i - q):i + q + 1].max():
            t = i * h + .004
            if G and t - G[-1][-1][0] < .05: G[-1].append((t, r[i]))
            else: G.append([(t, r[i])])
    e, he = env(x, sr, 5); top = np.percentile(e, 99.5); ons = []
    for g in G:  # the stop before a pick and the pick itself are one group: the first is where the last note ends, the last strong one the pick
        best = max(v for _, v in g)
        if best < thr: continue
        late = [t for t, v in g if v > .55 * best][-1]; i = int(late / he)
        if e[i:i + int(.05 / he)].max() >= top - 42: ons.append((g[0][0], late))
    F, C, _, hh = track(x, sr, hop=110, N=1400, fmin=78); P = 69 + 12 * np.log2(np.maximum(F, 1) / 440); tt = np.arange(len(P)) * hh + 700 / sr
    N, H = 512, 64; k = (len(x) - N) // H; S = np.zeros(k); w = np.hanning(N); f = np.fft.rfftfreq(N, 1 / sr); m = (f > 500) & (f < 3000)
    for s in range(0, k, 4000): ix = np.arange(s, min(k, s + 4000)); S[s:s + len(ix)] = (abs(np.fft.rfft(x[ix[:, None] * H + np.arange(N)[None]] * w, axis=1))[:, m] ** 2).sum(1)
    M = 10 * np.log10(S + 1e-10); mt = np.arange(k) * H / sr + N / 2 / sr; out = []
    for i, (_, a) in enumerate(ons):
        last = i + 1 == len(ons); b, a2 = (len(x) / sr,) * 2 if last else ons[i + 1]; stop = b
        j = np.nonzero((mt > max(a + .03, a2 - .085)) & (mt < a2 - .004))[0]
        if len(j) > 4 and not last:  # where the mids fall 9 dB below what they were 80 ms before the next pick
            ref = np.median(M[j[:max(2, len(j) // 5)]]); q = [u for u in j if M[u] < ref - 9]; stop = min(b, mt[q[0]]) if q else a2 - .006
        i0 = int(a / he); lev = e[i0:i0 + int(.05 / he) + 1].max() - top; s = e[i0:max(i0 + 2, int(stop / he))]; q = np.nonzero(s < s.max() - 32)[0]; q = q[q > int(.05 / he)]
        if len(q): stop = min(stop, a + q[0] * he)
        if stop - a < .018: continue
        j = [u for u in range(len(P)) if a + .010 <= tt[u] < stop - .004 and C[u] > .75]
        if len(j) < 3: out.append((a, stop, None, lev)); continue
        p = P[j]; md = np.median(p); p = np.where(p > md + 9, p - 12, np.where(p < md - 9, p + 12, p))  # octave slips against the note's own median
        out.append((a, stop, np.interp(np.arange(a, stop + .005, .005), tt[j], p), lev))
    return out
def write(name, a, b, path):
    x, sr = load(name, float(a), float(b)); ev = events(x, sr)
    with open(path, 'w') as f:
        for u, v, c, l in ev: f.write(f'{u:.4f} {v:.4f} {l:.1f} ' + ('0\n' if c is None else f'{len(c)} ' + ' '.join(f'{q:.2f}' for q in c) + '\n'))
    print(path, len(ev), 'picks,', sum(c is None for _, _, c, _ in ev), 'without a pitch')

# ---- the classifier ---------------------------------------------------------------------------------------------------------------
def classifier(d='/tmp/yam'):
    from ai_edge_litert.interpreter import Interpreter
    os.makedirs(d, exist_ok=True)
    for f, u in (('yamnet.tflite', 'https://storage.googleapis.com/mediapipe-models/audio_classifier/yamnet/float32/1/yamnet.tflite'), ('map.csv', 'https://raw.githubusercontent.com/tensorflow/models/master/research/audioset/yamnet/yamnet_class_map.csv')):
        if not os.path.exists(f'{d}/{f}'): urllib.request.urlretrieve(u, f'{d}/{f}')
    names = [r['display_name'] for r in csv.DictReader(open(f'{d}/map.csv'))]; net = Interpreter(f'{d}/yamnet.tflite', num_threads=2); net.allocate_tensors(); return names, net
def scores(net, x, sr):
    """The mean score of every class over the sound, at -20 dB RMS."""
    from math import gcd
    from scipy.signal import resample_poly
    g = gcd(sr, 16000); y = resample_poly(x, 16000 // g, sr // g); y = np.clip(y / np.sqrt(np.mean(y ** 2) + 1e-12) * .1, -1, 1).astype(np.float32); i, o = net.get_input_details()[0], net.get_output_details()[0]; n = int(np.prod(i['shape'])); R = []
    for a in range(0, max(1, len(y) - n + 1), n // 2):
        w = np.pad(y[a:a + n], (0, max(0, n - len(y[a:a + n]))))
        if np.sqrt(np.mean(w ** 2)) > 1e-3: net.set_tensor(i['index'], w.reshape(i['shape'])); net.invoke(); R.append(net.get_tensor(o['index']).reshape(-1))
    return np.mean(R, 0)
def hears(files):
    names, net = classifier()
    for a in files:
        p, *cut = a.split('@'); x, sr = load(os.path.abspath(p), *map(float, cut)); m = scores(net, x, sr); print(f'{os.path.basename(a)[:30]:30s}', ', '.join(f'{names[k]} {m[k]:.2f}' for k in np.argsort(-m)[:8]))

if __name__ == '__main__':
    if len(sys.argv) > 2 and sys.argv[1] == 'write': write(*sys.argv[2:6])
    elif len(sys.argv) > 2 and sys.argv[1] == 'hears': hears(sys.argv[2:])
    else: print(__doc__)
