"""Stage 0 audit (long-run prompt, 2026-12-21): each kit as one instrument, from kitaudit.cpp's measurements.
    /tmp/nbkit > /tmp/kits.txt ; python3 niilbongo/tools/audit/kitaudit.py /tmp/kits.txt [/tmp/grooves.txt]
Velocity ladders (loudness at .35 and .7 against full), a tuning table (kick, snare, toms as notes), a masking list (pieces that play together
and cover each other's home band), pieces that sound alike across kits, and the stereo picture."""
import collections, io, math, os, statistics as S, sys, contextlib
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))
_argv = sys.argv; sys.argv = ["grooves.py"]; _cwd = os.getcwd(); os.chdir(os.path.dirname(os.path.dirname(HERE)))
with contextlib.redirect_stdout(io.StringIO()): import grooves as G
sys.argv = _argv; os.chdir(_cwd)
from grooveaudit import limb, read, KITS
NOTES = "C C# D D# E F F# G G# A A# B".split()
def note(f): 
    if f <= 0: return "-"
    m = 69 + 12 * math.log2(f / 440); n = round(m); return "%s%d%+d" % (NOTES[n % 12], n // 12 - 1, round(100 * (m - n)) // 10 * 10) if abs(m - n) > .25 else "%s%d" % (NOTES[n % 12], n // 12 - 1)
pads = []
for line in open(sys.argv[1]):
    a, b, c, d, nm = line.rstrip("\n").split("|"); k, p, pan = a.split(); l35, l70, l100 = map(float, b.split()); f0, f1, t40, bright, cen = map(float, c.split())
    pads.append(dict(kit=int(k), pad=int(p), pan=float(pan), l35=l35, l70=l70, l100=l100, f0=f0, f1=f1, t40=t40, bright=bright, cen=cen, bands=list(map(float, d.split())), name=nm, limb=limb(int(k), int(p))))
by = collections.defaultdict(list)
for p in pads: by[p["kit"]].append(p)
co = collections.defaultdict(collections.Counter); hits = collections.defaultdict(collections.Counter)
if len(sys.argv) > 2:
    for g in read(sys.argv[2]):
        at = collections.defaultdict(set)
        for t, pad, step, v in g["hits"]: at[step].add(pad); hits[g["kit"]][pad] += 1
        for s in at.values():
            for x in s:
                for y in s:
                    if x != y: co[g["kit"]][(x, y)] += 1
GROUP = {"kick": "kick", "snare": "snare", "clap": "snare", "rim": "snare", "hat": "hats", "ohat": "hats", "foot": "hats", "ride": "cymbals", "cym": "cymbals", "tom": "toms", "perc": "perc"}
print("== velocity ladders: dB at .7 and .35 under full velocity, median per group (the kit's spread of the .7 step in brackets)")
lad = {}
for k, P in sorted(by.items()):
    grp = collections.defaultdict(list)
    for p in P:
        if hits[k][p["pad"]] or not hits: grp[GROUP.get(p["limb"], "perc")].append((p["l70"] - p["l100"], p["l35"] - p["l100"]))
    row = {g: (S.median(x for x, _ in v), S.median(y for _, y in v)) for g, v in grp.items()}
    steps = [v[0] for v in row.values()]; lad[k] = max(steps) - min(steps) if steps else 0
    print("%-15s spread %4.1f  " % (KITS[k], lad[k]) + "  ".join("%s %.1f/%.1f" % (g, a, b) for g, (a, b) in sorted(row.items())))
print("\n== tuning: kick (early > late), snare body, toms high to low")
for k, P in sorted(by.items()):
    kick = [p for p in P if p["limb"] == "kick" and hits[k][p["pad"]]]; sn = [p for p in P if p["limb"] == "snare" and hits[k][p["pad"]]]
    toms = sorted([p for p in P if p["limb"] == "tom"], key=lambda p: -p["f0"])
    if not kick: continue
    kk = max(kick, key=lambda p: hits[k][p["pad"]]); ss = max(sn, key=lambda p: hits[k][p["pad"]]) if sn else None
    print("%-15s kick %s>%s  snare %s  toms %s" % (KITS[k], note(kk["f0"]), note(kk["f1"]), note(ss["f0"]) if ss else "-", " ".join(note(t["f0"]) for t in toms)))
print("\n== masking: pieces that play together (5 % of the time or more) where one covers the other's home band (within 3 dB)")
def home(b):
    m = max(b); i = b.index(m); lo = hi = i
    while lo > 0 and b[lo - 1] > m - 6: lo -= 1
    while hi < 30 and b[hi + 1] > m - 6: hi += 1
    return range(lo, hi + 1)
fights = collections.defaultdict(list)
for k, P in sorted(by.items()):
    Q = {p["pad"]: p for p in P}
    for (x, y), n in co[k].items():
        if n < .05 * max(1, hits[k][x]) or x not in Q or y not in Q: continue
        A, B = Q[x], Q[y]
        if {A["limb"], B["limb"]} <= {"snare", "clap", "rim"}: continue   # layered on purpose
        h = home(A["bands"]); d = S.mean(B["bands"][i] - A["bands"][i] for i in h)
        if d > -3: fights[k].append((A["name"], B["name"], d, 20 * 2 ** (h.start / 3), 20 * 2 ** (h.stop / 3)))
for k in sorted(fights):
    print("%-15s %s" % (KITS[k], "; ".join("%s covered by %s (%+.0f dB at %.0f-%.0f Hz)" % f for f in sorted(fights[k], key=lambda f: -f[2])[:4])))
print("\n== alike across kits (fewer than two of: brightness 3 dB, decay 30 %, pitch fall 2 st, register 3 st)")
def regst(p): f = p["f0"] if p["limb"] in ("kick", "snare", "tom") else p["cen"]; return 12 * math.log2(max(f, 20) / 440)
def fall(p): return 12 * math.log2(max(p["f0"], 20) / max(p["f1"], 20)) if p["f1"] > 0 else 0
alike = collections.defaultdict(list)
for lb in ("kick", "snare", "clap", "hat"):
    main = {}
    for k, P in by.items():
        c = [p for p in P if p["limb"] == lb and hits[k][p["pad"]]]
        if c: main[k] = max(c, key=lambda p: hits[k][p["pad"]])
    ks = sorted(main)
    for i, a in enumerate(ks):
        for b in ks[i + 1:]:
            A, B = main[a], main[b]
            diff = (abs(A["bright"] - B["bright"]) >= 3) + (abs(A["t40"] - B["t40"]) / max(A["t40"], B["t40"], 1e-3) >= .3) + (abs(fall(A) - fall(B)) >= 2) + (abs(regst(A) - regst(B)) >= 3)
            if diff < 2: alike[lb].append("%s/%s" % (KITS[a], KITS[b]))
for lb, v in alike.items(): print("%-6s %d pairs: %s" % (lb, len(v), ", ".join(v)))
print("\n== stereo: pads off centre among those the grooves play (hats and percussion)")
for k, P in sorted(by.items()):
    used = [p for p in P if hits[k][p["pad"]] and p["limb"] in ("hat", "ohat", "perc", "ride", "cym", "tom")]
    off = [p for p in used if abs(p["pan"]) > .05]
    print("%-15s %2d of %2d off centre%s" % (KITS[k], len(off), len(used), "" if not off else "  (" + ", ".join("%s %+.2f" % (p["name"], p["pan"]) for p in off[:6]) + ")"))
