#!/usr/bin/env python3
"""The 1.5 demo reel: about two minutes of short demos of single presets, and four one-minute songs (progressive trance,
jungle, chillout, new wave). Every sound is TapparSAW, the drums too (built here from Init: no samples, no recorded breaks).
Writes song files for tools/render_15.cpp, renders them, and makes WAV and MP3 in the folder given (default /tmp/demo).
Usage: python3 tools/demo_15.py [folder]. Needs ffmpeg for the MP3s. Kept as a record."""
import os, re, subprocess, sys, wave
OUT = sys.argv[1] if len(sys.argv) > 1 else '/tmp/demo'; os.makedirs(OUT, exist_ok=True)
src = open('engine/Params.h').read(); IDS = [x.strip() for x in re.sub(r'//.*', '', src[src.index('enum Param {') + 12:src.index('NumParams')]).split(',') if x.strip()]
P = {n: i for i, n in enumerate(IDS)}
subprocess.run('g++ -std=c++17 -O2 -march=native -w tools/render_15.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/render_15', shell=True, check=True)

class Song:
    def __init__(s, bpm, bars): s.bpm, s.bars, s.lines, s.n = bpm, bars, [], 0
    def track(s, preset, db=0, pan=0, **set):
        i = s.n; s.n += 1; s.lines.append('track %d %g %g %s' % (i, db, pan, '|'.join([preset] + ['%d=%g' % (P[k], v) for k, v in set.items()]))); return i
    def note(s, t, beat, length, key, vel=.8): s.lines.append('note %d %g %g %d %g' % (t, beat, length, key, vel))
    def ramp(s, t, b0, b1, param, v0, v1): s.lines.append('ramp %d %g %g %d %g %g' % (t, b0, b1, P[param], v0, v1))
    def render(s, name):
        f = '/tmp/%s.txt' % name; open(f, 'w').write('song %g %g\n' % (s.bpm, s.bars * 4) + '\n'.join(s.lines) + '\n')
        stems = os.environ.get('STEMS')  # STEMS=folder writes every track too, for checking the balance
        if stems: os.makedirs('%s/%s' % (stems, name), exist_ok=True)
        subprocess.run(['/tmp/render_15', f, '%s/%s.wav' % (OUT, name)] + (['%s/%s' % (stems, name)] if stems else []), check=True)

DRY = dict(RvMix=0, DlMix=0, ChMix=0, PhMix=0, DistMix=0, CMix=0, Drift=0, VelFilter=0, FKey=0, Glide=0, SubLevel=0, O1Level=0, O2Level=0, O3Level=0, NoiseLevel=0, AAtt=0, ASus=0, FEnv=0)
def kit(s, db=0, kick_dec=380, snare_verb=.18, **mix):  # mix: extra dB for single drums, such as clap=6
    k = {}; at = lambda what, x: db + x + mix.get(what, 0)
    k['kick'] = s.track('Init', at('kick', 1), 0, **{**DRY, 'O2Wave': 3, 'O2Level': 1, 'O2Oct': 2, 'FType': 1, 'Cutoff': 4000, 'Reso': 0, 'PEnv': 24, 'FAtt': 0, 'FDec': 38, 'FSus': 0,
                                        'ADec': kick_dec, 'ARel': 60, 'DistMix': .3, 'DistDrive': .3, 'DistType': 0, 'BassMono': 1})
    k['snare'] = s.track('Init', at('snare', -2), .05, **{**DRY, 'O2Wave': 2, 'O2Level': .5, 'O2Oct': 2, 'NoiseLevel': 1, 'FType': 1, 'Cutoff': 7000, 'Reso': 0, 'PEnv': 12, 'FAtt': 0, 'FDec': 25,
                                          'FSus': 0, 'ADec': 170, 'ARel': 120, 'RvMix': snare_verb, 'RvDecay': 1.2, 'HiPass': 150})
    k['clap'] = s.track('Init', at('clap', -3), -.05, **{**DRY, 'NoiseLevel': 1, 'FType': 9, 'Cutoff': 1300, 'Reso': .25, 'ADec': 140, 'ARel': 140, 'RvMix': .25, 'RvDecay': 1.6, 'HiPass': 300})
    k['hat'] = s.track('Init', at('hat', -9), .25, **{**DRY, 'NoiseLevel': 1, 'FType': 3, 'Cutoff': 8000, 'Reso': .1, 'ADec': 45, 'ARel': 40, 'HiPass': 2000})
    k['ohat'] = s.track('Init', at('ohat', -11), .25, **{**DRY, 'NoiseLevel': 1, 'FType': 3, 'Cutoff': 7500, 'Reso': .1, 'ADec': 260, 'ARel': 200, 'HiPass': 2000})
    k['shaker'] = s.track('Init', at('shaker', -14), -.3, **{**DRY, 'NoiseLevel': 1, 'FType': 3, 'Cutoff': 5500, 'Reso': 0, 'AAtt': 8, 'ADec': 70, 'ARel': 60, 'HiPass': 1500})
    k['rim'] = s.track('Init', at('rim', -6), -.1, **{**DRY, 'O2Wave': 3, 'O2Level': .6, 'O2Oct': 3, 'NoiseLevel': .5, 'FType': 9, 'Cutoff': 2500, 'Reso': .4, 'ADec': 45, 'ARel': 60, 'RvMix': .15, 'RvDecay': 1})
    k['tom'] = s.track('Init', at('tom', -2), -.2, **{**DRY, 'O2Wave': 3, 'O2Level': 1, 'O2Oct': 2, 'FType': 1, 'Cutoff': 3000, 'PEnv': 12, 'FAtt': 0, 'FDec': 60, 'FSus': 0, 'ADec': 320, 'ARel': 120, 'RvMix': .2})
    return k
