#!/usr/bin/env python3
"""1.5: Bass > DNB. 40 grimy basses whose cutoff goes from a dark, heavy sub to a screaming top (the filter driven hard,
distortion after it, resonance kept), 15 liquid basses (round, warm, mellow) and 20 sequences written for 174 BPM.
Every one keeps a clean sub under the grime. Safe to run again (rows with the same name are replaced); then
python3 tools/finish_14.py with the names it prints (once: the plain run is not safe to repeat on a row)."""
import sys; sys.path.insert(0, 'tools')
from recipes import *
rows = []
def P(name, s, pattern='', seq=0, wave=0, order=''): rows.append(row(0, seq, name, s, pattern, wave, order, sub='DNB'))
BASS = S(LOW, LEG, A(2, 900, 1, 110), dict(Glide=35, Drift=.1, VelFilter=.3))

# ---------------------------------------------------------------- grimy: reese (detuned saws that beat against each other)
def reese(name, v, det, ft, cut, q, drv, dk, dist, ddr, move, **k):
    P(name, S(BASS, U(v, det, .9, .55, .7), O2(SAW, .5, 2, 2, det * .8), F(ft, cut, q, .12, 450, .35, drive=drv, key=.3), FD(drv, dk),
              DI(.3, ddr, dist, .55), L2(CUT, move, .13 if move < .3 else .3, wave=1), PH(.3, .11, .75, .5), dict(SubLevel=.5), k))
reese('Concrete Reese', 5, .42, THICK24, 380, .35, .7, DBITE, OVER, .5, .2)
reese('Underpass', 3, .5, GRIT, 300, .45, .75, DFUZZ, FOLD, .45, .25, O2Oct=1)
reese('Rust Belt', 7, .38, HOWL12, 420, .5, .65, DWARM, RECTIFY, .4, .18, **M(REESE, .35))
reese('Ghost Train', 5, .46, LAD24, 340, .4, .7, DBITE, TAPE, .55, .3, PhMix=.45)
reese('Tower Block', 4, .4, THICK24, 280, .3, .8, DFUZZ, SQUASH, .5, .15, O3Wave=SAW, O3Oct=1, O3Level=.3)
reese('Graffiti Wall', 6, .44, GRIT, 450, .5, .7, DBITE, ZIG, .35, .22, **M(NEURO, .3))
reese('Wet Asphalt', 3, .36, REGAL24, 360, .35, .6, DWARM, TUBE, .6, .12, ChMix=.2, ChType=JUNE1)
reese('Static Reese', 5, .48, HOWL12, 320, .55, .75, DFUZZ, CRUSH, .3, .28, NoiseLevel=.04)

# ---------------------------------------------------------------- grimy: neuro (moving filters, folded and rectified)
def neuro(name, ft, cut, q, sync, amt, dist, im=None, ma=.4, **k):
    P(name, S(BASS, U(2, .12, .5, .3, .75), O2(PUL, .6, 2, O2PW=30), F(ft, cut, q, .2, 220, .25, drive=.8, key=.3), FD(.8, DBITE),
              L2(CUT, amt, sync=sync, wave=1), L3(PW, .5, .4, wave=0), DI(.12, .55, dist, .5), dict(SubLevel=.55),
              M(im, ma) if im else {}, k))
neuro('Circuit Breaker', GRIT, 400, .55, 8, .45, FOLD, NEURO)
neuro('Gearbox', THICK24, 350, .5, 6, .5, RECTIFY, SNARL, .35)
neuro('Cyborg Jaw', HOWL12, 450, .6, 9, .4, ZIG)
neuro('Chrome Teeth', STBP, 700, .5, 10, .35, BIAS, NEURO, .35, HiPass=40, DistTone=.4)
neuro('Servo Snarl', GRIT, 380, .5, 7, .5, FOLD, TALKBASS, .4)
neuro('Data Bite', LAD24, 420, .55, 8, .45, CRUSH, None, .4, L3To=CUT, L3Amt=.2, L3Rate=6)
neuro('Voltage Drop', THICK24, 300, .45, 6, .55, RECTIFY, NEURO, .35, PEnv=5, FDec=120)
neuro('Hydraulic', HOWL12, 360, .55, 5, .5, SQUASH, SNARL, .4)

