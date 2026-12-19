#!/usr/bin/env python3
"""Axechops (1.9): writes engine/ChopLibrary.h, the library of 900 musical phrases for TapparSAW.

The owner asked for "a library of genre-specific midi sequences" like NiilBongo's grooves, but tonal: Trance 200, House 300,
Hip-Hop 300 (each with its modern subgenres) and Jazzy (asked without a count; 100 on top, said in chat).

Everything here is written from music theory, nothing is copied from a recording or a MIDI pack, and names describe a style,
never a song or an artist. Phrases come in sets of four that share a name, a chord progression and a scale: Bass, Chords,
Lead and Arp, so "Aurora Bass", "Aurora Chords", "Aurora Lead" and "Aurora Arp" play together in the same key.

Notes are scale degrees (0 = the key the player holds) with an optional chromatic step, so a phrase plays in any key and
in any seven-note scale. Time is in ticks, 12 to a beat, 48 to a bar (16ths are 3, eighth-note triplets 4).

Run from the repository root:  python3 tools/chops_19.py      (deterministic: the same file every time)
Check it:                       python3 dev/bench/chops19.py
"""
import random, itertools, re

T, BAR = 12, 48
ROLES = ['Bass', 'Chords', 'Lead', 'Arp']
SCALES = ['Minor', 'Major', 'Dorian', 'Phrygian', 'Mixolydian', 'Lydian', 'Harmonic minor', 'Melodic minor']
MINOR, MAJOR, DORIAN, PHRYGIAN, MIXO, LYDIAN, HARM, MELO = range(8)
STEPS = [[0, 2, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 11], [0, 2, 3, 5, 7, 9, 10], [0, 1, 3, 5, 7, 8, 10], [0, 2, 4, 5, 7, 9, 10],
         [0, 2, 4, 6, 7, 9, 11], [0, 2, 3, 5, 7, 8, 11], [0, 2, 3, 5, 7, 9, 11]]
def semis(d, scale, alt=0): q, r = divmod(d, 7); return STEPS[scale][r] + 12 * q + alt

# ---------------------------------------------------------------- the genres
# Each subgenre: how many phrases, tempo, swing as written (percent), the scales it uses, progressions (root degree per
# segment: a list of (degree, bars)), chord colour (3 triads, 7 sevenths, 9 ninths), and a style per role.
G = {}
def sub(genre, name, count, bpm, swing, scales, progs, ext, bass, chords, lead, arp, bars=(4,), major=False):
    G.setdefault(genre, []).append(dict(name=name, count=count, bpm=bpm, swing=swing, scales=scales, progs=progs, ext=ext, major=major,
                                        style=dict(Bass=bass, Chords=chords, Lead=lead, Arp=arp), bars=bars))
P = lambda *x: [(d, 1) for d in x]           # one chord a bar
P2 = lambda *x: [(d, 2) for d in x]          # one chord every two bars
PH = lambda *x: [(d, .5) for d in x]         # two chords a bar

