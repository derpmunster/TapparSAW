MONO={'Night Drive':1,'Acid Wire':2,'Warehouse Reese':2,'Slap House':1,'Pure Sub':2,'Digital Punch':1,'Hoover Low':2,'Electro Square':1,'Growl Morph':2,'Acid Line':1,'Talking Roller':1,'Techno Rumble':1,'Rolling Sixteenths':1,'Offbeat Bounce':1,'Octave Disco':1,'Hard Screech':2,'Whistle Glide':2,'Square Hero':2,'Sync Style':2,'Afterhours Solo':2,'Hand Wah Lead':2,'Glide Hook':1,'Chip Champion':1}
VEL={'Night Drive':.35,'Slap House':.35,'Digital Punch':.4,'House Organ':.15,'Polysynth Brass':.4,'Rave Stab':.3,'Filter House Chord':.35,'Electro Comp':.4,'Swirl Keys':.3,'Trance Pluck':.4,'Melodic Techno':.45,'Afro Marimba':.35,'Tropical Flute Pluck':.3,'Big Saw Pluck':.4,'Deep Chord Pluck':.4,'Koto Wire':.35,'Muted Guitar Synth':.4,'Afterhours Solo':.25,'Zap':.3}
SYNC={'French Touch':4,'Dark Drone':1,'Melodic Techno Veil':1,'Glass Horizon':1,'Warehouse Reese':2}
# name | params | pattern
W={'saw':0,'pulse':1,'tri':2,'sine':3,'drawn':4}; S1={'super':0,'square':1,'tri':2,'drawn':3}
F={'p24':0,'p12':1,'pbp':2,'php':3,'l24':4,'l12':5,'glp':6,'ghp':7,'slp':8,'sbp':9,'notch':10}
cats=[("Bass",[
("Night Drive","O1Detune=.14 O1Mix=.35 O1Width=.2 O1Level=.65 SubLevel=.6 FType=l24 Cutoff=240 Reso=.28 FDrive=.4 FEnv=.38 FDec=280 FSus=.1 ADec=500 ASus=.7 ARel=120 DistMix=.25 DistDrive=.25"),
("Acid Wire","O1Detune=0 O1Mix=0 O1Width=0 FType=glp Cutoff=320 Reso=.86 FDrive=.45 FEnv=.42 FDec=230 FSus=0 ASus=.8 ARel=60 Glide=45 DistMix=.5 DistDrive=.45 DlMix=.14"),
("Warehouse Reese","O1Detune=.55 O1Mix=.6 O1Width=.5 O2Wave=saw O2Fine=-18 O2Level=.6 SubLevel=.5 FType=l24 Cutoff=520 Reso=.15 FDrive=.5 FEnv=0 LWave=tri LRate=.15 LFilter=.12 DistMix=.45 DistDrive=.35 PhMix=.35 PhRate=.12 ASus=1 ARel=140"),
("House Organ","O1Wave=drawn WAVE=1 O1Detune=0 O1Mix=0 O1Width=0 SubLevel=.25 FType=p12 Cutoff=1500 FEnv=.18 FDec=90 FSus=.1 ADec=380 ASus=.45 ARel=70 PEnv=3"),
("Slap House","O1Detune=.08 O1Mix=.2 O1Width=.1 O2Wave=pulse O2PW=32 O2Level=.45 SubLevel=.55 FType=l24 Cutoff=210 Reso=.22 FDrive=.55 FEnv=.5 FDec=150 FSus=.08 ADec=350 ASus=.55 ARel=80 DistMix=.4 DistDrive=.4"),
("Donk","O1Level=0 O2Wave=sine O2Level=1 SubLevel=0 Cutoff=3500 FEnv=0 FDec=45 FSus=0 PEnv=24 ADec=190 ASus=0 ARel=90 DistMix=.6 DistDrive=.35"),
("Pure Sub","O1Level=0 O2Wave=sine O2Level=1 Cutoff=900 FEnv=0 ASus=1 AAtt=4 ARel=110 DistMix=.3 DistDrive=.12 Drift=0"),
("Digital Punch","O1Wave=drawn WAVE=3 O1Detune=0 O1Mix=0 O1Width=0 SubLevel=.3 FType=slp Cutoff=480 Reso=.2 FEnv=.5 FDec=170 FSus=.05 ADec=420 ASus=.35 ARel=90 DistMix=.2"),
("Hoover Low","O1Detune=.5 O1Mix=.75 O1Width=.6 O2Wave=pulse O2Level=.6 LWave=tri LRate=2.2 LPwm=.6 SubLevel=.5 Cutoff=2200 Reso=.1 FEnv=.1 FAtt=40 FDec=300 PEnv=-5 AAtt=8 ASus=1 ARel=180 ChMix=.5 DistMix=.35"),
("Electro Square","O1Wave=square O1Detune=.06 O1Mix=.25 O1Width=.15 O1Level=.8 SubLevel=.4 FType=l12 Cutoff=700 Reso=.4 FDrive=.35 FEnv=.3 FDec=200 FSus=.2 ASus=.8 ARel=70 DistMix=.3 DistDrive=.5"),
("Growl Morph","O1Detune=.2 O1Mix=.4 O1Width=.2 SubLevel=.5 FType=l24 Cutoff=1800 FDrive=.5 ASus=1 ARel=120 DistMix=.4 DistDrive=.35 IMP=2 MMode=2 MAmount=.75 MSpeed=.8"),
],[
("Rolling Sixteenths","O1Detune=.1 O1Mix=.25 O1Width=.1 SubLevel=.55 FType=l24 Cutoff=230 Reso=.25 FDrive=.45 FEnv=.38 FDec=130 FSus=0 ADec=220 ASus=.5 ARel=45 DistMix=.25 SeqGate=55",". 0 0 0! . 0 0 0! . 0 0 0! . 0 0 0!"),
("Acid Line","O1Detune=0 O1Mix=0 O1Width=0 FType=glp Cutoff=300 Reso=.88 FDrive=.45 FEnv=.4 FDec=190 FSus=0 ASus=.9 ARel=40 DistMix=.5 DistDrive=.45 DlMix=.18 SeqGate=58","0! 0 12 0~ . 3! 0 10~ 0 . 0! 12~ 15 0 -2! ."),
("Octave Disco","O1Detune=.12 O1Mix=.3 O1Width=.15 O2Wave=pulse O2Level=.4 SubLevel=.3 FType=l24 Cutoff=420 Reso=.2 FEnv=.36 FDec=180 FSus=.1 ASus=.7 ARel=60 SeqRate=1 SeqSteps=8 SeqGate=60","0! 12 0 12 0! 12 0 12"),
("Offbeat Bounce","O1Detune=.1 O1Mix=.3 O1Width=.1 SubLevel=.6 FType=l24 Cutoff=260 Reso=.2 FDrive=.5 FEnv=.42 FDec=170 FSus=.05 ASus=.7 ARel=60 DistMix=.35 SeqGate=90",". . 0! . . . 0! . . . 0! . . 0 0! ."),
("Garage Skip","O1Wave=drawn WAVE=1 O1Detune=0 O1Mix=0 O1Width=0 SubLevel=.35 FType=p12 Cutoff=1200 FEnv=.2 FDec=100 FSus=.1 ASus=.6 ARel=50 SeqSwing=28 SeqGate=55","0! . . 0 . . 7 . 0! . 10 . . 0 . 12"),
("Techno Rumble","O1Level=.25 O1Mix=0 O1Detune=0 O2Wave=sine O2Level=.9 FType=l24 Cutoff=170 Reso=.15 FDrive=.6 FEnv=.18 FDec=120 FSus=0 ASus=.8 ARel=70 DistMix=.5 DistDrive=.4 RvMix=.18 RvDecay=1.1 RvDamp=.9 SeqGate=70",". 0- 0 0! . 0- 0 0! . 0- 0 0! . 1- 0 0!"),
("Talking Roller","O1Detune=.12 O1Mix=.3 O1Width=.1 SubLevel=.5 FType=l24 Cutoff=1600 FDrive=.5 ASus=.9 ARel=50 DistMix=.35 IMP=1 MMode=1 MAmount=.8 MSpeed=2.4 SeqGate=75","0! . 0 0 . 3! . 0 0! . 0 12 . 0! -2 ."),
]),
("Synth",[
("Polysynth Brass","O1Detune=.16 O1Mix=.5 O1Width=.4 O2Wave=saw O2Level=.4 O2Fine=6 Cutoff=500 Reso=.12 FEnv=.42 FAtt=55 FDec=900 FSus=.45 AAtt=18 ARel=220 Drift=.4 ChMix=.45 RvMix=.16"),
("Rave Stab","O1Detune=.5 O1Mix=.9 O2Wave=saw O2Semi=7 O2Level=.4 FType=pbp Cutoff=900 Reso=.35 FEnv=.3 FDec=200 FSus=0 ADec=320 ASus=0 ARel=180 DistMix=.5 RvMix=.35 RvSize=.8 DlMix=.2"),
("Hoover Classic","O1Detune=.62 O1Mix=.85 O1Width=.8 O2Wave=pulse O2Oct=1 O2Level=.65 LWave=tri LRate=2.6 LPwm=.7 SubLevel=.35 Cutoff=5200 FEnv=0 FAtt=60 FDec=400 FSus=1 PEnv=-7 O2Semi=0 ASus=1 ARel=260 ChMix=.7 RvMix=.2"),
("Filter House Chord","O1Detune=.28 O1Mix=.7 O2Wave=saw O2Semi=7 O2Level=.35 FType=l24 Cutoff=750 Reso=.35 FDrive=.4 FEnv=.25 FDec=350 FSus=.2 ADec=500 ASus=.5 ARel=160 PhMix=.45 PhRate=.2 DistMix=.2"),
("Swirl Keys","O1Wave=tri O1Detune=.2 O1Mix=.5 O2Wave=sine O2Oct=3 O2Level=.25 Cutoff=3500 FEnv=.15 ADec=1400 ASus=.35 ARel=450 PhMix=.8 PhRate=.22 PhFeed=.55 RvMix=.24"),
("Club Organ","O1Wave=drawn WAVE=1 O1Detune=.06 O1Mix=.3 O1Width=.4 FType=p12 Cutoff=4200 FEnv=.12 FDec=80 FSus=.1 PEnv=2 ADec=700 ASus=.55 ARel=110 ChMix=.3 RvMix=.14"),
("Electro Comp","O1Wave=square O1Detune=.18 O1Mix=.5 O2Wave=saw O2Oct=1 O2Level=.4 FType=glp Cutoff=650 Reso=.45 FDrive=.35 FEnv=.35 FDec=240 FSus=.1 ADec=420 ASus=.4 ARel=120 DistMix=.3 ChMix=.3"),
("French Touch","O1Detune=.3 O1Mix=.75 O2Wave=pulse O2Level=.3 FType=pbp Cutoff=1400 Reso=.4 FDrive=.4 FEnv=.15 FDec=300 LWave=sine LRate=.3 LFilter=.16 ASus=.8 ARel=140 DistMix=.35 PhMix=.5 PhRate=.35"),
("Hyper Saw Chord","O1Detune=.6 O1Mix=.95 O1Width=1 O2Wave=saw O2Oct=3 O2Level=.35 Cutoff=12000 FEnv=0 HiPass=180 ADec=900 ASus=.75 ARel=200 DistMix=.3 DistDrive=.3 RvMix=.22 RvDecay=1.8"),
("Vowel Machine","O1Wave=drawn WAVE=2 O1Detune=.22 O1Mix=.6 IMP=3 MMode=1 MAmount=.5 FType=sbp Cutoff=950 Reso=.5 FEnv=.18 FAtt=120 FDec=500 FSus=.4 LFilter=.1 LRate=.8 ASus=.9 ARel=200 ChMix=.5 DistMix=.25"),
("Muted Brass Morph","O1Detune=.22 O1Mix=.6 O2Wave=saw O2Level=.3 Cutoff=7000 FEnv=0 AAtt=12 ASus=.9 ARel=200 ChMix=.3 RvMix=.2 IMP=4 MMode=1 MAmount=.7 MSpeed=1.2"),
],[
("Chord Gate","O1Detune=.42 O1Mix=.85 O1Width=.9 O2Wave=saw O2Oct=3 O2Level=.25 Cutoff=6500 FEnv=.1 ASus=1 ARel=60 HiPass=140 DlMix=.25 RvMix=.3 SeqGate=55","0! 0 . 0! . 0 0! . 0! . 0 0! . 0 0! 0"),
("Piano House Rhythm","O1Wave=drawn WAVE=4 O1Detune=.1 O1Mix=.4 O1Width=.5 Cutoff=5000 FEnv=.2 FDec=160 FSus=.1 ADec=420 ASus=.2 ARel=120 ChMix=.25 RvMix=.2 SeqGate=70","0! . . 0! . . 0 . 0! . 0 . . 0! . ."),
("Rave Pattern","O1Detune=.5 O1Mix=.9 O2Wave=saw O2Semi=7 O2Level=.4 FType=p24 Cutoff=1600 Reso=.3 FEnv=.3 FDec=150 FSus=0 ASus=.7 ARel=70 DistMix=.45 RvMix=.25 SeqGate=50","0! . 0 . 3! . 0 . 0 5! . 3 . 0! . -2"),
("Detroit Parallel","O1Wave=square O1Detune=.2 O1Mix=.5 O2Wave=saw O2Semi=3 O2Level=.35 FType=l24 Cutoff=900 Reso=.3 FEnv=.28 FDec=200 FSus=0 ASus=.6 ARel=120 DlMix=.35 DlFeed=.5 RvMix=.25 SeqGate=45 SeqSwing=12","0! . . 0 . . 0! . . 5 . . 3! . . ."),
("Minimal Blips","O1Level=0 O2Wave=sine O2Oct=3 O2Level=.9 Cutoff=4000 FEnv=0 FDec=30 FSus=0 PEnv=9 ADec=70 ASus=0 ARel=50 DlMix=.35 DlTime=3 DlFeed=.5 RvMix=.15 SeqGate=40 SeqSwing=16","0! . 12 . . 7- . . 0 . . 15! . 12- . ."),
("Trance Organ Run","O1Wave=drawn WAVE=1 O1Detune=.12 O1Mix=.5 O2Wave=saw O2Level=.25 Cutoff=3200 Reso=.2 FEnv=.2 FDec=120 FSus=0 ASus=.6 ARel=80 DlMix=.3 RvMix=.25 SeqGate=50","0! 7 12 7 15! 12 7 12 0! 7 12 7 14! 10 7 10"),
("Gong Stabs","O1Detune=.4 O1Mix=.8 O2Wave=pulse O2Level=.35 Cutoff=9000 FEnv=0 ADec=400 ASus=.5 ARel=140 RvMix=.3 DlMix=.2 IMP=10 MMode=1 MAmount=.85 MSpeed=3 SeqGate=60","0! . . 0 . . 3! . . 0 . 5! . . 3 ."),
]),
("Lead",[
("Stadium Lead","O1Detune=.42 O1Mix=.85 O1Width=.9 O2Wave=saw O2Oct=3 O2Level=.35 Cutoff=9000 Reso=.12 FEnv=.1 HiPass=120 ARel=320 DlMix=.22 DlFeed=.42 RvMix=.28 RvDecay=3.2"),
("Future Rave","O1Detune=.5 O1Mix=.9 O1Width=.8 O2Wave=saw O2Oct=1 O2Level=.45 FType=l24 Cutoff=3200 Reso=.25 FDrive=.55 FEnv=.2 FDec=400 FSus=.5 HiPass=90 DistMix=.5 DistDrive=.45 RvMix=.3 DlMix=.18 ARel=240"),
("Hard Screech","O1Wave=square O1Detune=.1 O1Mix=.3 O1Width=.3 O2Wave=saw O2Level=.5 FType=glp Cutoff=1600 Reso=.8 FDrive=.6 FEnv=.25 FAtt=30 FDec=260 FSus=.3 PEnv=2 DistMix=.7 DistDrive=.6 HiPass=200 RvMix=.2 ARel=120"),
("Euro Anthem","O1Detune=.35 O1Mix=.7 O2Wave=pulse O2Oct=3 O2PW=30 O2Level=.45 Cutoff=7000 FEnv=.12 ADec=700 ASus=.7 ARel=220 HiPass=150 DlMix=.3 DlTime=3 RvMix=.22 Glide=25"),
("Whistle Glide","O1Level=0 O2Wave=sine O2Oct=3 O2Level=.9 Cutoff=8000 FEnv=0 Glide=110 LRate=5.5 LPitch=14 AAtt=12 ASus=1 ARel=180 NoiseLevel=.02 DlMix=.28 RvMix=.35"),
("Square Hero","O1Wave=square O1Detune=.16 O1Mix=.45 O1Width=.5 O2Wave=pulse O2Level=.5 O2PW=25 FType=l12 Cutoff=3800 Reso=.2 FDrive=.35 Glide=60 LRate=5.8 LPitch=8 ASus=.95 ARel=200 DlMix=.3 RvMix=.2"),
("Big Room Saw","O1Detune=.28 O1Mix=.7 O1Width=.6 O2Wave=saw O2Oct=1 O2Level=.6 SubLevel=.25 Cutoff=5200 Reso=.18 FDrive=.3 FEnv=.15 DistMix=.35 HiPass=70 RvMix=.35 RvSize=.8 ADec=500 ASus=.8 ARel=160"),
("Sync Style","O1Wave=drawn WAVE=5 O1Detune=.08 O1Mix=.3 O1Width=.3 FType=p12 Cutoff=3400 Reso=.3 FEnv=.28 FDec=600 FSus=.3 FDrive=.4 DistMix=.3 DlMix=.22 RvMix=.15 ARel=160 Glide=30"),
("Afterhours Solo","O1Detune=.1 O1Mix=.25 O1Width=.2 O2Wave=tri O2Level=.5 FType=l24 Cutoff=1500 Reso=.3 FDrive=.4 FEnv=.2 FDec=700 FSus=.4 Glide=80 LRate=5 LPitch=9 ASus=.95 ARel=240 DlMix=.35 DlFeed=.5 RvMix=.3"),
("Happy Hardcore","O1Detune=.7 O1Mix=1 O1Width=1 O2Wave=saw O2Oct=3 O2Level=.4 Cutoff=14000 FEnv=0 HiPass=220 ADec=420 ASus=.6 ARel=180 DistMix=.25 DlMix=.2 RvMix=.25 RvDecay=1.6"),
("Hand Wah Lead","O1Detune=.3 O1Mix=.7 O1Width=.6 O2Wave=pulse O2Level=.3 Cutoff=12000 FEnv=0 Glide=40 ASus=1 ARel=180 DlMix=.28 RvMix=.2 IMP=3 MMode=2 MAmount=.8 MSpeed=1.3"),
],[
("Uplift Arp","O1Detune=.4 O1Mix=.85 O1Width=.9 O2Wave=saw O2Oct=3 O2Level=.3 Cutoff=5200 Reso=.2 FEnv=.2 FDec=180 FSus=.1 ASus=.7 ARel=110 HiPass=150 DlMix=.35 DlFeed=.5 RvMix=.35 SeqGate=60","0! 12 7 12 3! 12 7 12 0! 15 7 15 5! 14 7 10"),
("Euro Riff","O1Detune=.32 O1Mix=.7 O2Wave=pulse O2Oct=3 O2PW=30 O2Level=.4 Cutoff=7000 FEnv=.15 FDec=200 ASus=.75 ARel=90 HiPass=150 DlMix=.28 RvMix=.2 SeqGate=65","0! . 0 3 . 0 7! . 5 . 3 5! . 3 -2 ."),
("Hard Runner","O1Wave=square O1Detune=.1 O1Mix=.3 O2Wave=saw O2Level=.5 FType=glp Cutoff=1500 Reso=.7 FDrive=.6 FEnv=.28 FDec=130 FSus=.1 DistMix=.7 DistDrive=.55 HiPass=180 ASus=.8 ARel=40 RvMix=.15 SeqGate=50 SeqRate=4 SeqSteps=12","0! 0 0 12! 0 0 3! 0 0 10! 7 3"),
("Peak Time Pulse","O1Detune=.45 O1Mix=.85 O2Wave=saw O2Oct=1 O2Level=.4 FType=l24 Cutoff=1400 Reso=.4 FDrive=.5 FEnv=.3 FDec=140 FSus=.05 ASus=.7 ARel=70 DistMix=.4 DlMix=.3 RvMix=.3 SeqGate=55","0! 0- 0 0! 0- 0 0! 0- 0 0! 0- 0 1! 0- 1 0"),
("Glide Hook","O1Wave=square O1Detune=.14 O1Mix=.4 O2Wave=saw O2Level=.35 FType=l12 Cutoff=3000 Reso=.25 FEnv=.15 ASus=.95 ARel=120 DlMix=.32 RvMix=.25 SeqRate=1 SeqGate=80","0! 12~ . 10 7~ . 5! 7~ 0 . 3! 5~ 7~ . -2 ."),
("Chip Champion","O1Wave=square O1Detune=0 O1Mix=0 O1Width=0 O2Wave=pulse O2PW=25 O2Oct=3 O2Level=.35 Cutoff=12000 FEnv=0 Drift=0 ASus=.8 ARel=40 DlMix=.2 SeqRate=5 SeqGate=90 SeqSteps=12","0! 7 12 0 7 12 3! 7 15 3 7 15"),
("Siren Hook","O1Detune=.4 O1Mix=.8 O2Wave=saw O2Oct=3 O2Level=.3 Cutoff=12000 FEnv=0 ASus=.9 ARel=90 DlMix=.3 RvMix=.28 IMP=15 MMode=2 MAmount=.7 MSpeed=1.6 SeqGate=60","0! 0 7 . 10! 7 . 5 0! 0 7 . 12! 10 7 ."),
]),
("Pad",[
("Summer 1984","O1Wave=square O1Detune=.25 O1Mix=.6 O1Level=.6 O2Wave=saw O2Oct=3 O2Level=.35 Cutoff=1300 Reso=.1 FEnv=.16 FAtt=900 FSus=.6 AAtt=550 ARel=1500 LFilter=.05 LRate=.25 Drift=.5 ChMix=.7 ChDepth=.6 RvMix=.4 RvDecay=5"),
("Hollow PWM Strings","O1Level=.25 O1Detune=.3 O2Wave=pulse O2Level=.75 LWave=tri LRate=.6 LPwm=.65 Cutoff=3800 Reso=.08 FEnv=0 HiPass=180 AAtt=160 ARel=700 ChMix=.8 ChRate=.45 RvMix=.28"),
("Glass Horizon","O1Oct=3 O1Detune=.3 O1Level=.5 O2Wave=tri O2Level=.45 FType=notch Cutoff=1800 Reso=.3 LFilter=.25 LRate=.12 FEnv=0 AAtt=900 ARel=2600 HiPass=250 PhMix=.4 PhRate=.08 DlMix=.3 DlFeed=.55 RvMix=.5 RvDecay=8 RvSize=.9"),
("Sunrise Trance","O1Detune=.45 O1Mix=.9 O1Width=1 O2Wave=saw O2Oct=1 O2Level=.3 Cutoff=2600 Reso=.1 FEnv=.15 FAtt=1200 FSus=.8 AAtt=420 ARel=1400 HiPass=130 ChMix=.35 RvMix=.45 RvDecay=5 RvSize=.8"),
("Deep House Haze","O1Detune=.2 O1Mix=.6 O2Wave=tri O2Level=.5 FType=l24 Cutoff=700 Reso=.15 FEnv=.1 FAtt=300 FSus=.7 AAtt=120 ARel=900 LFilter=.06 LRate=.2 Drift=.6 ChMix=.6 RvMix=.35 NoiseLevel=.03"),
("Choir Circuit","O1Wave=drawn WAVE=2 O1Detune=.3 O1Mix=.8 O1Width=1 FType=p12 Cutoff=2200 FEnv=0 LRate=4.6 LPitch=5 AAtt=350 ARel=1100 HiPass=160 ChMix=.7 RvMix=.45 RvDecay=4.5"),
("Dark Drone","O1Oct=1 O1Detune=.5 O1Mix=.7 O2Wave=pulse O2Oct=1 O2Semi=7 O2Level=.35 SubLevel=.4 FType=l24 Cutoff=420 Reso=.35 FDrive=.4 FEnv=.12 FAtt=2500 FSus=1 LFilter=.12 LRate=.09 AAtt=800 ARel=2200 PhMix=.5 PhRate=.06 RvMix=.4 RvDecay=7"),
("Melodic Techno Veil","O1Detune=.35 O1Mix=.8 O2Wave=saw O2Semi=-12 O2Level=.35 FType=l24 Cutoff=900 Reso=.3 FEnv=.2 FAtt=1800 FSus=.7 LWave=sine LRate=.11 LFilter=.14 AAtt=600 ARel=1800 HiPass=90 DlMix=.25 RvMix=.45 RvDecay=6"),
("Frozen Lake","O1Wave=tri O1Oct=3 O1Detune=.4 O1Mix=.8 O2Wave=sine O2Oct=4 O2Level=.2 Cutoff=5000 FEnv=0 AAtt=1200 ARel=3500 HiPass=300 PhMix=.35 PhRate=.05 DlMix=.35 DlTime=6 DlFeed=.6 RvMix=.6 RvDecay=10 RvSize=1"),
("Warm Analogue","O1Detune=.15 O1Mix=.45 O1Width=.6 O2Wave=saw O2Fine=8 O2Level=.5 Cutoff=1100 Reso=.08 FEnv=.12 FAtt=500 FSus=.6 AAtt=260 ARel=900 Drift=.7 ChMix=.5 RvMix=.25"),
("Wine Glass Morph","O1Detune=.4 O1Mix=.85 O1Width=1 Cutoff=12000 FEnv=0 AAtt=700 ARel=2200 ChMix=.4 RvMix=.5 RvDecay=7 IMP=9 MMode=2 MAmount=.6 MSpeed=.4 MSmooth=90"),
],[
("Trance Gate","O1Detune=.45 O1Mix=.9 O1Width=1 O2Wave=saw O2Oct=1 O2Level=.3 Cutoff=4500 FEnv=0 AAtt=3 ASus=1 ARel=70 HiPass=130 DlMix=.25 RvMix=.4 RvDecay=4 SeqGate=60","0! 0 0! . 0 0! . 0 0! . 0 0! 0 . 0! 0"),
("Slow Tide","O1Detune=.3 O1Mix=.8 O2Wave=tri O2Level=.4 Cutoff=1400 FEnv=.25 FAtt=400 FDec=700 FSus=.4 AAtt=250 ARel=700 ChMix=.5 RvMix=.5 RvDecay=6 SeqRate=0 SeqSteps=8 SeqGate=95","0 . 7 . 5 . 3 ."),
("Breathing Chords","O1Detune=.4 O1Mix=.85 O1Width=1 Cutoff=2600 FEnv=.15 FAtt=120 FDec=300 FSus=.7 AAtt=110 ASus=1 ARel=60 HiPass=120 RvMix=.3 SeqRate=0 SeqSteps=1 SeqGate=88","0"),
("Northern Pulse","O1Wave=tri O1Oct=3 O1Detune=.3 O2Wave=saw O2Level=.3 FType=l24 Cutoff=1100 Reso=.3 FEnv=.25 FDec=260 FSus=.1 AAtt=12 ASus=.7 ARel=400 DlMix=.4 DlTime=3 DlFeed=.6 RvMix=.5 RvDecay=7 SeqGate=50","0! . 0- . 7 . 0- . 0! . 0- 10 . 7- . ."),
("Glitter Field","O1Wave=drawn WAVE=4 O1Oct=3 O1Detune=.2 O1Mix=.6 Cutoff=6000 FEnv=0 ADec=300 ASus=.2 ARel=900 HiPass=300 DlMix=.45 DlTime=4 DlFeed=.6 RvMix=.6 RvDecay=8 SeqRate=4 SeqGate=40","0 12- 7 19- 12 7- 24 . 15 7- 12 . 19 12- 7 ."),
("Sidechain Wash","O1Detune=.5 O1Mix=.95 O1Width=1 O2Wave=saw O2Oct=3 O2Level=.2 Cutoff=3800 FEnv=0 AAtt=90 ASus=1 ARel=40 HiPass=140 RvMix=.35 SeqRate=1 SeqSteps=2 SeqGate=92",". 0!"),
("Bowed Motion","O1Detune=.35 O1Mix=.8 O1Width=1 O2Wave=saw O2Level=.3 Cutoff=8000 FEnv=0 AAtt=40 ASus=1 ARel=300 RvMix=.45 RvDecay=5 DlMix=.2 IMP=8 MMode=2 MAmount=.8 MSpeed=.6 MSmooth=30 SeqRate=1 SeqGate=85","0! . 0 0 . 0 . 0 0! . 0 0 . 0 0 ."),
]),
("Plucks",[
("Trance Pluck","O1Detune=.38 O1Mix=.8 O2Wave=pulse O2Oct=3 O2Level=.3 Cutoff=420 Reso=.3 FEnv=.58 FDec=260 FSus=0 FRel=200 ADec=700 ASus=0 ARel=260 HiPass=90 DlMix=.32 DlFeed=.5 RvMix=.3"),
("Melodic Techno","O1Detune=.12 O1Mix=.4 O1Width=.4 O2Wave=pulse O2Level=.4 FType=l24 Cutoff=360 Reso=.45 FDrive=.35 FEnv=.45 FDec=220 FSus=0 ADec=500 ASus=0 ARel=240 DlMix=.4 DlFeed=.55 RvMix=.35 RvDecay=4"),
("Afro Marimba","O1Level=0 O2Wave=drawn WAVE=6 O2Level=.9 Cutoff=2600 FEnv=.15 FDec=60 FSus=0 PEnv=1 ADec=320 ASus=0 ARel=220 DlMix=.22 RvMix=.22 RvDecay=1.6"),
("Tropical Flute Pluck","O1Level=0 O2Wave=tri O2Oct=3 O2Level=.9 NoiseLevel=.06 Cutoff=2400 FEnv=.2 FDec=90 FSus=.1 ADec=280 ASus=.08 ARel=180 DlMix=.25 RvMix=.3"),
("Bell Digital","O1Level=0 O2Wave=drawn WAVE=4 O2Oct=3 O2Level=.9 Cutoff=9000 FEnv=0 ADec=1100 ASus=0 ARel=900 HiPass=200 ChMix=.35 DlMix=.25 RvMix=.35"),
("Muted Guitar Synth","O1Detune=.05 O1Mix=.15 O1Width=.1 FType=l12 Cutoff=1100 Reso=.25 FEnv=.35 FDec=90 FSus=0 ADec=180 ASus=0 ARel=90 ChMix=.4 DlMix=.2 RvMix=.12"),
("Big Saw Pluck","O1Detune=.5 O1Mix=.95 O1Width=1 O2Wave=saw O2Oct=1 O2Level=.35 Cutoff=900 Reso=.15 FEnv=.5 FDec=340 FSus=0 ADec=600 ASus=0 ARel=300 HiPass=80 RvMix=.35 DlMix=.2"),
("Deep Chord Pluck","O1Wave=square O1Detune=.18 O1Mix=.5 O2Wave=saw O2Level=.3 FType=l12 Cutoff=520 Reso=.3 FEnv=.4 FDec=160 FSus=0 ADec=300 ASus=0 ARel=200 DlMix=.4 DlTime=3 DlFeed=.6 RvMix=.35"),
("Zap","O1Level=.5 O1Detune=0 O1Mix=0 O2Wave=sine O2Level=.7 FType=glp Cutoff=1200 Reso=.6 FEnv=.4 FDec=60 FSus=0 PEnv=24 ADec=160 ASus=0 ARel=100 DistMix=.3 DlMix=.2"),
("Koto Wire","O1Wave=drawn WAVE=5 O1Detune=.04 O1Mix=.2 O1Width=.3 FType=slp Cutoff=1500 Reso=.35 FEnv=.3 FDec=120 FSus=0 ADec=650 ASus=0 ARel=350 DlMix=.18 RvMix=.25"),
("Thumb Piano Morph","O1Detune=.15 O1Mix=.5 O2Wave=tri O2Level=.4 Cutoff=9000 FEnv=0 ADec=420 ASus=0 ARel=260 DlMix=.22 RvMix=.22 IMP=11 MMode=1 MAmount=.9 MSpeed=1.4"),
],[
("Melodic Run","O1Detune=.12 O1Mix=.4 O1Width=.4 O2Wave=pulse O2Level=.4 FType=l24 Cutoff=420 Reso=.4 FDrive=.35 FEnv=.42 FDec=170 FSus=0 ADec=350 ASus=0 ARel=180 DlMix=.4 DlFeed=.55 RvMix=.35 SeqGate=60","0! 7 12 3 . 7! 10 . 0! 7 15 12 . 10! 7 3"),
("Trance Arp","O1Detune=.38 O1Mix=.8 O2Wave=pulse O2Oct=3 O2Level=.3 Cutoff=500 Reso=.3 FEnv=.52 FDec=150 FSus=0 ADec=350 ASus=0 ARel=160 HiPass=100 DlMix=.35 DlFeed=.5 RvMix=.3 SeqGate=70","0! 3 7 12 3! 7 12 15 7! 12 15 19 12! 7 3 7"),
("Afro Pattern","O1Level=0 O2Wave=drawn WAVE=6 O2Level=.9 Cutoff=2800 FEnv=.15 FDec=60 FSus=0 PEnv=1 ADec=280 ASus=0 ARel=180 DlMix=.25 RvMix=.22 SeqSwing=18 SeqGate=70","0! . 7 . . 10! . 7 . 12 . . 5! . 3 ."),
("Tropical Bounce","O1Level=0 O2Wave=tri O2Oct=3 O2Level=.9 NoiseLevel=.05 Cutoff=2600 FEnv=.2 FDec=80 FSus=.1 ADec=240 ASus=.05 ARel=150 DlMix=.28 RvMix=.28 SeqGate=60","0! . . 4 . . 7! . . 12 . 7 . 4! . ."),
("Night Bus Echo","O1Wave=square O1Detune=.15 O1Mix=.5 O2Wave=saw O2Level=.3 FType=l24 Cutoff=420 Reso=.35 FEnv=.34 FDec=140 FSus=0 ADec=240 ASus=0 ARel=160 DlMix=.5 DlFeed=.65 DlTime=3 RvMix=.4 SeqGate=50","0! . . . . . 3 . . 7! . . . . . ."),
("Bell Cascade","O1Level=0 O2Wave=drawn WAVE=4 O2Oct=3 O2Level=.9 Cutoff=8000 FEnv=0 ADec=500 ASus=0 ARel=500 HiPass=220 DlMix=.35 DlTime=4 RvMix=.45 RvDecay=5 SeqRate=4 SeqSteps=12 SeqGate=70","24! 19 15 12 7 3 22! 17 15 10 7 5"),
("Wood Bar Run","O1Detune=.1 O1Mix=.35 O2Wave=pulse O2Level=.3 Cutoff=9000 FEnv=0 ADec=220 ASus=0 ARel=160 DlMix=.32 DlFeed=.5 RvMix=.25 IMP=13 MMode=1 MAmount=.9 MSpeed=1 SeqGate=70","0! 7 . 12 10 . 7! . 3 7 . 15! 12 . 10 7"),
])]
import re,sys
def merge(a,b):
  d={}
  for kv in (a+' '+b).split(): k,v=kv.split('='); d[k]=v
  return ' '.join('%s=%s'%x for x in d.items())