# ---------------------------------------------------------------- grimy: rave hoovers
def hoover(name, cut, pe, dist, **k):
    P(name, S(BASS, U(7, .5, .9, .8, .7, shape=3), O2(PUL, .45, 1, 2, .3, O2PW=25), F(LAD24, cut, .3, .25, 300, .4, drive=.6, key=.35), FD(.6, DWARM),
              PE(pe), DI(.3, .5, dist, .6), CH(.35, JUNE12), M(HOOVER, .4), dict(SubLevel=.45, Glide=80), k))
hoover('Hoover Dive', 700, 5, OVER)
hoover('Ravescape', 900, 3, FUZZ, PhMix=.3)
hoover('Rasp Engine', 600, 0, RECTIFY, L2To=CUT, L2Amt=.3, L2Sync=8, L2Wave=4)
hoover('Old Skool Rasp', 800, 7, TAPE)

# ---------------------------------------------------------------- grimy: talking basses (a band-pass that moves like a mouth)
def talk(name, ft, cut, sync, wave, dist, **k):
    P(name, S(BASS, U(3, .15, .6, .3, .75), O2(SAW, .55, 2, 2, .1), F(ft, cut, .5, .2, 260, .3, drive=.6, key=.4), FD(.6, DBITE),
              L2(CUT, .5, sync=sync, wave=wave), DI(.3, .45, dist, .45), M(TALKBASS, .45), dict(SubLevel=.6), k))
talk('Mouth Bass', STBP, 800, 8, 1, OVER)
talk('Yapper', POLYBP, 700, 10, 4, FOLD)
talk('Vowel Grinder', STBP, 600, 7, 0, RECTIFY, L3To=MOR, L3Amt=.4, L3Rate=.6)
talk('Speak Up', HOWL12, 500, 9, 1, BIAS)
talk('Chatterbox', STBP, 900, 10, 3, ZIG)

# ---------------------------------------------------------------- grimy: metal (inharmonic layers, struck snarl)
def metal(name, semi, cut, dist, **k):
    P(name, S(BASS, U(1, 0, 0, .2, .7), O2(SAW, .5, 2), O3(PUL, .4, 3, O3Semi=semi, O3PW=20), F(GRIT, cut, .55, .3, 180, .3, drive=.85, key=.3), FD(.85, DFUZZ),
              DI(.12, .6, dist, .4), M(SNARL, .2), dict(SubLevel=.55), k))
metal('Steel Jaw', 6, 450, RECTIFY)
metal('Anvil', 1, 350, BIAS, ADec=500, ASus=.6)
metal('Scrap Yard', 11, 500, CRUSH)
metal('Iron Lung', 5, 300, FOLD, L2To=CUT, L2Amt=.3, L2Sync=6, L2Wave=0)
metal('Bolt Cutter', 7, 550, SQUASH, PEnv=7, FDec=90)

# ---------------------------------------------------------------- grimy: horns and squares
def horn(name, wave, cut, dist, im=FOGHORN, **k):
    P(name, S(BASS, U(3, .2, .7, .4, .7, wave=wave), O2(PUL, .5, 1, O2PW=45), F(THICK24, cut, .4, .15, 400, .4, drive=.8, key=.3), FD(.8, DFUZZ),
              DI(.12, .55, dist, .5), M(im, .25) if im else {}, dict(SubLevel=.5), k))
