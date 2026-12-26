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

# ---- 1.1.0, Cinematic Acoustic, banks A and B
TAIKO_BODY, TAIKO = dict(FAMILIES[0][2]), dict(FAMILIES[0][3])
family('Solo Giant Drum', 'Taiko', dict(TAIKO_BODY, # one drum as tall as a man: it lands late, sags as it rings and is loose in its skin
    seed=(61, 62, 63, 64), hz=(34, 54, 90, 168), size=(.58, .72, .84, 1), crack=(-9, -5, -4, -2), crackMs=(40, 34, 32, 30), smack=(-3, -2.5, -2.5, -2), smackMs=(170, 140, 118, 95),
    land=(2.5, 1.5, .8, .3), thump=(-1.5, -1.5, -2, -2.5), thumpT=(.62, .5, .32, .18), stage=(-6, -6, -6, -4), wall=-19, wallDrop=14, own=(-1, -1, .5, 1.5), ownT=(5.4, 4.8, 3.8, 3.2), press=2.5, hot=(3.6, 3.6, 4.4, 5), centre=-1.5
), dict(TAIKO, lead=1, row=0, little=0, leadT=(4.4, 3.4, 2.4, 1.6), detune=0, damp=(.42, .3, .44, .46), hard=(700, 1150, 1800, 3000), skin=(6, 7, 8, 9), skinMs=(420, 330, 270, 220), slap=(9, 12, 13, 14), stick=(0, 5, 9, 12),
    late=0, bend=(.19, .17, .15, .13), boom=(1.5, -.5, -1.5, -5), boomT=(3, 2.4, 1.3, .65), boomFast=(1.5, 1.15, .65, .34), rise=(.009, .004, .002, .001)))
family('Concert Bass Drum', 'Taiko', dict(TAIKO_BODY, # felt on a wide, thin drum: a bloom and hardly a stroke
    seed=(71, 72, 73, 74), hz=(32, 46, 82, 160), size=(.5, .62, .78, 1.05), crack=(-24, -21, -19, -16), crackMs=30, smack=(-12, -10, -9, -8), smackMs=(230, 190, 150, 115),
    land=(6, 4.5, 3, 1.8), thump=(-5, -4, -4, -4), thumpT=(.9, .7, .42, .24), stage=(-9, -9, -8, -7), wall=-22, wallTilt=-8.5, wallDrop=11, wallT=(5.4, 4.8, 4, 3.3), own=(.5, .5, 1, 2), ownTilt=-1.2, ownDrop=(5.5, 5.5, 5, 4.5), ownT=(6, 5.4, 4.4, 3.6),
    gap=2, gapMs=60, press=1.5, hot=(2, 2, 2.5, 3), punch=.2, centre=-1
), dict(TAIKO, lead=1, row=0, little=0, leadT=(5.5, 4.4, 2.8, 1.6), detune=0, damp=(.95, .9, .95, .9), hard=(210, 300, 460, 800), tilt=.1, skin=(3, 4, 5, 6), skinMs=(420, 340, 240, 165), slap=(-5, -3, -1, 1), stick=(-22, -18, -15, -12),
    late=0, bend=.035, boom=(2.5, 1.5, 0, -4), boomT=(4.2, 3.4, 1.9, .95), boomFast=(2.4, 1.9, 1, .5), rise=(.022, .016, .01, .006)))
family('Low Tom Ensemble', 'Taiko', dict(TAIKO_BODY, # a line of sticks on deep toms: tight, clear, each one sinks as it rings
    seed=(81, 82, 83, 84), hz=(43, 66, 108, 205), size=(.95, 1.15, 1.4, 1.8), crack=(-3, 0, 0, 1), crackMs=(30, 27, 25, 23), smack=(1.5, 2.5, 2, 2), smackMs=(95, 80, 70, 60), thump=(-2, -2, -2, -2),
    thumpT=(.34, .28, .19, .11), stage=(-7, -7, -7, -4), wall=-21, wallT=(3.4, 3, 2.6, 2.2), own=(-2, -2, 0, 2), ownT=(3.2, 2.9, 2.4, 2), press=4, hot=(5.5, 5.5, 6, 6.5), gap=(7, 7, 6, 5)
), dict(TAIKO, lead=2, row=(4, 4, 4, 5), little=(0, 0, 1, 1), leadT=(1.7, 1.35, .9, .55), rowT=(1.5, 1.2, .8, .5), rowTune=(1.42, 1.38, 1.3, 1.26), smallTune=(2.1, 2, 1.8, 1.7), detune=(.05, .06, .06, .06), damp=(.95, .8, .9, .85), hard=(1500, 2300, 3200, 4600),
    rowLevel=(6, 7.5, 8, 8.5), skin=-4, skinMs=(130, 100, 80, 60), slap=(12, 14, 14, 15), stick=(9, 13, 15, 16), late=(.5, .4, .35, .35), bend=(.3, .28, .26, .24), boom=(-1.5, -3, -4.5, -8), boomT=(1.3, 1, .6, .33), boomFast=(.75, .58, .35, .2)))
family('Timpani', 'Kettle', dict(FAMILIES[4][2], seed=66, hz=73.41619, crack=-15, crackMs=26, smack=-6, smackMs=85, land=1, thump=-4, thumpHz=1.6, thumpT=.3, stage=-7, wall=-23, wallTilt=-7, wallDrop=13, wallT=4.2,
    own=-3.5, ownTilt=-1, ownT=5, gap=3, press=3.5, hot=3.5, scoop=-5
), dict(count=3, skin=-14.5, bright=1, ring=6, dull=.8, cents=3, spot=.75, dead=-9, felt=-3, flap=2, sub=-13, sub2=-9, subT=2.6, subHold=.35, drive=.12), pads=('',))
family('Frame Drum Ensemble', 'Taiko', dict(TAIKO_BODY, # hands and soft sticks on thin skins without a shell: close, dry and light on its feet
    seed=(85, 86, 87, 88), hz=(44, 68, 118, 235), size=(1.05, 1.3, 1.6, 2), crack=(-13, -11, -10, -9), crackMs=22, smack=(-3, -2, -2, -2), smackMs=(75, 65, 56, 48), thump=(-6, -6, -6, -6), thumpT=(.3, .24, .16, .1),
    stage=(-13, -13, -13, -11), first=(7, 6, 6, 5), last=(80, 70, 65, 60), echoT=(30, 26, 24, 22), wall=-28, wallT=(2.6, 2.3, 2, 1.7), own=(-6, -6, -5, -4), ownT=(2.4, 2.1, 1.8, 1.5), press=2, hot=(2.5, 2.5, 3, 3), punch=.3, gap=(8, 8, 7, 6)
), dict(TAIKO, lead=1, row=(4, 4, 4, 4), little=(3, 3, 4, 5), leadT=(2.4, 1.9, 1.35, .9), rowT=(1.9, 1.5, 1.05, .7), rowTune=(1.55, 1.5, 1.45, 1.35), smallTune=(2.9, 2.7, 2.3, 2), detune=.1, damp=(.4, .35, .38, .4), hard=(1900, 2500, 3300, 4400), tilt=.35,
    rowLevel=(4, 5, 5, 5), smallLevel=(6, 7, 8, 8.5), skin=6, skinMs=(150, 125, 105, 85), slap=(13, 14, 14, 14), stick=(3, 4, 5, 6), late=(1.5, 1.4, 1.3, 1.2), bend=.05, boom=(-7, -9, -11, -14), boomT=(1.3, 1, .6, .3), boomFast=(.7, .55, .32, .18)))
