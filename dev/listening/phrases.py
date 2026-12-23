"""The phrases the listening page plays on a preset (1.17): each one is (bpm, beats, seconds after it, notes, knob moves), a note is (beat, beats long, velocity, key).
A phrase belongs to a kind of sound, so that a super saw plays what somebody would really play on it."""
def hits(chords, rhythm, bar=4, vel=.8, every=1):
    """chords: one a bar; rhythm: (beat, length, how hard against vel) in each bar"""
    out = []
    for b, ch in enumerate(chords):
        for at, long, hard in rhythm:
            for k in ch: out.append((b * bar + at, long, round(vel * hard, 3), k))
    return out
def held(chords, beats=4, vel=.75, gap=.06): return [(i * beats, beats - gap, vel, k) for i, ch in enumerate(chords) for k in ch]
def line(notes, vel=.8): return [(at, long, round(vel * hard, 3), k) for at, long, k, hard in notes]
ANTHEM = [(57, 64, 69, 72, 76), (53, 60, 65, 69, 77), (55, 60, 64, 67, 76), (55, 59, 62, 67, 74)]          # Am F C G
POP = [(53, 60, 65, 69, 72), (55, 59, 62, 67, 74), (57, 60, 64, 69, 76), (52, 60, 64, 67, 72)]             # F G Am C/E
DARK = [(50, 57, 62, 65, 69), (46, 58, 62, 65, 70), (43, 55, 62, 67, 70), (45, 57, 61, 64, 69)]            # Dm Bb Gm A
WARM = [(53, 57, 60, 64, 67), (52, 55, 59, 62, 67), (50, 57, 60, 64, 65), (48, 55, 59, 62, 64)]            # Fmaj9 Em7 Dm9 Cmaj9
SOFT = [(48, 55, 62, 64, 67), (45, 55, 60, 64, 71)]                                                         # Cadd9 Am9
AURORA = [(45, 57, 60, 64, 71), (41, 57, 60, 64, 69)]                                                       # Am9 Fmaj7
SOUL = [(50, 57, 60, 65, 64), (43, 59, 65, 69, 64), (48, 55, 59, 62, 64), (45, 55, 60, 64, 67)]            # Dm9 G13 Cmaj9 Am7
THREE = [(0, .65, 1), (.75, .65, .9), (1.5, .45, .95), (2, .65, 1), (2.75, .65, .9), (3.5, .45, .95)]       # three, three, two
PHRASES = {
    'pop chords': (128, 16, 1.6, hits(POP, THREE), []),
    'trance chords': (138, 16, 1.8, hits(ANTHEM, THREE), []),
    'wall': (100, 16, 2.4, held(DARK, 4, .85), []),
    'pump': (112, 16, 2.0, held(WARM, 4, .72), []),
    'soft': (92, 16, 2.8, held(SOFT, 8, .62), []),
    'cathedral': (96, 16, 3.2, held(DARK, 4, .75), []),
    'aurora': (124, 16, 2.4, held(AURORA, 8, .75), []),
    'soul': (96, 16, 1.8, hits(SOUL, [(0, 1.4, .9), (1.5, .4, .7), (2.5, 1.3, .85)], vel=.72), []),
    'gate': (138, 16, 1.8, held(ANTHEM, 4, .8, .02), []),
    'power riff': (128, 16, 1.4, line([(b * 4 + at, l, k, h) for b, ks in enumerate([(57, 57, 60, 62), (53, 53, 57, 60), (60, 60, 64, 62), (55, 55, 59, 62)]) for (at, l, h), k in zip([(0, .7, 1), (.75, .7, .9), (1.5, 1, .95), (3, .9, .9)], ks)]), []),
    'progressive': (122, 16, 2.4, held([(57, 60, 64, 71), (53, 60, 64, 69), (48, 55, 64, 67), (55, 59, 62, 69)], 4, .7), []),
    'low fifths': (92, 16, 1.8, line([(0, 1.4, 38, 1), (1.5, .45, 38, .8), (2, 1.9, 41, .95), (4, 1.4, 43, 1), (5.5, .45, 41, .8), (6, 1.9, 36, .95), (8, 1.4, 38, 1), (9.5, .45, 45, .8), (10, 1.9, 43, .95), (12, 1.4, 41, 1), (13.5, .45, 40, .8), (14, 1.9, 38, .95)]), []),
    'hyper': (160, 16, 1.4, hits(POP, [(0, .4, 1), (.5, .4, .85), (1.5, .4, .95), (2, .4, .9), (3, .4, 1), (3.5, .4, .85)]), []),
    # one finger: for presets that build the chord by themselves
    'rave stabs': (136, 16, 1.6, line([(b * 4 + at, .3, k, h) for b, ks in enumerate([(57, 57, 57, 60, 60, 55), (57, 57, 57, 62, 62, 60), (57, 57, 57, 60, 60, 55), (53, 53, 53, 55, 55, 55)]) for (at, h), k in zip([(0, 1), (.75, .85), (1.5, .95), (2.5, 1), (3, .85), (3.5, .95)], ks)]), []),
    'house stabs': (123, 16, 2.2, line([(b * 4 + at, l, k, h) for b, ks in enumerate([(57, 57, 57), (62, 62, 60), (57, 57, 57), (55, 55, 60)]) for (at, l, h), k in zip([(.5, .35, 1), (1.75, .3, .85), (2.5, .45, .95)], ks)]), []),
    'one finger gate': (132, 16, 1.8, held([(57,), (53,), (60,), (55,)], 4, .8, .02), []),
    'filter house': (122, 16, 1.6, hits([(53, 57, 60, 64), (52, 55, 59, 62), (50, 57, 60, 65), (55, 59, 62, 65)], [(0, .4, .9), (.75, .4, .8), (1.5, .7, 1), (2.75, .3, .8), (3.25, .5, .95)], vel=.8), [(0, 14, 'Cutoff', 380, 2600)]),
    'hoover': (140, 16, 1.6, line([(0, 1.4, 45, 1), (1.5, .45, 45, .8), (2, 1.9, 48, 1), (4, 1.4, 43, 1), (5.5, .45, 43, .8), (6, 1.9, 40, .95), (8, 1.4, 45, 1), (9.5, .45, 57, .9), (10, 1.9, 55, 1), (12, 1.4, 52, 1), (13.5, .45, 48, .8), (14, 1.9, 50, .95)]), []),
}
