#!/usr/bin/env python3
"""Guitar performances for Axechops (1.12, dev/GUITAR.md). The Rock and Acoustic phrases, and Electronic's Pop and Ambient,
get a second form next to their notes: how a guitarist plays the same progression. The notes stay for the pianos and synths;
a guitar preset plays the performance (engine/Chops.h decodePlay, Synth::chopPerform). The owner's brief (2026-12-21, "Guitar
performances prompt.md"): a guitar is not a piano. At most six notes, one hand position, open strings ring, real voicings
(open shapes, barres, power chords, shells, triads on the top three), fretting and picking hands written apart. Every strum
has a direction (down 85 to 110, up 65 to 85 of 127, never twice the same), a stagger (5 to 12 ms punk, 15 to 35 ms slow,
60 to 100 ms ambient), which strings, a palm, pushes and pulls of 5 to 15 ms; muted "chk" hits in funk; fingerpicking by
finger (Travis, p-i-m-a, rolls); riffs and solos in one box with hammer-ons, pull-offs, slides, bends that land on chord
tones and held notes that get vibrato (the engine adds it), phrases with breaths, dynamics that build, strong endings.

Everything is written in A: the engine's capo moves it to the key, as low on the neck as the phrase allows.
Format (ChopInfo::play): voicing count, voicings of six frets + 1 (0 = not played), then events of nine characters:
start (2), length (2), voicing or fret, strings as six bits, velocity step, kind + 8 x palm, (push + 8) + 16 x stagger.
Kinds: 0 pick, 1 down, 2 up, 3 muted hit, 4 hammer-on or pull-off, 5 slide, 6 harmonic, 7 bend (palm bits: quarter, half,
full, up and back; stagger bit: fast).
"""
import random
from chops_19 import BAR, ALPHA, semis, tones, MAJOR, MINOR, DORIAN, PHRYGIAN, MIXO, LYDIAN, HARM, MELO, chord_at

OPEN = [40, 45, 50, 55, 59, 64]  # E A D G B E
KEY = 9
PICK, DOWN, UP, CHK, HAMMER, SLIDE, HARMONIC, BEND = range(8)
MAJORISH = {MAJOR, LYDIAN, MIXO}
STAG = {'Heavy metal': 1, 'Hard rock': 1, 'Punk': 1, 'Country': 2, 'Jazz': 2, 'Soul': 1, 'Blues': 2, 'House': 1, 'Pop': 2, 'Ambient': 3}
PUSH = {'Heavy metal': -3, 'Hard rock': -2, 'Punk': -5, 'Country': 0, 'Jazz': 2, 'Soul': 3, 'Blues': 2, 'House': 0, 'Pop': 0, 'Ambient': 4}

def pc(deg, scale, alt=0): return (KEY + semis(deg, scale, alt)) % 12
class Chord:
    def __init__(s, deg, scale, ext):
        s.deg = deg; s.root = pc(deg, scale); s.third = pc(deg + 2, scale); s.fifth = pc(deg + 4, scale); s.seventh = pc(deg + 6, scale); s.ninth = pc(deg + 8, scale)
        s.pcs = [pc(t, scale) for t in tones(deg, ext)]; s.minor = (s.third - s.root) % 12 == 3
        if s.seventh not in s.pcs and ext >= 7: s.pcs.append(s.seventh)

# ---------------------------------------------------------------- the fretting hand: voicings
def find(s, want, pos, opens):
    for f in ([0] if opens else []) + list(range(max(pos, 1 if opens else 0), pos + 4)):
        if (OPEN[s] + f) % 12 in want: return f
    return None
def voice(ch, pos, opens, strings=range(6), bass=True):
    out = [-1] * 6; started = False
    for s in strings:
        f = find(s, {ch.root} if (bass and not started) else set(ch.pcs), pos, opens)
        if f is None:
            if not started: continue
            return None
        out[s] = f; started = True
    if sum(1 for f in out if f >= 0) < 3 or not any(f >= 0 and (OPEN[s] + f) % 12 == ch.third for s, f in enumerate(out)): return None
    return out
def shell(ch, p, opens):  # root, seventh, third on three strings: the jazz comper's
    for b in (0, 1):
        f = [find(b, {ch.root}, p, opens), find(b + 2, {ch.seventh}, p, opens), find(b + 3, {ch.third}, p, opens)]
        if None not in f: out = [-1] * 6; out[b], out[b + 2], out[b + 3] = f; return out
    return None
def ringing_top(v, ch):
    """1.13 cycle 12, the pop acoustic's drone: the top two strings stay open through the changes where the open note is a chord
    tone or a colour (2, 4, 6, b7, 7); a major chord may lose its third to it (the sus2 and sus4 of pop), a minor chord keeps it."""
    if v is None: return None
    v = list(v); colour = set(ch.pcs) | {(ch.root + d) % 12 for d in (2, 5, 9, 10, 11)}
    for s in (5, 4):
        if v[s] < 0 or v[s] == 0 or OPEN[s] % 12 not in colour: continue
        w = list(v); w[s] = 0
        if ch.minor and not any(f >= 0 and (OPEN[t] + f) % 12 == ch.third for t, f in enumerate(w)): continue
        v = w
    return v
def shape(ch, prev, kind='full'):
    """A playable voicing near the hand: the open position when the chord has one, else a barre at the root."""
    rf = [(ch.root - OPEN[0]) % 12, (ch.root - OPEN[1]) % 12]; best = None
    for p, opens in [(0, True)] + [(p, False) for p in range(1, 12)]:
        if kind == 'full': v = voice(ch, p, opens)
        elif kind == 'pop': v = ringing_top(voice(ch, p, opens), ch)
        elif kind == 'top': v = voice(ch, p, opens, [3, 4, 5], bass=False)
        elif kind == 'mid': v = voice(ch, p, opens, [2, 3, 4], bass=False)
        else: v = shell(ch, p, opens)
        if v is None: continue
        cost = (0 if opens else 2) + abs(p - prev) * .4 + (0 if (p in rf or opens) else 3)
        if best is None or cost < best[0]: best = (cost, v, p)
    assert best, (ch.pcs, kind)
    return best[1], best[2]
def power(ch, prev, stay=False):
    f = (ch.root - OPEN[0]) % 12; v = [f, f + 2, f + 2, -1, -1, -1]
    g = (ch.root - OPEN[1]) % 12
    if (f > 9 if stay else (f > 7 or abs(f - prev) > 5)) and g <= 9: v = [-1, g, g + 2, g + 2, -1, -1]; f = g  # stay: a metal riff slides along the low string, the shape stays (1.13)
    return v, f
def bass_pos(ch, prev):  # the root on the E or A string, near the hand
    c = [(0, (ch.root - OPEN[0]) % 12), (1, (ch.root - OPEN[1]) % 12)]
    return min(c, key=lambda x: (x[1] > 9, abs(x[1] - prev), x[1]))
def played(v): return [s for s in range(6) if v[s] >= 0]
def alt_bass(v, ch):
    """The alternating bass of a boom-chick or a Travis thumb: the chord's fifth, on a string below the root or inside the shape (A/E, D/A, C/G, G/D), else the next string up."""
    ps = played(v); bass = ps[0]
    for s in range(bass): 
        for f in range(0, 4):
            if (OPEN[s] + f) % 12 == ch.fifth: return s, f
    for s in ps[1:]:
        if (OPEN[s] + v[s]) % 12 == ch.fifth: return s, v[s]
    return ps[1], v[ps[1]]
def mask_of(strings): return sum(1 << s for s in strings)

