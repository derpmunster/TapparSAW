"""Long run, Stage 4 (B5): genre rules a player would sign, checked against every main groove and variation as written.
    python3 niilbongo/tools/audit/genrerules.py
Each rule comes from how the genre is played; the numbers from measured performances where there are some (the Groove MIDI
Dataset's medians in gmd_table.json, measured only; Friberg and Sundstrom 2002 and Honing and de Haas 2008 for jazz swing
against tempo). Prints one line a rule: how many grooves it applies to, how many keep it, and the first that do not."""
import collections, contextlib, io, os, sys
HERE = os.path.dirname(os.path.abspath(__file__)); TOOLS = os.path.dirname(HERE)
sys.path.insert(0, TOOLS); os.chdir(TOOLS); sys.argv = ["grooves.py"]
with contextlib.redirect_stdout(io.StringIO()): import grooves as G
V = G.V
def label(g): return G.FAMILY.get(g[0], (g[0], "Main"))[1] or "Main"
def name(k, p): pads = G.KITPADS[k][2]; return pads[p % 100][0] if p % 100 < len(pads) else ""
def rows(g, test): return {p: r for p, r in g[6].items() if p < 100 and test(name(g[1], p))}
def at(r): return [i for i, c in enumerate(r) if c in V]
SECTION = ("Intro", "Break", "Fill", "Half time", "Sparse")   # sections that leave parts out on purpose
RULES = []
def rule(kit, text, applies=lambda g: True):
    def deco(f): RULES.append((kit, text, applies, f)); return f
    return deco
mains = lambda g: label(g) not in SECTION and "Fill" not in g[2] and "Roll" not in g[2]

# DnB: two-step, snare on 2 and 4 at 170 to 175 BPM, the kick dodging it
@rule(3, "DnB two-step at 170 to 175 BPM", lambda g: g[0] < 4096 and "Half" not in g[2] and "Fill" not in g[2] and "Roll" not in g[2])
def _(g): return 170 <= g[3] <= 175
@rule(3, "DnB snare on 2 and 4 in every bar", lambda g: mains(g) and "Half" not in g[2])
def _(g):
    sn = rows(g, lambda n: n.startswith("Snare") or n == "Clap"); bars = g[5] // 16
    return any(all(r[b * 16 + 4] in V and r[b * 16 + 12] in V for b in range(bars)) for r in sn.values())
@rule(3, "DnB kick dodges the backbeat (never on 2 or 4)", lambda g: mains(g) and "Half" not in g[2])
def _(g): k = g[6].get(G.KICK, ""); return not any(i % 8 == 4 for i in at(k))
# Jungle and Breakbeat: chopped breaks with ghost snares and short rolls
for kit in (4, 9):
    @rule(kit, "ghost snares (a quarter or more of the snare notes soft)", mains)
    def _(g):
        n = [V[c] for p, r in rows(g, lambda n: "Snare" in n).items() for c in r if c in V]
        return n and sum(v <= .47 for v in n) / len(n) >= .25
    @rule(kit, "a short roll in the family's main groove (three snare strokes within a beat, or a roll row)", lambda g: g[0] < 4096 and "Fill" not in g[2])
    def _(g):
        if any(100 <= p < 200 or p >= 300 for p in g[6]): return True
        sn = ["".join(max((r[i] for r in rows(g, lambda n: "Snare" in n).values()), key=lambda c: V.get(c, 0)) for i in range(g[5]))]
        return any(sum(s[i + j] in V for j in range(4)) >= 3 for s in sn for i in range(len(s) - 3))
# Boom bap: swung sixteenths and a lazy snare
@rule(5, "boom bap swings its sixteenths (swing over 0.05)", lambda g: "Boom Bap" in g[2] or g[0] == 5 * 16)
def _(g): return g[4] > .05
@rule(5, "the snare lies back (written lean 5 ms or more)", lambda g: g[0] == 5 * 16)
def _(g): return G.LEAN.get(5, 0) >= 5
# Trap: hats in 32nd and triplet rolls with velocity ramps
@rule(6, "trap hats roll in 32nds or triplets in the main groove", lambda g: g[0] < 4096 and "Fill" not in g[2])
def _(g): return any((100 <= p < 200 or p >= 300) and ("Hat" in name(6, p)) for p in g[6]) or any("Roll" in name(6, p) for p in g[6])
@rule(6, "a hat roll rises into its last note", lambda g: any((100 <= p < 200 or p >= 300) and "Hat" in name(6, p) for p in g[6]))
def _(g):
    for p, r in g[6].items():
        if not ((100 <= p < 200 or p >= 300) and "Hat" in name(6, p)): continue
        a = at(r); runs = [[a[0]]]
        for i in a[1:]: (runs[-1].append(i) if i - runs[-1][-1] == 1 else runs.append([i]))
        for run in runs:
            v = [V[r[i]] for i in run]
            if len(v) >= 3 and v[-1] < max(v) - .05: return False
    return True