def hit(s, k, what, beat, vel=.8, key=None):
    keys = {'kick': 31, 'snare': 50, 'clap': 60, 'hat': 60, 'ohat': 60, 'shaker': 60, 'rim': 72, 'tom': 45}
    s.note(k[what], beat, .1 if what not in ('ohat', 'tom') else .3, key or keys[what], vel)
def chord_notes(root, kind): return [root + x for x in {'m': (0, 3, 7), 'M': (0, 4, 7), 'm7': (0, 3, 7, 10), 'M7': (0, 4, 7, 11), '6': (0, 4, 7, 9), 'sus': (0, 5, 7)}[kind]]
def phrase(s, t, start, notes, vel=.8, gate=.9):  # notes: (key or None, beats)
    b = start
    for key, length in notes:
        if key is not None: s.note(t, b, length * gate, key, vel)
        b += length

# ============================================================== 1. progressive trance, 128 BPM, A minor
def trance():
    s = Song(128, 33); k = kit(s, -1, kick=-1, snare=6, clap=16, hat=10, ohat=8)
    bass = s.track('Night Drive', -8); pad = s.track('Sunrise Trance', -7); arp = s.track('Endless Arp', -9, .1); pl = s.track('Sky Pluck', -6, -.1)
    lead = s.track('Classic Trance', -4); rise = s.track('White Lift', -5); boom = s.track('Cinema Impact', -3)
    prog = [(57, 'm', 33), (53, 'M', 29), (48, 'M', 36), (55, 'M', 31)]  # chord root (pad), kind, bass root
    for bar in range(32):
        b = bar * 4; root, kind, low = prog[(bar // 2) % 4]; brk = 16 <= bar < 24
        if not brk:
            for q in range(4): hit(s, k, 'kick', b + q, .95)
        if bar >= 4 and not brk:
            for q in range(4): hit(s, k, 'ohat', b + q + .5, .7)
        if bar >= 8 and not brk:
            for q in range(16):
                if q % 4: hit(s, k, 'hat', b + q * .25, .35 + .2 * (q % 2))
            hit(s, k, 'clap', b + 1, .8); hit(s, k, 'clap', b + 3, .8)
        if brk and bar >= 20:  # snare roll into the drop
            n = 4 if bar < 22 else 8 if bar < 23 else 16
            for q in range(n): hit(s, k, 'snare', b + q * 4 / n, .4 + .5 * (bar - 20 + q / n) / 4)
        if not brk:  # rolling bass: three sixteenths after every kick
            for q in range(4):
                for x in (.25, .5, .75): s.note(bass, b + q + x, .2, low + 12 + (12 if x == .5 and q == 3 else 0), .75)  # the preset's sub sits an octave below
        if bar % 2 == 0: [s.note(pad, b, 7.9, n, .6) for n in chord_notes(root - 12, kind)]
        if 8 <= bar < 16 or bar >= 24:
            if bar % 2 == 0: [s.note(arp, b, 7.9, n, .8) for n in chord_notes(root, kind)]
    mel = [(69, 1), (72, .5), (76, .5), (74, 1), (72, 1), (76, 1.5), (74, .5), (72, 1), (71, 1),
           (72, 1), (69, .5), (72, .5), (77, 1), (76, 1), (72, 2), (69, 2),
           (67, 1), (72, .5), (76, .5), (79, 1), (76, 1), (74, 1.5), (76, .5), (72, 2),
           (71, 1), (74, .5), (79, .5), (77, 1), (76, 1), (74, 2), (71, 1), (74, 1)]
    phrase(s, pl, 16 * 4, mel, .75, .6); phrase(s, pl, 24 * 4, mel, .8, .6); phrase(s, lead, 24 * 4, [(n + 12 if n else n, l) for n, l in mel], .8, .95)
    s.note(rise, 20 * 4, 16, 60, .8); s.note(boom, 24 * 4, 2, 36, 1)
    end = 32 * 4; hit(s, k, 'kick', end, .95); s.note(boom, end, 2, 33, .9); s.note(bass, end, 1.5, 45, .8); [s.note(pad, end, 3.5, n, .6) for n in chord_notes(45, 'm')]  # the last chord
    s.render('TapparSAW 1.5 - Progressive Trance')

# ============================================================== 2. jungle, 170 BPM, F minor: a programmed break, a reese, a hoover
def jungle():
    s = Song(170, 40); k = kit(s, 0, 300, .12, kick=-4, snare=6, hat=12, ohat=12, shaker=12)
    reese = s.track('Concrete Reese', -11); pad = s.track('Dusk', -8); hoov = s.track('Hoover Dive', -5, .15); siren = s.track('Night Siren', -10, -.3); wind = s.track('Night Wind', -9)
    # one bar of the break in sixteenths: K kick, S snare, g ghost snare, h hat
    A = ['K', 'h', 'h', 'h', 'S', 'h', 'h', 'g', 'h', 'g', 'K', 'h', 'S', 'h', 'g', 'h']
    B = ['K', 'h', 'K', 'h', 'S', 'h', 'h', 'g', 'h', 'K', 'h', 'g', 'S', 'g', 'S', 'g']
    C = ['K', 'h', 'h', 'g', 'S', 'h', 'g', 'h', 'K', 'K', 'h', 'g', 'S', 'S', 'g', 'S']
    prog = [(29, 'm'), (25, 'M'), (32, 'M'), (27, 'M')]
    for bar in range(40):
        b = bar * 4; low, kind = prog[(bar // 2) % 4]
        if 8 <= bar < 36:
            pat = C if bar % 8 == 7 else B if bar % 4 == 3 else A
            for q, x in enumerate(pat):
                t = b + q * .25 + (.02 if q % 2 else 0)  # a little swing
                if x == 'K': hit(s, k, 'kick', t, .95)
                elif x == 'S': hit(s, k, 'snare', t, .9)
                elif x == 'g': hit(s, k, 'snare', t, .3)
                else: hit(s, k, 'hat', t, .3 + .25 * (q % 4 == 2))
            if bar % 4 == 0: hit(s, k, 'ohat', b + 3.5, .6)
        elif bar < 8:
            for q in range(8): hit(s, k, 'shaker', b + q * .5, .4 + .2 * (q % 2))
        if 8 <= bar < 36 and bar % 2 == 0: s.note(reese, b, 7.6, low + 12, .85)  # its sub oscillator plays the octave below
        if bar % 2 == 0 and (bar < 16 or bar >= 24): [s.note(pad, b, 7.9, n, .6) for n in chord_notes(low + 24, kind)]
        if 24 <= bar < 32 and bar % 2 == 0:
            for t, n in ((0, 0), (.75, 0), (1.5, 3), (3, -2)): s.note(hoov, b + t, .5, low + 24 + n, .9)
    s.ramp(reese, 16 * 4, 20 * 4, 'Cutoff', 200, 2400); s.ramp(reese, 20 * 4, 24 * 4, 'Cutoff', 2400, 380)  # the knob from dark to screaming and back
    s.note(wind, 0, 32, 60, .7); s.note(siren, 12 * 4, 6, 72, .8); s.note(siren, 30 * 4, 6, 75, .8)
    s.render('TapparSAW 1.5 - Jungle')

# ============================================================== 3. chillout, 90 BPM, D major sevenths
def chill():
    s = Song(90, 22); k = kit(s, -3, 420, .25, kick=3, shaker=18, rim=14)
    keys = s.track('Warm Electric', -7, -.15); bass = s.track('Liquid Sub', -11); pad = s.track('Dusk', -8); bell = s.track('Glass Sky', -5, .25); air = s.track('Gossamer', -7, -.2)
    prog = [(50, 'M7', 38), (47, 'm7', 35), (43, 'M7', 31), (45, '6', 33)]
    for bar in range(22):
        b = bar * 4; root, kind, low = prog[bar % 4]
        if 2 <= bar < 20:
            hit(s, k, 'kick', b, .7); hit(s, k, 'kick', b + 2.5, .55); hit(s, k, 'rim', b + 1, .6); hit(s, k, 'rim', b + 3, .6)
            for q in range(16): hit(s, k, 'shaker', b + q * .25 + (.03 if q % 2 else 0), .25 + .2 * (q % 4 == 2))
        for t, l in ((0, 1.4), (1.5, .4), (2.5, 1.3)): [s.note(keys, b + t, l, n, .55 + .1 * (t == 0)) for n in chord_notes(root + 12, kind)]
        if bar >= 2: phrase(s, bass, b, [(low, 1.5), (low, .5), (None, .5), (low + 7, .5), (low + 12, .5), (low + 10, .5)], .7, .9)
        s.note(pad, b, 3.9, root + 12, .5); s.note(pad, b, 3.9, root + 19, .5)
    mel = [(78, 1.5), (76, .5), (74, 2), (None, 2), (73, 1), (74, 1), (76, 2), (None, 2), (71, 1.5), (74, .5), (78, 2), (None, 2), (76, 1), (73, 1), (69, 2)]
    phrase(s, bell, 6 * 4, mel, .7, .8); phrase(s, bell, 14 * 4, mel, .7, .8); s.note(air, 4 * 4, 12, 62, .6)
    s.render('TapparSAW 1.5 - Chillout')

# ============================================================== 4. new wave, 120 BPM, E minor
def newwave():
    s = Song(120, 31); k = kit(s, -1, 300, .35, snare=6, hat=8)
    bass = s.track('Electro Square', -11); poly = s.track('Polysynth Brass', -8, -.2); arp = s.track('Plastic Comp', -9, .3); lead = s.track('Square Hero', -7); strings = s.track('Hollow PWM Strings', -10)
    prog = [(52, 'm', 28), (48, 'M', 24), (55, 'M', 31), (50, 'M', 26)]
    for bar in range(30):
        b = bar * 4; root, kind, low = prog[(bar // 2) % 4]
        if bar >= 2:
            hit(s, k, 'kick', b, .9); hit(s, k, 'kick', b + 2, .9); hit(s, k, 'kick', b + 2.5, .6); hit(s, k, 'snare', b + 1, .9); hit(s, k, 'snare', b + 3, .9)
            for q in range(8): hit(s, k, 'hat', b + q * .5, .45 + .2 * (q % 2 == 0))
            if bar % 8 == 7:
                for q, t in enumerate((2, 2.5, 3, 3.5)): hit(s, k, 'tom', b + t, .8, 50 - 4 * q)
        for q in range(8): s.note(bass, b + q * .5, .4, low + 12 + (12 if q % 4 == 3 else 0), .8 + .15 * (q % 2 == 0))
        if bar >= 6 and bar % 2 == 0:
            for t in (0, 1.5, 3, 4.5, 6): [s.note(poly, b + t, .9 if t < 6 else 1.8, n, .75) for n in chord_notes(root, kind)]
        if bar >= 10: [s.note(arp, b + q * .25, .2, chord_notes(root + 12, kind)[q % 3], .7) for q in range(16)]
        if bar % 2 == 0 and bar >= 4: [s.note(strings, b, 7.9, n, .5) for n in chord_notes(root, kind)]
    mel = [(76, 1), (79, 1), (83, 1.5), (81, .5), (79, 2), (78, 2), (76, 1), (79, 1), (84, 2), (83, 1), (81, 1), (79, 4),
           (79, 1), (81, 1), (83, 1.5), (86, .5), (83, 2), (81, 2), (79, 1), (78, 1), (76, 2), (74, 2), (76, 4)]
    phrase(s, lead, 14 * 4, mel, .85, .9); phrase(s, lead, 22 * 4, mel, .9, .9)
    end = 30 * 4; hit(s, k, 'kick', end, .9); hit(s, k, 'snare', end, .9); s.note(bass, end, 2, 40, .9); [s.note(poly, end, 3.5, n, .8) for n in chord_notes(52, 'm')]  # lands with the lead's last note
    s.render('TapparSAW 1.5 - New Wave')

# ============================================================== preset demos: one preset each, 10-14 s
def demos():
    parts = []
    def demo(name, bpm, bars, build):
        s = Song(bpm, bars); t = s.track(name, 0); build(s, t); s.render('demo - ' + name); parts.append('demo - ' + name)
    am = [(57, 'm'), (53, 'M'), (48, 'M'), (55, 'M')]
    def pluck(s, t):
        for bar in range(6):
            root, kind = am[bar % 4]; ns = chord_notes(root + 12, kind) + [chord_notes(root + 12, kind)[0] + 12]
            for q in range(8): s.note(t, bar * 4 + q * .5, .3, ns[[0, 2, 1, 3, 2, 1, 3, 2][q]], .8)
    demo('Sky Pluck', 128, 6, pluck)
    demo('Endless Arp', 128, 6, lambda s, t: [s.note(t, bar * 8, 7.8, n, .8) for bar in range(3) for n in chord_notes(am[bar][0], am[bar][1])])
    def reese(s, t):
        for bar in range(0, 8, 2): s.note(t, bar * 4, 7.6, [41, 37, 44, 39][bar // 2], .85)
        s.ramp(t, 0, 16, 'Cutoff', 150, 3000); s.ramp(t, 16, 32, 'Cutoff', 3000, 150)
    demo('Concrete Reese', 174, 8, reese)
    demo('Neuro Roller', 174, 8, lambda s, t: [s.note(t, bar * 4, 3.9, [41, 41, 44, 39][bar % 4], .85) for bar in range(8)])
    demo('Liquid Sub', 87, 4, lambda s, t: phrase(s, t, 0, [(38, 1.5), (38, .5), (45, 1), (43, 1), (35, 1.5), (35, .5), (42, 1), (40, 1), (31, 1.5), (31, .5), (38, 1), (43, 1), (33, 2), (40, 1), (45, 1)], .75, .9))
    demo('White Lift', 128, 5, lambda s, t: s.note(t, 0, 15.5, 60, .85))
    demo('Cinema Impact', 100, 3, lambda s, t: s.note(t, 0, 2, 36, 1))
    demo('Stadium Lead', 128, 6, lambda s, t: phrase(s, t, 0, [(69, 1), (72, .5), (76, .5), (74, 1), (72, 1), (76, 1.5), (74, .5), (72, 1), (71, 1), (72, 1), (69, .5), (72, .5), (77, 1), (76, 1), (72, 2), (69, 2),
                                                              (67, 1), (72, .5), (76, .5), (79, 1), (76, 1), (81, 4)], .85, .95))
    demo('Glass Sky', 110, 5, lambda s, t: phrase(s, t, 0, [(76, .5), (79, .5), (83, 1), (81, .5), (79, .5), (76, 1), (74, .5), (76, .5), (79, 1), (None, 1), (83, .5), (86, .5), (88, 1), (86, .5), (83, .5), (79, 1), (81, 2), (79, 4)], .75, .9))
    demo('Dusk', 80, 4, lambda s, t: [s.note(t, bar * 4, 3.9, n, .7) for bar in range(4) for n in chord_notes([50, 47, 43, 45][bar], ['M7', 'm7', 'M7', '6'][bar])])
    demo('Hoover Dive', 170, 6, lambda s, t: [s.note(t, bar * 4 + x, .6, 41 + n, .9) for bar in range(6) for x, n in ((0, 0), (.75, 0), (1.5, 3), (2.5, -2), (3, 0))])
    demo('Real Kalimba', 100, 5, lambda s, t: phrase(s, t, 0, [(74, .5), (78, .5), (81, .5), (78, .5), (76, .5), (79, .5), (83, 1), (74, .5), (78, .5), (81, .5), (85, .5), (86, 2), (81, .5), (78, .5), (76, .5), (74, .5), (73, 1), (74, 3)], .8, .9))
    return parts

if __name__ == '__main__':
    parts = demos(); trance(); jungle(); chill(); newwave()
    # the demos in one file, a short pause between them
    frames = b''; gap = b'\0' * (48000 * 4 * 6 // 10)
    for p in parts:
        w = wave.open('%s/%s.wav' % (OUT, p)); frames += w.readframes(w.getnframes()) + gap; w.close(); os.remove('%s/%s.wav' % (OUT, p))
    w = wave.open('%s/TapparSAW 1.5 - Preset Demos.wav' % OUT, 'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(48000); w.writeframes(frames); w.close()
    for f in sorted(os.listdir(OUT)):
        if f.endswith('.wav'): subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-i', '%s/%s' % (OUT, f), '-codec:a', 'libmp3lame', '-b:a', '256k', '%s/%s' % (OUT, f[:-4] + '.mp3')], check=True)
    print('\n'.join(sorted(os.listdir(OUT))))
