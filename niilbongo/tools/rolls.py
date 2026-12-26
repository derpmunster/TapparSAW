# 1.1.0 (Eetu: "For drum and bass and drill, let's introduce some machine-gun like snare fills and variations into some grooves", and after a
# first try with a burst in every bar: "let's take inspiration from actual songs, usually a 4 bar loop has only one or two of these, they are the
# exception that becomes the climax"): snare rolls in thirty-seconds (23 strokes a second at 174) and in triplets, for eight DnB and the three
# drill grooves. Three bars play the groove as it is, at most one of them ends on a short answer; the fourth leads to the roll, under which the
# kick and the hats rest, so that it stands alone, and the next bar lands.
#   Snare rolls    goes round: one roll at the end of the four bars, in some a short soft one half way
#   Triplet rolls  the same with six strokes a beat, for the drill grooves
#   Roll fill      played once: a longer way up to the same place
# A number is 28672 + groove * 8 + (0 Snare rolls, 1 Triplet rolls, 2 Roll fill). grooves.py calls make() at its end.
FIRST = 28672
# (pad, step, strokes): pad + 100 is two strokes a step, pad + 300 counts in triplets of a sixteenth, 24 a bar. The last one is the climax.
ROLLS = {
    48: ([(102, 60, '3579')], [(2, 52, 'X-6-'), (2, 56, '6576'), (102, 60, '6789')]),            # Two Step. The fill runs up: eighths, sixteenths, thirty-seconds
    53: ([(102, 30, '46'), (102, 57, '6-6-689')], [(102, 52, 'X-6-6-6-'), (102, 60, '6789')]),   # Jump Up: it stutters first
    54: ([(102, 58, '35789-')], [(104, 56, '6464'), (102, 60, '5689')]),                         # Neuro: the last sixteenth is silence; two snares in the fill
    56: ([(102, 60, 'X753')], [(102, 52, 'X864'), (102, 56, '23456789')]),                       # Steppy: the backbeat rolls away
    57: ([(102, 29, '46'), (102, 56, '23456789')], [(102, 48, '2233445566778899')]),             # Dancefloor: the longest build
    59: ([(102, 60, '3579')], [(102, 56, 'X642'), (102, 60, '4689')]),                           # Halftime Heavy
    62: ([(102, 29, '64'), (102, 59, '64689')], [(102, 52, 'X4'), (102, 56, '64468899')]),       # Tramen: broken like a chopped break
    63: ([(102, 61, '579')], [(102, 56, '4-5-6789')]),                                           # Valley Stepper: the shortest
    99: ([(102, 28, '46'), (102, 60, '68XX')], [(102, 56, 'X-6-789X')]),                         # Drill
    110: ([(102, 28, '57'), (102, 60, '8XX-')], [(102, 56, 'X86578XX')]),                        # Chicago Drill: silence before the one
}
TRIPLETS = { # counted in triplets: a beat has six, a bar 24
    99: [(302, 45, '357'), (302, 84, 'X-5-5-56789X')],
    110: [(302, 42, '357'), (302, 84, 'X-----579XXX')],
}
# UK Drill (Eetu, of the first ones: "the snare rolls in the UK Drill preset don't sound rhythmically interesting or improve the groove") has rolls
# that are part of its beat, written out: short bursts on the threes of the hats with room for the 808 between them, all on their way to the
# second backbeat, which is on beat four now. Triplet rolls: a rim asks, the snare answers. The main groove is written anew in the same way: a
# soft drag of triplets leads into the second backbeat, where a roll used to follow it, and rims answer on the threes. Projects from before play
# the main groove they were made with, number 105; the engine takes the new one, which no menu shows, wherever a groove leans (writtenAnew() in Groove.h).
UK, UK_MAIN = 105, 24576 + 105 * 8
def drill():
    row = lambda n, at: ''.join(next((t[i - a] for a, t in at.items() if a <= i < a + len(t)), '-') for i in range(n))
    hats, rolled, kick = '8--5--5--5------8--5--5--5----5-', '-' * 18 + '345678' + '-' * 24, 'X-----------X---------X---------'
    rims = {6: 'x', 11: '4', 14: '5', 19: '5', 22: 'x', 25: '4'}
    main = {2: row(32, {8: 'X', 28: 'X'}), 4: row(32, {31: '4'}), 6: hats, 10: row(32, {26: '6'}), 16: kick, 23: row(32, rims), 302: row(48, {40: '35'}), 306: rolled}
    def four(snare, last, triplets={}, ruffs={}, rim={}, asks={}): # what the fourth bar plays, over the two bars twice
        return {2: row(64, {8: 'X', 28: 'X', 40: 'X', 60: 'X', **snare}), 4: row(64, {31: '4'}), 6: hats + hats[:16] + last, 10: row(64, {26: '6'}), 16: kick * 2,
                23: row(64, {**rims, 38: 'x', 43: '4', 46: '5', **rim}), 104: row(64, ruffs), 302: row(96, {40: '35', **triplets}), 306: rolled * 2, 323: row(96, asks)}
    return main, [
        ('Snare rolls', 0, four({51: '7', 54: '8', 57: '9'}, '8' + '-' * 15, ruffs={50: '4', 53: '5', 56: '6', 59: '7', 62: '46'})),
        ('Triplet rolls', 1, four({52: '6'}, '8' + '-' * 15, triplets={84: '345689'}, rim={62: '5'}, asks={75: '457'})),
        ('Roll fill', 2, four({51: '7', 54: '8'}, '8' + '-' * 15, triplets={84: '456789'}, ruffs={50: '4', 53: '5', 62: '68'}))]
