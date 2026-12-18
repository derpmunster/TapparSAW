#!/usr/bin/env python3
"""60 super saw sounds for 1.4: 20 synths, 20 pads, 20 basses. Run once, before tools/finish_14.cpp levels and finishes everything; kept as a record."""
import re
P = 'engine/Presets.h'; t = open(P, encoding='utf-8').read()
def S(*d, **k): r = {}; [r.update(x) for x in d]; r.update(k); return r
def U(v, det, mix=.8, wid=1., lev=.75, shape=0, stack=0, sep=0): return S(dict(O1Voices=v, O1Detune=det, O1Mix=mix, O1Width=wid, O1Level=lev), dict(O1Shape=shape) if shape else {}, dict(O1Stack=stack) if stack else {}, dict(O1Sep=sep) if sep else {})
def O2(wave, lev, oct=2, v=1, det=.25, **k): return S(dict(O2Wave=wave, O2Level=lev, O2Oct=oct), dict(O2Voices=v, O2Detune=det) if v > 1 else {}, k)
def O3(wave, lev, oct=2, v=1, det=.25, **k): return S(dict(O3Wave=wave, O3Level=lev, O3Oct=oct), dict(O3Voices=v, O3Detune=det) if v > 1 else {}, k)
def A(a, d, s, r): return dict(AAtt=a, ADec=d, ASus=s, ARel=r)
def F(t, c, q=.12, e=0, d=500, s=.3, a=0, drive=.15): return S(dict(FType=t, Cutoff=c, Reso=q, FEnv=e, FDec=d, FSus=s, FDrive=drive), dict(FAtt=a) if a else {})
def RV(m, d=2.6, s=.6, air=.5): return dict(RvMix=m, RvDecay=d, RvSize=s, RvAir=air)
def DL(m, t=3, f=.35, **k): return S(dict(DlMix=m, DlTime=t, DlFeed=f), k)
def CH(m, kind): return dict(ChMix=m, ChType=kind)
def DI(m, dr, kind, tone=.8): return dict(DistMix=m, DistDrive=dr, DistType=kind, DistTone=tone)
def SQ(rate=3, steps=16, gate=70, swing=0): return dict(SeqOn=1, SeqRate=rate, SeqSteps=steps, SeqGate=gate, SeqSwing=swing)
def L2(to, amt, rate=1, sync=0, wave=0): return S(dict(L2To=to, L2Amt=amt, L2Wave=wave), dict(L2Sync=sync) if sync else dict(L2Rate=rate))
def L3(to, amt, rate=1, sync=0, wave=0): return S(dict(L3To=to, L3Amt=amt, L3Wave=wave), dict(L3Sync=sync) if sync else dict(L3Rate=rate))
def V(v): return dict(VelFilter=v)
MONO, LEG = dict(VMode=1), dict(VMode=2)
CUT, RES, PW, DET, STK, VOL, PAN, DRV, PHA, CHO = 4, 5, 8, 9, 10, 16, 17, 18, 19, 20
SAW, PUL, TRI, SIN = 0, 1, 2, 3
WARM, HARD, FOLD, TUBE, TAPE, DIODE, OVER, FUZZ, OCT, ZIG, CRUSH, LOFI = range(12)
WIDE, JUNE1, JUNE2, JUNE12, JOVE, SOLANA, POLYHEX, CSHARP, SPACED = range(9)
POLY24, POLY12, POLYBP, POLYHP, LAD24, LAD12, GRIT, GRITHP, STLP, STBP, STNOTCH = range(11)
N = []
def add(cat, seq, name, settings, pattern='', order=''): N.append((cat, seq, name, settings, pattern, order))

