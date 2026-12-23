"""1.16: the 67 acoustic piano presets, in steps. Run from the repository root.

    python3 tools/pianos_116.py --layer            # the recorded Morph layer off, in every one of them
    python3 tools/pianos_116.py --rooms            # shorter, quieter rooms: a note that has died away must not go on in the hall alone (once: it multiplies)
    python3 tools/pianos_116.py --presets          # what single presets need for their idea (CHANGES below; may run again)
    python3 tools/pianos_116.py --even now         # neighbours at one loudness (Part 5): what `p116 loud` printed for this version; run both again until it changes nothing
    python3 tools/pianos_116.py --level then now   # each preset's level moved so that it is as loud as it was ("then" and "now": what `p116 loud` printed for 1.15.0 and for this version)

The measuring is dev/bench/pianos116.cpp, the log dev/LEDGER-116.md."""
import sys
from rows_116 import Rows

PIANOS = (4, 5, 6)  # Grand, Upright, Felt

def pianos(r): return [n for n in r.names if r.model(n) in PIANOS]

def layer_off(r):
    for n in pianos(r):
        r.put(n, MMode=None, MAmount=None, MStrike=None); r.r[n]['morph'] = '0'

# presets whose idea is the long hall keep it; the echoes stand still there too
HALLS = {'Hall of Keys', 'Resonant Piano Drone', 'Piano Rain', 'Frozen Felt', 'Distant Felt', 'Piano Pad', 'Cinematic Grand', 'Cinematic Felt', 'Memory Piano', 'Dub Piano', 'Shimmer Piano', 'Reverse Piano'}

def rooms(r):
    for n in pianos(r):
        d, m = r.num(n, 'RvDecay'), r.num(n, 'RvMix'); felt = r.model(n) == 6
        if n in HALLS or d < 1.7: continue
        r.put(n, RvDecay=round(d * (.62 if felt else .85), 2), RvMix=round(m * (.75 if felt else .85), 3))

# where each preset's microphones stand (the Mics setting): over the strings, at the player's ears, across the room; every other one by the open lid
CLOSE = {'Grand Close Mics', 'Felt Close Mics', 'Upright Panel Off', 'Upright Open Top', 'Intimate Felt', 'Dusty Upright'}
PLAYER = {'Grand Player Seat', 'Pop Grand', 'Ballad Grand', 'Pop Ballad Piano', 'Bright Studio Grand', 'Radio Grand', 'Soft Grand', 'Lo-fi Grand', 'Toy Grand', 'Piano Bass', 'Piano Ostinato', 'Upright Piano', 'Upright Bounce', 'Honky-Tonk', 'Tack Piano',
          'Lo-fi Upright', 'Disco Upright', 'Felt Piano', 'Felt Low Keys', 'Felt Pulse', 'Felt Pluck', 'Felt Arp', 'Felt Lullaby', 'Rainy Felt', 'Study Felt', 'Cinematic Felt', 'Glass Felt', 'Trap Felt'}
ACROSS = {'Grand Hall Seat', 'Hall of Keys', 'Stadium Piano', 'Upright Across Room', 'Felt Across Room', 'Distant Felt'}

def places(r):
    for n in pianos(r): r.put(n, Mics=0 if n in CLOSE else 1 if n in PLAYER else 3 if n in ACROSS else None)
    assert all(n in r.r and r.model(n) in PIANOS for n in CLOSE | PLAYER | ACROSS)

