"""1.16: the 67 acoustic piano presets, in steps. Run from the repository root.

    python3 tools/pianos_116.py --layer            # the recorded Morph layer off, in every one of them
    python3 tools/pianos_116.py --rooms            # shorter, quieter rooms: a note that has died away must not go on in the hall alone (once: it multiplies)
    python3 tools/pianos_116.py --presets          # what single presets need for their idea (CHANGES below; may run again)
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

CHANGES = {
    # out of tune on purpose: Shimmer now counts in real cents between the strings of a key, from pure over a well-tuned piano (one cent, the middle) to a honky-tonk (14 cents)
    'Toy Grand': dict(Ins4=.82), 'Tack Piano': dict(Ins4=.85),
}

def level(r, then, now):
    read = lambda p: {a[0]: float(a[1]) for a in (l.rstrip('\n').split('\t') for l in open(p)) if len(a) > 1}
    a, b = read(then), read(now)
    for n in pianos(r):
        if n in a and n in b and abs(a[n] - b[n]) >= .05: r.trim(n, float(r.r[n]['trim']) + a[n] - b[n])

if __name__ == '__main__':
    r = Rows(); v = sys.argv[1:]; print(len(pianos(r)), 'acoustic pianos')
    if v and v[0] == '--layer': layer_off(r)
    elif v and v[0] == '--rooms': rooms(r)
    elif v and v[0] == '--presets': [r.put(n, **c) for n, c in CHANGES.items()]
    elif len(v) == 3 and v[0] == '--level': level(r, v[1], v[2])
    else: raise SystemExit(__doc__)
    print(r.save(), 'rows changed')
