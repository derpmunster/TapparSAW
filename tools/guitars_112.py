#!/usr/bin/env python3
"""1.12: 200 guitar sounds on the guitar engine (engine/Guitar.h): nylon, steel, parlour and twelve-string acoustics, a single
coil, a humbucker and a hollow-body jazz electric, ukulele, mandolin and banjo. Each is a string plucked at a place with a pick
or a finger, through its body (or its pickup), measured against recordings. The knobs: Pick (finger to hard pick), Position
(acoustics: over the neck to the bridge) or Pickup (electrics: neck to bridge), Mute (ringing, natural, palm, dead), Body
(acoustics) or Tone (the electric's pot), Human (the player: the pick's scrape before the note, squeaks, buzzes, wobble, slop), Strum (how far apart the
strings of a chord sound).

Electrics go through an amp when the sound asks for it: one of the distortions as the amp, an EQ as the speaker cabinet and the
low-pass as its top. Distortion stays rare and light, as the owner asked; the sounds whose names promise drive carry it.
Bass guitars are the humbucker and the jazz box an octave down. Pads swell in through the amp envelope and sit in long reverbs.

Writes 200 rows: 33 guitar sounds 1.11 had (rewritten for the new knobs, same names) and 167 new ones, all under the Guitars
subcategory; the harps and plucked basses that shared the old Guitars & Harp subcategory move to Harp & Bass. Safe to run
again. Then, once: python3 tools/finish_14.py <the names it prints>, python3 tools/tags_15.py, python3 tools/character_111.py."""
import re, sys; sys.path.insert(0, 'tools')
from recipes import *
import instruments_111 as I
from instruments_111 import INS, LPF, STRUCK, SOLO, TREM, APAN, ROOM, STUDIO, HALL, BIGHALL, PLATE, CHAMBER, SAWS, SINE, DUB, ECHO, LOFIFX, RISE, KEYS, BASS, SYNTH, LEAD, PAD, PLUCKS, FX
from pianos_1112 import EQ

NYLON, STEEL, PARLOUR, TWELVE, SINGLE, HUMB, JAZZ, UKE, MANDO, BANJO = 7, 8, 25, 26, 27, 28, 29, 30, 31, 32
ELECTRIC = {SINGLE, HUMB, JAZZ}
# the amp's speaker: a cabinet as an EQ and the low-pass as its top end
COMBO = dict(cut=5500, eq=EQ(cut=90, b1=(2400, 2.5, 1.2), hi=(5000, -6)))              # an open-back combo: mids forward
STACK = dict(cut=4800, eq=EQ(cut=70, lo=(120, 2), b1=(1800, 2, 1), hi=(4500, -8)))      # a closed 4x12: tight lows, dark top
TWIN = dict(cut=7000, eq=EQ(cut=80, b1=(3200, 2, 1), hi=(6500, -4)))                     # a bright clean combo
SMALL = dict(cut=4500, eq=EQ(cut=160, b1=(1500, 3, 1.5), hi=(4000, -8)))                 # a small practice amp
BASSAMP = dict(cut=3800, eq=EQ(cut=40, lo=(90, 2), b1=(800, -2, 1), hi=(3000, -6)))      # a bass cabinet
DI_CLEAN = dict(cut=9000, eq={})                                                          # straight in: the pickup as it is
def AMP(mix, drive, kind, tone=.7): return DI(mix, drive, kind, tone)                    # the amp's gain stage: one of the distortions
SLAP = lambda m=.18: DL(m, 1, .12, 1, 5000)                                              # one slapback echo
SPRING = RV(.22, 1.8, .35, .7)                                                           # a bright, boingy small reverb

rows, TAGS = [], {}
def G(cat, name, model, tags, oct=2, level=.8, cut=None, q=.06, key=.45, vel=.12, env=None, solo=False, seq=None, pattern='', amp=None, cab=None, **k):
    """One guitar sound: the model's knobs by name, an amp (a distortion) and a cabinet (an EQ and the low-pass's top) for an
    electric, the rest are settings merged in. Every guitar sound goes under the Guitars subcategory, bass guitars too."""
    knobs = {n: k.pop(n) for n in list(k) if n in I.MODELS[model][0]}
    if cab is None: cab = DI_CLEAN if model in ELECTRIC else dict(cut=11000, eq={})
    if cut is None: cut = cab['cut']
    if env is None: env = STRUCK(600)
    s = S(INS(model, level, oct, **knobs), LPF(cut, q, key, vel), env, SOLO if solo else {}, seq or {}, cab['eq'], amp or {}, k)
    rows.append(row(cat, 1 if seq else 0, name, s, pattern, 0, '', sub='Guitars')); TAGS[name] = tags

# ================================================================ the classics: one of each guitar, as it is heard most
G(PLUCKS, 'Nylon Guitar', NYLON, 'Chillout, Pop; Guitar', Pick=.3, Position=.5, Mute=.3, Body=.5, Human=.35, Strum=.35, **ROOM)
G(PLUCKS, 'Steel Guitar', STEEL, 'Pop, Chillout; Guitar', Pick=.6, Position=.5, Mute=.3, Body=.5, Human=.35, Strum=.35, cut=13000, **ROOM)
G(PLUCKS, 'Parlour Guitar', PARLOUR, 'Chillout, Pop; Guitar', Pick=.5, Position=.5, Mute=.3, Body=.55, Human=.35, Strum=.3, cut=12000, **ROOM)
G(PLUCKS, 'Twelve String', TWELVE, 'Pop, Chillout; Guitar', Pick=.6, Position=.5, Mute=.3, Body=.5, Human=.3, Strum=.45, cut=13000, **CHAMBER)
G(PLUCKS, 'Ukulele', UKE, 'Pop, Chillout; Guitar', Pick=.35, Position=.5, Mute=.3, Body=.5, Human=.3, Strum=.45, cut=12000, **ROOM)
G(PLUCKS, 'Mandolin', MANDO, 'Cinematic, Pop; Guitar', Pick=.7, Position=.5, Mute=.3, Body=.5, Human=.35, Strum=.35, cut=13000, **ROOM)
G(PLUCKS, 'Banjo', BANJO, 'Pop, Disco & Funk; Guitar', Pick=.75, Position=.5, Mute=.3, Body=.5, Human=.4, Strum=.3, cut=13000, **STUDIO)
G(PLUCKS, 'Single Coil Clean', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.6, Pickup=.5, Mute=.3, Tone=.7, Human=.3, Strum=.3, cab=TWIN, **SPRING)
G(PLUCKS, 'Humbucker Clean', HUMB, 'Pop, Chillout; Guitar', Pick=.6, Pickup=.4, Mute=.3, Tone=.6, Human=.3, Strum=.3, cab=COMBO, **ROOM)
G(PLUCKS, 'Jazz Guitar', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.45, Pickup=.2, Mute=.3, Tone=.4, Human=.25, Strum=.25, cab=COMBO, **ROOM)
G(PLUCKS, 'Chorus Guitar', SINGLE, 'New Wave, Pop; Guitar', Pick=.65, Pickup=.45, Mute=.3, Tone=.7, Human=.3, Strum=.35, cab=TWIN, **S(CH(.5, WIDE), ROOM))
G(PLUCKS, 'Crunch Rhythm', HUMB, 'Pop, Synthwave; Guitar', Pick=.7, Pickup=.6, Mute=.35, Tone=.65, Human=.35, Strum=.4, amp=AMP(.22, .3, TUBE, .7), cab=COMBO, **ROOM)
G(PLUCKS, 'Palm Mute Chug', HUMB, 'Hardstyle, Synthwave; Guitar', Pick=.85, Pickup=.8, Mute=.7, Tone=.6, Human=.4, Strum=.1, amp=AMP(.3, .5, DIODE, .55), cab=STACK, HiPass=80, **S(STUDIO, GLUE))
G(LEAD, 'Overdriven Lead', HUMB, 'Pop, Synthwave; Guitar', Pick=.75, Pickup=.7, Mute=.3, Tone=.6, Human=.35, Strum=0, amp=AMP(.28, .45, OVER, .65), cab=COMBO, solo=True, Glide=60, **S(ECHO(.2, 3, .35), HALL))
G(PLUCKS, 'Fuzz Guitar', SINGLE, 'Hip Hop, Disco & Funk; Guitar', Pick=.7, Pickup=.5, Mute=.3, Tone=.55, Human=.35, Strum=.3, amp=AMP(.3, .45, FUZZ, .5), cab=COMBO, **ROOM)
G(BASS, 'Fingered Electric Bass', HUMB, 'Disco & Funk, Pop; Guitar', Pick=.25, Pickup=.35, Mute=.3, Tone=.45, Human=.2, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(300), **LOW)
G(BASS, 'Pick Electric Bass', HUMB, 'Pop, New Wave; Guitar', Pick=.8, Pickup=.55, Mute=.3, Tone=.6, Human=.35, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(300), **LOW)
G(BASS, 'Muted Electric Bass', HUMB, 'Hip Hop, Disco & Funk; Guitar', Pick=.5, Pickup=.4, Mute=.68, Tone=.4, Human=.25, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(200), **LOW)
G(PLUCKS, 'Muted Nylon', NYLON, 'Hip Hop, Chillout; Guitar', Pick=.3, Position=.45, Mute=.68, Body=.55, Human=.4, Strum=.3, cut=8000, env=STRUCK(300), **ROOM)
G(PLUCKS, 'Bright Steel Strum', STEEL, 'Pop, House; Guitar', Pick=.85, Position=.7, Mute=.3, Body=.45, Human=.4, Strum=.6, cut=15000, **S(CH(.15, SPACED), PLATE))
G(LEAD, 'Slide Guitar', SINGLE, 'Chillout, Pop; Guitar', Pick=.55, Pickup=.3, Mute=.2, Tone=.55, Human=.3, Strum=0, cab=COMBO, solo=True, Glide=110, amp=AMP(.12, .2, TUBE, .7), **S(ROOM, ECHO(.15, 3, .35)))
G(LEAD, 'Nylon Lead', NYLON, 'Chillout, Pop; Guitar', Pick=.45, Position=.5, Mute=.25, Body=.5, Human=.3, Strum=0, cut=10000, solo=True, Glide=40, **HALL)
G(PLUCKS, 'Twangy Pick', SINGLE, 'Pop, Cinematic; Guitar', Pick=1, Pickup=.9, Mute=.3, Tone=.85, Human=.4, Strum=.3, oct=3, cab=TWIN, **S(SLAP(.2), SPRING))
G(PLUCKS, 'Echo Nylon', NYLON, 'Chillout, Ambient; Guitar', Pick=.4, Position=.5, Mute=.25, Body=.5, Human=.25, Strum=.3, **S(HALL, DL(.28, 4, .42, 1, 3500)))
G(PLUCKS, 'Echo Steel', STEEL, 'Ambient, Chillout; Guitar', Pick=.5, Position=.5, Mute=.25, Body=.5, Human=.25, Strum=.3, **S(HALL, DL(.3, 4, .5, 1, 3000)))
G(PLUCKS, 'Lo-fi Guitar', NYLON, 'Hip Hop, Chillout; Guitar', Pick=.25, Position=.45, Mute=.45, Body=.7, Human=.45, Strum=.3, cut=2200, **S(LOFIFX(250), TREM(.1, 3), ROOM))
G(PLUCKS, 'Midnight Guitar', SINGLE, 'Synthwave, New Wave; Guitar', Pick=.6, Pickup=.4, Mute=.25, Tone=.6, Human=.3, Strum=.4, cab=TWIN, **S(CH(.4, JUNE12), PLATE, DL(.25, 3, .4, 1, 3500)))
G(PLUCKS, 'Deep House Guitar', NYLON, 'House, Chillout; Guitar', Pick=.4, Position=.5, Mute=.35, Body=.5, Human=.3, Strum=.3, HiPass=150, **S(PLATE, ECHO(.25, 3, .4)))
G(PLUCKS, 'Supersaw Strum', STEEL, 'Trance, Pop; Guitar', Pick=.7, Position=.6, Mute=.3, Body=.45, Human=.35, Strum=.5, cut=13000, **S(SAWS(.14, 7, .22), PLATE))
G(PLUCKS, 'Nylon and Saws', NYLON, 'Progressive, House; Guitar', Pick=.45, Position=.5, Mute=.35, Body=.5, Human=.25, Strum=.35, **S(SAWS(.14, 5, .18), HALL, ECHO(.15, 3, .35)))

