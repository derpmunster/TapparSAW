#!/usr/bin/env python3
"""Shows versions of synth presets side by side: python3 dev/bench/synths117_vs.py <changes file> [names...]
Runs dev/bench/synths117.py on the presets the file names (as they are, and every version in the file) and prints a table turned on its side."""
import os, subprocess, sys, tempfile
f = sys.argv[1]; names = sys.argv[2:] or list(dict.fromkeys(l.split('|')[0].split('@')[0] for l in open(f) if '|' in l and not l.startswith('#')))
out = tempfile.mktemp('.tsv'); subprocess.run([sys.executable, 'dev/bench/synths117.py', out] + names, env=dict(os.environ, SYNTHS117=f, OPENBLAS_NUM_THREADS='1'), check=True, stdout=subprocess.DEVNULL)
R = [l.rstrip('\n').split('\t') for l in open(out)]; H = R[0]
cols = ['loud', 'peak', 'mono', 'hollow', 'wide', 'vel', 'velbright', 'move', 'swell', 'flutter', 'hits', 'dirt', 'wet', 'tail', 'tap', 'rise', 'punch', 'b200', 'b500', 'b2k', 'b5k', 'b10k', 'b18k', 'bright', 'slope']
print('%-34s' % '', *['%6s' % c[:6] for c in cols])
for r in R[1:]:
    d = dict(zip(H, r)); print('%-34s' % d['name'][:34], *[('%6.0f' if c in ('bright', 'rise') else '%6.2f' if c in ('velbright', 'move') else '%6.1f') % max(-99, float(d[c])) for c in cols])
