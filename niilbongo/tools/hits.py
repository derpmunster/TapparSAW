#!/usr/bin/env python3
# The cinematic hits' numbers. python3 niilbongo/tools/hits.py writes engine/FactoryHits.h from them.
# What each number means stands beside its name in engine/Hits.h. A family has four pads, from the largest to the smallest: four numbers,
# or one where all four are alike. A tonal family has one row for all of its notes.
# LEVELS is what the desk of every pad is set to; dev/hitlevels.sh measures it again after a change here or in the engine.
# Once a version with cinematic kits is out, a pad's place in the list never changes and an existing pad keeps its sound: only add at the end.
import os, re

SIZES = ('Sub', 'Low', 'Mid', 'High'); STRENGTHS = (1., .75, .5, .25)
FAMILIES = []
def family(name, recipe, body, own, pads=SIZES): FAMILIES.append((name, recipe, body, own, pads))

family('Taiko Ensemble', 'Taiko', dict(
    seed=(31, 3, 32, 33), hz=(38, 58, 98, 190), size=(.72, 1, 1.2, 1.55), crack=(-1.955, 2.045, 1.545, 2.545), crackMs=(47.81, 39.84, 39.84, 35.86),
    smack=(-.9802, -.9802, -2.98, -1.98), smackMs=(144.4, 115.5, 98.2, 80.87), land=(1.2, 0, 0, 0), thump=-3.338, thumpHz=(1.75, 1.518, 1.35, 1.3),
    thumpT=(.5104, .4253, .2552, .1361), stage=(-4.918, -4.918, -4.918, -.9178), first=(14, 10, 9, 10), last=(150, 120, 100, 120),
    echoT=(62, 50, 42, 54), wall=-16.69, wallTilt=-6.176, wallHigh=0, wallDrop=12.83, wallDropTilt=1.471, wallT=(4.785, 4.161, 3.537, 2.912),
    wallTTilt=.4028, own=(-2.554, -2.554, -.5541, 1.446), ownTilt=(.3465, .8465, .8465, .8465), ownColour=.5, ownDrop=(7.913, 7.913, 6.913, 5.913),
    ownT=(4.567, 4.152, 3.322, 2.906), ownTTilt=(.601, .4808, .4508, .4327), gap=(6.126, 6.126, 4.626, 3.626), gapMs=72.33,
    tailCut=(75, 87.02, 130, 210), scoop=-8.933, centre=-3.619, press=3.501, hot=(5.342, 5.342, 6.342, 6.842), attack=54.6, release=112.1,
    punch=.7709, punchMs=32.9, fin=4, wide=1, split=(95, 95, 95, 70), meltHz=(9, 12, 20, 34)
), dict(
    lead=(4, 2, 2, 2), row=(5, 8, 8, 9), little=(1, 3, 3, 5), leadT=(2.637, 1.953, 1.211, .6641), rowT=(2.846, 2.2, 1.553, .9316),
    rowTune=(1.6, 1.74, 1.32, 1.42), smallTune=(3, 3.249, 2.35, 2.2), detune=(.11, .13, .13, .13), damp=(.6263, .3563, .6863, .6563),
    hard=(947.6, 1528, 2216, 3668), tilt=(-.02372, .09628, -.1537, -.05372), rowLevel=(2.993, 5.493, 7.493, 8.493),
    smallLevel=(1.374, 6.374, 4.374, 5.374), skin=-.7553, skinMs=(210.9, 140.6, 112.5, 84.37), slap=(10.42, 13.42, 13.42, 14.42),
    stick=(4.334, 11.33, 13.33, 15.33), late=(1.05, .4723, .42, .5), bend=.08463, boom=(.2369, -2.263, -2.763, -6.763),
    boomT=(2.271, 1.834, .9606, .4891), boomFast=(1.181, .9, .4995, .2543), rise=(.006, .002, .0015, .001)
))

