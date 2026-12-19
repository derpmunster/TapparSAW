#!/usr/bin/env python3
"""1.8.2, the owner: "Amend most pad sounds that have distortion to have less of it and use different types of distortion for the pads".
Ten pads use the Distortion effect (three plain Warm, four Tape) and fifteen push the filter's drive past 20 %, all with the Soft type.
This lowers every one of them by about 40 % and spreads the types by what each pad is. Run once from the repository root, then
python3 tools/finish_14.py --level <the names it prints>."""
import re, sys
sys.path.insert(0, 'tools')
from recipes import *
WARM_, TUBE_, TAPE_, LOFI_, CONSOLE, TRANSFORMER, EXCITER, SQUASH = 0, 3, 4, 11, 12, 13, 14, 17
DIST = {  # name: (type, mix)
    'Vinyl Pad': (LOFI_, .3), 'Tape Cathedral': (TAPE_, .3), 'Tape Memories': (TAPE_, .28), 'Grit Bed': (TRANSFORMER, .25), 'Pressure Front': (CONSOLE, .25),
    'Dark Cinema': (SQUASH, .2), 'Ember Glow': (EXCITER, .2), 'Warm Blanket': (WARM_, .15), 'Sunken City': (TUBE_, .14), 'Warm Analogue': (TAPE_, .1)}
WARMDRIVE = ('Ember Glow', 'Warm Analogue', 'Warm Blanket', 'Tape Memories', 'Tape Cathedral', 'Dusk', 'Deep Horizon')  # filter drive type Warm (1); the rest stay Soft
t = open('engine/Presets.h', encoding='utf-8').read(); done = []
def put(row, k, v):
    v = num(v); m = re.search(r'\{%s, [-\d.]+f?\}' % k, row)
    return row[:m.start()] + '{%s, %s}' % (k, v) + row[m.end():] if m else row.replace('}}, "', '}, {%s, %s}}, "' % (k, v), 1)
for m in list(re.finditer(r'^    \{3, \d, "([^"]+)", .*$', t, re.M)):
    name, row = m[1], m[0]; new = row
    if name in DIST: new = put(put(new, 'DistType', DIST[name][0]), 'DistMix', DIST[name][1])
    d = re.search(r'\{FDrive, ([\d.]+)f?\}', row)
    if d and float(d[1]) > .2:
        new = put(new, 'FDrive', round(float(d[1]) * .65, 2))
        if name in WARMDRIVE: new = put(new, 'FDriveType', 1)
    if new != row: t = t.replace(row, new); done.append(name)
open('engine/Presets.h', 'w', encoding='utf-8').write(t); print(' '.join('"%s"' % n for n in done))
