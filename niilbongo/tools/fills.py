"""1.0.12 tom fills, as a drummer plays them (Eetu: "many of the tom fills are way too fast", the toms should sound like real
playing and improve the grooves). grooves.py uses this for every drum-kit groove; Groove.h's Flair follows the same rules.

A fill is a list of notes (t, pad, velocity) over a window of W sixteenths that ends on a bar line; t counts sixteenths from the
window's start, and a triplet note sits on a third (2/3 is the second sixteenth triplet). Rules, from the toms prompt:
- speed: a hand moving to another drum waits at least 100 ms after its last note, the same drum at least 75 ms;
- subdivision by tempo: up to 100 BPM sixteenths and sextuplets, 100 to 140 sixteenths two to a drum, above 140 eighths, eighth
  triplets or sixteenth pairs on one drum;
- shapes: descending pairs, round the kit in triplets, tom-tom-kick triplets, floor tom with the kick, snare and toms with ghosts,
  space, pickups, plus each genre's own (techno rolls, trap triplet glides, synthwave gated runs, dnb answers, electro stabs,
  trance builds);
- every fill grows from 70-90 to an accent of 110-127 on its last note, and mostly descends to a floor tom.
"""
import math

KICK, SNARE = 0, 2
CHANGE_MS, SAME_MS = 100, 75
TOL = .5 # ms: a sextuplet at 100 BPM is 100 ms, not a hair under
EPS = 1e-6

def nine(kit):
    """the kit's nine toms, highest first: Hi Tom, Hi Tom 2, Mid Tom, Mid Tom 2, Low Tom, Low Tom 2, Low Tom 3, 4, 5"""
    return [14, 12, 11, 9, 7, 5] + ([50, 49, 48] if kit == 21 else [34, 33, 32])
TOM_NAMES = ["Hi Tom", "Hi Tom 2", "Mid Tom", "Mid Tom 2", "Low Tom", "Low Tom 2", "Low Tom 3", "Low Tom 4", "Low Tom 5"]

def real(t, swing):
    """where a note really sounds, in sixteenths: an odd sixteenth of the straight grid takes the groove's swing"""
    r = round(t)
    return t + swing if abs(t - r) < EPS and r % 2 else t
def ms(bpm): return 15000.0 / bpm
def gap(t0, t1, bpm, swing): return (real(t1, swing) - real(t0, swing)) * ms(bpm)

def walk(times, path, bpm, swing, per):
    """the drums for a run of hand notes: along the path, `per` notes to a drum. A hand moves to another drum only when it has
    100 ms, so where the notes come faster the note before the move is left out (a rest while the hand travels), and a note
    that would come back to the same drum in under 75 ms is left out too. The run is spread so that it ends on the path's
    last drum."""
    def run(n_drums):
        out, k, n = [], 0, 0
        for t in times:
            if out:
                g = gap(out[-1][0], t, bpm, swing)
                if n >= per and k + 1 < n_drums:
                    if g < CHANGE_MS - TOL: continue
                    k += 1; n = 0
                if g < SAME_MS - TOL: continue
            out.append((t, k)); n += 1
        return out
    groups = run(10 ** 6)[-1][1] + 1 if times else 0 # how many drums the run has time for
    used = run(min(groups, len(path)) if len(path) < groups else groups)
    G = max(1, used[-1][1] + 1) if used else 1
    return [(t, path[0] if G == 1 or len(path) == 1 else path[int(round(k * (len(path) - 1) / (G - 1)))]) for t, k in used]

def toms_path(rnd, n, end_rack=False):
    """n toms from high to low (indices into nine()), ending on a floor tom unless end_rack"""
    hi = rnd.choice((0, 0, 1, 2, 3)) if n > 1 else 0
    lo = rnd.choice((3, 4, 5)) if end_rack else rnd.choice((6, 7, 8))
    if n <= 1: return [lo]
    hi = min(hi, lo - 1)
    return [int(round(hi + (lo - hi) * k / (n - 1))) for k in range(n)]

