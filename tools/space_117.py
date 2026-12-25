"""1.17: more hall and echo for most presets. The owner, 12-25, from FL Studio: "Let's introduce more reverb and delay to most presets, in supersaw, a lot of presets are completely without this".

    python3 tools/space_117.py >> dev/run-117/taken.txt      then tools/sounds_117.py, tags_15.py and character_111.py as after every round. Once only: it makes a hall that is there bigger
    python3 tools/space_117.py --draft > /tmp/space.txt      the same as drafts (`Name@new|...`) for the listening page and the benches

A dry bass gets a small hall of air alone and a quiet echo without lows, as the acid basses have; a hall that is there grows by a sixth; a sound without an echo gets one with its lows cut.
Left as they are: what the owner took in 1.17 with a hall and an echo, effects and risers, the acoustic pianos' echo, sounds whose hall stands before a distortion, the brass, wind and string models."""
import os, re, sys
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__))]; os.chdir(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import rows_116 as R
from take_117 import defaults, number
BASS, SYNTH, LEAD, PAD, PLUCK, FX, VOICE, KEYS = range(8)
#        hall from nothing, at least, at most   echo from nothing   its time (3 = 1/8 dotted, 5 = 1/4)
WANT = {BASS: (.12, .1, .3, .06, 3), SYNTH: (.2, .2, .42, .13, 3), LEAD: (.22, .2, .4, .16, 3), PAD: (.32, .28, .5, .14, 5), PLUCK: (.24, .22, .45, .16, 3), VOICE: (.3, .26, .48, .12, 5), KEYS: (.2, .18, .4, .1, 3)}
rows, D = R.Rows(), defaults(); num = lambda n, k: rows.num(n, k, D[k])
heard = {l.lstrip('+').split('|')[0] for l in open('dev/run-117/taken.txt', encoding='utf-8') if '|' in l and l[0] != '#'}
GRANDS = {'Cinematic Grand', 'Hall of Keys', 'Shimmer Piano'}  # taken in the same hour with the hall they have
def space(n):
    r = rows.r[n]; cat = int(r['cat']); m = rows.model(n); out = {}
    if n == 'Init' or n in GRANDS or cat == FX or 12 <= m <= 24: return out
    order = re.match(r', "([A-Z]+)"', r['rest']); order = order[1] if order else 'DPCERX'
    fresh, least, most, echo, time = WANT[cat]; hall, had = num(n, 'RvMix'), num(n, 'DlMix'); guitar = '"Guitars"' in r['rest']
    if guitar: fresh, least, echo = (.08, .07, 0) if cat == BASS else (.15, .13, 0 if cat == PLUCK else .08)  # a player in a room; an echo would blur a rhythm
    if 'R' in order and 'D' in order and order.index('R') < order.index('D') and num(n, 'DistMix') > 0: return out
    if n in heard and hall >= .02 and had >= .02: return out  # what the owner took in 1.17 with a hall and an echo
    if hall < .02: out.update(RvMix=fresh, RvDecay=1.6 if cat == BASS else 2, RvSize=.7, RvDamp=.1, RvAir=.95 if cat == BASS else .85)
    else:
        new = min(max(hall * 1.16, least), max(most, hall))
        if new > hall + .004: out['RvMix'] = new
    if had < .02 and echo and not 4 <= m <= 6: out.update(DlMix=echo, DlFeed=.32, DlTime=time, DlFilter=3, DlCut=800 if cat == BASS else 500)
    elif had and had < echo: out['DlMix'] = echo
    return out
if __name__ == '__main__':
    draft = '--draft' in sys.argv
    if not draft: print('\n# 12-25, more hall and echo for most presets (tools/space_117.py)')
    for n in rows.names:
        s = space(n)
        if s: print(n + ('@new' if draft else '') + ''.join(f'|{k}={number(v)}' for k, v in s.items()))
