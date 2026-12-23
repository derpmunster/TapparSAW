#!/usr/bin/env python3
"""Axechops for guitars and pianos (1.12): three more genres on top of the 900 phrases of 1.9, written by tools/chops_19.py's
machinery with styles of their own, so the library goes to 1,800. The owner (2026-12-21): "Let's add Axechops for guitars and
pianos as well. A relative number to the ones that exist. Would be nice to get some heavy metal, hard rock, country, and punk
riffs for the electric guitar, jazz, soul, blues and house sequences for the acoustic guitar and pianos and then a mix of
electronic music genre sequences for both."

- Rock (300): Heavy metal, Hard rock, Country, Punk. Riffs for the electric guitar: the bass is the bass guitar, Chords are power
  chords and strums, Lead the riff or the lick, Arp the picking pattern.
- Acoustic (300): Jazz, Soul, Blues, House. For the acoustic guitar and the pianos: walking and shuffle basses, comping and
  strums, lines and licks, fingerpicking and broken chords.
- Electronic (300): Synthwave, Techno, Drum & Bass, Ambient, Pop, Breakbeat. For both.

Everything is written from music theory as before: scale degrees with chromatic alterations (the blue notes, the metal riff's
flat second and flat fifth, country's slides into the third), 12 ticks a beat, names made of a word and the role, never a song
or an artist. Power chords are root, fifth and octave. Phrases in a set share a progression and a scale.

Run from the repository root:  python3 tools/chops_112.py      (deterministic; rewrites engine/ChopLibrary.h with all 1,800)
Check it:                       python3 dev/bench/chops19.py
"""
import random, sys
sys.path.insert(0, 'tools')
import chops_19 as C
import perf_112 as perf  # the guitar performances (1.12)
import solos_114  # the solos written by hand (1.14)
from chops_19 import (T, BAR, ROLES, MINOR, MAJOR, DORIAN, PHRYGIAN, MIXO, LYDIAN, HARM, MELO, Phrase, segments, tones, fold, voicing, chord_at,
                      vel_of, masks, bits, fit, settle, tidy, semis)

