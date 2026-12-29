# The first test sounds with 1.24's orchestra hits (Morph's Hit Minor, Hit Major, Hit Open): dev/run-124/hits.txt (settings) and hits-page.txt (what plays them).
from first_tables_124 import H, spare
def hit(which,body=.62,amount=.6,grain=.3): return f'|MMode=1|Morph={55+which}|MAmount={amount}|MBody={body}|MStrike=1|MGrain={grain}|MSpeed=1|MSmooth=10'
def players(stack,bright=6400,dec=460,o3=.4): return f'|O1Wave=0|O1Voices=3|O1Stack={stack}|O1Detune=.12|O1Mix=.6|O1Width=.7|O1Level=.45|O2Wave=0|O2Oct=3|O2Voices=3|O2Stack={stack}|O2Detune=.12|O2Mix=.6|O2Width=.8|O2Level=.26|O3Wave=0|O3Oct=1|O3Level={o3}|NoiseLevel=.3|NoiseHit=1|FType=1|Cutoff={bright}|Reso=.05|FEnv=.2|FAtt=0|FDec=300|FSus=.1|FKey=.3|VelFilter=.3|AAtt=2|ADec={dec}|ASus=0|ARel=220|HiPass=60'
ROOM='|RvMix=.2|RvDecay=1.3|RvSize=.7|RvAir=.7|RvDamp=.15|DlMix=.06|DlFeed=.25|DlTime=3|DlFilter=3|DlCut=600|BassMono=1'
R=[
('Minor Palace Hit','Kind=1'+players(6)+hit(0)+ROOM,'hit break','The whole orchestra, once, on a minor chord','Morph Hit Minor'),
('Major Palace Hit','Kind=1'+players(5,6800)+hit(1)+ROOM,'hit break','The same on a major chord','Morph Hit Major'),
('Open Palace Hit','Kind=1'+players(4,6000,520,.5)+hit(2)+ROOM,'hit low','Root and fifth only: it fits every chord','Morph Hit Open'),
('Eight Bit Maestro','Kind=1'+players(6,7500,360)+hit(0,.65,.7,.4)+'|DistType=10|DistDrive=.45|DistMix=.45'+ROOM.replace('RvMix=.2','RvMix=.12'),'hit break','The hit as a small, cheap sampler plays it','Morph Hit Minor, crushed'),
('Falling Curtain','Kind=1'+players(4,6000,900,.5)+hit(2,.5,.7)+'|PEnv=-7|FDec=700|FAtt=60|ADec=1100|ARel=400'+ROOM.replace('RvMix=.2','RvMix=.28').replace('RvDecay=1.3','RvDecay=2.4'),'hit long','The hit, and then everybody slides down','Morph Hit Open, pitch falls'),
('Hit and Hold','Kind=1'+players(6,4200,1400)+'|ASus=.75|FSus=.6|ARel=600'+hit(0,.38,.45,.2)+'|ChType=8|ChMix=.25'+ROOM.replace('RvMix=.2','RvMix=.28').replace('RvDecay=1.3','RvDecay=2.6'),'hit long','The hit, with the strings left standing behind it','Morph Hit Minor, long'),
]
if __name__=='__main__':
    P=open('engine/Presets.h',encoding='utf8').read()
    open('dev/run-124/hits.txt','w').write('# the first sounds of 1.24 with the orchestra hits\n'+''.join(f'Init@{n}|{s}\n' for n,s,*_ in R)+spare())
    open('dev/run-124/hits-page.txt','w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n,_,p,w,c in R))
    for n,*_ in R:
        if f'"{n}"' in P: print('taken',n)
