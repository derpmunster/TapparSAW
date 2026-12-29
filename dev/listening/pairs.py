"""A round of the listening page where every sound has two versions: the preset as it is now, and a suggestion. The page switches between them in the middle of a phrase.

    python3 dev/listening/pairs.py <folder of the page> <round> <title> <what it is about> <changes file> <page file>

Changes file: `Name@new|Setting=value|...`, see dev/bench/versions117.h. Page file: `Name|phrase|what is played|what is different`, phrases from phrases.py.
A sound that is all new has no now: `Init@Its Name|...` in the changes, `+Its Name|...` in the page file, and Good, Nearly or No on the page. `*Name|...` plays a preset's @new alone, for a new phrase on it,
and `=Name|a.wav;b.wav|...` takes finished files (two are now and new, one is new).
Two ways to do the same thing, neither of them played before: a fifth field with their names, `Name|phrase|...|...|One way;The other`, and `Init@Name One way|...` and `Init@Name The other|...` in the changes; `verdicts` has now for the first and new for the second.
Both versions play the same phrase through dev/listening/play.cpp and are made equally loud (BS.1770), then they go into one file, first now, then new, so that the page only has to jump inside it.
The round goes to the top of <folder>/rounds.json. Afterwards publish the folder as make.py says; in `verdicts` such a sound has now, new or neither."""
import json, os, re, shutil, subprocess, sys, tempfile, numpy as np
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.dirname(os.path.dirname(here)); os.chdir(root); sys.path[:0] = [here, root + '/dev/bench']
from phrases import PHRASES
from synths117 import kw, db, SR
BARS, LOUD, TOP = 46, -16, -1.0  # bars of the picture for each version, LUFS, dBFS
def player():  # built once, then only when the engine or the player changed
    O = '/tmp/listening-play-o/'; os.makedirs(O, exist_ok=True); heads = max(os.path.getmtime('engine/' + f) for f in os.listdir('engine') if f.endswith('.h')); jobs = []
    for s in ('engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', 'dev/listening/play.cpp'):
        o = O + os.path.basename(s) + '.o'; need = max(os.path.getmtime(s), max(heads, os.path.getmtime('dev/bench/versions117.h')) if 'play' in s else os.path.getmtime('engine/Imprint.h'))
        if not os.path.exists(o) or os.path.getmtime(o) < need: jobs.append(subprocess.Popen(['g++', '-std=c++17', '-O3', '-march=native', '-w', '-I.', '-c', s, '-o', o]))
    assert all(j.wait() == 0 for j in jobs)
    if jobs or not os.path.exists('/tmp/listening-play'): subprocess.run('g++ %s*.o -lpthread -o /tmp/listening-play' % O, shell=True, check=True)
def slug(s): return re.sub(r'[^a-z0-9]+', '-', s.lower()).strip('-')
def render(jobs, changes, out):  # [(preset or version, phrase)] -> arrays
    t = []; along = []; clips = [(n, PHRASES[ph][0], PHRASES[ph][1], PHRASES[ph][2], PHRASES[ph][3], PHRASES[ph][4]) for n, ph in jobs]
    for k, (n, ph) in enumerate(jobs):  # what plays along (phrases.py) is made by the synth too, each part by itself
        bpm, beats, tail, _, _, *more = PHRASES[ph]
        for sound, level, notes, moves, *pan in (([('Init@Kick', .42, [(b, .35, 1, 33) for b in range(more[0], int(beats))], [])] if isinstance(more[0], (int, float)) else more[0]) if more and not os.environ.get('ALONE') else []): along.append((k, level, pan[0] if pan else 0, 60 / bpm)); clips.append((sound, bpm, beats, tail, notes, moves))
    for k, (n, bpm, beats, tail, notes, moves) in enumerate(clips): t += ['clip %s/%d.f32 %g %s' % (out, k, bpm, n)] + ['n %.4f %.4f %.3f %g' % x for x in notes] + ['k %g %g %s %g %g' % x for x in moves] + ['end %g %g' % (beats, tail)]
    subprocess.run(['/tmp/listening-play'], input='\n'.join(t).encode(), env=dict(os.environ, SYNTHS117=os.path.abspath(changes)), check=True); X = [np.fromfile('%s/%d.f32' % (out, k), np.float32).reshape(-1, 2).astype(float) for k in range(len(clips))]
    for k in {a[0] for a in along}: X[k] = X[k] * 10 ** ((-18 - lufs(X[k])) / 20)
    for (k, level, pan, beat), x in zip(along, X[len(jobs):]): x = place(x, pan, beat); X[k] = X[k] + x * (level / np.abs(x).max() if level > 0 else 10 ** ((-18 + level - lufs(x)) / 20))
    return X[:len(jobs)]
