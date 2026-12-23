"""How much of a hit is a note and how much is noise, to an ear (1.0.14, for the pads' Character).
    python3 niilbongo/tools/audit/note.py hit.wav [...]        or a folder written by padhits.cpp
In every critical band from 70 Hz to 13 kHz the sound is compared with itself 1.5 to 3 critical times later: a note, however fast it
fades, still matches, noise of that width has forgotten itself. Weighted by loudness. Prints the share of note, how long a note rings
(the last moment it stands within 30 dB of the loudest) and where. Pure noise reads 26 % when it lasts 30 ms, 17 % at 60 ms, 6 % at
150 ms and 3 % at half a second, so clicks shorter than about 50 ms can't be judged; a sine reads 54 to 98 %.
CC0 recordings (VCSL) read: cowbells 14 to 33 %, wood blocks 4 to 7, claves 6 to 15, agogos 47 to 67, an anvil 41 to 72, open congas
19 to 57, bongos 18 to 34, darbukas 16 to 57. NiilBongo 1.0.13's: 78 to 92, 79 to 83, 67 to 70, 88 to 96, 95, 56 to 61, 55 to 59, 41 to 65."""
import os, sys, wave
import numpy as np
SR = 48000; BIAS = .52 # what noise still matches by chance
def erb(f): return 24.7 * (1 + .00437 * f)
FC = [70.]
while FC[-1] + erb(FC[-1]) < 13000: FC.append(FC[-1] + erb(FC[-1]))
def ear(f): # the ear's fall at both ends, dB
    return 20 * np.log10(12194 ** 2 * f ** 4 / ((f ** 2 + 20.6 ** 2) * np.sqrt((f ** 2 + 107.7 ** 2) * (f ** 2 + 737.9 ** 2)) * (f ** 2 + 12194 ** 2))) + 2
def measure(x):
    pk = np.abs(x).max(); x = x[max(0, int(np.argmax(np.abs(x) > .02 * pk)) - 24):] / max(pk, 1e-9)
    n = 1 << int(np.ceil(np.log2(len(x) + SR // 4))); X = np.fft.fft(x, n); fr = np.fft.fftfreq(n, 1 / SR); bands = []
    for fc in FC:
        b = erb(fc); d = max(1, int(SR / (b * 6))); z = np.fft.ifft(2 * X * np.where(fr > 0, np.exp(-np.pi * ((fr - fc) / b) ** 2), 0))[::d] # a Gaussian band, in steps of a sixth of its critical time
        w = max(4, int(6 / b * SR) // d); lags = range(max(1, int(1.5 / b * SR) // d), max(2, int(3 / b * SR) // d) + 1); end = min(len(z) - 1, int((len(x) + 6 / b * SR) / d))
        at = np.arange(0, max(1, end - w), max(1, w // 4)); c = np.concatenate([[0], np.cumsum(np.abs(z) ** 2)]); top = len(z); r = np.zeros((len(lags), len(at)))
        for j, l in enumerate(lags):
            if l + 1 >= top: continue
            p = np.concatenate([[0], np.cumsum(z[:-l] * np.conj(z[l:]))]); e = np.minimum(at + w, len(p) - 1)
            r[j] = np.abs(p[e] - p[at]) / np.sqrt((c[np.minimum(at + w, top)] - c[at]) * (c[np.minimum(at + l + w, top)] - c[np.minimum(at + l, top)]) + 1e-30)
        bands.append((fc, at * d / SR, np.quantile(r, .7, axis=0), (c[np.minimum(at + w, top)] - c[at]) / w * 10 ** (ear(fc) / 10)))
    top = max(p.max() for *_, p in bands); total = note = ring = best = where = 0
    for fc, t, r, p in bands:
        db = 10 * np.log10(p / top + 1e-12); loud = np.maximum(0, 10 ** (db / 40) - 10 ** -1.5) / erb(fc); q = np.clip((r ** 2 - BIAS ** 2) / (1 - BIAS ** 2), 0, 1)
        total += loud.sum(); note += (loud * q).sum(); k = (q > .5) & (db > -30)
        if k.any(): ring = max(ring, t[k][-1] + 3 / erb(fc))
        if (loud * q).sum() > best: best, where = (loud * q).sum(), fc
    return note / max(total, 1e-12), ring, where
def read(path):
    if path.endswith(".f32"): return np.fromfile(path, dtype=np.float32).astype(float)
    with wave.open(path) as w:
        assert w.getframerate() == SR, path + ": 48 kHz, please"; size = w.getsampwidth(); raw = np.frombuffer(w.readframes(w.getnframes()), np.uint8).reshape(-1, size)
        x = np.zeros(len(raw)); 
        for i in range(size): x += (raw[:, i].astype(np.int8) if i == size - 1 else raw[:, i]).astype(float) * 256. ** (i - size + 1)
        return x.reshape(-1, w.getnchannels()).mean(1) / 128
if __name__ == "__main__":
    for a in sys.argv[1:]:
        hits = [(a, a)] if not os.path.isdir(a) else [("%s/%s" % (l.split("|")[2], l.split("|")[4]), "%s/%s_%s.f32" % (a, *l.split("|")[:2])) for l in open(os.path.join(a, "list.txt")).read().splitlines()]
        for name, path in hits: share, ring, where = measure(read(path)); print("%-36s %3.0f %% note, rings %4.0f ms, near %5.0f Hz" % (name, 100 * share, 1000 * ring, where))
