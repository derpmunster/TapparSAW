#!/usr/bin/env python3
"""The 1.6 demo reel, a showcase: a sound reel of 33 presets, eight seconds each, one alone at a time while its knobs move (cutoff, Morph,
envelopes, effects), and four produced songs (progressive trance, jungle, chillout, new wave) with builds, breakdowns,
side-chain pumping, risers, fills and effect rides. Every sound is TapparSAW, the drums too (built here from Init: no samples,
no recorded breaks), and every effect on a track is the synth's own. tools/render_16.cpp plays the song files and masters them.
Usage: python3 tools/demo_16.py [folder] [what ...]   what: demos trance jungle chill newwave (default all). Needs ffmpeg for the MP3s.
STEMS=folder also writes every track, for dev/bench/mix16.py. ONLY="name,name" renders just those sounds of the reel, for checking.
1.16: tools/site_116.py takes its synths from here.
1.11: sixteen of the real instruments (pianos, electric pianos, brass, strings, woodwinds, guitar, harp) join the sound reel, played with the
sustain and expression pedals; the reel is now "TapparSAW 1.11 - Sound Demos" with a timings list. Kept as a record."""
import math, os, random, re, subprocess, sys, wave
OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp/demo16'; os.makedirs(OUT, exist_ok=True)
src = open('engine/Params.h').read(); IDS = [x.strip() for x in re.sub(r'//.*', '', src[src.index('enum Param {') + 12:src.index('NumParams')]).split(',') if x.strip()]
P = {n: i for i, n in enumerate(IDS)}
DEF = [float(m.group(1).rstrip('f')) for m in re.finditer(r'^    \{"[^"]+", "[^"]*", Kind::\w+, [-\d.f]+, [-\w. ]+, ([-\d.f]+),', src, re.M)]; assert len(DEF) == len(IDS)
rows = re.findall(r'^    \{\d, \d, "([^"]+)", \{(.*?)\}, "', open('engine/Presets.h', encoding='utf-8').read().split('inline const Preset kPresets[]')[1], re.M)
PRE = {n: {a: float(b) for a, b in re.findall(r'\{(\w+), ([-\d.]+)f?\}', body)} for n, body in rows}
RATIO = ('Cutoff', 'FDec', 'ADec', 'ARel', 'AAtt', 'DlCut', 'HiPass', 'LRate', 'MSpeed', 'L2Rate', 'L3Rate', 'FRel')  # knobs that move evenly in ratio
subprocess.run('g++ -std=c++17 -O2 -march=native -w tools/render_16.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/render_16', shell=True, check=True)

class Song:
    def __init__(s, bpm, bars, lufs=-14): s.bpm, s.bars, s.lufs, s.lines, s.n, s.sets, s.names = bpm, bars, lufs, [], 0, {}, {}
    def track(s, preset, db=0, pan=0, **set):
        i = s.n; s.n += 1; s.sets[i] = {**PRE.get(preset, {}), **set}; s.names[i] = preset
        s.lines.append('track %d %g %g %s' % (i, db, pan, '|'.join([preset] + ['%d=%g' % (P[k], v) for k, v in set.items()]))); return i
    def val(s, t, param): return s.sets[t].get(param, DEF[P[param]])  # where the knob stands in the track's sound
    def note(s, t, beat, length, key, vel=.8): s.lines.append('note %d %.4f %.4f %d %g' % (t, beat, length, key, vel))
    def ramp(s, t, b0, b1, param, v0, v1, shape=None):
        s.lines.append('ramp %d %.4f %.4f %d %g %g %d' % (t, b0, b1, P[param], v0, v1, (1 if param in RATIO else 0) if shape is None else shape))
    def set(s, t, b, param, v): s.ramp(t, b, b, param, v, v, 0)
    def lfo(s, t, b0, b1, param, lo, hi, period, phase=0, wave='sin'):  # a drawn LFO: phase 0 starts at lo
        n = max(1, round((b1 - b0) / period * 8)); geo = param in RATIO
        def at(b):
            x = ((b - b0) / period + phase) % 1; u = {'sin': .5 - .5 * math.cos(2 * math.pi * x), 'tri': 1 - abs(2 * x - 1), 'saw': x, 'down': 1 - x}[wave]
            return lo * (hi / lo) ** u if geo else lo + (hi - lo) * u
        for i in range(n):
            a, b = b0 + (b1 - b0) * i / n, b0 + (b1 - b0) * (i + 1) / n; s.ramp(t, a, b - (.01 if wave in ('saw', 'down') else 0), param, at(a), at(b - 1e-6), 0)
    def wob(s, t, b0, b1, param, c0, c1, period, depth=1.6, phase=0, wave='sin'):  # an LFO in time with the song riding on a slow move: the centre goes from c0 to c1, the LFO swings it up and down by the ratio `depth` once every `period` beats
        n = max(1, round((b1 - b0) / period * 8))
        def at(b):
            x = ((b - b0) / period + phase) % 1; u = {'sin': -math.cos(2 * math.pi * x), 'tri': 1 - 2 * abs(2 * x - 1), 'saw': 2 * x - 1, 'down': 1 - 2 * x}[wave]
            return c0 * (c1 / c0) ** ((b - b0) / (b1 - b0)) * depth ** u
        for i in range(n):
            a, b = b0 + (b1 - b0) * i / n, b0 + (b1 - b0) * (i + 1) / n; s.ramp(t, a, b - (.01 if wave in ('saw', 'down') else 0), param, at(a), at(b - 1e-6), 0)
    def hp(s, b0, b1, top=450, base=28):  # the whole mix thins out into a point (a rising low cut on the master bus), and is back in full on it
        s.ramp(63, b0, b1, 'ELoCut', base, top, 1); s.ramp(63, b1, b1 + .01, 'ELoCut', base, base, 0)
    def lp(s, b0, b1, f0, f1):  # the whole mix behind a closing or opening high cut on the master bus
        s.ramp(63, b0, b1, 'EHiCut', f0, f1, 1)
        if f1 > 15000: s.ramp(63, b1, b1 + .01, 'EHiCut', 20000, 20000, 0)
    def wet(s, t, bus, plan):  # effect rides: (beat, dB) points, the send moves between them
        for (b0, d0), (b1, d1) in zip(plan, plan[1:]): s.sendvol(t, bus, b0, b1, d0, d1)
    def drop(s, t, param):  # forget every move drawn so far on one knob of a track
        s.lines = [l for l in s.lines if not (l.startswith('ramp %d ' % t) and l.split()[4] == str(P[param]))]
    def bend(s, t, b0, b1, v0, v1): s.lines.append('ramp %d %.4f %.4f -1 %g %g 0' % (t, b0, b1, v0, v1))
    def pedal(s, t, b0, b1): s.lines.append('pedal %d %.4f 1' % (t, b0)); s.lines.append('pedal %d %.4f 0' % (t, b1))  # the sustain pedal, down from b0 to b1
    def expr(s, t, b0, b1, v0, v1, shape=0): s.lines.append('ramp %d %.4f %.4f -3 %g %g %d' % (t, b0, b1, v0, v1, shape))  # the expression pedal (CC 11): the held real instruments
    def wheel(s, t, b0, b1, v0, v1): s.lines.append('ramp %d %.4f %.4f -2 %g %g 0' % (t, b0, b1, v0, v1))
    def vol(s, t, b0, b1, d0, d1): s.lines.append('vol %d %.4f %.4f %g %g' % (t, b0, b1, d0, d1))
    def duck(s, t, beat, depth=.7, length=.9): s.lines.append('duck %d %.4f %g %g' % (t, beat, depth, length))
    def bus(s, id, db=0, wet=False, **set): s.lines.append('bus %d %g %d |%s' % (id, db, wet, '|'.join('%d=%g' % (P[k], v) for k, v in set.items()))); s.sets[id] = set; s.names[id] = 'bus %d' % id; return id  # ids 40..62, 63 is the master bus
    def send(s, t, bus, db): s.lines.append('send %d %d %g' % (t, bus, db))
    def sendvol(s, t, bus, b0, b1, d0, d1): s.lines.append('sendvol %d %d %.4f %.4f %g %g' % (t, bus, b0, b1, d0, d1))
    def out(s, t, bus): s.lines.append('out %d %d' % (t, bus))
    def balance(s, most=5, curve=(7, 5, 2, .5, -.5, -2.5, -5.5, -9, -15), width=1.35): s.lines.append('balance %g %s' % (most, ' '.join('%g' % x for x in curve))); s.lines.append('width %g' % width)  # the master's tonal balance: octaves 63 Hz to 16 kHz against the middle
    def render(s, name):
        f = '/tmp/%s.txt' % name; open(f, 'w').write('song %g %g %g\n' % (s.bpm, s.bars * 4, s.lufs) + '\n'.join(s.lines) + '\n')
        stems = os.environ.get('STEMS')
        if stems: os.makedirs('%s/%s' % (stems, name), exist_ok=True); open('%s/%s/tracks.txt' % (stems, name), 'w').write('%g\n' % s.bpm + '\n'.join('%d %s' % (i, s.names[i] if s.names[i] != 'Init' else s.sets[i].get('_', 'Init')) for i in sorted(s.names)))
        subprocess.run(['/tmp/render_16', f, '%s/%s.wav' % (OUT, name)] + (['%s/%s' % (stems, name)] if stems else []), check=True)

class Short(Song):
    """A demo written long plays here as a short one: the notes before `keep` beats stay, the ending (everything from `last` on) follows straight after,
    and the long knob moves (8 beats or more, written for `total` beats) are squeezed into the kept part. Quick moves stay where they are, in time with their notes."""
    def __init__(s, bpm, bars, lufs, keep, total, last): super().__init__(bpm, bars, lufs); s.keep, s.total, s.last, s.inner = keep, total, last, False
    def place(s, b0, b1):
        if b0 >= s.last: return b0 - s.last + s.keep, b1 - s.last + s.keep
        if b1 - b0 >= 8: k = s.keep / s.total; return b0 * k, b1 * k
        return (b0, b1) if b0 < s.keep else None
    def note(s, t, beat, length, key, vel=.8):
        if beat >= s.last: Song.note(s, t, beat - s.last + s.keep, length, key, vel)
        elif beat < s.keep - .01: Song.note(s, t, beat, min(length, s.keep - beat + .3), key, vel)
    def ramp(s, t, b0, b1, param, v0, v1, shape=None):
        p = (b0, b1) if s.inner else s.place(b0, b1)
        if p: Song.ramp(s, t, p[0], p[1], param, v0, v1, shape)
    def lfo(s, t, b0, b1, *a, **k):
        p = s.place(b0, b1)
        if p: s.inner = True; Song.lfo(s, t, p[0], p[1], *a, **k); s.inner = False
    def wob(s, t, b0, b1, *a, **k):
        p = s.place(b0, b1)
        if p: s.inner = True; Song.wob(s, t, p[0], p[1], *a, **k); s.inner = False
    def bend(s, t, b0, b1, v0, v1):
        p = s.place(b0, b1)
        if p: Song.bend(s, t, p[0], p[1], v0, v1)
def ch(root, kind): return [root + x for x in {'m': (0, 3, 7), 'M': (0, 4, 7), 'm7': (0, 3, 7, 10), 'M7': (0, 4, 7, 11), '7': (0, 4, 7, 10), '6': (0, 4, 7, 9), 'sus': (0, 5, 7), 'sus2': (0, 2, 7),
                                               'm9': (0, 3, 7, 10, 14), 'M9': (0, 4, 7, 11, 14), 'add9': (0, 4, 7, 14), 'madd9': (0, 3, 7, 14), '5': (0, 7, 12)}[kind]]
def phrase(s, t, start, notes, vel=.8, gate=.9):  # notes: (key or None, beats[, velocity])
    b = start
    for n in notes:
        if n[0] is not None: s.note(t, b, n[1] * gate, n[0], n[2] if len(n) > 2 else vel)
        b += n[1]
    return b

