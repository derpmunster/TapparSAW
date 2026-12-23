"""1.17: a loud chord stays clean. Takes the presets in dev/run-117/loud-chords.txt down by the dB written there. Run once: python3 tools/loud_117.py
The list comes from dev/bench/loud117.cpp: five keys at velocity .8 went so far over 1.0 that the limiter roughened them (more than -42 dB; the pizzicato that
the owner heard as distorted had -35). Projects save their own level, so an older project stays as loud as it was."""
import re, sys
cuts = dict(l.rstrip('\n').split('|') for l in open('dev/run-117/loud-chords.txt') if '|' in l and l[0] != '#'); t = open('engine/Presets.h').read(); done = 0
if 'loud chords, 1.17' in t: sys.exit('already done')
for name, db in cuts.items():
    a = t.index('"%s", {{' % name); b = t.index('\n', a); row = t[a:b]; m = list(re.finditer(r'\}\}, "[^"]*", (?:-?\d+), (?:-?\d+), (-?[\d.]+)f?', row)); assert len(m) == 1, (name, row[-120:])
    v = float(m[0][1]) - float(db); s = ('%.2f' % v).rstrip('0').rstrip('.'); s = s + 'f' if '.' in s else s; row = row[:m[0].start(1)] + s + row[m[0].end(1) + (row[m[0].end(1):m[0].end(1) + 1] == 'f'):]; t = t[:a] + row + t[b:]; done += 1
t = t.replace('inline const Preset kPresets[] = {', '// loud chords, 1.17: %d presets are up to 4 dB quieter, so that five keys at velocity .8 stay clear of the limiter (tools/loud_117.py)\ninline const Preset kPresets[] = {' % done, 1)
open('engine/Presets.h', 'w').write(t); print(done, 'presets quieter')