def place(x, pan, beat):  # -1 left to 1 right, or (middle, how far it swings, beats for one swing there and back); the louder side keeps its level
    if not pan: return x
    p = pan if isinstance(pan, (int, float)) else pan[0] + pan[1] * np.sin(2 * np.pi * np.arange(len(x)) / (SR * beat * pan[2])); return x * np.stack([np.minimum(1, 1 - p), np.minimum(1, 1 + p)], -1) if np.ndim(p) else x * (min(1, 1 - p), min(1, 1 + p))
def lufs(x):  # BS.1770 with its gate
    k = kw(x); n = int(.4 * SR); e = np.array([(k[i:i + n] ** 2).mean(0).sum() for i in range(0, len(k) - n, n // 4)]); l = -.691 + db(e); r = -.691 + db(e[l > -70].mean()) - 10; return -.691 + db(e[l > r].mean())
def bars(x): a = np.abs(x).max(1); k = len(a) // BARS; return a[:k * BARS].reshape(BARS, k).max(1)
def names_right(changes, page):  # what the page says plays must be what plays (1.24: nine basses that said FM Bass had the number of FM Bell)
    t = open('engine/Params.h', encoding='utf-8').read(); names = re.findall(r'"([^"]*)"', re.sub(r'//.*', '', t.split('kInstruments[] = {')[1].split('};')[0])); rows = {l.split('|')[0]: l for l in open(changes, encoding='utf-8')}
    for l in open(page, encoding='utf-8'):
        n, *f = l.rstrip('\n').split('|'); row = rows.get('Init@' + n.lstrip('+*')); m = row and re.search(r'\|InsModel=(\d+)', row)
        if m and len(f) > 2 and any(x in f[2] for x in names[1:]) and (int(m[1]) >= len(names) or names[int(m[1])] not in f[2]): sys.exit(f'{n}: the page says "{f[2]}", but instrument {m[1]} is {names[int(m[1])] if int(m[1]) < len(names) else "none"}')
if __name__ == '__main__':
    page, rid, title, about, changes, texts = sys.argv[1:7]; names_right(changes, texts); player(); rows = [l.rstrip('\n').split('|') for l in open(texts, encoding='utf-8') if '|' in l and l[0] != '#']
    os.makedirs(f'{page}/audio/{rid}', exist_ok=True); shutil.copy(f'{here}/index.html', f'{page}/index.html'); out = []
    with tempfile.TemporaryDirectory() as tmp:
        lone = lambda n: 'Init@' + n[1:] if n[0] == '+' else n[1:] + '@new'  # what a sound without a now plays
        clips = iter(render([(v, ph) for n, ph, _, _, *more in rows if n[0] != '=' for v in ((lone(n),) if n[0] in '+*' else tuple(f'Init@{n} {w}' for w in more[0].split(';')) if more else (n, n + '@new'))], changes, tmp)); wav = lambda f: np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', f, '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True, check=True).stdout, np.float32).reshape(-1, 2).astype(float)
        for k, (name, ph, what, change, *more) in enumerate(rows):
            files = ph.split(';') if name[0] == '=' else None; fresh = len(files) < 2 if files else name[0] in '+*'; name = name.lstrip('+*='); two = [x * 10 ** ((LOUD - lufs(x)) / 20) for x in ([wav(f) for f in files] if files else [next(clips) for _ in range(1 if fresh else 2)])]
            if len(two) > 1: n = max(len(x) for x in two); two = [np.concatenate([x, np.zeros((n - len(x), 2))]) for x in two]
            low = min(1, 10 ** (TOP / 20) / max(np.abs(x).max() for x in two)); fade = np.linspace(1, 0, int(.3 * SR))[:, None]
            for x in two: x *= low; x[-len(fade):] *= fade
            gap = np.zeros((int(.25 * SR), 2)); whole = np.concatenate([y for x in two for y in (x, gap)]).astype(np.float32); part = len(two[0]) / SR + .25; f = f'audio/{rid}/{k + 1:02d}-{slug(name)}.mp3'
            subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-i', '-', '-b:a', '160k', f'{page}/{f}'], input=whole.tobytes(), check=True); p = np.concatenate([bars(x) for x in two]) if not fresh else bars(two[0]); p = np.round(100 * p / p.max()).astype(int).tolist()
            out.append(dict(id=slug(name), name=name, what=what, change=change, seconds=round(len(whole) / SR, 3), file=f, peaks=p, **({} if fresh else dict(part=round(part, 3))), **(dict(sides=more[0].split(';')) if more else {}))); print('%-24s %5.1f s  %s' % (name, len(whole) / SR, 'turned down %.1f dB for its peaks' % (-20 * np.log10(low)) if low < 1 else ''))
    assert len({s['id'] for s in out}) == len(out); j = f'{page}/rounds.json'; data = json.load(open(j, encoding='utf-8')) if os.path.exists(j) else {'rounds': []}
    data['rounds'] = [dict(id=rid, title=title, about=about, sounds=out)] + [r for r in data['rounds'] if r['id'] != rid]; json.dump(data, open(j, 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':'))
    print(len(out), 'sounds,', sum(os.path.getsize(f"{page}/{s['file']}") for s in out) // 1000, 'kB')
