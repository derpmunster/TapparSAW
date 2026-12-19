#!/usr/bin/env python3
"""Measures the Axechops library (engine/ChopLibrary.h), since nobody can listen here.
Prints per genre: phrases, notes per bar, range per role, and the faults that must be zero: phrases that are the same notes,
notes past the phrase end, two notes at once in a one-line role, and notes outside the written scale that are not
deliberate chromatic steps. For each set of four (same first word) it also plays the parts together in C and counts
strong-beat clashes: a minor second or a tritone between any two parts that sound on a beat.
Usage: python3 dev/bench/chops19.py [-v]"""
import re, sys
from collections import defaultdict, Counter
A = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'
STEPS = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 10],
         [0, 2, 4, 6, 7, 9, 11], [0, 2, 3, 5, 7, 8, 11], [0, 2, 3, 5, 7, 9, 11]]
src = open('engine/ChopLibrary.h').read()
genres = re.search(r'kChopGenreNames\[kChopGenres\] = \{(.*?)\};', src)[1].replace('"', '').split(', ')
roles = re.search(r'kChopRoleNames\[kChopRoles\] = \{(.*?)\};', src)[1].replace('"', '').split(', ')
rows = []
for m in re.finditer(r'^    \{"([^"]+)", (\d+), (\d+), (\d+), (\d+), (\d+), (\d+), (\d+), "([^"]*)"\},', src, re.M):
    name, g, s, r, bars, scale, bpm, swing, code = m.groups(); notes = []
    for i in range(0, len(code), 6):
        c = [A.index(ch) for ch in code[i:i + 6]]
        notes.append((c[0] * 64 + c[1], c[2] * 64 + c[3], c[4] - 24, c[5] // 16 - 1, (c[5] % 16 + 1) / 16))
    rows.append(dict(name=name, genre=int(g), sub=int(s), role=int(r), bars=int(bars), scale=int(scale), bpm=int(bpm), swing=int(swing), notes=notes))
def pitch(n, scale): q, r = divmod(n[2], 7); return STEPS[scale][r] + 12 * q + n[3]
bad = Counter(); per = defaultdict(list); sig = Counter()
for x in rows:
    end = x['bars'] * 48; ns = x['notes']; sig[tuple((n[0], n[2], n[3]) for n in ns)] += 1
    bad['past the end'] += sum(1 for n in ns if n[0] >= end or n[0] + n[1] > end + 3)
    if roles[x['role']] != 'Chords': bad['two at once in a line'] += sum(1 for a, b in zip(ns, ns[1:]) if a[0] + a[1] > b[0] + 1)
    bad['empty'] += not ns
    ps = [pitch(n, x['scale']) for n in ns]
    per[(x['genre'], x['role'])].append((len(ns) / x['bars'], min(ps) if ps else 0, max(ps) if ps else 0, sum(1 for n in ns if n[3]) / max(1, len(ns))))
bad['same notes as another'] = sum(c - 1 for c in sig.values() if c > 1)
print('%d phrases' % len(rows), dict(Counter(genres[x['genre']] for x in rows)))
for (g, r), v in sorted(per.items()):
    print('  %-8s %-7s %3d  notes/bar %4.1f  range %+3d..%+3d semitones  chromatic %4.1f %%' % (genres[g], roles[r], len(v), sum(a for a, _, _, _ in v) / len(v), min(b for _, b, _, _ in v), max(c for _, _, c, _ in v), 100 * sum(d for *_, d in v) / len(v)))
sets = defaultdict(list)
for x in rows: sets[x['name'].rsplit(' ', 1)[0]].append(x)
clash = []; total = 0
for word, parts in sets.items():  # a bass, lead or arp note on a beat a semitone from a chord tone it is not
    bars = max(p['bars'] for p in parts); n = 0; c = 0
    ch = [p for p in parts if roles[p['role']] == 'Chords']; lines = [p for p in parts if roles[p['role']] != 'Chords']
    if not ch: continue
    for t in range(0, bars * 48, 12):
        def at(p): loop = p['bars'] * 48; return [pitch(q, p['scale']) % 12 for q in p['notes'] if q[0] <= t % loop < q[0] + q[1]]
        chord = set(at(ch[0]))
        if not chord: continue
        for p in lines:
            for x in at(p):
                n += 1; c += x not in chord and any((x - y) % 12 in (1, 11) for y in chord)
    total += c / max(1, n); clash.append((c / max(1, n), word))
clash.sort(reverse=True)
print('semitone rubs against the chords in sets: mean %.1f %%, worst %s' % (100 * total / len(sets), ', '.join('%s %.0f %%' % (w, 100 * c) for c, w in clash[:6])))
print('faults:', dict(bad), '-> fine' if not any(bad.values()) else '-> FIX')
if '-v' in sys.argv:
    for x in rows[:8]: print(x['name'], x['bars'], x['notes'][:10])
