"""1.16: the pianist's test pieces, written by hand for the acoustic pianos, and the hands that play them.

    python3 tools/pieces_116.py <folder>        writes one event file per piece, for dev/bench/play116.cpp

Six pieces, as the prompt has them: 1 low fifths and octaves, held; 2 a slow, soft chorale in the middle; 3 a nocturne with pedal, a wide left hand and a melody that has to sing over it;
4 repeated notes and a trill; 5 loud house and rock chords; 6 short notes with silence after them. And three short ones for the listening file: low, middle and high chords.

How a line is written: `beat length notes force`, notes as names (C2, Eb4), the last (highest) one of a chord being the melody. `P a b`: pedal down from beat a to beat b. The hands (`play`): the notes of a chord
don't land together (a few ms, the melody first), no two strokes are equally strong, the melody is voiced over the rest, and the beat breathes: a little slower at the end of a phrase."""
import random, sys

PC = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}
def key(n):
    k = PC[n[0]]; i = 1
    while n[i] in '#b': k += 1 if n[i] == '#' else -1; i += 1
    return 12 * (int(n[i:]) + 1) + k

PIECES = {}
def piece(name, bpm, text, spread=9, voice=.1, sway=.008, end=.25): PIECES[name] = (bpm, text, spread, voice, sway, end)

piece('1 low fifths and octaves', 60, """
0 3.9 C2,G2,C3 .62
4 3.9 A1,E2,A2 .6
8 3.9 F1,C2,F2 .64
12 3.9 G1,D2,G2,D3 .7
16 5.5 C2,G2,C3,G3 .55
P 0 3.8
P 4 7.8
P 8 11.8
P 12 15.8
P 16 21.5
""")
piece('2 chorale', 54, """
0 1.95 D3,A3,D4,F#4 .34
2 1.95 G3,B3,D4,G4 .36
4 1.95 A2,A3,C#4,E4 .33
6 1.95 B2,A3,D4,F#4 .37
8 1.95 G2,B3,D4,B4 .44
10 1.95 F#2,A3,D4,A4 .42
12 .95 E2,G3,B3,G4 .38
13 .95 E2,G3,B3,F#4 .35
14 1.95 A2,G3,C#4,E4 .33
16 4.6 D2,F#3,A3,D4 .3
P 0 1.85
P 2 3.85
P 4 5.85
P 6 7.85
P 8 9.85
P 10 11.85
P 12 13.8
P 14 15.85
P 16 21
""", spread=14, voice=.12, sway=.02)
# F minor in 12/8, eight bars: the left hand rolls over two octaves on the pedal, the melody comes in after half a bar
LH = [('F1', 'C2', 'Ab2', 'C3', 'F3', 'Ab3'), ('Db2', 'Ab2', 'Db3', 'F3', 'Ab3', 'F3'), ('Bb1', 'F2', 'Db3', 'F3', 'Bb3', 'F3'), ('C2', 'G2', 'E3', 'G3', 'Bb3', 'G3'),
      ('F1', 'C2', 'Ab2', 'C3', 'F3', 'C3'), ('Db2', 'Ab2', 'F3', 'Ab3', 'Db4', 'Ab3'), ('C2', 'G2', 'Bb2', 'E3', 'G3', 'Bb3'), ('F1', 'C2', 'F2', 'Ab2', 'C3', 'F3')]
def nocturne():
    out = []
    for b, h in enumerate(LH):
        at = 4 * b; out.append(f'P {at + .04} {at + 3.94}')
        for i, n in enumerate(h): out.append(f'{at + i / 3:.3f} {4 - i / 3 - .1:.3f} {n} {(.42, .27, .3, .28, .32, .27)[i]}')
        if b < 7:
            for i, n in enumerate((h[3], h[4], h[5], h[4], h[3], h[2])): out.append(f'{at + 2 + i / 3:.3f} {2 - i / 3 - .1:.3f} {n} {(.33, .25, .28, .25, .27, .24)[i]}')
    m = [(1, 1.6, 'C5', .56), (2.667, .3, 'Db5', .5), (3, .95, 'C5', .54), (4, 1.9, 'F5', .66), (6, .62, 'Eb5', .58), (6.667, .3, 'Db5', .52), (7, .95, 'Ab4', .5), (8, 2.6, 'Db5', .62), (10.667, .3, 'C5', .5), (11, .95, 'Bb4', .52),
         (12, 2.9, 'C5', .56), (15, .62, 'E5', .55), (15.667, .3, 'G5', .6), (16, 1.9, 'Ab5', .72), (18, .62, 'G5', .62), (18.667, .3, 'F5', .57), (19, .95, 'C5', .52), (20, 1.6, 'F5', .66), (21.667, .3, 'Eb5', .54), (22, .95, 'Db5', .56), (23, .95, 'C5', .5),
         (24, 1.3, 'Bb4', .5), (25.333, .3, 'C5', .44), (25.667, .3, 'Db5', .47), (26, 1.3, 'C5', .5), (27.333, .6, 'G4', .4), (28, 3.6, 'F4', .4)]
    return '\n'.join(out + [f'{a} {d} {n} {v}' for a, d, n, v in m])
piece('3 nocturne', 66, nocturne(), spread=6, voice=0, sway=.03, end=.45)
def repeats():
    out = [f'{i / 4:.3f} .2 G4 {.3 + .34 * i / 15 + (.05 if i % 4 == 0 else 0):.3f}' for i in range(16)] + ['4 .9 C4,E4,C5 .62'] + [f'{5 + i / 6:.3f} .12 C5 {(.6, .42, .46, .52, .42, .46)[i % 6]}' for i in range(12)] + ['7 .9 F4,A4,D5 .6']
    out += [f'{8 + i / 8:.4f} .13 {"D5" if i % 2 == 0 else "E5"} {.36 + .22 * (i / 31 if i < 24 else (32 - i) / 12):.3f}' for i in range(31)] + ['12 .24 C5 .5', '12.25 .24 D5 .52', '12.5 2.2 C5 .56', '12.5 2.2 C4,E4 .4']
    return '\n'.join(out)