# ---------------------------------------------------------------- synth
add(1, 0, 'Arctic Supersaw', S(U(7, .3, .85), F(POLY12, 13000, .08), A(3, 900, .85, 320), V(.25), RV(.18), HiPass=120, UDrift=.2))
add(1, 0, 'Velvet Stack', S(U(9, .24, .75), O2(SAW, .35, 1, 3, .18), F(LAD12, 2900, .12, .14, 900, .35, drive=.35), A(6, 1200, .8, 380), V(.35), DI(.25, .3, TAPE), CH(.3, SOLANA), RV(.16), HiPass=80, Drift=.35))
add(1, 0, 'Neon Boulevard', S(U(7, .22, .7), O2(PUL, .45, 2, 3, .2, O2PW=42), F(POLY24, 4600, .18, .2, 1100, .25), A(4, 1500, .7, 420), V(.3), CH(.55, JUNE12), DL(.12), RV(.2), HiPass=100, LPwm=.2, LRate=.6))
add(1, 0, 'Golden Hour Chord', S(U(11, .4, .9, sep=.3), O2(SAW, .3, 3, 7, .35), F(STLP, 8000, .1, .1, 700, .5), A(8, 900, .85, 300), V(.2), L2(VOL, -.45, sync=9, wave=1), dict(CMix=.35, CPush=3, COut=2), RV(.2), HiPass=130))
add(1, 0, 'Harbor Lights', S(U(7, .28, .8, lev=.6), dict(O1Wave=2), O2(SAW, .32, 2, 9, .3), F(POLY12, 5200, .1), A(18, 1500, .85, 520), V(.2), dict(PhMix=.25, PhRate=.1, PhDepth=.6), RV(.24, 3.2), HiPass=110, UDrift=.35))
add(1, 0, 'Titanium Wall', S(U(16, .38, .9, sep=.6, lev=.6), O2(SAW, .38, 3, 7, .4), O3(SAW, .34, 1, 5, .2), F(POLY12, 15000, .05), A(2, 900, .9, 260), V(.2), dict(CMix=.4, CPush=4, COut=2, C1Ratio=6, C2Ratio=4, C3Ratio=4, C3Up=.2), RV(.14), HiPass=110, UFollow=.5))
add(1, 0, 'Soft Focus Saws', S(U(9, .26, .8), F(POLY12, 2500, .08, .08, 1800, .5, a=60), A(45, 1500, .9, 650), V(.3), CH(.5, SPACED), RV(.26, 3.5), HiPass=120, NoiseLevel=.02, UDrift=.4))
add(1, 0, 'Brass Parade', S(U(7, .16, .7), O2(SAW, .4, 2, 3, .12), F(LAD24, 1300, .1, .34, 900, .55, a=45, drive=.35), A(12, 900, .85, 180), V(.5), DI(.3, .3, TUBE), RV(.15, 1.8), HiPass=90))
add(1, 0, 'Glass Skyline', S(U(9, .3, .85, lev=.6), O2(SIN, .34, 4), F(POLY24, 5200, .15, .22, 700, .25), A(1, 1300, .45, 600), V(.35), CH(.2, CSHARP), DL(.16, 5), RV(.26, 3.4), HiPass=140))
add(1, 0, 'Paper Planes', S(U(7, .3, .8), F(POLY12, 3300, .15, .08, 600, .5), A(8, 900, .8, 350), V(.25), DI(.3, .22, LOFI, .6), L2(1, .1, .35), RV(.2, 2.2), HiPass=180, Drift=.8, UDrift=.6))
add(1, 0, 'Midnight Stabs', S(U(16, .22, .8, stack=8, lev=.7), F(POLY24, 1700, .22, .3, 260, .1), A(1, 380, .12, 240), V(.45), DI(.2, .3, TAPE), DL(.24, 3, .42, DlFilter=5, DlCut=1300), RV(.2), HiPass=150))
add(1, 0, 'Cathedral of Saws', S(U(12, .18, .85, stack=2, lev=.7), F(POLY12, 7500, .05), A(14, 600, 1, 420), V(.15), CH(.25, POLYHEX), RV(.32, 4.5, .85, .6), HiPass=100, UFollow=.4))
add(1, 0, 'Electric Aurora', S(U(9, .36, .85), F(STLP, 6500, .2, .06), A(10, 1200, .85, 480), V(.25), dict(PhMix=.45, PhRate=.16, PhDepth=.8, PhFeed=.45, PhPan=.15), L3(PAN, .3, .11), RV(.2, 3), HiPass=130))
add(1, 0, 'Heavy Velvet Fifths', S(U(10, .2, .8, stack=3, lev=.75), F(LAD24, 2100, .15, .16, 800, .4, drive=.5), A(4, 900, .85, 260), V(.4), DI(.28, .3, DIODE, .6), RV(.12, 1.8), HiPass=75, SubLevel=.15))
add(1, 0, 'Crystal Comp', S(U(5, .22, .8, lev=.6), O2(PUL, .35, 3, 3, .22, O2PW=30), F(POLY12, 7000, .18, .16, 240, .2), A(0, 520, .32, 220), V(.5), CH(.3, JOVE), DL(.1, 2), RV(.16, 1.8), HiPass=170))
add(1, 0, 'Ocean Drive', S(U(5, .14, .7), O2(SAW, .55, 2, 2, .3, O2Fine=7), F(POLY24, 3300, .2, .2, 1400, .3), A(5, 1600, .75, 480), V(.35), CH(.6, JUNE2), RV(.2, 2.4), HiPass=85, LFilter=.04, LRate=.2))
add(1, 1, 'Supersaw Gallop', S(U(9, .34, .85, sep=.25), F(POLY24, 4800, .15, .14, 160, .2), A(1, 240, .7, 120), V(.2), SQ(3, 16, 62), dict(RvMix=.2, RvAir=.6, DlMix=.1), HiPass=140), '0! . 0 0 0! . 0 0 0! . 0 0 0! 0- 0 0')
add(1, 1, 'Pulse of the City', S(U(7, .28, .8), O2(PUL, .3, 2, 3, .25, O2PW=35), F(POLY24, 2300, .2, .26, 220, .15), A(1, 320, .6, 150), V(.2), SQ(3, 16, 85), CH(.35, JUNE1), DL(.16), RV(.16), HiPass=120), '0! . . 0 . . 0! . . 0 . . 0! . 0- .')
add(1, 1, 'Rising Tide Chords', S(U(11, .36, .9), O2(SAW, .25, 3, 5, .35), F(LAD12, 1500, .25), A(1, 400, .8, 130), SQ(3, 16, 55), L2(CUT, .55, sync=1, wave=1), DL(.14), RV(.22), HiPass=130), '0! 0- . 0 0! . 0 0- 0! 0- . 0 0! . 0 0')
add(1, 1, 'Neon Stutter', S(U(7, .32, .85, sep=.4), F(STBP, 2600, .25, .18, 120, .2), A(0, 200, .6, 90), SQ(3, 16, 50, 12), DI(.18, .3, TUBE), DL(.2, 2, .4), RV(.14), HiPass=150, O2Wave=0, O2Level=.35, O2Oct=2, O2Voices=3), '0! 0 . 12! . 0 0 . 0! . 12 0 . 0! 0 12-')

