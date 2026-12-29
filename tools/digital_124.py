"""1.24's other presets for the owner's ear: python3 tools/digital_124.py   writes dev/run-124/<group>.txt and <group>-page.txt for dev/listening/pairs.py. Rows are those of the build prompt (dev/LEDGER-124.md):
fm-set row 1, waves-set row 6, bright-set row 19, starts-set row 20. About half of each is the sound of its time, the other half what house, trance or new wave does with it today."""
import glob, re, sys
sys.path.insert(0, 'tools')
import analog_123 as A
from analog_123 import fx, LOW, o1, o2, o3, flt, amp, cho, vib, seq, arp, ring, P, B, Y, L, D, K, F, MONO, LEG
A.G.clear(); G = A.G
WIDE = fx(.26, 3.4, .75, .14); AIRY = fx(.22, 2.4, .7, .18); SHORT = fx(.16, 1.5, .55, .12)
def ins(m, v): return {'InsModel': m, **{f'Ins{i + 1}': x for i, x in enumerate(v)}, 'O1Voices': 1, 'O1Mix': 0, 'O1Detune': 0, 'O1Level': .8}
def bass(bite, color, snap, dirt=.1, decay=.45, rel=.2): return ins(34, (bite, color, snap, dirt, decay, rel))
def bell(bright, color, strike, shimmer=.4, decay=.5, rel=.6): return ins(35, (bright, color, strike, shimmer, decay, rel))
HELD = amp(0, 2000, 1, 120)
T = 'Opening Pulses Peak Tear Vowels Pipes Hollow Bells Glass Folds Clang Mosaic'.split()
def tab(n, row, pos, env=0, step=0, l=.6, v=1, d=.1, oct=None, **k): return {f'O{n}Wave': 5 if n == 1 else 6, f'O{n}Table': T.index(row), f'O{n}Pos': pos, f'O{n}PosEnv': env, f'O{n}Step': step, f'O{n}Level': l, f'O{n}Voices': v, f'O{n}Detune': d if v > 1 else 0, f'O{n}Mix': .6 if v > 1 else 0, f'O{n}Width': 1, **({} if oct is None else {f'O{n}Oct': oct}), **k}
def scan(amt, sync=12, wave=1): return dict(L2To=28, L2Wave=wave, L2Sync=sync, L2Amt=amt)  # LFO 2 on Wave position; 12: four bars, 3: one bar
def start(kind, level, hit): return dict(NoiseKind='Breath Bottle Pluck Bell Wood Glass'.split().index(kind) + 3, NoiseLevel=level, NoiseHit=hit)

