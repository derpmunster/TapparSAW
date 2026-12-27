"""The videogame sounds of 1.20, written down in groups with what they share, so that a round for the listening page is made from here (a record, like the other scripts):
   python3 tools/chip_120.py <round>   ->  dev/run-117/chip-<round>.txt and dev/run-117/chip-<round>-page.txt
Every chip sound stands still (no Drift, no detuned stacks), goes through a filter that can be turned, and has a little echo without lows and a light hall."""
import sys
AIR = 'Drift=0|O1Detune=0|O1Mix=0|O1Width=0|UPhase=1|FKey=.4|VelFilter=.25|DlMix=.16|DlFeed=.34|DlTime=3|DlFilter=3|DlCut=600|RvMix=.13|RvDecay=1.6|RvSize=.55|RvAir=.75|RvDamp=.1'
LOW = 'Drift=0|O1Detune=0|O1Mix=0|O1Width=0|UPhase=1|FKey=.2|VelFilter=.3|BassMono=1|DlMix=.07|DlFeed=.25|DlTime=3|DlFilter=3|DlCut=700|RvMix=.05|RvDecay=.9|RvSize=.4|RvAir=.6'
def pulse(w, more=''): return f'O1Level=0|O2Wave=1|O2PW={w}|O2Oct=2|O2Level=.8' + more
SING = 'LRate=5.8|LPitch=22|LFade=420'  # vibrato that comes in late, as on every game machine
LEAD = f'Kind=2|{AIR}|FType=1|HiPass=130|AAtt=0|ADec=900|ASus=.75|ARel=60'
ARP = f'Kind=1|{AIR}|FType=1|HiPass=150|AAtt=0|ADec=600|ASus=.85|ARel=50|SeqOn=1|SeqGate=100|VMode=1|L2To=4|L2Wave=1|L2Sync=12|L2Amt=.2'
BASS = f'Kind=0|{LOW}|HiPass=30|AAtt=0|ADec=700|ASus=.6|ARel=40|VMode=1'
CHORD = f'Kind=1|{AIR}|FType=1|HiPass=150|AAtt=0|ADec=380|ASus=.35|ARel=70'
PAD = f'Kind=3|{AIR}|RvMix=.26|RvDecay=3.4|RvSize=.8|FType=0|HiPass=140|BassMono=1|AAtt=140|ADec=1200|ASus=.9|ARel=1000|L2To=4|L2Wave=1|L2Sync=12|L2Amt=.3'
BELL = f'Kind=4|{AIR}|RvMix=.2|RvDecay=2.4|FType=1|HiPass=170|AAtt=0|ADec=900|ASus=0|ARel=500'
KEYS = f'Kind=7|{AIR}|RvMix=.17|RvDecay=1.9|FType=1|HiPass=90|AAtt=0|ADec=1500|ASus=.1|ARel=220'
RUN = f'Kind=1|{AIR}|FType=0|HiPass=110|AAtt=0|ADec=300|ASus=.3|ARel=40|SeqOn=1|SeqRate=3|SeqGate=60|VMode=1|SeqFill=2|L2To=4|L2Wave=1|L2Sync=12|L2Amt=.32'
FX = f'Kind=5|{AIR}|FType=1|FEnv=0|FKey=0|HiPass=60|AAtt=0|ASus=0|DlMix=.12|RvMix=.12|VelFilter=.15'
DRUMS = '''Init@Chip Kick|Volume=-4|Drift=0|O1Level=0|O2Wave=2|O2Oct=2|O2Level=1|FType=1|Cutoff=5000|FEnv=0|FDec=50|FSus=0|PEnv=20|FKey=0|AAtt=0|ADec=150|ASus=0|ARel=40|VMode=1
Init@Chip Snare|Volume=-6|Drift=0|O1Level=0|NoiseLevel=1|NoiseKind=1|FType=1|Cutoff=9000|FEnv=0|FKey=0|HiPass=250|AAtt=0|ADec=130|ASus=0|ARel=60|RvMix=.06
Init@Chip Hat|Volume=-6|Drift=0|O1Level=0|NoiseLevel=1|NoiseKind=1|FType=1|Cutoff=12000|FEnv=0|FKey=0|HiPass=4000|AAtt=0|ADec=35|ASus=0|ARel=20
Init@Chip Floor|Drift=0|O1Wave=3|Wave=27|UPhase=1|FType=1|Cutoff=3000|FEnv=0|AAtt=0|ADec=400|ASus=.8|ARel=30|VMode=1|HiPass=30'''
SETS = {'one': ('videogame, the first twenty-four: three from every group', [
    ('Player One', LEAD, pulse(25) + f'|{SING}|Cutoff=6500|FEnv=.12|FDec=160|FSus=0', 'chip hook', 'A tune, then with drums and bass', 'The plain narrow pulse of a game melody, vibrato comes in late'),
    ('Twin Joystick', LEAD, pulse(12.5, '|O2Pan=-.45|O2Fine=-4|O3Wave=1|O3PW=50|O3Oct=2|O3Fine=4|O3Level=.55|O3Pan=.45') + f'|{SING}|Cutoff=6000|FEnv=.15|FDec=200|FSus=0', 'chip hook', 'A tune, then with drums and bass', 'Two different pulses, one on each side'),
    ('Duty Hopper', LEAD, pulse(31) + f'|{SING}|Cutoff=6500|FEnv=.1|FDec=160|FSus=0|L2Wave=3|L2Sync=10|L2To=8|L2Amt=.42', 'chip slow hook', 'A slower tune, then with drums and bass', 'The pulse jumps between narrow and full in sixteenths'),
    ('Minor Machine', ARP, 'O1Wave=1|Cutoff=4200|FEnv=0|SeqRate=7|SeqSteps=3|Pattern=0 3 7', 'chip minor', 'One key at a time, the synth plays the chord', 'A minor chord so fast that it becomes one buzzing note'),
    ('Major Rush', ARP, pulse(25) + '|Cutoff=4600|FEnv=0|SeqRate=6|SeqSteps=4|Pattern=0 4 7 12', 'chip major', 'One key at a time, the synth plays the chord', 'The bright one, up to the octave'),
    ('Attract Mode', ARP, 'O1Wave=1|O1Level=.65|O2Wave=1|O2PW=12.5|O2Oct=3|O2Level=.22|Cutoff=4000|FEnv=0|SeqMode=1|SeqRate=6|ArpOctaves=2|SeqSteps=16|Pattern=0', 'chip held', 'Held chords', 'Runs through the chord you hold, two octaves'),
    ('Triangle Floor', BASS, 'O1Wave=3|Wave=27|FType=1|Cutoff=2600|FEnv=.1|FDec=120|FSus=0', 'chip bass', 'A bass line, then with drums', 'The stepped triangle: round below, a fine buzz on top'),
    ('Dungeon Digger', BASS, pulse(25, '|O3Wave=2|O3Oct=2|O3Level=.5') + '|FType=4|Cutoff=850|Reso=.24|FEnv=.4|FDec=190|FSus=.12|FDrive=.3', 'chip bass', 'A bass line, then with drums', 'A narrow pulse that snaps shut on every note'),
    ('Cartridge Slap', BASS, 'O1Wave=3|Wave=35|O2Wave=2|O2Oct=2|O2Level=.3|FType=1|Cutoff=2200|Reso=.1|FEnv=.35|FDec=170|FSus=.1|DistType=0|DistDrive=.35|DistMix=.25', 'chip bass', 'A bass line, then with drums', 'The metallic slap bass of the 16-bit years'),
    ('Save Point', CHORD, pulse(25, '|O3Wave=1|O3PW=50|O3Oct=2|O3Fine=5|O3Level=.35|O2Pan=-.3|O3Pan=.3') + '|Cutoff=3800|FEnv=.15|FDec=220|FSus=.2', 'chip chords', 'Chords, then with drums and bass', 'Short, clean pulse chords'),
    ('Shop Counter', CHORD, 'O1Wave=3|Wave=29|O1Level=.8|Cutoff=3000|FEnv=.2|FDec=180|FSus=.1|ADec=300|ASus=.15', 'chip chords', 'Chords, then with drums and bass', 'A small stepped organ, soft enough to sit under a tune'),
    ('Final Round', CHORD, 'O1Wave=3|Wave=28|O2Wave=1|O2PW=12.5|O2Oct=3|O2Level=.25|O2Pan=.3|FType=4|Cutoff=1700|Reso=.18|FEnv=.32|FDec=260|FSus=.2', 'chip chords', 'Chords, then with drums and bass', 'A rough stepped saw with a filter that bites'),
    ('Pixel Sunrise', PAD, 'O1Level=0|O2Wave=1|O2PW=30|O2Oct=2|O2Level=.7|O2Pan=-.5|O2Fine=-5|O3Wave=1|O3PW=42|O3Oct=2|O3Level=.7|O3Pan=.5|O3Fine=5|LPwm=.3|LRate=.25|Cutoff=1700|FEnv=0', 'chip slow held', 'Held chords, the filter opens and closes', 'Two slow pulses, warm and wide'),
    ('Water Stage', PAD, 'O1Wave=3|Wave=33|O2Wave=4|O2Oct=2|O2Fine=7|O2Level=.6|O2Pan=.4|O1Pan=-.4|ChType=1|ChMix=.4|Cutoff=1500|FEnv=0', 'chip slow held', 'Held chords, the filter opens and closes', 'A stepped wave with a voice in it, under water'),
    ('Castle Fog', PAD, 'O1Wave=3|Wave=32|O2Wave=4|O2Oct=1|O2Level=.45|O3Wave=1|O3PW=15|O3Oct=2|O3Level=.2|O3Fine=6|FType=4|Cutoff=1000|Reso=.15|FEnv=0', 'chip slow held', 'Held chords, the filter opens and closes', 'The dark one, for an empty corridor'),
    ('Item Bell', BELL, 'O1Wave=3|Wave=30|Cutoff=6500|FEnv=.15|FDec=500|FSus=0', 'chip bells', 'A few notes, then with drums', 'A small bell in sixteen steps'),
    ('Crystal Cave', BELL, pulse(12.5, '|O3Wave=2|O3Oct=3|O3Level=.35') + '|Cutoff=3400|FEnv=.3|FDec=260|FSus=0|ADec=650|DlMix=.26|DlFeed=.48', 'chip bells', 'A few notes, then with drums', 'A thin pluck whose echo fills the cave'),
    ('Sixteen Bit Piano', KEYS, 'O1Wave=3|Wave=36|O1Level=.55|O2Wave=3|O2Oct=2|O2Level=.5|O3Wave=2|O3Oct=2|O3Fine=4|O3Level=.35|Cutoff=5000|FEnv=.25|FDec=420|FSus=.05|VelFilter=.5', 'chip keys', 'Chords, then with drums', 'The small glassy piano of a 16-bit cartridge'),
    ('Boss Corridor', RUN, pulse(25, '|O3Wave=2|O3Oct=2|O3Level=.5') + '|HiPass=35|FType=4|Cutoff=900|Reso=.25|FEnv=.28|FDec=160|FSus=.1|FDrive=.3|SeqSteps=16|Pattern=0! . 0 0- . 0 12 . 0! . 0 0- 10 . 12 .', 'chip run low', 'One key held, then with drums', 'A bass run on one root, the filter dives over four bars'),
    ('Level One', RUN, pulse(25) + '|Cutoff=2600|FEnv=.25|FDec=180|FSus=.1|SeqSteps=16|Pattern=0! . 7 . 12 7 . 0- 0! . 7 . 14 12 . 7-', 'chip run', 'One key held, then with drums', 'A light bouncing run with rests'),
    ('Bonus Stage', RUN, 'O1Wave=1|O1Level=.7|O2Wave=1|O2PW=12.5|O2Oct=3|O2Level=.25|Cutoff=2800|FEnv=.22|FDec=150|FSus=.1|SeqGate=45|SeqSteps=12|Pattern=0! 4 7 12! 7 4 0! 4 9 12! 9 4', 'chip run', 'One key held, then with drums', 'A cheerful run in twelve steps, it turns against the beat'),
    ('Loose Change', FX, pulse(25) + '|Cutoff=9000|ADec=480|ARel=300|SeqOn=1|SeqRate=3|SeqSteps=16|SeqGate=100|VMode=1|Pattern=0- 9! . . . . . . . . . . . . . .', 'game events', 'Six events on different keys', 'Something shiny picked up: two quick notes'),
    ('Toy Laser', FX, pulse(25) + '|Cutoff=8000|PEnv=24|FAtt=0|FDec=330|FSus=0|ADec=360|ARel=120', 'game events', 'Six events on different keys', 'A shot that falls fast: the lower the key, the bigger the gun'),
    ('Big Blast', FX, 'O1Level=0|O1Oct=0|NoiseLevel=1|NoiseKind=1|Cutoff=7000|PEnv=24|FAtt=0|FDec=1300|FSus=0|ADec=1500|ARel=900|RvMix=.2|RvDecay=2.4', 'game big events', 'Four events on different keys', 'Chip noise that sinks: low keys rumble, high keys crackle'),
])}
HOOK = ('chip hook', 'A tune, then with drums and bass'); SLOW = ('chip slow hook', 'A slower tune, then with drums and bass'); MIN = ('chip minor', 'One key at a time, the synth plays the chord'); MAJ = ('chip major', 'One key at a time, the synth plays the chord')
HELD = ('chip held', 'Held chords'); LINE = ('chip bass', 'A bass line, then with drums'); STAB = ('chip chords', 'Chords, then with drums and bass'); LONG = ('chip slow held', 'Held chords, the filter opens and closes'); RING = ('chip bells', 'A few notes, then with drums'); PLAY = ('chip keys', 'Chords, then with drums')
ONE = ('chip run', 'One key held, then with drums'); DEEP = ('chip run low', 'One key held, then with drums'); SIX = ('game events', 'Six events on different keys'); FOUR = ('game big events', 'Four events on different keys')
def two(a, b, cents=5, wide=.35, level=.6): return pulse(a, f'|O2Pan={-wide}|O2Fine={-cents}|O3Wave=1|O3PW={b}|O3Oct=2|O3Fine={cents}|O3Level={level}|O3Pan={wide}')
def drawn(w, more=''): return f'O1Wave=3|Wave={w}' + more
def jingle(p, rate=5, more=''): return f'|SeqOn=1|SeqRate={rate}|SeqSteps=16|SeqGate=90|VMode=1|Pattern={p}' + more
UP = '|L2Wave=5|L2To=1|L2Amt={}|L2Rate={}'
SETS['two'] = ('videogame, the second round: leads, fast chords, basses', [
    ('Coin Slot Hero', LEAD, pulse(50) + f'|{SING}|Cutoff=5200|FEnv=.15|FDec=180|FSus=0', *HOOK, 'The full, round square: the loudest voice of the machine'),
    ('Needle Pulse', LEAD, pulse(8) + f'|{SING}|HiPass=200|Cutoff=7000|FEnv=0', *HOOK, 'So narrow that it is almost a reed'),
    ('Octave Flip', LEAD, pulse(25) + f'|{SING}|Cutoff=5600|FEnv=0|SeqOn=1|SeqRate=5|SeqSteps=2|SeqGate=100|VMode=1|Pattern=0 12-', *HOOK, 'Every note trills with its octave'),
    ('Echo Channel', LEAD, pulse(25) + f'|{SING}|Cutoff=5600|FEnv=.1|FDec=150|FSus=0|ADec=420|ASus=.45|DlMix=.34|DlFeed=.5|DlRoute=0', *HOOK, 'The echo is part of the tune, as when one channel repeats another'),
    ('Dreamcade', LEAD, two(30, 44, 7, .55, .7) + f'|{SING}|LPwm=.12|Cutoff=4200|FEnv=.1|FDec=300|FSus=0|ARel=220|RvMix=.22|RvDecay=2.6', *SLOW, 'Two soft pulses far apart, for a title screen'),
    ('Glide Cart', LEAD, pulse(25) + f'|{SING}|VMode=2|Glide=70|Cutoff=5000|FEnv=0', *SLOW, 'One voice that slides from note to note'),
    ('Step Saw Hero', LEAD, drawn(28) + f'|{SING}|FType=4|Cutoff=3600|Reso=.12|FEnv=.2|FDec=240|FSus=.2', *HOOK, 'A saw drawn in sixteen steps, rough and proud'),
    ('Pocket Voice', LEAD, drawn(33) + f'|{SING}|Cutoff=5200|FEnv=.1|FDec=200|FSus=0', *SLOW, 'A stepped wave that almost sings'),
    ('Reed Runner', LEAD, drawn(32, '|O2Wave=1|O2PW=12.5|O2Oct=2|O2Fine=5|O2Level=.2') + f'|{SING}|Cutoff=4800|FEnv=.12|FDec=200|FSus=0', *HOOK, 'A hollow stepped reed with a thin pulse beside it'),
    ('Sixteen Bit Solo', LEAD, 'O1Level=0|O2Wave=5|O2Oct=2|O2Level=.7|O3Wave=1|O3PW=35|O3Oct=2|O3Fine=7|O3Level=.4' + f'|LRate=5.8|LPitch=30|LFade=300|VMode=2|Glide=35|FType=4|Cutoff=2900|Reso=.15|FEnv=.2|FDec=300|FSus=.3|DistType=3|DistDrive=.35|DistMix=.22', *SLOW, 'The solo voice of a racing game'),
    ('Flute Sprite', LEAD, 'O1Wave=2|O2Wave=3|O2Oct=3|O2Level=.12|NoiseLevel=.35|NoiseHit=1|NoiseKind=1' + f'|{SING}|Cutoff=4200|FEnv=0|AAtt=8|ARel=120|RvMix=.2', *SLOW, 'A soft triangle with a tiny puff at the start'),
    ('Metal Chip Lead', LEAD, 'O1Level=0|NoiseLevel=.8|NoiseKind=2|O2Wave=1|O2PW=50|O2Oct=2|O2Level=.45' + f'|{SING}|FType=1|Cutoff=2600|FEnv=.2|FDec=200|FSus=0', *HOOK, 'The buzzing metal noise of the chip, played as a tune'),
    ('Victory Lap', LEAD, two(25, 25, 6, .5, .7) + f'|O1Wave=1|O1Oct=1|O1Level=.25|{SING}|Cutoff=5400|FEnv=.15|FDec=200|FSus=0', *HOOK, 'A wide pair of pulses over their lower octave'),
    ('Wobbly Cartridge', LEAD, pulse(37) + '|LRate=6.4|LPitch=70|LFade=250|L2Wave=0|L2Rate=.7|L2To=1|L2Amt=.09|Cutoff=4200|FEnv=0|DistType=11|DistDrive=.25|DistMix=.18', *SLOW, 'A little out of tune, like a tired machine'),
    ('Snap Pulse', LEAD, pulse(18) + '|Cutoff=3600|FEnv=.35|FDec=90|FSus=.1|ADec=220|ASus=.3', *HOOK, 'Short and dry, every note snaps'),
    ('Fifth Player', LEAD, pulse(25, '|O3Wave=1|O3PW=25|O3Oct=2|O3Semi=7|O3Level=.4') + '|Cutoff=4600|FEnv=.12|FDec=180|FSus=0', *HOOK, 'Each note brings its fifth'),
    ('Moon Stage', LEAD, 'O1Wave=2|O2Wave=1|O2PW=12.5|O2Oct=2|O2Level=.22|LRate=5|LPitch=32|LFade=500|VMode=2|Glide=90|Cutoff=3800|FEnv=0|RvMix=.26|RvDecay=3|RvSize=.75|DlMix=.24', *SLOW, 'A lonely triangle, much air around it'),

    ('Suspense Counter', ARP, pulse(25) + '|Cutoff=3800|FEnv=0|SeqRate=7|SeqSteps=3|Pattern=0 5 7', *MIN, 'Neither major nor minor: it waits'),
    ('Minor Seventh Machine', ARP, 'O1Wave=1|Cutoff=3200|FEnv=0|SeqRate=7|SeqSteps=4|Pattern=0 3 7 10', *MIN, 'Four notes, darker and smoother'),
    ('Major Seventh Machine', ARP, pulse(25, '|O2Pan=0') + '|Cutoff=3600|FEnv=0|SeqRate=7|SeqSteps=4|Pattern=0 4 7 11', *MAJ, 'Four notes, warm and a little sad'),
    ('Octave Shiver', ARP, pulse(12.5) + '|Cutoff=5200|FEnv=0|SeqRate=7|SeqSteps=2|Pattern=0 12', *MIN, 'Only the octave, as fast as it goes'),
    ('Power Shiver', ARP, 'O1Wave=1|O1Level=.6|O2Wave=2|O2Oct=1|O2Level=.4|HiPass=70|Cutoff=3000|FEnv=0|SeqRate=6|SeqSteps=3|Pattern=0 7 12', *MIN, 'Root, fifth and octave over a low triangle'),
    ('Up And Over', ARP, pulse(25) + '|Cutoff=4200|FEnv=0|SeqRate=5|SeqSteps=6|Pattern=0! 3 7 12 7 3', *MIN, 'Up and down again, slow enough to count'),
    ('Sunny Side Up', ARP, 'O1Wave=1|O1Level=.7|Cutoff=3800|FEnv=.1|FDec=80|FSus=0|SeqRate=5|SeqSteps=6|Pattern=0! 4 7 12 7 4', *MAJ, 'The same path in major'),
    ('Fading Chord', ARP, pulse(25) + '|Cutoff=4600|FEnv=.1|FDec=500|FSus=0|SeqRate=7|SeqSteps=3|VMode=2|L2Amt=.1|Pattern=0 3~ 7~', *MIN, 'A fast chord that slides instead of jumping'),
    ('Two Player Arp', ARP, two(12.5, 50, 4, .6, .5) + '|Cutoff=3900|FEnv=0|SeqMode=1|SeqRate=6|SeqSteps=16|ArpOrder=2|ArpOctaves=1|Pattern=0', *HELD, 'Runs up and down your chord, one voice on each side'),
    ('Ticket Machine', ARP, pulse(20) + '|Cutoff=3600|FEnv=.2|FDec=60|FSus=0|SeqMode=1|SeqRate=5|SeqGate=45|SeqSteps=16|ArpOctaves=2|ArpOrder=0|Pattern=0', *HELD, 'Your chord in short dry dots'),
    ('Warp Tunnel', ARP, drawn(28) + '|FType=4|Cutoff=1500|Reso=.25|FEnv=0|L2Amt=.32|SeqMode=1|SeqRate=7|SeqSteps=16|ArpOctaves=3|ArpOrder=0|Pattern=0', *HELD, 'Your chord over three octaves through a slow filter'),
    ('Soft Triangle Arp', ARP, drawn(27) + '|Cutoff=5200|FEnv=0|SeqMode=1|SeqRate=6|SeqSteps=16|ArpOctaves=2|ArpOrder=0|Pattern=0|RvMix=.2', *HELD, 'The mild one, to lie under a tune'),
    ('Continue Screen', ARP, pulse(25) + '|Cutoff=3000|FEnv=.15|FDec=120|FSus=0|SeqMode=1|SeqRate=3|SeqGate=55|SeqSteps=16|ArpOctaves=2|ArpOrder=0|DlMix=.28|DlFeed=.45|Pattern=0', *HELD, 'Your chord in calm sixteenths with an echo'),
    ('Gated Gambler', ARP, 'O1Wave=1|O1Level=.7|O2Wave=1|O2PW=25|O2Oct=3|O2Level=.2|Cutoff=3700|FEnv=0|SeqRate=6|SeqSteps=12|Pattern=0! 3 7 0 3 7 . . . . . .', *MIN, 'Two quick rolls of a chord, then a gap: it grooves by itself'),
    ('Diminished Danger', ARP, pulse(25) + '|Cutoff=3400|FEnv=0|SeqRate=6|SeqSteps=4|Pattern=0 3 6 9', *MIN, 'The chord of a near miss'),

    ('Round Two Bass', BASS, pulse(50) + '|FType=1|Cutoff=1500|FEnv=.25|FDec=140|FSus=.1', *LINE, 'A plain square, warm at the bottom'),
    ('Pocket Sub', BASS, 'O1Level=0|O2Wave=2|O2Oct=2|O2Level=.9|FType=1|Cutoff=1400|FEnv=.15|FDec=60|FSus=0', *LINE, 'Smooth triangle, nearly all weight'),
    ('Side Scroller', BASS, pulse(12.5, '|O3Wave=2|O3Oct=2|O3Level=.6') + '|FType=4|Cutoff=1200|Reso=.15|FEnv=.3|FDec=130|FSus=.1|ADec=260|ASus=.2', *LINE, 'Short and thin over a triangle, it leaves room'),
    ('Turbine Cart', BASS, drawn(28, '|O2Wave=3|O2Oct=2|O2Level=.4') + '|FType=4|Cutoff=700|Reso=.22|FEnv=.32|FDec=260|FSus=.15|FDrive=.35', *LINE, 'A stepped saw with a deep note under it'),
    ('Wrench Bass', BASS, drawn(36, '|O2Wave=2|O2Oct=2|O2Level=.4') + '|FType=1|Cutoff=1300|FEnv=.4|FDec=110|FSus=.05', *LINE, 'A hollow metallic knock from the 16-bit years'),
    ('Lava Level', BASS, pulse(25, '|O3Wave=1|O3PW=50|O3Oct=1|O3Level=.45') + '|HiPass=48|FType=4|Cutoff=750|Reso=.2|FEnv=.2|FDec=400|FSus=.4|L2To=4|L2Wave=1|L2Sync=12|L2Amt=.25|DistType=0|DistDrive=.4|DistMix=.25', *LINE, 'Two pulses an octave apart, the filter rolls slowly'),
    ('Step Bass Growl', BASS, drawn(31) + '|FType=1|Cutoff=1800|FEnv=.2|FDec=240|FSus=.2|DistType=0|DistDrive=.45|DistMix=.35', *LINE, 'A stepped wave with a growl at its edge'),
    ('Trampoline', BASS, 'O1Level=0|O2Wave=2|O2Oct=2|O2Level=.9|O3Wave=1|O3PW=50|O3Oct=2|O3Level=.2|FType=1|Cutoff=1600|FEnv=0|FDec=70|FSus=0|PEnv=7|ADec=260|ASus=.1', *LINE, 'Each note drops in from above and bounces'),
    ('Slide Rule Bass', BASS, pulse(35, '|O3Wave=2|O3Oct=2|O3Level=.5') + '|VMode=2|Glide=60|FType=4|Cutoff=900|Reso=.2|FEnv=.25|FDec=200|FSus=.2', *LINE, 'Overlapping notes slide into each other'),
    ('Engine Room Eight', BASS, 'O1Level=0|NoiseLevel=.5|NoiseKind=2|O2Wave=2|O2Oct=2|O2Level=.9|FType=1|Cutoff=900|FEnv=.25|FDec=160|FSus=.1', *LINE, 'Metal noise at the pitch of the note over a triangle'),
    ('Octave Hopper', f'{BASS}|SeqOn=1|SeqRate=5|SeqSteps=4|SeqGate=90', pulse(25, '|O3Wave=2|O3Oct=2|O3Level=.5') + '|FType=1|Cutoff=1000|FEnv=0|Pattern=0! 0 12 12', *LINE, 'Each key flips to its octave and back'),
    ('Underground Tube', BASS, 'O1Wave=1|O1Level=.55|O2Wave=2|O2Oct=2|O2Level=.5|FType=2|Cutoff=700|Reso=.2|FEnv=.25|FDec=180|FSus=.1|LowEnd=.45', *LINE, 'Hollow middle and a clean low note under it'),
    ('Heavy Cartridge', BASS, pulse(40, '|O3Wave=0|O3Oct=2|O3Fine=6|O3Level=.35') + '|FType=4|Cutoff=600|Reso=.18|FEnv=.4|FDec=300|FSus=.2|FDrive=.45|LowEnd=.3|DistType=4|DistDrive=.4|DistMix=.25', *LINE, 'The fat one, for a boss that fills the screen'),
])
SETS['three'] = ('videogame, the third round: chords, pads, bells and keys, runs, game effects', [
    ('Town Theme Chords', CHORD, two(25, 40) + '|Cutoff=2600|FEnv=.12|FDec=300|FSus=.2|ADec=700|ASus=.5|ARel=160', *STAB, 'Friendly and round, notes stay a little longer'),
    ('Dot Matrix Stab', CHORD, pulse(12.5) + '|Cutoff=3400|FEnv=.25|FDec=90|FSus=0|ADec=130|ASus=0', *STAB, 'Tiny dry dots of a chord'),
    ('Neon Cabinet', CHORD, 'O1Level=0|O2Wave=0|O2Oct=2|O2Level=.6|O2Pan=-.4|O2Fine=-6|O3Wave=1|O3PW=30|O3Oct=2|O3Fine=6|O3Level=.6|O3Pan=.4|FType=4|Cutoff=1500|Reso=.16|FEnv=.3|FDec=320|FSus=.2|RvMix=.18', *STAB, 'A saw on the left, a pulse on the right'),
    ('Sixteen Bit Brass', CHORD, drawn(28, '|O2Wave=0|O2Oct=2|O2Fine=6|O2Level=.35') + '|FType=0|Cutoff=1300|FEnv=.32|FAtt=25|FDec=400|FSus=.4|ADec=900|ASus=.7|ARel=120', *STAB, 'The synthetic fanfare of a 16-bit cartridge'),
    ('Organ Grinder', CHORD, drawn(29, '|O2Wave=4|O2Oct=3|O2Level=.3') + '|LRate=6.2|LPitch=12|Cutoff=3600|FEnv=0|ADec=2000|ASus=.8|ARel=60', *STAB, 'A stepped organ with its octave, a slight shiver'),
    ('Fifth Block', CHORD, pulse(25, '|O3Wave=1|O3PW=25|O3Oct=1|O3Level=.35') + '|HiPass=90|Cutoff=2400|FEnv=.22|FDec=150|FSus=.1|ADec=260|ASus=.15', *STAB, 'Each key with its lower octave, blocky and dry'),
    ('Chorus Cabinet', CHORD, 'O1Wave=1|O1Level=.7|O2Wave=1|O2PW=25|O2Oct=2|O2Level=.4|ChType=1|ChMix=.45|Cutoff=2200|FEnv=.18|FDec=350|FSus=.3|ADec=800|ASus=.55|ARel=200', *STAB, 'Pulses through an old chorus'),
    ('Reverse Card', CHORD, two(20, 45) + '|Cutoff=2600|FEnv=0|AAtt=160|ADec=200|ASus=.6|ARel=30|RvMix=.2', *STAB, 'Chords that swell in and stop dead'),
    ('Metal Gate Chord', CHORD, drawn(36) + '|Cutoff=2100|FEnv=.28|FDec=240|FSus=.1|ADec=420|ASus=.2|ARel=140', *STAB, 'Glassy and hollow, with a hard edge'),

    ('Star Chart', PAD, drawn(30, '|O2Wave=1|O2PW=40|O2Oct=2|O2Level=.35|O2Fine=6') + '|FType=1|Cutoff=1800|FEnv=0|AAtt=260|RvMix=.32|RvDecay=4.5', *LONG, 'A bell without its stroke over a soft pulse'),
    ('Ice Stage', PAD, 'O1Level=0|O2Wave=1|O2PW=15|O2Oct=2|O2Level=.6|O2Pan=-.5|O3Wave=1|O3PW=15|O3Oct=3|O3Level=.25|O3Pan=.5|O3Fine=7|LPwm=.12|LRate=.3|FType=1|HiPass=260|Cutoff=2400|FEnv=0|RvMix=.32|RvDecay=4', *LONG, 'Thin, cold and wide'),
    ('Ending Credits', PAD, two(35, 48, 7, .5, .7) + '|O1Wave=2|O1Oct=1|O1Level=.35|ChType=1|ChMix=.35|Cutoff=1500|FEnv=0|AAtt=220', *LONG, 'The warm one, for when it is over'),
    ('Deep Space Idle', PAD, drawn(31, '|O2Wave=4|O2Oct=1|O2Level=.5|O2Fine=5') + '|FType=4|Cutoff=650|Reso=.22|FEnv=0|L2Amt=.4|AAtt=300|ARel=1600', *LONG, 'Low and slow, the filter dives far down'),
    ('Haunted Sprite', PAD, drawn(33, '|O2Wave=4|O2Oct=3|O2Level=.2') + '|LRate=4.6|LPitch=26|FType=1|Cutoff=1500|FEnv=0|PhMix=.35|PhRate=.12|AAtt=240', *LONG, 'A stepped voice that trembles'),
    ('Radio Static Pad', PAD, two(30, 45, 6, .5, .7) + '|NoiseLevel=.07|NoiseKind=1|O1Oct=3|Cutoff=1600|FEnv=0|DistType=11|DistDrive=.3|DistMix=.2', *LONG, 'Two pulses with a whisper of chip noise far behind'),
    ('Slow Shiver Pad', PAD, 'O1Wave=1|O1Level=.6|O2Wave=1|O2PW=25|O2Oct=3|O2Level=.15|SeqOn=1|SeqRate=5|SeqSteps=3|SeqGate=100|Pattern=0 7 12|VMode=0|Cutoff=1500|FEnv=0|AAtt=0|DlMix=.22', *LONG, 'Held notes run through their fifth and octave'),

    ('Menu Marimba', BELL, 'O1Wave=2|O2Wave=1|O2PW=50|O2Oct=4|O2Level=.12|Cutoff=4200|FEnv=.2|FDec=60|FSus=0|ADec=320|ARel=200', *RING, 'A soft wooden pluck for a menu'),
    ('Glass Coin', BELL, 'O1Level=0|O2Wave=3|O2Oct=2|O2Level=.7|O3Wave=3|O3Oct=4|O3Semi=7|O3Level=.22|Cutoff=9000|FEnv=0|ADec=1100|ARel=700', *RING, 'Two pure tones that make a small bell'),
    ('Sixteen Bit Bell', BELL, drawn(36, '|O1Oct=3|O1Level=.35|O2Wave=3|O2Oct=2|O2Level=.6') + '|Cutoff=5500|FEnv=.2|FDec=700|FSus=0|ADec=1500|ARel=900', *RING, 'Metallic at first, then only the round tone stays'),
    ('Pixel Harp', BELL, pulse(25, '|O3Wave=2|O3Oct=2|O3Level=.5') + '|Cutoff=2600|FEnv=.28|FDec=200|FSus=0|ADec=600|DlMix=.2', *RING, 'A plucked pulse with a rounder string under it'),
    ('Music Box Eight', BELL, 'O1Wave=2|O1Oct=3|O1Level=.7|O2Wave=1|O2PW=12.5|O2Oct=3|O2Level=.15|Cutoff=6500|FEnv=.1|FDec=100|FSus=0|ADec=700', *RING, 'A small box on a high shelf'),
    ('Raindrop Stage', BELL, pulse(50) + '|PEnv=-5|FDec=40|FAtt=0|FSus=0|Cutoff=3600|FEnv=0|ADec=220|DlMix=.32|DlFeed=.5', *RING, 'Drops that chirp up as they land'),
    ('Dusty Toy Piano', KEYS, 'O1Wave=2|O2Wave=1|O2PW=25|O2Oct=3|O2Level=.2|Cutoff=3600|FEnv=.25|FDec=180|FSus=0|ADec=800|DistType=11|DistDrive=.3|DistMix=.2', *PLAY, 'A toy piano sampled long ago'),
    ('Pulse Clav', KEYS, pulse(12.5) + '|FType=2|Cutoff=1100|Reso=.06|FEnv=.3|FDec=140|FSus=.1|ADec=500|ASus=.1|ARel=60', *PLAY, 'A narrow pulse played as a clavinet'),
    ('Step Organ Keys', KEYS, drawn(29) + '|Cutoff=3200|FEnv=0|ADec=3000|ASus=.8|ARel=60|LRate=6.4|LPitch=9', *PLAY, 'The plain stepped organ for whole hands'),
    ('Sixteen Bit Tines', KEYS, drawn(35, '|O1Level=.35|O2Wave=3|O2Oct=2|O2Level=.7|O3Wave=3|O3Oct=4|O3Level=.08') + '|Cutoff=3600|FEnv=.3|FDec=300|FSus=.05|VelFilter=.5|ChType=1|ChMix=.3|ADec=2200', *PLAY, 'An electric piano made of two sines'),
    ('Save Room Keys', KEYS, 'O1Wave=2|O2Wave=1|O2PW=30|O2Oct=2|O2Fine=5|O2Level=.25|Cutoff=1900|FEnv=.2|FDec=350|FSus=.1|ADec=1700|RvMix=.28|RvDecay=3', *PLAY, 'Quiet keys for a room where nothing can happen'),

    ('Chase Scene', RUN, pulse(25, '|O3Wave=2|O3Oct=2|O3Level=.5') + '|HiPass=35|FType=4|Cutoff=1000|Reso=.2|FEnv=.25|FDec=120|FSus=.1|SeqSteps=16|Pattern=0! 0- 12 0- 0 0- 12 0- 0! 0- 12 0- 0 10 12 .', *DEEP, 'Octaves that never stop running'),
    ('Stealth Mission', RUN, 'O1Level=0|O2Wave=2|O2Oct=2|O2Level=.8|O3Wave=1|O3PW=20|O3Oct=2|O3Level=.35|HiPass=35|FType=4|Cutoff=700|Reso=.25|FEnv=.3|FDec=150|FSus=.1|SeqSteps=16|Pattern=0! . . 0- . . 3 . 0! . . . 0- . -2 .', *DEEP, 'Few notes, long gaps'),
    ('Puzzle Clock', RUN, drawn(30) + '|Cutoff=2600|FEnv=.2|FDec=90|FSus=0|SeqGate=40|SeqSteps=16|Pattern=0! . 12 . 7 . 12 . 0! . 12 . 5 . 12 .', *ONE, 'A ticking pattern for thinking'),
    ('Turbo Lane', RUN, two(12.5, 50, 5, .5, .5) + '|Cutoff=2400|FEnv=.2|FDec=110|FSus=.1|SeqSteps=16|Pattern=0! 0- 0 7 0- 0 12 0- 0! 0- 0 7 10 7 12 .', *ONE, 'One root, wide and quick'),
    ('Snow Path', RUN, 'O1Wave=2|O2Wave=1|O2PW=25|O2Oct=3|O2Level=.15|Cutoff=3800|FEnv=0|ADec=340|SeqGate=70|SeqSteps=16|DlMix=.28|DlFeed=.45|Pattern=0! . 7 . 12 . 14 . 0 . 7 . 15 . 12 .', *ONE, 'Gentle steps with an echo behind them'),
    ('Alarm Level', RUN, pulse(25) + '|FType=4|Cutoff=1400|Reso=.28|FEnv=.15|FDec=100|FSus=.1|SeqRate=5|SeqSteps=16|Pattern=0! 0 0 0 1 1 1 1 0! 0 0 0 . . . .', *ONE, 'Two notes side by side, too fast to be calm'),
    ('Minecart Groove', RUN, drawn(28) + '|HiPass=40|FType=4|Cutoff=900|Reso=.22|FEnv=.28|FDec=140|FSus=.1|SeqSwing=22|SeqSteps=16|Pattern=0! . 0- 12 . 0 . 0- 0! . 0- 10 . 12 . 0-', *DEEP, 'It rattles along with a swing'),

    ('Spring Jump', FX, pulse(35) + '|Cutoff=8000|ADec=260|ARel=120' + UP.format(1, 4.5), *SIX, 'A hop: the pitch flies up an octave'),
    ('Power Up', FX, pulse(25) + '|Cutoff=8000|ADec=160|ARel=160' + jingle('0 4 7 12 2 6 9 14 4 8 11 16! . . . .'), *FOUR, 'Three steps higher and one bright end'),
    ('Power Drain', FX, pulse(25) + '|Cutoff=6500|ADec=160|ARel=160' + jingle('12! 9 7 4 10 7 5 2 7 4 2 0! . . . .'), *FOUR, 'The way back down'),
    ('Menu Blip', FX, pulse(50) + '|Cutoff=6000|ADec=55|ARel=30|DlMix=.05|RvMix=.05', *SIX, 'One short dry beep'),
    ('Talking Text', FX, pulse(25) + '|Cutoff=4500|ASus=.5|ADec=50|ARel=20|DlMix=.03|RvMix=.05' + jingle('0 . 1 0 . -1 0 2 . 0 0 . 1 -1 . 0', 3, '|SeqGate=45'), *FOUR, 'Hold a key and somebody chatters'),
    ('Low Health', FX, pulse(50) + '|Cutoff=4000|ASus=.9|ARel=30|DlMix=.05' + jingle('0! . 0 . . . . . 0! . 0 . . . . .', 3, '|SeqGate=70'), *FOUR, 'A warning that repeats while the key is down'),
    ('Teleporter', FX, pulse(25) + '|Cutoff=7000|ASus=.8|ADec=900|ARel=500|SeqOn=1|SeqRate=7|SeqSteps=4|SeqGate=100|VMode=1|Pattern=0 7 12 19|RvMix=.25' + UP.format(1, .8), *FOUR, 'A fast chord that rises as you hold it'),
    ('Hyper Drive', FX, 'O1Level=0|NoiseLevel=.35|NoiseKind=2|O2Wave=1|O2PW=25|O2Oct=2|O2Level=.6|Cutoff=6000|ASus=1|AAtt=20|ARel=500|RvMix=.2' + UP.format(1, .45), *FOUR, 'An engine that winds up over two seconds'),
    ('Tiny Explosion', FX, 'O1Level=0|O1Oct=1|NoiseLevel=1|NoiseKind=1|Cutoff=8000|PEnv=14|FAtt=0|FDec=260|FSus=0|ADec=320|ARel=200', *SIX, 'A small pop of chip noise'),
    ('Metal Clank', FX, 'O1Level=0|O1Oct=3|NoiseLevel=1|NoiseKind=2|Cutoff=9000|ADec=240|ARel=180|RvMix=.18', *SIX, 'A sword on a shield, tuned to the key'),
    ('Rolling Thunder Chip', FX, 'O1Level=0|O1Oct=0|NoiseLevel=1|NoiseKind=1|Cutoff=3000|ASus=.8|AAtt=60|ADec=2500|ARel=1400|L2Wave=4|L2Rate=9|L2To=1|L2Amt=.5|RvMix=.2', *FOUR, 'A long uneven rumble while the key is down'),
    ('Wrong Answer', FX, pulse(50, '|O3Wave=1|O3PW=50|O3Oct=2|O3Semi=1|O3Level=.6|O2Oct=1') + '|Cutoff=3500|ADec=420|ARel=80' + jingle('0! . 0 . . . . . . . . . . . . .', 3, '|SeqGate=85'), *FOUR, 'Two sour buzzes'),
    ('High Score', FX, two(25, 50, 4) + '|Cutoff=7000|ADec=330|ARel=400|RvMix=.2' + jingle('0! 0 0 . 5! . 4 . 5 . 9! . . . . .', 3), *FOUR, 'A small fanfare: hold the key to hear it all'),
    ('Try Again', FX, 'O1Wave=2|O2Wave=1|O2PW=25|O2Oct=2|O2Level=.3|Cutoff=5000|ADec=420|ARel=400|RvMix=.2' + jingle('7! . 6 . 5 . 3 . 0! . . . . . . .', 3), *FOUR, 'Four sad steps down'),
    ('Cartridge Kick', FX, 'O1Level=0|O2Wave=2|O2Oct=1|O2Level=1|HiPass=25|Cutoff=5000|FAtt=0|FDec=55|FSus=0|PEnv=24|ADec=190|ARel=60|DlMix=0|RvMix=0|VMode=1', *SIX, 'The kick made from a falling triangle'),
    ('Static Snare', FX, 'O1Level=0|O2Wave=2|O2Oct=2|O2Level=.5|NoiseLevel=.9|NoiseKind=1|O1Oct=3|HiPass=120|Cutoff=9000|FAtt=0|FDec=40|FSus=0|PEnv=10|ADec=150|ARel=60|DlMix=0|RvMix=.06', *SIX, 'Chip noise over a short triangle'),
    ('Static Hat', FX, 'O1Level=0|O1Oct=4|NoiseLevel=1|NoiseKind=1|HiPass=3500|Cutoff=14000|ADec=45|ARel=25|DlMix=0|RvMix=.03', *SIX, 'A tick of chip noise'),
])
# The owner after the first twenty-four: ten good, fourteen "a little bit more of 8-bit roughness". What makes them rough: fewer steps in time (Lo-fi) or in height (Bitcrush), the chip's metal loop on the note's own pitch, and a filter that lets more of it through.
NEARLY = ['Player One', 'Twin Joystick', 'Dungeon Digger', 'Cartridge Slap', 'Save Point', 'Shop Counter', 'Final Round', 'Pixel Sunrise', 'Water Stage', 'Castle Fog', 'Item Bell', 'Sixteen Bit Piano', 'Boss Corridor', 'Level One']
def rougher(base, own, much):  # much: 0 a little, 1 a lot
    words = dict(w.split('=', 1) for w in f'{base}|{own}'.split('|')); kind = int(words['Kind']); alone = kind in (0, 2) or words.get('VMode') in ('1', '2'); out = []
    if 'DistType' not in words or kind == 0: out.append(f"DistType={11 if alone and kind else 10}|DistDrive={((.04, .18) if alone and kind else (.36, .52))[much]}|DistMix={((.4, .6) if alone else (.45, .65))[much]}")
    if 'NoiseLevel' not in words: out.append(f"NoiseKind=2|NoiseLevel={((.24, .38) if kind == 2 else (.17, .3) if kind != 3 else (.1, .18))[much]}")
    out.append(f"Cutoff={round(min(12000, float(words['Cutoff']) * (1.25, 1.5)[much]))}"); return own + '|' + '|'.join(out)