# ================================================================ acoustics: how they are played and recorded
G(PLUCKS, 'Fingerstyle Nylon', NYLON, 'Chillout, Pop; Guitar', Pick=.15, Position=.45, Mute=.3, Body=.55, Human=.4, Strum=.25, cut=9000, **ROOM)
G(PLUCKS, 'Flamenco Nylon', NYLON, 'Pop, Cinematic; Guitar', Pick=.55, Position=.75, Mute=.32, Body=.4, Human=.6, Strum=.65, cut=13000, vel=.2, **STUDIO)
G(PLUCKS, 'Warm Nylon Close', NYLON, 'Chillout, Hip Hop; Guitar', Pick=.2, Position=.35, Mute=.3, Body=.75, Human=.5, Strum=.3, cut=7000, **RV(.06, .8, .3, .5))
G(PLUCKS, 'Nylon Over The Neck', NYLON, 'Ambient, Chillout; Guitar', Pick=.1, Position=.1, Mute=.28, Body=.6, Human=.3, Strum=.3, cut=6000, **CHAMBER)
G(PLUCKS, 'Nylon Harmonics', NYLON, 'Ambient, Cinematic; Guitar', Pick=.3, Position=.02, Mute=.1, Body=.3, Human=.2, Strum=.2, oct=3, cut=9000, **S(HALL, ECHO(.2, 4, .4)))
G(PLUCKS, 'Nylon Dead Notes', NYLON, 'Hip Hop, House; Guitar', Pick=.5, Position=.5, Mute=1, Body=.5, Human=.7, Strum=.4, cut=9000, env=STRUCK(200), **STUDIO)
G(PLUCKS, 'Classical Hall Nylon', NYLON, 'Cinematic, Chillout; Guitar', Pick=.25, Position=.45, Mute=.25, Body=.5, Human=.3, Strum=.3, cut=10000, **BIGHALL)
G(PLUCKS, 'Nylon Reverb Wash', NYLON, 'Ambient, Chillout; Guitar', Pick=.3, Position=.4, Mute=.2, Body=.5, Human=.2, Strum=.35, cut=8000, env=STRUCK(1800), **S(RV(.45, 6.5, .92, .4), ECHO(.15, 4, .4)))
G(PLUCKS, 'Steel Fingerpicked', STEEL, 'Chillout, Pop; Guitar', Pick=.2, Position=.45, Mute=.3, Body=.55, Human=.4, Strum=.25, cut=11000, **ROOM)
G(PLUCKS, 'Steel Near The Bridge', STEEL, 'Pop, Disco & Funk; Guitar', Pick=.8, Position=.9, Mute=.3, Body=.45, Human=.45, Strum=.3, cut=15000, **STUDIO)
G(PLUCKS, 'Steel Palm Muted', STEEL, 'Pop, Hip Hop; Guitar', Pick=.7, Position=.6, Mute=.65, Body=.5, Human=.4, Strum=.3, cut=10000, env=STRUCK(300), **ROOM)
G(PLUCKS, 'Big Body Steel', STEEL, 'Pop, Cinematic; Guitar', Pick=.55, Position=.45, Mute=.3, Body=.95, Human=.35, Strum=.4, cut=12000, **CHAMBER)
G(PLUCKS, 'Campfire Strum', STEEL, 'Pop, Chillout; Guitar', Pick=.5, Position=.4, Mute=.32, Body=.6, Human=.45, Strum=.8, cut=11000, **ROOM)
G(PLUCKS, 'Steel Dead Notes', STEEL, 'Disco & Funk, House; Guitar', Pick=.8, Position=.6, Mute=1, Body=.5, Human=.8, Strum=.5, cut=12000, env=STRUCK(200), **STUDIO)
G(PLUCKS, 'Steel Harmonics', STEEL, 'Ambient, Cinematic; Guitar', Pick=.4, Position=.02, Mute=.1, Body=.3, Human=.2, Strum=.2, oct=3, cut=12000, **S(HALL, ECHO(.2, 4, .4)))
G(PLUCKS, 'Dusty Steel', STEEL, 'Hip Hop, Chillout; Guitar', Pick=.5, Position=.5, Mute=.4, Body=.6, Human=.5, Strum=.3, cut=3000, **S(LOFIFX(180), DI(.08, .2, TAPE, .5), ROOM))
G(PLUCKS, 'Steel Shimmer', STEEL, 'Pop, Ambient; Guitar', Pick=.6, Position=.55, Mute=.25, Body=.5, Human=.3, Strum=.45, cut=13000, **S(CH(.3, SPACED), PLATE, ECHO(.18, 3, .35)))
G(PLUCKS, 'Drifting Nylon', NYLON, 'Ambient, Cinematic; Guitar', Pick=.35, Position=.45, Mute=.15, Body=.5, Human=.2, Strum=.35, env=STRUCK(1800), **S(RV(.45, 6.5, .92, .4), DL(.25, 5, .5, 1, 2500)))
G(PLUCKS, 'Resonator Steel', PARLOUR, 'Pop, Chillout; Guitar', Pick=.85, Position=.65, Mute=.3, Body=.85, Human=.45, Strum=.35, cut=14000, **S(EQ(b1=(2800, 3, 2)), STUDIO))
G(PLUCKS, 'Parlour Fingerstyle', PARLOUR, 'Chillout, Pop; Guitar', Pick=.2, Position=.45, Mute=.3, Body=.6, Human=.4, Strum=.25, cut=10000, **ROOM)
G(PLUCKS, 'Parlour Blues', PARLOUR, 'Hip Hop, Chillout; Guitar', Pick=.6, Position=.7, Mute=.4, Body=.6, Human=.5, Strum=.35, cut=9000, **S(DI(.06, .15, TAPE, .55), ROOM))
G(PLUCKS, 'Travel Guitar', PARLOUR, 'Pop, Chillout; Guitar', Pick=.8, Position=.78, Mute=.35, Body=.15, Human=.5, Strum=.4, cut=14000, **S(EQ(b1=(3000, 3, 1.5), lo=(200, -3)), RV(.08, .9, .3, .5)))
G(PLUCKS, 'Twelve String Jangle', TWELVE, 'New Wave, Pop; Guitar', Pick=.75, Position=.65, Mute=.3, Body=.45, Human=.35, Strum=.55, cut=15000, **S(CH(.1, SPACED), PLATE, GLUE))
G(PLUCKS, 'Twelve String Soft', TWELVE, 'Chillout, Ambient; Guitar', Pick=.3, Position=.4, Mute=.28, Body=.6, Human=.3, Strum=.4, cut=9000, **CHAMBER)
G(PLUCKS, 'Twelve String Wash', TWELVE, 'Ambient, Cinematic; Guitar', Pick=.5, Position=.5, Mute=.15, Body=.5, Human=.25, Strum=.6, cut=11000, env=STRUCK(2000), **S(RV(.5, 7, .95, .4), DL(.25, 4, .5, 1, 3000)))
G(PLUCKS, 'Ukulele Strum', UKE, 'Pop, Chillout; Guitar', Pick=.3, Position=.4, Mute=.32, Body=.5, Human=.35, Strum=.75, cut=12000, **ROOM)
G(PLUCKS, 'Ukulele Soft', UKE, 'Chillout, Ambient; Guitar', Pick=.15, Position=.4, Mute=.3, Body=.6, Human=.3, Strum=.4, cut=9000, **CHAMBER)
G(PLUCKS, 'Muted Ukulele', UKE, 'Pop, Hip Hop; Guitar', Pick=.4, Position=.5, Mute=.7, Body=.5, Human=.4, Strum=.5, cut=10000, env=STRUCK(200), **STUDIO)
G(PLUCKS, 'Mandolin Pick', MANDO, 'Pop, Cinematic; Guitar', Pick=.85, Position=.6, Mute=.3, Body=.5, Human=.4, Strum=.3, cut=14000, **STUDIO)
G(PLUCKS, 'Mandolin Soft', MANDO, 'Chillout, Cinematic; Guitar', Pick=.4, Position=.4, Mute=.3, Body=.6, Human=.3, Strum=.4, cut=10000, **HALL)
G(PLUCKS, 'Mandolin Chop', MANDO, 'Pop, Disco & Funk; Guitar', Pick=.8, Position=.6, Mute=.8, Body=.5, Human=.5, Strum=.4, cut=12000, env=STRUCK(150), **STUDIO)
G(PLUCKS, 'Banjo Pick', BANJO, 'Pop, Chillout; Guitar', Pick=1, Position=.85, Mute=.38, Body=.35, Human=.5, Strum=.3, cut=16000, **S(SLAP(.15), RV(.08, .8, .3, .6)))
G(PLUCKS, 'Clawhammer Banjo', BANJO, 'Pop, Chillout; Guitar', Pick=.4, Position=.35, Mute=.4, Body=.6, Human=.5, Strum=.4, cut=10000, **ROOM)
G(PLUCKS, 'Muted Banjo', BANJO, 'Hip Hop, Pop; Guitar', Pick=.7, Position=.5, Mute=.7, Body=.5, Human=.4, Strum=.3, cut=10000, env=STRUCK(200), **STUDIO)
G(PLUCKS, 'Cinematic Nylon', NYLON, 'Cinematic, Ambient; Guitar', Pick=.2, Position=.3, Mute=.15, Body=.65, Human=.25, Strum=.5, cut=6500, env=STRUCK(1500), **S(SINE(.1, 3), CH(.2, SPACED), BIGHALL, DL(.3, 5, .55, 1, 2500)))
G(PLUCKS, 'Cinematic Mandolin', MANDO, 'Cinematic, Trance; Guitar', Pick=.7, Position=.5, Mute=.3, Body=.5, Human=.3, Strum=.35, cut=12000, **S(BIGHALL, ECHO(.2, 3, .35)))