# ---------------------------------------------------------------- the piece
class Perf:
    def __init__(s, sub, bars, bpm, rnd):
        s.v = []; s.ev = []; s.sub = sub; s.bars = bars; s.end = bars * BAR; s.bpm = bpm; s.rnd = rnd; s.stag = STAG.get(sub, 2); s.push = PUSH.get(sub, 0); s.lift = 1  # lift: a per-bar velocity factor (1.13 cycle 12, the pop build)
    def vo(s, v):
        v = list(v)
        if v not in s.v: s.v.append(v)
        return s.v.index(v)
    def add(s, at, ln, c, mask, vel, kind, palm=0, push=None, stag=None):
        at = int(round(at)); ln = int(max(1, round(ln)))
        if at < 0 or at >= s.end or not mask: return
        vel = min(1, max(.08, vel * s.lift + s.rnd.uniform(-.03, .03)))  # never the same twice
        s.ev.append([at, min(ln, s.end + 2 - at), int(c), int(mask), vel, kind, palm, s.push if push is None else push, s.stag if stag is None else stag])
    def strum(s, at, ln, c, strings, vel, up=False, palm=0, push=None, stag=None, chk=False):
        s.add(at, ln, c, mask_of(strings), vel * (.8 if up else 1), CHK if chk else UP if up else DOWN, palm, push, stag)
    def note(s, at, ln, string, fret, vel, kind=PICK, palm=0, push=None, bend=0, fast=False, vib=False):
        if kind == CHK: kind = PICK; palm = 3  # a muted hit on one string: a dead pick
        if kind in (HAMMER, SLIDE):  # the note before on the string rings into this one (a tick over), so the hand changes it instead of plucking again
            for e in reversed(s.ev):
                if e[3] == 1 << string and e[0] < at: e[1] = max(e[1], int(round(at)) + 1 - e[0]); break
        s.add(at, ln, fret, 1 << string, vel, kind, bend if kind == BEND else palm, push, ((1 if fast else 0) | (0 if vib else 2)) if kind == BEND else (1 if vib else 0))  # vibrato is the player's decision (round 4): bit 0 on a picked note, a bend held plain with bit 1
    def count(s):
        n = 0
        for e in s.ev: n += bin(e[3]).count('1') if e[5] in (DOWN, UP, CHK) else 1
        return n
    def encode(s):
        assert len(s.v) <= 16 and s.count() <= 900, (len(s.v), s.count())
        out = ALPHA[len(s.v)] + ''.join(ALPHA[f + 1] for v in s.v for f in v)
        for at, ln, c, mask, vel, kind, palm, push, stag in sorted(s.ev):
            v = max(0, min(63, int(round(vel * 64)) - 1)); push = max(-8, min(7, int(round(push))))
            assert 0 <= at < 4096 and 1 <= ln < 4096 and 0 <= c < 64 and 0 < mask < 64 and 0 <= palm < 4 and 0 <= stag < 4
            out += ALPHA[at >> 6] + ALPHA[at & 63] + ALPHA[ln >> 6] + ALPHA[ln & 63] + ALPHA[c] + ALPHA[mask] + ALPHA[v] + ALPHA[kind | palm << 3] + ALPHA[(push + 8) | stag << 4]
        return out

def accent(slot16):  # the loud sixteenths of a bar: 1, the and of 2, 4
    return slot16 in (0, 6, 12)
def dv(rnd, lo=.67, hi=.87): return rnd.uniform(lo, hi)   # a down stroke, 85 to 110 of 127
def uv(rnd, lo=.51, hi=.67): return rnd.uniform(lo, hi)   # an up stroke, 65 to 85

# ---------------------------------------------------------------- riffs: the driven electric's rhythm hand (1.14)
def riffs(P, sub, segs, bars, scale, ext, rnd):
    """Heavy metal, hard rock and punk rhythm, after the owner's verdict on 1.13 ("still sound like midi files. the decay and cutoff
    is not right ... improve muting, decay timings") and a real player through a real amp (dev/GUITAR.md, 1.14): a riff is three
    lengths, not one. A stab rings and is stopped by the hand, a chug dies under the palm on the low string, and a rest is silence.
    The low string pedals the chord's root and the power chords land around it; the engine keeps these lengths as written
    (Chops.h, tight). X a chord held to its written end, x a short stab, m a chug on two strings, l a single low string, all in ticks."""
    seed = rnd.getstate()[1][0]; pattern = rnd.randrange(4); prev = 0; stay = sub == 'Heavy metal'; fast = P.bpm > 168
    BARS = {'Heavy metal': [
        # the stab and chug: a chord, the hand stops it, chugs run into the next one, a hole before the bar turns
        ([('X', 0, 5), ('m', 9, 2), ('l', 12, 2), ('l', 15, 2), ('X', 18, 7), ('m', 30, 2), ('l', 33, 2), ('x', 36, 3), ('x', 42, 3)], [('X', 0, 5), ('m', 9, 2), ('l', 12, 2), ('l', 15, 2), ('X', 18, 7), ('m', 30, 2), ('l', 33, 2), ('X', 36, 8)]),
        # the gallop, stopped on four
        ([('m', 0, 4), ('l', 6, 2), ('l', 9, 2), ('m', 12, 4), ('l', 18, 2), ('l', 21, 2), ('m', 24, 4), ('l', 30, 2), ('l', 33, 2), ('X', 36, 6)], [('m', 0, 4), ('l', 6, 2), ('l', 9, 2), ('m', 12, 4), ('l', 18, 2), ('l', 21, 2), ('X', 24, 5), ('m', 33, 2), ('X', 36, 8)]),
        # half time: one big chord, silence, a burst of chugs
        ([('X', 0, 16), ('l', 27, 2), ('l', 30, 2), ('l', 33, 2), ('x', 36, 3), ('m', 42, 3)], [('X', 0, 10), ('m', 15, 2), ('x', 18, 3), ('m', 27, 2), ('l', 30, 2), ('l', 33, 2), ('X', 36, 7)]),
        # the machine: three and three and two, the chugs grouped against the beat
        ([('m', 0, 2), ('l', 3, 2), ('x', 9, 2), ('m', 12, 2), ('l', 15, 2), ('x', 21, 2), ('m', 24, 2), ('l', 27, 2), ('x', 33, 2), ('m', 36, 3)], [('m', 0, 2), ('l', 3, 2), ('x', 9, 2), ('m', 12, 2), ('l', 15, 2), ('x', 21, 2), ('X', 24, 14)])],
      'Hard rock': [
        # the open riff: a chord, air, two pushes, air
        ([('X', 0, 8), ('x', 18, 4), ('X', 24, 9)], [('X', 0, 8), ('x', 18, 4), ('x', 24, 4), ('x', 30, 3), ('X', 36, 8)]),
        # chugged eighths under the palm with the chord on one, the and of two and four
        ([('X', 0, 5), ('m', 6, 4), ('m', 12, 4), ('X', 18, 8), ('m', 30, 4), ('X', 36, 7)], [('X', 0, 5), ('m', 6, 4), ('m', 12, 4), ('X', 18, 8), ('x', 30, 3), ('X', 36, 9)]),
        # the boogie on two strings: the fifth and the sixth, short under a light palm
        ([('b', 0, 5), ('b', 6, 4), ('B', 12, 5), ('B', 18, 4), ('b', 24, 5), ('b', 30, 4), ('B', 36, 5), ('b', 42, 4)], [('b', 0, 5), ('b', 6, 4), ('B', 12, 5), ('B', 18, 4), ('X', 24, 7), ('x', 36, 5)]),
        # stop time: one chord and a rest, the answer low
        ([('x', 0, 5), ('l', 24, 4), ('l', 30, 2), ('l', 33, 2), ('x', 36, 4)], [('x', 0, 5), ('x', 12, 5), ('l', 24, 4), ('l', 30, 4), ('X', 36, 8)])],
      'Punk': [
        # down strokes all the way, the last half beat cut
        ([('X', t, 5) for t in range(0, 42, 6)], [('X', t, 5) for t in range(0, 30, 6)] + [('x', 30, 4), ('X', 36, 8)]),
        # two beats held down, two let loose
        ([('m', 0, 4), ('m', 6, 4), ('m', 12, 4), ('m', 18, 4), ('X', 24, 5), ('X', 30, 5), ('X', 36, 5), ('x', 42, 3)], [('m', 0, 4), ('m', 6, 4), ('m', 12, 4), ('m', 18, 4), ('X', 24, 5), ('X', 30, 5), ('X', 36, 7)]),
        # the push: the chord on one and the and of two, off the strings between
        ([('X', 0, 9), ('x', 12, 3), ('X', 18, 9), ('x', 30, 4), ('x', 36, 4), ('x', 42, 3)], [('X', 0, 9), ('x', 12, 3), ('X', 18, 9), ('X', 36, 7)]),
        # muted all through, open on the turn
        ([('m', t, 4) for t in range(0, 48, 6)], [('m', t, 4) for t in range(0, 24, 6)] + [('X', 24, 5), ('X', 30, 5), ('X', 36, 7)])]}[sub]
    A, B = BARS[pattern]
    for b in range(bars):
        turn = b == bars - 1 or b % 2 == 1; plan = B if turn else A
        if bars >= 4 and b == bars - 2 and pattern != 3: plan = A
        for what, t, ln in plan:
            at = b * BAR + t; st, sl, d = next(x for x in segs if x[0] <= at < x[0] + x[1]); ch = Chord(d, scale, ext)
            if at == st or t == plan[0][1]: v, prev = power(ch, prev, stay=stay)
            ps = played(v); beat = t % 12 == 0
            if what in 'Xx': P.strum(at, ln, P.vo(v), ps, dv(rnd, .88, .98) if t == 0 else dv(rnd, .8, .92), stag=1)
            elif what == 'm': P.strum(at, ln, P.vo(v), ps[:2], dv(rnd, .8, .9) if beat else dv(rnd, .68, .8), palm=3 if sub == 'Heavy metal' else 2, stag=1)
            elif what == 'l': P.note(at, ln, ps[0], v[ps[0]], dv(rnd, .76, .86) if beat else dv(rnd, .6, .72), palm=3 if sub == 'Heavy metal' else 2)
            elif what in 'bB': w = list(v[:]); w[ps[0]] = v[ps[0]]; w[ps[1]] = v[ps[0]] + (2 if what == 'b' else 4); w = [w[s] if s in ps[:2] else -1 for s in range(6)]; P.strum(at, ln, P.vo(w), ps[:2], dv(rnd, .8, .92) if beat else dv(rnd, .68, .8), palm=1, stag=1)

