# Is a cymbal dense, or a chord? For every crash of the factory kits (or for WAV files): how noise-like the sound is under its wash.
#   g++ -std=c++17 -O2 -w niilbongo/tools/hit.cpp -lpthread -o /tmp/hit && python3 niilbongo/tools/audit/splash.py /tmp/hit [velocity]
#   python3 niilbongo/tools/audit/splash.py some.wav more.wav
# In six third octaves from 500 Hz to 1.6 kHz, 20 to 320 ms after the hit: the spectral flatness (noise about .56, a few steady notes under .15)
# and how many lines carry the band. A recorded crash (CC0) reads .45 and 20 lines; every crash up to 1.0.13 read .08-.16 and 8-12 (Eetu:
# "too tonal"), since 1.0.14 .38-.55 and 18-26. Then its loudness (the loudest 400 ms, K-weighted) and the splash against the wash.
import os, re, subprocess, sys, tempfile
import numpy as np
SR = 48000; BANDS = 500 * 2 ** (np.arange(6) / 3)
def read(path): return np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "f32le", "-ac", "2", "-ar", str(SR), "-"], capture_output=True, check=True).stdout, np.float32).reshape(-1, 2).astype(float)
def measure(x):
    e = np.abs(x).max(1); x = x[int(np.argmax(e > .05 * e.max())):]; x = np.vstack([x, np.zeros((max(0, SR - len(x)), 2))]); n = 1 << 17; f = np.fft.rfftfreq(n, 1 / SR)
    P = lambda a, d: (np.abs(np.fft.rfft(x[int(a * SR):int((a + d) * SR)] * np.hanning(int((a + d) * SR) - int(a * SR))[:, None], n, axis=0)) ** 2).sum(1)
    p = P(.02, .3); step = int(1 / .3 / f[1]); flat, lines = [], []
    for c in BANDS: m = p[(f >= c * 2 ** (-1 / 6)) & (f < c * 2 ** (1 / 6))]; m = m[:len(m) // step * step].reshape(-1, step).mean(1) + 1e-20; flat.append(np.log(np.exp(np.log(m).mean()) / m.mean())); lines.append(np.log(m.sum() ** 2 / (m ** 2).sum()))
    q = P(.02, .15); band = lambda lo, hi: q[(f >= lo) & (f < hi)].sum()
    hz = np.maximum(f, 1); K = (1 + 10 ** .4 * (hz / 1682) ** 4) / (1 + (hz / 1682) ** 4) / (1 + (38 / hz) ** 4) # the ear's weighting, near enough: +4 dB above 1.7 kHz, a cut under 40 Hz
    loud = max(10 * np.log10((P(a, .4) * K).sum() / n / (.4 * SR * .375) * 2 + 1e-20) for a in (0, .05, .1))
    return np.exp(np.mean(flat)), np.exp(np.mean(lines)), loud, 10 * np.log10(band(500, 1800) / band(4000, 12000))
show = lambda name, r: print("%-32s flat %.2f  %4.1f lines  %6.1f dB loud  splash %5.1f dB against the wash" % (name, *r))
if sys.argv[1].lower().endswith(".wav"):
    for w in sys.argv[1:]: show(os.path.basename(w)[:32], measure(read(w)))
else:
    kits = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "engine", "FactoryKits.h"), encoding="utf-8").read().split("kFactoryKits[] = {")[1]; k = -1; vel = sys.argv[2] if len(sys.argv) > 2 else ".85"
    with tempfile.TemporaryDirectory() as t:
        for line in kits.split("\n"):
            if re.match(r'    \{"', line): k += 1; pad = 0; continue
            m = re.match(r'\s*(nullptr|0|"(.*)")[,}]', line)
            if m:
                if m[2] and re.search("Crash|China|Chinese|Clash|^Splash|^Stack", m[2].split("|")[0]) and "Reverse" not in m[2].split("|")[0]:
                    w = os.path.join(t, "x.wav"); show(subprocess.run([sys.argv[1], str(k), str(pad), w, vel], capture_output=True, text=True, check=True).stdout.strip(), measure(read(w)))
                pad += 1
