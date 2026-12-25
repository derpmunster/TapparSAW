#!/usr/bin/env python3
"""The sound check (1.0.8): is any pad too loud next to the rest of its kit, as an ear hears it?

    g++ -std=c++17 -O2 -w -I. niilbongo/tools/soundcheck.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbsc
    /tmp/nbsc .8 /tmp/nbsc.raw 0 > /tmp/nbsc.txt          # 0: Dry, how a kit opens (a kit number after it: only that kit)
    python3 niilbongo/tools/soundcheck.py /tmp/nbsc.txt /tmp/nbsc.raw [--write]    # then kits.py again

kits.py levels pads by their loudest 10 ms, unweighted. Eetu heard one ringing sound after another as far too loud (bells,
cowbells, agogos, triangles, foley clinks): a ring holds its level for a long time, and sits at 1 to 5 kHz, where the ear is
most sensitive. So this check weighs each pad by the ear's equal-loudness curve (ISO 226, 70 phon) over its loudest 200 ms,
and compares it with its kit: drum kits with the median of snare, clap, snare 2 and the toms (1.0.12: as 1.0.11 measured it); percussion kits with the
median of their main drums. Calibrated on the 26 pads they called too loud in 1.0.6: every one stood out by 1.7 dB or more over
these caps, while the median unflagged pad sat near its kit. --write adds the cut for every pad over its cap to
soundcheck.txt (kit|pad|dB, cumulative), which kits.py applies. Run it again after kits.py: it should find nothing.
"""
import os, re, statistics as st, sys
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
# ISO 226:2003 equal-loudness contours
F = np.array([20,25,31.5,40,50,63,80,100,125,160,200,250,315,400,500,630,800,1000,1250,1600,2000,2500,3150,4000,5000,6300,8000,10000,12500])
AF = np.array([.532,.506,.480,.455,.432,.409,.387,.367,.349,.330,.315,.301,.288,.276,.267,.259,.253,.250,.246,.244,.243,.243,.243,.242,.242,.245,.254,.271,.301])
LU = np.array([-31.6,-27.2,-23.0,-19.1,-15.9,-13.0,-10.3,-8.1,-6.2,-4.5,-3.1,-2.0,-1.1,-.4,0,.3,.5,0,-2.7,-4.1,-1.0,1.7,2.5,1.2,-2.1,-7.1,-11.2,-10.7,-3.1])
TF = np.array([78.5,68.7,59.5,51.1,44.0,37.5,31.5,26.5,22.1,17.9,14.4,11.4,8.6,6.2,4.4,3.0,2.2,2.4,3.5,1.7,-1.3,-4.2,-6.0,-5.4,-1.5,6.0,12.6,13.9,12.3])
def weights(phon=70):
    a = 4.47e-3 * (10 ** (.025 * phon) - 1.15) + (.4 * 10 ** (((TF + LU) / 10) - 9)) ** AF
    w = phon - ((10 / AF) * np.log10(a) - LU + 94); w -= np.interp(1000, F, w)
    return np.r_[F, 16000, 20000, 24000], np.r_[w, w[-1] - 12, w[-1] - 30, w[-1] - 40]

RING = ("Bell", "Cowbell", "Agogo", "Kalimba", "Chime", "Triangle", "Crotale", "Glock", "Clink", "Coin", "Spoon", "Zill", "Manjira", "Gong",
        "Bowl", "Anvil", "Balafon", "Marimba", "Xylo", "Pan", "Steel", "Pipe", "Chimta", "Bottle", "Water Drop", "Rubber", "Perc", "Cymbal", "Tam")
# how far above its kit's reference each kind of pad may sit, in weighted dB (drum kits, percussion kits)
# 1.0.13: a drum kit's snare may stand 6 over it, was 4: the kits are measured Dry now, and neither Dry nor the new Mix has the hard compressor that held the snares down when the caps were set
CAP = {0: dict(ring=2, perc=3, clap=10, cym=7, ride=3.5, ohat=3.5, hat=0, snare=6, tom=4, kick=4, fx=6),
       1: dict(ring=2, perc=5, clap=4, cym=4, ride=4, ohat=4, hat=4, snare=4, tom=6, kick=4, fx=4)}

