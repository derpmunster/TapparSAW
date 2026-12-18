#!/usr/bin/env python3
"""Sets the trims of the 1.3 presets: reworked ones to their old loudness, new ones to their group's median."""
import re, subprocess, statistics as st, sys
def run(d):
    subprocess.run(f'g++ -std=c++17 -O2 -w -I{d} /home/claude/bench/loud.cpp {d}/engine/Imprints.cpp {d}/engine/AudioFile.cpp -lpthread -o /home/claude/bench/loud', shell=True, check=True)
    r = {}
    for l in subprocess.run('/home/claude/bench/loud', capture_output=True, text=True).stdout.splitlines():
        n, c, q, lv, pk, tr = l.split('|'); r[n] = (int(c), int(q), float(lv), float(pk), float(tr))
    return r
src = open('tools/presets_13.py').read(); rework = set(re.findall(r"^ '([^']+)': \(", src, re.M)); new = re.findall(r"^add\(\d,'([^']+)'", src, re.M)
old = run('/home/claude/base'); med = {(c, q): st.median(v[2] for n, v in old.items() if v[:2] == (c, q) and n != 'Init') for c in range(5) for q in (0, 1)}
for turn in range(4):
    now = run('.'); t = open('engine/Presets.h').read(); worst = 0
    for n in list(rework) + new:
        c, q, lv, pk, tr = now[n]; want = old[n][2] if n in old else med[(c, q)]
        d = want - lv; room = 20 * __import__('math').log10(1.2 / pk); d = min(d, room) if d > 0 or room < 0 else d; nt = max(-30, min(12, tr + d)); worst = max(worst, abs(nt - tr))
        t = re.sub(r'(\{\d, \d, "' + re.escape(n) + r'", .*, )(-?[\d.]+)f(, "\w+")?\},', lambda m: f'{m[1]}{nt:.1f}f{m[3] or ""}}},', t)
    open('engine/Presets.h', 'w').write(t); print('turn', turn, 'largest change %.1f dB' % worst)
now = run('.'); off = [(round(now[n][2] - (old[n][2] if n in old else med[now[n][:2]]), 1), n, now[n][3]) for n in list(rework) + new]; off.sort(); print('furthest off:', off[:8], off[-4:])