def rise(notes, rnd, ghosts=()):
    """velocities: from 70-90 up to an accent on the last note (the ghost strokes stay ghosts)"""
    main = [i for i in range(len(notes)) if i not in ghosts]
    v0 = rnd.uniform(.56, .7); out = []
    for i, (t, d) in enumerate(notes):
        if i in ghosts: out.append((t, d, rnd.choice((.3, .35, .4)))); continue
        k = main.index(i); f = k / max(1, len(main) - 1)
        out.append((t, d, 1.0 if k == len(main) - 1 else min(.9, v0 + (.9 - v0) * f ** 1.2)))
    return out

def drums_for(kit, notes):
    T = nine(kit)
    return [(t, SNARE if d == "S" else KICK if d == "K" else T[d], v) for t, d, v in notes]

def grid(W, u, start=0.0):
    return [start + k * u for k in range(int((W - start) / u + EPS))]

def tri_u(bpm, per_ok=True):
    """the triplet note and how many to a drum: sextuplets where the tempo allows, else eighth triplets"""
    m = ms(bpm)
    if 2 / 3 * m >= CHANGE_MS - TOL: return 2 / 3, 1
    if 2 / 3 * m >= SAME_MS - TOL and per_ok: return 2 / 3, 2
    if 4 / 3 * m >= CHANGE_MS - TOL: return 4 / 3, 1
    return 4 / 3, 2

# ---------------------------------------------------------------- the shapes
def s_pairs(kit, W, bpm, swing, rnd):
    """descending pairs: two notes on each drum, high to low (the classic rock fill)"""
    if swing < 0: return s_triplets(kit, W, bpm, swing, rnd)
    if bpm <= 140: times, per = grid(W, 1), (1 if bpm <= 100 and rnd.random() < .35 else 2)
    elif rnd.random() < .5: times, per = grid(W, 2), 1 # eighths
    else: times, per = [b + i for b in range(0, W, 4) for i in (0, 1, 2)], 3 # a sixteenth pair and an eighth on each drum
    nd = math.ceil(len(times) / per); snare = rnd.random() < .5 and nd > 2
    path = (["S"] if snare else []) + toms_path(rnd, nd - snare)
    return rise(walk(times, path, bpm, swing, per), rnd)

def s_triplets(kit, W, bpm, swing, rnd):
    """round the kit in triplets"""
    u, per = tri_u(bpm)
    if per == 1 and u < 1 and rnd.random() < .4: per = 2
    times = grid(W, u); nd = math.ceil(len(times) / per)
    snare = rnd.random() < .35 and nd > 2
    path = (["S"] if snare else []) + toms_path(rnd, nd - snare)
    return rise(walk(times, path, bpm, swing, per), rnd)

def s_kicktom(kit, W, bpm, swing, rnd):
    """tom, tom, kick in triplets, the hands moving down a drum each time"""
    u = 2 / 3 if 2 / 3 * ms(bpm) >= SAME_MS else 4 / 3
    groups = max(1, int(W / (3 * u) + EPS)); path = toms_path(rnd, groups)
    notes = []
    for g in range(groups):
        t = W - (groups - g) * 3 * u
        notes += [(t, path[g]), (t + u, path[g]), (t + 2 * u, "K")]
    hand = rise([(t, d) for t, d in notes if d != "K"], rnd)
    foot = [(t, "K", .8) for t, d in notes if d == "K"]
    return sorted(hand + foot, key=lambda n: n[0])

def s_unison(kit, W, bpm, swing, rnd):
    """the floor tom with the kick into the downbeat, the snare joining on the last one"""
    u = 1 if bpm <= 120 and rnd.random() < .5 and swing >= 0 else 2
    floor = rnd.choice((6, 7, 8, 8)); times = grid(W, u)
    hand = rise([(t, floor) for t in times], rnd)
    out = hand + [(t, "K", min(1, v + .1)) for t, _, v in hand]
    out.append((times[-1], "S", 1.0))
    return sorted(out, key=lambda n: (n[0], str(n[1])))

