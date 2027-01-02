"""Shared words for the drum and bass drafts: each designer's script imports them and prints a changes file."""
SOLO = dict(Kind=0, Volume=0, VMode=2, Glide=30, AAtt=0, ADec=900, ASus=1, ARel=90, BassMono=1, VelFilter=.3, HiPass=70, LowEnd=.55, LowNote=0, Drift=.08, RvMix=.06, RvDecay=.9, RvSize=.45, RvDamp=.1, RvAir=.95, DlMix=0, O1Voices=1, O1Mix=0, O1Detune=0)
SUB = dict(Kind=0, Volume=0, VMode=2, Glide=40, AAtt=0, ADec=900, ASus=1, ARel=90, BassMono=1, VelFilter=0, O1Level=0, O2Wave=3, O2Oct=2, O2Level=1, FType=1, Cutoff=900, FEnv=0, FKey=.3, Drift=0, RvMix=0, DlMix=0, LowEnd=0)
def bands(mix, push=6, **k): return {**dict(CMix=mix, CPush=push, COut=-2, CLow=120, CHigh=2200, C1Ratio=3, C1Up=0, C2Ratio=8, C2Att=5, C2Rel=70, C2Up=.5, C2Thr=-22, C3Ratio=8, C3Att=2, C3Rel=50, C3Up=.6, C3Thr=-28), **k}
def row(name, *parts, **k):
    d = {}
    for p in parts: d.update(p)
    d.update(k); print('Init@%s|' % name + '|'.join(f'{a}={b}' for a, b in d.items()))