CHANGES = {
    # out of tune on purpose: Shimmer now counts in real cents between the strings of a key, from pure over a well-tuned piano (one cent, the middle) to a honky-tonk (14 cents)
    'Toy Grand': dict(Ins4=.82), 'Tack Piano': dict(Ins4=.85, Ins5=.7),
    # the place decides how much of the hands is heard now, so the Noise knob goes back to about its middle where it stood in for a place
    'Grand Close Mics': dict(Ins5=.4), 'Felt Close Mics': dict(Ins5=.7), 'Upright Panel Off': dict(Ins5=.5), 'Upright Open Top': dict(Ins5=.45), 'Intimate Felt': dict(Ins5=.65), 'Dusty Upright': dict(Ins5=.55), 'Rainy Felt': dict(Ins5=.6),
    'Grand Hall Seat': dict(Ins5=.35), 'Upright Back Mics': dict(Ins5=.35), 'Upright Across Room': dict(Ins5=.4), 'Felt Across Room': dict(Ins5=.55), 'Distant Felt': dict(Ins5=.55), 'Soft Grand': dict(Ins5=.3), 'Frozen Felt': dict(Ins5=.5, Ins4=.58, E1G=-2.5),
    # Part 5. A felt piano is an old upright: tuned as purely as a concert grand, its few overtones faded as straight as an electric piano's (their level wobbled by 1.2 dB, on recorded pianos by 2.6 to 4.1), and a listening program said so
    'Felt Piano': dict(Ins4=.53), 'Felt Low Keys': dict(Ins4=.48), 'Felt Pulse': dict(Ins4=.53), 'Felt Pluck': dict(Ins4=.53), 'Felt Arp': dict(Ins4=.53), 'Piano Rain': dict(Ins4=.54), 'Study Felt': dict(Ins4=.58), 'Cinematic Felt': dict(Ins4=.54), 'Glass Felt': dict(Ins4=.55),
    'Trap Felt': dict(Ins4=.54), 'Felt Lullaby': dict(Ins4=.53), 'Piano Pad': dict(Ins4=.55),
    # and two old uprights whose low strings swam: still out of tune, not in a chorus
    'Lo-fi Upright': dict(Ins4=.64),
    # the synth's layer goes with the piano when the pedal comes up
    'Saw Piano': dict(ARel=600), 'Hybrid Grand': dict(ARel=700), 'Shimmer Piano': dict(ARel=900), 'Glass Felt': dict(ARel=700, Ins4=.55), 'Grand Chord Hit': dict(ARel=500),
    # one steady low tone (Low end) under the note, not that and an old sub oscillator an octave under it, at 18 to 27 Hz
    'Piano Bass': dict(SubLevel=None),
    # the squeezed ones: the compressor let the first 15 to 40 ms of every blow through, so they peaked like the others and were 4 to 6 dB softer
    **{n: dict(C1Att=20, C2Att=12, C3Att=5) for n in ('House Grand', 'Rave Piano', 'House Piano Chords', 'Bright Studio Grand', 'Upright Bounce')}, 'Jungle Piano': dict(C1Att=8, C2Att=5, C3Att=2), 'Garage Piano': dict(C1Att=8, C2Att=5, C3Att=2),
}
# the same presets named twice above: the first and the second line together
for n, c in (('Intimate Felt', dict(Ins4=.5)), ('Distant Felt', dict(Ins4=.56)), ('Rainy Felt', dict(Ins4=.53)), ('Felt Close Mics', dict(Ins4=.53)), ('Felt Across Room', dict(Ins4=.55, RvMix=.3, E1F=230, E1G=-2)), ('Dusty Upright', dict(Ins4=.63)),
    ('Bright Studio Grand', dict(Ins1=.8))): CHANGES[n].update(c)  # so hard a hammer made its low keys an effect to the listening program

# the eight that play by themselves play a part for two hands (tools/keys_116.txt), not a row of steps, each at the loudness of the guitars that play by themselves (-18.6 LUFS; the felt ones 1 to 2 dB under it, the rain is sparse), and with room for what you play on them yourself. Projects saved with the old rows keep their steps
PARTS = {'Piano Arp': -.7, 'Piano Ostinato': -2.4, 'House Piano Chords': -2, 'Upright Bounce': 1, 'Felt Pulse': -.7, 'Felt Arp': .8, 'Piano Rain': .4, 'Felt Lullaby': .4}
def parts(r):
    for n, dB in PARTS.items(): r.put(n, **{k: None for k in ('SeqOn', 'SeqRate', 'SeqSteps', 'SeqGate', 'SeqSwing', 'SeqMode', 'ArpOrder', 'ArpOctaves', 'ArpRepeat')}); r.r[n]['pattern'] = ''; r.trim(n, dB)  # the flag stays: it plays by itself

# one loudness for what a player swaps one for the other: every piano of the Keys, and the chord hit. Quieter ones come up as far as their peaks allow, louder ones come down; what lies between stays
LOW, HIGH, PEAK = -17.9, -16.4, 1.15
def even(r, now):
    for l in open(now):
        n, a, b = l.rstrip('\n').split('\t'); a, b = float(a), float(b)
        if n in r.r and r.r[n]['seq'] == '0' and r.r[n]['cat'] in ('1', '7'):
            d = min(LOW - a, max(0, PEAK - b)) if a < LOW else HIGH - a if a > HIGH else 0
            if abs(d) >= .1: r.trim(n, float(r.r[n]['trim']) + d); print('%-22s %+.1f dB' % (n, d))

def level(r, then, now):
    read = lambda p: {a[0]: float(a[1]) for a in (l.rstrip('\n').split('\t') for l in open(p)) if len(a) > 1}
    a, b = read(then), read(now)
    for n in pianos(r):
        if n in a and n in b and abs(a[n] - b[n]) >= .05: r.trim(n, float(r.r[n]['trim']) + a[n] - b[n])

if __name__ == '__main__':
    r = Rows(); v = sys.argv[1:]; print(len(pianos(r)), 'acoustic pianos')
    if v and v[0] == '--layer': layer_off(r)
    elif v and v[0] == '--rooms': rooms(r)
    elif v and v[0] == '--presets': [r.put(n, **c) for n, c in CHANGES.items()]; places(r); parts(r)
    elif len(v) == 2 and v[0] == '--even': even(r, v[1])
    elif len(v) == 3 and v[0] == '--level': level(r, v[1], v[2])
    else: raise SystemExit(__doc__)
    print(r.save(), 'rows changed')
