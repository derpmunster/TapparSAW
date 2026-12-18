#!/usr/bin/env python3
"""1.5: the FX & Risers category. Risers, downers, impacts, zaps and textures, and a few sequences. Safe to run again (rows with
the same name are replaced); then level them with: python3 tools/finish_14.py --level <the names it prints>. Not the plain
finish run: its caps on attack and release would shorten the risers."""
import sys; sys.path.insert(0, 'tools')
from recipes import *
FX = 5; rows = []
def P(name, s, wave=0, order='', pattern='', seq=0): rows.append(row(FX, seq, name, s, pattern, wave, order))
BIG = RV(.4, 5, .8, .6)

# ---- risers: hold the key; pitch and filter climb on the filter envelope's attack, the volume on the amp's
P('White Lift', S(dict(O1Level=0), F(POLY24, 260, .18, .86, 2000, 1, a=7000, drive=.2, key=0), A(2600, 1000, 1, 1600), BIG, DL(.18, 5, .45), L3(PAN, .35, .23), NoiseLevel=1, HiPass=220, VelFilter=0))
P('Saw Ascent', S(U(9, .34, .85, 1, .7), O2(SAW, .35, 1, 3, .2), F(LAD24, 320, .22, .85, 30000, 1, a=6500, drive=.25, key=.4), A(2800, 1000, 1, 1300), PE(12), RV(.35, 4.5, .8), DL(.22, 3, .4), NoiseLevel=.15, HiPass=120, Drift=.3))
P('Tension Spiral', S(U(7, .3, .8, 1, .65), O2(PUL, .4, 2, O2PW=30), F(STLP, 500, .35, .7, 30000, 1, a=8000, drive=.2, key=.3), A(3000, 1000, 1, 1500), PE(24), PH(.45, .35, .85, .55, .6), RV(.4, 5, .85), L2(PAN, .4, .5, wave=1), HiPass=150))
P('Gated Climb', S(U(11, .36, .9, 1, .7, stack=3), F(LAD12, 400, .2, .8, 30000, 1, a=6000, drive=.2, key=.3), A(2200, 1000, 1, 900), PE(12), L2(VOL, .75, sync=10, wave=3), RV(.3, 3.5, .7), DL(.15, 2, .35), HiPass=160))
P('Reverse Swell', S(U(5, .2, .7, .9, .6), O2(PUL, .5, 1, O2PW=40), F(LAD24, 700, .15, .6, 500, .9, a=2800, key=.5), A(3000, 800, 1, 90), CH(.4, JUNE12), RV(.45, 6, .9, .7), HiPass=90))
P('Storm Front', S(U(3, .25, .6, .8, .4, oct=1), O2(SAW, .35, 1), F(GRIT, 220, .25, .9, 30000, 1, a=9000, drive=.45), A(3500, 1000, 1, 2000), DI(.35, .3, TAPE, .6), BIG, L2(CUT, .25, 4, wave=4), NoiseLevel=.7, HiPass=60))
P('Laser Climb', S(U(1, 0, 0, 0, .8), F(STLP, 600, .62, .7, 30000, 1, a=3500, drive=.3, key=.6), A(1600, 1000, 1, 600), PE(24), DL(.35, 2, .55, 3, 600), RV(.3, 4, .8), MONO))
P('Air Uplifter', S(dict(O1Level=0), F(POLYBP, 400, .55, .62, 30000, 1, a=6000, drive=.15, key=0), A(2400, 1000, 1, 1400), CH(.5, SPACED), BIG, L3(PAN, .5, .4, wave=1), NoiseLevel=1, HiPass=300, VelFilter=0))

