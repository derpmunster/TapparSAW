#!/usr/bin/env python3
"""Adds the 1.3 presets to engine/Presets.h: reworks 60 and appends 80. Run once; kept as a record."""
import re
P = 'engine/Presets.h'
comp = open('engine/Compressor.h').read()
NAMES = ['CPush','CMix','CLow','CHigh','CKnee','COut'] + [f'C{b}{n}' for b in (1,2,3) for n in ('Thr','Ratio','Att','Rel','Up','Gain')]
DEF = dict(zip(NAMES, [0,0,120,2500,6,0, -18,4,20,200,0,0, -18,4,10,120,0,0, -18,4,3,80,0,0]))
STYLE = {m[0]: dict(zip(NAMES, [float(x.strip().rstrip('f')) for x in m[1].split(',')])) for m in re.findall(r'\{"([A-Z][a-z ]+)",\s*\{([^}]*)\}\}', comp)}
def C(style, mix=1): d = {k: v for k, v in STYLE[style].items() if v != DEF[k]}; d['CMix'] = mix; return d
def S(*d, **k): r = {}; [r.update(x) for x in d]; r.update(k); return r
def O2(w, oct, lev, v=1, **k): return S(dict(O2Wave=w, O2Oct=oct, O2Level=lev), dict(O2Voices=v) if v > 1 else {}, k)
def O3(w, oct, lev, v=1, **k): return S(dict(O3Wave=w, O3Oct=oct, O3Level=lev), dict(O3Voices=v) if v > 1 else {}, k)
def U(v, det, mix=.8, wid=.9, **k): return S(dict(O1Voices=v, O1Detune=det, O1Mix=mix, O1Width=wid), k)
def sep(a=0, b=0, c=0): return {k: v for k, v in (('O1Sep',a),('O2Sep',b),('O3Sep',c)) if v}
def A(a, d, s, r): return dict(AAtt=a, ADec=d, ASus=s, ARel=r)
def F(t, c, q=.15, e=.2, d=500, s=.3): return dict(FType=t, Cutoff=c, Reso=q, FEnv=e, FDec=d, FSus=s)
def RV(m, d=3, s=.6): return dict(RvMix=m, RvDecay=d, RvSize=s)
def DL(m, t=3, f=.4): return dict(DlMix=m, DlTime=t, DlFeed=f)
def DI(m, dr=.4, t=0): return dict(DistMix=m, DistDrive=dr, DistType=t)
def SQ(rate=3, steps=16, gate=60, swing=0): return dict(SeqOn=1, SeqRate=rate, SeqSteps=steps, SeqGate=gate, SeqSwing=swing)
BASS = dict(BassMono=1)
MONO = dict(VMode=1); LEG = dict(VMode=2)

