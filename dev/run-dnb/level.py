"""python3 dev/run-dnb/level.py <changes file>: writes each draft's Volume into the file so that one key is as loud as basses usually are (-13.8 on volumes122's scale; subs as loud as the released Pure Sub and Liquid Sub), with no peak over full scale. Needs /tmp/volumes122."""
import re, subprocess, sys, os
f = sys.argv[1]; L = open(f, encoding='utf-8').read().split('\n'); sub = False; kind = {}
for l in L:
    if l.startswith('# subs'): sub = True
    elif l.startswith('# solo'): sub = False
    elif '|' in l and l[0] != '#': kind[l.split('|')[0]] = sub
def heard(names): return {r[1]: (float(r[6]), float(r[11])) for r in (l.split('|') for l in subprocess.run(['/tmp/volumes122', *names], env=dict(os.environ, SYNTHS117=f), capture_output=True, text=True).stdout.split('\n')) if len(r) > 11}
H = heard([*kind, 'Pure Sub', 'Liquid Sub']); low = (H['Pure Sub'][0] + H['Liquid Sub'][0]) / 2; out = []
for l in L:
    n = l.split('|')[0]
    if n in kind and n in H:
        key, peak = H[n]; want = (low if kind[n] else -13.8) - key; by = min(want, 0 - peak); v = float(re.search(r'\|Volume=(-?[\d.]+)', l)[1]) + by; l = re.sub(r'\|Volume=-?[\d.]+', '|Volume=%.1f' % max(-36, min(12, v)), l); print('%-32s key %6.1f peak %5.1f -> Volume %5.1f%s' % (n, key, peak, v, '  held by its peak, %.1f short' % (want - by) if by < want - .05 else ''))
    out.append(l)
open(f, 'w', encoding='utf-8').write('\n'.join(out))
