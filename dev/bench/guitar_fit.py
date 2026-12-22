#!/usr/bin/env python3
"""Fits one guitar model's constants to its recordings (1.12): coordinate descent on the guitar_cmp score, each constant tried a
step up and down, the step shrinking each round. Needs /tmp/models_fit built with -DTAPPARSAW_BENCH (GKIND overrides Guitar::Kind).
    python3 dev/bench/guitar_fit.py <kind index> <model name> <recordings folder> [rounds]
Prints the best values as a GKIND string to bake into engine/GuitarString.h (the kind table)."""
import os, re, subprocess, sys
kind, model, folder = int(sys.argv[1]), sys.argv[2], sys.argv[3]; rounds = int(sys.argv[4]) if len(sys.argv) > 4 else 3
src = open('engine/GuitarString.h').read()  # the kind table moved here in 1.12 Stage 1
electric = kind in (4, 5, 6)
names = ['tau', 'per', 'fd', 'aft', 'aftTau', 'pickHz', 'place', 'noiseHz', 'hpHz', 'radHz'] + (['b0', 'h0', 'q0', 'b1', 'b2', 'b3'] if electric else ['b0', 'b1', 'b2', 'b3', 'b4', 'b5'])
# starting values from the table
rows = re.findall(r'\{(\d), \{[^}]*\}, \{[^}]*\}, ([^{]*)\{\{([^}]*)\}, \{([^}]*)\}, \{([^}]*)\}, \{([^}]*)\}, \{([^}]*)\}, \{([^}]*)\}\}', src)
row = rows[kind]; nums = [float(v.strip().rstrip('f')) for v in row[1].split(',') if v.strip()]
val = dict(zip(['tau', 'per', 'fd', 'aft', 'aftTau', 'pickHz', 'place', 'noiseHz', 'level', 'hpHz', 'radHz'], nums))
for i in range(6): hz, q, db = [float(v.strip().rstrip('f')) for v in row[2 + i].split(',')]; val['b%d' % i] = db; val['h%d' % i] = hz; val['q%d' % i] = q
def score(v):
    env = dict(os.environ, GKIND='%d ' % kind + ' '.join('%s=%g' % (k, v[k]) for k in names), MODELS='/tmp/models_fit')
    out = subprocess.run(['python3', 'dev/bench/guitar_cmp.py', folder, model], env=env, capture_output=True, text=True).stdout
    m = re.search(r'score ([\d.]+)', out); return float(m.group(1)) if m else 99
best = score(val); print('start %.2f' % best, flush=True)
step = .3
for r in range(rounds):
    for n in names:
        for sgn in (1, -1):
            t = dict(val)
            if n[0] == 'b': t[n] = val[n] + sgn * 2 * step / .3
            elif n == 'aft': t[n] = min(.6, max(.02, val[n] * (1 + sgn * step)))
            elif n == 'place': t[n] = min(.45, max(.05, val[n] * (1 + sgn * step)))
            else: t[n] = val[n] * (1 + sgn * step)
            sc = score(t)
            if sc < best - .02: best, val = sc, t; print('  %-7s %-8g -> %.2f' % (n, t[n], sc), flush=True)
    step *= .55; print('round %d: %.2f' % (r + 1, best), flush=True)
print('GKIND="%d ' % kind + ' '.join('%s=%g' % (k, val[k]) for k in names) + '"  score %.2f' % best)
