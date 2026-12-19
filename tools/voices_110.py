#!/usr/bin/env python3
"""1.10: the Voices category. About fifty sounds that sing: choirs, solo voices, talking and vowel-moving synths, vocal
chops and stabs, low chants, breath and air, and sequences. They are built on what 1.10 added: the four Vowel filters (the
Cutoff chooses the vowel, U O A E I from 200 Hz to 3.2 kHz, so it never follows the key), the vowel waves and the Morph
voices, which add breath and life on top. Every sound sings without Morph; pads stay clean.
Safe to run again (rows with the same name are replaced; names as arguments write only those); then python3 tools/finish_14.py
with the names it prints (once), then this script with --dark and the --level run it prints."""
import sys; sys.path.insert(0, 'tools')
from recipes import *
rows = []
def P(name, s, pattern='', seq=0, wave=0, order=''): rows.append(row(6, seq, name, s, pattern, wave, order))
HALL = RV(.36, 5, .85, .55); CATHEDRAL = RV(.42, 7.5, .95, .5); ROOM = RV(.2, 2, .45, .6); PLATE = RV(.26, 2.8, .55, .7)
ENS = CH(.35, SPACED); LUSH = CH(.4, JOVE)
LIFE = dict(Drift=.35, UDrift=.4)                                    # every singer a little apart
def VM(im, amount, body=.6): return M(im, amount, MBody=body, MStrike=.05, MSpeed=.5, MSmooth=40) # a Morph voice keeps singing: half colour, half body, no strike
VIB = L1(rate=5.1, pitch=7)                                          # a choir's vibrato, averaged
SOLO = L1(rate=5.4, pitch=26)                                        # one singer's vibrato

# ---------------------------------------------------------------- choirs: super saws through a Vowel filter, a Morph choir on top
def choir(name, voice, vowel, im=CHOIRAAH, amt=.35, v=9, det=.2, att=420, rel=1500, q=.35, space=HALL, top=(SAW, .25, 1), **k):
    P(name, S(U(v, det, .85, 1, .7), O2(top[0], top[1], top[2], v=3, det=.15), VF(voice, vowel, q), A(att, 900, 1, rel), VIB, ENS, space, LIFE, dict(HiPass=110),
              VM(im, amt) if im else {}, k))
choir('Cathedral Aahs', VTENOR, VA, space=CATHEDRAL, amt=.4)
choir('Midnight Choir', VBASS, 560, q=.3, amt=.35)                                   # between ah and oh, dark
choir('Velvet Oohs', VALTO, 250, im=CHOIROOH, amt=.4, top=(TRI, .3, 2))
choir('Heaven Gate', VSOP, 1150, im=ANGELEEH, amt=.35, space=CATHEDRAL, top=(SIN, .2, 3))
choir('Chamber Voices', VTENOR, 700, v=5, det=.16, space=ROOM, amt=.3, att=260, rel=900)
choir('Gospel Swell', VALTO, 600, att=950, FEnv=.1, FAtt=1400, FDec=2000, FSus=1, amt=.3)    # the vowel opens from oh to ah as it swells
choir('Frozen Choir', VSOP, 2300, im=ANGELEEH, amt=.3, q=.4, att=900, rel=2600, space=CATHEDRAL, **PH(.25, .06, .6, .3))
choir('Requiem', VBASS, 330, im=BASSOOH, amt=.4, att=1300, rel=2600, space=CATHEDRAL, top=(SAW, .3, 1))
choir('Dark Hymn', VBASS, 450, im=CHOIROOH, amt=.35, O1Stack=6, att=700)            # one key sings a minor chord
choir('Boys Choir', VSOP, 650, im=ANGELEEH, amt=.35, v=7, det=.17, top=(TRI, .25, 2))
choir('Ghost Choir', VALTO, 500, im=BREATHY, amt=.5, q=.25, NoiseLevel=.08, att=1100, rel=2200, **S(L2(CUT, .12, .07), PH(.3, .05, .7, .35)))
choir('Saw Choir', VTENOR, 900, im=0, v=11, det=.28, top=(SAW, .3, 2))              # no Morph: the trance pad that sings
choir('Evensong', VALTO, 800, O1Stack=5, amt=.3, space=CATHEDRAL, att=600)          # a major chord on one key
choir('Monastery', VBASS, 300, im=HUM, amt=.35, v=5, det=.12, att=800, rel=2000, q=.4, top=(SAW, .35, 1), O1Stack=3)   # fifths, like monks
choir('Space Choir', VTENOR, 1000, amt=.35, rel=2400, **S(DL(.22, 3, .45, 1, 3000), RV(.45, 8, .95, .6), PH(.2, .08, .6, .3)))
choir('Mmm Pad', VTENOR, 130, im=HUM, amt=.45, att=600, top=(TRI, .3, 2))            # below U the mouth closes to a hum
choir('Vowel Pad', VALTO, 600, amt=.3, **L2(CUT, .22, .06))                          # drifts slowly between oh, ah and eh