REWORK = {  # name: (settings to add or change, effects order or None)
 # bass
 'Warehouse Reese': (S(O3(0,1,.45,3,O3Detune=.5), sep(.5), C('Tight bass')), None),
 'Slap House': (S(O3(1,2,.25,1,O3PW=30), C('Punch'), UPhase=1, UFollow=1), None),
 'Hoover Low': (S(O3(1,3,.3,3,O3Detune=.4), sep(0,0,.8), C('Glue')), None),
 'Electro Square': (S(O1Voices=5, UPhase=1, UFollow=.8), None),
 'Neuro Growl': (S(O3(0,2,.35,5,O3Detune=.45), sep(.6,0,1), C('Wall',.6)), 'CPDXER'),
 'Liquid Reese': (S(O1Voices=9, UDrift=.5, UFollow=.6, **sep(.7)), None),
 'Metal Drop': (S(O3(0,2,.4,5,O3Stack=3,O3Detune=.3), C('Wall',.7)), 'PCDERX'),
 'Speed Garage Warp': (S(O3(3,1,.5), C('Tight bass'), UPhase=1), None),
 'Rolling Sixteenths': (S(O1Voices=3, UPhase=1, UFollow=1, **C('Tight bass')), None),
 'Techno Rumble': (S(O3(3,1,.5), C('Glue')), 'RDPCEX'),
 'Tech Roller': (S(O3(1,1,.35,1,O3PW=35), C('Punch'), UPhase=1), None),
 'Reese Push': (S(O1Voices=9, UFollow=.7, **S(sep(.6), C('Glue'))), None),
 # synth
 'Rave Stab': (S(O1Voices=9, O1Stack=6, UPhase=.6, **S(O3(0,3,.3,5), C('Punch'))), None),
 'Hoover Classic': (S(O3(1,1,.4,3), sep(.7,0,.5), C('Glue')), None),
 'French Touch': (S(O3(0,3,.25,5), C('Punch')), 'XDPCER'),
 'Hyper Saw Chord': (S(O1Voices=11, **S(O3(0,3,.35,7,O3Detune=.4), sep(1,.6,1), C('Wall',.5))), None),
 'Soft Brass': (S(O1Voices=5, O1Shape=2, UDrift=.3, **O3(2,2,.3)), None),
 'Stab 91': (S(O1Voices=9, O1Stack=8, O1Detune=.25, UPhase=1), None),
 'Detroit Chord': (S(O1Voices=9, O1Stack=8, **sep(.5)), None),
 'Hyper Pop Wall': (S(O1Voices=16, **S(O3(0,4,.25,7), sep(1,1,1), C('Wall',.7))), None),
 'Festival Stack': (S(O1Voices=13, O1Stack=4, **S(O3(0,3,.35,7), sep(.8,0,1), C('Punch'))), None),
 'Fifth Stack': (S(O1Voices=9, O1Stack=3, **S(O3(0,1,.35,3), sep(.6))), None),
 'Rave Pattern': (S(O1Voices=9, O1Stack=6, UPhase=.7, **C('Punch')), None),
 'Future Bounce': (S(O3(0,3,.3,5), sep(.7,0,1), C('Wall',.5)), None),
 # lead
 'Stadium Lead': (S(O1Voices=9, O2Voices=5, **S(O3(0,1,.3,3), sep(.6,.8,0), C('Glue'))), None),
 'Future Rave': (S(O1Voices=9, **S(O3(0,3,.35,5), sep(.8,0,1), C('Punch'))), None),
 'Euro Anthem': (S(O1Voices=9, O1Stack=1, **S(O3(1,2,.3), C('Glue'))), None),
 'Big Room Saw': (S(O1Voices=11, **S(O3(0,1,.4,3), sep(.7), C('Wall',.4))), None),
 'Happy Hardcore': (S(O1Voices=9, UPhase=.5, **S(O3(0,3,.35,7,O3Detune=.45), C('Punch'))), None),
 'Classic Trance': (S(O1Voices=9, UDrift=.3, **S(O3(0,3,.25,5), sep(.5,0,1))), None),
 'Hands Up': (S(O1Voices=7, O1Stack=1, **S(O3(1,3,.25,1,O3PW=35), C('Glue'))), None),
 'Octave Lead': (S(O1Voices=9, O1Stack=2, **sep(.5)), None),
 'Raw Style': (S(O3(0,2,.4,5,O3Semi=7), C('Wall',.6)), 'PXDCER'),
 'Uplift Arp': (S(O1Voices=9, **S(O3(0,3,.3,5), sep(.8,0,1), C('Air',.6))), None),
 'Festival Riff': (S(O1Voices=11, **S(O3(0,1,.35,3), sep(.6), C('Punch'))), None),
 'Rave Riff': (S(O1Voices=9, O1Stack=6, UPhase=.5, **C('Punch')), None),
 # pad
 'Summer 1984': (S(UDrift=.6, **S(O3(1,3,.25,3,O3PW=40), sep(.6,0,1))), None),
 'Glass Horizon': (S(O3(3,4,.2,3), sep(.5,0,1), C('Air',.6)), None),
 'Sunrise Trance': (S(O1Voices=13, UDrift=.4, **S(O3(0,3,.3,9), sep(1,0,1), C('Glue'))), None),
 'Dark Drone': (S(O1Shape=3, UDrift=.8, **S(O3(0,0,.4,5,O3Detune=.6), sep(.8))), None),
 'Wide Analogue': (S(O1Voices=9, O1Shape=3, UDrift=.6, **sep(1,.7)), None),
 'String Machine': (S(O1Voices=9, O1Stack=1, UDrift=.4, **S(O3(0,3,.25,5), sep(.7,0,.7))), None),
 'Angel Choir': (S(O1Voices=9, UDrift=.5, **S(sep(.7), C('Air',.5))), None),
 'Dark Cinema': (S(O1Voices=11, **S(O3(0,1,.45,7), sep(.7,0,1), C('Glue'))), 'RDPCEX'),
 'Fifth Horizon': (S(O1Voices=11, O1Stack=3, UDrift=.4, **sep(.8)), None),
 'Trance Gate': (S(O1Voices=11, **S(O3(0,3,.25,7), sep(.9,0,1), C('Glue'))), None),
 'Sidechain Wash': (S(O1Voices=11, UDrift=.3, **S(sep(1), C('Wall',.5))), None),
 'Cinema Pulse': (S(O3(0,1,.4,5), sep(.5,0,.8), C('Punch')), None),
 # plucks
 'Trance Pluck': (S(O1Voices=9, **S(O3(0,3,.3,5), sep(.6,0,1))), None),
 'Big Saw Pluck': (S(O1Voices=13, UPhase=.4, **S(O3(0,3,.35,7), sep(.8,0,1), C('Punch'))), None),
 'Deep Chord Pluck': (S(O1Voices=9, O1Stack=8, **sep(.5)), None),
 'Progressive Pluck': (S(O1Voices=9, UFollow=.6, **S(O3(2,3,.35), C('Glue'))), None),
 'Future Pluck': (S(O1Voices=9, **S(O3(0,3,.3,5), sep(1,0,1), C('Wall',.4))), None),
 'Dream Pluck': (S(O3(3,4,.25,3), sep(.7,0,1)), 'DPCREX'),
 'Dark Pluck': (S(O1Voices=3, UPhase=1, **S(O3(1,1,.35,1,O3PW=30), C('Punch'))), None),
 'Hard Pluck': (S(O1Voices=5, UPhase=1, **S(O3(0,3,.3,3), C('Punch'))), None),
 'Brass Pluck': (S(O1Voices=5, O1Shape=2, **O3(0,3,.25,3)), None),
 'Trance Arp': (S(O1Voices=9, **S(O3(0,3,.3,5), sep(.7,0,1), C('Air',.5))), None),
 'Dream Arp': (S(UDrift=.4, **S(O3(3,4,.25,3), sep(.6,0,1))), None),
 'Future Skip': (S(O1Voices=9, **S(O3(0,3,.3,5), sep(.8,0,1), C('Wall',.4))), None),
}

