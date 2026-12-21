#!/usr/bin/env python3
"""The groove library: drum patterns for every factory kit, in its genre's idiom.

    python3 niilbongo/tools/grooves.py [folder for .mid files]

Writes niilbongo/engine/Grooves.h, and with a folder one MIDI file per groove (notes from MIDI 60, C5 in FL Studio,
as the pads have them when a kit is fresh).
Patterns are 16 steps a bar: X accent, x normal, o soft, . ghost, - rest, and (1.0.11) the digits 1 to 9 for velocities .1 to .9. A shorter line repeats to fill the groove.
A groove's number is its kit times 16 plus its place: it is what a project saves, so never renumber, only add.
"""
import os, random, struct, sys

V = {"X": 1.0, "x": .8, "o": .6, ".": .35, **{str(d): d / 10 for d in range(1, 10)}} # 1.0.11: the digits 1 to 9 are velocities .1 to .9
KICK, STICK, SNARE, CLAP, SNARE2, LTOM2, CHAT, LTOM, PHAT, MTOM2, OHAT, MTOM, HTOM2, CRASH, HTOM, RIDE = range(16)
B = lambda i: 16 + i
ROLL = lambda p: p + 100  # 1.0.7 (Eetu: machine-gun snare fills): a row where every hit is two thirty-second notes on that pad
LEGATO = lambda p: p + 200  # 1.0.10: a row where every hit is held until the next one on it (brush sweeps and stirs)
C = lambda i: 32 + i  # 1.0.10: bank C (the Jazz kit's brushes)
OK_PAD = lambda p: p % 100 not in (30, 31) and p % 100 < 48 and p < 300
GROOVES = []
HITCHARS = "Xxo.-123456789"