# ---------------------------------------------------------------- solo voices and leads: one singer, real vibrato, a little glide
def lead(name, voice, vowel, im=SOLOAAH, amt=.35, v=3, det=.08, glide=70, q=.38, vib=SOLO, space=S(DL(.2, 3, .35, 1, 3500), PLATE), **k):
    P(name, S(U(v, det, .6, .5, 1), O2(SAW, .4, 2, O2Fine=-6), VF(voice, vowel, q), A(25, 800, .95, 260), vib, space, LEG, dict(Glide=glide, Drift=.25, HiPass=120),
              VM(im, amt) if im else {}, k))
lead('Diva Lead', VSOP, VA, amt=.4)
lead('Tenor Lead', VTENOR, 700)
lead('Aria', VSOP, 1100, glide=120, vib=L1(rate=5.6, pitch=34), amt=.4)
lead('Ooh Lead', VTENOR, 260, im=CHOIROOH, amt=.3)
lead('Euphoria Vox', VALTO, 1250, v=7, det=.18, FEnv=.12, FDec=260, FSus=0, glide=50, amt=.3, **CH(.25, SPACED))   # a trance vocal: "wah" at every note
lead('Soul Hum', VTENOR, 150, im=HUM, amt=.4, vib=L1(rate=5, pitch=18))
lead('Siren Song', VSOP, 1800, im=ANGELEEH, amt=.35, glide=180, vib=L1(rate=6, pitch=30), PEnv=-3, FDec=180, **S(DL(.3, 5, .5, 1, 3500), HALL))
lead('Falsetto', VALTO, 320, im=BREATHY, amt=.4, v=1, det=0, NoiseLevel=.06, O2Wave=TRI, O2Level=.35)
lead('Vocal Hook', VALTO, 950, glide=40, amt=.3, AAtt=8, ADec=420, ASus=.55)

# ---------------------------------------------------------------- talking: the vowel moves with an envelope or an LFO
def talk(name, voice, vowel, env=0, dec=300, q=.4, mono=True, space=ROOM, im=0, amt=.3, **k):
    P(name, S(U(3, .12, .6, .5, 1), O2(SAW, .45, 1), VF(voice, vowel, q, env, dec, .15), A(5, 600, .85, 200), space, LEG if mono else {}, dict(Glide=45 if mono else 0, Drift=.2),
              VM(im, amt) if im else {}, k))
talk('Vowel Sweep', VTENOR, 700, mono=False, space=HALL, **S(U(7, .22, .8, 1, .7), L2(CUT, .45, sync=3, wave=1), A(80, 900, 1, 900)))   # A E I O U, a bar at a time
talk('Yoi Bass', VBASS, 260, env=.32, dec=220, SubLevel=.35, O2Oct=1)              # opens from oo to ah: "yoi"
talk('Talking Synth', VTENOR, 650, **L2(CUT, .3, sync=6, wave=1))
talk('Wah Wah Voice', VALTO, 450, env=.3, dec=320, mono=False, space=PLATE, im=SOLOAAH, amt=.25)
talk('Jaw Harp', VBASS, 700, q=.8, env=.2, dec=180, AAtt=0, ADec=900, ASus=.5, O2Level=.2, **L2(CUT, .18, 5.5))  # narrow mouth, quick wobble: twang
talk('Formant Wobble', VBASS, 520, q=.45, SubLevel=.4, FDrive=.3, FDriveType=DWARM, **L2(CUT, .3, sync=8, wave=1))
talk('Overtone Chant', VBASS, 1100, q=.85, mono=False, space=CATHEDRAL, im=HUM, amt=.3, **S(L2(CUT, .3, .045), A(900, 900, 1, 2200)))  # narrow formants sing single harmonics, as throat singers do

