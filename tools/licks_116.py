"""1.16: the licks. Reads tools/licks_116.txt, which is written by hand the way a guitarist writes tab, checks that a hand can play it, and
writes engine/LickLibrary.h, with the piano parts of tools/keys_116.txt after them. Run from the repository root:

    python3 tools/licks_116.py            writes the library and lists what it found
    python3 tools/licks_116.py --tab "Funk Guitar Chops"    one lick, bar by bar, with every stroke's time, strings and strength

Once a version is out, a new lick goes to the end of the text: a project remembers the lick's number.

A lick in the text:

    == Funk Guitar Chops
    guitar, Funk and soul, chords, E mixolydian, 102 bpm, swing 12, strum fast, loose 8, late 5
    E9  x 7 6 7 7 7                       a voicing, low string to high, x for a string left out
    1 | E9v! xv xv ^_ | - . xv ^ | ...    a bar: as many steps as the grid says (16, or 12 8 24 6: "3/12 | ...")
    2 = 1 13: E9v . . .                   bar 1 again, with something else from step 13 on

A step:
    E7        string and fret. Strings: E A D G B H (guitar), D G B H F (banjo, F the short fifth), G D A E (mandolin), G C E A (ukulele), E A D G L (bass, L the low B)
    G9+B10    together
    E5!+Am7p' a voicing plucked by the fingers, all of its strings at once, here with the thumb's bass note
    E9v E9^   a voicing strummed down or up; v or ^ alone: the last voicing; v3 ^3: only the first three strings the stroke meets
    xv x^ xA  the same with the left hand lifted: a damped stroke, or one damped string
    -         it rings on       .  everything is damped       .A0 ;A0  damped, then this note
    {a b c}2  three strokes in the time of two steps
  after a note or a stroke:
    ! accent   ' soft   , ghost   :80 its strength in per cent   _ short, two thirds of a step   = rings on under what follows
    m palm mute (n light, M heavy)   h hammer-on or pull-off   s slide   bq bh bf br bend (a quarter, a half, a whole tone, up and back)   ~ vibrato   o harmonic
    z the edge of the pick scrapes along the string for as long as it lasts, faster and faster: no note
    t tremolo for as long as it rings   < early   > late   d u the pick's way   * into the echo

A header may also say: ring over (every string rings until it is used again), hand fingers, palm m, vel .7, grid 12, dyn 1:.8 5:1 8:.9 (louder and softer by bar), rate 12 (tremolo strokes a second), time 3 (eight bars of three beats),
accents 45 (how far ! and ' go, in per cent: a driven guitar is picked far more evenly than an acoustic one)
"""
import re, sys
import keys_116
ALPHA = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'
KINDS = ['guitar', 'banjo', 'mandolin', 'ukulele', 'bass']
STRINGS = {'guitar': 'EADGBH', 'banjo': 'DGBHF', 'mandolin': 'GDAE', 'ukulele': 'CEGA', 'bass': 'EADGL'}
OPEN = {'guitar': [40, 45, 50, 55, 59, 64], 'banjo': [50, 55, 59, 62, 67], 'mandolin': [55, 62, 69, 76], 'ukulele': [60, 64, 67, 69], 'bass': [40, 45, 50, 55, 35]}
FRETS = {'guitar': 15, 'banjo': 14, 'mandolin': 14, 'ukulele': 10, 'bass': 14}  # as written: a capo may add seven
STYLES = ['Funk and soul', 'Blues', 'Rock', 'Punk', 'Metal', 'Country and folk', 'Latin', 'Reggae and dub', 'Hip-Hop and lo-fi', 'Pop and indie', 'Dance']
ROLES = ['bass', 'chords', 'lead', 'arp']
SCALES = {'minor': 0, 'major': 1, 'dorian': 2, 'phrygian': 3, 'mixolydian': 4, 'lydian': 5, 'harmonic': 6, 'melodic': 7}
STEPS = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 10], [0, 2, 4, 6, 7, 9, 11], [0, 2, 3, 5, 7, 8, 11], [0, 2, 3, 5, 7, 9, 11]]
PCS = {'C': 0, 'C#': 1, 'Db': 1, 'D': 2, 'D#': 3, 'Eb': 3, 'E': 4, 'F': 5, 'F#': 6, 'Gb': 6, 'G': 7, 'G#': 8, 'Ab': 8, 'A': 9, 'A#': 10, 'Bb': 10, 'B': 11}
STRUM = {'fast': 1, 'even': 0, 'slow': 2, 'brush': 3}
MARKS = re.compile(r"!|'|,|:\d+|_|=|m|n|M|h|s|bq|bh|bf|br|~|o|\*|t|z|<|>|d|u")
PICK, DOWN, UP, CHK, HAMMER, SLIDE, HARM, BEND = range(8)
TICKS = 192  # a bar of four beats

