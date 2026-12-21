"""1.11.2, the owner: "Experiment with the decay, with dynamics and possibly using Morph with a piano filter to improve things."
Gives every acoustic piano preset (Grand, Upright and Felt models) Morph on the Grand Piano instrument, made from a CC0 Steinway
take: in Stab mode its body rings along with the model and its recorded knock comes with each strike. Measured against the real
grand (dev/bench/piano_cmp.py with PN=...) the bare grand goes from 16.3 to 15.6 and the upright from 18.7 to 16.8. The model
alone, with Morph off, is the sound as before. Run once on a tree where the pianos have no Morph yet; it refuses otherwise.
Levels are matched afterwards (trimDb) by measuring each preset before and after."""
import re, sys
P = 'engine/Presets.h'
AMOUNT = {4: 0.45, 5: 0.45, 6: 0.3}  # the felt piano takes less: its felt strip hides most of the knock
GRAND_PIANO = 16                      # built-in Morph instrument 15 + 1
lines = open(P).read().split('\n'); n = 0
for i, l in enumerate(lines):
    m = re.search(r'\{InsModel, ([456])(?:\.0?f?)?\}', l)
    if not m: continue
    if '{MMode' in l: sys.exit('already has Morph: ' + l[:60])
    a = AMOUNT[int(m.group(1))]
    l = re.sub(r'\}\}, ("[^"]*"), (\d+), 0, (-?[\d.]+f?)\},$', lambda q: '}, {MMode, 1}, {MAmount, %gf}, {MStrike, 0.8f}}, %s, %s, %d, %s},' % (a, q.group(1), q.group(2), GRAND_PIANO, q.group(3)), l)
    if '{MMode, 1}' not in l: sys.exit('row not understood: ' + l[-90:])
    lines[i] = l; n += 1
open(P, 'w').write('\n'.join(lines)); print(n, 'piano presets now use Morph')
