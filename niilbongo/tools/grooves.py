#!/usr/bin/env python3
"""The groove library: drum patterns for every factory kit, in its genre's idiom.

    python3 niilbongo/tools/grooves.py [folder for .mid files]

Writes niilbongo/engine/Grooves.h, and with a folder one MIDI file per groove (General MIDI drum notes from C1,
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
G(1, 4, "Techno Fill", 130, 0, {KICK: "X--- X--- X-X- XXXX", CLAP: "---- x--- ---- x-x-", B(5): "---- ---- x--x --x-", CHAT: "--x- --x- ---- ----", B(13): "x--- ---- ---- ----"})
# 2 Trance
G(2, 0, "Trance Main", 138, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", CLAP: "---- x--- ---- x---", B(2): "o.o. o.o. o.o. o.o."})
G(2, 1, "Trance Uplifting", 140, 0, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", B(0): "---- X--- ---- X---", CHAT: "xxox xxox xxox xxox", RIDE: "x-x- x-x- x-x- x-x-", B(14): "--.- --.- --.- --.-"})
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
G(6, 4, "Trap Fill", 140, 0, {B(0): "X--- ---- --X- ----", SNARE: "---- ---- X--- x-xx", B(3): "---- xxxx ---- XXXX", CHAT: "xxxx ---- xx-- ----", B(12): "---- ---- ---- ---x"})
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
G(10, 4, "Lo-fi Fill", 84, .2, {KICK: "X--- ---- -.X- ----", SNARE: "---- X--- ---- -.xX", B(14): "---- ---- --x- x---", CHAT: "x-o- x-o- x--- ----"})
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
        ev.append((t, 1, bytes([0x99, 36 + p, max(1, int(round(v * 127)))]))); ev.append((t + ppq // 8, 0, bytes([0x89, 36 + p, 0])))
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
    for g in sorted(GROOVES):
        num, kit, name, bpm, swing, steps, parts = g
        rows.append('    {%d, %d, "%s", %g, %g, %d, "%s"},' % (num, kit, name, bpm, swing, steps, ";".join("%d:%s" % (p, s) for p, s in parts.items())))
    out = ["// Written by niilbongo/tools/grooves.py. Do not edit: change the script and run it again.", "#pragma once", "", "namespace nb {",
           "// number: kit * 16 + place, what a project saves. hits: pad:pattern;..., one character a sixteenth (X x o . are hits from hard to ghost).",
           "struct FactoryGroove { int number, kit; const char* name; float bpm, swing; int steps; const char* hits; };",
           "inline const FactoryGroove kFactoryGrooves[] = {"] + rows + ["};", "constexpr int kNumFactoryGrooves = %d;" % len(GROOVES), "} // namespace nb", ""]
    open(os.path.join(here, "..", "engine", "Grooves.h"), "w").write("\n".join(out))
    print("%d grooves" % len(GROOVES))
    if len(sys.argv) > 1:
        kits = ["House", "Techno", "Trance", "DnB", "Jungle", "Hip-Hop", "Trap", "Synthwave", "Electro", "Breakbeat", "Lo-fi Chill", "Pop Rock", "Latin", "Afro", "Middle Eastern", "Indian", "Orchestral", "Foley", "Metal and Bells", "Synthetic"]
        for g in GROOVES:
            d = os.path.join(sys.argv[1], kits[g[1]]); os.makedirs(d, exist_ok=True)
            open(os.path.join(d, "%s %d bpm.mid" % (g[2], g[3])), "wb").write(midi(g))

main()
