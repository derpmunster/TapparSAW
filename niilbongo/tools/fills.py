"""1.0.12 tom fills, as a drummer plays them (Eetu: "many of the tom fills are way too fast", the toms should sound like real
playing and improve the grooves). grooves.py uses this for every drum-kit groove; Groove.h's Flair follows the same rules.

A fill is a list of notes (t, pad, velocity) over a window of W sixteenths that ends on a bar line; t counts sixteenths from the
window's start, and a triplet note sits on a third (4/3 is the second eighth triplet).

Part 2b (Eetu on the first playing demo: "very rapid hits of multiple bongos", the breakbeat and jungle fills "not great"):
the fills breathe. The physical limits (100 ms to move to another drum, 75 ms on one) were used as a target; now
- tom notes are at least 150 ms apart, 125 ms for a pair on one drum or the last two notes into the crash;
- the note values follow the tempo: up to 90 BPM sixteenths and eighth triplets, 90 to 125 eighths and eighth triplets with a
  sixteenth pair on one drum, 125 to 150 eighths, above 150 eighths and quarters (eighth triplets only in metal); no sextuplets;
- at most 4 tom notes in a beat, 6 in two beats, 10 in a bar, on two or three drums (four in a bar); a two-beat fill rests for
  at least an eighth, except the rock pairs;
- fills sit on the six lower toms, Mid Tom 2 down to Low Tom 5. Hi Tom and Hi Tom 2 are at most one accent, the first note, and
  never in the break kits, House, Hip-Hop or Lo-fi; no tom above 200 Hz (Jazz 250) plays more than once; fills end on a floor tom;
- the break kits (DnB, Jungle, Electro, Breakbeat) fill with the snare: edits, ghost builds, a snare roll, a drop, and at most
  two low-tom notes;
- House fills are two to four low-tom notes at half the velocity.
Every fill grows to an accent on its last note.

Part 2c (Eetu on the 2b demo: "if anything the early grooves sound worse"). 647 fills by real drummers (the Groove MIDI
Dataset, measured only, never shipped) say 2b was stricter than playing: a fill has 4 to 6 tom notes on 2 or 3 drums, starts
on the high rack tom and ends on the floor tom, in sixteenths at 91-130 BPM, the move from tom to tom 136-175 ms at the median
with a third of them under 125 ms, and it gets louder in three fills out of four. So now
- a move to another drum takes at least 110 ms, a pair on one drum 85 ms, the last move into the crash 100 ms;
- sixteenths up to 136 BPM, eighths with sixteenth pairs on one drum above; eighth triplets wherever they are 110 ms apart;
- fills start on the high rack tom, the highest tom at or under 220 Hz (Jazz 270; still Mid Tom 2 down in the break kits,
  House, Hip-Hop and Lo-fi), most often right there, and run down to the floor tom about an octave under it (three to five
  toms lower, as a real kit spans); a tom above the high rack tom plays once at most, first;
- no fill is made to rest: the caps on tom notes (4 in a beat, 6 in two, 10 in a bar) leave the space.
"""
import math

KICK, SNARE, SROLL = 0, 2, 102 # 102: the snare's roll row (two thirty-second notes a step)
CHANGE_MS, SAME_MS = 100, 75   # what a hand can just do: the floor, never reached by a fill
GAP_MS, PAIR_MS, LAST_MS = 110, 85, 100 # part 2c: a move to another drum; a pair on one drum; the last move into the crash
TOL = .5 # ms
EPS = 1e-6
BREAK = (3, 4, 8, 9)           # DnB, Jungle, Electro, Breakbeat: the snare leads their fills
NO_TOP = BREAK + (0, 5, 10)    # no Hi Tom or Hi Tom 2 at all
LOWKIT = {0: 4}                # House fills: Low Tom down

def nine(kit):
    """the kit's nine toms, highest first: Hi Tom, Hi Tom 2, Mid Tom, Mid Tom 2, Low Tom, Low Tom 2, Low Tom 3, 4, 5"""
    return [14, 12, 11, 9, 7, 5] + ([50, 49, 48] if kit == 21 else [34, 33, 32])
