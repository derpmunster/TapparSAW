"""The ten checks of the 1.16 prompt, preset by preset, from the tables guitars116.py writes. Prints what fails, the worst first, and how many pass each check."""
import csv, json, math, statistics as st

ELECTRIC, ACOUSTIC, BASSG = (27, 28, 29), (7, 8, 25, 26, 30, 31, 32), 33
# presets whose use is space: they may ring and echo on (Part 1.5: only pads, ambient and dub presets are still heard a second after letting go)
SPACE = ('Ambient', 'Dub ', 'Shimmer', 'Rain', 'Drone', 'Swell', 'Echo', 'Reverse', 'Cathedral', 'Space', 'Freeze', 'Cloud', 'Dream', 'Glass', 'Bow', 'Wash', 'Haze', 'Aurora', 'Post Rock', 'Drifting', 'Delay', 'Surf', 'Hall')
def spacious(r): return r['cat'] in ('Pad', 'FX & Risers') or any(w in r['name'] for w in SPACE)
def f(r, k):
    try: return float(r[k])
    except (ValueError, TypeError, KeyError): return float('nan')
def group(r):  # neighbours: what a player would swap one for the other
    m = int(r['model']); fam = 'bass' if r['cat'] == 'Bass' else 'electric' if m in ELECTRIC else 'small' if m in (30, 31, 32) and r['cat'] == 'Plucks' and r['pat'] != '1' else 'acoustic'
    return (fam, 'pattern' if r['pat'] == '1' and r['cat'] != 'FX & Risers' else 'lead' if r['cat'] == 'Lead' else 'space' if r['cat'] in ('Pad', 'FX & Risers') else 'plain')
def checks(R, heard=None, rng=None):
    med = {}
    for r in R.values(): med.setdefault(group(r), []).append(f(r, 'loud'))
    med = {k: st.median(v) for k, v in med.items()}; out = {}
    for n, r in R.items():
        bass, m, sp, pat = r['cat'] == 'Bass', int(r['model']), spacious(r), r['pat'] == '1'; bad = {}
        lim = .3 if bass else .2 if m in ELECTRIC else .5  # a recorded bass is 33 dB down .2 s after its stop and 40 dB after .33: the string is never dead at once
        t = max(f(r, 'tail_lo'), f(r, 'tail_mid'))
        if t > lim + .005 and not sp: bad[2] = f'rings {t:.2f} s after letting go'
        if bass:
            q = []
            if f(r, 'low_off') < -3.6 or f(r, 'low_off') > 9: q.append(f"{f(r, 'low_off'):+.0f} dB under 120 Hz")  # no thinner than a real bass (the thinnest of seven keys is B1, whose second overtone lies just over 120 Hz, hence the half); fatter is the Low knob, which they asked for
            if f(r, 'f0_E1') < -12: q.append(f"low E's deepest tone {f(r, 'f0_E1'):.0f} dB")
            if f(r, 'f0_A1') < -6: q.append(f"A's {f(r, 'f0_A1'):.0f} dB")
            if q: bad[3] = ', '.join(q)
        elif f(r, 'sub') > -18: bad[3] = f"{f(r, 'sub'):.0f} dB of the note under 70 Hz"
        q = []
        if f(r, 'squeaks') > 0: q.append(f"{r['squeaks']} squeaks")
        if f(r, 'buzz_n') > 0: q.append(f"{r['buzz_n']} buzzes at normal strength")
        if f(r, 'buzz_h') > 2: q.append(f"{r['buzz_h']} of 32 hard notes buzz")
        if f(r, 'buzz_db') > -14.5: q.append(f"buzz {r['buzz_db']} dB")
        if q: bad[4] = ', '.join(q)
        if f(r, 'left1s') > -60 and not sp: bad[5] = f"{r['left1s']} dB left a second later"
        # short plucks and chops with silence between them sit by their peaks, not by their loudness
        d = f(r, 'loud') - med[group(r)]
        if abs(d) > 1.05 and group(r)[1] != 'space' and not (d < 0 and f(r, 'peak') > 1.15): bad[6] = f'{d:+.1f} dB against its neighbours'
        # brighter with force: a recorded classical guitar only by .3 dB from pp to ff, a banjo not at all
        fam = group(r)[0]; driven = f(r, 'drive') >= .4; pushed = .2 <= f(r, 'drive') < .4  # a clean amp turned up is halfway there; a driven amp levels the strokes: a recorded valve amp gave back .2 dB of 9, a fuzz pedal nothing or a little more for the softer stroke, an overdrive pedal 2.7
        if r['cat'] == 'FX & Risers' and driven: pass  # a scrape or a howl through an amp has one strength
        elif not (-1.2 if driven else 2.7 if pushed else 5) <= f(r, 'vel_lev') <= 16 or f(r, 'vel_bri') < (-4 if driven else -.5 if fam in ('acoustic', 'small') else 1): bad[7] = f"soft to hard {r['vel_lev']} dB louder, {r['vel_bri']} brighter"
        wide = 9 if r['cat'] == 'Pad' else 0  # under a pad's slow start, echo and chorus the last notes still sound; a pair of strings struck down and up in turn differs more than one string
        if not (.3 if driven else .5 if pushed else .7) <= f(r, 'same_lev') <= (3.4 if m in (26, 31) else 2.85) + wide or not (1 if driven else 1.6) <= f(r, 'same_bri') <= 4.6 + wide: bad[8] = f"the same note {r['same_lev']} dB, {r['same_bri']} dB brightness apart"
        if pat and r['cat'] != 'FX & Risers':  # rain and scrapes are effects, not riffs
            q = []  # loudest to softest: 24 recorded metal pieces through our lead amp keep 1.3 to 3.9 dB of it
            if f(r, 'alike') > 60: q.append(f"bars {r['alike']} % alike")
            if f(r, 'rhythms') < 4: q.append(f"{r['rhythms']} rhythms in 8 bars")
            if not (1.5 if driven else 3.5 if pushed else 5) <= f(r, 'dyn') <= 16: q.append(f"{r['dyn']} dB loudest to softest")
            if not 4 <= f(r, 'timing') <= 60: q.append(f"{r['timing']} ms off the grid")
            if q: bad[9] = ', '.join(q)
        if heard:
            # recorded reggae and ska chops get .007 to .08, with a keyboard or a knock before the guitar
            h = heard.get(n.replace(' ', '_').replace('/', '_'))
            muted, dead = f(r, 'mute') >= .48 or m == 32 and not pat, f(r, 'mute') > .8  # recorded palm-muted and dead notes get .02 to .19, with a knock, an effect or a keyboard before the guitar; single notes of a recorded banjo .02
            if h and not sp and (h['own'] < (.30 if bass else .01 if dead else .015 if muted or m == 32 and not pat else .03) or h['rank'] > 2 and not muted and not (pat and m in ELECTRIC)): bad[10] = f"heard as {h['top'][0][0]} {h['top'][0][1]:.2f}, itself {h['own']:.2f}"
        out[n] = bad
    return out