# Trance: 200
sub('Trance', 'Progressive', 34, 128, 0, [MINOR, DORIAN], [P(0, 5, 2, 6), P(0, 3, 5, 4), P(5, 6, 0, 0), P(0, 6, 5, 6), P2(0, 5), P(3, 5, 0, 6)], 7, 'offbeat', 'pluck_stab', 'prog_lead', 'prog_pluck', (4, 8))
sub('Trance', 'Uplifting', 40, 138, 0, [MINOR, HARM], [P(0, 5, 2, 6), P(5, 6, 0, 0), P(0, 5, 6, 4), P(5, 2, 6, 0), P(3, 5, 6, 0), P(0, 2, 6, 5)], 3, 'rolling', 'gate', 'anthem', 'trance_arp', (4, 8))
sub('Trance', 'Psytrance', 32, 142, 0, [PHRYGIAN, MINOR, HARM], [P(0, 0, 0, 0), P(0, 0, 1, 0), P2(0, 1), P(0, 0, 6, 0)], 3, 'gallop', 'gate', 'acid', 'acid_arp', (1, 2, 4))
sub('Trance', 'Tech trance', 28, 136, 0, [MINOR, PHRYGIAN], [P(0, 0, 5, 6), P2(0, 6), P(0, 3, 0, 4), P(0, 0, 0, 1)], 3, 'rolling', 'gate', 'acid', 'acid_arp', (2, 4))
sub('Trance', 'Classic 90s', 36, 138, 0, [MINOR, HARM], [P(0, 6, 5, 4), P(0, 5, 2, 6), P(0, 3, 4, 0), P(5, 3, 0, 4), P(0, 6, 3, 4)], 3, 'offbeat', 'pad', 'anthem', 'trance_arp', (4, 8))
sub('Trance', 'Melodic techno', 30, 123, 0, [MINOR, PHRYGIAN, HARM], [P(0, 0, 5, 5), P2(0, 6), P(0, 5, 3, 6), P(0, 1, 0, 6)], 7, 'sync16', 'pad', 'mel_techno', 'prog_pluck', (2, 4, 8))
# House: 300
sub('House', 'Deep house', 36, 121, 12, [DORIAN, MINOR], [P(0, 3), P2(0, 3), P(0, 6, 5, 6), P(1, 4), P(0, 0, 3, 3)], 9, 'deep', 'deep_stab', 'house_hook', 'house_pluck', (2, 4))
sub('House', 'Tech house', 32, 126, 8, [MINOR, DORIAN, PHRYGIAN], [P(0, 0), P(0, 0, 0, 6), P2(0, 1), P(0, 0, 3, 0)], 7, 'tech', 'offbeat_stab', 'tech_hook', 'acid_arp', (1, 2, 4))
sub('House', 'Progressive house', 28, 124, 0, [MINOR, MAJOR], [P(0, 5, 2, 6), P(5, 3, 0, 4), P(0, 4, 5, 3)], 7, 'offbeat', 'pluck_stab', 'prog_lead', 'prog_pluck', (4, 8))
sub('House', 'Melodic house', 30, 122, 4, [MINOR, DORIAN], [P(0, 5, 3, 6), P(0, 6, 5, 3), P2(0, 5)], 9, 'sync16', 'pad', 'mel_techno', 'prog_pluck', (4, 8))
sub('House', 'Afro house', 30, 120, 14, [MINOR, DORIAN, PHRYGIAN], [P(0, 0, 6, 6), P(0, 3), P2(0, 6), P(0, 6, 5, 6)], 7, 'afro', 'afro_stab', 'afro_lead', 'afro_arp', (2, 4))
sub('House', 'Garage', 32, 132, 30, [MINOR, DORIAN], [P(0, 3), P(1, 4, 0, 5), P(0, 5, 3, 4), P(3, 4, 0, 0)], 9, 'garage', 'organ', 'house_hook', 'house_pluck', (2, 4))
sub('House', 'Piano house', 30, 124, 6, [MAJOR, MINOR], [P(0, 4, 5, 3), P(5, 3, 0, 4), P(0, 5, 3, 4), P(3, 0, 4, 5)], 7, 'octave', 'piano', 'piano_lead', 'house_pluck', (4, 8), major=True)
sub('House', 'Bass house', 26, 126, 6, [MINOR, PHRYGIAN], [P(0, 0), P(0, 0, 0, 1), P2(0, 5)], 3, 'bass_house', 'offbeat_stab', 'tech_hook', 'acid_arp', (1, 2, 4))
sub('House', 'Future and slap house', 26, 124, 0, [MINOR, MAJOR], [P(0, 5, 2, 6), P(5, 6, 0, 0), P(0, 4, 5, 3)], 7, 'slap', 'pluck_stab', 'piano_lead', 'house_pluck', (4,))
sub('House', 'Disco and French', 30, 120, 10, [DORIAN, MAJOR, MIXO], [P(1, 4), P(0, 5, 1, 4), P(0, 3), PH(1, 4, 0, 5) + PH(1, 4, 0, 0)], 7, 'disco', 'disco', 'disco_lead', 'house_pluck', (2, 4), major=True)
# Hip-Hop: 300
sub('Hip-Hop', 'Boom bap', 44, 90, 45, [MINOR, DORIAN], [P(0, 5), P(0, 3), P(0, 6, 5, 4), P2(0, 3), P(0, 0, 5, 4)], 7, 'boom', 'boom_stab', 'boom_lead', 'lofi_arp', (2, 4))
sub('Hip-Hop', 'Trap', 48, 140, 0, [MINOR, HARM], [P(0, 5), P(0, 5, 3, 4), P2(0, 5), P(0, 3, 5, 4), P(5, 3, 0, 0)], 3, '808', 'trap_pad', 'trap_bell', 'trap_arp', (2, 4))
sub('Hip-Hop', 'Drill', 36, 142, 0, [HARM, PHRYGIAN, MINOR], [P(0, 1), P(0, 5, 1, 0), P2(0, 5), P(0, 0, 3, 4)], 3, 'drill', 'trap_pad', 'drill_lead', 'trap_arp', (2, 4))
sub('Hip-Hop', 'Lo-fi', 44, 82, 58, [DORIAN, MAJOR, MINOR], [P(1, 4, 0, 5), P(3, 2, 5, 1), P(0, 3), P(3, 4, 2, 5)], 9, 'lofi', 'lofi_keys', 'lofi_lead', 'lofi_arp', (2, 4), major=True)
sub('Hip-Hop', 'West Coast', 34, 94, 30, [DORIAN, MINOR, MIXO], [P(0, 3), P(0, 4), P(1, 4), P(0, 6, 5, 4)], 9, 'gfunk', 'gfunk_keys', 'gfunk_lead', 'lofi_arp', (2, 4))
sub('Hip-Hop', 'Phonk', 30, 130, 0, [PHRYGIAN, MINOR], [P(0, 0, 1, 0), P(0, 5), P2(0, 1)], 3, '808', 'trap_pad', 'phonk', 'trap_arp', (1, 2, 4))
sub('Hip-Hop', 'Melodic trap', 32, 150, 0, [MINOR, MAJOR, DORIAN], [P(5, 3, 0, 4), P(0, 5, 2, 6), P(3, 5, 0, 0)], 9, '808', 'pad', 'trap_bell', 'trap_arp', (4,))
sub('Hip-Hop', 'R&B', 32, 96, 24, [DORIAN, MAJOR, MINOR], [P(1, 4, 0, 5), P(3, 2, 1, 4), P(0, 5, 3, 4)], 9, 'rnb', 'rnb_keys', 'rnb_lead', 'lofi_arp', (2, 4), major=True)
# Jazzy: 100, written to sit in the three genres above
sub('Jazzy', 'Neo soul', 20, 92, 30, [DORIAN, MAJOR], [P(1, 4, 0, 5), P(3, 2, 1, 4), P(0, 3, 2, 5)], 9, 'rnb', 'neo', 'jazz_line', 'jazz_arp', (4,), major=True)
sub('Jazzy', 'Walking', 16, 110, 60, [MAJOR, DORIAN], [P(1, 4, 0, 5), P(2, 5, 1, 4), P(0, 0, 3, 3)], 7, 'walking', 'comp', 'jazz_line', 'jazz_arp', (4,), major=True)
sub('Jazzy', 'Two-five comping', 20, 104, 55, [MAJOR, MAJOR, HARM], [P(1, 4, 0, 0), PH(1, 4) + PH(0, 5) + PH(1, 4) + P(0), P(2, 5, 1, 4)], 9, 'walking', 'comp', 'jazz_line', 'jazz_arp', (4,), major=True)
sub('Jazzy', 'Jazz house keys', 16, 122, 10, [DORIAN, MINOR], [P(0, 3), P(1, 4), P(0, 6, 5, 4)], 9, 'deep', 'deep_stab', 'jazz_line', 'jazz_arp', (2, 4))
sub('Jazzy', 'Bebop lines', 14, 140, 55, [MAJOR, MELO, DORIAN], [P(1, 4, 0, 5), P(0, 5, 1, 4)], 7, 'walking', 'comp', 'bebop', 'jazz_arp', (4,))
sub('Jazzy', 'Modal and fusion', 14, 112, 20, [DORIAN, LYDIAN, MIXO, MELO], [P2(0, 1), P(0, 6, 0, 6), P(0, 1, 0, 6)], 9, 'sync16', 'quartal', 'jazz_line', 'jazz_arp', (2, 4))
GENRES = ['Trance', 'House', 'Hip-Hop', 'Jazzy']

