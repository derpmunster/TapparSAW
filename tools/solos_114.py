"""Guitar solos written as melodies (1.14). The leads of 1.12 and 1.13 walked at random inside a scale box, which is why the owner
heard "MIDI files" and no line in them; these are composed by hand: a short idea, its answer with the same start and another
ending, a lick that takes off, a peak, and a way home. Bends, slides and vibrato are rare (his rule): one bend to the peak,
vibrato only where a phrase lands.

A solo is a list of phrases, a phrase a list of (tick, length, string 0-5 from the low E, fret, loudness, how), written in A over the
bars named beside it; 12 ticks a beat. how: '' picked, 'h' hammered or pulled off from the note before, 's' slid into, 'v' lands
with vibrato, 'b' bent up a whole tone from the fret below the note, with vibrato at the top, 'x' the pick raked over a muted string
on its way to the note.
"""
import perf_112 as perf

SOLOS = {
  # hard rock in A minor, A5 and F5 a bar each, eight bars; played round the twelfth fret, where a guitarist takes a solo: the thick
  # plain G string up there is what growls through an amp, not the thin top string at the fifth
  'Hard rock minor 8': [
    # the idea: E G A, held; up through B to C, which the F chord makes sweet, and home to A
    [(0, 6, 2, 14, .74, ''), (6, 6, 3, 12, .78, ''), (12, 29, 3, 14, .9, ''), (42, 6, 3, 12, .7, ''),
     (48, 6, 3, 14, .8, ''), (54, 6, 3, 16, .7, 'h'), (60, 12, 4, 13, .88, ''), (72, 17, 3, 14, .8, 'v')],
    # said again and answered higher: the same start goes on to C, and over the F chord slides up to D and settles
    [(96, 6, 2, 14, .76, ''), (102, 6, 3, 12, .8, ''), (108, 23, 4, 13, .94, ''), (132, 6, 3, 14, .7, ''), (138, 6, 3, 12, .74, 'h'),
     (144, 6, 3, 14, .8, ''), (150, 6, 4, 12, .7, ''), (156, 12, 4, 15, .9, 's'), (168, 20, 4, 13, .84, 'v')],
    # it takes off: three notes, C A G, over and over against the beat; then up to E and round it
    [(190, 1, 1, 14, .5, 'x'), (191, 1, 2, 14, .55, 'x')] + [n for k in range(4) for n in ((192 + 9 * k, 3, 4, 13, .88, ''), (195 + 9 * k, 3, 3, 14, .74, ''), (198 + 9 * k, 3, 3, 12, .66, 'h'))] +
    [(228, 3, 3, 14, .82, ''), (231, 3, 4, 13, .76, ''), (234, 6, 4, 15, .9, 'h'),
     (240, 22, 5, 12, .96, 'v'), (264, 6, 5, 13, .84, 'h'), (270, 6, 5, 12, .72, 'h'), (276, 9, 4, 13, .84, '')],
    # the peak, D bent up to E; a run down the box, two notes to a pick, and the way home through the chord to a last A
    [(286, 1, 2, 14, .5, 'x'), (287, 1, 3, 14, .55, 'x'), (288, 26, 4, 17, .98, 'b'), (318, 3, 4, 13, .86, ''), (321, 3, 3, 14, .74, ''), (324, 3, 3, 12, .68, 'h'), (327, 3, 2, 14, .8, ''),
     (330, 3, 2, 12, .66, 'h'), (333, 3, 1, 15, .78, ''), (336, 9, 1, 12, .86, ''), (345, 3, 1, 15, .74, ''), (348, 6, 2, 12, .7, ''), (354, 6, 2, 14, .8, ''), (360, 21, 3, 14, .9, 'v')]],
  # rock in A major over A, F sharp minor, D and E minor, a bar each, twice; an easy tune that breathes: long notes, one reach up
  'Rock major 8': [
    # up the first three notes of the scale and stay on the sweet one; over the minor chord a step higher, and back
    [(6, 6, 4, 10, .72, ''), (12, 6, 4, 12, .78, ''), (18, 23, 4, 14, .92, 'v'), (42, 6, 5, 12, .74, ''),
     (48, 17, 5, 14, .9, ''), (66, 6, 5, 12, .7, 'h'), (72, 20, 4, 14, .82, 'v')],
    # the same three notes, but now they go on to the fourth, turn round and come down to a low E, a question
    [(102, 6, 4, 10, .74, ''), (108, 6, 4, 12, .8, ''), (114, 23, 4, 15, .92, ''), (138, 6, 4, 14, .7, 'h'),
     (144, 15, 4, 12, .82, ''), (162, 6, 3, 14, .76, ''), (168, 6, 3, 12, .7, 'h'), (174, 14, 3, 9, .84, 'v')],
    # the reach: C sharp, E, and the G bent up to a high A that sings over two beats; back down by the minor chord's notes
    [(192, 6, 4, 14, .82, ''), (198, 6, 5, 12, .86, ''), (204, 28, 5, 17, .98, 'b'), (234, 6, 5, 15, .78, ''),
     (240, 12, 5, 14, .9, ''), (252, 6, 5, 12, .74, 'h'), (258, 6, 4, 14, .8, ''), (264, 6, 4, 12, .74, 'h'), (270, 16, 4, 10, .84, 'v')],
    # a quick climb through the D chord, two notes to a pick, down again in eighths, and home
    [(288, 3, 3, 11, .82, ''), (291, 3, 3, 14, .7, 'h'), (294, 3, 4, 12, .84, ''), (297, 3, 4, 15, .72, 'h'), (300, 11, 5, 14, .94, ''), (312, 6, 5, 12, .8, 'h'), (318, 6, 4, 15, .84, ''), (324, 6, 4, 14, .72, 'h'),
     (330, 6, 4, 12, .8, ''), (336, 6, 3, 12, .76, ''), (342, 6, 3, 14, .72, 'h'), (348, 11, 4, 12, .86, ''), (360, 21, 3, 14, .88, 'v')]]}

def encode(name, sub, bars, bpm, seed=1):
    import random
    P = perf.Perf(sub, bars, bpm, random.Random(seed)); rnd = random.Random(seed + 1)
    for ph in SOLOS[name]:
        for k, (at, ln, s, f, v, how) in enumerate(ph):
            kind = perf.HAMMER if how == 'h' else perf.SLIDE if how == 's' else perf.BEND if how == 'b' else perf.CHK if how == 'x' else perf.PICK
            held = ln >= 11; push = rnd.choice((2, 4, 6)) if held else rnd.choice((-3, -1, 0, 1))  # long notes lean back, quick ones push on
            if kind == perf.BEND: P.note(at, ln, s, f - 2, v, kind=kind, bend=2, fast=False, vib=True, push=push)
            else: P.note(at, ln, s, f, v, kind=kind, vib=how == 'v', push=push)
    return P.encode()