CLACK = dict(TAIKO_BODY, land=0, wallTTilt=.3, wallHigh=-1, first=6, echoT=24, own=-6, ownTilt=.5, ownDrop=10, ownT=1.6, gap=8, gapMs=60, scoop=-6, centre=-3, attack=20, release=90, wide=2)
family('Stick and Rim Clacks', 'Wood', dict(CLACK, # a dozen sticks against sticks and rims. Four sizes: from staves to thin sticks
    seed=(101, 102, 103, 104), hz=(280, 520, 950, 1700), size=(.8, .95, 1.1, 1.25), crack=(-7, -6, -6, -6), crackMs=(20, 18, 16, 14), smack=(-5, -6, -7, -8), smackMs=(55, 45, 38, 32), thump=(-9, -14, -20, -26), thumpHz=(.8, .8, .8, .8), thumpT=(.12, .09, .06, .05),
    stage=(-9, -9, -9, -9), last=(85, 78, 72, 66), wall=(-28, -29, -30, -31), wallT=(2, 1.8, 1.6, 1.5), tailCut=(180, 260, 380, 500), press=2.5, hot=(3, 3, 3, 3), punch=1, meltHz=(40, 60, 90, 130), split=70
), dict(count=(7, 9, 11, 12), woodHz=1, wood=(6, 7, 7, 7), woodT=(.13, .1, .075, .055), dull=1.25, span=(1.3, 1.2, 1.1, 1), knock=(14, 13, 12, 11), knockMs=(55, 42, 32, 24), click=(6, 8, 9, 9), clickMs=(16, 14, 12, 10), late=(34, 32, 30, 28), chips=-60, chipsMs=1, falls=-60, fallsMs=1, boom=(-9, -60, -60, -60), boomT=(.4, .1, .1, .1), boomFast=(.25, .1, .1, .1), rise=.001))
family('Log and Wood Slam', 'Wood', dict(CLACK, # tree trunks and beams that fall and split
    seed=(111, 112, 113, 114), hz=(39, 62, 112, 215), size=(.7, .85, 1.05, 1.3), crack=(-6, -3, -2, -1), crackMs=(36, 32, 28, 25), smack=(-.5, .5, .5, .5), smackMs=(140, 118, 98, 80), land=(1.5, .8, .3, 0), thump=(-1, -1, -2, -3), thumpHz=(1.7, 1.55, 1.4, 1.3), thumpT=(.42, .34, .22, .13),
    stage=(-6, -6, -6, -5), first=(12, 10, 9, 8), last=(135, 115, 105, 95), echoT=(50, 44, 38, 34), wall=(-20, -20, -21, -22), wallT=(3.4, 3, 2.6, 2.2), own=(-3, -3, -2, -1), ownT=(2.8, 2.5, 2.1, 1.8), tailCut=(80, 95, 140, 220), press=4, hot=(5.5, 5.5, 6, 6), punch=1.2, meltHz=(12, 16, 26, 45), split=(95, 95, 95, 70)
), dict(count=(4, 4, 4, 5), woodHz=(5.2, 4.4, 3.2, 2.2), wood=(13, 13, 13, 12), woodT=(.5, .42, .32, .24), dull=.75, span=(1.2, 1.2, 1.1, 1), knock=(13, 13, 13, 13), knockMs=(150, 120, 90, 66), click=(3, 6, 8, 9), clickMs=(26, 24, 20, 17), late=(30, 26, 20, 16), chips=(8, 9, 9, 9), chipsMs=(760, 640, 500, 380), falls=(-7, -7, -7, -7), fallsMs=(190, 165, 140, 118),
    boom=(0, -2.5, -5, -11), boomT=(1.5, 1.05, .5, .22), boomFast=(.8, .55, .28, .13), rise=(.004, .002, .0015, .001)))

# ---- banks C and D
KINDS = {n: i for i, n in enumerate(re.findall(r'^    \{"([^"]+)", [\d.]', open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'engine', 'Bronze.h')).read(), re.M))}
STEEL = dict(CLACK, own=-5, ownTilt=0, ownT=2.4, attack=18, release=120, split=95, scoop=-7, punch=1.5)
family('Anvil and Struck Steel', 'Steel', dict(STEEL, # rails, beams, anvils and bars: a hard bright stroke that is noise before it can hold a note
    seed=(121, 122, 123, 124), hz=(42, 64, 112, 205), size=(.8, 1, 1.15, 1.3), crack=(-3, -2, -2, -3), crackMs=(34, 30, 26, 22), smack=(-2, -3, -4, -5), smackMs=(110, 90, 75, 60), land=0, thump=(-3, -4, -6, -9), thumpHz=(1.6, 1.5, 1.4, 1.3), thumpT=(.36, .28, .18, .1),
    stage=-7, last=(125, 112, 100, 90), echoT=(48, 42, 36, 32), wall=(-20, -21, -22, -23), wallT=(3.4, 3, 2.6, 2.3), tailCut=(120, 180, 260, 380), press=2, hot=(2, 2, 1.5, 1.5), meltHz=(14, 20, 32, 50)
), dict(count=(3, 3, 3, 4), modes=48, steelHz=(9, 9.5, 8.5, 7.5), span=(.7, .7, .6, .6), wide=(4, 3.6, 3.2, 2.7), steel=(6, 7, 8, 8), tilt=(-1.2, -1, -1, -1), steelT=(1.5, 1.3, 1.1, .95), dull=.32, melts=(70, 60, 50, 42), melted=(.05, .045, .04, .035),
    clank=(11, 12, 12, 11), clankMs=(46, 38, 32, 26), box=(4, 2, -2, -6), boxHz=(5, 4.4, 3.6, 3), boxMs=(170, 130, 90, 60), late=(9, 8, 7, 6), falls=-60, fallsMs=1, rattle=(-3, -5, -60, -60), rattleMs=(420, 340, 1, 1),
    boom=(-1, -3, -6, -11), boomT=(1.5, 1.1, .5, .24), boomFast=(.8, .6, .28, .14), rise=(.003, .002, .001, .001)))
CYMBALS = dict(TAIKO_BODY, size=(.8, 1, .8, 1), crackMs=30, smackMs=120, land=0, thump=(-5, -8, -60, -60), thumpHz=1.4, stage=-9, wall=(-17, -19, -60, -60), wallTilt=-1.5, wallHigh=1, wallDrop=9, wallT=(4.4, 3.4, 3, 3), wallTTilt=.1, own=(-8, -9, -9, -9), ownT=3, ownTilt=-.5, gap=4, tailCut=260, scoop=-9, press=1.5, hot=1.5, punch=1, attack=20, release=160, centre=-8)
family('Cymbal Crash and Swell', 'Cymbal', dict(CYMBALS, seed=(131, 132, 133, 134), hz=(52, 74, 52, 74), crack=(-7, -6, -60, -60), smack=(-4, -5, -60, -60)
), dict(first=(KINDS['Clash pair'], KINDS['Clash pair'], KINDS['Soft roll'], KINDS['Soft roll']), plate=(.74, .95, .8, 1.05), lasts=(1.25, .9, .62, .5), level=(12, 12, 13, 13), second=(KINDS['Endless air'], KINDS['Bright 18'], KINDS['Endless air'], KINDS['Endless air']), plate2=(.72, .95, .8, 1), lasts2=(.95, .75, .55, .45), level2=(8, 7, 8, 8),
    swell=(0, 0, 2.6, 1.3), splash=(9, 7, -60, -60), boom=(-6, -12, -60, -60), boomT=(1.6, .9, .1, .1), boomFast=(1, .5, .1, .1), rise=(.004, .003, .001, .001)), pads=('Crash Low', 'Crash High', 'Swell Long', 'Swell Short'))
NOTES = dict(FAMILIES[4][2])
family('Bowed Metal', 'Note', dict(NOTES, seed=135, hz=146.8324, crack=-60, smack=-60, thump=-60, wall=-60, own=-6, ownTilt=-1, ownT=6, stage=-9, press=2, hot=1.5, punch=0, gap=0, attack=60, release=200, scoop=-4
), dict(set=2, count=4, level=-14, bright=4, ring=6, dull=.8, cents=2.5, beat=.7, stretch=0, spot=.5, top=6500, speak=420, late=200, knock=-60, knockHz=400, knockMs=1, snap=-60, snapHz=3000, snapMs=1, breath=3, sub=-22, sub2=-8, subT=5, subHold=1.2, drive=0, even=1.1), pads=('',))
family('Low Piano String Slam', 'Note', dict(NOTES, seed=141, hz=36.7081, crack=-9, crackMs=26, smack=-7, smackMs=90, thump=-9, thumpT=.3, stage=-8, wall=-29, wallT=4.2, own=-3, ownT=6, press=4, hot=4, gap=3
), dict(set=0, count=6, level=9, bright=3, ring=9, dull=.5, cents=1.5, beat=.07, stretch=.00022, spot=.11, top=2700, speak=0, late=14, knock=5, knockHz=330, knockMs=110, snap=3, snapHz=3000, snapMs=26, breath=-60, sub=-20, sub2=-14, subT=3, subHold=.3, drive=.2, even=.9), pads=('',))
family('Snapped String Ensemble', 'Note', dict(NOTES, seed=142, hz=73.41619, crack=-6, crackMs=22, smack=-8, smackMs=60, thump=-13, thumpT=.16, stage=-10, wall=-31, wallT=3, own=-6, ownT=3, press=3, hot=3, gap=5
), dict(set=0, count=9, level=12, bright=3, ring=2.4, dull=.7, cents=2.6, beat=.14, stretch=.00008, spot=.16, top=2600, speak=0, late=20, knock=4, knockHz=420, knockMs=60, snap=15, snapHz=3300, snapMs=20, breath=-60, sub=-16, sub2=-8, subT=.9, subHold=.05, drive=0, even=.8), pads=('',))
family('Tubular Bell', 'Note', dict(NOTES, seed=143, hz=293.6648, crack=-13, crackMs=22, smack=-9, smackMs=60, thump=-16, thumpT=.15, stage=-9, wall=-30, wallT=4, own=-5, ownT=6, press=1, hot=1, gap=0, punch=.5, scoop=-4
), dict(set=1, count=2, level=-6, bright=0, ring=9, dull=1, cents=2, beat=.55, stretch=0, spot=.5, top=5200, speak=0, late=3, knock=-7, knockHz=600, knockMs=60, snap=1, snapHz=4200, snapMs=16, breath=-60, sub=-60, sub2=-60, subT=1, subHold=.1, drive=0, even=1.4), pads=('',))
family('Door and Container Slam', 'Steel', dict(STEEL, # a door as heavy as a car, a container, a hatch and a cage: hollow, with a latch that rattles on
    seed=(151, 152, 153, 154), hz=(38, 58, 100, 190), size=(.6, .72, .88, 1.05), crack=(-6, -5, -4, -4), crackMs=(40, 36, 32, 28), smack=(.5, .5, 0, 0), smackMs=(170, 145, 120, 95), land=(2, 1, .5, .3), thump=(0, 0, -1, -2), thumpHz=(1.7, 1.6, 1.5, 1.4), thumpT=(.5, .4, .26, .15),
    stage=-4.5, first=(13, 11, 10, 9), last=(150, 130, 115, 100), echoT=(60, 52, 44, 38), wall=(-17, -18, -19, -20), wallT=(4, 3.5, 3, 2.6), tailCut=(75, 90, 130, 200), press=4, hot=(4.5, 4.5, 4.5, 4.5), meltHz=(9, 13, 22, 38)
), dict(count=(2, 2, 2, 3), modes=56, steelHz=(3.4, 3.2, 2.9, 2.6), span=(.5, .5, .5, .5), wide=(4.2, 4, 3.8, 3.5), steel=(9, 9, 8.5, 8), tilt=(-2.2, -1.9, -1.6, -1.4), steelT=(1.9, 1.6, 1.25, 1), dull=.38, melts=(45, 40, 34, 28), melted=(.08, .075, .07, .065),
    clank=(4, 5, 6, 7), clankMs=(60, 52, 44, 36), box=(8, 8, 8, 7), boxHz=(4.4, 4, 3.4, 2.9), boxMs=(620, 500, 380, 280), late=(16, 14, 12, 12), falls=(-3, -3, -3, -4), fallsMs=(290, 245, 200, 165), rattle=(9, 10, 10, 10), rattleMs=(1300, 1100, 900, 700),
    boom=(1, -1, -3, -8), boomT=(1.9, 1.4, .7, .32), boomFast=(1, .75, .38, .18), rise=(.006, .004, .002, .001)))