# ================================================================ electrics, clean
G(PLUCKS, 'Neck Pickup Warm', HUMB, 'Chillout, Hip Hop; Guitar', Pick=.5, Pickup=.1, Mute=.3, Tone=.45, Human=.3, Strum=.3, cab=COMBO, **ROOM)
G(PLUCKS, 'Bridge Pickup Twang', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.75, Pickup=.95, Mute=.3, Tone=.8, Human=.35, Strum=.3, cab=TWIN, **SPRING)
G(PLUCKS, 'Country Twang', SINGLE, 'Pop, Chillout; Guitar', Pick=.8, Pickup=.85, Mute=.35, Tone=.8, Human=.4, Strum=.3, cab=TWIN, amp=AMP(.1, .2, TUBE, .75), **S(SLAP(.22), SPRING, PUNCH))
G(PLUCKS, 'Surf Guitar', SINGLE, 'Pop, Synthwave; Guitar', Pick=.8, Pickup=.8, Mute=.3, Tone=.75, Human=.35, Strum=.3, cab=TWIN, **S(TREM(.3, 5.5), RV(.35, 2.2, .4, .75)))
G(PLUCKS, 'Funk Single Coil', SINGLE, 'Disco & Funk, House; Guitar', Pick=.85, Pickup=.75, Mute=.45, Tone=.8, Human=.45, Strum=.4, cab=TWIN, env=STRUCK(250), **S(STUDIO, PUNCH))
G(PLUCKS, 'Jazz Box Ballad', JAZZ, 'Chillout, Cinematic; Guitar', Pick=.3, Pickup=.15, Mute=.25, Tone=.35, Human=.2, Strum=.25, cab=COMBO, **HALL)
G(PLUCKS, 'Jazz Comping', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.5, Pickup=.2, Mute=.45, Tone=.45, Human=.3, Strum=.35, cab=COMBO, env=STRUCK(300), **ROOM)
G(PLUCKS, 'Mellow Jazz Tone', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.35, Pickup=.1, Mute=.3, Tone=.2, Human=.2, Strum=.25, cab=COMBO, **RV(.12, 1.4, .45, .4))
G(PLUCKS, 'Jazz Box Bright', JAZZ, 'Disco & Funk, Pop; Guitar', Pick=.65, Pickup=.5, Mute=.3, Tone=.75, Human=.3, Strum=.3, cab=TWIN, **ROOM)
G(PLUCKS, 'Rockabilly Slap', JAZZ, 'Pop, Disco & Funk; Guitar', Pick=.8, Pickup=.6, Mute=.4, Tone=.7, Human=.4, Strum=.35, cab=TWIN, amp=AMP(.1, .2, TUBE, .75), **S(SLAP(.28), SPRING))
G(PLUCKS, 'Palm Muted Clean', SINGLE, 'Pop, Synthwave; Guitar', Pick=.7, Pickup=.7, Mute=.68, Tone=.65, Human=.35, Strum=.2, cab=COMBO, env=STRUCK(250), **S(SLAP(.12), ROOM))
G(PLUCKS, 'Clean Dotted Echo', SINGLE, 'Pop, Ambient; Guitar', Pick=.6, Pickup=.5, Mute=.3, Tone=.7, Human=.3, Strum=.3, cab=TWIN, **S(DL(.3, 5, .45, 1, 4000), PLATE))
G(PLUCKS, 'Ambient Clean', HUMB, 'Ambient, Chillout; Guitar', Pick=.45, Pickup=.3, Mute=.2, Tone=.55, Human=.25, Strum=.35, cab=TWIN, env=STRUCK(1500), **S(RV(.45, 6, .92, .45), DL(.28, 4, .5, 1, 3000)))
G(PLUCKS, 'Reggae Skank', SINGLE, 'Chillout, Techno; Guitar', Pick=.65, Pickup=.6, Mute=.55, Tone=.6, Human=.35, Strum=.5, cab=SMALL, env=STRUCK(180), HiPass=250, **S(SPRING, GLUE))
G(PLUCKS, 'Eighties Chorus Clean', SINGLE, 'Synthwave, New Wave; Guitar', Pick=.65, Pickup=.5, Mute=.3, Tone=.75, Human=.3, Strum=.4, cab=TWIN, **S(CH(.55, JUNE12), PLATE, GLUE))
G(PLUCKS, 'Phaser Clean', HUMB, 'Disco & Funk, Chillout; Guitar', Pick=.6, Pickup=.5, Mute=.35, Tone=.6, Human=.3, Strum=.35, cab=COMBO, **S(PH(.4, .3, .7, .4), ROOM))
G(PLUCKS, 'Tremolo Clean', SINGLE, 'Chillout, Synthwave; Guitar', Pick=.55, Pickup=.4, Mute=.3, Tone=.65, Human=.3, Strum=.3, cab=COMBO, **S(TREM(.4, 4), SPRING))
G(PLUCKS, 'Compressed Clean', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.65, Pickup=.6, Mute=.3, Tone=.7, Human=.3, Strum=.3, cab=TWIN, **S(PUNCH, STUDIO))
G(PLUCKS, 'Shimmer Clean', HUMB, 'Ambient, Pop; Guitar', Pick=.5, Pickup=.4, Mute=.25, Tone=.65, Human=.25, Strum=.4, cab=TWIN, **S(SINE(.08, 3), CH(.25, SPACED), RV(.4, 5, .9, .5)))
G(PLUCKS, 'Neo Soul Clean', HUMB, 'Hip Hop, Chillout; Guitar', Pick=.45, Pickup=.3, Mute=.3, Tone=.5, Human=.25, Strum=.35, cab=COMBO, **S(CH(.2, JUNE2), RV(.18, 1.8, .5, .5)))
G(PLUCKS, 'Indie Jangle', SINGLE, 'Pop, New Wave; Guitar', Pick=.75, Pickup=.7, Mute=.3, Tone=.8, Human=.4, Strum=.5, cab=TWIN, **S(DI(.06, .15, TAPE, .6), SPRING))
G(PLUCKS, 'Lo-fi Electric', JAZZ, 'Hip Hop, Chillout; Guitar', Pick=.5, Pickup=.3, Mute=.4, Tone=.4, Human=.35, Strum=.3, cab=SMALL, cut=2800, **S(LOFIFX(200), TREM(.12, 3.5), ROOM))
G(PLUCKS, 'Hollow Body Dark', JAZZ, 'Chillout, Cinematic; Guitar', Pick=.3, Pickup=.05, Mute=.28, Tone=.1, Human=.2, Strum=.3, cab=COMBO, **RV(.15, 1.6, .5, .4))
G(PLUCKS, 'Electric Dead Notes', SINGLE, 'Disco & Funk, House; Guitar', Pick=.8, Pickup=.7, Mute=1, Tone=.7, Human=.8, Strum=.5, cab=TWIN, env=STRUCK(150), **STUDIO)
G(PLUCKS, 'Electric Harmonics', SINGLE, 'Ambient, Pop; Guitar', Pick=.6, Pickup=.5, Mute=.15, Tone=.8, Human=.2, Strum=.2, oct=3, cab=TWIN, **S(ECHO(.25, 4, .45), HALL))
G(PLUCKS, 'Dream Pop Clean', SINGLE, 'Ambient, New Wave; Guitar', Pick=.55, Pickup=.4, Mute=.25, Tone=.7, Human=.25, Strum=.45, cab=TWIN, **S(CH(.45, WIDE), DL(.3, 4, .5, 1, 3500), RV(.4, 5, .9, .5)))

