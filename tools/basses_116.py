"""1.16, Part 2: the bass presets on the Bass Guitar (engine/GuitarBass.h). Each row says what the player's hand, the pickup, the strings and
the amp do; everything the old rows carried to hide a guitar an octave down (a cut in the middle, a drive in the filter) is gone.
Run from the repository root; safe to run again. The levels (trim) are set by ear of the bench: --level reads a table of dev/bench/guitars116.py.
"""
import csv, os, sys
sys.path.insert(0, os.path.dirname(__file__))
import rows_116 as R
BASS = 33
#                          Pick Pickup Mute Tone Human Low   the rest of the chain
SOUNDS = {
    'Fingered Electric Bass': (.35, .50, .30, .50, .35, .30, {}),
    'Pick Electric Bass':     (.80, .45, .30, .55, .35, .50, {}),
    'Muted Electric Bass':    (.42, .45, .64, .60, .30, .55, {'ARel': 160}),
    'Flatwound Bass':         (.15, .30, .33, .00, .30, .30, {}),
    'Bright Pick Bass':       (.95, .75, .30, .85, .40, .30, {'CMix': .5, 'CPush': 2, 'COut': 2, 'CKnee': 12, 'C1Ratio': 2, 'C2Ratio': 2, 'C3Ratio': 2}),
    'Driven Bass Guitar':     (.70, .60, .30, .65, .35, .45, {'DistMix': .8, 'DistDrive': .58, 'DistType': 21, 'DistTone': .55}),
    'Fuzz Bass Guitar':       (.75, .60, .30, .55, .35, .50, {'DistMix': .7, 'DistDrive': .55, 'DistType': 7, 'DistTone': .5}),
    'Stoner Fuzz':            (.70, .35, .30, .35, .35, .60, {'DistMix': .85, 'DistDrive': .7, 'DistType': 7, 'DistTone': .35}),
    'Dub Bass Guitar':        (.05, .10, .42, .15, .25, .75, {'Cutoff': 2500}),
    'Hip Hop Bass Guitar':    (.35, .30, .50, .45, .30, .85, {'DistMix': .22, 'DistDrive': .35, 'DistType': 4, 'DistTone': .5}),
    'Synthwave Pick Bass':    (.85, .60, .45, .75, .30, .45, {'ChMix': .25, 'ChType': 3}),
    'Disco Bass Guitar':      (.52, .80, .42, .80, .35, .35, {'CMix': .5, 'CPush': 2, 'COut': 2, 'CKnee': 12, 'C1Ratio': 2, 'C2Ratio': 2, 'C3Ratio': 2}),
    'Octave Bass Guitar':     (.60, .75, .30, .70, .30, .50, {'DistMix': .55, 'DistDrive': .35, 'DistType': 8, 'DistTone': .6}),
    'Fretless Guitar Bass':   (.30, .85, .30, .80, .35, .35, {'VMode': 2, 'Glide': 70, 'Cutoff': 450, 'Reso': .3, 'FEnv': .3, 'FAtt': 140, 'FDec': 900, 'FSus': .3}), # the filter opens after the stroke, as the string swells against bare wood
    'Palm Mute Bass':         (.80, .60, .73, .65, .35, .55, {'ARel': 120}),
    'Drop Riff':              (.95, .75, .62, .75, .40, .45, {'DistMix': .6, 'DistDrive': .5, 'DistType': 19, 'DistTone': .5, 'ARel': 160}),
}
def write(rows):
    for name, (pick, pickup, mute, tone, human, low, more) in SOUNDS.items():
        d = dict(InsModel=BASS, O1Level=.8, O1Oct=1, Ins1=pick, Ins2=pickup, Ins3=mute, Ins4=tone, Ins5=human, Ins6=low, FType=1, Cutoff=8000, Reso=.06, FKey=.45, VelFilter=.12, FEnv=0, AAtt=0, ADec=9000, ASus=1, ARel=200, BassMono=1); d.update(more)
        for k in list(rows.get(name)): rows.put(name, **{k: None})
        rows.put(name, **d)
def level(rows, table, aim):
    for r in csv.DictReader(open(table), delimiter='\t'):
        if r['name'] in SOUNDS: rows.trim(r['name'], float(rows.r[r['name']]['trim']) + aim - float(r['loud']))
if __name__ == '__main__':
    rows = R.Rows(); write(rows)
    if '--level' in sys.argv: level(rows, sys.argv[sys.argv.index('--level') + 1], float(sys.argv[sys.argv.index('--level') + 2]))
    print(rows.save(), 'rows changed')
