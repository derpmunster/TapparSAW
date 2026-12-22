#!/usr/bin/env python3
"""The left/right balance of every factory groove (1.0.13; Eetu heard four songs "panned too much to the right").

    python3 niilbongo/tools/audit/balance.py /tmp/nbbal.txt [kit number]      (balance.cpp says how to make nbbal.txt)

Adds up each pad's energy over the groove's strokes on each side, by the pads' places in FactoryKits.h, and prints right minus
left in dB: loudness (K-weighted), 300 to 2500 Hz and above 2.5 kHz, where one busy shaker can carry most of a groove's top.
With a kit number: what each pad carries, and the main grooves that lean most."""
import collections, math, os, re, sys
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "engine")
V = {"X": 1.0, "x": .8, "o": .6, ".": .35, **{str(d): d / 10 for d in range(1, 10)}}
BANDS = ("loud", "mid", "high")

def kits():
    for name, body in re.findall(r'\{"([^"]+)", \d+, "[^"]*", \{\n(.*?)\}\},', open(os.path.join(HERE, "FactoryKits.h")).read(), re.S):
        pads = {}
        for i, e in enumerate(re.findall(r'"([^"]*)"', body)):
            f = e.split("|"); m = re.search(r" 1=(-?[\d.]+)", " " + f[2][1:]) if len(f) > 2 and f[2][:1] == "f" else None
            if e: pads[i] = (f[0], float(m.group(1)) if m else 0.0)
        yield name, pads

def grooves():
    for l in open(os.path.join(HERE, "Grooves.h")):
        m = re.match(r"\s*\{(\d+), (\d+), ", l)
        if not m: continue
        name, _, rows = re.findall(r'"([^"]*)"', l)[:3]
        yield int(m[1]), int(m[2]), name, [(int(re.match(r"\d+", r).group()), r.split(":")[1]) for r in rows.split(";")]

def carried(kit, rows, E): # pad -> its energy over the groove's strokes, per band (a roll row plays two strokes a step)
    out = collections.defaultdict(lambda: [0, 0, 0])
    for p, row in rows:
        for c in row:
            e = E.get((kit, p % 100, round(V[c] * 10))) if c in V else None
            for b in range(3): out[p % 100][b] += e[b] * (2 if p // 100 == 1 else 1) if e else 0
    return out

def lean(en, pads): # the engine's pan law: cos and sin
    r = []
    for b in range(3):
        side = [sum(e[b] * f((pads[p][1] + 1) * math.pi / 4) ** 2 for p, e in en.items() if p in pads) for f in (math.cos, math.sin)]
        r.append(10 * math.log10(side[1] / side[0]) if min(side) > 0 else 0)
    return r

if __name__ == "__main__":
    E = {tuple(map(int, l.split()[:3])): tuple(map(float, l.split()[3:])) for l in open(sys.argv[1])}
    only = int(sys.argv[2]) if len(sys.argv) > 2 else None; G = list(grooves())
    for k, (name, pads) in enumerate(kits()):
        if only not in (None, k): continue
        rows = [(num, n, carried(k, r, E)) for num, kit, n, r in G if kit == k]; L = [(num, n, lean(en, pads)) for num, n, en in rows]
        print("%-16s %3d grooves " % (name, len(L)) + "  ".join("%s %+4.1f (5..95 %% %+4.1f %+4.1f, %d over 3 dB)" % (BANDS[b], sum(x[2][b] for x in L) / len(L), sorted(x[2][b] for x in L)[len(L) // 20],
              sorted(x[2][b] for x in L)[-1 - len(L) // 20], sum(abs(x[2][b]) > 3 for x in L)) for b in range(3)))
        if only is None: continue
        share = collections.defaultdict(lambda: [0, 0, 0])
        for num, n, en in rows:
            for b in range(3):
                t = sum(e[b] for e in en.values()) or 1
                for p, e in en.items(): share[p][b] += 100 * e[b] / t / len(rows)
        for p, s in sorted(share.items(), key=lambda x: -x[1][1] - x[1][2])[:24]: print("    %-18s place %+5.2f   carries %s" % (*pads.get(p, ("?", 0)), "  ".join("%s %4.1f %%" % x for x in zip(BANDS, s))))
        for num, n, b in sorted((x for x in L if x[0] < 4096), key=lambda x: -max(map(abs, x[2])))[:12]: print("    %5d %-28s %s" % (num, n, "  ".join("%s %+4.1f" % x for x in zip(BANDS, b))))