N = []  # category, sequence, name, settings, pattern, wave, morph, order
def add(c, name, *d, pat=None, wave=0, morph=0, order=None, **k): N.append((c, 1 if pat else 0, name, S(*d, **k), pat or '', wave, morph, order))
# ---- bass
add(0,'Titan Reese',BASS,LEG,U(9,.45,.7,.6,UFollow=.7,UDrift=.4),O2(0,1,.5,3),O3(3,1,.7),sep(.8),F(4,620,.15,.1),A(4,600,1,140),DI(.35),C('Tight bass'),Glide=60)
add(0,'Locked Punch',BASS,MONO,U(3,.18,.5,.2,UPhase=1,UFollow=1),O3(3,1,.6),F(4,260,.25,.5,140,.05),A(1,320,.45,70),DI(.25),C('Punch'))
add(0,'Three Floor Sub',BASS,LEG,O2(3,1,.7),O3(2,2,.35),O1Level=.15,**S(F(1,700,.05,.05),A(3,500,1,120),DI(.3,.25),C('Glue')))
add(0,'Power Fifth Bass',BASS,MONO,U(7,.2,.6,.3,O1Stack=4,UPhase=1),F(4,420,.2,.4,220,.15),A(1,500,.7,90),DI(.45,.45),C('Punch'),SubLevel=.5)
add(0,'Crushed Hall',BASS,MONO,U(5,.3,.6,.4),O3(3,1,.6),F(4,500,.2,.3,200,.1),A(1,350,.3,160),RV(.45,1.4,.4),DI(.7,.5),C('Tight bass'),order='RDPCEX')
add(0,'Twin Pulse Grind',BASS,MONO,O2(1,2,.7,3,O2PW=28,O2Detune=.3),O3(1,1,.7,1,O3PW=40),O1Level=.3,O1Voices=3,**S(F(5,650,.45,.35,180,.1),A(1,400,.6,80),DI(.5,.5,1),C('Punch')))
add(0,'Widescreen Wobble',BASS,LEG,U(7,.5,.7,.7),O2(0,1,.5),O3(0,3,.25,5),sep(.7,0,1),F(6,600,.4,0),A(2,500,1,120),DI(.4,.4),C('Wall',.6),LWave=1,LSync=8,LFilter=.5)
add(0,'Minor Stab Bass',BASS,MONO,U(9,.15,.7,.5,O1Stack=6,UPhase=1),O3(3,0,.8),F(0,700,.2,.45,160,0),A(1,260,0,120),DI(.3),C('Punch'))
add(0,'Drifting Dub',BASS,LEG,U(5,.35,.6,.4,O1Shape=3,UDrift=.9),O3(3,1,.8),F(4,330,.15,.1,400,.2),A(6,700,.9,220),DL(.2,3,.45),RV(.15,2),Glide=90)
add(0,'Knuckle',BASS,MONO,U(1,0,0,0,UPhase=1),O2(1,2,.5,1,O2PW=25),O3(3,0,.7),F(5,300,.5,.6,90,0),A(1,220,.15,60),DI(.6,.5,1),C('Punch'),PEnv=5)
add(0,'Octave Monster',BASS,MONO,U(9,.3,.6,.5,O1Stack=2,UFollow=.5),O3(0,0,.5),sep(.4),F(4,900,.15,.25,260,.25),A(1,500,.8,100),DI(.5,.45),C('Wall',.5))
add(0,'Seven Step Acid',BASS,LEG,U(1,0,0,0),O3(1,2,.35),F(6,380,.82,.42,190,0),A(1,400,.8,60),DI(.5,.45),C('Punch'),SQ(3,7,70),Glide=30,pat='0! 0 12 0~ 3! -2~ 7')
add(0,'Massive Roller',BASS,MONO,U(5,.2,.5,.3,UPhase=1,UFollow=1),O3(3,1,.6),F(4,280,.25,.42,130,0),A(1,200,.4,50),DI(.3),C('Tight bass'),SQ(3,16,55),pat='. 0 0 0! . 0 0 0! . 0 0 3! . 0 0 -2!')
add(0,'Twelve Bar Grind',BASS,MONO,U(7,.3,.6,.5),O2(1,1,.5),O3(0,2,.3,3),F(4,520,.3,.35,170,.1),A(1,300,.5,70),DI(.45),C('Punch'),SQ(3,12,60),pat='0! . 0 0 12! . 0 3 . 5! 3 0')
add(0,'Rumble Temple',BASS,MONO,O3(3,1,.8),O1Level=.35,O1Voices=3,O1Detune=.2,**S(F(4,200,.2,.3,120,0),A(1,180,0,120),RV(.5,1.6,.5),DI(.6,.45),C('Tight bass'),SQ(3,16,50),pat='0! . 0- 0- 0! . 0- 0- 0! . 0- 0- 0! . 0- 3-',order='RDPCEX'))
add(0,'Garage Triplets',BASS,MONO,O2(3,2,.7),O3(1,2,.4,3,O3PW=30,O3Detune=.2),O1Level=0,**S(F(1,1200,.15,.3,120,.1),A(1,260,.3,80),C('Glue'),SQ(4,12,55,0),pat='0! . 0 . 7 0 . 0! . 10 7 .'))
# ---- synth
add(1,'One Finger Rave',U(13,.35,.9,1,O1Stack=6),O3(0,3,.3,7),sep(.6,0,1),F(0,5200,.15,.2,350,.3),A(1,450,.35,160),C('Punch'),RV(.2,1.8),HiPass=120)
add(1,'Major Skyline',U(13,.35,.9,1,O1Stack=5),O2(0,3,.35,7),O3(0,1,.35,3),sep(1,.8,0),F(0,7000,.1,.1),A(6,700,.8,350),C('Glue'),RV(.3,3),HiPass=110)
add(1,'Neo Soul Seven',U(8,.12,.6,.8,O1Stack=8,UDrift=.4),O3(3,3,.35),F(1,1900,.1,.2,400,.3),A(3,900,.5,260),O1Wave=2,ChMix=.35,**RV(.2,1.8))
add(1,'Triple Brass',U(5,.3,.7,.7,O1Shape=2,UDrift=.3),O2(0,2,.5,3),O3(0,1,.45,3),sep(.5,0,.6),F(0,900,.12,.45,600,.45),A(30,700,.85,220),C('Glue'),FAtt=60,RvMix=.18)
add(1,'Wide Wide Comp',U(7,.4,.8,1),O2(1,2,.4,5,O2PW=35),O3(0,3,.25,5),sep(1,1,1),F(8,4500,.2,.2,220,.2),A(1,350,.4,120),C('Wall',.6),HiPass=150)
add(1,'Suspended Stab',U(13,.25,.9,.9,O1Stack=7,UPhase=.5),F(0,2600,.2,.4,220,.05),A(1,380,.1,240),C('Punch'),DL(.3,3,.5),RV(.25,2.2),HiPass=130)
add(1,'Reverb Crusher',U(9,.3,.8,1),O3(1,3,.3,3),sep(.5,0,1),F(0,3800,.1,.2,300,.2),A(1,300,.2,200),RV(.5,2.5,.7),DI(.5,.35),C('Wall',.5),HiPass=160,order='ERDPCX')
add(1,'Organ Cathedral',O2(4,3,.5,3,O2Detune=.1),O3(3,1,.6),sep(0,1),F(8,6000,.05,0),A(4,300,1,160),C('Glue'),RV(.45,5,.9),O1Wave=3,O1Detune=.06,O1Mix=.4,wave=1)
add(1,'Phase Locked Keys',U(5,.14,.6,.7,UPhase=1,UFollow=.5),O2(1,3,.25,1,O2PW=22),O3(3,2,.5),F(1,2400,.1,.35,320,.15),A(1,900,.3,180),C('Glue'),ChMix=.25,VelFilter=.5)
add(1,'Stacked Vowels',U(9,.3,.8,.9),O3(0,3,.3,5),sep(.8,0,1),F(8,5000,.1,0),A(8,600,.9,220),C('Air',.6),RV(.25,2.5),MMode=2,MAmount=.75,MSpeed=.7,morph=2)
add(1,'Power Grid',U(13,.2,.8,.9,O1Stack=4,UPhase=.4),O2(1,1,.5,3),O3(0,3,.3,5,O3Stack=3),F(5,2600,.2,.3,260,.3),A(1,500,.7,120),DI(.4,.4),C('Wall',.5),HiPass=90)
add(1,'Chord Machine',U(13,.3,.9,1,O1Stack=6,UPhase=.4),O3(0,3,.25,5),sep(.5,0,1),F(0,3400,.2,.3,180,.1),A(1,260,.2,110),C('Punch'),DL(.25,3,.4),RV(.2,2),SQ(3,16,50),HiPass=130,pat='0! . . 0 . . 0! . . 0 . 3! . 0 -2! .')
add(1,'Five Against Four',U(9,.25,.8,.9,O1Stack=7),O2(1,3,.25),sep(.6),F(8,3000,.2,.3,160,.1),A(1,240,.15,140),C('Glue'),DL(.3,2,.45),RV(.2,2),SQ(3,5,55),HiPass=140,pat='0! 7 0 12 5')
add(1,'Parallel Majors',U(13,.2,.9,.8,O1Stack=5),F(0,1500,.2,.4,220,0),A(1,400,0,300),DL(.35,3,.55),RV(.35,3.5),C('Glue'),SQ(3,16,45),HiPass=150,pat='0! . . 3 . . . 5! . . 3 . . -2 . .')
add(1,'House Minor Seven',U(8,.12,.6,.7,O1Stack=8),O3(3,3,.3),F(1,2200,.15,.35,200,.1),A(1,500,.15,160),C('Punch'),RV(.22,1.8),SQ(3,16,55,15),O1Wave=2,HiPass=120,pat='0! . . 0 . . 0 . . 0! . . 0 . 0 .')
add(1,'Laser Choir Steps',U(9,.3,.8,1),O3(0,3,.3,7),sep(1,0,1),F(8,5500,.1,0),A(2,300,.9,120),C('Air',.6),RV(.3,3),SQ(2,12,70),MMode=2,MAmount=.7,HiPass=160,morph=7,pat='0! 0 7 12! 7 3 0! 0 5 10! 7 3')
# ---- lead
add(2,'Colossus',U(16,.42,.9,1),O2(0,3,.45,9),O3(0,1,.4,5),sep(1,1,.6),F(0,11000,.1,.05),A(2,600,.95,260),C('Wall',.5),DL(.2,3,.4),RV(.25,3),HiPass=130)
add(2,'Three Headed Saw',U(7,.35,.8,.9),O2(0,2,.6,7,O2Semi=7),O3(0,3,.45,7),sep(.6,.8,1),F(0,9000,.12,.1),A(2,600,.9,240),C('Glue'),DL(.25,3,.45),RV(.22,2.8),HiPass=140)
add(2,'Left Right Hero',U(5,.3,.7,.7),O2(1,2,.5,1,O2PW=35),O3(0,3,.35),F(4,5200,.2,.2),A(3,600,.9,200),C('Glue'),LEG,DL(.25,3,.4),Glide=40,O1Pan=0,O2Pan=-.7,O3Pan=.7)
add(2,'Solid Gold',U(9,.2,.7,.6,O1Shape=2,UPhase=.6),O3(1,3,.3,3,O3PW=30),F(0,7000,.15,.15),A(1,500,.9,180),C('Punch'),LEG,DL(.22,3,.4),RV(.15,2),Glide=30)
add(2,'Minor Mode Lead',U(13,.3,.85,1,O1Stack=6),O3(0,3,.3,5),sep(.7,0,1),F(0,8000,.1,.1),A(2,600,.85,260),C('Punch'),RV(.3,3),DL(.2,3,.4),HiPass=150)
add(2,'Swarm',U(16,.7,1,1,O1Shape=3,UDrift=1),O2(0,3,.4,9,O2Shape=3,O2Detune=.6),O3(0,2,.3,9,O3Shape=3,O3Detune=.6),sep(1,1,1),F(0,7500,.1,.1),A(15,600,1,300),C('Glue'),RV(.3,3.5),HiPass=160)
add(2,'Squeezed Screech',U(3,.2,.5,.5),O2(1,3,.5,3,O2PW=20),O3(0,2,.5,5,O3Semi=7),F(7,900,.55,.2),A(1,500,1,90),LEG,DI(.8,.6,1),C('Wall',.8),Glide=45,PhMix=.3,order='PXDCER')
add(2,'Silk Triangle',O2(3,3,.3),O3(2,2,.5),sep(.8,0,1),F(1,3500,.1,.05),A(14,600,1,260),LEG,C('Smooth highs'),DL(.3,3,.45),RV(.3,3),O1Wave=2,O1Voices=5,O1Detune=.2,O1Mix=.6,Glide=70,LPitch=8,LRate=5.2)
add(2,'Octave Cannon',U(11,.35,.85,.95,O1Stack=2,UPhase=.4),O3(1,2,.35,3),sep(.5),F(0,9500,.1,.1,300,.4),A(1,500,.9,180),C('Punch'),DI(.2,.3),DL(.2,3,.4),HiPass=110)
add(2,'Stereo Whistle',O2(3,3,.5),O3(2,3,.4),sep(0,1,1),F(1,5000,.1,0),A(8,400,1,160),LEG,C('Glue'),DL(.3,3,.4),RV(.25,2.5),O1Level=0,Glide=60,PEnv=-3,FDec=60,FSus=0,LPitch=10,LRate=5.5)
add(2,'Echo Into Fire',U(7,.3,.7,.8),O3(0,3,.35,3),F(4,4200,.25,.25),A(1,500,.8,160),LEG,DL(.45,3,.6),RV(.2,2),DI(.6,.45),C('Punch'),Glide=35,HiPass=120,order='ERDPCX')
add(2,'Mainroom Sevens',U(11,.38,.85,1),O2(0,3,.35,5),O3(0,1,.35,3),sep(.8,1,0),F(0,9000,.1,.1),A(1,300,.8,120),C('Punch'),DL(.22,3,.4),RV(.22,2.6),SQ(3,14,70),HiPass=130,pat='0! 0 7 0 3! 0 7 0! 10 7 5! 3 0 -2')
add(2,'Chord Runner',U(13,.3,.85,1,O1Stack=6),O3(0,3,.25,5),sep(.5,0,1),F(0,7500,.12,.15,200,.3),A(1,260,.6,120),C('Punch'),RV(.25,2.5),SQ(3,16,60),HiPass=150,pat='0! . 0 0 . 0! . 3 3! . 3 -2 . -2! . 5')
add(2,'Nine Lives',U(7,.3,.7,.8,UPhase=.5),O2(1,3,.3,1,O2PW=30),O3(0,2,.35,5),F(4,4800,.3,.3,150,.2),A(1,260,.5,90),C('Glue'),DL(.3,2,.45),SQ(3,9,60),HiPass=120,pat='0! 3 7 12! 7 3 10! 7 5')
add(2,'Hyper Triplets',U(11,.4,.9,1),O3(0,3,.4,7),sep(1,0,1),F(0,10000,.1,.1),A(1,240,.7,100),C('Wall',.5),RV(.22,2.4),SQ(4,12,60),HiPass=150,pat='0! 7 12 3! 10 15 -2! 5 10 0! 7 12')
add(2,'Gliding Giant',U(9,.35,.8,.9),O2(0,1,.4,3),O3(0,3,.3,5),sep(.7,0,1),F(0,7000,.15,.1),A(1,400,.95,140),LEG,C('Glue'),DL(.25,3,.45),RV(.22,2.5),SQ(1,8,90),HiPass=110,pat='0! 12~ 10 7~ 5! 3~ 0 -2~')
# ---- pad
add(3,'Infinite Wall',U(16,.45,.95,1,UDrift=.5),O2(0,3,.35,9),O3(0,1,.4,9),sep(1,1,1),F(0,4200,.08,.05),A(350,900,1,1400),C('Glue'),RV(.45,6,.8),HiPass=110)
add(3,'Breathing Giant',U(13,.4,.9,1,O1Shape=3,UDrift=.8),O3(1,2,.35,5),sep(.8,0,1),F(0,1800,.12,.1),A(500,900,1,1600),C('Wall',.5),RV(.4,5),LFilter=.12,LRate=.12,HiPass=90)
add(3,'Suspended Sky',U(13,.3,.9,1,O1Stack=7,UDrift=.5),O3(3,4,.2,3),sep(1,0,1),F(1,3800,.05,0),A(600,900,1,1800),C('Air',.6),RV(.55,7,.9),HiPass=170)
add(3,'Minor Nebula',U(12,.35,.9,1,O1Stack=8,UDrift=.6),O2(2,3,.3,3),sep(.9,1),F(0,1900,.12,.1),A(700,900,1,2000),C('Glue'),RV(.5,6,.85),PhMix=.3,PhRate=.08,HiPass=130)
add(3,'Tape Cathedral',U(9,.35,.8,.9,UDrift=.9),O3(0,1,.35,5),sep(.7,0,.8),F(5,2200,.08,0),A(300,900,1,1500),RV(.6,6,.9),DI(.35,.25),C('Glue'),Drift=.6,HiPass=100,order='RDPCEX')
add(3,'Three Choirs',U(9,.35,.85,1,UDrift=.5),O2(1,3,.25,5,O2PW=40),O3(0,1,.35,5),sep(1,1,1),F(8,6000,.05,0),A(260,900,1,1300),C('Air',.5),RV(.45,5,.8),MMode=2,MAmount=.8,MSpeed=.4,HiPass=140,morph=7)
add(3,'Octave Aurora',U(13,.4,.9,1,O1Stack=2,UDrift=.4),O3(3,4,.22,5),sep(.8,0,1),F(1,5200,.05,0),A(450,900,1,1700),C('Air',.6),RV(.5,6,.85),ChMix=.3,HiPass=150)
add(3,'Velvet Fog',U(9,.3,.8,.9,O1Shape=1,UDrift=.6),O2(2,2,.5),O3(3,1,.4),sep(.9,.6),F(1,1100,.05,0),A(400,900,1,1400),C('Smooth highs'),RV(.4,5),HiPass=70)
add(3,'Glass Cathedral',O2(4,3,.4,5,O2Detune=.15),O3(3,4,.2,3),sep(1,1,1),F(8,7000,.05,0),A(200,900,1,1800),C('Air',.5),RV(.6,8,.95),O1Wave=3,O1Voices=7,O1Detune=.2,UDrift=.5,HiPass=200,wave=8)
add(3,'Slow Machine',U(11,.4,.9,1),O2(1,2,.35,3),O3(0,1,.35,5),sep(.7,0,1),F(0,900,.25,0),A(300,900,1,1200),C('Glue'),RV(.35,4),LSync=2,LFilter=.35,HiPass=80)
add(3,'Pressure Front',U(13,.5,.9,1),O3(0,0,.5,7),sep(.6,0,1),F(4,1300,.15,0),A(800,900,1,1800),RV(.45,6,.9),DI(.4,.35),C('Wall',.7),HiPass=45,order='RXDPCE')
add(3,'Seven Gates',U(13,.4,.9,1,UDrift=.3),O3(0,3,.3,7),sep(1,0,1),F(0,5000,.08,0),A(3,600,1,120),C('Glue'),RV(.4,4),DL(.2,3,.4),SQ(3,7,55),HiPass=140,pat='0! 0 . 0! . 0 .')
add(3,'Chord Tide',U(13,.3,.9,1,O1Stack=6,UDrift=.4),sep(.8),F(0,2400,.12,.1),A(60,700,1,500),C('Glue'),RV(.5,5,.8),SQ(0,4,95),HiPass=130,pat='0 3 -2 5')
add(3,'Pumping Aurora',U(13,.45,.95,1),O2(0,3,.3,7),O3(0,1,.3,5),sep(1,1,1),F(0,6500,.08,0),A(90,500,1,160),C('Wall',.5),RV(.35,3.5),SQ(0,4,92),HiPass=130,pat='0 0 0 0')
add(3,'Morse Choir',U(9,.35,.85,1),O3(0,3,.25,5),sep(.9,0,1),F(8,6000,.05,0),A(4,400,1,140),C('Air',.5),RV(.45,4.5),DL(.25,3,.5),SQ(3,16,50),MMode=2,MAmount=.75,HiPass=180,morph=7,pat='0! . 0 0- . 0! . 0- 0! 0 . 0- . 0! 0- .')
add(3,'Glacier Steps',U(9,.25,.8,1,O1Stack=3,UDrift=.5),O3(3,4,.25,3),sep(.8,0,1),F(1,4200,.05,0),A(20,900,.7,700),C('Air',.5),RV(.6,7,.9),SQ(1,6,90),HiPass=170,pat='0! 7 12 10 7 3')
# ---- plucks
add(4,'Prism Pluck',U(9,.32,.85,1),O2(0,3,.35,5),O3(3,4,.3),sep(.7,1,1),F(0,1500,.15,.55,220,0),A(1,380,0,320),C('Glue'),DL(.28,3,.45),RV(.28,2.5),HiPass=150)
add(4,'Minor Drop',U(13,.28,.9,1,O1Stack=6,UPhase=.4),O3(0,3,.25,5),sep(.5,0,1),F(0,1300,.2,.55,200,0),A(1,420,0,300),C('Punch'),DL(.28,3,.45),RV(.28,2.6),HiPass=140)
add(4,'Exact Pluck',U(3,.12,.5,.4,UPhase=1),O3(1,3,.3,1,O3PW=25),F(0,800,.2,.6,130,0),A(1,240,0,160),C('Punch'),DL(.2,3,.35),HiPass=110)
add(4,'Wide Mallet',O2(3,3,.5),O3(2,4,.25),sep(0,1,1),F(1,3000,.05,.3,120,0),A(1,420,0,320),C('Glue'),RV(.28,2.2),O1Wave=3,O1Voices=3,O1Detune=.08,HiPass=100,wave=6)
add(4,'Seventh Heaven Pluck',U(12,.2,.85,.9,O1Stack=8),O3(3,4,.2),sep(.6),F(1,1200,.15,.5,260,0),A(1,600,0,420),C('Glue'),DL(.32,3,.5),RV(.35,3),HiPass=150)
add(4,'Drifting Harp',O2(2,3,.35),O3(3,2,.5),sep(.8,1),F(1,2600,.08,.35,400,0),A(1,1100,0,700),C('Air',.5),RV(.4,3.8),O1Wave=2,O1Voices=5,O1Detune=.18,O1Mix=.6,UDrift=.8,HiPass=100)
add(4,'Squashed Echo',U(7,.3,.8,.9),O3(0,3,.3,3),F(0,1700,.2,.5,160,0),A(1,260,0,200),DL(.5,3,.65),RV(.2,2),C('Wall',.8),HiPass=160,order='DPCERX')
add(4,'Detuned Toybox',O2(3,4,.35,3,O2Detune=.3),O3(4,3,.3),sep(1,1),F(8,5000,.05,.2,100,0),A(1,500,0,450),C('Air',.5),RV(.35,3),O1Wave=3,O1Voices=5,O1Detune=.25,O1Mix=.6,HiPass=180,wave=4)
add(4,'Stadium Pluck',U(16,.42,.9,1,UPhase=.3),O2(0,3,.4,9),O3(0,1,.35,5),sep(1,1,0),F(0,1900,.12,.5,260,.05),A(1,460,.05,340),C('Wall',.5),DL(.25,3,.4),RV(.28,2.6),HiPass=120)
add(4,'Left Hand Right Hand',O2(1,2,.5,1,O2PW=30),O3(1,3,.4,1,O3PW=20),F(5,1100,.3,.5,150,0),A(1,280,0,200),C('Glue'),DL(.25,2,.4),O1Level=0,O2Pan=-.8,O3Pan=.8,HiPass=130)
add(4,'Power Plucker',U(9,.22,.8,.8,O1Stack=4,UPhase=.7),O3(0,0,.3),F(4,900,.25,.55,170,0),A(1,300,0,180),DI(.35),C('Punch'),DL(.2,3,.4),HiPass=80)
add(4,'Eleven Steps Out',U(7,.28,.8,.9),O3(3,4,.3),sep(.6,0,1),F(0,1400,.18,.5,170,0),A(1,300,0,260),C('Glue'),DL(.3,3,.5),RV(.28,2.6),SQ(3,11,50),HiPass=150,pat='0! 7 12 3 10! 7 15 12 5! 3 7')
add(4,'Chord Droplets',U(13,.2,.9,.9,O1Stack=7),O3(3,4,.2),sep(.6),F(1,1500,.15,.5,180,0),A(1,380,0,360),C('Air',.5),DL(.35,3,.55),RV(.35,3),SQ(3,16,45),HiPass=170,pat='0! . . 5 . . 0 . . 7! . . 3 . . .')
add(4,'Trance Engine',U(11,.38,.9,1),O2(0,3,.35,7),O3(0,1,.3,3),sep(.8,1,0),F(0,1800,.15,.45,190,0),A(1,280,0,220),C('Punch'),DL(.28,3,.45),RV(.3,2.8),SQ(3,16,55),HiPass=140,pat='0! 12 7 12 3! 12 7 12 -2! 10 5 10 0! 12 7 15')
add(4,'Six Eight Bells',O2(3,4,.4),O3(3,3,.35),sep(1,1,1),F(8,6000,.05,.1,100,0),A(1,800,0,700),C('Air',.5),DL(.25,1,.45),RV(.4,3.5),SQ(2,6,60),O1Wave=3,O1Voices=3,O1Detune=.08,HiPass=180,wave=4,pat='0! 7 12 15 12 7')
add(4,'Shuffle Print',U(5,.15,.6,.7,UPhase=1),O3(1,2,.4,1,O3PW=25),F(5,950,.35,.5,120,0),A(1,220,0,140),C('Punch'),DL(.22,3,.4),SQ(3,10,50,30),HiPass=120,pat='0! 0 3 . 7! . 10 7 3 .')

