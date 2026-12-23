"""The listening page: one clip a sound, with Good, Nearly, No and a few words under each, made for the owner's phone. index.html is the page, this script fills it.

    python3 dev/listening/make.py <folder of the page> <round, such as 2026-12-24-chords> <title> <what it is about> <reel.mp3> <timings.txt>

It cuts a reel at the times in its timings file (`0:08  Night Drive`, a line without a time is a heading), puts the clips into <folder>/audio/<round>/ and the round at the top of <folder>/rounds.json; the rounds that are
there stay. Then publish the folder (index.html, rounds.json, the new clips) as a new version of the same page, whose address stands in the project's notes. Its database has one document a sound in `verdicts`:
{round, name, verdict: good | nearly | no, words, at}. A round's name never changes afterwards: the answers hang on it.
"""
import json, os, re, shutil, subprocess, sys, numpy as np
page, rid, title, about, reel, times = sys.argv[1:7]; SR, BARS = 48000, 90; here = os.path.dirname(os.path.abspath(__file__))
os.makedirs(f'{page}/audio/{rid}', exist_ok=True); shutil.copy(f'{here}/index.html', f'{page}/index.html')
x = np.frombuffer(subprocess.run(['ffmpeg', '-v', 'error', '-i', reel, '-f', 'f32le', '-ac', '2', '-ar', str(SR), '-'], capture_output=True, check=True).stdout, np.float32).reshape(-1, 2); whole = len(x) / SR
sounds, group = [], ''
for l in open(times, encoding='utf-8').read().split('\n')[2:]:
    m = re.match(r'(\d+):(\d\d)\s+(.+)', l)
    if m: sounds.append([int(m[1]) * 60 + int(m[2]), m[3].strip(), group])
    elif l.strip(): group = l.strip()
out = []
for i, (t, name, group) in enumerate(sounds):
    end = sounds[i + 1][0] if i + 1 < len(sounds) else whole; slug = re.sub(r'[^a-z0-9]+', '-', name.lower()).strip('-'); f = f'audio/{rid}/{i + 1:02d}-{slug}.mp3'; long = end - t
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-ss', str(t), '-t', str(long), '-i', reel, '-af', f'afade=t=in:d=0.02,afade=t=out:st={max(0, long - .35):.2f}:d=0.35', '-b:a', '160k', f'{page}/{f}'], check=True)
    a = np.abs(x[int(t * SR):int(end * SR)]).max(1); k = len(a) // BARS; p = a[:k * BARS].reshape(BARS, k).max(1); p = np.round(100 * p / max(1e-6, p.max())).astype(int).tolist()
    out.append(dict(id=slug, name=name, group=group, seconds=round(long, 1), file=f, peaks=p))
assert len({s['id'] for s in out}) == len(out), 'two sounds of one name'
data = json.load(open(f'{page}/rounds.json', encoding='utf-8')) if os.path.exists(f'{page}/rounds.json') else {'rounds': []}
data['rounds'] = [dict(id=rid, title=title, about=about, sounds=out)] + [r for r in data['rounds'] if r['id'] != rid]
json.dump(data, open(f'{page}/rounds.json', 'w', encoding='utf-8'), ensure_ascii=False, separators=(',', ':')); print(len(out), 'sounds,', sum(os.path.getsize(f"{page}/{s['file']}") for s in out) // 1000, 'kB')