WAYS = ('A little rougher', 'Much rougher')
if len(sys.argv) > 1 and sys.argv[1] == 'rough':
    some = [s for s in SETS['one'][1] if s[0] in NEARLY]
    with open('dev/run-117/chip-rough.txt', 'w') as f: f.write('# the fourteen that wanted more 8-bit roughness, two ways (1.20), made by tools/chip_120.py\n' + ''.join(f'Init@{n} {w}|{base}|{rougher(base, own, k)}\n' for n, base, own, *_ in some for k, w in enumerate(WAYS)) + DRUMS + '\n')
    with open('dev/run-117/chip-rough-page.txt', 'w') as f: f.write(''.join(f'{n}|{ph}|{what}|{how}|{";".join(WAYS)}\n' for n, _, _, ph, what, how in some))
    print(len(some)); sys.exit()
# The third verdict: ninety good, five wanted more 8-bit. Each comes two ways again.
def plus(crush, mix, metal, cutoff): return f'DistType=10|DistDrive={crush}|DistMix={mix}|NoiseKind=2|NoiseLevel={metal}|Cutoff={cutoff}'
GRITTY = {
    'Chase Scene': ('Rougher', plus(.6, .8, .38, 2400) + '|O2PW=12.5', 'Roughest', plus(.68, .95, .5, 3600) + '|O2PW=12.5|Reso=.1|RvMix=.05|DlMix=.08'),
    'Chorus Cabinet': ('Rougher', plus(.55, .75, .22, 4200) + '|ChMix=.28|O2PW=12.5|O2Level=.6', 'Roughest', plus(.64, .9, .3, 6500) + '|ChMix=.15|O1Level=.4|O2PW=12.5|O2Level=.8|RvMix=.07'),
    'Reverse Card': ('Rougher', plus(.55, .75, .24, 4800) + '|O2PW=12.5|O3PW=25', 'Roughest', plus(.64, .9, .32, 7000) + '|O2PW=12.5|O3PW=25|AAtt=110|RvMix=.08'),
    'Organ Grinder': ('8-bit', plus(.6, .85, .26, 7000) + '|LPitch=0|O1Level=.6|O2Wave=1|O2PW=12.5|O2Oct=2|O2Level=.6|O3Wave=1|O3PW=25|O3Oct=3|O3Level=.3|RvMix=.06', '16-bit', 'DistType=11|DistDrive=.2|DistMix=.7|NoiseKind=2|NoiseLevel=.14|Cutoff=8000|LPitch=0|Wave=36|O1Level=.7|O2Wave=4|O2Oct=3|O2Level=.35|O3Wave=1|O3PW=50|O3Oct=1|O3Level=.3|RvMix=.1'),
    'Step Organ Keys': ('Rougher', plus(.58, .8, .22, 6000) + '|LPitch=0|O2Wave=1|O2PW=25|O2Oct=2|O2Level=.35', 'Roughest', plus(.68, .95, .3, 9000) + '|LPitch=0|O2Wave=1|O2PW=12.5|O2Oct=2|O2Level=.6|RvMix=.06'),
}
if len(sys.argv) > 1 and sys.argv[1] == 'grit':
    some = [s for s in SETS['three'][1] if s[0] in GRITTY]
    with open('dev/run-117/chip-grit.txt', 'w') as f: f.write('# the five that wanted more 8-bit, two ways (1.20), made by tools/chip_120.py\n' + ''.join(f'Init@{n} {GRITTY[n][k]}|{base}|{own}|{GRITTY[n][k + 1]}\n' for n, base, own, *_ in some for k in (0, 2)) + DRUMS + '\n')
    with open('dev/run-117/chip-grit-page.txt', 'w') as f: f.write(''.join(f'{n}|{ph}|{what}|{how}|{GRITTY[n][0]};{GRITTY[n][2]}\n' for n, _, _, ph, what, how in some))
    print(len(some)); sys.exit()