# ---------------------------------------------------------------- pads
add(3, 0, 'Aurora Supersaw', S(U(9, .34, .9, sep=.5), F(POLY12, 5200, .1), A(350, 1200, .95, 1100), V(.15), CH(.35, SOLANA), L2(CUT, .18, .09), RV(.3, 4, .75, .6), HiPass=140, UDrift=.3))
add(3, 0, 'Cloud Nine Saws', S(U(16, .24, .95, sep=.35, lev=.65), F(POLY12, 8500, .05), A(500, 1200, 1, 1300), L3(PAN, .18, .07), RV(.34, 4.5, .8, .65), HiPass=220, UDrift=.45))
add(3, 0, 'Warm Blanket', S(U(9, .24, .8, lev=.65), O2(SAW, .35, 1, 5, .18), F(LAD24, 1150, .08, drive=.4), A(320, 1400, .95, 950), V(.2), DI(.25, .28, TAPE, .6), L2(CUT, .14, .12), RV(.22, 3, .6, .5), HiPass=90, Drift=.4))
add(3, 0, 'First Snow', S(U(7, .28, .85, lev=.6), O3(SAW, .2, 4, 7, .45), F(POLY12, 6000, .08, .1, 3000, .4, a=900), A(800, 1500, 1, 1500), CH(.3, SPACED), L2(CUT, .16, .06), RV(.38, 6, .9, .6), HiPass=180, UDrift=.4))
add(3, 0, 'Endless Summer', S(U(7, .26, .8, lev=.65), O2(SAW, .28, 2, 5, .28, O2Semi=7), O3(SAW, .22, 3, 5, .3), F(POLY24, 3800, .15), A(240, 1200, .95, 900), V(.2), CH(.5, JUNE1), L2(CUT, .12, .15), RV(.26, 3.4), HiPass=130))
add(3, 0, 'Violet Sky', S(U(9, .36, .9), F(STNOTCH, 1500, .3), A(420, 1200, 1, 1200), L2(CUT, .4, .08, wave=1), L3(PAN, .25, .13), RV(.3, 4.2, .75), HiPass=140))
add(3, 0, 'Sunken City', S(U(9, .3, .85), F(LAD24, 620, .3, drive=.45), A(600, 1500, 1, 1400), L2(CUT, .3, sync=2), DI(.2, .3, TUBE, .5), RV(.32, 5, .85, .45), DL(.14, 6, .45), HiPass=70, SubLevel=.12))
add(3, 0, 'Halo Strings', S(U(7, .3, .9, lev=.7), O2(SAW, .3, 3, 5, .3), F(POLY12, 5200, .05), A(110, 900, .95, 650), V(.2), CH(.7, SOLANA), RV(.24, 3), HiPass=230, UDrift=.3))
add(3, 0, 'Slow Bloom', S(U(11, .34, .9), F(POLY24, 480, .18, .42, 6000, .75, a=3800), A(250, 1500, 1, 1300), CH(.25, JUNE1), RV(.3, 4.5, .8, .6), HiPass=110, UDrift=.35, FRel=2500))
add(3, 0, 'Ember Glow', S(U(7, .22, .8), O2(TRI, .4, 1), F(LAD12, 1900, .15, drive=.5), A(280, 1200, .95, 900), V(.25), DI(.35, .35, TUBE, .55), L2(DET, .35, .1), L3(CUT, .15, .17), RV(.2, 2.8), HiPass=85))
add(3, 0, 'Satellite Drift', S(U(12, .3, .9, shape=3), F(STLP, 3600, .22), A(700, 1500, 1, 1600), dict(PhMix=.35, PhRate=.05, PhDepth=.9, PhFeed=.3), L2(PAN, .4, .06), L3(CUT, .25, .09), RV(.36, 6, .9, .55), HiPass=130))
add(3, 0, 'Gentle Giant', S(U(7, .26, .85, lev=.55), O2(SAW, .42, 1, 7, .18), O3(SAW, .3, 3, 7, .34), F(POLY12, 4200, .05), A(300, 1500, 1, 1000), V(.15), dict(CMix=.5, CPush=2, COut=2, CKnee=12, C1Ratio=2, C2Ratio=2, C3Ratio=2), RV(.24, 3.6), HiPass=70, UFollow=.6))
add(3, 0, 'Morning Mist', S(U(9, .24, .85, lev=.6), F(POLY12, 3600, .05), A(650, 1200, 1, 1200), CH(.4, SPACED), L2(CUT, .2, .1), RV(.4, 5, .85, .7), HiPass=300, NoiseLevel=.05, UDrift=.5))
add(3, 0, 'Deep Horizon', S(U(7, .2, .8), F(LAD24, 1500, .12, .1, 5000, .5, a=1200, drive=.3), A(380, 1500, 1, 1300), L2(CUT, .15, .07), RV(.3, 5, .85, .5), DL(.12, 6, .4), HiPass=60, SubLevel=.3, UFollow=.5))
add(3, 0, 'Prism Veil', S(U(12, .24, .9, stack=7, lev=.7), F(POLY12, 4500, .12), A(450, 1200, .95, 1100), CH(.35, POLYHEX), L2(CUT, .2, .11), L3(STK, .3, .06), RV(.3, 4, .75, .6), HiPass=170))
add(3, 0, 'Tape Memories', S(U(7, .3, .8), F(LAD12, 2100, .1, drive=.4), A(220, 1200, .9, 1000), V(.2), DI(.45, .35, TAPE, .5), L2(1, .09, .45), L3(VOL, .12, .23), RV(.24, 3.2), HiPass=120, Drift=.9, NoiseLevel=.015))
add(3, 1, 'Gated Heaven', S(U(11, .36, .9, sep=.4), F(POLY12, 6500, .08), A(1, 300, .9, 90), SQ(3, 16, 55), L2(CUT, .2, sync=1), DL(.16, 3), RV(.3, 4, .75, .65), HiPass=150), '0! . 0 0 . 0! 0 . 0! 0 . 0 0! . 0 0')
add(3, 1, 'Breathing Saws', S(U(9, .32, .9), F(POLY24, 3600, .12), A(120, 900, 1, 500), SQ(0, 4, 100), L2(VOL, -.7, sync=6, wave=2), L3(CUT, .25, sync=1), CH(.3, SOLANA), RV(.26, 3.5), HiPass=130), '0 0 0 0')
add(3, 1, 'Tidal Gate', S(U(9, .3, .85), O2(SAW, .28, 3, 5, .32), F(LAD12, 2400, .2), A(8, 400, .85, 160), SQ(2, 12, 75), L2(CUT, .4, sync=2, wave=1), RV(.3, 4, .75, .6), DL(.14, 4), HiPass=140), '0! 0- 0 0! . 0 0! 0- 0 0! 0 .')
add(3, 1, 'Polar Pulse', S(U(16, .28, .9, lev=.7), F(POLY24, 2600, .2, .12, 300, .3), A(20, 500, .8, 240), SQ(1, 8, 70), CH(.35, JUNE2), L2(PAN, .3, sync=3), RV(.32, 4.5, .8, .6), HiPass=150), '0! 0 . 0! 0- . 0! 0')

