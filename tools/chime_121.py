"""Chime at 0 for the presets that mean to be a real acoustic piano (1.21): the owner found Ballad Grand most natural that way.
House, rave, lo-fi, toy and effect pianos keep 100 %. The names: dev/run-117/chime-121.txt. Loudness changes by .12 dB at most (dev/bench/chime121.cpp), so Trim stays.
Run once from the root; a second run changes nothing."""
import re
names = open('dev/run-117/chime-121.txt', encoding='utf-8').read().split('\n')
names = {n for n in names if n}
lines, done = open('engine/Presets.h', encoding='utf-8').read().split('\n'), 0
for i, l in enumerate(lines):
    m = re.match(r'    \{\d+, \d, "([^"]+)", \{', l)
    if not m or m[1] not in names or '{Ring, ' in l: continue
    assert re.search(r'\{InsModel, [456]\}', l), m[1]
    assert l.count('}}, "') == 1, m[1]
    lines[i] = l.replace('}}, "', '}, {Ring, 0}}, "'); done += 1
open('engine/Presets.h', 'w', encoding='utf-8').write('\n'.join(lines))
print(done, 'of', len(names), 'presets changed')