# The owner's picks: much rougher for Boss Corridor, Level One, Dungeon Digger and Save Point, a little rougher for the other ten. So the runs, the basses made of pulses and the chords of two pulses get much of it,
# the rest a little. The fast chords, the game effects and the triangle basses were good as they were.
MUCH = {'Dungeon Digger', 'Save Point', 'Side Scroller', 'Lava Level', 'Slide Rule Bass', 'Octave Hopper', 'Heavy Cartridge', 'Round Two Bass', 'Town Theme Chords', 'Fifth Block', 'Dot Matrix Stab'}
SMOOTH = {'Player One': 0, 'Duty Hopper': 1, 'Triangle Floor': 1, 'Crystal Cave': 1, 'Bonus Stage': 1, 'Pocket Sub': 1, 'Trampoline': 1}
PICKED = {'Chase Scene': 1, 'Chorus Cabinet': 1, 'Step Organ Keys': 1, 'Reverse Card': 3, 'Organ Grinder': 3}  # which way of GRITTY
def edge(n, base, own): return own + '|' + GRITTY[n][PICKED[n]] if n in PICKED else own if base in (ARP, FX) or SMOOTH.get(n) else rougher(base, own, int(n in MUCH or base == RUN))
if __name__ == '__main__':
    r = sys.argv[1]; about, sounds = SETS[r]; names = [s[0] for s in sounds]; assert len(set(names)) == len(names)
    with open(f'dev/run-117/chip-{r}.txt', 'w') as f: f.write(f'# {about} (1.20), made by tools/chip_120.py\n' + ''.join(f'Init@{n}|{base}|{edge(n, base, own)}\n' for n, base, own, *_ in sounds) + DRUMS + '\n')
    with open(f'dev/run-117/chip-{r}-page.txt', 'w') as f: f.write(''.join(f'+{n}|{ph}|{what}|{how}\n' for n, _, _, ph, what, how in sounds))
    print(len(sounds), 'sounds')
