#!/usr/bin/env python3
"""1.5: the super saws that stood alone (one oscillator, not a bass, not FX) get a second layer that suits their role:
pads a detuned saw an octave down for depth, chords and stabs a pulse for body, leads a pulse an octave down, plucks a
bright saw an octave up. Run once, then python3 tools/finish_14.py --level with the names it prints. Kept as a record."""
import sys; sys.path.insert(0, 'tools')
from recipes import *
rows = read_rows(); changes = {}
def layers(p): return [k for k, d in (('O1Level', .75), ('O2Level', 0), ('O3Level', 0)) if p.get(k, d) > .02]
for name, (cat, seq, p, im) in rows.items():
    if name == 'Init' or cat in (0, 5) or p.get('MMode', 0) or layers(p) != ['O1Level'] or p.get('O1Wave', 0) != 0: continue
    lev = p.get('O1Level', .75); oct_ = int(p.get('O1Oct', 2)); chordal = p.get('O1Stack', 0) > 0
    if cat == 3: ch = dict(O2Wave=SAW, O2Oct=max(0, oct_ - 1), O2Level=round(.4 * lev, 2), O2Voices=3, O2Detune=.2)
    elif cat == 1: ch = dict(O2Wave=SIN, O2Oct=max(0, oct_ - 1), O2Level=round(.4 * lev, 2)) if chordal else dict(O2Wave=PUL, O2Oct=oct_, O2PW=40, O2Level=round(.35 * lev, 2))
    elif cat == 2: ch = dict(O2Wave=PUL, O2Oct=max(0, oct_ - 1), O2PW=35, O2Level=round(.4 * lev, 2))  # first try; see the note at the bottom
    else: ch = dict(O2Wave=SAW, O2Oct=min(4, oct_ + 1), O2Level=round(.3 * lev, 2))
    changes[name] = ch
tweak(changes); print(' '.join('"%s"' % n for n in changes))
# after measuring: a pulse an octave down put too much under 180 Hz for a lead, so the leads' layer moved to their own
# octave (level .35 of the saw); the chord stacks' sine came down to .28 of the saw; Dub Echoes' sine to .25
# Dub Echoes stays about 4.5 dB under the others, as in 1.4: its short stabs peak high (a compressor made it worse)