WORDS = {
    'Trance': 'Aurora Skyline Horizon Zenith Halo Starlight Polaris Lumen Ether Nova Daybreak Altitude Seraph Glacier Prism Solstice Meridian Comet Stratos Radiance Mirage Eclipse Celestia Orbit Afterglow Firmament Monsoon Tidal Beacon Sunrise Vapor Crystal Elysium Nimbus Odyssey Quasar Spectra Infinity Vantage Phoenix Lighthouse Pulsar Cascade Solar Lunar Arctic Equinox Voyager Silver Highline Northern Cirrus Paragon Mistral Sapphire Ascent Avalon Corona Lucid Nebula Summit Driftwood Opal Zephyr Kaleido Twilight Frontier Dawnline Aether Satellite Hyperion Moonrise Openfield Cyan Wavecrest Ardent Glow'.split(),
    'House': 'Velvet Warehouse Sunset Basement Corner Rooftop Lowlight Midnight Riviera Cabana Boulevard Lagoon Mosaic Copper Tangerine Saffron Marble Linen Juniper Paloma Avenue Marina Glasshouse Sundown Lantern Terrace Orchard Coral Breeze Harbor Canvas Mango Cinder Hazel Indigo Jasmine Lotus Magnolia Nectar Olive Pepper Quartz Rosewood Sienna Tobacco Umber Vanilla Walnut Amber Bamboo Cashmere Driftline Emerald Fresco Garnet Honey Ivory Kiwi Lilac Mocha Nutmeg Onyx Pastel Rattan Sable Teak Ultramarine Vermilion Wicker Yarrow Zinc Afterhours Backroom Clubline Dancefloor Echo Fever Groove Highrise Island Jukebox Keyline Loft Neon Opaline Parade Quarter Rhythm Strobe Tropic Uptown Vinyl Weekend Ballroom Cosmo Disco Funky Glitter Mirrorball Roller Satin Spark Sugar Tuxedo'.split(),
    'Hip-Hop': 'Concrete Brick Alley Boombox Cipher Corner Crate Dusty Flatbush Graffiti Hustle Kingpin Lowrider Midnight Monarch Northside Overcast Pavement Rooftop Smoke Southside Static Subway Tenement Uptown Vapor Westside Avenue Blacktop Bodega Chrome Cobalt Daydream Diamond Ember Fadeaway Gold Ghost Heatwave Hourglass Ivory Jade Keystone Lantern Marble Nightshift Obsidian Orbit Phantom Quartz Raven Sapphire Shadow Skyline Slate Stillwater Tempo Thunder Topaz Velvet Violet Whisper Zodiac Afterdark Backseat Candle Cloudline Crescent Driftwood Echoes Faded Glacier Haze Insomnia Kaleidoscope Lullaby Mirage Neon Outline Palms Rainfall Rewind Riverside Saturn Silhouette Slowmo Starlight Sunday Tapedeck Twilight Undertow Voltage Weekend Window Yearbook Cassette Polaroid Moonlit Snowfall Peach Lavender Honey Cherry Blossom Origami Bonsai Dojo Kyoto Mixtape Notebook'.split(),
    'Jazzy': 'Bluebird Cafe Dewdrop Espresso Fedora Gaslight Highball Indigo Juniper Kettle Lamplight Mellow Nightcap Oolong Parlor Quill Ragtime Saxony Teacup Umbrella Vesper Waltz Xylo Yellowbird Brass Cobblestone Smoky Velour Cognac Satchel Bookshop Moonglow Rainbook Streetlamp Overcoat Bistro Sidewalk Trolley Matinee Cadence'.split(),
}

# ---------------------------------------------------------------- helpers
MAJORISH = (MAJOR, LYDIAN, MIXO)
def good(d, scale): return semis(d + 4, scale) - semis(d, scale) == 7  # a plain major or minor chord, not diminished or augmented
def fit(prog, scale, major, jazz):
    """A progression written for a minor (or major) key, moved to the scale this phrase is in: between the two families
    by the relative key (minor i is major vi), and any chord the scale makes diminished or augmented swapped for its
    neighbour a third away. Harmonic and melodic minor take the degrees as written (ii-V-i is then ii dim - V - i)."""
    if scale not in (HARM, MELO):
        if not major and scale in MAJORISH: prog = [((d + 5) % 7, b) for d, b in prog]
        if major and scale not in MAJORISH: prog = [((d + 2) % 7, b) for d, b in prog]
    out = []
    for d, b in prog:
        if not good(d, scale) and not (jazz and d % 7 in (1, 6)):
            d = next(x for x in ((d + 2) % 7, (d - 2) % 7, (d + 5) % 7, 0) if good(x, scale))
        out.append((d, b))
    return out
class Phrase:
    def __init__(s): s.notes = []
    def add(s, at, ln, deg, vel=.8, alt=0):
        if ln > 0: s.notes.append([int(round(at)), int(max(1, round(ln))), int(deg), int(alt), float(vel)])
def segments(prog, bars):
    """The progression stretched or repeated to the phrase: [(start tick, length, root degree)]."""
    total = sum(b for _, b in prog); out = []; t = 0
    scale = 1 if total <= bars else bars / total  # a long progression squeezed into a short phrase plays faster
    while t < bars * BAR - 1e-9:
        for d, b in prog:
            ln = b * BAR * scale
            if t >= bars * BAR - 1e-9: break
            out.append((int(round(t)), int(round(min(ln, bars * BAR - t))), d)); t += ln
    return out
def tones(root, ext):
    t = [root, root + 2, root + 4]
    if ext >= 7: t.append(root + 6)
    if ext >= 9: t = [root, root + 2, root + 6, root + 8]  # ninths drop the fifth, as players do
    return t
def fold(d, lo, hi):
    while d < lo: d += 7
    while d > hi: d -= 7
    return d
