import sys, os; sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); from recipe import *
VOL = {}
def sound(n, *p, **k): row(n, *p, **{**k, 'Volume': VOL.get(n, 0)})
if __name__ == '__main__':
    print('# solo')
    sound('Torn Undertow', SOLO, bands(.45), O1Wave=0, O1Voices=2, O1Detune=.2, O1Mix=.9, O1Width=.55, O1Level=.6, O2Wave=0, O2Fine=-13, O2Level=.5, O2Voices=2, O2Detune=.1, O2Width=.5, O3Wave=0, O3Oct=3, O3Fine=7, O3Level=.35, AAtt=5, FType=4, Cutoff=2700, Reso=.15, FEnv=.05, VelFilter=.45, L2To=4, L2Amt=.35, L2Wave=0, L2Sync=12, PhMix=.5, PhRate=.11, PhDepth=.8, PhFeed=.55, DistType=4, DistDrive=.75, DistMix=.62, E2F=2400, E2G=7, E2Q=.45)
    N = dict(O1Wave=5, O1Table=3, O1Pos=.5, O1Level=.8, O1Voices=2, O1Detune=.07, O1Mix=.5, O1Width=.5, Cutoff=2000, FEnv=.25, FAtt=0, FDec=200, FSus=.3, VelFilter=.5)
    sound('Chainmail Jaw', SOLO, N, bands(.5), FType=14, Reso=.4, O1PosEnv=.3, L2To=4, L2Amt=.42, L2Wave=1, L2Sync=8, L3To=28, L3Amt=.5, L3To2=19, L3Amt2=.4, L3Wave=0, L3Sync=6, PhMix=.4, PhRate=.5, PhDepth=.7, PhFeed=.5, DistType=5, DistDrive=.5, DistMix=.5, E2F=3600, E2G=3, E2Q=.6)
    sound('Ratchet Walk', SOLO, bands(.45), O1Wave=5, O1Table=10, O1Pos=.75, O1Level=.8, O2Wave=3, O2Level=.4, FType=1, Cutoff=2700, Reso=.15, FEnv=.3, FDec=110, FSus=.3, VelFilter=.5, L2To=28, L2Amt=-.45, L2Wave=2, L2Sync=8, DistType=13, DistDrive=.5, DistMix=.5, E2F=3500, E2G=3, E2Q=.6)
    sound('Harbor Giant', SOLO, bands(.45), O1Wave=0, O1Voices=3, O1Detune=.1, O1Mix=.7, O1Width=.5, O1Level=.7, O2Wave=1, O2PW=35, O2Level=.5, O3Wave=6, O3Table=3, O3Pos=.6, O3Oct=3, O3Level=.2, AAtt=10, PEnv=-3, Glide=90, FType=4, Cutoff=1250, Reso=.3, FAtt=140, FEnv=.35, FDec=1200, FSus=.6, VelFilter=.4, DistType=14, DistDrive=.6, DistMix=.45, E2F=3000, E2G=2, E2Q=.6, RvMix=.12, RvDecay=1.4)
    sound('Steel Shutter', SOLO, bands(.45), O1Wave=5, O1Table=3, O1Pos=.7, O1PosEnv=-.4, O1Level=.8, O1Voices=3, O1Detune=.14, O1Mix=.6, O1Width=.8, O2Wave=5, O2Level=.5, FType=12, Cutoff=2300, Reso=.2, FEnv=.3, FAtt=0, FDec=130, FSus=.05, ADec=230, ASus=.2, ARel=110, VelFilter=.5, DistType=1, DistDrive=.4, DistMix=.4, E2F=3500, E2G=3, E2Q=.6, NoiseKind=7, NoiseLevel=.15, NoiseHit=1, RvMix=.1)
    sound('Hands Above', SOLO, bands(.4), O1Detune=.2, O1Mix=.7, O1Width=.85, O1Level=.7, O2Wave=5, O2Level=.5, O3Wave=0, O3Oct=3, O3Voices=3, O3Detune=.15, O3Level=.35, O3Width=1, FAtt=0, FEnv=.25, FDec=250, FSus=.45, RvMix=.12, O1Wave=5, O1Table=3, O1Pos=.5, O1Voices=4, FType=14, Cutoff=3000, Reso=.1, VelFilter=.4, DistType=0, DistDrive=.5, DistMix=.4, E2F=4000, E2G=4, E2Q=.6, HiPass=85)
    print('# subs')
    sound('Pocket Speaker Sub', SUB, DistType=4, DistDrive=.6, DistMix=.6, Cutoff=900)
    sound('Heel Drop Sub', SUB, PEnv=12, FDec=40, FSus=0, DistType=3, DistDrive=.45, DistMix=.4, ADec=900, ASus=.6, ARel=140, NoiseKind=7, NoiseLevel=.2, NoiseHit=1, Cutoff=1400)
