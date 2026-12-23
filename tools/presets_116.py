"""1.16, Part 4: what the ten checks changed in the guitar and bass presets, one line a preset (dev/LEDGER-116.md says why). Works on the rows of engine/Presets.h,
after tools/basses_116.py, patterned_116.py and rooms_116.py; run from the repository root, safe to run again.

    python3 tools/presets_116.py                              the changes below
    python3 tools/presets_116.py --level <table> [names]      loudness, from a table of dev/bench/guitars116.py: every preset within a decibel of its neighbours
"""
import csv, math, sys
import rows_116 as R

CHANGES = {
    # basses: more low end, the fuzz under a duller tone and less of it over the string, a rounder pick, the hand's own spread
    'Pick Electric Bass':   dict(Ins1=.62, Ins2=.3, Ins4=.5, Ins6=.8),
    'Synthwave Pick Bass':  dict(Ins3=.38, Ins6=.9, ChMix=.15),
    'Bright Pick Bass':     dict(Ins1=.84, Ins2=.6, Ins6=1, CMix=.2),
    'Disco Bass Guitar':    dict(Ins1=.4, Ins2=.6, Ins5=.45, Ins6=.45, CMix=.2),
    'Driven Bass Guitar':   dict(Ins6=.7, DistMix=.5, DistDrive=.5),
    'Drop Riff':            dict(Ins3=.3, Ins6=.85, DistMix=.55),
    'Fuzz Bass Guitar':     dict(Ins1=.68, Ins6=1, DistMix=.5, DistDrive=.3, DistTone=.22),
    'Stoner Fuzz':          dict(Ins6=.85, DistMix=.7, DistDrive=.35, DistTone=.22),
    'Octave Bass Guitar':   dict(Ins5=.5, Ins6=.75, DistMix=.35, DistDrive=.2, DistTone=.2),
    'Muted Electric Bass':  dict(Ins5=.45),
    'Palm Mute Bass':       dict(Ins1=.48, Ins3=.48, Ins5=.45),
    'Dub Bass Guitar':      dict(Ins5=.45),
    # rebuilt on the Bass Guitar: a steel and a nylon guitar an octave down have no body for these notes
    'Baritone Guitar':      dict(InsModel=33, Ins1=.66, Ins2=.75, Ins3=.3, Ins4=.75, Ins5=.42, Ins6=.92, Cutoff=8000, FDrive=None, E1F=None, E1G=None, ARel=600),   # low riffs, and a line that doubles the bass with a pick
    'Nylon Low Strings':    dict(InsModel=33, Ins1=.12, Ins2=.2, Ins3=.38, Ins4=.35, Ins5=.4, Ins6=.6, Cutoff=4000, FDrive=None, ARel=600),                      # a soft round bass for bossa and lo-fi
    # presets that play a lick: twelve licks are written again (tools/licks_116.txt), these settings go with them
    'Highlife Guitar':      dict(Ins1=.4),
    'Trance Guitar Arp':    dict(Ins1=.6, ChMix=.15),
    'New Wave Pick Arp':    dict(Ins1=.6, Ins5=.49, ChMix=.3, DistDrive=.2),
    'Techno Guitar Loop':   dict(Ins5=.5),
    'Bluegrass Banjo':      dict(Ins1=.35),   # a softer pick on every banjo: its click was louder than the drum head
    'Banjo Roll':           dict(Ins1=.33),
    'Banjo Rain':           dict(Ins1=.35),
    'Mandolin Offbeat Chop': dict(Ins5=.35),
    'Guitar Rain':          dict(Ins5=.75),
    'Post Rock Arp':        dict(Ins5=.62, DistDrive=.2),
    'House Guitar Chop':    dict(Ins5=.58),
    'Metal Gallop':         dict(Ins5=.32, CMix=.3, DistDrive=.62),   # less squeeze: the hand's strength comes through the amp again
    'Dubstep Guitar Riff':  dict(CMix=None, DistDrive=.62),
    # nylon
    'Cinematic Nylon':      dict(Ins3=.22, ARel=1100, RvMix=.15, RvDecay=1.2),
    'Nylon Harmonic Lead':  dict(Ins3=.22, RvMix=.1, RvDecay=.8),
    'Lo-fi Guitar':         dict(Ins1=.35, Ins3=.3, Cutoff=3000),   # an open string under the dust: with the palm on it, it was a toy piano
    'Muted Nylon':          dict(Ins1=.35, Ins3=.5),
    'Nylon Dead Notes':     dict(Ins1=.3, Ins5=.5),
    'Nylon and Saws':       dict(Ins3=.3, O2Level=.1),              # the guitar in front, the saws behind it
    # steel, parlour, twelve-string
    'Steel Guitar':         dict(Ins5=.4),
    'Steel Dead Notes':     dict(Ins1=.3, Ins4=.7, Ins5=.5, CMix=.6, CPush=5, COut=2),   # squeezed: one dead string was 12 dB under a dead strum
    'Steel Palm Muted':     dict(Ins1=.55, Ins3=.5, Ins5=.45),
    'Steel Harmonics':      dict(Ins3=.26),
    'Steel Shimmer':        dict(Ins5=.4),
    'Dusty Steel':          dict(Ins3=.3, Cutoff=3400),
    'Parlour Blues':        dict(Ins2=.6, Ins3=.3),
    'Travel Guitar':        dict(Ins1=.7, Ins3=.3, Ins4=.3, Ins5=.4),
    'Twelve String':        dict(Ins1=.5, Ins5=.35, Ins6=.5),
    # driven rhythm: with less gain a soft stroke cleans up (an overdrive pedal gives back 3 dB of 9, a driven valve amp a fifth of one) and the chord's strings stay apart
    'Crunch Rhythm':        dict(DistDrive=.25),
    'British Crunch':       dict(Ins2=.45, Ins3=.27, DistType=19, DistDrive=.15, DistTone=.7),
    'Overdriven Rhythm':    dict(Ins2=.5, DistDrive=.25),
    'Overdriven Single Coil': dict(DistDrive=.25, DistTone=.5),
    'Warm Tube Rhythm':     dict(DistDrive=.2),
    'Driven Jazz Box':      dict(DistDrive=.1),
    'Rockabilly Slap':      dict(DistType=18, DistDrive=.7, DistTone=.6),   # a clean amp pushed, as those records have it
    'Bias Crunch':          dict(Ins2=.45, Ins3=.27),
    'Transformer Crunch':   dict(Ins1=.6, Ins2=.5, Ins3=.27),
    'Fuzz Guitar':          dict(DistDrive=.42, DistMix=.8),
    'Garage Fuzz':          dict(DistDrive=.42),
    'Grunge Rhythm':        dict(Ins1=.7, Ins2=.58, Ins3=.28, DistDrive=.52),
    'Octave Fuzz':          dict(DistDrive=.5, DistMix=.75),
    'Power Chord Stack':    dict(DistDrive=.3, CMix=.2),
    'Metal Rhythm':         dict(DistDrive=.5),
    'Punk Downstrokes':     dict(Ins1=.75, Ins2=.5, Ins3=.3, DistDrive=.3, CMix=.3),
    'Drop D Chug':          dict(Ins1=.8, Ins3=.55, Ins5=.45),
    'Palm Mute Chug':       dict(Ins3=.58),
    # clean, country, funk, wah
    'Country Twang':        dict(Ins1=.65, Ins2=.7, CMix=.35),
    'Compressed Country':   dict(Ins1=.6, Ins2=.6, Ins3=.33, Ins5=.4, CMix=.25, RvMix=.04, DlMix=.08),
    'Country Bender':       dict(Ins2=.75, CMix=.35),
    'Compressed Clean':     dict(Ins5=.35, CMix=.42),
    'Eighties Chorus Clean': dict(CMix=.45),
    'Funk Single Coil':     dict(Ins1=.65, Ins2=.5, Ins3=.42, CMix=.4),
    'Auto Wah Funk':        dict(Ins2=.5, Ins3=.4, CMix=.4),
    'Wah Guitar':           dict(Ins2=.5, Ins3=.3, Ins5=.2),
    'Reggae Skank':         dict(Ins1=.5, Ins2=.4, Ins3=.48, CMix=.3),
    'Electric Dead Notes':  dict(Ins1=.42, Ins2=.5, Ins5=.35),      # as dull as recorded ones: 8 dB less above 1 kHz
    'Electric Harmonics':   dict(Ins5=.55, DistMix=.5),
    # banjo, mandolin, ukulele
    'Banjo':                dict(Ins1=.33),
    'Banjo Pick':           dict(Ins1=.45, Ins3=.3),
    'Clawhammer Banjo':     dict(Ins1=.3, Ins3=.3),
    'Banjo Lead':           dict(Ins1=.35),
    'Muted Banjo':          dict(Ins1=.35, Ins3=.55),
    'Mandolin':             dict(Ins2=.45),
    'Mandolin Pick':        dict(Ins1=.8, Ins2=.45, Ins5=.35),
    'Mandolin Soft':        dict(Ins5=.25),
    'Mandolin Tremolo':     dict(Ins2=.4),
    'Mandolin Ostinato':    dict(Ins2=.4),
    'Mandolin Chop':        dict(Ins1=.5, Ins3=.55),
    'Muted Ukulele':        dict(Ins3=.55),
    'Ukulele Strum':        dict(Ins5=.45),
    'Steel Slide':          dict(Ins5=.4),
    'Fretless Guitar Bass': dict(Ins5=.22),
    'Hip Hop Guitar Loop':  dict(Ins5=.45, CMix=.35),
    'Indie Arp':            dict(Ins5=.5),
    'Synthwave Guitar Arp': dict(Ins2=.45, Ins5=.55, ChMix=.25),
    # pads and effects
    'Guitar Swell Pad':     dict(Ins5=.25),
}
# how loud each kind plays its test line (LUFS): what a player would swap one for the other sits together, and all of them beside the synth's other sounds (plucks -13.5, keys -13.9, pads -14.4,
# leads -13.1 on the same line). Until now the acoustic guitars were 2 to 7 dB louder than that and ran into the ceiling. Short plucks (ukulele, mandolin, banjo, dead notes) are held back by their peaks
AIM = {'bass': -14.5, 'pattern': -16.5, 'plain': -14, 'lead': -13.3, 'space': -14.5, 'small': -16}
PEAK = 1.3
def kind(r): return 'bass' if r['cat'] == 'Bass' else 'pattern' if r['pat'] == '1' else 'lead' if r['cat'] == 'Lead' else 'space' if r['cat'] in ('Pad', 'FX & Risers') else 'small' if int(r['model']) in (30, 31, 32) else 'plain'

def level(rows, table, names):
    for r in csv.DictReader(open(table), delimiter='\t'):
        if names and r['name'] not in names: continue
        rows.trim(r['name'], float(rows.r[r['name']]['trim']) + min(AIM[kind(r)] - float(r['loud']), 20 * math.log10(PEAK / float(r['peak'])) - (3 if float(r['peak']) > 1.47 else 0)))  # at 1.5 stands the ceiling: a peak there was higher

if __name__ == '__main__':
    rows = R.Rows()
    if '--level' in sys.argv: i = sys.argv.index('--level'); level(rows, sys.argv[i + 1], [n.strip() for n in ' '.join(sys.argv[i + 2:]).split(',') if n.strip()])
    else:
        for name, change in CHANGES.items(): rows.put(name, **change)
    print(rows.save(), 'rows changed')