t = open(P).read(); lines = t.split('\n')
def fmt(v): s = f'{v:g}'; return s + 'f' if '.' in s else s
def parse(l):
    m = re.match(r'    \{(\d), (\d), "([^"]+)", \{(.*?)\}, "([^"]*)", (\d+), (\d+), (-?[\d.]+)f?(?:, "(\w+)")?\},?$', l)
    return [int(m[1]), int(m[2]), m[3], {k: float(v.rstrip('f')) for k, v in re.findall(r'\{(\w+), ([^}]+)\}', m[4])}, m[5], int(m[6]), int(m[7]), float(m[8]), m[9]]
def line(c, q, n, d, pat, w, mo, trim, order): return f'    {{{c}, {q}, "{n}", {{' + ', '.join(f'{{{k}, {fmt(v)}}}' for k, v in d.items()) + f'}}, "{pat}", {w}, {mo}, {trim:.1f}f' + (f', "{order}"' if order else '') + '},'
idx = [i for i, l in enumerate(lines) if re.match(r'    \{\d, \d, "', l)]
all_ = [parse(lines[i]) for i in idx]; seen = set()
for p in all_:
    if p[2] in REWORK: d, o = REWORK[p[2]]; p[3].update(d); p[8] = o; seen.add(p[2])
assert seen == set(REWORK), set(REWORK) - seen; assert len(REWORK) == 60 and len(N) == 80, (len(REWORK), len(N))
assert len({p[2] for p in all_} | {n[2] for n in N}) == len(all_) + 80
for n in N: assert len(n[2]) < 32 and (not n[4] or len(n[4].split()) == int(n[3]['SeqSteps'])), n[2]
out = [all_[0]]
for c in range(5):
    for q in (0, 1):
        out += [p for p in all_[1:] if p[0] == c and p[1] == q] + [[*n[:7], 0.0, n[7]] for n in N if n[0] == c and n[1] == q]
lines[idx[0]:idx[-1] + 1] = [line(*p) for p in out]
t = '\n'.join(lines).replace('    float trimDb;        // loudness match, measured\n', '    float trimDb;        // loudness match, measured\n    const char* order = nullptr; // effects order when it differs: D P C E R X for distort, phaser, chorus, delay, reverb, compressor\n')
open(P, 'w').write(t); print(len(out), 'presets')