# ================================================================ electrics, driven: a distortion as the amp, each sound its own type
G(PLUCKS, 'Overdriven Rhythm', HUMB, 'Pop, Synthwave; Guitar', Pick=.7, Pickup=.6, Mute=.35, Tone=.6, Human=.35, Strum=.45, amp=AMP(.25, .4, OVER, .65), cab=COMBO, **ROOM)
G(PLUCKS, 'Warm Tube Rhythm', HUMB, 'Chillout, Pop; Guitar', Pick=.6, Pickup=.4, Mute=.35, Tone=.5, Human=.3, Strum=.4, amp=AMP(.18, .25, TUBE, .6), cab=COMBO, **ROOM)
G(PLUCKS, 'Tube Edge Clean', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.65, Pickup=.6, Mute=.3, Tone=.7, Human=.3, Strum=.35, amp=AMP(.14, .25, TUBE, .7), cab=TWIN, **SPRING)
G(PLUCKS, 'Overdriven Single Coil', SINGLE, 'Pop, Hip Hop; Guitar', Pick=.7, Pickup=.8, Mute=.3, Tone=.7, Human=.35, Strum=.35, amp=AMP(.22, .35, OVER, .7), cab=COMBO, **ROOM)
G(PLUCKS, 'Metal Rhythm', HUMB, 'Hardstyle, Synthwave; Guitar', Pick=.9, Pickup=.9, Mute=.6, Tone=.65, Human=.4, Strum=.15, amp=AMP(.32, .6, DIODE, .5), cab=STACK, HiPass=90, **S(STUDIO, GLUE))
G(PLUCKS, 'Power Chord Stack', HUMB, 'Hardstyle, Pop; Guitar', Pick=.85, Pickup=.8, Mute=.32, Tone=.6, Human=.4, Strum=.3, amp=AMP(.3, .5, OVER, .55), cab=STACK, **S(O2(SAW, .1, 1), STUDIO, GLUE))
G(BASS, 'Drop Riff', HUMB, 'Hardstyle, Dubstep; Guitar', Pick=.9, Pickup=.9, Mute=.65, Tone=.55, Human=.4, Strum=.1, oct=1, amp=AMP(.3, .55, DIODE, .5), cab=STACK, env=STRUCK(200), **S(LOW, GLUE))
G(PLUCKS, 'Grunge Rhythm', HUMB, 'Pop, Hip Hop; Guitar', Pick=.8, Pickup=.7, Mute=.35, Tone=.5, Human=.45, Strum=.4, amp=AMP(.3, .55, FUZZ, .5), cab=STACK, **ROOM)
G(PLUCKS, 'Garage Fuzz', SINGLE, 'Hip Hop, Disco & Funk; Guitar', Pick=.75, Pickup=.7, Mute=.3, Tone=.6, Human=.4, Strum=.45, amp=AMP(.32, .5, FUZZ, .55), cab=SMALL, **ROOM)
G(BASS, 'Stoner Fuzz', HUMB, 'Hip Hop, Dubstep; Guitar', Pick=.7, Pickup=.5, Mute=.3, Tone=.35, Human=.35, Strum=.3, oct=1, amp=AMP(.35, .6, FUZZ, .4), cab=STACK, env=STRUCK(400), **S(LOW, ROOM))
G(PLUCKS, 'Bias Crunch', HUMB, 'Pop, Synthwave; Guitar', Pick=.7, Pickup=.6, Mute=.35, Tone=.6, Human=.35, Strum=.4, amp=AMP(.22, .4, BIAS, .6), cab=COMBO, **ROOM)
G(PLUCKS, 'Driven Jazz Box', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.55, Pickup=.3, Mute=.3, Tone=.45, Human=.3, Strum=.3, amp=AMP(.2, .3, TUBE, .55), cab=COMBO, **ROOM)
G(PLUCKS, 'Transformer Crunch', SINGLE, 'Disco & Funk, Pop; Guitar', Pick=.7, Pickup=.65, Mute=.35, Tone=.7, Human=.35, Strum=.35, amp=AMP(.2, .35, TRANSFORMER, .65), cab=COMBO, **STUDIO)
G(PLUCKS, 'Octave Fuzz', SINGLE, 'Hip Hop, Disco & Funk; Guitar', Pick=.75, Pickup=.8, Mute=.3, Tone=.6, Human=.35, Strum=.3, amp=AMP(.3, .5, OCT, .55), cab=COMBO, **ROOM)
G(PLUCKS, 'Wah Guitar', SINGLE, 'Disco & Funk, Hip Hop; Guitar', Pick=.75, Pickup=.7, Mute=.4, Tone=.75, Human=.35, Strum=.35, cut=1800, q=.45, key=.3, cab=dict(cut=1800, eq=COMBO['eq']), amp=AMP(.1, .2, TUBE, .7), **S(L1(.22, wave=1, filt=.6), STUDIO))
G(PLUCKS, 'Auto Wah Funk', SINGLE, 'Disco & Funk, House; Guitar', Pick=.8, Pickup=.7, Mute=.45, Tone=.75, Human=.4, Strum=.35, cut=900, q=.4, key=.3, cab=dict(cut=900, eq=COMBO['eq']), **S(dict(FEnv=.55, FDec=220, FSus=.1), STUDIO, PUNCH))
G(PLUCKS, 'Punk Downstrokes', HUMB, 'Pop, Hardstyle; Guitar', Pick=.9, Pickup=.85, Mute=.4, Tone=.65, Human=.45, Strum=.25, amp=AMP(.3, .5, OVER, .6), cab=STACK, **S(STUDIO, GLUE))
G(PLUCKS, 'Exciter Sparkle', SINGLE, 'Pop, Synthwave; Guitar', Pick=.6, Pickup=.25, Mute=.25, Tone=.95, Human=.25, Strum=.45, amp=AMP(.25, .4, EXCITER, .9), cab=TWIN, **S(SINE(.08, 3), CH(.4, WIDE), DL(.25, 5, .4, 1, 5000), PLATE))

