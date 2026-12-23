"""1.16: the driven guitars that open with a riff or a solo of their own (tools/licks_116.txt has the playing, by the same name). Each is one guitar, one hand
and one amp. Run from the repository root; safe to run again: a row that is there already is written again and keeps its level.

    python3 tools/riffs_116.py                            writes the rows into engine/Presets.h, then: tags_15.py, character_111.py
    python3 tools/riffs_116.py --level <table>            loudness, from a table of dev/bench/guitars116.py
"""
import csv, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows_116 as R
SINGLE, HUMB = 27, 28; OVER, FUZZ, CLEAN, CRUNCH, LEAD = 6, 7, 18, 19, 20
#                          the guitar: pick, pickup (1 at the bridge), age of the strings, the hand; the amp: type, drive, tone
def G(guitar, pick, pickup, tone, human, strum, amp, drive, bright, **more):
    d = dict(InsModel=guitar, O1Level=.8, Ins1=pick, Ins2=pickup, Ins3=.3, Ins4=tone, Ins5=human, Ins6=strum, FType=1, Cutoff=11000, Reso=.06, FKey=.45, VelFilter=.12, FEnv=0, FDrive=.03,
             AAtt=0, ADec=9000, ASus=1, ARel=250, EOn=1, ELoCut=60, ELoF=150, ELoG=0, E1F=400, E1G=0, E1Q=1, EHiF=8000, EHiG=0, DistMix=1, DistDrive=drive, DistType=amp, DistTone=bright, RvMix=.06, RvDecay=.5, RvSize=.2, RvAir=.6)
    d.update(more); return d
