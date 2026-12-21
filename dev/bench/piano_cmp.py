#!/usr/bin/env python3
"""Scores the Grand Piano model against a real grand (1.11.2): how far each partial's level, the noise between the partials, the
brightness and the stereo width are from the recordings, frame by frame over the first 3.2 s, for 13 keys at three loudnesses.
Lower is closer. Nothing of the recordings ships.

Recordings: VCSL by Versilian Studios (CC0), github.com/sgossner/VCSL, Steinway B, no pedal, close (as tools/piano_111.py).
    python3 dev/bench/piano_cmp.py <cache folder> [model] [k1 .. k6]   # model 4 = Grand; the bench /tmp/models must be built
The cache folder holds the takes as <note>_v<2|3|4>.wav (A#0 written As0), 4 s, 48 kHz, as `fetch` below leaves them.
    python3 dev/bench/piano_cmp.py fetch <cache folder>
Prints a line per take and the score by part; `DETAIL=1` prints the partial tables too.
"""
import os, subprocess, sys, wave
import numpy as np

NOTES = ["A#0", "F#1", "C2", "F#2", "C3", "F#3", "C4", "F#4", "C5", "F#5", "C6", "F#6", "C7"]
UPRIGHT = os.environ.get("UPRIGHT")  # UPRIGHT=1: the Yamaha upright (C1 to C6, sustain takes, loudness 1 to 3) against model 5
if UPRIGHT: NOTES = ["C1", "C2", "C3", "C4", "C5", "C6"]  # its takes are named an octave low: "C3" sounds as C4
MIDI = {"C1": 24, "A#0": 22, "F#1": 30, "C2": 36, "F#2": 42, "C3": 48, "F#3": 54, "C4": 60, "F#4": 66, "C5": 72, "F#5": 78, "C6": 84, "F#6": 90, "C7": 96}
VEL = {1: .45, 2: .7, 3: .95} if UPRIGHT else {2: .45, 3: .7, 4: .95}  # the takes' three loudnesses as velocities (VCSL evens out their levels, so only their tone is compared)
FRAMES = [(0, .05), (.05, .15), (.15, .4), (.4, .8), (.8, 1.6), (1.6, 3.2)]
URL = "https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Upright%20Piano,%20Yamaha/Sustains/Upright1_Sus_{}_vl{}_rr1.wav" if UPRIGHT else "https://raw.githubusercontent.com/sgossner/VCSL/master/Chordophones/Zithers/Grand%20Piano,%20Steinway%20B/NoSus/JHPiano_NoSus_Close_{}_vl{}_rr1.wav"
if UPRIGHT: MIDI = {k: v + 12 for k, v in MIDI.items()}


def fname(n, v): return "%s_v%d.wav" % (n.replace("#", "s"), v)


def load(p):
    w = wave.open(p); n, ch = w.getnframes(), w.getnchannels(); x = np.frombuffer(w.readframes(n), dtype=np.int16).reshape(-1, ch) / 32768.
    return (x if ch == 2 else np.repeat(x, 2, axis=1)), w.getframerate()


def stretch(note): return 1.1e-4 if note < 48 else 3.5e-4 * 2 ** (1.75 * (note - 60) / 12)


def features(x, sr, note):
    m = x.mean(axis=1); t = int(np.argmax(np.abs(m) > .05 * np.abs(m).max())); x = x[max(0, t - int(.002 * sr)):]; m = x.mean(axis=1)
    f0 = 440 * 2 ** ((note - 69) / 12); B = stretch(note); peak = np.abs(m[:int(.1 * sr)]).max() + 1e-9
    P, noise, cen = [], [], []
    for a, d in FRAMES:
        d = max(d, 10 / f0); s = m[int(a * sr):int((a + d) * sr)]; N = len(s); w = np.hanning(N)
        S = np.abs(np.fft.rfft(s * w)) * 2 / w.sum(); fr = np.fft.rfftfreq(N, 1 / sr); E = S ** 2; mask = np.zeros(len(fr), bool); row = []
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
    L, R = x[:int(1.5 * sr), 0], x[:int(1.5 * sr), 1]; side = max(10 * np.log10(((L - R) ** 2).sum() / ((L + R) ** 2).sum() + 1e-12), -30)
    level = 20 * np.log10(np.sqrt((m[:int(.4 * sr)] ** 2).mean()) + 1e-9)
    return np.array(P), np.array(noise), np.array(cen), side, level


