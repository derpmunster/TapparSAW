# The third set of variations (1.1.0, point 7 of the list Eetu picked from): 174 older ones played their Main again, had an intro without its
# kick, or a half time whose clap stayed on two and four. They are hidden now and stay for the projects that play them (REPLACED: number and
# label), and these take their places in the menu. Each is made from its finished Main, so it has its touch, its levels and its phrase.
# A new number is 24576 + groove * 8 + the place in the family that the old one has. grooves.py calls make() at its end.
FIRST = 24576
ns = V = KP = hits = put = digit = ALL = None # what grooves.py knows, see make()
val = lambda c: V.get(c, 0)
def pad(kit, p): return KP[kit][2][p % 100]
def role(kit, p): return pad(kit, p)[1]
def drum(kit): return KP[kit][1] != 1
def soft(row, f): return ''.join(digit(max(.1, min(1, V[c] * f))) if c in V else c for c in row)
def loud(row): return max((val(c) for c in row), default=0)
def back(kit, p): return role(kit, p) in ('snare', 'clap') and not any(w in pad(kit, p)[0] for w in ('Ghost', 'Drag', 'Roll'))
def rows(parts, kit, *r): return [p for p in parts if p < 100 and role(kit, p) in r]
def strokes(parts): # what one hears change: which pad on which step
    return {(p % 100, i * (2 if p >= 300 else 3)) for p, r in parts.items() for i, c in enumerate(r) if c in V}
def without(row, dead, per=1): return ''.join('-' if dead(i / per) else c for i, c in enumerate(row))

def halftime(g):
    num, kit, name, bpm, swing, steps, parts = g; bars = steps // 16; out = {}
    B = [p for p in parts if p < 100 and (back(kit, p) or (kit in (20, 21) and 'Stick' in pad(kit, p)[0]))]; K = rows(parts, kit, 'kick')
    three = sum(any(val(parts[p][b * 16 + 8]) >= .5 for p in B) for b in range(bars)); two = sum(any(val(parts[p][b * 16 + i]) >= .5 for p in B for i in (4, 12)) for b in range(bars))
    slow = three >= .75 * bars and two <= .25 * bars # it is in half time already, so this is half of that: the backbeat once in two bars
    span = 32 if slow and bars >= 2 else 16; at = [s for s in range(0, steps, span)]; q = 16 if span == 32 else 8
    strong = {p: max((val(c) for c in parts[p]), default=0) for p in B}; lead = [p for p in B if strong[p] >= .5 and sum(val(c) >= .5 for c in parts[p]) >= max(1, bars / 2)] or sorted(B, key=lambda p: -strong[p])[:1] or [2]
    lead = sorted(lead, key=lambda p: -strong.get(p, .9))[:2]
    for p, r in parts.items():
        per = 1.5 if p >= 300 else 1; x = role(kit, p)
        if p % 100 in K: continue
        if back(kit, p) or p in B: # its soft strokes stay where they lead into the new backbeat or follow it
            s = without(r, lambda i, r=r, per=per: val(r[int(i * per)]) >= .45 or (i % span) not in (q - 1, q + 2, q + 7), per) if p < 100 else '-' * len(r)
            out[p] = s
        elif x == 'tom': out[p] = without(r, lambda i: i < steps - 4, per)
        elif x in ('hat', 'ride') and p < 100 and (slow or bpm >= 150) and hits(r) > 4 * bars: out[p] = without(r, lambda i: i % 2 != 0)
        elif x in ('hat',) and p >= 100 and (slow or bpm >= 150): continue
        else: out[p] = r
    for j, p in enumerate(lead):
        s = out.get(p, '-' * steps)
        for a in at: s = put(s, a + q, 'X' if j == 0 and not slow else '9' if j == 0 else '7')
        out[p] = s
    kick = max(K, key=lambda p: hits(parts[p]), default=0); m = parts.get(kick, '-' * steps); s = '-' * steps
    for n, a in enumerate(at): # one, the "and" of three (at half the speed when it was slow already), and in every other phrase a pickup of its own
        s = put(s, a, 'X' if n == 0 else '9')
        for i in ((20,) if span == 32 else (11 if swing < 0 else 10,)): s = put(s, a + i, '8')
        own = [i for i in range(q + 3, span) if val(m[a + i]) and i % 4 and i not in (20, 10, 11, 9)]
        if own and n % 2: s = put(s, a + own[-1], '6')
        early = [i for i in range(2, q - 1) if val(m[a + i]) and i % 4 in (2, 3)]
        if early and n % 2: s = put(s, a + early[-1], '6')
    out[kick] = s
    for p in K: # a second kick (a sub, a room) goes with the first one, as in the Main
        if p == kick: continue
        both = sum(1 for i in range(steps) if val(parts[p][i]) and val(m[i])); share = both / max(1, hits(parts[p]))
        if share > .6: out[p] = ''.join(digit(V[c] * max(.3, loud(parts[p]))) if c in V and (i % span == 0 or hits(parts[p]) > .7 * hits(m)) else '-' for i, c in enumerate(s))
    return out
