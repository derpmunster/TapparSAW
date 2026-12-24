# Writes engine/PresetCharacter.h from dev/bench/character.cpp (1.11): what each built-in preset measures like, for the browser's
# character words (engine/Browse.h, traitsOf) and "More like this". Brightness is ranked within the preset's role; width, movement,
# dirt and punch are put on 0..100 against fixed marks, so one preset's numbers do not move when others change.
#   python3 tools/character_111.py            builds the bench, runs it in four lanes, writes the header and prints the counts
import os, subprocess, sys, math
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(root)
exe = '/tmp/character'
subprocess.run(['g++', '-std=c++17', '-O2', '-w', '-I.', 'dev/bench/character.cpp', 'engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', '-lpthread', '-o', exe], check=True)
lanes = 4; procs = [subprocess.Popen([exe, str(l), str(lanes)], stdout=subprocess.PIPE, text=True) for l in range(lanes)]
head = 'name,cat,seq,centroid,side,motion,dirt,attack,stand'.split(','); rows = []
for p in procs:
    out, _ = p.communicate()
    for line in out.splitlines():
        if line.startswith('name,'): continue
        rows.append(dict(zip(head, line.rsplit(',', 8))))
clamp = lambda v: int(max(0, min(100, round(v))))
by_cat = {}
for r in rows: by_cat.setdefault(int(r['cat']), []).append(float(r['centroid']))
for c in by_cat: by_cat[c].sort()
def rank(c, v): s = by_cat[c]; below = sum(1 for x in s if x < v); same = sum(1 for x in s if x == v); return 100 * (below + .5 * same) / len(s)
out = []
for r in rows:
    c = int(r['cat']); att = max(float(r['attack']), 1.0)
    bright = clamp(rank(c, float(r['centroid'])))
    wide = clamp(float(r['side']) / .4 * 100)                       # .24 of the energy in the difference is 60
    motion = clamp((float(r['motion']) - .3) / 2 * 100)             # 1.5 is 60
    dirt = clamp((float(r['dirt']) + 30) / 24 * 100)                # -30 dB is 0, -13 dB is 71, -6 dB is 100
    fast = (math.log10(250) - math.log10(att)) / (math.log10(250) - math.log10(4)) * 100  # 4 ms is 100, 250 ms is 0 (400 until 1.16, when the time was taken to 90 %)
    punch = clamp(.6 * max(0, min(100, fast)) + .4 * max(0, min(100, float(r['stand']) / 15 * 100)))
    out.append((r['name'], bright, wide, motion, dirt, punch))
order = {}; import re
for i, m in enumerate(re.finditer(r'\{\d+, \d+, "((?:[^"\\]|\\.)*)"', open('engine/Presets.h', encoding='utf-8').read())): order.setdefault(m.group(1), i)
out.sort(key=lambda t: order.get(t[0], 1e9))
def esc(n): return n.replace('\\', '\\\\').replace('"', '\\"')
with open('engine/PresetCharacter.h', 'w', encoding='utf-8', newline='\n') as f:
    f.write('// What each built-in preset measures like, for the preset browser\'s character words and "More like this" (since 1.11).\n')
    f.write('// Written by tools/character_111.py from dev/bench/character.cpp: run it again after changing presets, never edit by hand.\n')
    f.write('#pragma once\n#include <cstdint>\nnamespace engine {\n')
    f.write('// 0..100. bright: rank within the preset\'s role. wide, motion, dirt, punch: against fixed marks (see the script).\n')
    f.write('struct Character { const char* name; uint8_t bright, wide, motion, dirt, punch; };\n')
    f.write('inline const Character kCharacter[] = {\n')
    for n, *v in out: f.write('    {"%s", %d, %d, %d, %d, %d},\n' % (esc(n), *v))
    f.write('};\n} // namespace engine\n')
words = [('Dark', lambda t: t[1] <= 20), ('Bright', lambda t: t[1] >= 80), ('Wide', lambda t: t[2] >= 60), ('Moving', lambda t: t[3] >= 60), ('Dirty', lambda t: t[4] >= 70), ('Punchy', lambda t: t[5] >= 75), ('Soft', lambda t: t[5] <= 20)]
print(len(out), 'presets measured;', ', '.join('%s %d' % (w, sum(1 for t in out if f(t))) for w, f in words))
