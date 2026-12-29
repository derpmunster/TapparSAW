# The first test sounds of 1.24's FM Bass and FM Bell, before the full set is written: dev/run-124/first.txt (settings) and first-page.txt (what plays them).
H='|RvMix=.18|RvDecay=1.8|RvSize=.6|RvAir=.75|RvDamp=.1|DlMix=.14|DlFeed=.34|DlTime=3|DlFilter=3|DlCut=600|BassMono=1'
W='|RvMix=.26|RvDecay=3.4|RvSize=.75|RvAir=.8|RvDamp=.1|DlMix=.16|DlFeed=.36|DlTime=3|DlFilter=3|DlCut=600|BassMono=1'
L='|RvMix=.07|RvDecay=1.2|RvSize=.6|RvAir=.9|RvDamp=.1|DlMix=.05|DlFeed=.3|DlTime=3|DlFilter=3|DlCut=800|BassMono=1|LowEnd=.45|LowNote=0'
I='|O1Voices=1|O1Mix=0|O1Detune=0|O1Level=.8|AAtt=0|ADec=2000|ASus=1'
def k(m,*v): return f'|InsModel={m}'+''.join(f'|Ins{i+1}={x}' for i,x in enumerate(v))
R=[
('Hollow Point Bass','Kind=0'+I+k(35,.55,.33,.6,.08,.4,.25)+'|FType=1|Cutoff=3200|Reso=.08|FEnv=.15|FAtt=0|FDec=350|FSus=.2|FKey=.3|VelFilter=.3|ARel=120|VMode=0'+L,'pop bass','FM bass: hollow and round, with a knock at the front','Bite 55 %, Color 33 %, Snap 60 %'),
('Solid State Bass','Kind=0'+I+k(35,.72,.6,.35,.35,.62,.2)+'|O2Wave=1|O2PW=50|O2Level=.22|FType=1|Cutoff=2600|Reso=.1|FEnv=.2|FAtt=0|FDec=420|FSus=.3|FKey=.3|VelFilter=.3|ARel=90|VMode=0'+L,'house bass two','FM bass: firm and reedy, for house','Bite 72 %, Color 60 %, Dirt 35 %'),
('Rubber Hammer','Kind=0'+I+k(35,.85,.95,.85,.2,.34,.2)+'|FType=1|Cutoff=4200|Reso=.08|FEnv=.15|FAtt=0|FDec=220|FSus=.15|FKey=.3|VelFilter=.4|ARel=80|VMode=0'+L,'electro roots','FM bass: metal under the hammer, funky and short','Bite 85 %, Color 95 %, Snap 85 %'),
('Snowlight Bells','Kind=4'+I+k(36,.5,.67,.45,.55,.6,.75)+'|FType=1|Cutoff=7500|Reso=.05|FEnv=.05|FAtt=0|FDec=900|FSus=.2|FKey=.35|VelFilter=.25|ARel=900|HiPass=110'+W,'chip bells','FM bell: tubes that ring wide and long','Bright 50 %, Color 67 %, Shimmer 55 %'),
('Pocket Carillon','Kind=4'+I+k(36,.42,.08,.6,.3,.42,.6)+'|FType=1|Cutoff=6500|Reso=.05|FEnv=.08|FAtt=0|FDec=600|FSus=.1|FKey=.35|VelFilter=.3|ARel=600|HiPass=130'+H,'glass tune','FM bell: a music box, small and clear','Color 8 %, Strike 60 %'),
('Frost Window','Kind=4'+I+k(36,.55,.36,.35,.7,.55,.75)+'|O2Wave=0|O2Level=.3|O2Voices=5|O2Detune=.14|O2Width=1|FType=8|Cutoff=3600|Reso=.08|FEnv=.12|FAtt=0|FDec=900|FSus=.35|FKey=.35|VelFilter=.25|AAtt=0|ARel=900|HiPass=130|ChType=6|ChMix=.25'+W,'pluck chords','FM bell: glass over a soft layer of saws','Color 36 %, Shimmer 70 %, Osc 2 under it'),
]
THUMP='Init@Thump|Volume=-4|O1Level=0|O2Wave=3|O2Oct=2|O2Level=1|FType=1|Cutoff=1100|Reso=0|FEnv=0|FAtt=0|FDec=60|FSus=0|FRel=60|PEnv=17|FKey=0|AAtt=0|ADec=370|ASus=0|ARel=100|VMode=1|DistType=4|DistDrive=.55|DistMix=.55|LowEnd=.2\n'
D=[l for f in ('house-one','chip-one') for l in open(f'dev/run-117/{f}.txt',encoding='utf8') if l.startswith(('Init@Short Thump','Init@Soft Hat','Init@Soft Snare','Init@Chip Kick','Init@Chip Snare','Init@Chip Hat','Init@Chip Floor'))] # what plays along
P=open('engine/Presets.h',encoding='utf8').read()
open('dev/run-124/first.txt','w').write('# the first sounds of 1.24, to try the FM bass and the FM bell\n'+''.join(f'Init@{n}|{s}\n' for n,s,*_ in R)+''.join(D)+THUMP)
open('dev/run-124/first-page.txt','w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n,_,p,w,c in R))
for n,*_ in R:
    if f'"{n}"' in P: print('taken',n)
