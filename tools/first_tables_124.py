# The first test sounds of 1.24's moving wavetables: dev/run-124/tables.txt (settings) and tables-page.txt (what plays them).
H='|RvMix=.18|RvDecay=1.8|RvSize=.6|RvAir=.75|RvDamp=.1|DlMix=.14|DlFeed=.34|DlTime=3|DlFilter=3|DlCut=600|BassMono=1'
W='|RvMix=.26|RvDecay=3.4|RvSize=.75|RvAir=.8|RvDamp=.1|DlMix=.14|DlFeed=.36|DlTime=3|DlFilter=3|DlCut=600|BassMono=1'
L='|RvMix=.07|RvDecay=1.2|RvSize=.6|RvAir=.9|RvDamp=.1|DlMix=.05|DlFeed=.3|DlTime=3|DlFilter=3|DlCut=800|BassMono=1|LowEnd=.45|LowNote=0'
def t(o,row,pos,env=0,step=0,**k): return f'|O{o}Wave={5 if o==1 else 6}|O{o}Table={row}|O{o}Pos={pos}|O{o}PosEnv={env}|O{o}Step={step}'+''.join(f'|O{o}{a}={v}' for a,v in k.items())
R=[
('Slow Prism','Kind=3'+t(1,2,.45,Voices=3,Detune=.12,Mix=.6,Width=1,Level=.6)+t(2,8,.35,Voices=2,Detune=.1,Width=1,Level=.42,Oct=2)+'|L2To=28|L2Wave=1|L2Sync=12|L2Amt=.55|FType=8|Cutoff=3200|Reso=.1|FEnv=.05|FAtt=600|FDec=1500|FSus=.8|FKey=.35|VelFilter=.2|AAtt=140|ADec=1500|ASus=.9|ARel=1100|ChType=6|ChMix=.28|HiPass=130'+W,'wave held','Smooth: a pad whose waves turn over slowly','Osc 1 Peak, Osc 2 Glass, LFO 2 on Wave position'),
('Stair Runner','Kind=1'+t(1,2,.5,step=1,Voices=1,Mix=0,Detune=0,Level=.7)+t(2,3,.4,step=1,Voices=2,Detune=.07,Width=.8,Level=.4)+'|L2To=28|L2Wave=1|L2Sync=3|L2Amt=.9|SeqOn=1|SeqMode=1|SeqRate=3|SeqSteps=16|SeqGate=60|ArpOrder=0|ArpOctaves=2|FType=1|Cutoff=4200|Reso=.12|FEnv=.12|FAtt=0|FDec=240|FSus=.2|FKey=.4|VelFilter=.3|AAtt=0|ADec=420|ASus=.35|ARel=140|HiPass=140'+H,'arp keys','Stepped: every note a little further along the row','Peak and Tear, Stepped, LFO 2 on Wave position'),
('Talking Stairs','Kind=0'+t(1,4,.12,.85,Voices=1,Mix=0,Detune=0,Level=.75)+'|O2Wave=0|O2Level=.24|O2Fine=6|FType=4|Cutoff=2600|Reso=.15|FEnv=.22|FAtt=18|FDec=330|FSus=.15|FKey=.3|VelFilter=.35|AAtt=1|ADec=600|ASus=.7|ARel=80|VMode=1'+L,'wave bass','Smooth: a bass that says ee-ah on every note','Vowels, moved by the filter envelope'),
('Mosaic Stab','Kind=1'+t(1,11,.75,-.7,1,Voices=3,Detune=.1,Mix=.55,Width=.9,Level=.6)+t(2,7,.4,.3,1,Voices=2,Detune=.08,Width=.9,Level=.35)+'|FType=8|Cutoff=2600|Reso=.2|FEnv=.3|FAtt=0|FDec=280|FSus=.1|FKey=.4|VelFilter=.35|AAtt=0|ADec=420|ASus=.12|ARel=180|HiPass=180|ChType=4|ChMix=.15'+H,'techno stab','Stepped: a digital stab that falls down the stairs','Mosaic and Bells, Stepped, moved by the envelope'),
('Tearaway','Kind=2'+t(1,3,.12,.6,Voices=2,Detune=.08,Mix=.5,Width=.4,Level=.7)+'|O2Wave=1|O2PW=45|O2Level=.3|O2Oct=1|FType=1|Cutoff=4600|Reso=.1|FEnv=.1|FAtt=4|FDec=850|FSus=.35|FKey=.35|VelFilter=.25|AAtt=2|ADec=900|ASus=.85|ARel=170|VMode=2|Glide=45|LRate=5.4|LPitch=12|LFade=450|HiPass=130'+H,'wave hook','Smooth: a digital lead that sweeps on every note','Tear, moved by the envelope'),
('Glass Escalator','Kind=4'+t(1,8,.15,.7,Voices=2,Detune=.08,Mix=.5,Width=.9,Level=.55)+t(2,5,.35,-.3,Voices=1,Level=.45)+'|FType=1|Cutoff=6000|Reso=.05|FEnv=.1|FAtt=0|FDec=620|FSus=0|FKey=.4|VelFilter=.35|AAtt=0|ADec=950|ASus=0|ARel=520|HiPass=150'+W,'glass tune','Smooth: a pluck with a shine that slides down','Glass over Pipes, moved by the envelope'),
]
def spare():
    THUMP='Init@Thump|Volume=-4|O1Level=0|O2Wave=3|O2Oct=2|O2Level=1|FType=1|Cutoff=1100|Reso=0|FEnv=0|FAtt=0|FDec=60|FSus=0|FRel=60|PEnv=17|FKey=0|AAtt=0|ADec=370|ASus=0|ARel=100|VMode=1|DistType=4|DistDrive=.55|DistMix=.55|LowEnd=.2\n'
    return ''.join(l for f in ('house-one','chip-one') for l in open(f'dev/run-117/{f}.txt',encoding='utf8') if l.startswith(('Init@Short Thump','Init@Soft Hat','Init@Soft Snare','Init@Chip Kick','Init@Chip Snare','Init@Chip Hat','Init@Chip Floor')))+THUMP # what plays along
if __name__=='__main__':
    P=open('engine/Presets.h',encoding='utf8').read()
    open('dev/run-124/tables.txt','w').write('# the first sounds of 1.24 with moving wavetables\n'+''.join(f'Init@{n}|{s}\n' for n,s,*_ in R)+spare())
    open('dev/run-124/tables-page.txt','w').write(''.join(f'+{n}|{p}|{w}|{c}\n' for n,_,p,w,c in R))
    for n,*_ in R:
        if f'"{n}"' in P: print('taken',n)