g = 'fm-set'  # row 1
P(g, 'Boardwalk Bass', B, 'pop bass', 'A bright pop bass with a snap', 'FM Bass: Bite 62 %, Color 45 %, Snap 75 %', bass(.62, .45, .75, .05, .42), HELD, flt(1, 5200, .06, .12, 0, 260, .2, .3), LOW, cho(0, .1))
P(g, 'Glass Floor Bass', B, 'house bass one', 'Round and deep, with a clean front', 'FM Bass: Color 12 %, a sub under it', bass(.36, .12, .45, 0, .55), HELD, flt(1, 1900, .06, .2, 0, 240, .3, .3), LOW, SubLevel=.3)
P(g, 'Late Train Bass', B, 'wave bass', 'Hollow, wide and a little sad', 'FM Bass: Color 30 %, chorus', bass(.5, .3, .35, .05, .6), HELD, flt(1, 3400, .08, .12, 0, 400, .4, .3), LOW, cho(2, .28))
P(g, 'Reed Engine', B, 'bass techno', 'A dry, reedy bass for a rolling line', 'FM Bass: Color 62 %, short', bass(.7, .62, .5, .25, .22, .1), HELD, flt(12, 1500, .24, .3, 0, 130, .1, .3, .4), LOW, MONO)
P(g, 'Tin Soldier Bass', B, 'electro roots', 'Metal on top, saw underneath', 'FM Bass: Color 88 %, a saw with it', bass(.8, .88, .7, .15, .3, .15), HELD, o2(0, .3), flt(1, 2400, .12, .28, 0, 180, .15, .3, .4), LOW)
P(g, 'Clockwork Donk', B, 'house bass two', 'A short wooden donk, for the offbeat', 'FM Bass: Snap 100 %, Decay 15 %', bass(.45, .24, 1, .1, .15, .1), HELD, flt(1, 3400, .1, .2, 0, 110, .1, .35, .4), LOW)
P(g, 'Growl Cabinet', B, 'techno held', 'A long growl that opens and closes', 'FM Bass: Dirt 70 %, LFO 2 on the filter', bass(.75, .7, .3, .7, .9, .2), HELD, flt(12, 900, .22, .15, 0, 500, .5, .3), LOW, MONO, dict(L2To=4, L2Wave=1, L2Sync=3, L2Amt=.3))
P(g, 'Knuckle Funk', B, 'bass funk', 'Percussive and dry, all knuckles', 'FM Bass: Snap 85 %, short filter', bass(.72, .36, .85, .15, .24, .1), HELD, flt(12, 1200, .26, .36, 0, 150, .06, .35, .55), LOW)
P(g, 'Diver Sequence', B, 'one steps', 'A rolling line from one key', 'FM Bass in the Sequencer', bass(.6, .5, .55, .15, .26, .1), HELD, flt(12, 800, .28, .34, 0, 140, .08, .3, .5), LOW, MONO, seq('0! . 0- 12 . 0 0! . 3 0- . 0 7 . 0- 10', gate=55))
P(g, 'Ice Cream Van', K, 'chip bells', 'A tiny music box, bright and near', 'FM Bell: Color 4 %, Strike 75 %', bell(.55, .04, .75, .2, .4, .5), HELD, flt(1, 8000, .05, .05, 0, 500, .1, .35, .3), AIRY, HiPass=180)
P(g, 'Temple Steps', K, 'chip slow hook', 'Dark metal that hums for a long time', 'FM Bell: Color 100 %, soft strike', bell(.38, 1, .2, .5, .8, .85), HELD, flt(1, 3600, .06, .08, 0, 900, .3, .35, .3), WIDE, O1Oct=1, HiPass=110)
P(g, 'Morning Tubes', K, 'wave chords', 'Tubes over soft strings', 'FM Bell: Color 64 %, saws behind it', bell(.45, .64, .4, .5, .6, .7), amp(0, 2000, 1, 700), o2(0, .32, v=5, d=.14, wd=1), flt(8, 3400, .06, .1, 0, 900, .4, .35, .25), cho(6, .22), WIDE, HiPass=130)
P(g, 'Crystal House Keys', Y, 'house keys', 'Short glassy keys for a house loop', 'FM Bell: Color 34 %, Decay 25 %', bell(.6, .34, .55, .35, .25, .3), amp(0, 700, .5, 160), o2(2, .4, 2), flt(1, 4200, .1, .16, 0, 260, .2, .4, .4), cho(1, .18), SHORT, HiPass=140)
P(g, 'Sleigh Path', K, 'arp keys', 'Small bells that run ahead of you', 'FM Bell in the arpeggiator', bell(.5, .18, .6, .4, .3, .45), HELD, flt(1, 6500, .06, .06, 0, 300, .1, .35, .35), arp(0, 3, 55), fx(.22, 2.2, .7, .24), HiPass=200)
P(g, 'Marble Run', K, 'pluck line', 'A round trance pluck with a bell inside', 'FM Bell and one pulse', bell(.48, .22, .5, .3, .2, .35), amp(0, 420, .1, 220), o2(1, .4, pw=35), flt(12, 2300, .1, .22, 0, 190, .08, .45, .4), fx(.2, 2, .65, .26), HiPass=190)
P(g, 'Neon Chime Pad', D, 'pad open', 'Bells so soft that they become a pad', 'FM Bell: Strike 0 %, slow saws', bell(.3, .5, 0, .8, 1, .9), amp(160, 2000, 1, 1300), o2(0, .34, v=5, d=.16, wd=1), o3(2, .3), flt(8, 2400, .06, .06, 700, 1500, .8, .35, .15), cho(8, .3), WIDE, HiPass=120)
P(g, 'Bell Tower Stab', Y, 'techno stab', 'A clang for a dark room', 'FM Bell: Color 85 %, a pulse with it', bell(.7, .85, .8, .3, .22, .25), amp(0, 380, .1, 180), o2(1, .45, 1, pw=30), flt(4, 2100, .24, .34, 0, 190, .06, .3, .45), fx(.2, 2.2, .7, .22), HiPass=150)
P(g, 'Satellite Song', L, 'trance hook', 'A clear lead with a bell for a front', 'FM Bell over a triangle', bell(.5, .1, .55, .3, .45, .4), amp(0, 1500, .8, 260), o2(2, .6), o3(0, .16, v=3, d=.12, wd=1), flt(1, 4800, .08, .1, 0, 600, .5, .4, .25), LEG, vib(5.4, 12, 450), fx(.22, 2.4, .7, .24), Glide=35, HiPass=170)

