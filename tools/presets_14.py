#!/usr/bin/env python3
"""The 1.4 presets: gives the 38 older Morph sounds a body and appends 40 new ones. Run once; kept as a record."""
import re
P = 'engine/Presets.h'; t = open(P, encoding='utf-8').read()
def S(*d, **k): r = {}; [r.update(x) for x in d]; r.update(k); return r
def B(body, strike, grain, amount=.5, mode=1, **k): return S(dict(MMode=mode, MBody=body, MStrike=strike, MGrain=grain, MAmount=amount), k)
def A(a, d, s, r): return dict(AAtt=a, ADec=d, ASus=s, ARel=r)
def F(t, c, q=.15, e=0, d=500, s=.3): return dict(FType=t, Cutoff=c, Reso=q, FEnv=e, FDec=d, FSus=s)
def U(v, det, mix=.7, wid=.8, lev=.8): return dict(O1Voices=v, O1Detune=det, O1Mix=mix, O1Width=wid, O1Level=lev)
def RV(m, d=3, s=.6, air=0): return S(dict(RvMix=m, RvDecay=d, RvSize=s), dict(RvAir=air) if air else {})
def DL(m, t=3, f=.4, **k): return S(dict(DlMix=m, DlTime=t, DlFeed=f), k)
def CH(m, kind=0): return dict(ChMix=m, ChType=kind)
def DI(m, dr=.4, kind=0, tone=1): return dict(DistMix=m, DistDrive=dr, DistType=kind, DistTone=tone)
def SQ(rate=3, steps=16, gate=90, swing=0): return dict(SeqOn=1, SeqRate=rate, SeqSteps=steps, SeqGate=gate, SeqSwing=swing)
def L2(to, amt, rate, sync=0, wave=0): return dict(L2To=to, L2Amt=amt, L2Rate=rate, L2Sync=sync, L2Wave=wave)
MONO = dict(VMode=1); LEG = dict(VMode=2); LOW = dict(BassMono=1)
CUT, VOL, PAN, PIT, MOR = 4, 16, 17, 1, 23
DRONE, GROWL, HARP, MUTE, BONE, SAX, PIPE, CELLO, GLASS, GONG, MBIRA, ZITHER, WOOD, FLEX, SIREN = range(1, 16)

# body, strike and grain for the Morph sounds that were there before
OLD = {(.35, .3, .35): ['Growl Morph', 'Neuro Growl', 'Talking Wah', 'Talking Roller', 'Wobble Steps'],
       (.3, .2, .3): ['Vowel Machine', 'Robot Choir', 'Stacked Vowels', 'Robot Talk', 'Laser Choir Steps', 'Human Pad', 'Three Choirs', 'Morse Choir'],
       (.75, .5, .45): ['Muted Brass Morph', 'Reed Section', 'Bowed Machine', 'Pipe Chamber', 'Bowed Motion'],
       (.6, .7, .5): ['Gong Stabs', 'Gong Garden'], (.5, .3, .35): ['Hand Wah Lead', 'Vocal Lead', 'Talk Box', 'Siren Hook', 'Siren Alarm', 'Wah Phrase'],
       (.55, .25, .5): ['Wine Glass Morph', 'Cathedral', 'Gong Cloud', 'Drone Breath', 'Reed Air', 'Metal Haze', 'Morph Breaths'],
       (.8, .75, .35): ['Thumb Piano Morph', 'Koto Bend', 'Brass Pluck', 'Metal Pluck', 'Wood Bar Run']}
done = 0
for v, names in OLD.items():
    for n in names:
        t, k = re.subn(r'(\{\d, \d, "' + re.escape(n) + r'", \{)', lambda m: m[1] + '{MBody, %gf}, {MStrike, %gf}, {MGrain, %gf}, ' % v, t); assert k == 1, n; done += 1
print(done, 'older Morph sounds have a body')