horn('Ship Horn', 1, 380, OVER)
horn('Low Tide Horn', 0, 320, TUBE, PhMix=.35, PhRate=.08)
horn('Buzz Saw', 0, 500, FUZZ, None, O1Voices=5, O1Detune=.3)
horn('Square Grit', 1, 420, FOLD, None)
horn('Fuzz Pedal', 1, 350, FUZZ, FOGHORN, L2To=CUT, L2Amt=.2, L2Rate=.2)

# ---------------------------------------------------------------- grimy: halftime wobbles (the filter moves with the beat)
def wobble(name, sync, wave, ft, dist, im=None, **k):
    P(name, S(BASS, U(5, .3, .85, .5, .7), O2(SAW, .5, 1, 2, .2), F(ft, 300, .5, 0, 500, .3, drive=.8, key=.3), FD(.8, DBITE),
              L2(CUT, .6, sync=sync, wave=wave), DI(.3, .5, dist, .55), M(im, .35) if im else {}, dict(SubLevel=.55), k))
wobble('Halftime Wobble', 6, 0, LAD24, OVER, NEURO)
wobble('Lurch', 7, 1, GRIT, FOLD)
wobble('Mud Wobble', 5, 0, THICK24, TAPE, TALKBASS)
wobble('Heavy Step', 4, 2, HOWL12, RECTIFY)
wobble('Stagger', 9, 3, GRIT, SQUASH, SNARL)

# ---------------------------------------------------------------- liquid: round, warm, mellow
def liquid(name, wave2, cut, im=LIQUID, ma=.35, **k):
    P(name, S(LOW, LEG, A(4, 900, 1, 160), dict(Glide=45, Drift=.15, VelFilter=.35), U(1, 0, 0, .2, .45, wave=2), O2(SIN, .8, 2), O3(wave2, .25, 2),
              F(LAD12, cut, .12, .15, 350, .5, drive=.25, key=.45), FD(.25, DSOFT), DI(.2, .25, TUBE, .45), CH(.18, JUNE1), M(im, ma) if im else {}, k))
liquid('Liquid Sub', TRI, 700)
liquid('Rain Glass Bass', SAW, 900, TAPEW, .3, RvMix=.08)
liquid('Velvet Floor', TRI, 550, LIQUID, .4)
liquid('Soft Roller', SAW, 800, DRIFT, .3)
liquid('Silk Current', TRI, 1000, LIQUID, .3, O3Oct=3)
liquid('Deep Pool', SIN, 500, None)
liquid('Late Train', SAW, 650, TUBEG, .35)
liquid('Calm Water', TRI, 750, LIQUID, .45, ChMix=.3)
liquid('Amber Sub', SAW, 600, TAPEW, .4)
liquid('Sunset Roll', PUL, 850, LIQUID, .3, O3PW=40)
liquid('Honey Bass', TRI, 900, TUBEG, .3, DistMix=.3)
liquid('Cloud Sub', SIN, 450, AIR, .25)
liquid('River Bed', SAW, 700, LIQUID, .35, PhMix=.2, PhRate=.1)
liquid('Night Swim', TRI, 600, DRIFT, .35, DlMix=.08, DlTime=3)
liquid('Moss Bass', PUL, 550, TAPEW, .3, O3PW=30)

