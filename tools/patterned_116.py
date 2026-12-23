"""1.16, Part 3: the guitar presets that play by themselves play a lick of their own (tools/licks_116.txt), not a row of steps. This takes the
steps and the arpeggiator out of their rows and sets each sound for what it now plays: the palm and the damping are written into the lick, so
Mute stays near a third, where an open hand is. Projects saved with the old rows keep their steps.
Run from the repository root; safe to run again. --level <table of dev/bench/guitars116.py> <LUFS> sets the levels.
"""
import csv, os, sys
sys.path.insert(0, os.path.dirname(__file__))
import rows_116 as R
STEPS = ('SeqOn', 'SeqRate', 'SeqSteps', 'SeqGate', 'SeqSwing', 'SeqMode', 'ArpOrder', 'ArpOctaves', 'ArpRepeat')
#                         Pick Place Mute Tone Human Strum  what else changes (None: back to the default patch)
SOUNDS = {
    'Funk Guitar Chops':     (.70, .60, .30, .75, .50, .40, {}),
    'Funk Sixteenths':       (.72, .68, .30, .75, .50, .40, {}),
    'Disco Scratch':         (.75, .62, .30, .80, .50, .30, {}),
    'DNB Guitar Stab':       (.70, .40, .30, .60, .45, .40, {'DistType': 18, 'DistDrive': .4, 'DistTone': .5, 'DistMix': .7}),
    'Dub Guitar Skank':      (.60, .55, .30, .60, .50, .35, {'HiPass': 180, 'DlMix': .45, 'DlFeed': .68}),
    'Dubstep Guitar Riff':   (.90, .85, .30, .60, .40, .20, {'O1Oct': None}), # a guitar at its own pitch: an octave down it was a bass
    'Fingerpicked Nylon':    (.22, .42, .27, .55, .50, .12, {}),
    'Flamenco Rasgueado':    (.65, .72, .38, .45, .50, .30, {}),
    'Mandolin Tremolo':      (.55, .50, .28, .50, .50, .15, {}),
    'Banjo Roll':            (.75, .50, .30, .50, .50, .10, {}),
    'Bluegrass Banjo':       (.80, .55, .30, .50, .45, .10, {}),
    'New Wave Pick Arp':     (.72, .65, .32, .75, .45, .20, {}),
    'Chillout Nylon Arp':    (.35, .45, .27, .55, .55, .12, {}),
}
def write(rows):
    for name, (pick, place, mute, tone, human, strum, more) in SOUNDS.items():
        rows.put(name, **{k: None for k in STEPS}); rows.r[name]['pattern'] = ''  # its flag stays: it plays by itself
        rows.put(name, Ins1=pick, Ins2=place, Ins3=mute, Ins4=tone, Ins5=human, Ins6=strum, **more)
def level(rows, table, aim):
    for r in csv.DictReader(open(table), delimiter='\t'):
        if r['name'] in SOUNDS: rows.trim(r['name'], float(rows.r[r['name']]['trim']) + aim - float(r['loud']))
if __name__ == '__main__':
    rows = R.Rows(); write(rows)
    if '--level' in sys.argv: level(rows, sys.argv[sys.argv.index('--level') + 1], float(sys.argv[sys.argv.index('--level') + 2]))
    print(rows.save(), 'rows changed')