# ---- 1.2.0, Cinematic Synthetic, banks A and B (Sub Drop stands above: it was one of the five test families)
SYNTH = dict(FAMILIES[4][2], crack=-14, crackMs=24, smack=-9, smackMs=80, thump=-8, thumpHz=1.6, thumpT=.3, stage=-9, wall=-27, wallT=4, own=-5, ownT=5, gap=3, gapMs=110, press=3, hot=3, punch=.6, scoop=-3, centre=-3)
BLAST = dict(SYNTH, crack=-20, smack=-15, thump=-14, wall=-31, own=-4, attack=60, release=180, punch=.3, scoop=0)
MACHINE = dict(pulse=0, pulseHz=.3, clang=0, clangBy=1, crush=0, bits=16, flange=0, flangeHz=.2, flangeMs=3, talk=0, talkHz=1, talkQ=7, gate=0, gateHz=16, gateEnd=16, gateT=1, dive=0, diveT=1, zap=-60, zapFrom=60, zapTo=1, zapMs=40, chats=0, chat=-60, chatHz=2400, chatT=1.5)
BRAAM = dict(MACHINE, kind=0, count=12, level=2, cents=9, below=0, above=-5, attack=.07, hold=1.05, ring=3.4, shut=2.6, open=48, opens=.12, closes=1.9, q=.75, track=.55, mouth1=0, gain1=0, mouth2=0, gain2=0, push=11, crook=.12, gap=0, top=11000, flutter=0, depth=0, uneven=0,
    index=0, ratio=1, indexT=1, indexEnd=0, scoop=0, scoopT=.05, sway=.25, swayHz=.35, haze=.0008, buzz=0, bite=-2, biteHz=900, biteMs=120, breath=-60, sub=-12, sub2=-12, subT=3, subHold=.95, drive=.15, even=1)
family('Sub Boom', 'Braam', dict(SYNTH, seed=161, hz=36.7081, crack=-16, smack=-7, thump=-2, thumpT=.36, stage=-8, wall=-25, wallTilt=-7, press=2, hot=2, own=-7
), dict(BRAAM, kind=4, count=4, level=-14, cents=5, below=-60, above=-4, attack=.004, hold=.15, ring=2.6, shut=2, open=9, opens=.004, closes=.9, push=3, crook=.2, top=9000, track=.7, index=1.7, ratio=1, indexT=.5, indexEnd=.45, scoop=9, scoopT=.022, sway=.3, bite=0, biteHz=420, biteMs=130, sub=-2, sub2=-10, subT=4.6, subHold=.35, drive=.12, even=.2), pads=('',))
family('Distorted Boom', 'Quake', dict(TAIKO_BODY, # a loudspeaker that gives up under a boom
    seed=(171, 172, 173, 174), hz=(38, 58, 100, 190), size=(.75, .95, 1.15, 1.4), crack=(-7, -5, -4, -3), crackMs=(34, 30, 27, 24), smack=(0, 0, 0, 0), smackMs=(140, 115, 95, 75), land=0, thump=(-3, -3, -4, -5), thumpT=(.4, .32, .2, .12), stage=(-9, -9, -9, -8), wall=(-19, -19, -20, -21), wallT=(4, 3.5, 3, 2.5), own=-3, ownT=(3.6, 3.2, 2.7, 2.2), press=4, hot=(7, 7, 7.5, 8), centre=-2
), dict(MACHINE, grit=(9, 9, 9, 9), gritT=(2.6, 2.2, 1.7, 1.2), open=(75, 58, 40, 26), shut=(2.5, 2.5, 2.2, 2), push=26, crook=.4, gap=.08, buzz=1, haze=(.12, .13, .16, .19), earth=-60, earthHz=1, earthT=1, waves=0, stones=-60, stonesHz=1000, stonesT=1,
    knock=(11, 11, 11, 11), knockHz=(7, 6, 5, 4), knockMs=(150, 125, 95, 70), snap=(3, 5, 6, 7), boom=(1, 0, -1, -4), start=3, sink=5, boomT=(2.6, 2, 1.1, .55), boomFast=(1.5, 1.1, .6, .3), hold=(.12, .09, .06, .04), drive=(.45, .45, .4, .4), rise=(.003, .002, .0015, .001)))
family('Seismic Rumble', 'Quake', dict(TAIKO_BODY, # the ground: a shock, then waves that come later and weaker, and what they shake loose
    seed=(181, 182, 183, 184), hz=(33, 47, 82, 160), size=(.55, .7, .9, 1.2), crack=(-14, -12, -11, -10), crackMs=36, smack=(-4, -4, -4, -4), smackMs=(200, 170, 140, 110), land=(3, 2, 1.4, .8), thump=(-4, -4, -5, -6), thumpT=(.7, .55, .36, .2), stage=(-9, -9, -9, -8), wall=(-15, -15, -16, -17), wallTilt=-8, wallDrop=8, wallT=(6.5, 5.8, 4.8, 3.8), own=(0, 0, 0, 1), ownTilt=-1, ownT=(5.6, 5, 4.2, 3.4), gap=1.5, tailCut=(60, 70, 100, 170), press=2.5, hot=(3.5, 3.5, 4, 4.5), centre=-1
), dict(MACHINE, grit=-60, gritT=1, open=8, shut=2, push=6, crook=0, gap=0, buzz=0, haze=0, earth=(9, 9, 9, 9), earthHz=(1.6, 1.5, 1.35, 1.2), earthT=(4.4, 3.8, 3, 2.3), waves=(9, 9, 8, 7), stones=(-6, -5, -4, -4), stonesHz=(700, 900, 1200, 1700), stonesT=(3, 2.6, 2, 1.5),
    knock=(6, 6, 6, 6), knockHz=(5, 4.5, 4, 3.4), knockMs=(260, 220, 170, 120), snap=(-9, -7, -6, -5), boom=(1, 0, -2, -6), start=1.8, sink=6, boomT=(4.4, 3.6, 2, 1), boomFast=(2.6, 2.1, 1.2, .6), hold=(.3, .25, .15, .08), drive=.15, rise=(.016, .012, .007, .004)))
family('Brass Braam', 'Braam', dict(BLAST, seed=191, hz=73.41619), dict(BRAAM, cents=7, opens=.2, open=40, scoop=-1.2, scoopT=.05, flutter=23, depth=.16, uneven=.5, mouth1=480, gain1=.9, mouth2=1300, gain2=1.3, breath=-22), pads=('',))
family('Saw Braam', 'Braam', dict(BLAST, seed=192, hz=73.41619, stage=-12), dict(BRAAM, kind=1, count=16, cents=18, above=-2, attack=.02, opens=.03, open=95, closes=1.1, shut=3, push=5, crook=0, top=14000, sway=.5, hold=1.1, bite=0, biteHz=1400), pads=('',))
family('FM Braam', 'Braam', dict(BLAST, seed=193, hz=73.41619), dict(BRAAM, kind=2, count=9, cents=5, above=-3, attack=.03, open=70, shut=5, closes=2.4, push=3, crook=.15, index=5.5, ratio=3.007, indexT=.6, indexEnd=1.3, top=11000, flutter=5.5, depth=.12, uneven=.4, bite=-1, biteHz=2200, biteMs=90, sway=.4), pads=('',))
family('Broken Braam', 'Braam', dict(BLAST, seed=194, hz=73.41619, hot=5), dict(BRAAM, kind=3, count=6, cents=12, attack=.012, opens=.02, open=60, closes=2, push=24, crook=.9, gap=.3, buzz=2.2, top=6500, mouth1=950, gain1=2.6, mouth2=2700, gain2=2.4, flutter=16, depth=.85, uneven=1.4, haze=.002, bite=2, biteHz=1100, biteMs=150, drive=.35), pads=('',))

