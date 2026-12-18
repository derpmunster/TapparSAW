#!/usr/bin/env python3
"""Suits every Morph preset to the rebuilt Morph of 1.4 (one amount from synth to instrument) and gives some older sounds one of the
new recorded instruments. Run once, after presets_14.py and presets_14_saws.py; kept as a record."""
import re
P = 'engine/Presets.h'; t = open(P, encoding='utf-8').read()
(DRONE, GROWL, WAH, MUTED, BONE, REED, PIPE, SHIVER, GLASS, GONG, THUMB, ZITHER, WOOD, FLEX, SIREN, PIANO, HARP, HARPSI, MARIMBA, VIBES, GLOCK, TUBE, CHIME, LOG, PIZZ, UPRIGHT,
 BOWVIBE, VIOLIN, CELLO, FLUTE, CLARINET, HORN, TRUMPET) = range(1, 34)
STRUCK = {GONG, THUMB, ZITHER, WOOD, FLEX, PIANO, HARP, HARPSI, MARIMBA, VIBES, GLOCK, TUBE, CHIME, LOG, PIZZ, UPRIGHT}; RESTLESS = {GROWL, BONE, SIREN}
def fit(im, amount, **k):
    m = dict(MMode=1, MBody=1, MStrike=.9, MGrain=.35, MSpeed=1, MSmooth=14) if im in STRUCK else dict(MMode=2, MBody=.6, MStrike=.25, MGrain=.2, MSpeed=1, MSmooth=12) if im in RESTLESS else dict(MMode=2, MBody=1, MStrike=.25, MGrain=.35, MSpeed=.6, MSmooth=45)
    m.update(MAmount=amount); m.update(k); return m
