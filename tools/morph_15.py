#!/usr/bin/env python3
"""1.5: every Morph preset must be a finished sound with the Morph amount at zero, made of two or three oscillators; the
instrument then adds tone and texture (amount at most 0.6), and pads move through it slowly (speed at most 0.4).
Struck sounds whose synth part was only a click under the instrument get a synth pluck or mallet of their own, with the
instrument's ring time. Measured before and after with dev/bench/morph15.cpp (loudness at zero against as made).
Run once, then python3 tools/finish_14.py --level with the names it prints. Kept as a record."""
import re, subprocess, sys; sys.path.insert(0, 'tools')
from recipes import *
rows = read_rows(); IMS = re.findall(r'\{"([^"]+)", \d+, "', open('engine/Imprints.cpp', encoding='utf-8').read())
subprocess.run('g++ -std=c++17 -O2 -w -I. dev/bench/morph15.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/morph15', shell=True, check=True)
zero = {l[:24].strip(): (float(l[25:].split()[0]), float(l[25:].split()[1])) for l in subprocess.run(['/tmp/morph15'], capture_output=True, text=True).stdout.splitlines()[1:]}

MALLET = {'Marimba': 700, 'Wood Bars': 450, 'Log Drum': 300, 'Vibraphone': 1600, 'Glockenspiel': 1500, 'Hand Chime': 1500, 'Tubular Bell': 3000,
          'Thumb Piano': 900, 'Wine Glass': 1500, 'Temple Gong': 2500}
STRING = {'Concert Harp': 1600, 'Zither Bend': 1100, 'Pizzicato': 320, 'Upright Bass': 800, 'Harpsichord': 900, 'Grand Piano': 2000}
FAMILY = {**{k: 'mallet' for k in MALLET}, **{k: 'string' for k in STRING}, 'Bowed Vibes': 'shimmer',
          'Violins': 'bowed', 'Cellos': 'bowed', 'Bowed Shiver': 'bowed', 'Flute': 'flute', 'Clarinet': 'reed', 'Reed Breath': 'reed',
          'Hand Wah': 'voice', 'French Horn': 'brass', 'Trumpet': 'brass', 'Muted Brass': 'brass', 'Falling Brass': 'brass', 'Cathedral Pipe': 'organ',
          'Deep Drone': 'drone', 'Growl': 'drone', 'Wobble Metal': 'drone'}
OSCS = [('O1', .75, 0), ('O2', 0, 1), ('O3', 0, 1)]  # name, default level, default wave

