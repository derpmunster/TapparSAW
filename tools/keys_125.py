"""1.25's other presets for the owner's ear: python3 tools/keys_125.py   writes dev/run-125/keys-set.txt and keys-set-page.txt for dev/listening/pairs.py. The first 18 are in tools/organ_125.py, clav_125.py, stage_125.py and sitar_125.py.
Rows 3, 5, 7 and 9 of the build prompt (dev/LEDGER-125.md): the organ, the clav, the electric grand, the electric sitar. Half of them the sound of their time, half what house, trance, and drum and bass do with it."""
import glob, re, sys
sys.path.insert(0, 'tools')
import analog_123 as A
from analog_123 import fx, LOW, o2, o3, flt, amp, cho, seq, P, B, Y, D
A.G.clear(); G = A.G; K, S = 7, 4  # Keys, Plucks
def ins(m, v): return {'InsModel': m, **{f'Ins{i + 1}': x for i, x in enumerate(v)}, 'O1Voices': 1, 'O1Mix': 0, 'O1Detune': 0, 'O1Level': .8}
def organ(bars, perc=0, click=.35, vib=0, drive=.2, age=.3, kind=0): return {**ins(36, (perc, click, vib, drive, age, kind)), **{f'Bar{i + 1}': int(x) for i, x in enumerate(bars)}, **amp(0, 2000, 1, 25)}
def clav(pickup=.33, tone=.5, bite=.5, decay=.5, mute=0, release=.35): return {**ins(37, (pickup, tone, bite, decay, mute, release)), **amp(0, 2000, 1, 1000)}
def grand(hammer=.5, tone=.5, shimmer=.4, decay=.5, electric=0, release=.35): return {**ins(38, (hammer, tone, shimmer, decay, electric, release)), **amp(0, 2000, 1, 1500)}
def sitar(pick=.6, buzz=.5, mute=.3, halo=.4, human=.3, strum=.3): return {**ins(39, (pick, buzz, mute, halo, human, strum)), **amp(0, 9000, 1, 4000)}
def speaker(rate=.8, depth=.5, mix=1): return dict(ChType=9, ChRate=rate, ChDepth=depth, ChMix=mix, ModWheel=2)
def open_(cut, t=1): return flt(t, cut, .05, 0, 0, 400, 0, .2, 0)
def hall(mix, dec=1.4, size=.5, air=.7): return dict(RvMix=mix, RvDecay=dec, RvSize=size, RvAir=air, RvDamp=.2)
def dirt(t, drive, mix): return dict(DistType=t, DistDrive=drive, DistMix=mix)
def phaser(rate, depth, feed, mix): return dict(PhRate=rate, PhDepth=depth, PhFeed=feed, PhMix=mix)