# ---- downers: the pitch starts high and falls to the key
P('Down Shifter', S(U(9, .3, .85, 1, .7), O2(SAW, .3, 1), F(LAD24, 900, .2, .7, 2600, 0, drive=.2, key=.4), A(1, 3200, 0, 900), PE(24, 2600), RV(.35, 4, .8), DL(.18, 5, .4), HiPass=80))
P('Noise Fall', S(dict(O1Level=0), F(POLY24, 300, .2, .66, 3200, 0, drive=.2, key=0), A(1, 3600, 0, 1200), RV(.35, 4.5, .8), NoiseLevel=1, HiPass=120, VelFilter=0))
P('Sub Drop', S(dict(O1Level=0), O2(SIN, 1, 2), F(POLY24, 900, .05, 0, 1600, 0, drive=.3), A(0, 2600, 0, 700), PE(24, 1600), DI(.3, .3, WARM, .5), LOW, LEG, Drift=0, VelFilter=0))
P('Power Down', S(U(5, .2, .7, .8, .7, wave=1), O2(SAW, .4, 2), F(LAD24, 3000, .2, -.6, 60000, 1, a=1400, drive=.3, key=.5), A(0, 1700, 0, 120), PE(-24), DI(.25, .3, TAPE, .6), MONO, HiPass=70))
P('Dive Bomb', S(U(1, 0, 0, 0, .75, wave=1), O2(PUL, .4, 3, O2PW=25), F(STLP, 2400, .3, .4, 1300, .2, drive=.35, key=.6), A(0, 1500, .2, 400), PE(24, 1300), L2(PIT, .12, 9, wave=3), DI(.35, .4, OVER, .6), DL(.25, 3, .4), MONO))
P('Falling Floor', S(U(7, .3, .8, 1, .6), F(POLY24, 4000, .2, -.8, 30000, 1, a=3500, drive=.25, key=.4), A(10, 3800, 0, 1000), PE(-24), PH(.35, .5, .8, .5), RV(.4, 5, .85), NoiseLevel=.35, HiPass=110))

# ---- impacts: play low; each is one hit with a long tail
P('Boom Hit', S(dict(O1Level=0), O2(SIN, 1, 2), F(POLY24, 600, .1, .7, 160, 0, drive=.35), A(0, 1900, 0, 1400), PE(24, 160), DI(.35, .35, TAPE, .6), RV(.35, 4, .8, .7), PUNCH, LOW, NoiseLevel=.35, VelFilter=0))
P('Cinema Impact', S(U(7, .3, .8, 1, .55, oct=1), O2(SIN, .6, 1), F(LAD24, 2600, .15, .6, 220, 0, drive=.35, key=.3), A(0, 2600, 0, 1800), PE(12, 120), DI(.3, .3, TUBE, .6), RV(.45, 6, .9, .7), PUNCH, NoiseLevel=.4, HiPass=30))
P('Hall Slap', S(dict(O1Level=0), F(STBP, 1100, .3, .3, 140, 0, drive=.25, key=0), A(0, 380, 0, 300), RV(.55, 5.5, .9, .7), DI(.4, .35, TAPE, .5), PUNCH, NoiseLevel=1, HiPass=250, VelFilter=0))
P('Steel Strike', S(dict(O1Level=0), O2(SIN, .7, 3), O3(SIN, .5, 3, O3Semi=6, O3Fine=37), F(POLY24, 9000, .1, 0, 500, 1), A(0, 2400, 0, 1800), PE(5, 60), M(TUBEBELL, .5, MStrike=1, MGrain=.5), RV(.35, 4.5, .8), DL(.15, 5, .35), NoiseLevel=.08))
P('Shard Burst', S(U(3, .15, .5, 1, .4, oct=3), F(POLYHP, 900, .2, 0, 500, 1), A(0, 900, 0, 900), M(GLASS, .65, MStrike=1, MGrain=.8), RV(.4, 4, .8, .8), DL(.2, 0, .45), NoiseLevel=.22))
P('Thunder Roll', S(dict(O1Level=0), O2(SIN, .3, 1), F(POLY24, 260, .25, .5, 1200, .3, drive=.4, key=0), A(40, 4500, 0, 2500), L2(CUT, .45, 6, wave=4), DI(.3, .3, TAPE, .5), BIG, LOW, NoiseLevel=1, VelFilter=0))