# House: off-beat open hats, sixteenth shaker accents, layered claps
@rule(0, "house open hats on the off-beat", lambda g: mains(g) and any("Open" in name(0, p) for p in g[6] if p < 100))
def _(g): return all(i % 4 == 2 for p, r in rows(g, lambda n: "Open" in n).items() for i in at(r)) or label(g) in ("Open hats", "Busy", "Variation")
@rule(0, "house shakers accent their sixteenths (two levels or more)", lambda g: any(G.kind_of(0, p % 100) == "shaker" for p in g[6] if p < 100))
def _(g): return all(len({r[i] for i in at(r)}) > 1 for p, r in g[6].items() if p < 100 and G.kind_of(0, p) == "shaker" and len(at(r)) > 8)
@rule(0, "house claps layered (a clap with a snare or a second clap on 2 and 4) in some main grooves", lambda g: g[0] == 0)
def _(g):
    m = [x for x in G.GROOVES if x[1] == 0 and x[0] < 4096]
    lay = sum(1 for x in m if sum(1 for p, r in x[6].items() if p < 100 and G.KITPADS[0][2][p][1] in ("clap", "snare") and r[4] in V) >= 2)
    print("      house main grooves with a layered backbeat: %d of %d" % (lay, len(m))); return lay >= len(m) // 5
# Techno: hat accent cycles that cross the bar
@rule(1, "techno sixteenth hats accent in threes, across the bar", lambda g: mains(g) and any(len(at(r)) >= 12 * g[5] // 16 for r in rows(g, lambda n: n in ("Closed Hat", "Hat")).values()))
def _(g):
    for r in rows(g, lambda n: n in ("Closed Hat", "Hat")).values():
        a = at(r)
        if len(a) < 12 * g[5] // 16: continue
        v = [V[r[i]] for i in a]; return len(set(v)) >= 2 and any(v[i] != v[i + 4] for i in range(len(v) - 4))
    return True
# Jazz: the ride's skip note softer than the beat, swing that straightens as the tempo rises, a feathered kick, the hat foot on 2 and 4
swingjazz = lambda g: g[4] < 0 and "Fill" not in g[2] and not any(32 <= p % 100 < 48 for p in g[6])
@rule(21, "jazz ride: the skip note softer than the beat", lambda g: swingjazz(g) and G.RIDE in g[6])
def _(g):
    r = g[6][G.RIDE]; beat = [V[r[i]] for i in at(r) if i % 4 == 0]; skip = [V[r[i]] for i in at(r) if i % 4 == 3]
    return not skip or sum(skip) / len(skip) < sum(beat) / len(beat)
@rule(21, "jazz swing straightens as the tempo rises (under 2:1 above 200 BPM)", swingjazz)
def _(g): pos = 3 + g[4]; ratio = pos / (4 - pos); return g[3] <= 200 or ratio < 1.95
ridejazz = lambda g: swingjazz(g) and G.RIDE in g[6] and not any(w in g[2] for w in ("Toms", "Latin", "Bossa", "Mambo", "Funk", "Second Line", "Waltz", "Shuffle"))   # a blues shuffle's kick is played, not feathered
@rule(21, "jazz kick feathered where a ride groove plays it on the beats (the Feather pad, or .45 or under)", lambda g: ridejazz(g) and any(sum(1 for i in at(g[6].get(k, "")) if i % 4 == 0) >= 2 * g[5] // 16 for k in (0, 24)))
def _(g): r = g[6].get(G.KICK, ""); return all(V[r[i]] <= .45 for i in at(r) if i % 4 == 0 and i % 16 != 0) or label(g) in ("Crash in", "Accents")
@rule(21, "jazz hat foot on 2 and 4", lambda g: swingjazz(g) and label(g) not in SECTION and "Waltz" not in g[2])
def _(g): r = g[6].get(8, ""); return bool(r) and all(r[b * 16 + 4] in V and r[b * 16 + 12] in V for b in range(g[5] // 16))
# Latin: the parts locked to the clave, which never moves within a family
@rule(12, "the clave plays as in its main groove in every variation", lambda g: g[0] >= 4096 and label(g) not in ("Fill", "Break", "Intro", "Sparse"))
def _(g):
    fam = G.FAMILY.get(g[0], (g[0],))[0]; m = next((x for x in G.GROOVES if x[0] == fam), None)
    c = [p for p in g[6] if name(12, p) == "Clave"]
    return m is None or not c or all(at(g[6][p]) == at(m[6].get(p, "")) for p in c)
# Metal: double bass even and machine-tight, accents on the beat
def feet(g): # the two feet (Kick, Kick 2) as one part
    r = ["-"] * g[5]
    for p in (0, 16):
        for i, c in enumerate(g[6].get(p, "")):
            if c in V and (r[i] == "-" or V[c] > V[r[i]]): r[i] = c
    return "".join(r)
@rule(22, "metal double bass even (sixteenth strokes within .25 of each other) and leaning on the beat", lambda g: len(at(feet(g))) >= 12 * g[5] // 16)
def _(g):
    r = feet(g); a = [i for i in at(r) if i < g[5] - 16]; v = [V[r[i]] for i in a]
    if not v: return True
    on = [V[r[i]] for i in a if i % 4 == 0]; off = [V[r[i]] for i in a if i % 4]
    return max(off or [0]) - min(off or [0]) <= .25 and (not off or sum(on) / len(on) >= sum(off) / len(off))

KITN = {k: G.KITPADS[k][0] for k in range(len(G.KITPADS))}
bad_total = 0
for kit, text, applies, f in RULES:
    gs = [g for g in G.GROOVES if g[1] == kit and applies(g)]
    bad = [g[2] for g in gs if not f(g)]; bad_total += len(bad)
    print("%-10s %-100s %4d of %4d keep it%s" % (KITN[kit], text, len(gs) - len(bad), len(gs), ("   not: " + ", ".join(bad[:6])) if bad else ""))
print("%d grooves off a rule" % bad_total)