NEW = []
def add(cat, seq, name, morph, settings, pattern=''): NEW.append((cat, seq, name, settings, pattern, morph))
# --- bass
add(0, 0, 'Log Drum', WOOD, S(U(1, 0, 0, 0, .5), B(1, .95, .2, .1), F(0, 1500, .2, .3, 120, 0), A(0, 160, 0, 420), LOW, SubLevel=.5, PEnv=5, VelFilter=.4, DistMix=.35, DistType=3, DistDrive=.25))
add(0, 0, 'Bass Zither', ZITHER, S(U(1, 0, 0, 0, .55), B(.9, .85, .25, .2), F(4, 1400, .15, .25, 400, .1), A(0, 900, .15, 300), LOW, SubLevel=.35, VelFilter=.5, ChMix=.15, ChType=1))
add(0, 0, 'Didge Floor', DRONE, S(U(3, .12, .4, .2), B(.75, .35, .6, .6, 2), F(4, 1100, .2, .05), A(30, 600, 1, 160), LOW, LEG, SubLevel=.45, Glide=60, MSpeed=.7, DistMix=.3, DistType=4, DistDrive=.4))
add(0, 0, 'Bowed Sub', CELLO, S(U(3, .1, .4, .2), B(.8, .4, .55, .4, 2), F(0, 1500, .1, .05), A(70, 600, 1, 260), LOW, LEG, SubLevel=.4, Glide=80, MSpeed=.6, RvMix=.1))
add(0, 0, 'Brass Floor', BONE, S(U(3, .1, .4, .2), B(.8, .5, .4, .3), F(4, 1800, .15, .25, 300, .5), A(14, 500, .85, 140), LOW, MONO, SubLevel=.3, VelFilter=.5, DistMix=.3, DistType=4, DistDrive=.35))
add(0, 1, 'Log Drum Groove', WOOD, S(U(1, 0, 0, 0, .5), B(1, .95, .2, .1), F(0, 1700, .2, .3, 120, 0), A(0, 160, 0, 300), LOW, MONO, SQ(3, 16, 95, 14), SubLevel=.5, PEnv=5, DistMix=.35, DistType=3, DistDrive=.25), '0! . . 0 . . 3! . . 0 . 5! . 3~ . -2')
add(0, 1, 'Zither Walk', ZITHER, S(U(1, 0, 0, 0, .55), B(.95, .85, .25, .2), F(4, 1700, .15, .25, 300, .1), A(0, 600, .1, 200), LOW, MONO, SQ(1, 8, 92), SubLevel=.3, ChMix=.15, ChType=1), '0! 0 7 10 0! 12 10 7')
add(0, 1, 'Tribal Growl', GROWL, S(U(3, .15, .4, .2), B(.65, .5, .6, .7), F(6, 1500, .3, .1), A(2, 300, .9, 70), LOW, MONO, SQ(3, 16, 70), SubLevel=.45, MSpeed=2, DistMix=.4, DistType=5, DistDrive=.35), '0! . 0 0 . 0! . 3 0! . 0 . 5! . 3 .')
# --- synth
add(1, 0, 'Reed Organ Body', HARP, S(U(5, .18, .6, .8), B(.85, .35, .5, .35, 2), F(0, 9000), A(25, 500, 1, 180), HiPass=110, MSpeed=.5, ChMix=.4, ChType=6, RvMix=.2))
add(1, 0, 'Glass Harp', GLASS, S(U(5, .15, .6, .9), B(.9, .6, .3, .3, 2), F(0, 12000), A(40, 900, .8, 900), HiPass=130, MSpeed=.4, RvMix=.35, RvDecay=5, RvAir=.4, L2To=VOL, L2Amt=.25, L2Rate=4.6))
add(1, 0, 'Bronze Hybrid', GONG, S(U(7, .3, .75, .9), B(.6, .8, .6, .5), F(8, 8000, .1, .1), A(0, 1400, .45, 700), HiPass=100, RvMix=.3, RvDecay=5, RvAir=.3, ChMix=.2, ChType=8))
add(1, 0, 'String Body Saw', ZITHER, S(U(7, .32, .8, .9), B(.55, .8, .3, .25), F(0, 8500, .1, .12), A(0, 900, .65, 350), HiPass=100, VelFilter=.4, ChMix=.45, ChType=1, RvMix=.2))
add(1, 0, 'Breathing Machine', SAX, S(U(5, .22, .6, .8), B(.7, .3, .9, .7, 2), F(2, 1800, .35, .1), A(60, 600, .9, 260), HiPass=90, MSpeed=.8, L2To=CUT, L2Amt=.35, L2Rate=.4, DlMix=.22, DlFilter=5, DlCut=1600, RvMix=.25))
add(1, 1, 'Gamelan Steps', GONG, S(U(3, .12, .5, .9, .5), B(.95, .85, .45, .2), F(0, 9000), A(0, 500, .1, 700), SQ(3, 16, 100), HiPass=140, RvMix=.35, RvDecay=5, RvAir=.4, DlMix=.2, DlRoute=0, L2To=PAN, L2Amt=.35, L2Rate=.3), '0! 7 12 7 1 . 7 8! 0 12 . 7 1! 8 7 .')
add(1, 1, 'Kalimba Motor', MBIRA, S(U(3, .1, .5, .9, .5), B(.9, .85, .3, .25), F(0, 9000), A(0, 350, 0, 500), SQ(3, 16, 100, 10), HiPass=120, DlMix=.3, DlFilter=3, DlCut=700, RvMix=.25, RvAir=.5), '0! 12 7 12 3! 12 10 7 0! 12 5 12 3! 15 10 7')
add(1, 1, 'Bowed Pulse', CELLO, S(U(5, .25, .7, 1), B(.75, .6, .5, .4), F(0, 7000), A(6, 300, .85, 120), SQ(3, 8, 70), HiPass=110, MSpeed=1.5, RvMix=.35, RvDecay=4, L2To=CUT, L2Amt=.3, L2Sync=1, L2Wave=1), '0! 0 12 0 7! 0 12 10')
# --- lead
add(2, 0, 'Solo Harmonica', HARP, S(U(1, 0, 0, .3), B(.95, .45, .5, .5, 2), F(0, 11000), A(18, 500, .95, 130), LEG, Glide=35, MSpeed=1, HiPass=140, LPitch=9, LRate=5.4, DlMix=.22, DlFilter=1, DlCut=2500, RvMix=.22, RvAir=.5))
add(2, 0, 'Muted Horn Solo', MUTE, S(U(1, 0, 0, .3), B(.9, .55, .45, .45), F(4, 7000, .1, .15, 400, .6), A(22, 600, .9, 150), LEG, Glide=45, HiPass=130, VelFilter=.5, LPitch=8, LRate=5.1, DlMix=.2, DlFilter=5, DlCut=1400, RvMix=.25, RvAir=.5))
add(2, 0, 'Tenor Breath', SAX, S(U(3, .08, .3, .4), B(.85, .5, .8, .5, 2), F(4, 6500, .15, .1), A(24, 600, .95, 160), LEG, Glide=50, MSpeed=.9, HiPass=120, VelFilter=.5, LPitch=10, LRate=5, RvMix=.25, RvAir=.4, DlMix=.15))
add(2, 0, 'Flex Lead', FLEX, S(U(3, .14, .5, .6), B(.7, .7, .5, .6), F(0, 10000), A(2, 700, .7, 260), MONO, Glide=90, MSpeed=1.4, HiPass=160, LPitch=16, LRate=6.2, DlMix=.3, DlFeed=.5, RvMix=.25))
add(2, 0, 'Bowed Lead', CELLO, S(U(3, .1, .4, .5), B(.9, .5, .55, .35, 2), F(0, 8000), A(45, 600, 1, 220), LEG, Glide=60, MSpeed=.7, HiPass=120, LPitch=11, LRate=5.3, RvMix=.35, RvDecay=4, RvAir=.4, DlMix=.12))
add(2, 1, 'Zither Riff', ZITHER, S(U(3, .1, .4, .7, .6), B(.9, .9, .3, .25), F(0, 10000), A(0, 500, .2, 300), MONO, SQ(3, 16, 95), HiPass=140, ChMix=.25, ChType=1, DlMix=.28, DlFilter=3, DlCut=600, RvMix=.22), '0! . 7 10 . 12! . 10 7! . 5 3 . 0! 3 5')
add(2, 1, 'Horn Call', BONE, S(U(5, .15, .5, .6), B(.8, .6, .4, .35), F(4, 5500, .1, .2, 300, .5), A(8, 400, .85, 110), MONO, SQ(3, 16, 75), HiPass=120, VelFilter=.4, DlMix=.25, RvMix=.3, RvAir=.4), '0! . 0 0 7! . . 5 3! . 3 5 0! . . -2')
add(2, 1, 'Music Box Hook', MBIRA, S(U(1, 0, 0, .5, .35), B(1, .9, .15, .15), F(0, 12000), A(0, 200, 0, 700), SQ(3, 16, 100), O1Oct=3, HiPass=200, ChMix=.2, ChType=8, DlMix=.3, RvMix=.35, RvAir=.6), '0! 7 12 . 15 12 7 . 10! 7 3 . 5 7 10 .')
# --- pad
add(3, 0, 'Living Strings', CELLO, S(U(9, .35, .85, 1), B(.7, .2, .6, .35, 2), F(0, 7500), A(450, 900, 1, 1200), HiPass=130, MSpeed=.35, MSmooth=60, UDrift=.5, ChMix=.5, ChType=5, RvMix=.45, RvDecay=5, RvAir=.5))
add(3, 0, 'Glass Choir', GLASS, S(U(7, .3, .8, 1), B(.8, .35, .5, .5, 2), F(0, 11000), A(600, 900, 1, 2400), HiPass=150, MSpeed=.3, MSmooth=90, RvMix=.55, RvDecay=8, RvAir=.5, L2To=PIT, L2Amt=.06, L2Rate=4.8, L3To=VOL, L3Amt=.2, L3Rate=.15))
add(3, 0, 'Harmonium Dawn', HARP, S(U(7, .22, .7, 1), B(.75, .2, .55, .4, 2), F(0, 6500), A(280, 900, 1, 700), HiPass=110, MSpeed=.3, MSmooth=60, O2Level=.3, O2Wave=0, O2Oct=1, O2Voices=3, ChMix=.4, ChType=6, RvMix=.4, RvDecay=4.5, RvAir=.4))
add(3, 0, 'Bronze Mist', GONG, S(U(9, .4, .85, 1, .6), B(.75, .5, .9, .6, 2), F(0, 9000), A(900, 1500, 1, 3500), HiPass=110, MSpeed=.2, MSmooth=120, RvMix=.6, RvDecay=11, RvSize=.9, RvAir=.4, L2To=PAN, L2Amt=.3, L2Rate=.08, L3To=MOR, L3Amt=.25, L3Rate=.05))
add(3, 0, 'Pipe Garden', PIPE, S(U(5, .18, .6, 1), B(.85, .35, .4, .4, 2), F(0, 10000), A(120, 900, 1, 900), HiPass=100, MSpeed=.3, MSmooth=90, O2Level=.25, O2Wave=3, O2Oct=3, RvMix=.5, RvDecay=7, RvSize=.9, RvAir=.3))
add(3, 1, 'Breath Pattern', SAX, S(U(7, .3, .8, 1), B(.65, .4, .9, .6), F(0, 7000), A(30, 500, .9, 320), SQ(1, 8, 85), HiPass=130, MSpeed=.8, ChMix=.35, ChType=2, DlMix=.25, RvMix=.45, RvDecay=5, RvAir=.5), '0! . 0 7 . 0! . 12')
add(3, 1, 'Slow Gamelan', GONG, S(U(5, .2, .6, 1, .5), B(.9, .7, .7, .4), F(0, 8000), A(5, 2000, .3, 1800), SQ(0, 8, 100), HiPass=120, MSpeed=.5, RvMix=.55, RvDecay=9, RvAir=.5, DlMix=.25, DlFeed=.5, DlFilter=5, DlCut=900), '0! . 7 1 . 8! . 12')
add(3, 1, 'Bowed Tides', CELLO, S(U(7, .3, .8, 1), B(.7, .4, .55, .4), F(0, 7000), A(90, 700, .9, 420), SQ(0, 4, 95), HiPass=130, MSpeed=.6, ChMix=.45, ChType=5, RvMix=.45, RvDecay=6, RvAir=.5, L2To=CUT, L2Amt=.3, L2Sync=1), '0! 7 12 -5')
# --- plucks
add(4, 0, 'Real Kalimba', MBIRA, S(U(1, 0, 0, .5, .35), B(1, .9, .4, .1), F(0, 10000), A(0, 150, 0, 900), HiPass=110, RvMix=.25, RvAir=.5, VelFilter=.4))
add(4, 0, 'Silk Zither', ZITHER, S(U(1, 0, 0, .5, .35), B(1, .9, .35, .15), F(0, 12000), A(0, 250, 0, 900), HiPass=110, PEnv=-.3, FDec=180, RvMix=.28, RvAir=.5, VelFilter=.4, ChMix=.15, ChType=8))
add(4, 0, 'Wooden Keys', WOOD, S(U(1, 0, 0, .5, .4), B(1, .95, .3, .1), F(0, 11000), A(0, 120, 0, 600), HiPass=110, RvMix=.22, RvAir=.5, VelFilter=.4))
add(4, 0, 'Struck Glass', GLASS, S(U(3, .08, .4, .9, .45), B(1, 1, .3, .2), F(0, 14000), A(0, 600, .12, 1400), HiPass=160, RvMix=.4, RvDecay=6, RvAir=.6, DlMix=.2))
add(4, 0, 'Steel Tongue', FLEX, S(U(1, 0, 0, .5, .4), B(.95, .9, .25, .15), F(0, 9000), A(0, 400, 0, 1100), HiPass=120, O2Level=.25, O2Wave=3, RvMix=.35, RvDecay=5, RvAir=.5, ChMix=.2, ChType=8))
add(4, 1, 'Kalimba Rain', MBIRA, S(U(1, 0, 0, .5, .35), B(1, .9, .35, .1), F(0, 10000), A(0, 150, 0, 800), SQ(3, 16, 100), HiPass=130, DlMix=.35, DlFeed=.5, DlFilter=3, DlCut=600, RvMix=.35, RvAir=.6, L2To=PAN, L2Amt=.4, L2Rate=.35), '0! . 12 7 . 15 . 12 10! . 7 . 3 7 . 12')
add(4, 1, 'Zither Cascade', ZITHER, S(U(1, 0, 0, .5, .35), B(1, .9, .35, .15), F(0, 12000), A(0, 250, 0, 900), SQ(4, 12, 100), HiPass=130, DlMix=.28, RvMix=.35, RvAir=.5, L2To=PAN, L2Amt=.35, L2Rate=.25), '24! 22 19 15 12 10 7! 10 12 15 19 22')
add(4, 1, 'Marimba Motion', WOOD, S(U(1, 0, 0, .5, .4), B(1, .95, .25, .1), F(0, 11000), A(0, 120, 0, 500), SQ(3, 12, 100, 8), HiPass=120, DlMix=.22, DlTime=2, RvMix=.28, RvAir=.5), '0! 7 12 7 3! 7 12 15 5! 12 8 7')

def val(x): return ('%g' % x) + ('f' if isinstance(x, float) and x != int(x) else '')
row = lambda c, q, n, s, pat, m: '    {%d, %d, "%s", {%s}, "%s", 0, %d, 0.0f},\n' % (c, q, n, ', '.join('{%s, %s}' % (k, val(v)) for k, v in s.items()), pat, m)
lines = t.split('\n'); have = set(re.findall(r'^    \{\d, \d, "([^"]+)"', t, re.M))
assert not [n for _, _, n, *_ in NEW if n in have], [n for _, _, n, *_ in NEW if n in have]
for c in range(5):
    for q in (0, 1): # after the last preset of the same group
        last = max(i for i, l in enumerate(lines) if re.match(r'    \{%d, %d, "' % (c, q), l)); lines[last] += '\n' + ''.join(row(*x) for x in NEW if x[0] == c and x[1] == q).rstrip('\n')
        lines = '\n'.join(lines).split('\n')
open(P, 'w', encoding='utf-8').write('\n'.join(lines)); print(len(NEW), 'new presets')
