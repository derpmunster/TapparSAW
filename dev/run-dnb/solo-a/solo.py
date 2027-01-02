import sys, os; sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); from recipe import *
def sound(n, *p, **k): row(n, *p, **k)
def eq(f, g, q=.6): return dict(E2F=f, E2G=g, E2Q=q)
def dist(t, drive, mix): return dict(DistType=t, DistDrive=drive, DistMix=mix)
def lfo2(to, amt, wave, sync, to2=0, amt2=0): return dict(L2To=to, L2Amt=amt, L2Wave=wave, L2Sync=sync, L2To2=to2, L2Amt2=amt2)
def lfo3(to, amt, wave, sync, to2=0, amt2=0): return dict(L3To=to, L3Amt=amt, L3Wave=wave, L3Sync=sync, L3To2=to2, L3Amt2=amt2)
def phaser(mix, rate, depth=.8, feed=.5): return dict(PhMix=mix, PhRate=rate, PhDepth=depth, PhFeed=feed)
def table(o, t, pos, env=0, **k): return {f'O{o}Wave': 5 if o == 1 else 6, f'O{o}Table': t, f'O{o}Pos': pos, f'O{o}PosEnv': env, **{f'O{o}{a}': b for a, b in k.items()}}
def reeses():
    # four detuned saws that start over, wide and torn
    sound('Ripped Sail', SOLO, table(1, 3, .35, Voices=4, Detune=.24, Mix=.9, Width=.9, Level=.75), bands(.5), dist(7, .45, .45), eq(1800, 2), lfo2(28, .6, 0, 2, 4, .3), phaser(.5, .13, .9, .6), O2Wave=5, O2Fine=-12, O2Level=.5, FType=1, Cutoff=2100, Reso=.2, AAtt=4, VelFilter=.45, EHiCut=10500)
    # the phaser is the sound
    sound('Turning Silo', SOLO, bands(.45), dist(16, .5, .6), eq(2300, 6, .45), phaser(.75, .18, .95, .75), O1Voices=2, O1Detune=.12, O1Mix=.9, O1Width=.3, O1Level=.7, O2Wave=5, O2Fine=7, O2Level=.55, FType=5, HiPass=90, LowEnd=.65, Cutoff=2600, Reso=.1, AAtt=5, **lfo2(4, .35, 1, 2))
    # plain saws, a slow beat, a dark ladder that opens and closes over two bars
    sound('Slow Tideline', SOLO, bands(.35), dist(12, .6, .6), eq(2800, 5, .5), lfo2(4, .36, 0, 2), phaser(.3, .07), O1Level=.7, O2Wave=0, O2Fine=9, O2Level=.7, O3Wave=0, O3Fine=-5, O3Oct=3, O3Level=.18, FType=4, Cutoff=2100, Reso=.12, AAtt=8, VelFilter=.4)
    # the vowel filter at walking pace
    sound('Yawning Quarry', SOLO, bands(.3), dist(6, .4, .5), eq(3300, -3), lfo2(4, .4, 0, 2), O1Voices=3, O1Detune=.18, O1Mix=.9, O1Width=.5, O1Level=.7, O2Wave=0, O2Fine=-9, O2Level=.6, FType=15, Cutoff=900, Reso=.45, AAtt=8)
    # dark saws through a fed-back ladder, with a bowed body from Morph
    sound('Cold Bellows', SOLO, bands(.45), dist(16, .55, .55), eq(3200, 6, .5), lfo2(4, .6, 0, 3), O1Voices=2, O1Detune=.2, O1Mix=.9, O1Width=.5, O1Level=.7, O2Wave=0, O2Fine=-11, O2Level=.6, FType=5, Cutoff=2900, Reso=.3, AAtt=8, Morph=29, MMode=2, MAmount=.35, MSpeed=.5, LowEnd=0.5, FFeed=0.35, RvMix=0)
    # the comb of two saws that move apart, drawn into the wave itself
    sound('Combed Out', SOLO, table(1, 6, .25, Voices=2, Detune=.14, Mix=.9, Width=.5, Level=.75), table(2, 6, .6, Fine=-7, Level=.5), bands(.5), dist(3, .5, .5), eq(2200, 6, .45), lfo2(28, .9, 1, 3), lfo3(4, .35, 0, 2), HiPass=120, LowEnd=0.56, FType=13, Cutoff=3000, Reso=.1, AAtt=6, VelFilter=.4)
    # a notch that wanders through two combed saws: the filter takes away, never closes
    sound('Missing Floorboard', SOLO, phaser(.35, .17, .8, .5), table(1, 6, .5, 0, Voices=2, Detune=.16, Mix=.9, Width=.5, Level=.7), bands(.45), dist(0, .85, .7), eq(2400, 5, .45), lfo2(4, 1, 1, 3), lfo3(28, .6, 1, 3), O1Voices=2, O1Detune=.16, O1Mix=.9, O1Width=0.35, HiPass=115, LowEnd=0.62, O1Level=.7, O2Wave=0, O2Fine=-8, O2Level=.6, FType=10, Cutoff=1000, Reso=0.0, AAtt=6, EHiCut=9000, FDrive=0.1)