# ---------------------------------------------------------------- chops, stabs and keys: short vowels
def chop(name, voice, vowel, dec=320, env=0, fdec=150, q=.36, space=PLATE, im=0, amt=.3, stack=0, **k):
    P(name, S(U(5, .16, .7, .8, 1, stack=stack), O2(SAW, .45, 2), VF(voice, vowel, q, env, fdec, 0), A(0, dec, 0, round(dec * .6)), space, dict(Drift=.15),
              VM(im, amt) if im else {}, k))
chop('Yeah Stab', VTENOR, VA, env=.125, fdec=140)                                   # starts at eh, falls to ah: "yeah"
chop('Vox Chop', VALTO, 900, dec=260, im=SOLOAAH, amt=.25)
chop('Oh Chop', VTENOR, 420, dec=300)
chop('Hey Pluck', VALTO, VE, dec=360, PEnv=-2, FDec=90)                             # a little scoop into the note
chop('Vocal Keys', VTENOR, 700, dec=1100, space=S(ROOM, CH(.3, JUNE12)), ASus=.35, ARel=500)
chop('Scat Pluck', VBASS, 500, dec=240, env=.2, fdec=90)
chop('House Vox', VALTO, 850, dec=420, stack=8, space=S(PLATE, DL(.18, 2, .3)))    # the minor-seventh vowel stab of 90s house
chop('Choir Hit', VTENOR, 760, dec=700, stack=4, im=CHOIRAAH, amt=.45, space=CATHEDRAL, ARel=900)   # power chord, full choir

# ---------------------------------------------------------------- low voices
P('Bass Choir', S(U(5, .12, .7, .6, .75), O2(SAW, .4, 1), VF(VBASS, 320, .38), A(220, 900, 1, 1000), VIB, ENS, HALL, LIFE, VM(BASSOOH, .4), dict(HiPass=40, SubLevel=.2)))
P('Ooh Bass', S(U(1, 0, 0, 0, .8), O2(SAW, .5, 1), VF(VBASS, 230, .4, .15, 180, .2), A(2, 700, .6, 160), MONO, LOW, dict(SubLevel=.45, Glide=30)))
P('Deep Chant', S(U(3, .1, .6, .5, .75), O2(SAW, .4, 1), VF(VBASS, 380, .42), A(500, 900, 1, 1800), VIB, CATHEDRAL, LIFE, VM(CHOIROOH, .35), dict(HiPass=50, O1Oct=1)))

# ---------------------------------------------------------------- breath and air
P('Breath Pad', S(U(7, .2, .8, 1, .45), VF(VALTO, 700, .22), A(700, 900, 1, 1800), dict(NoiseLevel=.35, HiPass=180, Drift=.3), ENS, HALL, VM(BREATHY, .5)))
P('Whisper Wind', S(U(1, 0, 0, 0, 0), VF(VBASS, 420, .3), A(1200, 900, 1, 2400), dict(NoiseLevel=1, HiPass=200), L2(CUT, .25, .09, wave=0), L3(PAN, .4, .13), CATHEDRAL))   # no tone at all: vowels drifting in the air
P('Choir Riser', S(U(9, .24, .85, 1, .7), O2(SAW, .25, 1, v=3), VF(VTENOR, VU, .35, .5, 1, 1, 6000), A(1500, 900, 1, 1200), VIB, ENS, HALL, LIFE, VM(CHOIRAAH, .3), dict(HiPass=120)))   # six seconds from oo to ee
P('Ghost Voices', S(U(7, .3, .8, 1, .6), O2(TRI, .3, 3), VF(VSOP, 2000, .6), A(1400, 900, 1, 2600), L2(CUT, .2, .11, wave=0), PH(.35, .05, .8, .45), DL(.25, 5, .55, 1, 3000), CATHEDRAL, LIFE, VM(ANGELEEH, .3)))
P('Angel Rise', S(U(9, .22, .85, 1, .7), O2(SIN, .25, 3), VF(VSOP, 500, .35, .375, 1, 1, 3500), A(900, 900, 1, 1800), VIB, ENS, CATHEDRAL, LIFE, VM(ANGELEEH, .35)))   # opens to ee over three seconds
P('Hum Drone', S(U(3, .08, .6, .6, .7), O2(SAW, .4, 1), VF(VBASS, 120, .4), A(1500, 900, 1, 3000), L2(CUT, .1, .05), CATHEDRAL, LIFE, VM(HUM, .45), dict(HiPass=40)))

