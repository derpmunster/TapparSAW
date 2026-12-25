"""1.17: drafts that the owner took on the listening page become lines for dev/run-117/taken.txt, which tools/sounds_117.py then puts into the presets.

    python3 tools/take_117.py <changes file> <page file> [--sub Acid] [--level] [name ...]      prints the lines, of every sound on the page or of the ones named

A pair (`Name|...` on the page) becomes a change of that preset, a new sound (`+Name|...`) a new preset. `Setting+=value` is worked out from what the preset has now, and a value
that it has already is left out. --level sets each one's level, before anything goes into the presets: a changed preset is as loud as it was in the phrase they heard (BS.1770, as on
the page), a new one as loud as presets of its kind, and both are taken down where a hard chord would run into the limiter (dev/bench/loud117.cpp, 13 pieces, -42 dB). What it did
stands in the error output. A minute and a half for a hundred sounds. Run from the repository root."""
import os, re, subprocess, sys, tempfile
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), 'dev/listening']
import rows_116 as R

ROUGH = -42.  # dB: what the limiter may add to a hard chord
def defaults():  # what a setting is when a row doesn't say
    t = open('engine/Params.h', encoding='utf-8').read(); ids = re.findall(r'\w+', re.sub(r'//.*', '', t.split('enum Param {')[1].split('NumParams')[0]))
    at = t.index('kParams[NumParams] = {'); rows = re.findall(r'^\s+\{"[^"]*", "[^"]*", Kind::\w+, [^,]+, [^,]+, ([^,]+),', t[at:], re.M); assert len(rows) == len(ids), (len(rows), len(ids))
    return dict(zip(ids, (float(v.rstrip('f')) for v in rows)))
def number(x): return ('%.4f' % x).rstrip('0').rstrip('.')
def quiet(*a): print(*a, file=sys.stderr)

def rough(changes, presets):  # {preset or version of it: how much the limiter adds to a hard chord, in dB}
    out = '/tmp/loud117_take'; src = ['dev/bench/loud117.cpp', 'engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp']; new = max(os.path.getmtime('engine/' + f) for f in os.listdir('engine'))
    if not os.path.exists(out) or os.path.getmtime(out) < max(new, os.path.getmtime(src[0])): subprocess.run(['g++', '-std=c++17', '-O3', '-march=native', '-w', '-I.', *src, '-lpthread', '-o', out], check=True)
    r = subprocess.run([out, *presets], env=dict(os.environ, SYNTHS117=os.path.abspath(changes), HARD='.8', LONG='13'), capture_output=True, text=True, check=True).stdout; return {l.split('|')[0]: float(l.split('|')[4]) for l in r.splitlines()}

