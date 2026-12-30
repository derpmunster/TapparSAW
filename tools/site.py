"""The reel of a release, and of the website: mostly synths, with a best of the guitars and pianos (the owner, 2026-12-23). tools/site_<xy>.txt says what plays, in order.

    python3 tools/site.py <empty folder for the parts> <out dir> <version> tools/site_<xy>.txt      (from the repository's root; dev/reel.sh runs it)

The synths are written in tools/demo_16.py (one preset each, its knobs moving) and played by tools/render_16.cpp, the guitars, basses and pianos by tools/reel_116.cpp from one held key. Since 1.17 a line can
also play what the owner has heard and taken on the listening page (`Name | page | phrase | beats | what else plays | the Cutoff's way`): the preset as it opens and a phrase from dev/listening/phrases.py, with its drums from tools/site_band.txt.
Since 1.24 the drums can be loops of NiilBongo (tools/drums/), `# about: ...` in the list is what the timings say the reel is, and a seventh field in a line is its own level in dB against the others.
Every sound starts as the one before lets go, which rings out under it. The levels come from tools/reel_116.py: equally loud to the ear, and no peak is held by more than 3 dB. Nothing is
clipped or compressed: until 1.15 this reel had a soft clip, which could be heard on clean sounds (the owner on Pizzicato Strings: "a distorted sound").
"""
import os, subprocess, sys, wave, numpy as np
from concurrent.futures import ThreadPoolExecutor
src, out, ver = sys.argv[1:4]; what = sys.argv[4]; sys.argv = sys.argv[:1] + [src]; sys.path.insert(0, 'tools'); import demo_16 as demo, reel_116 as reel
SR = reel.SR; CORES = os.cpu_count() or 2; RING = .8  # how long the last stroke of a lick still sounds under the next one
about = next((l.split(':', 1)[1].strip() for l in open(what, encoding='utf-8') if l.startswith('# about:')), 'synths, and a best of the guitars and pianos')
rows = [l.strip() for l in open(what, encoding='utf-8') if l.strip() and l[0] != '#']; kind = lambda r: (r.split(' | ')[1:2] or ['=='])[0]; synth = lambda r: kind(r) == 'synth'; page = lambda r: kind(r) == 'page'; more = lambda r, n: (r.split(' | ')[n:n + 1] or [''])[0]
synths = [r.split(' | ')[0] for r in rows if synth(r)] + ['House drums'] * any(more(r, 4) for r in rows if kind(r) not in ('==', 'synth', 'page'))

jobs = []
def later(song, name):  # demo_16 writes one song a sound; they are played together further down, without its master and clear of the synth's own ceiling
    f = f'{src}/{name}.txt'; open(f, 'w').write('song %g %g %g\nclean\n' % (song.bpm, song.bars * 4, song.lufs) + '\n'.join(song.lines) + '\n'); jobs.append(['/tmp/render_16', f, f'{src}/{name}.f32'])
demo.Song.render = later; os.environ['ONLY'] = ','.join(synths); lasts = {f.split(' - ', 1)[1]: (f, seconds) for f, seconds in demo.demos()} if synths else {}
missing = [n for n in synths if n not in lasts]; assert not missing, missing
own = [r for r in rows if kind(r) not in ('==', 'synth', 'page')]
if own:  # from one held key; nothing is built for a reel that has none (1.24)
    with open(f'{src}/held.txt', 'w', encoding='utf-8') as f: f.write('\n'.join(' | '.join(r.split(' | ')[:4]) for r in rows if kind(r) not in ('synth', 'page')) + '\n')
    subprocess.run(['g++', '-std=c++17', '-O2', '-w', 'tools/reel_116.cpp', 'engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', '-lpthread', '-o', f'{src}/held'], check=True)
    subprocess.run([f'{src}/held', src, f'{src}/held.txt'], check=True)
with ThreadPoolExecutor(CORES) as crew: list(crew.map(lambda j: subprocess.run(j, check=True, stdout=subprocess.DEVNULL), jobs))
held = dict(reversed(l.rstrip('\n').split('\t')) for l in open(f'{src}/reel.txt', encoding='utf-8') if l[0] != '\t') if own else {}