TIGHT = dict(CMix=.4, CPush=2, COut=2, CKnee=12, C1Ratio=2, C2Ratio=2, C3Ratio=2)            # the console's compressor, a little of it
ROOM = dict(RvMix=.08, RvDecay=.6, RvSize=.25, RvAir=.55)
RIFFS = {
    # metal: a humbucker at the bridge, a hard pick, the lows cut before they turn to mud
    'Thrash Riff':           (G(HUMB, .9, .9, .5, .4, .15, LEAD, .45, .55, ELoCut=80, ELoG=2, E2F=1616, E2G=-5, **TIGHT), 'Metal'),
    'Pedal Tone Riff':       (G(HUMB, .85, .85, .5, .4, .15, LEAD, .38, .55, ELoCut=70, ELoG=1.5, E2F=1616, E2G=-4, **TIGHT), 'Metal'),
    'Breakdown Riff':        (G(HUMB, .95, .85, .55, .4, .15, LEAD, .55, .45, ELoCut=45, ELoF=110, ELoG=3, E2F=1616, E2G=-5, **TIGHT), 'Metal'),
    'Djent Chug':            (G(HUMB, 1, .95, .65, .4, .1, LEAD, .45, .6, ELoCut=95, ELoG=1, E1F=750, E1G=2, E2F=1616, E2G=-3, **TIGHT), 'Metal'),
    'Black Metal Tremolo':   (G(HUMB, .7, .8, .5, .45, .1, CRUNCH, .4, .7, ELoCut=130, E2F=1616, E2G=-3, **ROOM), 'Metal'),
    'Doom Riff':             (G(HUMB, .7, .35, .4, .45, .35, LEAD, .5, .3, ELoCut=35, ELoF=110, ELoG=3, E2F=1616, E2G=-3, **ROOM), 'Metal'),
    'Groove Metal Riff':     (G(HUMB, .88, .8, .5, .45, .2, LEAD, .42, .5, ELoCut=55, ELoG=2, E2F=1616, E2G=-4, **TIGHT), 'Metal'),
    'Nu Metal Riff':         (G(HUMB, .85, .8, .5, .45, .2, OVER, .5, .45, DistMix=.9, ELoCut=45, ELoF=110, ELoG=2, E2F=1616, E2G=-4, **TIGHT), 'Metal, Hip Hop'),
    # punk: less drive than one thinks, everything with the wrist
    'Punk Riff':             (G(HUMB, .8, .7, .65, .45, .25, CRUNCH, .35, .65, ELoCut=50, E2F=1616, E2G=-6, **TIGHT), 'Rock'),
    'Hardcore Riff':         (G(HUMB, .85, .8, .6, .5, .25, LEAD, .36, .6, ELoCut=60, E2F=1616, E2G=-5, **TIGHT), 'Rock, Metal'),
    'Pop Punk Riff':         (G(HUMB, .8, .8, .6, .4, .25, LEAD, .32, .6, ELoCut=60, E2F=1616, E2G=-5, **TIGHT), 'Rock, Pop'),
    'Garage Rock Riff':      (G(SINGLE, .75, .65, .6, .5, .4, OVER, .28, .55, DistMix=.9, ELoCut=40, E2F=1616, E2G=-3.3, **ROOM), 'Rock'),
    'Post Punk Drive':       (G(SINGLE, .72, .55, .7, .4, .2, CLEAN, .45, .6, DistMix=.8, ELoCut=70, ChMix=.2, RvMix=.09, RvDecay=.7, RvSize=.3), 'Rock, New Wave'),
    # rock and blues rock: valves on the edge, the hand decides how much
    'Hard Rock Riff':        (G(HUMB, .72, .6, .6, .4, .4, CLEAN, .8, .7, ELoCut=40, E2F=1616, E2G=-3, **ROOM), 'Rock'),
    'Boogie Rock Riff':      (G(HUMB, .7, .55, .6, .4, .3, CRUNCH, .12, .65, ELoCut=40, E2F=1616, E2G=-3, **ROOM), 'Rock'),
    'Grunge Riff':           (G(HUMB, .72, .6, .5, .5, .35, LEAD, .38, .5, ELoCut=35, E2F=1616, E2G=-3.1, **ROOM), 'Rock'),
    'Stoner Riff':           (G(HUMB, .65, .3, .35, .45, .35, FUZZ, .44, .38, DistMix=.9, ELoCut=30, ELoF=120, ELoG=2, **ROOM), 'Rock, Metal'),
    'Alternative Rock Riff': (G(HUMB, .72, .6, .65, .45, .4, CRUNCH, .1, .6, ELoCut=50, E2F=1616, E2G=-3, **ROOM), 'Rock, Pop'),
    'Southern Rock Riff':    (G(HUMB, .68, .6, .65, .4, .35, CLEAN, .6, .65, ELoCut=40, E2F=1616, E2G=-2.5, **ROOM), 'Rock'),
    'Glam Rock Stomp':       (G(HUMB, .75, .65, .65, .4, .35, CLEAN, .8, .7, ELoCut=45, E2F=1616, E2G=-3.5, **ROOM), 'Rock'),
    'Fuzz Riff':             (G(SINGLE, .72, .45, .5, .45, .3, FUZZ, .5, .45, DistMix=.9, ELoCut=35, E2F=1616, E2G=-2, RvMix=.08), 'Rock'),
    'Blues Rock Riff':       (G(SINGLE, .66, .45, .6, .45, .35, CLEAN, .7, .6, ELoCut=40, E2F=1616, E2G=-3, **ROOM), 'Rock'),
}
SOLOS = { # one string at a time, a rounder pick, the middle forward, the edge taken off
    'Metal Lead Run':        (G(HUMB, .7, .75, .4, .4, 0, LEAD, .6, .5, ELoCut=40, E1F=650, E1G=2.5, E1Q=.7, EHiF=2600, EHiG=-2.5, **ROOM), 'Metal'),
    'Shred Arpeggios':       (G(HUMB, .65, .45, .4, .35, 0, LEAD, .55, .45, ELoCut=40, E1F=650, E1G=2.5, E1Q=.7, EHiF=2600, EHiG=-3, **ROOM), 'Metal'),
    'Skate Punk Lead':       (G(HUMB, .78, .75, .55, .45, 0, LEAD, .45, .55, ELoCut=50, E1F=650, E1G=2, E1Q=.7, EHiF=2800, EHiG=-2, RvMix=.08), 'Rock'),
    'Hard Rock Lead':        (G(HUMB, .65, .6, .4, .4, 0, LEAD, .52, .45, ELoCut=40, E1F=650, E1G=3, E1Q=.7, EHiF=2600, EHiG=-3, **ROOM), 'Rock'),
    'Blues Rock Lead':       (G(SINGLE, .6, .3, .45, .45, 0, LEAD, .42, .42, ELoCut=40, E1F=650, E1G=3, E1Q=.7, EHiF=2600, EHiG=-3, **ROOM), 'Rock'),
}
TAGS = {n: t + '; Guitar' for n, (d, t) in {**RIFFS, **SOLOS}.items()}
# the driven guitars that were there before 1.16 had electronic styles only: these come first now, and the two best of the old ones stay (tools/tags_15.py)
OLDER = {'Overdriven Lead': 'Rock', 'Fuzz Solo': 'Rock', 'Blues Lead': 'Rock', 'Screaming Lead': 'Rock, Metal', 'Singing Lead': 'Rock', 'Stacked Lead': 'Rock', 'British Crunch': 'Rock', 'Drop D Chug': 'Metal', 'Crunch Rhythm': 'Rock',
         'Palm Mute Chug': 'Metal', 'Fuzz Guitar': 'Rock', 'Overdriven Rhythm': 'Rock', 'Warm Tube Rhythm': 'Rock', 'Overdriven Single Coil': 'Rock', 'Metal Rhythm': 'Metal', 'Power Chord Stack': 'Rock, Metal', 'Grunge Rhythm': 'Rock', 'Garage Fuzz': 'Rock',
         'Bias Crunch': 'Rock', 'Transformer Crunch': 'Rock', 'Octave Fuzz': 'Rock', 'Punk Downstrokes': 'Rock', 'Metal Gallop': 'Metal', 'Palm Mute Eighths': 'Rock, New Wave', 'Rockabilly Slap': 'Rock', 'Post Rock Arp': 'Rock, Ambient, Cinematic',
         'Drop Riff': 'Metal', 'Driven Bass Guitar': 'Rock', 'Stoner Fuzz': 'Rock, Hip Hop', 'Fuzz Bass Guitar': 'Rock, Hip Hop', 'Driven Guitar Wall': 'Rock, Cinematic'}