TOM_NAMES = ["Hi Tom", "Hi Tom 2", "Mid Tom", "Mid Tom 2", "Low Tom", "Low Tom 2", "Low Tom 3", "Low Tom 4", "Low Tom 5"]

_HZ = {}
KIT_NAMES = {0: "House", 1: "Techno", 2: "Trance", 3: "DnB", 4: "Jungle", 5: "Hip-Hop", 6: "Trap", 7: "Synthwave", 8: "Electro", 9: "Breakbeat",
             10: "Lo-fi Chill", 11: "Pop Rock", 20: "GM Acoustic", 21: "Jazz", 22: "Metal"}
def hz(kit):
    """the nine toms' pitches in Hz, highest first (from kits.py)"""
    if kit not in _HZ:
        import kits
        _HZ[kit] = [l[0]["tune"] for l, fx in kits.nine(KIT_NAMES[kit])][::-1]
    return _HZ[kit]
def limit_hz(kit): return 270 if kit == 21 else 220
def top(kit):
    """the highest tom of the fills' default range, the drummer's high rack tom: the highest at or under 220 Hz (Jazz 270), Hi Tom 2
    at the highest (Mid Tom 2 in the break kits, House, Hip-Hop and Lo-fi)"""
    first = 3 if kit in NO_TOP else 1
    return max(LOWKIT.get(kit, first), next((i for i in range(first, 9) if hz(kit)[i] <= limit_hz(kit)), 8))
def floor_cap(kit):
    """1.0.13 (Eetu on Flair's GM Rock fill: "not akin to real playing... maybe toms being used"): the deepest tom a fill ends on is
    the floor tom a drummer has, about an octave under the high rack tom (three toms lower); Low Tom 4 and 5, the pads under a real
    kit, only in Metal's massive floors, Pop Rock's big floor and House's low lines. The break kits' snare fills keep theirs."""
    return 8 if kit in BREAK or kit == 22 else 7 if kit in (0, 11) else max(6, top(kit) + 3)
def fill_range(kit):
    """the toms a kit's fills use, high to low (indices into nine())"""
    return range(5 if kit in BREAK else top(kit), floor_cap(kit) + 1)
def cap(W): return 4 if W <= 4 else 6 if W <= 8 else 10
def max_drums(W): return 4 if W > 8 else 3

def real(t, swing):
    """where a note really sounds, in sixteenths: an odd sixteenth of the straight grid takes the groove's swing"""
    r = round(t)
    return t + swing if abs(t - r) < EPS and r % 2 else t
def ms(bpm): return 15000.0 / bpm
def gap(t0, t1, bpm, swing): return (real(t1, swing) - real(t0, swing)) * ms(bpm)
def need(same, last): return PAIR_MS if same else LAST_MS if last else GAP_MS
def ok_gap(t0, t1, bpm, swing, same, last=False): return gap(t0, t1, bpm, swing) >= need(same, last) - TOL

def walk(times, path, bpm, swing, per):
    """the drums for a run of hand notes along the path, at least `per` notes to a drum. The hand moves on when it has 110 ms
    (100 for the last note), stays for a pair when it has 85 ms, and otherwise leaves the note out (a rest while it
    travels). The run is spread over the path so that it ends on the path's last drum."""
    if not times: return []
    def run(n_drums):
        out, k, n = [], 0, 0
        for j, t in enumerate(times):
            if out:
                last = j == len(times) - 1
                if n >= per:
                    if not ok_gap(out[-1][0], t, bpm, swing, False, last): continue
                    k += 1; n = 0
                elif not ok_gap(out[-1][0], t, bpm, swing, True): continue
            out.append((t, k)); n += 1
        return out
    used = run(10 ** 6)
    G = used[-1][1] + 1
    return [(t, path[0] if G == 1 or len(path) == 1 else path[int(math.floor(k * (len(path) - 1) / (G - 1) + .5))]) for t, k in used]

