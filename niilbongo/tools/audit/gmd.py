"""Stage 0 audit (long-run prompt, 2026-12-21): how real drummers play beats, per style, from the Groove MIDI Dataset
(Magenta, CC BY 4.0; measured only, nothing of it ships). Writes tools/audit/gmd_table.json, which grooveaudit.py scores against.
    python3 niilbongo/tools/audit/gmd.py <folder holding info.csv and the drummer folders>
Notes are put on the sixteenth grid of the take's tempo; offsets are relative to the kick (the dataset's absolute offset is the recording's)."""
import csv, collections, json, math, os, statistics as S, sys
import mido
D = sys.argv[1] if len(sys.argv) > 1 else "/tmp/gmd/dl/groove/"
KICK = {35, 36}; SNARE = {38, 40}; HAT = {42, 22, 44}; OHAT = {46, 26}; RIDE = {51, 59, 53}; CRASH = {49, 55, 57, 52}
TOM = {41, 43, 45, 47, 48, 50, 58}; RIM = {37, 39}
def notes(fn):
    m = mido.MidiFile(os.path.join(D, fn)); t = 0; out = []
    for msg in m:
        t += msg.time
        if msg.type == "note_on" and msg.velocity > 0: out.append((t, msg.note, msg.velocity))
    return out
def cv(x): return S.pstdev(x) / S.mean(x) if len(x) > 2 and S.mean(x) > 0 else None
def med(x): return S.median(x) if x else None
by = collections.defaultdict(lambda: collections.defaultdict(list))
for r in csv.DictReader(open(os.path.join(D, "info.csv"))):
    if r["beat_type"] != "beat" or r["time_signature"] != "4-4": continue
    style = r["style"].split("/")[0]; bpm = float(r["bpm"]); six = 60 / bpm / 4; ns = notes(r["midi_filename"])
    if len(ns) < 40: continue
    bars = int(ns[-1][0] / (16 * six)) + 1
    if bars < 4: continue
    on, off, bb, kick, sn, ghosts, gl = [], [], [], [], [], 0, []
    offs = collections.defaultdict(list); barvel = collections.defaultdict(list); barnotes = collections.defaultdict(list)
    sw8, sw16 = [], []; n = collections.Counter()
    for t, k, v in ns:
        g = round(t / six); pos = g % 16; e = (t - g * six) * 1000; b = g // 16
        barvel[b].append(v); barnotes[b].append((e, k))
        limb = "kick" if k in KICK else "snare" if k in SNARE else "hat" if k in HAT | RIDE else "ohat" if k in OHAT else "tom" if k in TOM else "crash" if k in CRASH else "other"
        n[limb] += 1
        if limb in ("hat", "ohat"):
            (on if pos % 4 == 0 else off).append(v)
            ph = (t % (4 * six)) / (4 * six)
            if .45 < ph < .8: sw8.append(ph)
            ph16 = (t % (2 * six)) / (2 * six)
            if .4 < ph16 < .75: sw16.append(ph16)
        if limb == "snare":
            sn.append(v)
            if pos in (4, 12): bb.append(v)
            elif v < 60: ghosts += 1; gl.append(v)
        if limb == "kick": kick.append(v)
        if pos % 4 == 0 and limb in ("kick", "hat") or limb == "snare" and pos in (4, 12): offs[limb].append((b, e))  # unswung places only
    # placement relative to the kick, and the spread inside a bar (the bar's own mean taken out: tempo drift is not spread)
    barmean = {b: S.mean(e for e, k in x) for b, x in barnotes.items()}
    d = by[style]; d["n"].append(1); d["bpm"].append(bpm)
    for key, x in (("hat_cv", on), ("bb_cv", bb), ("kick_cv", kick)):
        if cv(x) is not None: d[key].append(cv(x))
    if on and off: d["off_on"].append(S.mean(off) / S.mean(on))
    if sn: d["ghost_share"].append(ghosts / len(sn))
    if gl and bb: d["ghost_level"].append(S.median(gl) / S.median(bb))
    bv = [S.mean(v) for _, v in sorted(barvel.items()) if len(v) > 4]
    if len(bv) > 3: d["bar_db"].append(S.median(abs(20 * math.log10(a / b)) for a, b in zip(bv, bv[1:])))
    k0 = med([e for b, e in offs["kick"]])
    for limb in ("snare", "hat"):
        if k0 is not None and len(offs[limb]) > 8: d[limb + "_vs_kick_ms"].append(S.median(e for b, e in offs[limb]) - k0)
    for limb in ("kick", "snare", "hat"):
        x = [e - barmean[b] for b, e in offs[limb]]
        if len(x) > 8: d[limb + "_spread_ms"].append(S.pstdev(x))
    if len(sw8) > 8: d["swing8"].append(S.median(sw8))
    if len(sw16) > 8: d["swing16"].append(S.median(sw16))
    for limb in ("kick", "snare", "hat", "ohat"): d[limb + "_per_bar"].append(n[limb] / bars)
out = {"_source": "Medians per style of the Groove MIDI Dataset's 4/4 beats (Gillick et al., Magenta; CC BY 4.0), measured by tools/audit/gmd.py. Numbers only: no MIDI from it ships."}
for style, d in sorted(by.items(), key=lambda x: -len(x[1]["n"])):
    if len(d["n"]) < 5: continue
    out[style] = {k: round(S.median(v), 3) for k, v in d.items() if k != "n" and v}; out[style]["takes"] = len(d["n"])
json.dump(out, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "gmd_table.json"), "w"), indent=1)
keys = ["takes", "bpm", "hat_cv", "off_on", "bb_cv", "kick_cv", "ghost_share", "ghost_level", "bar_db", "snare_vs_kick_ms", "hat_vs_kick_ms", "hat_spread_ms", "snare_spread_ms", "swing8", "swing16"]
print("%-13s" % "style" + "".join("%9s" % k[:9] for k in keys))
for s, d in out.items():
    if not s.startswith("_"): print("%-13s" % s + "".join("%9s" % (d.get(k, "-")) for k in keys))
