"""Stage 0 audit (long-run prompt, 2026-12-21): every factory groove as it plays, against how real drummers play the style.
    g++ ... tools/audit/groovedump.cpp ... -o /tmp/nbdump && /tmp/nbdump > /tmp/grooves.txt
    python3 niilbongo/tools/audit/gmd.py <Groove MIDI Dataset folder>        # once: tools/audit/gmd_table.json
    python3 niilbongo/tools/audit/grooveaudit.py /tmp/grooves.txt [out.csv]  # prints per-kit tables and worst lists
Machine kits (Techno, Trance, Synthwave, Electro, Trap and the synthetic percussion) are not scored against drummers: they are
checked for programmed accents instead (two hat levels or more, an accent pattern). Velocities 0..1; the dataset's are /127."""
import collections, csv, io, json, math, os, statistics as S, sys, contextlib
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, os.path.dirname(HERE))
_argv = sys.argv; sys.argv = ["grooves.py"]; _cwd = os.getcwd(); os.chdir(os.path.dirname(os.path.dirname(HERE)))
with contextlib.redirect_stdout(io.StringIO()): import grooves as G
sys.argv = _argv; os.chdir(_cwd)
REF = json.load(open(os.path.join(HERE, "gmd_table.json")))
KITS = [k[0] for k in G.KITPADS]
STYLE = {"House": "dance", "DnB": "funk", "Jungle": "funk", "Hip-Hop": "hiphop", "Breakbeat": "funk", "Lo-fi Chill": "hiphop", "Pop Rock": "rock",
         "GM Acoustic": "rock", "Jazz": "jazz", "Metal": "rock", "Latin": "latin", "Afro": "afrobeat"}
MACHINE = {"Techno", "Trance", "Trap", "Synthwave", "Electro"}
PERC = {"Middle Eastern", "Indian", "Orchestral", "Foley", "Metal and Bells", "Synthetic"}  # no drummer to measure against: flow and limbs only
WORDS = [("Funk", "funk"), ("Swing", "jazz"), ("Jazz", "jazz"), ("Bossa", "latin"), ("Samba", "latin"), ("Songo", "afrocuban"),
         ("Soul", "soul"), ("Motown", "soul"), ("Pop", "pop"), ("Hip", "hiphop"), ("Afro", "afrobeat")]
def style_of(kit, name):
    k = KITS[kit]
    if k in MACHINE: return "machine"
    if k not in STYLE: return "perc"
    for w, s in WORDS:
        if w in name and s in REF and k in ("GM Acoustic", "Pop Rock"): return s
    return STYLE[k]
HAND = {"snare", "hat", "ohat", "ride", "cym", "tom", "rim"}  # a clap on the snare is an overdub, not a third hand
def limb(kit, pad):
    p = G.KITPADS[kit][2]
    if pad >= len(p): return "other"
    name, typ, flag = p[pad][0], p[pad][1], p[pad][2]
    if "Pedal Hat" in name or "Foot Hat" in name: return "foot"
    if typ == "hat" and flag: return "perc"          # shakers and tambourines on hat pads
    if any(w in name for w in ("Rim", "Side Stick", "Cross Stick", "Stick Click")): return "rim"
    return {"kick": "kick", "snare": "snare", "clap": "clap", "hat": "hat", "ohat": "ohat", "ride": "ride", "cym": "cym", "tom": "tom"}.get(typ, "perc")
def cv(x): return S.pstdev(x) / S.mean(x) if len(x) > 2 and S.mean(x) > 0 else None
def read(path):
    out = []; cur = None
    for line in open(path):
        if line.startswith("G "):
            a = line.split(" ", 9); label, name = a[9].rstrip("\n").split("|", 1)
            cur = dict(num=int(a[1]), kit=int(a[2]), fam=int(a[3]), bpm=float(a[4]), steps=int(a[5]), swing=float(a[6]), feel=float(a[7]), label=label, name=name, hits=[]); out.append(cur)
        else:
            at, pad, step, vel = line.split(); cur["hits"].append((float(at), int(pad), int(step), float(vel)))
    return out