NAMES = {1: 'range', 2: 'stops', 3: 'low end', 4: 'noises', 5: 'room', 6: 'loudness', 7: 'soft to hard', 8: 'same note', 9: 'pattern', 10: 'heard as itself'}
def load(p): return {r['name']: r for r in csv.DictReader(open(p), delimiter='\t')}
def main(now, before, opt):
    R = load(now); H = json.load(open(opt['heard'])) if 'heard' in opt else None; C = checks(R, H)
    if 'cat' in opt: C = {n: b for n, b in C.items() if R[n]['cat'] == opt['cat']}
    if 'pat' in opt: C = {n: b for n, b in C.items() if R[n]['pat'] == opt['pat']}
    total = {k: sum(k in b for b in C.values()) for k in range(2, 11)}; print(len(C), 'presets;', sum(not b for b in C.values()), 'pass everything; failing:', ', '.join(f'{NAMES[k]} {v}' for k, v in total.items()))
    if before:
        B = load(before); HB = json.load(open(opt['heardbefore'])) if 'heardbefore' in opt else None; CB = checks(B, HB); new = [(n, k) for n, b in C.items() for k in b if n in CB and k not in CB[n] and (k != 10 or HB)]; gone = sum(k not in C[n] for n in C if n in CB for k in CB[n]); print('since the run before:', gone, 'faults gone,', len(new), 'new:', ', '.join(f'{n} ({NAMES[k]}: {C[n][k]})' for n, k in new[:12]))
    k = int(opt.get('show', 10))
    for n, b in sorted(C.items(), key=lambda q: -len(q[1]))[:k]: print(f"{n} [{R[n]['cat']}] {len(b)}: " + '; '.join(f'{b[i]}' for i in sorted(b)))
