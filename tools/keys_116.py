"""TapparSAW 1.16: the piano parts, for the eight presets that play by themselves. tools/keys_116.txt has them as a pianist reads them: what the right hand, the left hand and the right foot do, bar by bar.
licks_116.py puts them at the end of engine/LickLibrary.h (engine/ChopPiano.h plays them).

    == Name                                     a part of its own, the name of its preset
    Dance, arp, A minor, 122 bpm, loose 8, ...  style, role, key, tempo, and
        loose  how many ms a finger strays      swing  0 to 100           vel   the hands' usual strength, 0 to 1         dyn  1:.9 4:1.1  the strength from bar to bar
        grid   steps in a bar (16)              time   3 for a waltz      lead  how many ms the tune is ahead of its chord          shape  how much a line grows as it climbs (.006 a semitone)
        under  how loud a hand's second voice is against its first (.72)
    1 R | E5! A4 C5 -  ...                      bar 1, right hand (R, and r for a second voice in the same hand), left hand (L, l)
        A4  a key, A4+C5 a chord, - rings on, . the finger leaves it      after a key: ! accent, ' soft, , a ghost, _ short, < early, > late, ~ rolled, :80 this strong
        {A4 B4}2  that many steps shared out evenly                       5 R = 1 3:G4 7:B4 -   bar 1 again, with other steps from the third and the seventh on
    1 P | x - - - x - - -                       the pedal: x changes it (up as the chord lands, down again a tenth of a second later), . leaves it up

What two hands do that a grid does not is worked out here, once: the highest key of a chord sings and is a little ahead, the inner ones are lighter, a line grows as it climbs, beats weigh more than what lies
between them, and with the pedal down a key sounds until the pedal changes. What changes from one time round to the next is the engine's."""
import re, sys
STYLES = ['Funk and soul', 'Blues', 'Rock', 'Punk', 'Metal', 'Country and folk', 'Latin', 'Reggae and dub', 'Hip-Hop and lo-fi', 'Pop and indie', 'Dance']
ROLES = ['bass', 'chords', 'lead', 'arp']
SCALES = {'minor': 0, 'major': 1, 'dorian': 2, 'phrygian': 3, 'mixolydian': 4, 'lydian': 5, 'harmonic': 6, 'melodic': 7}
STEPS = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 10], [0, 2, 4, 6, 7, 9, 11], [0, 2, 3, 5, 7, 8, 11], [0, 2, 3, 5, 7, 9, 11]]
PCS = {'C': 0, 'C#': 1, 'Db': 1, 'D': 2, 'D#': 3, 'Eb': 3, 'E': 4, 'F': 5, 'F#': 6, 'Gb': 6, 'G': 7, 'G#': 8, 'Ab': 8, 'A': 9, 'A#': 10, 'Bb': 10, 'B': 11}
NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
ALPHA = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'
LOW = {'L': 24, 'R': 45}  # what each hand counts its keys from (kLickOpen in engine/Chops.h)
KIND = 5  # kLickKeys
MARKS = re.compile(r"!|'|,|:\d+|_|<|>|~")
def midi(s): m = re.match(r'([A-G][#b]?)(\d)$', s); return PCS[m[1]] + 12 * (int(m[2]) + 1)
def name(k): return NAMES[k % 12] + str(k // 12 - 1)

class Part:
    def __init__(k, n): k.name = n; k.head = dict(loose=8, swing=0, vel=.6, dyn=None, grid=16, time=4, lead=12, shape=.006, under=.72, major=None); k.bars = {}; k.notes = []; k.foot = []

def read(path):
    out = []; k = None
    for no, line in enumerate(open(path), 1):
        line = line.rstrip()
        if not line.strip() or line.lstrip().startswith('#'): continue
        try:
            if line.startswith('=='): k = Part(line[2:].strip()); out.append(k); continue
            m = re.match(r'(\d+) ([RrLlP])(?:/(\d+))?\s*(\||=)(.*)', line)
            if m: bar(k, int(m[1]), m[2], int(m[3] or k.head['grid']), m[4], m[5]); continue
            header(k, line)
        except Exception as e: raise SystemExit('%s:%d: %s\n    %s' % (path, no, e, line))
    return out

def header(k, line):
    h = k.head
    for w in [x.strip() for x in line.split(',') if x.strip()]:
        a = w.split()
        if w in STYLES: h['style'] = w
        elif w in ROLES: h['role'] = w
        elif a[0] in PCS: h['root'] = PCS[a[0]]; h['scale'] = SCALES[a[1]]; h['major'] = STEPS[SCALES[a[1]]][2] == 4
        elif a[-1] == 'bpm': h['bpm'] = int(a[0])
        elif a[0] in ('loose', 'swing', 'grid', 'time', 'lead'): h[a[0]] = int(a[1])
        elif a[0] in ('vel', 'shape', 'under'): h[a[0]] = float(a[1])
        elif a[0] == 'dyn': h['dyn'] = [(float(x.split(':')[0]), float(x.split(':')[1])) for x in a[1:]]
        else: raise ValueError('unknown word in the header: ' + w)

def bar(k, no, hand, grid, sign, rest):
    def steps(s):
        out = []
        for w in re.findall(r'\{[^}]*\}\d+|\S+', s.replace('|', ' ')): out.append(w); m = re.match(r'\{.*\}(\d+)', w); out += [None] * (int(m[1]) - 1) if m else []
        return out
    if sign == '|': st = steps(rest)
    else:
        m = re.match(r'\s*(\d+)\s*(.*)', rest); src, grid = k.bars[int(m[1]), hand]; st = list(src)
        for q in re.finditer(r'(\d+):((?:(?!\s\d+:).)*)', ' ' + m[2]): new = steps(q[2]); at = int(q[1]) - 1; st[at:at + len(new)] = new
    if len(st) != grid: raise ValueError('bar %d has %d steps, not %d' % (no, len(st), grid))
    if (no, hand) in k.bars: raise ValueError('bar %d twice' % no)
    k.bars[no, hand] = (st, grid)

def play(k):
    """The keys: dicts of at, len (48 ticks a beat), hand, key, vel, push (ms); and the pedal: at, len."""
    h = k.head; T = 48 * h['time']; k.count = max(b for b, _ in k.bars); ms = h['bpm'] * 48 / 60000.; end = k.count * T
    def dyn(t):
        d = h['dyn']; b = t / T + 1
        if not d: return 1.
        if b <= d[0][0]: return d[0][1]
        for (b0, a0), (b1, a1) in zip(d, d[1:]):
            if b0 <= b <= b1: return a0 + (a1 - a0) * (b - b0) / max(.01, b1 - b0)
        return d[-1][1]
    # the foot first: it says how long everything rings
    moves = []
    for b in range(1, k.count + 1):
        if (b, 'P') in k.bars:
            st, grid = k.bars[b, 'P']; moves += [((b - 1) * T + i * T // grid, w) for i, w in enumerate(st) if w in ('x', '.')]
        elif not any(q == 'P' for _, q in k.bars): break
    k.foot = []; down = None
    for t, w in moves + [(end, '.')]:
        if down is not None: k.foot.append(dict(at=down, len=int(round(t + 30 * ms)) - down if t < end else end - down)); down = None
        if w == 'x': down = t + int(round((95 if t else 40) * ms))
    held = lambda t: next((f['at'] + f['len'] for f in k.foot if f['at'] <= t < f['at'] + f['len']), t)
    N = []
    for voice in 'RrLl':
        lines = [(b, *k.bars[b, voice]) for b in range(1, k.count + 1) if (b, voice) in k.bars]; ringing = []; hand = voice.upper(); low = hand == 'L'
        def stop(t):
            for x in ringing: x['len'] = max(2, t - x['at'])
            ringing.clear()
        last = 0
        for b, st, grid in lines:
            if b > last + 1: stop((last) * T) # the voice was silent for a bar
            last = b
            def one(w, t, width):
                if w in ('-', None): return
                if w == '.': stop(t); return
                parts = []
                for q in w.split('+'):
                    m = re.match(r'([A-G][#b]?\d)(.*)$', q)
                    if not m or ''.join(MARKS.findall(m[2])) != m[2]: raise ValueError('what is %r?' % w)
                    parts.append((midi(m[1]), MARKS.findall(m[2])))
                if len(parts) > 1 and parts[-1][1] and not any(mk for _, mk in parts[:-1]): parts = [(q, parts[-1][1]) for q, _ in parts]
                stop(t); parts.sort(key=lambda p: p[0]); many = len(parts); q = t % 48; v0 = h['vel'] * dyn(t) * (1.03 if t % T == 0 else 1. if q == 0 else .965 if q == 24 else .93) * (h['under'] if voice in 'rl' else 1)
                for i, (key, mk) in enumerate(parts):
                    v = v0 * (1.24 if '!' in mk else 1) * (.8 if "'" in mk else 1) * (.55 if ',' in mk else 1); sing = i == (0 if low else many - 1)
                    if many > 1: v *= 1.03 if sing else .84 if not low else .88
                    elif h['shape']: v *= 1 + max(-.16, min(.16, h['shape'] * (key - (72 if not low else 48))))
                    for z in mk:
                        if z[0] == ':': v = int(z[1:]) / 100 * dyn(t)
                    push = (-h['lead'] if voice == 'R' and i == many - 1 and '!' in mk else -h['lead'] * .5 if low and i == 0 and t % T == 0 else 0 if sing else 3) + 15 * ('>' in mk) - 15 * ('<' in mk) - (24 * (many - 1 - i) if '~' in mk else 0)
                    x = dict(at=t, len=None, hand=hand, key=key, vel=max(.05, min(1, v)), push=push, voice=voice, mk=mk); N.append(x); ringing.append(x)
                    if '_' in mk: x['short'] = max(2, width * 3 // 5)
            for i, w in enumerate(st):
                t = (b - 1) * T + i * T // grid
                try:
                    m = re.match(r'\{([^}]*)\}(\d+)', w or '-')
                    if m: ws = m[1].split(); W = int(m[2]) * T / grid; [one(x, int(round(t + W * j / len(ws))), int(W / len(ws))) for j, x in enumerate(ws)]
                    else: one(w, t, T // grid)
                except Exception as e: raise SystemExit('%s, bar %d %s, step %d (%s): %s' % (k.name, b, voice, i + 1, w, e))
        stop(end)
    for x in N:
        if 'short' in x: x['len'] = min(x['len'], x['short'])
        x['len'] = max(x['len'], held(x['at'] + x['len'] - 1) - x['at']) # the pedal holds what the finger has left
    k.notes = sorted(N, key=lambda x: (x['at'], x['key'])); return k.notes

def check(k):
    h = k.head; say = []; T = 48 * h['time']
    if k.count not in (4, 8): say.append('%d bars' % k.count)
    seen = {}
    for b in range(k.count):
        key = tuple((x['at'] - b * T, x['key']) for x in k.notes if b * T <= x['at'] < (b + 1) * T)
        if key in seen: say.append('bar %d is bar %d again' % (b + 1, seen[key] + 1))
        seen.setdefault(key, b)
    by = {}
    for x in k.notes: by.setdefault((x['at'], x['hand']), []).append(x['key'])
    for (t, hand), keys in by.items():
        if len(set(keys)) != len(keys): say.append('one key twice in bar %d' % (t // T + 1))
        if max(keys) - min(keys) > 16: say.append('a stretch of %d in bar %d, %s' % (max(keys) - min(keys), t // T + 1, hand))
        if len(keys) > 5: say.append('six fingers in bar %d' % (t // T + 1))
        o = by.get((t, 'L' if hand == 'R' else 'R'))
        if o and hand == 'R' and min(keys) <= max(o): say.append('hands on the same keys in bar %d' % (t // T + 1))
    for x in k.notes:
        if not 0 <= x['key'] - LOW[x['hand']] < 64: say.append('%s out of reach in bar %d' % (name(x['key']), x['at'] // T + 1))
    import math; v = sorted(x['vel'] for x in k.notes); pcs = STEPS[h['scale']]
    k.stat = dict(strokes=len({x['at'] for x in k.notes}) / k.count, dyn=20 * math.log10(v[int(.97 * (len(v) - 1))] / v[int(.03 * (len(v) - 1))]), soft=v[0], loud=v[-1], out=100 * sum((x['key'] - h['root']) % 12 not in pcs for x in k.notes) / len(k.notes))
    return say

def text(k):
    two = lambda n: ALPHA[int(n) >> 6] + ALPHA[int(n) & 63]; ev = []
    for x in k.notes: ev.append((x['at'], two(x['at']) + two(x['len']) + ALPHA[x['key'] - LOW[x['hand']]] + ALPHA[1 if x['hand'] == 'L' else 2] + ALPHA[max(0, min(63, int(round(x['vel'] * 64)) - 1))] + ALPHA[0] + ALPHA[max(-8, min(7, int(round(x['push'] / 3)))) + 8]))
    for f in k.foot: ev.append((f['at'], two(f['at']) + two(f['len']) + ALPHA[0] + ALPHA[4] + ALPHA[63] + ALPHA[0] + ALPHA[8]))
    ev.sort(key=lambda e: e[0]); return ALPHA[0] + ''.join(e[1] for e in ev)

def row(k): h = k.head; return '    {"%s", kLicks, %d, %d, %d, %d, %d, %d, nullptr, "%s", %d, %d, %d, %d},' % (k.name, STYLES.index(h['style']), ROLES.index(h['role']), k.count * h['time'] // 4, h['scale'], h['bpm'], h['swing'], text(k), KIND, h['root'], int(h['major']), h['loose'])
def parts(path='tools/keys_116.txt'):
    P = read(path)
    for k in P: play(k); k.say = check(k)
    return P

if __name__ == '__main__':
    for k in parts():
        print('%-20s %d bars %3d bpm  %4.1f strokes a bar  %4.1f dB (%.2f to %.2f)  off the scale %2.0f %%  %s' % (k.name, k.count, k.head['bpm'], k.stat['strokes'], k.stat['dyn'], k.stat['soft'], k.stat['loud'], k.stat['out'], '; '.join(dict.fromkeys(k.say))))
        if '--tab' in sys.argv:
            T = 48 * k.head['time']
            for b in range(k.count): # what sounds on every beat, from below
                print('  %d ' % (b + 1) + ' | '.join(' '.join(name(q) for q in sorted({x['key'] for x in k.notes if x['at'] <= b * T + 48 * j + 24 < x['at'] + x['len']})) for j in range(k.head['time'])))