# ============================================================== sound demos: one preset alone, its knobs moving
def demos():
    parts = []
    def finish(s, t, name, n):  # resonance and detune breathe under every sound that does not draw its own
        s.lines.append('width 1.2')
        if not any(l.startswith('ramp %d ' % t) and l.split()[4] == str(P['Reso']) for l in s.lines): r0 = s.val(t, 'Reso'); s.lfo(t, 0, n, 'Reso', max(.04, r0 - .08), min(.6, r0 + .38), max(4, n / 1.5), .1)
        if name not in ('Mouth Bass', 'Halftime Wobble', 'Acid Wire', 'Concrete Reese') and s.val(t, 'O1Voices') > 1 and not any(l.startswith('ramp %d ' % t) and l.split()[4] == str(P['O1Detune']) for l in s.lines): v0 = s.val(t, 'O1Detune'); s.lfo(t, 0, n, 'O1Detune', max(.05, v0 * .5), min(.6, v0 * 1.7), max(4, n / 1.3), .5)
        f = 'demo %02d - %s' % (len(parts) + 1, name); s.render(f); parts.append((f, n * 60 / s.bpm))
    def tail(bpm, n): return int(math.ceil((n + 4.5 * bpm / 60) / 4))  # bars: the sound, then four and a half seconds for it to ring out under the next one
    OLD = {}
    only = [x for x in os.environ.get('ONLY', '').split(',') if x]
    def old(name, keep, total, last, ring):  # one of the long demos, cut short
        if only and name not in only: return
        bpm, build, set = OLD[name]; s = Short(bpm, tail(bpm, keep + ring), -15, keep, total, last); t = s.track(name, 0, 0, **set); build(s, t); finish(s, t, name, keep + ring)
    def seg(name, bpm, n, ring, play, role='chord', key=60, shape='open', **set):
        """A new short one: `play` writes the notes, the moves come from what was measured for this preset (its reacting cutoff range, whether Morph does something)."""
        if only and name not in only: return
        s = Song(bpm, tail(bpm, n + ring), -15); t = s.track(name, 0, 0, **set); play(s, t); x0, x1, _ = span(name, key); lo = min(max(x0, 160), 700); hi = min(max(x1 * 1.3, lo * 8), 10000)
        if role == 'bass': hi = min(hi, 3500)
        if role == 'lead': lo = max(lo, 450)
        if shape == 'open': s.wob(t, 0, n * .85, 'Cutoff', lo * 1.3, hi / 1.4, 2, 1.5); s.ramp(t, n, n + ring + 2, 'Cutoff', hi / 1.4, lo * 2)
        elif shape == 'close': s.wob(t, 0, n * .9, 'Cutoff', hi / 1.4, lo * 1.5, 2, 1.5); s.ramp(t, n, n + ring, 'Cutoff', lo * 1.5, hi / 2)
        elif shape == 'wave': s.lfo(t, 0, n + ring, 'Cutoff', lo, hi, n / 1.5); s.ramp(t, n + ring, n + ring + 3, 'Cutoff', lo * 3, lo)
        elif shape == 'fast': s.wob(t, 0, n, 'Cutoff', lo * 2.2, hi / 2.4, 1, 2.2, 0, 'tri'); s.ramp(t, n, n + ring + 1, 'Cutoff', hi / 2, lo)
        elif shape == 'steps':
            prev = None
            for i in range(int(n)): v = lo * (hi / lo) ** STEPS[i % len(STEPS)]; s.ramp(t, i, i + .06, 'Cutoff', prev or v, v, 1); prev = v
            s.ramp(t, n, n + ring + 1, 'Cutoff', prev, lo * 1.5)
        if morphs(name, key): s.ramp(t, 0, .1, 'MAmount', .1, .1); s.ramp(t, .1, n * .6, 'MAmount', .1, 1, 2); s.ramp(t, 0, n, 'MStrike', .3, 1); s.lfo(t, 0, n + ring, 'MBody', .3, 1, n / 2, .25)
        if role in ('arp', 'bass'): d0 = s.val(t, 'FDec'); s.ramp(t, 0, n, 'FDec', max(40, d0 * .5), min(1500, d0 * 2.2)); e0 = s.val(t, 'FEnv'); s.lfo(t, 0, n, 'FEnv', max(.1, e0 - .15), min(.9, e0 + .35), n / 2, .5)
        if role in ('arp', 'lead'): v0 = s.val(t, 'DlMix'); s.ramp(t, 0, n * .7, 'DlMix', v0, v0); s.ramp(t, n * .7, n, 'DlMix', v0, min(.5, v0 + .3))
        if role in ('pad', 'chord'): s.lfo(t, 0, n + ring, 'PhMix', s.val(t, 'PhMix'), min(.6, s.val(t, 'PhMix') + .4), n, .0)
        finish(s, t, name, n + ring)
    AM = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M')]

    def supersaw(s, t):  # a closed filter opens over a syncopated chord figure; the saws spread; the last chord rings and closes
        prog = [(57, 'madd9'), (53, 'add9'), (48, 'add9'), (55, 'sus'), (57, 'madd9'), (53, 'add9'), (60, 'add9'), (55, 'M')]
        for bar, (root, kind) in enumerate(prog):
            ns = [root - 12] + ch(root, kind) + [root + 12 + (7 if bar % 2 else 3 if kind[0] == 'm' else 4)]
            for b, l in ((0, .7), (.75, .7), (1.5, .45), (2, .7), (2.75, .7), (3.5, .45)): [s.note(t, bar * 4 + b, l, n, .7 + .15 * (b in (0, 2))) for n in ns]
        [s.note(t, 32, 7, n, .9) for n in [45] + ch(57, 'madd9') + [76]]
        s.wob(t, 0, 28, 'Cutoff', 220, 6000, 4, 2.4); s.ramp(t, 0, 28, 'O1Detune', .12, .42); s.ramp(t, 0, 24, 'Reso', .3, .08); s.ramp(t, 28, 32, 'Cutoff', 6000, 12000)
        s.ramp(t, 32, 39, 'Cutoff', 12000, 300); s.ramp(t, 28, 34, 'RvMix', .18, .4)
    OLD['Arctic Supersaw'] = (128, supersaw, dict())

    def pluck(s, t):  # a tight dark pluck grows long and bright, then the echoes take over
        for bar in range(8):
            root, kind = AM[bar % 4]; c = ch(root + 12, kind); line = [c[0], c[2], c[1] + 12, c[2], c[0] + 12, c[2], c[1] + 12, c[2], c[0], c[2], c[2] + 12, c[2], c[0] + 12, c[2], c[1] + 12, c[0] + 12]
            for q in range(16): s.note(t, bar * 4 + q * .25, .2, line[q] + (12 if bar >= 4 and q % 8 == 2 else 0), .6 + .3 * (q % 4 == 0) + .1 * (q % 4 == 2))
        s.note(t, 32, .5, 69, .9); s.note(t, 32, .5, 81, .9)
        s.wob(t, 0, 24, 'Cutoff', 280, 3600, 2, 2.4); s.ramp(t, 0, 24, 'FDec', 90, 520); s.ramp(t, 0, 24, 'ADec', 140, 900); s.ramp(t, 8, 28, 'FEnv', .3, .7); s.ramp(t, 24, 32, 'Cutoff', 3600, 900)
        s.ramp(t, 0, 4, 'DlMix', .05, .05); s.ramp(t, 16, 32, 'DlMix', .05, .45); s.ramp(t, 24, 32, 'DlFeed', .42, .65); s.ramp(t, 0, 28, 'RvMix', .12, .4)
    OLD['Sky Pluck'] = (134, pluck, dict())

    def acid(s, t):  # the classic: slides and accents while cutoff, resonance, envelope and distortion climb
        A = [(45, 0, 0), (45, 0, 0), (57, 1, 0), (45, 0, 1), (48, 0, 0), (45, 1, 0), (57, 0, 1), (55, 0, 0), (45, 0, 0), (60, 1, 1), (57, 0, 0), (45, 0, 0), (52, 1, 0), (45, 0, 1), (55, 0, 0), (56, 1, 1)]
        B = [(45, 1, 0), (57, 0, 1), (57, 0, 0), (45, 0, 0), (50, 1, 1), (48, 0, 0), (45, 0, 0), (60, 1, 0), (45, 0, 1), (57, 0, 0), (55, 1, 0), (45, 0, 0), (64, 1, 1), (60, 0, 1), (57, 0, 0), (55, 1, 0)]
        for bar in range(8):
            for q, (key, acc, slide) in enumerate(B if bar % 4 == 3 else A): s.note(t, bar * 4 + q * .25, .3 if slide else .14, key, .95 if acc else .55)
        s.note(t, 32, 2, 45, 1)
        s.wob(t, 0, 28, 'Cutoff', 220, 4500, 4, 2.6); s.lfo(t, 0, 32, 'FEnv', .25, .7, 8); s.ramp(t, 0, 28, 'Reso', .7, .9); s.ramp(t, 8, 30, 'DistMix', .3, .85); s.ramp(t, 16, 32, 'FDec', 230, 420)
        s.ramp(t, 28, 32, 'Cutoff', 4500, 500); s.ramp(t, 32, 34, 'Cutoff', 500, 3000); s.ramp(t, 24, 32, 'DlMix', .14, .4)
    OLD['Acid Wire'] = (128, acid, dict())

    def mouth(s, t):  # a talking drum and bass riff: Morph tone and amount make the vowels, the cutoff bites on the off beats
        riff = [(41, 0, 1.5), (41, 1.5, .5), (44, 2, 1), (39, 3, 1), (41, 4, 1), (53, 5, .5), (41, 5.5, .5), (36, 6, 1), (39, 7, 1)]
        for rep in range(4):
            for key, b, l in riff: s.note(t, rep * 8 + b, l * .96, key, .9)
        tones = [-7, 5, -3, 7, 0, 9, -5, 3]
        for i in range(32): s.ramp(t, i, i + .7, 'MShift', tones[i % 8], tones[(i + 3) % 8], 2)
        s.ramp(t, 0, 24, 'MAmount', .3, .95); s.lfo(t, 0, 16, 'Cutoff', 350, 1500, 1, .5); s.lfo(t, 16, 24, 'Cutoff', 400, 2400, .5, .5); s.lfo(t, 24, 32, 'Cutoff', 400, 3200, 1 / 3, .5)
        s.note(t, 32, 3, 41, 1); s.ramp(t, 32, 35, 'Cutoff', 3000, 200); s.ramp(t, 32, 35, 'MShift', 9, -9)
    OLD['Mouth Bass'] = (174, mouth, dict(L2Amt=0, SubLevel=.85))

    def wobble(s, t):  # one bass, the wobble drawn on the cutoff at changing speeds while Morph adds the growl
        keys = [38, 38, 41, 36, 38, 38, 43, 45]; rates = [1, .5, 1 / 3, .25, 1, .5, .25, 1 / 6]
        for bar in range(8):
            s.note(t, bar * 4, 3.9, keys[bar], .9); half = 2 if bar % 4 == 3 else 4
            s.lfo(t, bar * 4, bar * 4 + half, 'Cutoff', 140, 1400 + 250 * bar, rates[bar], .5)
            if half == 2: s.lfo(t, bar * 4 + 2, bar * 4 + 4, 'Cutoff', 140, 3200, rates[bar] / 2 if bar == 3 else .125, .5)
        s.ramp(t, 0, 28, 'MAmount', .15, .9); s.ramp(t, 16, 32, 'MShift', 0, 7); s.ramp(t, 0, 32, 'DistMix', .25, .6)
        s.note(t, 32, 4, 38, 1); s.ramp(t, 32, 36, 'Cutoff', 2600, 120); s.ramp(t, 32, 36, 'MShift', 7, -12)
    OLD['Halftime Wobble'] = (140, wobble, dict(L2Amt=0))

    def dusk(s, t):  # a pad that starts as plain warm saws and turns organic: Morph fades in and speeds up, the filter breathes
        for i, (root, kind) in enumerate([(50, 'M9'), (47, 'm9'), (43, 'M9'), (45, 'sus'), (50, 'M9')]):
            [s.note(t, i * 4, 4.4, n, .7) for n in [root - 12] + ch(root, kind)[1:] + ([root + 16] if i in (2, 4) else [])]
        s.ramp(t, 0, 2, 'MAmount', 0, 0); s.ramp(t, 2, 12, 'MAmount', 0, .95, 2); s.ramp(t, 0, 16, 'MSpeed', .15, 1.2); s.ramp(t, 0, 10, 'Cutoff', 380, 2600); s.ramp(t, 10, 16, 'Cutoff', 2600, 900)
        s.ramp(t, 16, 21, 'Cutoff', 900, 4500); s.ramp(t, 16, 20, 'MShift', 0, 5, 2); s.ramp(t, 8, 16, 'MBody', .4, 1)
    OLD['Dusk'] = (66, dusk, dict())

    def vowel(s, t):  # chord stabs that speak: Morph tone jumps per stab, the filter opens through the phrase
        prog = [(50, 'm7'), (50, 'm7'), (46, 'M7'), (48, '7'), (50, 'm7'), (53, 'M7'), (46, 'M7'), (45, '7')]; tones = [-6, 4, -2, 8, 0, 6, -8, 3]; i = 0
        for bar, (root, kind) in enumerate(prog):
            for b, l in ((0, .4), (.75, .2), (1.5, .9), (2.75, .2), (3.25, .6)):
                [s.note(t, bar * 4 + b, l, n, .85) for n in [root - 12] + ch(root + 12, kind)]; s.ramp(t, bar * 4 + b - .05, bar * 4 + b + l, 'MShift', tones[i % 8], tones[(i + 1) % 8], 2); i += 1
        s.wob(t, 0, 28, 'Cutoff', 600, 3800, 2, 2.2); s.ramp(t, 0, 24, 'MAmount', .35, 1); s.ramp(t, 0, 32, 'Reso', .3, .55)
        [s.note(t, 32, 3, n, .9) for n in [38] + ch(62, 'm9')]; s.ramp(t, 32, 35, 'MShift', -9, 9); s.ramp(t, 32, 35, 'Cutoff', 3800, 700)
    OLD['Vowel Machine'] = (108, vowel, dict())

    def lead(s, t):  # an anthem line: scoops on the pitch wheel, the filter opens, the last note is thrown into the delay
        mel = [(69, 1.5), (72, .5), (76, 1), (74, .5), (72, .5), (76, 1.5), (79, .5), (77, 1), (76, 1), (72, 1.5), (74, .5), (76, 1), (72, 1), (71, 2), (None, 2),
               (69, 1.5), (72, .5), (76, 1), (79, .5), (81, .5), (84, 1.5), (83, .5), (81, 1), (79, 1), (81, 1.5), (79, .5), (76, 1), (79, 1), (81, 3.5)]
        phrase(s, t, 0, mel, .85, .97)
        for b in (0, 4, 16, 20, 28): s.bend(t, b - .02, b + .3, -1, 0)
        s.wob(t, 0, 16, 'Cutoff', 900, 3500, 4, 2); s.wob(t, 16, 28, 'Cutoff', 3500, 6000, 2, 2); s.ramp(t, 16, 28, 'O1Detune', .32, .45); s.ramp(t, 0, 2, 'DlMix', .12, .12); s.ramp(t, 26, 30, 'DlMix', .12, .6); s.ramp(t, 26, 30, 'DlFeed', .45, .72)
        s.ramp(t, 29, 31.5, 'Cutoff', 11000, 2000); s.bend(t, 30.5, 31.5, 0, -1); s.bend(t, 33, 33.1, 0, 0)
    OLD['Classic Trance'] = (138, lead, dict())

    def glass(s, t):  # from a soft tone to struck glass: Morph strike, body and amount rise through the melody
        mel = [(76, .5), (79, .5), (83, 1), (81, .5), (79, .5), (76, 1), (74, .5), (76, .5), (79, 1), (83, .5), (86, .5), (88, 1), (86, .5), (83, .5), (79, 1), (81, 1), (79, .5), (76, .5), (74, 1),
               (76, .5), (79, .5), (83, .5), (88, .5), (91, 1), (90, .5), (86, .5), (88, 1), (83, 1), (86, .5), (83, .5), (81, .5), (79, .5), (83, 1), (76, 1)]
        e = phrase(s, t, 0, mel, .8, .9); low = [40, 36, 43, 38, 40, 36, 43, 38]
        for bar in range(7): s.note(t, bar * 4, 3.5, low[bar] + 12, .6)
        [s.note(t, e + i * .12, 4, n, .7 + .04 * i) for i, n in enumerate([52, 59, 64, 67, 71, 76, 83, 88])]
        s.ramp(t, 0, 20, 'MStrike', .05, 1); s.ramp(t, 0, 24, 'MAmount', .05, .9); s.ramp(t, 4, 24, 'MBody', .2, 1); s.wob(t, 0, 24, 'Cutoff', 700, 4200, 4, 2.2); s.ramp(t, 20, 30, 'MGrain', .35, .8); s.ramp(t, 16, 30, 'DlMix', .22, .4)
    OLD['Glass Sky'] = (104, glass, dict())

    def kalimba(s, t):  # a synth pluck becomes a real kalimba as Morph comes in, then drifts up in tone
        pat = [62, 69, 74, 78, 69, 74, 81, 78, 62, 69, 76, 78, 69, 73, 78, 74]; roots = [0, 0, -3, -3, -7, -7, -5, -5]
        for bar in range(8):
            for q in range(16):
                if not (bar % 2 and q in (11, 15)): s.note(t, bar * 4 + q * .25 + (.03 if q % 2 else 0), .4, pat[(q * (3 if bar % 4 == 3 else 1)) % 16] + (roots[bar] if q % 4 == 0 else 0) - (12 if q % 8 == 0 else 0), .55 + .3 * (q % 4 == 0) + .15 * (q % 8 == 6))
        [s.note(t, 32 + i * .1, 3, n, .8) for i, n in enumerate([50, 62, 69, 74, 78, 81])]
        s.ramp(t, 0, 4, 'MAmount', 0, 0); s.ramp(t, 4, 20, 'MAmount', 0, 1); s.ramp(t, 0, 20, 'MStrike', .2, 1); s.ramp(t, 16, 28, 'MGrain', .35, .9); s.wob(t, 0, 24, 'Cutoff', 1200, 6000, 3, 2.2); s.ramp(t, 24, 32, 'MShift', 0, 7, 2); s.ramp(t, 32, 33, 'MShift', 7, 0); s.ramp(t, 8, 30, 'RvMix', .15, .4)
    OLD['Real Kalimba'] = (100, kalimba, dict())

    def arp(s, t):  # held chords, the sequencer runs: the filter sweeps up and down, the gate opens, resonance sings
        prog = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M'), (57, 'm'), (53, 'M'), (60, 'M'), (55, 'M')]
        for i, (root, kind) in enumerate(prog): [s.note(t, i * 4, 3.95, n, .8) for n in ch(root, kind) + ([root + 12] if i >= 4 else [])]
        c = s.val(t, 'Cutoff'); s.wob(t, 0, 14, 'Cutoff', c * .18, c * 2.2, 2, 2.12); s.ramp(t, 14, 16, 'Cutoff', c * 2.2, c * .4); s.wob(t, 16, 30, 'Cutoff', c * .4, c * 3.2, 1, 2.12, 0, 'tri'); s.lfo(t, 16, 32, 'Reso', .15, .5, 4)
        s.ramp(t, 0, 28, 'SeqGate', .25, .95); s.ramp(t, 16, 32, 'DlMix', s.val(t, 'DlMix'), .45); s.ramp(t, 30, 32, 'Cutoff', c * 3.5, c * .3)
        [s.note(t, 32, .25, n, .9) for n in ch(57, 'm')]
    OLD['Endless Arp'] = (136, arp, dict())

    def strings(s, t):  # cinematic strings: Morph makes the bow, the filter and Morph swell with every chord
        prog = [(50, 'm'), (46, 'M'), (53, 'M'), (48, 'M'), (50, 'm')]
        for i, (root, kind) in enumerate(prog):
            [s.note(t, i * 4, 4.2 if i < 4 else 6, n, .75) for n in [root - 12, root] + ch(root + 12, kind) + [root + 24 + (7 if i % 2 == 0 else 4)]]
            if i < 4: s.ramp(t, i * 4, i * 4 + 2.5, 'Cutoff', 900 + 500 * i, 5000 + 2500 * i, 2); s.ramp(t, i * 4 + 2.5, i * 4 + 4, 'Cutoff', 5000 + 2500 * i, 1400 + 500 * i, 2)
        s.ramp(t, 0, 16, 'MAmount', .1, 1); s.ramp(t, 0, 16, 'MSpeed', .2, .9); s.ramp(t, 16, 21, 'Cutoff', 2500, 14000); s.ramp(t, 16, 22, 'MShift', 0, 4, 2)
    OLD['Living Strings'] = (72, strings, dict())

    def brass(s, t):  # eighties stabs: the filter envelope digs deeper every phrase, then one big held chord opens up
        prog = [(52, 'm'), (48, 'M'), (55, 'M'), (50, 'sus'), (52, 'm'), (48, 'M'), (55, 'M'), (59, 'M')]
        for bar, (root, kind) in enumerate(prog):
            for b, l in ((0, .9), (1.5, .4), (2, .25), (2.5, .9), (3.5, .4)): [s.note(t, bar * 4 + b, l, n, .8 + .1 * (b == 0)) for n in [root - 12] + ch(root + 12, kind)]
        [s.note(t, 32, 5, n, .95) for n in [40, 52] + ch(64, 'm') + [76]]
        c = s.val(t, 'Cutoff'); s.wob(t, 0, 16, 'Cutoff', c * .25, c * .8, 4, 1.84); s.wob(t, 16, 30, 'Cutoff', c * .8, c * 1.7, 2, 1.98); s.ramp(t, 0, 28, 'FEnv', .2, .8); s.ramp(t, 0, 28, 'FDec', 120, 420)
        s.ramp(t, 32, 33, 'Cutoff', c * .2, c * .2); s.ramp(t, 33, 36.5, 'Cutoff', c * .2, c * 2.5, 2); s.ramp(t, 16, 34, 'ChMix', s.val(t, 'ChMix'), .6)
    OLD['Polysynth Brass'] = (118, brass, dict())
    # ---- the short ones: notes only, the moves come from seg(). The melodic ones play pieces of the TapparSAW theme.
    def hold(s, t, prog, per, extra=()): [[s.note(t, i * per, per + .2, x, .7) for x in [root - 12] + ch(root, kind) + [root + e for e in extra]] for i, (root, kind) in enumerate(prog)]
    def end(s, t, at, notes, length, strum=0, vel=.85): [s.note(t, at + i * strum, length, x, vel) for i, x in enumerate(notes)]
    def tune(s, t, mel, key=0, octave=0, vel=.85, gate=.95, scoop=()):
        phrase(s, t, 0, theme(mel, key, octave), vel, gate)
        for b in scoop: s.bend(t, b - .02, b + .25, -1, 0)
    def night(s, t):  # the trance bass: three sixteenths after every beat
        for bar, lo in enumerate([45, 45, 41, 43]):
            for q in range(4):
                for x in (.25, .5, .75): s.note(t, bar * 4 + q + x, .2, lo + (12 if x == .5 and q % 2 else 0), .8 if x == .5 else .68)
        s.note(t, 16, 1.5, 45, .9)
    def electric(s, t):
        for bar, (root, kind) in enumerate([(55, 'm9'), (51, 'M7')]):
            for b, l, v in ((0, 1.4, .68), (1.5, .45, .5), (2.5, 1.35, .6)): [s.note(t, bar * 4 + b + .012 * j, l, x + 12, v) for j, x in enumerate(ch(root, kind))]
        [s.note(t, 8 + .04 * j, 3, x + 12, .65) for j, x in enumerate(ch(55, 'm9'))]
    def flute(s, t): tune(s, t, VERSE[:10], -2, 0, .8, .97)
    def italo(s, t):
        for bar, lo in enumerate([40, 36, 38]):
            for q in range(8): s.note(t, bar * 4 + q * .5, .4, lo + 12 + (12 if q % 4 == 3 else 0), .8 + .15 * (q % 2 == 0))
        s.note(t, 12, 1.5, 52, .95)
    def bell(s, t): tune(s, t, VERSE[14:], -5, 0, .8, .9)
    def pwm(s, t): hold(s, t, [(52, 'm'), (48, 'M'), (50, 'M')], 4, (19,)); end(s, t, 12, [40, 52, 59, 64, 67, 71, 78], 4, 0, .7)
    def harp(s, t):
        for bar, (root, kind) in enumerate([(50, 'm9'), (46, 'M7'), (48, '6')]):
            c = ch(root, kind); cc = c + [x + 12 for x in c] + [x + 24 for x in c]; up = list(range(len(cc))); order = up + up[-2:0:-1]
            for j in range(16): s.note(t, bar * 4 + j * .25, .6, cc[order[j % len(order)]], .5 + .02 * j)
        end(s, t, 12, [38, 50, 57, 62, 65, 69, 76, 81], 4, .07, .7)
    def choir(s, t): hold(s, t, [(57, 'm9'), (53, 'M7')], 4); end(s, t, 8, [36, 48, 55, 60, 64, 67, 74], 5, 0, .7)
    def reese(s, t):
        for rep in range(2):
            for key, b, l in ((41, 0, 2.9), (41, 3, .9), (44, 4, 1.9), (39, 6, 1.4), (40, 7.5, .5)): s.note(t, rep * 8 + b, l, key + (12 if rep == 1 and b == 3 else 0), .9)
        s.note(t, 16, 3, 41, 1)
    def anthem(s, t): tune(s, t, CHORUS[:17], 0, 0, .9, .96, (0, 8)); s.note(t, 16, 3, 76, .95)
    def stadium(s, t): tune(s, t, CHORUS[17:], 0, 0, .9, .96, (0, 8))
    def detroit(s, t):  # one key is a whole chord in this preset: dub techno stabs into its own echo
        for bar, root in enumerate([50, 53, 48]):
            for b, l in ((.75, .3), (1.5, .2), (2.5, .4), (3.25, .2)): s.note(t, bar * 4 + b, l, root, .8)
        s.note(t, 12.75, .4, 50, .9)
    def upright(s, t):
        for bar, r in enumerate([38, 38, 36]):
            phrase(s, t, bar * 4, [(r, 1), (None, .5), (r, .5), (r + 3, .5), (r + 5, .5), (r + 7, .5), (r + 10, .5)] if bar % 2 == 0 else [(r, 1), (r + 12, .5), (None, .5), (r + 7, .5), (r + 5, .5), (r + 3, .5), (r + 2, .5)], .85, .85)
        s.note(t, 12, 2, 38, .9)
    def velvet(s, t): tune(s, t, VERSE[14:26], -2, -1, .8, .97)
    def box(s, t):
        tune(s, t, CHORUS[:17], 0, 0, .75, .9)
        for bar, root in enumerate([57, 53, 60, 55]): s.note(t, bar * 4, 2, root, .5); s.note(t, bar * 4 + 2, 2, root + 7, .4)
        end(s, t, 16, [57, 64, 69, 72, 76, 81], 3, .09, .6)
    def tenor(s, t):
        phrase(s, t, 0, [(62, 1), (65, .5), (67, .5), (69, 1.5), (67, .5), (65, .5), (67, .5), (65, .5), (62, .5), (60, 1), (62, 1), (57, .5), (60, .5), (62, 3)], .85, .97)
        for b in (0, 4, 9): s.bend(t, b - .02, b + .3, -1, 0)
    def marimba(s, t):
        pat = [57, 64, 69, 72, 64, 69, 76, 72, 57, 64, 71, 72, 64, 67, 72, 69]; roots = [0, -4, 3]
        for bar in range(3):
            for q in range(16):
                if q not in (3, 10) or bar % 2: s.note(t, bar * 4 + q * .25 + (.02 if q % 2 else 0), .35, pat[q] + (roots[bar] if q % 4 == 0 else 0) - (12 if q % 8 == 0 else 0), .55 + .3 * (q % 4 == 0) + .15 * (q % 8 == 6))
        end(s, t, 12, [45, 57, 64, 69, 72], 2, .06, .8)
    def engine(s, t):  # held chords, the preset's own sequence runs
        for i, (root, kind) in enumerate(AM): [s.note(t, i * 4, 3.95, x, .8) for x in ch(root, kind)]
        [s.note(t, 16, .25, x, .9) for x in ch(57, 'm')]
    def talk(s, t):  # a riff that speaks: legato, the cutoff is the mouth (the 1.8 Talk Box has no Morph)
        riff = [(50, 0, .5), (50, .75, .25), (53, 1, .5), (55, 1.5, 1.2), (57, 2.75, .25), (55, 3, .5), (53, 3.5, .5), (50, 4, .7), (48, 4.75, .25), (50, 5, 1), (57, 6, .5), (60, 6.5, .5), (62, 7, 1)]
        for rep in range(2):
            for key, b, l in riff: s.note(t, rep * 8 + b, l, key, .9)
        s.note(t, 16, 2, 50, 1)
    def hero(s, t): tune(s, t, VERSE[:14], -5, 0, .88, .94, (0, 8)); s.note(t, 16, 2.5, 64, .9)
    def lift(s, t): s.note(t, 0, 7.6, 60, .8)
    def festival(s, t):  # the last word: the big stack, then one chord that closes slowly
        for bar, (root, kind) in enumerate(AM):
            c = ch(root, kind); ns = [root - 12, root, c[2], c[1] + 12]
            for b, l in ((0, .7), (.75, .7), (1.5, .45), (2, .7), (2.75, .7), (3.5, .45)): [s.note(t, bar * 4 + b, l, x, .8 + .1 * (b in (0, 2))) for x in ns]
        [s.note(t, 16, 6, x, .95) for x in (45, 57, 64, 72, 76)]
    # ---- the real instruments (1.11). Played the way a player plays them, with nothing sweeping their filters: the movement is in the hands
    # (how hard each note is struck, slurred or tongued, rolled or spread), the sustain pedal and the expression pedal (CC 11), which the held ones follow.
    rng = random.Random()
    def real(name, bpm, n, ring, play, lufs=-15, **set):
        if only and name not in only: return
        rng.seed(sum(map(ord, name)))  # the same small unevenness on every run
        if os.environ.get('LUFS'): lufs = float(os.environ['LUFS'])  # a quieter render for before-and-after demos, clear of the soft clip
        s = Song(bpm, tail(bpm, n + ring), lufs); t = s.track(name, 0, 0, **set); play(s, t); s.lines.append('width 1.2')
        f = 'demo %02d - %s' % (len(parts) + 1, name); s.render(f); parts.append((f, (n + ring) * 60 / s.bpm))
    def press(s, t, beat, length, key, vel):  # a person plays it: a hair early or late, a touch softer or harder
        s.note(t, max(0, beat + .012 * (rng.random() - .5)), length, key, min(1, max(.05, vel * (1 + .08 * (rng.random() - .5)))))
    def hands(s, t, beat, length, notes, vel, roll=.01):  # a chord, lowest note first, `roll` beats apart; the keys are let go together
        for i, k in enumerate(notes): press(s, t, beat + i * roll, length - i * roll, k, vel)
    def sing(s, t, beat, notes, v0, v1=None, legato=-.06):  # a tune of (key or None, beats), louder from v0 to v1; legato > 0 slurs into the next note, < 0 leaves a gap
        v1 = v0 if v1 is None else v1
        for i, (k, d) in enumerate(notes):
            if k: press(s, t, beat, max(.06, d + legato), k, v0 + (v1 - v0) * i / max(1, len(notes) - 1))
            beat += d
        return beat
    def swell(s, t, points):  # the expression pedal through (beat, 0..1) points, eased between them
        for (b0, v0), (b1, v1) in zip(points, points[1:]): s.expr(t, b0, b1, v0, v1, 2)
    def grand(s, t):  # the theme in the right hand, broken chords in the left, a new pedal for every bar
        for b, c in enumerate([(45, 52, 57, 60), (41, 48, 53, 57), (36, 43, 48, 52), (43, 50, 55, 59)]):
            for i, j in enumerate((0, 1, 2, 1, 3, 1, 2, 1)): press(s, t, b * 4 + i * .5, .5, c[j], .46 if i == 0 else .32)
            s.pedal(t, b * 4 + .05, b * 4 + 3.95)
        sing(s, t, 0, VERSE[:14], .52, .68)
        hands(s, t, 16, 4, [33, 45], .52); hands(s, t, 16.02, 4, [57, 60, 64, 69], .5, .02); s.pedal(t, 16.05, 20)
    def trumpet(s, t):  # the theme's second half: slurred inside a phrase, a breath between, swells on the long notes, the last one fades
        sing(s, t, 0, [(69, 1), (72, 1), (76, 2)], .6, .7, .06); sing(s, t, 4.5, [(76, .5), (77, 1), (81, 1.9)], .7, .86, .06)
        sing(s, t, 8, [(79, 1.5), (76, .5), (74, .5), (76, .5), (72, 1)], .78, .66, .06); sing(s, t, 12, [(71, 1), (74, 1), (76, 2.6)], .64, .72, .06)
        swell(s, t, [(0, .82), (2, .82), (3.8, 1), (4.3, .8), (6, .86), (7.6, 1), (8.2, .9), (11.6, .85), (12, .8), (14, .8), (15.4, 1), (16.6, .35)])
    def suitcase(s, t):  # ballad chords, rolled a little, a tune on top that barks when it is played harder; a pedal for every chord
        for i, c in enumerate([(45, 55, 59, 60, 64), (38, 53, 57, 60, 64), (43, 53, 57, 59, 64), (36, 52, 55, 59, 62)]): hands(s, t, i * 2, 2, c, .64 if i % 2 == 0 else .56, .02); s.pedal(t, i * 2 + .05, i * 2 + 1.95)
        sing(s, t, 1, [(71, .5), (72, 1.5), (74, .5), (72, .5), (71, 2), (69, .5), (71, .5), (72, 1)], .7, .92)
        hands(s, t, 8, 4, [45, 55, 59, 60, 64], .7, .03); press(s, t, 8.1, 4, 76, .86); s.pedal(t, 8.05, 12)
    def violin(s, t):  # the chorus, slurred, the bow changing between phrases; it swells into the long notes and grows quiet at the end
        sing(s, t, 0, [(72, 1.5), (71, .5), (69, 2)], .62, .72, .06); sing(s, t, 4, [(65, .5), (67, .5), (64, .5), (65, .5), (62, .5), (64, 1.4)], .66, .74, .06); sing(s, t, 8, [(69, 3)], .72)
        swell(s, t, [(0, .7), (1.5, .8), (2, .8), (3.7, 1), (4, .8), (6.5, .85), (7.8, 1), (8, .75), (9.8, 1), (11, .4)])
    def section(s, t):  # a soul horn riff in block chords, then one long chord: struck loud, dropped back, and swelling
        am, g, f, c = (57, 60, 64, 67), (55, 59, 62, 67), (53, 57, 60, 65), (55, 60, 64, 67)
        for b, l, x, v in ((0, .35, am, .85), (.75, .2, am, .7), (1.5, .6, am, .9), (2.5, .35, g, .76), (3, .8, am, .9), (4.5, .35, f, .8), (5.25, .2, f, .7), (6, .4, g, .86), (6.75, .2, g, .7), (7.5, .35, am, .8)): hands(s, t, b, l, x, v, 0)
        hands(s, t, 8, 3.2, c, .82, 0); swell(s, t, [(0, 1), (8, 1), (8.05, .45), (10.6, 1), (11.2, 1)])
    def nylon(s, t):  # fingerpicking: the thumb on the bass, three fingers above, every string left to ring; a strummed chord to end
        for b, (lo, lo2, x) in enumerate([(45, 52, (57, 60, 64)), (41, 48, (57, 60, 65)), (43, 50, (55, 59, 62))]):
            for i, j in enumerate((-1, 0, 1, 2, -2, 0, 1, 2)): press(s, t, b * 4 + i * .5, 1.6, lo if j == -1 else lo2 if j == -2 else x[j], .66 if j < 0 else .52 + .1 * (j == 2))
        hands(s, t, 12, 3, [45, 52, 57, 60, 64, 69], .62, .045)
    def horns(s, t):  # four horns: every chord swells and eases off with the expression pedal
        for i, c in enumerate([(52, 57, 60, 64), (53, 57, 60, 65), (52, 56, 59, 64)]): hands(s, t, i * 2, 2.05, c, .62, 0); swell(s, t, [(i * 2, .5), (i * 2 + 1.1, 1), (i * 2 + 1.95, .75)])
        hands(s, t, 6, 3.4, [45, 52, 57, 60, 64], .66, 0); swell(s, t, [(6, .4), (8, 1), (9.4, .5)])
    def felt(s, t):  # soft and close: a slow arpeggio high up, the felt's noise and the room around it
        for b, (lo, up) in enumerate([(45, (57, 64, 71, 72, 76, 72, 71, 64)), (41, (53, 60, 64, 69, 72, 69, 64, 60))]):
            press(s, t, b * 4, 4, lo, .24); s.pedal(t, b * 4 + .05, b * 4 + 3.95)
            for i, k in enumerate(up): press(s, t, b * 4 + i * .5, .5, k, .2 + .12 * (1 - abs(i - 4) / 4))
        press(s, t, 8, 4, 45, .26); hands(s, t, 8.05, 4, [57, 64, 71, 72], .3, .06); s.pedal(t, 8.05, 12)
    def sax(s, t):  # a smoky line in swung eighths, a blue note on the way up
        sw = 2 / 3
        sing(s, t, 1, [(64, sw), (62, 1 - sw), (60, sw), (57, 1 - sw), (55, 2)], .62, .55, .04)
        sing(s, t, 5, [(57, sw), (60, 1 - sw), (62, sw), (63, 1 - sw), (64, 2.6)], .58, .76, .04)
        swell(s, t, [(0, .85), (3, .85), (4, 1), (4.6, .8), (7, .85), (8.2, 1), (9.6, .45)])
    def honky(s, t):  # stride: bass and chord in the left hand, a bluesy right hand with crushed notes
        for b, (b1, b2, c) in enumerate([(36, 31, (52, 55, 60)), (36, 31, (52, 58, 60)), (29, 36, (53, 57, 60)), (31, 38, (53, 59, 62))]):
            for h, lo in enumerate((b1, b2)): press(s, t, b * 4 + 2 * h, .9, lo, .66); hands(s, t, b * 4 + 2 * h + 1, .42, c, .46, .004)
        def crush(at, k, v): press(s, t, at - .1, .12, k - 1, v * .8); press(s, t, at, .9, k, v)  # the key below, struck and let go at once
        crush(0, 76, .72); press(s, t, 0, .9, 72, .55); press(s, t, 1, .5, 79, .66); press(s, t, 1.5, .5, 81, .68); press(s, t, 2, .9, 79, .7); press(s, t, 2, .9, 76, .52); press(s, t, 3, .9, 76, .66)
        crush(4, 76, .72); sing(s, t, 4.5, [(72, .5), (70, .5), (69, .5), (67, 2)], .64, .6)
        press(s, t, 8, .9, 81, .72); press(s, t, 8, .9, 77, .55); press(s, t, 9, .5, 84, .74); press(s, t, 9.5, .5, 81, .66); press(s, t, 10, .9, 77, .66); press(s, t, 10, .9, 72, .5); press(s, t, 11, .9, 81, .7)
        sing(s, t, 12, [(83, .5), (81, .5), (79, .5), (77, .5), (74, .5), (71, .5), (67, 1)], .72, .6)
        crush(16, 76, .78); hands(s, t, 16, 3, [36, 48], .7); hands(s, t, 16, 3, [60, 64, 67, 72], .72, .008); s.pedal(t, 16.05, 19)
    def full(s, t):  # a full section: the chords grow with the expression pedal, lean back on the dominant and bloom on the last
        for b, l, c in ((0, 4, (45, 57, 60, 64, 69)), (4, 4, (41, 57, 60, 65, 69)), (8, 2, (38, 57, 62, 65, 69)), (10, 2, (40, 56, 59, 64, 68))): hands(s, t, b, l + .05, c, .7, 0)
        hands(s, t, 12, 2.5, [33, 45, 57, 60, 64, 69], .75, 0); swell(s, t, [(0, .4), (8, 1), (10, .75), (11.8, .95), (12, .8), (13.2, 1), (14.5, .45)])
    def reed(s, t):  # soul: a walking left hand, chords on the beats between, a run to the top, all through the tremolo
        sing(s, t, 0, [(45, 1.5), (43, .5), (45, 1), (48, 1), (50, 1.5), (48, .5), (45, 1), (42, 1), (45, 1.5), (43, .5), (45, 1), (48, 1)], .7, .66, -.08)
        for o, c in ((0, (60, 64, 67)), (4, (60, 64, 66))): hands(s, t, o + 1, .9, c, .8, .01); hands(s, t, o + 2.5, .4, c, .66, .01); hands(s, t, o + 3, .9, c, .86, .01)
        hands(s, t, 9, .9, (60, 64, 67), .8, .01); sing(s, t, 10, [(72, .5), (74, .5), (76, .5), (79, .5)], .72, .95); hands(s, t, 12, 2, [45, 55, 60, 64], .9, .02); press(s, t, 12.02, 2, 81, .95)
    def concert(s, t):  # a sweep up through two and a half octaves and down again, then a chord rolled across the strings
        for i, k in enumerate([41, 48, 53, 57, 60, 64, 65, 69, 72, 76, 77, 81]): press(s, t, i * .25, 2, k, .48 + .2 * i / 11)
        press(s, t, 3, 1.5, 84, .7)
        for i, k in enumerate([81, 76, 72, 71, 69, 64, 60, 59, 57, 52, 48]): press(s, t, 4 + i * .25, 2, k, .66 - .22 * i / 10)
        hands(s, t, 8, 4, [33, 45, 52, 57, 60, 64, 69, 72], .62, .07)
    def fmkeys(s, t):  # new wave: chords on every eighth, pushed on the offbeats
        for b, (lo, c) in enumerate([(45, (64, 69, 72)), (41, (65, 69, 72)), (43, (62, 67, 71))]):
            for i in range(8): hands(s, t, b * 4 + i * .5, .34, c, .74 if i % 2 else .5, .003)
            press(s, t, b * 4, 1.9, lo, .6); press(s, t, b * 4 + 2, 1.9, lo, .55)
        hands(s, t, 12, 1.5, [57, 64, 69, 72], .8, .006); press(s, t, 12, 1.5, 45, .7)
    def pizz(s, t):  # plucked strings: an oom-pah below, a light tune above
        for b, (lo, hi, c) in enumerate([(45, 52, (57, 60, 64)), (40, 47, (56, 59, 64)), (45, 52, (57, 60, 64))]):
            for q in range(4):
                if q % 2: hands(s, t, b * 4 + q, .3, c, .5, .006)
                else: press(s, t, b * 4 + q, .3, lo if q == 0 else hi, .62)
        sing(s, t, 0, [(69, 1), (72, .5), (76, .5), (74, 1), (72, 1), (71, 1), (68, .5), (71, .5), (76, 2), (72, .5), (71, .5), (69, .5), (71, .5), (72, 1), (64, 1)], .62, .72)
        hands(s, t, 12, .5, [45, 57, 64, 69], .8, .02)
    def house(s, t):  # house piano: the chords hit off the beat, hard enough to ring bright
        A, B = (0, .75, 1.5, 2.5, 3.25), (.5, 1.25, 2, 3, 3.5)
        for b, (lo, c) in enumerate([(33, (57, 60, 64, 67)), (33, (57, 60, 64, 67)), (29, (53, 57, 60, 64)), (31, (55, 59, 62, 67))]):
            hits = B if b % 2 else A
            for i, x in enumerate(hits): hands(s, t, b * 4 + x, .32, c, .74 if i else .88, .004)
            press(s, t, b * 4 + hits[0], .5, lo + 12, .78); press(s, t, b * 4 + hits[0], .5, lo, .7)
        hands(s, t, 16, 1.5, [57, 60, 64, 67], .9, .004); press(s, t, 16, 1.5, 45, .8); press(s, t, 16, 1.5, 33, .74)
    # ---- parts for the reel that play with others (1.16.0's reel, after the owner's notes of 2026-12-23): the sound alone first, then a kick, hats, chords or a lead join in.
    # A bar is written as steps, as in Presets.h: ! accent, - soft, . rest, ~ slides into this step
    def band(name, bpm, n, ring, play):
        if only and name not in only: return
        s = Song(bpm, tail(bpm, n + ring), -15); play(s); f = 'demo %02d - %s' % (len(parts) + 1, name); s.render(f); parts.append((f, (n + ring) * 60 / bpm))
    def bar(s, t, b, root, text, gate=.62, dec=None):  # dec: the filter's decay, longer for accents, shorter for soft steps
        w = text.split()
        for q, x in enumerate(w):
            if x == '.': continue
            v = .97 if '!' in x else .5 if x[-1] == '-' else .74; slid = q + 1 < len(w) and '~' in w[q + 1]
            s.note(t, b + q * .25, .27 if slid else gate * .25, root + int(x.rstrip('!~-')), v)
            if dec: s.set(t, b + q * .25, 'FDec', dec * (2.2 if '!' in x else .6 if x[-1] == '-' else 1))
    def house_drums(s, k, b0, b1, hats=None, claps=None):  # four on the floor, open hats between, small hats and claps from their own beat on
        for b in range(b0, b1):
            hit(s, k, 'kick', b, .9)
            if hats is not None and b >= hats: hit(s, k, 'ohat', b + .5, .62); [hit(s, k, 'hat', b + q, v) for q, v in ((.25, .32), (.75, .42))]
            if claps is not None and b >= claps and b % 2: clap(s, k, b, .6)
    def alone(s, t, b, db=2.5): s.vol(t, 0, b - .1, db, db); s.vol(t, b - .1, b, db, 0)  # a little louder until the others join in, so that the whole is even
    def roller(s):  # locked to the kick, with the accents between its strokes, and every bar ends in another way; accents ring longer than soft steps, and the filter's decay grows from bar to bar
        t = s.track('Tech Roller', 1, 0, SeqOn=0, FType=13, Reso=.3, FDrive=.6, FDriveType=1, DistMix=.35, DistTone=.4, CMix=.6, COut=4.5, AAtt=4, FAtt=4, EHiF=1800, EHiG=-14, DlMix=1, DlTime=3, DlFeed=.45, DlRoute=0, DlFilter=3, DlCut=1500, DlRes=.6); alone(s, t, 8)  # the accents open the filter far: a steeper one, and nothing behind it that would lift the edges into clicks; the echo goes from side to side and keeps only what is over 1.5 kHz, so it stays far under the bass
        A = [(33, '0- . 0! 0 0- . 0! 0 0- . 0! 0 0- . 3! 0'), (33, '0- . 0! 0 0- . 0! 0 0- . 12! 0 0- . 7! 5'), (29, '0- . 0! 0 0- . 0! 0 0- . 4! 0 0- . 7! 4'), (31, '0- . 0! 0 0- . 0! . 0- . 0! 0 10 7 4! 2'),
             (33, '0- . 0! 0 0- 0 0! . 0- . 0! 0 0- . 3! 0'), (33, '0- . 0! 0 0- . 12! 0 0- . 0! 0 7 5 3! -2'), (29, '0- . 0! 0 0- . 0! 12 0- . 4! 0 0- . 7! 4'), (28, '0- . 0! 0 0- . 0! 0 3 . 7! 3 8 7 3! 0')]
        for i, (root, text) in enumerate(A): bar(s, t, i * 4, root, text, .7, (80, 120, 170, 230, 150, 210, 270, 330)[i])
        s.note(t, 32, 1.5, 33, .95); s.set(t, 32, 'FDec', 900)
        s.lfo(t, 0, 32, 'FEnv', .6, .9, 16, 0); s.wob(t, 0, 32, 'Cutoff', 260, 680, 8, 1.4)
        k = kit(s, 7, tweak=SOFT_HOUSE, pans=dict(hat=.6, ohat=-.5), hat=2, ohat=0); house_drums(s, k, 8, 32, 16); hit(s, k, 'kick', 32, .9)
        c = [s.track('Stab 91', -5, p, DlMix=0, RvMix=.14, RvDecay=.9, O1Width=1, O1Sep=.7) for p in (-.75, .75)]  # one stab in a bar, two in every other, left and right in turn: minor sevenths, from one key each
        for i in range(2, 8): [s.note(c[(i + n) % 2], i * 4 + b, .2, 52 if i in (3, 7) else 57, v) for n, (b, v) in enumerate(((1.5, .9),) + (((2.75, .75),) if i % 2 else ()))]
        [s.note(x, 32, .3, 57, .8) for x in c]
        for b in range(8, 32): s.duck(t, b, .5, .45)  # the bass makes room for the kick
    def halftime(s):  # the wobble opens on the beat and changes its speed with the drums: quarters, eighths and triplets, nothing faster
        t = s.track('Halftime Wobble', 0, 0, L2Amt=0, MGrain=0); alone(s, t, 8); T = 1 / 3; R = [(1, 1, .5, .5), (1, .5, T, T), (1, 1, .5, .5), (.5, .5, T, 1), (1, 1, .5, .5), (1, .5, T, T), (1, .5, 1, .5), (.5, .5, 1, 1)]
        for i, key in enumerate((38, 34, 36, 33, 38, 34, 36, 33)):
            s.note(t, i * 4, 3.92, key, .9)
            for q, r in enumerate(R[i]): s.lfo(t, i * 4 + q, i * 4 + q + 1, 'Cutoff', 150, (1500, 1050, 1300, 1050)[q] * (1 + .05 * i), r, .5)
        s.note(t, 32, 3, 38, .95); s.ramp(t, 32, 35, 'Cutoff', 1200, 130)
        s.ramp(t, 0, 28, 'MAmount', .2, .8); s.ramp(t, 0, 32, 'DistMix', .21, .4)
        k = kit(s, 5.5, tweak={**SOFT_HOUSE, 'kick body': dict(SOFT_HOUSE['kick body'], ADec=300)}, hat=6)
        for i in range(2, 8): b = i * 4; hit(s, k, 'kick', b, .92); hit(s, k, 'snare', b + 2, .85); [hit(s, k, 'hat', b + q, .45) for q in (1, 3)]; i % 2 and hit(s, k, 'kick', b + 3.5, .8)
        hit(s, k, 'kick', 32, .95)
        c = [s.track('Neo Soul Tines', -6, 0, Ins1=.85, Ins2=.7, Ins4=.25), s.track('Bright Pop Keys', -11, 0, Ins2=.6, RvMix=.12)]; J = [(53, 57, 60, 64), (53, 57, 60, 62), (52, 57, 58, 62), (49, 55, 60, 64)]  # Dm9, Bbmaj9, C13, A7 with a sharp ninth; tines for the body and a brighter electric piano for the top
        for i in range(2, 8):  # struck only where the wobble opens, and closed by the same wobble
            on = [(q + n * r, r) for q, r in enumerate(R[i]) for n in range(round(1 / r))]; on = [x for x in on if x[1] == 1 or (x[0] % 1 > .4 and x[1] == .5) or (x[1] < .5 and x[0] % 1 > .5)]
            for b, r in on: [s.note(y, i * 4 + b, r * .55, x, (.8 if r == 1 else .68) - .04 * (n % 2)) for y in c for n, x in enumerate(J[i % 4])]
            for q, r in enumerate(R[i]): [s.lfo(y, i * 4 + q, i * 4 + q + 1, 'Cutoff', 900, 15000, r, .5) for y in c]
        [s.note(y, 32, 2.5, x, .75) for y in c for x in (53, 57, 60, 64, 67)]; [s.ramp(y, 32, 35, 'Cutoff', 15000, 900) for y in c]
    def mouth_band(s):  # the vowel changes with every note, the filter opens on the note and closes behind it; the drums come in after two bars
        t = s.track('Mouth Bass', 0, 0, L2Amt=0, SubLevel=.7); alone(s, t, 8); riff = [(41, 0, 1.5), (41, 1.5, .5), (44, 2, 1), (39, 3, 1), (41, 4, 1), (53, 5, .5), (41, 5.5, .5), (36, 6, 1), (39, 7, 1)]; tones = (-6, 3, 6, -3, 0, 7, -2, -6, 4)
        for rep in range(4):
            for i, (key, b, l) in enumerate(riff):
                b += rep * 8; top = (1500, 1000, 1700, 1100, 1500, 2100, 1000, 1500, 1200)[i] * (1 + .08 * rep); s.note(t, b, l * .96, key, .9)
                s.ramp(t, b, b + l * .3, 'Cutoff', top, top * .8); s.ramp(t, b + l * .3, b + l - .03, 'Cutoff', top * .8, 380); s.ramp(t, b, b + l * .8, 'MShift', tones[i], tones[(i + 1) % 9], 2)
        s.ramp(t, 0, 24, 'MAmount', .35, .9); s.note(t, 32, 2, 41, .95); s.ramp(t, 32, 34, 'Cutoff', 1500, 250); s.ramp(t, 32, 34, 'MShift', 4, -4)
        k = kit(s, 5.5, hat=3)
        for i in range(2, 8):
            b = i * 4; [hit(s, k, 'kick', b + q, .92) for q in ((0, 2.5) if i % 2 == 0 else (0, 1.5, 2.5))]; [hit(s, k, 'snare', b + q, .88) for q in (1, 3)]
            for q in range(8): hit(s, k, 'hat', b + q * .5, .5 if q % 2 == 0 else .36)
            [hit(s, k, 'ghost', b + q, .45) for q in ((1.75,) if i % 2 == 0 else (1.75, 3.75))]
        hit(s, k, 'kick', 32, .95); hit(s, k, 'crash', 8, .4)
        c = s.track('Hollow PWM Strings', -10.5, 0)
        for b, l, ch_ in ((8, 7.9, (56, 60, 63, 67)), (16, 7.9, (56, 60, 65, 68)), (24, 4, (56, 60, 63, 67)), (28, 3.9, (55, 58, 63, 67)), (32, 2, (56, 60, 65, 68))): [s.note(c, b, l, x, .7) for x in ch_]
    def engine_chords(s):  # the preset's own rhythm, on chords that lead into each other; every step is an octave, so that any chord stays what it is
        t = s.track('Trance Engine', 0, 0, SeqOn=0); C = [(57, 64, 69, 72), (53, 60, 69, 72), (55, 64, 72, 76), (55, 62, 71, 74), (57, 64, 72, 76), (57, 65, 72, 77), (57, 65, 69, 74), (55, 62, 67, 71)]
        for i, ch_ in enumerate(C):
            for x in ch_: bar(s, t, i * 4, x, '0! 12- 0 12 0! 0- 12 0- 0! 12- 0 12 0! 12 0- 12', .55)
        [s.note(t, 32, .3, x, .95) for x in (57, 64, 69, 72, 76)]
        s.wob(t, 0, 10, 'Cutoff', 900, 3000, 4, 1.4); s.ramp(t, 10, 14.5, 'Cutoff', 3000, 210); s.ramp(t, 14.5, 17, 'Cutoff', 210, 210); s.ramp(t, 17, 23, 'Cutoff', 210, 4200); s.wob(t, 23, 28, 'Cutoff', 4200, 4200, 4, 1.4); s.ramp(t, 28, 34, 'Cutoff', 4200, 1400)  # down low in the middle, and up again
        s.ramp(t, 10, 14.5, 'FEnv', .45, .12); s.ramp(t, 14.5, 17, 'FEnv', .12, .12); s.ramp(t, 17, 23, 'FEnv', .12, .5)  # the filter's own envelope would hold it open
        s.ramp(t, 0, 28, 'FDec', 130, 420); s.ramp(t, 16, 32, 'DlMix', .28, .42)
    def piano_drums(s):  # for a piano that plays by itself (tools/site_116.py lays them under it): two bars nothing, then a kick, then hats too
        k = kit(s, 0, tweak=SOFT_HOUSE, pans=dict(kick=-.3, ohat=.25), kick=1)  # the kick a little to the left, hats only between the beats
        for b in range(8, 33): hit(s, k, 'kick', b, .9)
        for b in range(16, 32): hit(s, k, 'ohat', b + .5, .6)
    def wire(s):  # a simple line on one low key, and a filter that takes four bars down to almost nothing and back
        t = s.track('Acid Wire', 5.5, 0, LFilter=0, FType=12, Reso=.72, FDrive=.75, FDriveType=3, DistType=6, DistDrive=.75, DistMix=.6, DistTone=1, DlMix=.09, EHiF=4500, EHiG=4)
        for i in range(8):
            w = ('0 0 12! 0 3~ 0 12! 0 0 0 15! 12~ 0 0 10! 7~', '0 0 12! 0 3~ 0 12! 0 0 0 17! 15~ 12 0 10! 7~')[i % 2].split()
            for q, x in enumerate(w): s.note(t, i * 4 + q * .25, .31 if q < 15 and '~' in w[q + 1] else .1375, 39 + int(x.rstrip('!~')), 1 if '!' in x else .6)
        for b0, b1, v0, v1 in ((0, 7, 195, 920), (7, 15, 920, 121), (15, 16, 121, 121), (16, 24, 121, 1060), (24, 31, 1060, 121), (31, 33, 121, 150)): s.ramp(t, b0, b1, 'Cutoff', v0, v1)  # one slow wave in four bars
        for b0, b1, v0, v1 in ((0, 8, .42, .42), (8, 15, .42, .24), (16, 23, .24, .42), (24, 31, .42, .24)): s.ramp(t, b0, b1, 'FEnv', v0, v1)
        s.ramp(t, 0, 24, 'FDec', 180, 420); s.note(t, 32, .5, 39, .8)
        k = kit(s, 3, tweak=SOFT_HOUSE, pans=dict(hat=.3, ohat=-.2), hat=6, ohat=6); house_drums(s, k, 8, 32, 16); hit(s, k, 'kick', 32, .9)
    band('Acid Wire', 128, 32, 1.5, wire)
    band('Tech Roller', 130, 32, 2, roller)
    band('Halftime Wobble', 140, 32, 3, halftime)
    band('Mouth Bass', 174, 32, 3, mouth_band)
    band('Trance Engine', 138, 32, 3, engine_chords)
    if only: band('House drums', 124, 32, 1, piano_drums)
    # ---- the running order: no two neighbours of a kind, the tempo and the register keep changing
    old('Arctic Supersaw', 16, 32, 32, 2)
    real('Concert Grand', 100, 17, 3, grand, Ins1=.78, Cutoff=20000, EHiF=3500, EHiG=4, RvMix=.27, RvDecay=4.2, RvSize=.95, RvAir=1, CMix=.45, CLow=220, CHigh=2400, CKnee=12, C1Thr=-18, C1Ratio=2, C1Att=30, C1Rel=260, C1Gain=5, C2Thr=-18, C2Ratio=2, C2Att=20, C2Rel=200, C2Gain=6.5, C3Thr=0, C3Ratio=1)  # 1.11: the real instruments join the reel, one after every two of the others
    if os.environ.get('PIANOS'):  # 1.11.2: the theme on the pianos by microphone place and lid (not in the reel; PIANOS=1 ONLY=... for a demo)
        for nm in ('Grand Close Mics', 'Grand Player Seat', 'Grand Hall Seat', 'Grand Lid Closed'): real(nm, 100, 17, 1, grand)
        for nm in ('Upright Piano', 'Upright Open Top', 'Upright Back Mics', 'Upright Across Room', 'Upright Panel Off'): real(nm, 100, 17, 1, grand, -16)
    seg('Night Drive', 128, 16, 2, night, 'bass', 45, 'open')
    old('Sky Pluck', 16, 32, 32, 2)
    real('Solo Trumpet', 100, 16.6, 1, trumpet)
    seg('Classic Trance', 138, 16, 2, anthem, 'lead', 76, 'open')
    old('Dusk', 8, 16, 16, 2)
    real('Suitcase Tines', 80, 9, 1.5, suitcase)
    old('Glass Sky', 12, 23, 22.9, 2)
    real('Solo Violin', 88, 11, 1, violin)
    seg('Warm Electric', 88, 8, 1.5, electric, 'chord', 67, 'wave')
    seg('Flute Lead', 88, 12, 2, flute, 'lead', 67, 'wave')
    real('Nylon Guitar', 108, 13, 1.5, nylon)
    old('Polysynth Brass', 12, 32, 32, 2)
    seg('Italo Runner', 118, 12, 2, italo, 'bass', 40, 'fast')
    real('Brass Section', 104, 11.2, .8, section)
    seg('Bell Lead', 112, 16, 2, bell, 'lead', 71, 'open')
    seg('Hollow PWM Strings', 112, 12, 2, pwm, 'pad', 64, 'wave')
    real('Felt Piano', 84, 9, 1.5, felt, -16.5)
    old('Endless Arp', 16, 32, 32, 1)
    real('French Horns', 80, 9.4, .6, horns)
    old('Living Strings', 8, 16, 16, 2)
    real('Tenor Sax', 92, 9, 1, sax)
    old('Vowel Machine', 12, 32, 32, 2)
    old('Real Kalimba', 12, 32, 32, 1.5)
    real('Honky-Tonk', 138, 17, 1, honky, -16)
    seg('Drifting Harp', 92, 12, 1.5, harp, 'arp', 62, 'open')
    seg('Angel Choir', 76, 8, 2, choir, 'pad', 60, 'open')
    real('Full Strings', 104, 14.5, .5, full)
    seg('Concrete Reese', 174, 16, 2, reese, 'bass', 41, 'fast')
    seg('Stadium Lead', 132, 16, 2, stadium, 'lead', 76, 'wave')
    real('Reed Piano', 96, 13, 1, reed)
    seg('Detroit Chord', 122, 12, 2, detroit, 'chord', 50, 'open')
    seg('Plucked Upright', 96, 12, 2, upright, 'bass', 38, 'wave')
    real('Concert Harp', 84, 9, 2, concert)
    seg('Velvet Solo', 88, 12, 2, velvet, 'lead', 55, 'open')
    seg('Music Box', 100, 16, 1.5, box, 'arp', 72, 'wave')
    real('Eighties FM Keys', 120, 13, 1, fmkeys)
    seg('Tenor Breath', 92, 12, 2, tenor, 'lead', 62, 'wave')
    seg('Afro Marimba', 112, 12, 2, marimba, 'arp', 64, 'open')
    real('Pizzicato Strings', 112, 13, 1, pizz)
    seg('Talk Box', 104, 16, 1, talk, 'lead', 55, 'wave')  # back with the 1.8.1 sound, which the owner called great
    real('House Grand', 124, 17, 1, house, -16)
    seg('Square Hero', 120, 16, 2, hero, 'lead', 71, 'open')
    seg('White Lift', 128, 8, 0, lift, 'fx', 60, 'none')
    seg('Festival Stack', 128, 16, 6, festival, 'chord', 57, 'open')
    if only: seg('Cathedral Aahs', 76, 8, 2, choir, 'pad', 60, 'none')  # 1.16: for the website's reel (tools/site_116.py)
    return parts

