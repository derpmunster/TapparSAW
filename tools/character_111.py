# Writes engine/PresetCharacter.h from dev/bench/character.cpp (1.11): what each built-in preset measures like, for the browser's
# character words (engine/Browse.h, traitsOf) and "More like this". Brightness is ranked within the preset's role; width, movement,
# dirt and punch are put on 0..100 against fixed marks, so one preset's numbers do not move when others change.
#   python3 tools/character_111.py            builds the bench, runs it in four lanes, writes the header and prints the counts
# What it measured is kept in /tmp/character-rows.json, so that after a change of a few presets only those are played again (all of them when the engine has changed).
import hashlib, json, os, re, subprocess, sys, math
from concurrent.futures import ThreadPoolExecutor
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(root)
exe = '/tmp/character'
subprocess.run(['g++', '-std=c++17', '-O2', '-w', '-I.', 'dev/bench/character.cpp', 'engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', '-lpthread', '-o', exe], check=True)
lanes = 4; head = 'name,cat,seq,centroid,side,motion,dirt,attack,stand'.split(','); kept = '/tmp/character-rows.json'
sources = ['dev/bench/character.cpp'] + sorted('engine/' + f for f in os.listdir('engine') if f not in ('Presets.h', 'PresetTags.h', 'PresetCharacter.h', 'Browse.h', 'Note.h')); engine = hashlib.md5(b''.join(open(f, 'rb').read() for f in sources)).hexdigest()
text = [l for l in open('engine/Presets.h', encoding='utf-8').read().split('\n') if re.match(r'\s*\{\d+, \d+, "', l)]; old = json.load(open(kept)) if os.path.exists(kept) else {}; old = old.get('rows', {}) if old.get('engine') == engine else {}
def play(*a): return [l for l in subprocess.run([exe, *map(str, a)], capture_output=True, text=True, check=True).stdout.splitlines() if not l.startswith('name,')]
fresh = [i for i, l in enumerate(text) if i and l not in old] # the first is Init, which is not measured
with ThreadPoolExecutor(lanes) as pool: lines = list(pool.map(lambda i: play(0, 1, i)[0], fresh)) if len(fresh) < 60 else [l for part in pool.map(lambda k: play(k, lanes), range(lanes)) for l in part]
if len(fresh) < 60: old.update(zip((text[i] for i in fresh), lines))
else: at = {l.rsplit(',', 8)[0]: l for l in lines}; old = {t: at[re.match(r'\s*\{\d+, \d+, "((?:[^"\\]|\\.)*)"', t).group(1).replace('\\"', '"')] for t in text[1:]}
json.dump({'engine': engine, 'rows': {t: old[t] for t in text[1:]}}, open(kept, 'w')); rows = [dict(zip(head, old[t].rsplit(',', 8))) for t in text[1:]]; print(len(fresh), 'played')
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
order = {}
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
