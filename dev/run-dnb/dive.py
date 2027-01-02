"""What the judge looked for: how far the top (2.5 to 8 kHz) and the loudness fall while a page's phrase closes Cutoff (beats 21.5 to 24.5 against the same beats two bars earlier), and how far it opens at the end. python3 dev/run-dnb/dive.py <changes> <page>"""
import os, sys, tempfile, numpy as np; root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); os.chdir(root); sys.path[:0] = ['dev/bench', 'dev/listening']; import pairs; from dnb import db
ch, page = sys.argv[1:3]; os.environ['ALONE'] = '1'; J = [l[1:].split('|')[:2] for l in open(page) if l[0] == '+']; have = {l.split('|')[0] for l in open(ch)}; J = [(n, p) for n, p in J if 'Init@' + n in have and p not in ('drop sub', 'drop knock')]; B = 60 / 174 * 48000
def part(x, a, b): y = x[2400 + int(a * B):2400 + int(b * B)].mean(1); F = np.abs(np.fft.rfft(y * np.hanning(len(y)))) ** 2; f = np.fft.rfftfreq(len(y), 1 / 48000); return db(F[(f > 2500) & (f < 8000)].sum()), db(F[(f > 800) & (f < 2500)].sum()), db(F[f > 200].sum())
with tempfile.TemporaryDirectory() as d:
    for (n, p), x in zip(J, pairs.render([('Init@' + n, p) for n, p in J], ch, d)):
        a, b, c, e = part(x, 5.5, 8), part(x, 21.5, 24), part(x, 12, 16), part(x, 28, 32); print('%-22s closes: top %5.1f bite %5.1f over 200 Hz %5.1f   opens: top %5.1f' % (n, *(q - r for q, r in zip(b, a)), e[0] - c[0]))
