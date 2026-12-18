#!/usr/bin/env python3
"""1.5: Plucks > Trance. 50 plucks and 25 sequences with a progressive and transcendent trance sound: wide super saw plucks,
chord plucks, glassy and bell-like ones, rounder progressive ones, pumping and airy ones, then arpeggios and riffs.
Safe to run again (rows with the same name are replaced); then python3 tools/finish_14.py with the names it prints (once)."""
import sys; sys.path.insert(0, 'tools')
from recipes import *
rows = []
def P(name, s, pattern='', seq=0, wave=0, order=''): rows.append(row(4, seq, name, s, pattern, wave, order, sub='Trance'))
SPACE = S(RV(.3, 3.6, .75, .6), DL(.26, 3, .42), dict(HiPass=150, VelFilter=.45))      # dotted-eighth echoes and a large room
AIRY = S(RV(.42, 5.5, .9, .6), DL(.22, 3, .5), CH(.3, SPACED), dict(HiPass=180, VelFilter=.4))
PUMP = L2(VOL, .35, sync=6, wave=2)                                                     # ducks on every beat like a side-chain

# ---------------------------------------------------------------- 50 sounds
def saw(name, v, det, cut, dec, q=.2, ft=LAD24, top=.25, space=SPACE, **k):  # the classic: a wide super saw closed fast by the filter
    P(name, S(U(v, det, .85, 1, 1), O2(SAW, top + .05, 3), F(ft, round(cut * 1.6), q, .45, round(dec * .55), .12, drive=.2, key=.5), A(0, dec, 0, round(dec * .7)), space, k))
saw('Sky Pluck', 9, .32, 520, 480)
saw('First Light', 11, .36, 600, 420, top=.3, O3Wave=SIN, O3Oct=4, O3Level=.15)
saw('Starfall', 7, .28, 450, 650, space=AIRY)
saw('Lift Off', 13, .4, 700, 360, q=.25, ft=POLY24)
saw('Daybreak Pluck', 9, .3, 480, 520, ft=REGAL24)
saw('Ether Pluck', 9, .34, 420, 700, space=AIRY, PhMix=.25, PhRate=.12)
saw('Zenith', 11, .38, 650, 300, q=.3, ft=SILK24)
saw('Ascension', 9, .3, 520, 560, ft=THICK24, **PUMP)
saw('Lucid Pluck', 7, .26, 560, 460, top=.35, ft=POLY12)
saw('Skyward', 11, .34, 600, 500, space=AIRY, O3Wave=TRI, O3Oct=4, O3Level=.12)

def chord(name, stack, cut, dec, v=9, space=SPACE, **k):  # one key plays the chord
    P(name, S(U(v, .28, .8, 1, .9, stack=stack), O2(SIN, .15, 2), F(LAD24, round(cut * 1.5), .18, .42, round(dec * .5), .12, drive=.2, key=.5), A(0, dec, 0, round(dec * .7)), space, k))
chord('Halo Drops', 8, 520, 450)                # minor 7
chord('Silver Lining', 7, 600, 420)             # sus 4
chord('Cloud Nine', 5, 480, 520, space=AIRY)    # major
chord('Moonrise', 6, 450, 600)                  # minor
chord('Afterglow Pluck', 3, 560, 380, 11)       # fifth
chord('Solstice', 8, 420, 700, space=AIRY, **PUMP)
chord('Equinox', 4, 520, 480, FType=REGAL24)    # power
chord('Blue Hour', 6, 380, 650, FType=SILK24, ChMix=.25, ChType=JUNE12)

def glass(name, im, cut, dec, amt=.35, top=SIN, space=AIRY, **k):  # bell and glass tones over a soft saw: Morph adds the shine
    P(name, S(U(3, .12, .5, .8, .55, wave=2), O2(top, .45, 3), O3(SIN, .25, 4, O3Fine=6), F(POLY12, cut, .12, .4, round(dec * .4), .1, key=.6), A(0, dec, 0, round(dec * .8)),
              M(im, amt), space, k))
