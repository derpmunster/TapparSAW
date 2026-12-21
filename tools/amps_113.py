#!/usr/bin/env python3
"""Puts the electric Guitars presets through the amps of 1.13 (engine/Presets.h in place). Driven rows (DistMix .5 or more) get
the Lead Amp (metal, lead, fuzz-free names), the Crunch Amp (crunch, overdriven, rock, punk) or the Bass Amp (an octave down);
lightly warmed rows (DistMix .15 to .5) get the Clean Amp at mix .8. A single coil runs its amp with Tone .15 lower (it is the brighter pickup). Fuzz, Octave and Bitcrush types keep their pedal, and so does a row named after its type (Exciter Sparkle, Bias Crunch). Prints the
names it changed, for `finish_14.py --level`.
    python3 tools/amps_113.py            # edits engine/Presets.h, prints the names
    python3 tools/amps_113.py clean      # cycle 3: the clean electric rows (DistMix under .15) through the Clean Amp at mix .7, drive .3, Tone by pickup
"""
import re, sys
LEAD, CRUNCH, BASS, CLEAN = 20, 19, 21, 18
KEEP = {7, 8, 10}  # Fuzz, Octave, Bitcrush stay pedals
KEEPNAMES = ("exciter", "transformer", "bias", "tape", "diode", "console", "fuzz")  # a name that promises its type keeps it
CLEAN_PASS = len(sys.argv) > 1 and sys.argv[1] == "clean"
src = open("engine/Presets.h").read(); out = []; names = []
for line in src.split("\n"):
    m = re.search(r'\{\d, \d, "([^"]+)", \{(.*)\}, "", 0, 0, [-0-9.]+f?, "", "Guitars"\}', line)
    if not m: out.append(line); continue
    name, body = m.group(1), m.group(2)
    def get(k, d=None):
        g = re.search(r'\{%s, ([-0-9.]+)f?\}' % k, body); return float(g.group(1)) if g else d
    model = get("InsModel"); mix = get("DistMix", 0); dtype = int(get("DistType", 0)); drive = get("DistDrive", 0.5); oct_ = get("O1Oct", 2)
    low = name.lower(); bass = oct_ < 1.5
    def put(k, v, body):
        v = ("%g" % round(v, 2)); v = v + ("f" if "." in v else "")
        return re.sub(r'\{%s, [-0-9.]+f?\}' % k, "{%s, %s}" % (k, v), body) if re.search(r'\{%s, ' % k, body) else body + ", {%s, %s}" % (k, v)
    if CLEAN_PASS:
        if model not in (27, 28, 29) or mix >= .15 or dtype >= 18 or any(w in low for w in KEEPNAMES) or bass: out.append(line); continue
        t, dr, tone, mx = CLEAN, .3, {27: .5, 28: .7, 29: .75}[int(model)], .7
        nb = body
        for k, v in (("DistType", t), ("DistDrive", dr), ("DistTone", tone), ("DistMix", mx)): nb = put(k, v, nb)
        out.append(line.replace(body, nb)); names.append((name, "Clean")); continue
    if model not in (27, 28, 29) or mix < .15 or dtype in KEEP or any(w in low for w in KEEPNAMES): out.append(line); continue
    if bass: t, dr, tone, mx = BASS, .35 + .4 * drive, .5, max(mix, .8)
    elif mix >= .5 and any(w in low for w in ("metal", "lead", "distort", "stoner", "heavy", "solo", "shred", "chug")): t, dr, tone, mx = LEAD, .5 + .4 * drive, .7, 1.0
    elif mix >= .5: t, dr, tone, mx = CRUNCH, .4 + .45 * drive, .65, 1.0
    else: t, dr, tone, mx = CLEAN, .25 + .3 * drive, .6, .8
    if model == 27: tone -= .15
    nb = body
    for k, v in (("DistType", t), ("DistDrive", dr), ("DistTone", tone), ("DistMix", mx)): nb = put(k, v, nb)
    out.append(line.replace(body, nb)); names.append((name, ("Clean", "Crunch", "Lead", "Bass")[t - 18]))
open("engine/Presets.h", "w").write("\n".join(out))
for n, t in names: print("%-28s %s Amp" % (n, t), file=sys.stderr)
print("\n".join(n for n, t in names))