g = 'keys-set'
# the organ, of its time
P(g, 'Chapel Morning', K, 'organ hymn', 'Church organ: soft, slow to speak, in a large room', 'Drawbars 80 7430 000, slow speaker', organ('807430000', 0, .05, .35, .08, .2), amp(40, 2000, 1, 420), open_(6000), speaker(.7, .32), hall(.32, 4.2, .85))
P(g, 'Corner Trio', K, 'organ trio', 'Jazz trio organ: the bass walks in the left hand', 'Drawbars 83 8000 000, percussion third', organ('838000000', .8, .4, .42, .28, .45), open_(8500), speaker(.75, .4, .8), hall(.1, 1, .4))
P(g, 'Slow Procession', K, 'organ march', 'Sixties ballad organ, solemn and turning slowly', 'Drawbars 68 8600 000, percussion second', organ('688600000', .3, .25, .4, .22, .35), open_(8000), speaker(.8, .55), hall(.24, 2.8, .7))
P(g, 'Island Bubble', K, 'organ island', 'Reggae organ: short, warm, between the beats', 'Drawbars 30 7600 300, a little echo', organ('307600300', 0, .32, .2, .15, .3), amp(0, 2000, 1, 18), open_(6500), hall(.09, 1.1, .35), dict(DlMix=.12, DlFeed=.4, DlTime=5, DlFilter=3, DlCut=900), HiPass=190)
P(g, 'Iron Pipes', K, 'rock held', 'Hard rock organ: a wall behind the guitars, speaker at full speed', 'Drive 66 %, Rotary at 6.6 turns a second', organ('888864002', 0, .4, 0, .66, .45), open_(5600), speaker(6.6, .55), hall(.12, 1.4, .5), HiPass=80)
P(g, 'Checkered Combo', K, 'organ skank', 'Combo organ for ska and power pop: bright, dry, shaking', 'Type 42 %, Vibrato 70 %', organ('006880600', 0, .15, .7, .12, .15, .42), open_(9000), hall(.1, 1, .35), HiPass=180)
P(g, 'Rink Lights', K, 'organ waltz', 'Theater organ at the ice rink, a waltz with a wide tremble', 'Drawbars 80 8808 006, a vibrato that comes in over each note', organ('808808006', 0, .1, .12, .08, .2), open_(8000), dict(LRate=6.1, LPitch=20, LFade=1100), speaker(.8, .15, .5), hall(.28, 3, .85))
P(g, 'Neon Harmonium', K, 'wave chords', 'New wave combo organ through a chorus', 'Type 55 %, June II chorus', organ('008807400', 0, .2, .25, .1, .1, .55), amp(4, 2000, 1, 90), flt(8, 5200, .06, .1, 0, 700, .5, .3, .1), cho(2, .45), fx(.2, 2, .6, .16), HiPass=160)
# and for the floor
P(g, 'Pressure Organ', B, 'house bass one', 'House organ bass: round, with a knock', 'Type 100 %, percussion second', organ('807705316', .42, .6, 0, .75, .2, 1), amp(0, 500, .55, 40), flt(1, 1900, .08, .28, 0, 170, .2, .35, .3), dirt(3, .4, .35), LOW, O1Level=1)
P(g, 'Knuckle Organ', B, 'club donk', 'Short and hollow, for bouncing bass lines', 'Type 90 %, percussion third, very short', organ('807006000', .9, .6, 0, .5, .2, .9), amp(0, 300, .3, 40), flt(8, 2300, .12, .3, 0, 140, .15, .4, .35), LOW, O1Level=1)
P(g, 'Strobe Organ', Y, 'house stabs', 'Rave chords with an organ in the middle', 'House organ with a wide saw under it', organ('008646000', .45, .6, 0, .3, .2, .85), o2(0, .3, oct=2, v=5, d=.16, wd=1), amp(0, 420, .25, 120), flt(8, 3600, .12, .24, 0, 200, .15, .35, .35), cho(6, .22), fx(.22, 1.9, .65, .18), HiPass=170)
P(g, 'Terrace Organ', K, 'house offbeat', 'Deep house offbeats, the speaker turning slowly', 'Drawbars 88 8500 000, filter on every stroke', organ('888500000', .2, .4, .3, .25, .3), amp(0, 600, .7, 80), flt(1, 3000, .06, .16, 0, 260, .4, .3, .3), speaker(.8, .5, .8), fx(.16, 1.8, .6, .14), HiPass=110)
P(g, 'Two Step Stopper', S, 'two step', 'Garage plucks: a pipe with a snap', 'Type 75 %, percussion second', organ('006800000', .42, .7, 0, .2, .1, .75), amp(1, 320, .08, 130), flt(8, 3400, .08, .2, 0, 190, .15, .4, .3), cho(1, .2), fx(.18, 1.6, .55, .2), HiPass=140)
P(g, 'Liquid Pipes', K, 'break liquid', 'Liquid drum and bass chords, warm and floating', 'Drawbars 84 8600 000, long release', organ('848600000', .25, .2, .35, .18, .3), amp(3, 1500, .85, 260), flt(1, 3800, .05, .08, 0, 600, .5, .3, .2), speaker(.8, .5, .85), fx(.26, 3, .75, .2), HiPass=120)
P(g, 'Halo Pipes', D, 'club breakdown', 'Trance breakdown pad: an organ inside a choir of saws', 'Organ, seven saws, the filter breathes', organ('808644220', 0, 0, .3, .1, .1), o2(0, .32, oct=2, v=7, d=.18, wd=1), o3(2, .28, oct=3, v=3, d=.1), amp(140, 1400, .95, 1100), flt(8, 3900, .05, .06, 700, 1500, .8, .35, .15), A.SLOW, cho(6, .28), fx(.3, 4, .8, .18), HiPass=140)
P(g, 'Gated Nave', Y, 'club gate', 'Trance gate: a church organ cut to sixteenths', 'Full drawbars and saws in the Sequencer', organ('888866444', 0, .1, 0, .15, .1), o2(0, .36, oct=2, v=7, d=.17, wd=1), amp(1, 900, .9, 90), flt(8, 4300, .06, .08, 0, 300, .5, .35, .2), seq('0! . 0 0- . 0! . 0 0! . 0 . 0! 0 . 0-', gate=62), fx(.26, 3, .8, .24), HiPass=150)
# the clav
P(g, 'Basement Strut', B, 'bass funk', 'Clav bass: dry, fast and full of knuckles', 'Pickup fully left, a low note under it', clav(0, .24, .5, .5, .15, .25), flt(4, 1000, .12, .24, 0, 190, .25, .35, .35), dirt(3, .3, .25), LOW)
P(g, 'Sideways Strut', K, 'clav funk', 'Funk clav through a slow phaser', 'Phaser .55 Hz', clav(.66, .5, .5, .55, .06, .15), open_(6500, 0), phaser(.55, .6, .3, .62), hall(.1, 1.1, .4), HiPass=90)
P(g, 'Glitter Razor', K, 'club filter', 'Disco clav for filtered house, wide and sharp', 'Pickup 66 %, Tone 70 %, chorus', clav(.66, .7, .65, .5, .12, .25), flt(13, 3600, .08, .2, 0, 260, .3, .35, .3), cho(5, .32), fx(.14, 1.5, .5, .14), HiPass=150)
P(g, 'Powdered Wig', K, 'wave hook', 'Almost a harpsichord: plucked, thin and proud', 'Tone 72 %, an octave above', clav(.78, .72, .6, .75, 0, .2), o2(1, .1, oct=3, pw=22), flt(1, 5600, .05, 0, 0, 600, .3, .3, .2), cho(3, .35), fx(.24, 2.2, .7, .16), HiPass=130)
P(g, 'Paper Wires', S, 'club plucks', 'Trance plucks from damped strings', 'Mute 22 %, a small saw an octave up, echo in threes', clav(.8, .5, .35, .6, .22, .35), o2(0, .3, oct=3, v=3, d=.12, wd=1), amp(1.5, 600, .2, 200), flt(8, 3700, .08, .2, 0, 200, .2, .4, .3), fx(.24, 2.6, .7, .3), HiPass=160)
P(g, 'Jungle Strut', K, 'break strut', 'Clav riffs over a rolling break', 'Filter envelope and a dotted echo', clav(.5, .55, .6, .4, .2, .15), flt(13, 2700, .06, .22, 0, 200, .2, .35, .4), dirt(3, .3, .12), fx(.18, 1.8, .6, .22), HiPass=100)
P(g, 'Copper Sequence', Y, 'seq trance', 'Rolling sixteenths of wire, one key at a time', 'Clav in the Sequencer, Silk filter', clav(.4, .55, .45, .6, .06, .35), o2(0, .3, oct=2, v=3, d=.1, wd=.9), amp(2, 600, .5, 160), flt(13, 1500, .2, .3, 2, 170, .2, .4, .3), dirt(3, .4, .4), seq('0! . 12- 0 . 7- 0! 12 . 0 10- . 0! 7 . 12-', gate=78), fx(.2, 2.2, .7, .26), HiPass=110)
# the electric grand
P(g, 'Postcard Grand', K, 'wave chords', 'New wave piano: wide chorus and a short bright room', 'Shimmer 70 %, June I+II', grand(.55, .58, .7, .5, 0, .3), open_(9000), cho(3, .5), hall(.26, 1.3, .7, .9), HiPass=110)
P(g, 'Sunrise Case', K, 'club breakdown', 'Trance breakdown piano with saws blooming behind it', 'Electric grand and seven saws', grand(.52, .56, .5, .7, 0, .5), o2(0, .2, oct=2, v=7, d=.17, wd=1), amp(0, 5000, .8, 900), flt(8, 5600, .05, .05, 0, 1200, .6, .35, .25), cho(6, .2), fx(.3, 4, .85, .22), HiPass=130)
P(g, 'Liquid Case', K, 'break liquid', 'Liquid drum and bass piano, round and rainy', 'Hammer 42 %, long room', grand(.42, .5, .45, .55, 0, .4), flt(1, 5000, .05, .08, 0, 500, .4, .35, .3), cho(1, .25), fx(.26, 3, .75, .2), HiPass=120)
P(g, 'Night Ferry Keys', K, 'house deep', 'Deep house chords: dark, slow phaser, worn tape', 'Hammer 30 %, Tone 35 %', grand(.3, .35, .5, .45, 0, .35), flt(1, 2700, .06, .14, 0, 420, .35, .35, .4), phaser(.26, .6, .3, .35), dirt(4, .35, .3), fx(.22, 2.4, .7, .24), HiPass=90)
# the electric sitar
P(g, 'Silk Rooftop', S, 'club diva', 'Sitar plucks for a house hook', 'Buzz 70 %, muted, echo', sitar(.5, .7, .36, .4), flt(8, 5600, .06, .1, 0, 300, .4, .35, .25), cho(0, .18), fx(.2, 2, .65, .26), HiPass=140)
VOL = {'Chapel Morning': 2.6, 'Corner Trio': 1.7, 'Slow Procession': -0.3, 'Island Bubble': 8.1, 'Iron Pipes': -1.7, 'Checkered Combo': 1.2, 'Rink Lights': 0.9, 'Neon Harmonium': 1.2, 'Pressure Organ': 0.1, 'Knuckle Organ': 7.6, 'Strobe Organ': 4.1, 'Terrace Organ': 3.2, 'Two Step Stopper': 4.0, 'Liquid Pipes': 3.2, 'Halo Pipes': 1.6, 'Gated Nave': -2.7, 'Basement Strut': 8.0, 'Sideways Strut': 2.9, 'Glitter Razor': 2.9, 'Powdered Wig': -1.0, 'Paper Wires': -1.0, 'Jungle Strut': 2.3, 'Copper Sequence': -2.5, 'Postcard Grand': 2.0, 'Sunrise Case': -0.4, 'Liquid Case': 0.4, 'Night Ferry Keys': 0.6, 'Silk Rooftop': -3.0}