WRITTEN = {g[0]: g for g in G.GROOVES}
def measure(g):
    kit = g["kit"]; six = 60 / g["bpm"] / 4 * 1000; m = {}
    on, off, bb, kick, sn, ghosts, gl, hatlv = [], [], [], [], [], 0, [], set()
    offs = collections.defaultdict(list); barvel = collections.defaultdict(list); inst = collections.defaultdict(list); n = collections.Counter()
    for at, pad, step, vel in g["hits"]:
        l = limb(kit, pad); pos = step % 16; e = (at - step) * six; b = step // 16; n[l] += 1
        barvel[b].append(vel); inst[round(at * six / 12)].append(l)
        if l in ("hat", "ride", "ohat"):
            (on if pos % 4 == 0 else off).append(vel)
            w = WRITTEN.get(g["num"]); hatlv.add(round(vel, 1))
        if l in ("snare", "clap"):
            sn.append(vel)
            if pos in (4, 12): bb.append(vel)
            elif vel < .47: ghosts += 1; gl.append(vel)
        if l == "kick": kick.append(vel)
        if pos % 4 == 0 and l in ("kick", "hat") or l in ("snare", "clap") and pos in (4, 12): offs["snare" if l == "clap" else l].append(e)  # unswung places only
    m["hat_cv"] = cv(on); m["off_on"] = S.mean(off) / S.mean(on) if on and off else None; m["bb_cv"] = cv(bb); m["kick_cv"] = cv(kick)
    m["ghost_share"] = ghosts / len(sn) if sn else None; m["ghost_level"] = S.median(gl) / S.median(bb) if gl and bb else None
    bv = [S.mean(v) for _, v in sorted(barvel.items()) if len(v) > 2]
    m["bar_db"] = S.median(abs(20 * math.log10(a / b)) for a, b in zip(bv, bv[1:])) if len(bv) > 1 else None
    k0 = S.median(offs["kick"]) if offs["kick"] else None
    m["snare_vs_kick_ms"] = S.median(offs["snare"]) - k0 if k0 is not None and offs["snare"] else None
    m["hat_vs_kick_ms"] = S.median(offs["hat"]) - k0 if k0 is not None and offs["hat"] else None
    m["hat_spread_ms"] = S.pstdev(offs["hat"]) if len(offs["hat"]) > 4 else None
    m["three_hands"] = sum(1 for ls in inst.values() if sum(l in HAND for l in ls) > 2)
    m["hat_levels"] = len(hatlv)
    w = WRITTEN.get(g["num"])
    if w:
        parts = w[6]; nb = w[5] // 16
        m["same_bars"] = sum(all(r[b * 16:b * 16 + 16] == r[(b + 1) * 16:(b + 2) * 16] for r in parts.values()) for b in range(nb - 1)) / max(1, nb - 1)
    bars = max(1, g["steps"] / 16)
    m["notes_bar"] = len(g["hits"]) / bars; m["energy_bar"] = sum(v * v for _, _, _, v in g["hits"]) / bars
    m["ohat_ride_share"] = (n["ohat"] + n["ride"]) / max(1, n["hat"] + n["ohat"] + n["ride"])
    m["kicks_bar"] = n["kick"] / bars
    return m
