"""Guitar solos written as melodies (1.14). The leads of 1.12 and 1.13 walked at random inside a scale box, which is why the owner
heard "MIDI files" and no line in them. These are composed, one for each phrase of tools/solos/: a short idea low on the neck, its
answer, a take-off, a peak and a way home, landing on the chords. Bends, slides and vibrato are rare (their rule).

The notation, one line of text a solo, written in A over the phrase's own chords (tools/chops_112.py repeats them as often as the
solo is long):
  a b c# d ...   the note, in the octave nearest to the note before it (a solo starts from A3, the seventh fret of the D string);
                 ' an octave up, , an octave down
  1 2 4 8 6      whole, half, quarter, eighth, sixteenth, kept until the next number; 3 a triplet eighth, 9 a triplet sixteenth; a dot as usual
  r              a rest;  |  a bar line (checked)
  ~ vibrato   h hammered or pulled off from the note before   s slid into   ^ bent up a whole tone into the note   % half a tone
  p under the palm   x a dead note   ! loud   - short   k the pick raked over the strings below on its way to the note
  a+e            two notes together   o the octave below as well   u the unison bend: the same note bent up to on the next string
  @7             the hand moves to the seventh fret here (otherwise the program finds the fingering)

`play()` turns a solo into the performance format of tools/perf_112.py: which string and fret, by the least movement of the hand; what
is picked and what is pulled off in a run; how hard, by where the note lies in its phrase; and how far off the grid.
"""
import random, re
import perf_112 as perf

OPEN = perf.OPEN; PC = {'c': 0, 'd': 2, 'e': 4, 'f': 5, 'g': 7, 'a': 9, 'b': 11}
LEN = {'1': 48, '2': 24, '4': 12, '8': 6, '6': 3, '3': 4, '9': 2}
TOKEN = re.compile(r"([a-gr])(#?)([',]*)([1-9]?)(\.?)([~hs^%px!\-kou]*)$")

class Note:
    def __init__(s, at, ln, pitch, how, pair=None): s.at, s.ln, s.pitch, s.how, s.pair, s.hand = at, ln, pitch, how, pair, None
def parse(text, name=''):
    """The notes of a solo and its length in bars."""
    out, at, ln, ref, hand = [], 0, 6, 57, None
    for b, bar in enumerate(x for x in text.replace('\n', ' ').split('|') if x.strip()):
        assert at == b * 48, (name, 'bar', b, 'is', at - (b - 1) * 48, 'ticks')
        for tok in bar.split():
            if tok[0] == '@': hand = int(tok[1:]); continue
            pitches = []
            for part in tok.split('+'):
                m = TOKEN.match(part); assert m, (name, tok); n, sharp, octv, d, dot, how = m.groups()
                if d: ln = LEN[d]
                if dot: ln = ln * 3 // 2
                if n == 'r': break
                p = PC[n] + len(sharp); near = pitches[0] if pitches else ref; k = near + (p - near + 6) % 12 - 6; k += 12 if k - near == -6 else 0
                k += 12 * (octv.count("'") - octv.count(',')); pitches.append(k)
            if pitches: out.append(Note(at, ln, pitches[0], how, pitches[1] if len(pitches) > 1 else None)); out[-1].hand = hand; hand = None; ref = pitches[0]
            at += ln
    bars = text.replace('\n', ' ').strip().strip('|').count('|') + 1; assert at == bars * 48, (name, 'the last bar is', at - (bars - 1) * 48, 'ticks')
    return out, bars

def fingering(notes, riff):
    """String and fret of each note, by the least movement of the hand: states are (string, fret, the first finger's fret)."""
    INF = 1e9; prev = None; back = []
    for i, n in enumerate(notes):
        bend = 2 if '^' in n.how or 'u' in n.how else 1 if '%' in n.how else 0; cur = {}
        for s in range(6):
            f = n.pitch - OPEN[s]
            if not 0 <= f <= 20: continue
            if bend and (f - bend < 4 or s < 2): continue
            if 'u' in n.how and (s < 2 or s + 1 > 5 or n.pitch - OPEN[s + 1] < 1): continue
            if 'o' in n.how and (s < 2 or n.pitch - 12 - OPEN[s - 2] < 0): continue
            if n.pair is not None:
                if not any(0 <= n.pair - OPEN[t] <= 20 and abs(n.pair - OPEN[t] - f) <= 3 for t in (s + 1, s - 1, s + 2) if 0 <= t < 6): continue
            own = (.0 if riff else 2.5) if f == 0 else .12 * max(0, 5 - f) * (0 if riff else 1) + .35 * max(0, f - 16)
            own += (.6 if n.ln >= 12 and s == 5 and f < 10 else 0) + (.8 * (s == 5) if bend else 0) + (1.2 * max(0, s - 2) if 'p' in n.how else 0)
            for h in ([None] if f == 0 else range(max(1, f - 3), f + 1)):
                hh = h
                if n.hand is not None and h is not None and abs(h - n.hand) > 1: continue
                best = None
                if prev is None: best = (own + (0 if h is None or riff else .1 * abs(h - 7)), None)
                else:
                    for (ps, pf, ph), (c, _) in prev.items():
                        same = any(m in n.how for m in 'hs'); gap = n.at - notes[i - 1].at - notes[i - 1].ln
                        if same and (ps != s or pf == f or abs(pf - f) > (5 if 'h' in n.how else 7)): continue
                        c += own
                        if h is None: hh = ph
                        elif ph is not None: d = abs(h - ph); c += 0 if d == 0 else (.7 + .45 * d) * (.5 if gap >= 6 or notes[i - 1].ln >= 12 or 's' in n.how else 1)
                        c += .25 * max(0, abs(ps - s) - 1) + (.35 if ps != s and pf == f and f > 0 and n.ln <= 3 else 0)  # the same finger rolled over two strings
                        if best is None or c < best[0]: best = (c, (ps, pf, ph))
                if best and ((s, f, hh) not in cur or best[0] < cur[(s, f, hh)][0]): cur[(s, f, hh)] = best
        assert cur, ('no place for note', i, n.pitch, n.how); back.append(cur); prev = cur
    k = min(prev, key=lambda q: prev[q][0]); out = []
    for cur in reversed(back): out.append(k[:2]); k = cur[k][1]
    return out[::-1]