def voicing(chord, prev, lo, hi, scale=MINOR):
    """Places each chord tone in its octave so the chord moves as little as possible from the last one."""
    opts = [[x for x in range(lo, hi + 1) if (x - t) % 7 == 0] for t in chord]
    best, score = None, 1e9
    for combo in itertools.product(*opts):
        if len(set(combo)) < len(combo): continue
        v = sorted(combo); spread = v[-1] - v[0]
        if spread > 9: continue
        sc = sum(min(abs(a - b) for b in prev) for a in v) if prev else abs(sum(v) / len(v) - (lo + hi) / 2) * 2
        sc += .3 * spread + sum(3 for a, b in zip(v, v[1:]) if semis(b, scale) - semis(a, scale) == 1)
        if sc < score: best, score = v, sc
    return best or sorted(fold(t, lo, hi) for t in chord)
def chord_at(segs, tick):
    for st, ln, d in segs:
        if st <= tick < st + ln: return d
    return segs[-1][2]
def vel_of(tick, rnd, base=.78):
    v = base + (.14 if tick % T == 0 else .06 if tick % 6 == 0 else -.08) + rnd.uniform(-.04, .04)
    if tick % BAR == 0: v += .06
    return min(1, max(.3, v))
def masks(rnd, *options): return rnd.choice(options)
def bits(m): return [i for i, c in enumerate(m) if c == 'x']

