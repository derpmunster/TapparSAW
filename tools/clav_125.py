# The first test sounds of 1.25's Clav, before the full set is written: dev/run-125/clav-first.txt (settings) and clav-first-page.txt (what plays them).
I = '|O1Voices=1|O1Mix=0|O1Detune=0|O1Level=.8|AAtt=0|ADec=2000|ASus=1|ARel=1000|InsModel=37'
def clav(pickup=.33, tone=.5, bite=.5, decay=.5, mute=0, release=.35): return ''.join(f'|Ins{i + 1}={x}' for i, x in enumerate((pickup, tone, bite, decay, mute, release)))
def room(mix, decay=1.4, size=.5, air=.7, damp=.25): return f'|RvMix={mix}|RvDecay={decay}|RvSize={size}|RvAir={air}|RvDamp={damp}'
def lp(cut, kind=0, env=0, dec=400, sus=0, key=.3, reso=.05, vel=0, att=0): return f'|FType={kind}|Cutoff={cut}|Reso={reso}|FEnv={env}|FAtt={att}|FDec={dec}|FSus={sus}|FKey={key}|VelFilter={vel}'
def amp(kind, drive, mix): return f'|DistType={kind}|DistDrive={drive}|DistMix={mix}'
R = [
('Corner Strut', 'Kind=7' + I + clav(.33, .46, .45, .5, .1, .15) + lp(7500) + amp(3, .25, .1) + room(.15, 1.5, .5) + '|Volume=-0', 'clav funk', 'Clav: both pickups, through a little tube warmth', 'Pickup 33 %, Mute 10 %, a small room'),
('Quack Alley', 'Kind=7' + I + clav(.6, .42, .36, .5, .15, .15) + lp(850, 9, .22, 240, .08, .3, .32, .6, 16) + amp(3, .25, .1) + room(.08, .9, .3) + '|Volume=2.4', 'clav wah', 'Clav with an auto-wah: the harder you play, the further it opens', 'Filter State BP, its envelope and velocity do the wah'),
('Tin Lace', 'Kind=7' + I + clav(1, .75, .6, .5, .3, .3) + lp(10000) + '|ChType=2|ChMix=.4|DlMix=.16|DlFeed=.3|DlTime=3|DlFilter=3|DlCut=600' + room(.14, 1.6, .5) + '|Volume=3.4', 'clav wire', 'Thin and muted, for new wave and pop lines', 'Pickup fully right: one pickup against the other'),
('Slow Copper', 'Kind=7' + I + clav(0, .35, .35, .6, 0, .5) + lp(7000) + '|PhRate=.22|PhDepth=.6|PhFeed=.35|PhMix=.5' + room(.2, 2.4, .7) + '|Volume=1.9', 'clav soft', 'Soft and round, through a slow phaser', 'Pickup fully left, Tone 35 %'),
('Mirror Strut', 'Kind=1' + I + clav(.5, .6, .6, .5, .2, .3) + lp(1500, 13, .3, 260, .15, .3, .25, .5) + '|ChType=0|ChMix=.35|DlMix=.14|DlFeed=.35|DlTime=3|DlFilter=3|DlCut=600' + room(.12, 1.6, .5) + '|Volume=1.9', 'club filter', 'Clav chords for filtered house', 'Silk 24 LP with an envelope'),
]
D = [l for f in ('house-one',) for l in open(f'dev/run-117/{f}.txt', encoding='utf8') if l.startswith(('Init@Short Thump', 'Init@Soft Hat', 'Init@Soft Snare'))]  # what plays along
P = open('engine/Presets.h', encoding='utf8').read()
open('dev/run-125/clav-first.txt', 'w').write('# the first sounds of the clav (1.25)\n' + ''.join(f'Init@{n}|{s}\n' for n, s, *_ in R) + ''.join(D))
open('dev/run-125/clav-first-page.txt', 'w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n, _, p, w, c in R))
for n, *_ in R:
    if f'"{n}"' in P: print('taken', n)