def neuros():
    # a mouth in quarter notes: the vowel filter talks, the table tears behind it
    sound('Broken Translator', SOLO, table(1, 3, .55, .25, Voices=2, Detune=.06, Mix=.5, Width=.4, Level=.8), bands(.4), dist(6, .35, .4), eq(3200, -2), lfo2(4, .55, 0, 6), lfo3(28, .5, 1, 2), FType=15, Cutoff=900, Reso=.55, FEnv=.15, FDec=220, FSus=.3, VelFilter=.4)
    # a wobble that speeds up after the first key (LFO 2 pushes the rate of LFO 1)
    sound('Runaway Piston', SOLO, table(1, 3, .5, 0, Level=.7, Voices=2, Detune=.07, Mix=.5, Width=.4), bands(.45), dist(1, .5, .5), eq(2600, 2, .5), lfo2(24, .8, 5, 4), lfo3(28, .5, 0, 3), LFilter=.55, LRate=3, LWave=1, O2Wave=0, O2Level=.4, FType=4, Cutoff=1900, Reso=.35, VelFilter=.5)
    # oscillator sync that yawns in dotted quarters
    sound('Zipper Mouth', SOLO, bands(.5), dist(0, .7, .5), eq(3600, 3), lfo2(27, .6, 0, 5), lfo3(4, .4, 1, 8), O1Level=.2, O2Wave=0, O2Level=.85, CrossMode=1, CrossAmt=.35, CrossEnv=.3, FType=4, Cutoff=2600, Reso=.25, FEnv=.1, FDec=240, FSus=.3, VelFilter=.5)
    # one loud overtone that sweeps without any filter, against a second that goes the other way
    sound('Two Headed Eel', SOLO, table(1, 2, .55, .35, Level=.7, Voices=2, Detune=.06, Mix=.5, Width=.3), table(2, 2, .75, -.5, Oct=3, Level=.6), bands(.5), dist(15, .4, .4), eq(4000, 5, .6), lfo2(28, .55, 0, 6), lfo3(4, .35, 1, 8), FType=1, Cutoff=3100, Reso=.15, FDec=450, FSus=.1, VelFilter=.5, ARel=120)
    # a sine folded over and over, falling in eighths, then folded again
    sound('Paper Shredder', SOLO, table(2, 3, .6, -.3, Oct=3, Level=.3), table(1, 9, .6, .3, Voices=2, Detune=.05, Mix=.5, Width=.4, Level=.8), bands(.5), dist(2, .6, .55), eq(3200, 6, .5), lfo2(28, -.6, 2, 8), lfo3(4, .4, 0, 3), FType=13, Cutoff=2600, Reso=.25, FEnv=.15, FDec=180, FSus=.3, VelFilter=.5)
    # ring modulation with a metal table, a new step of it with every sixteenth
    sound('Saw Mill Radio', SOLO, table(3, 3, .6, 0, Level=.4), table(1, 10, .8, 0, Level=.35, Step=1), bands(.45), dist(13, .6, .5), eq(3600, 3, .5), lfo2(28, .6, 4, 10), lfo3(4, .45, 1, 6), O2Wave=0, O2Semi=7, O2Level=.75, CrossMode=2, CrossAmt=.7, O3Wave=0, O3Level=.35, FType=8, Cutoff=2700, Reso=0.25, VelFilter=.5, HiPass=100, LowEnd=0.65)
    # two rows of vowels against each other, a notch in between
    sound('Concrete Parrot', SOLO, table(1, 4, .5, .4, Level=.8), table(2, 4, .9, -.6, Oct=4, Level=.4), bands(.5), dist(12, .6, .5), eq(4200, 0, .6), lfo2(28, .8, 1, 6), lfo3(4, .6, 0, 3), FType=10, Cutoff=900, Reso=.1, FDec=300, FSus=.1, VelFilter=.4, O1Level=0.7, LowEnd=0.5)
    # the upper saw is switched in and out with the eighths, octave distortion behind
    sound('Kicked Generator', SOLO, bands(.5), dist(8, .35, .35), eq(3200, 0), lfo2(13, .8, 3, 8, 4, .4), lfo3(4, .3, 0, 2), O1Wave=4, O1Level=.7, O3Wave=6, O3Table=3, O3Pos=.6, O3Oct=3, O3Level=.35, FType=6, Cutoff=2100, Reso=.35, FDrive=.3, VelFilter=.5, HiPass=100, LowEnd=0.5, ELoCut=34, EHiCut=8500)
    # FM: the filter moves in quarter triplets, the level in dotted quarters. Low end follows a real instrument's level under 200 Hz and was 2.7 dB uneven, so Osc 3 is the sub here
    sound('Hydraulic Dog', SOLO, bands(.5), dist(3, .7, .6), eq(3600, 5, .5), lfo2(4, .9, 0, 7), lfo3(11, -.6, 0, 5, 27, .8), InsModel=34, Ins1=1, Ins2=.7, Ins3=.4, Ins4=0.9, Ins5=1, Ins6=.3, O1Level=0.9, O2Wave=0, O2Level=.35, CrossMode=3, CrossAmt=.3, FType=14, Cutoff=2400, Reso=.35, VelFilter=.5, HiPass=34, LowEnd=0, O3Wave=3, O3Level=0.8, ELoCut=30)