if __name__ == '__main__':
    drums = {}
    for f in ['dev/run-124/hits.txt'] + sorted(glob.glob('dev/run-117/*.txt')) + sorted(glob.glob('dev/run-123/*.txt')):
        for l in open(f, encoding='utf-8'):
            if l.startswith(tuple(f'Init@{d}|' for d in ('Short Thump', 'Soft Hat', 'Soft Snare', 'Thump', 'Clap', 'Hat', 'Snare', 'Short Rave'))): drums.setdefault(l.split('|')[0], l)
    drums.setdefault('Init@Kick', drums['Init@Thump'].replace('Init@Thump', 'Init@Kick')); taken = set(re.findall(r'"([^"]+)", \{\{', open('engine/Presets.h', encoding='utf-8').read())) | {l[5:].split('|')[0] for f in glob.glob('dev/run-125/*-first.txt') for l in open(f, encoding='utf-8') if l.startswith('Init@')}
    for g, rows in G.items():
        open(f'dev/run-125/{g}.txt', 'w', encoding='utf-8').write(''.join(f'Init@{n}|{s}|Volume={VOL.get(n, 0):g}\n' for n, _, _, _, s in rows) + ''.join(drums.values())); open(f'dev/run-125/{g}-page.txt', 'w', encoding='utf-8').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n, p, w, c, _ in rows)); print(g, len(rows))
        for n, *_ in rows:
            if n in taken: print('  name taken:', n)