glass('Glass Sky', GLOCK, 1800, 900)
glass('Polar Light', CHIME, 1600, 1100)
glass('Seraph', VIBES, 1400, 1300, .3)
glass('Crystal Pulse', GLASS, 2000, 700, .3, TRI)
glass('Ion Drops', THUMB, 1500, 600, .35, SIN, SPACE)
glass('Translucent', TUBEBELL, 1700, 1500, .25)
glass('Opal Pluck', MARIMBA, 1200, 700, .3, TRI, SPACE)
glass('Saturn Rings', GONG, 1600, 1600, .25)
glass('Celestial', CHIME, 2200, 1200, .35, SIN, AIRY, O1Stack=3)
glass('Northern Pluck', HARP, 1300, 900, .3, TRI)

def prog(name, wave, cut, dec, ft=LAD12, q=.3, space=SPACE, **k):  # progressive: rounder and darker, the echoes carry it
    P(name, S(U(3, .14, .6, .7, .85, wave=wave), O2(SAW, .45, 2, 2, .1), F(ft, round(cut * 1.3), q, .42, round(dec * .5), .12, drive=.3, key=.5), A(0, dec, .05, round(dec * .6)),
              space, DL(.32, 3, .5, 1, 2500), k))
prog('Arc Light', 1, 700, 500)
prog('Highland Air', 2, 900, 600, POLY12, .2, AIRY)
prog('Heliotrope', 0, 600, 450, HOWL12, .35)
prog('Spectrum Pluck', 1, 800, 400, STLP, .35, O2PW=35)
prog('Neon Rain', 0, 750, 420, LAD12, .35, PhMix=.3, PhRate=.2, O1Level=1)
prog('Glide Path', 2, 750, 550, Glide=60)
prog('Sun Shard', 1, 1000, 420, THICK24, .3, O1Level=1)
prog('Lumen', 0, 550, 600, REGAL24, .25, AIRY)
prog('Comet Tail', 1, 700, 480, LAD12, .3, DlFeed=.6)
prog('Tidal Light', 2, 600, 700, SILK24, .2, AIRY, **PUMP)

def wide(name, v, cut, dec, rel, **k):  # transcendent: long, soft tails that hang in the air
    P(name, S(U(v, .3, .85, 1, .6), O2(SAW, .3, 2, 3, .2), O3(TRI, .2, 3), F(POLY12, cut, .15, .35, round(dec * .5), .2, key=.5), A(2, dec, .1, rel), AIRY, k))
wide('Weightless', 11, 900, 900, 1300)
wide('Daydream Pluck', 9, 800, 1100, 1500, PhMix=.3, PhRate=.08)
wide('Featherfall', 7, 1000, 800, 1200)
wide('Gossamer', 13, 700, 1200, 1600, **M(AIR, .3))
wide('Distant Shore', 9, 750, 1000, 1400, **M(TAPEW, .25))
wide('Open Sky', 11, 1100, 700, 1100)
wide('Afterlight', 9, 650, 1300, 1700, **PUMP)

def hard(name, cut, dist, dec, **k):  # harder trance: driven and bright, still a pluck
    P(name, S(U(9, .35, .9, 1, .7), O2(PUL, .35, 2, O2PW=30), F(LAD24, cut, .3, .55, round(dec * .5), .05, drive=.5, key=.5), FD(.5, DBITE), A(0, dec, 0, round(dec * .6)),
              DI(.3, .4, dist, .7), SPACE, k))
hard('Rapture Pluck', 700, OVER, 380)
hard('Morning Star', 800, TUBE, 420)
hard('Silver Rain', 650, EXCITER, 460)
hard('Eventide', 600, CONSOLE, 520, **PUMP)
hard('Orbit Pluck', 750, TAPE, 400, O3Wave=SAW, O3Oct=3, O3Level=.2)