# ============================================================== every sound moves, all the time
# The owner's rule for the reel: a sound in a song moves as much as it does in its own demo. What a knob does differs a lot from preset to preset
# (dev/bench/knob16.py measures it), so the cutoff range of every track is measured first: the part of the knob's travel where the brightness really changes.
sys.path.insert(0, 'dev/bench'); import json, knob16
try: SPANS = json.load(open('/tmp/span16.json'))
except Exception: SPANS = {}
def span(preset, key):
    k = '%s %d' % (preset, key)
    if k not in SPANS: t, d, x0, x1, way = knob16.probe(preset, key, 'Cutoff', 100, 12000); SPANS[k] = (float(x0), float(x1), float(t)); json.dump(SPANS, open('/tmp/span16.json', 'w'))
    return SPANS[k]
def morphs(preset, key):  # does Morph do something in this preset?
    k = 'morph %s %d' % (preset, key)
    if k not in SPANS: SPANS[k] = bool(knob16.probe(preset, key, 'MAmount', 0, 1)[0] > .8); json.dump(SPANS, open('/tmp/span16.json', 'w'))
    return SPANS[k]
ORDER = {'bass': ['fast', 'wave', 'steps', 'rise', 'saw', 'wave'], 'chord': ['wave', 'saw', 'rise', 'steps', 'fast', 'fall'], 'arp': ['rise', 'steps', 'wave', 'fast', 'saw', 'fall'], 'lead': ['wave', 'rise', 'fast', 'fall'], 'pad': ['wave', 'rise', 'fall', 'steps']}
STEPS = [.2, .8, .45, 1, .1, .65, .9, .35, .55, 0, .75, .3]
def alive(s, pl, t, role, key=60, seed=0, slow=1, lo=None, hi=None, more=True):
    """Big filter moves on one track, another kind in every section of the song: long rises and falls with a quick LFO riding on them, slow waves over the whole
    range, quick waves, stepped values (sample and hold), a filter that snaps open at every bar and closes. With it, slower moves that never line up with the
    filter's: resonance, and by role the filter envelope and its decay, the detune of the saws, the phaser, the track's own delay."""
    x0, x1, _ = span(s.names[t], key); lo = lo or min(max(x0, 160), 700); hi = hi or min(max(x1 * 1.3, lo * 8), 10000)
    if role == 'lead': lo = max(lo, 380)  # a lead may close a long way, but the tune must stay in front
    if role == 'bass': hi = min(hi, 4000)
    s.drop(t, 'Cutoff'); bar = 0
    for n, (name, bars) in enumerate(pl.parts):
        b0, b1 = bar * 4, (bar + bars) * 4; bar += bars; big = name.startswith('chorus'); a = lo * (1.8 if big else 1); z = hi * (1 if big or name == 'build' else .75); kind = ORDER[role][(n + seed) % len(ORDER[role])]
        if name == 'intro': s.wob(t, b0, b1, 'Cutoff', a * .8, (a * z) ** .5, 4 * slow, 1.5)
        elif name == 'build': s.wob(t, b0, b1 - .5, 'Cutoff', a, z / 1.3, 1 * slow, 1.3, 0, 'tri')
        elif name == 'outro': s.wob(t, b0, b1 + 4, 'Cutoff', z / 1.5, a, 2 * slow, 1.5)
        elif kind == 'rise': s.wob(t, b0, b1, 'Cutoff', a * 1.6, z / 1.6, 2 * slow, 1.6)
        elif kind == 'fall': s.wob(t, b0, b1, 'Cutoff', z / 1.6, a * 1.6, 4 * slow, 1.6)
        elif kind == 'wave': s.lfo(t, b0, b1, 'Cutoff', a, z, (32 if role == 'pad' else 16) * slow, .13 * seed)
        elif kind == 'fast': s.lfo(t, b0, b1, 'Cutoff', a * 1.4, z, (1 if role == 'bass' else 2) * slow, 0, 'tri')
        elif kind == 'saw': s.lfo(t, b0, b1, 'Cutoff', a, z, 4 * slow, 0, 'down' if role != 'bass' else 'saw')
        elif kind == 'steps':
            prev = None; q = 2 * slow
            for i in range(int((b1 - b0) / q)):
                v = a * (z / a) ** STEPS[(i + 3 * seed) % len(STEPS)]; s.ramp(t, b0 + i * q, b0 + i * q + .08, 'Cutoff', prev or v, v, 1); prev = v
    if not more: return
    end = pl.bars() * 4 + 4
    if morphs(s.names[t], key):  # a Morph sound: its instrument comes and goes, changes tone, is struck harder and softer, and the body grows and shrinks
        for param, a, z, period, wave in (('MAmount', .08, 1, 10, 'sin'), ('MShift', -4, 6, 14, 'tri'), ('MStrike', .2, 1, 18, 'sin'), ('MBody', .2, 1, 22, 'sin')): s.drop(t, param); s.lfo(t, 0, end, param, a, z, period * slow, .17 * seed, wave)
    r0 = s.val(t, 'Reso'); s.drop(t, 'Reso'); s.lfo(t, 0, end, 'Reso', max(.04, r0 - .1), min(.55, r0 + (.2 if role == 'lead' else .32)), 24 * slow, .2 * seed)
    if role in ('arp', 'bass'): d0 = s.val(t, 'FDec'); s.drop(t, 'FDec'); s.lfo(t, 0, end, 'FDec', max(40, d0 * .4), min(1500, d0 * 2.5), 12 * slow, .3 + .1 * seed); e0 = s.val(t, 'FEnv'); s.drop(t, 'FEnv'); s.lfo(t, 0, end, 'FEnv', max(.1, e0 - .2), min(.9, e0 + .35), 20 * slow, .5)
    if role in ('chord', 'lead') and s.val(t, 'O1Voices') > 1: v0 = s.val(t, 'O1Detune'); s.drop(t, 'O1Detune'); s.lfo(t, 0, end, 'O1Detune', max(.05, v0 * .5), min(.6, v0 * 1.6), 20 * slow, .4)
    if role in ('pad', 'chord'): s.drop(t, 'PhMix'); s.lfo(t, 0, end, 'PhMix', 0, .45, 40 * slow, .1 * seed)
    if role in ('arp', 'lead'): v0 = s.val(t, 'DlMix'); s.drop(t, 'DlMix'); s.lfo(t, 0, end, 'DlMix', max(0, v0 - .05), min(.35, v0 + .22), 28 * slow, .6)
