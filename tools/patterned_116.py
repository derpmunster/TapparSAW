"""1.16, Part 3: the guitar presets that play by themselves play a lick of their own (tools/licks_116.txt), not a row of steps. This takes the
steps and the arpeggiator out of their rows and sets each sound for what it now plays: the palm and the damping are written into the lick, so
Mute stays near a third, where an open hand is. Projects saved with the old rows keep their steps.
Run from the repository root; safe to run again. --level <table of dev/bench/guitars116.py> <LUFS> sets the levels.
"""
import csv, math, os, sys
sys.path.insert(0, os.path.dirname(__file__))
import rows_116 as R
STEPS = ('SeqOn', 'SeqRate', 'SeqSteps', 'SeqGate', 'SeqSwing', 'SeqMode', 'ArpOrder', 'ArpOctaves', 'ArpRepeat')
#                         Pick Place Mute Tone Human Strum  what else changes (None: back to the default patch)
SOUNDS = {
    'Funk Guitar Chops':     (.70, .30, .30, .75, .50, .40, {}),
    'Funk Sixteenths':       (.72, .30, .30, .75, .50, .40, {}),
    'Disco Scratch':         (.75, .32, .30, .80, .50, .30, {}),
    'DNB Guitar Stab':       (.70, .40, .30, .60, .45, .40, {'DistType': 18, 'DistDrive': .4, 'DistTone': .5, 'DistMix': .7}),
    'Dub Guitar Skank':      (.60, .30, .30, .60, .50, .35, {'HiPass': 180, 'DlMix': .45, 'DlFeed': .68}),
    'Dubstep Guitar Riff':   (.90, .85, .30, .60, .40, .20, {'O1Oct': None}), # a guitar at its own pitch: an octave down it was a bass
    'Fingerpicked Nylon':    (.22, .42, .27, .55, .50, .12, {}),
    'Flamenco Rasgueado':    (.65, .72, .38, .45, .50, .30, {}),
    'Mandolin Tremolo':      (.55, .50, .28, .50, .50, .15, {}),
    'Banjo Roll':            (.75, .50, .30, .50, .50, .10, {}),
    'Bluegrass Banjo':       (.80, .55, .30, .50, .45, .10, {}),
    'New Wave Pick Arp':     (.72, .40, .32, .75, .45, .20, {}),
    'Chillout Nylon Arp':    (.35, .45, .27, .55, .55, .12, {}),
    'Nylon Bossa':           (.25, .45, .30, .55, .50, .12, {}),
    'Nylon Waltz':           (.22, .42, .28, .55, .50, .12, {}),
    'Hip Hop Nylon Loop':    (.25, .42, .30, .50, .55, .12, {}),
    'Nylon Arp':             (.35, .48, .28, .52, .50, .10, {}),
    'Steel Arp':             (.62, .55, .28, .45, .50, .10, {}),
    'Travis Picking':        (.30, .50, .30, .50, .50, .10, {}),
    'Steel Shuffle':         (.65, .50, .30, .50, .50, .15, {}),
    'Pop Strum Pattern':     (.70, .55, .28, .45, .55, .30, {}),
    'Twelve String Arp':     (.65, .55, .28, .50, .50, .10, {}),
    'Chicken Picking':       (.85, .42, .30, .80, .50, .10, {}),
    'Highlife Guitar':       (.65, .30, .32, .75, .45, .10, {}),
    'Afrobeat Guitar':       (.65, .42, .30, .70, .45, .10, {}),
    'House Guitar Chop':     (.70, .30, .30, .75, .50, .35, {}),
    'Jungle Guitar Chop':    (.70, .30, .30, .65, .50, .35, {}),
    'Techno Guitar Loop':    (.75, .60, .30, .65, .45, .10, {}),
    'Hip Hop Guitar Loop':   (.50, .25, .30, .45, .55, .35, {}),
    'Lo-fi Guitar Loop':     (.25, .42, .30, .50, .55, .35, {}),
    'One Drop Skank':        (.60, .40, .30, .55, .50, .35, {}),
    'Progressive Guitar Pluck': (.40, .55, .30, .50, .45, .10, {}),
    'Palm Mute Eighths':     (.85, .80, .30, .60, .45, .20, {}),
    'Metal Gallop':          (.90, .85, .30, .65, .40, .20, {}),
    'Surf Tremolo Picking':  (.80, .42, .32, .75, .50, .10, {}),
    'Island Ukulele':        (.35, .45, .30, .50, .50, .30, {}),
    'Mandolin Offbeat Chop': (.70, .55, .30, .50, .50, .35, {}),
    'Mandolin Ostinato':     (.70, .50, .30, .50, .50, .10, {}),
    'Indie Arp':             (.70, .62, .30, .75, .45, .10, {}),
    'Post Rock Arp':         (.60, .50, .27, .70, .45, .10, {}),
    'Trance Guitar Arp':     (.80, .62, .30, .45, .40, .10, {}),
    'Synthwave Guitar Arp':  (.70, .32, .30, .75, .45, .10, {}),
    'Ambient Guitar Arp':    (.45, .30, .25, .55, .45, .10, {}),
    'Harmonics Arp':         (.40, .02, .20, .30, .45, .10, {}),
    'Guitar Rain':           (.35, .45, .25, .50, .55, .10, {}),
    'Harmonics Rain':        (.40, .02, .15, .30, .50, .10, {}),
    'Banjo Rain':            (.70, .50, .28, .50, .55, .10, {}),
    'Pick Scrape Riser':     (1.0, .85, 1.0, .75, .60, 0.0, {'PEnv': None, 'DistType': 20, 'DistDrive': .6, 'DistTone': .55, 'DistMix': 1}), # a lead amp: the scrape is as bright as on a record
}
def write(rows):
    for name, (pick, place, mute, tone, human, strum, more) in SOUNDS.items():
        rows.put(name, **{k: None for k in STEPS}); rows.r[name]['pattern'] = ''  # its flag stays: it plays by itself
        rows.put(name, Ins1=pick, Ins2=place, Ins3=mute, Ins4=tone, Ins5=human, Ins6=strum, **more)
def level(rows, table, aim):
    for r in csv.DictReader(open(table), delimiter='\t'):
        if r['name'] in SOUNDS: rows.trim(r['name'], float(rows.r[r['name']]['trim']) + min(aim - float(r['loud']), 20 * math.log10(1.3 / float(r['peak']))))  # a damped riff is short: its peaks set the level
if __name__ == '__main__':
    rows = R.Rows(); write(rows)
    if '--level' in sys.argv: level(rows, sys.argv[sys.argv.index('--level') + 1], float(sys.argv[sys.argv.index('--level') + 2]))
    print(rows.save(), 'rows changed')
