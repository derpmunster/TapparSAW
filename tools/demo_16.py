#!/usr/bin/env python3
"""The 1.6 demo reel, a showcase: thirteen sound demos where one preset plays alone while its knobs move (cutoff, Morph,
envelopes, effects), and four produced songs (progressive trance, jungle, chillout, new wave) with builds, breakdowns,
side-chain pumping, risers, fills and effect rides. Every sound is TapparSAW, the drums too (built here from Init: no samples,
no recorded breaks), and every effect on a track is the synth's own. tools/render_16.cpp plays the song files and masters them.
Usage: python3 tools/demo_16.py [folder] [what ...]   what: demos trance jungle chill newwave (default all). Needs ffmpeg for the MP3s.
STEMS=folder also writes every track, for dev/bench/mix16.py. Kept as a record."""
import math, os, re, subprocess, sys, wave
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
    def bend(s, t, b0, b1, v0, v1): s.lines.append('ramp %d %.4f %.4f -1 %g %g 0' % (t, b0, b1, v0, v1))
    def wheel(s, t, b0, b1, v0, v1): s.lines.append('ramp %d %.4f %.4f -2 %g %g 0' % (t, b0, b1, v0, v1))
    def vol(s, t, b0, b1, d0, d1): s.lines.append('vol %d %.4f %.4f %g %g' % (t, b0, b1, d0, d1))
    def duck(s, t, beat, depth=.7, length=.9): s.lines.append('duck %d %.4f %g %g' % (t, beat, depth, length))
    def render(s, name):
        f = '/tmp/%s.txt' % name; open(f, 'w').write('song %g %g %g\n' % (s.bpm, s.bars * 4, s.lufs) + '\n'.join(s.lines) + '\n')
        stems = os.environ.get('STEMS')
        if stems: os.makedirs('%s/%s' % (stems, name), exist_ok=True); open('%s/%s/tracks.txt' % (stems, name), 'w').write('%g\n' % s.bpm + '\n'.join('%d %s' % (i, s.names[i] if s.names[i] != 'Init' else s.sets[i].get('_', 'Init')) for i in range(s.n)))
        subprocess.run(['/tmp/render_16', f, '%s/%s.wav' % (OUT, name)] + (['%s/%s' % (stems, name)] if stems else []), check=True)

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
    def demo(name, bpm, bars, build, **set):
        s = Song(bpm, bars, -15); t = s.track(name, 0, 0, **set); build(s, t); f = 'demo %02d - %s' % (len(parts) + 1, name); s.render(f); parts.append(f)
    AM = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M')]

    def supersaw(s, t):  # a closed filter opens over a syncopated chord figure; the saws spread; the last chord rings and closes
        prog = [(57, 'madd9'), (53, 'add9'), (48, 'add9'), (55, 'sus'), (57, 'madd9'), (53, 'add9'), (60, 'add9'), (55, 'M')]
        for bar, (root, kind) in enumerate(prog):
            ns = [root - 12] + ch(root, kind) + [root + 12 + (7 if bar % 2 else 3 if kind[0] == 'm' else 4)]
            for b, l in ((0, .7), (.75, .7), (1.5, .45), (2, .7), (2.75, .7), (3.5, .45)): [s.note(t, bar * 4 + b, l, n, .7 + .15 * (b in (0, 2))) for n in ns]
        [s.note(t, 32, 7, n, .9) for n in [45] + ch(57, 'madd9') + [76]]
        s.ramp(t, 0, 28, 'Cutoff', 220, 6000); s.ramp(t, 0, 28, 'O1Detune', .12, .42); s.ramp(t, 0, 24, 'Reso', .3, .08); s.ramp(t, 28, 32, 'Cutoff', 6000, 12000)
        s.ramp(t, 32, 39, 'Cutoff', 12000, 300); s.ramp(t, 28, 34, 'RvMix', .18, .4)
    demo('Arctic Supersaw', 128, 10, supersaw)

    def pluck(s, t):  # a tight dark pluck grows long and bright, then the echoes take over
        for bar in range(8):
            root, kind = AM[bar % 4]; c = ch(root + 12, kind); line = [c[0], c[2], c[1] + 12, c[2], c[0] + 12, c[2], c[1] + 12, c[2], c[0], c[2], c[2] + 12, c[2], c[0] + 12, c[2], c[1] + 12, c[0] + 12]
            for q in range(16): s.note(t, bar * 4 + q * .25, .2, line[q] + (12 if bar >= 4 and q % 8 == 2 else 0), .6 + .3 * (q % 4 == 0) + .1 * (q % 4 == 2))
        s.note(t, 32, .5, 69, .9); s.note(t, 32, .5, 81, .9)
        s.ramp(t, 0, 24, 'Cutoff', 280, 3600); s.ramp(t, 0, 24, 'FDec', 90, 520); s.ramp(t, 0, 24, 'ADec', 140, 900); s.ramp(t, 8, 28, 'FEnv', .3, .7); s.ramp(t, 24, 32, 'Cutoff', 3600, 900)
        s.ramp(t, 0, 4, 'DlMix', .05, .05); s.ramp(t, 16, 32, 'DlMix', .05, .45); s.ramp(t, 24, 32, 'DlFeed', .42, .65); s.ramp(t, 0, 28, 'RvMix', .12, .4)
    demo('Sky Pluck', 134, 10, pluck)

    def acid(s, t):  # the classic: slides and accents while cutoff, resonance, envelope and distortion climb
        A = [(45, 0, 0), (45, 0, 0), (57, 1, 0), (45, 0, 1), (48, 0, 0), (45, 1, 0), (57, 0, 1), (55, 0, 0), (45, 0, 0), (60, 1, 1), (57, 0, 0), (45, 0, 0), (52, 1, 0), (45, 0, 1), (55, 0, 0), (56, 1, 1)]
        B = [(45, 1, 0), (57, 0, 1), (57, 0, 0), (45, 0, 0), (50, 1, 1), (48, 0, 0), (45, 0, 0), (60, 1, 0), (45, 0, 1), (57, 0, 0), (55, 1, 0), (45, 0, 0), (64, 1, 1), (60, 0, 1), (57, 0, 0), (55, 1, 0)]
        for bar in range(8):
            for q, (key, acc, slide) in enumerate(B if bar % 4 == 3 else A): s.note(t, bar * 4 + q * .25, .3 if slide else .14, key, .95 if acc else .55)
        s.note(t, 32, 2, 45, 1)
        s.ramp(t, 0, 28, 'Cutoff', 220, 4500); s.lfo(t, 0, 32, 'FEnv', .25, .7, 8); s.ramp(t, 0, 28, 'Reso', .7, .9); s.ramp(t, 8, 30, 'DistMix', .3, .85); s.ramp(t, 16, 32, 'FDec', 230, 420)
        s.ramp(t, 28, 32, 'Cutoff', 4500, 500); s.ramp(t, 32, 34, 'Cutoff', 500, 3000); s.ramp(t, 24, 32, 'DlMix', .14, .4)
    demo('Acid Wire', 128, 9, acid)

    def mouth(s, t):  # a talking drum and bass riff: Morph tone and amount make the vowels, the cutoff bites on the off beats
        riff = [(41, 0, 1.5), (41, 1.5, .5), (44, 2, 1), (39, 3, 1), (41, 4, 1), (53, 5, .5), (41, 5.5, .5), (36, 6, 1), (39, 7, 1)]
        for rep in range(4):
            for key, b, l in riff: s.note(t, rep * 8 + b, l * .96, key, .9)
        tones = [-7, 5, -3, 7, 0, 9, -5, 3]
        for i in range(32): s.ramp(t, i, i + .7, 'MShift', tones[i % 8], tones[(i + 3) % 8], 2)
        s.ramp(t, 0, 24, 'MAmount', .3, .95); s.lfo(t, 0, 16, 'Cutoff', 350, 1500, 1, .5); s.lfo(t, 16, 24, 'Cutoff', 400, 2400, .5, .5); s.lfo(t, 24, 32, 'Cutoff', 400, 3200, 1 / 3, .5)
        s.note(t, 32, 3, 41, 1); s.ramp(t, 32, 35, 'Cutoff', 3000, 200); s.ramp(t, 32, 35, 'MShift', 9, -9)
    demo('Mouth Bass', 174, 10, mouth, L2Amt=0, SubLevel=.85)

    def wobble(s, t):  # one bass, the wobble drawn on the cutoff at changing speeds while Morph adds the growl
        keys = [38, 38, 41, 36, 38, 38, 43, 45]; rates = [1, .5, 1 / 3, .25, 1, .5, .25, 1 / 6]
        for bar in range(8):
            s.note(t, bar * 4, 3.9, keys[bar], .9); half = 2 if bar % 4 == 3 else 4
            s.lfo(t, bar * 4, bar * 4 + half, 'Cutoff', 140, 1400 + 250 * bar, rates[bar], .5)
            if half == 2: s.lfo(t, bar * 4 + 2, bar * 4 + 4, 'Cutoff', 140, 3200, rates[bar] / 2 if bar == 3 else .125, .5)
        s.ramp(t, 0, 28, 'MAmount', .15, .9); s.ramp(t, 16, 32, 'MShift', 0, 7); s.ramp(t, 0, 32, 'DistMix', .25, .6)
        s.note(t, 32, 4, 38, 1); s.ramp(t, 32, 36, 'Cutoff', 2600, 120); s.ramp(t, 32, 36, 'MShift', 7, -12)
    demo('Halftime Wobble', 140, 10, wobble, L2Amt=0)

    def dusk(s, t):  # a pad that starts as plain warm saws and turns organic: Morph fades in and speeds up, the filter breathes
        for i, (root, kind) in enumerate([(50, 'M9'), (47, 'm9'), (43, 'M9'), (45, 'sus'), (50, 'M9')]):
            [s.note(t, i * 4, 4.4, n, .7) for n in [root - 12] + ch(root, kind)[1:] + ([root + 16] if i in (2, 4) else [])]
        s.ramp(t, 0, 2, 'MAmount', 0, 0); s.ramp(t, 2, 12, 'MAmount', 0, .95, 2); s.ramp(t, 0, 16, 'MSpeed', .15, 1.2); s.ramp(t, 0, 10, 'Cutoff', 380, 2600); s.ramp(t, 10, 16, 'Cutoff', 2600, 900)
        s.ramp(t, 16, 21, 'Cutoff', 900, 4500); s.ramp(t, 16, 20, 'MShift', 0, 5, 2); s.ramp(t, 8, 16, 'MBody', .4, 1)
    demo('Dusk', 66, 6, dusk)

    def vowel(s, t):  # chord stabs that speak: Morph tone jumps per stab, the filter opens through the phrase
        prog = [(50, 'm7'), (50, 'm7'), (46, 'M7'), (48, '7'), (50, 'm7'), (53, 'M7'), (46, 'M7'), (45, '7')]; tones = [-6, 4, -2, 8, 0, 6, -8, 3]; i = 0
        for bar, (root, kind) in enumerate(prog):
            for b, l in ((0, .4), (.75, .2), (1.5, .9), (2.75, .2), (3.25, .6)):
                [s.note(t, bar * 4 + b, l, n, .85) for n in [root - 12] + ch(root + 12, kind)]; s.ramp(t, bar * 4 + b - .05, bar * 4 + b + l, 'MShift', tones[i % 8], tones[(i + 1) % 8], 2); i += 1
        s.ramp(t, 0, 28, 'Cutoff', 600, 3800); s.ramp(t, 0, 24, 'MAmount', .35, 1); s.ramp(t, 0, 32, 'Reso', .3, .55)
        [s.note(t, 32, 3, n, .9) for n in [38] + ch(62, 'm9')]; s.ramp(t, 32, 35, 'MShift', -9, 9); s.ramp(t, 32, 35, 'Cutoff', 3800, 700)
    demo('Vowel Machine', 108, 9, vowel)

    def lead(s, t):  # an anthem line: scoops on the pitch wheel, the filter opens, the last note is thrown into the delay
        mel = [(69, 1.5), (72, .5), (76, 1), (74, .5), (72, .5), (76, 1.5), (79, .5), (77, 1), (76, 1), (72, 1.5), (74, .5), (76, 1), (72, 1), (71, 2), (None, 2),
               (69, 1.5), (72, .5), (76, 1), (79, .5), (81, .5), (84, 1.5), (83, .5), (81, 1), (79, 1), (81, 1.5), (79, .5), (76, 1), (79, 1), (81, 3.5)]
        phrase(s, t, 0, mel, .85, .97)
        for b in (0, 4, 16, 20, 28): s.bend(t, b - .02, b + .3, -1, 0)
        s.ramp(t, 0, 16, 'Cutoff', 1300, 5200); s.ramp(t, 16, 28, 'Cutoff', 5200, 11000); s.ramp(t, 16, 28, 'O1Detune', .32, .45); s.ramp(t, 0, 2, 'DlMix', .12, .12); s.ramp(t, 26, 30, 'DlMix', .12, .6); s.ramp(t, 26, 30, 'DlFeed', .45, .72)
        s.ramp(t, 29, 31.5, 'Cutoff', 11000, 2000); s.bend(t, 30.5, 31.5, 0, -1); s.bend(t, 33, 33.1, 0, 0)
    demo('Classic Trance', 138, 10, lead)

    def glass(s, t):  # from a soft tone to struck glass: Morph strike, body and amount rise through the melody
        mel = [(76, .5), (79, .5), (83, 1), (81, .5), (79, .5), (76, 1), (74, .5), (76, .5), (79, 1), (83, .5), (86, .5), (88, 1), (86, .5), (83, .5), (79, 1), (81, 1), (79, .5), (76, .5), (74, 1),
               (76, .5), (79, .5), (83, .5), (88, .5), (91, 1), (90, .5), (86, .5), (88, 1), (83, 1), (86, .5), (83, .5), (81, .5), (79, .5), (83, 1), (76, 1)]
        e = phrase(s, t, 0, mel, .8, .9); low = [40, 36, 43, 38, 40, 36, 43, 38]
        for bar in range(7): s.note(t, bar * 4, 3.5, low[bar] + 12, .6)
        [s.note(t, e + i * .12, 4, n, .7 + .04 * i) for i, n in enumerate([52, 59, 64, 67, 71, 76, 83, 88])]
        s.ramp(t, 0, 20, 'MStrike', .05, 1); s.ramp(t, 0, 24, 'MAmount', .05, .9); s.ramp(t, 4, 24, 'MBody', .2, 1); s.ramp(t, 0, 24, 'Cutoff', 700, 4200); s.ramp(t, 20, 30, 'MGrain', .35, .8); s.ramp(t, 16, 30, 'DlMix', .22, .4)
    demo('Glass Sky', 104, 9, glass)

    def kalimba(s, t):  # a synth pluck becomes a real kalimba as Morph comes in, then drifts up in tone
        pat = [62, 69, 74, 78, 69, 74, 81, 78, 62, 69, 76, 78, 69, 73, 78, 74]; roots = [0, 0, -3, -3, -7, -7, -5, -5]
        for bar in range(8):
            for q in range(16):
                if not (bar % 2 and q in (11, 15)): s.note(t, bar * 4 + q * .25 + (.03 if q % 2 else 0), .4, pat[(q * (3 if bar % 4 == 3 else 1)) % 16] + (roots[bar] if q % 4 == 0 else 0) - (12 if q % 8 == 0 else 0), .55 + .3 * (q % 4 == 0) + .15 * (q % 8 == 6))
        [s.note(t, 32 + i * .1, 3, n, .8) for i, n in enumerate([50, 62, 69, 74, 78, 81])]
        s.ramp(t, 0, 4, 'MAmount', 0, 0); s.ramp(t, 4, 20, 'MAmount', 0, 1); s.ramp(t, 0, 20, 'MStrike', .2, 1); s.ramp(t, 16, 28, 'MGrain', .35, .9); s.ramp(t, 0, 24, 'Cutoff', 1200, 6000); s.ramp(t, 24, 32, 'MShift', 0, 7, 2); s.ramp(t, 32, 33, 'MShift', 7, 0); s.ramp(t, 8, 30, 'RvMix', .15, .4)
    demo('Real Kalimba', 100, 9, kalimba)

    def arp(s, t):  # held chords, the sequencer runs: the filter sweeps up and down, the gate opens, resonance sings
        prog = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M'), (57, 'm'), (53, 'M'), (60, 'M'), (55, 'M')]
        for i, (root, kind) in enumerate(prog): [s.note(t, i * 4, 3.95, n, .8) for n in ch(root, kind) + ([root + 12] if i >= 4 else [])]
        c = s.val(t, 'Cutoff'); s.ramp(t, 0, 14, 'Cutoff', c * .18, c * 2.2); s.ramp(t, 14, 16, 'Cutoff', c * 2.2, c * .4); s.ramp(t, 16, 30, 'Cutoff', c * .4, c * 3.5); s.lfo(t, 16, 32, 'Reso', .15, .5, 4)
        s.ramp(t, 0, 28, 'SeqGate', .25, .95); s.ramp(t, 16, 32, 'DlMix', s.val(t, 'DlMix'), .45); s.ramp(t, 30, 32, 'Cutoff', c * 3.5, c * .3)
        [s.note(t, 32, .25, n, .9) for n in ch(57, 'm')]
    demo('Endless Arp', 136, 9, arp)

    def strings(s, t):  # cinematic strings: Morph makes the bow, the filter and Morph swell with every chord
        prog = [(50, 'm'), (46, 'M'), (53, 'M'), (48, 'M'), (50, 'm')]
        for i, (root, kind) in enumerate(prog):
            [s.note(t, i * 4, 4.2 if i < 4 else 6, n, .75) for n in [root - 12, root] + ch(root + 12, kind) + [root + 24 + (7 if i % 2 == 0 else 4)]]
            if i < 4: s.ramp(t, i * 4, i * 4 + 2.5, 'Cutoff', 900 + 500 * i, 5000 + 2500 * i, 2); s.ramp(t, i * 4 + 2.5, i * 4 + 4, 'Cutoff', 5000 + 2500 * i, 1400 + 500 * i, 2)
        s.ramp(t, 0, 16, 'MAmount', .1, 1); s.ramp(t, 0, 16, 'MSpeed', .2, .9); s.ramp(t, 16, 21, 'Cutoff', 2500, 14000); s.ramp(t, 16, 22, 'MShift', 0, 4, 2)
    demo('Living Strings', 72, 7, strings)

    def brass(s, t):  # eighties stabs: the filter envelope digs deeper every phrase, then one big held chord opens up
        prog = [(52, 'm'), (48, 'M'), (55, 'M'), (50, 'sus'), (52, 'm'), (48, 'M'), (55, 'M'), (59, 'M')]
        for bar, (root, kind) in enumerate(prog):
            for b, l in ((0, .9), (1.5, .4), (2, .25), (2.5, .9), (3.5, .4)): [s.note(t, bar * 4 + b, l, n, .8 + .1 * (b == 0)) for n in [root - 12] + ch(root + 12, kind)]
        [s.note(t, 32, 5, n, .95) for n in [40, 52] + ch(64, 'm') + [76]]
        c = s.val(t, 'Cutoff'); s.ramp(t, 0, 16, 'Cutoff', c * .25, c * .8); s.ramp(t, 16, 30, 'Cutoff', c * .8, c * 1.8); s.ramp(t, 0, 28, 'FEnv', .2, .8); s.ramp(t, 0, 28, 'FDec', 120, 420)
        s.ramp(t, 32, 33, 'Cutoff', c * .2, c * .2); s.ramp(t, 33, 36.5, 'Cutoff', c * .2, c * 2.5, 2); s.ramp(t, 16, 34, 'ChMix', s.val(t, 'ChMix'), .6)
    demo('Polysynth Brass', 118, 10, brass)
    return parts