P, P2, PH = C.P, C.P2, C.PH
sub = C.sub
# ---------------------------------------------------------------- the genres (appended after Jazzy: saved projects count on the order)
# Rock: 300
sub('Rock', 'Heavy metal', 90, 150, 0, [MINOR, PHRYGIAN, HARM], [P(0, 0, 0, 0), P(0, 0, 1, 0), P(0, 0, 5, 6), P2(0, 1), P(0, 3, 0, 1), P(0, 0, 6, 0)], 3, 'metal', 'power', 'metal_riff', 'metal_pick', (1, 2, 4))
sub('Rock', 'Hard rock', 80, 124, 0, [MINOR, DORIAN, MIXO], [P(0, 0, 5, 6), P(0, 6, 5, 0), P2(0, 5), P(0, 3, 6, 0), P(0, 5, 0, 6), P(0, 0, 3, 4)], 3, 'rock8', 'power', 'rock_riff', 'rock_pick', (2, 4))
sub('Rock', 'Country', 60, 112, 0, [MAJOR, MIXO], [P(0, 0, 3, 4), P2(0, 3), P(0, 4, 0, 4), P(0, 3, 4, 0), P(0, 5, 3, 4)], 3, 'country', 'strum', 'country_lick', 'travis', (2, 4), major=True)
sub('Rock', 'Punk', 70, 172, 0, [MAJOR, MINOR, MIXO], [P(0, 3, 4, 4), P(0, 5, 3, 4), P(0, 0, 3, 4), P(0, 4, 5, 3), P(0, 3, 0, 4)], 3, 'punk', 'punk_power', 'punk_lead', 'octave_pick', (2, 4), major=True)
# Acoustic: 300
sub('Acoustic', 'Jazz', 80, 126, 58, [MAJOR, DORIAN, MELO], [P(1, 4, 0, 5), P(0, 5, 1, 4), P(2, 5, 1, 4), PH(1, 4) + PH(0, 5) + PH(1, 4) + P(0), P(0, 0, 3, 3)], 9, 'walking', 'comp', 'jazz_line', 'jazz_arp', (4, 8), major=True)
sub('Acoustic', 'Soul', 70, 94, 26, [DORIAN, MAJOR, MINOR], [P(1, 4, 0, 5), P(0, 3, 2, 4), P(3, 2, 1, 4), P(0, 5, 3, 4), P2(0, 3)], 9, 'soul', 'soul_keys', 'soul_line', 'piano_arp', (2, 4), major=True)
sub('Acoustic', 'Blues', 80, 100, 45, [MIXO, DORIAN, MINOR], [P(0, 0, 0, 0), P(0, 0, 3, 3), P(4, 3, 0, 0), P(0, 0, 0, 0) + P(3, 3, 0, 0) + P(4, 3, 0, 4), P2(0, 3)], 7, 'blues', 'blues_comp', 'blues_lick', 'blues_arp', (2, 4, 8))
sub('Acoustic', 'House', 70, 122, 8, [MINOR, DORIAN, MAJOR], [P(0, 5, 3, 4), P(0, 3), P(5, 3, 0, 4), P(0, 6, 5, 4), P2(0, 5)], 7, 'octave', 'piano', 'piano_lead', 'piano_arp', (2, 4), major=True)
# Electronic: 300
sub('Electronic', 'Synthwave', 60, 104, 0, [MINOR, DORIAN, MAJOR], [P(0, 5, 2, 6), P(0, 3, 5, 4), P(5, 6, 0, 0), P(0, 6, 5, 3)], 7, 'octave', 'wave_chords', 'anthem', 'wave_arp', (4, 8))
sub('Electronic', 'Techno', 50, 132, 0, [MINOR, PHRYGIAN], [P(0, 0, 0, 0), P(0, 0, 0, 1), P2(0, 6), P(0, 0, 5, 0)], 3, 'tech', 'offbeat_stab', 'tech_hook', 'acid_arp', (1, 2, 4))
sub('Electronic', 'Drum & Bass', 60, 174, 0, [MINOR, DORIAN, HARM], [P2(0, 5), P(0, 0, 5, 6), P(0, 3, 0, 4), P(0, 0, 6, 6)], 7, 'reese', 'pad', 'dnb_lead', 'dnb_arp', (2, 4))
sub('Electronic', 'Ambient', 40, 80, 0, [LYDIAN, MAJOR, DORIAN, MINOR], [P2(0, 3), P2(0, 5), P(0, 0, 4, 4) + P(5, 5, 3, 3)], 9, 'drone', 'pad', 'ambient_line', 'ambient_arp', (4, 8))
sub('Electronic', 'Pop', 50, 118, 0, [MAJOR, MINOR], [P(0, 4, 5, 3), P(5, 3, 0, 4), P(0, 5, 3, 4), P(3, 0, 4, 5), P(0, 3, 4, 4)], 3, 'pop8', 'piano', 'pop_hook', 'pop_pluck', (2, 4), major=True)
sub('Electronic', 'Breakbeat', 40, 136, 14, [MINOR, DORIAN], [P(0, 0, 5, 6), P(0, 3), P2(0, 6), P(0, 0, 3, 4)], 7, 'breaks', 'deep_stab', 'house_hook', 'house_pluck', (2, 4))
C.GENRES += ['Rock', 'Acoustic', 'Electronic']
C.WORDS.update({
    'Rock': 'Anvil Iron Thunderhead Blackout Wildfire Crankshaft Overdrive Razor Steelwork Hammerfall Voltage Nitro Ashes Grinder Backbone Ironclad Feedback Rumble Riptide Wrecker Granite Shotgun Juggernaut Cinderblock Highway Chrome Outlaw Barnstorm Dustbowl Mustang Prairie Sawmill Backroad Honky Rodeo Tumbleweed Creek Wagon Bootheel Pickup Hayride Moonshine Sundown Saddle Nashville Whiskey Spitfire Riot Pogo Ripcord Snarl Speedway Gutter Kickstart Mohawk Buzzsaw Basement Garage Sidewalk Shred Pistons Warlord Doomsday Titan Grimoire Bloodmoon Nightfall Rampart Steelheart Firebrand Ironside Thrasher Hellbent Blackwater Deadbolt Sledge Backfire Wildcat Rattler Skullcap Stormfront Tarmac Burnout Longhorn Lonestar Outskirts Coalmine Rustbelt Foundry Smokestack Hardtail Bandit Vandal Renegade Hooligan Scrapyard Detour Crosscut Floodgate Brimstone Avalanche Switchblade'.split(),
    'Acoustic': 'Porch Lantern Harbor Chestnut Sepia Willow Riverbend Hearth Cobalt Evening Marigold Dusk Clover Meadow Satin Mahogany Ember Velvet Juke Delta Crossroads Freight Mojo Bourbon Backporch Tin Roadhouse Shuffle Smokehouse Boxcar Levee Catfish Creole Dockside Gravel Hollow Attic Candlelight Sunday Kitchen Teapot Windowsill Birch Cedar Linen Postcard Lakeside Orchard Driftwood Twilight Rosewater Gingham Copperline Saltmarsh Firefly Honeycomb Barley Thistle Fernhill Amber Bluestone Chapel Doorstep Footpath Gaslamp Hayloft Inkwell Jasmine Kestrel Lullaby Moss Nightjar Oakleaf Pebble Quince Ripple Sorrel Tallow Umber Vesper Wren Yarrow Brookside Clockwork Dandelion Elm Fable Glade Hedgerow Ivy Juniper Kettle Lilac Marsh Nutmeg Olive Pinecone Quilt Rowan Sparrow Tulip'.split(),
    'Electronic': 'Neonline Gridlock Chromatic Laser Outrun Turbo Digital Vector Arcade Circuit Synthetic Hologram Pixel Modem Cassette Retrofit Dreamline Skyway Overpass Nightdrive Phosphor Binary Magnetic Static Monolith Reactor Conduit Kinetic Pulse Tremor Breaker Rupture Vortex Hydra Cyclone Amen Junglist Rollout Darkside Liquid Photon Isotope Glacier Driftglass Stillness Halcyon Oceanic Nimbus Cumulus Lowtide Mist Aurora Tundra Starfield Satellite Bubblegum Candy Popsicle Daydream Sunbeam Confetti Sprinkle Skyline Weekend Neon Radio Anthem Summer Glitter Fizz Rebound Backspin Funkbox Breakline Switchback Scratchpad Loopstation Crate Dubplate Lowend Subzero Freefall Hyperdrive Slipstream Afterburn Interstate Blacktop Coastline Mirage Moonbeam Glasswing Ionosphere Quantum Zenith Fathom Ultraviolet Spectrum Prism Horizon Nebula Orbital Lumen'.split(),
})
POWER = ('metal', 'rock8', 'punk')