family('Trailer Slam', 'Slam', dict(
    seed=(51, 5, 52, 53), hz=(40, 50, 112, 190), size=(.74, 1, 1.2, 1.5), crack=(-6.548, -2.548, -1.548, -.5475), crackMs=(52.66, 43.89, 43.89, 39.5),
    smack=(.9113, 1.911, 1.911, 2.911), smackMs=(150.9, 120.7, 102.6, 84.48), land=(1, 0, 0, 0), thump=-5.674, thumpHz=(2.055, 2.418, 1.4, 1.3),
    thumpT=(.278, .2316, .139, .08339), stage=(-23.77, -23.77, -16.77, -16.77), first=(15, 11, 11, 11), last=(160, 130, 125, 125),
    echoT=(68, 55, 54, 56), wall=-11.13, wallTilt=-4.409, wallHigh=-5.698, wallDrop=7.355, wallDropTilt=4.93, wallT=(4.792, 4.167, 3.542, 2.917),
    wallTTilt=.1409, own=(-.1284, -.1284, 1.872, 3.872), ownTilt=-.157, ownColour=(.5706, .5706, .45, .45), ownDrop=(5.017, 5.017, 4.017, 3.517),
    ownT=(6.188, 5.625, 4.781, 3.938), ownTTilt=(.6616, .6616, .5623, .4962), gap=1.564, gapMs=87.39, tailCut=(120, 174.4, 170, 220), scoop=-8.743,
    centre=-3.974, press=3, hot=(6.059, 6.059, 7.059, 7.559), attack=19.49, release=129.7, punch=1.084, punchMs=36.48, fin=4, wide=4,
    split=(95, 95, 95, 70), meltHz=(9, 12, 22, 38)
), dict(
    drums=(-3.303, -3.303, -.8031, -2.303), drumT=(2.16, 1.6, 1.12, .72), damp=(1.447, 1.378, 1.378, 1.378), span=(1, 1, .8, .66),
    late=(1.7, 1, .8, .7), body=(10.76, 11.76, 13.76, 16.76), bodyLen=(1.5, 1, 1, 1.2), snap=(-9.01, -3.01, -2.01, -.01019),
    door=(-5.971, -5.971, -6.471, -2.971), doorHz=(92, 143, 250, 290), doorT=(2.6, 2, 1.3, .84), doorMs=(150, 130, 130, 130),
    burst=(-4.44, .56, 1.56, 2.56), roar=(-6.904, -6.904, -3.904, -1.904), roarMs=(1941, 1493, 1045, 746.4), roarHz=(250.6, 358, 537, 823.4),
    boom=(-1.047, -3.047, 1.953, 3.453), boomT=(2.154, 1.596, .7978, .4149), boomFast=(1.616, 1.2, .5984, .3111), hold=(.07, .02036, .02036, .02036),
    drive=.1, rise=(.005, .0015, .0015, .0015)
))

family('Tam-Tam', 'Gong', dict(
    seed=(91, 9, 92, 93), hz=(72, 96, 190, 400), size=(.75, 1, 1.25, 1.6), crack=(-12.27, -8.273, -7.273, -6.273), crackMs=42.82,
    smack=(.1563, 1.156, 1.156, 1.156), smackMs=(147.2, 122.7, 98.12, 79.72), land=(1.5, 0, 0, 0), thump=-4.06, thumpHz=(1.45, 1.612, 1.612, 1.612),
    thumpT=(.507, .4225, .2535, .1479), stage=-6.431, first=9, last=105, echoT=42, wall=-18, wallTilt=-5.235, wallHigh=-2.376, wallDrop=7.599,
    wallDropTilt=.0492, wallT=(4.28, 3.721, 3.163, 2.605), wallTTilt=.1457, own=-9.969, ownTilt=-.6457, ownColour=.5159, ownDrop=12.22,
    ownT=(3.528, 3.068, 2.608, 2.148), ownTTilt=.4204, gap=8.963, gapMs=115.6, tailCut=(100, 123, 170, 260), scoop=-11.95, centre=-8.606, press=2.221,
    hot=4.57, attack=18.79, release=163.3, punch=2.388, punchMs=53.33, fin=3.5, wide=0, split=(95, 95, 95, 70), meltHz=(8, 12, 20, 36)
), dict(
    plate=(.58, .8, 1.12, 1.55), low=-7.84, lowSlope=1.805, lowT=1.8, rough=1.672, wash=12.66, uneven=.7474, weight=3.3691,
    high=(-4.34475, -2.84475, -4.84475, -6.34475), bloom=(1.01, .6965, .5015, .4179), dip=.858, metal=8.939, metalT=(1.125, .9, .72, .63),
    airT=(.528806, .433447, .346758, .346758), fall=1.724, grain=5, boom=(-1.006, -3.506, -5.006, -4.506), boomT=(2.481, 1.772, 1.063, .5316),
    boomFast=(1.687, 1.2, .723, .3615), rise=(.008, .004, .003, .002)
))

family('Sub Drop', 'Drop', dict(
    seed=(4, 41, 42, 43), hz=(36.5, 58, 84, 122), size=(1, 1.1, 1.25, 1.45), crack=(-10.77, -10.77, -8.768, -6.768), crackMs=25.12, smack=1.195,
    smackMs=69.17, land=0, thump=-7.196, thumpHz=2.544, thumpT=.1702, stage=-1.526, first=9, last=105, echoT=42, wall=-3.556, wallTilt=-4.781,
    wallHigh=-1.796, wallDrop=9.75, wallDropTilt=.8406, wallT=(4.606, 4.053, 3.593, 3.224), wallTTilt=.4468, own=-17.36, ownTilt=2.781,
    ownColour=.8649, ownDrop=2.203, ownT=(3.609, 3.067, 2.598, 2.165), ownTTilt=.364, gap=4.23, gapMs=129.1, tailCut=172.7, scoop=-2.587,
    centre=-3.498, press=4.121, hot=5.739, attack=22.87, release=176.6, punch=2.715, punchMs=29.69, fin=4, wide=5, split=95, meltHz=(12, 15, 22, 32)
), dict(
    start=(5.027, 5.279, 5.53, 5.782), top=1.393, fallT=(.5971, .4657, .3463, .2627), curve=1.154, hold=.2653, ring=(2.439, 1.902, 1.341, .9268),
    drive=.2981, growl=(13.01, 13.01, 14.01, 15.01), growlCut=(1085, 1395, 2067, 3101), growlEnd=(260, 260, 340, 460),
    growlT=(1.167, .9337, .7236, .5602), growlRing=(2.11, 1.688, 1.266, .8861), growlDrive=.6287, growlHz=(40, 40, 40, 60), drums=5.706,
    drumT=(.9, .7, .5, .34), body=16.28, snap=(5.963, 5.963, 7.963, 8.963), air=-17.99, airHz=5289, airMs=(961.4, 769.1, 624.9, 480.7)
))

