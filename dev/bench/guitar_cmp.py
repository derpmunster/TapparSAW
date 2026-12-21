#!/usr/bin/env python3
"""Scores a guitar model against recordings of a real one (1.12): how far each partial's level, the noise between the partials and
the brightness are from the recording, frame by frame over the first 2.6 s, for nine notes across the neck. Lower is closer.
Nothing of the recordings ships.

Recordings: the General MIDI guitars of FluidR3 (MIT), as MP3 in github.com/gleitz/midi-js-soundfonts (one loudness each; the
loops after about a second make the long tails unreliable, so the last frame weighs less). From the repository root:
    python3 dev/bench/guitar_cmp.py fetch <cache folder>                       # about 2 MB, nine notes of nine instruments
    python3 dev/bench/guitar_cmp.py <cache folder>/<instrument> <model> [k1 .. k6]   # model by name or number; /tmp/models must be built
Instruments: acoustic_guitar_nylon, acoustic_guitar_steel, electric_guitar_jazz, electric_guitar_clean, electric_guitar_muted,
overdriven_guitar, distortion_guitar, banjo, guitar_fret_noise. `DETAIL=1` prints the partial tables; `VEL=.7` sets the model's velocity.
"""
import os, subprocess, sys, wave
import numpy as np

NOTES = {"E2": 40, "A2": 45, "D3": 50, "G3": 55, "B3": 59, "E4": 64, "A4": 69, "D5": 74, "G5": 79}
INSTRUMENTS = ["acoustic_guitar_nylon", "acoustic_guitar_steel", "electric_guitar_jazz", "electric_guitar_clean", "electric_guitar_muted", "overdriven_guitar", "distortion_guitar", "banjo", "guitar_fret_noise"]
URL = "https://raw.githubusercontent.com/gleitz/midi-js-soundfonts/gh-pages/FluidR3_GM/{}-mp3/{}.mp3"
FRAMES = [(0, .05), (.05, .15), (.15, .4), (.4, .8), (.8, 1.6), (1.6, 2.6)]
WEIGHT = [1, 1, 1, 1, .7, .3]


def load(p):
    w = wave.open(p); n, ch = w.getnframes(), w.getnchannels(); x = np.frombuffer(w.readframes(n), dtype=np.int16).reshape(-1, ch) / 32768.
    return x.mean(axis=1), w.getframerate()


def features(m, sr, note, B=3e-5):
    t = int(np.argmax(np.abs(m) > .05 * np.abs(m).max())); m = m[max(0, t - int(.002 * sr)):]
    f0 = 440 * 2 ** ((note - 69) / 12); peak = np.abs(m[:int(.1 * sr)]).max() + 1e-9
    P, noise, cen = [], [], []
    for a, d in FRAMES:
        d = max(d, 10 / f0); s = m[int(a * sr):int((a + d) * sr)]; N = len(s)
        if N < 64: P.append([-90] * 16); noise.append(np.nan); cen.append(np.nan); continue
        w = np.hanning(N); S = np.abs(np.fft.rfft(s * w)) * 2 / w.sum(); fr = np.fft.rfftfreq(N, 1 / sr); E = S ** 2; mask = np.zeros(len(fr), bool); row = []
        for n in range(1, 17):
            f = n * f0 * np.sqrt(1 + B * n * n)
            if f > 16000: row.append(-90); continue
            near = np.abs(fr - f) < max(1.5 * sr / N, .03 * f0); mask |= near
            row.append(max(20 * np.log10(S[near].max() / peak + 1e-9), -90) if near.any() else -90)
        for n in range(17, 120):
            f = n * f0 * np.sqrt(1 + B * n * n)
            if f > sr / 2: break
            mask |= np.abs(fr - f) < max(1.5 * sr / N, .03 * f0)
        P.append(row); noise.append(10 * np.log10(E[~mask].sum() / (E.sum() + 1e-20) + 1e-12)); cen.append((S * fr).sum() / (S.sum() + 1e-20) + 1)
    return np.array(P), np.array(noise), np.array(cen)


def render(model, note, vel, knobs, out):
    subprocess.run([os.environ.get("MODELS", "/tmp/models"), "wav", str(model), str(note), str(vel), "3", out] + knobs, check=True, stdout=subprocess.DEVNULL)


def main():
    if sys.argv[1] == "fetch":
        d = sys.argv[2]
        for ins in INSTRUMENTS:
            os.makedirs(os.path.join(d, ins), exist_ok=True)
            for n in NOTES:
                o = os.path.join(d, ins, n + ".wav")
                if os.path.exists(o): continue
                subprocess.run(["curl", "-sf", "-o", "/tmp/_take.mp3", URL.format(ins, n)], check=True)
                subprocess.run(["ffmpeg", "-v", "error", "-i", "/tmp/_take.mp3", "-ar", "48000", "-ac", "1", "-c:a", "pcm_s16le", o, "-y"], check=True)
        return
    d = sys.argv[1]; model = sys.argv[2] if len(sys.argv) > 2 else "7"; knobs = sys.argv[3:]; detail = os.environ.get("DETAIL"); vel = os.environ.get("VEL", ".7")
    parts = {"partials": [], "attack": [], "noise": [], "brightness": []}
    for n, midi in NOTES.items():
        ref = os.path.join(d, n + ".wav")
        if not os.path.exists(ref): continue
        out = "/tmp/_gc_%d_%s.wav" % (os.getpid(), n); render(model, midi, vel, knobs, out)
        a, b = features(*load(ref), midi), features(*load(out), midi)
        ra, rb = np.maximum(a[0], -60), np.maximum(b[0], -60); keep = (ra > -60) | (rb > -60)
        ra, rb = ra - a[0][0].max(), rb - b[0][0].max()
        w = np.array(WEIGHT)[:, None] * np.ones_like(ra)
        dp = (np.abs(ra - rb) * w)[keep].sum() / w[keep].sum(); da = np.abs(ra[0] - rb[0])[keep[0]].mean()
        dn = np.nanmean(np.abs(a[1][:2] - b[1][:2])); dc = (np.abs(np.log2(a[2] / b[2])) * WEIGHT).sum() / sum(WEIGHT) * 12
        parts["partials"].append(dp); parts["attack"].append(da); parts["noise"].append(dn); parts["brightness"].append(dc)
        print("%-3s  partials %5.1f  attack %5.1f  noise %5.1f (real %5.1f model %5.1f in the first 50 ms)  brightness %4.1f st (real %5.0f model %5.0f Hz at 50 ms, %5.0f / %5.0f at 0.4 s)"
              % (n, dp, da, dn, a[1][0], b[1][0], dc, a[2][0], b[2][0], a[2][3], b[2][3]))
        if detail:
            for i, (x, y) in enumerate(zip(ra, rb)): print("      %.2fs real " % FRAMES[i][0] + " ".join("%4.0f" % q for q in x)); print("            model " + " ".join("%4.0f" % q for q in y))
    w = {"partials": 1, "attack": .5, "noise": .3, "brightness": .5}
    score = sum(w[k] * np.nanmean(v) for k, v in parts.items() if v)
    print("score %.2f  " % score + "  ".join("%s %.1f" % (k, np.nanmean(v)) for k, v in parts.items() if v))
    for n in NOTES: p = "/tmp/_gc_%d_%s.wav" % (os.getpid(), n); os.path.exists(p) and os.remove(p)


if __name__ == "__main__":
    main()