# ---------------------------------------------------------------- bass
add(0, 0, 'Saw Foundation', S(U(5, .14, .5, .5), F(LAD24, 620, .18, .28, 420, .3, drive=.4), A(2, 700, .8, 130), MONO, V(.35), DI(.2, .25, TAPE), SubLevel=.45))
add(0, 0, 'Widescreen Low', S(U(9, .26, .75, 1, sep=.4), F(LAD12, 1500, .12, .14, 700, .4, drive=.3), A(3, 900, .85, 170), LEG, V(.3), CH(.15, SPACED), SubLevel=.5, UFollow=.55, Glide=25))
add(0, 0, 'Reese Royale', S(U(3, .34, .95, .6, shape=1), O2(SAW, .45, 2, 2, .3), F(LAD24, 900, .12, drive=.45), A(5, 900, 1, 180), LEG, DI(.25, .3, TAPE, .7), dict(PhMix=.28, PhRate=.1, PhDepth=.6), L2(CUT, .12, .16), SubLevel=.4, Glide=45))
add(0, 0, 'Rubber Saws', S(U(5, .1, .45, .3), F(POLY24, 380, .42, .36, 260, .08, drive=.35), A(1, 420, .35, 110), MONO, V(.45), SubLevel=.35))
add(0, 0, 'Midnight Motor', S(U(5, .18, .6, .6), F(LAD24, 1000, .3, drive=.4), A(2, 900, 1, 130), LEG, L2(CUT, .42, sync=8, wave=2), DI(.2, .3, TUBE, .7), SubLevel=.4))
add(0, 0, 'Velvet Hammer', S(U(7, .1, .5, .4), F(LAD24, 420, .15, .42, 190, .12, drive=.5), A(0, 520, .55, 120), MONO, V(.4), dict(CMix=.6, CPush=2, COut=3, CLow=160, C1Thr=-22, C1Ratio=8, C1Att=4, C1Rel=90), SubLevel=.4, UPhase=.9))
add(0, 0, 'Low Tide', S(U(5, .16, .6, .4), O2(TRI, .5, 2), F(LAD24, 420, .08, .06, 900, .4), A(14, 1200, .9, 260), LEG, V(.25), SubLevel=.3, Glide=90))
add(0, 0, 'Future Floor', S(U(11, .3, .85, 1, lev=.6), O2(SIN, .6, 2), F(STLP, 2600, .15, .1, 500, .5), A(4, 900, .9, 180), DI(.25, .3, OVER, .6), L2(CUT, .3, sync=7), dict(CMix=.35, CPush=3, COut=2), UFollow=.5))
add(0, 0, 'Steel Girder', S(U(5, .2, .65, .5), O2(PUL, .35, 2, 1, O2PW=28), F(GRIT, 900, .25, .2, 350, .3, drive=.5), A(1, 700, .85, 120), MONO, V(.35), DI(.45, .4, DIODE, .6), SubLevel=.5))
add(0, 0, 'Analog Thunder', S(U(3, .12, .6, .4), dict(O1Oct=1), O2(SAW, .5, 2, 3, .16), O3(PUL, .3, 2, O3PW=40), F(LAD24, 520, .2, .26, 600, .25, drive=.65), A(2, 1100, .75, 180), MONO, V(.35), DI(.2, .25, TUBE, .7), Drift=.35))
add(0, 0, 'Neon Undertow', S(U(7, .22, .7, .8), F(LAD12, 1300, .18, .1, 600, .4), A(4, 900, .9, 200), LEG, dict(PhMix=.4, PhRate=.2, PhDepth=.7, PhFeed=.5), CH(.15, JUNE1), SubLevel=.45, Glide=35))
add(0, 0, 'Fifth Gear', S(U(8, .14, .7, .6, stack=4, lev=.7), F(LAD24, 800, .18, .24, 380, .25, drive=.5), A(1, 700, .75, 130), MONO, V(.35), DI(.3, .3, OVER, .6), SubLevel=.4))
add(0, 0, 'Buzzing Hive', S(U(7, .3, .8, .7, shape=3), F(POLYBP, 900, .3, .2, 500, .35, drive=.4), A(2, 800, .85, 130), MONO, DI(.25, .35, ZIG, .55), L2(CUT, .18, 5.5), SubLevel=.55, O2Wave=0, O2Level=.3))
add(0, 0, 'Slow Magma', S(U(7, .28, .8, .7), F(LAD24, 420, .28, drive=.6), A(60, 1200, 1, 420), LEG, DI(.35, .35, FOLD, .5), L2(CUT, .3, .13, wave=1), L3(DRV, .3, .21), SubLevel=.45, Glide=70))
add(0, 0, 'Club Engine', S(U(5, .12, .55, .5), O2(PUL, .35, 2, O2PW=25), F(LAD24, 480, .24, .34, 150, .05, drive=.45), A(0, 300, .2, 90), MONO, V(.4), DI(.15, .3, TAPE), dict(CMix=.5, CPush=2, COut=2, C1Ratio=4, C2Ratio=4, C3Ratio=4), SubLevel=.4))
add(0, 0, 'Octave Rider', S(U(6, .16, .7, .6, stack=1, lev=.7), F(POLY24, 900, .2, .26, 300, .2, drive=.35), A(1, 600, .7, 120), MONO, V(.35), CH(.12, SPACED), SubLevel=.35))
add(0, 1, 'Supersaw Roller', S(U(7, .18, .65, .7), F(LAD24, 520, .22, .3, 130, .1, drive=.4), A(0, 260, .6, 70), MONO, SQ(3, 16, 62), DI(.15, .25, TAPE), SubLevel=.4, L2To=CUT, L2Amt=.12, L2Sync=2), '. 0 0 0! . 0 0 0! . 0 0 0! . 0 12- 0')
add(0, 1, 'Trance Bassline', S(U(5, .16, .6, .6), O2(SAW, .4, 2, 2, .2), F(POLY24, 620, .25, .32, 170, .1), A(0, 300, .5, 80), MONO, SQ(3, 16, 68), SubLevel=.35, ChMix=.1, ChType=JUNE1), '. . 0! . . . 0! 0- . . 0! . . 0- 0! .')
add(0, 1, 'Motorway Arp', S(U(5, .18, .6, .7), F(LAD24, 780, .3, .24, 180, .15, drive=.35), A(0, 300, .5, 80), MONO, SQ(3, 16, 60), CH(.2, JUNE2), L2(CUT, .25, sync=1, wave=1), SubLevel=.3, DlMix=.08), '0! 0 12 0 7! 0 12 0- 0! 0 12 0 10! 7 5 3')
add(0, 1, 'Saw Stomp', S(U(7, .2, .7, .6), O2(PUL, .3, 2, O2PW=30), F(GRIT, 700, .25, .26, 200, .2, drive=.5), A(0, 350, .7, 90), MONO, SQ(1, 8, 75, 8), DI(.35, .35, OVER, .6), dict(CMix=.4, CPush=3, COut=2), SubLevel=.45), '0! 0 . 0! -2 . 3~ 0')