# ================================================================ bass guitars
G(BASS, 'Flatwound Bass', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.2, Pickup=.2, Mute=.4, Tone=.25, Human=.2, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(300), **LOW)
G(BASS, 'Bright Pick Bass', HUMB, 'Pop, New Wave; Guitar', Pick=.9, Pickup=.7, Mute=.3, Tone=.8, Human=.4, Strum=0, oct=1, cab=dict(cut=5000, eq=BASSAMP['eq']), env=STRUCK(300), **S(LOW, PUNCH))
G(BASS, 'Driven Bass Guitar', HUMB, 'Pop, Hardstyle; Guitar', Pick=.7, Pickup=.6, Mute=.3, Tone=.6, Human=.35, Strum=0, oct=1, amp=AMP(.22, .4, TUBE, .55), cab=BASSAMP, env=STRUCK(300), **S(LOW, GLUE))
G(BASS, 'Fuzz Bass Guitar', HUMB, 'Hip Hop, Dubstep; Guitar', Pick=.75, Pickup=.65, Mute=.3, Tone=.5, Human=.35, Strum=0, oct=1, amp=AMP(.3, .55, FUZZ, .45), cab=BASSAMP, env=STRUCK(300), **S(LOW, GLUE))
G(BASS, 'Palm Mute Bass', HUMB, 'Hip Hop, Pop; Guitar', Pick=.6, Pickup=.5, Mute=.75, Tone=.5, Human=.35, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(120), **LOW)
G(BASS, 'Baritone Guitar', STEEL, 'Cinematic, Chillout; Guitar', Pick=.45, Position=.45, Mute=.3, Body=.55, Human=.25, Strum=.3, oct=1, cut=5000, env=STRUCK(400), **S(LOW, ROOM))
G(BASS, 'Nylon Low Strings', NYLON, 'Chillout, Ambient; Guitar', Pick=.3, Position=.4, Mute=.3, Body=.6, Human=.25, Strum=.3, oct=1, cut=3500, env=STRUCK(400), **LOW)
G(BASS, 'Dub Bass Guitar', JAZZ, 'Techno, Chillout; Guitar', Pick=.3, Pickup=.15, Mute=.45, Tone=.2, Human=.2, Strum=0, oct=1, cab=BASSAMP, cut=2500, env=STRUCK(300), **S(LOW, DUB(.1, 3, .4)))
G(BASS, 'Hip Hop Bass Guitar', HUMB, 'Hip Hop, Chillout; Guitar', Pick=.35, Pickup=.3, Mute=.4, Tone=.4, Human=.25, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(300), **S(LOW, DI(.08, .2, TAPE, .5)))
G(BASS, 'Synthwave Pick Bass', HUMB, 'Synthwave, New Wave; Guitar', Pick=.85, Pickup=.6, Mute=.35, Tone=.7, Human=.35, Strum=0, oct=1, cab=dict(cut=5000, eq=BASSAMP['eq']), env=STRUCK(300), **S(LOW, CH(.3, JUNE12), GLUE))
G(BASS, 'Disco Bass Guitar', HUMB, 'Disco & Funk, House; Guitar', Pick=.4, Pickup=.5, Mute=.35, Tone=.6, Human=.3, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(250), **S(LOW, PUNCH))
G(BASS, 'Octave Bass Guitar', HUMB, 'Disco & Funk, Hip Hop; Guitar', Pick=.6, Pickup=.5, Mute=.3, Tone=.5, Human=.3, Strum=0, oct=1, amp=AMP(.25, .4, OCT, .5), cab=BASSAMP, env=STRUCK(300), **LOW)
G(BASS, 'Fretless Guitar Bass', JAZZ, 'Chillout, Pop; Guitar', Pick=.2, Pickup=.25, Mute=.3, Tone=.35, Human=.2, Strum=0, oct=1, cab=BASSAMP, env=STRUCK(300), solo=True, Glide=70, **LOW)

# ================================================================ leads: one player, legato, a slide between notes
G(LEAD, 'Steel Slide', STEEL, 'Chillout, Cinematic; Guitar', Pick=.55, Position=.5, Mute=.2, Body=.5, Human=.3, Strum=0, cut=11000, solo=True, Glide=110, **S(ROOM, ECHO(.15, 3, .35)))
G(LEAD, 'Jazz Lead', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.5, Pickup=.2, Mute=.25, Tone=.4, Human=.3, Strum=0, cab=COMBO, solo=True, Glide=30, **ROOM)
G(LEAD, 'Clean Delay Lead', SINGLE, 'Pop, Ambient; Guitar', Pick=.6, Pickup=.5, Mute=.25, Tone=.7, Human=.3, Strum=0, cab=TWIN, solo=True, Glide=35, **S(DL(.3, 5, .45, 1, 4000), HALL))
G(LEAD, 'Blues Lead', SINGLE, 'Pop, Chillout; Guitar', Pick=.7, Pickup=.5, Mute=.25, Tone=.6, Human=.35, Strum=0, amp=AMP(.2, .35, TUBE, .65), cab=COMBO, solo=True, Glide=90, **S(SPRING))
G(LEAD, 'Fuzz Solo', SINGLE, 'Hip Hop, Pop; Guitar', Pick=.75, Pickup=.7, Mute=.25, Tone=.6, Human=.35, Strum=0, amp=AMP(.32, .55, FUZZ, .5), cab=COMBO, solo=True, Glide=70, **S(ECHO(.15, 3, .3), ROOM))
G(LEAD, 'Screaming Lead', HUMB, 'Hardstyle, Synthwave; Guitar', Pick=.85, Pickup=.9, Mute=.2, Tone=.7, Human=.35, Strum=0, amp=AMP(.32, .6, OVER, .6), cab=STACK, solo=True, Glide=80, **S(DL(.25, 3, .4, 1, 3500), HALL))
G(LEAD, 'Singing Lead', HUMB, 'Pop, Cinematic; Guitar', Pick=.7, Pickup=.3, Mute=.15, Tone=.5, Human=.3, Strum=0, amp=AMP(.25, .45, TUBE, .55), cab=COMBO, solo=True, Glide=100, **S(L1(.9, wave=0, pitch=12), DL(.3, 4, .5, 1, 3000), BIGHALL))
G(LEAD, 'Mandolin Lead', MANDO, 'Cinematic, Pop; Guitar', Pick=.8, Position=.5, Mute=.25, Body=.5, Human=.35, Strum=0, cut=13000, solo=True, Glide=25, **HALL)
G(LEAD, 'Banjo Lead', BANJO, 'Pop, Disco & Funk; Guitar', Pick=.85, Position=.55, Mute=.3, Body=.5, Human=.4, Strum=0, cut=14000, solo=True, Glide=20, **ROOM)
G(LEAD, 'Lap Steel', SINGLE, 'Chillout, Cinematic; Guitar', Pick=.6, Pickup=.75, Mute=.12, Tone=.75, Human=.25, Strum=0, cab=TWIN, solo=True, Glide=220, amp=AMP(.2, .35, TUBE, .6), **S(TREM(.32, 4.4), DL(.2, 4, .4, 1, 3500), RV(.35, 3.5, .75, .55)))
G(LEAD, 'Volume Swell Lead', HUMB, 'Ambient, Cinematic; Guitar', Pick=.5, Pickup=.3, Mute=.15, Tone=.55, Human=.2, Strum=0, cab=TWIN, env=STRUCK(1200, 9000, att=320), solo=True, Glide=90, **S(DL(.3, 4, .5, 1, 3000), BIGHALL))
G(LEAD, 'Nylon Harmonic Lead', NYLON, 'Ambient, Chillout; Guitar', Pick=.3, Position=.03, Mute=.15, Body=.3, Human=.2, Strum=0, oct=3, cut=9000, solo=True, Glide=30, **S(HALL, ECHO(.2, 4, .4)))
G(LEAD, 'Country Bender', SINGLE, 'Pop, Chillout; Guitar', Pick=.8, Pickup=.85, Mute=.3, Tone=.8, Human=.4, Strum=0, cab=TWIN, solo=True, Glide=55, amp=AMP(.1, .2, TUBE, .75), **S(SLAP(.2), SPRING, PUNCH))