TOL = {"hat_cv": .08, "off_on": .1, "bb_cv": .05, "ghost_share": .12, "bar_db": .2, "snare_vs_kick_ms": 3}
def score(m, ref, kitname):
    """how far a groove sits from its style's real drummers (0 = on the median); machine kits: 0 when accents are programmed"""
    if ref == "perc": return 0.0, ""
    if ref == "machine":
        flat = (m["hat_levels"] < 2) + ((m["off_on"] or 1) > .97 and (m["hat_cv"] or 0) < .03)
        return float(flat), "flat hats" if flat else ""
    s, why = 0.0, []
    for k, t in TOL.items():
        if k == "ghost_share" and ref.get(k, 0) < .2: continue
        if k in ("snare_vs_kick_ms", "bb_cv") and kitname == "Jazz": continue  # no backbeat to place in swing
        if m.get(k) is None or ref.get(k) is None: continue
        d = abs(m[k] - ref[k]) / t
        if d > 1: why.append("%s %.2f (real %.2f)" % (k, m[k], ref[k]))
        s += min(d, 4)
    if m["three_hands"] and kitname in ("Pop Rock", "GM Acoustic", "Jazz", "Metal"): s += 2; why.append("%d moments need three hands" % m["three_hands"])
    return s, "; ".join(why)
if __name__ == "__main__":
    gs = read(sys.argv[1]); rows = []
    for g in gs:
        st = style_of(g["kit"], g["name"]); m = measure(g); sc, why = score(m, REF.get(st, st), KITS[g["kit"]])
        rows.append(dict(num=g["num"], kit=KITS[g["kit"]], name=g["name"], label=g["label"], fam=g["fam"], bpm=g["bpm"], feel=g["feel"], style=st, score=round(sc, 2), why=why, **{k: (round(v, 3) if isinstance(v, float) else v) for k, v in m.items()}))
    if len(sys.argv) > 2:
        with open(sys.argv[2], "w", newline="") as f: w = csv.DictWriter(f, fieldnames=list(rows[0])); w.writeheader(); w.writerows(rows)
    keys = ["hat_cv", "off_on", "bb_cv", "ghost_share", "bar_db", "snare_vs_kick_ms", "hat_spread_ms", "same_bars", "three_hands", "score"]
    def mm(xs): xs = [x for x in xs if x is not None and x != ""]; return "%.2f" % S.median(xs) if xs else "-"
    print("%-15s %5s %8s " % ("kit", "n", "style") + " ".join("%8s" % k[:8] for k in keys))
    for k in KITS:
        R = [r for r in rows if r["kit"] == k]
        if not R: continue
        print("%-15s %5d %8s " % (k, len(R), (R[0]["style"] if len({r['style'] for r in R}) == 1 else "mixed")[:8]) + " ".join("%8s" % mm([r[x] for r in R]) for x in keys))
    print("\nworst 25 (drummer kits):")
    for r in sorted([r for r in rows if r["style"] not in ("machine", "perc")], key=lambda r: -r["score"])[:25]: print("  %5d %-13s %-36s %5.1f  %s" % (r["num"], r["kit"], r["name"][:36], r["score"], r["why"]))
    fl = [r for r in rows if r["style"] == "machine" and r["score"] > 0]
    print("\nmachine grooves with flat hats: %d of %d" % (len(fl), sum(r["style"] == "machine" for r in rows)))
    th = [r for r in rows if r["three_hands"] and r["kit"] in ("Pop Rock", "GM Acoustic", "Jazz", "Metal")]
    print("acoustic-kit grooves needing three hands somewhere: %d" % len(th))
    # family energy ladders: Intro, Sparse and Break under the main; Busy and Crash in over it
    bad = collections.Counter(); tot = collections.Counter(); ex = collections.defaultdict(list)
    mains = {r["num"]: r for r in rows if r["label"] == "Main"}
    for r in rows:
        mn = mains.get(r["fam"]) if r["label"] != "Main" else None
        if not mn: continue
        rule = {"Intro": -1, "Sparse": -1, "Break": -1, "Busy": 1, "Crash in": 1}.get(r["label"])
        if not rule: continue
        tot[r["label"]] += 1
        if (r["energy_bar"] - mn["energy_bar"]) * rule <= 0: bad[r["label"]] += 1; ex[r["label"]].append(r["name"])
    print("family ladder out of order: " + ", ".join("%s %d of %d" % (k, bad[k], tot[k]) for k in tot))
    for k in ex: print("   e.g. %s: %s" % (k, ", ".join(ex[k][:5])))