def down(kit, rnd, n, W):
    """n toms (indices into nine()) from the high rack tom down to the floor tom. A drummer's toms span about an octave, three to
    five of the nine, so a fill ends three to five toms under where it starts; it starts at the kit's high rack tom most often.
    Of the choices, the toms this kit's fills have played least (the library uses every tom of the fills' range)."""
    n = max(1, min(n, max_drums(W))); t0 = top(kit)
    least = lambda c: min(c, key=lambda i: (_WAY.get((kit, i), 0), rnd.random()))
    hi = t0 if rnd.random() < .7 else least(range(t0 + 1, min(t0 + 4, 7)))
    lo = least([i for i in range(hi + 3, hi + 6) if i <= 8] or [8])
    if lo > floor_cap(kit): lo = floor_cap(kit); hi = min(hi, max(t0, lo - 3)) # 1.0.13: no deeper than the kit's floor tom
    if n == 1: hi = lo
    n = min(n, lo - hi + 1)
    mid = sorted(range(hi + 1, lo), key=lambda i: (_WAY.get((kit, i), 0), rnd.random()))[:max(0, n - 2)] # the drums between
    path = [hi] + sorted(mid) + ([lo] if n > 1 else [])
    for i in path: _WAY[(kit, i)] = _WAY.get((kit, i), 0) + 1
    return path
_WAY = {}

def accent(kit, rnd, p=.2):
    """now and then a fill opens with one note on a higher tom, at most 250 Hz (Jazz 330), never in the break kits, House, Hip-Hop
    or Lo-fi"""
    ok = [i for i in range(0, top(kit)) if hz(kit)[i] <= (330 if kit == 21 else 250)]
    if kit in NO_TOP or not ok or rnd.random() >= p: return None
    return rnd.choice(ok)

def with_accent(kit, rnd, times, path, bpm, swing, per, W):
    """walk(), and maybe a single higher tom on the first note"""
    a = accent(kit, rnd) if len(times) >= 3 else None
    if a is None: return walk(times, path, bpm, swing, per)
    path = [d for d in path if d != "S"][-(max_drums(W) - 1):]
    rest = [t for t in times[1:] if ok_gap(times[0], t, bpm, swing, False)]
    return [(times[0], a)] + walk(rest, path, bpm, swing, per)

def rise(notes, rnd, ghosts=()):
    """velocities: from 66-80 % up to an accent on the last note (the ghost strokes stay ghosts). Real drummers' fills (647, measured)
    start at a median 76 % and end at 91 %, the toms at 94 % of the snare's velocity: 1.0.12 third pass (Eetu: "dynamics are still a
    bit off") lifted the start from 56-70 %, which left a fill's first notes some 5 dB under the groove"""
    main = [i for i in range(len(notes)) if i not in ghosts]
    v0 = rnd.uniform(.66, .8); out = []
    for i, (t, d) in enumerate(notes):
        if i in ghosts: out.append((t, d, rnd.choice((.3, .35, .4)))); continue
        k = main.index(i); f = k / max(1, len(main) - 1)
        out.append((t, d, 1.0 if k == len(main) - 1 else min(.9, v0 + (.9 - v0) * f ** 1.2)))
    return out

def drums_for(kit, notes):
    T = nine(kit)
    return [(t, SNARE if d == "S" else SROLL if d == "R" else KICK if d == "K" else -1 if d == "D" else T[d], v) for t, d, v in notes]

def grid(W, u, start=0.0):
    return [start + k * u for k in range(int((W - start) / u + EPS))]
def straight_u(bpm): return 1 if ms(bpm) >= GAP_MS - TOL else 2 # sixteenths up to 136 BPM, eighths above
def pair16(bpm, swing, W): return gap(W - 2, W - 1, bpm, swing) >= PAIR_MS - TOL # a sixteenth pair into the crash
def trip8(bpm, kit): return 4 / 3 * ms(bpm) >= GAP_MS - TOL # eighth triplets, wherever they leave time to move