def layers(p): return [o for o, lev, _ in OSCS if p.get(o + 'Level', lev) > .02]
changes = {}
for name, (cat, seq, p, im) in rows.items():
    if p.get('MMode', 0) == 0 or not im: continue
    inst = IMS[im - 1]; fam = FAMILY.get(inst, 'texture'); ch = {}
    get = lambda k, d=0: ch.get(k, p.get(k, d))
    on = layers({**p}); main = on[0] if on else 'O1'; mlev = max(get(main + 'Level', .75 if main == 'O1' else 0), .5); moct = int(get(main + 'Oct', 2))
    free = [o for o, _, _ in OSCS if o not in on]
    def add(wave, octs=0, ratio=.4, voices=1, det=.15, **k):
        if not free: return
        o = free.pop(0); lev = round(min(.9, max(.2, ratio * mlev)), 2); oc = max(0, min(4, moct + octs))
        if o == 'O1': ch.update(O1Level=lev, O1Wave={SAW: 0, PUL: 1, TRI: 2, SIN: 2}.get(wave, 0), O1Voices=voices, O1Detune=det if voices > 1 else 0, O1Mix=.6 if voices > 1 else 0, O1Oct=oc)
        else: ch.update({o + 'Wave': wave, o + 'Level': lev, o + 'Oct': oc}); ch.update({o + 'Voices': voices, o + 'Detune': det} if voices > 1 else {})
        ch.update({o + q: v for q, v in k.items()})
    struck = p.get('MMode') == 1 and fam in ('mallet', 'string')
    weak = name in zero and zero[name][1] < zero[name][0] - 4  # the synth part alone is far quieter than the finished sound
    if struck and (weak or len(on) < 2):
        ring = MALLET.get(inst) or STRING.get(inst); ch.update(ASus=0, ADec=max(get('ADec', 600), ring), AAtt=min(get('AAtt', 2), 2))
        if weak: ch[main + 'Level'] = mlev = max(mlev, .7)
        if fam == 'mallet':
            if len(on) < 2: add(SIN, 2 if inst in ('Marimba', 'Wood Bars', 'Log Drum') else 1, .35)
            if get('FEnv', .2) < .2 and get('Cutoff', 6000) > 5000: ch.update(Cutoff=3500, FEnv=.3, FDec=round(.3 * ch['ADec']), FSus=.1, FKey=.7)
        else:
            if len(on) < 2: add(TRI, 1, .3) if inst in ('Grand Piano', 'Harpsichord') else add(SAW, 0, .35, 2, .08)
            if get('FEnv', .2) < .3: ch.update(Cutoff=min(get('Cutoff', 6000), 1800), FEnv=.42, FDec=round(.25 * ch['ADec']), FSus=.05, FKey=.7)
        ch['VelFilter'] = max(get('VelFilter', 0), .4)
    elif len(on) < 2 or (cat == 3 and len(on) < 3):
        lay = {'mallet': [(SIN, 1, .3), (TRI, 0, .3)], 'shimmer': [(SIN, 1, .3), (TRI, 0, .3)], 'string': [(SAW, 0, .35, 2, .08), (TRI, 1, .2)],
               'bowed': [(SAW, 0, .45, 3, .18), (TRI, 1, .2)], 'flute': [(TRI, 0, .45), (SIN, 1, .2)], 'reed': [(PUL, 0, .4), (TRI, 1, .2)],
               'voice': [(SAW, 0, .35, 3, .15), (TRI, 1, .2)], 'brass': [(SAW, 0, .45, 2, .1), (PUL, -1, .25)], 'organ': [(SIN, -1, .45), (SIN, 1, .3)],
               'drone': [(SAW, -1 if cat else 0, .35), (TRI, 1, .2)], 'texture': [(SAW, 0, .35, 3, .15), (TRI, 1, .2)]}[fam]
        want = 3 if cat == 3 else 2
        for spec in lay[:max(0, want - len(on))]: add(*spec)
        if fam == 'flute' and get('NoiseLevel', 0) < .03: ch['NoiseLevel'] = .04
        if fam == 'brass' and get('FEnv', .2) < .2: ch.update(FEnv=.25, FDec=300, FSus=max(get('FSus', .3), .55))
    if get('MAmount', .6) > .6: ch['MAmount'] = .6
    if cat == 3 and p.get('MMode') == 2 and get('MSpeed', 1) > .4: ch['MSpeed'] = .35 if get('MSpeed', 1) <= .6 else .4
    if ch: changes[name] = ch
tweak(changes); print(' '.join('"%s"' % n for n in changes))

# second pass, measured again after levelling: where the synth part alone is still more than 4 dB under the finished
# sound, all its oscillators come up together; the shrill drawn waves of the music boxes become sines
subprocess.run('g++ -std=c++17 -O2 -w -I. dev/bench/morph15.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/morph15', shell=True, check=True)
rows = read_rows(); again = {}
for l in subprocess.run(['/tmp/morph15'], capture_output=True, text=True).stdout.splitlines()[1:]:
    name = l[:24].strip(); full, z = (float(x) for x in l[25:].split()[:2]); p = rows[name][2]
    if full - z <= 4: continue
    up = 10 ** ((full - z - 3) / 20); ch = {}
    for o, lev, _ in OSCS:
        v = p.get(o + 'Level', lev)
        if v > .02: ch[o + 'Level'] = round(min(.95, v * up), 2)
    if any(v >= .95 for v in ch.values()): ch['MAmount'] = min(p.get('MAmount', .6), .5)
    again[name] = ch
for n in ('Music Box', 'Music Box Tune', 'Bell Cascade'): again.setdefault(n, {})['O2Wave'] = SIN
tweak(again); print(' '.join('"%s"' % n for n in again))
