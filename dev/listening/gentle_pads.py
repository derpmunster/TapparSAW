"""A round of the listening page: pads with the 12 dB filter in place of their 24 dB one, loaded as bright (dev/bench/gentler121.cpp chose them).

    python3 dev/listening/gentle_pads.py <folder for the wav files> <page file>"""
import os, subprocess, sys, tempfile, numpy as np
here = os.path.dirname(os.path.abspath(__file__)); os.chdir(os.path.dirname(os.path.dirname(here))); sys.path.insert(0, here)
import pairs
from phrases import thump, tips
out, page = sys.argv[1:3]; os.makedirs(out, exist_ok=True)
chords = [(b, 7.6, .75, k) for b, c in ((0, (57, 60, 64)), (8, (53, 57, 60)), (16, (57, 60, 64)), (24, (55, 59, 62))) for k in c]
ROUND = [(n, 118, chords, .12, 'Long, simple chords') for n in ('Frozen Lake', 'PWM Glow', 'Reed Mist', 'Warm Analog', 'Deep House Haze')]
jobs = []
for name, bpm, notes, low, what in ROUND:
    pairs.PHRASES[f'cutoff {name}'] = (bpm, 32, 2.2, notes, [(0, 24, 'Cutoff*', 1, low), (24, 32, 'Cutoff*', low, 1)], [thump(16, 32), tips(16, 32)]); jobs += [(name, f'cutoff {name}'), (name + '@gentle', f'cutoff {name}')]
pairs.player(); rows = []
with tempfile.TemporaryDirectory() as tmp: X = pairs.render(jobs, 'dev/run-117/gentle-pads.txt', tmp)
for n, (name, bpm, notes, low, what) in enumerate(ROUND):
    f = []
    for k in (0, 1):
        x = X[2 * n + k]; x = x * min(1, .9 / np.abs(x).max()); f.append(f'{out}/{name.replace(" ", "-").lower()}-{k}.wav')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(pairs.SR), '-i', '-', '-c:a', 'pcm_f32le', f[-1]], input=x.astype(np.float32).tobytes(), check=True)
        bar = int(pairs.SR * 240 / bpm); told = []
        for i in range(8): s = np.abs(np.fft.rfft(X[2 * n + k][i * bar:(i + 1) * bar].mean(1))) ** 2; hz = np.fft.rfftfreq(bar, 1 / pairs.SR)[:len(s)]; told.append('%4.0f/%4.0f' % (10 * np.log10(s.sum() + 1e-9) - 60, 10 * np.log10(s[(hz > 200) & (hz < 5000)].sum() + 1e-9) - 60))
        print(name, ('now   ', 'gentle')[k], *told)
    rows.append(f'={name}|{f[0]};{f[1]}|{what}|A gentler filter closes less far|Now;Gentler')
open(page, 'w', encoding='utf-8').write('\n'.join(rows) + '\n')