# ================================================================ pads: the strings sit in long tails, swelling in where the amp envelope says so
G(PAD, 'Guitar Swell Pad', HUMB, 'Ambient, Cinematic; Guitar', Pick=.45, Pickup=.3, Mute=.1, Tone=.55, Human=.15, Strum=.6, cab=TWIN, env=STRUCK(2500, 9000, att=600), **S(CH(.3, SPACED), DL(.3, 5, .55, 1, 3000), RV(.5, 8, .95, .45)))
G(PAD, 'Shimmer Guitar Pad', SINGLE, 'Ambient, Trance; Guitar', Pick=.5, Pickup=.4, Mute=.1, Tone=.75, Human=.15, Strum=.7, cab=TWIN, env=STRUCK(3000, 9000, att=300), **S(SINE(.12, 3), DL(.35, 5, .6, 1, 3500), RV(.55, 9, .97, .5)))
G(PAD, 'Nylon Cloud', NYLON, 'Ambient, Chillout; Guitar', Pick=.3, Position=.35, Mute=.1, Body=.55, Human=.15, Strum=.7, cut=7000, env=STRUCK(3000, 9000, att=400), **S(DL(.3, 5, .55, 1, 2500), RV(.55, 8, .95, .4)))
G(PAD, 'Jazz Box Haze', JAZZ, 'Ambient, Chillout; Guitar', Pick=.3, Pickup=.1, Mute=.1, Tone=.3, Human=.15, Strum=.6, cab=COMBO, env=STRUCK(3000, 9000, att=500), **S(CH(.25, JUNE2), DL(.28, 6, .55, 1, 2200), RV(.5, 7, .95, .35)))
G(PAD, 'Reverse Guitar Pad', SINGLE, 'Ambient, Cinematic; Guitar', Pick=.6, Pickup=.5, Mute=.15, Tone=.7, Human=.25, Strum=.5, cab=TWIN, env=STRUCK(400, 9000, att=1400), **S(DL(.25, 4, .45, 1, 3500), HALL))
G(PAD, 'Twelve String Bed', TWELVE, 'Ambient, Pop; Guitar', Pick=.5, Position=.45, Mute=.1, Body=.5, Human=.2, Strum=.8, cut=10000, env=STRUCK(3000, 9000, att=250), **S(CH(.35, SPACED), DL(.3, 5, .55, 1, 3000), RV(.5, 8, .95, .45)))
G(PAD, 'Tremolo Guitar Bed', HUMB, 'Chillout, Synthwave; Guitar', Pick=.5, Pickup=.3, Mute=.12, Tone=.5, Human=.15, Strum=.6, cab=COMBO, env=STRUCK(2500, 9000, att=200), **S(TREM(.35, 3.2), DL(.25, 4, .5, 1, 3000), RV(.45, 6, .92, .45)))
G(PAD, 'Harmonics Halo', STEEL, 'Ambient, Cinematic; Guitar', Pick=.4, Position=.02, Mute=.1, Body=.3, Human=.15, Strum=.7, oct=3, cut=11000, env=STRUCK(3000, 9000, att=500), **S(DL(.35, 5, .6, 1, 4000), RV(.55, 9, .97, .5)))
G(PAD, 'Driven Guitar Wall', HUMB, 'Cinematic, Synthwave; Guitar', Pick=.7, Pickup=.6, Mute=.12, Tone=.55, Human=.2, Strum=.5, amp=AMP(.25, .45, OVER, .55), cab=STACK, env=STRUCK(2500, 9000, att=400), **S(CH(.3, WIDE), RV(.45, 6, .92, .4)))