taken = [r for r in rows if page(r)]; pages = {}; bongo = lambda r: any(n.startswith('drums/') for b in pairs.PHRASES[more(r, 2)][5:] if not isinstance(b, (int, float)) for n, *_ in b)  # with NiilBongo's drums
def cut(ph, beats, ride=''):  # the first so many beats of a phrase, and of what plays along. `ride`: the Cutoff's way instead of the phrase's own, 'beat:times ...', from where the sound has it (1.18)
    bpm, _, tail, notes, moves, *along = pairs.PHRASES[ph]; at = [tuple(map(float, p.split(':'))) for p in ride.split()]
    if at: moves = [m for m in moves if not m[2].startswith('Cutoff')] + [(x, y, 'Cutoff*', u, v) for (x, u), (y, v) in zip(at, at[1:])]
    some = lambda ns: [(a, min(d, beats - a), *x) for a, d, *x in ns if a < beats]; early = lambda ks: [k for k in ks if k[0] < beats]
    return (bpm, beats, tail, some(notes), early(moves), *[b if isinstance(b, (int, float)) else [(n, l, some(ns), early(ks), *pan) for n, l, ns, ks, *pan in b if some(ns)] for b in along if not isinstance(b, (int, float)) or b < beats])
if taken:
    sys.path.insert(0, 'dev/listening'); import pairs; pairs.player(); os.makedirs(f'{src}/page'); LINE = pairs.PHRASES
    for k, r in enumerate(taken): LINE[f'reel {k}'] = cut(more(r, 2), float(more(r, 3)), more(r, 5))
    pages = {r.split(' | ')[0]: (x.astype(np.float32), LINE[f'reel {k}'][1] * 60 / LINE[f'reel {k}'][0]) for (k, r), x in zip(enumerate(taken), pairs.render([(r.split(' | ')[0], f'reel {k}') for k, r in enumerate(taken)], 'tools/site_band.txt', f'{src}/page'))}

def level(a, body, more=0.):  # as loud as the others where it plays (`more`: a line's own word, so many dB more or less: the seventh field, 1.24), without what rings out under the next one; what is played softly (a lullaby) stays up to 3 dB softer
    own = reel.loudness(a[:body]); want = reel.LEVEL + more + max(-3., min(0., (own + 29) * .25)); return own, min(want - own, 20 * np.log10(reel.CEIL / np.abs(a).max()) + 3)
starts, lines, t, most = [], [], 0., 0.; stamp = lambda s: f'{int(s // 60)}:{int(s % 60):02d}'
for r in rows:
    if r.startswith('== '): lines += ['', r[3:]]; continue
    name = r.split(' | ')[0]
    if page(r): a, seconds = pages[name]; says = more(r, 4)
    elif name in lasts: f, seconds = lasts[name]; a = np.fromfile(f'{src}/{f}.f32', dtype=np.float32).reshape(-1, 2); says = more(r, 2)
    else:
        a = reel.read(f'{src}/{held[name]}'); seconds = len(a) / SR - RING; says = ''
        if more(r, 4):  # drums under a phrase, so many dB against it
            says, db = more(r, 4).rsplit(', ', 1); d = np.fromfile(f"{src}/{lasts['House drums'][0]}.f32", dtype=np.float32).reshape(-1, 2)[:len(a)]; a = a.copy(); a[:len(d)] += d * 10 ** ((reel.loudness(a) + float(db) - reel.loudness(d)) / 20)
    power = lambda b, e: (a[int(b * SR):int(e * SR)] ** 2).mean()
    while seconds > 4 and power(seconds - .25, seconds) < power(0, seconds) / 1000: seconds -= .25  # the sound is gone: no waiting for the next one
    own, gain = level(a, int(seconds * SR), float(more(r, 6) or 0)); a, down = reel.limit(a * 10 ** (gain / 20)); most = max(most, -down)
    print(f'{stamp(t):>5}  {seconds:5.1f} s  {own:6.1f} -> {own + gain:6.1f} LUFS, peaks held {-down:.1f} dB  {name}'); lines.append(f'{stamp(t)}  {name}' + (f': {says}' if says else '')); starts.append((int(t * SR), a)); t += seconds