def horns():
    # starts a fourth low and bends up to the note, with a torn octave on top
    sound('Lighthouse Row', SOLO, table(2, 3, .5, 0, Oct=3, Level=.35, Voices=2, Detune=.1, Width=.9), bands(.45), dist(0, .7, .5), eq(2800, 4), lfo2(4, .25, 0, 2), O1Level=.7, O1Voices=3, O1Detune=.1, O1Mix=.7, O1Width=.3, O3Wave=1, O3PW=30, O3Level=.4, PEnv=-5, Glide=120, FAtt=0, FDec=260, FSus=.5, FEnv=.1, FType=4, Cutoff=1500, Reso=.3, AAtt=12, RvMix=.13, RvDecay=1.5)
    # starts a fourth high and falls to the note, pulses with moving width
    sound('Dock Siren', SOLO, bands(.45), dist(17, .6, .6), eq(2800, 5), lfo2(8, .7, 0, 3), lfo3(4, .4, 0, 2), O1Level=0, O2Wave=1, O2PW=30, O2Level=.7, O2Voices=3, O2Detune=.12, O2Width=.5, O3Wave=0, O3Oct=3, O3Level=.35, PEnv=5, FAtt=0, FDec=420, FDecC=.5, FSus=.5, FEnv=.12, FType=12, Cutoff=1500, Reso=.3, AAtt=10, Glide=140, RvMix=.13, RvDecay=1.5)
    # opens once over a bar like a cargo door
    sound('Cargo Door', SOLO, bands(.45), dist(13, .7, .6), eq(2400, 5, .45), lfo2(4, .45, 5, 3, 28, .4), O1Wave=4, O1Level=.6, O2Wave=1, O2PW=30, O2Fine=6, O2Level=.5, **table(3, 8, .65, 0, Level=.35), FType=14, Cutoff=2100, Reso=.3, AAtt=14, Glide=90, RvMix=.12, RvDecay=1.5, LowEnd=0.5)
    # a minor second two octaves up: two ships too close. A little Morph
    sound('Two Ships', SOLO, bands(.4), dist(3, .7, .5), eq(3000, 5, .5), lfo2(4, .5, 0, 3), lfo3(13, .5, 0, 4), O1Level=.7, O1Voices=2, O1Detune=.08, O1Mix=.5, O1Width=.3, O2Wave=0, O2Oct=4, O2Level=.22, O3Wave=0, O3Oct=4, O3Semi=1, O3Level=.22, FType=8, Cutoff=1500, Reso=.25, FEnv=.25, FAtt=180, FDec=1400, FSus=.5, FAttC=.4, AAtt=12, Glide=80, RvMix=.13, RvDecay=1.6, EHiCut=9000, Morph=40, MMode=2, MAmount=0.25, MSpeed=0.5)
if __name__ == '__main__':
    print('# solo'); w = sys.argv[1:] or ['r', 'n', 'h']
    for a, f in (('r', reeses), ('n', neuros), ('h', horns)):
        if a in w: f()