family('Bell and Sub', 'Bell', dict(
    seed=6, hz=146.8324, size=1, crack=-3.377, crackMs=36.52, smack=.4185, smackMs=59.45, land=0, thump=.1518, thumpHz=2.108, thumpT=.2574, stage=-3.82,
    first=9, last=105, echoT=42, wall=-17.9, wallTilt=-5.499, wallHigh=-.8012, wallDrop=14.55, wallDropTilt=2.212, wallT=4.904, wallTTilt=.1992,
    own=-2.674, ownTilt=-.4438, ownColour=.8195, ownDrop=2.884, ownT=6.156, ownTTilt=.3946, gap=3.074, gapMs=117.8, tailCut=131.9, scoop=-7.277,
    centre=-1.74, press=5.211, hot=4.811, attack=39.52, release=107.5, punch=3.068, punchMs=44.73, fin=4, wide=0, split=95, meltHz=20
), dict(
    bell=-21.16, bright=5.316, ring=8.628, beat=1.121, octave=-4.732, cents=3.721, clank=-7.244, sub=-9.405, sub2=-12.22, subT=3.296, subHold=.6121,
    drive=.2621, drum=-5.712, knock=9.969
), pads=('',))

HERE = os.path.dirname(os.path.abspath(__file__)); ENGINE = os.path.join(HERE, '..', 'engine')
LEVELS = os.path.join(HERE, 'hit_levels.txt') # one line a pad, strength and note: name | velocity | note | top peak over out body, as dev/hitlevels.sh wrote them
def levels(): # name -> note -> strength -> the five numbers
    found = {}
    if os.path.exists(LEVELS):
        for line in open(LEVELS, encoding='utf-8'):
            if line.strip(): name, v, note, five = (x.strip() for x in line.split('|')); found.setdefault(name, {}).setdefault(float(note), {})[float(v)] = [float(x) for x in five.split()]
    return found

def fields(struct): # the order of the numbers is the order of their names in Hits.h
    s = open(os.path.join(ENGINE, 'Hits.h'), encoding='utf-8').read(); s = s[s.index('struct %s {' % struct):]; s = s[:s.index('void soften')]
    return [n.strip() for names in re.findall(r'^\s*(?:int|float) ([^;(]+);', s, re.M) for n in names.split(',')]
def number(v): t = str(v) if isinstance(v, int) else '%.7g' % v; return t if isinstance(v, int) else (t if '.' in t or 'e' in t else t + '.') + 'f'
def row(struct, values, pad, name): # one pad's numbers in the order of the struct; every name has to be there, and none too many
    order = fields(struct); assert sorted(order) == sorted(values), '%s: %s' % (name, sorted(set(order) ^ set(values)))
    whole = ('seed', 'lead', 'row', 'little'); pick = [values[n][pad] if isinstance(values[n], tuple) else values[n] for n in order]
    return '{' + ', '.join(number(v if n in whole else float(v)) for n, v in zip(order, pick)) + '}'

def write():
    rows = {}; kinds = []; desks = []; measured = levels()
    for name, recipe, body, own, pads in FAMILIES:
        for i, size in enumerate(pads):
            full = (name + ' ' + size).strip(); rows.setdefault(recipe, []).append('    %s, // %s' % (row(recipe + 'Hit', own, i, full), full)); at = len(rows[recipe]) - 1
            five = ', '.join('kHit%ss + %d' % (r, at) if r == recipe else 'nullptr' for r in ('Taiko', 'Slam', 'Gong', 'Drop', 'Bell'))
            notes = measured.get(full) or {0.: {v: [0] * 5 for v in STRENGTHS}} # not measured yet
            kinds.append('    {"%s", %s, %s, kHitLevels + %d, %d},' % (full, row('HitBody', body, i, full), five, len(desks), len(notes)))
            for note in sorted(notes): desks.append('    {%s, {%s}}, // %s' % (number(note), ', '.join('{' + ', '.join(number(float(x)) for x in notes[note][v]) + '}' for v in STRENGTHS), full))
    out = ['// written by tools/hits.py: change the numbers there', '#pragma once']
    for r, lines in rows.items(): out += ['static const %sHit kHit%ss[] = {' % (r, r)] + lines + ['};']
    out += ['static const HitLevels kHitLevels[] = {'] + desks + ['};', 'static const HitKind kHits[] = {'] + kinds + ['};', 'constexpr int kHitCount = %d;' % len(kinds), '']
    open(os.path.join(ENGINE, 'FactoryHits.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(out)); print(len(kinds), 'hits')

if __name__ == '__main__': write()
