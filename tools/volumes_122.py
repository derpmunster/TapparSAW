#!/usr/bin/env python3
"""1.22: presets as loud as their neighbors. Reads the two tables that dev/bench/volumes122.cpp and dev/bench/loud117.cpp (HARD=0.8) print and writes how far each preset that
stands out goes up or down; with --write it also changes the trims in engine/Presets.h (once: afterwards measure again).
  python3 tools/volumes_122.py <volumes.txt> <loud.txt> [--write] > dev/run-117/volumes-122.txt
With --only Digital just that subcategory moves, new sounds that were leveled in other phrases (1.24).
A preset is compared with its own kind played in the same way (one key, a chord, a pattern or a phrase). Up to 2 dB away from the middle is character and stays; what is further away
comes back to 1.5 dB. Acoustic pianos come to one level. Nothing goes up so far that five keys at velocity .8 reach the limiter by more than 3 dB. Projects save their own level."""
import re, statistics as st, sys
from collections import defaultdict
vol = [l.rstrip('\n').split('|') for l in open(sys.argv[1])]; peak = {l.split('|')[0]: float(l.split('|')[3]) for l in open(sys.argv[2])}
groups = defaultdict(list)
for r in vol: groups[(r[0], r[3])].append(r)
def middle(r, i): g = groups[(r[0], r[3])]; g = g if len(g) >= 20 else [x for x in vol if x[0] != '0' and x[3] == r[3]]; return st.median(float(x[i]) for x in g)
src = open('engine/Presets.h', encoding='utf-8').read(); moves = []; only = sys.argv[sys.argv.index('--only') + 1] if '--only' in sys.argv else ''
for r in vol:
    if only and r[2] != only: continue
    name, kind, way, model = r[1], int(r[0]), r[3], int(r[4]); one = float(r[6]) - middle(r, 6); chord = float(r[9]) - middle(r, 9) if way in ('poly', 'pattern') else one
    if way == 'poly' and one - chord > 6: one = chord                              # a driven guitar: one string rings on under the drive, chords are what it is for
    if kind == 5 and re.search('Build|Lift|Rise|Drop|Whoosh|Siren', name): continue   # a riser's level is its course
    off = (one + chord) / 2; limit = 4 if kind == 5 or 'Dead' in name or 'Muted' in name else 7
    if kind == 7 and model in (4, 5, 6) and way == 'poly': by = -18.2 - float(r[6]) if float(r[6]) < -18.2 else 0   # grand, upright, felt
    else: by = 0 if abs(off) <= 2 else -off + (1.5 if off > 0 else -1.5)
    by = max(-limit, min(limit, by)); by = min(by, max(0, 3 - peak[name])) if by > 0 else by
    a = src.index('"%s", {{' % name); b = src.index('\n', a); m = list(re.finditer(r'\}\}, "[^"]*", (?:-?\d+), (?:-?\d+), (-?[\d.]+)f?', src[a:b])); assert len(m) == 1, name; now = float(m[0][1]); by = min(by, 12 - now)
    if abs(by) < .5: continue
    new = ('%.2f' % (now + by)).rstrip('0').rstrip('.'); new = new + 'f' if '.' in new else new; e = a + m[0].end(1); e += src[e] == 'f'; src = src[:a + m[0].start(1)] + new + src[e:]
    moves.append((kind, name, by, off)); 
for k, n, by, off in sorted(moves, key=lambda x: (x[0], x[2])): print('%s|%+.1f' % (n, by))
print('%d presets: %d up, %d down' % (len(moves), sum(m[2] > 0 for m in moves), sum(m[2] < 0 for m in moves)), file=sys.stderr)
if '--write' in sys.argv: open('engine/Presets.h', 'w', encoding='utf-8').write(src)