def tops(s, k, pl, slow=1):  # the cymbals and shaker move too: their filters open and close over a few bars
    end = pl.bars() * 4 + 4
    for what, period in (('hat', 8), ('ohat', 12), ('shaker', 6), ('ride', 16)):
        for t, _ in k[what]: c = s.val(t, 'Cutoff'); s.lfo(t, 0, end, 'Cutoff', c * .5, min(16000, c * 1.6), period * slow, .25)

SONGS = {}
# ============================================================== the drum kit and the mix helpers
DRY = dict(RvMix=0, DlMix=0, ChMix=0, PhMix=0, DistMix=0, CMix=0, Drift=0, VelFilter=0, FKey=0, Glide=0, SubLevel=0, O1Level=0, O2Level=0, O3Level=0, NoiseLevel=0, AAtt=0, ASus=0, FEnv=0, UDrift=0)
METAL = dict(O1Wave=1, O1Voices=9, O1Detune=1, O1Mix=1, O1Width=1, O1Level=.8, O1Oct=4)  # nine squares far apart in pitch: the metal of a drum machine's cymbals
# every drum: its layers as (name, key, dB, pan, settings). A hit plays all its layers.
DRUMS = {
    'kick': [('body', 33, -5, 0, dict(O2Wave=3, O2Level=1, O2Oct=2, FType=1, Cutoff=5000, Reso=0, PEnv=30, FAtt=0, FDec=30, FSus=0, ADec=220, ARel=80, DistMix=.7, DistDrive=.6, DistType=1, BassMono=1)),
             ('click', 84, -9, 0, dict(NoiseLevel=1, O2Wave=1, O2Level=.5, O2Oct=4, FType=9, Cutoff=3500, Reso=.1, ADec=18, ARel=15))],
    'snare': [('body', 55, -2, 0, dict(O2Wave=2, O2Level=.8, O2Oct=2, O3Wave=3, O3Level=.45, O3Oct=2, O3Semi=9, FType=1, Cutoff=3500, Reso=0, PEnv=9, FAtt=0, FDec=22, FSus=0, ADec=110, ARel=80, HiPass=120, DistMix=.35, DistDrive=.35, DistType=4)),
              ('noise', 60, -1, .05, dict(NoiseLevel=1, FType=3, Cutoff=1400, Reso=.05, ADec=220, ARel=140, RvMix=.18, RvDecay=1.2, HiPass=400, DistMix=.25, DistDrive=.3))],
    'ghost': [('ghost', 55, -11, -.1, dict(O2Wave=2, O2Level=.4, O2Oct=2, NoiseLevel=1, FType=1, Cutoff=4500, Reso=0, PEnv=7, FAtt=0, FDec=20, FSus=0, ADec=80, ARel=60, RvMix=.1, RvDecay=.8, HiPass=200))],
    'clap': [('clap', 60, 6, -.05, dict(NoiseLevel=1, FType=9, Cutoff=1500, Reso=.3, ADec=150, ARel=150, RvMix=.25, RvDecay=1.4, HiPass=500))],
    'hat': [('hat', 72, -3, .25, dict(METAL, NoiseLevel=.4, FType=9, Cutoff=8000, Reso=.1, ADec=38, ARel=35, HiPass=3000))],
    'ohat': [('ohat', 72, -7, .2, dict(METAL, NoiseLevel=.4, FType=9, Cutoff=7500, Reso=.1, ADec=300, ARel=120, HiPass=3000))],
    'ride': [('ride', 67, -9, .35, dict(METAL, NoiseLevel=.25, FType=9, Cutoff=6500, Reso=.3, ADec=380, ARel=300, HiPass=3000))],
    'crash': [('crash', 70, -6, -.15, dict(METAL, NoiseLevel=.8, FType=9, Cutoff=7000, Reso=0, ADec=2000, ARel=2000, RvMix=.3, RvDecay=3, RvSize=.8, HiPass=2500, PhMix=.3, PhRate=.3))],
    'shaker': [('shaker', 60, -8, -.3, dict(NoiseLevel=1, FType=9, Cutoff=7000, Reso=.1, AAtt=8, ADec=70, ARel=60, HiPass=2500))],
    'rim': [('rim', 72, -6, -.1, dict(O2Wave=3, O2Level=.6, O2Oct=3, NoiseLevel=.5, FType=9, Cutoff=2500, Reso=.4, ADec=45, ARel=60, RvMix=.15, RvDecay=1))],
    'tom': [('tom', 45, -2, -.2, dict(O2Wave=3, O2Level=1, O2Oct=2, NoiseLevel=.1, FType=1, Cutoff=3000, PEnv=12, FAtt=0, FDec=60, FSus=0, ADec=320, ARel=120, RvMix=.2, DistMix=.3, DistDrive=.3, DistType=4))],
    'sweep': [('sweep', 60, -8, 0, dict(NoiseLevel=1, FType=9, Cutoff=800, Reso=.35, ASus=1, AAtt=30, ARel=300, RvMix=.3, RvDecay=2.5, HiPass=200, PhMix=.4, PhRate=.2))],
}
SOFT_NOISE = dict(O1Level=0, NoiseLevel=1, FType=1, Reso=.05)  # noise instead of metal, without the thin top
SOFT_HOUSE = {'kick body': dict(PEnv=17, FDec=60, ADec=370, Cutoff=1100, DistMix=.55, DistDrive=.55, DistType=4, LowEnd=.2), 'kick click': dict(NoiseLevel=0, O2Level=0),  # a thump without a click, and hats with a body (the owner, 2026-12-23)
              'hat': dict(SOFT_NOISE, Cutoff=8000, HiPass=4500, ADec=45), 'ohat': dict(SOFT_NOISE, Cutoff=7000, HiPass=3500, ADec=190, ARel=90)}
