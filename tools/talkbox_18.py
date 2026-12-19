#!/usr/bin/env python3
"""1.8: the Lead preset "Talk Box" made again (the owner: "it sounds horrible"; it was one bare saw through the Growl Morph instrument
and a distortion). Now the way a talk box works: a buzzy saw and narrow pulse as the throat, one strongly resonant filter as the mouth
that opens on every note ("wow"), two fixed EQ peaks as the rest of the mouth, no Morph. The owner on the first take: "could use a bit of growl/grit,
otherwise much better", so: Bite drive inside the filter, a pulse an octave below as the throat, and some Tube distortion. The mod wheel (cutoff) is the mouth.
Run from the repository root, then: python3 tools/finish_14.py --level "Talk Box" (level only: the full finish flattens the two EQ peaks).   Variants for measuring: python3 tools/talkbox_18.py lp|bp"""
import sys
sys.path.insert(0, 'tools')
from recipes import *
kind = sys.argv[1] if len(sys.argv) > 1 else 'lp'
s = S(U(2, .07, mix=.45, wid=.25, lev=.8), O2(PUL, .5, O2PW=.22),
      F(STBP if kind == 'bp' else STLP, 1250 if kind == 'bp' else 1050, q=.62 if kind == 'bp' else .58, e=.38, d=340, s=.3, a=40, drive=.5, key=.3), dict(FDriveType=2),
      O3(PUL, .28, oct=1, O3PW=.35), DI(.3, .45, TUBE, tone=.65),
      A(4, 500, .9, 140), LEG, dict(Glide=60, HiPass=110), V(.4),
      dict(E1F=430, E1G=3.5, E1Q=2, E2F=2700, E2G=5, E2Q=2.5),
      L2(CUT, .1, rate=.45), DL(.14), RV(.12, d=1.6, s=.4))
put_rows([row(2, 0, 'Talk Box', s)])
