#!/usr/bin/env python3
"""Measures the held instruments of 1.11 (brass, bowed strings, woodwinds) from CC0 recordings and writes engine/ModelSpectra.h.

For each instrument, a soft and a loud take of four to six notes across its range: the harmonic levels of the held part
(0.3 to 0.9 s after the start, three windows averaged), in dB under the take's total power, up to 40 harmonics or 15 kHz.
The engine looks a playing note's harmonics up by frequency in the two measured notes around it (so formants stay where they
are), then blends soft and loud by how hard the note plays. Pitch is found from the audio: the libraries name octaves
differently. Nothing of the recordings ships, only these numbers.

Recordings: VSCO-2-CE and VCSL by Versilian Studios (CC0), github.com/sgossner. Run from the repository root:
    python3 tools/spectra_111.py [cache folder]      # downloads about 130 takes, one at a time, and deletes each after measuring
"""
import copy, json, os, subprocess, sys, urllib.parse, wave
import numpy as np

VSCO = "https://raw.githubusercontent.com/sgossner/VSCO-2-CE/master/"
VCSL = "https://raw.githubusercontent.com/sgossner/VCSL/master/"
TS = "Brass/Trumpet/sus/Sum_SHTrumpet_sus_"
HM = "Brass/Trumpet/harmonM-sus/Sum_SHTrumpet_harmonM-sus_"
TB = "Brass/Tenor Trombone/sus/tenortbn_sus_"
HN = "Brass/F Horn/sus/MOHorn_sus_"
VN = "Strings/Solo Violin/Arco Vib/LLVln_ArcoVib_"
CS = "Strings/Cello Section/susvib/susvib_"
CB = "Strings/Solo Contrabass/SusVib/BKCtbss_SusVib_"
VS = "Strings/Violin Section/susVib/VlnEns_susVib_"
FL = "Woodwinds/Flute/susNV/LDFlute_susNV_"
CL = "Woodwinds/Clarinet/susLong/DCClar_susLong_"
OB = "Woodwinds/Oboe/Sus/Oboe_Sus_"
SX = "Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato/BrettTenor_NV_Main_"

# model: (soft takes, loud takes), in engine order from Trumpet (12) to Saxophone (24)
TAKES = {
    "Trumpet": ([VSCO + TS + n + "_v1_rr1.wav" for n in ("C3", "G3", "D4", "A4", "C5")], [VSCO + TS + n + "_v3_rr1.wav" for n in ("C3", "G3", "D4", "A4", "C5")]),
    "Muted Trumpet": ([VSCO + HM + n + "_v1_rr1.wav" for n in ("C3", "G#3", "D4", "A4")], [VSCO + HM + n + "_v3_rr1.wav" for n in ("C3", "G#3", "D4", "A4")]),
    "Trombone": ([VSCO + TB + n + "_v1_1.wav" for n in ("F1", "A#1", "D2", "F2", "C3", "F3")], [VSCO + TB + n + "_v3_1.wav" for n in ("F1", "A#1", "D2", "F2", "C3", "F3")]),
    "French Horn": ([VSCO + HN + n + "_v1_1.wav" for n in ("C1", "G1", "D2", "A2", "C3", "D4", "F4")], [VSCO + HN + n + "_v3_1.wav" for n in ("C1", "G1", "D2", "A2", "C3")] + [VSCO + HN + n + "_v1_1.wav" for n in ("D4", "F4")]),  # the top two only soft: made brighter below
    "Brass Section": None,  # trumpet, trombone and horn together, see below
    "Violin": ([VSCO + VN + n + "_p.wav" for n in ("G3", "C4", "A4", "E5", "C6")], [VSCO + VN + n + "_f.wav" for n in ("G3", "C4", "A4", "E5", "C6")]),
    "Cello": ([VSCO + CS + n + "_v1_1.wav" for n in ("C1", "G1", "D2", "A2", "C3", "G3", "F4")], [VSCO + CS + n + "_v3_1.wav" for n in ("C1", "G1", "D2", "A2", "C3", "G3", "F4")]),
    "Double Bass": ([VSCO + CB + n + "_v1_rr1.wav" for n in ("F#0", "A#0", "E1", "A1", "E2", "B2")], [VSCO + CB + n + "_v3_rr1.wav" for n in ("F#0", "A#0", "E1", "A1", "E2", "B2")]),
    "Violins": ([VSCO + VS + n + "_v1.wav" for n in ("G2", "D3", "A3", "E4", "D5")], [VSCO + VS + n + "_v2.wav" for n in ("G2", "D3", "A3", "E4", "D5")]),
    "Flute": ([VSCO + FL + n + "_v1_1.wav" for n in ("C3", "A3", "E4", "C5", "A5")], [VSCO + FL + n + "_v3_1.wav" for n in ("C3", "A3", "E4", "A4", "A5")]),
    "Clarinet": ([VSCO + CL + n + "_v1_rr1_sum.wav" for n in ("F2", "A#2", "D3", "F3", "D4", "A#4")], [VSCO + CL + n + "_v3_rr1_sum.wav" for n in ("F2", "A#2", "D3", "F3", "D4", "A#4")]),
    "Oboe": ([VSCO + OB + n + "_v1_Main.wav" for n in ("A#2", "D3", "F3", "A#3", "D4", "F4", "A#4", "D5")], [VSCO + OB + n + "_v3_Main.wav" for n in ("A#2", "D3", "F3", "A#3", "D4", "F4", "A#4", "D5")]),
    "Saxophone": ([VCSL + SX + n + "_vl2_rr1.wav" for n in ("C2", "E2", "A#2", "D3", "F#3", "C4")], [VCSL + SX + n + "_vl3_rr1.wav" for n in ("C2", "E2", "A#2", "D3", "F#3", "C4")]),
}
NH = 40


