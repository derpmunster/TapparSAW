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
if __name__ == '__main__':
    r = sys.argv[1]; about, sounds = SETS[r]; names = [s[0] for s in sounds]; assert len(set(names)) == len(names)
    with open(f'dev/run-117/chip-{r}.txt', 'w') as f: f.write(f'# {about} (1.20), made by tools/chip_120.py\n' + ''.join(f'Init@{n}|{base}|{own}\n' for n, base, own, *_ in sounds) + DRUMS + '\n')
    with open(f'dev/run-117/chip-{r}-page.txt', 'w') as f: f.write(''.join(f'+{n}|{ph}|{what}|{how}\n' for n, _, _, ph, what, how in sounds))
    print(len(sounds), 'sounds')
