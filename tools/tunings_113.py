#!/usr/bin/env python3
"""1.13: two guitar sounds that show the Tuning setting (track A8 of the 1.13 run): Drop D Chug and DADGAD Drone, after the eight
named sounds in the Guitars subcategory. The tuning is the Tuning parameter (Standard, Drop D, DADGAD), which the window shows on
the instrument panel for the six-string guitars.

    python3 tools/tunings_113.py [name ...]   writes or replaces the two rows (or the named ones) before "Nylon Guitar"; then, once:
                                             finish_14.py on the names it prints, tags_15.py, character_111.py
"""
import re, sys; sys.path.insert(0, 'tools')
import guitars_112 as GU
from guitars_112 import G, STEEL, HUMB
from instruments_111 import ROOM, CHAMBER, PLUCKS, STRUCK
from named_113 import AMP, LEAD_AMP

first = len(GU.rows)
G(PLUCKS, 'Drop D Chug', HUMB, 'Synthwave, Pop; Guitar', Pick=.75, Pickup=.6, Mute=.55, Tone=.55, Human=.35, Strum=.3, Tuning=1, amp=AMP(1, .75, LEAD_AMP, .8), cut=11000, env=STRUCK(500), **ROOM)
G(PLUCKS, 'DADGAD Drone', STEEL, 'Chillout, Cinematic; Guitar', Pick=.4, Position=.55, Mute=.2, Body=.6, Human=.4, Strum=.45, Tuning=2, cut=12000, env=STRUCK(900), **CHAMBER)
rows = GU.rows[first:]; NAMES = [r.split('"')[1] for r in rows]; TAGS = {n: GU.TAGS[n] for n in NAMES}
NOTES = {'Drop D Chug': 'Drop D: the low string down to D, the palm on the bridge, a lead amp. Riffs in D, Eb and E fall onto the low string',
         'DADGAD Drone': 'DADGAD: the low and the two top strings down a tone, open and ringing. Chords from the keys take the open D and A as drones'}
rows = [r.replace('}, "", 0, 0, ', '}, "%s", 0, 0, ' % NOTES[r.split('"')[1]], 1) for r in rows]

if __name__ == '__main__':
    path = 'engine/Presets.h'; t = open(path, encoding='utf-8').read(); only = sys.argv[1:]
    for r in rows:
        if only and r.split('"')[1] not in only: continue
        name = r.split('"')[1]; m = re.search(r'^    \{\d, \d, "' + re.escape(name) + r'", .*$', t, re.M)
        if m: t = t[:m.start()] + r + t[m.end():]; continue
        a = re.search(r'^    \{4, 0, "Nylon Guitar", .*$', t, re.M); t = t[:a.start()] + r + '\n' + t[a.start():]
    open(path, 'w', encoding='utf-8').write(t)
    done = [n for n in NAMES if not only or n in only]; print(len(done), 'tuning sounds written. Finish them once:'); print('python3 tools/finish_14.py ' + ' '.join('"%s"' % n for n in done))