def level(changes, takes, have, sub):  # takes: name -> [fresh, phrase, its parts]
    os.environ['ALONE'] = '1'; import pairs; pairs.player(); kind = lambda n: have.r[n]['cat']; steps = lambda n: have.r[n]['seq']
    version = lambda n: f'Init@{n}' if takes[n][0] else f'{n}@new'; part = lambda n, k, d=None: next((p.split('=', 1)[1] for p in takes[n][2] if p.split('=', 1)[0] == k), d); jobs = []; near = {}
    for n, (fresh, phrase, _) in takes.items():
        near[n] = [n]
        if fresh:  # its kind: the presets that stand beside it on the page, or else those of its category and subcategory, with a pattern if it has one
            beside = [m for m, (f, _, _) in takes.items() if not f and kind(m) == part(n, 'Kind')]; own = '1' if part(n, 'Pattern') else '0'
            alike = [m for m in have.r if kind(m) == part(n, 'Kind') and steps(m) == own and m != 'Init']; group = [m for m in alike if sub and f'"{sub}"' in have.r[m]['rest']]; pool = beside if len(beside) > 4 else group if len(group) > 2 else alike; near[n] = pool[::max(1, len(pool) // 9)][:9]
        jobs += [(version(n), phrase)] + [(m, phrase) for m in near[n]]
    jobs = list(dict.fromkeys(jobs))
    with tempfile.TemporaryDirectory() as tmp: loud = {}; [loud.update(zip(jobs[k:k + 60], map(pairs.lufs, pairs.render(jobs[k:k + 60], changes, tmp)))) for k in range(0, len(jobs), 60)]
    trim = {}
    for n, (fresh, phrase, _) in takes.items(): aim = sorted(loud[m, phrase] for m in near[n]); trim[n] = float(part(n, 'Trim', 0 if fresh else have.r[n]['trim'])) + aim[len(aim) // 2] - loud[version(n), phrase]
    wish = dict(trim)
    for n in trim: trim[n] = min(12., trim[n])  # as far as the knob goes
    lines = {l.split('|', 1)[0]: l.rstrip('\n') for l in open(changes, encoding='utf-8')}; todo = list(takes); over = {}
    for turn in range(9):  # down by one until the limiter leaves the chord alone; a preset that was over the mark before may stay as far over it as it was
        with tempfile.NamedTemporaryFile('w', suffix='.txt', delete=False, encoding='utf-8') as f: f.writelines(re.sub(r'\|Volume\+?=[^|]*', '', lines[version(n)]) + f'|Volume={trim[n]:.2f}\n' for n in todo)
        now = rough(f.name, [n for n in todo if not takes[n][0]] + ['Init'] * any(takes[n][0] for n in todo)); os.unlink(f.name)
        if not turn: over = {n: max(ROUGH, now.get(n, ROUGH)) for n in todo}
        todo = [n for n in todo if now[version(n)] > over[n] + .5]
        for n in todo: trim[n] -= 1
        if not todo: break
    for n, (fresh, phrase, _) in takes.items():
        less = wish[n] - trim[n]; quiet('%-24s %+5.1f dB: %s%s' % (n, trim[n], 'as loud as ' + ', '.join(near[n][:3]) + ' and others' if fresh else 'was %s' % have.r[n]['trim'], '' if less < .05 else ', %.1f dB too soft: Volume ends at 12, turn its oscillators up' % less if trim[n] > 11.99 else ', %.1f dB softer than that for the limiter' % less))
    return trim

def main():
    args = sys.argv[1:]; sub = ''; levels = '--level' in args; args = [a for a in args if a != '--level']
    if '--sub' in args: k = args.index('--sub'); sub = args[k + 1]; del args[k:k + 2]
    changes, page, *names = args; have = R.Rows(); base = defaults(); takes = {}
    of = {l.split('|', 1)[0]: l.rstrip('\n').split('|')[1:] for l in open(changes, encoding='utf-8') if l.strip() and l[0] != '#'}
    for s, phrase in (l.split('|')[:2] for l in open(page, encoding='utf-8') if '|' in l and l[0] != '#'):
        fresh = s[0] == '+'; name = s.lstrip('+*=')
        if names and name not in names: continue
        row = {} if fresh else have.get(name); out = []
        if fresh and name in have.r: sys.exit(f'{name}: there is a preset of that name already')
        for p in of[f'Init@{name}' if fresh else f'{name}@new']:
            key, v = p.split('=', 1); was = float(row[key.rstrip('+')].rstrip('f')) if key.rstrip('+') in row else base.get(key.rstrip('+')); more = key[-1] == '+'; key = key.rstrip('+')
            if key == 'Volume': out.append('Trim=' + number(float(v) + (float(have.r[name]['trim']) if more else 0))); continue  # what a row calls its level
            if more: v = number(was + float(v))
            if key in base:
                if not fresh and abs(was - float(v)) < 1e-5: continue
                v = number(float(v))
            out.append(f'{key}={v}')
        takes[name] = [fresh, phrase, out]
    left = set(names) - set(takes)
    if left: sys.exit(f'not on that page: {sorted(left)}')
    if levels:
        for n, dB in level(changes, takes, have, sub).items(): takes[n][2] = [p for p in takes[n][2] if not p.startswith('Trim=')] + [f'Trim={dB:.1f}']
    for name, (fresh, _, out) in takes.items(): print('|'.join([('+' if fresh else '') + name] + ([f'Sub={sub}'] if fresh and sub else []) + out))

if __name__ == '__main__': main()