def load(path):
    w = wave.open(path); n, ch, sw, sr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate(); b = w.readframes(n)
    if sw == 3:
        a = np.frombuffer(b, dtype=np.uint8).reshape(-1, 3).astype(np.int32); x = a[:, 0] | (a[:, 1] << 8) | (a[:, 2] << 16); x = np.where(x >= 1 << 23, x - (1 << 24), x) / float(1 << 23)
    elif sw == 2: x = np.frombuffer(b, dtype=np.int16) / 32768.0
    else: x = np.frombuffer(b, dtype=np.int32) / 2.0 ** 31
    return x.reshape(-1, ch).mean(axis=1), sr


def named(url):
    """The pitch a take's name gives. Both libraries call middle C "C3", an octave under the usual names."""
    import re
    m = re.search(r"_([A-G]#?)(-?\d)_", url.rsplit("/", 1)[1]); pc = "C C# D D# E F F# G G# A A# B".split().index(m.group(1))
    return 440 * 2 ** ((12 * (int(m.group(2)) + 2) + pc - 69) / 12)


def pitch(F, sr, N, near):
    """The fundamental within 6 % of the named pitch: the strongest sum over its first six harmonics (some low notes have a weak first)."""
    best, bf = -1e9, near
    for f0 in np.linspace(near * .94, near * 1.06, 400):
        s = 0
        for j in range(1, 7):
            i = int(round(f0 * j * N / sr))
            if i + 2 < len(F): s += np.log(F[max(1, i - 1):i + 2].max() + 1e-9) * (1 if j < 4 else .6)
        if s > best: best, bf = s, f0
    return bf


def measure(path, near):
    x, sr = load(path); a = np.abs(x); on = int(np.argmax(a > .1 * a.max())); x = x[on:]
    N = 1 << 14; frames = [x[int(t * sr):int(t * sr) + N] for t in (.3, .5, .7)]; frames = [f for f in frames if len(f) == N]
    if not frames: frames = [np.pad(x[:N], (0, max(0, N - len(x[:N]))))]
    P = sum(np.abs(np.fft.rfft(f * np.hanning(N))) ** 2 for f in frames) / len(frames); F = np.sqrt(P)
    f0 = pitch(F, sr, N, near); total = P[int(25 * N / sr):int(16000 * N / sr)].sum()
    levels = []
    for k in range(1, NH + 1):
        f = f0 * k
        if f > 15000: break
        w = min(.03, .4 / k); lo, hi = int(f * (1 - w) * N / sr), int(f * (1 + w) * N / sr) + 1
        p = P[max(1, lo):hi + 1].max(); levels.append(round(float(10 * np.log10(p / total + 1e-15)), 1))
    return {"hz": round(float(f0), 2), "db": levels, "rms": round(float(20 * np.log10(np.sqrt(np.mean(np.concatenate(frames) ** 2)) + 1e-9)), 1)}


def at(layer, f0, f, k, odd):
    """The level of a harmonic at f for a note of pitch f0, read from a layer the way engine/Models.h (Held::lookup) reads it."""
    i = 0
    while i + 1 < len(layer) and layer[i + 1]["hz"] <= f0: i += 1
    j = min(i + 1, len(layer) - 1); w = 0 if j == i else min(1, max(0, np.log(f0 / layer[i]["hz"]) / np.log(layer[j]["hz"] / layer[i]["hz"])))
    def one(m):
        d, n, x = m["db"], len(m["db"]), f / m["hz"]
        if x <= 1: return d[0] + 6 * np.log2(max(x, .1))
        if odd:
            a = int(np.floor(x))
            if (a & 1) != (k & 1): a -= 1
            a = max(a, 1); b = a + 2; u = (x - a) / 2
            da = d[a - 1] if a <= n else d[n - 1] - 12 * np.log2(a / n); db = d[b - 1] if b <= n else d[n - 1] - 12 * np.log2(b / n)
            return da + (db - da) * u
        a = int(np.floor(x)); u = x - a
        if a >= n: return d[n - 1] - 12 * np.log2(x / n)
        return d[a - 1] + (d[a] - d[a - 1]) * u
    return one(layer[i]) + (one(layer[j]) - one(layer[i])) * w


def centroid(db):
    p = 10 ** (np.array(db) / 10); return float((np.arange(1, len(db) + 1) * p).sum() / p.sum())


