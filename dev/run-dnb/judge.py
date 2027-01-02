"""Prepares the judge's blind test: python3 dev/run-dnb/judge.py <out folder> <changes> <page> [<changes> <page> ...]. Each draft gets a number in a shuffled order; the judge sees numbers, the audio and the bench. key.txt says who is who and stays outside the folder."""
import os, random, subprocess, sys, re, io, contextlib, collections
root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); os.chdir(root); sys.path[:0] = ['dev/bench', 'dev/listening']
out, files = sys.argv[1], sys.argv[2:]; os.makedirs(out, exist_ok=True); A = []
for c, p in zip(files[::2], files[1::2]):
    T = {l.split('|')[0][5:]: l.rstrip('\n') for l in open(c) if l.startswith('Init@')}; sub = False; subs = set()
    for l in open(c):
        sub = l.startswith('# subs') or sub and not l.startswith('# solo')
        if l.startswith('Init@') and sub: subs.add(l.split('|')[0][5:])
    for l in open(p):
        if l[0] == '+': n, ph = l[1:].split('|')[:2]; A.append((n, ph, T[n], n in subs))
random.Random(5).shuffle(A); ch = f'{out}/drafts.txt'; rows = {False: [], True: []}; key = []
for i, (n, ph, t, s) in enumerate(A): k = 'D%02d' % (i + 1); rows[s].append(t.replace('Init@' + n, 'Init@' + k, 1)); key.append((k, n, ph, s))
open(ch, 'w').write('# solo\n' + '\n'.join(rows[False]) + '\n# subs\n' + '\n'.join(rows[True]) + '\n'); open(out.rstrip('/') + '-key.txt', 'w').write('\n'.join(f'{k}|{n}|{p}' for k, n, p, _ in key)); os.environ['SYNTHS117'] = os.path.abspath(ch)
import numpy as np, dnb, pairs; from phrases import PHRASES
by = collections.defaultdict(list)
for k, n, p, s in key: by[p].append(('Init@' + k, s))
with open(f'{out}/mix.txt', 'w') as f, contextlib.redirect_stdout(f):
    for p, N in by.items(): dnb.mix(N, p)
with open(f'{out}/bench.txt', 'w') as f, contextlib.redirect_stdout(f): dnb.show(dnb.table([('Init@' + k, s) for k, _, _, s in key])); dnb.macros([('Init@' + k, s) for k, _, _, s in key])
import tempfile
for alone in ('1', ''):
    os.environ['ALONE'] = alone
    with tempfile.TemporaryDirectory() as d:
        for (k, n, p, s), x in zip(key, pairs.render([('Init@' + k, p) for k, _, p, _ in key], ch, d)): (x * 10 ** ((-16 - pairs.lufs(x)) / 20)).astype(np.float32).tofile(f'{out}/{k}-{"alone" if alone else "mix"}.f32')
