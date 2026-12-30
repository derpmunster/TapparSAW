# The first test sounds of 1.25's Electric Sitar: dev/run-125/sitar-first.txt (settings) and sitar-first-page.txt (what plays them).
I = '|O1Voices=1|O1Mix=0|O1Detune=0|O1Level=.8|AAtt=0|ADec=9000|ASus=1|ARel=4000|InsModel=39'
def sitar(pick=.6, buzz=.5, mute=.3, halo=.4, human=.3, strum=.3): return ''.join(f'|Ins{i + 1}={x}' for i, x in enumerate((pick, buzz, mute, halo, human, strum)))
def room(mix, decay=1.4, size=.5, air=.7, damp=.25): return f'|RvMix={mix}|RvDecay={decay}|RvSize={size}|RvAir={air}|RvDamp={damp}'
def lp(cut, kind=0, env=0, dec=400, sus=0, key=.3, reso=.05, vel=0, att=0): return f'|FType={kind}|Cutoff={cut}|Reso={reso}|FEnv={env}|FAtt={att}|FDec={dec}|FSus={sus}|FKey={key}|VelFilter={vel}'
R = [
('Paisley Riff', 'Kind=2' + I + sitar(.62, .55, .3, .35) + lp(9000) + room(.14, 1.6, .5) + '|Volume=-1.5', 'sitar riff', 'Electric sitar: a sixties riff over a small band', 'As it comes, Buzz 55 %'),
('Velvet Thread', 'Kind=4' + I + sitar(.62, .95, .22, .35) + lp(7500) + '|ADec=5000|ASus=.1|LRate=5.2|LPitch=12|LFade=700|ChType=0|ChMix=.12' + room(.22, 2.6, .7) + '|Volume=-3.8', 'sitar soul', 'A singing line for soul ballads', 'Buzz 95 %, Halo 35 %, long notes fade and sway'),
('Desert Terminal', 'Kind=2' + I + sitar(.7, 1, .3, .8) + lp(8000) + '|DlMix=.2|DlFeed=.42|DlTime=3|DlFilter=3|DlCut=600' + room(.24, 3.2, .8) + '|Volume=-2.5', 'sitar goa', 'The buzz all the way up, over a trance beat', 'Buzz 100 %, Halo 80 %, echo'),
]
D = [l for f in ('house-one',) for l in open(f'dev/run-117/{f}.txt', encoding='utf8') if l.startswith(('Init@Short Thump', 'Init@Soft Hat', 'Init@Soft Snare'))]  # what plays along
P = open('engine/Presets.h', encoding='utf8').read()
open('dev/run-125/sitar-first.txt', 'w').write('# the first sounds of the electric sitar (1.25)\n' + ''.join(f'Init@{n}|{s}\n' for n, s, *_ in R) + ''.join(D))
open('dev/run-125/sitar-first-page.txt', 'w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n, _, p, w, c in R))
for n, *_ in R:
    if f'"{n}"' in P: print('taken', n)