known={e[0]:(e[1]+(' SeqOn=1' if 0 else '')) for c,a,b in cats for e in a+b}
known['Zither Run Base']='O1Detune=.1 O1Mix=.3 O2Wave=tri O2Level=.3 Cutoff=8000 FEnv=0 ADec=900 ASus=0 ARel=500 DlMix=.15 RvMix=.25 IMP=12 MMode=1 MAmount=.9 MSpeed=1 PEnv=-1 FDec=250'
cur=None; seq=0
for l in open('/tmp/more.txt'):
  l=l.rstrip('\n')
  if not l: continue
  if l[0]=='#': cur=[x for x in cats if x[0]==l[1:]][0]; seq=0; continue
  if l=='==': seq=1; continue
  f=l.split('|'); p=merge(known[f[1]],f[2]); known[f[0]]=p
  for T in (MONO,VEL,SYNC):
    if f[1] in T and f[0] not in T: T[f[0]]=T[f[1]]
  (cur[2] if seq else cur[1]).append((f[0],p)+((f[3],) if seq else ()))
MIX={'Synth':100,'Lead':140,'Pad':130,'Plucks':110}
out=[];L2={'sine':0,'tri':1,'saw':2,'square':3,'random':4}; n=0
trim={}
try: trim=dict((l.rsplit('|',1)[0],float(l.rsplit('|',1)[1])) for l in open('/tmp/trim.txt') if '|' in l)
except OSError: pass
for ci,(c,a,b) in enumerate(cats):
  for seq,lst in((0,a),(1,b)):
    for e in lst:
      w=0;im=0;items=[]
      ext=[]
      if c=='Bass': ext+=['BassMono=1']
      if e[0] in MONO: ext+=['VMode=%d'%MONO[e[0]]]
      if e[0] in VEL: ext+=['VelFilter=%s'%VEL[e[0]]]
      if e[0] in SYNC: ext+=['LSync=%d'%SYNC[e[0]]]
      P=dict(kv.split('=') for kv in e[1].split())
      ext=[x for x in ext if x.split('=')[0] not in P]
      if c in MIX and 'HiPass' not in P and P.get('O1Oct')!='1': ext.append('HiPass=%d'%MIX[c])
      P.pop('SeqOn',None)
      for kv in ['%s=%s'%x for x in P.items()]+ext:
        k,v=kv.split('=')
        if k=='WAVE': w=v;continue
        if k=='IMP': im=v;continue
        m={'O1Wave':S1,'O2Wave':W,'FType':F,'LWave':L2}.get(k); v=str(m.get(v,v)) if m else v
        items.append('{%s, %s}'%(k, v+('f' if '.' in v else '')))
      pat=e[2] if seq else ''
      if seq: n_=len(pat.split()); assert 1<=n_<=16,e[0]; items=[x for x in items if not x.startswith('{SeqSteps')]; items+=['{SeqSteps, %d}'%n_] if n_<16 else []; items.append('{SeqOn, 1}')
      out.append('    {%d, %d, "%s", {%s}, "%s", %s, %s, %.1ff},'%(ci,seq,e[0],', '.join(items),pat,w,im,trim.get(e[0],0))); n+=1