def kit(s, db=0, bus=None, tweak={}, pans={}, **mix):  # mix: extra dB for a drum, such as clap=6. pans: another place for a drum, such as hat=.5. tweak: settings per layer name, such as {'kick body': dict(ADec=250)}. bus: where all but the kick's body go
    k = {}
    for what, layers in DRUMS.items():
        k[what] = []
        for name, key, d, pan, set in layers:
            full = name if name == what else what + ' ' + name; t = s.track('Init', db + d + mix.get(what, 0), pans.get(what, pan), **{**DRY, **set, **tweak.get(full, {})}); s.names[t] = full; k[what].append((t, key))
            if bus is not None and full != 'kick body': s.out(t, bus)
    return k
def hit(s, k, what, beat, vel=.8, key=None, length=None):  # key: semitones away from the drum's own tuning
    for t, base in k[what]: s.note(t, beat, length or (.3 if what in ('ohat', 'tom', 'crash', 'ride') else .8 if what == 'kick' else .1), base + (key or 0), vel)
def clap(s, k, beat, vel=.8):  # three quick hands, then the body
    for i, d in enumerate((-.045, -.022, 0)): hit(s, k, 'clap', beat + d, vel * (.55, .7, 1)[i])
def sweep(s, k, b0, b1, up=True, db=0, lo=500, hi=9000):  # filtered noise rising into a point, or falling away from it
    t = k['sweep'][0][0]; s.note(t, b0, b1 - b0, 60, .9)
    if up: s.ramp(t, b0, b1, 'Cutoff', lo, hi); s.vol(t, b0, b1, db - 26, db); s.vol(t, b1, b1 + .05, db, -80)
    else: s.ramp(t, b0, b1, 'Cutoff', hi, lo); s.vol(t, b0 - .01, b0, db, db); s.vol(t, b0, b1, db, db - 30)
def roll(s, k, b0, b1, what='snare', key0=0, key1=7, v0=.3, v1=1):  # a roll that doubles its speed and climbs
    b = b0
    while b < b1 - 1e-6:
        u = (b - b0) / (b1 - b0); step = .5 if u < .5 else .25 if u < .8 else .125; hit(s, k, what, b, v0 + (v1 - v0) * u, round(key0 + (key1 - key0) * u)); b += step
def pump(s, tracks, beats, depth=.7, length=.9):
    for t in tracks:
        for b in beats: s.duck(t, b, depth, length)
def song(f): SONGS[f.__name__] = f; return f

# ============================================================== the main theme (the owner's melody, sung on 2026-12-19, tidied into a pop verse and chorus). A minor; chords Am F C G.
VERSE = [(69, 1), (72, 1), (76, 2), (None, .5), (76, .5), (77, 1), (76, 2), (76, 1.5), (74, .5), (72, 2), (74, 1), (72, 1), (71, 1), (67, 1),
         (69, 1), (72, 1), (76, 2), (None, .5), (76, .5), (77, 1), (81, 2), (79, 1.5), (76, .5), (74, .5), (76, .5), (72, 1), (71, 1), (74, 1), (76, 2)]
CHORUS = [(84, 1.5), (83, .5), (81, 2), (77, .5), (79, .5), (76, .5), (77, .5), (74, .5), (76, 1.5), (84, 1.5), (83, .5), (79, 2), (74, .5), (76, .5), (79, 1), (76, .5), (74, 1.5),
          (84, 1.5), (83, .5), (81, 2), (77, .5), (79, .5), (76, .5), (77, .5), (74, .5), (76, 1.5), (72, .5), (74, .5), (76, 1), (79, 1), (76, 1), (74, 1), (71, 1), (69, 2)]
VP = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M'), (57, 'm'), (53, 'M'), (48, 'M'), (52, 'M')]  # verse chords, the last an E major that leans into the chorus
CP = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M')] * 2
def theme(mel, key=0, octave=0, stretch=1): return [(n + key + 12 * octave if n else n, l * stretch) for n, l in mel]
def low(root):  # a bass note for a chord root, kept between E1 and D#2
    n = root
    while n > 39: n -= 12
    while n < 28: n += 12
    return n