def write(rows):
    for cat, after, group in ((4, None, RIFFS), (2, None, SOLOS)):
        for name, (d, _) in group.items():
            if name in rows.r:
                for k in list(rows.get(name)): rows.put(name, **{k: None})
                rows.put(name, **d); continue
            line = '    {%d, 1, "%s", {%s}, "", 0, 0, -6f, "", "Guitars"},' % (cat, name, ', '.join('{%s, %s}' % (k, R.text(v)) for k, v in d.items())); line = line.replace('-6f', '-6.0f')
            last = [m for m in R.ROW.finditer(rows.t) if m['cat'] == str(cat) and '"Guitars"' in m['rest']][-1]; rows.t = rows.t[:last.end()] + '\n' + line + rows.t[last.end():]; again = R.Rows.__new__(R.Rows); again.path = rows.path; again.t = rows.t; again.r = {}
            for m in R.ROW.finditer(again.t): q = m.groupdict(); q['set'] = [tuple(x.split(', ')) for x in re.findall(r'\{([^{}]+)\}', q['set'])]; q['raw'] = m.group(0); q['comma'] = m.group(0).endswith(','); again.r[q['name']] = q if q['name'] != name else q
            for n, q in rows.r.items(): again.r[n]['set'] = q['set']; again.r[n]['trim'] = q['trim']
            rows.t, rows.r, rows.names = again.t, again.r, list(again.r)
def level(rows, table, aim={'4': -16.5, '2': -13.3}):
    for r in csv.DictReader(open(table), delimiter='\t'):
        if r['name'] in RIFFS or r['name'] in SOLOS: rows.trim(r['name'], float(rows.r[r['name']]['trim']) + aim[rows.r[r['name']]['cat']] - float(r['loud']))
if __name__ == '__main__':
    rows = R.Rows()
    if '--level' in sys.argv: level(rows, sys.argv[sys.argv.index('--level') + 1])
    else: write(rows)
    print(rows.save(), 'rows changed,', len(rows.r), 'in all')