names=re.findall(r'\{\d, \d, "([^"]+)"','\n'.join(out)); assert len(set(names))==n, [x for x in names if names.count(x)>1]; assert max(map(len,names))<31
open('/home/claude/supersaw/engine/Presets.h','w').write('''// Factory sounds: changes from the default patch, in real units, plus an optional
// sequencer pattern and drawn wave. The patterns are original.
#pragma once
#include <initializer_list>
#include <utility>
#include "Voice.h"

namespace engine {
inline const char* const kCategories[] = {"Bass", "Synth", "Lead", "Pad", "Plucks"};

struct Preset {
    int category; bool sequence; const char* name;
    std::initializer_list<std::pair<int, float>> set;
    const char* pattern; // 16 steps: semitones, "." rest, "!" accent, "-" soft, "~" slide into
    int wave;            // 0 = leaves the drawn waves alone
    int morph;           // built-in imprint + 1, 0 = leaves it alone
    float trimDb;        // loudness match, measured
};

inline const Preset kPresets[] = {
    {1, 0, "Init", {}, "", 0, 0, 0},
'''+'\n'.join(out)+'''
};
inline constexpr int kNumPresets = sizeof(kPresets) / sizeof(kPresets[0]);

inline void parsePattern(const char* s, Step (&steps)[kSeqSteps]) {
    for (Step& x : steps) x = Step{};
    for (int i = 0; i < kSeqSteps && *s; ++i) {
        while (*s == ' ') ++s;
        if (!*s) break;
        Step x;
        if (*s == '.') { x.on = false; ++s; }
        else { char* end; x.semi = (int)std::strtol(s, &end, 10); s = end; }
        for (; *s && *s != ' '; ++s) { if (*s == '!') x.vel = 1; else if (*s == '-') x.vel = .5f; else if (*s == '~') x.slide = true; }
        steps[i] = x;
    }
}

inline Wave presetWave(int id) {
    // amplitudes of the first harmonics
    static const float h[11][16] = {{0},
        {1, .8f, .5f, .35f, 0, .3f, 0, .22f},                                        // organ
        {.5f, .7f, 1, .8f, .35f, .2f, .12f, .1f, .2f, .3f, .22f, .1f, .05f},          // vowel
        {1, .1f, .6f, .05f, .5f, .05f, .35f, .05f, .22f, 0, .12f},                    // digital bass
        {1, .12f, .05f, .5f, .04f, 0, .3f, 0, 0, .16f, 0, 0, 0, .08f},                // bell
        {.7f, .5f, .6f, .9f, 1, .8f, .5f, .3f, .25f, .3f, .28f, .2f, .12f, .1f, .08f, .06f}, // sync
        {1, 0, .06f, .35f, 0, 0, 0, 0, 0, .1f},                                      // marimba
        {1, .05f, .45f, .04f, .3f, .03f, .14f, 0, .09f, 0, .05f},                      // reed
        {1, 0, 0, 0, .28f, 0, 0, 0, .16f, 0, 0, 0, 0, .1f},                           // glass
        {.6f, 1, .5f, .16f, .06f, .05f, .12f, .16f, .08f, .03f},                      // oh
        {.8f, .2f, .9f, .1f, .3f, .7f, .1f, .6f, .2f, .5f, .1f, .5f, .3f, .2f, .4f, .3f}}; // harsh
    Wave w; float peak = 1e-6f;
    for (int i = 0; i < kPoints; ++i) { float x = 0; for (int k = 0; k < 16; ++k) x += h[id][k] * std::sin(6.2831853f * (k + 1) * (i + .5f) / kPoints); w[i] = x; peak = std::max(peak, std::fabs(x)); }
    for (float& x : w) x /= peak;
    return w;
}

template <class F> void applyPreset(int index, F&& set) {
    float v[NumParams];
    for (int i = 0; i < NumParams; ++i) v[i] = defaultNorm(i);
    for (auto& kv : kPresets[index].set) v[kv.first] = toNorm(kv.first, kv.second);
    v[Volume] = toNorm(Volume, kPresets[index].trimDb);
    for (int i = 0; i < NumParams; ++i) set(i, v[i]);
}
} // namespace engine
'''); print(n,'presets')