class Lick:
    def __init__(k, name): k.name = name; k.head = dict(strum='even', loose=10, late=6, ring='line', hand='pick', palm=0, vel=.74, grid=16, swing=0, rate=12, dyn=None, major=None, time=4, accents=100); k.voice = {}; k.bars = {}; k.notes = []; k.warn = []

def read(path):
    out = []; k = None
    for no, line in enumerate(open(path), 1):
        line = line.rstrip()
        if not line.strip() or line.lstrip().startswith('#'): continue
        try:
            if line.startswith('=='): k = Lick(line[2:].strip()); out.append(k); continue
            m = re.match(r'(\d+)(?:/(\d+))?\s*(\||=)(.*)', line)
            if m: bar(k, int(m[1]), int(m[2] or k.head['grid']), m[3], m[4]); continue
            if ',' in line: header(k, line); continue
            w = line.split(); n = len(STRINGS[k.head['inst']]); fr = [None if x in 'xX' else int(x) for x in w[1:]]
            if len(fr) != (4 if k.head['inst'] == 'bass' else n): raise ValueError('a voicing needs %d strings' % n)
            k.voice[w[0]] = fr + [None] * (6 - len(fr))
        except Exception as e: raise SystemExit('%s:%d: %s\n    %s' % (path, no, e, line))
    return out

def header(k, line):
    h = k.head
    for w in [x.strip() for x in line.split(',') if x.strip()]:
        a = w.split()
        if w in KINDS and 'inst' not in h: h['inst'] = w
        elif w in STYLES: h['style'] = w
        elif w in ROLES: h['role'] = w
        elif a[0] in PCS: h['root'] = PCS[a[0]]; h['scale'] = SCALES[a[1]]; h['major'] = (a[2] == 'major') if len(a) > 2 else STEPS[SCALES[a[1]]][2] == 4
        elif a[-1] == 'bpm': h['bpm'] = int(a[0])
        elif a[0] in ('swing', 'loose', 'late', 'grid', 'rate', 'time', 'accents'): h[a[0]] = int(a[1])
        elif a[0] == 'vel': h['vel'] = float(a[1])
        elif a[0] == 'palm': h['palm'] = {'n': 1, 'm': 2, 'M': 3}[a[1]]
        elif a[0] in ('strum', 'ring', 'hand'): h[a[0]] = a[1]
        elif a[0] == 'dyn': h['dyn'] = [(int(x.split(':')[0]), float(x.split(':')[1])) for x in a[1:]]
        else: raise ValueError('unknown word in the header: ' + w)

def bar(k, no, grid, sign, rest):
    def steps(s): # brace groups stay one word and take their steps
        out = []
        for w in re.findall(r'\{[^}]*\}\d+|\S+', s.replace('|', ' ')): out.append(w); m = re.match(r'\{.*\}(\d+)', w); out += [None] * (int(m[1]) - 1) if m else []
        return out
    if sign == '|': st = steps(rest)
    else:
        m = re.match(r'\s*(\d+)\s*(.*)', rest); src, grid = k.bars[int(m[1])]; st = list(src)
        for q in re.finditer(r'(\d+):((?:(?!\s\d+:).)*)', ' ' + m[2]): new = steps(q[2]); at = int(q[1]) - 1; st[at:at + len(new)] = new
    if len(st) != grid: raise ValueError('bar %d has %d steps, not %d' % (no, len(st), grid))
    if no in k.bars: raise ValueError('bar %d twice' % no)
    k.bars[no] = (st, grid)

