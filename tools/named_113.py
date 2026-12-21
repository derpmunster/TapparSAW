#!/usr/bin/env python3
"""1.13: the eight named guitar sounds, the first eight rows of the Guitars subcategory (track A3 of the 1.13 run). Each is one
guitar through one chain, tuned against the nearest reference recording (dev/bench/ampcmp.py pairs them) and described in the
guide by what it is for. Brand-free names. The amps are the 1.13 distortion types (Clean, Crunch, Lead, Bass Amp); the mic sits on
Tone.

    python3 tools/named_113.py [name ...]   writes or replaces the eight rows (or the named ones) before "Nylon Guitar"; then, once:
                                            finish_14.py on the names it prints, tags_15.py, character_111.py
"""
import re, sys; sys.path.insert(0, 'tools')
import guitars_112 as GU
from guitars_112 import G, NYLON, STEEL, TWELVE, SINGLE, HUMB, JAZZ, SPRING, SLAP
from recipes import S, DI, DL, GLUE
from instruments_111 import ROOM, STUDIO, HALL, CHAMBER, ECHO, PLUCKS
CLEAN_AMP, CRUNCH_AMP, LEAD_AMP, BASS_AMP = 18, 19, 20, 21
def AMP(mix, drive, kind, tone): return DI(mix, drive, kind, tone)
SQUEEZE = dict(GLUE, CMix=.8, CPush=5, COut=3, CKnee=10, C1Ratio=3, C2Ratio=4, C3Ratio=3)   # the country player's pedal: fast, deep, even

first = len(GU.rows)
G(PLUCKS, 'Clean Single Coil', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.6, Pickup=.5, Mute=.3, Tone=.75, Human=.3, Strum=.35, amp=AMP(.7, .25, CLEAN_AMP, .7), cut=11000, **SPRING)
G(PLUCKS, 'Compressed Country', SINGLE, 'Pop, Disco & Funk; Guitar', Pick=.75, Pickup=.7, Mute=.35, Tone=.8, Human=.3, Strum=.3, amp=AMP(.7, .35, CLEAN_AMP, .35), cut=11000, **S(SQUEEZE, SLAP(.2), STUDIO))
G(PLUCKS, 'British Crunch', HUMB, 'Pop, Synthwave; Guitar', Pick=.7, Pickup=.6, Mute=.35, Tone=.65, Human=.35, Strum=.4, amp=AMP(1, .7, LEAD_AMP, .9), cut=11000, **ROOM)
G(PLUCKS, 'Stacked Lead', HUMB, 'Pop, Synthwave; Guitar', Pick=.75, Pickup=.85, Mute=.3, Tone=.6, Human=.35, Strum=0, amp=AMP(1, .8, LEAD_AMP, .6), cut=11000, solo=True, Glide=60, **S(ECHO(.2, 3, .35), HALL))
G(PLUCKS, 'Jazz Hollow Body', JAZZ, 'Chillout, Hip Hop; Guitar', Pick=.5, Pickup=.2, Mute=.3, Tone=.45, Human=.25, Strum=.25, amp=AMP(.6, .2, CLEAN_AMP, .8), cut=11000, **ROOM)
G(PLUCKS, 'Twelve-String Chime', TWELVE, 'Pop, Chillout; Guitar', Pick=.8, Position=.65, Mute=.3, Body=.5, Human=.3, Strum=.5, cut=13000, **CHAMBER)
G(PLUCKS, 'Fingerstyle Steel', STEEL, 'Chillout, Pop; Guitar', Pick=.35, Position=.6, Mute=.3, Body=.55, Human=.4, Strum=.3, cut=12000, **ROOM)
G(PLUCKS, 'Studio Nylon', NYLON, 'Chillout, Cinematic; Guitar', Pick=.45, Position=.6, Mute=.3, Body=.55, Human=.35, Strum=.35, cut=11000, **STUDIO)
rows = GU.rows[first:]; NAMES = [r.split('"')[1] for r in rows]; TAGS = {n: GU.TAGS[n] for n in NAMES}

if __name__ == '__main__':
    path = 'engine/Presets.h'; t = open(path, encoding='utf-8').read(); only = sys.argv[1:]  # names given: only those rows (the rest keep their levels)
    for r in rows:
        if only and r.split('"')[1] not in only: continue
        name = r.split('"')[1]; m = re.search(r'^    \{\d, \d, "' + re.escape(name) + r'", .*$', t, re.M)
        if m: t = t[:m.start()] + r + t[m.end():]; continue
        a = re.search(r'^    \{4, 0, "Nylon Guitar", .*$', t, re.M); t = t[:a.start()] + r + '\n' + t[a.start():]
    open(path, 'w', encoding='utf-8').write(t)
    done = [n for n in NAMES if not only or n in only]; print(len(done), 'named sounds written. Finish them once:'); print('python3 tools/finish_14.py ' + ' '.join('"%s"' % n for n in done))