# ================================================================ sequences: picking patterns, strums, chops, arps and loops
G(PLUCKS, 'Highlife Guitar', SINGLE, 'House, Pop; Guitar', Pick=.6, Pickup=.6, Mute=.4, Tone=.75, Human=.3, Strum=0, cab=TWIN, seq=SQ(3, 16, 50), pattern='0! 7 12 7 . 7 12 7 0! 7 12 . 14 12 7 5', **SPRING)
G(PLUCKS, 'Funk Guitar Chops', SINGLE, 'Disco & Funk, House; Guitar', Pick=.8, Pickup=.7, Mute=.6, Tone=.8, Human=.45, Strum=0, cab=TWIN, env=STRUCK(120), seq=SQ(3, 16, 35, 10), pattern='0! . 0 0 . 0 . 0! . 0 . 0 0 . 0 .', **S(PH(.15, .5, .5, .3), STUDIO, PUNCH))
G(PLUCKS, 'Dub Guitar Skank', SINGLE, 'Techno, Chillout; Guitar', Pick=.6, Pickup=.6, Mute=.6, Tone=.6, Human=.3, Strum=0, cab=SMALL, env=STRUCK(150), seq=SQ(3, 16, 40), pattern='. . 0! . . . 0! . . . 0! . . . 0! .', HiPass=300, **S(DUB(.3, 3, .55), SPRING, GLUE))
G(PLUCKS, 'Nylon Arp', NYLON, 'Chillout, Pop; Guitar', Pick=.4, Position=.5, Mute=.3, Body=.5, Human=.25, Strum=0, seq=ARP(UPDOWN, 2, rate=3, gate=80), **S(ROOM, ECHO(.12, 3, .3)))
G(PLUCKS, 'Fingerpicked Nylon', NYLON, 'Chillout, Pop; Guitar', Pick=.2, Position=.45, Mute=.3, Body=.55, Human=.3, Strum=0, seq=SQ(3, 16, 90), pattern='0! 7 12 7 3 7 12 7 0! 7 12 7 5 7 12 7', **ROOM)
G(PLUCKS, 'Hip Hop Nylon Loop', NYLON, 'Hip Hop, Chillout; Guitar', Pick=.4, Position=.45, Mute=.35, Body=.55, Human=.35, Strum=0, cut=5000, seq=SQ(3, 16, 80, 15), pattern='0! . 3 . 7 . 10 . 12! . 10 . 7 . 3 .', **ROOM)
G(PLUCKS, 'Nylon Bossa', NYLON, 'Chillout, Pop; Guitar', Pick=.3, Position=.45, Mute=.38, Body=.55, Human=.3, Strum=0, seq=SQ(3, 16, 70), pattern='0! . 0 . 0 0 . 0 . 0 0 . 0 . 0 .', **ROOM)
G(PLUCKS, 'Steel Shuffle', STEEL, 'Pop, Disco & Funk; Guitar', Pick=.6, Position=.5, Mute=.35, Body=.5, Human=.35, Strum=0, cut=11000, seq=SQ(3, 16, 60, 25), pattern='0! . 0 . 7 . 0 . 0! . 0 . 9 . 7 .', **ROOM)
G(PLUCKS, 'Steel Arp', STEEL, 'Pop, Trance; Guitar', Pick=.6, Position=.55, Mute=.3, Body=.45, Human=.3, Strum=0, cut=12000, seq=ARP(UP, 2, rate=3, gate=60), **S(PLATE, ECHO(.18, 3, .35)))
G(PLUCKS, 'New Wave Pick Arp', SINGLE, 'New Wave, Synthwave; Guitar', Pick=.75, Pickup=.7, Mute=.5, Tone=.75, Human=.35, Strum=0, cab=TWIN, env=STRUCK(150), seq=ARP(UP, 2, rate=3, gate=35), **S(CH(.4, JUNE1), SPRING))
G(PLUCKS, 'Pop Strum Pattern', STEEL, 'Pop, Chillout; Guitar', Pick=.7, Position=.6, Mute=.3, Body=.45, Human=.4, Strum=0, cut=13000, seq=SQ(3, 16, 70), pattern='0! . 0 . 0 0 . 0 0! . 0 . 0 0 . 0', **S(CH(.2, SPACED), ROOM))
G(PLUCKS, 'Mandolin Tremolo', MANDO, 'Cinematic, Pop; Guitar', Pick=.6, Position=.5, Mute=.3, Body=.5, Human=.3, Strum=0, cut=10000, seq=SQ(5, 16, 45), pattern='0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0', **ROOM)
G(PLUCKS, 'Travis Picking', STEEL, 'Pop, Chillout; Guitar', Pick=.25, Position=.45, Mute=.32, Body=.55, Human=.4, Strum=0, cut=11000, seq=SQ(3, 16, 85), pattern='0! 12 7 12 4 12 7 12 0! 12 7 12 4 12 7 12', **ROOM)
G(PLUCKS, 'Banjo Roll', BANJO, 'Pop, Chillout; Guitar', Pick=.8, Position=.5, Mute=.3, Body=.5, Human=.4, Strum=0, cut=13000, seq=SQ(3, 16, 80), pattern='0! 7 12 7 12 0 7 12 0! 7 12 7 12 0 7 12', **ROOM)
G(PLUCKS, 'Bluegrass Banjo', BANJO, 'Pop, Disco & Funk; Guitar', Pick=.85, Position=.55, Mute=.3, Body=.5, Human=.45, Strum=0, cut=14000, seq=SQ(4, 16, 70), pattern='0! 4 7 12 7 4 0 7 0! 4 7 12 16 12 7 4', **STUDIO)
G(PLUCKS, 'Mandolin Offbeat Chop', MANDO, 'Pop, Disco & Funk; Guitar', Pick=.8, Position=.6, Mute=.8, Body=.5, Human=.5, Strum=0, cut=12000, env=STRUCK(120), seq=SQ(3, 16, 30), pattern='. . 0! . . . 0! . . . 0! . . . 0! .', **STUDIO)
G(PLUCKS, 'Island Ukulele', UKE, 'Pop, Chillout; Guitar', Pick=.3, Position=.4, Mute=.35, Body=.5, Human=.35, Strum=0, cut=11000, seq=SQ(3, 16, 60), pattern='0! . 0 0 . 0 0 . 0! . 0 0 . 0 0 .', **ROOM)
G(PLUCKS, 'Flamenco Rasgueado', NYLON, 'Pop, Cinematic; Guitar', Pick=.6, Position=.75, Mute=.35, Body=.4, Human=.6, Strum=0, cut=13000, seq=SQ(4, 16, 50), pattern='0! 0 0 0- 0! . 0 0- 0! 0 0 0- 0! . 0 0-', **STUDIO)
G(PLUCKS, 'Twelve String Arp', TWELVE, 'Pop, New Wave; Guitar', Pick=.65, Position=.55, Mute=.3, Body=.5, Human=.3, Strum=0, cut=13000, seq=ARP(UPDOWN, 2, rate=3, gate=70), **S(CH(.15, SPACED), PLATE))
G(PLUCKS, 'Surf Tremolo Picking', SINGLE, 'Pop, Synthwave; Guitar', Pick=.85, Pickup=.85, Mute=.4, Tone=.75, Human=.4, Strum=0, cab=TWIN, env=STRUCK(120), seq=SQ(5, 16, 50), pattern='0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0', **S(RV(.35, 2.2, .4, .75)))
G(PLUCKS, 'Chicken Picking', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.9, Pickup=.9, Mute=.5, Tone=.85, Human=.5, Strum=0, cab=TWIN, env=STRUCK(120), seq=SQ(3, 16, 40, 20), pattern='0! . 12 . 7 . 12! . 0 . 12 . 9 . 12 .', amp=AMP(.1, .2, TUBE, .75), **S(SLAP(.2), SPRING, PUNCH))
G(PLUCKS, 'One Drop Skank', JAZZ, 'Chillout, Techno; Guitar', Pick=.6, Pickup=.4, Mute=.6, Tone=.5, Human=.3, Strum=0, cab=SMALL, env=STRUCK(150), seq=SQ(3, 16, 40), pattern='. . 0! . . . 0 . . . 0! . . . 0 .', HiPass=220, **S(SPRING, GLUE))
G(PLUCKS, 'Funk Sixteenths', SINGLE, 'Disco & Funk, House; Guitar', Pick=.85, Pickup=.8, Mute=.65, Tone=.8, Human=.5, Strum=0, cab=TWIN, env=STRUCK(100), seq=SQ(3, 16, 30, 15), pattern='0! 0 0- 0 0! 0 0- 0 0! 0 0- 0 0! 0 0- 0', **S(STUDIO, PUNCH))
G(PLUCKS, 'Disco Scratch', SINGLE, 'Disco & Funk, House; Guitar', Pick=.9, Pickup=.8, Mute=1, Tone=.8, Human=.85, Strum=0, cab=TWIN, env=STRUCK(90), seq=SQ(3, 16, 30), pattern='0! 0 0! 0 0! 0 0! 0 0! 0 0! 0 0! 0 0! 0', **S(STUDIO, PUNCH))
G(PLUCKS, 'Metal Gallop', HUMB, 'Hardstyle, Synthwave; Guitar', Pick=.9, Pickup=.9, Mute=.7, Tone=.65, Human=.4, Strum=0, amp=AMP(.32, .6, DIODE, .5), cab=STACK, env=STRUCK(120), seq=SQ(3, 16, 45), pattern='0! 0 0 0! 0 0 0! 0 0 0! 0 0 0! . 0 0', HiPass=90, **S(STUDIO, GLUE))
G(PLUCKS, 'Post Rock Arp', SINGLE, 'Ambient, Cinematic; Guitar', Pick=.6, Pickup=.5, Mute=.25, Tone=.7, Human=.3, Strum=0, cab=TWIN, seq=ARP(UP, 2, rate=3, gate=70), **S(DL(.3, 5, .5, 1, 4000), RV(.35, 4, .85, .5)))
G(PLUCKS, 'Indie Arp', SINGLE, 'Pop, New Wave; Guitar', Pick=.7, Pickup=.65, Mute=.3, Tone=.75, Human=.35, Strum=0, cab=TWIN, seq=ARP(UPDOWN, 1, rate=3, gate=60), **S(CH(.2, SPACED), SLAP(.14), SPRING))
G(PLUCKS, 'Trance Guitar Arp', STEEL, 'Trance, Progressive; Guitar', Pick=.8, Position=.65, Mute=.4, Body=.4, Human=.3, Strum=0, cut=13000, env=STRUCK(200), seq=ARP(UP, 3, rate=4, gate=40), **S(SAWS(.22, 7, .25), CH(.25, SPACED), PLATE, DL(.3, 5, .45, 1, 4000)))
G(PLUCKS, 'Progressive Guitar Pluck', NYLON, 'Progressive, House; Guitar', Pick=.5, Position=.55, Mute=.4, Body=.5, Human=.3, Strum=0, cut=9000, env=STRUCK(200), seq=SQ(3, 16, 50), pattern='0! . 0 . 0 . 0! . 0 . 0 . 0! . 0 .', **S(ECHO(.22, 3, .45), PLATE))
G(PLUCKS, 'Jungle Guitar Chop', HUMB, 'Jungle, Drum & Bass; Guitar', Pick=.7, Pickup=.6, Mute=.55, Tone=.65, Human=.4, Strum=0, cab=COMBO, env=STRUCK(120), seq=SQ(3, 16, 45, 10), pattern='0! . . 0 . . 0! . . 0 . 0! . . 0 .', **S(DUB(.18, 3, .4), ROOM))
G(PLUCKS, 'Techno Guitar Loop', SINGLE, 'Techno, House; Guitar', Pick=.7, Pickup=.6, Mute=.6, Tone=.65, Human=.35, Strum=0, cab=SMALL, env=STRUCK(120), seq=SQ(3, 16, 40), pattern='0! . 0 . 0! . 0 . 0! . 0 . 0! . 0 0', HiPass=200, **S(DL(.2, 3, .4, 1, 3000), GLUE))
G(PLUCKS, 'Hip Hop Guitar Loop', JAZZ, 'Hip Hop, Chillout; Guitar', Pick=.5, Pickup=.25, Mute=.4, Tone=.4, Human=.3, Strum=0, cab=COMBO, cut=3500, seq=SQ(3, 16, 75, 20), pattern='0! . 3 . 5 . 7 . 10! . 7 . 5 . 3 .', **S(LOFIFX(150), ROOM))
G(PLUCKS, 'Lo-fi Guitar Loop', NYLON, 'Hip Hop, Chillout; Guitar', Pick=.3, Position=.45, Mute=.4, Body=.65, Human=.45, Strum=0, cut=2500, seq=SQ(3, 16, 80, 15), pattern='0! . 7 . 12 . 7 . 3! . 7 . 10 . 7 .', **S(LOFIFX(220), TREM(.1, 3), ROOM))
G(PLUCKS, 'Chillout Nylon Arp', NYLON, 'Chillout, Ambient; Guitar', Pick=.3, Position=.45, Mute=.28, Body=.55, Human=.25, Strum=0, cut=9000, seq=ARP(UPDOWN, 2, rate=2, gate=85), **S(ECHO(.2, 4, .4), HALL))
G(PLUCKS, 'Mandolin Ostinato', MANDO, 'Cinematic, Trance; Guitar', Pick=.75, Position=.5, Mute=.3, Body=.5, Human=.3, Strum=0, cut=12000, seq=SQ(3, 16, 60), pattern='0! 0 7 0 0! 0 7 0 0! 0 5 0 0! 0 5 0', **S(BIGHALL, ECHO(.15, 3, .3)))
G(PLUCKS, 'Afrobeat Guitar', SINGLE, 'House, Disco & Funk; Guitar', Pick=.65, Pickup=.6, Mute=.45, Tone=.75, Human=.35, Strum=0, cab=TWIN, env=STRUCK(200), seq=SQ(3, 16, 50), pattern='0! 4 7 . 4 7 . 4 7! . 4 7 . 4 7 .', **SPRING)
G(PLUCKS, 'House Guitar Chop', SINGLE, 'House, Techno; Guitar', Pick=.7, Pickup=.6, Mute=.5, Tone=.7, Human=.35, Strum=0, cab=COMBO, env=STRUCK(120), seq=SQ(3, 16, 30), pattern='. 0! . 0 . 0! . 0 . 0! . 0 . 0! . 0', **S(PH(.2, .4, .5, .3), STUDIO, GLUE))
G(PLUCKS, 'Synthwave Guitar Arp', SINGLE, 'Synthwave, New Wave; Guitar', Pick=.7, Pickup=.6, Mute=.3, Tone=.75, Human=.3, Strum=0, cab=TWIN, seq=ARP(UP, 2, rate=3, gate=50), **S(CH(.45, JUNE12), DL(.25, 3, .4, 1, 3500), PLATE))
G(PLUCKS, 'Ambient Guitar Arp', HUMB, 'Ambient, Cinematic; Guitar', Pick=.5, Pickup=.3, Mute=.2, Tone=.55, Human=.25, Strum=0, cab=TWIN, seq=ARP(RANDOM, 2, rate=2, gate=90), **S(DL(.32, 5, .55, 1, 3000), RV(.5, 7, .95, .45)))
G(PLUCKS, 'Nylon Waltz', NYLON, 'Chillout, Cinematic; Guitar', Pick=.25, Position=.45, Mute=.32, Body=.55, Human=.3, Strum=0, cut=9000, seq=SQ(3, 12, 75), pattern='0! . 7 . 12 . 0! . 7 . 12 .', **ROOM)
G(PLUCKS, 'Palm Mute Eighths', HUMB, 'Pop, Synthwave; Guitar', Pick=.8, Pickup=.8, Mute=.7, Tone=.6, Human=.4, Strum=0, amp=AMP(.25, .45, OVER, .6), cab=STACK, env=STRUCK(150), seq=SQ(3, 16, 50), pattern='0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0', HiPass=90, **S(STUDIO, GLUE))
G(PLUCKS, 'Harmonics Arp', STEEL, 'Ambient, Trance; Guitar', Pick=.4, Position=.02, Mute=.15, Body=.3, Human=.2, Strum=0, oct=3, cut=12000, seq=ARP(UPDOWN, 2, rate=3, gate=70), **S(DL(.3, 4, .5, 1, 4000), RV(.4, 5, .9, .5)))
G(PLUCKS, 'DNB Guitar Stab', HUMB, 'Drum & Bass, Jungle; Guitar', Pick=.8, Pickup=.7, Mute=.6, Tone=.65, Human=.4, Strum=0, amp=AMP(.2, .35, OVER, .6), cab=COMBO, env=STRUCK(120), seq=SQ(3, 16, 40, 10), pattern='0! . . 0 . . 0! . . . 0! . 0 . . 0', **S(DUB(.15, 3, .4), ROOM))
G(PLUCKS, 'Dubstep Guitar Riff', HUMB, 'Dubstep, Hardstyle; Guitar', Pick=.9, Pickup=.9, Mute=.65, Tone=.6, Human=.4, Strum=0, oct=1, amp=AMP(.32, .6, DIODE, .5), cab=STACK, env=STRUCK(150), seq=SQ(3, 16, 50), pattern='0! . . 0 . . 0 . 0! . . 0 . 3 . 0', HiPass=70, **S(STUDIO, GLUE))