def marks(s):
    out = MARKS.findall(s)
    if ''.join(out) != s: raise ValueError('unknown marks: ' + s)
    return out

def play(k):
    """The strokes: a dict per string that sounds: at, len (ticks), str, fret, kind, palm, stag, vel, push, throw."""
    h = k.head; names = STRINGS[h['inst']]; N = []; ringing = {}; last = [None]; grid0 = [16]; TICKS = 48 * h['time']
    def end(t, strings=None, soft=False):
        for s in list(ringing if strings is None else strings):
            x = ringing.get(s)
            if x is None or (soft and x['keep']): continue
            if x['len'] is None: x['len'] = max(1, t - x['at'])
            ringing.pop(s, None)
    def level(mk, t, base):
        v = base
        if '!' in mk: v = min(1., v * (1 + .36 * h['accents'] / 100))
        if "'" in mk: v *= 1 - .24 * h['accents'] / 100
        if ',' in mk: v *= .48
        for m in mk:
            if m[0] == ':': v = int(m[1:]) / 100
        if not any(m[0] == ':' for m in mk):
            q = t % 48; v *= 1.02 if q == 0 else .98 if q == 24 else .94
            b = t // TICKS + 1; d = h['dyn']
            if d:
                f = d[0][1] if b <= d[0][0] else d[-1][1]
                for (b0, a0), (b1, a1) in zip(d, d[1:]):
                    if b0 <= b <= b1: f = a0 + (a1 - a0) * (b - b0) / max(1, b1 - b0)
                v *= f
        return max(.06, min(1., v))
    def lean(mk, t): # ms: an accent sits on the beat, what lies between comes a little late
        p = 0 if '!' in mk or t % 48 == 0 else h['late'] * (.5 if t % 24 == 0 else 1)
        return p - 12 * ('<' in mk) + 12 * ('>' in mk)
    def add(t, s, fret, kind, mk, vel, width, palm, stag):
        x = dict(at=t, len=None, str=s, fret=fret, kind=kind, palm=palm, stag=stag, vel=vel, push=lean(mk, t), throw='*' in mk, keep='=' in mk or h['ring'] == 'over', mk=mk)
        if '_' in mk: x['len'] = max(2, width * 2 // 3)
        N.append(x); ringing[s] = x; return x
    def one(w, t, width):
        if w in ('-', None): return
        if w == '.': end(t); return
        if w[0] in '.;': end(t); w = w[1:]
        if w[0] == 'x' and (len(w) == 1 or w[1] in 'v^' or w[1] in names): # a damped stroke
            if len(w) > 1 and w[1] in names: ss = [names.index(w[1])]; mk = marks(w[2:]); kind = CHK
            else:
                m = re.match(r'x([v^]?)(\d?)(.*)', w); vo = k.voice[last[0]] if last[0] else [None, 0, 0, 0, 0, None]; ss = [i for i in range(6) if vo[i] is not None]; mk = marks(m[3]); up = m[1] == '^'; ss = (ss[::-1] if up else ss)[:int(m[2] or 6)]
            if h['ring'] == 'line': end(t, soft=False)
            else: end(t, ss)
            for s in ss: x = add(t, s, 0, CHK, mk, level(mk, t, h['vel'] * .86), width, 3, STRUM[h['strum']] or 1); x['len'] = 8; ringing.pop(s, None)
            return
        m = re.match(r'([A-Za-z0-9#/+()-]*?)([v^])(\d?)([^v^]*)$', w)
        if m and (m[1] in k.voice or m[1] == ''): # a strum
            if m[1]: last[0] = m[1]
            vo = k.voice[last[0]]; ss = [i for i in range(6) if vo[i] is not None]; up = m[2] == '^'; ss = (ss[::-1] if up else ss)[:int(m[3] or 6)]; mk = marks(m[4])
            if h['ring'] == 'line': end(t, soft=True); end(t, ss)
            else: end(t, ss)
            palm = {'n': 1, 'm': 2, 'M': 3}.get(next((q for q in mk if q in 'nmM'), ''), 0)
            for s in ss: add(t, s, vo[s], UP if up else DOWN, mk, level(mk, t, h['vel'] * (.88 if up else 1)), width, palm, STRUM[h['strum']])
            return
        parts = w.split('+'); got = []
        for q in parts:
            m = re.match(r'(.+)p([^p]*)$', q)
            if m and m[1] in k.voice: got += [(i, f, marks(m[2])) for i, f in enumerate(k.voice[m[1]]) if f is not None]; continue
            m = re.match(r'([A-Z])(\d+)(.*)$', q)
            if not m or m[1] not in names: raise ValueError('what is %r?' % w)
            got.append((names.index(m[1]), int(m[2]), marks(m[3])))
        if len(parts) > 1 and len(got) == len(parts) and got[-1][2] and not any(g[2] for g in got[:-1]): got = [(a, b, got[-1][2]) for a, b, _ in got]
        legato = any(q in ('h', 's') for g in got for q in g[2])
        if not legato:
            if h['ring'] == 'line': end(t, soft=True)
            end(t, [g[0] for g in got])
        for s, fret, mk in got:
            palm = {'n': 1, 'm': 2, 'M': 3}.get(next((q for q in mk if q in 'nmM'), ''), h['palm']); stag = 1 if '~' in mk else 0; kind = PICK
            if 'h' in mk or 's' in mk:
                was = ringing.get(s)
                if was is None: raise ValueError('%s: nothing rings on that string to hammer or slide from' % w)
                kind = HAMMER if 'h' in mk else SLIDE; was['len'] = t - was['at'] + 1; ringing.pop(s); palm = 0
                if kind == SLIDE: k.warn.append('slide')
            elif 'o' in mk: kind = HARM; palm = 0
            else:
                b = next((q for q in mk if q[0] == 'b'), None)
                if b: kind = BEND; palm = 'qhfr'.index(b[1]); stag |= 0; k.warn.append('bend')
                elif h['hand'] == 'pick' and ('u' in mk or ('d' not in mk and (t % TICKS) % max(1, 2 * TICKS // grid0[0]) >= TICKS // grid0[0] and grid0[0] in (16, 8, 24, 32))): stag |= 2
            if '~' in mk: k.warn.append('vibrato')
            if 'z' in mk: kind = CHK; palm = 2; stag = 0
            x = add(t, s, fret, kind, mk, level(mk, t, h['vel'] * (.9 if kind == HAMMER else 1)), width, palm, stag)
            if 't' in mk: x['trem'] = True
    for no in sorted(k.bars):
        st, grid = k.bars[no]; grid0[0] = grid
        for i, w in enumerate(st):
            t = (no - 1) * TICKS + i * TICKS // grid
            try:
                m = re.match(r'([.;]?)\{([^}]*)\}(\d+)', w or '-')
                if m:
                    ws = m[2].split(); W = int(m[3]) * TICKS / grid
                    if m[1]: end(t)
                    for j, x in enumerate(ws): one(x, int(round(t + W * j / len(ws))), int(W / len(ws)))
                else: one(w, t, TICKS // grid)
            except Exception as e: raise SystemExit('%s, bar %d, step %d (%s): %s' % (k.name, no, i + 1, w, e))
    end(len(k.bars) * TICKS)
    # tremolo: strokes down and up for as long as the note rings; they swell, hurry a little and calm down again
    out = []
    for x in N:
        if not x.get('trem'): out.append(x); continue
        T = x['len']; sec = T * 60 / 48 / h['bpm']; n = max(2, int(round(sec * h['rate']))); u = [0.]
        for j in range(n): u.append(u[-1] + 1 / (1 + .16 * __import__('math').sin(3.1416 * (j + .5) / n)))
        for j in range(n):
            at = x['at'] + int(round(T * u[j] / u[-1])); nx = x['at'] + int(round(T * u[j + 1] / u[-1])); f = (j + .5) / n; swell = .74 + .3 * __import__('math').sin(3.1416 * min(1, f * 1.15) ** .8) if n > 4 else .9
            out.append(dict(x, at=at, len=max(1, nx - at), vel=max(.06, min(1, x['vel'] * (1.08 if j == 0 else swell) * (1 if j % 2 == 0 else .88))), stag=(x['stag'] & 1 if j == n - 1 else 0) | (2 if j % 2 else 0), push=x['push'] if j == 0 else 0))
    k.notes = sorted(out, key=lambda x: (x['at'], x['str'])); return k.notes

def check(k):
    h = k.head; bars = len(k.bars); say = []; TICKS = 48 * h['time']
    if sorted(k.bars) != list(range(1, bars + 1)) or bars not in (2, 4, 8): say.append('%d bars' % bars)
    for v, fr in k.voice.items():
        f = [x for x in fr if x]
        if f and max(f) - min(f) > (4 if min(f) < 5 else 5): say.append('voicing %s spans %d frets' % (v, max(f) - min(f)))
    seen = {}
    for b in range(bars):
        key = tuple((x['at'] - b * TICKS, x['str'], x['fret'], x['kind']) for x in k.notes if b * TICKS <= x['at'] < (b + 1) * TICKS)
        if key in seen: say.append('bar %d is bar %d again' % (b + 1, seen[key] + 1))
        seen.setdefault(key, b)
    for x in k.notes:
        if x['kind'] != CHK and x['fret'] > FRETS[h['inst']]: say.append('fret %d in bar %d' % (x['fret'], x['at'] // TICKS + 1)); break
    by = {}
    for x in k.notes: by.setdefault(x['at'], []).append(x)
    for t, xs in by.items():
        if len({x['str'] for x in xs}) != len(xs): say.append('two notes on one string in bar %d' % (t // TICKS + 1))
        f = [x['fret'] for x in xs if x['fret'] and x['kind'] not in (CHK, HARM)]
        if f and max(f) - min(f) > 5: say.append('a stretch of %d frets in bar %d' % (max(f) - min(f), t // TICKS + 1))
    orn = len(k.warn)
    if orn > max(2, bars // 4): say.append('%d ornaments (%s)' % (orn, ', '.join(sorted(set(k.warn)))))
    live = [x for x in k.notes if x['kind'] != CHK]; pcs = STEPS[h['scale']]; out = [x for x in live if (OPEN[h['inst']][x['str']] + x['fret'] - h['root']) % 12 not in pcs and x['kind'] != HARM]
    v = sorted(x['vel'] for x in live or k.notes); import math
    k.stat = dict(bars=bars, strokes=len(by) / bars, dyn=20 * math.log10(v[int(.97 * (len(v) - 1))] / v[int(.03 * (len(v) - 1))]), dead=100 * sum(1 for t in by if by[t][0]['kind'] == CHK) / len(by), out=100 * len(out) / max(1, len(live)), kinds=len(seen))
    return say

def text(k):
    h = k.head; V = []; ev = []; groups = {}
    def two(n): n = int(n); assert 0 <= n < 4096, n; return ALPHA[n >> 6] + ALPHA[n & 63]
    for x in k.notes:
        strum = x['kind'] in (DOWN, UP, CHK); key = (x['at'], x['len'], x['kind'], x['palm'], x['stag'], round(x['vel'], 3), x['push'], x['throw']) if strum else (x['at'], x['str'], 'one', id(x)); groups.setdefault(key, []).append(x)
    for g in groups.values():
        x = g[0]; vel = ALPHA[max(0, min(63, int(round(x['vel'] * 64)) - 1))]; kp = ALPHA[x['kind'] + 8 * x['palm'] + (32 if x['throw'] else 0)]; ps = ALPHA[max(-8, min(7, int(round(x['push'] / 3)))) + 8 + 16 * x['stag']]
        if x['kind'] in (DOWN, UP, CHK):
            fr = [0] * 6
            for y in g: fr[y['str']] = y['fret'] + 1
            at = next((i for i, v in enumerate(V) if all(f == 0 or v[j] in (0, f) for j, f in enumerate(fr))), None)
            if at is None: V.append(list(fr)); at = len(V) - 1
            for j, f in enumerate(fr):
                if f: V[at][j] = f
            ev.append((x['at'], lambda g=g, x=x, at=at, vel=vel, kp=kp, ps=ps: two(x['at']) + two(x['len']) + ALPHA[at] + ALPHA[sum(1 << y['str'] for y in g)] + vel + kp + ps))
        else: ev.append((x['at'], lambda x=x, vel=vel, kp=kp, ps=ps: two(x['at']) + two(x['len']) + ALPHA[x['fret']] + ALPHA[1 << x['str']] + vel + kp + ps))
    assert len(V) <= 16, '%s has %d voicings' % (k.name, len(V))
    ev.sort(key=lambda e: e[0]); return ALPHA[len(V)] + ''.join(ALPHA[f] for v in V for f in v) + ''.join(e[1]() for e in ev)

def write(L, keys=(), path='engine/LickLibrary.h'):
    o = ['    // The licks (TapparSAW 1.16): written by tools/licks_116.py from tools/licks_116.txt and tools/keys_116.txt. Do not edit by hand; run the script again.']
    for k in L:
        h = k.head; o.append('    {"%s", kLicks, %d, %d, %d, %d, %d, %d, nullptr, "%s", %d, %d, %d, %d},' % (k.name, STYLES.index(h['style']), ROLES.index(h['role']), len(k.bars) * h['time'] // 4, h['scale'], h['bpm'], h['swing'], text(k), KINDS.index(h['inst']), h['root'], int(h['major']), h['loose']))
    o += [keys_116.row(k) for k in keys]  # the piano parts
    open(path, 'w').write('\n'.join(o) + '\n')

if __name__ == '__main__':
    L = read('tools/licks_116.txt'); names = set()
    for k in L:
        assert k.name not in names, k.name; names.add(k.name); play(k); k.say = check(k)
    if '--tab' in sys.argv:
        k = next(k for k in L if k.name == sys.argv[sys.argv.index('--tab') + 1]); s = STRINGS[k.head['inst']]; TICKS = 48 * k.head['time']
        for b in range(len(k.bars)):
            print('%d |' % (b + 1), end='')
            by = {}
            for x in k.notes:
                if b * TICKS <= x['at'] < (b + 1) * TICKS: by.setdefault(x['at'] - b * TICKS, []).append(x)
            for t in sorted(by): xs = by[t]; print(' %g:%s%s' % (round(t / 12 + 1, 2), '+'.join(('x' if x['kind'] == CHK else '') + s[x['str']] + ('' if x['kind'] == CHK else str(x['fret'])) for x in xs) + {DOWN: 'v', UP: '^', HAMMER: 'h', SLIDE: 's', BEND: 'b', HARM: 'o'}.get(xs[0]['kind'], ''), '(%d)' % round(100 * xs[0]['vel'])), end='')
            print()
        sys.exit()
    K = keys_116.parts(); assert not names & {k.name for k in K}, 'a name twice'; write(L, K); print('%d licks and %d piano parts' % (len(L), len(K)))
    for k in L: print('  %-26s %-9s %-18s %d bars %3d bpm  %4.1f strokes a bar  %4.1f dB  damped %2.0f %%  off the scale %2.0f %%  %s' % (k.name, k.head['inst'], k.head['style'], k.stat['bars'], k.head['bpm'], k.stat['strokes'], k.stat['dyn'], k.stat['dead'], k.stat['out'], '; '.join(k.say)))