# ---------------------------------------------------------------- bass
def bass(style, segs, bars, ext, rnd):
    p = Phrase(); root = lambda d: fold(d, -3, 3)
    var = rnd.randrange(4)
    for i, (st, ln, d) in enumerate(segs):
        r = root(d); nxt = root(segs[(i + 1) % len(segs)][2]); end = st + ln
        def last(t): return t >= end - T  # the last beat of a chord: room for an approach note
        if style == 'offbeat':
            for t in range(st, end, T):
                n = r + (7 if var == 1 and (t // T) % 4 == 3 else 0) + (4 if var == 2 and (t // T) % 2 == 1 else 0)
                p.add(t + 6, 5, n, .82 + (.1 if (t // T) % 2 else 0))
                if var == 3 and (t // T) % 4 == 3: p.add(t + 9, 3, r + 7, .7)
        elif style in ('rolling', 'gallop'):
            pat = (3, 6, 9) if style == 'gallop' else masks(rnd, (3, 6, 9), (6, 9), (3, 6, 9))
            for t in range(st, end, T):
                for k in pat:
                    n = r + (7 if var == 1 and k == 9 and (t // T) % 2 else 0) + (-1 if var == 2 and k == 9 and last(t) and style == 'gallop' else 0)
                    p.add(t + k, 2, n, .9 if k == 6 else .72)
        elif style == 'sync16':
            m = masks(rnd, 'x..x..x...x..x..', 'x..x...x..x.x...', '..x...x...x...x.', 'x....x..x...x..x')
            for t in range(st, end, BAR):
                for k, s16 in enumerate(bits(m)):
                    a = t + 3 * s16
                    if a >= end: continue
                    n = [r, r, r + 7, r + 4][k % 4] if var else r
                    p.add(a, 2, n, vel_of(a, rnd))
        elif style in ('deep', 'tech', 'afro', 'garage', 'bass_house', 'slap', 'boom', 'lofi', 'rnb', 'gfunk', 'drill', '808', 'disco', 'octave'):
            pats = {
                'deep': [[(0, 9, 0), (12, 3, 7), (18, 6, 0), (30, 3, 6), (39, 6, 4)], [(0, 6, 0), (9, 3, 0), (21, 3, 7), (27, 6, 0), (42, 3, 4)], [(3, 6, 0), (18, 3, 0), (24, 6, 4), (36, 9, 6)]],
                'tech': [[(6, 3, 0), (18, 3, 0), (24, 2, 0), (30, 3, 0), (42, 3, 0)], [(3, 2, 0), (6, 3, 0), (18, 3, 7), (30, 3, 0), (39, 3, 0)], [(6, 4, 0), (15, 2, 0), (18, 4, 0), (30, 4, 0), (42, 4, 1)]],
                'afro': [[(0, 6, 0), (9, 3, 0), (18, 6, 4), (30, 6, 0), (36, 3, 7)], [(0, 9, 0), (15, 3, 6), (24, 6, 0), (33, 6, 4)], [(6, 3, 0), (12, 6, 0), (24, 3, 0), (30, 9, 4)]],
                'garage': [[(0, 8, 0), (18, 6, 0), (27, 3, -7), (36, 9, 0)], [(0, 6, 0), (9, 3, 7), (21, 6, 0), (33, 3, 4), (39, 6, 0)], [(3, 6, 0), (15, 3, 0), (24, 8, 4), (39, 6, 0)]],
                'bass_house': [[(6, 3, 0), (12, 3, 0), (18, 3, 7), (30, 3, 0), (36, 3, 0), (42, 3, 6)], [(0, 3, 0), (6, 3, 0), (15, 3, 0), (24, 3, 0), (30, 6, 7), (42, 3, 0)]],
                'slap': [[(0, 4, 0), (6, 4, 7), (12, 4, 0), (18, 4, 7), (24, 4, 0), (30, 4, 7), (36, 4, 0), (42, 4, 7)], [(0, 6, 0), (9, 3, 0), (18, 4, 7), (24, 6, 0), (33, 3, 0), (42, 4, 7)]],
                'boom': [[(0, 18, 0), (30, 6, 0), (39, 6, 4)], [(0, 12, 0), (21, 3, 0), (24, 12, 4), (42, 6, 6)], [(0, 21, 0), (27, 3, 0), (30, 12, -3)]],
                'lofi': [[(0, 16, 0), (24, 8, 4), (36, 10, 0)], [(0, 22, 0), (30, 15, 4)], [(0, 10, 0), (18, 6, 2), (24, 18, 4)]],
                'rnb': [[(0, 15, 0), (18, 6, 7), (27, 3, 6), (30, 15, 4)], [(0, 9, 0), (12, 6, 4), (24, 15, 0), (42, 6, 6)], [(0, 24, 0), (30, 6, 4), (39, 6, 6)]],
                'gfunk': [[(0, 6, 0), (9, 3, 7), (12, 3, 6), (18, 6, 4), (27, 3, 2), (30, 6, 0), (39, 3, -1), (42, 6, 0)], [(0, 9, 0), (12, 3, 0), (18, 3, 4), (21, 3, 6), (24, 9, 7), (36, 6, 4), (42, 6, 2)]],
                'drill': [[(0, 9, 0), (9, 9, 1), (21, 6, 0), (30, 12, -1), (42, 6, 0)], [(0, 6, 0), (12, 6, 0), (21, 15, 7), (39, 9, 1)], [(0, 15, 0), (18, 9, -2), (30, 6, 0), (36, 12, 1)]],
                '808': [[(0, 30, 0), (33, 12, 0)], [(0, 21, 0), (24, 6, 0), (30, 18, 7)], [(0, 9, 0), (12, 21, 0), (36, 6, 7), (42, 6, 0)], [(0, 36, 0), (39, 9, -3)]],
                'disco': [[(0, 4, 0), (6, 4, 7), (12, 4, 0), (18, 4, 7), (24, 4, 0), (30, 4, 7), (36, 3, 0), (39, 3, 7), (42, 4, 4)], [(0, 5, 0), (6, 5, 7), (12, 5, 4), (18, 5, 7), (24, 5, 0), (30, 5, 7), (36, 5, 6), (42, 5, 7)]],
                'octave': [[(0, 4, 0), (6, 4, 7), (12, 4, 0), (18, 4, 7), (24, 4, 0), (30, 4, 7), (36, 4, 0), (42, 4, 7)], [(6, 5, 0), (18, 5, 7), (30, 5, 0), (42, 5, 7)]],
            }[style]
            pat = pats[var % len(pats)]
            for t in range(st, end, BAR):
                for a, l, off in pat:
                    if t + a >= end: continue
                    n = r + off
                    if style in ('808', 'drill') and off == 7 and rnd.random() < .3: n = r + 4
                    ov = 1 if style in ('808', 'drill', 'gfunk') and off != 0 else 0  # 808 slides: overlap a tick, legato glides
                    p.add(t + a, min(l + ov, end - (t + a) + ov), n, vel_of(t + a, rnd))
                if style in ('boom', 'lofi', 'rnb', 'gfunk') and t + BAR >= end and nxt != r and rnd.random() < .7:  # walk into the next chord
                    p.notes = [x for x in p.notes if not (x[0] >= end - 6 and x[0] < end)]
                    p.add(end - 6, 6, nxt - 1 if nxt > r else nxt + 1, .7)
        elif style == 'walking':
            for t in range(st, end, T):
                b = (t - st) // T; ch = tones(d, 7); ch = [fold(x, -3, 6) for x in ch]
                if b == 0: n = r
                elif t + T >= end: n = nxt; alt = -1 if rnd.random() < .6 else 1; p.add(t, T - 1, n, .74, alt); continue
                else: n = rnd.choice(ch + [r + 4, r + 2])
                p.add(t, T - 1, n, vel_of(t, rnd, .76))
    return p

# ---------------------------------------------------------------- chords
CH = {
    'gate': ['x.xx.xx.x.xx.xx.', 'xx.xx.x.xx.xx.x.', 'x.x.xx.xx.x.xx.x', 'xxx.xx.xxxx.xx.x'],
    'pluck_stab': ['..x..x..x..x..x.', 'x..x..x...x..x..', '..x...x...x...x.'],
    'offbeat_stab': ['..x...x...x...x.'],
    'deep_stab': ['x..x.....x..x...', '...x..x.....x...', 'x.....x..x......', '..x..x......x..x'],
    'piano': ['x..x..x.x..x..x.', 'x..x..x...x.x...', '..x.x..x..x.x..x'],
    'organ': ['x..x...x..x...x.', '..x..x.x....x...', 'x....x....x..x..'],
    'disco': ['.x.x.x.x.x.x.x.x', '..xx..xx..xx..xx', 'x.x..xx.x.x..xx.'],
    'afro_stab': ['x....x....x..x..', '..x..x...x..x...', 'x..x...x..x.....'],
    'boom_stab': ['x.......x..x....', 'x.....x...x.....', '...x......x.x...'],
    'gfunk_keys': ['..x...x...x...x.', 'x.....x.x.....x.'],
    'comp': ['x.....x.........', '..x.......x.....', 'x.....x...x.....', '...x......x.....'],
}
LONG = ('pad', 'trap_pad', 'lofi_keys', 'rnb_keys', 'neo', 'quartal')
def chords(style, segs, bars, ext, rnd, scale):
    p = Phrase(); prev = None; lo, hi = (0, 9) if style not in ('comp', 'neo') else (1, 10)
    sh = rnd.choice([0, 0, 1, 2, -1]); lo, hi = lo + sh, hi + sh  # where the chords sit varies from set to set
    m = rnd.choice(CH[style]) if style in CH else None
    feel = rnd.choice(['whole', 'halves', 'dotted', 'whole', 'push'])
    for i, (st, ln, d) in enumerate(segs):
        if style == 'quartal': ch = [d, d + 3, d + 6, d + 9]
        elif style == 'comp': ch = [d + 2, d + 4, d + 6, d + 8] if ext >= 9 else [d + 2, d + 4, d + 6]  # rootless: the bass has the root
        else: ch = tones(d, 3 if style in ('gate', 'trap_pad', 'piano') and ext < 9 else ext)
        if len(ch) == 3 and rnd.random() < .2: ch = [d, d + rnd.choice([1, 3]), d + 4]  # now and then a sus2 or sus4
        v = voicing(ch, prev, lo, hi, scale); prev = v; end = st + ln
        push = 6 if style in ('neo', 'rnb_keys') and i > 0 and rnd.random() < .5 else 0  # the change arrives an eighth early
        if style in LONG:
            hits = [(st - push, ln + push - 1)]
            if ln >= BAR and style in ('pad', 'trap_pad', 'quartal'):
                if feel == 'halves': hits = [(st, 22), (st + 24, ln - 25)]
                elif feel == 'dotted': hits = [(st, 16), (st + 18, 16), (st + 36, ln - 37)]
                elif feel == 'push' and i > 0: hits = [(st - 3, ln + 2)]
            if style in ('lofi_keys', 'rnb_keys') and ln >= BAR: hits = [(st - push, 22 + push), (st + 30, 16)]
            if style == 'neo' and ln >= BAR: hits = [(st - push, 33 + push), (st + 36, 10)]
            for a, l in hits:
                for k, x in enumerate(v): p.add(a, min(l, end - a), x, .74 if k else .8)
        else:
            gate = {'gate': 2, 'disco': 2, 'pluck_stab': 3, 'offbeat_stab': 3}.get(style, 5)
            for t in range(st, end, BAR):
                for s16 in bits(m):
                    a = t + 3 * s16
                    if a >= end: continue
                    l = gate if style != 'comp' else 5
                    for x in v: p.add(a, min(l, end - a), x, vel_of(a, rnd, .74))
    return p

# ---------------------------------------------------------------- melody
RH = {  # a bar of rhythm: (tick, length)
    'prog_lead': [[(0, 6), (9, 3), (12, 6), (21, 9), (36, 6), (42, 6)], [(0, 9), (9, 9), (18, 6), (30, 9), (39, 9)], [(6, 6), (12, 6), (18, 12), (36, 3), (39, 9)]],
    'anthem': [[(0, 6), (6, 6), (12, 12), (24, 6), (30, 6), (36, 12)], [(0, 9), (9, 9), (18, 6), (24, 9), (33, 9), (42, 6)], [(0, 18), (18, 6), (24, 6), (30, 18)]],
    'acid': [[(0, 3), (3, 3), (6, 3), (9, 3), (12, 3), (15, 3), (18, 3), (21, 3), (24, 3), (27, 3), (30, 3), (33, 3), (36, 3), (39, 3), (42, 3), (45, 3)]],
    'mel_techno': [[(0, 12), (18, 6), (24, 12), (42, 6)], [(0, 6), (6, 6), (12, 18), (36, 12)], [(3, 9), (12, 12), (30, 6), (36, 12)]],
    'house_hook': [[(0, 3), (6, 3), (12, 6), (21, 3), (27, 9), (39, 6)], [(3, 3), (9, 6), (18, 3), (24, 6), (33, 3), (39, 6)], [(0, 6), (9, 3), (15, 6), (27, 3), (30, 6), (42, 3)]],
    'tech_hook': [[(0, 3), (9, 3), (12, 3), (24, 3), (33, 3), (36, 3)], [(6, 3), (15, 3), (18, 6), (30, 3), (39, 3), (42, 3)]],
    'afro_lead': [[(0, 6), (9, 3), (12, 9), (24, 6), (33, 3), (36, 9)], [(3, 6), (12, 6), (21, 3), (30, 6), (39, 9)]],
    'piano_lead': [[(0, 6), (6, 6), (12, 9), (24, 6), (30, 6), (36, 9)], [(0, 9), (12, 3), (15, 9), (27, 6), (33, 15)]],
    'disco_lead': [[(0, 3), (6, 3), (12, 6), (18, 3), (24, 9), (36, 3), (42, 6)], [(3, 6), (9, 3), (15, 9), (27, 3), (30, 6), (39, 9)]],
    'boom_lead': [[(0, 12), (18, 6), (24, 18)], [(0, 6), (9, 9), (24, 6), (33, 12)], [(6, 12), (24, 12), (39, 9)]],
    'trap_bell': [[(0, 4), (4, 4), (8, 4), (12, 12), (24, 4), (28, 4), (32, 4), (36, 12)], [(0, 6), (6, 6), (12, 6), (24, 12), (36, 6), (42, 6)], [(0, 12), (16, 4), (20, 4), (24, 12), (40, 8)]],
    'drill_lead': [[(0, 8), (8, 8), (16, 8), (30, 6), (36, 12)], [(0, 12), (12, 4), (16, 4), (20, 4), (24, 24)], [(6, 6), (12, 12), (32, 8), (40, 8)]],
    'lofi_lead': [[(0, 12), (15, 9), (24, 6), (30, 18)], [(6, 6), (12, 18), (36, 12)], [(0, 9), (12, 12), (30, 12)]],
    'gfunk_lead': [[(0, 18), (18, 6), (24, 24)], [(0, 24), (30, 18)], [(6, 12), (18, 6), (24, 24)]],
    'phonk': [[(0, 3), (3, 3), (9, 3), (12, 3), (18, 3), (24, 3), (27, 3), (33, 3), (36, 3), (42, 3)], [(0, 3), (6, 3), (9, 3), (15, 3), (18, 3), (24, 3), (30, 3), (33, 3), (39, 3), (42, 3)]],
    'rnb_lead': [[(0, 9), (9, 3), (12, 12), (27, 3), (30, 18)], [(3, 6), (9, 6), (18, 12), (33, 15)]],
    'jazz_line': [[(0, 6), (6, 6), (12, 6), (18, 6), (24, 12), (39, 9)], [(6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 12)], [(0, 12), (12, 4), (16, 4), (20, 4), (24, 12), (36, 12)]],
    'bebop': [[(0, 6), (6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 6), (42, 6)], [(6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 6), (42, 6)]],
}
LEAP = {'acid': 7, 'phonk': 4, 'bebop': 3, 'jazz_line': 4}
def melody(style, segs, bars, ext, rnd, scale):
    p = Phrase(); lo, hi = (0, 11) if style not in ('acid', 'phonk', 'tech_hook') else (-2, 9)
    rh = rnd.choice(RH[style]); rh2 = rnd.choice(RH[style])
    plan = {1: ['A'], 2: ['A', 'B'], 4: ['A', 'A', 'B', 'C'], 8: ['A', 'A', 'B', 'C', 'A', 'A', 'B', 'D']}[bars]
    if style in ('acid', 'phonk', 'tech_hook') and bars > 1: plan = ['A'] * (bars - 1) + ['C']
    motif = None; pos = rnd.randint(2, 6); acc = 'x' * 16
    if style == 'acid': acc = rnd.choice(['x.xxx.xxx.xxx.xx', 'xx.xx.xx.x.xx.xx', '.xxx.xxx.xxx.xxx', 'x.x.xxx.x.xxxx.x'])
    for b, part in enumerate(plan):
        t0 = b * BAR; ch = tones(chord_at(segs, t0), ext); bar_rh = rh2 if part in ('B', 'D') and rh2 != rh else rh
        if style == 'acid': bar_rh = [(a, l) for a, l in rh if acc[a // 3] == 'x']
        if part == 'A' and motif is not None:  # the motif again, moved to the new chord's nearest tones on strong beats
            for (a, l), n in zip(bar_rh, motif):
                c = tones(chord_at(segs, t0 + a), ext)
                if a % T == 0: n = min((x for c0 in c for x in range(c0 - 14, c0 + 15, 7) if lo <= x <= hi), key=lambda x: abs(x - n))
                p.add(t0 + a, l, n, vel_of(a, rnd))
            continue
        notes = []
        for k, (a, l) in enumerate(bar_rh):
            c = tones(chord_at(segs, t0 + a), ext); strong = a % T == 0
            last = part in ('C', 'D') and k == len(bar_rh) - 1
            if strong or last or not notes:
                cand = [x for c0 in c for x in range(c0 - 14, c0 + 15, 7) if lo <= x <= hi]
                if last: cand = [x for x in cand if (x - chord_at(segs, t0 + a)) % 7 in (0, 2)] or cand
                n = min(cand, key=lambda x: abs(x - pos) + (rnd.random() * 2.5 if not last else 0))
            else:
                step = rnd.choice([-1, 1, 1, -1, 2, -2]) if style not in LEAP else rnd.choice([-1, 1, 2, -2, LEAP[style], -LEAP[style] if style == 'acid' else -1])
                n = max(lo, min(hi, pos + step))
            if last: l = max(l, min(BAR - a, 12))
            notes.append(n); pos = n
            p.add(t0 + a, l, n, vel_of(a, rnd) + (.12 if style == 'acid' and k % 3 == 0 else 0))
        if part == 'A' and motif is None: motif = notes
    if style == 'bebop':  # chromatic approach into each bar's first note
        for x in p.notes:
            if x[0] % BAR == BAR - 6 and rnd.random() < .7: x[3] = 0
        firsts = [x for x in p.notes if x[0] % BAR == 0 and x[0] > 0]
        for f in firsts:
            before = [x for x in p.notes if x[0] == f[0] - 6]
            if before: before[0][2], before[0][3] = f[2], (-1 if rnd.random() < .6 else 1)
    if style in ('gfunk_lead',):  # slides: overlap a tick so a legato sound glides
        for i in range(len(p.notes) - 1):
            if p.notes[i + 1][0] - (p.notes[i][0] + p.notes[i][1]) <= 0: p.notes[i][1] += 1
    return p

# ---------------------------------------------------------------- arps
AR = {
    'trance_arp': (3, [[0, 1, 2, 3, 2, 1, 2, 3], [0, 2, 1, 3, 2, 4, 3, 1], [0, 1, 2, 4, 2, 1, 0, 1], [0, 2, 4, 2, 0, 2, 4, 5]], 'xxxxxxxxxxxxxxxx'),
    'prog_pluck': (3, [[0, 2, 1, 3, 2, 4], [0, 1, 3, 2, 4, 3]], None),
    'acid_arp': (3, [[0, 0, 1, 0, 2, 0, 1, 3], [0, 3, 0, 1, 0, 2, 0, 3]], 'xx.xx.xxx.xx.xxx'),
    'house_pluck': (3, [[0, 2, 1, 2], [0, 1, 2, 1, 3, 2]], '..x..x..x.x...x.'),
    'afro_arp': (3, [[0, 1, 2, 1], [0, 2, 3, 1]], 'x..x..x...x..x..'),
    'trap_arp': (4, [[0, 1, 2, 3, 2, 1], [0, 2, 1, 3, 1, 2], [3, 2, 1, 0, 1, 2]], None),
    'lofi_arp': (6, [[0, 1, 2, 3, 2, 1, 2, 1], [0, 2, 3, 1, 2, 4, 3, 2]], 'x.x.x.x.'),
    'jazz_arp': (4, [[0, 1, 2, 3, 4, 3], [0, 2, 1, 3, 2, 4]], None),
}
def arp(style, segs, bars, ext, rnd, scale):
    p = Phrase(); step, pats, m = AR[style]; pat = rnd.choice(pats)
    if style == 'prog_pluck': m = rnd.choice(['x..x..x.x..x..x.', 'x.xx.x..x.xx.x..', 'x..x..x...x..x..'])
    if m is None: m = 'x' * (BAR // step)
    lo = 0; k = 0
    for st, ln, d in segs:
        ch = sorted(set(fold(x, lo, lo + 6) for x in tones(d, max(ext, 7) if style == 'jazz_arp' else ext)))
        ladder = ch + [x + 7 for x in ch] + [x + 14 for x in ch]
        for t in range(st, st + ln, step):
            i = (t // step) % len(m)
            if m[i] != 'x': continue
            n = ladder[pat[k % len(pat)] % len(ladder)]; k += 1
            p.add(t, step - (1 if step >= 3 else 0), n, vel_of(t, rnd, .72) + (.1 if (t % BAR) == 0 else 0))
    return p

# ---------------------------------------------------------------- the library
ALPHA = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_'
def enc(notes):
    out = []
    for at, ln, deg, alt, vel in sorted(notes):
        v = max(0, min(15, int(round(vel * 16)) - 1))
        assert 0 <= at < 4096 and 1 <= ln < 4096 and -24 <= deg < 40, (at, ln, deg)
        out.append(ALPHA[at >> 6] + ALPHA[at & 63] + ALPHA[ln >> 6] + ALPHA[ln & 63] + ALPHA[deg + 24] + ALPHA[(alt + 1) * 16 + v])
    return ''.join(out)
def settle(notes, segs, ext, scale, bars):
    """A line note that sounds on a beat a semitone from a chord tone it is not rubs against the chords: a note that starts
    on the beat moves to the nearest chord tone, one that starts before it ends at the beat."""
    out = []
    for x in notes:
        at, ln, deg = x[0], x[1], x[2]; beat = at if at % T == 0 else (at // T + 1) * T
        if beat >= at + ln or beat >= bars * BAR: out.append(x); continue
        ch = tones(chord_at(segs, beat), ext); pcs = {semis(c, scale) % 12 for c in ch}; me = semis(deg, scale, x[3]) % 12
        if me in pcs or not any((me - c) % 12 in (1, 11) for c in pcs): out.append(x); continue
        if at == beat: x[2] = min((c + 7 * k for c in ch for k in range(-3, 4)), key=lambda d: abs(d - deg)); x[3] = 0; out.append(x)
        elif beat - at >= 2: x[1] = beat - at; out.append(x)
    return out
def tidy(p, role, bars):
    n = [x for x in p.notes if 0 <= x[0] < bars * BAR]
    for x in n: x[1] = min(x[1], bars * BAR + 2 - x[0])
    n.sort()
    if role != 'Chords':  # one line: a note ends where the next begins (a tick over is a slide and stays)
        out = []
        for x in n:
            if out and out[-1][0] == x[0]: continue
            if out and out[-1][0] + out[-1][1] > x[0] + 1: out[-1][1] = x[0] - out[-1][0]
            out.append(x)
        n = out
    else:  # the same note twice at once is once
        seen = set(); out = []
        for x in n:
            if (x[0], x[2], x[3]) in seen: continue
            seen.add((x[0], x[2], x[3])); out.append(x)
        n = out
    return n
def build():
    rows = []; used = set(); sigs = set(); rnd0 = random.Random(19)
    for gi, g in enumerate(GENRES):
        words = list(WORDS[g]); rnd0.shuffle(words); wi = 0
        for si, s in enumerate(G[g]):
            made = 0; set_no = 0
            while made < s['count']:
                while words[wi % len(words)] in used: wi += 1
                word = words[wi % len(words)]; wi += 1; used.add(word)
                rnd = random.Random(gi * 1000003 + si * 10007 + set_no * 101 + 7)
                bars = rnd.choice(s['bars']); scale = rnd.choice(s['scales']); prog = rnd.choice(s['progs']); bpm = s['bpm'] + rnd.choice([-2, 0, 0, 2])
                prog = fit(prog, scale, s['major'], g == 'Jazzy')
                segs = segments(prog, bars); best = None
                for attempt in range(60):
                    r2 = random.Random(rnd.random() * 1e9 + attempt); parts = []
                    for role in ROLES:
                        st = s['style'][role]
                        if role == 'Bass': ph = bass(st, segs, bars, s['ext'], r2)
                        elif role == 'Chords': ph = chords(st, segs, bars, s['ext'], r2, scale)
                        elif role == 'Lead': ph = melody(st, segs, bars, s['ext'], r2, scale)
                        else: ph = arp(st, segs, bars, s['ext'], r2, scale)
                        if role != 'Chords' and g != 'Jazzy': ph.notes = settle(ph.notes, segs, s['ext'], scale, bars)
                        notes = tidy(ph, role, bars); parts.append((role, notes, (role, tuple((x[0], x[2], x[3]) for x in notes))))
                    dup = sum(1 for _, n, g in parts if not n or g in sigs)
                    if best is None or dup < best[0]: best = (dup, parts, bars)
                    if dup == 0: break
                    if attempt in (10, 20, 30): prog = fit(rnd.choice(s['progs']), scale, s['major'], g == 'Jazzy'); bars = rnd.choice(s['bars']); segs = segments(prog, bars)
                bars = best[2]
                for role, notes, g in best[1]:
                    if made >= s['count']: break
                    if g in sigs:  # still the same as another after every try: the same line an octave up is at least its own
                        for x in notes: x[2] += 7 if role != 'Bass' else -7
                        g = (role, tuple((x[0], x[2], x[3]) for x in notes))
                    sigs.add(g)
                    rows.append(dict(name='%s %s' % (word, role), genre=gi, sub=si, role=ROLES.index(role), bars=bars, scale=scale, bpm=bpm, swing=s['swing'], notes=notes))
                    made += 1
                set_no += 1
    return rows
def write(rows, path='engine/ChopLibrary.h'):
    subs = [[s['name'] for s in G[g]] for g in GENRES]; most = max(len(x) for x in subs)
    L = ['// Axechops library (TapparSAW 1.9): written by tools/chops_19.py. Do not edit by hand; run the script again.',
         '// %d phrases. Each note is six characters of ALPHA: start (2), length (2), degree + 24, (alteration + 1) * 16 + velocity step.' % len(rows),
         '#pragma once', '#include <cstdint>', 'namespace engine {',
         'struct ChopInfo { const char* name; uint8_t genre, sub, role, bars, scale, bpm, swing; const char* notes; };',
         'constexpr int kChopGenres = %d, kChopSubsMost = %d, kChopRoles = %d;' % (len(GENRES), most, len(ROLES)),
         'inline const char* const kChopGenreNames[kChopGenres] = {%s};' % ', '.join('"%s"' % g for g in GENRES),
         'inline const char* const kChopRoleNames[kChopRoles] = {%s};' % ', '.join('"%s"' % r for r in ROLES),
         'inline const int kChopSubCount[kChopGenres] = {%s};' % ', '.join(str(len(x)) for x in subs),
         'inline const char* const kChopSubNames[kChopGenres][kChopSubsMost] = {%s};' % ', '.join('{' + ', '.join('"%s"' % n for n in x) + '}' for x in subs),
         'inline const ChopInfo kChops[] = {']
    for r in rows:
        L.append('    {"%s", %d, %d, %d, %d, %d, %d, %d, "%s"},' % (r['name'], r['genre'], r['sub'], r['role'], r['bars'], r['scale'], r['bpm'], r['swing'], enc(r['notes'])))
    L += ['};', 'constexpr int kNumChops = (int)(sizeof kChops / sizeof kChops[0]);', '} // namespace engine', '']
    open(path, 'w').write('\n'.join(L))
if __name__ == '__main__':
    rows = build(); write(rows)
    from collections import Counter
    print(len(rows), 'phrases', dict(Counter(GENRES[r['genre']] for r in rows)), 'notes', sum(len(r['notes']) for r in rows))
