# The first test sounds of 1.25's Electric Grand, before the full set is written: dev/run-125/stage-first.txt (settings) and stage-first-page.txt (what plays them).
I = '|O1Voices=1|O1Mix=0|O1Detune=0|O1Level=.8|AAtt=0|ADec=2000|ASus=1|ARel=1500|InsModel=38'
def grand(hammer=.5, tone=.5, shimmer=.4, decay=.5, electric=.7, release=.35): return ''.join(f'|Ins{i + 1}={x}' for i, x in enumerate((hammer, tone, shimmer, decay, electric, release)))
def room(mix, decay=1.4, size=.5, air=.7, damp=.25): return f'|RvMix={mix}|RvDecay={decay}|RvSize={size}|RvAir={air}|RvDamp={damp}'
def lp(cut, kind=0, env=0, dec=400, sus=0, key=.3, reso=.05, vel=0, att=0): return f'|FType={kind}|Cutoff={cut}|Reso={reso}|FEnv={env}|FAtt={att}|FDec={dec}|FSus={sus}|FKey={key}|VelFilter={vel}'
R = [
('Road Case Grand', 'Kind=7' + I + grand(.5, .55, .35, .5, .85) + lp(8000) + '|DistType=3|DistDrive=.25|DistMix=.2|ChType=1|ChMix=.4' + room(.12, 1.8, .5) + '|Volume=-0.1', 'stage rock', 'Electric grand: arena rock chords, a touch of chorus', 'Electric 85 %, chorus and a little tube'),
('Arena Chorus', 'Kind=7' + I + grand(.6, .62, .55, .55, 1) + lp(9000) + '|ChType=3|ChMix=.6|DlMix=.12|DlFeed=.3|DlTime=3|DlFilter=3|DlCut=600' + room(.22, 2.8, .7) + '|Volume=3.6', 'stage lift', 'Bright and wide, for eighties pop', 'Electric 100 %, wide chorus'),
('Trembling Wire', 'Kind=7' + I + grand(.34, .42, .45, .6, .8) + lp(6500) + '|ChType=0|ChMix=.35' + room(.2, 2.4, .7) + '|Volume=1.6|L2Wave=0|L2Rate=4.6|L2To=17|L2Amt=.4', 'stage slow', 'Soft, with a slow tremolo, for ballads', 'Electric 80 %, tremolo'),
('Club Case Piano', 'Kind=7' + I + grand(.72, .64, .3, .4, 1, .2) + lp(6000, 8, .12, 300, .3, .35, .08, .3) + '|HiPass=130|DistType=3|DistDrive=.3|DistMix=.25|ChType=2|ChMix=.35' + room(.12, 1.4, .4) + '|Volume=-1', 'club piano', 'Electric piano stabs for house', 'Electric 100 %, a short filter envelope'),
]
D = [l for f in ('house-one',) for l in open(f'dev/run-117/{f}.txt', encoding='utf8') if l.startswith(('Init@Short Thump', 'Init@Soft Hat', 'Init@Soft Snare'))]  # what plays along
P = open('engine/Presets.h', encoding='utf8').read()
open('dev/run-125/stage-first.txt', 'w').write('# the first sounds of the electric grand (1.25)\n' + ''.join(f'Init@{n}|{s}\n' for n, s, *_ in R) + ''.join(D))
open('dev/run-125/stage-first-page.txt', 'w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n, _, p, w, c in R))
for n, *_ in R:
    if f'"{n}"' in P: print('taken', n)