SONGS = {}
# ============================================================== the drum kit and the mix helpers
DRY = dict(RvMix=0, DlMix=0, ChMix=0, PhMix=0, DistMix=0, CMix=0, Drift=0, VelFilter=0, FKey=0, Glide=0, SubLevel=0, O1Level=0, O2Level=0, O3Level=0, NoiseLevel=0, AAtt=0, ASus=0, FEnv=0)
KEYS = {'kick': 33, 'snare': 50, 'clap': 60, 'hat': 60, 'ohat': 60, 'shaker': 60, 'rim': 72, 'tom': 45, 'crash': 60, 'ride': 60, 'ghost': 52}
def kit(s, db=0, kick_dec=380, snare_verb=.18, snare_dec=170, **mix):  # mix: extra dB for single drums, such as clap=6
    k = {}; at = lambda what, x: db + x + mix.get(what, 0)
    def tr(what, d, pan, **set): k[what] = s.track('Init', at(what, d), pan, **{**DRY, **set}); s.sets[k[what]]['_'] = what
    tr('kick', 1, 0, O2Wave=3, O2Level=1, O2Oct=2, FType=1, Cutoff=4000, Reso=0, PEnv=24, FAtt=0, FDec=38, FSus=0, ADec=kick_dec, ARel=60, DistMix=.35, DistDrive=.35, DistType=0, BassMono=1)
    tr('snare', -2, .05, O2Wave=2, O2Level=.5, O2Oct=2, NoiseLevel=1, FType=1, Cutoff=7000, Reso=0, PEnv=12, FAtt=0, FDec=25, FSus=0, ADec=snare_dec, ARel=120, RvMix=snare_verb, RvDecay=1.2, HiPass=150, DistMix=.25, DistDrive=.3)
    tr('ghost', -9, -.1, O2Wave=2, O2Level=.4, O2Oct=2, NoiseLevel=1, FType=1, Cutoff=4500, Reso=0, PEnv=7, FAtt=0, FDec=20, FSus=0, ADec=90, ARel=60, RvMix=.1, RvDecay=.8, HiPass=200)
    tr('clap', -3, -.05, NoiseLevel=1, FType=9, Cutoff=1300, Reso=.25, ADec=140, ARel=140, RvMix=.25, RvDecay=1.6, HiPass=300)
    tr('hat', -9, .25, NoiseLevel=1, FType=3, Cutoff=8000, Reso=.1, ADec=45, ARel=40, HiPass=2000)
    tr('ohat', -11, .2, NoiseLevel=1, FType=3, Cutoff=7500, Reso=.1, ADec=260, ARel=200, HiPass=2000)
    tr('shaker', -14, -.3, NoiseLevel=1, FType=3, Cutoff=5500, Reso=0, AAtt=8, ADec=70, ARel=60, HiPass=1500)
    tr('rim', -6, -.1, O2Wave=3, O2Level=.6, O2Oct=3, NoiseLevel=.5, FType=9, Cutoff=2500, Reso=.4, ADec=45, ARel=60, RvMix=.15, RvDecay=1)
    tr('tom', -2, -.2, O2Wave=3, O2Level=1, O2Oct=2, FType=1, Cutoff=3000, PEnv=12, FAtt=0, FDec=60, FSus=0, ADec=320, ARel=120, RvMix=.2)
    tr('crash', -9, -.15, NoiseLevel=1, FType=3, Cutoff=4500, Reso=.05, ADec=1800, ARel=1800, RvMix=.35, RvDecay=3, RvSize=.8, HiPass=1500, PhMix=.3, PhRate=.3)
    tr('ride', -13, .35, NoiseLevel=1, FType=9, Cutoff=9500, Reso=.45, ADec=240, ARel=200, HiPass=4000, O2Wave=1, O2Oct=4, O2Level=.15)
    tr('sweep', -8, 0, NoiseLevel=1, FType=9, Cutoff=800, Reso=.35, ASus=1, AAtt=30, ARel=300, RvMix=.3, RvDecay=2.5, HiPass=200, PhMix=.4, PhRate=.2, O1Width=1)
    return k
