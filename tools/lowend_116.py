#!/usr/bin/env python3
"""1.16: the low end of every preset under Bass, set by measuring. The owner, 2026-12-23: "Lets make sure we have a low-end/sub enhancer for all
bass patches so we can ensure they provide the low end we need."

    python3 tools/lowend_116.py [names, comma between]          works out Low end and Low note for each and writes the rows
    python3 tools/lowend_116.py --check [N]                     the table as the presets are now, the N thinnest first

The tone goes where the sound's own lowest tone is (the key, one or two octaves under it), and as loud as its kind of bass asks against
the preset's own loudness: AIM, in dB. Then the preset goes back to the loudness it had, so only the balance moves.
"""
import collections, math, os, subprocess, sys
sys.path.insert(0, 'tools'); import rows_116 as R
BENCH = '/tmp/work/low/low116'; AIM = {'synth': 1.5, 'DNB': 2.5, 'bass guitar': -.5, 'real': -3.}; PEAK, MOST = 1.2, .75
OWN = {} # presets that want something else: name -> (aim, why)

def build(): subprocess.run(['g++', '-std=c++17', '-O2', '-w', 'dev/bench/lowend116.cpp', 'engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', '-lpthread', '-o', BENCH], check=True)
def measure(setting='', only=''):
    env = dict(os.environ, SET=setting, ONLY=only); ps = [subprocess.Popen([BENCH, 'rows', str(i), '4'], env=env, stdout=subprocess.PIPE, text=True) for i in range(4)]; out = collections.OrderedDict()
    for p in ps:
        for l in p.communicate()[0].splitlines():
            c = l.split('\t'); v = [float(x) for x in c[4:]]; out.setdefault(c[0], dict(sub=c[1], ins=int(c[2]), keys=[]))['keys'].append(dict(key=int(c[3]), lufs=v[0], low=v[1], beat=v[4], tones=v[5:11], peak=v[11], asked=v[12], most=v[13]))
    return out
def group(p): return 'bass guitar' if p['ins'] == 33 else 'real' if p['ins'] else 'DNB' if p['sub'] == 'DNB' else 'synth'
mean = lambda x: sum(x) / len(x)
def lowest(p): # how many octaves under the key the sound's lowest strong tone is: 0, 1 or 2
    k = [x for x in p['keys'] if x['key'] >= 33]; v = [mean([x['tones'][i] for x in k]) for i in range(4)]; top = max(v); return {0: 2, 1: 1, 2: 0, 3: 0}[next(i for i in range(4) if v[i] >= top - 12)]
def played(p, down): return [x for x in p['keys'] if 28 <= x['key'] - 12 * down <= 40] or [x for x in p['keys'] if 24 <= x['key'] - 12 * down <= 45] # the keys that sound from low E up an octave

def show(m, n=0):
    rows = []
    for name, p in m.items():
        down = lowest(p); k = played(p, down); rows.append((mean([x['low'] - x['lufs'] for x in k]), min(x['low'] - x['lufs'] for x in k), max(x['low'] for x in k) - min(x['low'] for x in k), mean([x['beat'] for x in k]), mean([x['lufs'] for x in p['keys']]), max(x['peak'] for x in p['keys']), name, group(p), down))
    q = lambda x, a: sorted(x)[min(len(x) - 1, int(a * len(x)))]
    print('%-12s %4s  low end against loudness, dB: thinnest tenth, middle, fullest tenth | the thinnest key | uneven from key to key | wavering | peak' % ('', ''))
    for g in AIM:
        x = [r for r in rows if r[7] == g]
        if x: print('%-12s %4d  %6.1f %6.1f %6.1f | %6.1f | %4.1f | %4.1f | %.2f' % (g, len(x), q([r[0] for r in x], .1), q([r[0] for r in x], .5), q([r[0] for r in x], .9), q([r[1] for r in x], .1), q([r[2] for r in x], .5), q([r[3] for r in x], .5), max(r[5] for r in x)))
    for r in sorted(rows)[:n]: print('  %-26s %-11s low %5.1f thinnest key %5.1f uneven %4.1f wavers %4.1f loud %5.1f peak %.2f down %d' % (r[6], r[7], r[0], r[1], r[2], r[3], r[4], r[5], r[8]))
    return rows

if __name__ == '__main__':
    os.makedirs(os.path.dirname(BENCH), exist_ok=True); build()
    if '--check' in sys.argv: a = sys.argv[sys.argv.index('--check') + 1:]; show(measure(), int(a[0]) if a else 0); sys.exit()
    only = '|'.join(x.strip() for x in sys.argv[1].split(',')) if len(sys.argv) > 1 else ''
    base = measure('193=0', only); show(base); at = [measure('193=.5 194=%d' % d, only) for d in (0, 1)]; rows = R.Rows(); most = []
    for name, p in base.items():
        down = lowest(p); k = {x['key'] for x in played(p, down)}; aim = OWN.get(name, (AIM[group(p)],))[0]; loud = mean([x['lufs'] for x in p['keys'] if x['key'] in k]); asked = mean([x['asked'] for x in at[min(down, 1)][name]['keys'] if x['key'] in k])
        knob = .5 * 10 ** ((loud + aim - asked) / 40); top = max(x['most'] for x in at[min(down, 1)][name]['keys'] if x['key'] in k); knob = min(knob, .5 * math.sqrt(MOST / top)); most.append((round(knob, 2), name)); # a short, knocking bass would ask for a huge tone
        rows.put(name, LowEnd=round(min(1, max(.05, knob)), 2), LowNote=down or None)
    print(rows.save(), 'rows; the knob from', min(most), 'to', max(most)); build(); new = measure('', only)
    for name, p in base.items(): # as loud as before, and off the ceiling
        k = {x['key'] for x in played(p, lowest(p))}; loud = lambda q: mean([x['lufs'] for x in q['keys'] if x['key'] in k]); d = loud(new[name]) - loud(p); peak = max(x['peak'] for x in new[name]['keys']) * 10 ** (-d / 20)
        rows.trim(name, round(float(rows.r[name]['trim']) - d - max(0, 20 * math.log10(peak / PEAK)), 1))
    print(rows.save(), 'levels'); build(); show(measure('', only), 12)