# ================================================================ FX: drones, rain, a dive, a scrape
G(FX, 'Steel Shimmer Drone', STEEL, 'Ambient, Chillout; Guitar', Pick=.4, Position=.5, Mute=.05, Body=.45, Human=.2, Strum=.6, cut=9000, env=STRUCK(3000), **S(CH(.3, SPACED), DL(.35, 5, .7, 1, 3000), RV(.5, 8, .95, .4)))
G(FX, 'Feedback Howl', HUMB, 'Cinematic, Hardstyle; Guitar', Pick=.7, Pickup=.8, Mute=.05, Tone=.6, Human=.3, Strum=.3, amp=AMP(.35, .65, FUZZ, .5), cab=STACK, env=STRUCK(2500, 9000, att=800), **S(RISE(12, 4), L1(.4, wave=0, pitch=10), DL(.3, 4, .55, 1, 3000), BIGHALL))
G(FX, 'Reverse Guitar', SINGLE, 'Ambient, Cinematic; Guitar', Pick=.6, Pickup=.5, Mute=.2, Tone=.7, Human=.3, Strum=.4, cab=TWIN, env=STRUCK(300, 9000, att=1200), **S(HALL))
G(FX, 'Guitar Rain', NYLON, 'Ambient, Chillout; Guitar', Pick=.35, Position=.45, Mute=.25, Body=.5, Human=.25, Strum=0, cut=9000, seq=ARP(RANDOM, 3, rate=4, gate=60), **S(RV(.45, 6, .92, .45), ECHO(.25, 3, .5)))
G(FX, 'Harmonics Rain', STEEL, 'Ambient, Cinematic; Guitar', Pick=.4, Position=.02, Mute=.1, Body=.3, Human=.15, Strum=0, oct=3, cut=12000, seq=ARP(RANDOM, 3, rate=4, gate=60), **S(RV(.5, 7, .95, .5), DL(.3, 4, .5, 1, 4000)))
G(FX, 'Guitar Dive Bomb', HUMB, 'Hardstyle, Dubstep; Guitar', Pick=.9, Pickup=.9, Mute=.1, Tone=.6, Human=.4, Strum=0, amp=AMP(.32, .6, OVER, .55), cab=STACK, env=STRUCK(1500), **S(RISE(-24, 1.6), BIGHALL))
G(FX, 'Pick Scrape Riser', HUMB, 'Hardstyle, Trance; Guitar', Pick=1, Pickup=.9, Mute=1, Tone=.7, Human=1, Strum=0, amp=AMP(.3, .55, DIODE, .55), cab=STACK, env=STRUCK(1200), seq=SQ(5, 16, 40), pattern='0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0', **S(RISE(24, 3), BIGHALL))
G(FX, 'Twelve String Drone', TWELVE, 'Ambient, Cinematic; Guitar', Pick=.5, Position=.45, Mute=.05, Body=.5, Human=.2, Strum=.8, cut=10000, env=STRUCK(3000), **S(DL(.35, 6, .7, 1, 2800), RV(.55, 9, .97, .45)))
G(FX, 'Jazz Box Resonance', JAZZ, 'Ambient, Chillout; Guitar', Pick=.3, Pickup=.1, Mute=.05, Tone=.3, Human=.15, Strum=.6, cab=COMBO, env=STRUCK(3000), **S(DL(.35, 7, .7, 1, 2200), RV(.55, 10, .98, .35)))
G(FX, 'Banjo Rain', BANJO, 'Cinematic, Ambient; Guitar', Pick=.7, Position=.5, Mute=.3, Body=.5, Human=.3, Strum=0, cut=12000, seq=ARP(RANDOM, 3, rate=5, gate=50), **S(RV(.4, 5, .9, .5), ECHO(.25, 3, .45)))
G(FX, 'Guitar Wall Riser', HUMB, 'Trance, Hardstyle; Guitar', Pick=.8, Pickup=.8, Mute=.1, Tone=.6, Human=.3, Strum=.5, amp=AMP(.3, .5, OVER, .55), cab=STACK, env=STRUCK(2000, 9000, att=1500), **S(RISE(12, 4), CH(.3, WIDE), RV(.5, 7, .95, .4)))

OLD = ['Palm Mute Bass', 'Baritone Guitar', 'Nylon Low Strings', 'Slide Guitar', 'Nylon Lead', 'Nylon Guitar', 'Steel Guitar', 'Muted Nylon', 'Bright Steel Strum',
       'Twelve String', 'Echo Nylon', 'Deep House Guitar', 'Midnight Guitar', 'Chorus Guitar', 'Lo-fi Guitar', 'Supersaw Strum', 'Nylon and Saws', 'Echo Steel',
       'Drifting Nylon', 'Twangy Pick', 'Highlife Guitar', 'Funk Guitar Chops', 'Dub Guitar Skank', 'Nylon Arp', 'Fingerpicked Nylon', 'Hip Hop Nylon Loop', 'Nylon Bossa',
       'Steel Shuffle', 'Steel Arp', 'New Wave Pick Arp', 'Pop Strum Pattern', 'Mandolin Tremolo', 'Steel Shimmer Drone']   # the 33 guitar sounds 1.11 had, rewritten

if __name__ == '__main__':
    args = sys.argv[1:]
    src = open('engine/Presets.h', encoding='utf-8').read(); have = set(re.findall(r'^    \{\d, \d, "([^"]+)"', src, re.M))
    names = [r.split('"')[1] for r in rows]; assert len(set(names)) == len(names), [n for n in names if names.count(n) > 1]
    assert len(rows) == 200, len(rows); missing = set(OLD) - set(names); assert not missing, missing
    mine = set(re.findall(r'^    \{\d, \d, "([^"]+)".*"Guitars"\},$', src, re.M))   # rows this script wrote before
    taken = (set(names) & have) - set(OLD) - mine; assert not taken, sorted(taken)   # only guitar rows may be replaced
    if args[:1] == ['--dry']: print('\n'.join(rows)); sys.exit()
    if args[:1] == ['--new']: print('\n'.join(n for n in names if n not in have)); sys.exit()
    if args: rows = [r for r in rows if r.split('"')[1] in args]
    put_rows(rows); names = [r.split('"')[1] for r in rows]
    src = open('engine/Presets.h', encoding='utf-8').read(); moved = src.count('"Guitars & Harp"}')   # the harps and plucked basses keep each other company
    if moved: open('engine/Presets.h', 'w', encoding='utf-8').write(src.replace('"Guitars & Harp"}', '"Harp & Bass"}')); print(moved, 'harp and bass rows moved to Harp & Bass')
    print(len(rows), 'sounds written. Finish them once:'); print('python3 tools/finish_14.py ' + ' '.join('"%s"' % n for n in names))