def intro(g):
    num, kit, name, bpm, swing, steps, parts = g; out = dict(ALL[4096 + num * 8 + 3][6]); K = rows(parts, kit, 'kick')
    for p in K: out[p] = soft(parts[p], .85)
    return out
def halves(r, every=2): return ''.join(r[b + 8:b + 16] + r[b:b + 8] if b // 16 % every == 1 else r[b:b + 16] for b in range(0, len(r), 16)) # every other bar begins with its second half
def swap(a, b, where): return ''.join(y if where(i) else x for i, (x, y) in enumerate(zip(a, b))), ''.join(x if where(i) else y for i, (x, y) in enumerate(zip(a, b)))
def tile(g, to=64):
    k = to // g[5]; return (*g[:5], g[5] * k, {p: r * k for p, r in g[6].items()}) if g[5] < to and to % g[5] == 0 else g
def variation(g):
    for much in (0, 1, 2):
        v = vary(g, much)
        if len(strokes(v) ^ strokes(g[6])) >= .12 * len(strokes(g[6])) + 2: break
    return v
def vary(g, much):
    num, kit, name, bpm, swing, steps, parts = g; bars = steps // 16; out = dict(parts)
    if drum(kit):
        K = rows(parts, kit, 'kick'); B = [p for p in rows(parts, kit, 'snare', 'clap') if back(kit, p)]; taken = lambda i: any(val(parts[p][i]) >= .5 for p in B); fill = {b for b in range(bars) if any(val(c) and i / (1.5 if p >= 300 else 1) // 8 == 2 * b + 1 for p, r in parts.items() if role(kit, p) == 'tom' and hits(r) < 2 * bars for i, c in enumerate(r))} # a bar that ends in a fill keeps it
        if K: # the kick answers itself: in every other bar its last push comes at another place, and one more leads into the next bar
            k = max(K, key=lambda p: hits(parts[p])); r = parts[k]
            for b in range(1, bars, 2):
                if b in fill: continue
                a = b * 16; late = [i for i in range(5, 16) if val(r[a + i]) and i % 4]; free = [i for i in ((14, 11, 6) if swing >= 0 else (14, 11, 3)) if not val(r[a + i]) and not val(r[a + i - 1]) and (i == 14 or not val(r[a + i + 1])) and not taken(a + i)]
                if late and free: r = put(r, a + late[-1], '-')
                for i in free[:2 if len(late) < 3 and bpm < 150 else 1]: r = put(r, a + i, digit(min(.8 if i != 6 else .7, loud(parts[k]) + (.1 if kit == 21 else 0))))
            for p in K:
                if p != k: out[p] = ''.join('-' if val(c) and val(parts[k][i]) and not val(r[i]) else digit(loud(parts[p])) if not val(c) and val(r[i]) and not val(parts[k][i]) and hits(parts[p]) > .7 * hits(parts[k]) else c for i, c in enumerate(parts[p]))
            out[k] = r
        sn = [p for p in rows(parts, kit, 'snare') if back(kit, p)]
        if sn and kit not in (0, 1, 2, 8, 19, 21): # two soft strokes round the backbeat, never in the same place twice
            p = max(sn, key=lambda p: hits(parts[p])); r = out[p]
            for b, i in ((b, (7, 9, 15, 10)[b % 4]) for b in range(bars)):
                i = {9: 8, 10: 11}.get(i, i) if swing < 0 else i; a = b * 16 + i
                if a < steps - 1 and not val(r[a]) and not val(r[a - 1]) and not val(r[a + 1]) and not any(val(out[k][a]) for k in K): r = put(r, a, '3')
            out[p] = r
        H = rows(parts, kit, 'hat'); O = next((p for p in rows(parts, kit, 'ohat')), 10 if role(kit, 10) == 'ohat' else None)
        if kit == 21: # the left hand talks with the ride: two or three soft strokes in the bars between
            r = out.get(20, '-' * steps)
            for b in range(bars):
                for i in ((3,), (7, 11), (11,), (3, 7))[b % 4]:
                    a = b * 16 + i
                    if b not in fill and not val(r[a]) and not val(r[a - 1]) and not any(val(q[a]) for p, q in parts.items() if p < 100 and role(kit, p) == 'tom'): r = put(r, a, '4' if i != 11 else '5')
            out[20] = r
        elif O is not None and H: # an open hat ends every other bar at another place than in the Main
            r = out.get(O, '-' * steps)
            for b in range(0, bars, 2):
                if b in fill: continue
                a = b * 16 + (14 if b % 4 == 0 else 6)
                if not any(val(r[a + d]) for d in (-2, -1, 0, 1)): r = put(r, a, '7'); out.update({h: put(out[h], a, '-') for h in H if h == 6 or 'Closed' in pad(kit, h)[0]})
            out[O] = r
        for p in [p for p in parts if p < 100 and role(kit, p) == 'perc']: # what plays round the drums answers two steps later in every other bar
            r = out[p]; q = ''.join(r[i - 2] if i // 16 % 2 and i % 16 >= 10 else '-' if i // 16 % 2 and i % 16 in (8, 9) else c for i, c in enumerate(r)); out[p] = q if hits(q) >= .7 * hits(r) else r
        if much:
            for p in [p for p in parts if p < 100 and role(kit, p) == 'tom' and hits(parts[p]) >= 2 * bars]: out[p] = halves(out[p], 4 if fill else 2)
        if much: # the hand that keeps the time thins out in the third bar, and with it the section breathes
            for p in rows(parts, kit, 'hat', 'ride', 'cym'):
                if hits(out[p]) > 4 * bars or much == 2: out[p] = without(out[p], lambda i: i // 16 % 4 in ((2,) if much == 1 else (2, 3)) and i % 4 != 0)
        return out
    D = [p for p in parts if p < 100 and role(kit, p) in ('perc', 'kick', 'tom', 'snare') and ns['kind_of'](kit, p) in ('perc', 'anchor') and not ns['timeline'](kit, p) and hits(parts[p]) >= bars]
    pairs = [(a, b) for a in D for b in D if a < b]; same = lambda a, b: pad(kit, a)[0].split()[0] == pad(kit, b)[0].split()[0]; pairs.sort(key=lambda q: (not same(*q), abs(hits(parts[q[0]]) - hits(parts[q[1]])), q[1] - q[0]))
    answer = lambda i: i // 16 % 2 == 1 and i % 16 >= (8, 4, 0)[much] # question and answer: in every other bar two drums trade their strokes in the second half
    used = set()
    for a, b in pairs:
        if used & {a, b} or len(used) >= (4, 4, 6)[much]: continue
        out[a], out[b] = swap(out[a], out[b], answer); used |= {a, b}
        for p, o in ((a + 100, b + 100), (b + 100, a + 100)):
            if p in parts: q = parts[p]; out[p] = without(q, answer); out[o] = ''.join(c if answer(i) and val(c) else d for i, (c, d) in enumerate(zip(q, without(parts.get(o, '-' * steps), answer))))
    if much and not used:
        for p in D: out[p] = halves(out[p])
    lead = max(D, key=lambda p: hits(parts[p]), default=None)
    if lead is None: lead = max((p for p in parts if p < 100 and ns['kind_of'](kit, p) not in ('shaker', 'tamb')), key=lambda p: hits(parts[p]))
    r = out[lead]; room = lambda i: not val(r[i]) and sum(bool(val(out[p][i])) for p in out if p < 100 and ns['kind_of'](kit, p) not in ('shaker', 'tamb')) < 2
    n = 0
    for b in range(bars): # and a pickup of the leading drum, in the odd bars on the way to three, in the even ones into the next bar
        for i in ((6, 7) if b % 2 == 0 else (13, 14, 15)):
            if room(b * 16 + i): r = put(r, b * 16 + i, '45'[i % 2] if i < 14 else '6'); n += 1
    out[lead] = r; return out
def busy(g):
    num, kit, name, bpm, swing, steps, parts = g; bars = steps // 16; out = dict(parts); kind = lambda p: ns['kind_of'](kit, p)
    if drum(kit):
        H = [p for p in rows(parts, kit, 'hat') if hits(parts[p])]; sh = next((p for p in range(len(KP[kit][2])) if kind(p) == 'shaker' and p not in parts), None)
        T = next((p for p in sorted(H, key=lambda p: hits(parts[p])) if hits(parts[p]) < 13 * bars), None)
        more = next((p for p in range(len(KP[kit][2])) if role(kit, p) == 'hat' and p not in parts), None)
        if T is None and sh is None and more is not None: out[more] = ''.join('-3-5'[i % 4] for i in range(steps))
        elif T is not None and swing >= 0: out[T] = ''.join('43'[i % 2] if c == '-' and not (val(parts.get(10, '-' * steps)[i])) else c for i, c in enumerate(parts[T]))
        elif sh is not None and swing >= 0 or T is None: out[sh] = ''.join('5243'[i % 4] if swing >= 0 or i % 4 in (0, 3) else '-' for i in range(steps))
        S = [p for p in rows(parts, kit, 'snare') if back(kit, p)]
        for p in S[:1]:
            for b in range(bars):
                for i in ((7, 10) if b % 2 == 0 else (9, 15)):
                    a = b * 16 + i
                    if a < steps - 1 and not val(out[p][a]) and not val(out[p][a - 1]): out[p] = put(out[p], a, '3')
        return out
    drums = [p for p in parts if p < 100 and kind(p) not in ('shaker', 'tamb', 'fx') and not ns['timeline'](kit, p) and hits(parts[p]) < 11 * bars]
    D = sorted(drums or [p for p in parts if p < 100 and kind(p) not in ('shaker', 'tamb')], key=lambda p: -hits(parts[p])); have = sum(hits(parts[p]) for p in D); add = max(3 * bars, int(.35 * have))
    order = [i for d in ((15, 7, 11, 3), (14, 6, 10, 2), (13, 5, 9, 1), (12, 4, 8, 0)) for i in d]
    for most in (0, 1): # soft strokes fill the gaps between the drums' own, first where nothing plays, then beside one other hand
        for i in order:
            for b in range(bars):
                a = b * 16 + i
                if add <= 0 or (swing < 0 and i % 4 in (1, 2)) or sum(bool(val(out[p][a])) for p in D) > most: continue
                free = [p for p in D[:4] if not val(out[p][a])]
                if free: p = free[(b + i // 4) % len(free)]; out[p] = put(out[p], a, '3' if i % 4 == 1 else '4'); add -= 1
    if sum(hits(out[p]) for p in D) < have + 2 * bars: # no gap left: the drum that leads doubles its strokes on the way into the next bar
        lead = min((p for p in parts if p < 100 and hits(parts[p]) >= 8 * bars), key=lambda p: ns['timeline'](kit, p), default=D[0]); out[lead + 100] = ''.join('5' if i % 16 in ((7, 14, 15) if i // 16 % 2 else (15,)) else '-' for i in range(steps))
    return out
def breakdown(g):
    num, kit, name, bpm, swing, steps, parts = g; kind = lambda p: ns['kind_of'](kit, p); base = [p for p in parts if p < 100]
    shaker = [p for p in base if kind(p) in ('shaker', 'tamb')]; time = [p for p in base if ns['timeline'](kit, p) and p not in shaker]; low = [p for p in base if kind(p) == 'anchor']
    hand = sorted((p for p in base if p not in shaker + time + low and kind(p) == 'perc'), key=lambda p: -hits(parts[p]))
    keep = shaker[:1] + time[:1] + (hand[1:2] or (hand[:1] if not (shaker or time) else [])); keep = keep or base[:1]
    if sum(hits(parts[p]) for p in keep) < 5 * (steps // 16): keep += [p for p in hand[:1] if p not in keep]
    if sum(hits(parts[p]) for p in keep) < 2 * (steps // 16): keep += [p for p in sorted(base, key=lambda p: -hits(parts[p])) if p not in keep][:1]
    if kit in (17, 19): keep += [p for p in hand[:2] if p not in keep] # their shakers alone are next to nothing
    power = lambda ps: sum(V[c] ** 2 for p in ps for c in parts[p] if c in V)
    for p in hand + low + base: # a break is thin, not gone
        if power(keep) < .3 * power(base) and p not in keep: keep.append(p)
    end = steps - 4 # the low drums and the leading hand rest; the last beat brings them back
    return {p: (soft(r, .8)[:end] + r[end:] if p in keep else '-' * end + r[end:]) for p, r in parts.items() if p < 100}
KIND = {'Half time': halftime, 'Intro': intro, 'Variation': variation, 'Busy': busy, 'Break': breakdown}
REPLACED = {
    'Half time': [4111, 4151, 4167, 4175, 4183, 4199, 4239, 4383, 4455, 4871, 4879, 4887, 4895, 4911, 4919, 4927, 4935, 4943, 4951, 4959, 4967, 4983, 4991, 4999, 5007, 5015, 5063, 5071, 5103, 5111, 5191, 5255, 5271, 5279, 5295, 5311, 5319, 5335, 5527, 5543, 5575, 5607, 5631, 6711, 6719, 6927, 6935, 6943, 7007, 7039],
    'Variation': [4209, 4417, 4465, 4481, 4561, 4665, 4753, 4761, 4809, 4817, 4833, 4841, 4865, 4905, 4921, 4953, 4961, 4969, 5009, 5065, 5265, 5321, 5369, 5393, 5401, 5425, 5449, 5481, 5489, 5513, 5577, 5609, 5649, 5681, 5697, 5793, 5817, 5849, 5945, 6033, 6049, 6081, 6097, 6153, 6297, 6417, 6433, 6441, 6529, 6537, 6569, 6785, 6937, 7017],
    'Busy': [4282, 4346, 4362, 5386, 5442, 5498, 5650, 5682, 5698, 6034, 6050, 6082, 6098, 6170, 6194, 6274, 6298, 6418, 6434, 6442, 6538],
    'Intro': [4563, 4667, 4763, 4811, 4819, 4867, 4875, 4891, 4907, 4915, 4923, 4939, 4947, 4955, 4963, 4971, 4979, 5267, 5323, 5371, 5387, 5427, 5451, 5483, 6787],
    'Break': [5652, 5684, 5700, 6036, 6076, 6084, 6100, 6188, 6284, 6300, 6316, 6404, 6412, 6428, 6436, 6444, 6452, 6532, 6540, 6548, 6556, 6564, 6572, 6580],
}
def make(names): # -> [(the old number, the new groove)], with what is saved by number (feel, lilt, flams) for the new one, too
    global ns, V, KP, hits, put, digit, ALL
    ns = names; V, KP, hits, put, digit = (names[k] for k in ('V', 'KITPADS', 'hits', 'put', 'digit')); ALL = {g[0]: g for g in names['GROOVES']}; out = []
    for label, olds in REPLACED.items():
        for old in olds:
            num, k = divmod(old - 4096, 8); g = ALL[num]; g = tile(g) if label == 'Variation' else g; new = FIRST + num * 8 + k; parts = {p: r for p, r in sorted(KIND[label](g).items()) if hits(r)}
            v = (new, g[1], g[2] + ' ' + label, *g[3:6], parts); assert all(len(r) == ns['rowlen'](p, g[5]) and set(r) <= set(ns['HITCHARS']) for p, r in parts.items()) and strokes(parts) != strokes(g[6]), v[2]
            ns['FAMILY'][new] = (num, label); v = ns['two_hands'](v) if drum(g[1]) else v
            for table in (ns['FEEL'], ns['LILT']):
                if old in table: table[new] = table[old]
            if label in ('Variation', 'Busy') and num in ns['EXTRA'] and g[5] == ALL[num][5]: ns['EXTRA'][new] = ns['EXTRA'][num]
            out.append((old, v))
    return out