def render(model, note, vel, knobs, out):
    if os.environ.get("PN"):  # a whole patch instead of the bare model: PN="<preset>|<morph instrument + 1>|<param index>=<value> ..." through dev/bench/pn.cpp
        preset, morph, *rest = os.environ["PN"].split("|"); extra = rest[0].split() if rest else []
        subprocess.run(["/tmp/pn", preset, morph, str(note), str(vel), "4", out] + extra, check=True, stdout=subprocess.DEVNULL); return
    subprocess.run(["/tmp/models", "wav", str(model), str(note), str(vel), "4", out] + knobs, check=True, stdout=subprocess.DEVNULL)


def main():
    if sys.argv[1] == "fetch":
        d = sys.argv[2]; os.makedirs(d, exist_ok=True)
        for n in NOTES:
            for v in VEL:
                o = os.path.join(d, fname(n, v))
                if os.path.exists(o): continue
                subprocess.run(["curl", "-sf", "-o", "/tmp/_take.wav", URL.format(n.replace("#", "%23"), v)], check=True)
                subprocess.run(["ffmpeg", "-v", "error", "-i", "/tmp/_take.wav", "-t", "4", "-ar", "48000", "-c:a", "pcm_s16le", o, "-y"], check=True)
        return
    d = sys.argv[1]; model = sys.argv[2] if len(sys.argv) > 2 else "4"; knobs = sys.argv[3:]; detail = os.environ.get("DETAIL")
    parts, tot = {"partials": [], "attack": [], "noise": [], "brightness": [], "width": [], "dynamics": []}, []
    levels = {}
    for n in NOTES:
        for v in VEL:
            ref = os.path.join(d, fname(n, v))
            if not os.path.exists(ref): continue
            out = "/tmp/_pc_%s_%d.wav" % (n.replace("#", "s"), v); render(model, MIDI[n], VEL[v], knobs, out)
            a, b = features(*load(ref), MIDI[n]), features(*load(out), MIDI[n]); levels[(n, v)] = (a[4], b[4])
            # partials: shape relative to each frame's own strongest partial in the first frame, so overall level does not count
            ra, rb = np.maximum(a[0], -60), np.maximum(b[0], -60); keep = (ra > -60) | (rb > -60)
            ra, rb = ra - a[0][0].max(), rb - b[0][0].max()
            # noise: the attack only, later the room, the recording's floor and the stretch guess count as noise
            dp = np.abs(ra - rb)[keep].mean(); da = np.abs(ra[0] - rb[0])[keep[0]].mean()
            dn = np.nanmean(np.abs(a[1][:2] - b[1][:2])); dc = np.abs(np.log2(a[2] / b[2])).mean() * 12; dw = abs(a[3] - b[3])
            parts["partials"].append(dp); parts["attack"].append(da); parts["noise"].append(dn); parts["brightness"].append(dc); parts["width"].append(dw)
            print("%-4s v%d  partials %5.1f  attack %5.1f  noise %5.1f (real %5.1f model %5.1f in the first 50 ms)  brightness %4.1f st  width real %5.1f model %5.1f dB"
                  % (n, v, dp, da, dn, a[1][0], b[1][0], dc, a[3], b[3]))
            if detail:
                for i, (x, y) in enumerate(zip(ra, rb)): print("      %.2fs real " % FRAMES[i][0] + " ".join("%4.0f" % q for q in x)); print("            model " + " ".join("%4.0f" % q for q in y))
    for n in NOTES:  # how much louder the loud take is than the soft one, real against the model
        lo, hi = min(VEL), max(VEL)
        if (n, lo) in levels and (n, hi) in levels:
            ra, rb = levels[(n, hi)][0] - levels[(n, lo)][0], levels[(n, hi)][1] - levels[(n, lo)][1]; parts["dynamics"].append(abs(ra - rb))
            if detail: print("%-4s soft to loud: real %+.1f dB, model %+.1f dB" % (n, ra, rb))
    w = {"partials": 1, "attack": .5, "noise": .3, "brightness": .5, "width": .1, "dynamics": 0}
    score = sum(w[k] * np.nanmean(v) for k, v in parts.items() if v)
    print("score %.2f  " % score + "  ".join("%s %.1f" % (k, np.nanmean(v)) for k, v in parts.items() if v))


if __name__ == "__main__":
    main()