# the same two banks for a colder future: the ones above were liked, and stay
family('Pulse Boom', 'Braam', dict(SYNTH, seed=261, hz=36.7081, crack=-14, smack=-7, thump=-1, thumpT=.3, stage=-10, wall=-30, press=2.5, hot=3, own=-8
), dict(BRAAM, kind=4, count=4, level=-7, cents=6, below=-60, above=-3, attack=.003, hold=.25, ring=2.4, shut=3, open=70, opens=.004, closes=.45, q=3.2, push=6, crook=.1, top=11000, track=.7, pulse=.9, pulseHz=.5, crush=48, bits=5, flange=.7, flangeHz=.22, flangeMs=5, sway=.5, swayHz=.7, bite=-2, biteHz=2400, biteMs=60, sub=-2, sub2=-10, subT=4, subHold=.35, drive=.12, even=.2,
    zap=2, zapFrom=170, zapTo=1, zapMs=55, chats=0), pads=('',))
family('Power Down', 'Quake', dict(TAIKO_BODY, # the reactor stops: it stutters, sinks and is gone
    seed=(271, 272, 273, 274), hz=(44, 66, 110, 210), size=(.8, 1, 1.2, 1.5), crack=(-9, -7, -6, -5), crackMs=(30, 26, 23, 20), smack=-4, smackMs=(120, 100, 80, 60), land=0, thump=(-3, -3, -4, -5), thumpT=(.35, .28, .18, .12), stage=-11, wall=(-24, -24, -25, -26), wallT=(3, 2.7, 2.2, 1.8), own=-7, ownT=(2.6, 2.3, 1.9, 1.5), press=3, hot=5, centre=-2
), dict(MACHINE, grit=(9, 9, 9, 9), gritT=(3.4, 2.9, 2.2, 1.6), open=(60, 46, 32, 20), shut=3, push=16, crook=.3, gap=.05, buzz=.5, haze=(.05, .06, .08, .1), earth=-60, earthHz=1, earthT=1, waves=0, stones=-60, stonesHz=1000, stonesT=1,
    knock=8, knockHz=(8, 7, 5.5, 4), knockMs=(110, 95, 75, 55), snap=(4, 5, 6, 7), boom=(2, 1, 0, -3), start=2.6, sink=(17, 17, 15, 13), boomT=(2.4, 1.9, 1.1, .6), boomFast=(1.6, 1.2, .7, .4), hold=(.35, .28, .18, .1), drive=.35, rise=.002,
    pulse=.8, pulseHz=.8, clang=.35, clangBy=2.73, crush=37, bits=5, gate=.92, gateHz=(22, 24, 27, 30), gateEnd=(3, 3.5, 4, 5), gateT=(.55, .45, .35, .25), dive=(30, 30, 28, 24), diveT=(1.3, 1.1, .8, .5), chats=(9, 8, 7, 6), chat=-13, chatHz=2600, chatT=(1.6, 1.3, 1, .7)))
family('Crushed Boom', 'Quake', dict(TAIKO_BODY, # a boom in too few numbers
    seed=(281, 282, 283, 284), hz=(38, 58, 100, 190), size=(.8, 1, 1.25, 1.5), crack=(-7, -5, -4, -3), crackMs=(30, 26, 23, 20), smack=0, smackMs=(120, 100, 80, 60), land=0, thump=(-3, -3, -4, -5), thumpT=(.35, .28, .18, .1), stage=-11, wall=(-24, -24, -25, -26), wallT=(3, 2.6, 2.2, 1.8), own=-6, ownT=(2.8, 2.5, 2.1, 1.7), press=4, hot=(7, 7, 7.5, 8), centre=-2
), dict(MACHINE, grit=(11, 11, 11, 11), gritT=(2.4, 2, 1.5, 1), open=(150, 110, 70, 40), shut=(6, 6, 5, 4), push=20, crook=.3, gap=.1, buzz=1.4, haze=(.12, .13, .16, .19), earth=-60, earthHz=1, earthT=1, waves=0, stones=-60, stonesHz=1000, stonesT=1,
    knock=9, knockHz=(8, 7, 5.5, 4), knockMs=(120, 100, 80, 60), snap=(6, 7, 8, 9), boom=(1, 0, -1, -4), start=3, sink=6, boomT=(2.2, 1.7, 1, .5), boomFast=(1.3, 1, .55, .3), hold=(.12, .09, .06, .04), drive=.45, rise=(.002, .002, .0015, .001),
    clang=.5, clangBy=5.37, crush=(61, 47, 33, 21), bits=2.6, flange=.6, flangeHz=.31, flangeMs=4, zap=-3, zapFrom=(140, 100, 65, 36), zapTo=1, zapMs=(50, 45, 38, 30)))
family('Reactor Rumble', 'Quake', dict(TAIKO_BODY, # an engine as large as a street: it catches, throbs and shakes its bolts
    seed=(291, 292, 293, 294), hz=(33, 47, 82, 160), size=(.6, .8, 1, 1.3), crack=(-12, -10, -9, -8), crackMs=32, smack=-4, smackMs=(180, 150, 120, 95), land=(2, 1.5, 1, .6), thump=(-4, -4, -5, -6), thumpT=(.6, .5, .32, .18), stage=-10, wall=(-25, -25, -26, -27), wallTilt=-7, wallDrop=8, wallT=(5.5, 5, 4.2, 3.4), own=(-6, -6, -6, -5), ownTilt=-1, ownT=(5, 4.5, 3.8, 3), gap=1.5, tailCut=(60, 70, 100, 170), press=2.5, hot=(4, 4, 4.5, 5), centre=-1
), dict(MACHINE, grit=(13, 13, 13, 13), gritT=(6, 5.2, 4.2, 3.2), open=(110, 84, 54, 32), shut=(4, 4, 3.5, 3), push=9, crook=.5, gap=0, buzz=.5, haze=(.05, .055, .065, .08), earth=-1, earthHz=(1.6, 1.5, 1.35, 1.2), earthT=(4, 3.5, 2.8, 2.2), waves=(7, 7, 6, 5), stones=(-7, -6, -5, -5), stonesHz=(1500, 1800, 2200, 2800), stonesT=(3, 2.6, 2, 1.5),
    knock=6, knockHz=(5, 4.5, 4, 3.4), knockMs=(220, 190, 150, 105), snap=(-3, -2, -1, 0), boom=(1, 0, -2, -6), start=1.8, sink=5, boomT=(4.2, 3.5, 2, 1), boomFast=(2.6, 2.1, 1.2, .6), hold=(.3, .25, .15, .08), drive=.2, rise=(.012, .009, .006, .004),
    clang=.6, clangBy=1.37, flange=.8, flangeHz=.13, flangeMs=9, pulse=.8, pulseHz=.6, crush=71, bits=6, gate=.8, gateHz=(5, 5.5, 6.5, 8), gateEnd=(9, 10, 12, 15), gateT=1.6, chats=(14, 12, 10, 8), chat=-10, chatHz=1700, chatT=(3, 2.6, 2, 1.5)))
family('Neon Brass', 'Braam', dict(BLAST, seed=291, hz=73.41619, crack=-15), dict(BRAAM, count=12, cents=11, attack=.03, hold=1.3, ring=3.6, shut=3, open=130, opens=.34, closes=1.5, q=2.6, push=5, crook=0, top=14000, track=.5, pulse=.75, pulseHz=.35, scoop=-5, scoopT=.045, sway=.3, flange=.55, flangeHz=.16, flangeMs=6, bite=-4, biteHz=2600, biteMs=70, sub=-12), pads=('',))
family('Android Braam', 'Braam', dict(BLAST, seed=292, hz=73.41619, crack=-14), dict(BRAAM, kind=1, count=6, cents=6, above=-2, attack=.012, hold=1.6, ring=2.2, shut=8, open=170, opens=.02, closes=3, q=.7, push=16, crook=.2, top=9000, mouth1=640, gain1=5, mouth2=1500, gain2=7, talk=1, talkHz=2.6, talkQ=8, clang=.3, clangBy=1, bite=-1, biteHz=1800, biteMs=70, sub=-13), pads=('',))
family('Hologram Braam', 'Braam', dict(BLAST, seed=293, hz=73.41619, crack=-13), dict(BRAAM, kind=2, count=8, cents=7, above=-2, attack=.02, hold=1.1, ring=4, shut=12, open=170, opens=.02, closes=3, push=2, crook=0, top=14000, index=7, ratio=2, indexT=.35, indexEnd=2.2, clang=.45, clangBy=3, flange=.9, flangeHz=.24, flangeMs=4, sway=.6, swayHz=.5, bite=-2, biteHz=4200, biteMs=60, sub=-12, zap=-6, zapFrom=70, zapTo=2, zapMs=70, chats=16, chat=-9, chatHz=3200, chatT=2.6), pads=('',))
family('Glitch Braam', 'Braam', dict(BLAST, seed=294, hz=73.41619, hot=5, crack=-12), dict(BRAAM, kind=3, count=6, cents=9, attack=.004, hold=1.2, ring=2.6, opens=.01, open=130, shut=6, closes=2.4, push=12, crook=.15, gap=.05, buzz=.2, top=11000, mouth1=1100, gain1=2.4, mouth2=2900, gain2=2, pulse=.6, pulseHz=.9, crush=40, bits=3.6, gate=1, gateHz=19, gateEnd=4, gateT=.7, dive=12, diveT=1.4, flange=.4, flangeMs=2.5, zap=-3, zapFrom=90, zapTo=1, zapMs=60, bite=1, biteHz=2600, biteMs=80, drive=.3, chats=12, chat=-6, chatHz=2600, chatT=1.6), pads=('',))