# ---------------------------------------------------------------- chords: strums
def strums(P, sub, segs, bars, scale, ext, rnd):
    if sub in ('Heavy metal', 'Hard rock', 'Punk'): return riffs(P, sub, segs, bars, scale, ext, rnd)  # 1.14
    embLeft = None  # 1.13 cycle 24: the soul player's hammered decoration, one or two in eight bars (decided from the first section's dice, below)
    """The chord guitar in a band: it leaves the low strings to the bass (top four, top three for soul and house; power chords
    where the style doubles the bass), keeps one pattern for the section with a change in the last bar, and never plays
    boom-chick bass notes (those belong to a guitar alone: see picking)."""
    prev = 0; kind = {'Jazz': 'shell', 'Soul': 'top', 'House': 'top'}.get(sub, 'full')
    if sub == 'Pop' and rnd.random() < .6: kind = 'pop'  # 1.13 cycle 12: the top two strings ring open through the changes
    pattern = rnd.randrange(3); muted = rnd.random() < .5; seed = rnd.random(); nbar = 0; total = bars
    for i, (st, ln, d) in enumerate(segs):
        ch = Chord(d, scale, ext)
        if sub in ('Heavy metal', 'Hard rock', 'Punk'): v, prev = power(ch, prev, stay=sub == 'Heavy metal')
        else: v, prev = shape(ch, prev, kind)
        c = P.vo(v); ps = played(v); band = ps[-4:] if kind in ('full', 'pop') else ps; top = ps[-3:] if len(ps) > 3 else ps
        if sub in ('Country', 'Blues', 'Pop'): ps = band  # the bass has the low strings
        nxt = Chord(segs[(i + 1) % len(segs)][2], scale, ext)
        for b in range(st, st + ln, BAR):
            bl = min(BAR, st + ln - b); first = b == st; lastbar = total >= 2 and b + bl >= total * BAR; nbar += 1
            rb = random.Random(seed + (1 if lastbar else 0) + (0 if sub == 'Heavy metal' else .5 * (nbar % 2)))  # a two-bar pattern for the section, one change in the last bar; a metal riff is one bar played again (1.13)
            P.lift = .92 + .12 * (nbar - 1) / (total - 1) if sub == 'Pop' and total >= 4 else 1  # 1.13 cycle 12: a pop strummer builds across the phrase, 13 % louder by the last bar
            hole = rb.random() < .5  # every other bar or so leaves the last beat (or the and of four) to the ringing chord (round 4)
            if sub == 'Heavy metal':
                if pattern == 0:  # chugs: palm-muted eighths, the chord open on the one and on a syncopation (the same one every bar: it is the riff; the last bar moves it)
                    syncs = [18, 30, 42]; sync = random.Random(seed).choice(syncs)
                    if lastbar: sync = rb.choice([x for x in syncs if x != sync])
                    for t in range(0, bl, 6):
                        opened = t == 0 or t == sync
                        P.strum(b + t, 12 if opened else 5, c, ps, dv(rnd, .8, .95) if opened else dv(rnd, .62, .76), palm=0 if opened else 3)
                elif pattern == 1:  # the gallop: an eighth and two sixteenths a beat; the last bar of the riff lets the chord ring on four
                    for t in range(0, bl, 12):
                        if t == 36 and lastbar: P.strum(b + t, 12, c, ps, dv(rnd, .8, .92)); continue  # the chord rings for the last beat
                        P.strum(b + t, 12 if (t == 0 and first) else 5, c, ps, dv(rnd, .78, .9), palm=0 if (t == 0 and first) else 3); P.strum(b + t + 6, 2, c, ps[:2], dv(rnd, .6, .7), palm=3); P.strum(b + t + 9, 2, c, ps[:2], dv(rnd, .65, .76), palm=3)  # the gallop's quick pair on the two low strings
                else:  # half time: the chord rings, muted hits in the gaps
                    P.strum(b, 24, c, ps, dv(rnd, .85, .97)); P.strum(b + 18, 2, c, ps, .4, chk=True); P.strum(b + 30, 8, c, ps, dv(rnd, .7, .8), palm=2)
                    if lastbar and bl >= 48: P.strum(b + 42, 6, c, ps, dv(rnd, .8, .9), push=-3)  # the last bar pushes the chord into the next phrase
                    else: P.strum(b + 42, 2, c, ps, .4, chk=True)
            elif sub == 'Hard rock':
                if pattern == 0:  # eighths, the accents open
                    extra = 30 if rb.random() < .5 else -1
                    for t in range(0, bl, 6):
                        if not lastbar and t >= 36: continue  # 1.13: the last beat is a rest, the band plays it; the phrase's last bar fills it
                        op = t in (0, 24) or t == extra; P.strum(b + t, 10 if op else 3, c, ps if op else ps[:2], dv(rnd, .8, .92) if op else dv(rnd, .62, .74), palm=0 if op else 2)  # the open accents ring, the muted eighths are short chugs on the low strings
                elif pattern == 1:  # 1, the and of 2, 4: the rest muted hits
                    hits = [t for t in range(0, bl, 6) if t not in (0, 18, 36) and rb.random() < .6]
                    for t in range(0, bl, 6):
                        if t in (0, 18, 36): P.strum(b + t, 12 if t == 18 else 9, c, ps, dv(rnd, .8, .95))
                        elif t in hits: P.strum(b + t, 2, c, ps, .38, chk=True)
                else:  # down on the beats, 1 and 3 ring, 2 short under the palm, beat 4 a rest; the phrase's last bar fills it with 4 and an up stroke into the next (1.13)
                    for t in range(0, bl, 12):
                        if not lastbar and t == 36: continue
                        P.strum(b + t, 10 if t in (0, 24) else 5, c, ps, dv(rnd, .78, .9), palm=1 if t in (12, 36) else 0)
                    if lastbar: P.strum(b + 42, 5, c, top, uv(rnd), up=True)
            elif sub == 'Punk':
                step = 6 if P.bpm > 150 else 3
                for t in range(0, bl, step):
                    if hole and t >= 42: continue
                    op = t in (0, 24) or not muted; P.strum(b + t, step - 1 if muted else step, c, ps, dv(rnd, .82, .95) if t in (0, 24) else dv(rnd, .7, .82), palm=0 if op else 3, push=-5)
            elif sub == 'Country':  # 1.13 cycle 49: the weight on 2 and 4, one upstroke of the two bars left out, and a last bar that rings from beat 3
                breath = rb.choice((6, 18, 30)); stop = lastbar and total >= 4 and bl == BAR
                back = lambda t: (.78, .9) if t % 24 == 12 else (.64, .76)
                if pattern == 0:  # D DU UDU
                    for t, up, strings in ((0, False, ps), (12, False, ps), (18, True, top), (30, True, top), (36, False, ps), (42, True, top)):
                        if stop and t > 24 or up and t == breath: continue
                        if t < bl: P.strum(b + t, 6 if up else 10, c, strings, uv(rnd) if up else dv(rnd, *back(t)), up=up)
                    if stop: P.strum(b + 24, 22, c, ps, dv(rnd, .76, .86))
                else:  # a train beat: down on the beats, up between, the ands lighter
                    for t in range(0, bl, 6):
                        if hole and t == 42 or stop and t > 24 or t == breath: continue
                        up = t % 12 == 6; P.strum(b + t, 22 if stop and t == 24 else 5, c, top[-2:] if up else ps, uv(rnd, .5, .62) if up else dv(rnd, *back(t)), up=up)
            elif sub == 'Jazz':  # 1.13 cycle 19: a comper's figures, the hits a few ms ahead of the beat (the downbeat on it), the two-bar pattern of the section
                fig = rb.random()
                if fig < .4:  # four to the bar, a breath on 3 now and then, 2 and 4 leaning in
                    rest = 24 if rb.random() < .3 else -1
                    for t in range(0, bl, 12):
                        if t == rest: continue
                        P.strum(b + t, 5, c, ps, dv(rnd, .62, .72) if t in (12, 36) else dv(rnd, .55, .66), push=0 if t == 0 else -3)
                elif fig < .7:  # the Charleston: the one held, the and of two short
                    P.strum(b, 14, c, ps, dv(rnd, .62, .74), push=0); P.strum(b + 18, 4, c, ps, dv(rnd, .58, .7), push=-5)
                    if bl > 24 and rb.random() < .5: P.strum(b + 42, 4, c, top, uv(rnd, .5, .6), push=-6)  # and a pickup on the and of four
                else:  # hits on the and of one and on four, the chord ringing between
                    P.strum(b + 6, 12, c, ps, dv(rnd, .6, .72), push=-4)
                    if bl > 24: P.strum(b + 36, 8, c, ps, dv(rnd, .58, .7), push=-3)
                if b + bl == st + ln and bl >= 24 and rb.random() < .4 and i + 1 < len(segs):  # the next chord pushed on the and of the last beat
                    nv, _ = shape(nxt, prev, 'shell'); P.ev = [e for e in P.ev if e[0] < st + ln - 6]; P.strum(st + ln - 6, 6, P.vo(nv), played(nv), dv(rnd, .66, .76), push=-6)
            elif sub == 'Soul' or sub == 'Pop':
                emR = random.Random(seed + 11 + nbar)  # 1.13 cycle 41: the decoration has its own dice, so the ghosts repeat every two bars
                emb = -1  # 1.13: a soul player decorates the chord he just hit: one string hammered up a whole step and pulled back
                for t16 in range(0, bl // 3):
                    t = t16 * 3; r = rb.random()
                    if hole and t16 >= 14: continue  # the and of four left to the ringing chord
                    if t16 <= emb: continue  # the embellishment has those slots
                    if t16 % 8 == 0:
                        P.strum(b + t, 12, c, ps, dv(rnd, .72, .86))  # the full chord on 1 and 3, ringing through the ghosts
                        if sub == 'Soul' and embLeft is None: embLeft = (1 if emR.random() < .19 * bars else 0) + (1 if bars >= 8 and emR.random() < .5 else 0)
                        if sub == 'Soul' and embLeft > 0 and emR.random() < .3 and len(top) >= 2:
                            es = top[len(top) // 2]; f = v[es]
                            if 0 <= f <= 12: P.note(b + t + 3, 3, es, f + 2, uv(rnd, .56, .66), kind=HAMMER); P.note(b + t + 6, 5, es, f, uv(rnd, .5, .6), kind=HAMMER); emb = t16 + 2; embLeft -= 1
                    elif t16 % 4 == 0: P.strum(b + t, 6, c, top, dv(rnd, .64, .76))
                    elif t16 % 4 == 2: (P.strum(b + t, 4, c, top[-2:], dv(rnd, .66, .8) if accent(t16) else uv(rnd, .55, .66), up=not accent(t16)) if r < .6 else None)
                    elif r < (.25 if sub == 'Pop' else .4): P.strum(b + t, 2, c, top[-2:], rnd.uniform(.3, .42), up=t16 % 2 == 1, chk=True)  # ghost mutes between the strums, two strings
                    elif r < .45: P.strum(b + t, 3, c, top[-2:], uv(rnd, .48, .6), up=True)
            elif sub == 'Blues':
                turn = total >= 4 and b // BAR >= total - 2; inLast = b // BAR == total - 1; k0 = (b % BAR) // 12  # 1.13 cycle 17: the turnaround fills the last two bars of a phrase of four or more (a half-bar chord carries the walk on)
                if turn and not inLast:  # the walk-down: the chord's root falls a fret a beat on the B string (root, major seventh, seventh, sixth) over the thumb's bass
                    f = (ch.root - OPEN[4]) % 12; f += 12 if f < 5 else 0
                    for k, t in enumerate(range(0, bl, 12)):
                        k += k0; P.note(b + t, 11, ps[0], v[ps[0]], dv(rnd, .7, .8), push=-2); P.note(b + t, 10, 4, f - k, dv(rnd, .68, .8), push=2)
                        if rb.random() < .6: P.note(b + t + 6, 5, 5, max(0, f - k - 2) if k < 3 else f - 3 - 2, uv(rnd, .5, .6), push=2)  # the high E answers between the beats
                elif turn:  # the last bar: the shuffle stops on beat four for the top of the form, a muted pickup on the and
                    for t in range(0, bl, 12):
                        if k0 * 12 + t >= 36: P.strum(b + t, 2, c, ps, dv(rnd, .8, .9)); P.strum(b + t + 6, 3, c, top[-2:], uv(rnd, .45, .55), up=True, chk=True)
                        else: P.strum(b + t, 7, c, ps, dv(rnd, .72, .86), palm=1 if pattern == 2 else 0); P.strum(b + t + 6, 4, c, top[-2:], uv(rnd, .5, .62), up=True)
                else:
                    for t in range(0, bl, 12):
                        P.strum(b + t, 12 if (hole and t == 36) else 7, c, ps, dv(rnd, .7, .84), palm=1 if pattern == 2 else 0)
                        if rb.random() < .7 and not (hole and t == 36): P.strum(b + t + 6, 4, c, top[-2:], uv(rnd, .5, .62), up=True, chk=rb.random() < .3)
            elif sub == 'House':
                for t in range(0, bl, 12):
                    if t == 0 and first and rb.random() < .5: P.strum(b, 3, c, ps, dv(rnd, .7, .8), palm=2)
                    P.strum(b + t + 6, 3, c, ps, dv(rnd, .72, .86), palm=2, stag=1)  # the offbeat skank
                    if rb.random() < .6 and not (hole and t == 36): P.strum(b + t + 3, 2, c, ps[-3:], rnd.uniform(.3, .42), up=False, chk=True)  # 1.13: the funk hand keeps moving, muted sixteenths around the skank
                    if rb.random() < .7 and not (hole and t == 36): P.strum(b + t + 9, 2, c, ps[-2:], rnd.uniform(.3, .42), up=True, chk=True)
            elif sub == 'Ambient':
                if first: P.strum(b, ln, c, ps, dv(rnd, .55, .7), stag=3, push=4)
                elif rb.random() < .4: P.strum(b + 24, bl - 24, c, top, uv(rnd, .45, .58), up=True, stag=3, push=6)
            else:
                for t in range(0, bl, 12): P.strum(b + t, 10, c, ps, dv(rnd))

# ---------------------------------------------------------------- bass: the low strings
def bassline(P, sub, segs, bars, scale, ext, rnd):
    prev = 5; pattern = rnd.randrange(3); seed = rnd.getstate()[1][0]; P.push = 0; changes = 0  # a bass player sits on the grid; a slide into one chord change in four
    for i, (st, ln, d) in enumerate(segs):
        ch = Chord(d, scale, ext); s, f = bass_pos(ch, prev); prev = f; nxt = Chord(segs[(i + 1) % len(segs)][2], scale, ext); ns, nf = bass_pos(nxt, f)
        fifth = (s, f + 7) if f + 7 <= 12 and s == 0 else ((s - 1, f) if s == 1 else (s + 1, f + 2))  # the fifth: on the string below at the same fret, or above
        oct_ = (s + 2, f + 2); third = (s, f + (3 if ch.minor else 4)); b7 = (s + 2, f); sixth = (s + 2, f - 1) if f else (s + 1, 4); up5 = (s + 1, f + 2)  # 1.13 cycle 53: the seventh and the sixth had been 8 and 7 semitones, a flat sixth and the fifth again
        lead7 = b7 if (ch.root + 10) % 12 in {pc(k, scale) for k in range(7)} else sixth  # the seventh where the scale has it, else the sixth
        for b in range(st, st + ln, BAR):
            bl = min(BAR, st + ln - b); last = b + bl == st + ln; first = b == st; end = st + ln; fill = last and bl >= 24 and (i == len(segs) - 1 or rnd.random() < .35)  # a fill at the end of the phrase, sometimes at a chord change
            if last: changes += 1
            slide = fill and changes % 4 == 1 and sub not in ('Punk', 'Heavy metal')  # the slide into the next root: one change in four, never in metal or punk
            if sub in ('Heavy metal', 'Punk', 'Hard rock'):
                step = 6 if sub != 'Heavy metal' or pattern else 3
                for t in range(0, bl, step):
                    if fill and b + t >= end - 12:  # a fill into the next chord: a slide from two frets under, or the octave and the root; punk jumps to the octave (1.13 cycle 14)
                        if sub == 'Punk':
                            if b + t == end - 12: P.note(end - 12, 5, oct_[0], oct_[1], dv(rnd, .78, .88), palm=1); P.note(end - 6, 5, oct_[0], oct_[1], dv(rnd, .74, .84), palm=1)
                        elif b + t == end - 12 and slide: P.note(end - 12, 5, ns, max(0, nf - 2), dv(rnd, .7, .8), palm=1); P.note(end - 6, 6, ns, nf, dv(rnd, .76, .86), kind=SLIDE)
                        elif b + t == end - 12: P.note(end - 12, 5, oct_[0], oct_[1], dv(rnd, .7, .8), palm=2); P.note(end - 6, 5, s, f, dv(rnd, .72, .82), palm=2)
                        continue
                    op = t == 0 and first; ss, ff = s, f
                    if (b // BAR) % 2 and not fill and bl == BAR and t >= 36 and t % 6 == 0:  # 1.13 cycle 58: every other bar ends with a move of its own (pattern picks it), back on the root for the next one
                        ss, ff = (fifth if pattern else oct_) if t == 42 else (s, f)
                        if sub == 'Punk': ss, ff = fifth if t == 36 else lead7 if pattern else oct_
                    P.note(b + t, step if op else step - 1, ss, ff, dv(rnd, .8, .9) if t % 12 == 0 else dv(rnd, .64, .76), palm=0 if op else 2 if sub == 'Hard rock' else 3, push=-4)
            elif sub == 'Country':
                for t in range(0, bl, 12):
                    on = (s, f) if t in (0, 24) else fifth
                    P.note(b + t, 11, on[0], on[1], dv(rnd, .74, .86) if t in (0, 24) else dv(rnd, .62, .74))
                if fill and rnd.random() < .25:  # a walk up into the next root: hammer-ons (1.13: fewer, the alternation is the style; cycle 26 rarer still, 80 % of the steps a fourth or a fifth)
                    P.ev = [e for e in P.ev if e[0] < end - 12]
                    for k, t in enumerate((end - 12, end - 6)): P.note(t, 6, ns, max(0, nf - 2 + k), dv(rnd, .68, .78), kind=HAMMER if k else PICK)
            elif sub == 'Jazz':  # walking: root, a chord tone, another, a chromatic step into the next root
                steps = [(s, f), third if rnd.random() < .5 else fifth, fifth if rnd.random() < .5 else oct_, (ns, nf + rnd.choice([-1, 1]))] if last else [(s, f), third, fifth, (s, f + rnd.choice([2, 5, 7]))]
                for k, t in enumerate(range(0, bl, 12)): ss, ff = steps[k % 4]; ff = max(0, min(14, ff)); P.note(b + t, 11, ss, ff, dv(rnd, .66, .8) if k % 2 == 0 else dv(rnd, .6, .72))
            elif sub == 'Soul':
                for t, (ss, ff), vel in ((0, (s, f), .84), (18, oct_, .72), (30, (s, f), .74), (36, fifth, .7), (42, lead7, .62)):
                    if t == 42 and rnd.random() < .5: continue
                    P.note(b + t, 18 if t == 0 else 10 if t == 30 else 6, ss, ff, dv(rnd, vel - .06, vel + .06), push=3)
                if rnd.random() < .4: P.note(b + 9, 2, s, f, .35, kind=CHK)  # a ghost
            elif sub == 'Blues':  # the boogie: 1 5 6 b7 on two strings, a shuffle (the row swings)
                turn = bars >= 4 and b // BAR >= bars - 2; inLast = b // BAR == bars - 1; k0 = (b % BAR) // 12  # 1.13 cycle 17: the turnaround's last two bars (a half-bar chord carries the walk on)
                if turn and not inLast:  # the walk-down with the chords: root, major seventh, seventh, sixth, a beat each
                    ws, wf = (s, f) if f >= 3 else (s + 2, f + 2)  # a root too low on its string walks down from its octave on the string two up
                    for k, t in enumerate(range(0, bl, 12)): P.note(b + t, 11, ws, max(0, wf - k0 - k), dv(rnd, .76, .86), palm=0 if k0 + k == 0 else 1)
                    continue
                if ch.minor: sixth, b7 = b7, oct_  # over a minor chord the boogie climbs to the flat seventh and the octave
                run = [(s, f), up5, sixth, b7, sixth, up5, (s, f), up5] if pattern else [(s, f), up5, sixth, up5] * 2
                for k, t in enumerate(range(0, bl, 6)):
                    if turn and k0 * 12 + t >= 36: break  # the stop on beat four
                    ss, ff = run[k % len(run)]; P.note(b + t, 5, ss, max(0, ff), dv(rnd, .74, .86) if k % 2 == 0 else dv(rnd, .62, .74), palm=1)
            elif sub == 'House':  # octaves, muted
                nb = b // BAR; hb = random.Random(seed + nb % 2); air = hb.choice((18, 30)) if nb % 2 else -1; tail = hb.choice((fifth, lead7)); turnh = bars >= 2 and nb == bars - 1  # 1.13 cycle 53: two bars that belong together (the second leaves one octave out and answers on the last eighth), and a turn at the end of the phrase
                for k, t in enumerate(range(0, bl, 6)):
                    if t == air: continue
                    ss, ff = (s, f) if k % 2 == 0 else oct_
                    if turnh and t >= 36: ss, ff = lead7 if t == 36 else fifth
                    elif nb % 2 and t == 42: ss, ff = tail
                    P.note(b + t, 5, ss, ff, dv(rnd, .74, .86) if k % 2 == 0 else dv(rnd, .66, .78), palm=2)
            elif sub == 'Pop':
                for t in range(0, bl, 6): on = oct_ if bars >= 4 and b // BAR == bars - 1 and t >= 36 else fifth if t == 42 and rnd.random() < .5 else (s, f); P.note(b + t, 5, on[0], on[1], dv(rnd, .78, .88) if t % 12 == 0 else dv(rnd, .66, .76), palm=1)
            elif sub == 'Ambient':
                if first: P.note(b, ln, s, f, dv(rnd, .55, .7), push=4)
                if b + 24 < st + ln and rnd.random() < .4: P.note(b + 24, 24, s + 2, 12, rnd.uniform(.4, .5), kind=HARMONIC)
            else:
                for t in range(0, bl, 12): P.note(b + t, 11, s, f, dv(rnd))

# ---------------------------------------------------------------- lead: riffs, licks and solos in one box
def pool_for(sub, scale):
    minor = scale not in MAJORISH
    if sub == 'Heavy metal': base = [semis(d, scale) % 12 for d in range(7)] + [6]
    elif sub in ('Jazz',): base = [semis(d, scale) % 12 for d in range(7)]
    elif sub == 'Country': base = [0, 2, 4, 7, 9, 3, 10] if not minor else [0, 3, 5, 7, 10, 2]
    elif sub == 'Blues': base = [0, 3, 5, 6, 7, 10] + ([4] if not minor else [])
    elif sub == 'Pop' or sub == 'Ambient' or sub == 'House' or sub == 'Soul': base = [semis(d, scale) % 12 for d in range(7)]
    else: base = ([0, 3, 5, 7, 10] if minor else [0, 2, 4, 7, 9]) + [6] if sub == 'Hard rock' else [semis(d, scale) % 12 for d in range(7)]
    return set((KEY + x) % 12 for x in base)
def box(pool, pos, strings):
    out = [(OPEN[s] + f, s, f) for s in strings for f in range(pos, pos + 5) if (OPEN[s] + f) % 12 in pool]
    if pos == 0: out += [(OPEN[s], s, 0) for s in strings if OPEN[s] % 12 in pool and (OPEN[s], s, 0) not in out]
    return sorted(set(out))
RHYTHMS = {  # a bar of a phrase: (start, length) in ticks; the last note of a phrase is held
    'riff': [[(0, 3), (3, 3), (6, 6), (12, 3), (15, 3), (18, 6), (24, 6), (30, 6), (36, 6), (42, 6)], [(0, 6), (6, 6), (12, 12), (24, 6), (30, 3), (33, 3), (36, 12)], [(0, 6), (6, 3), (9, 3), (12, 6), (18, 6), (24, 6), (30, 3), (33, 3), (36, 6), (42, 6)]],
    'lick': [[(0, 6), (6, 6), (12, 6), (18, 6), (24, 24)], [(0, 3), (3, 3), (6, 6), (12, 6), (18, 6), (24, 12), (36, 12)], [(6, 6), (12, 6), (18, 6), (24, 6), (30, 18)], [(0, 6), (6, 6), (12, 12), (24, 6), (30, 6), (36, 12)]],
    'line': [[(0, 6), (6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 6), (42, 6)], [(0, 6), (6, 6), (12, 6), (18, 6), (24, 12), (36, 6), (42, 6)], [(6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 12)]],
    'slow': [[(0, 24), (24, 24)], [(0, 36), (36, 12)], [(0, 48)], [(0, 12), (12, 36)]],  # 1.13 cycle 22: an ambient line is long notes running into each other
}
LANDS = {}  # per style: landings on a chord tone, landings in all (1.13 cycle 19, printed by chops_112)
BENDON = {}  # per style: bends landing on a chord tone, bends in all (1.13 cycle 28, printed by chops_112)
def melody(P, sub, segs, bars, scale, ext, rnd):
    """A solo is sung (round 4): phrases of one to four bars, each with a start, a peak and a landing held into a rest; a motif
    stated, answered with the same rhythm and another landing, varied once, resolved; one climax; flair as a decision (vibrato
    on the landing and one held note in three, one or two bends a phrase, a slide once in eight bars); riffs keep their drive
    but stop for a beat every other bar."""
    pool = pool_for(sub, scale); low = sub == 'Heavy metal' or (sub in ('Hard rock', 'Punk') and rnd.random() < .5)
    strings = [0, 1, 2] if low else [2, 3, 4, 5]; pos = 0 if low else rnd.choice([2, 5, 5, 7]); notes = box(pool, pos, strings)
    if len(notes) < 5: pos = 5; notes = box(pool, pos, strings)
    shape_ = 'riff' if sub in ('Heavy metal', 'Hard rock', 'Punk') else 'line' if sub == 'Jazz' or sub == 'House' else 'slow' if sub == 'Ambient' else 'lick'
    bends = sub in ('Blues', 'Hard rock', 'Country', 'Soul', 'Pop'); chromatic = sub in ('Country', 'Jazz')
    VIBS = {'Blues': 3, 'Hard rock': 3, 'Country': 2, 'Jazz': 1, 'Pop': 2, 'House': 2, 'Ambient': 1, 'Soul': 2, 'Heavy metal': 1, 'Punk': 1}[sub]  # per eight bars
    BENDS = {'Blues': 7, 'Hard rock': 3, 'Country': 3, 'Soul': 2, 'Pop': 1}.get(sub, 0); SLIDES = 0 if sub in ('Heavy metal', 'Punk', 'Pop', 'House') else 1
    vibLeft = max(1, round(VIBS * bars / 8)); bendLeft = max(1, round(BENDS * bars / 8)) if sub == 'Pop' and bars >= 4 else round(BENDS * bars / 8);  slideLeft = 1 if SLIDES and (bars >= 4 or rnd.random() < bars / 4) else 0; harmLeft = 1 if shape_ == 'slow' and bars >= 4 else 0  # 1.13 cycle 33: a pop lead of four bars or more gets its one bend (the budget of one per eight bars rounded to none)
    hamLeft = max(1, round(3 * bars / 8)) if shape_ == 'riff' else 99  # 1.13 cycle 24: a riff is picked; its hammer-ons are a flourish, two to four in eight bars
    dblLeft = max(1, round(3 * bars / 8)) if sub == 'Country' else 0  # 1.13 cycle 26: the country player's double stops, a third or a sixth on the next string up, on landings and strong beats
    # phrases: riffs one or two bars; licks and lines two bars (one when the lead is short), the last bar of each a landing into a rest
    phrases = []; b = 0
    while b < bars:
        n = 1 if bars == 1 or (shape_ == 'riff' and rnd.random() < .6) else 2 if bars <= 4 or rnd.random() < .7 else 4
        phrases.append((b, min(n, bars - b))); b += n
    climax = max(0, len(phrases) - 2) if len(phrases) > 2 else len(phrases) - 1  # the climax phrase: the one before the last, or the last
    idx = len(notes) // 2 if not low else 0; motif = None; call = None
    for pi, (pb, pn) in enumerate(phrases):
        last = pi == len(phrases) - 1; answer = pi % 2 == 1 and shape_ != 'riff' and call is not None
        base = (.6 + .22 * (pi / max(1, len(phrases) - 1))) if not last or len(phrases) == 1 else .62; base = base + .1 if pi == climax and len(phrases) > 1 else base
        if answer: rhythm = call[0]  # the response keeps the call's rhythm
        elif motif is not None and rnd.random() < .6 and shape_ != 'riff': rhythm = motif[0]  # the same idea with one change (below)
        else: rhythm = rnd.choice([x for x in RHYTHMS[shape_] if shape_ != 'slow' or len(x) > 1])  # 1.13 cycle 36: an ambient phrase's own bars move; the whole note is kept for its landing
        if pi == climax and shape_ in ('lick', 'line') and bars >= 4 and rnd.random() < .5: rhythm = [(0, 3), (3, 3), (6, 3), (9, 3), (12, 6), (18, 6), (24, 12), (36, 12)]  # the one run, at the climax
        elif shape_ != 'riff': rhythm = [x for x in rhythm if x[1] >= 6 or x[0] % 6 == 0]  # sixteenths are the rare event
        motif = (rhythm, idx)
        if shape_ in ('lick', 'line') and pi > 0: rhythm = [x for x in rhythm if x[0] >= (12 if rnd.random() < .6 else 6)]  # a breath before the phrase (an ambient line's breath is the last note still ringing, 1.13 cycle 22)
        elif shape_ in ('lick', 'line') and rnd.random() < .5: rhythm = [x for x in rhythm if x[0] >= 6]
        if shape_ != 'riff' and len(rhythm) > 4: rhythm = [x for k, x in enumerate(rhythm) if k == 0 or k == len(rhythm) - 1 or rnd.random() > .3]  # room between the notes
        if motif is not None and not answer and pi > 0 and shape_ != 'riff' and len(rhythm) > 2 and rnd.random() < .7: k = rnd.randrange(1, len(rhythm) - 1); rhythm = rhythm[:k] + rhythm[k + 1:]  # the one change: a note left out
        events = []
        for bar in range(pn):
            landing = bar == pn - 1 and shape_ != 'riff' and pn > 1
            if landing and shape_ == 'slow': r = [(0, 48)]  # an ambient landing is held through the bar and decays into the next phrase (1.13 cycle 22)
            elif landing: r = [(0, 12 if rnd.random() < .5 else 18)] if rnd.random() < .6 else [(0, 6), (6, 18)]  # the last bar of a phrase: the landing note, held, then the rest in which it decays
            elif bar == pn - 1 and shape_ != 'riff': r = [x for x in rhythm if x[0] < 36] + [(36, 12)]
            elif shape_ == 'riff' and bar == pn - 1 and rnd.random() < .5: r = [x for x in rhythm if x[0] < 36] + [(36, 9)]  # the riff stops before the bar turns
            else: r = rhythm
            for k, (t, ln) in enumerate(r):
                at = (pb + bar) * BAR + t; ch = Chord(chord_at(segs, at), scale, ext); strong = (t % 12 == 0 and k == 0) or (bar == pn - 1 and k == len(r) - 1)
                if shape_ == 'riff' and low and rnd.random() < .45: idx = 0  # back to the open string between the notes
                else:
                    step = rnd.choice([-1, -1, 1, 1, 0, 2, -2, 3]) if not strong else 0
                    idx = max(0, min(len(notes) - 1, idx + step))
                if pi == climax and bar == 0 and k == len(r) // 2 and shape_ != 'riff': idx = len(notes) - 1 - rnd.randrange(2)  # the peak note of the solo
                if strong or (bar == pn - 1 and k == len(r) - 1) or rnd.random() < .3:  # land on a chord tone: the nearest in the box
                    want = ch.pcs[:3] if not (last and bar == pn - 1 and k == len(r) - 1) else [ch.root]; best = min(range(len(notes)), key=lambda j: (notes[j][0] % 12 not in want, abs(j - idx) + (2 if last and bar == pn - 1 and j > len(notes) // 2 else 0))); idx = best  # the last phrase lands low, on the root
                peak = pi == climax and bar == 0 and k == len(r) // 2
                events.append([at, ln, notes[idx], base + (.12 if strong else 0) + (.08 if peak else 0) + rnd.uniform(-.05, .05), strong, bar == pn - 1 and k == len(r) - 1 and ln >= 12, False])
                if shape_ == 'slow' and events[-1][5] and harmLeft > 0 and pi == climax:  # 1.13 cycle 22: the ambient climax lands on a natural harmonic at the twelfth fret when an open string has the note
                    for s2 in range(6):
                        if OPEN[s2] + 12 == notes[idx][0]: events[-1][2] = (notes[idx][0], s2, 12); events[-1][6] = True; harmLeft -= 1; break
                if events[-1][5]: LANDS.setdefault(sub, [0, 0]); LANDS[sub][0] += notes[idx][0] % 12 in ch.pcs; LANDS[sub][1] += 1  # 1.13 cycle 19: how many landings sit on a chord tone (chops_112 prints it)
        if not answer: call = (rhythm, idx)
        # the hands: hammer-ons and pull-offs between close notes on a string, a slide once, bends into chord tones within the budget, vibrato as a decision
        heldSeen = 0; bendsHere = 0
        for k, e in enumerate(events):
            at, ln, (pitch, s, f), vel, strong, lands, harmonic = e; kind = HARMONIC if harmonic else PICK; palm = 0; bend = 0; fast = False; fret = f; vib = False
            p = events[k - 1] if k else None
            if p and p[2][1] == s and p[0] + p[1] >= at - 6 and f != p[2][2] and kind == PICK:
                d = abs(f - p[2][2])
                if d <= 3 and p[0] + p[1] >= at - 1 and hamLeft > 0 and rnd.random() < (.35 if shape_ == 'riff' else .55): kind = HAMMER; vel *= .9; hamLeft -= 1
                elif slideLeft > 0 and d <= 2 and ln >= 12 and rnd.random() < .7: kind = SLIDE; slideLeft -= 1  # into a held note, from a fret or two away
            chE = Chord(chord_at(segs, at), scale, ext) if bends else None  # 1.13 cycle 28: a blues bend lands on a chord tone, about one a phrase; cycle 33: a pop bend too; cycle 38: every style's bends
            if kind == PICK and bends and bendLeft > 0 and bendsHere < 2 and ln >= 6 and f >= 2 and rnd.random() < (.9 if pi == climax else .7) and pitch % 12 in chE.pcs:  # 1.13 cycle 38: the dice before the chord test (a note off the chord still draws, so the phrase's other dice stay), and the blues' odds for every style, as chord tones are the rarer landing
                for up in (2, 1):  # a bend from a note under, landing here: the full bend saved for the climax and a held note
                    if up == 2 and ln < 9: continue  # the whole-tone bend only on a held note
                    if (OPEN[s] + f - up) % 12 in pool: kind = BEND; bend = 2 if up == 2 else 1; fret = f - up; fast = ln < 18 or rnd.random() < .3; bendLeft -= 1; bendsHere += 1; break
            if kind == BEND and bend > 0: chE = chE or Chord(chord_at(segs, at), scale, ext); BENDON.setdefault(sub, [0, 0]); BENDON[sub][0] += pitch % 12 in chE.pcs; BENDON[sub][1] += 1  # 1.13 cycle 28: how many bends land on a chord tone (chops_112 prints it)
            if kind == PICK and sub == 'Blues' and ln <= 6 and rnd.random() < .1: kind = BEND; bend = 0; fast = True  # a quarter bend, the blues' curl
            if ln >= 12 and kind != BEND and kind != HARMONIC and shape_ != 'riff':  # vibrato: the landing of a phrase, else one held note in three, never on a short one
                heldSeen += 1
                if vibLeft > 0 and (lands or (heldSeen % 3 == 0 and rnd.random() < .5)): vib = True; vibLeft -= 1
            if kind == BEND and ln >= 12 and lands and vibLeft > 0 and rnd.random() < .5: vib = True; vibLeft -= 1  # a bend that shakes at the top, or is held plain
            if shape_ == 'riff' and ln >= 9 and lands and vibLeft > 0 and last and bars >= 2: vib = True; vibLeft -= 1  # the held note that ends a riff of two bars or more
            if low and shape_ == 'riff' and f == 0 and rnd.random() < .7: palm = 3 if ln <= 3 else 2
            if chromatic and kind == PICK and k + 1 < len(events) and ln <= 6 and rnd.random() < .25 and events[k + 1][2][1] == s and abs(events[k + 1][2][2] - f) == 2: fret = (f + events[k + 1][2][2]) // 2  # a chromatic step into the next
            if sub == 'Country' and kind == PICK and ln <= 3 and rnd.random() < .3: palm = 3; vel *= .7  # chicken picking
            P.note(at, ln, s, fret, vel, kind=kind, palm=palm, bend=bend, fast=fast, vib=vib)
            if dblLeft > 0 and kind == PICK and (strong or lands) and ln >= 6 and palm == 0 and rnd.random() < .8:
                pair = [n2 for n2 in notes if n2[1] != s and abs(n2[1] - s) <= 2 and abs(n2[0] - pitch) in (3, 4, 8, 9) and abs(n2[2] - f) <= 3 and (not lands or n2[0] % 12 in ch.pcs)]  # a third or a sixth on a string up to two away, above or below
                if pair: n2 = min(pair, key=lambda x: (abs(x[1] - s), x[1] < s, abs(x[2] - f))); P.note(at, ln, n2[1], n2[2], vel - .08, kind=PICK, vib=vib); dblLeft -= 1
            if sub == 'Country' and k + 1 < len(events) and events[k + 1][0] - at >= 6 and events[k + 1][5] is not True and rnd.random() < .45:  # 1.13: the cluck before the next note, a dead pick on its string that stops this one early (chicken picking)
                nxt = events[k + 1]; P.note(nxt[0] - 3, 2, nxt[2][1], nxt[2][2], rnd.uniform(.36, .46), kind=PICK, palm=3)
    if sub == 'Blues' or sub == 'Hard rock':  # a strong ending: the root, held
        lastE = max(P.ev, key=lambda e: e[0]); ch = Chord(segs[0][2], scale, ext); cands = [n for n in notes if n[0] % 12 == ch.root]
        if cands and lastE[0] < P.end - 12: n = min(cands, key=lambda x: abs(x[0] - lastE[2] - OPEN[lastE[3].bit_length() - 1])); P.note(P.end - 12, 14, n[1], n[2], .8, vib=True)

# ---------------------------------------------------------------- arp: the picking hand
def picking(P, sub, segs, bars, scale, ext, rnd):
    prev = 0; pattern = rnd.randrange(3); kind = 'top' if sub in ('House', 'Pop') and rnd.random() < .5 else 'full'
    TH, I, M, A = .8, .68, .66, .6  # thumb, index, middle, ring
    for i, (st, ln, d) in enumerate(segs):
        ch = Chord(d, scale, ext)
        if sub in ('Heavy metal', 'Punk'): v, prev = power(ch, prev, stay=sub == 'Heavy metal'); v = list(v); hi = max(played(v)); v[hi + 1] = find(hi + 1, {ch.third}, prev, prev == 0) if hi + 1 < 6 else -1; v[hi + 1] = v[hi + 1] if v[hi + 1] is not None else -1
        else: v, prev = shape(ch, prev, kind)
        ps = played(v); bass = ps[0]; alt, altf = alt_bass(v, ch) if len(ps) > 1 else (ps[0], v[ps[0]]); treble = ps[-3:] if len(ps) >= 4 else ps[1:] if len(ps) > 1 else ps
        if len(treble) < 3: treble = (treble * 3)[:3]
        R = lambda at, want: max(1, min(want, st + ln - at))  # a string rings until it is used again or the chord changes (the engine lifts the fingers, open strings ring on)
        for b in range(st, st + ln, BAR):
            bl = min(BAR, st + ln - b)
            if sub == 'Country' or (sub in ('Blues', 'Pop') and pattern == 0):  # Travis: the thumb alternates on the beats, the fingers in between, a pinch on 1
                rest1 = b == st and rnd.random() < .5  # the chord just landed: the first beat is left to it ringing (round 4)
                for t in range(0, bl, 12):
                    bs, bf = (bass, v[bass]) if t in (0, 24) else (alt, altf); P.note(b + t, 8 if sub == 'Country' and rnd.random() < .35 else R(b + t, 24), bs, bf, dv(rnd, TH - .06, TH + .06), palm=1 if sub == 'Country' else 0, push=-2)  # the thumb rings to its next use, now and then stopped by the thumb resting
                    if t == 0: P.note(b, R(b, 24), treble[2], v[treble[2]], dv(rnd, A, A + .1), push=3)  # the pinch: the finger a moment after the thumb
                    if rest1 and t == 0: continue
                    fing = treble[(t // 12 + 1) % 3]; P.note(b + t + 6, R(b + t + 6, 24), fing, v[fing], dv(rnd, I - .08, I + .04), push=2)  # rings until the string is used again
                    if t in (12, 36) and rnd.random() < .3: P.note(b + t + 9, R(b + t + 9, 12), treble[0], v[treble[0]], dv(rnd, M - .1, M), push=3)
            elif sub == 'Heavy metal' or sub == 'Punk':  # alternate picking across the power chord, palm muted
                run = [ps[0], ps[1], ps[2] if len(ps) > 2 else ps[1], ps[1]] if pattern != 2 else ps + ps[::-1][1:-1]
                step = 3 if P.bpm < 140 else 6; lastbar = bars >= 2 and b + bl >= bars * BAR and bl >= 24
                for k, t in enumerate(range(0, bl, step)):
                    if lastbar and t >= 36:  # 1.13 cycle 14: the riff's last beat turns around: the chord's root rings open, or the run climbs the chord unmuted
                        if pattern == 2: s_ = run[k % len(run)]; P.note(b + t, step - 1, s_, v[s_], dv(rnd, .8, .9), palm=0, push=-3)
                        elif t == 36: P.note(b + t, 12, ps[0], v[ps[0]], dv(rnd, .86, .94), palm=0, push=-3)
                        continue
                    s_ = run[k % len(run)]; P.note(b + t, step - 1, s_, v[s_], dv(rnd, .76, .88) if k % 2 == 0 else dv(rnd, .62, .72), palm=3 if s_ == ps[0] else 1, push=-3)
            elif sub == 'Ambient':  # 1.13 cycle 22: two or three notes a bar in a lilt (1, the and of 2, the and of 3; then 1 and 3), each string ringing until it is used again; the phrase ends on a harmonic chime
                lastbar = bars >= 2 and b + bl >= bars * BAR; order = [bass] + treble; k0 = (b - st) // BAR
                times = [0, 18, 30] if k0 % 2 == 0 else [0, 24]
                if lastbar and bl >= 36: times = [0]
                for k, t in enumerate(times):
                    if t >= bl: continue
                    s_ = order[(k0 * 3 + k) % len(order)]; P.note(b + t, R(b + t, 48), s_, v[s_], dv(rnd, (TH if s_ == bass else I) - .12, (TH if s_ == bass else I) - .02), push=-1 if s_ == bass else 2 + (k % 2) * 2)
                chimes = [(s_, 12 if OPEN[s_] % 12 in ch.pcs else 7) for s_ in range(2, 6) if OPEN[s_] % 12 in ch.pcs or (OPEN[s_] + 7) % 12 in ch.pcs]  # a natural harmonic that is a chord tone: the twelfth fret (the octave) or the seventh (the fifth above)
                if lastbar and bl >= 36 and chimes: P.note(b + 24, R(b + 24, 24), chimes[-1][0], chimes[-1][1], rnd.uniform(.42, .52), kind=HARMONIC, push=3)  # the chime on the highest string that has one
                elif lastbar and bl >= 36: P.note(b + 24, R(b + 24, 24), treble[-1], v[treble[-1]], dv(rnd, I - .14, I - .06), push=3)
            elif sub == 'Jazz':  # 1.13 cycle 31: a comper's fingerstyle: the thumb walks on 1 and 3, the fingers pinch two or three strings on the ands and on 4, a roll one bar in three, a two-bar figure with a change in the fourth bar, the last bar held
                nb = b // BAR; lastbar = bars >= 2 and b + bl >= bars * BAR
                fig = 3 if lastbar and bl >= 24 else (nb // 2 + pattern + (1 if nb % 4 == 3 else 0)) % 3
                def pinch(t, strs, lv, hold=36):
                    for j, s_ in enumerate(strs): P.note(b + t, R(b + t, hold), s_, v[s_], dv(rnd, lv - .14 + .06 * j, lv + .06 * j), push=1 + 2 * j)  # index, middle, ring a touch apart, the top a little louder
                B0, B2 = (bass, v[bass]), (alt, altf)  # the thumb on the root, then the alternating bass (the fifth, which may sit on a string the shape leaves open)
                plan = {0: [('p', 0, B0), ('pi', 18, treble[1:]), ('p', 24, B2), ('pi', 42, treble[1:])],
                        1: [('p', 0, B0), ('f', 6, treble[0]), ('f', 12, treble[1]), ('f', 18, treble[2]), ('pi', 30, treble[-2:])],
                        2: [('p', 0, B0), ('f', 9, treble[0]), ('f', 12, treble[1]), ('f', 18, treble[2]), ('p', 24, B2), ('pi', 36, treble)],
                        3: [('p', 0, B0), ('pi', 12, treble)]}[fig]
                for what, t, who in plan:
                    if t >= bl: continue
                    if what == 'p': P.note(b + t, R(b + t, 24), who[0], who[1], dv(rnd, TH - .14, TH + .04), push=-1)
                    elif what == 'f': P.note(b + t, R(b + t, 24), who, v[who], dv(rnd, I - .2, I + .02), push=2)
                    else: pinch(t, who, I - .02, 48 if fig == 3 else 36)
            elif sub == 'Soul' and pattern == 2:  # p i m a, slow and even
                order = [bass] + treble + treble[::-1][1:]; step = 6
                for k, t in enumerate(range(0, bl, step)): s_ = order[k % len(order)]; P.note(b + t, R(b + t, 24), s_, v[s_], dv(rnd, (TH if s_ == bass else I) - .1, (TH if s_ == bass else I)), push=-1 if s_ == bass else 1 + 2 * (k % 3))  # p i m a: each string rings until its next use, the thumb ahead, the ring behind
            elif sub == 'Blues' and pattern == 2 or sub == 'Hard rock':  # a roll: thumb, index, middle on three strings, sixteenths, every other bar; between them the chord rings
                order = [bass, treble[0], treble[1], treble[2], treble[1], treble[0]] if sub == 'Blues' else [bass, treble[1], treble[0], treble[2]]
                if (b // BAR) % 2 == 1: P.strum(b, R(b, 48), P.vo(v), ps, dv(rnd, .7, .8), stag=2); P.note(b + 30, R(b + 30, 18), treble[-1], v[treble[-1]], dv(rnd, .55, .65), push=2); continue
                for k, t in enumerate(range(0, bl, 3)): s_ = order[k % len(order)]; P.note(b + t, R(b + t, 12), s_, v[s_], dv(rnd, .7, .82) if k % 4 == 0 else dv(rnd, .56, .68), palm=1 if sub == 'Hard rock' else 0, push=-1 if s_ == bass else 1 + (k % 3))  # a roll rings
            else:  # the top strings broken in sixteenths, muted, the bass on the beat (house, soul, pop)
                for k, t in enumerate(range(0, bl, 3)):
                    if k % 4 == 0 and rnd.random() < .8: P.note(b + t, R(b + t, 12), bass, v[bass], dv(rnd, .7, .8), palm=2, push=-1)
                    elif k % 4 in (1, 2, 3) and rnd.random() < (.5 if k < 12 else .3): s_ = treble[(k // 4 + k) % 3]; P.note(b + t, R(b + t, 3 if rnd.random() < .7 else 9), s_, v[s_], dv(rnd, .58, .7) if accent(k) else uv(rnd, .5, .62), palm=2 if sub == 'House' else 0)

def make(role, sub, segs, bars, scale, ext, bpm, seed):
    rnd = random.Random(seed); P = Perf(sub, bars, bpm, rnd)
    {'Bass': bassline, 'Chords': strums, 'Lead': melody, 'Arp': picking}[role](P, sub, segs, bars, scale, ext, rnd)
    if not P.ev: return None
    cap = {'Lead': 8 if sub in ('Heavy metal', 'Hard rock', 'Punk') else 6, 'Arp': 8}.get(role)  # density caps (round 4): notes from the middle of the bar go first, never a downbeat or a landing
    if cap:
        for b in range(bars):
            inbar = lambda: [e for e in P.ev if b * BAR <= e[0] < (b + 1) * BAR and e[5] != SLIDE and not (e[1] <= 2 and e[6] == 3)]  # dead clucks are not notes
            while len(inbar()) > cap:
                cands = [e for e in inbar() if e[0] % 48 not in (0,) and not (e[0] + e[1] >= (b + 1) * BAR - 1 and e[1] >= 12)]
                cands.sort(key=lambda e: abs(e[0] % 48 - 24)); 
                if not cands: break
                P.ev.remove(cands[0])
        if role == 'Lead':
            for b in range(0, bars - 1, 2):  # a beat of rest in every two bars
                busy = [0] * (2 * BAR)
                for e in P.ev:
                    for t in range(max(0, int(e[0]) - b * BAR), min(2 * BAR, int(e[0] + e[1]) - b * BAR)): busy[t] = 1
                if max(sum(busy[t:t + 12]) == 0 for t in range(0, 2 * BAR - 11)): continue
                for e in sorted([e for e in P.ev if (b + 1) * BAR + 36 <= e[0] < (b + 2) * BAR], key=lambda e: -e[0]): P.ev.remove(e)
                for e in P.ev:
                    if e[0] < (b + 1) * BAR + 36 <= e[0] + e[1]: e[1] = (b + 1) * BAR + 36 - e[0]
    # one note at a time on a string: a note ends where the next on that string begins
    return P.encode()

if __name__ == '__main__':
    from chops_19 import segments, P as PP
    segs = segments(PP(0, 5, 3, 4), 4)
    for role in ('Bass', 'Chords', 'Lead', 'Arp'):
        for sub in STAG: s = make(role, sub, segs, 4, MINOR if sub != 'Country' else MAJOR, 3, 120, 1); print(role, sub, len(s) if s else None)
