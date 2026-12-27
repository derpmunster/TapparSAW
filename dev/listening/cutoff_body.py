"""A round of the listening page: Cutoff on sounds with a Morph body, as in 1.20.0 and with the body in the filter's reach (after 1.20.0).

    python3 dev/listening/cutoff_body.py <folder for the wav files> <page file>

Both play the same notes and the same turn of the knob: down for six bars and up again in two, four bars alone, then with soft drums. Afterwards pairs.py takes the page file, with `=` rows."""
import os, subprocess, sys, tempfile, numpy as np
here = os.path.dirname(os.path.abspath(__file__)); os.chdir(os.path.dirname(os.path.dirname(here))); sys.path.insert(0, here)
import pairs
from phrases import thump, tips, short
out, page = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
bass = lambda k: [(b + t, l, v, k + s) for b in range(0, 32, 4) for t, l, v, s in ((0, .7, .9, 0), (1.5, .4, .7, 0), (2.5, .7, .85, 0), *([(3.5, .4, .7, 3)] if b % 16 == 12 else []))]
pluck = lambda k: [(b + t, .4, v, k + s) for b in range(0, 32, 4) for t, v, s in ((0, .9, 0), (.75, .65, 7), (1.5, .75, 12), (2.5, .8, 7), *([(3.25, .6, 3)] if b % 8 == 4 else []))]
chords = [(b, 7.6, .75, k) for b, c in ((0, (57, 60, 64)), (8, (53, 57, 60)), (16, (57, 60, 64)), (24, (55, 59, 62))) for k in c]
ROUND = [  # preset, bpm, notes, how far down, what is played
    ('Gearbox', 128, bass(36), .15, 'A bass on one note'), ('Hoover Dive', 126, bass(38), .15, 'A bass on one note'), ('Snarl Steps', 126, [(0, 31.5, .85, 36)], .15, 'Its own sequence, one key held'),
    ('Glass Sky', 124, pluck(60), .08, 'A simple pluck line'), ('Metal Pluck', 124, pluck(57), .08, 'A simple pluck line'), ('Dusk', 118, chords, .12, 'Long, simple chords')]
jobs = []
for name, bpm, notes, low, what in ROUND:
    pairs.PHRASES[f'cutoff {name}'] = (bpm, 32, 2.2, notes, [(0, 24, 'Cutoff*', 1, low), (24, 32, 'Cutoff*', low, 1)], [(short if 'bass' in what or 'sequence' in what else thump)(16, 32), tips(16, 32)]); jobs += [(name + '@before', f'cutoff {name}'), (name, f'cutoff {name}')]
pairs.player(); rows = []
with tempfile.TemporaryDirectory() as tmp: X = pairs.render(jobs, 'dev/run-117/cutoff-body.txt', tmp)
for n, (name, bpm, notes, low, what) in enumerate(ROUND):
    f = []
    for k in (0, 1):
        x = X[2 * n + k]; x = x * min(1, .9 / np.abs(x).max()); f.append(f'{out}/{name.replace(" ", "-").lower()}-{k}.wav')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(pairs.SR), '-i', '-', '-c:a', 'pcm_f32le', f[-1]], input=x.astype(np.float32).tobytes(), check=True)
        bar = int(pairs.SR * 240 / bpm); told = []
        for i in range(8): s = np.abs(np.fft.rfft(X[2 * n + k][i * bar:(i + 1) * bar].mean(1))) ** 2; hz = np.fft.rfftfreq(bar, 1 / pairs.SR)[:len(s)]; told.append('%4.0f/%4.0f' % (10 * np.log10(s.sum() + 1e-9) - 60, 10 * np.log10(s[(hz > 400) & (hz < 5000)].sum() + 1e-9) - 60))
        print(name, ('1.20', 'new ')[k], *told)
    rows.append(f'={name}|{f[0]};{f[1]}|{what}|Cutoff goes down for six bars and comes back in two|1.20.0;New')
open(page, 'w', encoding='utf-8').write('\n'.join(rows) + '\n')