# ---- banks C and D
COLD = dict(TAIKO_BODY, land=0, stage=-12, wall=-60, own=-60, press=3, hot=4, centre=-2)
FUTURE = dict(MACHINE, tuned=0, cuts=1, cutFast=1, beats=0, fadeT=1, **{'from': -46}, shape=1, cut=0, air=-60, airFrom=300, airTo=6000, airBend=1, airQ=1, airFall=0, airFallT=1, hiss=-60, hissFrom=2000, hissTo=9000, pan=0, width=.6, voice=-60, cents=9, lift=0, liftShape=1, open=60, shut=3, push=8, crook=.1, gap=0, buzz=0, haze=.001, bottom=98, count=8,
    boom=-60, start=3, sink=5, boomT=1, boomFast=.6, hold=.05, drive=.3, rise=.002, knock=-60, knockHz=6, knockMs=90, snap=-60, arcs=0, arc=-60, arcHz=4000, arcT=1, shreds=0, shred=-60, shredHz=1500, close=-60)
IMPACT = dict(COLD, seed=(301, 302, 303, 304), hz=(38, 58, 100, 190), size=(.8, 1, 1.25, 1.5), crack=(-6, -5, -4, -3), crackMs=(30, 26, 23, 20), smack=0, smackMs=(120, 100, 80, 60), thump=(-2, -2, -3, -4), thumpT=(.35, .28, .18, .1), wall=(-24, -24, -25, -26), wallT=(2.6, 2.3, 1.9, 1.5), own=-7, ownT=(2.4, 2.1, 1.7, 1.3), press=4, hot=(6, 6, 6.5, 7))
family('Digital Slam', 'Future', IMPACT, dict(FUTURE, boom=(2, 1, 0, -3), boomT=(1.5, 1.2, .8, .45), boomFast=(.9, .7, .45, .28), hold=(.08, .07, .05, .03), drive=.5, knock=(12, 12, 12, 12), knockHz=(9, 7.5, 6, 4.4), knockMs=(130, 110, 85, 65), snap=(8, 9, 10, 11),
    voice=9, fadeT=(.75, .65, .5, .36), count=6, cents=900, haze=(.1, .11, .13, .16), open=(190, 130, 80, 44), shut=(8, 7, 6, 5), push=14, crook=.2, bits=3, crush=(83, 61, 43, 27), clang=.4, clangBy=6.71, bottom=80, zap=2, zapFrom=(190, 130, 80, 44), zapMs=(40, 35, 30, 24)))
family('Glitch Burst', 'Future', dict(IMPACT, seed=(311, 312, 313, 317), thump=-12, smack=-12, crack=(-12, -12, -12, -12), wall=-60, own=-14, hot=4), dict(FUTURE, boom=(-5, -6, -8, -12), boomT=(.6, .5, .35, .25), boomFast=(.35, .3, .22, .16), hold=.02, knock=-1, knockHz=(9, 7.5, 6, 4.4), knockMs=(80, 70, 55, 45), snap=-2,
    shreds=(26, 28, 30, 32), shred=10, shredHz=(800, 1200, 1800, 2700), voice=2, fadeT=(1.1, 1, .8, .7), count=4, cents=900, haze=.12, open=(150, 110, 70, 40), shut=6, push=12, bits=2.2, crush=(53, 41, 29, 19), gate=1, gateHz=(16, 18, 21, 24), gateEnd=(9, 10, 12, 14), gateT=.5, clang=.5, clangBy=4.31))
family('Electric Discharge', 'Future', dict(IMPACT, seed=(321, 322, 323, 324), thump=-6, smack=-3, wall=(-21, -21, -22, -23), wallT=(3.4, 3, 2.5, 2), own=-4, ownT=(2.8, 2.5, 2.1, 1.7), hot=5), dict(FUTURE, boom=(-1, -2, -3, -6), boomT=(1.8, 1.4, .9, .5), boomFast=(1, .8, .5, .3), knock=7, knockHz=(9, 7.5, 6, 4.4), knockMs=(110, 95, 75, 55), snap=(12, 13, 14, 14),
    arcs=60, arc=9, arcHz=(3400, 4000, 4800, 5800), arcT=(1.5, 1.3, 1, .8), voice=6, fadeT=(1.7, 1.45, 1.1, .85), count=5, cents=300, haze=(.03, .035, .04, .05), open=(260, 170, 100, 55), shut=(30, 24, 16, 10), push=22, crook=.5, gap=.45, buzz=2.6, bottom=(300, 340, 420, 560), gate=.7, gateHz=(50, 50, 50, 50), gateEnd=(11, 13, 16, 20), gateT=.35))
family('Imploding Hit', 'Future', dict(IMPACT, seed=(331, 332, 333, 334), wall=-60, own=-16, ownT=.8, hot=5), dict(FUTURE, beats=(2, 2, 1, 1), fadeT=.03, **{'from': (-22, -22, -20, -20)}, shape=2.2, air=(8, 8, 8, 8), airFrom=(2600, 3000, 3600, 4400), airTo=(170, 260, 420, 700), airBend=1.6, airQ=1.4, hiss=-2, hissFrom=9000, hissTo=2600, width=.8,
    voice=4, count=5, cents=900, haze=(.08, .09, .11, .14), lift=-26, liftShape=2, open=(60, 46, 34, 22), shut=(40, 30, 20, 12), push=12, clang=.5, clangBy=3.37, boom=(1, 0, -1, -4), boomT=(.9, .7, .5, .3), boomFast=(.5, .42, .3, .2), hold=.05, drive=.4, knock=11, knockHz=(9, 7.5, 6, 4.4), knockMs=(120, 100, 80, 60), snap=(6, 7, 8, 9), close=10))
BARS = ('1 Beat', '2 Beats', '1 Bar', '2 Bars')
LEAD = dict(COLD, crack=-60, smack=-60, thump=-60, press=2, hot=3, wallT=(.5, 1, 2, 4))
# a pad's Decay goes to 12 s, so the riser of eight bars says 8 s there and not 16. Only the proportion to wallT counts (onTheBeat)
family('Riser', 'Future', dict(LEAD, seed=(341, 342, 343, 344), hz=73.41619, wallT=(2, 4, 8, 8), centre=0), dict(FUTURE, tuned=1, beats=(4, 8, 16, 32), fadeT=.12, **{'from': (-34, -36, -40, -44)}, shape=(.9, .9, .85, .8), air=1, airFrom=280, airTo=5200, airQ=1.8, hiss=-5, hissFrom=2500, hissTo=11000, voice=6, count=12, cents=12, lift=(12, 24, 24, 24), liftShape=1.3, open=130, shut=4, push=6, pulse=.7, pulseHz=.6, flange=.6, flangeHz=.15, flangeMs=5, cut=.75, cuts=(2, 1, 1, 1), cutFast=(8, 8, 8, 8)), pads=('1 Bar', '2 Bars', '4 Bars', '8 Bars'))
family('Downlifter', 'Future', dict(LEAD, seed=(351, 352, 353, 354), hz=(220, 200, 180, 160)), dict(FUTURE, beats=(-1, -2, -4, -8), fadeT=(.9, 1.7, 3.2, 6), air=8, airTo=(7000, 7500, 8000, 9000), airFall=(260, 220, 190, 160), airFallT=(.16, .32, .65, 1.3), airQ=1.6, hiss=-1, hissTo=9000, width=.9, voice=4, count=6, cents=300, haze=.05, dive=(30, 36, 40, 44), diveT=(.3, .6, 1.2, 2.4), open=40, shut=4, push=8, bits=4, crush=40, flange=.8, flangeHz=(.6, .4, .25, .15), flangeMs=6, gate=.5, gateHz=(24, 24, 22, 20), gateEnd=(8, 6, 4, 3), gateT=(.3, .6, 1.1, 2)), pads=BARS)
family('Whoosh-By', 'Future', dict(LEAD, seed=(361, 362, 363, 364), hz=(150, 130, 110, 90)), dict(FUTURE, beats=(.5, 1, 2, 4), fadeT=(.5, .95, 1.8, 3.4), **{'from': -40}, shape=.7, air=8, airFrom=(500, 420, 360, 300), airTo=(3400, 3000, 2600, 2200), airBend=2, airQ=1.3, airFall=(420, 360, 300, 260), airFallT=(.12, .22, .4, .8), hiss=-3, hissFrom=1800, hissTo=8000, pan=.95, width=.35,
    voice=5, count=5, cents=900, haze=.11, lift=-2, open=38, shut=6, push=10, crook=.3, dive=9, diveT=(.1, .18, .35, .7), clang=.5, clangBy=1.41, flange=.8, flangeHz=(.9, .5, .3, .15), flangeMs=5), pads=BARS)