if os.environ.get('VIDEO'):  # for the video (dev/video.sh): where each sound starts to the millisecond, and what plays it, in the words of tools/film.cpp
    import json
    def score(r):
        name = r.split(' | ')[0]
        if page(r): bpm, beats, tail, notes, moves, *_ = LINE[f'reel {taken.index(r)}']; return bpm, .05, ['n %.4f %.4f %.3f %g' % tuple(x) for x in notes] + ['k %g %g %s %g %g' % tuple(x) for x in moves] + ['end %g %g' % (beats, tail)]  # .05: the breath before a phrase in dev/listening/play.cpp
        if name not in lasts: return 0, 0, ['own %d' % int(r.split(' | ')[3])]  # its own pattern from one held key, at its own tempo
        words = [l.split() for l in open(f'{src}/{lasts[name][0]}.txt')]; bpm = float(words[0][1]); track = next(w for w in words if w[0] == 'track' and ' '.join(w[4:]).split('|')[0] == name); back = .05 * bpm / 60; mine = lambda k: [w for w in words if w[0] == k and w[1] == track[1]]
        return bpm, 0, ['s ' + x.replace('=', ' ') for x in ' '.join(track[4:]).split('|')[1:]] + ['n %.4f %s %s %s' % (float(w[2]) - back, w[3], w[5], w[4]) for w in mine('note')] + ['k %.4f %.4f #%s %s %s' % (float(w[2]) - back, float(w[3]) - back, *w[4:7]) for w in mine('ramp') if int(w[4]) >= 0] + ['end %s 3' % words[0][2]]
    at = [i / SR for i, _ in starts] + [t]; plays = [r for r in rows if not r.startswith('== ')]; plan = []
    part = {r: h[3:].split(',')[0] for h, r in ((next(h for h in rows[i::-1] if h.startswith('== ')), r) for i, r in enumerate(rows) if not r.startswith('== ')) if h.endswith(' BPM')} # a style that is played like one track (1.24)
    for r, a, b in zip(plays, at, at[1:]): bpm, lead, words = score(r); plan.append(dict(part=part.get(r, ''), drums=any(page(q) and bongo(q) for q in plays if q == r or part.get(r) and part.get(q) == part[r]), name=r.split(' | ')[0], says=more(r, 4) if page(r) else more(r, 2) if synth(r) else more(r, 4).rsplit(', ', 1)[0], at=a, to=b, bpm=bpm, lead=lead, words=words))
    json.dump(plan, open(os.environ['VIDEO'], 'w'), indent=0)
open(f'{src}/starts.txt', 'w').write(''.join('%.3f\n' % (i / SR) for i, _ in starts)); n = max(i + len(a) for i, a in starts); x = np.zeros((min(n, int((t + 5) * SR)), 2))
for (i, a), j in zip(starts, [i for i, _ in starts[1:]] + [n]):  # what rings out makes room for the next sound, and is gone after three seconds
    k = min(len(a), len(x) - i); b = j - i; e = np.ones(len(a)); u = np.arange(max(0, len(a) - b)) / (3 * SR); e[b:] = .75 * np.maximum(0, 1 - u) ** 2; r = min(b, 960); e[b - r:b] = np.minimum(e[b - r:b], np.linspace(1, .75, r)) if len(a) > b else e[b - r:b]; x[i:i + k] += a[:k] * e[:k, None]
f = int(1.5 * SR); x[-f:] *= np.linspace(1, 0, f)[:, None] ** 2; x, down = reel.limit(x)  # only where a tail and the next first stroke add up
name = f'TapparSAW-{ver}-Demo-reel'; end = stamp(len(x) / SR)
with wave.open(f'{src}/{name}.wav', 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767 + np.random.default_rng(1).triangular(-1, 0, 1, x.shape)).round().clip(-32768, 32767).astype(np.int16).tobytes())
subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', f'{src}/{name}.wav', '-b:a', '192k', f'{out}/{name}.mp3'], check=True)
open(f'{out}/{name}-timings.txt', 'w', encoding='utf-8').write(f'TapparSAW {ver} demo reel: {about}, {end}\n' + ('Each sound is one preset, alone at first. Then come drums, played by NiilBongo (eetusalin.fi/projects/niilbongo), and under most chords and leads another preset plays the bass. On many a knob moves while they play.\n' if any(map(bongo, taken)) else 'Every sound is one preset and nothing else, unless its line says more. On many a knob moves while they play.\n') + '\n'.join(lines) + '\n')
print(f'{len(starts)} sounds, {end}, peak {np.abs(x).max():.2f}; the most a peak was held is {most:.1f} dB in one sound and {-down:.1f} dB where two meet')
