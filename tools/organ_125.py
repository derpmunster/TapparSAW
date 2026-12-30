# The first test sounds of 1.25's Organ and its rotary speaker, before the full set is written: dev/run-125/organ-first.txt (settings) and organ-first-page.txt (what plays them).
import re
I = '|O1Voices=1|O1Mix=0|O1Detune=0|O1Level=.8|AAtt=0|ADec=2000|ASus=1|ARel=25'
def organ(bars, perc=0, click=.35, vib=0, drive=.2, age=.3, kind=0): return '|InsModel=36' + ''.join(f'|Ins{i + 1}={x}' for i, x in enumerate((perc, click, vib, drive, age, kind))) + ''.join(f'|Bar{i + 1}={x}' for i, x in enumerate(bars.replace(' ', '')))
def speaker(rate=.8, depth=.5, mix=1): return f'|ChType=9|ChRate={rate}|ChDepth={depth}|ChMix={mix}|ModWheel=2'
def room(mix, decay=1.4, size=.5, air=.7, damp=.25): return f'|RvMix={mix}|RvDecay={decay}|RvSize={size}|RvAir={air}|RvDamp={damp}'
def lp(cut, kind=1, env=0, dec=400, sus=0, key=.2, reso=.05): return f'|FType={kind}|Cutoff={cut}|Reso={reso}|FEnv={env}|FAtt=0|FDec={dec}|FSus={sus}|FKey={key}'
R = [
('Smoke Room', 'Kind=7' + I + organ('888000000', .95, .3, .4, .18, .35) + lp(9000) + speaker(.75, .5) + room(.12, 1.1, .4) + '|Volume=-1', 'organ smoke', 'Jazz organ: three drawbars, percussion, the speaker turns slowly', 'Drawbars 88 8000 000, Percussion third'),
('Sunday Lift', 'Kind=7' + I + organ('888766568', 0, .35, .3, .32, .4) + lp(9000) + speaker(.8, .55) + room(.2, 2.6, .7) + '|Volume=-3.4', 'organ lift', 'Gospel organ: everything pulled out, and the speaker speeds up twice', 'Drawbars 88 8766 568, the mod wheel is the speaker\'s switch'),
('Burning Cabinet', 'Kind=7' + I + organ('888800000', 0, .5, 0, .68, .45) + lp(8000) + speaker(.8, .6) + room(.12, 1.2, .5) + '|HiPass=70|Volume=-2.7', 'organ burn', 'Rock organ: the amplifier turned up, slow speaker for the riff, fast for the solo', 'Drive 68 %, Rotary 60 %'),
('Drive-In Combo', 'Kind=7' + I + organ('008806000', 0, .2, .82, .1, .2, .5) + lp(7500) + room(.16, 1.3, .35, .5) + '|Volume=.5', 'organ drive-in', 'Combo organ: thin, reedy and wobbling, for the sixties and for new wave', 'Type in the middle, Vibrato 64'),
('Garage Pedals', 'Kind=0' + I + organ('808746105', .8, .5, 0, .5, .2, 1) + '|ADec=420|ASus=.4|ARel=45' + lp(3000, 1, .2, 170, .1, .3) + '|BassMono=1|LowEnd=.3|LowNote=0' + room(.05, .9, .4) + '|O1Level=1|Volume=5.5', 'organ cellar', 'House organ bass, as in the garage house of the nineties', 'Type right, Drive 50 %, Percussion third'),
('Midnight Organ', 'Kind=1' + I + organ('008634000', .45, .35, 0, .25, .2, .9) + '|ADec=650|ASus=.35|ARel=70' + lp(3200, 1, .2, 220, .1, .3) + '|HiPass=110|DlMix=.18|DlFeed=.35|DlTime=3|DlFilter=3|DlCut=700' + room(.18, 1.8, .6) + '|Volume=4.5', 'organ stabs', 'House organ chords with a knock at the front', 'Type 90 %, filter and echo at work'),
]
D = [l for f in ('house-one', 'chip-one') for l in open(f'dev/run-117/{f}.txt', encoding='utf8') if l.startswith(('Init@Short Thump', 'Init@Soft Hat', 'Init@Soft Snare'))]  # what plays along
P = open('engine/Presets.h', encoding='utf8').read()
open('dev/run-125/organ-first.txt', 'w').write('# the first sounds of 1.25, to try the organ, its amplifier and the rotary speaker\n' + ''.join(f'Init@{n}|{s}\n' for n, s, *_ in R) + ''.join(D))
open('dev/run-125/organ-first-page.txt', 'w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n, _, p, w, c in R))
for n, *_ in R:
    if f'"{n}"' in P: print('taken', n)
