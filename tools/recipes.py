"""Shorthand for writing presets, shared by the 1.4 preset scripts."""
import re
def S(*d, **k): r = {}; [r.update(x) for x in d]; r.update(k); return r
def U(v, det, mix=.8, wid=1., lev=.75, shape=0, stack=0, sep=0, wave=0, oct=2): return S(dict(O1Voices=v, O1Detune=det, O1Mix=mix, O1Width=wid, O1Level=lev), dict(O1Shape=shape) if shape else {}, dict(O1Stack=stack) if stack else {}, dict(O1Sep=sep) if sep else {}, dict(O1Wave=wave) if wave else {}, dict(O1Oct=oct) if oct != 2 else {})
def O2(wave, lev, oct=2, v=1, det=.25, **k): return S(dict(O2Wave=wave, O2Level=lev, O2Oct=oct), dict(O2Voices=v, O2Detune=det) if v > 1 else {}, k)
def O3(wave, lev, oct=2, v=1, det=.25, **k): return S(dict(O3Wave=wave, O3Level=lev, O3Oct=oct), dict(O3Voices=v, O3Detune=det) if v > 1 else {}, k)
def A(a, d, s, r): return dict(AAtt=a, ADec=d, ASus=s, ARel=r)
def F(t, c, q=.12, e=0, d=500, s=.3, a=0, drive=.15, key=None): return S(dict(FType=t, Cutoff=c, Reso=q, FEnv=e, FDec=d, FSus=s, FDrive=drive), dict(FAtt=a) if a else {}, dict(FKey=key) if key is not None else {})
def RV(m, d=2.6, s=.6, air=.5): return dict(RvMix=m, RvDecay=d, RvSize=s, RvAir=air)
def DL(m, t=3, f=.35, filt=0, cut=0, **k): return S(dict(DlMix=m, DlTime=t, DlFeed=f), dict(DlFilter=filt, DlCut=cut) if filt else {}, k)
def CH(m, kind): return dict(ChMix=m, ChType=kind)
def PH(m, rate=.3, depth=.7, feed=.4, pan=0): return S(dict(PhMix=m, PhRate=rate, PhDepth=depth, PhFeed=feed), dict(PhPan=pan) if pan else {})
def DI(m, dr, kind, tone=.8): return dict(DistMix=m, DistDrive=dr, DistType=kind, DistTone=tone)
def SQ(rate=3, steps=16, gate=70, swing=0): return dict(SeqOn=1, SeqRate=rate, SeqSteps=steps, SeqGate=gate, SeqSwing=swing)
def L1(rate=None, sync=0, wave=0, filt=0, pitch=0, pwm=0): return S(dict(LWave=wave), dict(LSync=sync) if sync else {}, dict(LRate=rate) if rate else {}, dict(LFilter=filt) if filt else {}, dict(LPitch=pitch) if pitch else {}, dict(LPwm=pwm) if pwm else {})
def L2(to, amt, rate=1, sync=0, wave=0, to2=0, amt2=0): return S(dict(L2To=to, L2Amt=amt, L2Wave=wave), dict(L2Sync=sync) if sync else dict(L2Rate=rate), dict(L2To2=to2, L2Amt2=amt2) if to2 else {})
def L3(to, amt, rate=1, sync=0, wave=0, to2=0, amt2=0): return S(dict(L3To=to, L3Amt=amt, L3Wave=wave), dict(L3Sync=sync) if sync else dict(L3Rate=rate), dict(L3To2=to2, L3Amt2=amt2) if to2 else {})
def V(v): return dict(VelFilter=v)
def PE(semis, dec=None): return S(dict(PEnv=semis), dict(FDec=dec) if dec else {})
GLUE = dict(CMix=.6, CPush=2, COut=2, CKnee=12, C1Ratio=2, C2Ratio=2, C3Ratio=2)
PUNCH = dict(CMix=.55, CPush=3, COut=2, C1Thr=-20, C1Att=40, C1Rel=120, C2Thr=-20, C2Att=30, C2Rel=90, C3Thr=-24, C3Att=15, C3Rel=60)
WALL = dict(CMix=.45, CPush=5, COut=2, C1Ratio=8, C1Att=10, C1Rel=120, C1Up=.4, C2Ratio=8, C2Att=5, C2Rel=90, C2Up=.4, C3Ratio=6, C3Att=2, C3Rel=60, C3Up=.3)
MONO, LEG, LOW = dict(VMode=1), dict(VMode=2), dict(BassMono=1)
PIT, PIT2, PIT3, CUT, RES, DRV, HPF, PW, DET, STK, LV1, LV2, LV3, SUBL, NOI, VOL, PAN, DIS, PHA, CHO, DEL, REV, MOR = range(1, 24)
SAW, PUL, TRI, SIN, DRAWN = 0, 1, 2, 3, 4
WARM, HARD, FOLD, TUBE, TAPE, DIODE, OVER, FUZZ, OCT, ZIG, CRUSH, LOFI = range(12)
WIDE, JUNE1, JUNE2, JUNE12, JOVE, SOLANA, POLYHEX, CSHARP, SPACED = range(9)
POLY24, POLY12, POLYBP, POLYHP, LAD24, LAD12, GRIT, GRITHP, STLP, STBP, STNOTCH = range(11)
ORGAN, VOWEL, DIGIT, BELL, SYNC, BAR, REEDY, GLASSY, OH, HARSH, OCTAVES, TINE, CHIP, BRASSY, AH, HOLLOW = range(1, 17) # drawn waves
(DRONE, GROWL, WAH, MUTED, BONE, REED, PIPE, SHIVER, GLASS, GONG, THUMB, ZITHER, WOOD, FLEX, SIREN, PIANO, HARP, HARPSI, MARIMBA, VIBES, GLOCK, TUBEBELL, CHIME, LOG, PIZZ, UPRIGHT,
 BOWVIBE, VIOLIN, CELLO, FLUTE, CLARINET, HORN, TRUMPET) = range(1, 34) # Morph instruments
