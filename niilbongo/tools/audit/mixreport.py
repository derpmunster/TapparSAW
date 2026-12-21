"""Stage 0 audit (long-run prompt, 2026-12-21): summarises mixaudit.cpp's lines per kit, against the targets proposed in the long-run prompt.
    python3 niilbongo/tools/audit/mixreport.py <dry.txt> [<states.txt>] <grooves.txt from groovedump>"""
import collections, statistics as S, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from grooveaudit import read, KITS
def parse(path):
    out = {}
    for line in open(path):
        a, b, c = line.split("|"); n, st, lu, stm, tp, cr = a.split(); bands = list(map(float, b.split())); lo, vo, side, mono, phone = map(float, c.split())
        out[(int(n), int(st))] = dict(lufs=float(lu), stmax=float(stm), tp=float(tp), crest=float(cr), bands=bands, low=lo, voc=vo, side=side, mono=mono, phone=phone)
    return out
dry = parse(sys.argv[1]); states = parse(sys.argv[2]) if len(sys.argv) > 3 else {}
gs = {g["num"]: g for g in read(sys.argv[-1])}
DRUM = set(range(12)) | {20, 21, 22}
def med(x): x = [v for v in x if v is not None]; return S.median(x) if x else float("nan")
mains = [n for n in gs if n < 4096]
dm = [dry[(n, 0)]["lufs"] for n in mains if (n, 0) in dry and gs[n]["kit"] in DRUM]
print("drum-kit main grooves, Dry: LUFS median %.1f, 10th-90th percentile %.1f to %.1f, range %.1f to %.1f" % (med(dm), sorted(dm)[len(dm) // 10], sorted(dm)[len(dm) * 9 // 10], min(dm), max(dm)))
print("%-15s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s %6s" % ("kit", "LUFS", "lo-hi", "TP", ">-1TP", "crest", "low", "voice", "side", "phone", "sub", "box"))
for k in range(len(KITS)):
    R = [dry[(n, 0)] for n in gs if gs[n]["kit"] == k and (n, 0) in dry]
    if not R: continue
    M = [dry[(n, 0)] for n in mains if gs[n]["kit"] == k and (n, 0) in dry]
    lu = [r["lufs"] for r in M]
    print("%-15s %6.1f %6s %6.1f %5d%% %6.1f %6.2f %6.2f %6.0f %6.1f %6.1f %6.1f" % (KITS[k], med(lu), "%.0f..%.0f" % (min(lu), max(lu)), med(r["tp"] for r in R), round(100 * sum(r["tp"] > -1 for r in R) / len(R)),
          med(r["crest"] for r in R), med(r["low"] for r in R), med(r["voc"] for r in R), med(r["side"] for r in R), med(r["phone"] for r in R), med(r["bands"][0] for r in R), med(r["bands"][3] for r in R)))
# families: loudness of each variation against its main, by label
lad = collections.defaultdict(list)
for n, g in gs.items():
    if n < 4096 or (n, 0) not in dry: continue
    mn = g["fam"]
    if (mn, 0) in dry: lad[g["label"]].append(dry[(n, 0)]["lufs"] - dry[(mn, 0)]["lufs"])
print("\nvariations against their main (LU, median and 10th-90th):")
for lb, v in sorted(lad.items(), key=lambda x: med(x[1])):
    v = sorted(v); print("  %-12s %+5.1f  (%+.1f .. %+.1f)  n %d" % (lb, med(v), v[len(v) // 10], v[len(v) * 9 // 10], len(v)))
if states:
    print("\nFX states against Dry, main grooves (LU median per kit): Room Mix Big")
    for k in range(len(KITS)):
        d = [[states[(n, s)]["lufs"] - states[(n, 0)]["lufs"] for n in mains if gs[n]["kit"] == k and (n, s) in states and (n, 0) in states] for s in (1, 2, 3)]
        if d[0]: print("  %-15s %+5.1f %+5.1f %+5.1f   side in Big %5.0f dB" % (KITS[k], med(d[0]), med(d[1]), med(d[2]), med(states[(n, 3)]["side"] for n in mains if gs[n]["kit"] == k and (n, 3) in states)))
def worst(key, rev, label, filt=lambda g: True, fmt="%.2f"):
    c, fams = [], set()
    for v, n in sorted([(dry[(n, 0)][key], n) for n in gs if (n, 0) in dry and filt(gs[n])], reverse=rev):
        f = gs[n]["fam"] if n >= 4096 else n
        if f not in fams and len(c) < 10: fams.add(f); c.append((v, n))   # one groove a family
    print("\n%s:" % label); [print("  %5d %-15s %-36s " % (n, KITS[gs[n]["kit"]], gs[n]["name"][:36]) + fmt % v) for v, n in c]
worst("low", True, "bass room taken: share of time the kick band is busy (kits where the kick is not the bass)", lambda g: KITS[g["kit"]] not in ("Trap",))
worst("voc", True, "vocal band busy (1-4 kHz)")
worst("tp", True, "true peak (dBTP)")
worst("phone", False, "phone speaker loss (dB)")
