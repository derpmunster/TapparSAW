#!/usr/bin/env python3
"""Runs tools/finish_14.cpp over the library and writes the result into engine/Presets.h. Arguments: preset names, or nothing for all.
--level first: only loudness and mono lows; --polish: those and the equalizer. Both are safe to repeat on any row."""
import re, subprocess, sys
src = open('engine/Params.h').read(); enum = re.sub(r'//.*', '', src[src.index('enum Param {') + 12:src.index('NumParams')]); ids = [x.strip() for x in enum.split(',') if x.strip()]
subprocess.run('g++ -std=c++17 -O3 -march=native -w tools/finish_14.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/finish_14', shell=True, check=True)
args = sys.argv[1:]; flag = [args.pop(0)] if args[:1] in (['--level'], ['--polish']) else []
runs = [['/tmp/finish_14'] + flag + [n] for n in args] or [['/tmp/finish_14'] + flag + ['0', '4'], ['/tmp/finish_14'] + flag + ['1', '4'], ['/tmp/finish_14'] + flag + ['2', '4'], ['/tmp/finish_14'] + flag + ['3', '4']]
lines = []
for k in range(0, len(runs), 4):
    ps = [subprocess.Popen(r, stdout=subprocess.PIPE, text=True) for r in runs[k:k + 4]]
    for p in ps: lines += p.communicate()[0].splitlines()
P = 'engine/Presets.h'; t = open(P, encoding='utf-8').read(); report = []
for l in lines:
    name, trouble, loud, uneven, over, *ch = l.split('|'); ch = {ids[int(c.split('=')[0])]: c.split('=')[1] for c in ch}; trim = ch.pop('Volume', None); report.append((float(trouble), name, float(loud), float(uneven), over))
    def lit(v): v = v.rstrip('0').rstrip('.') if '.' in v else v; return (v or '0') + ('f' if '.' in v else '')
    def row(m):
        s = m[2]
        for k, v in ch.items():
            s, n = re.subn(r'\{%s, [-\d.]+f?\}' % k, '{%s, %s}' % (k, lit(v)), s)
            if not n: s += (', ' if s else '') + '{%s, %s}' % (k, lit(v))
        return f'{m[1]}{s}{m[3]}{trim if trim else m[4]}f{m[5]}'
    t, n = re.subn(r'(\{\d, \d, "' + re.escape(name) + r'", \{)(.*)(\}, "[^"]*", \d+, \d+, )(-?[\d.]+)f((?:, "[^"]*")*\},)', row, t); assert n == 1, (name, n)
open(P, 'w', encoding='utf-8').write(t); report.sort(reverse=True); print(len(lines), 'finished; most trouble left:')
for r in report[:45]: print('%6.2f %-24s loud %.1f uneven %.1f  over %s' % r)