# ---------------------------------------------------------------- sequences for 174 BPM (1/16 steps: one bar)
def seqp(name, base, pattern, gate=75, **k): P(name, S(base, SQ(3, 16, gate), k), pattern, 1)
GRIME = S(BASS, U(5, .42, .9, .55, .7), O2(SAW, .5, 2, 2, .3), F(THICK24, 360, .4, .25, 160, .25, drive=.7, key=.3), FD(.8, DBITE), DI(.3, .5, OVER, .55), dict(SubLevel=.5))
NEURO_ = S(BASS, U(2, .12, .5, .3, .75), O2(PUL, .6, 2, O2PW=30), F(GRIT, 400, .55, .35, 140, .2, drive=.7, key=.3), FD(.8, DBITE), DI(.3, .55, FOLD, .5), dict(SubLevel=.55))
ROUND = S(LOW, LEG, A(3, 700, .9, 120), U(1, 0, 0, .2, .45, wave=2), O2(SIN, .8, 2), O3(SAW, .25, 2), F(LAD12, 800, .15, .3, 200, .4, drive=.25, key=.45), DI(.2, .25, TUBE, .45), dict(Glide=30))
seqp('Roller 174', GRIME, '0! . . 0 . . 0 . . . 0! . . 0 . .', L2To=CUT, L2Amt=.25, L2Sync=3)
seqp('Two Step Reese', GRIME, '0! . . . . . . . . . 0! . . . . .', 95, **M(REESE, .35))
seqp('Neuro Roller', NEURO_, '0! . 0 . . 0! . . 0 . . 0! . . 12 .', 60, **M(NEURO, .35))
seqp('Tunnel Roll', GRIME, '0! . . 0 . 0 . . 0! . . 0 . 3 . .', 70, FType=GRIT)
seqp('Grime Steps', NEURO_, '0! . . . 0 . . 0! . . 0 . 0 . . .', 55, DistType=RECTIFY)
seqp('Halftime Crawl', GRIME, '0! . . . . . . . . . . . 0- . 3~ .', 95, L2To=CUT, L2Amt=.5, L2Sync=6, L2Wave=1)
seqp('Liquid Roll', ROUND, '0! . . 0 . . 7 . . . 0! . . 5 . 3', 80, **M(LIQUID, .3))
seqp('Bass Chase', NEURO_, '0! 0 . 0 0! . 0 . 0! 0 . 0 0! . 12 0', 45)
seqp('Jump Up Bounce', S(NEURO_, PE(7, 90)), '0! . . 0 . . 0! . . 0 . . 0! . 0 .', 50, DistType=SQUASH)
seqp('Snarl Steps', S(NEURO_, M(SNARL, .3), dict(DistTone=.4)), '0! . . 0 . . . 0! . . 0 . . . 0 .', 50)
seqp('Night Roller', GRIME, '0! . . 0 . . 0 . 0! . . 0 . . -2 .', 70, PhMix=.35)
seqp('Rain Roller', ROUND, '0! . 0 . . 0 . 3 . . 0! . 7 . 5 .', 75, **M(TAPEW, .3))
seqp('Reese Runner', GRIME, '0! . . 0~ 3 . . 0 . . 0! . . 5~ 3 .', 80, **M(REESE, .3))
seqp('Gear Shift', NEURO_, '0! . 0 0 . . 0! . 0 . . 0 0! . . .', 55, L2To=CUT, L2Amt=.35, L2Sync=10, L2Wave=4)
seqp('Wobble Walk', GRIME, '0! . . . 0 . . . 0! . . . 0 . . .', 90, L2To=CUT, L2Amt=.55, L2Sync=8, L2Wave=0)
seqp('Stutter Sub', S(ROUND, dict(SubLevel=.3)), '0! 0 0 . . 0! . . 0 0 0 . . 0! . .', 35)
seqp('Late Rollers', ROUND, '0! . . 0 . . 0 . . 0 . . 0! . 3 .', 75, **M(LIQUID, .35))
seqp('Talking Steps', S(NEURO_, M(TALKBASS, .35), dict(DistTone=.4, Reso=.45)), '0! . . 0 . . 0! . . . 0 . . 0! . .', 60, FType=STBP, Cutoff=800, L2To=CUT, L2Amt=.45, L2Sync=9)
seqp('Foghorn Riddim', S(GRIME, M(FOGHORN, .4)), '0! . . . . . 0! . . . . . 0! . . .', 85, O1Wave=1)
seqp('Deep Patrol', S(ROUND, dict(FType=LAD24, Cutoff=500)), '0! . . . . . . 0 . . 0! . . . . .', 90, **M(DRIFT, .3))

put_rows(rows); print(' '.join('"%s"' % re.match(r'    \{\d, \d, "([^"]+)"', r)[1] for r in rows))