STRUCK = {GONG, THUMB, ZITHER, WOOD, FLEX, PIANO, HARP, HARPSI, MARIMBA, VIBES, GLOCK, TUBEBELL, CHIME, LOG, PIZZ, UPRIGHT}; RESTLESS = {GROWL, BONE, SIREN}
def M(im, amount, **k):
    m = dict(MMode=1, MBody=1, MStrike=.9, MGrain=.35, MSpeed=1, MSmooth=14) if im in STRUCK else dict(MMode=2, MBody=.6, MStrike=.25, MGrain=.2, MSpeed=1, MSmooth=12) if im in RESTLESS else dict(MMode=2, MBody=1, MStrike=.25, MGrain=.35, MSpeed=.6, MSmooth=45)
    m.update(MAmount=amount); m.update(k); m['_im'] = im; return m
def num(x): return ('%g' % x) + ('f' if isinstance(x, float) and x != int(x) else '')
KNOWN = set(re.findall(r'\b\w+\b', re.sub(r'//.*', '', (lambda s: s[s.index('enum Param {'):s.index('NumParams')])(open('engine/Params.h').read()))))
def row(cat, seq, name, s, pattern='', wave=0, order='', trim='0.0', sub=''):
    s = dict(s); im = s.pop('_im', 0)
    if cat == 0: s.setdefault('BassMono', 1)
    for k in s: assert k in KNOWN, (name, k)
    tail = (', "%s"' % order if order or sub else '') + (', "%s"' % sub if sub else '')
    return '    {%d, %d, "%s", {%s}, "%s", %d, %d, %sf%s},' % (cat, seq, name, ', '.join('{%s, %s}' % (k, num(v)) for k, v in s.items()), pattern, wave, im, trim, tail)