# ---------------------------------------------------------------- the shapes
def s_pairs(kit, W, bpm, swing, rnd):
    """descending pairs: two notes on each drum, high to low (the classic rock fill)"""
    if swing < 0: return s_triplets(kit, W, bpm, swing, rnd)
    if straight_u(bpm) == 1: times = list(range(W - min(cap(W), W), W)) # sixteenths, starting late enough to keep to the cap
    else:
        times = grid(W, 2)
        if W >= 8 and pair16(bpm, swing, W): times.append(W - 1)       # a sixteenth pair on the last drum into the crash
    nd = math.ceil(len(times) / 2); snare = rnd.random() < .35 and nd > 2
    path = (["S"] if snare else []) + down(kit, rnd, nd - snare, W)
    return rise(walk(times, path, bpm, swing, 2), rnd)

def s_triplets(kit, W, bpm, swing, rnd):
    """round the kit in eighth triplets; at a quicker tempo swung eighths, a pair across each beat"""
    if trip8(bpm, kit): times = grid(W, 4 / 3)
    elif 4 / 3 * ms(bpm) >= PAIR_MS - TOL: times = sorted(b + o for b in range(0, W, 4) for o in (0, 8 / 3))
    else: times = grid(W, 8 / 3) # quarter-note triplets
    times = [t for t in times if t < W - EPS]
    times = times[-cap(W):]
    per = 1 if len(times) < 2 or gap(times[0], times[1], bpm, swing) >= GAP_MS - TOL else 2
    nd = max(2, math.ceil(len(times) / max(per, 2)))
    snare = rnd.random() < .3 and nd > 2
    path = (["S"] if snare else []) + down(kit, rnd, nd - snare, W)
    return rise(with_accent(kit, rnd, times, path, bpm, swing, per, W), rnd)

def s_kicktom(kit, W, bpm, swing, rnd):
    """tom, tom, kick in eighth triplets, the hands moving down a drum each time"""
    u = 4 / 3
    if u * ms(bpm) < PAIR_MS - TOL: return s_unison(kit, W, bpm, swing, rnd)
    groups = max(1, int(W / (3 * u) + EPS)); path = down(kit, rnd, groups, W)
    while len(path) < groups: path.append(path[-1])
    notes = []
    for g in range(groups):
        t = W - (groups - g) * 3 * u
        notes += [(t, path[g]), (t + u, path[g]), (t + 2 * u, "K")]
    hand = rise([(t, d) for t, d in notes if d != "K"], rnd)
    foot = [(t, "K", .8) for t, d in notes if d == "K"]
    return sorted(hand + foot, key=lambda n: n[0])

def s_unison(kit, W, bpm, swing, rnd):
    """the floor tom with the kick into the downbeat, the snare joining on the last one. 1.0.13 (Eetu on Flair's Metal fill, four
    eighths on one tom with the kick: "too machine-like"): the hands come down to it, the first strokes on a tom above the floor"""
    floor = min(floor_cap(kit), rnd.choice((6, 7, 8, 8)))
    if W >= 16: times = [0, 4, 8, 10, 12, 14]
    elif W >= 8: times = [2, 4, 6] if rnd.random() < .6 else [0, 2, 6]
    else: times = [0, 2]
    up = max(top(kit), floor - 2)
    path = {2: [up, floor], 3: [up, floor, floor], 6: [up, up, floor - 1, floor - 1, floor, floor]}[len(times)]
    hand = rise(list(zip(times, path)), rnd)
    out = hand + [(t, "K", min(1, v + .1)) for t, _, v in hand]
    out.append((times[-1], "S", 1.0))
    return sorted(out, key=lambda n: (n[0], str(n[1])))