def tilt(db, per_octave):
    return [v + per_octave * np.log2(k + 1) for k, v in enumerate(db)]


def main():
    cache = sys.argv[1] if len(sys.argv) > 1 else "/tmp/spectra_111"; os.makedirs(cache, exist_ok=True); out = {}
    keep = os.path.join(cache, "measured.json")
    if os.path.exists(keep): out = json.load(open(keep))
    for name, takes in TAKES.items():
        if takes is None or name in out: continue
        out[name] = []
        for layer in takes:
            notes = []
            for url in layer:
                f = os.path.join(cache, "take.wav"); head, tail = url.split("master/"); r = subprocess.run(["curl", "-sf", "-o", f, head + "master/" + urllib.parse.quote(tail)])
                if r.returncode: print("could not fetch", url, file=sys.stderr); continue
                m = measure(f, named(url)); os.remove(f); notes.append(m); print(name, url.rsplit("/", 1)[1], m["hz"], m["db"][:6], m["rms"], file=sys.stderr)
            notes.sort(key=lambda m: m["hz"]); out[name].append(notes)
        json.dump(out, open(keep, "w"))
    # Low takes lose their fundamental to the room and the microphones (a horn's or a cello's lowest notes measure 40 to 80 dB under
    # their second harmonic, which no player hears): a take whose first harmonic is 30 dB or more under its strongest is left out,
    # and a first harmonic more than 15 dB under the strongest is raised to 15 dB under it.
    for name in list(out):
        for L in (0, 1):
            kept = []
            for m in out[name][L]:
                top = max(m["db"])
                if m["db"][0] < top - 30: print("left out", name, m["hz"], file=sys.stderr); continue
                m["db"][0] = max(m["db"][0], top - 15); kept.append(m)
            out[name][L] = kept
    # the sections: trumpet over trombone and horn, and the violins over the cellos, merged by pitch
    out["Brass Section"] = [sorted(copy.deepcopy(out["Trombone"][L][:3] + out["French Horn"][L][:2] + out["Trumpet"][L][1:]), key=lambda m: m["hz"]) for L in (0, 1)]
    out["Strings"] = [sorted(copy.deepcopy([m for m in out["Cello"][L] if m["hz"] < 180] + out["Violins"][L]), key=lambda m: m["hz"]) for L in (0, 1)]
    # Harder playing is brighter on every one of these instruments, but single takes disagree (a loud cello C4 measures darker than the
    # soft one: another player's day, another string). Where a loud take is not 25 % brighter than the soft layer at its pitch, it is
    # tilted up, the same number of dB on every octave of harmonics, until it is (at most 6 dB an octave: a high flute stays nearly pure).
    for name in out:
        odd = name == "Clarinet"
        for m in out[name][1]:
            soft = [at(out[name][0], m["hz"], m["hz"] * k, k, odd) for k in range(1, len(m["db"]) + 1)]
            want = 1.25 * centroid(soft)
            if centroid(m["db"]) >= want: continue
            lo, hi = 0.0, 6.0
            for _ in range(40):
                mid = (lo + hi) / 2
                if centroid(tilt(m["db"], mid)) < want: lo = mid
                else: hi = mid
            print("brighter", name, m["hz"], "by %.1f dB an octave" % hi, file=sys.stderr); m["db"] = [round(v, 1) for v in tilt(m["db"], hi)]
    order = ["Trumpet", "Muted Trumpet", "Trombone", "French Horn", "Brass Section", "Violin", "Cello", "Double Bass", "Strings", "Flute", "Clarinet", "Oboe", "Saxophone"]
    most = max(len(out[n][L]) for n in order for L in (0, 1))
    with open("engine/ModelSpectra.h", "w") as h:
        h.write("// Measured by tools/spectra_111.py from CC0 recordings (VSCO-2-CE and VCSL, Versilian Studios): for each held instrument, a soft\n")
        h.write("// and a loud take of a few notes, the level of each harmonic of the held sound in dB under the take's total power. Do not edit.\n#pragma once\n#include <cstdint>\n\nnamespace engine {\n\n")
        h.write(f"constexpr int kSpecHarmonics = {NH}, kSpecNotes = {most};\n")
        h.write("struct SpecNote { float hz; int n; int8_t db[kSpecHarmonics]; };\nstruct SpecLayer { int n; SpecNote note[kSpecNotes]; };\n")
        h.write("inline const SpecLayer kSpectra[13][2] = { // Trumpet .. Saxophone, soft then loud\n")
        for name in order:
            h.write(f"    {{ // {name}\n")
            for L in (0, 1):
                notes = out[name][L]; h.write(f"        {{{len(notes)}, {{")
                for m in notes: h.write(f"{{{m['hz']:.2f}f, {len(m['db'])}, {{{', '.join(str(int(round(max(-127, v)))) for v in m['db'])}}}}}, ")
                h.write("}},\n")
            h.write("    },\n")
        h.write("};\n\n} // namespace engine\n")
    print("wrote engine/ModelSpectra.h", file=sys.stderr)


if __name__ == "__main__":
    main()