def play(text, sub, bpm, seed, name=''):
    """The solo as a performance: (its text, its bars)."""
    notes, bars = parse(text, name); rnd = random.Random(seed); P = perf.Perf(sub, bars, bpm, rnd); riff = sum(n.pitch < 52 for n in notes) > .6 * len(notes)
    where = fingering(notes, riff); top = max(n.pitch for n in notes); low = min(n.pitch for n in notes); legato = {'Heavy metal': .35, 'Hard rock': .6, 'Punk': .2, 'Blues': .6, 'Country': .5}.get(sub, .5)
    phrase = [0]  # a phrase ends at a rest of an eighth or after a note of a quarter and a half
    for a, b in zip(notes, notes[1:]): phrase.append(phrase[-1] + (b.at - a.at - a.ln >= 6 or a.ln >= 18))
    for i, (n, (s, f)) in enumerate(zip(notes, where)):
        p = notes[i - 1] if i else None; ps = where[i - 1] if i else (-1, -1); beat, bar = n.at % 12, n.at % 48; first = not i or phrase[i] != phrase[i - 1]
        v = (.68 if riff else .7) + .16 * (n.pitch - low) / max(1, top - low) + (.09 if bar == 0 else .06 if beat == 0 else .02 if beat == 6 else -.04) + (.05 if n.ln >= 12 else 0) + (.04 if first else 0) + (.14 if '!' in n.how else 0)
        kind = perf.PICK; bend = 0; quick = n.ln <= 4
        if 'h' in n.how: kind = perf.HAMMER
        elif 's' in n.how: kind = perf.SLIDE
        elif '^' in n.how or '%' in n.how: kind = perf.BEND; bend = 2 if '^' in n.how else 1
        elif 'x' in n.how: kind = perf.CHK; v = .5 + .1 * rnd.random()
        elif quick and p and ps[0] == s and p.ln <= 4 and p.at + p.ln == n.at and f != ps[1] and abs(f - ps[1]) <= 4 and beat != 0 and 'p' not in n.how and rnd.random() < legato: kind = perf.HAMMER
        if kind == perf.HAMMER: v -= .1
        push = rnd.choice((2, 4, 6)) if n.ln >= 12 else rnd.choice((-3, -1, 0, 1)); ln = max(1, n.ln // 2) if '-' in n.how else n.ln
        if 'k' in n.how:
            for j, t in enumerate(range(max(0, s - 2), s)): P.note(n.at - (s - t), 1, t, max(f - 1, 1), .45 + .08 * j, kind=perf.CHK)
        if 'u' in n.how: P.note(n.at, ln, s, f - 2, v, kind=perf.BEND, bend=2, push=push); P.note(n.at, ln, s + 1, n.pitch - OPEN[s + 1], v - .06, push=push); continue
        if 'o' in n.how: P.note(n.at, ln, s - 2, n.pitch - 12 - OPEN[s - 2], v, push=push, palm=2 if 'p' in n.how else 0); v -= .05
        if n.pair is not None:
            t = min((t for t in (s + 1, s - 1, s + 2) if 0 <= t < 6 and 0 <= n.pair - OPEN[t] <= 20), key=lambda t: abs(n.pair - OPEN[t] - f)); P.note(n.at, ln, t, n.pair - OPEN[t], v - .06, push=push, palm=2 if 'p' in n.how else 0)
        if kind == perf.BEND: P.note(n.at, ln, s, f - bend, v, kind=kind, bend=bend, fast=n.ln <= 6, vib='~' in n.how, push=push)
        else: P.note(n.at, ln, s, f, v, kind=kind, palm=2 if 'p' in n.how else 0, vib='~' in n.how, push=push)
    return P.encode(), bars

def show(text, sub='Hard rock', chords=(), name=''):
    """For writing: the frets by string, and which long and first notes lie outside the chord (`chords`: one set of pitch classes for each twelfth of a beat)."""
    notes, bars = parse(text, name); riff = sum(n.pitch < 52 for n in notes) > .6 * len(notes); w = fingering(notes, riff); NN = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'G#', 'A', 'Bb', 'B']; out = []
    for b in range(bars):
        line = []
        for n, (s, f) in zip(notes, w):
            if n.at // 48 != b: continue
            c = chords[n.at % len(chords)] if chords else None; off = c is not None and (n.ln >= 12 or n.at % 48 == 0) and n.pitch % 12 not in c
            line.append(f'{"EADGBe"[s]}{f}{"*" if off else ""}')
        out.append(' '.join(line))
    return f'{name}: {bars} bars, {len(notes)} notes, {NN[min(n.pitch for n in notes) % 12]}{min(n.pitch for n in notes) // 12 - 1} to {NN[max(n.pitch for n in notes) % 12]}{max(n.pitch for n in notes) // 12 - 1}\n    ' + '\n    '.join(out)

def solos(path=None):
    import os
    out = {}
    for line in open(path or os.path.join(os.path.dirname(os.path.abspath(__file__)), 'solos_114.txt')):
        if line.strip() and line[0] != '#': name, text = line.split(':', 1); assert name not in out, name; out[name] = text.strip()
    return out