# ---- 1.5
HOWL12, REGAL24, SILK24, THICK24 = 11, 12, 13, 14                                   # filters
DSOFT, DWARM, DBITE, DFUZZ = range(4)                                                # filter drive types (FDriveType)
CONSOLE, TRANSFORMER, EXCITER, RECTIFY, BIAS, SQUASH = range(12, 18)                 # distortions
(REESE, NEURO, HOOVER, TALKBASS, SNARL, LIQUID, FOGHORN, TAPEW, VINYL, GRAINS, TUBEG, AIR, DRIFT) = range(34, 47) # Morph instruments
UP, DOWN, UPDOWN, DOWNUP, INWARD, OUTWARD, ASPLAYED, RANDOM, CHORD = range(9)        # arpeggiator orders
def ARP(order=UP, octaves=1, repeat=1, hold=0, rate=3, steps=16, gate=70, swing=0): return S(SQ(rate, steps, gate, swing), dict(SeqMode=1, ArpOrder=order, ArpOctaves=octaves, ArpRepeat=repeat), dict(ArpHold=1) if hold else {})
def FD(drive, kind): return dict(FDrive=drive, FDriveType=kind)
STRUCK |= {SNARL}; RESTLESS |= {NEURO, TALKBASS}
def put_rows(new, path='engine/Presets.h'):
    """Writes rows (text from row()) into the preset table: a row with the same name is replaced, a new one goes after the last
    row of its category. Safe to run again; the replaced rows lose their level, so finish them again."""
    t = open(path, encoding='utf-8').read()
    for r in new:
        cat, name = re.match(r'    \{(\d), \d, "([^"]+)"', r).groups()
        m = re.search(r'^    \{\d, \d, "' + re.escape(name) + r'", .*$', t, re.M)
        if m: t = t[:m.start()] + r + t[m.end():]; continue
        last = [x for x in re.finditer(r'^    \{(\d), \d, "[^"]+", .*$', t, re.M) if int(x[1]) <= int(cat)][-1]
        t = t[:last.end()] + '\n' + r + t[last.end():]
    open(path, 'w', encoding='utf-8').write(t)
def read_rows(path='engine/Presets.h'):
    """name -> (category, sequence, settings dict) for every row."""
    t = open(path, encoding='utf-8').read(); out = {}
    for m in re.finditer(r'^    \{(\d), (\d), "([^"]+)", \{(.*)\}, "([^"]*)", (\d+), (\d+), ', t, re.M):
        out[m[3]] = (int(m[1]), m[2] == '1', {k: float(v.rstrip('f')) for k, v in re.findall(r'\{(\w+), (-?[\d.]+)f?\}', m[4])}, int(m[7]))
    return out
def tweak(changes, path='engine/Presets.h'):
    """changes: name -> dict of settings to set (None removes one; '_im' sets the Morph instrument). Keeps everything else."""
    t = open(path, encoding='utf-8').read()
    for name, ch in changes.items():
        m = re.search(r'^(    \{\d, \d, "' + re.escape(name) + r'", \{)(.*)(\}, "[^"]*", )(\d+), (\d+)(, .*)$', t, re.M); assert m, name; s = m[2]; im = m[5]
        for k, v in ch.items():
            if k == '_im': im = str(v); continue
            assert k in KNOWN, (name, k)
            if v is None: s = re.sub(r'(, )?\{%s, [-\d.]+f?\}' % k, '', s).lstrip(', '); continue
            s, n = re.subn(r'\{%s, [-\d.]+f?\}' % k, '{%s, %s}' % (k, num(v)), s)
            if not n: s += (', ' if s else '') + '{%s, %s}' % (k, num(v))
        t = t[:m.start()] + m[1] + s + m[3] + m[4] + ', ' + im + m[6] + t[m.end():]
    open(path, 'w', encoding='utf-8').write(t)
# ---- 1.10
VBASS, VTENOR, VALTO, VSOP = 15, 16, 17, 18                                          # the Vowel filters
VU, VO, VA, VE, VI = 200, 400, 800, 1600, 3200                                      # where each vowel sits on their Cutoff
LOA, LOE, LOI, LOO, LOU, HIA, HIE, HII, HIO, HIU = range(17, 27)                    # vowel waves (presetWave): low voice A E I O U, then high
(CHOIRAAH, CHOIROOH, ANGELEEH, SOLOAAH, VOWELWALK, BREATHY, HUM, BASSOOH) = range(47, 55) # Morph voices
RESTLESS |= {VOWELWALK}
def VF(voice, hz, q=.35, e=0, d=500, s=.3, a=0, drive=.1): return F(voice, hz, q, e, d, s, a, drive, key=0) # a Vowel filter: the Cutoff is the vowel, so it never follows the key