# ---------------------------------------------------------------- 25 sequences: arpeggios (hold a chord) and riffs (hold one key)
def arp(name, base, order, octs, pattern, gate=55, rate=3, **k): P(name, S(base, ARP(order, octs, 1, 0, rate, 16, gate), k), pattern, 1)
def riff(name, base, pattern, gate=60, rate=3, **k): P(name, S(base, SQ(rate, 16, gate), k), pattern, 1)
SAWP = S(U(9, .32, .85, 1, 1), O2(SAW, .25, 3), F(LAD24, 950, .22, .45, 160, .1, drive=.2, key=.5), A(0, 260, 0, 200), SPACE)
GLASSP = S(U(3, .12, .5, .8, .55, wave=2), O2(SIN, .45, 3), O3(SIN, .2, 4), F(POLY12, 1800, .12, .35, 200, .1, key=.6), A(0, 420, 0, 400), M(CHIME, .3), AIRY)
PROGP = S(U(3, .14, .6, .7, .85, wave=1), O2(SAW, .45, 2, 2, .1), F(LAD12, 900, .3, .45, 160, .1, drive=.3, key=.5), A(0, 300, .05, 220), SPACE, DL(.3, 3, .5, 1, 2500))
EVEN = '0! 0 0 0 0! 0 0 0 0! 0 0 0 0! 0 0 0'
arp('Endless Arp', SAWP, UP, 2, EVEN)
arp('Spiral Arp', SAWP, UPDOWN, 3, EVEN, 62)
arp('Night Flight', PROGP, DOWN, 2, '0! 0 . 0 0! 0 . 0 0! 0 . 0 0! 0 0 0')
arp('Tide Gate', SAWP, UP, 2, '0! . 0 0 0! . 0 0 0! . 0 0 0! . 0 0', 60, **PUMP)
arp('Pulse of Light', GLASSP, UP, 3, EVEN, 60)
arp('Rising Arp', SAWP, UP, 3, '0! 0 0 0 0 0 0 0 0! 0 0 0 0 0 0 0', 62)
arp('Moon Runner', PROGP, RANDOM, 2, EVEN, 45)
arp('Eternal Run', GLASSP, UPDOWN, 2, '0! 0 0 . 0! 0 0 . 0! 0 0 . 0! 0 0 .', 60)
arp('Star Chaser', SAWP, OUTWARD, 2, EVEN, 62)
arp('Waterfall Arp', GLASSP, DOWN, 3, EVEN, 65)
arp('Highway Lights', PROGP, ASPLAYED, 2, '0! . 0 . 0! 0 . 0 0! . 0 . 0! 0 0 .', 55)
arp('Cascade Run', SAWP, DOWNUP, 2, EVEN, 45)
arp('Emerald Steps', PROGP, INWARD, 2, EVEN, 55, **M(MARIMBA, .25))
arp('Sunset Arp', S(SAWP, dict(O1Stack=0)), UP, 1, '0! 0 0 0 0! 0 0 0 0! 0 0 0 0! 0 12 0', 55, 4)  # triplet sixteenths
arp('Breakdown Arp', GLASSP, UPDOWN, 2, '0! . . 0 . . 0! . . 0 . . 0! . 0 .', 70, 3)
riff('Orbit Run', SAWP, '0! 0 12 0 7 0 12 0 0! 0 12 0 5 0 10 0', 50)
riff('Silver Steps', PROGP, '0! . 7 . 12 . 7 . 0! . 7 . 15 . 12 .', 60)
riff('Echo Valley', GLASSP, '0! . . 7 . . 12 . . 7 . . 0! . 3 .', 55)
riff('Trance Ladder', SAWP, '0! 3 7 12 0! 3 7 12 0! 3 7 12 0! 3 7 15', 45)
riff('Peak Arp', S(SAWP, dict(FDrive=.45, DistMix=.25, DistDrive=.35, DistType=OVER)), '0! 0 12 0 0! 0 12 0 0! 0 12 0 0! 0 15 12', 45)
riff('Infinite Loop', PROGP, '0! 7 0 7 0! 7 0 10 0! 7 0 7 0! 7 12 10', 50, **PUMP)
riff('Dream Sequence', GLASSP, '0! . 7 . 12 . 15 . 12! . 7 . 3 . 7 .', 60)
riff('Pillar of Light', SAWP, '0! . 0 12 . 0 . 7 0! . 0 12 . 0 10 .', 55, **M(GLOCK, .2))
riff('Glass Stairs', GLASSP, '0! 5 7 12 0! 5 7 12 0! 5 7 12 14 12 7 5', 55)
riff('Horizon Run', PROGP, '0! 0 3 0 7 0 3 0 0! 0 3 0 10 0 7 3', 50)

put_rows(rows); print(' '.join('"%s"' % re.match(r'    \{\d, \d, "([^"]+)"', r)[1] for r in rows))