piece('4 repeated notes and a trill', 104, repeats(), spread=5, voice=.06, sway=.004)
def chords():
    out = []; H = [('C2', 'Eb3,G3,Bb3,D4'), ('Ab1', 'C3,Eb3,G3,C4'), ('F1', 'Ab2,C3,Eb3,G3'), ('G1', 'B2,D3,F3,Ab3')]
    for b, (l, r) in enumerate(H):
        r = ','.join(n[:-1] + str(int(n[-1]) + 1) for n in r.split(','))
        for t, d, v in ((0, .6, .9), (.75, .3, .8), (1.5, .4, .88), (2.5, .3, .82), (3.25, .4, .86)): out.append(f'{4 * b + t} {d} {r} {v}')
        for t in (0, 1.5, 3): out.append(f'{4 * b + t} .5 {l},{l[:-1]}{int(l[-1]) + 1} .86')
    R = [('C2', 'G4,C5,E5'), ('G1', 'G4,B4,D5'), ('A1', 'A4,C5,E5'), ('F1', 'F4,A4,C5')]
    for b, (l, r) in enumerate(R):
        for e in range(8): out.append(f'{16 + 4 * b + e / 2} .42 {r} {.94 if e % 2 == 0 else .8}')
        for t, d in ((0, 1.4), (1.5, .45), (2, 1.9)): out.append(f'{16 + 4 * b + t} {d} {l},{l[:-1]}{int(l[-1]) + 1} .95')
    out.append('32 3.5 C2,C3,G4,C5,E5,C6 1'); out += [f'P {16 + 4 * b + .06} {19.9 + 4 * b}' for b in range(4)] + ['P 32.05 35.5']; return '\n'.join(out)
piece('5 loud chords', 122, chords(), spread=7, voice=.04, sway=.004)
piece('6 short notes', 80, """
0 .2 C2 .6
1.5 .2 G2 .6
3 .2 C3 .6
4.5 .2 G3 .6
6 .2 C4 .6
7.5 .2 G4 .6
9 .2 C5 .6
10.5 .2 G5 .6
12 .2 C6 .6
13.5 .25 C3,E4,G4,C5 .75
15.5 .25 C3,E4,G4,C5 .3
""", spread=5, voice=.05)
piece('low chords', 70, """
0 3.9 C2,G2,C3 .6
4 3.9 A1,E2,A2,E3 .58
8 3.9 F1,C2,F2,C3 .62
12 5 G1,D2,G2,D3 .55
P 0 3.85
P 4 7.85
P 8 11.85
P 12 17
""")
piece('middle chords', 70, """
0 2.9 C3,G3,E4,B4 .42
3 2.9 A2,G3,C4,E4 .42
6 2.9 D3,A3,C4,F4 .45
9 1.45 G2,F3,B3,D4 .42
10.5 1.45 G2,F3,B3,E4 .4
12 5 C3,G3,D4,E4 .36
P 0 2.9
P 3 5.9
P 6 8.9
P 9 11.9
P 12 17
""", spread=12, voice=.1, sway=.015)
piece('high chords', 70, """
0 2.9 C4,G4,E5,G5 .42
3 2.9 F4,C5,E5,A5 .45
6 2.9 D4,A4,F5,C6 .5
9 5 G4,D5,G5,B5 .38
P 0 2.9
P 3 5.9
P 6 8.9
P 9 14
""", spread=12, voice=.08, sway=.015)

def play(name, seed=5):
    """The events (seconds, what, key, force) of a piece as two hands play it."""
    bpm, text, spread, voice, sway, end = PIECES[name]; r = random.Random(seed); notes, pedal = [], []
    for l in text.strip().split('\n'):
        a = l.split()
        if not a: continue
        if a[0] == 'P': pedal.append((float(a[1]), float(a[2]))); continue
        at, d, ks, v = float(a[0]), float(a[1]), [key(k) for k in a[2].split(',')], float(a[3])
        for i, k in enumerate(ks): notes.append([at, d, k, v, i == len(ks) - 1 and len(ks) > 1, len(ks)])
    last = max(n[0] for n in notes); phase = r.random()
    def when(b):  # the beat breathes, and the last bar slows down
        import math
        slow = max(0., b - (last - 4)); return (b + sway * 4 * math.sin(2 * math.pi * (b / 16 + phase)) - sway * 4 * math.sin(2 * math.pi * phase) + end * slow * slow / 16) * 60 / bpm
    ev = []
    for at, d, k, v, top, many in notes:
        t = when(at) + (0 if top or many == 1 else r.uniform(.2, 1) * spread * 1.6 / 1000) + r.gauss(0, .0035); f = v + (voice if top else -voice * .5 if many > 1 else 0) + r.gauss(0, .022)
        ev += [(max(t, 0) + .05, 'on', k, min(max(f, .05), 1)), (max(when(at + d) + .05 + r.gauss(0, .008), t + .07), 'off', k, 0)]
    for a, b in pedal: ev += [(when(a) + .05 + .03, 'pedal', 1, 0), (when(b) + .05, 'pedal', 0, 0)]
    return sorted(ev, key=lambda e: (e[0], e[1] == 'on'))

if __name__ == '__main__':
    for n in PIECES:
        with open(f'{sys.argv[1]}/{n.replace(" ", "_")}.txt', 'w') as f:
            for t, w, k, v in play(n): f.write(f'{t:.4f} {w} {k} {v:.3f}\n')
    print(len(PIECES), 'pieces')