def hit(s, k, what, beat, vel=.8, key=None): s.note(k[what], beat, .3 if what in ('ohat', 'tom', 'crash') else .1, key or KEYS[what], vel)
def clap(s, k, beat, vel=.8):  # three quick hands, then the body
    for i, d in enumerate((-.045, -.022, 0)): hit(s, k, 'clap', beat + d, vel * (.55, .7, 1)[i])
def sweep(s, k, b0, b1, up=True, db=0, lo=500, hi=9000):  # filtered noise rising into a point, or falling away from it
    t = k['sweep']; s.note(t, b0, b1 - b0, 60, .9)
    if up: s.ramp(t, b0, b1, 'Cutoff', lo, hi); s.vol(t, b0, b1, db - 26, db); s.vol(t, b1, b1 + .05, db, -80)
    else: s.ramp(t, b0, b1, 'Cutoff', hi, lo); s.vol(t, b0 - .01, b0, db, db); s.vol(t, b0, b1, db, db - 30)
def roll(s, k, b0, b1, what='snare', key0=50, key1=57, v0=.3, v1=1):  # a roll that doubles its speed and climbs
    b = b0
    while b < b1 - 1e-6:
        u = (b - b0) / (b1 - b0); step = .5 if u < .5 else .25 if u < .8 else .125; hit(s, k, what, b, v0 + (v1 - v0) * u, round(key0 + (key1 - key0) * u)); b += step
def pump(s, tracks, beats, depth=.7, length=.9):
    for t in tracks:
        for b in beats: s.duck(t, b, depth, length)
def song(f): SONGS[f.__name__] = f; return f

