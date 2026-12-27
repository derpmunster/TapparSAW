"""A round of the listening page: phrases of Axechops with and without a movement of their own (the trial for the version after 1.20.0).

    python3 dev/listening/movement.py <phrases program> <folder for the wav files> <page file>

The phrases program prints a phrase's notes (`at length key velocity`, in beats) under one line about it. Eight bars alone, then eight with a soft kick and hats; the movement lasts eight bars and starts over.
A way is `beat:times ...`: times what the knob has in the preset (Cutoff*), or plain values for other knobs. Afterwards pairs.py takes the page file, with `=` rows."""
import os, subprocess, sys, numpy as np
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.dirname(os.path.dirname(here)); os.chdir(root); sys.path.insert(0, here)
import pairs
from phrases import thump, tips, short
program, out, page = sys.argv[1:4]; os.makedirs(out, exist_ok=True)
TRIAL = [  # phrase, preset, bpm, the ways of its knobs, what is played, what the movement does. Where the envelope opens the filter by itself, FEnv goes along: Cutoff alone is hardly heard there
    ('Subzero Bass', 'Biting Acid', 132, {'Cutoff*': '0:.75 16:1.6 24:1.1 32:.75', 'FEnv': '0:.18 16:.5 24:.32 32:.18'}, 'One note, techno', 'The filter climbs for four bars, bites, and dives again'),
    ('Lowlight Bass', 'Rubber Saws', 120, {'Cutoff*': '0:1.2 8:.5 16:1.8 24:.55 32:1.2', 'FEnv': '0:.4 8:.15 16:.5 24:.17 32:.4'}, 'A soft melodic house bass', 'The filter dives twice, slowly: two bars down, two bars up'),
    ('Juniper Bass', 'Octave Rider', 126, {'Cutoff*': '0:.35 16:.7 28:1.8 32:.35', 'FEnv': '0:.08 16:.18 28:.4 32:.08'}, 'A two-note bass house line', 'Starts almost closed, opens over seven bars, and drops back'),
    ('Subzero Arp', 'Glass Edge Pluck', 132, {'Cutoff*': '0:.6 16:2 32:.6'}, 'A four-note techno line', 'The plucks grow brighter for four bars, then darker again'),
    ('Eclipse Arp', 'Goa Soloist', 142, {'Cutoff*': '0:.7 12:2 16:1.2 28:3 32:.7'}, 'A fast psytrance line', 'The filter rises in two waves, the second one higher'),
    ('Lowlight Arp', 'Daydream Pluck', 120, {'Cutoff*': '0:.6 20:2.4 32:.6', 'FEnv': '0:.2 20:.45 32:.2', 'DlMix': '0:.22 24:.22 31:.4 32:.22'}, 'A calm melodic house line', 'Opens like a slow breath, and the echo grows in the last two bars'),
    ('Lowlight Chords', 'French Touch', 120, {'Cutoff*': '0:.6 24:2 32:.6'}, 'Long, simple chords', 'The filter opens for six bars and closes again'),
    ('Glasshouse Chords', 'Mirror Room', 120, {'Cutoff*': '0:.5 20:1.1 28:2.2 32:.5'}, 'Filtered disco chords', 'Starts muffled, opens until the seventh bar, then closes'),
]
rows, jobs, alone = [], [], []
for phrase, preset, bpm, ways, what, change in TRIAL:
    head, *notes = subprocess.run([program, phrase], capture_output=True, text=True, check=True).stdout.splitlines(); bars = int(head.split(' bars ')[1].split()[0]); notes = [tuple(map(float, l.split())) for l in notes]
    played = [(t + r * 4 * bars, max(.05, l * .97), v * .85, int(k)) for r in range(64 // (4 * bars)) for t, l, k, v in notes]
    moves = [(a + r, b + r, knob, x, y) for knob, way in ways.items() for q in [[tuple(map(float, p.split(':'))) for p in way.split()]] for r in (0, 32) for (a, x), (b, y) in zip(q, q[1:])]
    kick = short(32, 64) if phrase.endswith('Bass') else thump(32, 64)
    for k, m in ((0, []), (1, moves)):
        pairs.PHRASES[f'{phrase} {k}'] = (bpm, 64, 2.6, played, m, [kick, tips(32, 64)]); pairs.PHRASES[f'{phrase} {k} alone'] = (bpm, 32, .5, [n for n in played if n[0] < 32], [x for x in m if x[0] < 32]); jobs.append((preset, f'{phrase} {k}')); alone.append((preset, f'{phrase} {k} alone'))
pairs.player(); import tempfile
with tempfile.TemporaryDirectory() as tmp: X = pairs.render(jobs + alone, 'dev/run-117/movement-one.txt', tmp)
for n, (phrase, preset, bpm, ways, what, change) in enumerate(TRIAL):
    f = []; told = []
    for k in (0, 1):
        x = X[2 * n + k]; x = x * min(1, .9 / np.abs(x).max()); f.append(f'{out}/{phrase.replace(" ", "-").lower()}-{k}.wav')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(pairs.SR), '-i', '-', '-c:a', 'pcm_f32le', f[-1]], input=x.astype(np.float32).tobytes(), check=True)
        y = X[len(jobs) + 2 * n + k]; bar = int(pairs.SR * 240 / bpm); told.append(' '.join('%4.0f' % (10 * np.log10((y[i * bar:(i + 1) * bar] ** 2).mean() + 1e-12)) for i in range(8)))
        m = y.mean(1); s = [np.abs(np.fft.rfft(m[i * bar:(i + 1) * bar])) ** 2 for i in range(8)]; hz = np.fft.rfftfreq(bar, 1 / pairs.SR)[:len(s[0])]; told.append(' '.join('%4.0f' % (10 * np.log10(q[hz > (400 if 'Bass' in phrase else 1500)].sum() / q.sum() + 1e-12)) for q in s))  # what stands over 400 Hz in a bass, over 1.5 kHz in the others
        told.append('step %.3f' % np.abs(np.diff(y, axis=0)).max())
    print(phrase, '/', preset); [print('   ', w, a, '|', b, '|', c) for w, a, b, c in (('still ', *told[:3]), ('moving', *told[3:]))]; rows.append(f'={phrase}|{f[0]};{f[1]}|{what}. The sound: {preset}|{change}|Still;Moving')
open(page, 'w', encoding='utf-8').write('\n'.join(rows) + '\n')
