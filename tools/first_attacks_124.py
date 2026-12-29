# The first test sounds of 1.24's six ways to begin a note (Noise type Breath to Glass): dev/run-124/attacks.txt (settings) and attacks-page.txt (what plays them).
from first_tables_124 import H, W, spare, t
S='|ChType=8|ChMix=.32'
def a(kind,level,hit): return f'|NoiseKind={["Breath","Bottle","Pluck","Bell","Wood","Glass"].index(kind)+3}|NoiseLevel={level}|NoiseHit={hit}'
R=[
('Breathing Harbor','Kind=3|O1Wave=1|O1Voices=3|O1Detune=.12|O1Mix=.6|O1Width=1|O1Level=.42|O2Wave=2|O2Level=.5|O2Voices=2|O2Detune=.08|O2Width=1'+a('Breath',.62,.8)+'|FType=1|Cutoff=3400|Reso=.05|FEnv=.06|FAtt=700|FDec=1500|FSus=.8|FKey=.35|VelFilter=.2|AAtt=420|ADec=1500|ASus=.9|ARel=1200|HiPass=120'+S+W,'pad open','A slow pad behind a breath of air on every chord','Noise type Breath'),
('Blown Lantern','Kind=2|O1Wave=2|O1Level=.55|O1Voices=1|O1Mix=0|O1Detune=0|O2Wave=3|O2Oct=3|O2Level=.14|O3Wave=1|O3PW=30|O3Level=.1|O3Oct=2'+a('Bottle',.55,.55)+'|FType=1|Cutoff=4200|Reso=.08|FEnv=.08|FAtt=120|FDec=900|FSus=.6|FKey=.4|VelFilter=.25|AAtt=70|ADec=900|ASus=.85|ARel=260|LRate=5.1|LPitch=9|LFade=600|HiPass=130'+S+W,'lead slow','A soft lead blown over the neck of a bottle','Noise type Bottle'),
('Harp Before Strings','Kind=1|O1Wave=0|O1Voices=5|O1Detune=.16|O1Mix=.65|O1Width=1|O1Level=.42|O2Wave=0|O2Level=.3|O2Voices=2|O2Detune=.1|O2Width=1|O2Oct=2'+a('Pluck',.55,0)+'|FType=8|Cutoff=3600|Reso=.05|FEnv=.1|FAtt=300|FDec=1200|FSus=.7|FKey=.35|VelFilter=.25|AAtt=180|ADec=1200|ASus=.8|ARel=700|HiPass=140'+S+W,'pop chords','A plucked string, then slow strings behind it','Noise type Pluck'),
('Cold Chapel','Kind=3'+t(1,5,.3,Voices=3,Detune=.1,Mix=.6,Width=1,Level=.5)+'|O2Wave=2|O2Level=.35|O2Voices=2|O2Detune=.07|O2Width=1'+a('Bell',.55,.1)+'|FType=1|Cutoff=4600|Reso=.05|FEnv=.05|FAtt=700|FDec=1500|FSus=.8|FKey=.35|VelFilter=.2|AAtt=500|ADec=1500|ASus=.9|ARel=1500|HiPass=130'+S+W,'wave held','A bell over a cold, slow choir of pipes','Noise type Bell, Osc 1 the wavetable Pipes'),
('Timber Keys','Kind=1|O1Wave=1|O1Voices=2|O1Detune=.07|O1Mix=.5|O1Width=.8|O1Level=.42|O2Wave=2|O2Level=.55|O2Oct=2|SubLevel=.12'+a('Wood',.7,.1)+'|FType=1|Cutoff=2800|Reso=.12|FEnv=.16|FAtt=0|FDec=340|FSus=.25|FKey=.4|VelFilter=.35|AAtt=4|ADec=620|ASus=.45|ARel=200|HiPass=110|ChType=1|ChMix=.2'+H,'house keys','Warm keys with a wooden knock on every note','Noise type Wood'),
('Window Frost','Kind=4'+t(1,8,.25,.2,Voices=2,Detune=.09,Mix=.5,Width=1,Level=.4)+'|O2Wave=2|O2Level=.5|O2Oct=2|O2Voices=2|O2Detune=.06|O2Width=.8'+a('Glass',.55,0)+'|FType=1|Cutoff=6000|Reso=.05|FEnv=.06|FAtt=0|FDec=800|FSus=.3|FKey=.35|VelFilter=.3|AAtt=30|ADec=1500|ASus=.3|ARel=900|HiPass=150'+S+W,'glass tune','Glass that is struck, with a soft shimmer after it','Noise type Glass, Osc 1 the wavetable Glass'),
]
if __name__=='__main__':
    P=open('engine/Presets.h',encoding='utf8').read()
    open('dev/run-124/attacks.txt','w').write('# the first sounds of 1.24 with the six ways to begin a note\n'+''.join(f'Init@{n}|{s}\n' for n,s,*_ in R)+spare())
    open('dev/run-124/attacks-page.txt','w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n,_,p,w,c in R))
    for n,*_ in R:
        if f'"{n}"' in P: print('taken',n)