# ---------------------------------------------------------------- bass: the bass guitar, the shuffle, the synth basses
def bass(style, segs, bars, ext, rnd):
    if style not in ('metal', 'rock8', 'country', 'punk', 'blues', 'soul', 'reese', 'drone', 'pop8', 'breaks'): return C.bass(style, segs, bars, ext, rnd)
    p = Phrase(); root = lambda d: fold(d, -3, 3); var = rnd.randrange(4)
    for i, (st, ln, d) in enumerate(segs):
        r = root(d); nxt = root(segs[(i + 1) % len(segs)][2]); end = st + ln
        if style == 'metal':  # gallops and chugs on the root, the fifth or the flat second thrown in, a run into the next chord
            pat = masks(rnd, [(0, 3), (6, 2), (9, 2)], [(0, 2), (3, 2), (6, 2), (9, 2)], [(0, 5), (6, 2), (9, 2)], [(0, 2), (6, 2), (9, 2)])
            for t in range(st, end, T):
                beat = (t - st) // T
                for k, (a, l) in enumerate(pat):
                    n, alt = r, 0
                    if var == 1 and beat % 4 == 3 and k > 0: n = r + 4
                    if var == 2 and beat % 2 == 1 and k == len(pat) - 1: n, alt = r, 1  # the flat second, a chromatic kick
                    if var == 3 and beat % 4 == 2 and k == 0: n = r + 7
                    p.add(t + a, l, n, (.95 if k == 0 else .74) + rnd.uniform(-.03, .03), alt)
            if nxt != r and rnd.random() < .5: p.notes = [x for x in p.notes if x[0] < end - 6]; p.add(end - 6, 3, nxt - 1 if nxt > r else nxt + 1, .8); p.add(end - 3, 3, nxt, .85)
        elif style == 'rock8':  # driving eighths, the fifth and the flat seventh on the way
            for t in range(st, end, 6):
                beat = (t - st) // T; n = r
                if var == 1 and beat % 4 == 3: n = r + 4
                if var == 2 and beat % 2 == 1 and t % T: n = r + (6 if (t - st) // T % 4 == 3 else 7)
                if var == 3 and (t - st) % (2 * BAR) >= 2 * BAR - 6: n = nxt - 1 if nxt > r else nxt + 1
                p.add(t, 5, n, vel_of(t, rnd, .8))
        elif style == 'country':  # boom-chick: root and fifth on the beats, a walk up into the next chord
            for t in range(st, end, T):
                beat = (t - st) // T; n = r if beat % 2 == 0 else (r + 4 if var != 2 or beat % 4 == 1 else r - 3)
                if t + T >= end and nxt != r: n = nxt - 1 if nxt > r else nxt + 1
                if var == 3 and beat % 4 == 3 and nxt == r: p.add(t, 6, r + 4, .74); p.add(t + 6, 6, r + 5, .7); continue
                p.add(t, T - 1, n, .84 if beat % 2 == 0 else .72)
        elif style == 'punk':  # eighths on the root all the way, an octave up for a bar now and then
            for t in range(st, end, 6):
                bar = (t - st) // BAR; n = r + (7 if var == 1 and bar % 2 == 1 else 0)
                if var == 2 and (t - st) % BAR >= BAR - 12: n = r + 4
                p.add(t, 5, n, .9 if t % T == 0 else .78)
        elif style == 'blues':  # the shuffle bass: root, third, fifth, sixth, seventh and back, one note a beat
            walk = [0, 2, 4, 5, 6, 5, 4, 2] if var != 1 else [0, 0, 2, 2, 4, 4, 5, 5]
            if var == 2: walk = [0, 4, 5, 6, 7, 6, 5, 4]
            for t in range(st, end, T):
                k = (t - st) // T; n = r + walk[k % 8]
                if t + T >= end and nxt != r: n = nxt - 1 if nxt > r else nxt + 1
                p.add(t, 8, n, .82 if k % 2 == 0 else .72)
                if var == 3: p.add(t + 8, 3, n, .6)  # the shuffle's skip
        elif style == 'soul':  # Motown: the root on one, syncopated octaves and sixths, a push into the next chord
            pats = [[(0, 9, 0), (12, 3, 7), (18, 6, 0), (27, 3, 5), (30, 6, 4), (39, 6, 0)], [(0, 6, 0), (9, 3, 7), (12, 6, 0), (24, 9, 4), (36, 3, 5), (42, 6, 7)], [(0, 12, 0), (15, 3, 0), (18, 6, 7), (30, 6, 4), (39, 3, 2), (42, 6, 0)], [(0, 6, 0), (6, 3, 7), (12, 6, 0), (21, 3, 4), (24, 6, 0), (33, 3, 6), (36, 6, 4), (45, 3, 7)]]
            pat = pats[var]
            for t in range(st, end, BAR):
                for a, l, off in pat:
                    if t + a >= end: continue
                    p.add(t + a, min(l, end - t - a), r + off, vel_of(t + a, rnd))
            if nxt != r and rnd.random() < .6: p.notes = [x for x in p.notes if x[0] < end - 3]; p.add(end - 3, 4, nxt, .8)
        elif style == 'reese':  # drum and bass: the reese held under, sub notes on the two-step
            pats = [[(0, 30, 0), (36, 12, 0)], [(0, 21, 0), (24, 6, 0), (30, 18, 7)], [(0, 42, 0), (45, 4, 0)], [(0, 18, 0), (18, 6, 0), (30, 12, 4), (42, 6, 0)]]
            for t in range(st, end, BAR):
                for a, l, off in pats[var]:
                    if t + a >= end: continue
                    p.add(t + a, min(l + 1, end - t - a + 1), r + off, vel_of(t + a, rnd, .84))
        elif style == 'drone':  # ambient: long roots, the fifth once in a while
            for t in range(st, end, 2 * BAR):
                p.add(t, min(2 * BAR, end - t), r, .7)
                if var >= 2 and t + BAR < end: p.add(t + BAR + 24, min(24, end - t - BAR - 24), r + 4, .55)
        elif style == 'pop8':  # eighths with a push before the change
            for t in range(st, end, 6):
                beat = (t - st) // T; n = r + (7 if var == 1 and beat == 3 and t % T else 0) + (4 if var == 2 and beat == 2 and t % T else 0)
                if t >= end - 6 and nxt != r: n = nxt
                p.add(t, 5, n, vel_of(t, rnd, .8))
        elif style == 'breaks':
            pats = [[(0, 6, 0), (9, 3, 0), (18, 6, 7), (27, 3, 0), (30, 6, 0), (42, 3, 4)], [(0, 9, 0), (15, 3, 7), (24, 6, 0), (33, 3, 0), (39, 6, 6)], [(3, 3, 0), (6, 6, 0), (18, 3, 0), (24, 6, 4), (36, 6, 0), (45, 3, 7)]]
            for t in range(st, end, BAR):
                for a, l, off in pats[var % 3]:
                    if t + a >= end: continue
                    p.add(t + a, min(l, end - t - a), r + off, vel_of(t + a, rnd))
    return p

# ---------------------------------------------------------------- chords: power chords, strums, comping
CH = {
    'power': ['x.x.x.x.x.x.x.x.', 'x..x..x.x..x..x.', 'x.....x.x.....x.', 'xx.xx.xxxx.xx.xx', 'x...x...x...x...'],
    'punk_power': ['xxxxxxxxxxxxxxxx', 'x.x.x.x.x.x.x.x.', 'xxxxxxxxxxxxxx..'],
    'strum': ['x.x.xx.x.x.xx.x.', 'x..x..x.x..x..x.', '..x...x...x...x.', 'x.xx.x.xx.x.xx.x'],
    'blues_comp': ['x.x.x.x.x.x.x.x.', 'x...x.x.x...x.x.', 'x.x...x.x.x...x.', '..x...x...x.x...'],
    'wave_chords': ['x.x.x.x.x.x.x.x.', 'x..x..x...x..x..', 'x...x...x...x...'],
}
GATE = {'power': 5, 'punk_power': 4, 'strum': 6, 'blues_comp': 4, 'wave_chords': 5}
def chords(style, segs, bars, ext, rnd, scale):
    if style not in CH and style != 'soul_keys': return C.chords(style, segs, bars, ext, rnd, scale)
    p = Phrase(); prev = None; m = rnd.choice(CH[style]) if style in CH else None; var = rnd.randrange(4)
    lo, hi = (0, 9); sh = rnd.choice([0, 0, 1, -1]); lo, hi = lo + sh, hi + sh
    for i, (st, ln, d) in enumerate(segs):
        end = st + ln
        if style in ('power', 'punk_power'):  # root, fifth, octave, low; palm-muted eighths short, ringing hits long
            v = [fold(d, -7, -1)]; v += [v[0] + 4, v[0] + 7]
            gate = GATE[style] if var != 1 else 2
            for t in range(st, end, BAR):
                for s16 in bits(m):
                    a = t + 3 * s16
                    if a >= end: continue
                    ring = (s16 % 8 == 0 and var == 2) or (style == 'power' and m == 'x...x...x...x...')
                    l = 11 if ring else gate
                    for k, x in enumerate(v): p.add(a, min(l, end - a), x, (.9 if s16 % 4 == 0 else .76) - .04 * k, 0)
                if style == 'power' and var == 3 and t + BAR >= end and i < len(segs) - 1:  # a chromatic slide into the next chord
                    nd = fold(segs[i + 1][2], -7, -1); p.notes = [x for x in p.notes if x[0] < end - 3]
                    for k, x in enumerate([nd, nd + 4, nd + 7]): p.add(end - 3, 3, x, .7, -1 if nd > v[0] else 1)
        elif style == 'strum':  # a full chord strummed: the pattern's downbeats long, the eighths short and lighter
            ch = tones(d, 3); v = voicing(ch, prev, lo, hi + 2, scale); prev = v
            for t in range(st, end, BAR):
                for s16 in bits(m):
                    a = t + 3 * s16
                    if a >= end: continue
                    down = s16 % 4 == 0; l = GATE['strum'] + (3 if down else 0)
                    for k, x in enumerate(v): p.add(a, min(l, end - a), x, (.8 if down else .62) + .02 * k)
        elif style == 'blues_comp':  # dominant sevenths on the shuffle, now and then the sixth instead
            ch = [d, d + 2, d + 4, d + 6] if var != 2 else [d, d + 2, d + 4, d + 5]
            v = voicing(ch, prev, lo, hi, scale); prev = v
            for t in range(st, end, BAR):
                for s16 in bits(m):
                    a = t + 3 * s16
                    if a >= end: continue
                    for x in v: p.add(a, min(GATE['blues_comp'], end - a), x, vel_of(a, rnd, .72))
        elif style == 'wave_chords':  # synthwave: sevenths pulsing in eighths
            ch = tones(d, 7); v = voicing(ch, prev, lo, hi, scale); prev = v
            for t in range(st, end, BAR):
                for s16 in bits(m):
                    a = t + 3 * s16
                    if a >= end: continue
                    for x in v: p.add(a, min(GATE['wave_chords'], end - a), x, vel_of(a, rnd, .74))
        elif style == 'soul_keys':  # ninths held, the change pushed an eighth early, a lift on the last beat
            ch = tones(d, 9 if var != 3 else 7); v = voicing(ch, prev, lo + 1, hi + 1, scale); prev = v
            push = 6 if i > 0 and var in (1, 2) else 0
            hits = [(st - push, min(ln, 36) + push - 1)] + ([(st + 36, ln - 37)] if ln >= BAR else [])
            if var == 2 and ln >= BAR: hits = [(st - push, 21 + push), (st + 24, 9), (st + 36, ln - 37)]
            for a, l in hits:
                if l <= 0: continue
                for k, x in enumerate(v): p.add(a, min(l, end - a), x, .76 if k else .82)
    return p

# ---------------------------------------------------------------- melody: riffs, licks, lines
RH = {
    'metal_riff': [[(0, 3), (3, 3), (6, 3), (9, 3), (12, 6), (18, 3), (21, 3), (24, 3), (27, 3), (30, 6), (36, 6), (42, 6)], [(0, 6), (6, 3), (9, 3), (12, 6), (18, 6), (24, 3), (27, 3), (30, 3), (33, 3), (36, 12)], [(0, 3), (3, 3), (6, 6), (12, 3), (15, 3), (18, 6), (24, 3), (27, 3), (30, 6), (36, 3), (39, 3), (42, 6)]],
    'rock_riff': [[(0, 6), (6, 6), (12, 6), (21, 3), (24, 12), (36, 6), (42, 6)], [(0, 9), (9, 3), (12, 6), (18, 6), (24, 6), (33, 3), (36, 12)], [(0, 6), (9, 3), (12, 12), (24, 6), (30, 6), (36, 6), (42, 6)]],
    'country_lick': [[(0, 6), (6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 12)], [(0, 3), (3, 3), (6, 6), (12, 6), (18, 6), (24, 3), (27, 3), (30, 6), (36, 12)], [(0, 6), (6, 6), (12, 12), (24, 6), (30, 6), (36, 6), (42, 6)]],
    'punk_lead': [[(0, 6), (6, 6), (12, 6), (18, 6), (24, 6), (30, 6), (36, 6), (42, 6)], [(0, 12), (12, 6), (18, 6), (24, 12), (36, 12)], [(0, 6), (6, 6), (12, 12), (24, 6), (30, 6), (36, 12)]],
    'blues_lick': [[(0, 8), (8, 4), (12, 8), (20, 4), (24, 12), (36, 12)], [(4, 8), (12, 8), (20, 4), (24, 8), (32, 4), (36, 12)], [(0, 4), (4, 4), (8, 4), (12, 12), (24, 8), (32, 4), (36, 12)], [(0, 12), (12, 8), (20, 4), (24, 24)]],
    'soul_line': [[(0, 9), (9, 3), (12, 12), (27, 3), (30, 18)], [(3, 6), (9, 6), (18, 12), (33, 15)], [(0, 6), (6, 6), (12, 6), (21, 9), (30, 6), (36, 12)]],
    'dnb_lead': [[(0, 3), (3, 3), (6, 3), (9, 3), (12, 12), (24, 3), (27, 3), (30, 6), (36, 12)], [(0, 12), (12, 12), (27, 3), (30, 3), (33, 3), (36, 12)], [(0, 6), (6, 6), (12, 6), (18, 6), (24, 24)]],
    'ambient_line': [[(0, 24), (30, 18)], [(0, 36), (36, 12)], [(6, 18), (24, 24)]],
    'pop_hook': [[(0, 6), (6, 6), (12, 9), (24, 6), (30, 6), (36, 12)], [(0, 9), (9, 3), (12, 12), (24, 9), (33, 15)], [(3, 3), (6, 6), (12, 6), (18, 6), (24, 12), (36, 12)]],
}
PENTA_MINOR = (0, 2, 3, 4, 6)   # degrees of the minor pentatonic in a minor-type scale (root, third, fourth, fifth, seventh)
PENTA_MAJOR = (0, 1, 2, 4, 5)   # the major pentatonic
def melody(style, segs, bars, ext, rnd, scale):
    if style not in RH: return C.melody(style, segs, bars, ext, rnd, scale)
    p = Phrase(); majorish = scale in C.MAJORISH
    lo, hi = {'metal_riff': (-7, 4), 'rock_riff': (-7, 6), 'punk_lead': (0, 9), 'dnb_lead': (0, 11), 'ambient_line': (0, 11)}.get(style, (0, 11))
    rh = rnd.choice(RH[style]); rh2 = rnd.choice(RH[style])
    plan = {1: ['A'], 2: ['A', 'B'], 4: ['A', 'A', 'B', 'C'], 8: ['A', 'A', 'B', 'C', 'A', 'A', 'B', 'D']}[bars]
    if style == 'blues_lick' and bars >= 4: plan = ['A', 'R', 'A', 'R'] + (['B', 'R', 'C', 'R'] if bars == 8 else [])  # call and answer: a lick, then a rest with a short reply
    penta = PENTA_MAJOR if majorish and style in ('country_lick', 'pop_hook', 'punk_lead') else PENTA_MINOR
    motif = None; pos = rnd.randint(lo + 2, hi - 3); pedal = style == 'metal_riff' and rnd.random() < .5
    for b, part in enumerate(plan):
        t0 = b * BAR; bar_rh = rh2 if part in ('B', 'D') and rh2 != rh else rh
        if part == 'R': bar_rh = [(a, l) for a, l in rh[-3:] if a >= 24]
        root = chord_at(segs, t0)
        if part == 'A' and motif is not None:  # the motif again on the new chord: moved by the chord's root
            shift = root - chord_at(segs, 0)
            for (a, l), (n, alt) in zip(bar_rh, motif):
                r2 = chord_at(segs, t0 + a); n2 = fold(n + (r2 - chord_at(segs, a)), lo, hi)
                p.add(t0 + a, l, n2, vel_of(a, rnd), alt)
            continue
        notes = []
        for k, (a, l) in enumerate(bar_rh):
            r = chord_at(segs, t0 + a); strong = a % T == 0; alt = 0
            last = part in ('C', 'D', 'R') and k == len(bar_rh) - 1
            if pedal and k % 2 == 1: n = fold(r, lo, lo + 6)  # the riff bounces off the open string
            elif strong or last or not notes:
                cand = [fold(r + d, lo, hi) + 7 * j for d in (penta if not last else (0, 4)) for j in (-1, 0, 1)]
                cand = [x for x in cand if lo <= x <= hi]
                n = min(cand, key=lambda x: abs(x - pos) + (rnd.random() * 2.5 if not last else 0))
            else:
                near = [fold(r + d, lo, hi) + 7 * j for d in penta for j in (-1, 0, 1)]
                near = sorted(set(x for x in near if lo <= x <= hi and x != pos), key=lambda x: abs(x - pos))[:3]
                n = rnd.choice(near) if near else pos
                if style in ('metal_riff', 'rock_riff', 'blues_lick') and rnd.random() < (.22 if style != 'rock_riff' else .12):  # the blue note or the flat second
                    if style == 'metal_riff' and rnd.random() < .5: n, alt = fold(r, lo, hi), 1
                    else: n, alt = fold(r + 4, lo, hi), -1
                if style == 'country_lick' and majorish and rnd.random() < .25 and k + 1 < len(bar_rh): n, alt = fold(r + 2, lo, hi), -1  # a slide into the third
            if last: l = max(l, min(BAR - a, 12))
            notes.append((n, alt)); pos = n
            v = vel_of(a, rnd) + (.08 if style in ('metal_riff', 'punk_lead') and strong else 0)
            p.add(t0 + a, l, n, v, alt)
        if part == 'A' and motif is None: motif = notes
    if style == 'country_lick':  # the slide resolves: the altered note goes to the natural one next
        for i in range(len(p.notes) - 1):
            if p.notes[i][3] == -1 and p.notes[i][1] >= 6: p.notes[i][1] = 3; p.notes.insert(i + 1, [p.notes[i][0] + 3, 3, p.notes[i][2], 0, p.notes[i][4]])
    return p

# ---------------------------------------------------------------- arps: picking patterns, broken chords
AR = {
    'metal_pick': (3, [[0, 1, 0, 2, 0, 1, 0, 3], [0, 0, 1, 0, 0, 2, 0, 1], [0, 2, 0, 1, 0, 3, 0, 2]], 'xxxxxxxxxxxxxxxx'),
    'rock_pick': (6, [[0, 1, 2, 1, 0, 2, 1, 2], [0, 2, 1, 3, 2, 1], [0, 1, 2, 3, 2, 1, 0, 1]], None),
    'octave_pick': (6, [[0, 3, 0, 3, 1, 4, 1, 4], [0, 3, 1, 4, 0, 3, 2, 5]], None),
    'piano_arp': (6, [[0, 1, 2, 3, 4, 5, 4, 3], [0, 2, 1, 3, 2, 4, 3, 5], [0, 1, 2, 1, 3, 2, 4, 3], [5, 4, 3, 2, 1, 0, 1, 2]], None),
    'blues_arp': (6, [[0, 1, 2, 3, 2, 1], [0, 2, 3, 2, 1, 2], [0, 1, 3, 2, 1, 0]], None),
    'wave_arp': (3, [[0, 1, 2, 3, 2, 1, 2, 3], [0, 2, 1, 3, 2, 4, 3, 1], [0, 1, 2, 4, 2, 1, 0, 1]], 'xxxxxxxxxxxxxxxx'),
    'dnb_arp': (3, [[0, 3, 1, 4, 2, 5, 3, 6], [0, 1, 2, 3, 4, 5, 6, 7, 6, 5, 4, 3], [0, 2, 4, 2, 0, 2, 4, 6]], 'xxx.xxx.xxx.xxx.'),
    'ambient_arp': (6, [[0, 2, 4, 1, 3, 5], [0, 1, 3, 2, 4, 5], [5, 3, 1, 4, 2, 0]], 'x.x..x.x'),
    'pop_pluck': (3, [[0, 1, 2, 3, 2, 1], [0, 2, 1, 3]], 'x..x..x.x..x..x.'),
}
def arp(style, segs, bars, ext, rnd, scale):
    if style == 'travis': return travis(segs, bars, ext, rnd)
    if style not in AR: return C.arp(style, segs, bars, ext, rnd, scale)
    p = Phrase(); step, pats, m = AR[style]; pat = rnd.choice(pats)
    if m is None: m = 'x' * (BAR // step)
    lo = 0 if style not in ('metal_pick', 'rock_pick', 'octave_pick') else -7; k = 0
    for st, ln, d in segs:
        ch = [d, d + 4, d + 7] if style in ('metal_pick', 'octave_pick') else tones(d, max(ext, 7) if style == 'blues_arp' else ext)
        ch = sorted(set(fold(x, lo, lo + 6) for x in ch)); ladder = ch + [x + 7 for x in ch] + [x + 14 for x in ch]
        for t in range(st, st + ln, step):
            i = (t // step) % len(m)
            if m[i] != 'x': continue
            n = ladder[pat[k % len(pat)] % len(ladder)]; k += 1
            l = step - (1 if step >= 3 else 0)
            if style == 'ambient_arp': l = step * 3  # the notes ring into each other
            p.add(t, l, n, vel_of(t, rnd, .72) + (.1 if (t % BAR) == 0 else 0))
    return p
def travis(segs, bars, ext, rnd):
    """Fingerpicking: the thumb alternates the root and the fifth on the beats, the fingers pick the chord's upper notes between."""
    p = Phrase(); var = rnd.randrange(3)
    for st, ln, d in segs:
        bassn = [fold(d, -7, -1), fold(d + 4, -7, -1)]; top = sorted(set(fold(x, 0, 6) for x in tones(d, 3))) + [fold(d, 0, 6) + 7]
        pat = [(0, 'b0'), (6, 't1'), (12, 'b1'), (18, 't0'), (24, 'b0'), (30, 't2'), (36, 'b1'), (42, 't1')] if var == 0 else \
              [(0, 'b0'), (3, 't2'), (6, 't1'), (12, 'b1'), (18, 't0'), (24, 'b0'), (30, 't2'), (36, 'b1'), (39, 't1'), (42, 't0')] if var == 1 else \
              [(0, 'b0'), (6, 't0'), (9, 't1'), (12, 'b1'), (18, 't2'), (24, 'b0'), (30, 't1'), (33, 't2'), (36, 'b1'), (42, 't0')]
        for t in range(st, st + ln, BAR):
            for a, w in pat:
                if t + a >= st + ln: continue
                n = bassn[int(w[1])] if w[0] == 'b' else top[int(w[1]) % len(top)]
                p.add(t + a, 11 if w[0] == 'b' else 5, n, (.82 if w[0] == 'b' else .64) + rnd.uniform(-.03, .03))
    return p

# ---------------------------------------------------------------- the library: 1.9's 900 exactly as they were (saved projects count on the order), then the new genres
LOOSE = {'Blues'}  # the blue notes rub against the chords on purpose: no settling
JAZZ = {'Jazz', 'Blues'}  # progressions keep their diminished and dominant chords
def build():
    kept = C.GENRES[4:]; C.GENRES[4:] = []; rows = C.build(); C.GENRES += kept  # tools/chops_19.py's 900, byte for byte
    solos = solos_114.solos()
    def performed(role, word, name, segs, bars, scale, ext, bpm, seed):
        if role != 'Lead' or word not in solos: return perf.make(role, name, segs, bars, scale, ext, bpm, seed)
        text, own = solos_114.play(solos[word], name, bpm, seed, word); assert own % bars == 0, (word, own, bars); return C.ALPHA[32 + own] + text  # a solo is longer than its phrase: its text starts with its own bars
    used = set(r['name'].rsplit(' ', 1)[0] for r in rows); sigs = set((ROLES[r['role']], tuple((x[0], x[2], x[3]) for x in r['notes'])) for r in rows); rnd0 = random.Random(19)
    for gi, g in enumerate(C.GENRES):
        if gi < 4: continue
        words = list(C.WORDS[g]); rnd0.shuffle(words); wi = 0
        for si, s in enumerate(C.G[g]):
            made = 0; set_no = 0; jazz = s['name'] in JAZZ; loose = s['name'] in LOOSE
            while made < s['count']:
                while words[wi % len(words)] in used: wi += 1
                word = words[wi % len(words)]; wi += 1; used.add(word)
                rnd = random.Random(gi * 1000003 + si * 10007 + set_no * 101 + 7)
                bars = rnd.choice(s['bars']); scale = rnd.choice(s['scales']); prog = rnd.choice(s['progs']); bpm = s['bpm'] + rnd.choice([-2, 0, 0, 2])
                prog = fit(prog, scale, s['major'], jazz)
                segs = segments(prog, bars); best = None
                for attempt in range(60):
                    r2 = random.Random(rnd.random() * 1e9 + attempt); parts = []
                    for role in ROLES:
                        st = s['style'][role]
                        if role == 'Bass': ph = bass(st, segs, bars, s['ext'], r2)
                        elif role == 'Chords': ph = chords(st, segs, bars, s['ext'], r2, scale)
                        elif role == 'Lead': ph = melody(st, segs, bars, s['ext'], r2, scale)
                        else: ph = arp(st, segs, bars, s['ext'], r2, scale)
                        if role != 'Chords' and not loose: ph.notes = settle(ph.notes, segs, s['ext'], scale, bars)
                        notes = tidy(ph, role, bars); parts.append((role, notes, (role, tuple((x[0], x[2], x[3]) for x in notes))))
                    dup = sum(1 for _, n, g2 in parts if not n or g2 in sigs)
                    if best is None or dup < best[0]: best = (dup, parts, bars, segs)
                    if dup == 0: break
                    if attempt in (10, 20, 30): prog = fit(rnd.choice(s['progs']), scale, s['major'], jazz); bars = rnd.choice(s['bars']); segs = segments(prog, bars)
                bars = best[2]; segs = best[3]; perform = g in ('Rock', 'Acoustic') or (g == 'Electronic' and s['name'] in ('Pop', 'Ambient'))
                for role, notes, g2 in best[1]:
                    if made >= s['count']: break
                    if g2 in sigs:
                        for x in notes: x[2] += 7 if role != 'Bass' else -7
                        g2 = (role, tuple((x[0], x[2], x[3]) for x in notes))
                    sigs.add(g2)
                    rows.append(dict(name='%s %s' % (word, role), genre=gi, sub=si, role=ROLES.index(role), bars=bars, scale=scale, bpm=bpm, swing=s['swing'], notes=notes,
                                     play=performed(role, word, s['name'], segs, bars, scale, s['ext'], bpm, gi * 1000003 + si * 10007 + set_no * 101 + ROLES.index(role)) if perform else None))
                    made += 1
                set_no += 1
    return rows
# tools/chops_19.py's header with the performance after the notes (none for the 900 of 1.9 and the synth genres)
def write(rows, path='engine/ChopLibrary.h'):
    C.write(rows, path); L = open(path).read().split('\n'); out = []; k = 0
    for line in L:
        if line.startswith('    {"'):
            r = rows[k]; k += 1
            if r.get('play'): line = line[:-2] + ', "%s"},' % r['play']
        elif line.startswith('struct ChopInfo'): line = "struct ChopInfo { const char* name; uint8_t genre, sub, role, bars, scale, bpm, swing; const char* notes; const char* play; uint8_t inst = 0, root = 9, major = 0, loose = 0; }; // play (1.12): the phrase as a guitar performance, or none. The last four are a lick's (1.16, LickLibrary.h)"
        elif line.startswith('// Axechops library'): line = '// Axechops library (TapparSAW 1.9, 1.12): written by tools/chops_112.py. Do not edit by hand; run the script again.'
        # 1.16: the licks are a genre of their own after the phrases, written by tools/licks_116.py
        elif line.startswith('constexpr int kChopGenres'): line = 'constexpr int kChopGenres = 8, kChopSubsMost = 11, kChopRoles = 4, kNumPhrases = 1800, kLicks = 7; // the phrases, and after them the licks, a genre of their own'
        elif line.startswith('inline const char* const kChopGenreNames'): line = line.replace('"Electronic"}', '"Electronic", "Licks"}')
        elif line.startswith('inline const int kChopSubCount'): line = line.replace('};', ', 11};')
        elif line.startswith('inline const char* const kChopSubNames'): line = line.replace('"Breakbeat"}}', '"Breakbeat"}, {"Funk and soul", "Blues", "Rock", "Punk", "Metal", "Country and folk", "Latin", "Reggae and dub", "Hip-Hop and lo-fi", "Pop and indie", "Dance"}}')
        elif line == '};': out.append('#include "LickLibrary.h" // the licks (1.16), tools/licks_116.py')
        out.append(line)
    assert k == len(rows); open(path, 'w').write('\n'.join(out))
if __name__ == '__main__':
    rows = build(); write(rows)
    print(sum(1 for r in rows if r.get('play')), 'performances')
    import perf_112; print('lead landings on chord tones:', ' '.join('%s %d%%' % (k, 100 * v[0] / max(1, v[1])) for k, v in sorted(perf_112.LANDS.items())))
    print('lead bends on chord tones:', ' '.join('%s %d%% of %d' % (k, 100 * v[0] / max(1, v[1]), v[1]) for k, v in sorted(perf_112.BENDON.items())))
    from collections import Counter
    print(len(rows), 'phrases', dict(Counter(C.GENRES[r['genre']] for r in rows)), 'notes', sum(len(r['notes']) for r in rows))
