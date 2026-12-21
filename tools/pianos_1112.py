#!/usr/bin/env python3
"""1.11.2: the acoustic pianos as they are recorded. The owner: "reverb is important. Each upright and grand piano produces its own
unique reverb sound based on the size and shape of the case... acoustic pianos' sounds depend a lot on where the microphone that is
recording them is placed, and if the case is open or closed". The case itself is in the model now (PianoCase in engine/Models.h,
Body sets how much); these presets add where the microphones are and the lid, with the room's reverb to match:

- close over the strings: the hammers and the dampers are near, the highs are full, the room is small in the sound;
- at the player's seat: balanced, the case and some room;
- out in the hall: the highs fall off with distance, the hammers fade, the room takes over;
- lid closed: the case keeps the highs in and rings fuller in the low middle;
- an upright mic'd from the open top (bright), from the back at the soundboard (full, woody), across the room, or with its front
  panel off (the hammers right there).

Writes only its own rows (names a sound before 1.11.2 had are refused). Then, once: python3 tools/finish_14.py <the names it
prints>, python3 tools/tags_15.py, python3 tools/character_111.py."""
import re, subprocess, sys; sys.path.insert(0, 'tools')
import instruments_111 as I
from recipes import *

def EQ(lo=None, b1=None, b2=None, hi=None, cut=None):
    """lo/hi: (Hz, dB) shelves, b1/b2: (Hz, dB, Q) bells, cut: low cut in Hz."""
    d = dict(EOn=1)
    if cut: d['ELoCut'] = cut
    if lo: d.update(ELoF=lo[0], ELoG=lo[1])
    if b1: d.update(E1F=b1[0], E1G=b1[1], E1Q=b1[2])
    if b2: d.update(E2F=b2[0], E2G=b2[1], E2Q=b2[2])
    if hi: d.update(EHiF=hi[0], EHiG=hi[1])
    return d

rows, TAGS = [], {}
def piano(name, model, tags, cut=14000, space=None, eq=None, rel=1600, **knobs):
    s = S(I.INS(model, .8, **knobs), I.LPF(cut), I.STRUCK(rel), space or {}, eq or {})
    rows.append(row(I.KEYS, 0, name, s)); TAGS[name] = tags

G, U, F = I.GRAND, I.UPRIGHTP, I.FELT
# ---- the grand, lid open unless said
piano('Grand Close Mics', G, 'Pop, Cinematic; Piano & Keys', Hardness=.62, Body=.32, Decay=.6, Shimmer=.42, Noise=.65, Resonance=.5,
      space=RV(.08, 1.2, .4, .6), eq=EQ(b2=(4000, 1.5, .8), hi=(9000, 3.5)))
piano('Grand Player Seat', G, 'Pop, Cinematic; Piano & Keys', Hardness=.5, Body=.6, Decay=.6, Shimmer=.42, Noise=.35, Resonance=.5,
      space=RV(.24, 2.2, .65, .5), eq=EQ(lo=(180, 1.5), hi=(8000, -2)))
piano('Grand Hall Seat', G, 'Cinematic, Ambient; Piano & Keys', Hardness=.5, Body=.65, Decay=.65, Shimmer=.45, Noise=.18, Resonance=.55,
      space=RV(.36, 3.2, .9, .4), eq=EQ(lo=(150, -1), hi=(6000, -4)))
piano('Grand Lid Closed', G, 'Pop, Chillout; Piano & Keys', Hardness=.45, Body=.8, Decay=.55, Shimmer=.4, Noise=.3, Resonance=.45,
      space=RV(.18, 1.8, .55, .45), eq=EQ(b1=(250, 3, .8), hi=(2000, -9)))
# ---- the upright
piano('Upright Open Top', U, 'Pop, Chillout; Piano & Keys', Hardness=.66, Body=.38, Decay=.5, Shimmer=.5, Noise=.7, Resonance=.4,
      space=RV(.1, 1.0, .35, .55), eq=EQ(b2=(3500, 1.5, .8), hi=(8000, 3)))
piano('Upright Back Mics', U, 'Chillout, Pop; Piano & Keys', Hardness=.45, Body=.88, Decay=.5, Shimmer=.5, Noise=.2, Resonance=.4,
      space=RV(.14, 1.2, .4, .5), eq=EQ(b1=(200, 4, .9), hi=(3000, -6)))
piano('Upright Across Room', U, 'Chillout, Hip Hop; Piano & Keys', Hardness=.55, Body=.6, Decay=.5, Shimmer=.5, Noise=.2, Resonance=.45,
      space=RV(.38, 1.8, .65, .45), eq=EQ(cut=80, hi=(5000, -4)))
piano('Upright Panel Off', U, 'Hip Hop, Pop; Piano & Keys', Hardness=.7, Body=.4, Decay=.45, Shimmer=.55, Noise=.8, Resonance=.35,
      space=RV(.1, .9, .3, .6), eq=EQ(b2=(3000, 2, 1)))
# ---- the felt piano
piano('Felt Close Mics', F, 'Ambient, Chillout; Piano & Keys', Hardness=.3, Body=.4, Decay=.5, Shimmer=.4, Noise=.95, Resonance=.45,
      cut=10000, space=RV(.06, .9, .3, .5), eq=EQ(b2=(2500, 2, .8), hi=(7000, 2.5)))
piano('Felt Across Room', F, 'Ambient, Cinematic; Piano & Keys', Hardness=.22, Body=.6, Decay=.55, Shimmer=.45, Noise=.35, Resonance=.55,
      cut=7000, space=RV(.34, 2.6, .75, .4), eq=EQ(hi=(5000, -3)))

if __name__ == '__main__':
    names = [r.split('"')[1] for r in rows]
    before = subprocess.run(['git', 'show', '08d7157:engine/Presets.h'], capture_output=True, text=True, check=True).stdout
    taken = set(re.findall(r'^    \{\d, \d, "([^"]+)"', before, re.M)) & set(names); assert not taken, sorted(taken)
    if sys.argv[1:2] == ['--dry']: print('\n'.join(rows)); sys.exit()
    put_rows(rows); print(len(rows), 'sounds written. Finish them once:'); print('python3 tools/finish_14.py ' + ' '.join('"%s"' % n for n in names))