g = 'waves-set'  # row 6
P(g, 'Paper Fleet', D, 'wave held', 'Opens like a hand, and closes again', 'Opening, moved by LFO 2 over four bars', tab(1, 'Opening', .4, v=5, d=.13, l=.5), o2(3, .25), scan(.6), flt(8, 3600, .06, .05, 600, 1500, .8, .35, .15), amp(180, 1500, .9, 1100), cho(6, .25), WIDE, HiPass=130)
P(g, 'Traveling Light', D, 'aurora', 'Thin pulses that pass each other', 'Pulses on two oscillators, LFO 2', tab(1, 'Pulses', .3, v=3, l=.45), tab(2, 'Pulses', .7, v=3, l=.2, oct=3), scan(.5, 11), flt(1, 3400, .08, .05, 500, 1200, .8, .35, .15), amp(120, 1500, .85, 900), cho(3, .24), WIDE, HiPass=170)
P(g, 'Ghost Elevator', K, 'arp keys', 'Every note stops on another floor', 'Hollow, Stepped, in the arpeggiator', tab(1, 'Hollow', .5, step=1, l=.7), tab(2, 'Bells', .4, step=1, l=.2, oct=3), scan(.95, 3), arp(1, 2, 55), flt(1, 3400, .12, .1, 0, 220, .15, .4, .3), amp(0, 420, .3, 140), fx(.2, 2, .65, .24), HiPass=170)
P(g, 'Folded Steel Bass', B, 'techno held', 'A sheet of steel, bent on every note', 'Folds, moved by the envelope', tab(1, 'Folds', .1, .6, l=.75), flt(4, 1900, .16, .24, 0, 420, .3, .3, .35), amp(1, 800, .8, 70), MONO, LOW, SubLevel=.3)
P(g, 'Cathedral Circuit', D, 'cathedral', 'An organ that somebody rewired', 'Pipes and Bells, slowly moving', tab(1, 'Pipes', .5, v=3, l=.5), tab(2, 'Bells', .25, v=2, d=.08, l=.26, oct=3), o3(2, .3, 1), scan(.45, 13), flt(1, 3000, .05, .04, 500, 1500, .85, .35, .15), amp(90, 1500, .95, 1500), cho(8, .22), fx(.3, 4.2, .85, .1), HiPass=70)
P(g, 'Data Rain', K, 'arp keys', 'No two notes alike', 'Mosaic, Stepped, moved by chance', tab(1, 'Mosaic', .5, step=1, l=.65), o2(3, .4, 3), scan(.9, 10, 4), arp(3, 2, 45), flt(8, 3600, .16, .16, 0, 160, .08, .4, .35), amp(0, 260, .1, 120), fx(.22, 2.2, .7, .28), HiPass=200)
P(g, 'Almost Speaking', L, 'trance hook', 'A lead that almost speaks', 'Vowels, moved by the envelope', tab(1, 'Vowels', .15, .75, v=2, d=.08, l=.55), o2(0, .3, v=3, d=.12, wd=1), o3(2, .4), flt(1, 3800, .1, .08, 0, 700, .5, .4, .2), amp(3, 900, .85, 180), LEG, vib(5.5, 13, 400), fx(.22, 2.4, .7, .24), Glide=40, HiPass=160)
P(g, 'Scanner Pluck', K, 'pluck chords', 'A pluck with a beam running through it', 'Peak, moved by the envelope', tab(1, 'Peak', .85, -.8, v=3, l=.55), o2(1, .3, pw=40), flt(8, 3000, .12, .24, 0, 220, .06, .4, .35), amp(0, 420, .08, 260), fx(.22, 2.4, .7, .24), HiPass=180)
P(g, 'Broken Escalator', Y, 'house stabs', 'A stab that stumbles down the stairs', 'Clang, Stepped, moved by the envelope', tab(1, 'Clang', .9, -.85, 1, v=3, l=.55), o2(0, .3, 1, v=3, d=.14, wd=.8, O2Stack=6), flt(12, 2400, .2, .3, 0, 260, .08, .3, .4), amp(0, 420, .1, 160), SHORT, HiPass=150)
P(g, 'Blue Motion Bass', B, 'pop bass', 'A soft tear in every note', 'Tear and a sub', tab(1, 'Tear', .55, -.45, l=.65), flt(1, 2100, .1, .18, 0, 300, .25, .3, .35), amp(1, 700, .6, 80), LOW, cho(1, .14), SubLevel=.35)
P(g, 'Prism Choir', D, 'pad long', 'Voices with light behind them', 'Vowels under Glass, both moving', tab(1, 'Vowels', .4, v=5, d=.12, l=.5), tab(2, 'Glass', .5, v=2, d=.1, l=.2, oct=3), o3(2, .45), scan(.4, 13), flt(1, 3000, .05, .05, 800, 1500, .85, .35, .15), amp(260, 1500, .95, 1400), cho(8, .3), fx(.3, 4, .8, .12), HiPass=140)
P(g, 'Night Scan', D, 'deep field', 'A dark room with one lamp turning in it', 'Hollow and Peak, eight slow bars', tab(1, 'Hollow', .3, v=3, l=.5), tab(2, 'Peak', .5, v=3, l=.3, oct=1), scan(.7, 13), flt(1, 1700, .04, .06, 900, 1500, .8, .3, .15), amp(300, 1500, .95, 1600), cho(5, .25), fx(.3, 4.4, .85, .14), HiPass=60)