family('Reverse Suck', 'Future', dict(LEAD, seed=(371, 372, 373, 374), hz=(120, 110, 100, 90)), dict(FUTURE, beats=(1, 2, 4, 8), fadeT=.018, **{'from': (-50, -52, -54, -56)}, shape=(1.3, 1.4, 1.5, 1.6), air=8, airFrom=(240, 220, 200, 180), airTo=(5200, 5200, 5200, 5200), airBend=1.8, airQ=.9, hiss=-1, hissFrom=5000, hissTo=11000, width=.95,
    voice=5, count=6, cents=700, haze=.09, lift=19, liftShape=2.4, open=90, shut=5, push=14, bits=3.2, crush=37, clang=.35, clangBy=2.63, cut=.6, cuts=(4, 2, 2, 1), cutFast=(8, 8, 8, 8)), pads=BARS)


# ---- 1.3.0: out of old tales
MYTH = dict(tuned=0, chord=0, beats=0, drums=0, drum=0, drumHz=1, drumT=1, damp=1, hard=900, span=.6, late=14, skin=-60, skinMs=140, stick=-60, pieces=0, plate=0, plateHz=8, plateT=.5, dull=.5, wide=4, melts=30, melted=.2, clank=-60, clankMs=60,
    grains=0, grain=-60, grainHz=2500, grainWide=1.2, grainQ=1.4, grainMs=20, grainAt=.02, grainT=1, grainFall=18, air=-60, airUp=0, airLow=-40, airShape=1, air1=200, air2=800, airBend=1, airQ=.9, airT=1, airFall=0, airFallT=.4, hiss=-60, hiss1=3000, hiss2=7000, width=.7,
    voices=0, voice=-60, voiceHz=1, cents=30, attack=.02, hold=.2, ring=1.5, shut=3, open=20, opens=.05, closes=1, q=.8, mouth1=0, gain1=0, mouth2=0, gain2=0, push=8, crook=.1, gap=0, buzz=0, haze=.01, hazeHz=20, flutter=0, depth=0, uneven=0, scoop=0, scoopT=.05, dive=0, diveT=1, climb=0, bottom=80,
    tones=0, glass=-60, bright=0, glassT=4, speak=40, beat=.6, boom=-60, start=2.2, sink=5, boomT=1.5, boomFast=.8, drop=.08, drive=.15, rise=.003, again=0, againS=.4, againLess=10, knock=-60, knockHz=5, knockMs=110, snap=-60, sub=-60, sub2=-10, subT=3, subHold=.2)
TALE = dict(TAIKO_BODY, seed=(401, 402, 403, 404), hz=(38, 54, 90, 170), size=(.6, .75, .95, 1.25), crack=(-14, -12, -11, -10), crackMs=(34, 30, 26, 22), smack=(-3, -3, -3, -3), smackMs=(170, 145, 115, 85), land=(2, 1.5, 1, .5), thump=(-2, -2, -3, -4), thumpT=(.5, .4, .26, .16), stage=-9, wall=(-21, -21, -22, -23), wallT=(4, 3.5, 2.9, 2.3), own=-4, ownT=(3.4, 3, 2.4, 1.9), press=3, hot=(4, 4, 4.5, 5), centre=-1)
family('Drums in the Deep', 'Myth', dict(TALE, crack=(-22, -20, -18, -17), smack=-6, stage=(-5, -5, -5, -5), wall=(-15, -15, -16, -17), wallT=(5.6, 5, 4.2, 3.4), wallTilt=-7, own=-1, ownT=(4.8, 4.2, 3.5, 2.8)), dict(MYTH, drums=(3, 3, 3, 4), drum=(6, 6, 7, 8), drumHz=1.05, drumT=(1.7, 1.4, 1, .65), damp=1.25, hard=(420, 480, 620, 900), late=9, skin=4, skinMs=(260, 220, 170, 120), stick=-14,
    boom=(2, 1, -1, -4), start=1.7, boomT=(3, 2.4, 1.4, .8), boomFast=(1.7, 1.4, .8, .45), drop=(.2, .16, .1, .06), rise=(.009, .007, .004, .003), again=1, againS=(.46, .42, .36, .3), againLess=13, knock=3, knockHz=(4.5, 4, 3.5, 3), knockMs=(220, 190, 150, 110),
    voices=6, voice=(2, 2, 1, 0), voiceHz=(2.1, 1.9, 1.6, 1.3), cents=500, attack=.22, hold=(.3, .26, .2, .14), ring=(2.6, 2.2, 1.7, 1.2), shut=2, open=9, opens=.25, closes=.8, mouth1=260, gain1=1.2, mouth2=620, gain2=1.4, push=10, crook=.3, haze=.07, hazeHz=14, flutter=11, depth=.5, uneven=1.4, scoop=-4, scoopT=.4))
family('Fire Demon', 'Myth', dict(TALE, seed=(411, 412, 413, 414), hz=(34, 48, 80, 150), stage=-11, press=3.5, hot=(6, 6, 6.5, 7)), dict(MYTH, boom=(2, 1, 0, -3), start=2.4, boomT=(1.9, 1.5, .9, .5), boomFast=(1.1, .9, .55, .32), drop=(.12, .1, .07, .04), drive=.45, knock=10, knockHz=(8, 6.5, 5, 3.6), knockMs=(200, 170, 130, 95), snap=(2, 3, 4, 5),
    voices=6, voice=(8, 8, 8, 7), voiceHz=(1.6, 1.4, 1.2, 1), cents=700, attack=.004, hold=.12, ring=(1.5, 1.25, .95, .7), shut=5, open=(60, 44, 28, 16), opens=.01, closes=.45, push=20, crook=.6, gap=.12, buzz=1.6, haze=.12, hazeHz=60, flutter=27, depth=.55, uneven=1.6, dive=9, diveT=.6,
    air=(12, 12, 11, 10), airUp=(.5, .44, .34, .25), airLow=-20, airShape=1.2, air1=140, air2=(620, 720, 900, 1200), airQ=.8, airT=(2.4, 2.1, 1.6, 1.2), airFall=180, airFallT=.8, hiss=1, hiss1=1500, hiss2=4200, width=.8, grains=44, grain=9, grainHz=2700, grainWide=1.3, grainQ=2, grainMs=11, grainAt=.12, grainT=(2.4, 2.1, 1.6, 1.2), grainFall=17))
family('War Forge', 'Myth', dict(TALE, seed=(421, 422, 423, 424), hz=(42, 62, 105, 200), crack=(-5, -4, -3, -2), smack=0, stage=-10, wallT=(3, 2.7, 2.2, 1.8), ownT=(2.4, 2.1, 1.7, 1.3), hot=(6, 6, 6.5, 7)), dict(MYTH, drums=(4, 4, 4, 4), drum=(4, 4, 5, 5), drumT=(1, .85, .6, .4), damp=1.1, hard=1500, late=11, skin=3, skinMs=(170, 145, 110, 80), stick=3,
    boom=(2, 1, 0, -3), boomT=(1.4, 1.1, .7, .4), boomFast=(.8, .65, .42, .25), drive=.35, knock=8, knockHz=(8, 6.5, 5, 3.6), knockMs=(150, 125, 95, 70), snap=(5, 6, 7, 8),
    pieces=3, plate=(9, 9, 10, 10), plateHz=(7.5, 6.2, 4.8, 3.3), plateT=(.95, .8, .62, .48), dull=.45, wide=4.2, melts=30, melted=.2, clank=9, clankMs=(80, 70, 58, 46), grains=26, grain=8, grainHz=4300, grainWide=.9, grainQ=3.2, grainMs=13, grainAt=.05, grainT=(1.1, .95, .75, .55), grainFall=14))
family('The Lure', 'Myth', dict(TALE, seed=(431, 432, 433, 434), hz=(36, 50, 82, 150), crack=-34, smack=-14, smackMs=(260, 220, 180, 130), land=(9, 7, 5, 3), thump=-7, stage=-10, wall=(-24, -24, -25, -26), own=-6, press=2, hot=2), dict(MYTH, boom=(3, 2, 1, -1), start=1.25, sink=3, boomT=(2.8, 2.3, 1.5, .9), boomFast=(1.7, 1.4, .9, .55), drop=.2, rise=(.022, .018, .012, .008), drive=.05,
    air=(-4, -4, -4, -4), airUp=(1.5, 1.2, .9, .6), airLow=-34, airShape=1.1, air1=900, air2=(3000, 3400, 3900, 4600), airQ=2, airT=(1.3, 1.1, .85, .6), airFall=1500, airFallT=.5, hiss=-8, hiss1=4500, hiss2=9500, width=.95,
    grains=(64, 60, 54, 46), grain=4, grainHz=4600, grainWide=.9, grainQ=14, grainMs=60, grainAt=.15, grainT=(1.9, 1.55, 1.2, .85), grainFall=-3,
    voices=8, voice=-5, tones=44, glass=-8, glassT=(.9, .75, .6, .45), speak=(900, 720, 540, 360), voiceHz=(30, 24, 16, 10), cents=1500, shut=2, open=9, closes=.6, ring=(1.1, .9, .7, .5), mouth1=2300, gain1=1.5, push=2, crook=0, haze=.25, hazeHz=30, climb=5, bottom=500))