def make(names): # -> the new grooves, with what is saved by number (feel, lilt) for them, too
    V, put, KP = names['V'], names['put'], names['KITPADS']; ALL = {g[0]: g for g in names['GROOVES']}; out = []
    snares = lambda kit: [p for p in range(len(KP[kit][2])) if KP[kit][2][p][1] == 'snare' or KP[kit][2][p][0].startswith(('Clap', 'Snap'))]
    def play(g, bursts, label, place):
        num, kit, name, bpm, swing, steps, parts = g; n = 64; parts = {p: r * (n // steps) for p, r in parts.items()}; parts = {p: r for p, r in parts.items() if not (100 < p < 200 and p - 100 in snares(kit))}
        for pad, at, row in bursts:
            trip = pad >= 300; first = at * 2 // 3 if trip else at; last = ((at + len(row)) * 2 + 2) // 3 if trip else at + len(row); assert last <= n, (name, label, at)
            own = [i for i in range(first, last) for p in snares(kit) if V.get(parts.get(p, '-' * n)[i], 0) >= .8] # a backbeat inside the roll stays its strongest stroke
            row = ''.join('X' if c != '-' and ((at + i) * 2 / 3 if trip else at + i) in own else c for i, c in enumerate(row))
            for p in list(parts): # the hands are at the snare: its other strokes make way, the hats rest under a longer roll, and so does the kick under the last one in DnB (in drill the 808 carries on)
                q = p % 100; family = q in snares(kit); hat = 'Hat' in KP[kit][2][q][0] or KP[kit][2][q][1] in ('hat', 'ride')
                if p < 100 and (family and p != pad % 100 or hat and last - first > 2): parts[p] = ''.join('-' if first <= i < last and (hat or V.get(c, 0) < .8) else c for i, c in enumerate(parts[p]))
                if p < 100 and p == pad % 100: parts[p] = ''.join('-' if first <= i < last and (row[(i * 3 + 1) // 2 - at] if trip and (i * 3 + 1) // 2 - at < len(row) else row[min(len(row) - 1, i - first)]) != '-' else c for i, c in enumerate(parts[p]))
                if p >= 300 and p % 100 not in snares(kit) and last - first > 2: parts[p] = ''.join('-' if first <= i * 2 // 3 < last else c for i, c in enumerate(parts[p]))
                if kit == 3 and p < 100 and KP[kit][2][q][1] == 'kick' and first >= n - 16 and last - first > 2: parts[p] = ''.join('-' if max(first, n - 8) <= i < last else c for i, c in enumerate(parts[p]))
            r = parts.get(pad, '-' * (n * 3 // 2 if trip else n)); parts[pad] = r[:at] + ''.join(b if b != '-' else a for a, b in zip(r[at:], row)) + r[at + len(row):]
        new = FIRST + num * 8 + place; parts = {p: r for p, r in sorted(parts.items()) if set(r) - {'-'}}; names['FAMILY'][new] = (num, label)
        for table in (names['FEEL'], names['LILT']):
            if num in table: table[new] = table[num]
        assert all(len(r) == names['rowlen'](p, n) for p, r in parts.items()), (name, label); out.append((new, kit, name + ' ' + label, bpm, swing, n, parts))
    for num, (rolls, fill) in ROLLS.items():
        play(ALL[num], rolls, 'Snare rolls', 0)
        if num in TRIPLETS: play(ALL[num], TRIPLETS[num], 'Triplet rolls', 1)
        play(ALL[num], fill, 'Roll fill', 2)
    main, some = drill(); _, kit, name, bpm, swing, _, _ = ALL[UK]
    for label, new, n, parts in [('Main', UK_MAIN, 32, main)] + [(label, FIRST + UK * 8 + place, 64, parts) for label, place, parts in some]:
        parts = {p: r for p, r in sorted(parts.items()) if set(r) - {'-'}}; names['FAMILY'][new] = (UK, label)
        for table in (names['FEEL'], names['LILT']):
            if UK in table: table[new] = table[UK]
        assert all(len(r) == names['rowlen'](p, n) for p, r in parts.items()), (name, label); out.append((new, kit, name if label == 'Main' else name + ' ' + label, bpm, swing, n, parts))
    return out