# 1.0.12: the toms were re-voiced, nine of them, and set by ear by tomlevel.py, so they no longer set a drum kit's reference: each
# keeps the reference it had in 1.0.11 (the median of snare, clap, snare 2 and its six toms), measured from its snares and clap
REF_1011 = {"House": 4, "Techno": -0.46, "Trance": -3.32, "DnB": -2.64, "Jungle": -2.84, "Hip-Hop": -4.26, "Trap": 0, "Synthwave": -0.76, "Electro": 6.54,
            "Breakbeat": -3.41, "Lo-fi Chill": -1.84, "Pop Rock": -3.89, "GM Acoustic": -4.4, "Jazz": 5.91, "Metal": -6.18}

# 1.0.13 (long run, Stage 2): the pads kits.py brings down on purpose so a percussion kit leaves 2-6 kHz to the drum kit (PERC_BAND,
# shakers, clave, tek) do not set their kit's reference: they would pull it down and make every drum look too loud
import ast
_src = open(os.path.join(HERE, "kits.py")).read(); _at = _src.index("PERC_BAND = {")
BAND = set(ast.literal_eval(_src[_at + len("PERC_BAND = "):_src.index("}\n", _at) + 1]))
def group(role, name):
    if role in ("riser", "fx"): return "fx"
    if role in ("perc", "cym", "hat") and any(w in name for w in RING): return "ring"
    return role

def pads():
    src = open(os.path.join(HERE, "..", "engine", "FactoryKits.h")).read()
    out = {}
    for k, (name, kind, body) in enumerate(re.findall(r'\{"([^"]+)", (\d+), "[^"]*", \{\n(.*?)\}\},', src, re.S)):
        for i, e in enumerate(re.findall(r'"([^"]*)"', body)):
            if e: out[(k, i)] = (name, int(kind)) + tuple(e.split("|")[:2])
    return out

def measure(raw, n):
    fx, wx = weights(); N, hop = 2048, 480; bins = np.fft.rfftfreq(N, 1 / 48000)
    wl = 10 ** (np.interp(np.log10(np.maximum(bins, 20)), np.log10(fx), wx) / 10); wl[bins < 20] = 0
    win = np.hanning(N); x = np.fromfile(raw, dtype=np.int16).astype(np.float32).reshape(n, -1) / 32767; out = []
    for s in x:
        fr = np.lib.stride_tricks.sliding_window_view(np.r_[s, np.zeros(N)], N)[::hop] * win
        p = (np.abs(np.fft.rfft(fr, axis=1)) ** 2) @ wl
        out.append(10 * np.log10(np.convolve(p, np.ones(20) / 20, "valid").max() + 1e-12))
    return out

def main():
    txt, raw = sys.argv[1], sys.argv[2]
    info = pads(); keys = [tuple(map(int, l.split()[:2])) for l in open(txt) if l.strip()]
    rows = [dict(zip(("kit", "kind", "pad", "role"), info[k]), i=k[1], m=m) for k, m in zip(keys, measure(raw, len(keys)))]
    bykit = {}
    for r in rows: bykit.setdefault(r["kit"], []).append(r)
    for rs in bykit.values():
        if rs[0]["kind"] == 0: ref = st.median(r["m"] for r in rs if r["i"] in (2, 3, 4)) + REF_1011.get(rs[0]["kit"], -2.6)
        else: ref = st.median(r["m"] for r in rs if r["i"] < 16 and r["role"] not in ("clap", "fx", "riser") and not any(w in r["pad"] for w in RING) and (r["kit"], r["pad"]) not in BAND)
        for r in rs: r["rel"] = r["m"] - ref
    tf = os.path.join(HERE, "soundcheck.txt"); have = {}
    if os.path.exists(tf):
        for l in open(tf):
            if "|" in l: k, p, d = l.rstrip("\n").split("|"); have[(k, p)] = float(d)
    over = []
    for r in rows:
        cap = CAP[r["kind"]][group(r["role"], r["pad"])]
        if r["rel"] > cap + .5: over.append((r["kit"], r["pad"], group(r["role"], r["pad"]), r["rel"], max(-15, cap - r["rel"])))
    for kit, pad, g, rel, cut in sorted(over, key=lambda o: o[4]): print("%-16s %-20s %-5s %+5.1f over its kit, cut %5.1f dB" % (kit, pad, g, rel, cut))
    print("%d of %d pads over their cap" % (len(over), len(rows)))
    if "--write" in sys.argv:
        for kit, pad, g, rel, cut in over: have[(kit, pad)] = round(max(-24, have.get((kit, pad), 0) + cut), 1)
        open(tf, "w").write("# Written by soundcheck.py: decibels kits.py adds to a pad's level. Cumulative: run the check again after kits.py.\n" +
                            "".join("%s|%s|%g\n" % (k, p, d) for (k, p), d in sorted(have.items())))
if __name__ == "__main__": main()