g = 'bright-set'  # row 19: three oscillators, a start, bright and clean
P(g, 'Crystal Avenue', Y, 'house keys', 'Bright keys with four layers', 'Glass start, saws, a sine two octaves up', start('Glass', .4, .3), o1(.4, v=3, d=.12, m=.6, wd=1), o2(2, .5), o3(3, .18, 4), flt(1, 6000, .05, .12, 0, 420, .3, .35, .35), amp(0, 900, .4, 260), cho(6, .22), AIRY, HiPass=150)
P(g, 'Chrome Piano Club', Y, 'house chopped', 'Hard digital keys for a hands-up chorus', 'Pluck start, two pulses and a saw', start('Pluck', .5, .2), o1(.4, 1, 2, .07, .5, .8), o2(1, .35, 3, pw=30), o3(0, .22, v=3, d=.12, wd=1), flt(1, 5200, .06, .2, 0, 260, .2, .4, .45), amp(0, 620, .3, 180), SHORT, HiPass=160)
P(g, 'Polar Choir', D, 'pad long', 'Air, ice and a few voices', 'Breath start, Vowels, Glass, a saw', start('Breath', .4, .6), tab(1, 'Vowels', .35, v=3, l=.38), tab(2, 'Glass', .3, v=2, d=.09, l=.2, oct=3), o3(0, .32, v=5, d=.15, wd=1), flt(1, 4200, .05, .04, 700, 1500, .85, .35, .15), amp(280, 1500, .95, 1500), cho(8, .3), fx(.3, 4, .8, .12), HiPass=170)
P(g, 'Mirror Strings', D, 'strings move', 'Wide, shining strings that react', 'Three stacks of saws, one an octave up', o1(.38, v=7, d=.17, m=.7, wd=1), o2(0, .28, 3, v=5, d=.14, wd=1), o3(1, .18, pw=40, v=3, d=.1, wd=1), flt(8, 5400, .04, .08, 200, 900, .7, .35, .3), amp(60, 1200, .9, 480), cho(6, .3), WIDE, HiPass=190)
P(g, 'Silver Shuttle', K, 'arp keys', 'A bright line that never lands', 'Bell start, Bells wavetable, arpeggiator', start('Bell', .35, .6), tab(1, 'Bells', .35, .3, v=2, d=.08, l=.4), o2(0, .34, v=3, d=.12, wd=1), o3(2, .3), arp(2, 2, 60), flt(8, 4200, .08, .14, 0, 200, .12, .4, .35), amp(0, 360, .2, 180), fx(.22, 2.4, .7, .28), HiPass=210)
P(g, 'Hot Ice Stab', Y, 'rave stabs', 'Cold on the outside, loud on the inside', 'Glass start, minor stacks', start('Glass', .34, .7), o1(.42, v=3, d=.15, m=.6, wd=1, O1Stack=6), o2(1, .32, 3, pw=35, v=3, d=.1, wd=1, O2Stack=6), o3(0, .3, 1), flt(12, 3800, .16, .3, 0, 220, .08, .3, .4), amp(0, 400, .1, 180), fx(.2, 1.9, .65, .2), HiPass=120)
P(g, 'Radiant Field', D, 'trance breakdown', 'A wide, bright field for a breakdown', 'Breath start, saws in octaves, Opening', start('Breath', .3, .7), o1(.36, v=7, d=.18, m=.7, wd=1), tab(2, 'Opening', .4, v=5, d=.13, l=.3, oct=3), o3(2, .35, 1), scan(.45), flt(8, 4600, .05, .06, 900, 1500, .85, .35, .2), amp(200, 1500, .95, 1400), cho(6, .28), fx(.3, 4, .8, .18), HiPass=130)
P(g, 'Sugar Glass Lead', L, 'trance anthem', 'A sweet lead with a hard shell', 'Glass start, saws, a sine above', start('Glass', .35, .5), o1(.5, v=5, d=.14, m=.6, wd=.9), o2(0, .3, 3, v=3, d=.1, wd=1), o3(3, .2, 3), flt(1, 6500, .06, .1, 0, 500, .5, .4, .25), amp(0, 1000, .8, 240), vib(5.4, 9, 500), fx(.22, 2.4, .7, .24), HiPass=190)
P(g, 'Prismatic Pluck', K, 'pluck line', 'Every color at once, for a tenth of a second', 'Pluck start, Glass wavetable, a saw', start('Pluck', .5, .1), tab(1, 'Glass', .6, -.4, v=3, l=.45), o2(0, .3, v=3, d=.13, wd=1), flt(8, 4600, .1, .26, 0, 180, .04, .45, .4), amp(0, 480, 0, 340), fx(.24, 2.6, .7, .28), HiPass=200)
P(g, 'Heavy Weather Front', D, 'cathedral', 'Dark below, lightning above', 'Clang very high over low saws', o1(.42, v=5, d=.18, m=.7, wd=1, O1Oct=1), tab(2, 'Clang', .4, v=2, d=.1, l=.16, oct=3), o3(2, .4, 1), scan(.6, 13), flt(4, 2600, .08, .05, 1200, 1500, .85, .3, .15), amp(350, 1500, .95, 1800), cho(5, .25), fx(.32, 4.6, .85, .12), HiPass=50)