class Plan:  # the song's sections: name and bars; bar() tells where a bar is
    def __init__(p, parts, key=0, slow=1, verse=VP, chorus=CP): p.parts, p.key, p.slow, p.v, p.c = parts, key, slow, verse, chorus  # slow 2: a chord lasts two bars
    def bars(p): return sum(n for _, n in p.parts)
    def at(p, name, nth=0):  # first bar of a section
        b = 0; seen = 0
        for part, n in p.parts:
            if part == name:
                if seen == nth: return b
                seen += 1
            b += n
        raise KeyError(name)
    def bar(p, bar):  # (section, bar inside it, section length, (root, kind))
        b = 0
        for part, n in p.parts:
            if bar < b + n:
                i = bar - b; root, kind = (p.v if part.startswith('verse') else p.c)[(i // p.slow) % 8]
                if part == 'build' and i >= n - p.slow: root, kind = 52, 'M'
                return part, i, n, (root + p.key, kind)
            b += n
        return 'end', 0, 1, (57 + p.key, 'm')
def mixer(s, k_tracks=(), hall=2.8, room=.45, delay=3, feed=.45, bright=1.5, glue=.3, drive=.2):
    """The buses every song uses: 40 drums (parallel punch compression, a little tape), 45 echo into the hall, 50 hall, 52 drum room, 63 master (low cut, air shelf, a little glue)."""
    s.bus(40, 0, False, CMix=.5, CLow=140, CHigh=2500, CKnee=6, COut=4, C1Thr=-20, C1Ratio=4, C1Att=40, C1Rel=120, C2Thr=-20, C2Ratio=4, C2Att=30, C2Rel=90, C3Thr=-26, C3Ratio=4, C3Att=15, C3Rel=60, DistMix=drive, DistType=4, DistDrive=.3)
    s.bus(50, -3, True, RvMix=1, RvSize=.8, RvDecay=hall, RvAir=.6, RvDamp=.45, EOn=1, ELoCut=250)
    s.bus(45, -3, True, DlMix=1, DlTime=delay, DlFeed=feed, DlFilter=3, DlCut=600, EOn=1, ELoCut=300, EHiCut=7000); s.send(45, 50, -10)
    s.bus(52, -2, True, RvMix=1, RvSize=.3, RvDecay=room, RvAir=.4, EOn=1, ELoCut=300); s.send(40, 52, -9)
    s.bus(63, 0, False, EOn=1, ELoCut=28, EHiF=9000, EHiG=bright, CMix=glue, CLow=120, CHigh=2500, CKnee=12, COut=3.5, C1Thr=-15, C1Ratio=2, C1Att=30, C1Rel=200, C2Thr=-16, C2Ratio=2, C2Att=30, C2Rel=180, C3Thr=-20, C3Ratio=2, C3Att=15, C3Rel=120)
def kv(s, k, what, b0, b1, d0, d1):  # a fader ride on every layer of a drum
    for t, _ in k[what]: s.vol(t, b0, b1, d0, d1)

# ============================================================== 1. trance, 134 BPM, A minor
# intro 8, verse 8 (the theme on a pluck), breakdown 8 (pad, keys play the hook quietly), build 8 (supersaw opens, roll, riser, stop),
# chorus 16 (the hook on the lead, pumping saws; second time doubled with an acid line and ride), verse 8 on a softer lead, last chorus 8, end
@song
def trance():
    pl = Plan([('intro', 8), ('verse', 8), ('break', 8), ('build', 8), ('chorus', 16), ('verse2', 8), ('chorus2', 8), ('outro', 4)]); s = Song(134, pl.bars() + 1, -10.5); mixer(s, hall=3.2)
    k = kit(s, -1, 40, {'kick body': dict(ADec=200)}, kick=-1.5, hat=2)
    bass = s.track('Night Drive', -6); sub = s.track('Pure Sub', -8); pad = s.track('Sunrise Trance', -12, RvMix=.15); saw = s.track('Arctic Supersaw', -9, RvMix=.08); saw2 = s.track('Aurora Supersaw', -15)
    arp = s.track('Trance Pluck', -13, .3, DlMix=.1); pluck = s.track('Sky Pluck', -7.5, -.1, RvMix=.12, DlMix=.1); keys = s.track('Glass Sky', -7, .15)
    lead = s.track('Classic Trance', -6, 0, RvMix=.1, DlMix=.08); lead2 = s.track('Stadium Lead', -11, 0, RvMix=.1, DlMix=.05); soft = s.track('Progressive Saw', -8.5, 0, RvMix=.12, DlMix=.1); acid = s.track('Acid Soft', -13, -.3)
    rise = s.track('White Lift', -10); rise2 = s.track('Saw Ascent', -14); boom = s.track('Cinema Impact', -5); down = s.track('Down Shifter', -12); wind = s.track('Night Wind', -13)
    for t, hall, echo in ((pluck, -10, -9), (keys, -8, -10), (lead, -11, -12), (lead2, -12, -14), (soft, -10, -10), (saw, -13, None), (arp, -12, -8), (acid, -16, -10), (pad, -9, None)):
        s.send(t, 50, hall)
        if echo is not None: s.send(t, 45, echo)
    for what, d in (('snare', -12), ('clap', -9), ('crash', -8)): [s.send(t, 50, d) for t, _ in k[what]]
    kicks = []; B = lambda name, nth=0: pl.at(name, nth) * 4
    for bar in range(pl.bars()):
        b = bar * 4; sec, i, n, (root, kind) = pl.bar(bar); lo = low(root); c = ch(root, kind); last = i == n - 1
        beat = sec in ('intro', 'verse', 'chorus', 'verse2', 'chorus2'); big = sec in ('chorus', 'chorus2'); second = (sec == 'chorus' and i >= 8) or sec == 'chorus2'
        # ---- drums
        if beat or (sec == 'build' and i >= 4):
            for q in range(4):
                if sec == 'build' and (i == 7 and q >= 2): continue
                if last and q == 3 and sec in ('verse', 'verse2'): continue
                hit(s, k, 'kick', b + q, .95 if sec != 'build' else .7 + .03 * (i - 4)); kicks.append(b + q)
        if beat and not (sec == 'intro' and i < 4):
            for q in range(4): hit(s, k, 'ohat', b + q + .5, .7)
        if sec in ('verse', 'chorus', 'verse2', 'chorus2'):
            for q in range(16):
                if q % 4: hit(s, k, 'hat', b + q * .25, (.3, .5, .38)[q % 4 - 1] + (.1 if big else 0))
            clap(s, k, b + 1, .8); clap(s, k, b + 3, .8)
            if big: hit(s, k, 'snare', b + 1, .6); hit(s, k, 'snare', b + 3, .6)
            for q in (3, 6, 11, 14): hit(s, k, 'shaker', b + q * .25, .5)
        if sec == 'intro' and i >= 6:
            for q in range(8): hit(s, k, 'hat', b + q * .5 + .25, .3)
        if second or sec == 'chorus2':
            for q in range(8): hit(s, k, 'ride', b + q * .5, .6 + .25 * (q % 2 == 0))
        if last and sec in ('intro', 'verse', 'verse2') or (sec == 'chorus' and i in (7, 15)):
            for j, q in enumerate((2.5, 3, 3.25, 3.5, 3.75)): hit(s, k, 'snare', b + q, .5 + .1 * j, j)
            sweep(s, k, b, b + 4, True, -4)
        if i == 0 and sec in ('verse', 'chorus', 'verse2', 'chorus2', 'break') or (sec == 'chorus' and i == 8): hit(s, k, 'crash', b, .9); sweep(s, k, b, b + 6, False, -7)
        # ---- bass: three sixteenths after every kick; long subs under the breakdown
        if beat:
            for q in range(4):
                if last and q == 3 and sec in ('verse', 'verse2'): continue
                for x in (.25, .5, .75): s.note(bass, b + q + x, .2, lo + 12 + (12 if (x == .5 and q == 3) or (big and x == .75 and q == 1) else 0), .8 if x == .5 else .68)
        elif sec == 'break' and i >= 2 or sec == 'build': s.note(sub, b, 3.9, lo + 12 if lo < 31 else lo, .7)
        # ---- harmony
        if sec != 'intro' or i >= 4: [s.note(pad, b, 3.98, x, .6) for x in [root - 12] + c]
        if sec == 'chorus2':  # the last chorus chops the saws into a gate rhythm
            for t, l in ((0, .6), (.75, .6), (1.5, .4), (2, .6), (2.75, .6), (3.5, .4)): [s.note(saw, b + t, l, x, .8) for x in [root - 12] + c + [root + 12, c[1] + 12]]
        elif sec == 'build' or big: [s.note(saw, b, 3.95 if not (sec == 'build' and i == 7) else 1.9, x, .8) for x in [root - 12] + c + [root + 12, c[1] + 12]]
        if second: [s.note(saw2, b, 3.95, x, .7) for x in c + [root + 12]]
        if sec in ('intro', 'verse', 'chorus', 'verse2', 'chorus2', 'outro') and not (sec == 'outro' and i >= 2):  # a sixteenth figure over the chord
            line = [c[0], c[2], c[1] + 12, c[2], c[0] + 12, c[2], c[1] + 12, c[2], c[0], c[2], c[2] + 12, c[2], c[0] + 12, c[1] + 12, c[2], c[0] + 12]
            for q in range(16): s.note(arp, b + q * .25, .2, line[q] + 12, .55 + .3 * (q % 4 == 0) + .1 * (q % 4 == 2))
        if second:
            for q, x in enumerate([0, 12, 0, 0, 12, 0, 7, 0, 0, 12, 0, 3 if kind == 'm' else 4, 12, 0, 7, 12]): s.note(acid, b + q * .25, .15, lo + 24 + x, .5 + .4 * (q % 3 == 0))
    # ---- the theme
    phrase(s, pluck, B('verse'), theme(VERSE), .8, .6); phrase(s, keys, B('break'), theme(CHORUS, 0, 0), .7, .9); phrase(s, pluck, B('build') + 16, theme(CHORUS[17:], 0, 0), .8, .6)
    phrase(s, lead, B('chorus'), theme(CHORUS), .88, .96); phrase(s, lead, B('chorus') + 32, theme(CHORUS), .92, .96); phrase(s, lead2, B('chorus') + 32, theme(CHORUS, 0, -1), .75, .92)
    phrase(s, soft, B('verse2'), theme(VERSE), .82, .95); phrase(s, keys, B('verse2'), theme(VERSE, 0, 1), .55, .8)
    phrase(s, lead, B('chorus2'), theme(CHORUS), .95, .96); phrase(s, lead2, B('chorus2'), theme(CHORUS, 0, -1), .8, .92); phrase(s, pluck, B('chorus2'), theme(CHORUS, 0, 0), .7, .5)
    for st in (B('chorus'), B('chorus') + 32, B('chorus2')):
        for off in (0, 8, 16): s.bend(lead, st + off - .02, st + off + .22, -1, 0)
        s.sendvol(lead, 45, st, st + 26, -12, -12); s.sendvol(lead, 45, st + 28, st + 31, -12, -3); s.sendvol(lead, 45, st + 31.5, st + 32, -3, -12)  # a delay throw on the last note of the hook
    # ---- the knobs move all the time
    ch1, ch2, v2 = B('chorus'), B('chorus2'), B('verse2')
    c0 = s.val(bass, 'Cutoff'); s.wob(bass, 0, 32, 'Cutoff', c0 * .35, c0 * .9, 4, 1.3); s.wob(bass, 32, 64, 'Cutoff', c0 * .8, c0 * 1.1, 2, 1.5); s.wob(bass, ch1, ch1 + 64, 'Cutoff', c0 * 1.05, c0 * 1.35, 1, 1.5, 0, 'saw')  # in the chorus every beat's three notes open one after the other
    s.wob(bass, v2, v2 + 32, 'Cutoff', c0 * .8, c0, 4, 1.4); s.wob(bass, ch2, ch2 + 32, 'Cutoff', c0 * 1.2, c0 * 1.5, 1, 1.7, 0, 'saw')
    c0 = s.val(arp, 'Cutoff'); s.wob(arp, 0, 32, 'Cutoff', c0 * .25, c0 * 1.1, 2, 1.5); s.wob(arp, 32, 64, 'Cutoff', c0 * .8, c0 * 1.3, 4, 1.8, 0, 'tri'); s.wob(arp, ch1, ch1 + 64, 'Cutoff', c0 * 1.2, c0 * 1.9, 3, 1.8)  # three beats against four
    s.wob(arp, v2, v2 + 32, 'Cutoff', c0 * .6, c0 * 1.2, 8, 2); s.wob(arp, ch2, ch2 + 32, 'Cutoff', c0 * 1.5, c0 * 2, 1.5, 1.8); s.ramp(arp, B('outro'), B('outro') + 8, 'Cutoff', c0 * 2, c0 * .2)
    c0 = s.val(pluck, 'Cutoff'); s.wob(pluck, B('verse'), B('verse') + 32, 'Cutoff', c0 * .7, c0 * 2, 8, 1.4); s.ramp(pluck, B('verse'), B('verse') + 30, 'FDec', 180, 420); s.ramp(pluck, B('build'), B('build') + 31, 'Cutoff', c0 * .6, c0 * 3); s.wob(pluck, ch2, ch2 + 32, 'Cutoff', c0 * 1.6, c0 * 1.6, 2, 1.4)
    c0 = s.val(pad, 'Cutoff'); s.ramp(pad, 16, 64, 'Cutoff', c0 * .35, c0); s.wob(pad, B('break'), B('break') + 32, 'Cutoff', c0 * .3, c0 * 1.4, 4, 1.35); s.wob(pad, ch1, ch2 + 32, 'Cutoff', c0, c0, 8, 1.5)
    s.ramp(saw, B('build'), B('build') + 1, 'Cutoff', 160, 160); s.ramp(saw, B('build') + 1, B('build') + 30, 'Cutoff', 160, 6500); s.ramp(saw, B('build'), B('build') + 30, 'O1Detune', .14, .38)
    s.wob(saw, ch1, ch1 + 32, 'Cutoff', 6500, 7500, 4, 1.6, .25, 'tri'); s.wob(saw, ch1 + 32, ch1 + 64, 'Cutoff', 7000, 8500, 2, 1.6, .25, 'tri'); s.wob(saw, ch2, ch2 + 32, 'Cutoff', 6500, 8500, 1, 1.8, 0, 'down')  # last chorus: the filter snaps shut and open on every beat
    s.vol(saw, B('build'), B('build') + 1, -8, -8); s.vol(saw, B('build') + 1, B('build') + 30, -8, 0); s.wob(saw2, ch1 + 32, ch2 + 32, 'Cutoff', 3000, 5000, 6, 1.6)
    c0 = s.val(lead, 'Cutoff'); s.wob(lead, ch1, ch1 + 32, 'Cutoff', c0 * .7, c0 * 1.3, 8, 1.25); s.wob(lead, ch1 + 32, ch1 + 64, 'Cutoff', c0 * 1.2, c0 * 1.7, 4, 1.3); s.wob(lead, ch2, ch2 + 32, 'Cutoff', c0 * 1.4, c0 * 1.8, 2, 1.3)
    c0 = s.val(soft, 'Cutoff'); s.wob(soft, v2, v2 + 32, 'Cutoff', c0 * .7, c0 * 1.2, 4, 1.5)
    s.wob(acid, ch1 + 32, ch1 + 64, 'Cutoff', 900, 2200, 2, 2.2); s.ramp(acid, ch1 + 32, ch1 + 64, 'Reso', .5, .8); s.wob(acid, ch2, ch2 + 32, 'Cutoff', 1200, 2500, 1.5, 2.2)
    # ---- the whole mix moves too: it opens out of the intro, thins before every big moment, dips going into the second verse, and the effects grow through the song
    s.lp(0, 24, 700, 20000); s.hp(B('break') - 4, B('break'), 350); s.hp(B('build') + 16, B('build') + 32, 500); s.lp(v2 - 2, v2, 20000, 2200); s.lp(v2, v2 + 8, 2200, 20000); s.hp(ch2 - 8, ch2, 450); s.lp(B('outro'), B('outro') + 7.9, 20000, 1200); s.set(63, B('outro') + 8, 'EHiCut', 20000)
    s.wet(pluck, 50, [(32, -16), (64, -7)]); s.wet(arp, 45, [(0, -16), (32, -8), (ch1, -8), (v2, -12), (ch2, -5)]); s.wet(saw, 50, [(B('build'), -6), (ch1, -14), (v2, -14), (ch2, -10)]); s.wet(lead, 50, [(ch1, -13), (ch1 + 64, -8), (ch2, -8)])
    s.ramp(keys, B('break'), B('break') + 32, 'MAmount', .1, .9); s.ramp(keys, B('break'), B('break') + 32, 'MStrike', .3, 1)
    # ---- build: riser, roll, the stop; impacts
    bu = B('build'); s.note(rise, bu + 8, 23.4, 60, .8); s.vol(rise, bu + 8, bu + 31.4, -10, 0); s.vol(rise, bu + 31.4, bu + 31.5, 0, -80); s.note(rise2, bu + 16, 15.4, 57, .8); s.vol(rise2, bu + 16, bu + 31.4, -8, 0); s.vol(rise2, bu + 31.4, bu + 31.5, 0, -80)
    roll(s, k, bu + 16, bu + 31); kv(s, k, 'snare', 0, 1, 0, 0); kv(s, k, 'snare', bu + 16, bu + 17, -9, -9); kv(s, k, 'snare', bu + 17, bu + 31, -9, 0); sweep(s, k, bu + 16, bu + 31.4, True, 0, 400, 12000)
    for t in (saw, pad, sub): s.vol(t, bu + 31.4, bu + 31.5, 0, -80); s.vol(t, bu + 31.95, bu + 32, -80, 0)
    for name in ('break', 'chorus', 'chorus2'): s.note(boom, B(name), 2, 33, 1)
    s.note(boom, B('chorus') + 32, 2, 33, .8); s.note(down, B('break'), 6, 60, .8); s.note(wind, 0, 40, 60, .6); s.note(wind, B('break'), 62, 60, .7)
    # ---- side-chain: everything that sustains breathes with the kick, the hall too
    pump(s, [bass], kicks, .85, .3); pump(s, [pad, saw, saw2, wind, 50], kicks, .75, .95); pump(s, [arp, pluck, lead, lead2, soft, acid, keys, 45], kicks, .3, .7); pump(s, [saw, pad], [bu + q for q in range(16)], .35, .9)
    end = pl.at('outro') * 4 + 8; hit(s, k, 'kick', end, .95); hit(s, k, 'crash', end, .9); s.note(boom, end, 2, 33, .9); [s.note(saw, end, 4, x, .8) for x in [45] + ch(57, 'madd9') + [76]]; [s.note(pad, end, 4, x, .6) for x in ch(45, 'm')]; s.note(lead, end, 3, 81, .9)
    s.ramp(saw, end, end + 4, 'Cutoff', 6000, 300)
    for t, role, key, seed in ((bass, 'bass', 45, 0), (pad, 'pad', 57, 0), (saw, 'chord', 57, 0), (saw2, 'chord', 57, 2), (arp, 'arp', 69, 0), (pluck, 'arp', 72, 1), (keys, 'arp', 72, 2), (lead, 'lead', 76, 0), (lead2, 'lead', 64, 1), (soft, 'lead', 72, 2), (acid, 'bass', 57, 2)): alive(s, pl, t, role, key, seed)
    tops(s, k, pl); s.balance(); s.render('TapparSAW 1.6 - Trance')

# ============================================================== 2. jungle, 170 BPM, F sharp minor: the warm, rolling kind. The theme at half speed over the breaks, the way jungle carries a tune.
# intro 8, verse 16 (bells over electric piano, sub, the break), build 4, chorus 16 (the hook on a breathing flute), breakdown 8, build 4, chorus 16 with harp, kalimba and a soft reese, end
@song
def jungle():
    seven = lambda kind: {'m': 'm9', 'M': 'M7'}[kind]
    pl = Plan([('intro', 8), ('verse', 16), ('build', 4), ('chorus', 16), ('break', 8), ('build', 4), ('chorus2', 16), ('outro', 4)], key=-3, slow=2); s = Song(170, pl.bars() + 1, -11.5); mixer(s, hall=2.8, room=.5, delay=3, feed=.45, bright=1, glue=.3, drive=.25)
    k = kit(s, 0, 40, {'kick body': dict(ADec=170, PEnv=24, DistMix=.5), 'snare noise': dict(ADec=170, RvMix=.1, Cutoff=1100), 'snare body': dict(ADec=110, DistMix=.2), 'hat': dict(Cutoff=7000), 'ride': dict(Cutoff=5500, ADec=260)},
            kick=-1, snare=-1, ghost=3, hat=1, ohat=1, ride=-3, crash=-3, clap=-3)
    sub = s.track('Deep Pool', -10.5); reese = s.track('Liquid Reese', -17, 0, DistMix=.1, FType=1, Reso=.25); pad = s.track('Dusk', -8, RvMix=.15); pad2 = s.track('Deep Horizon', -12.5); keys = s.track('Warm Electric', -7.5, -.15, PhRate=.12, PhDepth=.6)
    bell = s.track('Glass Sky', -7, .3, RvMix=.15, DlMix=.1); flute = s.track('Flute Lead', -5, -.05, RvMix=.1, DlMix=.08); solo = s.track('Velvet Solo', -9.5, .1, RvMix=.1, DlMix=.08, DistMix=.2); harp = s.track('Drifting Harp', -10, .25); kal = s.track('Real Kalimba', -9, -.35)
    wind = s.track('Night Wind', -15); swell = s.track('Reverse Swell', -11); boom = s.track('Boom Hit', -9); drop = s.track('Sub Drop', -9)
    for t, hall, echo in ((keys, -11, -13), (bell, -8, -9), (flute, -8, -10), (solo, -9, -10), (harp, -8, -10), (kal, -10, -9), (pad, -10, None)):
        s.send(t, 50, hall)
        if echo is not None: s.send(t, 45, echo)
    for what, d in (('snare', -13), ('crash', -8), ('ghost', -16)): [s.send(t, 50, d) for t, _ in k[what]]
    A1 = 'K.K.S..g.gKKS..g'; A3 = 'K.K.S..g.gK...S.'; A4 = '.gKKS..g.gK...S.'; C1 = 'K.K.S..gS.gS..S.'; C2 = 'K..gS.K.gSK.S.gS'; C3 = 'K.gKS.g.KgS.gKS.'; FILL = 'K.K.S..g.gK.SgSg'; HALF = 'K.....g.S.....g.'; TWO = 'K.....K.S.......'
    kicks = []; B = lambda name, nth=0: pl.at(name, nth) * 4
    for bar in range(pl.bars()):
        b = bar * 4; sec, i, n, (root, kind) = pl.bar(bar); lo = low(root); minor = kind == 'm'; kind = '7' if (sec == 'build' or sec == 'verse' and i >= 14) else seven(kind); c = ch(root, kind); drop2 = sec == 'chorus2'
        pat = None
        if sec == 'verse': pat = (TWO if i < 4 else FILL if i == 15 else C1 if i % 8 == 7 else [A1, A1, A3, A4][i % 4])
        elif sec == 'chorus': pat = FILL if i == 15 else C1 if i % 8 == 7 else [A1, A1, A3, A4][i % 4]
        elif drop2: pat = FILL if i in (7, 15) else [A1, C2, A3, C3, A1, C1, A3, A4][i % 8]
        elif sec == 'break' and i >= 2: pat = HALF
        elif sec == 'outro' and i < 2: pat = A1
        if pat:
            for q, x in enumerate(pat):
                t = b + q * .25 + (.018 if q % 2 else 0)  # a little swing
                if x == 'K': hit(s, k, 'kick', t, .9 if q % 4 == 0 else .72, None, .4); kicks.append(t)
                elif x == 'S': hit(s, k, 'snare', t, .85 if q % 8 == 4 else .6); hit(s, k, 'clap', t, .3)
                elif x == 'g': hit(s, k, 'ghost', t, .4 + .15 * (q % 3 == 0))
            if pat not in (HALF, TWO):
                for q in range(8): hit(s, k, 'ride', b + q * .5 + (.01 if q % 2 else 0), .5 if q % 2 == 0 else .35)
                for q in range(16):
                    if pat[q] == '.': hit(s, k, 'hat', b + q * .25 + (.018 if q % 2 else 0), .3 + .2 * (q % 4 == 2))
                if i % 4 == 1: hit(s, k, 'ohat', b + 3.5, .55)
        if pat in (None, HALF, TWO) and sec != 'outro' and bar >= 2:
            for q in range(16): hit(s, k, 'shaker', b + q * .25 + (.018 if q % 2 else 0), .3 + .25 * (q % 4 == 2) + .1 * (q % 4 == 0))
        if i == 0 and sec in ('verse', 'chorus', 'break', 'chorus2') or (sec in ('chorus', 'chorus2') and i == 8) or (sec == 'verse' and i == 4): hit(s, k, 'crash', b, .8); sweep(s, k, b, b + 5, False, -9)
        # ---- sub: a two bar figure that slides between its notes
        if pat and pat is not HALF and i % 2 == 0:
            for t, l, x in ((0, 2.4, 0), (3, .6, 0), (3.5, 1.1, 12), (4.5, 1.4, 0), (6, .55, 7), (6.5, .55, 3 if minor else 4), (7, .9, 0)): s.note(sub, b + t, l, lo + x, .85)
        if sec == 'break' and i % 2 == 0 and i >= 2: s.note(sub, b, 7.5, lo, .7)
        if drop2 and i % 2 == 0: s.note(reese, b, 7.8, lo + 12, .8)  # a soft reese an octave over the sub, only its filter moving slowly
        # ---- chords: electric piano in a lazy syncopated figure, pads under it
        if sec != 'intro' or i >= 4:
            for t, l, v in ((0, 1.4, .66), (1.5, .45, .5), (2.5, 1.2, .58)) if i % 2 == 0 else ((.5, .9, .55), (2, 1.4, .6)): [s.note(keys, b + t + .01 * j, l, x + 12, v) for j, x in enumerate(c)]
        if i % 2 == 0 and sec in ('intro', 'verse', 'break', 'build', 'outro'): [s.note(pad, b, 7.95, x, .6) for x in c[:4] + [root + 12]]
        if i % 2 == 0 and sec in ('chorus', 'chorus2', 'build'): [s.note(pad2, b, 7.95, x, .55) for x in c[:4]]
        if drop2 or (sec == 'chorus' and i >= 8):
            cc = [x + 24 for x in c]
            for q, j in ((1, 0), (3, 2), (6, 1), (7, 3), (9, 2), (11, 0), (14, 3)): s.note(kal, b + q * .25 + (.018 if q % 2 else 0), .4, cc[j % len(cc)], .55)
        if drop2 and i % 2 == 1:
            cc = c + [x + 12 for x in c] + [x + 24 for x in c]; up = list(range(len(cc))); order = up + up[-2:0:-1]
            for j in range(16): s.note(harp, b + j * .25, .5, cc[order[j % len(order)]], .4 + .02 * j)
    # ---- the theme, at half speed
    V = theme(VERSE, -3, 0, 2); C = theme(CHORUS, -3, -1, 2)
    phrase(s, bell, B('verse'), V, .72, .85); phrase(s, bell, 0, theme(CHORUS[:9], -3, 0, 2), .5, .85)
    phrase(s, flute, B('chorus'), C, .8, .97); phrase(s, solo, B('break'), theme(VERSE[:14], -3, -1, 2), .7, .97)
    phrase(s, flute, B('chorus2'), C, .85, .97); phrase(s, bell, B('chorus2'), theme(CHORUS, -3, 0, 2), .5, .85)
    for st in (B('chorus'), B('chorus2')):  # the flute breathes: Morph swells, the filter follows, the last note is thrown into the echo
        s.lfo(flute, st, st + 64, 'MAmount', .35, .95, 16); s.wob(flute, st, st + 64, 'Cutoff', 3000, 3800, 8, 1.5); s.sendvol(flute, 45, st, st + 56, -10, -10); s.sendvol(flute, 45, st + 58, st + 62, -10, -3); s.sendvol(flute, 45, st + 63.5, st + 64, -3, -10)
    # ---- the knobs
    v, c1, br, c2 = B('verse'), B('chorus'), B('break'), B('chorus2')
    s.wob(keys, 0, v, 'Cutoff', 500, 1800, 4, 1.3); s.wob(keys, v, c1 - 16, 'Cutoff', 1700, 2300, 3, 1.5); s.wob(keys, c1, br, 'Cutoff', 2000, 2600, 2, 1.5, 0, 'tri'); s.wob(keys, br, c2 - 16, 'Cutoff', 900, 2600, 8, 1.4); s.wob(keys, c2, B('outro'), 'Cutoff', 2200, 2800, 1.5, 1.6)  # the electric piano's filter never stands still
    s.ramp(keys, 0, 1, 'PhMix', 0, 0); s.lfo(keys, c1, c1 + 64, 'PhMix', .1, .45, 32); s.ramp(keys, br, br + 2, 'PhMix', .2, 0); s.lfo(keys, c2, c2 + 64, 'PhMix', .15, .5, 16)
    s.ramp(pad, 0, 1, 'MAmount', .1, .1); s.ramp(pad, 0, 32, 'MAmount', .1, .8); s.wob(pad, 0, 32, 'Cutoff', 350, 1600, 8, 1.3); s.wob(pad, v, v + 64, 'Cutoff', 1400, 1700, 8, 1.6); s.wob(pad, br, br + 44, 'Cutoff', 500, 3000, 4, 1.4); s.ramp(pad, br, br + 44, 'MAmount', .3, 1)
    s.wob(pad2, c1, c1 + 64, 'Cutoff', 1300, 1600, 8, 1.7); s.wob(pad2, c2, c2 + 64, 'Cutoff', 1500, 1900, 4, 1.7)
    s.ramp(bell, 0, 1, 'MStrike', .5, .5); s.ramp(bell, v, v + 64, 'MAmount', .15, .7); s.ramp(bell, c2, c2 + 64, 'MStrike', .5, 1); c0 = s.val(bell, 'Cutoff'); s.wob(bell, v, v + 64, 'Cutoff', c0 * .6, c0 * 1.3, 16, 1.4)
    s.lfo(solo, br, br + 32, 'MAmount', .3, .9, 16); s.wob(solo, br, br + 32, 'Cutoff', 2600, 3600, 8, 1.5)
    c0 = s.val(sub, 'Cutoff'); s.wob(sub, v, br, 'Cutoff', c0 * .8, c0 * 1.2, 8, 1.35); s.wob(sub, c2, B('outro'), 'Cutoff', c0, c0 * 1.3, 4, 1.4)
    c0 = s.val(reese, 'Cutoff'); s.wob(reese, c2, c2 + 32, 'Cutoff', c0 * .7, c0, 4, 1.7); s.wob(reese, c2 + 32, c2 + 64, 'Cutoff', c0, c0 * 1.3, 2, 1.8); s.ramp(kal, c1 + 32, c1 + 64, 'MAmount', .1, 1); s.ramp(kal, c2, c2 + 64, 'MGrain', .35, .8)
    c0 = s.val(kal, 'Cutoff'); s.wob(kal, c1 + 32, B('outro'), 'Cutoff', c0 * .8, c0 * 1.2, 6, 1.5); s.wob(harp, c2, c2 + 64, 'Cutoff', 1500, 4500, 4, 1.4); s.note(wind, 0, 36, 60, .7); s.note(wind, br, 48, 60, .7)
    # ---- the whole mix: opens out of the intro, thins before both drops, goes under water for the breakdown; the echoes grow through the song
    s.lp(0, 28, 600, 20000); s.lp(br - 1, br, 20000, 1800); s.lp(br, br + 30, 1800, 20000); s.lp(B('outro'), B('outro') + 7.9, 20000, 1000); s.set(63, B('outro') + 8, 'EHiCut', 20000)
    for nth in (0, 1): s.hp(B('build', nth) + 8, B('build', nth) + 16, 420)
    s.wet(keys, 45, [(0, -18), (v, -13), (c1, -13), (br, -7), (c2, -11), (c2 + 64, -8)]); s.wet(bell, 50, [(0, -5), (v, -9), (c2, -6)]); s.wet(flute, 50, [(c1, -10), (c1 + 64, -6), (c2, -9), (c2 + 64, -5)])
    # ---- into the drops: a swell, a short roll, a breath of silence
    for nth in (0, 1):
        bu = B('build', nth); sweep(s, k, bu, bu + 15, True, -5, 400, 9000); s.note(swell, bu + 8, 7.5, 61, .85)
        for q in range(8): hit(s, k, 'snare', bu + 12 + q * .5, .3 + .05 * q)
        for t in (pad, pad2, keys, sub, wind): s.vol(t, bu + 15.5, bu + 15.6, 0, -80); s.vol(t, bu + 15.9, bu + 16, -80, 0)
        s.note(boom, bu + 16, 2, 30, .9); s.note(drop, bu + 16, 4, 42, .8)
    [s.note(swell, B(x) - 4, 4, 61, .8) for x in ('verse', 'break')]
    pump(s, [pad, pad2, wind, 50], kicks, .4, .6); pump(s, [sub, reese], kicks, .45, .22); pump(s, [keys], kicks, .15, .3)
    end = pl.at('outro') * 4 + 8; hit(s, k, 'kick', end, .9); hit(s, k, 'crash', end, .8); s.note(sub, end, 3, 30, .85); [s.note(pad, end, 6, x, .6) for x in ch(54, 'm9')]; [s.note(keys, end + .03 * j, 6, x + 12, .6) for j, x in enumerate(ch(54, 'm9'))]; s.note(bell, end + .5, 4, 78, .6)
    alive(s, pl, reese, 'bass', 42, 0, 2, 180, 2600)  # the reese plays through a plain low-pass (FType 1) in place of the preset's own filter, so that the cutoff has something to say
    for t, role, key, seed in ((pad, 'pad', 54, 0), (pad2, 'pad', 54, 1), (keys, 'chord', 66, 0), (bell, 'arp', 69, 0), (flute, 'lead', 66, 0), (solo, 'lead', 66, 1), (harp, 'arp', 66, 1), (kal, 'arp', 78, 2)): alive(s, pl, t, role, key, seed, 2)
    tops(s, k, pl, 2); s.balance(5, (7, 5, 2, .5, -.5, -2.5, -6, -9.5, -15.5)); s.render('TapparSAW 1.6 - Jungle')

# ============================================================== 3. chillout, 88 BPM, G minor with sevenths
# intro 4, verse 8 (the theme on bells over electric piano), chorus 8 (a flute that Morph makes breathe), verse 8 on a soft solo voice with kalimba, chorus 8 with harp and bells, end
@song
def chill():
    seven = lambda kind: {'m': 'm9', 'M': 'M7'}[kind]
    pl = Plan([('intro', 4), ('verse', 8), ('chorus', 8), ('verse2', 8), ('chorus2', 8), ('outro', 4)], key=-2); s = Song(88, pl.bars() + 1, -13.5); mixer(s, hall=2.4, room=.6, delay=5, feed=.4, bright=.5, glue=.2, drive=.3)
    k = kit(s, 0, 40, {'kick body': dict(ADec=260, PEnv=20, DistMix=.4), 'snare noise': dict(ADec=150, Cutoff=1000), 'hat': dict(Cutoff=6500)}, kick=3, snare=6, clap=3, hat=4, ohat=7, shaker=5, rim=14, ride=5, crash=2)
    keys = s.track('Warm Electric', -6, -.15, PhRate=.12, PhDepth=.6); bass = s.track('Liquid Sub', -9.5); pad = s.track('Dusk', -10, RvMix=.15); tape = s.track('Tape Memories', -15, .2); bell = s.track('Glass Sky', -6.5, .3, RvMix=.15, DlMix=.1)
    flute = s.track('Flute Lead', -5, -.1, RvMix=.1, DlMix=.08); solo = s.track('Velvet Solo', -8, .1, RvMix=.1, DlMix=.08); harp = s.track('Drifting Harp', -9, .25); kal = s.track('Real Kalimba', -8, -.35); wind = s.track('Night Wind', -16); swell = s.track('Reverse Swell', -11)
    hiss = s.track('Init', -38, 0, **{**DRY, 'NoiseLevel': 1, 'FType': 9, 'Cutoff': 5000, 'Reso': 0, 'ASus': 1, 'AAtt': 400, 'ARel': 800, 'HiPass': 1500}); s.names[hiss] = 'vinyl hiss'
    for t, hall, echo in ((keys, -12, -16), (bell, -8, -9), (flute, -8, -10), (solo, -9, -10), (harp, -8, -10), (kal, -10, -9), (pad, -10, None)):
        s.send(t, 50, hall)
        if echo is not None: s.send(t, 45, echo)
    for what, d in (('snare', -10), ('clap', -8), ('rim', -10)): [s.send(t, 50, d) for t, _ in k[what]]
    kicks = []; B = lambda name, nth=0: pl.at(name, nth) * 4; s.note(hiss, 0, pl.bars() * 4 + 4, 60, .8)
    for bar in range(pl.bars()):
        b = bar * 4; sec, i, n, (root, kind) = pl.bar(bar); lo = low(root); kind = '7' if (sec.startswith('verse') and i == 7) else seven(kind); c = ch(root, kind); cho = sec.startswith('chorus'); drums = sec not in ('intro', 'outro') or (sec == 'outro' and i < 2)
        if drums:
            for t, v in ((0, .8), (2.5, .6)) + (((1.75, .4),) if i % 2 else ()) + (((3.75, .45),) if i % 4 == 3 else ()): hit(s, k, 'kick', b + t, v, None, .5); kicks.append(b + t)
            for t in (1, 3): hit(s, k, 'rim', b + t + .015, .65); hit(s, k, 'snare', b + t + .015, .6); clap(s, k, b + t + .025, .5 if not cho else .65)
            for q in range(8): hit(s, k, 'hat', b + q * .5 + (.045 if q % 2 else 0), .5 if q % 2 == 0 else .32)
            for q in range(16): hit(s, k, 'shaker', b + q * .25 + (.04 if q % 2 else 0), .22 + .22 * (q % 4 == 2) + .08 * (q % 4 == 0))
            if i % 2: hit(s, k, 'ohat', b + 3.5, .5)
            if cho:
                for q in range(4): hit(s, k, 'ride', b + q + .5, .5)
            if i == n - 1 and sec != 'outro':
                for j, t in enumerate((3, 3.25, 3.5)): hit(s, k, 'tom', b + t, .55 + .1 * j, 5 - 3 * j)
        elif sec == 'intro' and i >= 2:
            for q in range(16): hit(s, k, 'shaker', b + q * .25 + (.04 if q % 2 else 0), .2 + .2 * (q % 4 == 2))
        if i == 0 and sec != 'intro': hit(s, k, 'crash', b, .7); sweep(s, k, b, b + 6, False, -10)
        # electric piano: a lazy three hit figure, strummed a little
        for t, l, v in ((0, 1.4, .68), (1.5, .45, .5), (2.5, 1.35, .6)): [s.note(keys, b + t + .012 * j, l, x + 12, v) for j, x in enumerate(c)]
        if drums: phrase(s, bass, b, [(lo, 1.5), (lo, .5), (None, .5), (lo + 7, .5), (lo + 12, .5), (lo + 10, .5)] if i % 2 == 0 else [(lo, 1.5), (lo + 12, .5), (None, .5), (lo, .75), (lo + 7, .75)], .75, .92)
        else: s.note(bass, b, 3.9, lo, .6)
        [s.note(pad, b, 3.98, x, .5) for x in (root, root + 7, c[1] + 12)]
        if sec != 'intro': [s.note(tape, b, 3.95, x, .5) for x in [x + 12 for x in c[1:4]]]
        if sec in ('verse2', 'chorus2'):
            cc = [x + 24 for x in c]
            for q, j in ((1, 0), (3, 2), (6, 1), (7, 3), (9, 2), (11, 0), (14, 3)): s.note(kal, b + q * .25 + (.04 if q % 2 else 0), .4, cc[j % len(cc)], .6)
        if sec == 'chorus2' or (sec == 'verse2' and i >= 6):
            cc = c + [x + 12 for x in c] + [x + 24 for x in c]; up = list(range(len(cc))); order = (up + up[-2:0:-1])
            for j in range(16): s.note(harp, b + j * .25, .5, cc[order[j % len(order)]], .4 + .02 * j)
    V = theme(VERSE, -2, 0); C = theme(CHORUS, -2, -1)
    phrase(s, bell, B('verse'), V, .7, .85); phrase(s, flute, B('chorus'), C, .8, .97); phrase(s, solo, B('verse2'), theme(VERSE, -2, -1), .78, .97)
    phrase(s, flute, B('chorus2'), C, .85, .97); phrase(s, bell, B('chorus2'), theme(CHORUS, -2, 0), .55, .85); phrase(s, bell, 0, theme(CHORUS[:9], -2, 0), .5, .85)
    # ---- the knobs
    s.ramp(keys, 0, 16, 'Cutoff', 500, 2200); s.ramp(keys, 0, 1, 'PhMix', 0, 0); s.lfo(keys, B('chorus'), B('chorus') + 32, 'PhMix', .1, .45, 16); s.ramp(keys, B('verse2'), B('verse2') + 2, 'PhMix', .2, 0); s.lfo(keys, B('chorus2'), B('chorus2') + 32, 'PhMix', .15, .5, 8)
    v, c1, v2, c2, ou = B('verse'), B('chorus'), B('verse2'), B('chorus2'), B('outro'); s.wob(keys, v, c1, 'Cutoff', 1800, 2200, 4, 1.4); s.wob(keys, c1, v2, 'Cutoff', 2200, 2600, 2, 1.5, 0, 'tri'); s.wob(keys, v2, c2, 'Cutoff', 1600, 2400, 8, 1.5); s.wob(keys, c2, ou, 'Cutoff', 2300, 2800, 3, 1.5); s.ramp(keys, ou, ou + 16, 'Cutoff', 2400, 600)
    s.ramp(pad, 0, 1, 'MAmount', .15, .15); s.ramp(pad, 0, 48, 'MAmount', .15, .6); s.lfo(pad, B('chorus'), B('outro'), 'MAmount', .4, 1, 32); s.wob(pad, v, ou, 'Cutoff', 1100, 1400, 8, 1.8); s.lfo(pad, B('chorus'), B('outro'), 'MSpeed', .25, 1, 32)
    for st in (B('chorus'), B('chorus2')):  # the flute breathes: Morph swells into the long notes, the filter follows the phrase
        s.lfo(flute, st, st + 32, 'MAmount', .35, .95, 8); s.wob(flute, st, st + 32, 'Cutoff', 3000, 3800, 4, 1.5); s.sendvol(flute, 45, st, st + 26, -10, -10); s.sendvol(flute, 45, st + 28, st + 31, -10, -2); s.sendvol(flute, 45, st + 31.5, st + 32, -2, -10)
    s.lfo(solo, B('verse2'), B('verse2') + 32, 'MAmount', .3, .9, 8); s.wob(solo, v2, v2 + 32, 'Cutoff', 3200, 4200, 4, 1.5)
    s.ramp(bell, 0, 1, 'MStrike', .5, .5); s.ramp(bell, B('verse'), B('verse') + 32, 'MAmount', .15, .7); s.ramp(bell, B('chorus2'), B('chorus2') + 32, 'MStrike', .5, 1); s.ramp(kal, B('verse2'), B('verse2') + 32, 'MAmount', .1, 1); s.ramp(kal, B('chorus2'), B('chorus2') + 32, 'MGrain', .35, .8)
    s.ramp(bass, 0, 1, 'MAmount', .2, .2); s.ramp(bass, B('chorus2'), B('chorus2') + 32, 'MAmount', .2, .7); s.ramp(harp, B('verse2') + 24, B('chorus2') + 32, 'Cutoff', 1200, 6000)
    c0 = s.val(bass, 'Cutoff'); s.wob(bass, v, c1, 'Cutoff', c0 * .8, c0, 4, 1.3); s.wob(bass, c1, v2, 'Cutoff', c0, c0 * 1.3, 2, 1.4); s.wob(bass, v2, c2, 'Cutoff', c0 * .8, c0 * 1.1, 4, 1.3); s.wob(bass, c2, ou, 'Cutoff', c0 * 1.1, c0 * 1.4, 2, 1.5)
    c0 = s.val(tape, 'Cutoff'); s.wob(tape, v, ou, 'Cutoff', c0 * .7, c0 * 1.2, 2, 1.6, 0, 'tri'); c0 = s.val(kal, 'Cutoff'); s.wob(kal, v2, ou, 'Cutoff', c0 * .8, c0 * 1.2, 6, 1.5); c0 = s.val(bell, 'Cutoff'); s.wob(bell, v, c1, 'Cutoff', c0 * .6, c0 * 1.3, 8, 1.4)
    # ---- the whole mix: out of a muffled start, a dip under water going into the second verse, thinner just before the last chorus; more echo and hall as the song goes on
    s.lp(0, 14, 600, 20000); s.lp(v2 - 1, v2, 20000, 1500); s.lp(v2, v2 + 8, 1500, 20000); s.hp(c2 - 4, c2, 380); s.lp(ou, ou + 7.9, 20000, 900); s.set(63, ou + 8, 'EHiCut', 20000)
    s.wet(keys, 45, [(0, -20), (c1, -14), (v2, -9), (c2, -12), (ou, -7)]); s.wet(bell, 50, [(0, -5), (v, -9), (c2, -6)]); s.wet(flute, 50, [(c1, -10), (c1 + 32, -6), (c2, -9), (c2 + 32, -5)]); s.wet(kal, 45, [(v2, -13), (c2, -7)])
    s.note(wind, 0, 20, 60, .6); s.note(wind, B('verse2') - 4, 24, 60, .7); [s.note(swell, B(x) - 4, 4, 62, .8) for x in ('verse', 'chorus', 'verse2', 'chorus2')]; sweep(s, k, B('chorus2') - 8, B('chorus2'), True, -8, 400, 7000)
    pump(s, [pad, tape, wind, 50, hiss], kicks, .4, .8); pump(s, [keys, bass], kicks, .22, .35)
    end = pl.at('outro') * 4 + 8; [s.note(keys, end + .03 * j, 6, x + 12, .6) for j, x in enumerate(ch(55, 'm9'))]; s.note(bass, end, 5, 31, .7); [s.note(pad, end, 6, x, .5) for x in (55, 62, 70)]; s.note(bell, end + .5, 4, 79, .6)
    for t, role, key, seed in ((bass, 'bass', 43, 0), (pad, 'pad', 55, 0), (tape, 'pad', 67, 1), (keys, 'chord', 67, 0), (bell, 'arp', 67, 0), (flute, 'lead', 67, 0), (solo, 'lead', 67, 1), (harp, 'arp', 67, 1), (kal, 'arp', 79, 2)): alive(s, pl, t, role, key, seed)
    tops(s, k, pl); s.balance(3, (6, 4.5, 2, .5, -.5, -3, -6.5, -10.5, -17), 1.3); s.render('TapparSAW 1.6 - Chillout')

# ============================================================== 4. new wave, 112 BPM, E minor
# intro 8, verse 8 (the theme on a bell lead), lift 4, chorus 8 (the hook on a square lead over brass stabs, big gated snare), verse 8, lift 4, chorus 16 with the hook doubled, end
@song
def newwave():
    pl = Plan([('intro', 8), ('verse', 8), ('build', 4), ('chorus', 8), ('verse2', 8), ('build', 4), ('chorus2', 16), ('outro', 4)], key=-5); s = Song(112, pl.bars() + 1, -11); mixer(s, hall=2.2, room=.7, delay=2, feed=.4, bright=1, drive=.25)
    k = kit(s, -1, 40, {'kick body': dict(ADec=240, PEnv=24), 'snare noise': dict(ADec=260, RvMix=.5, RvDecay=1.6, RvSize=.7), 'snare body': dict(ADec=150), 'tom': dict(RvMix=.35, RvDecay=1.4)}, snare=3, tom=1, clap=-2, hat=4, ohat=4)
    bass = s.track('Italo Runner', -11.5); strings = s.track('Hollow PWM Strings', -10); brass = s.track('Polysynth Brass', -8.5, -.2); arp = s.track('Plastic Comp', -9, .3, DlMix=.08); lead = s.track('Square Hero', -6.5, 0, DlMix=.1, RvMix=.08)
    lead2 = s.track('PWM Lead', -12, .25, DlMix=.05); bell = s.track('Bell Lead', -7.5, -.2, DlMix=.1, RvMix=.1); summer = s.track('Summer 1984', -11.5); glass = s.track('Neon Boulevard', -11, .2); zap = s.track('Laser Zap', -15, -.4); swell = s.track('Reverse Swell', -9); boom = s.track('Boom Hit', -7); vl = s.track('Glass Lead', -9, -.2, DlMix=.1, RvMix=.1)
    for t, hall, echo in ((lead, -10, -9), (lead2, -11, -12), (bell, -9, -8), (vl, -9, -8), (brass, -13, None), (arp, -14, -10), (strings, -11, None), (glass, -10, -10)):
        s.send(t, 50, hall)
        if echo is not None: s.send(t, 45, echo)
    for what, d in (('clap', -8), ('crash', -8), ('tom', -10)): [s.send(t, 50, d) for t, _ in k[what]]
    B = lambda name, nth=0: pl.at(name, nth) * 4; snares = []
    for bar in range(pl.bars()):
        b = bar * 4; sec, i, n, (root, kind) = pl.bar(bar); lo = low(root); c = ch(root, kind); cho = sec.startswith('chorus'); lift = sec == 'build'; fill = i == n - 1 and sec != 'outro'
        if bar >= 4 and not (sec == 'outro' and i >= 2):
            hit(s, k, 'kick', b, .92); hit(s, k, 'kick', b + 2, .9)
            if not lift: hit(s, k, 'kick', b + 2.5, .6)
            if cho: hit(s, k, 'kick', b + 1.5, .5)
            if not (lift and i == 3):
                for t in (1, 3): hit(s, k, 'snare', b + t, .92); snares.append(b + t)
            if cho: clap(s, k, b + 1, .7); clap(s, k, b + 3, .7)
            m = 16 if cho else 8
            for q in range(m): hit(s, k, 'hat', b + q * 4 / m, (.5 if q % (m // 4) == 0 else .3 if m == 16 and q % 2 else .4))
            if i % 2 or cho: hit(s, k, 'ohat', b + 3.5, .6)
            if lift and i == 3:
                for q in range(8): hit(s, k, 'snare', b + q * .5, .5 + .06 * q); snares.append(b + q * .5)
                for q in range(4): hit(s, k, 'tom', b + 2 + q * .5, .8, 7 - 3 * q)
            elif fill:
                for q, t in enumerate((2.5, 3, 3.25, 3.5)): hit(s, k, 'tom', b + t, .8, 7 - 3 * q)
        if i == 0 and bar >= 8: hit(s, k, 'crash', b, .9)
        if i == 0 and cho: s.note(boom, b, 2, 28, .9); sweep(s, k, b, b + 6, False, -7)
        # bass: driving eighths, octave on the fourth and eighth; sixteenth octaves at the end of a chorus bar
        for q in range(8):
            if sec == 'outro' and i >= 2: break
            if cho and q == 7: s.note(bass, b + 3.5, .2, lo + 24, .85); s.note(bass, b + 3.75, .2, lo + 12, .8)
            else: s.note(bass, b + q * .5, .4, lo + 12 + (12 if q % 4 == 3 else 0), .8 + .15 * (q % 2 == 0))
        if bar >= 4: [s.note(strings, b, 3.95, x, .5) for x in c + [root + 12]]
        if cho: [s.note(summer, b, 3.95, x, .55) for x in c]
        if not (lift and i < 2) and not (sec == 'outro' and i >= 2):
            cc = ch(root + (24 if sec in ('verse2', 'chorus2') else 12), kind)
            for q in range(16): s.note(arp, b + q * .25, .2, cc[[0, 1, 2, 1, 0, 2, 1, 2][q % 8]] + (12 if q % 8 == 6 else 0), .55 + .25 * (q % 4 == 0))
        if lift: [s.note(brass, b, 3.8, x, .75) for x in [root - 12] + c]
        if cho:
            for t, l in ((0, .9), (1.5, .4), (2.5, .9), (3.5, .4)): [s.note(brass, b + t, l, x, .78 + .1 * (t == 0)) for x in [root - 12] + c + [root + 12]]
        if sec == 'verse2':
            for t in (1.5, 3.5): [s.note(glass, b + t, .45, x + 12, .6) for x in c]
        if fill and sec.startswith('verse'): s.note(zap, b + 3, .4, 76, .7); s.note(zap, b + 3.5, .4, 83, .6)
    # the big snare: its reverb is cut short after every hit, the eighties way
    for t, _ in k['snare'][1:]:
        s.vol(t, 0, .01, 0, 0)
        for x in snares: s.vol(t, x - .02, x, -80, 0); s.vol(t, x + .55, x + .68, 0, -80)
    V = theme(VERSE, -5, 0); C = theme(CHORUS, -5, 0)
    phrase(s, bell, B('verse'), V, .78, .9); phrase(s, lead, B('chorus'), C, .88, .94); phrase(s, vl, B('verse2'), V, .78, .9); phrase(s, lead2, B('verse2') + 16, theme(VERSE[14:], -5, -1), .6, .9)
    phrase(s, lead, B('chorus2'), C, .9, .94); phrase(s, lead, B('chorus2') + 32, C, .95, .94); phrase(s, lead2, B('chorus2') + 32, theme(CHORUS, -5, -1), .75, .92); phrase(s, bell, B('chorus2') + 32, theme(CHORUS, -5, 1), .5, .8)
    s.note(lead, B('outro') + 8, 5, 76, .85)
    for st in (B('chorus'), B('chorus2'), B('chorus2') + 32):
        for off in (0, 8, 16): s.bend(lead, st + off - .02, st + off + .2, -1, 0)
        s.sendvol(lead, 45, st, st + 26, -9, -9); s.sendvol(lead, 45, st + 28, st + 31, -9, -2); s.sendvol(lead, 45, st + 31.5, st + 32, -2, -9)
    # ---- the knobs
    v, bu1, c1, v2, bu2, c2, ou = B('verse'), B('build'), B('chorus'), B('verse2'), B('build', 1), B('chorus2'), B('outro')
    c0 = s.val(arp, 'Cutoff'); s.wob(arp, 0, v, 'Cutoff', c0 * .3, c0 * 1.1, 4, 1.5); s.wob(arp, v, c1, 'Cutoff', c0 * .9, c0 * 1.4, 2, 1.7, 0, 'tri'); s.wob(arp, c1, v2, 'Cutoff', c0 * 1.6, c0 * 2.1, 4, 1.8); s.wob(arp, v2, c2, 'Cutoff', c0 * 1.1, c0 * 1.6, 1, 1.6, 0, 'down')
    s.wob(arp, c2, ou, 'Cutoff', c0 * 1.8, c0 * 2.4, 2, 1.7); s.ramp(arp, ou, ou + 8, 'Cutoff', c0 * 2.5, c0 * .25)
    c0 = s.val(bass, 'Cutoff'); s.wob(bass, 0, v, 'Cutoff', c0 * .6, c0, 8, 1.3); s.wob(bass, v, bu1, 'Cutoff', c0 * .9, c0 * 1.1, 4, 1.4); s.wob(bass, c1, v2, 'Cutoff', c0 * 1.3, c0 * 1.5, 2, 1.5); s.wob(bass, v2, bu2, 'Cutoff', c0 * .9, c0 * 1.1, 8, 1.5); s.wob(bass, c2, ou, 'Cutoff', c0 * 1.3, c0 * 1.7, 1, 1.5, 0, 'saw')
    c0 = s.val(brass, 'Cutoff')
    for st in (bu1, bu2): s.ramp(brass, st, st + 15.5, 'Cutoff', c0 * .15, c0 * 1.6); s.ramp(brass, st + 15.9, st + 16, 'Cutoff', c0 * 1.15, c0 * 1.15); s.vol(brass, st, st + 15, -7, 0); sweep(s, k, st + 8, st + 16, True, -3, 500, 9000); s.note(swell, st + 12, 4, 64, .85)
    s.wob(brass, c1, v2, 'Cutoff', c0 * .9, c0 * 1.3, 8, 1.4); s.wob(brass, c2, ou, 'Cutoff', c0 * 1.1, c0 * 1.4, 4, 1.5)
    c0 = s.val(strings, 'Cutoff'); s.ramp(strings, 16, 32, 'Cutoff', c0 * .4, c0 * .8); s.wob(strings, v, ou, 'Cutoff', c0 * .8, c0, 8, 1.6); c0 = s.val(summer, 'Cutoff'); s.wob(summer, c1, ou, 'Cutoff', c0 * .8, c0 * 1.1, 4, 1.5, .5)
    c0 = s.val(lead, 'Cutoff'); s.wob(lead, c1, c1 + 32, 'Cutoff', c0 * .7, c0 * 1.3, 4, 1.25); s.wob(lead, c2, c2 + 32, 'Cutoff', c0, c0 * 1.4, 4, 1.3); s.wob(lead, c2 + 32, ou, 'Cutoff', c0 * 1.3, c0 * 1.6, 2, 1.3)
    c0 = s.val(bell, 'Cutoff'); s.wob(bell, v, v + 32, 'Cutoff', c0 * .6, c0 * 1.1, 4, 1.4); c0 = s.val(vl, 'Cutoff'); s.wob(vl, v2, v2 + 32, 'Cutoff', c0 * .6, c0 * 1.2, 2, 1.4); s.lfo(vl, v2, v2 + 32, 'ChMix', .1, .5, 16)
    c0 = s.val(lead2, 'Cutoff'); s.wob(lead2, v2, ou, 'Cutoff', c0 * .8, c0 * 1.3, 3, 1.4)
    # ---- the whole mix: opens out of the intro, thins in the last bars of both lifts, dips going into the second verse; more echo and hall each time round
    s.lp(0, 16, 800, 20000); s.hp(bu1 + 8, bu1 + 16, 420); s.lp(v2 - 1, v2, 20000, 2000); s.lp(v2, v2 + 6, 2000, 20000); s.hp(bu2 + 8, bu2 + 16, 480); s.lp(ou, ou + 7.9, 20000, 1200); s.set(63, ou + 8, 'EHiCut', 20000)
    s.wet(arp, 45, [(0, -16), (v, -10), (c1, -10), (v2, -6), (c2, -9), (ou, -5)]); s.wet(bell, 50, [(v, -12), (v + 32, -7)]); s.wet(lead, 50, [(c1, -12), (c1 + 32, -8), (c2, -11), (ou, -6)]); s.wet(strings, 50, [(0, -8), (v, -11), (c1, -13), (v2, -9), (c2, -12)])
    pump(s, [strings, summer, 50], [bar * 4 + q for bar in range(4, pl.bars() - 2) for q in (0, 2)], .25, .6)
    end = pl.at('outro') * 4 + 8; hit(s, k, 'kick', end, .95); hit(s, k, 'crash', end, .9); s.note(bass, end, 2, 40, .9); [s.note(brass, end, 3.5, x, .85) for x in [40] + ch(52, 'm') + [64]]; [s.note(strings, end, 3.5, x, .5) for x in ch(52, 'm')]
    for t, role, key, seed in ((bass, 'bass', 40, 0), (strings, 'pad', 64, 0), (summer, 'pad', 64, 1), (brass, 'chord', 64, 0), (glass, 'chord', 64, 2), (arp, 'arp', 76, 0), (lead, 'lead', 76, 0), (lead2, 'lead', 64, 1), (bell, 'lead', 76, 2), (vl, 'lead', 76, 3)): alive(s, pl, t, role, key, seed)
    tops(s, k, pl); s.balance(); s.render('TapparSAW 1.6 - New Wave')

if __name__ == '__main__':
    what = sys.argv[2:] or ['demos'] + list(SONGS)
    if 'demos' in what:  # the reel in one file: every sound starts as the one before lets go, which rings out under it
        import numpy as np
        parts = demos(); at = 0; mix = np.zeros((0, 2), np.float32); starts = []
        for p, secs in parts:
            starts.append((p, at))
            w = wave.open('%s/%s.wav' % (OUT, p)); x = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).astype(np.float32).reshape(-1, 2) / 32768; w.close(); i = int(at * 48000)
            if len(mix) < i + len(x): mix = np.vstack([mix, np.zeros((i + len(x) - len(mix), 2), np.float32)])
            mix[i:i + len(x)] += x; at += secs
            if not os.environ.get('KEEP'): os.remove('%s/%s.wav' % (OUT, p))
        mix = mix[:int((at + 4) * 48000)]; fade = np.linspace(1, 0, 48000)[:, None]; mix[-48000:] *= fade; peak = np.abs(mix).max()
        # where a ringing tail meets the next sound's first hit the sum can pass -1 dBFS: a look-ahead limiter takes those few places down (4 ms ahead,
        # 80 ms back up) instead of turning the whole reel down for them (1.11)
        want = np.minimum(1, .891 / np.maximum(np.abs(mix).max(1), 1e-9)).astype(np.float32); gain = np.ones(len(mix), np.float32); most = 1.0
        for i in np.where(want < 1)[0]: gain[max(0, i - 192):i + 1] = np.minimum(gain[max(0, i - 192):i + 1], want[i])
        rel = math.exp(-1 / (.08 * 48000)); i = 0; low = np.where(gain < 1)[0]
        while len(low) and i < len(low):
            a = low[i]; g = 1.0; k = a
            while k < len(gain) and (gain[k] < 1 or g < .9999): g = min(gain[k], gain[k] + (g - gain[k]) * rel); gain[k] = g; most = min(most, g); k += 1
            i = np.searchsorted(low, k)
        c = np.cumsum(np.concatenate([np.ones(96, np.float32), gain]), dtype=np.float64); gain = ((c[96:] - c[:-96]) / 96).astype(np.float32)  # a 2 ms slope instead of a step
        mix *= gain[:, None]
        open('%s/TapparSAW 1.11 - Sound Demos - timings.txt' % OUT, 'w').write(''.join('%d:%04.1f  %s\n' % (a // 60, a % 60, p.split(' - ', 1)[1]) for p, a in starts))
        w = wave.open('%s/TapparSAW 1.11 - Sound Demos.wav' % OUT, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes((mix * 32767).astype(np.int16).tobytes()); w.close()
        print('%d sounds, %.0f s, peak before the limiter %.2f, the limiter took at most %.1f dB' % (len(parts), len(mix) / 48000, peak, -20 * math.log10(most)))
    for k in what:
        if k in SONGS: SONGS[k]()
    for f in sorted(os.listdir(OUT)):
        if f.endswith('.wav') and f.startswith('TapparSAW'): subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', '%s/%s' % (OUT, f), '-codec:a', 'libmp3lame', '-b:a', '256k', '%s/%s' % (OUT, f[:-4] + '.mp3')], check=True)
    print('\n'.join(sorted(os.listdir(OUT))))