def s_snaretom(kit, W, bpm, swing, rnd):
    """snare and toms: the right hand down the toms on the eighths, the left hand's ghosts in between (slow grooves only)"""
    if swing < 0 or gap(2, 3, bpm, swing) < GAP_MS - TOL or gap(3, 4, bpm, swing) < GAP_MS - TOL: # too quick for the ghosts: pairs after a rest
        return [n for n in s_pairs(kit, W, bpm, swing, rnd) if W < 8 or n[0] >= 2]
    right = [t for t in grid(W, 2) if t >= (2 if W >= 8 else 0)]
    path = down(kit, rnd, min(3, len(right)), W)
    notes = [(t, path[min(len(path) - 1, k * len(path) // len(right))]) for k, t in enumerate(right)]
    for t in right[:-1]:
        if rnd.random() < .75: notes.append((t + 1, "S"))
    notes.sort(key=lambda n: n[0]); ghosts = {i for i, (t, d) in enumerate(notes) if d == "S"}
    return rise(notes, rnd, ghosts)

def s_space(kit, W, bpm, swing, rnd):
    """space: one or two notes with rests, like the low floor tom on the "a" of four"""
    t0 = top(kit)
    opts = [[(W - 1, 8)], [(W - 1, rnd.choice((6, 7)))], [(W - 4, rnd.choice(range(t0, 6))), (W - 1, rnd.choice((7, 8)))],
            [(W - 3, "S"), (W - 1, rnd.choice((7, 8)))] if swing >= 0 else [(W - 8 / 3, "S"), (W - 4 / 3, 8)]]
    if swing >= 0 and pair16(bpm, swing, W): opts.append([(W - 2, rnd.choice(range(t0, 6))), (W - 1, rnd.choice((7, 8)))])
    return rise([n for n in rnd.choice(opts) if n[0] >= 0], rnd)

def s_pickup(kit, W, bpm, swing, rnd):
    """a two or three note pickup that starts off the beat, going down"""
    if swing < 0: times = [W - 8 / 3, W - 4 / 3] if 4 / 3 * ms(bpm) >= PAIR_MS - TOL else [W - 8 / 3]
    elif straight_u(bpm) == 1: times = rnd.choice(([W - 3, W - 2, W - 1], [W - 3, W - 1], [W - 6, W - 3, W - 1] if W >= 8 else [W - 3, W - 1]))
    else: times = rnd.choice(([W - 3, W - 1], [W - 6, W - 3, W - 1] if W >= 8 else [W - 3, W - 1]))
    path = down(kit, rnd, len(times), W)
    if len(times) > 2 and rnd.random() < .35: path[0] = "S"
    return rise(with_accent(kit, rnd, times, path, bpm, swing, 1, W), rnd)

def s_roll(kit, W, bpm, swing, rnd):
    """techno: a rolling tom in dotted eighths, a tom lower at the end"""
    times = [t for t in (W - 14, W - 11, W - 8, W - 5, W - 2) if t >= 0][-cap(W):]
    if W <= 4: times = [W - 4, W - 1]
    path = down(kit, rnd, 2, W)
    return rise(walk(times, path, bpm, swing, max(1, len(times) - 1)), rnd)

def s_glide(kit, W, bpm, swing, rnd):
    """trap: eighth-note triplets down the toms (the toms' pitch glide does the rest), a pair on each drum where the tempo asks"""
    times = grid(W, 4 / 3)[-cap(W):]
    per = 1 if 4 / 3 * ms(bpm) >= GAP_MS - TOL else 2
    if per == 1 and W >= 8: times = times[2:] # a rest to start
    path = down(kit, rnd, 3, W)
    return rise(walk(times, path, bpm, swing, per), rnd)

def s_gated(kit, W, bpm, swing, rnd):
    """synthwave: a big run down the toms"""
    if swing < 0: return s_triplets(kit, W, bpm, swing, rnd)
    if straight_u(bpm) == 1: times = list(range(W - min(cap(W), W), W))
    else:
        times = [t for t in grid(W, 2) if t >= (2 if W == 8 else 0)]
        if pair16(bpm, swing, W): times.append(W - 1)
    times = times[-cap(W):]
    path = down(kit, rnd, max_drums(W), W)
    return rise(with_accent(kit, rnd, times, path, bpm, swing, 1, W), rnd)

def s_build(kit, W, bpm, swing, rnd):
    """trance: a sparse build in eighths on the low toms with the kick"""
    times = [t for t in grid(W, 2) if t >= (2 if W >= 8 else 0)][-cap(W):]
    path = down(kit, rnd, 2, W)
    hand = rise(walk(times, path, bpm, swing, 2), rnd)
    return sorted(hand + [(t, "K", .9) for t, _, _ in hand if round(t) % 4 == 0], key=lambda n: n[0])

def s_stab(kit, W, bpm, swing, rnd):
    """electro: one or two tom stabs on the off-beats"""
    times = rnd.choice(([W - 2], [W - 6, W - 2] if W >= 8 else [W - 2], [W - 3, W - 1]))
    t0 = top(kit); path = sorted(rnd.sample(range(t0, 9), len(times)))
    return rise(walk(times, path, bpm, swing, 1), rnd)

# the break kits: the snare leads
def s_edit(kit, W, bpm, swing, rnd):
    """a snare edit: the last beat or two of the break chopped up, the sixteenths growing into the downbeat"""
    if W >= 8: times = rnd.choice(([W - 8, W - 7, W - 4, W - 3, W - 2, W - 1], [W - 8, W - 5, W - 3, W - 2, W - 1], [W - 6, W - 4, W - 3, W - 2, W - 1]))
    else: times = rnd.choice(([W - 4, W - 3, W - 2, W - 1], [W - 4, W - 2, W - 1], [W - 3, W - 2, W - 1]))
    v0 = rnd.uniform(.45, .55)
    return [(t, "S", max(.9 if backbeat(W, t) else 0, round(v0 + (1 - v0) * (k / max(1, len(times) - 1)) ** 1.3, 2))) for k, t in enumerate(times)]
def backbeat(W, t): return round(W - t) % 8 == 4 and abs(t - round(t)) < EPS # beat 2 or 4 of the bar (the window ends on a bar line)

def s_ghosts(kit, W, bpm, swing, rnd):
    """a ghost build: three to five snare ghosts, then one accent"""
    n = rnd.choice((3, 4, 5)) if W >= 8 else 3
    slots = [t for t in range(max(0, W - 6), W - 1) if t % 2 or rnd.random() < .3][-n:]
    hit = W - 1 if rnd.random() < .6 else W - 2
    slots = [t for t in slots if t < hit][-n:]
    if slots and slots[0] < W - 4 < hit and W - 4 not in slots: slots = sorted(slots + [W - 4]) # the backbeat stays in it
    return [(t, "S", .9 if backbeat(W, t) else rnd.choice((.25, .3, .35, .4))) for t in slots] + [(hit, "S", 1.0)]

def s_answer(kit, W, bpm, swing, rnd):
    """the snare plays, then one or two low toms answer it on the "and" and the "a" of four"""
    s = W - 4
    opts = [[W - 2], [W - 1]]
    if pair16(bpm, swing, W): opts.append([W - 2, W - 1])
    if gap(W - 3, W - 1, bpm, swing) >= GAP_MS - TOL and gap(s, W - 3, bpm, swing) >= GAP_MS - TOL: opts.append([W - 3, W - 1])
    times = rnd.choice(opts)
    path = sorted(rnd.sample(range(5, 9), len(times)))
    return [(t, d, .9 if d == "S" else v) for t, d, v in rise([(s, "S")] + walk(times, path, bpm, swing, 1), rnd)] # the backbeat as it was

def s_sroll(kit, W, bpm, swing, rnd):
    """drum and bass, jungle: a snare roll in thirty-seconds into the downbeat, now and then a floor tom to end it"""
    if rnd.random() < .5 and gap(W - 2.5, W - 1, bpm, 0) >= PAIR_MS - TOL: # after the backbeat: a short roll, then the floor tom
        return [(W - 3, "R", .6), (W - 1, rnd.choice((7, 8)), 1.0)]
    n = rnd.choice((2, 3)) if W >= 4 else 2
    return [(W - n + k, "R", round(.45 + .45 * k / max(1, n - 1), 2)) for k in range(n)]

def s_drop(kit, W, bpm, swing, rnd):
    """a drop: the last beat with only the kick, or nothing at all, then the crash"""
    return [(W - 4, "K", .9)] if rnd.random() < .6 else [(W - 4, "D", 0)]

SHAPES = {"pairs": s_pairs, "triplets": s_triplets, "kicktom": s_kicktom, "unison": s_unison, "snaretom": s_snaretom, "space": s_space,
          "pickup": s_pickup, "roll": s_roll, "glide": s_glide, "gated": s_gated, "build": s_build, "stab": s_stab,
          "edit": s_edit, "ghosts": s_ghosts, "answer": s_answer, "sroll": s_sroll, "drop": s_drop}
SAYS = {"pairs": "descending pairs", "triplets": "round the toms in triplets", "kicktom": "tom, tom, kick triplets", "unison": "floor tom with the kick",
        "snaretom": "snare and toms with ghost notes", "space": "a tom answer with space", "pickup": "a pickup off the beat", "roll": "a rolling tom",
        "glide": "triplet glide down the toms", "gated": "a big run down the toms", "build": "a tom build in eighths", "stab": "tom stabs on the off-beats",
        "edit": "a snare edit", "ghosts": "snare ghosts building to an accent", "answer": "the snare, then a low tom answer",
        "sroll": "a snare roll", "drop": "a drop (the last beat empty)"}
# each genre's vocabulary, its signature shape first
VOCAB = {0: ("pickup", "pairs", "unison", "space"), 1: ("roll", "unison", "pickup", "pairs"), 2: ("build", "pickup", "pairs", "space"),
         3: ("answer", "edit", "ghosts", "sroll", "drop"), 4: ("sroll", "answer", "edit", "ghosts", "drop"), 5: ("space", "pickup", "snaretom", "pairs"),
         6: ("glide", "space", "pickup", "pairs"), 7: ("gated", "unison", "pickup", "triplets"), 8: ("stab", "edit", "answer", "ghosts", "drop"),
         9: ("edit", "ghosts", "answer", "drop"), 10: ("space", "pickup", "pairs", "triplets"), 11: ("pairs", "kicktom", "unison", "pickup", "triplets"),
         20: ("pairs", "triplets", "kicktom", "unison", "snaretom", "pickup", "space"), 21: ("triplets", "pickup", "space", "kicktom"),
         22: ("unison", "kicktom", "triplets", "pairs")}
SNARE_LED = ("edit", "ghosts", "sroll", "drop") # these land with the crash in the break kits

def hand_of(notes, bpm, swing):
    """the hand notes of a fill in time order as (ms, sixteenth, pad, velocity), a roll step as its two thirty-seconds (not swung)"""
    out = []
    for t, p, v in notes:
        if p in (KICK, -1): continue
        out += [(t * ms(bpm), t, SNARE, v), ((t + .5) * ms(bpm), t + .5, SNARE, v)] if p == SROLL else [(real(t, swing) * ms(bpm), t, p, v)]
    return sorted(out)

def tidy(kit, notes, W, bpm, swing):
    """the rules as a last word: a note that comes too soon after the one before goes (never the last), the cap on tom notes"""
    toms = set(nine(kit))
    out = sorted(notes, key=lambda n: (n[0], n[1]))
    for _ in range(6):
        hand = [n for n in out if n[1] not in (KICK, -1)]
        drop = None
        for k, (a, b) in enumerate(zip(hand, hand[1:])):
            if b[0] - a[0] < EPS or (a[1] not in toms and b[1] not in toms): continue
            ta = (a[0] + .5) * ms(bpm) if a[1] == SROLL else real(a[0], swing) * ms(bpm)
            g = real(b[0], swing) * ms(bpm) - ta
            if g < need(a[1] == b[1], k + 2 == len(hand)) - TOL: drop = a; break
        if drop is None: break
        out.remove(drop)
    tn = [n for n in out if n[1] in toms]
    for n in tn[:max(0, len(tn) - (2 if kit in BREAK else cap(W)))]: out.remove(n)
    return out

MACHINE = (1, 2, 6, 7, 8) # Techno, Trance, Trap, Synthwave, Electro: programmed, the accents exact
def hands(kit, notes):
    """1.0.13 (Eetu on the batch 1 demo: the fills "too machine-like", "change dynamics"): two hands play a fill, not a ramp. The
    strokes alternate, the second hand some 15 % softer, a move to another drum lands a little harder, and no two strokes are quite
    alike (the machine genres keep exact accents). Ghost strokes and the kick stay; the last note stays the loudest. The dice are the
    fill's own (seeded from its notes), so the shapes and drums the library picks do not move."""
    seed = kit * 7919 + sum((i + 1) * (int(round(t * 12)) * 131 + p) for i, (t, p, v) in enumerate(notes))
    r = __import__("random").Random(seed)
    hand = sorted((t, p, v) for t, p, v in notes if p not in (KICK, -1))
    if len(hand) < 2: return notes
    top_v = hand[-1][2]; out = {}; left = True; prev = None; at = None
    for k, (t, p, v) in enumerate(hand):
        if at is None or abs(t - at) > EPS: left = not left; at = t
        if k == len(hand) - 1 or v < .45: out[(t, p)] = v; prev = p; continue
        nv = v * (.85 if left else 1) * (1.06 if prev is not None and p != prev else 1) + (.015 if kit in MACHINE else .04) * r.uniform(-1, 1)
        out[(t, p)] = round(min(nv, max(v, min(.95, top_v - .03))) if nv > v else max(.3, nv), 2); prev = p
    return [(t, p, out.get((t, p), v)) for t, p, v in notes]

def make(shape, kit, W, bpm, swing, rnd):
    """the notes of a fill: [(t, pad, velocity)], t in sixteenths from the window's start (pad -1: the drop's empty beat)"""
    notes = drums_for(kit, SHAPES[shape](kit, W, bpm, swing, rnd))
    notes = [(round(t * 3) / 3 if abs(t * 3 - round(t * 3)) < 1e-4 else t, p, round(v, 2)) for t, p, v in notes if 0 <= t < W - EPS]
    notes = tidy(kit, notes, W, bpm, swing)
    if shape not in ("sroll", "drop"): notes = hands(kit, notes)
    if kit == 0: notes = [(t, p, round(.25 + .25 * v, 2) if p != KICK else v) for t, p, v in notes] # House: low and soft
    return notes

def pick(kit, rnd, avoid=()):
    """a shape from the genre's vocabulary: the signature one most often"""
    voc = [s for s in VOCAB[kit] if s not in avoid] or list(VOCAB[kit])
    w = [3 if i == 0 and voc[0] == VOCAB[kit][0] else 1.5 for i in range(len(voc))]
    return rnd.choices(voc, w)[0]

def faults(kit, W, notes, bpm, swing, shape=""):
    """what a fill breaks of the part 2b rules (an empty list: none). notes: (t, pad, velocity), t from the window's start"""
    T = nine(kit); idx = {p: i for i, p in enumerate(T)}; out = []
    hand = hand_of(notes, bpm, swing); toms = [n for n in hand if n[2] in idx]
    at = [] # the notes by time: two at once are both hands
    for n in hand:
        if at and n[0] - at[-1][0] < 1e-3: at[-1][2].add(n[2])
        else: at.append((n[0], n[1], {n[2]}))
    for k, (a, b) in enumerate(zip(at, at[1:])):
        g = b[0] - a[0]
        if not (a[2] | b[2]) & set(idx) or shape == "written": continue # the hand-written snare builds end on the snare and a floor tom at once
        same = bool(a[2] & b[2])
        if g < need(same, k + 2 == len(at)) - TOL: out.append("gap %.0f ms at %.2f" % (g, a[1]))
        elif same and g < GAP_MS - TOL and k and at[k - 1][2] & a[2] & b[2] and a[0] - at[k - 1][0] < GAP_MS - TOL: out.append("three on one drum at %.2f" % a[1])
    for m, t, p, v in toms:
        if abs(t - round(t)) > EPS and round(t * 3) % 4: out.append("sixteenth triplet at %.2f" % t)
    if kit in NO_TOP and any(idx[n[2]] < 2 for n in toms): out.append("Hi Tom or Hi Tom 2 in a kit that keeps them out")
    over = [k for k, n in enumerate(toms) if idx[n[2]] < top(kit)]
    if len(over) > 1 or (over and over[0] != 0): out.append("a tom above the high rack tom %d times, not first" % len(over))
    if len(toms) > (2 if kit in BREAK else cap(W)): out.append("%d tom notes" % len(toms))
    if len({n[2] for n in toms}) > max_drums(W): out.append("%d drums" % len({n[2] for n in toms}))
    return out
