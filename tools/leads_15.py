#!/usr/bin/env python3
"""1.5: every Lead preset must cut through a mix, with punch or with dynamics. dev/bench/lead15.cpp measures how fast a note
speaks, its presence (1.5-5 kHz) and how much playing harder brightens it; this script fixes the leads that come out slow,
dull or flat, then tools/finish_14.py --level evens their loudness again. Run once (the measuring decides what changes);
kept as a record. Prints the names it changed."""
import subprocess, sys; sys.path.insert(0, 'tools')
from recipes import *
subprocess.run('g++ -std=c++17 -O2 -w -I. dev/bench/lead15.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/lead15', shell=True, check=True)
measured = {}
for l in subprocess.run(['/tmp/lead15', '2'], capture_output=True, text=True, check=True).stdout.splitlines()[1:]:
    name, rest = l[:24].strip(), l[25:].split(); measured[name] = (float(rest[0][:-2]), float(rest[1]), float(rest[3][:-1]))
rows = read_rows(); LOWPASS = {POLY24, POLY12, LAD24, LAD12, GRIT, STLP, HOWL12, REGAL24, SILK24, THICK24}
# played like a voice or a wind instrument: a softer start is part of the sound
EXPRESSIVE = {'Theremin', 'Flute Lead', 'Bowed Lead', 'Tenor Breath', 'Whistle Glide', 'G Whistle', 'Stereo Whistle', 'Solo Harmonica', 'Vocal Lead', 'Talk Box'}
SINES = {'Theremin', 'Whistle Glide', 'G Whistle', 'Stereo Whistle'}  # nearly pure tones: playing harder can only make them louder
changes = {}
for name, (attack, presence, tone) in measured.items():
    cat, seq, p, im = rows[name]; ch = {}
    get = lambda k, d: ch.get(k, p.get(k, d))
    slow, dull, flat = attack > 30, presence < -7, abs(tone) < 10 and name not in SINES
    if slow: ch['AAtt'] = min(get('AAtt', 2), 30 if name in EXPRESSIVE else 5)
    if flat or slow:
        ch['VelFilter'] = max(get('VelFilter', 0), .4 if seq else .45)
        if get('FType', 0) in LOWPASS and get('Cutoff', 6000) > 7000:  # an open filter cannot answer the touch: close it and let the envelope and the keys open it
            ch.update(Cutoff=6000 if not seq else 7000, FKey=max(get('FKey', .3), .5))
            if not seq: ch.update(FEnv=max(get('FEnv', .2), .22), FDec=380, FSus=max(get('FSus', .3), .5))
        elif not seq and get('FEnv', .2) < .15 and get('FType', 0) in LOWPASS: ch.update(FEnv=.18, FDec=min(get('FDec', 500), 420))
    if dull:
        if get('DistMix', 0) == 0: ch.update(DistType=EXCITER, DistMix=.3, DistDrive=.35, DistTone=.7)  # the exciter adds the upper harmonics the ear follows
        else: ch['Cutoff'] = min(16000, get('Cutoff', 6000) * 1.4)
    if ch: changes[name] = ch
# by ear, on top of the rules
changes.setdefault('Classic Trance', {}).update(AAtt=1, FEnv=.24, FDec=320, FSus=.5, VelFilter=.4)
changes.setdefault('Progressive Saw', {}).update(AAtt=8, FEnv=.2, FDec=300)
changes.setdefault('Theremin', {}).update(DistType=TUBE, DistMix=.25, DistDrive=.3, DistTone=.7, AAtt=30)
changes.setdefault('Afterhours Solo', {}).update(AAtt=4, Cutoff=2800, FEnv=.25, FDec=300, FSus=.45)
changes.setdefault('Colossus', {}).update(AAtt=2)
tweak(changes); print(' '.join('"%s"' % n for n in changes))
# second pass, after measuring again: the soft-toned leads need more than the rules gave them
tweak({'Theremin': dict(DistMix=.4, DistDrive=.5, O3Wave=TRI, O3Oct=3, O3Level=.15),
       'Silk Triangle': dict(DistMix=.45, DistDrive=.55, Cutoff=5200, FEnv=.25),
       'Velvet Solo': dict(DistMix=.45, DistDrive=.5, Cutoff=5000, FEnv=.25, MAmount=.6),
       'Afterhours Solo': dict(Cutoff=4200, FEnv=.3, O1Level=.7),
       'Glass Lead': dict(VelFilter=.5, Cutoff=5500, FKey=.6, DistMix=.45),
       'Bitter Square': dict(DistDrive=.45, O1Level=.3),
       'Horn Call': dict(MAmount=.55, Cutoff=7000, DistMix=.45)})
# third pass: their oscillators were near-sine at the top; a quiet saw under them gives the ear something to follow
tweak({'Afterhours Solo': dict(O2Wave=SAW, O2Level=.4), 'Velvet Solo': dict(O2Wave=SAW, O2Oct=2, O2Level=.22),
       'Silk Triangle': dict(O2Wave=SAW, O2Oct=2, O2Level=.2), 'Horn Call': dict(MAmount=.4)})
