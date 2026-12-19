#!/usr/bin/env python3
"""The groove library: drum patterns for every factory kit, in its genre's idiom.

    python3 niilbongo/tools/grooves.py [folder for .mid files]

Writes niilbongo/engine/Grooves.h, and with a folder one MIDI file per groove (notes from MIDI 60, C5 in FL Studio,
as the pads have them when a kit is fresh).
Patterns are 16 steps a bar: X accent, x normal, o soft, . ghost, - rest. A shorter line repeats to fill the groove.
A groove's number is its kit times 16 plus its place: it is what a project saves, so never renumber, only add.
"""
import os, struct, sys

V = {"X": 1.0, "x": .8, "o": .6, ".": .35}
KICK, STICK, SNARE, CLAP, SNARE2, LTOM2, CHAT, LTOM, PHAT, MTOM2, OHAT, MTOM, HTOM2, CRASH, HTOM, RIDE = range(16)
B = lambda i: 16 + i
GROOVES = []

def G(kit, slot, name, bpm, swing, parts):
    clean = {p: s.replace(" ", "") for p, s in parts.items()}
    steps = max(len(s) for s in clean.values())
    assert steps % 16 == 0 and steps <= 64, (name, steps)
    for p, s in clean.items(): assert len(s) % 16 == 0 and steps % len(s) == 0 and set(s) <= set("Xxo.-"), (name, p, s)
    assert all(p < B(14) for p in clean), (name, "B15 and B16 hold each kit's risers and effects: grooves never play them")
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
G(4, 0, "Jungle Amen", 165, 0, {KICK: "X-X- ---- --xx ---- X-X- ---- --x- ----", SNARE: "---- X--. -.-- X--. ---- X--. -X-- --X-", CHAT: "x-x- x-x- x-x- x-x-", RIDE: "x-x- x-x- x-x- x-x-"})
G(4, 1, "Jungle Chopped", 160, 0, {KICK: "X--- ---- --X- ---- X-X- ---- --x- ----", SNARE: "---- X--. -.-- X--- ---- X--. -X-. X--.", B(2): "-.-- ---- -.-. ----", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-"})
G(4, 2, "Jungle Ragga", 168, 0, {B(0): "X--- ---- ---X ---- X--- --X- ---- ----", KICK: "X--- ---- --x- ----", SNARE: "---- X--- -.-- X-.-", B(5): "---x --x- ---- -x--", CHAT: "x-x- x-x- x-x- x-x-", B(9): ".x.x .x.x .x.x .x.x"})
G(4, 3, "Jungle Steppers", 162, 0, {KICK: "X--- --X- --X- ----", SNARE: "---- X--- ---- X--.", B(1): "---- ---- ---- ---- ---- ---- ---- --X-", RIDE: "x.x. x.x. x.x. x.x.", B(11): "---- ---x ---- ----", B(12): "---- ---- -x-- ----"})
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
G(6, 2, "Trap Dark", 130, 0, {B(1): "X--- ---- ---- --X- ---- ---- X--- ----", SNARE: "---- ---- X--- ----", B(4): "x-x- x-x- x-x- x-x-", B(3): "---- ---- ---- --xx ---- ---- ---- ----", B(9): "---x ---- ---- -x--", B(6): "---- x--- ---- ----"})
G(6, 3, "Trap Drill", 142, 0, {B(0): "X--- ---- --X- ---- ---X ---- --X- ----", SNARE: "---- ---- X--- ---- ---- ---- X--- --x-", CHAT: "x-xx -xx- x-xx -xx-", B(7): "---x ---- ---- ---x", OHAT: "---- ---- ---- -o--"})
G(6, 4, "Trap Fill", 140, 0, {B(0): "X--- ---- --X- ----", SNARE: "---- ---- X--- x-xx", B(3): "---- xxxx ---- XXXX", CHAT: "xxxx ---- xx-- ----"})
# 7 Synthwave
G(7, 0, "Synthwave Main", 118, 0, {KICK: "X--- x--- X--- x---", SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(5): "o-o- o-o- o-o- o-o-", B(0): "---- x--- ---- x---"})
G(7, 1, "Synthwave Drive", 110, 0, {KICK: "X--- ---x X-x- ----", B(0): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(6): "x--- --x- --x- x---"})
G(7, 2, "Synthwave Outrun", 124, 0, {KICK: "X-x- X-x- X-x- X-x-", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(4): "---- x--- ---- x---", B(3): "---- ---- ---- ---- ---- ---- ---x --x-"})
G(7, 3, "Synthwave Ballad", 92, 0, {KICK: "X--- ---- X-x- ----", B(0): "---- ---- X--- ----", RIDE: "x-x- x-x- x-x- x-x-", B(5): "--o- --o- --o- --o-", B(13): "---- ---- ---- --x-"})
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
# 13 Afro
G(13, 0, "Afro Main", 110, .1, {0: "X--- ---- X--- ----", 1: "---- x-x- ---- x-x-", 2: "--x- ---- --x- ---x", 6: "x-x- xx-x -xx- x-x-", 9: "x.x. x.x. x.x. x.x.", 3: "X--- --X- ---- X---", 4: "---- X--- --X- ----",
                                7: "---- ---- ---- ---- x--- ---- x-x- ----"})
G(13, 1, "Afro Kuku", 116, .08, {0: "X--- --X- ---- X---", 1: "--xx ---- --xx ----", 2: "---- x--- ---- --x-", 5: "x-x- x-x- x-x- x-x-", 6: "x--x -x-x --x- x-x-", 9: "x.x. x.x. x.x. x.x."})
G(13, 2, "Afrobeat", 104, .12, {3: "X--- ---- --X- ----", 18: "---- x--- ---- x---", 9: "x.xx x.xx x.xx x.xx", 16: "x--x --x- -x-- x---", 17: "--x- ---- x--- --x-", 21: "---- --x- ---x ----", 15: "x--- ---x ---- -x--"})
# 14 Middle Eastern
G(14, 0, "Maqsum", 96, 0, {0: "X--- ---- X--- ----", 1: "--x- --x- ---- x---", 2: "---x ---- --.- --.-", 4: "x.x. x.x. x.x. x.x.", 9: "X--- ---- --X- ----", 11: "---- ---- ---- ---- x--- ---- x--- ----", 14: "---- x--- ---- x---"})
G(14, 1, "Baladi", 92, 0, {0: "X-X- ---- X--- ----", 1: "---- x--- --x- x---", 2: "---- --.- ---- --.-", 4: "x.x. x.x. x.x. x.x.", 7: "X--- ---- X--- ----", 18: "--x- --x- --x- --x-"})
G(14, 2, "Saidi", 100, 0, {0: "X--- ---- X-X- ----", 1: "--x- ---- ---- x---", 3: "---- ---- ---- --x-", 6: "x-xx x-xx x-xx x-xx", 9: "X--- ---- X-X- ----", 15: "---- x--- ---- x---", 11: "x--- x--- x--- x---"})
# 15 Indian
G(15, 0, "Keherwa", 90, 0, {4: "X--- ---- X--- ----", 0: "--x- x-x- --x- x-x-", 1: "---- ---- ---- ---- x--- ---- ---- x---", 2: "-x-x ---x -x-- -x-x", 6: "---- -x-- ---- -x--", 16: "x-x- x-x- x-x- x-x-", 17: ".-.- .-.- .-.- .-.-"})
G(15, 1, "Teental Feel", 96, 0,
  {4: "X--- ---- --X- ---- X--- --x- ---- ----", 0: "--x- x-x- ---- x-x-", 3: "---- ---- x--- ----", 2: "-x-- ---x -x-- -x-x", 15: "x--- x--- x--- x---"})
G(15, 2, "Bhangra", 104, .15, {19: "X--- --X- X--- --X-", 20: "--x. x-x. --x. x-x.", 7: "---x ---- ---x ----", 8: "x--- --x- x--- --xx", 18: "x-x- x-x- x-x- x-x-", 14: "---- x--- ---- x---"})
# 16 Orchestral
G(16, 0, "Orchestral March", 80, 0, {0: "X--- ---- ---- ---- X--- ---- X--- ----", 2: "---- ---- ---- ---- ---- ---- ---- x---", 4: "---- X--- ---- X---", 6: "x--- ---- ---- ---- ---- ---- ---- ----",
                                     12: "x--- x--- --x- ---- --x- ---- x--- x---", 10: "---- ---- ---- ---- ---- ---- ---- x---"})
G(16, 1, "Orchestral Ostinato", 96, 0, {2: "X--x --x- X--x --x-", 3: "---- x--- ---- x-x-", 4: "..x. ..x. ..x. ..xx", 0: "X--- ---- ---- ----", 17: "---- ---- ---- ---- x-x- x-x- x-x- x-x-", 15: "--x- --x- --x- --x-"})
G(16, 2, "Orchestral Epic", 70, 0, {0: "X--- ---- --X- ---- X--- --x- X--- ----", 23: "---- --x- ---- x-x- ---- ---- ---- xxxx", 19: "---- X--- ---- X---", 8: "X--- ---- ---- ---- ---- ---- ---- ----", 4: "---- ---- ---- ---- ---- ---- --.. xxXX"})
# 17 Foley
G(17, 0, "Foley Main", 96, .1, {0: "X--- ---- X--- ----", 1: "---- X--- ---- X---", 7: "x.x. x.x. x.x. x.x.", 8: "---- --x- ---- ----", 3: "---- ---- ---x ---- ---x ---- ---- ----", 12: "---x ---- -x-- ----", 6: "---- ---- ---- ---x"})
G(17, 1, "Foley Kitchen", 108, 0, {2: "X--- ---X --X- ----", 11: "---- X--- ---- X---", 20: "x-x- x-x- x-x- x-xx", 10: "---- ---- ---- --x-", 4: "--x- ---- -x-- ----", 14: "---- ---- ---- ---- ---- ---x ---- ----"})
G(17, 2, "Foley Body", 88, .15, {22: "X--- --X- ---- X---", 9: "---- X--- ---- X---", 8: "--x- ---- --x- --x-", 0: "x--- x--- x--- x---", 21: "---x ---- ---- -x--", 23: "---- ---- ---x ----"})
# 18 Metal and Bells
G(18, 0, "Bells Main", 92, 0, {3: "x--- --x- ---- x---", 5: "---- x--- ---- ---x", 0: "---- ---- ---- ---- x--- ---- ---- ----", 11: ".-.- .-.- .-.- .-.-", 9: "x--- ---- --x- ----", 10: "--x- ---- ---- -x-- ---- --x- ---- ----",
                               15: "---- -x-- ---- ----"})
G(18, 1, "Bells Gamelan", 84, 0, {10: "x-x- x--x -x-x x---", 17: "--x- -x-- x--- -x-x", 7: "X--- ---- ---- ---- ---- ---- ---- ----", 2: "---- x--- ---- x---", 12: "x.x. x.x. x.x. x.x."})
G(18, 2, "Bells Factory", 120, 0, {0: "X--- ---- X--- ----", 15: "---- X--- ---- X---", 9: "--x- --x- --x- --xx", 16: "---- ---- ---- ---- ---- ---- ---- x---", 23: "x.x. x.x. x.x. x.x.", 14: "---x ---- -x-- ----"})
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
G(21, 1, "Jazz Brushes", 120, T, {SNARE2: "X--- ---- X--- ----", CLAP: "---- x--x ---- x--x", PHAT: "---- x--- ---- x---", B(8): "o--- o--- o--- o---"})
G(21, 2, "Jazz Ballad Brushes", 64, T, {B(3): "x--- ---- x--- ----", B(2): "---- x--- ---- x--x", PHAT: "---- x--- ---- x---", B(8): "o--- ---- o--- ----"})
G(21, 3, "Jazz Up Tempo", 220, T, {RIDE: "x--- x--x x--- x--x", PHAT: "---- x--- ---- x---", B(4): "---- ---- ---x ---- ---- ---. ---- ---- ---- ---- ---- ---x ---x ---- ---- ----", KICK: "---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---x ----"})
G(21, 4, "Jazz Bossa", 132, 0, {STICK: "x--x --x- --x- ---- --x- -x-- x--- ----", KICK: "X--x X--x X--x X--x", RIDE: "x-x- x-x- x-x- x-x-", PHAT: "---- x--- ---- x---"})
G(21, 5, "Jazz Waltz", 150, T, {RIDE: "X--- x--x x--- " * 4, PHAT: "---- x--- x--- " * 4, B(8): "o--- ---- ---- " * 4, B(4): "---- ---- ---- ---- ---- ---x ---- ---- ---- ---- ---x ----"})
G(21, 6, "Jazz Blues Shuffle", 112, T, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", RIDE: "x--x x--x x--x x--x", PHAT: "---- x--- ---- x---"})
G(21, 7, "Jazz Latin", 180, 0, {RIDE: "x-xx x-xx x-xx x-xx", STICK: "---x --x- ---- x--- --x- --x- ---x ----", KICK: "X--x X--x X--x X--x", PHAT: "---- x--- ---- x---"})
G(21, 8, "Jazz Fill", 140, T, {SNARE: "x--x x--x x--x X---", HTOM: "---- ---- ---- ---x", MTOM: "---- ---- ---- ----", LTOM2: "---- ---- ---- ----", PHAT: "---- x--- ---- x---", B(7): "---- ---- ---- ----", KICK: "---- ---- ---- ---x"})
# 22 Metal (bank B: 0 Kick 2, 1 Kick Tight, 2 China, 3 Crash 2, 4 Splash, 5 Stack, 6 Crash Choked, 7 Ride Bell, 8 Snare Ghost,
# 9 Snare Crack, 10 Floor Tom, 11 Floor Tom Lo, 12 Hat Half Open, 13 Cowbell). Double bass alternates Kick and Kick 2, as two feet do.
G(22, 0, "Metal Double Bass", 170, 0, {KICK: "X-x- x-x- x-x- x-x-", B(0): "-x-x -x-x -x-x -x-x", SNARE: "---- X--- ---- X---", RIDE: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 1, "Metal Thrash", 200, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", CRASH: "X--- ---- ---- ----", B(12): "--x- x-x- x-x- x-x-"})
G(22, 2, "Metal Groove", 110, 0, {KICK: "X--x --X- X-x- ---- X--- --xx -X-- ----", SNARE: "---- X--- ---- X---", B(12): "x-x- x-x- x-x- x-x-", B(2): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(22, 3, "Metal Blast Beat", 190, 0, {KICK: "x-x- x-x- x-x- x-x-", SNARE: "-x-x -x-x -x-x -x-x", RIDE: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ----"})
G(22, 4, "Metal Breakdown", 90, 0, {KICK: "X--- --X- -X-- ---- X-X- --X- ---- ----", B(2): "X--- X--- X--- X---", SNARE: "---- ---- X--- ----"})
G(22, 5, "Metal Gallop", 150, 0, {KICK: "X-xx X-xx X-xx X-xx", SNARE: "---- X--- ---- X---", B(12): "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 6, "Metal Djent", 120, 0, {KICK: "X--X --X- -X-- X--- X-X- --X- ---X ----", SNARE: "---- ---- X--- ----", B(2): "x-x- x-x- x-x- x-x-", B(5): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(22, 7, "Metal D-Beat", 160, 0, {KICK: "X--- --X- X--- --X-", SNARE: "---- X--- ---- X---", B(3): "x-x- x-x- x-x- x-x-"})
G(22, 8, "Metal Fill", 170, 0, {KICK: "x-x- x-x- x-x- x-x-", B(0): "-x-x -x-x -x-x -x-x", SNARE: "xxxx ---- ---- ----", HTOM: "---- xx-- ---- ----", MTOM: "---- --xx ---- ----", B(10): "---- ---- xxxx ----", B(11): "---- ---- ---- xx--", B(2): "---- ---- ---- ---X"})

# ---------------------------------------------------------------- variations (1.0.1)
# Eetu: variations of the same groove, so a song's drum track can change from part to part. Every groove that is
# not a fill gets a family: Variation, Busy, Intro, Break, Fill, Crash in and (drum kits) Half time. A variation's
# number is 4096 + its groove's number * 8 + its place in the family; never renumber, only add.
LABELS = {1: "Variation", 2: "Busy", 3: "Intro", 4: "Break", 5: "Fill", 6: "Crash in", 7: "Half time"}
BACK, HATS_, TOMS = (SNARE, CLAP, SNARE2, STICK), (CHAT, PHAT, OHAT, RIDE), (HTOM, MTOM, LTOM, HTOM2, MTOM2, LTOM2)
FAMILY = {}  # number -> (family number, label)

def put(s, i, c): return s[:i] + c + s[i + 1:]
def hits(s): return sum(c in V for c in s)

def variants(kit, name, bpm, swing, steps, parts):
    drum = kit < 12 or kit >= 20; bars = steps // 16
    busiest = max((p for p in parts if p != KICK), key=lambda p: hits(parts[p]), default=None)
    back = [p for p in BACK if p in parts] if drum else []
    hats = [p for p in HATS_ if p in parts] if drum else []
    out = {}
    # 1 Variation: a pickup kick, a ghost on the backbeat, an open hat at the end of the last bar
    v = dict(parts)
    for b in range(bars):
        if KICK in v and b % 2 == 1 and v[KICK][b * 16 + 14] == "-" and v[KICK][b * 16 + 13] == "-": v[KICK] = put(v[KICK], b * 16 + 14, "o")
    if back and v[back[0]][steps - 1] == "-": v[back[0]] = put(v[back[0]], steps - 1, ".")
    if drum:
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
    if drum and RIDE not in v and CHAT not in v: v[CHAT] = "x-x-" * (steps // 4)
    if sum(hits(s) for s in v.values()) >= 4: out[4] = v
    # 5 Fill: the last half bar turns into a fill
    v = {p: s[:steps - 8] + "-" * 8 for p, s in parts.items()}
    if KICK in parts: v[KICK] = put(v[KICK], steps - 8, "X")
    if drum:
        roll = {SNARE: "xo------" if True else "", HTOM: "--xx----", MTOM: "----xx--", LTOM: "------X-"}
        for p, s in roll.items(): v[p] = v.get(p, "-" * steps)[:steps - 8] + s
        v[SNARE] = put(v[SNARE], steps - 1, "X")
    elif busiest is not None: v[busiest] = v[busiest][:steps - 8] + "x.xx xxXX".replace(" ", "")
    out[5] = v
    # 6 Crash in: the groove with a crash and a full kick on its first beat
    if drum:
        v = dict(parts); v[CRASH] = put(v.get(CRASH, "-" * steps), 0, "X")
        if KICK in v: v[KICK] = put(v[KICK], 0, "X")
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

for g in list(GROOVES):
    num, kit, name, bpm, swing, steps, parts = g
    if num >= 4096 or "Fill" in name or "Roll" in name or steps % 16 or "Waltz" in name: continue
    FAMILY[num] = (num, "Main")
    for k, v in variants(kit, name, bpm, swing, steps, parts).items():
        if not v: continue
        n = 4096 + num * 8 + k; label = LABELS[k]
        full = name + " " + label
        if len(full) > 31: full = name[:31 - len(label) - 1].rstrip() + " " + label
        v = {p: s for p, s in v.items() if hits(s)}
        assert all(len(s) == steps and set(s) <= set("Xxo.-") for s in v.values()), full
        assert all(p < B(14) for p in v), full
        GROOVES.append((n, kit, full, bpm, swing, steps, dict(sorted(v.items()))))
        FAMILY[n] = (num, label)

# ---------------------------------------------------------------- feel (1.0.1)
# Eetu: more humanising for the groovy and shuffled grooves (start times, volume, length); techno and the other
# machine styles stay straight. 0 is a machine, 1 a loose player; the engine (Groove.h) turns it into small moves.
KIT_FEEL = [.25, 0, 0, .2, .45, .7, .1, 0, .1, .6, .8, .4, .6, .6, .5, .5, .3, .5, .3, 0, .4, .85, .2]
def feel(kit, name, swing):
    f = KIT_FEEL[kit]
    if f and (abs(swing) > .15 or any(w in name for w in ("Funk", "Shuffle", "Swing", "Laid Back", "Dusty", "Golden", "Bossa", "One Drop", "Ballad"))): f = min(1, f + .2)
    return round(f, 2)

# ---------------------------------------------------------------- writing
def events(g):
    num, kit, name, bpm, swing, steps, parts = g
    return sorted((i, p, V[c]) for p, s in parts.items() for i, c in enumerate(s) if c in V)

def vlq(n):
    out = [n & 127]; n >>= 7
    while n: out.insert(0, n & 127 | 128); n >>= 7
    return bytes(out)

def midi(g):
    num, kit, name, bpm, swing, steps, parts = g
    ppq, ev = 480, []
    for i, p, v in events(g):
        t = int(round((i + (swing if i % 2 else 0)) * ppq / 4))
        ev.append((t, 1, bytes([0x99, 60 + p, max(1, int(round(v * 127)))]))); ev.append((t + ppq // 8, 0, bytes([0x89, 60 + p, 0])))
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
        rows.append('    {%d, %d, %d, "%s", "%s", %g, %g, %g, %d, "%s"},' % (num, kit, fam, name, label, bpm, swing, feel(kit, name, swing), steps, ";".join("%d:%s" % (p, s) for p, s in parts.items())))
    out = ["// Written by niilbongo/tools/grooves.py. Do not edit: change the script and run it again.", "#pragma once", "", "namespace nb {",
           "// number: kit * 16 + place, or 4096 + groove * 8 + place for a variation: what a project saves. family: the groove a variation",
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