g = 'starts-set'  # row 20: a start, a soft sound behind it, Ring, chorus and a hall
P(g, 'Reed Shore', L, 'lead slow', 'A pipe on the other side of the bay', 'Bottle start, Pipes', start('Bottle', .45, .35), tab(1, 'Pipes', .1, l=.5), o2(3, .3), flt(1, 3800, .06, .06, 60, 700, .6, .45, .25), amp(50, 900, .9, 280), LEG, vib(5, 14, 550), cho(8, .2), fx(.28, 3.4, .8, .22), Glide=30, HiPass=150)
P(g, 'Winter Palace', D, 'soft', 'Bells at the gate, a slow hall behind', 'Bell start, saws in Ring', start('Bell', .5, 0), o1(.4, v=3, d=.12, m=.6, wd=1), o2(2, .3, 3), ring(.35), o3(0, .22, v=5, d=.15, wd=1), flt(1, 3800, .05, .05, 800, 1500, .8, .35, .2), amp(380, 1500, .9, 1500), cho(8, .32), fx(.32, 4.2, .85, .12), HiPass=120)
P(g, 'Choir Behind Glass', D, 'pop held', 'A glass is struck and voices answer', 'Glass start, Vowels', start('Glass', .5, 0), tab(1, 'Vowels', .3, v=5, d=.13, l=.42), o2(2, .5), flt(1, 3800, .05, .05, 500, 1500, .8, .35, .2), amp(240, 1500, .9, 1100), cho(8, .32), WIDE, HiPass=140)
P(g, 'Metal Rain Dance', K, 'seq trance', 'Drops on a tin roof, in time', 'Wood start, Ring, a pattern', start('Wood', .6, .3), o1(.45, 2), o2(3, .4, 3), ring(.6, .3), seq('0! . 12- 7 . 0 12 . 0! 3 . 12- 7 . 10 .', gate=50), flt(1, 4800, .1, .1, 0, 200, .1, .4, .35), amp(0, 300, .1, 160), fx(.24, 2.6, .7, .28), HiPass=170)
P(g, 'Breath of the Valley', D, 'low choir', 'Low voices that breathe in first', 'Breath start, Vowels and Hollow', start('Breath', .6, .6), tab(1, 'Vowels', .55, v=5, d=.14, l=.38), tab(2, 'Hollow', .3, v=2, d=.08, l=.3, oct=1), o3(2, .4), flt(4, 2200, .06, .05, 700, 1500, .8, .35, .2), amp(320, 1500, .95, 1500), cho(8, .28), fx(.32, 4.4, .85, .1), HiPass=70)
P(g, 'Driftwood Keys', K, 'rain', 'Small wood, warm water', 'Wood start, a sine and a triangle', start('Wood', .8, 0), o1(.4, 2), o2(3, .5), flt(1, 3200, .08, .16, 0, 300, .1, .4, .4), amp(0, 700, .05, 380), cho(1, .2), fx(.24, 2.6, .7, .24), HiPass=130)
P(g, 'First Light Film', D, 'sunrise', 'A scene opens, very slowly', 'Breath start, a filter that rises over two bars', start('Breath', .5, .5), o1(.42, v=7, d=.17, m=.7, wd=1), o2(1, .25, pw=45, v=3, d=.1, wd=1), o3(2, .35, 1), flt(4, 1100, .12, .3, 2600, 2000, .7, .3, .15), amp(420, 1500, .95, 1700), cho(8, .3), fx(.32, 4.6, .85, .12), HiPass=60)
P(g, 'Bowed Ice', D, 'pad strings', 'Glass first, then a bow on it', 'Glass start, two sines in Ring over saws', start('Glass', .45, 0), o1(.36, v=5, d=.13, m=.6, wd=1), o2(3, .35, 3), ring(.5), flt(8, 4200, .05, .08, 600, 1200, .75, .35, .25), amp(260, 1500, .9, 900), cho(6, .28), WIDE, HiPass=160)

