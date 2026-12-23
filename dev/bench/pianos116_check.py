"""What the table of pianos116.py says about each of the nine checks: which presets fail, and by how much. `python3 dev/bench/pianos116_check.py <table.tsv> [--ranges]`."""
import csv, statistics as st, sys
# Presets whose idea is something else than a piano in a room, and what they may do for it that the others may not. They keep the cleaner piano underneath.
MOVES = {'Shimmer Piano', 'Frozen Felt', 'Lo-fi Grand', 'Study Felt', 'Disco Upright'}  # an effect or a tape that moves on purpose
OUT_OF_TUNE = {'Honky-Tonk', 'Tack Piano', 'Toy Grand'}
LAYERED = {'Saw Piano', 'Hybrid Grand', 'Piano Pad', 'Grand Chord Hit', 'Glass Felt', 'Shimmer Piano'}  # a second sound on top
FAR = {'Resonant Piano Drone', 'Grand Chord Hit', 'Memory Piano', 'Shimmer Piano', 'Dub Piano', 'Cinematic Grand', 'Frozen Felt', 'Piano Rain', 'Cinematic Felt', 'Stadium Piano'}  # a long hall is the idea
DRY = {'Piano Bass', 'Felt Low Keys', 'Garage Piano'}
BACKWARDS = {'Reverse Piano'}
KEYUP = {0: (-36, -23), 1: (-48, -30), 2: (-54, -32), 3: (-54, -40)}  # by microphone place: how far under the note the key coming up is
ROOM = {0: (-32, -19), 1: (-28, -13), 2: (-20, -10), 3: (-16, -9)}  # and how much of the room is heard
def fails(r, middle):
    f = lambda k: float(r[k]); n, mics, felt, out = r['name'], int(r['mics']), r['model'] == '6', {}
    def no(check, text): out.setdefault(check, []).append(text)
    if n not in MOVES | OUT_OF_TUNE | LAYERED:
        for k, most in (('wob_low', 1.), ('wob_mid', .6), ('wob_c4', .7)):
            if f(k) > most: no(1, f'{k} {f(k):.2f} cents')
    if n not in LAYERED and f('growl') > -40: no(2, f"growl {f('growl'):.0f} dB")
    if not -9 <= f('mud') <= (12 if felt else 9): no(2, f"low middle {f('mud'):.1f} dB")
    if not KEYUP[mics][0] <= f('keyup') <= KEYUP[mics][1]: no(3, f"key up {f('keyup'):.0f} dB")
    if n not in LAYERED:
        if not 1.25 <= f('bright') <= 2.6: no(4, f"loud over soft {f('bright'):.2f}")
        if not .15 <= f('same_ov') <= 1.5 or f('same_loud') > 1: no(5, f"overtones {f('same_ov'):.2f}, loudness {f('same_loud'):.1f} dB")
        if f('clears') > -35: no(6, f"clears {f('clears'):.0f} dB")
        for a, b, t in (('p_low', 'e_low', 'low'), ('p_mid', 'e_mid', 'middle'), ('p_high', 'e_high', 'high')):
            if r.get(a) and f(a) < f(b): no(9, f'{t}: electric')
        if r.get('top_mid') and r['top_mid'] != 'Piano' and n not in BACKWARDS: no(9, f"middle: {r['top_mid']}")
    if f('others') < -30: no(6, f"the pedal adds {f('others'):.0f} dB")
    lo, hi = ROOM[mics]
    if n not in DRY and not lo <= f('room') <= (hi + 2.5 if n in FAR else hi): no(7, f"room {f('room'):.1f} dB")
    if r['cat'] == '7' and r['own'] == '0' and abs(f('loud') - middle) > 1.05 and not (f('loud') < middle and f('peak') > 1.1): no(8, f"{f('loud') - middle:+.1f} dB")
    return out
def report(table, ranges=False):
    R = list(csv.DictReader(open(table), delimiter='\t')); middle = st.median(float(r['loud']) for r in R if r['cat'] == '7' and r['own'] == '0'); F = {r['name']: fails(r, middle) for r in R}
    if ranges:
        for c in [k for k in R[0] if k not in ('name', 'model', 'mics', 'cat', 'own') and not k.startswith('top_')]:
            v = sorted((float(r[c]), r['name']) for r in R if r[c] != ''); q = [x for x, _ in v]; print(f"{c:10s} from {q[0]:8.2f} ({v[0][1]}), tenth {q[len(q) // 10]:8.2f}, median {st.median(q):8.2f}, ninth {q[-len(q) // 10]:8.2f}, to {q[-1]:8.2f} ({v[-1][1]})")
    for n, f in F.items():
        if f: print(f'{n:22s}', '; '.join(f"{k}: {', '.join(v)}" for k, v in sorted(f.items())))
    print(f"{sum(not f for f in F.values())} of {len(F)} pass all nine;", ', '.join(f'check {k} {sum(k in f for f in F.values())}' for k in range(1, 10) if any(k in f for f in F.values())) or 'none fails'); return F
if __name__ == '__main__': report(sys.argv[1], '--ranges' in sys.argv)