family('Wraith Scream', 'Myth', dict(TALE, seed=(441, 442, 443, 444), hz=(40, 58, 96, 180), crack=(-8, -7, -6, -5), smack=-1, stage=-10, wall=(-23, -23, -24, -25), wallT=(3, 2.7, 2.2, 1.8), own=-7, ownT=(2.6, 2.3, 1.9, 1.5), hot=5), dict(MYTH, boom=(2, 1, 0, -3), boomT=(1.7, 1.3, .8, .45), boomFast=(1, .8, .5, .3), drop=.09, drive=.35, knock=9, knockHz=(8, 6.5, 5, 3.6), knockMs=(150, 125, 95, 70), snap=(5, 6, 7, 8),
    voices=6, voice=(12, 12, 12, 12), voiceHz=(66, 48, 30, 17), cents=260, shut=.5, open=9, closes=.2, ring=.2, mouth1=3100, gain1=4, mouth2=7200, gain2=5, push=12, crook=.25, haze=.07, hazeHz=55, buzz=1.5, flutter=83, depth=.75, uneven=2.2, climb=23, bottom=500,
    air=(4, 4, 4, 4), airUp=(1.45, 1.15, .85, .6), airLow=-9, airShape=.5, air1=1800, air2=13000, airQ=1.8, airT=.35, hiss=-7, hiss1=4000, hiss2=13000, width=.9))
family('Dragon Wings', 'Myth', dict(TALE, seed=(451, 452, 453, 454), hz=(36, 50, 82, 150), crack=-26, smack=-16, smackMs=(230, 200, 160, 120), land=(7, 5, 4, 2), thump=-14, stage=-12, wall=(-26, -26, -27, -28), own=-9, ownT=(2.2, 1.9, 1.5, 1.2), press=2.5, hot=4), dict(MYTH, boom=(-3, -4, -6, -9), start=1.4, sink=4, boomT=(1.2, 1, .65, .4), boomFast=(.7, .58, .4, .25), drop=(.16, .13, .09, .06), rise=(.03, .025, .018, .012), drive=.2,
    air=(17, 17, 16, 15), airUp=(.3, .25, .19, .14), airLow=-30, airShape=1.6, air1=(70, 90, 130, 210), air2=(420, 520, 720, 1050), airQ=.8, airT=(.95, .8, .6, .45), airFall=(80, 100, 150, 240), airFallT=(.22, .18, .14, .1), hiss=-3, hiss1=500, hiss2=(2100, 2400, 2900, 3600), width=.7,
    grains=16, grain=10, grainHz=(620, 760, 1000, 1400), grainWide=.8, grainQ=.7, grainMs=24, grainAt=(.2, .17, .13, .09), grainT=(.4, .34, .26, .2), grainFall=10, drums=2, drum=-10, drumHz=2.4, drumT=.3, damp=1, hard=700, late=40, skin=-6, skinMs=(150, 130, 100, 75)))
family('Dragon Fire', 'Myth', dict(TALE, seed=(461, 462, 463, 464), hz=(42, 66, 42, 66), size=(.8, 1, 1.3, 1.6), crack=(-10, -8, -8, -6), smack=-9, stage=-11, wall=(-22, -23, -24, -25), wallT=(3.4, 2.4, 3.4, 2.4), own=-7, ownT=(2.8, 2, 2.8, 2), press=3.5, hot=(6, 6, 5, 5)), dict(MYTH, boom=(-5, -6, -6, -7), start=3, boomT=(1.5, .9, 1.3, .8), boomFast=(.9, .55, .8, .5), drive=.35, knock=1, knockHz=(8, 6, 9, 7), knockMs=(170, 120, 130, 95), snap=(4, 5, 7, 8),
    air=(14, 14, 14, 14), airUp=(.22, .13, .26, .15), airLow=-16, airShape=.8, air1=(180, 240, 700, 900), air2=(900, 1200, 3000, 3800), airQ=(.5, .5, .7, .7), airT=(2.8, 1.5, 2.8, 1.5), airFall=(260, 320, 1500, 1800), airFallT=(1.1, .6, 1.2, .7), hiss=(3, 3, 3, 3), hiss1=2200, hiss2=(5200, 6000, 9500, 10500), width=.85,
    voices=6, voice=(11, 11, -60, -60), voiceHz=(1.8, 1.5, 9, 7), cents=1500, attack=.12, hold=(.55, .25, .5, .22), ring=(1.7, 1, 1.6, .9), shut=5, open=(40, 30, 12, 12), opens=.12, closes=.8, push=18, crook=.4, buzz=1.2, haze=.24, hazeHz=80, flutter=(31, 36, 47, 52), depth=.5, uneven=1.8,
    grains=(46, 34, 52, 38), grain=(8, 8, 9, 9), grainHz=(1900, 2300, 5200, 6000), grainWide=1.2, grainQ=(1.6, 1.6, 5, 5), grainMs=(16, 13, 22, 18), grainAt=(.35, .2, .3, .18), grainT=(2.6, 1.5, 2.7, 1.6), grainFall=12), pads=('Hot Long', 'Hot Short', 'Cold Long', 'Cold Short'))
family('Ice Walker', 'Myth', dict(SYNTH, seed=471, hz=293.6648, crack=-7, crackMs=20, smack=-13, thump=-10, wall=-36, own=-7), dict(MYTH, tuned=1, snap=10, knock=3, knockHz=11, knockMs=60, grains=54, grain=11, grainHz=4600, grainWide=1.3, grainQ=5, grainMs=10, grainAt=.004, grainT=.75, grainFall=15,
    tones=8, glass=2, bright=1.2, glassT=5.5, speak=70, beat=1.1, air=-5, airUp=.25, airLow=-20, air1=3000, air2=6500, airQ=1.2, airT=1.6, hiss=-3, hiss1=7000, hiss2=11000, width=.95, sub=-10, subT=2.4, subHold=.12), pads=('',))

HELD = dict(SYNTH, crack=-20, smack=-15, thump=-12, wall=-32, own=-5, attack=60, release=180, punch=.3, scoop=0)
family('Watch Horn', 'Myth', dict(HELD, seed=481, hz=73.41619, stage=-9, own=-3, ownT=5.5), dict(MYTH, tuned=1, voices=3, voice=8, cents=4, attack=.13, hold=1.75, ring=1.5, shut=3, open=32, opens=0.3, closes=2.6, q=.9, mouth1=430, gain1=2.4, mouth2=1050, gain2=2.6, push=13, crook=0.35, buzz=0.9, haze=0.008, hazeHz=9, flutter=24, depth=0.3, uneven=1.6, scoop=-3.5, scoopT=.09, dive=2.5, diveT=.9,
    air=-8, airUp=.12, airLow=-20, air1=700, air2=1500, airT=2.6, width=.5, sub=-20, subT=3, subHold=1.4), pads=('',))
family('Fateful Organ', 'Myth', dict(HELD, seed=482, hz=146.8324, crack=-15, smack=-9, thump=-6, stage=-8, own=-7, ownT=5.5), dict(MYTH, tuned=1, chord=2, voices=3, voice=9, cents=2.5, attack=.0015, hold=0, ring=3.4, shut=1.2, open=44, opens=.002, closes=0.3, push=3, crook=.05, haze=.0004, knock=0, knockHz=7, knockMs=45,
    tones=16, glass=7, bright=0, glassT=9, speak=1100, beat=.8, air=-22, airUp=1.2, airLow=-26, air1=1800, air2=2600, airT=3, width=.9, sub=-9, subT=5, subHold=1.6), pads=('',))
AHEAD = ('2 Bars', '1 Bar', '2 Beats', '1 Beat') # these two lead up to their blow, like a riser
family('Stormwall', 'Myth', dict(TALE, seed=(491, 492, 493, 494), hz=(38, 54, 90, 160), crack=-60, smack=-60, thump=-60, wall=-60, own=-3, ownT=(3.8, 3.3, 2.7, 2.1), stage=-9, press=3, hot=5), dict(MYTH, beats=(8, 4, 2, 1), drums=5, drum=(11, 11, 11, 11), drumT=(2, 1.6, 1.05, .65), damp=1.2, hard=700, span=1.2, late=26, skin=11, skinMs=(330, 280, 210, 150), stick=2, snap=6,
    air=(9, 9, 9, 9), airLow=-40, airShape=1.15, air1=110, air2=(1500, 1700, 2000, 2500), airBend=1.5, airQ=.6, airT=(3, 2.5, 1.9, 1.4), airFall=(300, 350, 450, 600), airFallT=(.35, .3, .22, .16), hiss=2, hiss1=900, hiss2=(6500, 7000, 7800, 8800), width=.95,
    grains=(64, 58, 50, 42), grain=8, grainHz=2600, grainWide=1.7, grainQ=1.6, grainMs=20, grainAt=.03, grainT=(2.6, 2.2, 1.7, 1.2), grainFall=15), pads=AHEAD)
