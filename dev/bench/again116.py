# How much a guitarist changes when a bar comes round again (1.16, the Variance knob). Two bars of accompaniment on the same chord in the same take of GuitarSet (six players, five styles,
# every string with its own pickup; dev/recordings.txt) are laid over each other: how many strokes, and how many notes, has the one that the other lacks? For each bar the other one most like it
# counts, and all of them on average. Then the same for our licks, a bar against itself in other times round, at three settings of the knob.
#   python3 -I dev/bench/again116.py real <folder with the .jams files>
#   python3 dev/bench/again116.py ours <the text bench, see chops116.cpp>
import glob, json, os, re, subprocess, sys
from collections import defaultdict

def apart(a, b):  # the share of what two bars don't have in common
    if not a and not b: return 0.
    hit = 0; left = list(b)
    for x in a:
        for y in left:
            if abs(x[0] - y[0]) < .13 and x[1:] == y[1:]: hit += 1; left.remove(y); break
    return 1 - 2 * hit / (len(a) + len(b))

def strokes(notes):  # notes (beat, key) of one bar: when a stroke starts
    out = []
    for t, _ in sorted(notes):
        if not out or t - out[-1][0] > .14: out.append((t,))
    return out

def compare(bars):  # bars: lists of (beat, key) that could be the same bar
    r = []
    for i, a in enumerate(bars):
        if len(a) < 2: continue
        d = [(apart(strokes(a), strokes(b)), apart([(round(t * 100) / 100, k) for t, k in a], b)) for j, b in enumerate(bars) if j != i and len(b) > 1]
        if d: r.append((min(x[0] for x in d), min(x[1] for x in d), sum(x[0] for x in d) / len(d), sum(x[1] for x in d) / len(d)))
    return r

def show(name, r):
    n = max(1, len(r)); m = [100 * sum(x[k] for x in r) / n for k in range(4)]; same = 100 * sum(x[0] < .01 for x in r) / n
    print(f'{name:28s} {len(r):5d} bars   most alike: {m[0]:4.0f} % other strokes, {m[1]:4.0f} % other notes   on average: {m[2]:4.0f} {m[3]:4.0f}   with the same strokes as another: {same:3.0f} %')

if sys.argv[1] == 'real':
    styles = defaultdict(list)
    for f in sorted(glob.glob(os.path.join(sys.argv[2], '*_comp.jams'))):
        d = json.load(open(f)); notes = [(x['time'], round(x['value'])) for a in d['annotations'] if a['namespace'] == 'note_midi' for x in a['data']]
        beats = next(a['data'] for a in d['annotations'] if a['namespace'] == 'beat_position'); chords = next(a['data'] for a in d['annotations'] if a['namespace'] == 'chord')
        beat = beats[1]['time'] - beats[0]['time']; ones = [b['time'] for b in beats if b['value']['position'] == 1]; per = beats[0]['value']['num_beats']; same = defaultdict(list)
        for t in ones:
            inside = [c['value'] for c in chords if c['time'] < t + per * beat - .05 and c['time'] + c['duration'] > t + .05]
            if len(set(inside)) != 1: continue
            same[inside[0]].append([((x - t) / beat, k) for x, k in notes if t - .06 <= x < t + per * beat - .06])
        style = re.sub(r'\d.*', '', os.path.basename(f).split('_')[1].split('-')[0])
        for bars in same.values():
            if len(bars) > 2: styles[style] += compare(bars)
    for s in sorted(styles): show(s, styles[s])
    show('all', [x for v in styles.values() for x in v])
else:
    kinds = {'v': 1, '^': 1, 'h': 0, 's': 0}
    for vary in ('0', '.25', '.5', '.75', '1'):
        roles = defaultdict(list); jobs = [l.rstrip('\n').split('|') for l in open(sys.argv[3])]
        for name, preset, role in jobs:
            text = subprocess.run([sys.argv[2], 'text', name, preset, '32', '4'], capture_output=True, text=True, env=dict(os.environ, SET=f'195={vary}')).stdout.split('\n'); head = text[0]; bars = int(re.search(r'(\d+) bars', head).group(1)); rows = {}
            for l in text[1:]:
                m = re.match(r'\s*(\d+) \| ?(.*)', l)
                if not m: continue
                rows[int(m.group(1))] = l
            grid = defaultdict(list); names = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
            for q, l in rows.items():
                for tok in l.split('|', 1)[1].split():
                    p = re.match(r'(\d+)([+-]\d+)?:(.*)', tok)
                    if not p: continue
                    t = (int(p.group(1)) - 1) / 4 + (int(p.group(2) or 0)) / 100 / 4
                    for y in p.group(3).split('+'):
                        z = re.match(r'([a-z^]*)([A-G])(#?)(-?\d+)', y)
                        if z and 'x' not in z.group(1): grid[q + (t > 3.99)].append((t - 4 * (t > 3.99), names[z.group(2)] + (z.group(3) == '#') + 12 * int(z.group(4)) + 12))
            for b in range(1, bars + 1):
                roles[role] += compare([grid[b + bars * k] for k in range(4)])
        for r in sorted(roles): show(f'Variance {vary}, {r}', roles[r])