def G(kit, slot, name, bpm, swing, parts):
    clean = {p: s.replace(" ", "") for p, s in parts.items() if set(s) - set("- ")}  # a part with no hits is left out
    steps = max(len(s) for s in clean.values())
    assert steps % 16 == 0 and steps <= 64, (name, steps)
    for p, s in clean.items(): assert len(s) % 16 == 0 and steps % len(s) == 0 and set(s) <= set(HITCHARS), (name, p, s)
    assert all(OK_PAD(p) for p in clean), (name, "B15 and B16 hold each kit's risers and effects: grooves never play them")
    GROOVES.append((kit * 16 + slot, kit, name, bpm, swing, steps, {p: s * (steps // len(s)) for p, s in sorted(clean.items())}))

# ---------------------------------------------------------------- drum kits
# 0 House
G(0, 0, "House Main", 124, .1, {KICK: "X--- x--- X--- x---", CLAP: "---- x--- ---- x---", OHAT: "--x- --x- --x- --x-", CHAT: "x-.- x-.x x-.- x-.-", B(0): "..o. ..o. ..o. ..o.",
                                B(2): "---- ---- --x- -x-- ---x ---- --x- ----", B(3): "---- --x- ---- ----"})
G(0, 1, "House Deep", 120, .14, {KICK: "X--- x--- X--- x---", B(7): "---- x--- ---- x---", CHAT: "--o- --o- --o- --o.", B(0): "o.x. o.x. o.x. o.x.", STICK: "---- ---- ---x ---- --x- ---- ---x --x-"})
G(0, 2, "House Jackin", 126, .2, {KICK: "X--- x--x X--- x---", CLAP: "---- x--- ---- x--.", CHAT: "x.x. x.x. x.x. x.xx", OHAT: "--x- --x- --x- --x-", B(5): "x--x --x- --x- x---", SNARE: "---- ---. ---- ---- ---- ---. ---- --.x"})
G(0, 3, "House Tribal", 124, .08, {KICK: "X--- x--- X--- x---", B(2): "--x- ---x --x- -x--", B(3): "x--- --x- ---x ----", B(8): "-x-- x--- -x-x ----", B(0): "x.x. x.x. x.x. x.x.", CLAP: "---- x--- ---- x---"})
G(0, 4, "House Fill", 124, .1, {KICK: "X--- x--- X--- ----", SNARE: "---- ---- --.. xxXX", HTOM: "---- x-x- ---- ----", MTOM: "---- ---- x-x- ----", CHAT: "x-x- ---- ---- ----", CLAP: "---- x--- ---- ----"})
# 1 Techno
G(1, 0, "Techno Main", 130, 0, {KICK: "X--- X--- X--- X---", B(0): "---- ---- ---- --o-", CHAT: "--x- --x- --x- --x-", RIDE: "x.x. x.x. x.x. x.x.", CLAP: "---- x--- ---- x---", B(3): "-x-- ---x --x- ----",
                                B(4): "x.x. x.xx x.x. x.x."})
G(1, 1, "Techno Driving", 134, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "xx-x xx-x xx-x xx-x", B(2): "---- ---- ---- x--- ---- --x- ---- ----", STICK: "---x --x- ---x ----"})
G(1, 2, "Techno Hypnotic", 128, 0, {KICK: "X--- X--- X--- X---", B(12): "--x- -x-- x--x --x-", B(4): "x.x. x.x. x.x. x.x.", B(10): "---- ---- ---x ----", CLAP: "---- ---- ---- x---"})
G(1, 3, "Techno Broken", 132, 0, {KICK: "X--- --X- ---- X---", B(1): "---- ---- --x- ----", CLAP: "---- x--- ---- x---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(3): "---x ---- -x-- ---x"})
G(1, 4, "Techno Fill", 130, 0, {KICK: "X--- X--- X-X- XXXX", CLAP: "---- x--- ---- x-x-", B(5): "---- ---- x--x --x-", CHAT: "--x- --x- ---- ----"})
# 2 Trance
G(2, 0, "Trance Main", 138, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", CLAP: "---- x--- ---- x---", B(2): "o.o. o.o. o.o. o.o."})
G(2, 1, "Trance Uplifting", 140, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", B(0): "---- X--- ---- X---", CHAT: "xxox xxox xxox xxox", RIDE: "x-x- x-x- x-x- x-x-", B(5): "--.- --.- --.- --.-"})
G(2, 2, "Trance Progressive", 132, 0, {KICK: "X--- X--- X--- X---", CHAT: "--o- --o- --o- --ox", CLAP: "---- x--- ---- x---", B(2): "x.x. x.x. x.x. x.x.", B(12): "---x ---- --x- ---- ---x ---- -x-- --x-", STICK: "---- ---- ---- ---x"})
G(2, 3, "Trance Breakdown", 138, 0, {KICK: "X--- ---- ---- ---- X--- ---- ---- ----", B(2): "o.o. o.o. o.o. o.o.", B(13): "---- ---- --x- ----", RIDE: "x--- x--- x--- x---", CLAP: "---- ---- ---- ---- ---- ---- ---- x---"})
G(2, 4, "Trance Snare Roll", 138, 0, {KICK: "X--- X--- X--- X---", B(1): "x-x- x-x- xxxx XXXX", OHAT: "--x- --x- ---- ----"})
# 3 Drum and Bass
G(3, 0, "DnB Two Step", 174, 0, {KICK: "X--- ---- --X- ---- X--- ---- --x- -x--", SNARE: "---- X--- ---- X---", B(0): "---- ---. -.-- ---.", CHAT: "x-x- x-x- x-x- x-xo", B(4): "..o. ..o. ..o. ..o."})
G(3, 1, "DnB Roller", 172, 0, {KICK: "X--- ---- --X- ---- X--- --x- --X- ----", SNARE: "---- X--- ---- X---", B(0): "--.- ---. -.-. --.-", CHAT: "x.x. x.x. x.x. x.x.", RIDE: "x-x- x-x- x-x- x-x-"})
G(3, 2, "DnB Liquid", 170, 0, {KICK: "X--- ---- --X- ---- X--- ---- -xX- ----", SNARE: "---- X--- ---- X---", B(1): "---- ---x ---- ---- ---- ---- ---- -x--", RIDE: "x-xx x-xx x-xx x-xx", B(5): "---- ---- ---- ---x", B(4): "..o. ..o. ..o. ..o."})
G(3, 3, "DnB Half Time", 174, 0, {KICK: "X--- ---- ---- ---- ---- --x- ---- ----", SNARE: "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-xx", B(6): "--.- --.- --.- --.-", B(0): "---- ---- ---- .-.-"})
G(3, 4, "DnB Fill", 174, 0, {KICK: "X--- ---- --X- ----", SNARE: "---- X--. x.x. xxXX", HTOM: "---- ---- x--- ----", MTOM: "---- ---- --x- ----", CHAT: "x-x- x-x- ---- ----"})
# 4 Jungle
G(4, 0, "Jungle Amen", 165, 0, {KICK: "X-X- ---- --xx ---- X-X- ---- --x- ----", SNARE: "---- X--. -.-- X--. ---- X--. -X-- --X-", CHAT: "x--- x-x- x--- x-x-", OHAT: "--x- ---- --x- ----"}) # 1.0.7 (Eetu): more open hi-hat, less ride in the jungle grooves
G(4, 1, "Jungle Chopped", 160, 0, {KICK: "X--- ---- --X- ---- X-X- ---- --x- ----", SNARE: "---- X--. -.-- X--- ---- X--. -X-. X--.", B(2): "-.-- ---- -.-. ----", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-"})
G(4, 2, "Jungle Ragga", 168, 0, {B(0): "X--- ---- ---X ---- X--- --X- ---- ----", KICK: "X--- ---- --x- ----", SNARE: "---- X--- -.-- X-.-", B(5): "---x --x- ---- -x--", CHAT: "x-x- x-x- x-x- x-x-", B(9): ".x.x .x.x .x.x .x.x"})
G(4, 3, "Jungle Steppers", 162, 0, {KICK: "X--- --X- --X- ----", SNARE: "---- X--- ---- X--.", B(1): "---- ---- ---- ---- ---- ---- ---- --X-", CHAT: "x.x. x.-. x.x. x.-.", OHAT: "---- --x- ---- --x-", B(11): "---- ---x ---- ----", B(12): "---- ---- -x-- ----"})
G(4, 4, "Jungle Fill", 165, 0, {KICK: "X--- ---- --X- ----", SNARE: "--x. X.x. -X.x XxXX", CHAT: "x-x- ---- ---- ----", B(5): "---- ---- x--- ----"})
# 5 Hip-Hop
G(5, 0, "Hip-Hop Boom Bap", 90, .18, {KICK: "X--- ---x --X- ---- X--x ---- --X- -x--", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --o-", B(4): "-.-. -.-. -.-. -.-."})
G(5, 1, "Hip-Hop Laid Back", 84, .24, {KICK: "X--- ---- -xX- ---- X--- ---x --X- ----", SNARE: "---- X--- ---- X--.", CHAT: "x.x. x.x. x.x. x.x.", B(3): "---- x--- ---- x---", B(10): "---- ---- ---- ---x"})
G(5, 2, "Hip-Hop Golden", 94, .15, {KICK: "X-x- ---- --X- -x--", SNARE: "---- X--- ---- X---", B(2): "---- ---. ---- ---- ---- ---. -.-- ----", CHAT: "x-x- x-x- x-x- x-xx", B(5): "---- ---- ---- x---", B(8): "x--- --x- ---- ----"})
G(5, 3, "Hip-Hop Head Nod", 88, .2, {B(0): "X--- ---- ---X ---- X--- ---- --X- ----", SNARE: "---- X--- ---- X---", B(12): "--x- ---- --x- --x-", CHAT: "x-x- x-x- x-x- x-x-", B(6): "---- ---x ---- ----", B(9): "---- ---- -x-- ----"})
G(5, 4, "Hip-Hop Fill", 90, .18, {KICK: "X--- ---x --X- ----", SNARE: "---- X--- --.x X-XX", CHAT: "x-x- x-x- x--- ----", LTOM: "---- ---- ---- -x--", B(10): "---- ---- ---x ----"})
# 6 Trap
G(6, 0, "Trap Main", 140, 0, {B(0): "X--- ---- --X- ---- X--- ---- ---- X-x-", SNARE: "---- ---- X--- ----", CHAT: "xxxx xxxx xxxx xxxx xxxx xx.x xxxx x.xx", B(3): "---- ---- ---- ---- ---- ---- ---- xxxx",
                              OHAT: "---- ---- ---- ---o", B(6): "---- ---- --x- ----"})
G(6, 1, "Trap Bounce", 145, 0, {B(0): "X--- --X- ---- -X-- X--- ---- --X- ----", CLAP: "---- ---- X--- ----", CHAT: "x-x- x-x- x-xx x-x- x-x- xxxx x-x- x-xx", B(7): "---- --x- ---- ---x", OHAT: "---- ---- ---- --o-"})
G(6, 2, "Trap Dark", 130, 0, {B(1): "X--- ---- ---- --X- ---- ---- X--- ----", SNARE: "---- ---- X--- ----", B(4): "x-x- x-x- x-x- x-x-", B(3): "---- ---- ---- --xx ---- ---- ---- ----", B(7): "---x ---- ---- -x--", B(6): "---- x--- ---- ----"}) # 1.0.7 (Eetu: less Bell Perc): the rim click here
G(6, 3, "Trap Drill", 142, 0, {B(0): "X--- ---- --X- ---- ---X ---- --X- ----", SNARE: "---- ---- X--- ---- ---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- ---- ---- ---- ---- ooxX", CHAT: "x-xx -xx- x-xx -xx-", B(7): "---x ---- ---- ---x", OHAT: "---- ---- ---- -o--"})
G(6, 4, "Trap Fill", 140, 0, {B(0): "X--- ---- --X- ----", SNARE: "---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- oxxX", B(3): "---- xxxx ---- XXXX", CHAT: "xxxx ---- xx-- ----"})
# 7 Synthwave
G(7, 0, "Synthwave Main", 118, 0, {KICK: "X--- x--- X--- x---", SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(5): "o-o- o-o- o-o- o-o-", B(0): "---- x--- ---- x---"})
G(7, 1, "Synthwave Drive", 110, 0, {KICK: "X--- ---x X-x- ----", B(0): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(6): "x--- --x- --x- x---"})
G(7, 2, "Synthwave Outrun", 124, 0, {KICK: "X-x- X-x- X-x- X-x-", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(4): "---- x--- ---- x---", B(3): "---- ---- ---- ---- ---- ---- ---x --x-"})
G(7, 3, "Synthwave Ballad", 92, 0, {KICK: "X--- ---- X-x- ----", B(0): "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x---", OHAT: "---- ---- ---- --x-", B(5): "--o- --o- --o- --o-", B(13): "---- ---- ---- --x-"}) # 1.0.7 (Eetu: more open hat than ride)
G(7, 4, "Synthwave Tom Fill", 118, 0, {KICK: "X--- x--- X--- ----", B(2): "x-x- ---- ---- ----", HTOM: "---- x-x- ---- ----", MTOM: "---- ---- x-x- ----", B(1): "---- ---- ---- x-x-", B(0): "---- ---- ---- --XX"})
# 8 Electro
G(8, 0, "Electro Main", 128, .05, {KICK: "X--- ---X --X- ---- X--- ---X ---- -X--", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-xx", B(0): "---x ---- --x- ---- ---- --x- ---x ----", B(1): "x--x --x- --x- ----"})
G(8, 1, "Electro Planet", 126, 0, {KICK: "X--- --X- --X- ----", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", OHAT: "---- ---- ---- --x-", B(0): "x-x- --x- x--- --x-", CLAP: "---- ---- ---- X---"})
G(8, 2, "Electro Funk", 112, .1, {KICK: "X--x ---- --X- -x--", CLAP: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(2): "---- --x- ---- ---x", B(3): "--x- ---- -x-- ----", B(4): ".x.x .x.x .x.x .x.x"})
G(8, 3, "Electro Breaker", 132, 0, {KICK: "X--- ---- X-X- ---- X--X ---- --X- ----", SNARE: "---- X--- ---- X--x", CHAT: "x-xx x-xx x-xx x-xx", B(5): "---- ---- ---- ---- ---- ---- ---x ----", B(7): "--x- ---- ---- -x--"})
G(8, 4, "Electro Fill", 128, 0, {KICK: "X--- ---X --X- ----", SNARE: "---- X--- --xx XXXX", B(9): "---- ---- x--- x---", CHAT: "x-x- x-x- ---- ----", B(5): "---- ---- -x-- ----"})
# 9 Breakbeat
G(9, 0, "Breakbeat Main", 112, .12, {KICK: "X-x- ---- --X- ---- X--- ---x -X-- ----", SNARE: "---- X--. -.-- X--.", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --o-", B(5): "o--- o--- o--- o---"})
G(9, 1, "Breakbeat Funky", 104, .16, {KICK: "X--- --X- -X-- ---- X-x- ---- -X-- --x-", SNARE: "---- X--. .--. X---", B(2): "--.- ---- ---. --.-", CHAT: "x.x. x.x. x.x. x.x.", B(3): "---- ---- ---- --x-", B(6): "---- ---- x--- ----"})
G(9, 2, "Breakbeat Big Beat", 128, 0, {B(0): "X--- ---X --X- ---- X--- --X- --X- ----", B(1): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "--x- ---- --x- ----", B(13): "---- X--- ---- X---", B(5): "x--x --x- x--- --x-"})
G(9, 3, "Breakbeat Nu Skool", 135, 0, {KICK: "X--- ---- --X- -X-- ---X ---- --X- ----", SNARE: "---- X--- ---- X---", B(2): "---- --.- -.-- ---.", CHAT: "x-xx x-x- x-xx x-x-", RIDE: "---- ---- ---- ---- x-x- x-x- x-x- x-x-"})
G(9, 4, "Breakbeat Fill", 112, .12, {KICK: "X-x- ---- --X- ----", SNARE: "---- X--. x.xx X-XX", HTOM: "---- ---- x--- ----", LTOM: "---- ---- ---- -x--", CHAT: "x-x- x-x- ---- ----"})
# 10 Lo-fi Chill
G(10, 0, "Lo-fi Main", 84, .2, {KICK: "X--- ---- -.X- ---- X--- ---o --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(3): "..o. ..o. ..o. ..o.", B(5): "---- ---- ---- ---- x--- ---- ---- ----",
                                B(1): "---- ---- ---- ---o"})
G(10, 1, "Lo-fi Dusty", 78, .26, {B(0): "X--- ---x --X- ----", B(1): "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", B(4): "x--- ---- x--- ----", B(6): "---- ---x ---- ----"})
G(10, 2, "Lo-fi Study", 72, .22, {KICK: "X--- ---- --X- -x--", B(2): "---- x--- ---- x---", B(3): "o.o. o.o. o.o. o.o.", B(8): "---- X--- ---- X---", B(5): "---- ---- ---- ---- --x- ---- -x-- ----"})
G(10, 3, "Lo-fi Rainy", 80, .2, {B(12): "X--- ---- ---- X--- ---- --X- ---- ----", B(1): "---- ---- X--- ----", B(11): "x-x- x-x- x-x- x-x-", B(7): "---x ---- ---- --x-", B(9): "---- ---- ---- ---- ---- ---- ---x ----"})
G(10, 4, "Lo-fi Fill", 84, .2, {KICK: "X--- ---- -.X- ----", SNARE: "---- X--- ---- -.xX", B(13): "---- ---- --x- x---", CHAT: "x-o- x-o- x--- ----"})
# 11 Pop Rock
G(11, 0, "Rock Main", 100, 0, {KICK: "X--- ---- X-x- ---- X--- ---x X--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(2): "---- ---- ---- ---. ---- ---- ---. ----"})
G(11, 1, "Rock Driving", 132, 0, {KICK: "X--- --X- X--- --X-", SNARE: "---- X--- ---- X---", CHAT: "X-x- X-x- X-x- X-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(11, 2, "Pop Four Floor", 120, 0, {KICK: "X--- X--- X--- X---", SNARE: "---- X--- ---- X---", B(12): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(8): "x.x. x.x. x.x. x.x."})
G(11, 3, "Rock Half Time", 90, 0, {KICK: "X--- ---- --X- ---- X-x- ---- ---- ----", SNARE: "---- ---- X--- ----", RIDE: "x-x- x-x- x-x- x-x-", B(6): "---- x--- ---- x---", B(2): "---- ---- ---- -.-."})
G(11, 4, "Rock Shuffle", 116, .33, {KICK: "X--- ---x X--- ----", SNARE: "---- X--. ---- X--.", RIDE: "x-.x x-.x x-.x x-.x", PHAT: "---- x--- ---- x---"})
G(11, 5, "Rock Fill", 100, 0, {KICK: "X--- ---- X--- ----", SNARE: "x.x. ---- ---- --XX", HTOM: "---- x-x- ---- ----", MTOM: "---- ---- x-x- ----", LTOM: "---- ---- ---- x-x-"})
# ---------------------------------------------------------------- percussion kits
# 12 Latin
G(12, 0, "Latin Tumbao", 100, .05, {0: "---- --x- x--- ----", 1: "x--- x--- ---x ----", 2: "--x- ---- --x- --x-", 3: "---- ---- ---- x-x-", 5: "x--x --x- x--x --x-", 6: ".--. .--. .--. .--.", 12: "x--x --x- --x- x---",
                                    14: "x.x. x.x. x.x. x.x.", 11: "x--- x--- x--- x---", 18: "X--- ---- X--- ----"})
G(12, 1, "Latin Son Clave", 96, 0, {12: "x--x --x- --x- x---", 14: "x.x. x.x. x.x. x.x.", 0: "---- --x- ---- --xx", 2: "--x- ---- --x- ----", 10: "x--- x--- x--- x---", 13: "x-xx x-xx x-xx x-xx"})
G(12, 2, "Latin Samba", 104, 0, {18: "---- X--- ---- X-x-", 19: "x--- --x- x--- ----", 16: "x-x- -x-x -x-x -x--", 17: "---x ---- x--- --x-", 24: "xoxx xoxx xoxx xoxx", 23: "x--x x-x- -x-x x-x-", 21: "---- ---- --x- -x--"})
G(12, 3, "Latin Mambo Bell", 108, 0, {10: "x-x- xx-x -xx- x-x-", 7: "---- ---- ---x ----", 8: "---- ---- ---- --x-", 0: "---- --x- x--- --x-", 2: "--x- ---- --x- ----", 14: "x.x. x.x. x.x. x.x.", 12: "--x- x--- x--x --x-"})
# 1.0.9 (Eetu: the Afro, Middle Eastern and Indian grooves all new: hand drumming, pleasant and pulsing, no loud single hits that
# break the flow. Then: "not dynamic and rhythmically interesting enough", so each is now a phrase as players play it: two or four
# bars where the basic pattern turns into its filled and walking forms, a lead drum calls or answers, accents and ghost strokes
# move, and a run, roll or tihai leads back to the one. A shaker sits under each; no bells, jingles or finger cymbals.)
# ph() joins bars of 16 steps. L() writes one drum's strokes as a line, a character a step, through a stroke map (character ->
# pad and velocity, or a list of them for strokes of two drums at once): one hand never plays two strokes of a drum together.
def ph(*bars):
    bars = [b.replace(" ", "") for b in bars]; assert all(len(b) == 16 for b in bars), bars
    return "".join(bars)
def L(line, strokes):
    line = line.replace(" ", ""); out = {}
    for i, c in enumerate(line):
        if c == "-": continue
        for pad, v in strokes[c] if isinstance(strokes[c], list) else [strokes[c]]:
            s = out.setdefault(pad, ["-"] * len(line)); assert s[i] == "-", (line, i); s[i] = v
    return {p: "".join(s) for p, s in out.items()}
def M(*lines):
    out = {}
    for d in lines:
        for p, s in d.items(): assert p not in out, p; out[p] = s
    return out
REST = "-" * 16
# 13 Afro (24 Ashiko Bass, 25 Ashiko Tone, 26 Ashiko Slap, 27 Atumpan Lo, 28 Atumpan Hi, 29 Bata Open; 20 Egg Shaker, 23 Caxixi)
DJ = {"B": (0, "x"), "b": (0, "o"), "T": (1, "x"), "t": (1, "o"), "u": (1, "."), "S": (2, "x"), "s": (2, "o"), "g": (2, ".")}
ASH = {"B": (24, "x"), "b": (24, "o"), "T": (25, "x"), "t": (25, "o"), "u": (25, "."), "S": (26, "x"), "s": (26, "o"), "g": (26, ".")}
G(13, 0, "Afro Main", 110, .1, M(
    L(ph("B-g- t-t- S-g- t-t-", "B-g- t-tS -Sg- t-t-", "B-g- t-t- S-g- t-t-", "B-g- t-t- S-g- t-s-"), ASH),
    L(ph(REST, "---- ---- ---- s-S-", "---- --s- S--s -S-t", "B--- s-gs S-gs SsST"), DJ),
    {3: ph("X--- ---- x--- ----", "X--- ---- x--x ----", "X--- ---- x--- ----", "X--- --o- x--- o-o-"), 4: ph("x--- ---o --x- ----", "x--- ---o --x- --o-"),
     5: "--o- --x- --o- --x-", 9: ph("x.o. o.o. x.o. o.o.", "x.o. o.o. x.o. o.oo", "x.o. o.o. x.o. o.o.", "x.o. o.o. x.oo xoxo")}))
G(13, 1, "Afro Kuku", 116, .08, M(
    L(ph("S-g- --S- S-g- T-T-", "S-g- --S- S-gS -ST-", "S-g- --S- S-g- T-T-", "S-g- --S- S-SS -SS-"), DJ),
    L("--t- b--t --t- b--u", ASH),
    {5: "--x- --o- --x- --o-", 4: ph("x--- --x- ---- x---", "x--- --x- --o- x-o-"), 3: ph("X--- ---- ---- ----", "---- ---- x-x- ----", "X--- ---- ---- ----", "---- --x- x-x- x---"),
     21: ph(REST, REST, "---- ---- --o- x-x-", "---o -x-x o-x- xxxx"), 23: ph("x.o. o.x. x.o. o.x.", "x.o. o.x. x.o. o.xo")}))
G(13, 2, "Afrobeat", 104, .12, M(
    L(ph("B--- --u- --B- --t-", "B--- --u- --B- -tt-", "B--- --u- --B- --t-", "B--- --u- s-B- sSs-"), ASH),
    {18: ph("---- o--- ---- o---", "---- o--- ---- o-.-"), 21: ph("--o- x--x --o- x-o-", "--o- x--x -oo- x-ox"), 19: "o--o --o- --o- o---",
     9: ph("x.o. x.o. x.o. x.oo", "x.o. x.ox .ox. x.o.")}))
G(13, 3, "Afro Highlife", 120, .1, M(
    L(ph("B--- --t- B-t- --t-", "B--- --t- B-t- -tt-", "B--- --t- B-t- --t-", "B--- --t- B-s- sSsS"), DJ),
    {19: "x-o- o-ox -o-x o-o-", 21: ph("--o- x--x --o- x-o-", "--o- x--x -oo- x-xo"), 10: ph("x--- ---o --x- ----", "x--- ---o --x- -o--"),
     9: ph("x.o. x.oo x.o. x.o.", "x.o. x.oo x.ox o.xo")}))
G(13, 4, "Afro Amapiano", 112, .14, {15: ph("x--- ---- --o- ----", "o--- --o- ---- -o--", "o--- ---- --o- ----", "o--- --o- --o- o-o-"),
    22: ph(REST, REST, REST, "---- ---- ---- -o-o"), 20: ph("-.x. -.x. -.x. -.x.", "-.x. -.x. -.x. .ox."), 18: "---- x--- ---- x---",
    21: ph("---x ---- ---x --o-", "---x --o- ---x -o-o"), 19: ph(REST, "---- ---- --o- -o--"), 25: ph(REST, "--o- ---- o--- ----")})
G(13, 5, "Afro Djembe Talk", 108, .12, M(
    L(ph(REST, "S-s- S--t -t-- ----", REST, "S-s- S--t -tS- SsST"), DJ), L("b--- t-t- b-g- t-t-", ASH),
    {7: ph("x--o --x- ---- ----", REST, "x--o --x- --o- ----", REST), 8: ph("---- ---- o-x- ----", REST, "---- ---- ---- x-o-", REST),
     3: ph("X--- ---- x--- ----", "X--- ---- x--- --o-"), 23: ph("x-o. x-o. x-o. x-o.", "x-o. x-o. x-o. x-oo")}))
G(13, 6, "Afro Ashiko Pulse", 100, .1, M(
    L(ph("B--- --t- -tB- t-g-", "B--- --t- -tB- t-gS", "B--- --t- -tB- t-g-", "B--- s-ts -sB- SsSs"), ASH),
    {21: ph("--o- -o-- --o- -oo-", "--o- -o-- --oo -o-o"), 11: "--o- ---- --o- --o-", 9: ph("x.o. x.o. x.o. x.oo", "x.o. x.o. x.oo xo.o")}))
G(13, 7, "Afro Atumpan", 96, .08, {27: ph("x--- --x- ---- x---", "x--- --x- --o- x-o-", "x--- --x- ---- x---", "x--- x-x- x--- x-x-"),
    28: ph("--x- ---- x-x- --o-", "--x- -o-- x-x- -oo-", "--x- ---- x-x- --o-", "-oo- -oo- -ox- -oo-"),
    0: ph("x--- ---- x--- ----", "x--- ---- x--- --o-"), 21: "--o- -o-- --o- -o-o", 23: ph("o.x. o.x. o.x. o.x.", "o.x. o.x. o.x. oxx.")})
G(13, 8, "Afro Bata", 112, .06, M(
    L("--t- --s- --t- --s-", ASH), L(ph("---t -s-- -t-- -s-t", "---t -s-- -tt- -s-t"), DJ),
    {29: ph("x--- --x- --x- ----", "x--- --x- --x- --o-", "x--- --x- --x- ----", "x-o- x-o- x-x- x-x-"), 20: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo x.ox")}))
G(13, 9, "Afro Udu Night", 90, .12, {10: ph("x--- --o- ---- x---", "x--- --o- --o- x-o-"), 11: ph("---- x--- --o- --o-", "---- x--o -o-- ----"),
    21: ph("--o- ---o ---x ----", "--o- ---o -o-x --o-"), 24: "o--- ---- o--- ----", 8: ph(REST, REST, REST, "---- ---- o-o- x-o-"),
    9: ph("x.o. o.o. x.o. o.o.", "x.o. o.o. x.o. o.oo")})
G(13, 10, "Afro Soukous", 126, 0, M(
    L(ph("B--- --b- B-t- -tb-", "B--- --b- B-t- -ttb"), ASH),
    {21: ph("--o- x--o --o- x-o-", "--o- x--o -oo- x-oo", "--o- x--o --o- x-o-", "-oo- x-oo x-ox xxox"), 19: "o--o ---o --o- o---",
     20: ph("x.o. x.ox .oxo x.o.", "x.o. x.ox .oxo xoxo")}))
G(13, 11, "Afro Talking Drum", 100, .1, M(
    L(ph("--t- ---- --t- ----", "--t- ---- --t- ----", "--t- ---- --t- ----", "--t- s-s- S-s- t-t-"), DJ),
    {7: ph("x--- o-x- ---- x---", "x--- o-x- ---- x-o-"), 8: ph("---- ---- o--x ---o", "---- ---- o-ox -o-o"), 3: "x--- ---- x--- ----",
     5: "--o- --o- --o- --o-", 9: ph("-o-x -o-x -o-x -o-x", "-o-x -o-x -o-x .oxx")}))
# 14 Middle Eastern: the darbuka's doum (0), tek (1), ka (2) and slap (3) as each rhythm has them, in its basic, filled and walking
# forms, with a tek roll (101) into the one (23 Tombak Tom, 24 Tombak Bak, 25 Kasik, 26 Bendir Slap, 27 Daf Tek; 20 Egg Shaker,
# 28 Caxixi, 29 Cabasa)
DAR = {"D": (0, "X"), "d": (0, "x"), "e": (0, "o"), "T": (1, "x"), "t": (1, "o"), "K": (2, "o"), "k": (2, "."), "S": (3, "x"), "s": (3, "o"), "R": (101, "o"), "Q": (101, "x")}
G(14, 0, "Maqsum", 96, 0, M(L(ph("D-T- --T- d--- T---", "D-T- k-T- d-k- T-tk", "D-T- tkT- d-tk T-tk", "D-T- tkT- dktk RRQQ"), DAR),
    {17: "o--- ---- o--- ----", 20: ph("x.xo o.xo x.oo x.oo", "x.xo o.xo x.oo xoxo")}))
G(14, 1, "Baladi", 92, 0, M(L(ph("D-d- --T- d--- T---", "D-d- tkT- d-tk T-tk", "D-d- --T- d--- T-tk", "D-d- tkT- dktk TtRQ"), DAR),
    {16: "x-o- ---- o--- ----", 29: ph("x.o. x.o. x.o. x.oo", "x.o. x.ox o.o. x.o.")}))
G(14, 2, "Saidi", 100, 0, M(L(ph("D-T- --d- d--- T---", "D-T- k-d- d-k- T-tk", "D-T- --d- d--- T---", "D-T- tkd- dktk RtQ-"), DAR),
    {16: ph("x--- --o- x--- ----", "x--- --o- x--- --o-"), 10: ph("--o- ---- --o- --o-", "--o- ---- --o- -oo-"), 28: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo x.ox")}))
G(14, 3, "Ayoub", 110, 0, M(L(ph("D--- d-T- D--k d-T-", "D-t- d-t- D-kk d-T-", "D--k d-T- D-t- d-t-", "Dktk d-S- DkTk RRQQ"), DAR),
    {8: "x--- o--- x--- o---", 20: ph("x.oo x.o. x.oo x.o.", "x.oo x.o. x.oo xoxo")}))
G(14, 4, "Malfuf", 120, 0, M(L(ph("D--T --T- d--T --T-", "D-kT -kT- d-kT -kT-", "D--T --T- d-kT -kT-", "DkkT kkTk DktK RRQQ"), DAR),
    {17: "o--- ---- o--- ----", 29: ph("x.o. x.o. x.o. x.o.", "x.oo x.o. x.oo x.ox")}))
G(14, 5, "Wahda", 88, 0, M(L(ph("D--- k-t- --k- t---", "D--- d--- T--- ----", "D--- T-K- T-K- T---", "T-K- T-K- T--- RRQQ"), DAR),
    {17: ph("o--- ---- ---- ----", "o--- o--- ---- ----", "o--- ---- ---- ----", REST), 20: ph("x.o. o.o. x.o. o.o.", "x.o. o.o. x.o. o.oo")}))
G(14, 6, "Chiftetelli", 80, 0, M(L(ph("D--- --T- ---- T---", "d--- d--- T--- ----", "D-tk t-T- tkd- T---", "d-tk d--- Tktk tRRQ"), DAR),
    {17: ph("o--- ---- ---- ----", "o--- o--- ---- ----"), 29: ph("x.o. o.o. x.o. o.o.", "x.o. o.o. x.o. o.oo")}))
TOMB = {"D": (23, "X"), "d": (23, "x"), "e": (23, "o"), "B": (24, "x"), "b": (24, "o"), "k": (24, "."), "R": (124, "o"), "Q": (124, "x")}
G(14, 7, "Tombak Zarb", 100, .06, M(L(ph("D-b- --B- d-bk B-b-", "D-b- k-B- d-bk B-RQ", "D-b- --B- d-bk B-b-", "D-bk B-bk dkbk RRQQ"), TOMB),
    {27: ph("---. -.-- ---. -.-.", "---. -.-- -.-. -.-."), 28: ph("o.x. o.x. o.x. o.x.", "o.x. o.x. o.xo oxx.")}))
G(14, 8, "Kasik Dance", 120, 0, M(L(ph("D-T- --T- d--- T---", "D-T- --T- d--- T-tk"), DAR),
    {25: ph("x.o. x.o. x.o. x.o.", "x.ox .ox. x.o. x.o.", "x.o. x.o. x.o. x.o.", "x.ox .ox. x.ox .oxx")}))
DAF = {"D": (7, "x"), "d": (7, "o"), "T": (27, "x"), "t": (27, "o"), "k": (27, "."), "R": (127, "o"), "Q": (127, "x")}
G(14, 9, "Daf Sufi", 96, 0, M(L(ph("D--t --D- t-t- t-k-", "D--t --D- t-tk t-tt", "D--t --D- t-t- t-k-", "D-tk t-D- tktk RRQQ"), DAF),
    {8: ph("o--- ---- x--- ----", "o--- ---- x--- --o-"), 29: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo x.ox")}))
BEN = {"D": (8, "x"), "d": (8, "o"), "S": (26, "x"), "s": (26, "o"), "g": (26, ".")}
G(14, 10, "Bendir Groove", 104, .05, M(L(ph("D--s --S- d-s- S-g-", "D--s --S- d-sg S-ss", "D--s --S- d-s- S-g-", "D-ss S-ss d-sS sSsS"), BEN),
    {17: "--o- ---o --o- ----", 28: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo xo.o")}))
G(14, 11, "Darbuka Pulse", 110, 0, M(L(ph("D-K- T-k- d-K- T-kk", "D-K- T-kT k-dK T-kk", "D-K- T-k- d-K- T-RQ", "D-KT k-KT kdkT RRQQ"), DAR),
    {22: ph("x--- ---- o--- ----", "x--- ---- o--- ----", "x--- ---- o--- ----", "x--- ---- ---- ----"), 20: ph("o.x. o.x. o.x. o.x.", "o.x. o.x. o.x. o.xo")}))
# 15 Indian: the tabla's bols (Dha = Na 0 with Ge 4, Dhin = Tin 1 with Ge, Ti and Ra = Te 2, Ka = Ke 6, Ge Bend 5), dholak, dhol,
# mridangam, pakhawaj and kanjira, each with its theka or chaal, a filled bar and a tihai or run that lands on the sam (24 Khartal,
# 25 Damru, 26 Pakhawaj Lo, 27 Pakhawaj Hi, 28 Kanjira Bend; 22 Egg Shaker, 29 Gourd Shaker)
TAB = {"X": [(0, "X"), (4, "X")], "D": [(0, "x"), (4, "x")], "d": [(0, "o"), (4, "o")], "H": [(1, "x"), (4, "x")], "h": [(1, "o"), (4, "o")],
       "G": (4, "x"), "g": (4, "o"), "W": (5, "x"), "w": (5, "o"), "A": [(0, "x"), (5, "x")], "N": (0, "x"), "n": (0, "o"), "I": (1, "x"), "i": (1, "o"),
       "E": (2, "x"), "e": (2, "o"), "r": (2, "."), "K": (6, "x"), "k": (6, "o")}
G(15, 0, "Keherwa", 90, 0, M(L(ph("X-g- n-E- N-k- H-n-", "Dgng Hngn Nknk Hngn", "D-gr n-E- N-kr A-nr", "D-ee kndE eKND EEKN"), TAB),
    {22: ph("x.o. x.o. x.o. x.o.", "x.o. x.oo x.o. x.oo", "x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo xoxo")}))
G(15, 1, "Teental", 96, 0, M(L(ph("X--r H-g- H--r D-g-", "D--r H-g- H--r D-gr", "D--r I--- I--r N-n-", "N-g- H--g H-ee KNEe"), TAB),
    {22: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.o. x.oo", "x.o. o.o. x.o. o.o.", "x.o. x.o. x.oo xoxo")}))
DHOL = {"D": (19, "X"), "d": (19, "x"), "e": (19, "o"), "T": (20, "x"), "t": (20, "o"), "r": (20, "."), "B": [(19, "x"), (20, "x")], "R": (120, "o"), "Q": (120, "x")}
G(15, 2, "Bhangra", 104, .15, M(L(ph("D--t -tD- d--t -tD-", "D--t -tD- d--t RtB-", "D--t -tD- d--t -tD-", "D--t -tD- B-B- RRQQ"), DHOL),
    {24: ph("--o- --x- --o- --x-", "--o- --x- --o- -ox-"), 22: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo x.ox")}))
DHK = {"L": (7, "x"), "l": (7, "o"), "H": (8, "x"), "h": (8, "o"), "v": (8, "."), "Z": [(7, "x"), (8, "x")], "z": [(7, "o"), (8, "o")], "R": (108, "o"), "Q": (108, "x")}
G(15, 3, "Bhajan", 88, .1, M(L(ph("Z--h -hl- Z-h- h-l-", "Z--h -hl- Z-hv h-Lh", "Z--h -hl- Z-h- h-l-", "Z--h -hl- Z-hh ZhZh"), DHK),
    {24: ph("o-x- o-x- o-x- o-x-", "o-x- o-x- o-x- oxx-"), 22: "-.x. -.x. -.x. -.x."}))
G(15, 4, "Bollywood Dance", 112, .08, M(L(ph("Z-h- -hZ- l-h- Z-h-", "Z-h- -hZ- l-hh Z-hh", "Z-h- -hZ- l-h- Z-h-", "Z-h- -hZ- ZhZh RRQQ"), DHK),
    L("e--- --t- e--- --t-", DHOL), {22: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.oo x.ox"), 24: "---- o--- ---- o---"}))
MRI = {"A": (9, "x"), "a": (9, "o"), "I": (10, "x"), "i": (10, "o"), "N": (11, "x"), "n": (11, "o"), "J": [(9, "x"), (11, "x")], "j": [(9, "o"), (11, "o")]}
G(15, 5, "Carnatic Adi", 92, 0, M(L(ph("J-n- i-ni A-n- i-n-", "J-n- i-ni A-ni J-n-", "J-n- i-ni A-n- i-n-", "J-ai nNJa inNJ AInN"), MRI),
    {26: ph("x--- ---- --o- ----", "x--- --o- --o- ----"), 12: ph(".ox. .o.x .ox. .o.x", ".ox. .o.x .oxo .oxo")}))
G(15, 6, "Tabla Groove", 96, .1, M(L(ph("D--k N-W- -nD- N-k-", "D--k N-W- -nD- E-eK", "D--k N-W- -nD- N-kw", "D--k N-W- EeKN DEeK"), TAB),
    {22: ph("-.x. -.x. -.x. -.x.", "-.x. -.x. -.x. .ox.")}))
G(15, 7, "Dholak Folk", 112, .12, M(L(ph("Z--h -hl- -hZ- h-h-", "Z--h -hl- -hZ- hhZh", "Z--h -hl- -hZ- h-h-", "Z--h -hl- ZhZh RRQQ"), DHK),
    {29: ph("o-x- o-x- o-x- o-x-", "o-x- o-x- o-x- oxx-"), 24: ph("---- o--- ---- o---", "---- o--- ---- o--o")}))
G(15, 8, "Pakhawaj Dhrupad", 80, 0, {26: ph("X--- ---- x--- --o-", "x--- ---- x-o- --o-", "X--- ---- x--- --o-", "x--- x--- x-x- x-x-"),
    27: ph("--x- x--- --x- x---", "--x- x-o- --x- x-o-", "--x- x--- --x- x---", "-ox- -ox- -o-x -oxx"), 29: ph("x.o. x.o. x.o. x.o.", "x.o. x.o. x.o. x.oo")})
KAN = {"K": (14, "x"), "k": (14, "o"), "g": (14, "."), "B": (28, "x"), "b": (28, "o")}
G(15, 9, "Kanjira Carnatic", 104, 0, M(L(ph("K-gk -kB- k-gk -kg-", "K-gk -kB- k-gk bkgk", "K-gk -kB- k-gk -kg-", "K-kk BkKk kKkB kKKK"), KAN),
    L("J--- i-n- a--- i-n-", MRI), {12: "-.o. -.o. -.o. -.o."}))
G(15, 10, "Khol Kirtan", 92, .1, {21: ph("X--- --x- x--- -o--", "X--- --x- x-o- -o--", "X--- -ox- x-o- -oo-", "X-o- -ox- x-ox oxox"),
    24: ph("--o- --o- --o- --o-", "--o- --o- --o- --o-", "-oo- -oo- -oo- -oo-", "-oo- -oo- oooo oooo"), 22: "x.o. x.o. x.o. x.o."})
G(15, 11, "Damru Pulse", 100, 0, M(L(ph("G-n- --n- g-W- n---", "G-n- --n- g-W- n-nn", "G-n- --n- g-W- n---", "G-n- n-n- WnWn EeKN"), TAB),
    {ROLL(25): ph("---- x--- ---- x---", "---- x--- ---- x-o-", "---- x--- ---- x---", "---- x--- x--- x-x-"), 22: ph("o.x. o.x. o.x. o.x.", "o.x. o.x. o.x. oxx.")}))
# 16 Orchestral
# 1.0.7 (Eetu: not mix ready): dynamics in every part, snare rolls, far fewer loud bells and cymbals; the drums carry it
G(16, 0, "Orchestral March", 80, 0, {0: "X--- ---- ---- ---- X--- ---- x--- ----", 2: "---- ---- ---- ---- ---- ---- ---- o-x-", 4: "---. X-.. ---. X-.. ---. X-.. ---- X---", ROLL(5): "---- ---- ---- ---- ---- ---- ..oo ----", 6: "o--- ---- ---- ---- ---- ---- ---- ----",
                                     10: "---- ---- ---- ---- ---- ---- ---- .---"})
G(16, 1, "Orchestral Ostinato", 96, 0, {2: "X--o --x- X--o --x-", 3: "---- x--- ---- x-o-", 4: "..o. ..o. ..o. ..ox", 0: "X--- ---- ---- ---- x--- ---- ---- ----", 29: "---- ---- ---- ---- o-.- o-.- o-.- o-.-", 15: "--.- --o- --.- --o-"})
G(16, 2, "Orchestral Epic", 70, 0, {0: "X--- ---- --x- ---- X--- --o- X--- ----", 23: "---- --o- ---- o-x- ---- ---- ---- ooxX", 2: "---- X--- ---- X--- ---- X--- ---- X---", 8: "o--- ---- ---- ---- ---- ---- ---- ----", ROLL(5): "---- ---- ---- ---- ---- ---- --.. ooxX"})
# 17 Foley
G(17, 0, "Foley Main", 96, .1, {0: "X--- ---- X--- ----", 1: "---- X--- ---- X---", 7: "x.x. x.x. x.x. x.x.", 8: "---- --x- ---- ----", 3: "---- ---- ---x ---- ---x ---- ---- ----", 12: "---x ---- -x-- ----", 25: "---- ---- ---- ---x"})
G(17, 1, "Foley Kitchen", 108, 0, {2: "X--- ---X --X- ----", 11: "---- X--- ---- X---", 20: "x-x- x-x- x-x- x-xx", 10: "---- ---- ---- --x-", 4: "--x- ---- -x-- ----", 14: "---- ---- ---- ---- ---- ---x ---- ----"})
G(17, 2, "Foley Body", 88, .15, {22: "X--- --X- ---- X---", 9: "---- X--- ---- X---", 8: "--x- ---- --x- --x-", 0: "x--- x--- x--- x---", 21: "---x ---- ---- -x--", 23: "---- ---- ---x ----"})
# 18 Metal and Bells
# 1.0.8 (Eetu: horrible; slower, monotonic, cinematic, a sense of pressure): low booms and thuds carry them, one metal sound repeats, bells only mark the bar
G(18, 0, "Bells Main", 80, 0, {5: "X--- ---- X--- --o-", 6: "---- ---- ---- x---", 9: "--o- --o- --o- --o-", 23: ".-.- .-.- .-.- .-.-", 7: "o--- ---- ---- ---- ---- ---- ---- ----", 18: "---- ---- ---- ---- ---- ---- ---- x---"})
G(18, 1, "Bells Gamelan", 72, 0, {10: "x-o- x-o- x-o- x-o-", 17: "---- o--- ---- o---", 7: "o--- ---- ---- ---- ---- ---- ---- ----", 5: "X--- ---- ---- ---- X--- ---- --x- ----"})
G(18, 2, "Bells Factory", 96, 0, {5: "X--- ---- X--- ----", 15: "---- X--- ---- X---", 0: "--o- --o- --o- --ox", 23: "o.o. o.o. o.o. o.o.", 18: "---- ---- ---- ---- ---- ---- ---- x---"})
# 19 Synthetic
G(19, 0, "Synthetic Main", 126, 0, {11: "X--- X--- X--- X---", 15: "x.x. x.x. x.x. x.x.", 13: "---- x--- ---- x---", 4: "--x- ---x --x- ----", 6: "x--- ---- ---- ---- ---- ---- x--- ----", 0: "---- ---- ---- ---x ---- ---- ---- ----",
                                    16: "---x ---- --x- ----", 20: "--x- --x- --x- --x-"})
G(19, 1, "Synthetic Glitch", 140, 0, {19: "X--- ---X --X- ---- X--X ---- --X- ----", 18: "---- X--- ---- X---", 15: "x-xx -x-x x-x- xx-x", 14: ".x.. .x.x ..x. .x..", 2: "---- ---- ---x ----", 9: "--x- ---- ---- -x--"})
G(19, 2, "Synthetic IDM", 110, .08, {11: "X--- ---- -X-- --X- ---X ---- X--- ----", 18: "---- X--- ---- ---- ---- X--- ---- -X--", 20: "x-x- xxx- x-x- x-xx", 5: "---x ---- x--- ----", 17: "--x- ---- ---- ---x", 7: "---- ---- ---- x-x-"})

# ---------------------------------------------------------------- acoustic kits (1.0.1)
# Jazz and shuffle grooves swing on triplets: a swing of -1/3 moves the last sixteenth of each beat onto the third
# triplet (the ride's "ding ding-a ding"), so only a beat's first and last sixteenth are used in them.
T = -1 / 3
# 20 GM Acoustic (bank B: 0 Chinese, 1 Ride Bell, 2 Tambourine, 3 Splash, 4 Cowbell, 5 Crash 2, 6 Vibraslap, 7 Ride 2,
# 8 Hi Bongo, 9 Low Bongo, 10 Mute Hi Conga, 11 Open Hi Conga, 12 Low Conga, 13 Hi Timbale)
G(20, 0, "GM Pop", 100, 0, {KICK: "X--- ---- X-x- ---- X--- ---x X--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- ---- ---- ---- ---- --o-"})
G(20, 1, "GM Rock", 122, 0, {KICK: "X--- --x- X--- ---- X--- --x- X-x- ----", SNARE: "---- X--- ---- X---", CHAT: "X-x- X-x- X-x- X-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(20, 2, "GM Funk", 98, .08, {KICK: "X--x --x- --x- -x--", SNARE: "---- X--. -.-- X--.", CHAT: "x.x. x.x. x.x. x.xo", OHAT: "---- ---- ---- ---- ---- ---- ---- --x-"})
G(20, 3, "GM Disco", 118, 0, {KICK: "X--- X--- X--- X---", SNARE: "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", B(2): "---- x--- ---- x---"})
G(20, 4, "GM Motown", 112, 0, {KICK: "X--x --x- X--x --x-", SNARE: "X--- X--- X--- X---", B(2): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-"})
G(20, 5, "GM One Drop", 76, .18, {KICK: "---- ---- X--- ----", STICK: "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- ---- ---- ---- ---- --x-", B(8): "---- ---- ---- ---- ---x ---- ---- ----"})
G(20, 6, "GM Shuffle", 116, T, {KICK: "X--- ---- X--- ---x", SNARE: "---- X--- ---- X---", CHAT: "x--x x--x x--x x--x", OHAT: "---- ---- ---- ---- ---- ---- ---- x---"})
G(20, 7, "GM Bossa Nova", 128, 0, {KICK: "X--x X--x X--x X--x", STICK: "x--x --x- --x- ---- --x- -x-- x--- ----", CHAT: "x-x- x-x- x-x- x-x-", PHAT: "---- x--- ---- x---"})
G(20, 8, "GM Ballad", 70, 0, {KICK: "X--- ---- X-x- ----", STICK: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(5): "X--- ---- ---- ---- ---- ---- ---- ----"})
G(20, 9, "GM Latin Rock", 108, 0, {KICK: "X--- ---x X--- ---x", SNARE: "---- X--- ---- X---", B(4): "x-x- x-xx -xx- x-x-", B(11): "---- ---x ---- --x-", B(10): "--x- ---- --x- ----", CHAT: "x-x- x-x- x-x- x-x-"})
G(20, 10, "GM Fill", 100, 0, {KICK: "X--- ---- X--- ----", SNARE: "x-x- xx-- ---- ----", HTOM: "---- --xx ---- ----", MTOM: "---- ---- xx-- ----", LTOM: "---- ---- --xx ----", LTOM2: "---- ---- ---- x-X-", CRASH: "---- ---- ---- ---X"})
# 21 Jazz (3 Brush Slap, 4 Brush Swish, 8 Foot Hat; bank B: 0 Ride Sizzle, 1 Ride Bell, 2 Brush Tap, 3 Brush Swirl, 4 Snare Ghost,
# 5 Rim Shot, 6 Splash, 7 Crash Dark, 8 Kick Feather, 9 Mallet Tom, 10 Hat Half Open, 11 Finger Snap, 12 Shaker, 13 Cowbell)
G(21, 0, "Jazz Swing", 140, T, {RIDE: "o--- X--x o--- X--x", PHAT: "---- x--- ---- x---", B(8): "o--- o--- o--- o---", B(4): "---- ---. ---- ---- ---- ---- ---. ---- ---- ---- ---. ---- ---x ---- ---- ----"})
# 1.0.10 (Eetu: the brushes were not authentic; research real playing): the brush grooves as a jazz drummer plays them, from the
# methods of Ed Thigpen, Clayton Cameron and the early brush players. Bank C holds the strokes: C0 Tap, C1 Accent, C2 Slap, C3 Flick,
# C4 Swish Short, C5 Swish Long, C6 Stir, C7 Zip, C8 Roll, C9 Rim, C10 Hi Tom, C11 Floor Tom, C12 Hat, C13 Ride, C14 Ride Swish, C15 Crash.
# A sweep row is LEGATO: each sweep lasts until the next. Medium swing: the left hand stirs round the head, pressing into two and
# four; the right taps the ride rhythm (1, 2, a, 3, 4, a) with the accent on two and four; the foot closes the hat on two and four and
# feathers the bass drum. Four bars, with a zip into bar 3, a dropped bomb in bar 3 and a slap and a short roll to turn the phrase.
# 1.0.11 (Eetu's brief, after real players' brush time): the left hand sweeps without stopping, a stroke every swung eighth at
# velocity 40-70 (digits 4 to 6), each held into the next and wandering 10-15 ms (see rowfeel()); the right hand taps sparsely,
# on two and four and a few of the "ands", at 80-110 (7 to 9). Bars 1 and 2 stay quiet, bar 3 swells by some 20, bar 4 turns the
# phrase with a slap on four. In the medium and fast ones the brushes drop onto the high and the floor tom to close bar 2.
G(21, 1, "Jazz Brushes", 120, T, {
    LEGATO(C(4)): ph("4--4 4--4 4--4 4--4", "4--4 4--4 4--4 4--4", "4--4 5--5 5--6 6--6", "5--5 5--4 5--4 5--4"),
    C(1): ph("---- 7--- ---- 7---", "---- 7--- ---- ----", "---- 8--- ---- 9---", "---- 8--- ---- ----"),
    C(0): ph("---- ---7 ---- ----", "---- ---7 ---- ----", "---7 ---7 ---8 ---8", "---- ---7 ---- ----"),
    C(10): ph("---- ---- ---- ----", "---- ---- ---- 6---", "---- ---- ---- ----", "---- ---- ---- ----"),
    C(11): ph("---- ---- ---- ----", "---- ---- ---- ---7", "---- ---- ---- ----", "---- ---- ---- ----"),
    C(2): ph("---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- X---"),
    PHAT: "---- 6--- ---- 6---", B(8): "2--- 2--- 2--- 2---", KICK: ph("---- ---- ---- ----", "---- ---- ---- ----", "---- ---6 ---- ----", "---- ---- ---- ----")})
# Ballad: the long swish every eighth, the taps soft on two and four, a breath of the ride under the first beat, a softer slap
G(21, 2, "Jazz Ballad Brushes", 64, T, {
    LEGATO(C(5)): ph("4--4 4--4 4--4 4--4", "4--4 4--4 4--4 4--4", "4--4 5--5 5--5 6--6", "5--4 5--4 5--4 5--4"),
    C(0): ph("---- 7--- ---- 7---", "---- 7--- ---7 7---", "---- 8--- ---8 8---", "---- 7--- ---- ----"),
    C(2): ph("---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- 8---"),
    C(14): ph("4--- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- ----"),
    PHAT: "---- 5--- ---- 5---", B(8): ph("2--- ---- 2--- ----", "2--- ---- 2--- ----", "2--- ---- 2--- ----", "2--- ---- ---- ----")})
G(21, 3, "Jazz Up Tempo", 220, T, {RIDE: "x--- x--x x--- x--x", PHAT: "---- x--- ---- x---", B(4): "---- ---- ---x ---- ---- ---. ---- ---- ---- ---- ---- ---x ---x ---- ---- ----", KICK: "---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---x ----"})
G(21, 4, "Jazz Bossa", 132, 0, {STICK: "x--x --x- --x- ---- --x- -x-- x--- ----", KICK: "X--x X--x X--x X--x", RIDE: "x-x- x-x- x-x- x-x-", PHAT: "---- x--- ---- x---"})
G(21, 5, "Jazz Waltz", 150, T, {RIDE: "X--- x--x x--- " * 4, PHAT: "---- x--- x--- " * 4, B(8): "o--- ---- ---- " * 4, B(4): "---- ---- ---- ---- ---- ---x ---- ---- ---- ---- ---x ----"})
G(21, 6, "Jazz Blues Shuffle", 112, T, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", RIDE: "x--x x--x x--x x--x", PHAT: "---- x--- ---- x---"})
G(21, 7, "Jazz Latin", 180, 0, {RIDE: "x-xx x-xx x-xx x-xx", STICK: "---x --x- ---- x--- --x- --x- ---x ----", KICK: "X--x X--x X--x X--x", PHAT: "---- x--- ---- x---"})
G(21, 8, "Jazz Fill", 140, T, {SNARE: "x--x x--x x--x X---", HTOM: "---- ---- ---- ---x", MTOM: "---- ---- ---- ----", LTOM2: "---- ---- ---- ----", PHAT: "---- x--- ---- x---", B(7): "---- ---- ---- ----", KICK: "---- ---- ---- ---x"})
# 22 Metal (bank B: 0 Kick 2, 1 Kick Tight, 2 China, 3 Crash 2, 4 Splash, 5 Stack, 6 Crash Choked, 7 Ride Bell, 8 Snare Ghost,
# 9 Snare Crack, 10 Floor Tom, 11 Floor Tom Lo, 12 Hat Half Open, 13 Cowbell). Double bass alternates Kick and Kick 2, as two feet do.
# 1.0.7 (Eetu: less Crash 2 and China): they mark a bar now, the hats keep the time
G(22, 0, "Metal Double Bass", 170, 0, {KICK: "X-x- x-x- x-x- x-x-", B(0): "-x-x -x-x -x-x -x-x", SNARE: "---- X--- ---- X---", RIDE: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 1, "Metal Thrash", 200, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", CRASH: "X--- ---- ---- ----", B(12): "--x- x-x- x-x- x-x-"})
G(22, 2, "Metal Groove", 110, 0, {KICK: "X--x --X- X-x- ---- X--- --xx -X-- ----", SNARE: "---- X--- ---- X---", B(12): "x-x- x-x- x-x- x-x-", B(2): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(22, 3, "Metal Blast Beat", 190, 0, {KICK: "x-x- x-x- x-x- x-x-", SNARE: "-x-x -x-x -x-x -x-x", RIDE: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ----"})
G(22, 4, "Metal Breakdown", 90, 0, {KICK: "X--- --X- -X-- ---- X-X- --X- ---- ----", OHAT: "x--- x--- x--- x---", B(2): "X--- ---- ---- ---- ---- ---- ---- ----", SNARE: "---- ---- X--- ----"})
G(22, 5, "Metal Gallop", 150, 0, {KICK: "X-xx X-xx X-xx X-xx", SNARE: "---- X--- ---- X---", B(12): "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 6, "Metal Djent", 120, 0, {KICK: "X--X --X- -X-- X--- X-X- --X- ---X ----", SNARE: "---- ---- X--- ----", B(12): "x-x- x-x- x-x- x-x-", B(2): "X--- ---- ---- ---- ---- ---- ---- ----", B(5): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(22, 7, "Metal D-Beat", 160, 0, {KICK: "X--- --X- X--- --X-", SNARE: "---- X--- ---- X---", OHAT: "x-x- x-x- x-x- x-x-", B(3): "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 8, "Metal Fill", 170, 0, {KICK: "x-x- x-x- x-x- x-x-", B(0): "-x-x -x-x -x-x -x-x", SNARE: "xxxx ---- ---- ----", HTOM: "---- xx-- ---- ----", MTOM: "---- --xx ---- ----", B(10): "---- ---- xxxx ----", B(11): "---- ---- ---- xx--", B(2): "---- ---- ---- ---X"})

# ---------------------------------------------------------------- more grooves (1.0.2)
# Eetu: more grooves for every kit. New places after the old ones, so no number moves; each gets its family of variations below.
# 0 House
G(0, 5, "House Garage", 130, .22, {KICK: "X--- ---- --X- ---- X--- ---x ---- ----", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", OHAT: "--o- ---- --o- ----", B(0): "..o. ..o. ..o. ..o.", B(7): "---- ---- ---x ----"})
G(0, 6, "House Disco", 122, .08, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", B(1): "x.x. x.x. x.x. x.x.", B(3): "---- ---- --x- -x-- ---- ---x --x- ----"})
G(0, 7, "House Afro", 122, .12, {KICK: "X--- x--- X--- x---", B(2): "--x- -x-- --x- ---x", B(3): "x--- ---x -x-- --x-", B(4): "---- ---- x--- ----", B(9): "x--x --x- --x- x---", B(0): "x.x. x.x. x.x. x.x.", STICK: "---- x--- ---- x---"})
G(0, 8, "House Minimal", 124, .06, {KICK: "X--- X--- X--- X---", STICK: "---- --x- ---- ---x", CHAT: "--x- --x- --x- --x-", B(0): ".-.- .-.- .-.- .-.-", B(7): "---- x--- ---- x---", B(14): "---- ---- ---- ----"})
G(0, 9, "House Piano", 124, .1, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", B(6): "---- x--- ---- x---", OHAT: "--x- --x- --x- --x-", CHAT: "x.x. x.x. x.x. x.xx", B(1): "---- x--- ---- x---"})
G(0, 10, "House Soulful", 120, .16, {KICK: "X--- x--- X--- x---", CLAP: "---- x--- ---- x---", CHAT: "x-.- x-.- x-.- x-.x", OHAT: "--o- --o- --o- --o-", B(1): "o.o. o.o. o.o. o.o.", B(5): "---- ---- ---- --x- ---- ---- ---- ----"})
G(0, 11, "House Build", 124, .1, {KICK: "X--- X--- X--- X--- X--- X--- X-X- X-X-", CLAP: "---- x--- ---- x--- ---- x--- x-x- xxxx", CHAT: "x-x- x-x- x-x- x-x- xxxx xxxx xxxx xxxx", B(0): "..o. ..o. ..o. ..o."})
# 1 Techno
G(1, 5, "Techno Rolling", 132, 0, {KICK: "X--- X--- X--- X---", B(0): "--.. --.. --.. --..", OHAT: "--x- --x- --x- --x-", CHAT: "x-xx x-xx x-xx x-xx", B(8): "---- x--- ---- ----"})
G(1, 6, "Techno Industrial", 136, 0, {KICK: "X--- X--- X--- X---", B(3): "---- x--- ---x x---", B(2): "--x- ---- --x- --x-", CHAT: "xxxx xxxx xxxx xxxx", CLAP: "---- X--- ---- X---", B(12): "-x-- ---x ---- -x--"})
G(1, 7, "Techno Dub", 124, 0, {KICK: "X--- X--- X--- X---", B(10): "---- --x- ---- ---- ---- ---- ---x ----", B(11): "x.x. x.x. x.x. x.x.", B(4): "..o. ..o. ..o. ..o.", B(8): "---- ---- ---- x---"})
G(1, 8, "Techno Acid", 130, 0, {KICK: "X--- X--- X--- X---", CHAT: "x-x- x-xx x-x- x-x-", OHAT: "--x- --x- --x- --x-", CLAP: "---- x--- ---- x---", B(7): "---x ---- -x-- --x-", B(6): "---- ---- ---- ---- ---- ---- ---- -x--"})
G(1, 9, "Techno Peak", 138, 0, {KICK: "X--- X--- X--- X---", B(1): "X--- X--- X--- X---", RIDE: "x.x. x.x. x.x. x.x.", OHAT: "--x- --x- --x- --x-", CLAP: "---- X--- ---- X---", B(9): "xxxx xxxx xxxx xxxx"})
G(1, 10, "Techno Hard Groove", 140, 0, {KICK: "X--- X--- X--- X---", CHAT: "xxxx xxxx xxxx xxxx", B(12): "--x- -x-- --x- x--x", B(3): "---x ---- -x-- ----", CLAP: "---- x--- ---- x---", B(4): "x.x. x.x. x.x. x.x."})
G(1, 11, "Techno Stripped", 128, 0, {KICK: "X--- X--- X--- X---", CHAT: "--x- --x- --x- --x-", B(10): "---- ---- ---x ----", B(5): "---- ---- ---- ---- ---- ---- ---- --x-"})
# 2 Trance
G(2, 5, "Trance Psy", 142, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "-x-x -x-x -x-x -x-x", CLAP: "---- x--- ---- x---", B(11): "---- ---- ---- ---x"})
G(2, 6, "Trance Tech", 136, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x.x. x.x. x.x. x.x.", CLAP: "---- x--- ---- x---", B(12): "---x ---- --x- ---- -x-- ---x ---- --x-", B(13): "---- ---- ---- -x--"})
G(2, 7, "Trance Anthem", 138, 0, {KICK: "X--- X--- X--- X---", B(0): "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", RIDE: "x-x- x-x- x-x- x-x-", B(5): "x.x. x.x. x.x. x.x.", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(2, 8, "Trance Build", 138, 0, {KICK: "X--- X--- X--- X--- X--- X--- X-X- XXXX", B(1): "x--- x--- x--- x--- x-x- x-x- xxxx XXXX", OHAT: "--x- --x- --x- --x-"})
G(2, 9, "Trance Offbeat", 134, 0, {KICK: "X--- X--- X--- X---", OHAT: "--X- --X- --X- --X-", CLAP: "---- x--- ---- x---", B(2): "..o. ..o. ..o. ..o.", B(14): "---- ---- ---- ----"})
G(2, 10, "Trance Classic", 136, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x-xx x-xx x-xx x-xx", SNARE: "---- x--- ---- x---", B(9): "---- ---- ---- ---- ---- ---- ---x ----"})
G(2, 11, "Trance Half Break", 138, 0, {KICK: "X--- ---- ---- ---- ---- ---- ---- ----", B(0): "---- ---- X--- ----", OHAT: "--o- --o- --o- --o-", B(2): ".... .... .... ...."})
# 3 Drum and Bass
G(3, 5, "DnB Jump Up", 174, 0, {KICK: "X--- ---- --X- ---- X-X- ---- ---- ----", SNARE: "---- X--- ---- X---", B(13): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(10): "---- ---- ---- ---x ---- ---- ---- ----"})
G(3, 6, "DnB Neuro", 174, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- -X--", SNARE: "---- X--- ---- X---", B(1): "---- ---- ---x ---- ---- ---- ---- ---x", CHAT: "x-xx x-x- x-xx x-x-", B(11): "---- ---- ---- ---- ---- --x- ---- ----"})
G(3, 7, "DnB Minimal", 172, 0, {KICK: "X--- ---- --X- ----", SNARE: "---- X--- ---- X---", B(6): "x.x. x.x. x.x. x.x.", B(0): "---- ---- ---. ----"})
G(3, 8, "DnB Steppy", 174, 0, {KICK: "X--- ---- ---- --X- ---- --X- ---- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(4): "..o. ..o. ..o. ..o.", B(0): "---- ---. ---- ---- -.-- ---- ---. ----"})
G(3, 9, "DnB Dancefloor", 175, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- ----", SNARE: "---- X--- ---- X---", B(13): "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", B(8): "x.x. x.x. x.x. x.x."})
G(3, 10, "DnB Deep", 170, 0, {B(2): "X--- ---- --X- ---- X--- ---- ---- ----", SNARE: "---- X--- ---- X---", RIDE: "x-x- x-x- x-x- x-x-", B(0): "---. ---- -.-. ---- ---. ---- -.-- --.-"})
G(3, 11, "DnB Halftime Heavy", 172, 0, {KICK: "X--- ---- ---- -X-- ---- ---- X--- ----", B(7): "---- ---- X--- ---- ---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-x-", B(6): "---. ---. ---. ---."})
# 4 Jungle
G(4, 5, "Jungle Think", 168, 0, {KICK: "X--- ---- X--- ---- --X- ---- ---- ----", SNARE: "---- X-.- --.- X--. ---- X-.- -X-. X--.", B(9): "x.x. x.x. x.x. x.x.", B(10): "---- x--- ---- x---"})
G(4, 6, "Jungle Rollers", 170, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- ----", SNARE: "---- X--. -.-- X--- ---- X--. -.-- X-.-", CHAT: "x-x- x-x- x-x- x---", OHAT: "---- ---- ---- --x-"})
G(4, 7, "Jungle Dub", 160, 0, {B(0): "X--- ---- ---- ---- --X- ---- ---- ----", SNARE: "---- X--- ---- X--.", B(4): "---- ---- --x- ---- ---- ---x ---- ----", CHAT: "x.x. x.x. x.x. x.x.", B(13): "---- ---- ---- ----"})
G(4, 8, "Jungle Choppage", 172, 0, {KICK: "X-X- ---- --X- -X-- X--- ---- -X-- ----", SNARE: "---- X--. -X-. ---X --.- X--. ---- X.XX", B(2): "-.-- ---. ---- ---- -.-- ---- -.-. ----", CHAT: "x-x- x-x- x-x- x-x- x-x- x-x- x-x- x---", OHAT: "---- ---- ---- ---- ---- ---- ---- --x-"})
G(4, 9, "Jungle Hardstep", 165, 0, {KICK: "X--- ---- --X- ---- X--- ---- ---- ----", B(1): "---- X--- ---- X---", CHAT: "x--- x--- x--- x---", OHAT: "--x- --x- --x- --x-", B(6): "---- ---- ---- ---- ---- ---x ---- ----"})
G(4, 10, "Jungle Ragga Skank", 166, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- ----", SNARE: "---- X--- ---- X---", B(5): "--x- --x- --x- --x-", B(9): "..o. ..o. ..o. ..o.", B(7): "---- ---- ---- ---- ---- ---- ---- ---x"})
G(4, 11, "Jungle Atmos", 162, 0, {KICK: "X--- ---- --X- ---- ---- ---- --X- ----", SNARE: "---- X--. ---- X--- ---- X--- -.-- X---", B(3): "x--x --x- x--x --x-", B(10): "..x. ..x. ..x. ..x."})
# 5 Hip-Hop
G(5, 5, "Hip-Hop Jazzy", 88, .26, {KICK: "X--- ---- --X- ---- X--- ---x --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x. x-x. x-x. x-x.", B(4): "-.-. -.-. -.-. -.-.", B(2): "---- ---- ---. ---- ---- ---- ---- --.-"})
G(5, 6, "Hip-Hop West Coast", 94, .1, {KICK: "X--- ---- X-x- ---- X--- ---- X--- -x--", CLAP: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(14): "---- ---- ---- ----", OHAT: "---- ---- ---- --x-"})
G(5, 7, "Hip-Hop East Coast", 92, .2, {KICK: "X--x ---- --X- ---- X--- --x- ---- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(10): "---- ---- ---- ---- ---- ---- ---x -x--", B(4): "..o. ..o. ..o. ..o."})
G(5, 8, "Hip-Hop Soul", 86, .22, {KICK: "X--- ---- --X- -x-- X--- ---- --X- ----", SNARE: "---- X--- ---- X--.", B(5): "---- x--- ---- x---", CHAT: "x.x. x.x. x.x. x.x.", B(6): "---x ---- ---- --x-"})
G(5, 9, "Hip-Hop Grimy", 90, .16, {B(1): "X--- ---- -X-- ---- X--- --X- ---- ----", B(2): "---- X--- ---- X---", CHAT: "x--x x--x x--x x--x", B(11): "---- ---- ---- ---- ---- ---- ---- -x--", B(12): "--x- ---- --x- ----"})
G(5, 10, "Hip-Hop Trunk Rattle", 96, .12, {B(0): "X--- ---- ---X ---- X--- ---- --X- -X--", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-xx", B(8): "x--- ---- x--- ----", OHAT: "---- ---- ---- --o-"})
G(5, 11, "Hip-Hop Sparse", 84, .2, {KICK: "X--- ---- ---- ---- X--- ---- --X- ----", SNARE: "---- X--- ---- X---", B(4): "x.x. x.x. x.x. x.x.", B(3): "---- ---- ---- ---x"})
# 6 Trap
G(6, 5, "Trap Triplet Hats", 140, 0, {B(0): "X--- ---- --X- ---- X--- ---- ---- ----", SNARE: "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-x- x-x- x-x- x-x- x-x-", B(3): "---- ---- ---- xxxx ---- ---- ---- ---- ---- ---- xxxx ---- ---- ---- ---- xxxx", OHAT: "---- ---- ---- ---- ---- ---- ---- --o-"})
G(6, 6, "Trap Melodic", 136, 0, {B(0): "X--- ---- ---- ---- X-X- ---- ---- ----", CLAP: "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-x-", B(9): "---- ---- ---- ---- ---- ---- ---x ----", B(6): "---- ---- ---- ---- ---- ---- --x- ----"})
G(6, 7, "Trap Hard", 150, 0, {B(1): "X--- ---- X--- ---- X--- ---X ---- ----", SNARE: "---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- ---- ---- ---- ---- ooxX", B(13): "---- ---- X--- ----", CHAT: "xxxx xxxx xxxx xxxx", B(3): "---- ---- ---- ---- ---- ---- XXXX ----"})
G(6, 8, "Trap Lazy", 130, 0, {B(0): "X--- ---- ---- ---- ---- ---- X--- ----", SNARE: "---- ---- X--- ----", B(4): "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-"})
G(6, 9, "Trap UK Drill", 142, 0, {B(0): "X--- ---- ---- X--- ---- --X- ---- ----", SNARE: "---- ---- X--- ---- ---- ---- ---X ----", ROLL(SNARE): "---- ---- ---- ---- ---- ---- ---- -oxX", CHAT: "x--x --x- -x-- x-x- x--x --x- -x-x --x-", B(7): "---- --x- ---- ----"})
G(6, 10, "Trap Rage", 155, 0, {B(1): "X--- --X- ---- X--- X--- --X- ---- ----", CLAP: "---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- --oo xxXX", CHAT: "xxxx xxxx xxxx xxxx", B(3): "---- ---- ---- xxxx", B(11): "---- ---- ---- ---- ---- ---- ---x ----"})
G(6, 11, "Trap Bounce Back", 144, 0, {B(2): "X--- --X- ---- --X- ---- X--- ---- ----", SNARE: "---- ---- X--- ----", CHAT: "x-x- x-xx x-x- x-x-", B(6): "---- ---- --x- ----", B(10): "..o. ..o. ..o. ..o."})
# 7 Synthwave
G(7, 5, "Synthwave Night Drive", 100, 0, {KICK: "X--- ---- X--- ----", B(0): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(7): "..o. ..o. ..o. ..o.", B(6): "---- ---- ---- ---- ---- ---- ---x ----"})
G(7, 6, "Synthwave Gated", 112, 0, {KICK: "X--- --x- X--- ----", B(0): "---- X--- ---- X---", B(4): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-"})
G(7, 7, "Synthwave Darksynth", 126, 0, {KICK: "X--- X--- X--- X---", B(9): "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", OHAT: "--x- --x- --x- --x-", B(8): "---- ---- ---- ---- ---- ---- ---- -x--"})
G(7, 8, "Synthwave Pop", 116, 0, {KICK: "X--- ---- X-x- ----", SNARE: "---- X--- ---- X---", B(4): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(5): "x.x. x.x. x.x. x.x."})
G(7, 9, "Synthwave Chase", 132, 0, {KICK: "X-x- X-x- X-x- X-x-", B(0): "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(3): "---- ---- ---- ---- ---- ---- ---- x-x-", B(13): "x--x --x- --x- x---"})
G(7, 10, "Synthwave Slow Jam", 84, 0, {KICK: "X--- ---- --x- ----", B(0): "---- X--- ---- X---", CHAT: "x--x x--x x--x x--x", B(5): "---- x--- ---- x---"})
G(7, 11, "Synthwave Big Toms", 118, 0, {KICK: "X--- ---- X--- ----", B(0): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(2): "---- ---- ---- ---- ---- ---- x-x- ----", B(1): "---- ---- ---- ---- ---- ---- ---- x-x-"})
# 8 Electro
G(8, 5, "Electro Bass", 130, 0, {KICK: "X--- ---X --X- ---- X--X ---- --X- ----", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(13): "X--- ---- ---- ---- ---- ---- ---- ----", B(12): "---x ---- ---- -x--"})
G(8, 6, "Electro Robot", 120, 0, {KICK: "X--- --X- --X- ----", B(11): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(12): "-x-- ---x -x-- -x-x", B(7): "---- ---- ---x ----"})
G(8, 7, "Electro Miami", 134, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- -X--", CLAP: "---- X--- ---- X---", CHAT: "x-xx x-xx x-xx x-xx", B(0): "---x --x- ---- x---", B(6): "---- ---- ---- ---- ---- ---- ---x ----"})
G(8, 8, "Electro Freestyle", 118, .06, {KICK: "X--- ---X --X- ---- X--- --X- --X- ----", SNARE: "---- X--- ---- X---", B(10): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(2): "--x- ---x ---- --x-", B(3): "---- --x- -x-- ----"})
G(8, 9, "Electro Pop", 124, 0, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(1): "x--x --x- --x- x---", B(0): "---- ---- ---- ---x"})
G(8, 10, "Electro Breakdance", 116, .08, {KICK: "X--- --X- ---X ---- X--- --X- ---- ----", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", B(4): ".x.x .x.x .x.x .x.x", B(5): "---- ---- ---- ---- ---- ---- ---- -x--"})
G(8, 11, "Electro Detroit", 128, 0, {KICK: "X--- ---- X--- ---X", CLAP: "---- X--- ---- X---", CHAT: "--x- --x- --x- --x-", B(0): "x--x --x- ---- x---", B(9): "---- ---- ---- ---- ---- ---- ---- x-x-"})
# 9 Breakbeat
G(9, 5, "Breakbeat Florida", 132, 0, {KICK: "X--- ---- --X- ---- X--- ---X --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(10): "..o. ..o. ..o. ..o."})
G(9, 6, "Breakbeat Funky Drummer", 100, .14, {KICK: "X--- --X- --X- ---- X--- --X- ---- ----", SNARE: "---- X--. -.-- X--. -.-- X--. -.-- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- --x- ----"})
G(9, 7, "Breakbeat Apache", 110, .1, {KICK: "X--- ---- X-X- ---- X--- ---- X--- ----", SNARE: "---- X--- ---- X---", B(7): "x--x --x- x--x --x-", B(8): "---- x--- ---- x-x-", CHAT: "x-x- x-x- x-x- x-x-"})
G(9, 8, "Breakbeat Think", 116, .1, {KICK: "X--- ---- --X- ---- --X- ---- ---- ----", SNARE: "---- X--. ---- X--. ---- X--. -.-- X---", CHAT: "xxxx xxxx xxxx xxxx", B(5): "---- x--- ---- x---"})
G(9, 9, "Breakbeat Trip Hop", 88, .18, {B(15): "", B(0): "X--- ---- --X- ---- X--- --x- ---- ----", B(1): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(9): "---- ---- ---x ----"})
G(9, 10, "Breakbeat Bouncy", 124, .08, {KICK: "X--x ---- --X- ---- X--- ---x --X- ----", SNARE: "---- X--- ---- X---", B(13): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(5): "--x- --x- --x- --x-"})
G(9, 11, "Breakbeat Rolling", 128, 0, {KICK: "X--- ---- --X- ---- X--- --X- ---- ----", SNARE: "---- X--- ---- X---", RIDE: "x-x- x-x- x-x- x-x-", B(2): "---. ---- -.-. ---- ---. ---- -.-- ---."})
# 10 Lo-fi Chill
G(10, 5, "Lo-fi Jazzhop", 82, .24, {KICK: "X--- ---- --X- ---- X--- ---- --X- -.--", B(1): "---- X--- ---- X---", B(11): "x-x. x-x. x-x. x-x.", B(2): "---- ---- ---. ---- ---- ---- ---- --.-"})
G(10, 6, "Lo-fi Sunday", 76, .22, {B(0): "X--- ---- -.X- ---- X--- ---- ---- ----", SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(3): "..o. ..o. ..o. ..o.", B(10): "---- ---- ---- ---- ---- ---- ---- x---"})
G(10, 7, "Lo-fi Tape", 86, .2, {KICK: "X--- ---x --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", B(4): "x--- ---- ---- ----", B(6): "---- ---- ---x ----"})
G(10, 8, "Lo-fi Snaps", 74, .24, {KICK: "X--- ---- --X- ----", B(8): "---- X--- ---- X---", B(3): "o.o. o.o. o.o. o.o.", B(5): "---- ---- ---- ---- x--- ---- --x- ----"})
G(10, 9, "Lo-fi Bedroom", 80, .2, {B(0): "X--- ---- --X- -x-- X--- ---- --X- ----", B(2): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(7): "---- --x- ---- ---x"})
G(10, 10, "Lo-fi Late Night", 70, .26, {B(12): "X--- ---- --X- ----", B(14): "---- ---- ---- ----", B(1): "---- X--- ---- X---", B(11): "x--x x--x x--x x--x", B(9): "---- ---- ---- ---x"})
G(10, 11, "Lo-fi Bossa", 84, .1, {KICK: "X--x X--x X--x X--x", B(2): "x--x --x- --x- ---- --x- -x-- x--- ----", CHAT: "x-x- x-x- x-x- x-x-", B(3): "..o. ..o. ..o. ..o."})
# 11 Pop Rock
G(11, 6, "Rock Anthem", 128, 0, {KICK: "X--- --x- X--- ----", SNARE: "---- X--- ---- X---", B(7): "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(11, 7, "Pop Ballad", 72, 0, {KICK: "X--- ---- X-x- ----", STICK: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(9): "..o. ..o. ..o. ..o."})
G(11, 8, "Rock Punk", 170, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", CHAT: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(11, 9, "Pop Funk", 108, .06, {KICK: "X--x --x- --X- -x--", SNARE: "---- X--. -.-- X--.", CHAT: "x.x. x.x. x.x. x.xo", B(8): "---- x--- ---- x---"})
G(11, 10, "Rock Indie", 124, 0, {KICK: "X--- X--- X--- X---", SNARE: "---- X--- ---- X---", OHAT: "x-x- x-x- x-x- x-x-", B(8): "---- X--- ---- X---"})
G(11, 11, "Rock Tom Groove", 110, 0, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", B(11): "x-x- x-x- x-x- x-x-", LTOM: "---- ---- ---- --x-"})
# 12 Latin
G(12, 4, "Latin Bolero", 80, 0, {5: "o-.. o-o- o-.. o-o-", 6: "---- --x- ---- --o-", 3: "---- ---- ---- x---", 0: "---- ---- x--- ----", 14: "x.x. x.x. x.x. x.x.", 12: "---- x--- ---- x---"})
G(12, 5, "Latin Cha Cha", 116, 0, {11: "x--- x--- x--- x---", 13: "x-xx x-xx x-xx x-xx", 0: "---- --x- x--- --xx", 1: "x--- x--- ---- ----", 7: "---- ---- ---- ---- ---- ---- ---- x-x-", 12: "x--x --x- --x- x---"})
G(12, 6, "Latin Bossa", 128, 0, {12: "x--x --x- --x- ---- --x- -x-- x--- ----", 24: "x.x. x.x. x.x. x.x.", 19: "X--x X--x X--x X--x", 15: "--x- --x- --x- --x-"})
# 1.0.9 (Eetu: more bongos, woods, cuicas high and low, caxixi, guiro): 23 Tamborim, 24 Egg Shaker, 26 Caxixi, 27 Guiro Long, 28 Cuica Mid, 29 Cuica Deep
G(12, 7, "Latin Bongo Martillo", 100, .05, {5: "x-o- x-o- x-o- x---", 6: "---- ---- ---- --x-", 12: "o--o --o- --o- o---", 0: "---- --x- x--- ----", 26: "x.o. x.o. x.o. x.o."})
G(12, 8, "Latin Cuica Samba", 104, 0, {18: "---- x--- ---- X---", 19: "x--- ---- x--- ----", 21: "---- ---- --x- x--- ---- ---- ---- ----", 28: "---- ---- ---- ---- ---- ---- --x- x---",
                                       29: "x--- --x- ---- ---- x--- --x- ---- ----", 24: "xoxx xoxx xoxx xoxx", 23: "o--o o-o- -o-o o-o-"})
G(12, 9, "Latin Guiro Son", 92, .05, {27: "x--- ---- x--- ----", 13: "---- x-x- ---- x-x-", 0: "---- --x- ---- --x-", 1: "---- x--- ---- x---", 25: "o--o --o- --o- o---"})
# 16 Orchestral
G(16, 3, "Orchestral Battle", 120, 0, {2: "X--- x--- X--- x-o-", 3: "---- ---- ---- ---- ---- ---- --o- x-X-", 0: "X--- ---- ---- ---- X--- ---- ---- ----", 4: "x... o..x x... o.xx", 6: "o--- ---- ---- ---- ---- ---- ---- ----", 23: "---- ---- ---- ---- ---- ---- ---- --ox"})
G(16, 4, "Orchestral Waltz", 90, 0, {0: "X--- ---- ---- " * 4, 4: "---- o--- o-.- " * 4, 10: "---- .--- ---- ---- ---- .--- " * 2, 2: "x--- ---- ---- ---- ---- --o- " * 2})
G(16, 5, "Orchestral Suspense", 70, 0, {2: "x--- ---- ---- ---- o--- ---- ---- --.-", 1: "---- ---- x--- ---- ---- ---- ---- ----", 15: "o--- .--- o--- .---", ROLL(5): "---- ---- ---- ---- ---- ---- ---- ..oo", 7: "---- ---- ---- ---- ---- ---- ---- .---"})
G(16, 6, "Orchestral Bolero", 76, T, {4: "x--. o--x x--. o-ox", 0: "X--- ---- ---- ----", 2: "---- ---- x--- ---- ---- ---- o--- ----", 16: "---- ---- ---- ---- ---- ---- ---- o-x-"})
# 17 Foley
G(17, 3, "Foley Office", 100, .08, {2: "X--- ---- X--- ----", 12: "---- X--- ---- X---", 24: "x.x. x.x. x.x. x.x.", 4: "---x ---- --x- ----", 14: "---- ---- ---- ---- ---- ---- ---x ----"})
G(17, 4, "Foley Street", 92, .1, {0: "X--- X--- X--- X---", 6: "--x- ---- --x- ----", 1: "---- ---- ---- x-x-", 9: "---- X--- ---- X---", 16: "---- ---- ---- ---- ---- ---- --x- ----"})
G(17, 5, "Foley Bar", 104, .12, {13: "X--- ---- --X- ----", 3: "---- x--- ---- x---", 4: "--x- --x- --x- -xx-", 11: "---- ---- ---- ---- ---- ---- ---- x---", 8: "---x ---- ---x ----"})
G(17, 6, "Foley Tick Tock", 120, 0, {12: "x--- x--- x--- x---", 20: "--x- --x- --x- --x-", 2: "X--- ---- ---- ---- ---- ---- ---- ----", 0: "---- ---- X--- ----"})
# 18 Metal and Bells
G(18, 3, "Bells Chime", 66, 0, {1: "X--- ---- ---- ---- ---- ---- ---- ----", 8: "---- ---- o--- ---- ---- ---- ---- ----", 5: "x--- ---- ---- --o- x--- ---- ---- ----", 12: ".--- .--- .--- .---", 22: "---- ---- ---- ---- ---- ---- x--- ----"})
G(18, 4, "Bells Steel Drum", 84, 0, {10: "x--o --x- x--o --x-", 6: "---- x--- ---- x---", 5: "X--- ---- X--- ----", 23: "..o. ..o. ..o. ..o."})
G(18, 5, "Bells Clockwork", 90, 0, {9: "x-o- x-o- x-o- x-o-", 15: "---- x--- ---- x---", 5: "X--- ---- ---- ---- X--- ---- ---- --x-", 12: "..o. ..o. ..o. ..o."})
G(18, 6, "Bells Pressure", 76, 0, {6: "x-o- x-o- x-o- x-o-", 5: "X--- ---- ---- ---- X--- ---- X--- ----", 18: "---- ---- ---- ---- ---- ---- ---- x---", 16: "---- ---- ---- ---- ---- ---- o--- ----", 2: "---- ---- o--- ----"})
# 19 Synthetic
G(19, 3, "Synthetic Electro", 128, 0, {11: "X--- ---X --X- ----", 13: "---- X--- ---- X---", 20: "x-x- x-x- x-x- x-x-", 1: "--x- ---- ---x ----", 9: "---x --x- ---- --x-"})
G(19, 4, "Synthetic Minimal", 122, 0, {19: "X--- X--- X--- X---", 14: "--x- --x- --x- --x-", 8: "---- ---- ---x ----", 4: "---- ---x ---- ----"})
G(19, 5, "Synthetic Broken", 134, 0, {11: "X--- --X- ---- -X-- --X- ---- X--- ----", 18: "---- X--- ---- X---", 20: "xx-x x-xx -x-x xx-x", 6: "---- ---- ---- ---- ---- ---- ---x ----", 3: "---x ---- ---- ----"})
G(19, 6, "Synthetic Chip", 150, 0, {9: "X--- x-X- --x- X---", 18: "---- X--- ---- X---", 14: "x-x- x-x- x-x- x-x-", 4: "---x ---x ---x --xx", 2: "---- ---- ---- ---- ---- ---- ---- -x--"})
# 20 GM Acoustic
G(20, 11, "GM Country Train", 150, 0, {KICK: "X--- ---- X--- ----", SNARE: ".x.x .X.x .x.x .X.x", PHAT: "---- x--- ---- x---"})
G(20, 12, "GM Reggae Rockers", 80, .16, {KICK: "X--- X--- X--- X---", STICK: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", OHAT: "---- ---- ---- --x-"})
G(20, 13, "GM Samba", 100, 0, {KICK: "X--x X--x X--x X--x", STICK: "x--x --x- --x- -x-- x--x --x- -x-- x-x-", CHAT: "x.x. x.x. x.x. x.x.", B(2): "---- x--- ---- x---"})
G(20, 14, "GM Half Time Shuffle", 84, T, {KICK: "X--- ---x ---- ---- X--- ---- ---- ---x", SNARE: "---- ---- X--- ----", B(4): "---- ---- ---- ----", CHAT: "x--x x--x x--x x--x", B(7): "---- ---- ---- ----"})
# 21 Jazz
G(21, 9, "Jazz Two Feel", 120, T, {RIDE: "x--- X--x x--- X--x", PHAT: "---- x--- ---- x---", KICK: "o--- ---- o--- ----"})
# 1.0.11 Up tempo (the brief's brush time at 180): short swishes every swung eighth, accents on two and four, taps on a few "ands"
G(21, 10, "Jazz Brushes Up", 180, T, {
    LEGATO(C(4)): ph("4--4 4--4 4--4 4--4", "4--4 4--4 4--4 4--4", "4--5 5--5 6--6 6--6", "5--4 5--4 5--4 5--4"),
    C(1): ph("---- 7--- ---- 7---", "---- 7--- ---- ----", "---- 8--- ---- 9---", "---- 8--- ---- ----"),
    C(0): ph("---7 ---- ---- ---7", "---- ---- ---7 ----", "---7 ---7 ---8 ---8", "---7 ---- ---- ----"),
    C(10): ph("---- ---- ---- ----", "---- ---- ---- 6---", "---- ---- ---- ----", "---- ---- ---- ----"),
    C(11): ph("---- ---- ---- ----", "---- ---- ---- ---7", "---- ---- ---- ----", "---- ---- ---- ----"),
    C(2): ph("---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- X---"),
    PHAT: "---- 6--- ---- 6---", B(8): "2--- 2--- 2--- 2---", KICK: ph("---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---6 ----", "---- ---- ---- ----")})
G(21, 11, "Jazz Funk", 100, .1, {KICK: "X--x --x- --X- -x--", SNARE: "---- X--. -.-- X--.", RIDE: "x-x- x-x- x-x- x-x-", B(4): "--.- ---- ---. ----", PHAT: "---- x--- ---- x---"})
G(21, 12, "Jazz Mambo", 190, 0, {B(13): "x-x- xx-x -xx- x-x-", STICK: "---x --x- ---- x---", KICK: "---- ---- ---x ----", RIDE: "x-x- x-x- x-x- x-x-"})
# 1.0.11 Cool ballad: a stick on the ride in the right hand, the left brush sweeping every eighth; the ride leaves for a slap on the last four
G(21, 13, "Jazz Cool Ballad", 60, T, {RIDE: ph("5--- 6--5 5--- 6--5", "5--- 6--5 5--- 6--5", "5--- 6--6 6--- 7--7", "6--- 6--5 6--- ----"), PHAT: "---- 5--- ---- 5---",
    LEGATO(C(5)): ph("4--4 4--4 4--4 4--4", "4--4 4--4 4--4 4--4", "4--4 5--5 5--5 6--6", "5--4 5--4 5--4 5--4"), C(2): ph("---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- ----", "---- ---- ---- 8---"),
    B(8): "2--- ---- ---- ----"})
# 22 Metal
G(22, 9, "Metal Power", 140, 0, {KICK: "X--- ---- X-X- ---- X--- --X- X--- ----", SNARE: "---- X--- ---- X---", CRASH: "x-x- x-x- x-x- x-x-"})
G(22, 10, "Metal Doom", 66, 0, {KICK: "X--- ---- ---- ---- X--- ---- X--- ----", SNARE: "---- ---- X--- ----", B(3): "X--- ---- ---- ----", RIDE: "x--- x--- x--- x---"})
G(22, 11, "Metal Skank", 180, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", B(7): "X--- X--- X--- X---"})
G(22, 12, "Metal Half Time", 140, 0, {KICK: "X-x- ---- X-x- ---- X--- --x- X--- ----", SNARE: "---- ---- X--- ----", B(12): "x--- x--- x--- x---", B(2): "---- ---- ---- ---- X--- ---- ---- ----", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 13, "Metal Tom Groove", 120, 0, {KICK: "X-x- X-x- X-x- X-x-", SNARE: "---- X--- ---- X---", B(10): "x-x- --x- x-x- --x-", HTOM: "---- ---- ---- -x--"})

# ---------------------------------------------------------------- grooves after famous drum parts (1.0.2)
# Eetu: mimic grooves from famous songs. Written from memory of well-known drum parts, in each kit's last free places;
# the names hint at the style and never use a song's or an artist's name.
# 0 House
G(0, 12, "House French Touch", 121, .06, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", CHAT: "xxox xxox xxox xxox", B(1): "---- x--- ---- x---"})
G(0, 13, "House Jack Track", 122, .12, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", SNARE: "---- ---- ---- ---- ---- ---- --.. xxxx", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "--x- --x- --x- --x-", B(5): "x--x --x- --x- x---"})
G(0, 14, "House Organ Anthem", 120, .1, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", SNARE: "---- ---. ---- -.-.", B(0): "x.x. x.x. x.x. x.x."})
G(0, 15, "House Paradise Loft", 118, .14, {KICK: "X--- X--- X--- X---", CLAP: "---- x--- ---- x---", B(2): "--x- -x-- --x- ---x", B(3): "---- ---x ---- --x-", B(1): "x.x. x.x. x.x. x.x.", OHAT: "--o- --o- --o- --o-", B(5): "x--- --x- ---- x---"})
# 1 Techno
G(1, 12, "Techno Monday Machine", 130, 0, {KICK: "X--- X--- XXXX XXXX X--- X--- X--- X---", CLAP: "---- X--- ---- X---", CHAT: "--x- --x- --x- --x-", OHAT: "---- ---- ---- ---- ---- ---- ---- --x-"})
G(1, 13, "Techno Snare Storm", 128, 0, {KICK: "X--- X--- X--- X---", STICK: "x-xx x-xx xxxx x-xx x-xx xxxx x-xx xxxx", CHAT: "--x- --x- --x- --x-"})
G(1, 14, "Techno Motor City", 126, 0, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", OHAT: "--x- --x- --x- --x-", CHAT: "xxxx xxxx xxxx xxxx", B(11): "x--x --x- x--- --x-", B(12): "---- --x- ---- -x--"})
G(1, 15, "Techno Warehouse Loop", 134, 0, {KICK: "X--- X--- X--- X---", B(0): "--o- --o- --o- --o-", RIDE: "--x- --x- --x- --x-", CHAT: "x.xx x.xx x.xx x.xx", B(8): "---- X--- ---- ----", B(2): "---- ---- ---- --x-"})
# 2 Trance
G(2, 12, "Trance Desert Storm", 136, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CLAP: "---- X--- ---- X---", B(1): "---- ---- ---- ---- ---- ---- x-x- xxxx", CHAT: "x-xx x-xx x-xx x-xx"})
G(2, 13, "Trance Dream Piano", 137, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CLAP: "---- x--- ---- x---", B(2): "x.x. x.x. x.x. x.x.", RIDE: "x--- x--- x--- x---"})
G(2, 14, "Trance Ibiza Sunrise", 132, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", B(0): "---- X--- ---- X---", B(5): "..o. ..o. ..o. ..o.", B(12): "x--x --x- --x- x---"})
G(2, 15, "Trance Goa Moon", 145, 0, {KICK: "X--- X--- X--- X---", CHAT: "-xxx -xxx -xxx -xxx", OHAT: "--x- --x- --x- --x-", SNARE: "---- X--- ---- X---", B(11): "---- ---- ---x ----"})
# 3 Drum and Bass
G(3, 12, "DnB Inner Soul", 170, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- ----", SNARE: "---- X--- ---- X---", RIDE: "x-x- x-x- x-x- x-x-", B(0): "---. ---- -.-- ---. ---. ---- -.-. ----", B(8): "..x. ..x. ..x. ..x."})
G(3, 13, "DnB Brown Paper", 172, 0, {KICK: "X--- ---- --X- ---- X--- ---- --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(9): "---x ---- ---x --x-", B(4): "x.x. x.x. x.x. x.x."})
G(3, 14, "DnB Tramen", 174, 0, {KICK: "X-X- ---- --X- ---- X--- ---- -XX- ----", SNARE: "---- X--. -.-- X--. ---- X--. -X-- X-.-", RIDE: "x-x- x-x- x-x- x-x-", B(0): "--.- ---- ---. ----"})
G(3, 15, "DnB Valley Stepper", 174, 0, {KICK: "X--- ---- ---- ---- --X- ---- ---- ----", SNARE: "---- X--- ---- X---", B(6): "x-xx x-xx x-xx x-xx", B(2): "---- ---- --X- ---- ---- ---- --X- ----"})
# 4 Jungle
G(4, 12, "Jungle Soul Pride", 165, 0, {KICK: "X--- ---- X--- ---- --X- ---- ---- X---", SNARE: "---- X--. ---- X--. .--. X-.- -.-- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- --x- ----"})
G(4, 13, "Jungle Hot Pants", 164, 0, {KICK: "X--- ---- --X- -X-- ---- ---- --X- ----", SNARE: "---- X--. -.-- ---- -.-- X--. -.-- X---", B(9): "xxxx xxxx xxxx xxxx", B(10): "---- x--- ---- x---"})
G(4, 14, "Jungle Sound Clash", 168, 0, {B(0): "X--- ---- ---- X--- ---- --X- ---- ----", KICK: "X--- ---- --X- ----", SNARE: "---- X--. -X-. X--- ---- X-.- -X-- X-X-", RIDE: "x-x- x-x- x-x- x-x-", B(8): "---- ---- ---- ---- ---- ---- ---- ---x"})
G(4, 15, "Jungle Helicopter", 170, 0, {KICK: "X--- ---- --X- ---- X-X- ---- --X- ----", SNARE: "---- X--- ---- X--- ---- X--- --xx XXXX", CHAT: "x-x- x-x- x-x- x-x-", B(2): "-.-. ---. -.-- ---- -.-. ---. ---- ----"})
# 5 Hip-Hop
G(5, 12, "Hip-Hop President", 96, .1, {KICK: "X--- ---x X--- --x-", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- --x- ----"})
G(5, 13, "Hip-Hop Drunk Swing", 86, .2, {KICK: "X--- ---- -.X- ---x X--- ---- --X- -.--", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", B(3): "---- x--- ---- x---"})
G(5, 14, "Hip-Hop Queens Night", 94, .12, {KICK: "X--- ---x --x- ---- X--- --x- -x-- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(12): "---- ---- ---- --x-"})
G(5, 15, "Hip-Hop Substitution", 92, .08, {KICK: "X-X- ---- --X- ---- X--- --X- --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(5): "---- x--- ---- x---"})
# 6 Trap
G(6, 12, "Trap Atlanta Bando", 140, 0, {B(0): "X--- ---- ---- --X- ---- --X- ---- ----", SNARE: "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-xx x-x- xxxx x-x- x-x-", B(3): "---- ---- ---- ---- ---- ---- ---- --xx", OHAT: "---- ---- ---- ---- ---- ---- --o- ----"})
G(6, 13, "Trap Memphis Tape", 130, 0, {B(0): "X--- --X- ---- ---- X--- ---- --X- ----", B(13): "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x-x-", B(8): "---x ---- --x- ----", B(7): "---- --x- ---- ---x"})
G(6, 14, "Trap Chicago Drill", 138, 0, {B(0): "X--- ---- --X- ---- ---- X--- ---- ----", SNARE: "---- ---- X--- ---- ---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- ---- ---- ---- --ox xX--", CHAT: "x-x- -x-x x-x- -x-x", OHAT: "---- ---- ---- --o-"})
G(6, 15, "Trap Cloud Float", 126, 0, {B(0): "X--- ---- ---- ---- ---- --X- ---- ----", CLAP: "---- ---- X--- ----", B(4): "x-x- x-x- x-x- x-x-", B(8): "---x ---- ---- ---x ---- ---x ---- ----", B(5): "---- ---- ---- ---- ---- ---- ---- --x-"})
# 7 Synthwave
G(7, 12, "Synthwave Air Tonight", 96, 0, {KICK: "X--- ---- --X- ---- X--- --x- --X- ----", B(0): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(2): "---- ---- ---- ---- ---- ---- ---- ----", B(13): "---- ---x ---- ----"})
G(7, 13, "Synthwave Sweet Machine", 126, 0, {KICK: "X--- X--- X--- X---", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(4): "---- ---- ---- X---"})
G(7, 14, "Synthwave Sketch Pop", 168, 0, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(5): "x.x. x.x. x.x. x.x."})
G(7, 15, "Synthwave Purple Drum", 100, 0, {KICK: "X--- ---- --X- ---- X--- ---x --X- ----", B(0): "---- X--- ---- X---", B(4): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(6): "---- ---- ---- ---- ---- ---- ---x ----"})
# 8 Electro
G(8, 12, "Electro Number Count", 126, 0, {KICK: "X--- --X- --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(7): "--x- ---x ---- -x--", B(12): "x--- ---- x--- ----"})
G(8, 13, "Electro Clear Signal", 128, 0, {KICK: "X--- ---X --X- ---- X--- ---X --X- -X--", CLAP: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(0): "--x- ---x --x- ----", B(5): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(8, 14, "Electro Soul Sonic", 127, 0, {KICK: "X--- ---X --X- ---- X--- --X- ---- ----", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(0): "x-x- xx-x -x-x x-x-", CLAP: "---- X--- ---- X---"})
G(8, 15, "Electro Trans Rail", 118, 0, {KICK: "X--- ---- X-X- ----", B(11): "---- X--- ---- X---", B(4): "x-xx x-xx x-xx x-xx", B(6): "---- ---- ---- ---x"})
# 9 Breakbeat
G(9, 12, "Breakbeat Levee Stomp", 72, .06, {B(0): "X-X- ---x --XX ----", B(1): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-"})
G(9, 13, "Breakbeat Funky Sixteen", 101, .1, {KICK: "X-X- ---- --X- -X--", SNARE: "---- X--. -.-. X--.", CHAT: "xxxx xxxx xxxx xxxx", OHAT: "---- ---- ---- ----", B(3): "---- ---x ---- -x--"})
G(9, 14, "Breakbeat Skull Break", 96, .1, {KICK: "X--- ---x --X- ---- X--- ---- -XX- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(2): "---- ---. ---- ----"})
G(9, 15, "Breakbeat Chemical Block", 128, 0, {B(0): "X--- --X- ---X ---- X--- --X- --X- ----", B(1): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(6): "x--- x--- x--- x---", B(13): "---- X--- ---- X---"})
# 10 Lo-fi Chill
G(10, 12, "Lo-fi Detroit Lean", 84, .22, {KICK: "X--- ---- -.X- ---- X--- ---. --X- ---.", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", B(8): "---- x--- ---- x---"})
G(10, 13, "Lo-fi Feather Pop", 78, .2, {B(0): "X--- ---- X--- ----", B(2): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(9): "---- ---- ---- ---x"})
G(10, 14, "Lo-fi Cafe Loop", 90, .18, {KICK: "X--- ---x --X- ---- X--- ---- --X- -x--", B(1): "---- X--- ---- X---", B(11): "x-x- x-x- x-x- x-x-", B(6): "---- ---- ---x ---- ---- ---- ---- ----"})
G(10, 15, "Lo-fi Moon Tape", 68, .26, {B(12): "X--- ---- ---- ---- X--- ---- --X- ----", B(8): "---- X--- ---- X---", B(3): "o.o. o.o. o.o. o.o.", B(10): "---- ---- ---- ---- ---- ---x ---- ----"})
# 11 Pop Rock
G(11, 12, "Pop Moon Step", 117, 0, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-"})
G(11, 13, "Rock Stomp Stomp Clap", 81, 0, {B(13): "X-X- ---- X-X- ----", B(12): "---- X--- ---- X---"})
G(11, 14, "Rock Aero Funk", 108, 0, {KICK: "X--- ---x x-x- ---- X--- ---x x--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- ---- ---- ---- ---- --x-"})
G(11, 15, "Pop Wall Of Sound", 128, 0, {KICK: "X--- --X- X--- ----", SNARE: "---- ---- ---- X---", B(12): "---- ---- ---- X---", B(8): "x-x- x-x- x-x- x-x-", B(9): "x.x. x.x. x.x. x.x."})
# 20 GM Acoustic, 21 Jazz, 22 Metal
G(20, 15, "GM Clavinet Funk", 100, .12, {KICK: "X--- X--- X--- X---", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.xo x.x. x.xo", OHAT: "---- ---- ---- ---- ---- ---- ---- --x-"})
G(21, 14, "Jazz Jungle Toms", 190, T, {LTOM: "X--x x--x X--x x--x", KICK: "x--- x--- x--- x---", PHAT: "---- x--- ---- x---", LTOM2: "---- ---- ---- ---- ---- ---- X--- X---"})
G(21, 15, "Jazz Second Line", 104, .18, {SNARE: "x-.x x-x. .x-x x-x.", KICK: "X--- ---x --X- ----", PHAT: "---- x--- ---- x---", B(13): "---- ---- ---- ---- ---- ---- --x- ----"})
G(22, 14, "Metal Teen Riot", 116, 0, {KICK: "X-X- ---- -XX- ---- X-X- ---- -XX- --X-", SNARE: "---- X--- ---- X---", CRASH: "x-x- x-x- x-x- x-x-"})
G(22, 15, "Metal Battery Ram", 190, 0, {KICK: "X--- X--- X--- X---", B(0): "--x- --x- --x- --x-", SNARE: "--X- --X- --X- --X-", RIDE: "x-x- x-x- x-x- x-x-", B(2): "X--- ---- ---- ---- ---- ---- ---- ----"})

# ---------------------------------------------------------------- variations (1.0.1)
# Eetu: variations of the same groove, so a song's drum track can change from part to part. Every groove that is
# not a fill gets a family: Variation, Busy, Intro, Break, Fill, Crash in and (drum kits) Half time. A variation's
# number is 4096 + its groove's number * 8 + its place in the family; never renumber, only add.
LABELS = {1: "Variation", 2: "Busy", 3: "Intro", 4: "Break", 5: "Fill", 6: "Crash in", 7: "Half time"}
BACK, HATS_, TOMS = (SNARE, CLAP, SNARE2, STICK), (CHAT, PHAT, OHAT, RIDE), (HTOM, MTOM, LTOM, HTOM2, MTOM2, LTOM2)
FAMILY = {}  # number -> (family number, label)

def put(s, i, c): return s[:i] + c + s[i + 1:]
def hits(s): return sum(c in V for c in s)

SHAKERS = {12: {13, 14, 15, 24, 26, 27}, 13: {9, 20, 23}, 14: {4, 20, 28, 29}, 15: {22, 29}} # 1.0.9
# 1.0.9: the strokes of one drum (a roll row counts as its pad); where a variation puts two of them on one step, the louder stays
ONE_HAND = {13: [{0, 1, 2}, {24, 25, 26}, {7, 8}, {10, 11}, {15, 22}], 14: [{0, 1, 2, 3, 21}, {23, 24}, {7, 27}, {8, 26}],
            15: [{0, 1, 2, 3}, {4, 5, 6}, {10, 11}, {14, 28}, {12, 13}]}
def one_hand(kit, v, parts):
    v = dict(v)
    for g in ONE_HAND.get(kit, ()):
        ps = [p for p in v if p % 100 in g]
        for i in range(len(next(iter(v.values()))) if len(ps) > 1 else 0):
            on = [p for p in ps if v[p][i] in V]
            if len(on) < 2: continue
            keep = max(on, key=lambda p: (V[v[p][i]], p in parts and parts[p][i] in V))
            for p in on:
                if p != keep: v[p] = put(v[p], i, "-")
    return v
def variants(kit, name, bpm, swing, steps, parts):
    drum = kit < 12 or kit >= 20; bars = steps // 16
    busiest = max((p for p in parts if p != KICK), key=lambda p: hits(parts[p]), default=None)
    lead = max((p for p in parts if p != KICK and p % 100 not in SHAKERS.get(kit, ())), key=lambda p: hits(parts[p]), default=busiest)
    back = [p for p in BACK if p in parts] if drum else []
    hats = [p for p in HATS_ if p in parts] if drum else []
    out = {}
    brush = kit == 21 and any(p % 100 >= 32 for p in parts) # 1.0.10: a brush groove (the Jazz kit's bank C): its variations stay on brush strokes, no sticks or toms
    # 1 Variation: a pickup kick, a ghost on the backbeat, an open hat at the end of the last bar (brushes: a flick off the head)
    v = dict(parts)
    for b in range(bars):
        if KICK in v and b % 2 == 1 and v[KICK][b * 16 + 14] == "-" and v[KICK][b * 16 + 13] == "-": v[KICK] = put(v[KICK], b * 16 + 14, "o")
    if back and v[back[0]][steps - 1] == "-": v[back[0]] = put(v[back[0]], steps - 1, ".")
    if brush: v[C(3)] = put(v.get(C(3), "-" * steps), steps - 2, "x")
    elif drum:
        v[OHAT] = put(v.get(OHAT, "-" * steps), steps - 2, "x")
        if CHAT in v: v[CHAT] = put(v[CHAT], steps - 2, "-")
    elif busiest is not None:
        for b in range(1, bars, 2) if bars > 1 else [0]:
            for i in (3, 11):
                if v[busiest][b * 16 + i] == "-": v[busiest] = put(v[busiest], b * 16 + i, ".")
    out[1] = v
    # 2 Busy: sixteenth ghosts on the hats (or the busiest part), ghost notes on the backbeat
    v = dict(parts); target = hats[0] if hats else busiest
    if target is not None: v[target] = "".join("." if c == "-" and (swing >= 0 or i % 4 in (0, 3)) else c for i, c in enumerate(v[target])) # triplet swing: swung eighths, not sixteenths
    for p in back[:1]:
        for b in range(bars):
            for i in ((7, 10) if swing >= 0 else (7, 11)):
                if v[p][b * 16 + i] == "-": v[p] = put(v[p], b * 16 + i, ".")
    out[2] = v
    # 3 Intro: the kick and the hats only (percussion: the two busiest parts)
    if drum: v = {p: s for p, s in parts.items() if p == KICK or p in hats}
    else: v = {p: parts[p] for p in sorted(parts, key=lambda p: -hits(parts[p]))[:2]}
    if sum(hits(s) for s in v.values()) >= 4: out[3] = v
    # 4 Break: no kick and no backbeat
    v = {p: s for p, s in parts.items() if p != KICK and p not in back}
    if drum and not brush and RIDE not in v and CHAT not in v: v[CHAT] = "x-x-" * (steps // 4)
    if sum(hits(s) for s in v.values()) >= 4: out[4] = v
    # 5 Fill: the last half bar turns into a fill
    v = {p: s[:steps - 8] + "-" * 8 for p, s in parts.items()}
    if KICK in parts: v[KICK] = put(v[KICK], steps - 8, "o" if brush else "X")
    if brush: # accents on three and four, a short roll, a slap into the one; the left hand's sweep goes on under it
        for q, f in ((C(1), "x-o-x---"), (C(8), "------o-"), (C(2), "-------X")): v[q] = v.get(q, "-" * steps)[:steps - 8] + f
    elif drum:
        roll = {SNARE: "xo------" if True else "", HTOM: "--xx----", MTOM: "----xx--", LTOM: "------X-"}
        for p, s in roll.items(): v[p] = v.get(p, "-" * steps)[:steps - 8] + s
        v[SNARE] = put(v[SNARE], steps - 1, "X")
    elif lead is not None: v[lead] = v[lead][:steps - 8] + ("o.ox oxxX" if kit in (13, 14, 15) else "x.xx xxXX").replace(" ", "")
    out[5] = v
    # 6 Crash in: the groove with a crash and a full kick on its first beat
    if drum:
        cr = C(15) if brush else CRASH # brushes: the brush crash
        v = dict(parts); v[cr] = put(v.get(cr, "-" * steps), 0, "X")
        if KICK in v: v[KICK] = put(v[KICK], 0, "o" if brush else "X")
        for p in (CHAT, RIDE):
            if p in v: v[p] = put(v[p], 0, "-")
        out[6] = v
    # 7 Half time: the backbeat on the third beat only, the kick on one and the "and" of three
    if drum and bpm >= 110 and kit not in (3, 4, 21) and "Half" not in name and back:
        v = dict(parts); main = back[0]
        for p in back: v[p] = "-" * steps
        v[main] = ("-" * 8 + "X" + "-" * 7) * bars
        if KICK in v: v[KICK] = ("X" + "-" * 9 + "x" + "-" * 5) * bars
        out[7] = v
    return out

# ---------------------------------------------------------------- 1.0.11: percussion, shakers and toms remade
# Eetu's brief for 1.0.11, applied to every groove before its variations are made from it (so they follow):
# - shakers are played by two hands: a shake down (velocity 90-110, digit 8) and up (50-70, digit 5), alternating on the row's own
#   grid; a tambourine is hit on the backbeat and accents (from 89, its hit layer) and shaken in between (its shake layer, up to 88)
# - in the hand-drum kits (Latin, Afro, Middle Eastern, Indian) about 40 % of the drums' strokes are ghosts at 20-35 (digit 2),
#   filled in between the strokes of the lead drum, never two strokes of one drum at once
# - every percussion-kit groove is a four-bar phrase: bar 1 at 70 %, bar 2 at 85 % with an accent on four, bar 3 swelling to full,
#   bar 4 full; ghosts stay ghosts
# - percussion leans 8 ms ahead of the beat and wanders a few ms (rowfeel(), wherever a groove has feel); brush sweeps wander 12 ms
# - toms where they fit: a fill high, mid, low on the last beat of bars 2 and 4 (ending on the low tom, the root of the G major
#   chord the toms are tuned to) in the acoustic and breakbeat kits; the mid tom comping on the "and" of two in jazz; the low drum
#   playing one, the "and" of two and four under Latin grooves (the Latin kit's new Conga Bass)
import re as _re
def _kit_pads():
    src = open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "engine", "FactoryKits.h")).read()
    out = []
    for name, kind, body in _re.findall(r'\{"([^"]+)", (\d), "[^"]*", \{(.*?)\}\}', src, _re.S):
        pads = []
        for q in _re.findall(r'"([^"]*)"', body):
            f = q.split("|"); beads = any(_re.search(r"(^| )13=6( |$)", l) for l in f[3:])
            m = _re.search(r"(?:^s| )0=(\d+)", f[3]) if len(f) > 3 and f[3].startswith("s") else None
            pads.append((f[0], f[1] if len(f) > 1 else "", beads, int(m.group(1)) if m else 0))
        out.append((name, int(kind), pads))
    return out
KITPADS = _kit_pads()
PERC_WORDS = "Shaker Maracas Cabasa Caxixi Shekere Conga Bongo Cowbell Woodblock Wood Clave Guiro Agogo Timbale Tumba Quinto Tamborim Cuica Castanet Vibraslap Rice Matchbox Ghungroo Gourd".split()
def kind_of(kit, pad):
    pads = KITPADS[kit][2]; name, role, beads, model = pads[pad] if pad < len(pads) else ("", "", False, 0)
    if "Tambourine" in name: return "tamb"
    if beads or "Shaker" in name: return "shaker"
    if KITPADS[kit][1] == 1: return "anchor" if role == "kick" else "fx" if role in ("fx", "riser") else "perc"
    return "perc" if any(w in name for w in PERC_WORDS) else "kit"
def rowfeel(kit, pad, feel_):
    """(push ms, drift ms) for a row: percussion leans ahead and wanders, a brush's sweeps wander; nothing in a tight groove."""
    if feel_ <= 0: return 0, 0
    if kit == 21 and pad >= 200 and pad % 100 >= 32: return 0, 12
    if pad < 200 and kind_of(kit, pad % 100) in ("shaker", "tamb", "perc"): return -8, 4
    return 0, 0
def digit(v): return "X" if v >= .95 else str(max(1, min(9, int(v * 10 + .5))))
HAND_KITS = (12, 13, 14, 15)
ONE_HAND[12] = [{0, 1, 2, 32}] # 1.0.11: the conga's open, mute, slap and bass strokes are one drum
def _alternate(kit, swing, p, row):
    k = kind_of(kit, p % 100)
    if k not in ("shaker", "tamb") or p >= 100: return row
    at = [i for i, c in enumerate(row) if c in V]
    eighths = all(i % 2 == 0 for i in at)
    out = list(row)
    for i in at:
        c = row[i]; lvl = 2 if c == "X" else 0 if V[c] <= .35 else 1 # an accent, a stroke, a soft one
        down = (i % 4 == 0) if swing < 0 or eighths else (i % 2 == 0)
        if k == "tamb": out[i] = "9" if (i % 8 == 4 and lvl) or lvl == 2 else ("4", "6")[lvl] if down else ("3", "5")[lvl]
        else: out[i] = ("6", "8", "9")[lvl] if down else ("4", "5", "6")[lvl]
    return "".join(out)
def remake(g):
    num, kit, name, bpm, swing, steps, parts = g
    parts = dict(parts); kind = KITPADS[kit][1]; log = []
    special = any(w in name for w in ("Fill", "Roll", "Waltz"))
    # 1 a four-bar phrase (percussion kits)
    if kind == 1 and steps < 64 and 64 % steps == 0 and not special:
        parts = {p: r * (64 // steps) for p, r in parts.items()}; log.append("now four bars (was %d)" % (steps // 16)); steps = 64
    bars = steps // 16
    # 2 hands on the shakers and tambourines
    alt = {p: _alternate(kit, swing, p, r) for p, r in parts.items()}
    if alt != parts: log.append("shakers by hand, down and up" if any(kind_of(kit, p % 100) == "shaker" and alt[p] != parts[p] for p in parts) else "tambourine shaken and hit")
    if any(kind_of(kit, p % 100) == "tamb" and alt[p] != parts[p] for p in parts) and "tambourine shaken and hit" not in log: log.append("tambourine shaken and hit")
    parts = alt
    # 3 ghosts on the hand drums, written as digit 2
    if kit in HAND_KITS or kind == 1:
        for p in list(parts):
            if p < 200 and kind_of(kit, p % 100) in ("perc", "anchor"): parts[p] = "".join("2" if c == "." else c for c in parts[p])
    if kit in HAND_KITS and not special:
        drums = [p for p in parts if p < 100 and kind_of(kit, p) in ("perc", "anchor") and KITPADS[kit][2][p][3] in (4, 11)] # the hand drums (membranes)
        lead = max((p for p in drums if kind_of(kit, p) == "perc"), key=lambda p: hits(parts[p]), default=None)
        if lead is not None:
            group = next((g_ for g_ in ONE_HAND.get(kit, []) if lead in g_), {lead})
            def share(): n = sum(hits(parts[p]) for p in drums); return sum(c == "2" for p in drums for c in parts[p]) / max(1, n)
            before = share()
            near = lambda i: any(parts.get(q, "-" * steps)[(i + d) % steps] not in "-2" for q in group for d in (-1, 1))
            cand = [i for i in range(steps) if i % 4 and all(parts.get(q, "-" * steps)[i] == "-" and parts.get(q + 100, "-" * steps)[i] == "-" for q in group)]
            rnd = random.Random(num); per = [[i for i in cand if i // 16 == b] for b in range(bars)]
            for q in per: rnd.shuffle(q)
            cand = [q[k] for k in range(16) for q in per if k < len(q)] # spread over the bars, a different place each bar
            cand.sort(key=lambda i: (not near(i), i % 2 == 0)) # next to a stroke first, the "e" and "a" before the "and"
            for i in cand:
                if share() >= .4: break
                parts[lead] = put(parts[lead], i, "2")
            if share() > before + .02: log.append("ghost strokes %d %% (was %d %%)" % (round(share() * 100), round(before * 100)))
    # 4 the low drum under Latin grooves: one, the "and" of two, four
    if kit == 12 and not special and any(p in parts for p in (0, 1, 2, 3)):
        row = "-" * steps
        for b in range(bars):
            for i in (0, 6, 12):
                if all(parts.get(q, "-" * steps)[b * 16 + i] == "-" for q in (0, 1, 2)): row = put(row, b * 16 + i, "6")
        if hits(row): parts[32] = row; log.append("conga bass on one, the and of two, four")
    if kit in (20, 21) and not special and any(w in name for w in ("Latin", "Mambo", "Songo", "Afro")) and LTOM not in parts:
        parts[LTOM] = "".join("6" if i % 16 in (0, 6, 12) else "-" for i in range(steps)); log.append("low tom ostinato")
    # 5 toms: comping and fills
    brushg = any(p % 100 >= 32 for p in parts)
    if kit in (9, 11, 20, 21, 22) and steps >= 32 and not special and not brushg and "Toms" not in name:
        if kit == 21 and swing < 0:
            for b in range(0, bars, 2):
                if parts.get(MTOM, "-" * steps)[b * 16 + 7] == "-": parts[MTOM] = put(parts.get(MTOM, "-" * steps), b * 16 + 7, "6")
            log.append("mid tom comping on the and of two")
        for b in range(1, bars, 2):
            last = b == bars - 1; v1, v2 = ("6", "7") if not last else ("7", "X")
            fill = ((8, HTOM, v1), (11, HTOM, v1), (12, MTOM, v1), (15, LTOM, v2)) if swing < 0 else ((13, HTOM, v1), (14, MTOM, v1), (15, LTOM, v2))
            first = b * 16 + fill[0][0]
            for p in (CHAT, OHAT, RIDE, SNARE, SNARE2, STICK, CLAP, B(4) if kit in (21, 22) else -1, B(8) if kit == 22 else -1):
                if p in parts: parts[p] = parts[p][:first] + "".join("-" if c in V else c for c in parts[p][first:b * 16 + 16]) + parts[p][b * 16 + 16:]
            for i, p, v in fill: parts[p] = put(parts.get(p, "-" * steps), b * 16 + i, v)
        log.append("tom fill high, mid, low closing bar%s" % (" 2" if bars == 2 else "s 2 and 4"))
    # 6 the four-bar arc (percussion kits)
    if kind == 1 and steps == 64 and not special:
        def arc(i):
            b, j = divmod(i, 16)
            return (.7, .85 * (1.18 if j == 12 else 1), .85 + .15 * j / 15, 1)[b]
        parts = {p: "".join(c if c not in V or V[c] <= .35 else digit(V[c] * arc(i)) for i, c in enumerate(r)) for p, r in parts.items()}
        log.append("four-bar arc 70, 85 (accent on four), swell, full")
    parts = {p: r for p, r in parts.items() if hits(r)}
    for p, r in parts.items(): assert set(r) <= set(HITCHARS) and len(r) == steps, (name, p)
    assert sum(hits(r) * (2 if 100 <= p < 200 else 1) for p, r in parts.items()) <= 512, name
    CHANGES[num] = log
    return (num, kit, name, bpm, swing, steps, dict(sorted(parts.items())))
CHANGES = {}
GROOVES[:] = [remake(g) if g[0] < 4096 else g for g in GROOVES]

for g in list(GROOVES):
    num, kit, name, bpm, swing, steps, parts = g
    if num >= 4096 or "Fill" in name or "Roll" in name or steps % 16 or "Waltz" in name: continue
    FAMILY[num] = (num, "Main")
    for k, v in variants(kit, name, bpm, swing, steps, parts).items():
        if not v: continue
        n = 4096 + num * 8 + k; label = LABELS[k]
        full = name + " " + label
        if len(full) > 31: full = name[:31 - len(label) - 1].rstrip() + " " + label
        v = {p: s for p, s in one_hand(kit, v, parts).items() if hits(s)}
        assert all(len(s) == steps and set(s) <= set(HITCHARS) for s in v.values()), full
        assert all(OK_PAD(p) for p in v), full
        GROOVES.append((n, kit, full, bpm, swing, steps, dict(sorted(v.items()))))
        FAMILY[n] = (num, label)

# ---------------------------------------------------------------- feel (1.0.1)
# Eetu: more humanising for the groovy and shuffled grooves (start times, volume, length); techno and the other
# machine styles stay straight. 0 is a machine, 1 a loose player; the engine (Groove.h) turns it into small moves.
KIT_FEEL = [.25, 0, 0, .2, .45, .7, .1, 0, .1, .6, .8, .4, .6, .6, .5, .9, .3, .5, .3, 0, .4, .85, .2]
def feel(kit, name, swing):
    f = KIT_FEEL[kit]
    if f and (abs(swing) > .15 or any(w in name for w in ("Funk", "Shuffle", "Swing", "Laid Back", "Dusty", "Golden", "Bossa", "One Drop", "Ballad"))): f = min(1, f + .2)
    return round(f, 2)

# ---------------------------------------------------------------- more variations and feels (1.0.2)
# Eetu: five times the grooves, some with very little and some with a lot of timing and volume variance. Every family
# gets a second set: Tight (no variance), Loose (a lot), Ghost notes, Sparse, Open hats, Ride, Syncopated, Accents.
# Their numbers are 16384 + the groove's number * 16 + place; never renumber, only add.
LABELS2 = {0: "Tight", 1: "Loose", 2: "Ghost notes", 3: "Sparse", 4: "Open hats", 5: "Ride", 6: "Syncopated", 7: "Accents"}
FEEL = {}  # number -> feel, where it is not the kit's own
SOFTER = {"X": "X", "x": "o", "o": ".", ".": ".", **{str(d): str(max(2, d - 2)) if d > 3 else str(d) for d in range(1, 10)}} # 1.0.11: digits two steps softer, ghosts stay

def variants2(kit, name, bpm, swing, steps, parts):
    drum = kit < 12 or kit >= 20; bars = steps // 16; tri = swing < 0
    by = sorted((p for p in parts if p != KICK), key=lambda p: -hits(parts[p]))
    back = [p for p in BACK if p in parts] if drum else []
    hats = [p for p in HATS_ if p in parts] if drum else by[:1]
    out = {0: dict(parts), 1: dict(parts)}
    # 2 Ghost notes: quiet strokes around the backbeat (percussion: around the second busiest part)
    for t in [back[0]] if back else by[1:2] if drum else by[1:] + by[:1]: # 1.0.11: the next part along when this one has no room (the hand drums already carry 40 % ghosts)
        v = dict(parts)
        for b in range(bars):
            for i in ((3, 15) if tri else (2, 7, 9, 14)):
                if v[t][b * 16 + i] == "-" and (b + i) % 3 != 0: v[t] = put(v[t], b * 16 + i, ".")
        if v != parts: out[2] = v; break
    # 3 Sparse: the time-keeping part plays half as much
    v = dict(parts)
    for t in hats[:2]:
        n = 0; s = ""
        for i, c in enumerate(v[t]):
            if c in V: n += 1; s += c if (i % 4 == 0 or (n % 2 == 1 and hits(v[t]) <= steps // 4)) else "-"
            else: s += c
        if hits(s) >= bars * 2: v[t] = s
    if v == parts and not drum and by: # 1.0.9: a shaker off the beat ("-.x.") keeps its eighths instead, so the number stays in the menu
        s = "".join(c if i % 2 == 0 else "-" for i, c in enumerate(parts[by[0]]))
        if hits(s) >= bars * 2: v[by[0]] = s
    for t in by if v == parts and not drum else (): # 1.0.11: in a four-bar phrase the next part along plays every other stroke
        st = [i for i, c in enumerate(parts[t]) if c in V]; s = "".join("-" if i in st[1::2] and i % 4 else c for i, c in enumerate(parts[t]))
        if s != parts[t] and hits(s) >= bars * 2: v[t] = s; break
    if v != parts: out[3] = v
    # 4 Open hats: the off-beats open up
    if drum and CHAT in parts:
        v = dict(parts); o = v.get(OHAT, "-" * steps)
        for i in range(2, steps, 4):
            if o[i] == "-": o = put(o, i, "x")
            v[CHAT] = put(v[CHAT], i, "-")
        v[OHAT] = o
        if v != parts and hits(v[CHAT]): out[4] = v
    # 5 Ride: the hats' part moves to the ride, the foot keeps two and four
    if drum and CHAT in parts and RIDE not in parts:
        v = {p: s for p, s in parts.items() if p not in (CHAT, OHAT)}; v[RIDE] = parts[CHAT]
        v[PHAT] = "".join("x" if i % 8 == 4 else c for i, c in enumerate(v.get(PHAT, "-" * steps)))
        out[5] = v
    # 6 Syncopated: the low drum pushes ahead of the beat
    low = KICK if KICK in parts else (min(parts) if not drum else next((p for p in parts if hits(parts[p]) and p not in BACK + HATS_ + TOMS and p != CRASH), None))
    if low is not None:
        v = dict(parts); s = v[low]
        for b in range(bars):
            for i, c in ((3, "o"), (10, "x")) if not tri else ((3, "o"), (11, "x")):
                if s[b * 16 + i] in "-2" and (b % 2 == 1 or i == 10 or i == 11): s = put(s, b * 16 + i, c) # 1.0.11: a ghost stroke there becomes the push
            if b % 2 == 1 and s[b * 16 + 8] != "-" and hits(s[b * 16:b * 16 + 16]) > 3 and s[b * 16 + 4] == "-": s = put(s, b * 16 + 8, "-") # not on a four-to-the-floor kick
        v[low] = s
        if v == parts and not drum: # 1.0.9: where the lowest pad is a shaker that already plays there, the lowest drum pushes instead
            low = min((p for p in parts if p % 100 not in SHAKERS.get(kit, ()) and p < 100), default=None)
            if low is not None:
                s = v[low]
                for b in range(bars):
                    for i, c in ((3, "o"), (10, "x")):
                        if s[b * 16 + i] in "-2" and (b % 2 == 1 or i == 10): s = put(s, b * 16 + i, c)
                v = dict(parts); v[low] = s
        if v != parts: out[6] = v
    # 7 Accents: the time-keeping part leans on the beat, everything between it softer
    v = dict(parts)
    for t in hats[:1]:
        v[t] = "".join("X" if c in V and i % 4 == 0 else SOFTER.get(c, c) for i, c in enumerate(v[t]))
    if v != parts: out[7] = v
    return out

for g in list(GROOVES):
    num, kit, name, bpm, swing, steps, parts = g
    if num >= 4096 or "Fill" in name or "Roll" in name or steps % 16 or "Waltz" in name: continue
    base = feel(kit, name, swing)
    for k, v in variants2(kit, name, bpm, swing, steps, parts).items():
        if k == 0 and base == 0: continue # a machine groove is tight already
        n = 16384 + num * 16 + k; label = LABELS2[k]
        full = name + " " + label
        if len(full) > 31: full = name[:31 - len(label) - 1].rstrip() + " " + label
        v = {p: s for p, s in one_hand(kit, v, parts).items() if hits(s)}
        assert all(len(s) == steps and set(s) <= set(HITCHARS) for s in v.values()), full
        assert all(OK_PAD(p) for p in v), full
        GROOVES.append((n, kit, full, bpm, swing, steps, dict(sorted(v.items()))))
        FAMILY[n] = (num, label)
        if k == 0: FEEL[n] = 0
        if k == 1: FEEL[n] = round(min(1.6, max(1, base + .7)), 2)
# a few of the grooves after famous parts are known for how loose or how exact they are
for n, f in ((5 * 16 + 13, 1.5), (10 * 16 + 12, 1.4), (9 * 16 + 12, .9), (9 * 16 + 13, .9), (21 * 16 + 15, 1.1), (1 * 16 + 12, 0), (7 * 16 + 13, 0), (8 * 16 + 12, 0)): FEEL[n] = f

# 1.0.11: ghosts the variations added to percussion rows are 20-35 too
for n_, g in enumerate(GROOVES):
    num, kit, name, bpm, swing, steps, parts = g
    if num >= 4096:
        q = {p: ("".join("2" if c == "." else c for c in r) if p < 200 and kind_of(kit, p % 100) in ("perc", "anchor") and KITPADS[kit][1] == 1 else
                 "".join(("6" if i % 2 == 0 else "4") if c == "." else c for i, c in enumerate(r)) if p < 100 and kind_of(kit, p % 100) in ("shaker", "tamb") else r) for p, r in parts.items()}
        GROOVES[n_] = (num, kit, name, bpm, swing, steps, q)
def feel_of(num, kit, name, swing):
    fam, label = FAMILY.get(num, (-1, ""))
    return FEEL.get(num, FEEL.get(fam, feel(kit, name, swing)))
for g in GROOVES:
    num, kit, name, bpm, swing, steps, parts = g
    if num in CHANGES:
        if any(rowfeel(kit, p, feel_of(num, kit, name, swing))[0] for p in parts): CHANGES[num].append("percussion 8 ms ahead, drifting 4 ms")
        if any(rowfeel(kit, p, feel_of(num, kit, name, swing))[1] == 12 for p in parts): CHANGES[num].append("sweeps drifting 12 ms")

# ---------------------------------------------------------------- writing
def events(g): # (step, pad, velocity, length in sixteenths or 0 for a short hit, lean in ms)
    num, kit, name, bpm, swing, steps, parts = g
    ev = []; fl = feel_of(num, kit, name, swing)
    for p, s in parts.items():
        at = [i for i, c in enumerate(s) if c in V]; push, drift = rowfeel(kit, p, fl); rnd = random.Random(num * 1000 + p)
        for n, i in enumerate(at):
            ln = 0 if p < 200 else min(16, max(1, (at[n + 1] if n + 1 < len(at) else at[0] + steps) - i - .25))
            lean = push + drift * rnd.uniform(-1, 1) if push or drift else 0
            ev.append((i, p % 100, V[s[i]], ln, lean))
            if 100 <= p < 200: ev.append((i + .5, p % 100, V[s[i]] * .88, 0, lean))
    return sorted(ev)

def vlq(n):
    assert n >= 0, n # a negative time would never end the loop below
    out = [n & 127]; n >>= 7
    while n: out.insert(0, n & 127 | 128); n >>= 7
    return bytes(out)

def midi(g):
    num, kit, name, bpm, swing, steps, parts = g
    ppq, ev = 480, []
    for i, p, v, ln, lean in events(g):
        t = max(0, int(round((i + (swing if i % 2 and i == int(i) else 0)) * ppq / 4 + lean * ppq * bpm / 60000)))
        off = min(t + (int(round(ln * ppq / 4)) if ln else ppq // 10), steps * ppq // 4) # 1.0.10: a held (legato) note ends with the pattern at the latest
        ev.append((t, 1, bytes([0x99, 60 + p, max(1, int(round(v * 127)))]))); ev.append((off, 0, bytes([0x89, 60 + p, 0])))
    ev.sort(key=lambda e: (e[0], e[1]))
    tn = name.encode()
    trk = b"\x00\xff\x03" + vlq(len(tn)) + tn + b"\x00\xff\x51\x03" + struct.pack(">I", int(round(60000000 / bpm)))[1:] + b"\x00\xff\x58\x04\x04\x02\x18\x08"
    last = 0
    for t, _, b in ev: trk += vlq(t - last) + b; last = t
    trk += vlq(steps * ppq // 4 - last) + b"\xff\x2f\x00"
    return b"MThd" + struct.pack(">IHHH", 6, 0, 1, ppq) + b"MTrk" + struct.pack(">I", len(trk)) + trk

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    assert len({g[0] for g in GROOVES}) == len(GROOVES)
    rows = []
    def order(g):
        fam, label = FAMILY.get(g[0], (g[0], ""))
        return (g[1], fam if g[0] in FAMILY else 10000 + g[0], g[0])
    for g in sorted(GROOVES, key=order):
        num, kit, name, bpm, swing, steps, parts = g
        fam, label = FAMILY.get(num, (-1, ""))
        fl = feel_of(num, kit, name, swing)
        def head(p): push, drift = rowfeel(kit, p, fl); return "%d%s%s" % (p, "@%g" % push if push else "", "~%g" % drift if drift else "")
        rows.append('    {%d, %d, %d, "%s", "%s", %g, %g, %g, %d, "%s"},' % (num, kit, fam, name, label, bpm, swing, fl, steps, ";".join("%s:%s" % (head(p), s) for p, s in parts.items())))
    out = ["// Written by niilbongo/tools/grooves.py. Do not edit: change the script and run it again.", "#pragma once", "", "namespace nb {",
           "// number: kit * 16 + place, or for a variation 4096 + groove * 8 + place or (1.0.2) 16384 + groove * 16 + place: what a project saves. family: the groove a variation",
           "// belongs to (-1: none, as for fills); label: its name in the family's menu. In the window's order. hits: pad:pattern;...,",
           "// one character a sixteenth (X x o . are hits from hard to ghost). feel: how much a player's timing and touch it has (0 straight).",
           "struct FactoryGroove { int number, kit, family; const char* name; const char* label; float bpm, swing, feel; int steps; const char* hits; };",
           "inline const FactoryGroove kFactoryGrooves[] = {"] + rows + ["};", "constexpr int kNumFactoryGrooves = %d;" % len(GROOVES), "} // namespace nb", ""]
    open(os.path.join(here, "..", "engine", "Grooves.h"), "w").write("\n".join(out))
    print("%d grooves" % len(GROOVES))
    if len(sys.argv) > 1:
        kits = ["House", "Techno", "Trance", "DnB", "Jungle", "Hip-Hop", "Trap", "Synthwave", "Electro", "Breakbeat", "Lo-fi Chill", "Pop Rock", "Latin", "Afro", "Middle Eastern", "Indian", "Orchestral", "Foley", "Metal and Bells", "Synthetic", "GM Acoustic", "Jazz", "Metal"]
        for g in GROOVES:
            d = os.path.join(sys.argv[1], kits[g[1]]); os.makedirs(d, exist_ok=True)
            open(os.path.join(d, "%s %d bpm.mid" % (g[2], g[3])), "wb").write(midi(g))

main()