family('Crashing Light', 'Myth', dict(SYNTH, seed=501, hz=146.8324, crack=-2, crackMs=34, smack=-5, smackMs=110, thump=-6, stage=-8, wall=-30, own=-6, hot=4), dict(MYTH, tuned=1, chord=1, snap=13, knock=7, knockHz=8, knockMs=90, grains=48, grain=13, grainHz=4200, grainWide=1.6, grainQ=1.2, grainMs=9, grainAt=.002, grainT=.55, grainFall=20,
    tones=16, glass=1, bright=.8, glassT=6, speak=130, beat=1.3, air=-2, airUp=.03, airLow=-6, air1=7000, air2=3000, airQ=.6, airT=.9, airFall=700, airFallT=.3, hiss=-3, hiss1=9000, hiss2=9000, width=.95, sub=-5, subT=3, subHold=.3), pads=('',))
family('Ten Heartbeats', 'Myth', dict(TALE, seed=(511, 512, 513, 514), hz=(44, 58, 80, 120), size=(.8, .9, 1.05, 1.25), crack=-60, smack=-60, thump=-60, wall=-60, own=-7, ownT=(2.6, 2.3, 1.9, 1.5), stage=-11, press=2.5, hot=4), dict(MYTH, beats=(8, 4, 2, 1), boom=(2, 2, 1, 0), start=1.5, sink=3, boomT=(.42, .36, .28, .2), boomFast=(.24, .2, .16, .12), drop=.04, rise=.006, again=1, againS=(.3, .28, .24, .19), againLess=4, knock=-2, knockHz=4, knockMs=(80, 70, 60, 50),
    air=14, airLow=-34, airShape=1.7, air1=420, air2=5200, airBend=1.4, airQ=1, airT=0.35, hiss=6, hiss1=2500, hiss2=11000, width=.9,
    pieces=2, plate=11, plateHz=(38, 31, 24, 17), plateT=(1, .85, .7, .55), dull=.3, wide=2.8, melts=60, melted=.12, clank=13, clankMs=(60, 54, 46, 38), snap=12, tones=40, glass=2, glassT=(2, 1.7, 1.4, 1), speak=5, grainHz=4600, grainWide=.9, drums=1, drum=10, drumT=(.8, .65, .5, .35), hard=600, skin=9), pads=AHEAD)
family('Stone Giant', 'Myth', dict(TALE, seed=(521, 522, 523, 524), hz=(32, 45, 74, 140), size=(.5, .65, .85, 1.15), crack=(-8, -7, -6, -5), smack=2, land=(4, 3, 2, 1), stage=-9, wall=(-16, -16, -17, -18), wallTilt=-8, wallT=(5.4, 4.8, 3.9, 3), own=-1, ownT=(4.6, 4, 3.3, 2.6), hot=5), dict(MYTH, boom=(3, 2, 0, -3), start=2, sink=6, boomT=(3.2, 2.5, 1.5, .8), boomFast=(1.8, 1.5, .85, .48), drop=(.2, .16, .1, .06), drive=.3, rise=(.007, .005, .003, .002), knock=11, knockHz=(9, 7.5, 5.5, 3.8), knockMs=(200, 170, 130, 95), snap=(4, 5, 6, 7),
    voices=8, voice=(6, 6, 6, 5), voiceHz=(2.6, 2.2, 1.7, 1.3), cents=1400, attack=.05, hold=(.35, .3, .22, .16), ring=(1.7, 1.4, 1.05, .75), shut=3, open=14, opens=.05, closes=.8, push=16, crook=.5, gap=.2, buzz=1, haze=.28, hazeHz=90, flutter=17, depth=.8, uneven=2.6,
    grains=(60, 54, 46, 38), grain=11, grainHz=(850, 1000, 1350, 1900), grainWide=1.5, grainQ=1.7, grainMs=26, grainAt=.03, grainT=(2.8, 2.4, 1.8, 1.3), grainFall=15, air=3, airUp=.05, airLow=-10, air1=120, air2=(170, 210, 300, 450), airQ=.8, airT=(3.4, 2.9, 2.2, 1.6), width=.6))
family("Listeners' Drums", 'Myth', dict(TALE, seed=(531, 532, 533, 534), hz=(72, 104, 156, 230), size=(.85, 1, 1.15, 1.35), crack=(-9, -8, -7, -4), crackMs=(20, 18, 16, 13), smack=-4, smackMs=(80, 70, 60, 40), land=0, thump=(-4, -4, -5, -14), thumpT=(.2, .16, .12, .08), stage=-15, wall=-60, own=-14, ownT=(.9, .8, .7, .5), press=3, hot=4), dict(MYTH, drums=(5, 6, 7, 5), drum=(12, 12, 12, 4), drumT=(.42, .34, .26, .13), damp=.9, hard=(1300, 1600, 2000, 2600), span=.35, late=(13, 12, 11, 9), skin=(5, 5, 5, 0), skinMs=(75, 62, 50, 30), stick=(7, 8, 9, 10),
    boom=(-2, -5, -10, -30), boomT=(.32, .24, .16, .1), boomFast=(.2, .15, .1, .07), drop=.01, knock=(4, 4, 3, 5), knockHz=(4.5, 4, 3.4, 4.2), knockMs=(45, 38, 30, 22), pieces=(3, 3, 3, 5), plate=(-3, -2, -1, 9), plateHz=(6.5, 5.2, 4, 3.6), plateT=(.05, .045, .04, .055), dull=.35, wide=2.6, melts=25, melted=.1, clank=(-6, -5, -4, 4), clankMs=(12, 11, 10, 10)), pads=('Low', 'Mid', 'High', 'Shell'))
family('Deep Voices', 'Myth', dict(HELD, seed=541, hz=146.8324, crack=-17, smack=-9, thump=-3, stage=-9, own=-4, ownT=3.6), dict(MYTH, tuned=1, voices=16, voice=8, cents=85, attack=0.022, hold=.2, ring=0.6, shut=2.5, open=26, opens=.035, closes=.5, q=.7, mouth1=680, gain1=5, mouth2=1120, gain2=5, push=9, crook=.12, haze=0.03, hazeHz=14, flutter=43, depth=0.25, uneven=1.5, scoop=-5, scoopT=0.06, dive=6, diveT=.35, bottom=90,
    air=0, airUp=.03, airLow=-12, air1=900, air2=1500, airQ=.9, airT=.55, hiss=-5, hiss1=3000, hiss2=3600, width=.8, sub=-15, subT=1.3, subHold=.18), pads=('',))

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
    whole = ('seed', 'lead', 'row', 'little', 'count', 'modes', 'set', 'kind', 'waves', 'chats', 'tuned', 'cuts', 'cutFast', 'arcs', 'shreds', 'drums', 'pieces', 'grains', 'voices', 'tones', 'again', 'chord'); pick = [values[n][pad] if isinstance(values[n], tuple) else values[n] for n in order]
    return '{' + ', '.join(number(v if n in whole else float(v)) for n, v in zip(order, pick)) + '}'

def write():
    rows = {}; kinds = []; desks = []; measured = levels()
    for name, recipe, body, own, pads in FAMILIES:
        for i, size in enumerate(pads):
            full = (name + ' ' + size).strip(); rows.setdefault(recipe, []).append('    %s, // %s' % (row(recipe + 'Hit', own, i, full), full)); at = len(rows[recipe]) - 1
            five = ', '.join('kHit%ss + %d' % (r, at) if r == recipe else 'nullptr' for r in ('Taiko', 'Slam', 'Gong', 'Drop', 'Bell', 'Kettle', 'Wood', 'Steel', 'Cymbal', 'Note', 'Braam', 'Quake', 'Future', 'Myth'))
            notes = measured.get(full) or {0.: {v: [0] * 5 for v in STRENGTHS}} # not measured yet
            kinds.append('    {"%s", %s, %s, kHitLevels + %d, %d},' % (full, row('HitBody', body, i, full), five, len(desks), len(notes)))
            for note in sorted(notes): desks.append('    {%s, {%s}}, // %s' % (number(note), ', '.join('{' + ', '.join(number(float(x)) for x in notes[note][v]) + '}' for v in STRENGTHS), full))
    out = ['// written by tools/hits.py: change the numbers there', '#pragma once']
    for r, lines in rows.items(): out += ['static const %sHit kHit%ss[] = {' % (r, r)] + lines + ['};']
    out += ['static const HitLevels kHitLevels[] = {'] + desks + ['};', 'static const HitKind kHits[] = {'] + kinds + ['};', 'constexpr int kHitCount = %d;' % len(kinds), '']
    open(os.path.join(ENGINE, 'FactoryHits.h'), 'w', encoding='utf-8', newline='\n').write('\n'.join(out)); print(len(kinds), 'hits')

if __name__ == '__main__': write()
