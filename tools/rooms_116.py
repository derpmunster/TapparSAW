#!/usr/bin/env python3
"""1.16, Part 1: the rooms and echoes of the 210 guitar and bass presets, set again by what is left after a note ends (dev/LEDGER-116.md).

Dry first: a bass has none; a guitar stands in a small room, 25 dB or more under the note, that is gone within half a second; only pads, ambient and
dub sounds and the ones named after their space keep a long one. An echo stays where the preset is named after it or its style is built on it; the
slap of country and rockabilly is one short repeat; nothing else has one.

    python3 tools/rooms_116.py            sets them (running it again changes nothing)
"""
import re, subprocess, sys; sys.path.insert(0, 'tools')
import rows_116 as R
NYLON, STEEL, PARLOUR, TWELVE, SINGLE, HUMB, JAZZ, UKE, MANDO, BANJO = 7, 8, 25, 26, 27, 28, 29, 30, 31, 32
GUITARS = {NYLON, STEEL, PARLOUR, TWELVE, SINGLE, HUMB, JAZZ, UKE, MANDO, BANJO}; ELECTRIC = {SINGLE, HUMB, JAZZ}
# (mix, decay in s, size) from the driest to a stage, for electrics and for acoustics, by the room the preset had
ROOMS = {'electric': [(.06, .5, .2), (.08, .6, .25), (.1, .7, .35), (.08, .6, .25)], 'acoustic': [(.07, .6, .25), (.1, .8, .3), (.12, 1., .4), (.15, 1.2, .5)]}
SPACE = re.compile('Wash|Ambient|Drifting|Shimmer Clean|Dream Pop|Post Rock')                       # ambient by name: their long rooms are the sound
ECHOES = re.compile('Echo|Delay|Dub Guitar')                                                       # named after their echo
SLAPS = {'Country Bender', 'Twangy Pick', 'Country Twang', 'Rockabilly Slap', 'Compressed Country', 'Chicken Picking'}
OWN = {'Surf Guitar': (.16, .9, .3), 'Surf Tremolo Picking': (.16, .9, .3),                         # the spring is the style
       'Classical Hall Nylon': (.18, 1.4, .7), 'Cinematic Nylon': (.18, 1.4, .7), 'Cinematic Mandolin': (.16, 1.3, .6), 'Harmonics Arp': (.18, 1.4, .7)}
SAWS = {'Power Chord Stack', 'Trance Guitar Arp', 'Exciter Sparkle', 'Cinematic Nylon'}                 # a synth's saw or sparkle ran under these four: they are guitars now
NOECHO = {k: None for k in ('DlMix', 'DlTime', 'DlFeed', 'DlTone', 'DlFilter', 'DlCut')}; DRY = dict({k: None for k in ('RvMix', 'RvDecay', 'RvSize', 'RvAir', 'RvDamp')}, **NOECHO)

open('/tmp/Presets115.h', 'w', encoding='utf-8').write(subprocess.run(['git', 'show', '736a95d:engine/Presets.h'], capture_output=True, text=True, check=True).stdout)
old = R.Rows('/tmp/Presets115.h'); rows = R.Rows(); n = 0                       # what a preset gets follows from what it had in 1.15.0
for name in old.names:
    if name not in rows.r: continue
    m = old.model(name)
    if m not in GUITARS or old.num(name, 'O1Level', 1) <= 0: continue
    cat = int(old.r[name]['cat']); mix, dec = old.num(name, 'RvMix'), old.num(name, 'RvDecay')
    if cat == 0: rows.put(name, **DRY); n += 1; continue                       # a bass is dry
    if cat in (3, 5) or SPACE.search(name): continue                           # pads, effects and ambient sounds keep theirs
    if mix > 0:
        k = 0 if mix <= .1 else 1 if mix <= .15 else 2 if mix <= .22 else 3
        a, b, c = OWN.get(name) or ROOMS['electric' if m in ELECTRIC else 'acoustic'][k]
        if (a, b) < (mix, dec): rows.put(name, RvMix=a, RvDecay=b, RvSize=c)
    if old.num(name, 'DlMix') > 0 and not ECHOES.search(name):
        if name in SLAPS: rows.put(name, DlMix=min(.12, old.num(name, 'DlMix')), DlFeed=.05)
        else: rows.put(name, **NOECHO)
    if m in ELECTRIC: rows.put(name, ARel=min(250, old.num(name, 'ARel', 250)))  # the string stops within a tenth of a second; what is behind it stops with it
    if name in SAWS: rows.put(name, O2Wave=None, O2Level=None, O2Oct=None, O3Level=None, O3Oct=None)
    if name in ('Steel Harmonics', 'Nylon Harmonics'): rows.put(name, Ins3=.2)   # Mute: they ring, but half a second after the key, not two
    n += 1
print(n, 'guitar and bass presets looked at,', rows.save(), 'rows changed')