if __name__ == '__main__':
    drums = {}
    for f in ['dev/run-124/hits.txt'] + sorted(glob.glob('dev/run-117/*.txt')) + sorted(glob.glob('dev/run-123/*.txt')):
        for l in open(f, encoding='utf-8'):
            if l.startswith(('Init@Short Thump|', 'Init@Soft Hat|', 'Init@Soft Snare|', 'Init@Thump|', 'Init@Chip Kick|', 'Init@Chip Snare|', 'Init@Chip Hat|', 'Init@Chip Floor|', 'Init@Clap|', 'Init@Hat|', 'Init@Open Hat|', 'Init@Snare|', 'Init@Rave Kick|', 'Init@Short Rave|')): drums.setdefault(l.split('|')[0], l)
    drums.setdefault('Init@Kick', drums['Init@Thump'].replace('Init@Thump', 'Init@Kick')); taken = set(re.findall(r'"([^"]+)", \{\{', open('engine/Presets.h', encoding='utf-8').read())); seen = set()
    for f in ('first', 'tables', 'attacks', 'hits'): taken |= {l[5:].split('|')[0] for l in open(f'dev/run-124/{f}.txt', encoding='utf-8') if l.startswith('Init@')}
    for g, rows in G.items():
        open(f'dev/run-124/{g}.txt', 'w', encoding='utf-8').write(''.join(f'Init@{n}|{s}\n' for n, _, _, _, s in rows) + ''.join(drums.values())); open(f'dev/run-124/{g}-page.txt', 'w', encoding='utf-8').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n, p, w, c, _ in rows)); print(g, len(rows))
        for n, *_ in rows:
            if n in taken or n in seen: print('  name taken:', n)
            seen.add(n)
    print(len(seen), 'sounds')
