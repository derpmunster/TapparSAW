#!/usr/bin/env python3
"""Last round on the 1.4 library: sounds that came out too quiet once polish() levelled right, bright edges, and pairs that
still sounded alike. R rewrites a sound whole, T changes some settings of it. Run once, then finish_14.py with the names
it prints; kept as a record."""
import re, sys; sys.path.insert(0, 'tools')
from recipes import *
P = 'engine/Presets.h'; t = open(P, encoding='utf-8').read(); NEW, TWEAK = {}, {}
def R(name, s, wave=0, order='', pattern=None): assert name not in NEW, name; NEW[name] = (s, wave, order, pattern)
def T(name, wave=None, im=None, **k): TWEAK[name] = (k, wave, im)

# ---------------------------------------------------------------- too quiet: band-pass plucks become low-pass, ticks get more body
R('Sync Pluck', S(U(3, .1, .6, .8, 1, wave=3), O2(SAW, .3, 3), F(STLP, 2400, .3, .35, 170, 0, key=.8), A(0, 420, 0, 260), V(.45), DI(.2, .3, TUBE), DL(.2, 3, .4, 3, 900), RV(.18, 2), HiPass=120), SYNC)
R('Noise Tick', S(dict(O1Level=0), O2(SIN, 1, 4), F(STLP, 7000, .2, .2, 40, 0), A(0, 110, 0, 110), V(.4), DI(.3, .3, TAPE, .7), DL(.25, 3, .4, 1, 3000), RV(.1, .8), NoiseLevel=.8, PEnv=12, HiPass=300))
R('Tick Tock', S(dict(O1Level=0), O2(SIN, 1, 4), F(STLP, 6000, .2, .2, 40, 0), A(0, 110, 0, 110), SQ(3, 16, 40), V(.4), DI(.3, .3, TAPE, .7), DL(.25, 3, .4, 1, 3000), RV(.1, .8), NoiseLevel=.7, PEnv=12, HiPass=300))
R('Psy Pulse', S(U(1, 0, 0, 0, 1), O2(SAW, .8), F(LAD24, 300, .3, .55, 140, 0, drive=.5), A(0, 280, 0, 45), MONO, V(.3), DI(.35, .35, OVER, .7), SubLevel=.7))
T('Sync Style', FType=STLP, Cutoff=1600, Reso=.35, FEnv=.3)
T('Dub Echoes', O1Level=1, DlMix=.36, DlFeed=.5, DlCut=1200, ADec=320, ASus=.3, FType=LAD12, Cutoff=1400, Reso=.3)
T('Struck Glass', MStrike=.5, ASus=.1, O1Level=.6)
T('Chord Machine', SeqGate=70, ASus=.35)
T('Organ Pluck', O2Level=1, ADec=320)
T('Night Bus Echo', Cutoff=1000, O1Level=.9, O2Level=.6)
# ---------------------------------------------------------------- edges and lows
T('G Whistle', O2Wave=TRI, Cutoff=3500, O3Wave=SAW, O3Level=.12, O3Oct=4)
T('Muted Horn Solo', MAmount=.55, Cutoff=1000, FType=LAD24, FSus=.5)
T('Muted Brass Morph', MAmount=.5, Cutoff=1500, FType=LAD12)
T('Melodic Techno Veil', FType=STLP, Cutoff=1400, Reso=.25, L2Amt=.3)
T('Dark Cinema', SubLevel=.1, HiPass=90)
T('Bubble Bath', O2Oct=3, HiPass=200)
T('First Snow', O1Level=.75)
T('Glitter Field', Cutoff=2500)
T('Thin Cutter', FType=LAD24, Cutoff=2500, Reso=.2, FEnv=.1)
T('Metal Pluck', Cutoff=1600, FEnv=.35)
T('Metal Comb', O2Level=.22)
# ---------------------------------------------------------------- pairs that sounded alike: the second of each moves away
T('Clean 808', ADec=700, ARel=200, PEnv=3)
T('Silk Zither', im=ZITHER, O1Oct=3, DlMix=.22, DlTime=3, DlFeed=.45, O1Voices=3, O1Detune=.1, O1Width=1, ChMix=.35, ChType=SPACED, RvMix=.3, ADec=1400, ARel=1200, MGrain=.6)
T('Wood Block', O1Oct=3, ADec=80, PEnv=7)
T('Velvet Hammer', DistMix=.15, DistType=TUBE, Cutoff=380, FEnv=.3, ChMix=.2, ChType=JUNE1)
T('Fretless Night', FType=LAD12, Cutoff=900, FEnv=.25, FDec=300, FSus=.4, FAtt=30)
T('Square Pluck', O1Voices=1, O2Oct=4, Cutoff=1600, FDec=110)
T('Breathing Machine', im=FLUTE)
T('Buzzing Hive', DistMix=.35, DistDrive=.45, DistType=ZIG, FType=GRIT, L2Amt=.3)

from collections import Counter; kinds = Counter()
for name, (s, wave, order, pattern) in NEW.items():
    m = re.search(r'^    \{(\d), (\d), "' + re.escape(name) + r'", \{.*\}, "([^"]*)", \d+, \d+, -?[\d.]+f(?:, "\w+")?\},$', t, re.M); assert m, name
    if m[2] == '1': assert s.get('SeqOn'), name
    t = t[:m.start()] + row(int(m[1]), int(m[2]), name, s, m[3] if pattern is None else pattern, wave, order) + t[m.end():]
for name, (ch, wave, im) in TWEAK.items():
    m = re.search(r'^(    \{\d, \d, "' + re.escape(name) + r'", \{)(.*)(\}, "[^"]*", )(\d+), (\d+)(, -?[\d.]+f(?:, "\w+")?\},)$', t, re.M); assert m, name; s = m[2]
    for k, v in ch.items():
        assert k in KNOWN, (name, k); s, n = re.subn(r'\{%s, [-\d.]+f?\}' % k, '{%s, %s}' % (k, num(v)), s)
        if not n: s += ', {%s, %s}' % (k, num(v))
    t = t[:m.start()] + m[1] + s + m[3] + str(m[4] if wave is None else wave) + ', ' + str(m[5] if im is None else im) + m[6] + t[m.end():]
open(P, 'w', encoding='utf-8').write(t); print(' '.join('"%s"' % n for n in list(NEW) + list(TWEAK)))