# ============================================================== 1. progressive trance, 132 BPM, A minor
# intro 8, groove 8, breakdown 16 (pad, pluck theme, the supersaw opening under a riser and a roll), climax 16, outro 8
@song
def trance():
    s = Song(132, 57, -11); k = kit(s, -1, 300, kick=0, snare=4, clap=17, hat=15, ohat=12, ride=13, crash=8)
    bass = s.track('Night Drive', -9); sub = s.track('Pure Sub', -10); pad = s.track('Sunrise Trance', -10); saw = s.track('Arctic Supersaw', -8.5); arp = s.track('Endless Arp', -9, .25)
    pl = s.track('Sky Pluck', -8, -.15); bell = s.track('Glass Sky', -9, .3); lead = s.track('Classic Trance', -6.5); lead2 = s.track('Stadium Lead', -10, .1); acid = s.track('Acid Soft', -12, -.3)
    rise = s.track('White Lift', -9); rise2 = s.track('Saw Ascent', -13); boom = s.track('Cinema Impact', -5); down = s.track('Down Shifter', -11); wind = s.track('Night Wind', -11)
    main = [(57, 'm', 33), (53, 'M', 29), (48, 'M', 36), (55, 'M', 31)]; brk = [(53, 'M', 29), (55, 'M', 31), (57, 'm', 33), (52, 'm', 28), (53, 'M', 29), (55, 'M', 31), (57, 'm', 33), (52, 'M', 28)]
    def chord(bar): return brk[(bar - 16) // 2] if 16 <= bar < 32 else main[(bar // 2) % 4]
    kicks = []
    for bar in range(56):
        b = bar * 4; root, kind, low = chord(bar); intro, groove, down1, down2, peak, outro = bar < 8, 8 <= bar < 16, 16 <= bar < 24, 24 <= bar < 32, 32 <= bar < 48, bar >= 48
        last = bar in (15, 31, 39, 47)  # the bar before a new section: a fill
        # drums
        if not (down1 or down2) and not (bar == 15 and False):
            for q in range(4):
                if bar == 15 and q == 3: continue
                hit(s, k, 'kick', b + q, .95); kicks.append(b + q)
        if (bar >= 4 and not down1 and not down2) and not (outro and bar >= 54):
            for q in range(4): hit(s, k, 'ohat', b + q + .5, .7 if not intro else .55)
        if groove or peak or (outro and bar < 52):
            for q in range(16):
                if q % 4: hit(s, k, 'hat', b + q * .25, (.3, .5, .38)[q % 4 - 1] + (.08 if peak else 0))
            clap(s, k, b + 1, .8); clap(s, k, b + 3, .8)
            if peak: hit(s, k, 'snare', b + 1, .55); hit(s, k, 'snare', b + 3, .55)
        if peak:
            for q in range(8): hit(s, k, 'ride', b + q * .5, .55 + .25 * (q % 2 == 0))
            for q in (3, 6, 11, 14): hit(s, k, 'shaker', b + q * .25, .5)
        if last and bar != 31:
            for i, q in enumerate((2.5, 3, 3.25, 3.5, 3.75)): hit(s, k, 'snare', b + q, .5 + .1 * i, 50 + i)
            sweep(s, k, b, b + 4, True, -4)
        if bar in (8, 32, 40, 48): hit(s, k, 'crash', b, .9)
        if bar in (8, 16, 32, 40, 48): sweep(s, k, b, b + 6, False, -6)
        # bass: three sixteenths after every kick, an octave jump at the end of the bar; long subs in the breakdown
        if not (down1 or down2):
            for q in range(4):
                if bar == 15 and q == 3: continue
                for x in (.25, .5, .75): s.note(bass, b + q + x, .2, low + 12 + (12 if (x == .5 and q == 3) or (peak and x == .75 and q == 1) else 0), .8 if x == .5 else .68)
        elif bar % 2 == 0 and bar >= 18: s.note(sub, b, 7.8, low + 12 if low < 31 else low, .7)
        # pad: all the way through, sits back in the climax
        if bar % 2 == 0 and bar >= 4: [s.note(pad, b, 7.95, n, .6) for n in [root - 12] + ch(root, kind)]
        # the arp runs under the intro, the groove and the climax
        if bar % 2 == 0 and (bar < 16 or peak or (outro and bar < 54)): [s.note(arp, b, 7.9, n, .8) for n in ch(root, kind)]
        # pluck: a sixteenth figure in the groove and the climax
        if groove or peak or (outro and bar < 52):
            c = ch(root + 12, kind); line = [c[0], c[2], c[1] + 12, c[2], c[0] + 12, c[2], c[1] + 12, c[2], c[0], c[2], c[2] + 12, c[2], c[0] + 12, c[1] + 12, c[2], c[0] + 12]
            for q in range(16): s.note(pl, b + q * .25, .2, line[q], .55 + .3 * (q % 4 == 0) + .1 * (q % 4 == 2))
        # supersaw chords: from the second half of the breakdown
        if bar % 2 == 0 and (down2 or peak): [s.note(saw, b, 7.9 if bar != 30 else 7, n, .8) for n in [root - 12] + ch(root, kind) + [root + 12, root + 12 + ch(0, kind)[1]]]
        if outro and bar % 2 == 0 and bar < 54: [s.note(saw, b, 7.9, n, .7) for n in [root - 12] + ch(root, kind) + [root + 12]]
        # acid figure in the second half of the climax
        if 40 <= bar < 48:
            for q, n in enumerate([0, 12, 0, 0, 12, 0, 7, 0, 0, 12, 0, 3, 12, 0, 7, 12]): s.note(acid, b + q * .25, .15, low + 24 + n + (1 if n == 3 and kind == 'M' else 0), .5 + .4 * (q % 3 == 0))
    # the theme. In the breakdown the pluck and bells play it slowly; in the climax the lead takes it
    theme = [(76, 1.5), (74, .5), (72, 1), (76, 1), (81, 1.5), (79, .5), (76, 2), (77, 1.5), (76, .5), (72, 1), (77, 1), (81, 1.5), (79, .5), (77, 1), (76, 1),
             (79, 1.5), (76, .5), (72, 1), (79, 1), (84, 1.5), (83, .5), (79, 2), (74, 1.5), (79, .5), (83, 1), (86, 1), (83, 1.5), (81, .5), (79, 1), (83, 1)]
    theme2 = theme[:22] + [(86, 1.5), (83, .5), (79, 1), (83, 1), (88, 1.5), (86, .5), (83, 1), (81, 1)]
    slow = [(72, 3), (76, 1), (81, 3), (79, 1), (74, 3), (79, 1), (83, 2), (86, 2), (84, 3), (83, 1), (81, 2), (76, 2), (79, 3), (76, 1), (71, 4),
            (72, 3), (76, 1), (81, 3), (84, 1), (86, 3), (83, 1), (79, 2), (83, 2), (84, 3), (88, 1), (86, 2), (84, 2), (83, 4), (80, 2), (83, 1), (88, 1)]
    phrase(s, pl, 16 * 4, slow, .8, .5); phrase(s, bell, 16 * 4, [(n + 12 if n and n < 80 else n, l) for n, l in slow], .7, .9)
    phrase(s, lead, 32 * 4, theme, .85, .96); phrase(s, lead, 40 * 4, theme2, .9, .96); s.note(lead, 48 * 4, 3.5, 81, .9)
    phrase(s, lead2, 40 * 4, [(n - 12, l) for n, l in theme2], .7, .9)
    for b in (128, 144, 160, 176): s.bend(lead, b - .02, b + .25, -1, 0)
    # ---- the rides
    c = s.val(bass, 'Cutoff'); s.ramp(bass, 0, 32, 'Cutoff', c * .35, c); s.ramp(bass, 60, 64, 'Cutoff', c, c * .4); s.ramp(bass, 128, 129, 'Cutoff', c * 1.3, c * 1.3)
    c = s.val(arp, 'Cutoff'); s.ramp(arp, 0, 32, 'Cutoff', c * .15, c * .9); s.ramp(arp, 32, 60, 'Cutoff', c * .9, c * 2); s.ramp(arp, 60, 64, 'Cutoff', c * 2, c * .2); s.ramp(arp, 128, 192, 'Cutoff', c, c * 2.5); s.ramp(arp, 192, 216, 'Cutoff', c * 2.5, c * .2)
    c = s.val(pl, 'Cutoff'); s.ramp(pl, 32, 60, 'Cutoff', c * .4, c * 2.2); s.ramp(pl, 32, 60, 'FDec', 120, 380); s.ramp(pl, 64, 65, 'Cutoff', c * 1.5, c * 1.5); s.ramp(pl, 64, 65, 'FDec', 420, 420); s.ramp(pl, 64, 65, 'ADec', 900, 900)
    s.ramp(pl, 64, 65, 'DlMix', .4, .4); s.ramp(pl, 64, 65, 'RvMix', .45, .45); s.ramp(pl, 127, 128, 'DlMix', .22, .22); s.ramp(pl, 127, 128, 'RvMix', .25, .25); s.ramp(pl, 127, 128, 'FDec', 264, 264); s.ramp(pl, 127, 128, 'ADec', 480, 480)
    s.ramp(pl, 128, 160, 'Cutoff', c * .8, c * 2.2); s.lfo(pl, 160, 192, 'Cutoff', c * 1.2, c * 3, 16, .25); s.ramp(pl, 192, 208, 'Cutoff', c * 2, c * .3)
    c = s.val(pad, 'Cutoff'); s.ramp(pad, 16, 64, 'Cutoff', c * .3, c); s.ramp(pad, 64, 96, 'Cutoff', c * .35, c * 1.6); s.ramp(pad, 192, 224, 'Cutoff', c, c * .3)
    s.ramp(saw, 96, 97, 'Cutoff', 180, 180); s.ramp(saw, 97, 126, 'Cutoff', 180, 7000); s.ramp(saw, 96, 126, 'O1Detune', .15, .38); s.ramp(saw, 126, 128, 'Cutoff', 7000, 9500)
    s.lfo(saw, 160, 192, 'Cutoff', 4500, 11000, 8, .5); s.ramp(saw, 192, 216, 'Cutoff', 7600, 250); s.ramp(saw, 96, 128, 'RvMix', .35, .2)
    c = s.val(lead, 'Cutoff'); s.ramp(lead, 128, 144, 'Cutoff', c * .6, c * 1.3); s.ramp(lead, 160, 190, 'Cutoff', c * 1.3, c * 2); s.ramp(lead, 188, 193, 'DlMix', .3, .65); s.ramp(lead, 188, 193, 'DlFeed', .45, .7)
    s.lfo(acid, 160, 192, 'Cutoff', 500, 3500, 16, 0); s.ramp(acid, 160, 192, 'Reso', .5, .8)
    s.vol(pad, 0, 1, 0, 0); s.vol(pad, 128, 129, 0, -3); s.vol(pad, 192, 196, -3, 0); s.vol(bell, 64, 65, 0, 0)
    s.vol(arp, 0, 1, 0, 0); s.vol(arp, 128, 129, -3, -3); s.vol(saw, 96, 97, -6, -6); s.vol(saw, 97, 126, -6, 0); s.vol(saw, 192, 216, -1, -8)
    # the breakdown's riser and roll, the stop before the drop
    s.note(rise, 104, 23.5, 60, .8); s.vol(rise, 104, 127.4, -10, 0); s.vol(rise, 127.4, 127.5, 0, -80); s.note(rise2, 112, 15.4, 57, .8); s.vol(rise2, 112, 127.4, -8, 0); s.vol(rise2, 127.4, 127.5, 0, -80)
    roll(s, k, 112, 127); sweep(s, k, 112, 127.4, True, 0, 400, 12000); s.vol(k['snare'], 0, 1, 0, 0); s.vol(k['snare'], 112, 113, -8, -8); s.vol(k['snare'], 113, 127, -8, 0)
    for q in range(8): hit(s, k, 'kick', 120 + q, .7 + .03 * q) if q < 7 else None
    for t in (saw, pad, sub): s.vol(t, 127.4, 127.5, 0, -80); s.vol(t, 127.95, 128, -80, 0 if t != pad else -3)
    s.note(boom, 64, 2, 33, 1); s.note(down, 64, 6, 60, .8); s.note(boom, 128, 2, 33, 1); s.note(boom, 160, 2, 33, .8); s.note(wind, 0, 40, 60, .6); s.note(wind, 64, 60, 60, .7); s.note(wind, 192, 34, 60, .6)
    # side-chain: everything that sustains breathes with the kick
    pump(s, [bass], kicks, .85, .3); pump(s, [pad, saw, arp, wind], kicks, .75, .95); pump(s, [pl, lead, lead2, acid], kicks, .3, .7); pump(s, [saw, pad], [96 + q for q in range(24)], .35, .9)
    # the last chord
    end = 56 * 4; hit(s, k, 'kick', end, .95); hit(s, k, 'crash', end, .9); s.note(boom, end, 2, 33, .9); s.note(bass, end, 1.5, 45, .8); [s.note(saw, end, 4, n, .8) for n in [45] + ch(57, 'madd9') + [76]]; [s.note(pad, end, 4, n, .6) for n in ch(45, 'm')]
    s.ramp(saw, end, end + 4, 'Cutoff', 6000, 300); s.vol(saw, end - .1, end, -3, -3)
    s.render('TapparSAW 1.6 - Progressive Trance')

# ============================================================== 2. jungle, 165 BPM, F minor
# intro 8 (pad, bells, hats), drop 16 (a programmed amen-style break with chops, sliding sub, rave stabs, reese answers),
# breakdown 8, second drop 16 (the reese takes the lead, its cutoff wobbling at changing speeds, hoover calls), outro 8
@song
def jungle():
    s = Song(165, 57, -11); k = kit(s, 0, 230, .14, 150, kick=-2, snare=5, ghost=8, hat=15, ohat=13, ride=14, shaker=10, crash=7, tom=0)
    sub = s.track('Deep Pool', -11.5); reese = s.track('Concrete Reese', -8.5); hoov = s.track('Hoover Dive', -7, .2); pad = s.track('Dusk', -7); pad2 = s.track('Deep Horizon', -10)
    bell = s.track('Glass Keys', -7, -.2, DlMix=.3, DlTime=3, DlFeed=.5); stab = s.track('Stab 91', -7, .15); siren = s.track('Night Siren', -14, -.35); wind = s.track('Night Wind', -13)
    zap = s.track('Laser Zap', -15, .4); warp = s.track('Tape Warp FX', -12); boom = s.track('Cinema Impact', -5); drop = s.track('Sub Drop', -6); rise = s.track('Storm Front', -10)
    prog = [(53, 'm9', 29), (49, 'M7', 37), (51, 'add9', 39), (48, 'm7', 36)]
    A1 = 'K.K.S..g.gKKS..g'; A3 = 'K.K.S..g.gK...S.'; A4 = '.gKKS..g.gK...S.'; C1 = 'K.K.S..gS.gS..S.'; C2 = 'K..gS.K.gSK.S.gS'; C3 = 'K.gKS.g.KgS.gKS.'; RUSH = 'K.K.S.g.SgSgSSSS'; HALF = 'K.....g.S.....g.'
    def pattern(bar):
        if 8 <= bar < 24: return RUSH if bar == 23 else C1 if bar % 8 == 7 else [A1, A1, A3, A4][bar % 4]
        if 32 <= bar < 48: return RUSH if bar in (39, 47) else [A1, C2, A3, C3, A1, C1, C3, A4][bar % 8]
        if 26 <= bar < 31: return HALF
        if 48 <= bar < 54: return [A1, A1, A3, A4][bar % 4]
        return None
    kicks = []
    for bar in range(56):
        b = bar * 4; root, kind, low = prog[(bar // 2) % 4]; pat = pattern(bar); one, two = 8 <= bar < 24, 32 <= bar < 48
        if pat:
            for q, x in enumerate(pat):
                t = b + q * .25 + (.018 if q % 2 else 0)  # a little swing
                if x == 'K': hit(s, k, 'kick', t, .95 if q % 4 == 0 else .8); kicks.append(t)
                elif x == 'S':
                    late = pat is RUSH and q >= 8
                    hit(s, k, 'snare', t, (.6 + .05 * (q - 8)) if late else .92, 50 + (q - 8 if late and q >= 12 else 0) + (-2 if pat in (C2, C3) and q % 4 == 1 else 0)); hit(s, k, 'clap', t, .35)
                    if late and q >= 12: hit(s, k, 'snare', t + .125, .6, 50 + q - 8)
                elif x == 'g': hit(s, k, 'ghost', t, .45 + .15 * (q % 3 == 0))
            if pat is not HALF:
                for q in range(8): hit(s, k, 'ride', b + q * .5 + (.01 if q % 2 else 0), .6 if q % 2 == 0 else .42)
                for q in range(16):
                    if pat[q] == '.': hit(s, k, 'hat', b + q * .25 + (.018 if q % 2 else 0), .3 + .2 * (q % 4 == 2))
                if bar % 4 == 1: hit(s, k, 'ohat', b + 3.5, .65)
        if bar < 8 or 24 <= bar < 32 or bar >= 52:  # the quiet parts keep time on shaker and hats
            for q in range(16):
                if bar >= 2 and not (bar >= 54): hit(s, k, 'shaker', b + q * .25 + (.018 if q % 2 else 0), .3 + .25 * (q % 4 == 2) + .1 * (q % 4 == 0))
            if 4 <= bar < 8:
                for q in range(8): hit(s, k, 'ride', b + q * .5, .5 if q % 2 == 0 else .35)
        if bar in (8, 24, 32, 40, 48): hit(s, k, 'crash', b, .9); sweep(s, k, b, b + 5, False, -7)
        # sub: a two bar figure that slides between its notes
        if (one or two or 48 <= bar < 52) and bar % 2 == 0:
            for t, l, n in ((0, 2.4, 0), (3, .6, 0), (3.5, 1.1, 12), (4.5, 1.4, 0), (6, .55, 7), (6.5, .55, 3 if kind[0] == 'm' else 4), (7, .9, 0)): s.note(sub, b + t, l, low + n, .85)
        if 26 <= bar < 32 and bar % 2 == 0: s.note(sub, b, 7.5, low, .7)
        # pads
        if bar % 2 == 0 and (bar < 16 or 24 <= bar < 32 or bar >= 44): [s.note(pad, b, 7.95, n, .6) for n in ch(root, kind)]
        if bar % 2 == 0 and (16 <= bar < 24 or two): [s.note(pad2, b, 7.95, n, .55) for n in ch(root, kind)[:4]]
        # rave stabs: off the beat, echoing
        if (16 <= bar < 24 or 40 <= bar < 48) and bar % 2 == 0:
            for t in (1.5, 3.25, 6.5): [s.note(stab, b + t, .3, n, .85) for n in ch(root + 12, 'm' if kind[0] == 'm' else 'M')]
        # first drop: the reese answers at the end of every four bars
        if one and bar % 4 == 3:
            s.note(reese, b, 3.9, low + 12, .9); s.ramp(reese, b, b + 3, 'Cutoff', 250, 2600); s.ramp(reese, b + 3, b + 4, 'Cutoff', 2600, 400)
        # second drop: the reese leads. Long notes, the cutoff drawn as an LFO that changes speed every bar; hoover calls every fourth bar
        if two:
            r = low + 12  # its sub oscillator then plays where the sub bass does
            if bar % 4 != 3:
                if bar % 2 == 0: s.note(reese, b, 2.9, r, .9); s.note(reese, b + 3, .9, r + (3 if kind[0] == 'm' else 4), .9)
                else: s.note(reese, b, 1.9, r, .9); s.note(reese, b + 2, .9, r + 7, .9); s.note(reese, b + 3, .9, r + 12, .9)
                rate = [1, .5, 1 / 3, .25, 2, .5, .25, 1 / 6][(bar - 32) % 8]; s.lfo(reese, b, b + 4, 'Cutoff', 220, 1800 + 120 * (bar - 32), rate, .5)
            else:
                for t, n in ((0, 0), (.75, 0), (1.5, 3 if kind[0] == 'm' else 4), (2.5, -2 if kind[0] == 'm' else -1), (3, 0)): s.note(hoov, b + t, .6, low + 24 + n, .9)
                s.bend(hoov, b + 3, b + 3.9, 0, -1); s.bend(hoov, b + 3.95, b + 4, 0, 0)
        if bar in (12, 20, 36, 44): s.note(zap, b + 2.5, .4, 72, .7); s.note(zap, b + 3.25, .4, 79, .6)
    # the bell theme: intro, breakdown, and high over the end of the second drop
    theme = [(72, 1.5), (68, .5), (67, 1), (65, 1), (63, 1.5), (65, .5), (68, 2), (68, 1.5), (65, .5), (63, 1), (61, 1), (60, 1.5), (61, .5), (65, 2),
             (67, 1.5), (70, .5), (67, 1), (63, 1), (65, 1.5), (67, .5), (70, 2), (67, 1.5), (63, .5), (60, 1), (63, 1), (67, 3), (None, 1)]
    phrase(s, bell, 0, theme, .75, .9); phrase(s, bell, 24 * 4, [(n + 12 if n else n, l) for n, l in theme], .8, .9); phrase(s, bell, 40 * 4, [(n + 12 if n else n, l) for n, l in theme], .7, .9); phrase(s, bell, 48 * 4, theme[:14], .7, .9)
    # ---- the rides
    s.ramp(pad, 0, 1, 'MAmount', .1, .1); s.ramp(pad, 0, 32, 'MAmount', .1, .8); s.ramp(pad, 0, 30, 'Cutoff', 350, 1800); s.ramp(pad, 96, 124, 'Cutoff', 500, 3500); s.ramp(pad, 96, 124, 'MAmount', .3, 1); s.ramp(pad, 192, 224, 'Cutoff', 2000, 300)
    s.ramp(bell, 0, 1, 'MAmount', .2, .2); s.ramp(bell, 96, 128, 'MAmount', .2, .9); s.ramp(bell, 96, 128, 'MStrike', .4, 1)
    c = s.val(stab, 'Cutoff'); s.ramp(stab, 64, 96, 'Cutoff', c * .5, c * 2); s.ramp(stab, 160, 192, 'Cutoff', c * .7, c * 2.5); s.ramp(stab, 160, 192, 'DlMix', .2, .4)
    s.ramp(reese, 128, 192, 'DistMix', .3, .6); s.ramp(reese, 128, 192, 'PhMix', .3, .5)
    s.note(siren, 16, 14, 72, .8); s.note(siren, 108, 18, 75, .8); s.note(wind, 0, 36, 60, .7); s.note(wind, 96, 36, 60, .7); s.note(wind, 192, 34, 60, .7)
    # into the drops: a rush, a riser, a stop; the tape slows down before the second one
    roll(s, k, 28, 32, 'snare', 48, 56, .35, .95); sweep(s, k, 16, 31.5, True, -2, 400, 10000); s.note(rise, 16, 15.4, 60, .8); s.vol(rise, 16, 31.4, -8, 0); s.vol(rise, 31.4, 31.5, 0, -80)
    roll(s, k, 120, 127, 'snare', 48, 58, .3, 1); sweep(s, k, 112, 127, True, -1, 400, 12000); s.note(warp, 120, 7, 53, .9); s.bend(warp, 124, 127, 0, -1)
    for t in (pad, bell, sub, wind): s.vol(t, 0, 1, 0, 0); s.vol(t, 127, 127.1, 0, -80); s.vol(t, 127.9, 128, -80, 0)
    s.note(boom, 32, 2, 29, 1); s.note(drop, 32, 4, 41, .9); s.note(boom, 96, 2, 29, .9); s.note(boom, 128, 2, 29, 1); s.note(drop, 128, 4, 41, .9); s.note(boom, 192, 2, 29, .8)
    pump(s, [pad, pad2, wind, siren], kicks, .45, .6); pump(s, [sub, reese], kicks, .5, .22)
    end = 56 * 4; hit(s, k, 'kick', end, .95); hit(s, k, 'crash', end, .9); s.note(sub, end, 3, 29, .85); [s.note(pad, end, 4, n, .6) for n in ch(53, 'm9')]; s.note(bell, end, 3, 84, .8)
    s.render('TapparSAW 1.6 - Jungle')

# ============================================================== 3. chillout, 90 BPM, D major
# intro 4, A 8 (keys, bass, lazy drums, bells), B 8 (new chords, a flute that Morph makes breathe), bridge 4 (no drums, harp, pad swell), A again 8 with everything, outro 4
@song
def chill():
    s = Song(90, 37, -13.5); k = kit(s, -3, 420, .3, 200, kick=3, snare=7, clap=11, shaker=17, rim=16, hat=16, ohat=13, ride=14, crash=6)
    keys = s.track('Warm Electric', -6.5, -.15, PhRate=.12, PhDepth=.6); bass = s.track('Liquid Sub', -7.5); pad = s.track('Dusk', -9); tape = s.track('Tape Memories', -15, .2); bell = s.track('Glass Sky', -5, .3)
    flute = s.track('Flute Lead', -5.5, -.1); harp = s.track('Drifting Harp', -8, .25); kal = s.track('Real Kalimba', -7, -.35); wind = s.track('Night Wind', -15); swell = s.track('Reverse Swell', -10); sdrop = s.track('Sub Drop', -9)
    A = [(50, 'M9', 38), (47, 'm7', 35), (43, 'M9', 31), (45, '6', 33)]; B = [(52, 'm9', 40), (45, '7', 33), (54, 'm7', 42), (47, 'm7', 35)]; BR = [(52, 'm9', 40), (54, 'm7', 42), (43, 'M9', 31), (45, '7', 33)]
    kicks = []
    for bar in range(36):
        b = bar * 4; sec_b, bridge = 12 <= bar < 20, 20 <= bar < 24; root, kind, low = (BR if bridge else B if sec_b else A)[bar % 4]; drums = (4 <= bar < 20) or (24 <= bar < 34); full = bar >= 24 and bar < 32
        if drums:
            for t, v in ((0, .8), (2.5, .6)) + (((1.75, .4),) if bar % 2 else ()) + (((3.75, .45),) if bar % 4 == 3 else ()): hit(s, k, 'kick', b + t, v); kicks.append(b + t)
            for t in (1, 3): hit(s, k, 'rim', b + t + .01, .65); hit(s, k, 'snare', b + t + .01, .5); clap(s, k, b + t + .02, .45 if not full else .6)
            for q in range(8): hit(s, k, 'hat', b + q * .5 + (.04 if q % 2 else 0), .5 if q % 2 == 0 else .32)
            for q in range(16): hit(s, k, 'shaker', b + q * .25 + (.035 if q % 2 else 0), .22 + .22 * (q % 4 == 2) + .08 * (q % 4 == 0))
            if bar % 2: hit(s, k, 'ohat', b + 3.5, .5)
            if full:
                for q in range(4): hit(s, k, 'ride', b + q + .5, .5)
            if bar in (11, 19, 31):
                for i, t in enumerate((3, 3.25, 3.5)): hit(s, k, 'tom', b + t, .55 + .1 * i, 50 - 3 * i)
        elif bridge or bar < 4:
            for q in range(16):
                if bar >= 2: hit(s, k, 'shaker', b + q * .25 + (.035 if q % 2 else 0), .2 + .2 * (q % 4 == 2))
        if bar in (4, 12, 24): hit(s, k, 'crash', b, .7); sweep(s, k, b, b + 6, False, -10)
        # electric piano: a lazy three hit figure, the top note moves
        if bar < 34:
            c = ch(root + 12, kind)
            for t, l, v in ((0, 1.4, .68), (1.5, .45, .5), (2.5, 1.35, .6)): [s.note(keys, b + t + .012 * i, l, n, v) for i, n in enumerate(c)]
            if bar % 2: s.note(keys, b + 3.5, .4, c[-1] + (3 if kind == '6' else 2), .5)
        # bass
        if drums: phrase(s, bass, b, [(low, 1.5), (low, .5), (None, .5), (low + 7, .5), (low + 12, .5), (low + 10 if kind != 'M9' else low + 11, .5)] if bar % 2 == 0 else [(low, 1.5), (low + 12, .5), (None, .5), (low, .75), (low + 7, .75)], .75, .92)
        elif bridge: s.note(bass, b, 3.9, low, .6)
        # pad and tape
        [s.note(pad, b, 3.98, n, .5) for n in (root, root + 7, root + ch(0, kind)[1] + 12)] if bar < 35 else None
        if bar >= 8 and bar < 34: [s.note(tape, b, 3.95, n, .5) for n in ch(root + 12, kind)[1:4]]
        # kalimba: an off-beat figure in B and the last A
        if sec_b or full:
            c = ch(root + 24, kind)
            for q, i in ((1, 0), (3, 2), (6, 1), (7, 3), (9, 2), (11, 0), (14, 3)): s.note(kal, b + q * .25 + (.035 if q % 2 else 0), .4, c[i % len(c)], .6)
        # harp runs through the bridge
        if bridge:
            c = ch(root, kind) + [n + 12 for n in ch(root, kind)] + [n + 24 for n in ch(root, kind)]
            for i in range(16): s.note(harp, b + i * .25, .5, c[i if i < len(c) else 2 * len(c) - i - 2] if (i if i < len(c) else 2 * len(c) - i - 2) < len(c) else c[-1], .45 + .025 * i)
    bells = [(78, 1.5), (76, .5), (74, 2), (None, 2), (74, 1), (78, 1), (83, 1.5), (81, .5), (78, 2), (None, 2), (76, 1), (73, 1), (78, 1.5), (81, .5), (86, 2), (None, 2), (83, 1), (78, 1), (79, 1.5), (78, .5), (74, 2), (76, 4)]
    phrase(s, bell, 8 * 4, bells, .7, .85); phrase(s, bell, 24 * 4, [(None, 6), (86, 1), (90, 1), (None, 6), (88, 1), (85, 1), (None, 6), (90, 1), (86, 1), (None, 4), (88, 4)], .6, .85)  # in the last part the bells answer the flute
    fl_b = [(71, 1), (74, .5), (76, .5), (79, 1.5), (78, .5), (76, 1), (73, 1), (69, 1.5), (71, .5), (73, 1), (76, .5), (78, .5), (81, 1.5), (78, .5), (78, 1), (74, 1), (71, 2),
            (71, 1), (74, .5), (76, .5), (79, 1), (83, 1), (81, 1.5), (79, .5), (76, 1), (73, 1), (73, 1), (76, .5), (78, .5), (81, 1), (85, 1), (86, 1.5), (83, .5), (78, 2)]
    fl_a = [(78, 1.5), (76, .5), (74, 1), (69, 1), (71, 1.5), (74, .5), (78, 2), (79, 1.5), (78, .5), (74, 1), (71, 1), (73, 1), (76, 1), (81, 2),
            (81, 1.5), (78, .5), (74, 1), (78, 1), (83, 1.5), (81, .5), (78, 2), (79, 1), (83, 1), (86, 1.5), (83, .5), (81, 3.5), (None, .5)]
    phrase(s, flute, 12 * 4, fl_b, .75, .97); phrase(s, flute, 24 * 4, fl_a, .8, .97)
    # ---- the rides
    s.ramp(keys, 0, 16, 'Cutoff', 500, 2200); s.ramp(keys, 0, 1, 'PhMix', 0, 0); s.ramp(keys, 48, 80, 'PhMix', 0, .4); s.ramp(keys, 80, 96, 'Cutoff', 2200, 900); s.ramp(keys, 96, 100, 'Cutoff', 900, 2800); s.ramp(keys, 128, 144, 'Cutoff', 2800, 700)
    s.ramp(pad, 0, 1, 'MAmount', .15, .15); s.ramp(pad, 0, 48, 'MAmount', .15, .6); s.ramp(pad, 80, 95, 'MAmount', .5, 1, 2); s.ramp(pad, 80, 95, 'Cutoff', 700, 4000); s.ramp(pad, 80, 95, 'MSpeed', .35, 1.2); s.ramp(pad, 96, 100, 'Cutoff', 4000, 1200); s.ramp(pad, 96, 100, 'MSpeed', 1.2, .35)
    s.vol(pad, 0, 1, 0, 0); s.vol(pad, 80, 95, 0, 5); s.vol(pad, 96, 98, 5, 0)
    for st, n in ((48, 32), (96, 32)):  # the flute breathes: Morph swells into the long notes, the filter follows the phrase
        s.lfo(flute, st, st + n, 'MAmount', .35, .95, 8, 0); s.lfo(flute, st, st + n, 'Cutoff', 2200, 5200, 16, 0)
    s.ramp(flute, 122, 128, 'DlMix', .28, .6); s.ramp(bell, 32, 33, 'MStrike', .5, .5); s.ramp(bell, 96, 128, 'MStrike', .5, 1); s.ramp(bell, 96, 128, 'MAmount', .35, .8)
    s.ramp(kal, 48, 80, 'MAmount', .1, 1); s.ramp(kal, 96, 97, 'MGrain', .35, .35); s.ramp(kal, 96, 128, 'MGrain', .35, .8); s.ramp(bass, 0, 1, 'MAmount', .2, .2); s.ramp(bass, 96, 128, 'MAmount', .2, .7)
    s.ramp(harp, 80, 96, 'Cutoff', 1200, 6000); s.ramp(harp, 80, 96, 'RvMix', .3, .5)
    s.note(wind, 0, 20, 60, .6); s.note(wind, 76, 24, 60, .7); s.note(wind, 126, 20, 60, .6); s.note(swell, 12, 4, 62, .8); s.note(swell, 92, 4, 62, .9); s.note(swell, 44, 4, 64, .7); s.note(sdrop, 96, 4, 50, .7)
    sweep(s, k, 88, 96, True, -8, 400, 7000)
    pump(s, [pad, tape, wind], kicks, .4, .8); pump(s, [keys, bass], kicks, .22, .35)
    end = 36 * 4; [s.note(keys, end + .03 * i, 4, n, .6) for i, n in enumerate(ch(62, 'M9'))]; s.note(bass, end, 3.5, 38, .7); [s.note(pad, end, 4, n, .5) for n in (50, 57, 66)]; s.note(bell, end + .5, 3, 90, .6); s.note(flute, end, 3, 78, .6)
    s.render('TapparSAW 1.6 - Chillout')

# ============================================================== 4. new wave, 118 BPM, E minor
# intro 4, verse 8, lift 4, chorus 8 (brass stabs, the square lead's hook), verse 8 with a bell line, lift 4, chorus 8 with the hook doubled, outro 4
@song
def newwave():
    s = Song(118, 49, -11.5); k = kit(s, -1, 280, .42, 190, snare=6, hat=13, ohat=11, clap=13, tom=1, crash=7, ride=6)
    bass = s.track('Italo Runner', -12.5); strings = s.track('Hollow PWM Strings', -9.5); brass = s.track('Polysynth Brass', -8, -.2); arp = s.track('Plastic Comp', -7.5, .3); lead = s.track('Square Hero', -6.5)
    lead2 = s.track('PWM Lead', -13, .25); bell = s.track('Bell Lead', -9, -.25); summer = s.track('Summer 1984', -11); zap = s.track('Laser Zap', -15, -.4); swell = s.track('Reverse Swell', -9); boom = s.track('Boom Hit', -7)
    V = [(52, 'm', 28), (48, 'M', 24), (55, 'M', 31), (50, 'M', 26)]
    def chord(bar):
        if 12 <= bar < 16 or 32 <= bar < 36: return [(48, 'M', 24), (50, 'M', 26)][(bar % 4) // 2] if bar % 4 < 3 else (47, 'M', 23)  # lift: C, D, then B major, the way home to E minor
        if 16 <= bar < 24 or 36 <= bar < 44: return V[bar % 4]  # chorus: a chord a bar
        return V[(bar // 2) % 4]
    for bar in range(48):
        b = bar * 4; root, kind, low = chord(bar); lift = 12 <= bar < 16 or 32 <= bar < 36; cho = 16 <= bar < 24 or 36 <= bar < 44; verse = 4 <= bar < 12 or 24 <= bar < 32; outro = bar >= 44
        fill = bar in (11, 15, 23, 31, 35, 43)
        # the drum machine
        if bar >= 1:
            hit(s, k, 'kick', b, .92); hit(s, k, 'kick', b + 2, .9); 
            if not lift: hit(s, k, 'kick', b + 2.5, .6)
            if cho: hit(s, k, 'kick', b + 1.5, .5)
            if not (fill and bar in (15, 35)): hit(s, k, 'snare', b + 1, .92); hit(s, k, 'snare', b + 3, .92)
            if cho: clap(s, k, b + 1, .7); clap(s, k, b + 3, .7)
            n = 16 if cho else 8
            for q in range(n): hit(s, k, 'hat', b + q * 4 / n, (.5 if q % (n // 4) == 0 else .3 if n == 16 and q % 2 else .4))
            if bar % 2 or cho: hit(s, k, 'ohat', b + 3.5, .6)
            if lift and bar in (15, 35):
                for q in range(8): hit(s, k, 'snare', b + q * .5, .5 + .06 * q)
                for q in range(4): hit(s, k, 'tom', b + 2 + q * .5, .8, 52 - 3 * q)
            elif fill:
                for q, t in enumerate((2.5, 3, 3.25, 3.5)): hit(s, k, 'tom', b + t, .8, 52 - 3 * q)
        if bar in (4, 16, 24, 36, 44): hit(s, k, 'crash', b, .9)
        if bar in (16, 36): s.note(boom, b, 2, 28, .9)
        # bass: driving eighths, octave on the fourth and eighth; in the chorus it runs sixteenth octaves at the end of the bar
        for q in range(8):
            up = q % 4 == 3
            if cho and q == 7: s.note(bass, b + 3.5, .2, low + 24, .85); s.note(bass, b + 3.75, .2, low + 12, .8)
            else: s.note(bass, b + q * .5, .4, low + 12 + (12 if up else 0), .8 + .15 * (q % 2 == 0))
        # strings from the verse on; the warm pad joins in the chorus
        if bar >= 4 and (bar % 2 == 0 or cho or lift): [s.note(strings, b, (3.95 if cho or lift else 7.95), n, .5) for n in ch(root, kind) + [root + 12]]
        if cho: [s.note(summer, b, 3.95, n, .55) for n in ch(root, kind)]
        # sixteenth arp: from the intro, an octave up in verse two and the last chorus
        if not lift or bar % 4 >= 2:
            c = ch(root + (24 if bar >= 24 else 12), kind)
            for q in range(16): s.note(arp, b + q * .25, .2, c[[0, 1, 2, 1, 0, 2, 1, 2][q % 8]] + (12 if q % 8 == 6 else 0), .55 + .25 * (q % 4 == 0))
        # brass: chords on the lift, stabs in the chorus
        if lift: [s.note(brass, b, 3.8, n, .75) for n in [root - 12] + ch(root, kind)]
        if cho:
            for t, l in ((0, .9), (1.5, .4), (2.5, .9), (3.5, .4)): [s.note(brass, b + t, l, n, .78 + .1 * (t == 0)) for n in [root - 12] + ch(root, kind) + [root + 12]]
        if bar in (11, 31): s.note(zap, b + 3, .4, 76, .7); s.note(zap, b + 3.5, .4, 83, .6)
    hook = [(71, 1), (76, 1), (79, 1.5), (78, .5), (76, 2), (79, 1), (76, 1), (74, 1), (79, 1), (83, 1.5), (81, .5), (78, 2), (81, 1), (78, 1),
            (71, 1), (76, 1), (79, 1.5), (83, .5), (84, 2), (83, 1), (79, 1), (83, 1.5), (81, .5), (79, 1), (74, 1), (78, 1), (81, 1), (78, 2)]
    hook2 = hook[:21] + [(86, 1.5), (83, .5), (81, 1), (79, 1), (81, 1), (83, 1), (88, 2)]
    phrase(s, lead, 16 * 4, hook, .85, .93); phrase(s, lead, 36 * 4, hook2, .9, .93); phrase(s, lead2, 36 * 4, [(n - 12, l) for n, l in hook2], .7, .9); s.note(lead, 44 * 4, 6, 76, .85)
    line = [(None, 2), (83, .5), (81, .5), (79, 1), (76, 3), (None, 1), (None, 2), (79, .5), (76, .5), (72, 1), (79, 3), (None, 1), (None, 2), (86, .5), (83, .5), (79, 1), (74, 3), (None, 1), (None, 2), (81, .5), (78, .5), (74, 1), (78, 2), (81, 2)]
    phrase(s, bell, 24 * 4, line, .75, .9); phrase(s, bell, 4 * 4, [(n - 12 if n else n, l) for n, l in line[:12]] + [(None, 16)], .6, .9)
    # ---- the rides
    c = s.val(arp, 'Cutoff'); s.ramp(arp, 0, 16, 'Cutoff', c * .3, c); s.lfo(arp, 16, 48, 'Cutoff', c * .7, c * 1.8, 16); s.ramp(arp, 56, 64, 'Cutoff', c * .5, c * 3); s.lfo(arp, 64, 96, 'Cutoff', c * 1.2, c * 3, 8)
    s.lfo(arp, 96, 128, 'Cutoff', c * .8, c * 2.2, 16); s.ramp(arp, 136, 144, 'Cutoff', c * .5, c * 3.5); s.lfo(arp, 144, 176, 'Cutoff', c * 1.5, c * 3.5, 8); s.ramp(arp, 176, 192, 'Cutoff', c * 2.5, c * .25); s.ramp(arp, 176, 192, 'DlMix', .18, .45)
    c = s.val(bass, 'Cutoff'); s.ramp(bass, 0, 16, 'Cutoff', c * .6, c); s.ramp(bass, 48, 64, 'Cutoff', c, c * 1.8); s.ramp(bass, 64, 65, 'Cutoff', c * 1.4, c * 1.4); s.ramp(bass, 96, 97, 'Cutoff', c, c); s.ramp(bass, 128, 144, 'Cutoff', c, c * 2); s.ramp(bass, 144, 145, 'Cutoff', c * 1.5, c * 1.5); s.ramp(bass, 176, 192, 'Cutoff', c * 1.5, c * .5)
    c = s.val(brass, 'Cutoff')
    for st in (48, 128): s.ramp(brass, st, st + 15.5, 'Cutoff', c * .15, c * 1.6); s.ramp(brass, st + 15.9, st + 16, 'Cutoff', c * 1.15, c * 1.15); s.vol(brass, st, st + 15, -7, 0)
    c = s.val(strings, 'Cutoff'); s.ramp(strings, 16, 48, 'Cutoff', c * .4, c); s.ramp(strings, 176, 196, 'Cutoff', c, c * .25)
    c = s.val(lead, 'Cutoff'); s.ramp(lead, 64, 80, 'Cutoff', c * .6, c * 1.3); s.ramp(lead, 144, 176, 'Cutoff', c, c * 1.8); s.ramp(lead, 172, 178, 'DlMix', .3, .6); s.ramp(lead, 176, 182, 'Cutoff', c * 1.8, c * .4)
    for st in (64, 80, 144, 160): s.bend(lead, st - .02, st + .2, -1, 0)
    for st in (44, 60, 124, 140): s.note(swell, st, 4, 64, .85)
    sweep(s, k, 56, 64, True, -3, 500, 9000); sweep(s, k, 136, 144, True, -2, 500, 10000); sweep(s, k, 64, 70, False, -7); sweep(s, k, 144, 150, False, -7)
    pump(s, [strings, summer], [bar * 4 + q for bar in range(1, 48) for q in (0, 2)], .25, .6)
    end = 48 * 4; hit(s, k, 'kick', end, .95); hit(s, k, 'snare', end, .95); hit(s, k, 'crash', end, .9); s.note(bass, end, 2, 40, .9); [s.note(brass, end, 3.5, n, .85) for n in [40] + ch(52, 'm') + [64]]; [s.note(strings, end, 3.5, n, .5) for n in ch(52, 'm')]
    s.render('TapparSAW 1.6 - New Wave')

if __name__ == '__main__':
    what = sys.argv[2:] or ['demos'] + list(SONGS)
    if 'demos' in what:  # the demos in one file, a short pause between them
        parts = demos(); frames = b''; gap = b'\0' * (48000 * 4 * 5 // 10)
        for p in parts:
            w = wave.open('%s/%s.wav' % (OUT, p)); frames += w.readframes(w.getnframes()) + gap; w.close()
            if not os.environ.get('KEEP'): os.remove('%s/%s.wav' % (OUT, p))
        w = wave.open('%s/TapparSAW 1.6 - Sound Demos.wav' % OUT, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes(frames); w.close()
    for k in what:
        if k in SONGS: SONGS[k]()
    for f in sorted(os.listdir(OUT)):
        if f.endswith('.wav') and f.startswith('TapparSAW'): subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', '%s/%s' % (OUT, f), '-codec:a', 'libmp3lame', '-b:a', '256k', '%s/%s' % (OUT, f[:-4] + '.mp3')], check=True)
    print('\n'.join(sorted(os.listdir(OUT))))
