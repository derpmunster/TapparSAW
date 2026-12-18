#!/usr/bin/env python3
"""1.5: a wide sweet spot on the cutoff knob for every preset, so that automating it or moving it with an LFO sounds good
across a large range, and large moves are less dramatic. dev/bench/sweep15.cpp measures it. What changes:
- resonance and filter drive past a point grow only half as fast (no whistle, no level jumps when the cutoff moves);
  sounds whose character is the resonance (acid, screech, growl, wobble, talking) keep theirs;
- more filter envelope where a sound had little, with the cutoff lowered so the held tone stays where it was: the attack
  keeps its life when the knob goes down;
- more key tracking (the same at C4), so the knob means the same thing high and low;
- a cutoff right at the top of the knob comes down a little, so there is room to open it too.
FX & Risers are left alone. Run once, then python3 tools/finish_14.py --level with the names it prints. Kept as a record."""
import math, re, sys; sys.path.insert(0, 'tools')
from recipes import *
rows = read_rows(); LOWPASS = {POLY24, POLY12, LAD24, LAD12, GRIT, STLP, HOWL12, REGAL24, SILK24, THICK24}
CHARACTER = re.compile(r'acid|screech|growl|wobble|talk|squelch|303|wah|neuro|reese|scream|whistle', re.I)
ENV_MIN = {0: .2, 1: .15, 2: .2, 3: .06, 4: .3}; KEY_MIN = {0: .3, 1: .45, 2: .45, 3: .35, 4: .45}
def knob(hz): return math.log(hz / 20) / math.log(1000)
changes = {}
for name, (cat, seq, p, im) in rows.items():
    if name == 'Init' or cat == 5: continue
    ch = {}; get = lambda k, d: ch.get(k, p.get(k, d))
    ftype = int(get('FType', 0)); lp = ftype in LOWPASS
    reso, drive = get('Reso', .15), get('FDrive', .15)
    if reso > .45 and not CHARACTER.search(name): ch['Reso'] = round(.45 + (reso - .45) * .5, 2)
    if drive > .45 and not CHARACTER.search(name): ch['FDrive'] = round(.45 + (drive - .45) * .5, 2)
    if lp:
        env, sus, cut = get('FEnv', .2), get('FSus', .3), get('Cutoff', 6000)
        if 0 <= env < ENV_MIN[cat] and get('FAtt', 1) < 200:  # a slow filter attack is a swell, not a bite: leave those
            new = ENV_MIN[cat]; ch['FEnv'] = new
            cut = cut * 2 ** (-(new - env) * sus * 8)  # the held tone stays: the envelope adds only to the attack
            if get('FDec', 500) > 900: ch['FDec'] = 600
        if get('FKey', .3) < KEY_MIN[cat]:
            if cat == 0: cut = cut * 2 ** ((KEY_MIN[cat] - get('FKey', .3)) * 2)  # basses live two octaves under C4: keep their tone there
            ch['FKey'] = KEY_MIN[cat]
        if knob(cut) > .88: cut = 20 * 1000 ** .86; ch['FKey'] = max(get('FKey', .3), .5)
        if abs(cut - get('Cutoff', 6000)) > 1: ch['Cutoff'] = round(max(30, cut))
    if ch: changes[name] = ch
tweak(changes); print(' '.join('"%s"' % n for n in changes))
# after sweeping again: these still lost more than 4 dB within half an octave of their own cutoff (a 24 dB slope sitting
# on the notes' fundamentals). A 12 dB slope, a little higher where it was right on the notes, keeps their colour.
tweak({'Submerged': dict(FType=LAD12, Cutoff=420), 'Pump Dark': dict(FType=LAD12, Cutoff=420), 'Drone Floor': dict(FType=POLY12, Cutoff=200),
       'Clean Pluck': dict(FType=POLY12), 'House Pluck': dict(FType=LAD12), 'Melodic Techno': dict(FType=LAD12), 'Short Pluck': dict(Cutoff=800)})