names = [n for _, _, n, *_ in N]; have = set(re.findall(r'^    \{\d, \d, "([^"]+)"', t, re.M)); clash = [n for n in names if n in have]; assert not clash, clash; assert len(N) == 60 == len(set(names)), len(N); assert all(len(n) < 32 for n in names)
from collections import Counter; assert Counter(c for c, *_ in N) == {0: 20, 1: 20, 3: 20}
def val(x): return ('%g' % x) + ('f' if isinstance(x, float) and x != int(x) else '')
lines = t.split('\n')
for c in (0, 1, 3):
    for q in (0, 1):
        last = max(i for i, l in enumerate(lines) if re.match(r'    \{%d, %d, "' % (c, q), l)); new = []
        for cc, qq, n, s, pat, order in N:
            if (cc, qq) != (c, q): continue
            if c == 0: s.setdefault('BassMono', 1)
            for k in s: assert re.search(r'\b%s\b' % k, open('engine/Params.h').read()), k
            new.append('    {%d, %d, "%s", {%s}, "%s", 0, 0, 0.0f%s},' % (c, q, n, ', '.join('{%s, %s}' % (k, val(v)) for k, v in s.items()), pat, ', "%s"' % order if order else ''))
        lines[last + 1:last + 1] = new
open(P, 'w', encoding='utf-8').write('\n'.join(lines)); print(len(N), 'super saw presets added')
