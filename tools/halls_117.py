"""1.17: the airier hall for every clean synth preset that has a hall, if the owner takes New in the round `halls-one`. Not before.

    python3 tools/halls_117.py >> dev/run-117/taken.txt      then tools/sounds_117.py, tags_15.py and character_111.py as after every round
    python3 tools/halls_117.py --draft > /tmp/halls.txt      the same as drafts (`Name@new|…`) for the benches: SYNTHS117=/tmp/halls.txt

Damp goes from 40 to 10 %, so that the hall's treble rings on, and there is 12 % less of the hall, so that notes and hall stay in balance: what the eight pairs of the round play.
Clean is a sound without distortion and with the filter's drive at 20 % or less. Left as they are: instruments, basses, risers and noise, sounds whose Damp was set by hand, what the owner has taken in
1.17 (taken.txt), the synths of the site reel (site_116.txt, site_117.txt) and a few from earlier demos, because they were approved with the hall they have. Run it after every other answer is in."""
import os, re, sys
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__))]; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import rows_116 as R
from take_117 import defaults, number
rows, D = R.Rows(), defaults(); num = lambda n, k: rows.num(n, k, D[k]); leave = {'Stadium Lead', 'Square Hero', 'Velvet Solo', 'Talk Box', 'Bell Lead', 'Hollow PWM Strings', 'Dusk', 'Cathedral', 'Living Strings', 'Glass Sky', 'Cathedral Aahs', 'Vowel Machine', 'Warm Electric', 'Drifting Harp', 'Endless Arp'}  # approved in earlier demos
for l in open('dev/run-117/taken.txt', encoding='utf-8'):
    if '|' in l and l[0] != '#': leave.add(l.lstrip('+').split('|')[0])
leave -= {'Steel Pan', 'Steel Sunset', 'Liquid Tines', 'Cassette Keys', 'Roller Keys', 'Male Choir', 'Organ Shuffle'}  # taken for a repair or a bend, which has nothing to do with the hall
for f in ('tools/site_116.txt', 'tools/site_117.txt'):
    for l in open(f, encoding='utf-8'): leave |= {n for n in re.split(r'[|:;=\t]', l.strip()) for n in [n.strip()] if n in rows.r}
softer = {'Hey Pluck', 'Brass Pluck', 'Pizzicato', 'Ascension', 'Tropical Bounce'}  # a hard chord would touch the limiter with it, so they get a dB less volume
for n in rows.names:
    if n == 'Init' or n in leave or rows.model(n) or int(rows.r[n]['cat']) in (0, 5) or num(n, 'NoiseLevel') > .2: continue
    if num(n, 'RvMix') <= 0 or num(n, 'RvDamp') != D['RvDamp'] or num(n, 'DistMix') > 0 or num(n, 'FDrive') > .2: continue
    draft = '--draft' in sys.argv; level = f"|{'Volume' if draft else 'Trim'}={number(float(rows.r[n]['trim'].rstrip('f')) - 1)}" if n in softer else ''
    print(f"{n}{'@new' if draft else ''}|RvDamp=.1|RvMix={number(num(n, 'RvMix') * .88)}{level}")
