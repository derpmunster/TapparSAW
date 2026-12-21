#!/usr/bin/env python3
"""The toms' levels (1.0.12): each drum kit's nine toms as an ear hears them next to the snare and the kick.

    g++ -std=c++17 -O2 -w -I. niilbongo/tools/soundcheck.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbsc
    /tmp/nbsc .8 /tmp/nbsc.raw 0 > /tmp/nbsc.txt    # the kits dry, as they start
    python3 niilbongo/tools/tomlevel.py /tmp/nbsc.txt /tmp/nbsc.raw [--write]    # then kits.py again

kits.py levels every pad by its loudest 10 ms. A ringing tom sounds louder than that says, and a floor tom far quieter: the
ear hears little at 50-80 Hz. So, weighed as the sound check weighs (ISO 226, the loudest 200 ms):
- the three smallest rack toms sit 3 dB under the kit's snare;
- every other tom keeps half of its distance under them, so the floor toms sound big but not as loud as the racks;
- but no tom's loudest 10 ms goes over the snare's (a short tom stays a short tom, it is not turned up to sound as long);
- and no tom carries more 40-100 Hz than the kit's kick (its loudest 100 ms; 1 dB of grace, Metal 2 as its kick is a click).
--write adds the change for every tom to tomtrims.txt (kit|pad|dB, cumulative), which kits.py applies.
"""
import os, sys, statistics as st
import numpy as np
sys.argv, _args = sys.argv[:1], sys.argv
import soundcheck as sc
sys.argv = _args
HERE = os.path.dirname(os.path.abspath(__file__))
NINE = ("Low Tom 5", "Low Tom 4", "Low Tom 3", "Low Tom 2", "Low Tom", "Mid Tom 2", "Mid Tom", "Hi Tom 2", "Hi Tom")
UNDER, KEEP, GRACE = 3, .5, {"Metal": 2}

def low(x): # the loudest 100 ms of 40-100 Hz, dB
    lb = np.fft.rfftfreq(4800, 1 / 48000); band = (lb >= 40) & (lb <= 100); win = np.hanning(4800); best = -200
    for j in range(0, len(x) - 4800, 960):
        W = np.abs(np.fft.rfft(x[j:j + 4800] * win)) ** 2; best = max(best, 10 * np.log10(W[band].sum() + 1e-12))
    return best

def main():
    txt, raw = sys.argv[1], sys.argv[2]
    info = sc.pads(); keys = [tuple(map(int, l.split()[:2])) for l in open(txt) if l.strip()]
    ear = sc.measure(raw, len(keys)); x = np.fromfile(raw, dtype=np.int16).astype(np.float32).reshape(len(keys), -1) / 32767
    r10 = [float(l.split()[5]) for l in open(txt) if l.strip()]
    rows = [dict(zip(("kit", "kind", "pad", "role"), info[k]), i=k[1], m=m, x=x[j], r10=r10[j]) for j, (k, m) in enumerate(zip(keys, ear))]
    change = {}
    for kit in dict.fromkeys(r["kit"] for r in rows):
        rs = [r for r in rows if r["kit"] == kit]
        toms = {r["pad"]: r for r in rs if r["pad"] in NINE and r["role"] == "tom"}
        if len(toms) < 9 or rs[0]["kind"] != 0: continue
        sn = next(r for r in rs if r["i"] == 2); snare = sn["m"]; kick = low(next(r for r in rs if r["i"] == 0)["x"])
        racks = st.median(toms[n]["m"] for n in NINE[-3:]); target = snare - UNDER
        out = []
        for n in NINE:
            r = toms[n]; want = target + min(0, KEEP * (r["m"] - racks)); d = want - r["m"]
            d = min(d, kick + GRACE.get(kit, 1) - low(r["x"]), sn["r10"] - r["r10"]) # never boomier than the kick, never a harder hit than the snare
            change[(kit, n)] = round(d, 1); out.append("%+.1f" % d)
        print("%-14s snare %5.1f racks %5.1f  %s" % (kit, snare, racks, " ".join(out)))
    if "--write" in sys.argv:
        tf = os.path.join(HERE, "tomtrims.txt"); have = {}
        if os.path.exists(tf):
            for l in open(tf):
                if "|" in l and not l.startswith("#"): k, p, d = l.rstrip("\n").split("|"); have[(k, p)] = float(d)
        for k, d in change.items(): have[k] = round(have.get(k, 0) + d, 1)
        open(tf, "w").write("# Written by tomlevel.py: decibels kits.py adds to a tom's level. Cumulative: run it again after kits.py.\n" +
                            "".join("%s|%s|%g\n" % (k, p, d) for (k, p), d in sorted(have.items())))
    print("largest change %.1f dB" % max(abs(d) for d in change.values()))

if __name__ == "__main__": main()