DEF = dict(MMode=0, MAmount=.6, MSpeed=1, MShift=0, MSmooth=12, MBody=.5, MStrike=.5, MGrain=.3)
VOICE = dict(MBody=.4) # mostly its tone, the synth stays in front
T = {
 # bass
 'Growl Morph': (GROWL, .6, dict(MSpeed=.8)), 'Neuro Growl': (GROWL, .6, dict(MSpeed=2.2)), 'Talking Wah': (WAH, .65, dict(MBody=.5, MSpeed=1.6)), 'Log Drum': (LOG, .85, dict(MStrike=1)), 'Bass Zither': (ZITHER, .75, {}), 'Didge Floor': (DRONE, .65, dict(MGrain=.5)),
 'Bowed Sub': (CELLO, .6, dict(MStrike=.15)), 'Brass Floor': (HORN, .6, dict(MStrike=.35)), 'Talking Roller': (DRONE, .6, dict(MMode=1, MSpeed=2.4, MSmooth=14)), 'Wobble Steps': (GROWL, .6, dict(MSpeed=2.2)), 'Log Drum Groove': (LOG, .85, dict(MStrike=1)),
 'Zither Walk': (ZITHER, .8, {}), 'Tribal Growl': (GROWL, .65, dict(MMode=1, MSpeed=2)), 'Plucked Upright': (UPRIGHT, .85, {}),
 # synth
 'Vowel Machine': (WAH, .55, dict(MMode=1, **VOICE)), 'Muted Brass Morph': (MUTED, .75, dict(MMode=1, MSpeed=1.2, MStrike=.4)), 'Robot Choir': (WAH, .5, dict(MMode=1, **VOICE)), 'Bowed Machine': (SHIVER, .65, {}), 'Pipe Chamber': (PIPE, .75, dict(MStrike=.35)),
 'Reed Section': (REED, .65, dict(MStrike=.35)), 'Stacked Vowels': (GROWL, .5, dict(MBody=.3, MSpeed=.7)), 'Reed Organ Body': (WAH, .7, {}), 'Glass Harp': (GLASS, .8, dict(MStrike=.35)), 'Bronze Hybrid': (GONG, .5, dict(MGrain=.5)), 'String Body Saw': (HARP, .5, {}),
 'Breathing Machine': (REED, .6, dict(MGrain=.6)), 'Gong Stabs': (GONG, .55, dict(MSpeed=2)), 'Robot Talk': (WAH, .5, dict(MMode=1, **VOICE)), 'Gong Garden': (GONG, .6, dict(MSpeed=1.5)), 'Laser Choir Steps': (PIPE, .5, VOICE), 'Gamelan Steps': (GONG, .8, {}),
 'Kalimba Motor': (THUMB, .85, {}), 'Bowed Pulse': (SHIVER, .6, dict(MMode=1, MSpeed=1.5, MStrike=.4)), 'Digital Piano': (PIANO, .7, {}), 'Clav Bite': (HARPSI, .6, {}), 'Soft Brass': (HORN, .55, dict(MStrike=.3)), 'Vintage Strings': (VIOLIN, .5, dict(MStrike=.1)), 'Glass Keys': (CHIME, .7, {}),
 # lead
 'Hand Wah Lead': (WAH, .7, dict(MSpeed=1.3)), 'Vocal Lead': (WAH, .6, dict(MBody=.5, MSpeed=.7)), 'Talk Box': (GROWL, .6, dict(MBody=.5, MSpeed=2)), 'Solo Harmonica': (WAH, .85, {}), 'Muted Horn Solo': (MUTED, .85, dict(MStrike=.35)), 'Tenor Breath': (REED, .85, dict(MStrike=.3)),
 'Flex Lead': (FLEX, .65, dict(MStrike=.6)), 'Bowed Lead': (VIOLIN, .8, dict(MStrike=.15)), 'Siren Hook': (SIREN, .5, dict(MSpeed=1.6)), 'Siren Alarm': (SIREN, .5, dict(MSpeed=2.5)), 'Wah Phrase': (WAH, .7, dict(MMode=1, MSpeed=2)), 'Zither Riff': (ZITHER, .85, {}),
 'Horn Call': (HORN, .75, dict(MStrike=.4)), 'Music Box Hook': (GLOCK, .85, {}), 'Flute Lead': (FLUTE, .8, dict(MStrike=.3)),
 # pad
 'Wine Glass Morph': (GLASS, .75, {}), 'Cathedral': (PIPE, .7, {}), 'Gong Cloud': (GONG, .65, dict(MMode=2, MStrike=.3, MGrain=.7, MSpeed=.3, MSmooth=90)), 'Drone Breath': (DRONE, .65, dict(MGrain=.5, MSpeed=.4)), 'Reed Air': (CLARINET, .65, {}), 'Human Pad': (WAH, .5, dict(MSpeed=.25, **VOICE)),
 'Metal Haze': (BOWVIBE, .7, dict(MSpeed=.3, MSmooth=90)), 'Three Choirs': (PIPE, .5, VOICE), 'Living Strings': (VIOLIN, .65, dict(MStrike=.1)), 'Glass Choir': (GLASS, .8, dict(MSpeed=.3, MSmooth=90)), 'Harmonium Dawn': (WAH, .7, dict(MSpeed=.3, MSmooth=60)),
 'Bronze Mist': (GONG, .7, dict(MMode=2, MStrike=.4, MGrain=.8, MSpeed=.2, MSmooth=120)), 'Pipe Garden': (PIPE, .8, dict(MStrike=.3)), 'Bowed Motion': (CELLO, .65, dict(MStrike=.2)), 'Morph Breaths': (REED, .65, dict(MMode=1, MSpeed=.5, MGrain=.5)), 'Morse Choir': (PIPE, .5, VOICE),
 'Breath Pattern': (FLUTE, .7, dict(MGrain=.6)), 'Slow Gamelan': (GONG, .8, dict(MGrain=.5, MSpeed=.5)), 'Bowed Tides': (BOWVIBE, .75, {}), 'Slow Strings': (CELLO, .6, dict(MStrike=.1)),
 # plucks
 'Thumb Piano Morph': (THUMB, .75, {}), 'Koto Bend': (ZITHER, .9, {}), 'Brass Pluck': (TRUMPET, .6, dict(MMode=1, MStrike=.6, MSpeed=2)), 'Metal Pluck': (FLEX, .7, dict(MSpeed=2)), 'Real Kalimba': (THUMB, .95, dict(MStrike=1)), 'Silk Zither': (ZITHER, .95, dict(MStrike=1)),
 'Wooden Keys': (MARIMBA, .95, dict(MStrike=1)), 'Struck Glass': (CHIME, .9, dict(MStrike=1)), 'Steel Tongue': (VIBES, .9, dict(MStrike=1)), 'Wood Bar Run': (WOOD, .8, {}), 'Kalimba Rain': (THUMB, .95, dict(MStrike=1)), 'Zither Cascade': (ZITHER, .95, dict(MStrike=1)),
 'Marimba Motion': (MARIMBA, .95, dict(MStrike=1)), 'Harp': (HARP, .9, dict(MStrike=1)), 'Harp Cascade': (HARP, .9, dict(MStrike=1)), 'Pizzicato': (PIZZ, .9, dict(MStrike=1)), 'Pizz Dance': (PIZZ, .9, dict(MStrike=1)), 'Church Bell': (TUBE, .9, dict(MStrike=1)),
 'Music Box': (GLOCK, .9, dict(MStrike=1)), 'Music Box Tune': (GLOCK, .9, dict(MStrike=1)), 'Wide Mallet': (VIBES, .8, {}), 'Bell Cascade': (CHIME, .85, dict(MStrike=1)),
}
def num(x): return ('%g' % x) + ('f' if x != int(x) else '')
done = 0
for name, (im, amount, more) in T.items():
    def row(m):
        s = re.sub(r'\{(?:MMode|MAmount|MSpeed|MShift|MSmooth|MBody|MStrike|MGrain), [-\d.]+f?\}(?:, )?', '', m[2]).rstrip(', ')
        f = ', '.join('{%s, %s}' % (k, num(v)) for k, v in fit(im, amount, **more).items() if v != DEF[k]); return f'{m[1]}{s}{", " if s else ""}{f}}}, {m[3]}, {m[4]}, {im}, '
    t, k = re.subn(r'(\{\d, \d, "' + re.escape(name) + r'", \{)(.*)\}, ("[^"]*"), (\d+), \d+, ', row, t); assert k == 1, (name, k); done += k
left = [n for n, s, im in re.findall(r'^    \{\d, \d, "([^"]+)", \{(.*)\}, "[^"]*", \d+, (\d+), ', t, re.M) if (im != '0' or 'MMode' in s) and n not in T]; assert not left, left
open(P, 'w', encoding='utf-8').write(t); print(done, 'Morph presets, of these', sum(1 for v in T.values() if v[0] >= PIANO), 'on the new instruments')