# ---- zaps, sirens and textures
P('Laser Zap', S(U(1, 0, 0, 0, .8), F(STLP, 5000, .4, .3, 120, .1, drive=.3), A(0, 240, 0, 120), PE(24, 120), DL(.32, 2, .5, 3, 900), RV(.15, 2), MONO))
P('Photon Shot', S(U(1, 0, 0, 0, .7, wave=1), O2(PUL, .5, 3, O2PW=20), F(POLY12, 7000, .2, .2, 70, 0), A(0, 220, 0, 120), PE(24, 60), DL(.3, 1, .45, DlRoute=0), RV(.12, 1.6), MONO))
P('Night Siren', S(U(3, .08, .4, .6, .6, wave=2), O2(SAW, .3, 2), F(LAD24, 2200, .25, 0, 500, 1, drive=.25, key=.6), A(300, 1000, 1, 900), L2(PIT, .78, .35, wave=1), RV(.35, 4, .8), DL(.2, 5, .4), MONO))
P('Night Wind', S(dict(O1Level=0), F(POLYBP, 900, .6, 0, 500, 1, drive=.1, key=0), A(1600, 1000, 1, 2200), L2(CUT, .35, .12, wave=4), L3(PAN, .45, .17, wave=0), RV(.35, 5, .8), NoiseLevel=1, HiPass=180, VelFilter=0))
P('Orbit Hum', S(U(5, .12, .6, 1, .55, oct=1), O2(SAW, .4, 1, 2, .15, O2Semi=7), O3(SIN, .4, 3), F(LAD24, 900, .3, 0, 500, 1, drive=.25, key=.5), A(1200, 1000, 1, 2500), PH(.4, .06, .9, .6), L2(PIT, .06, .25), M(DRIFT, .35, MSpeed=.3), BIG))
P('Shortwave', S(U(1, 0, 0, 0, .5, wave=1), F(STBP, 1500, .5, 0, 500, 1, drive=.3, key=.2), A(20, 1000, 1, 500), L2(CUT, .55, 7, wave=4), L3(PIT2, .3, 3.3, wave=4), DI(.6, .5, LOFI, .6), NoiseLevel=.6, HiPass=300, O2Wave=SIN, O2Level=.4, O2Oct=3))
P('Tape Warp FX', S(U(5, .2, .7, .9, .6), O2(TRI, .4, 3), F(LAD24, 2000, .2, 0, 500, 1, key=.5), A(200, 1000, 1, 1500), L2(PIT, .22, .7, wave=4), M(TAPEW, .5), RV(.35, 4), CH(.4, JUNE1)))

# ---- sequences: rhythmic effects that follow the song's tempo
P('Gate Wash', S(dict(O1Level=0), U(7, .3, .8, 1, .35, stack=3), F(POLY24, 2500, .2, .2, 120, .5, key=.3), A(0, 160, .2, 80), SQ(3, 16, 55), RV(.4, 4.5, .8), DL(.18, 2, .4), NoiseLevel=.7, HiPass=200), pattern='0! 0- 0 0- 0! 0- 0 0 0! 0- 0 0- 0! 0 0- 0', seq=1)
P('Robot Chatter', S(U(1, 0, 0, 0, .75, wave=1), F(STLP, 1600, .55, .45, 90, 0, drive=.35, key=.6), A(0, 120, 0, 60), ARP(RANDOM, 3, 1, 0, 3, 16, 35), L2(CUT, .3, sync=10, wave=4), DL(.2, 2, .35), MONO), seq=1)
P('Laser Burst', S(U(1, 0, 0, 0, .8), F(STLP, 5000, .4, .3, 100, .1, drive=.3), A(0, 180, 0, 90), PE(24, 90), SQ(3, 16, 50), DL(.3, 1, .45, 3, 1200), RV(.15, 2), MONO), pattern='0! . . 0 . . 0! . 12 . 0! . . 0 7 .', seq=1)
P('Alarm Pulse', S(U(1, 0, 0, 0, .7, wave=1), O2(PUL, .4, 3, O2PW=30), F(LAD12, 3000, .25, .2, 200, .6, drive=.3, key=.6), A(0, 300, .6, 60), SQ(1, 16, 80), DI(.2, .3, OVER, .6), RV(.25, 3), MONO), pattern='0! 6 0! 6 0! 6 0! 6 0! 6 0! 6 0! 6 0! 6', seq=1)

put_rows(rows); print(' '.join('"%s"' % re.match(r'    \{\d, \d, "([^"]+)"', r)[1] for r in rows))