# ---------------------------------------------------------------- sequences
def steps(name, voice, vowel, pattern, gate=60, rate=3, env=.15, fdec=120, space=PLATE, im=0, amt=.3, **k):
    P(name, S(U(5, .18, .75, .8, .75), O2(SAW, .3, 2), VF(voice, vowel, .36, env, fdec, 0), A(2, 300, .7, 120), SQ(rate, 16, gate), space, dict(Drift=.15), VM(im, amt) if im else {}, k), pattern, seq=1)
steps('Vocal Steps', VALTO, VA, '0! . 0 12 . 0 7 . 0! . 0 10 . 7 5 .')
steps('Chop Sequence', VTENOR, 600, '0! . . 0 . 0 . 3 0! . . 0 . 7 5 .', gate=45, im=SOLOAAH, amt=.25)
steps('Choir Gate', VTENOR, VA, '0! 0 . 0 0 . 0 0 0! 0 . 0 0 . 0 0', gate=70, env=0, im=CHOIRAAH, amt=.35, space=HALL, **S(U(9, .22, .85, 1, .7), A(20, 400, 1, 300)))   # a trance gate on a choir
steps('Ooh Pulse', VALTO, 260, '0! 0 0 0 0! 0 0 0 0! 0 0 0 0! 0 0 0', rate=1, gate=55, env=.1, im=CHOIROOH, amt=.3)
P('Vowel Run', S(U(5, .16, .7, .8, 1), O2(SAW, .45, 2), VF(VALTO, 700, .38), A(2, 260, .5, 140), ARP(UP, 2, rate=3, gate=55), L2(CUT, .35, sync=10, wave=4), PLATE, DL(.2, 3, .4)), seq=1)   # every step a new vowel, by chance
P('Ah Arp', S(U(5, .16, .7, .8, 1), O2(SAW, .45, 2), VF(VSOP, VA, .38, .1, 90, 0), A(1, 220, .3, 140), ARP(UPDOWN, 2, rate=3, gate=60), HALL, VM(ANGELEEH, .25)), seq=1)

# noise through a Vowel filter keeps too much air for a mix: these get an equalizer high cut after finishing (the finish resets the equalizer)
DARK = {'Whisper Wind': 4000, 'Breath Pad': 7000}

if __name__ == '__main__':
    args = sys.argv[1:]
    if args[:1] == ['--dry']: print('\n'.join(rows)); sys.exit()   # the rows as written, before finishing
    if args[:1] == ['--dark']:   # after finishing: the high cuts, then level those rows again
        import re; t = open('engine/Presets.h', encoding='utf-8').read()
        for name, hz in DARK.items():
            m = re.search(r'^    \{6, \d, "' + re.escape(name) + r'", \{.*$', t, re.M); r = re.sub(r', \{EHiCut, [^}]*\}', '', m.group(0))
            r = r.replace('}}, "', '}, {EHiCut, %d}}, "' % hz, 1); t = t[:m.start()] + r + t[m.end():]
        open('engine/Presets.h', 'w', encoding='utf-8').write(t)
        print('python3 tools/finish_14.py --level ' + ' '.join('"%s"' % n for n in DARK)); sys.exit()
    if args: rows = [r for r in rows if r.split('"')[1] in args]   # only the named sounds
    put_rows(rows); names = [r.split('"')[1] for r in rows]
    print(len(rows), 'Voices sounds written. Finish them once, then run this with --dark:'); print('python3 tools/finish_14.py ' + ' '.join('"%s"' % n for n in names))
