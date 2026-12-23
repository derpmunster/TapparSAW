#!/usr/bin/env python3
"""1.16: every guitar and bass preset measured into one table, and compared with the run before (dev/bench/guitars116.cpp does the playing).
  python3 dev/bench/guitars116.py build [folder with another copy of the sources] [program]   compiles the bench (/tmp/g116 unless named)
  python3 dev/bench/guitars116.py rows <out.tsv> [--wav folder] [--prog program] [--only "Bass" | --names "A,B"]   four processes, about two minutes for all 210
  python3 dev/bench/guitars116.py check <now.tsv> [before.tsv] [--heard heard.json]            the ten checks a preset, the worst first
  python3 dev/bench/guitars116.py hears <folder of wavs> <out.json> <table.tsv>                the listening program (YAMNet) on every test line
The numbers: tail_* seconds until 40 dB down after letting go (low key, higher keys), left1s what is left a second later, f0_* the deepest tone under
the strongest overtone at E1 and A1, low_off how far seven low notes are from a real bass under 120 Hz (the thinnest if any is over 3 dB under it, else the fattest), drive the distortion's Mix (0 for the clean amp), clack 800 to 1,600 Hz in the
note, sub a guitar's share under 70 Hz, squeaks and buzz on a plain low line, vel_* soft to hard, same_* the same note again (dB), and for a pattern:
bars alike in %, how many different rhythms in eight bars, loudest to softest stroke, ms off the grid, strokes a bar."""
import csv, json, os, subprocess, sys
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); PROG = '/tmp/g116'

def build(root=ROOT, prog=PROG):
    subprocess.run(['g++', '-std=c++17', '-O2', '-w', os.path.join(HERE, 'guitars116.cpp') if root == ROOT else os.path.join(root, 'dev/bench/guitars116.cpp'), 'engine/Imprints.cpp', 'engine/Bodies.cpp', 'engine/AudioFile.cpp', '-lpthread', '-o', prog], cwd=root, check=True)
def rows(out, wav=None, prog=PROG, only=None, names=None):
    if wav: os.makedirs(wav, exist_ok=True)
    if names: ps = [subprocess.Popen([prog, 'one', n] + ([wav] if wav else []), stdout=subprocess.PIPE, text=True) for n in names[:4]]; rest = names[4:]
    else: ps = [subprocess.Popen([prog, 'rows', str(i), '4', wav or ''] + ([only] if only else []), stdout=subprocess.PIPE, text=True) for i in range(4)]; rest = []
    head, body = None, []
    while ps:
        p = ps.pop(0); t = p.communicate()[0].splitlines()
        if t: head, b = t[0], t[1:]; body += b
        if rest: ps.append(subprocess.Popen([prog, 'one', rest.pop(0)] + ([wav] if wav else []), stdout=subprocess.PIPE, text=True))
    body = [b for b in body if not only or b.split('\t')[1] == only]
    with open(out, 'w') as f: f.write(head + '\n' + '\n'.join(sorted(body)) + '\n')
    print(out, len(body), 'presets')
def load(p): return {r['name']: r for r in csv.DictReader(open(p), delimiter='\t')}
def num(r, k):
    try: return float(r[k])
    except (ValueError, TypeError): return float('nan')

if __name__ == '__main__':
    a = sys.argv[1:]; opt = {}
    while any(x.startswith('--') for x in a): i = next(i for i, x in enumerate(a) if x.startswith('--')); opt[a[i][2:]] = a[i + 1]; del a[i:i + 2]
    if a and a[0] == 'build': build(*a[1:])
    elif a and a[0] == 'rows': rows(a[1], opt.get('wav'), opt.get('prog', PROG), opt.get('only'), [n.strip() for n in opt['names'].split(',')] if 'names' in opt else None)
    elif a and a[0] == 'hears':
        sys.path.insert(0, HERE); import guitars116_hear as h; h.main(a[1], a[2], a[3] if len(a) > 3 else None)
    elif a and a[0] == 'check': import guitars116_check as c; c.main(a[1], a[2] if len(a) > 2 else None, opt)
    else: print(__doc__)