def s_snaretom(kit, W, bpm, swing, rnd):
    """snare and toms: the right hand down the toms on the beat and the "and", the left hand's ghosts in between"""
    if swing < 0 or ms(bpm) * (1 - abs(swing)) < CHANGE_MS: return s_pairs(kit, W, bpm, swing, rnd)
    right = grid(W, 2); nd = math.ceil(len(right) / 2); path = toms_path(rnd, nd)
    notes = []
    for k, t in enumerate(right):
        notes.append((t, path[min(len(path) - 1, k // 2)]))
        if t + 1 < W - 1 and rnd.random() < .75: notes.append((t + 1, "S"))
    notes.sort(); ghosts = {i for i, (t, d) in enumerate(notes) if d == "S"}
    return rise(notes, rnd, ghosts)

def s_space(kit, W, bpm, swing, rnd):
    """space: one or two notes with rests, like the low floor tom on the "a" of four"""
    one = ms(bpm) * (1 - abs(swing)) >= CHANGE_MS
    tri = swing < 0
    opts = [[(W - 1, 8)], [(W - 1, rnd.choice((6, 7)))], [(W - 4, rnd.choice((2, 3, 4))), (W - 1, rnd.choice((7, 8)))]]
    if one and not tri: opts += [[(W - 2, rnd.choice((4, 5))), (W - 1, rnd.choice((7, 8)))], [(W - 3, "S"), (W - 1, 8)]]
    else: opts += [[(W - 3, rnd.choice((3, 4, 5))), (W - 1, rnd.choice((7, 8)))]]
    notes = [n for n in rnd.choice(opts) if n[0] >= 0]
    return rise(notes, rnd)

def s_pickup(kit, W, bpm, swing, rnd):
    """a two or three note pickup that starts off the beat"""
    if swing < 0: times = [W - 8 / 3, W - 4 / 3] if 4 / 3 * ms(bpm) >= CHANGE_MS - TOL else [W - 4 / 3]
    elif ms(bpm) * (1 - abs(swing)) >= CHANGE_MS - TOL: times = rnd.choice(([W - 3, W - 2, W - 1], [W - 2, W - 1], [W - 6, W - 3, W - 2, W - 1] if W >= 8 else [W - 3, W - 1]))
    else: times = rnd.choice(([W - 3, W - 1], [W - 6, W - 3, W - 1] if W >= 8 else [W - 3, W - 1]))
    path = toms_path(rnd, len(times))
    if len(times) > 2 and rnd.random() < .4: path[0] = "S"
    return rise(walk(times, path, bpm, swing, 1), rnd)

def s_roll(kit, W, bpm, swing, rnd):
    """techno: a rolling tom, sixteenths on one drum, down a drum each beat"""
    times = grid(W, 1 if ms(bpm) >= SAME_MS else 2); per = 4 if times and times[1] - times[0] == 1 else 2
    path = toms_path(rnd, math.ceil(len(times) / per))
    return rise(walk(times, path, bpm, swing, per), rnd)

def s_glide(kit, W, bpm, swing, rnd):
    """trap: eighth-note triplets down the toms, one drum each (the toms' pitch glide does the rest)"""
    u = 4 / 3; per = 1 if u * ms(bpm) >= CHANGE_MS else 2
    times = grid(W, u); path = toms_path(rnd, math.ceil(len(times) / per))
    return rise(walk(times, path, bpm, swing, per), rnd)

def s_gated(kit, W, bpm, swing, rnd):
    """synthwave: a big run down the toms in sixteenths"""
    if swing < 0: return s_triplets(kit, W, bpm, swing, rnd)
    u = 1 if ms(bpm) >= SAME_MS else 2; per = 1 if bpm <= 100 else 2
    times = grid(W, u); path = toms_path(rnd, math.ceil(len(times) / per))
    return rise(walk(times, path, bpm, swing, per), rnd)

def s_answer(kit, W, bpm, swing, rnd):
    """drum and bass, jungle: a short answer in eighths on the low toms"""
    times = rnd.choice(([W - 4, W - 2], [W - 2], [W - 6, W - 4, W - 2] if W >= 8 else [W - 4, W - 2], [W - 3, W - 1]))
    path = sorted(rnd.sample(range(4, 9), len(times))) if len(times) <= 5 else toms_path(rnd, len(times))
    return rise(walk(times, path, bpm, swing, 1), rnd)

def s_stab(kit, W, bpm, swing, rnd):
    """electro: tom stabs on the off-beats"""
    times = rnd.choice(([W - 2], [W - 6, W - 2] if W >= 8 else [W - 2], [W - 3, W - 1]))
    path = sorted(rnd.sample(range(0, 5), len(times)))
    return rise(walk(times, path, bpm, swing, 1), rnd)

def s_build(kit, W, bpm, swing, rnd):
    """trance: a sparse build in eighths on the low toms with the kick"""
    times = grid(W, 2); per = 2
    path = toms_path(rnd, math.ceil(len(times) / per))
    hand = rise(walk(times, path, bpm, swing, per), rnd)
    return sorted(hand + [(t, "K", .9) for t, _, _ in hand if round(t) % 4 == 0], key=lambda n: n[0])

SHAPES = {"pairs": s_pairs, "triplets": s_triplets, "kicktom": s_kicktom, "unison": s_unison, "snaretom": s_snaretom, "space": s_space,
          "pickup": s_pickup, "roll": s_roll, "glide": s_glide, "gated": s_gated, "answer": s_answer, "stab": s_stab, "build": s_build}
SAYS = {"pairs": "descending pairs", "triplets": "round the kit in triplets", "kicktom": "tom, tom, kick triplets", "unison": "floor tom with the kick",
        "snaretom": "snare and toms with ghost notes", "space": "a tom answer with space", "pickup": "a pickup off the beat", "roll": "a rolling tom",
        "glide": "triplet glide down the toms", "gated": "a big run down the toms", "answer": "an eighth-note answer on the low toms",
        "stab": "tom stabs on the off-beats", "build": "a tom build in eighths"}
# each genre's vocabulary, its signature shape first
VOCAB = {0: ("pickup", "pairs", "unison", "space"), 1: ("roll", "unison", "pickup", "pairs"), 2: ("build", "pickup", "pairs", "space"),
         3: ("answer", "space", "triplets", "pairs"), 4: ("answer", "triplets", "space", "pairs"), 5: ("space", "pickup", "snaretom", "pairs"),
         6: ("glide", "space", "pickup", "pairs"), 7: ("gated", "unison", "pickup", "triplets"), 8: ("stab", "pickup", "pairs", "snaretom"),
         9: ("snaretom", "pairs", "space", "pickup"), 10: ("space", "pickup", "pairs", "triplets"), 11: ("pairs", "kicktom", "unison", "pickup", "triplets"),
         20: ("pairs", "triplets", "kicktom", "unison", "snaretom", "pickup", "space"), 21: ("triplets", "pickup", "space", "kicktom"),
         22: ("unison", "kicktom", "triplets", "pairs")}

def make(shape, kit, W, bpm, swing, rnd):
    """the notes of a fill: [(t, pad, velocity)], t in sixteenths from the window's start"""
    notes = drums_for(kit, SHAPES[shape](kit, W, bpm, swing, rnd))
    return [(round(t * 3) / 3 if abs(t * 3 - round(t * 3)) < 1e-4 else t, p, round(v, 2)) for t, p, v in notes if 0 <= t < W - EPS]

def pick(kit, rnd, avoid=()):
    """a shape from the genre's vocabulary: the signature one most often"""
    voc = [s for s in VOCAB[kit] if s not in avoid] or list(VOCAB[kit])
    w = [3 if i == 0 and voc[0] == VOCAB[kit][0] else 1.5 for i in range(len(voc))]
    return rnd.choices(voc, w)[0]
