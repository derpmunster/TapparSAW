#!/usr/bin/env python3
"""The groove library: drum patterns for every factory kit, in its genre's idiom.

    python3 niilbongo/tools/grooves.py [-v]

Writes niilbongo/engine/Grooves.h. The release's MIDI files are made from it by midifiles.cpp, with the synth's own writer (dev/zips.sh).
Patterns are 16 steps a bar: X accent, x normal, o soft, . ghost, - rest, and (1.0.11) the digits 1 to 9 for velocities .1 to .9. A shorter line repeats to fill the groove.
A groove's number is its kit times 16 plus its place: it is what a project saves, so never renumber, only add.
"""
import collections, math, os, random, sys
import brushes, cinema, rolls, variations

V = {"X": 1.0, "x": .8, "o": .6, ".": .35, **{str(d): d / 10 for d in range(1, 10)}} # 1.0.11: the digits 1 to 9 are velocities .1 to .9
KICK, STICK, SNARE, CLAP, SNARE2, LTOM2, CHAT, LTOM, PHAT, MTOM2, OHAT, MTOM, HTOM2, CRASH, HTOM, RIDE = range(16)
B = lambda i: 16 + i
ROLL = lambda p: p + 100  # 1.0.7 (Eetu: machine-gun snare fills): a row where every hit is two thirty-second notes on that pad
LEGATO = lambda p: p + 200  # 1.0.10: a row where every hit is held until the next one on it (brush sweeps and stirs)
C = lambda i: 32 + i  # 1.0.10: bank C (the Jazz kit's brushes)
TRIP = lambda p: p + 300  # 1.0.12: a row on the triplet grid, 24 steps a bar (sixteenth triplets), for fills in triplets
OK_PAD = lambda p: p % 100 not in (30, 31) and (p % 100 < 48 or p % 100 in (48, 49, 50)) and p < 400 # 1.0.12: the Jazz kit's Low Tom 3 to 5 sit on 48 to 50
def rowlen(p, steps): return steps * 3 // 2 if p >= 300 else steps
GROOVES = []
HITCHARS = "Xxo.-123456789"

def G(kit, slot, name, bpm, swing, parts):
    clean = {p: s.replace(" ", "") for p, s in parts.items() if set(s) - set("- ")}  # a part with no hits is left out
    steps = max(len(s) for s in clean.values())
    assert steps % 16 == 0 and steps <= 64, (name, steps)
    for p, s in clean.items(): assert len(s) % 16 == 0 and steps % len(s) == 0 and set(s) <= set(HITCHARS), (name, p, s)
    assert all(OK_PAD(p) for p in clean), (name, "B15 and B16 hold each kit's risers and effects: grooves never play them")
    GROOVES.append((kit * 16 + slot, kit, name, bpm, swing, steps, {p: s * (steps // len(s)) for p, s in sorted(clean.items())}))

# joins bars of 16 steps
def ph(*bars):
    bars = [b.replace(" ", "") for b in bars]; assert all(len(b) == 16 for b in bars), bars
    return "".join(bars)
REST = "-" * 16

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
G(6, 0, "Trap Main", 140, .14, {B(0): "X--- ---- --X- ---- X--- ---- ---- X-x-", SNARE: "---- ---- X--- ----",
                                CHAT: "9-5- 7-46 8-5- 7--- 9-46 7-5- 8--- 6-5- 9-5- 7357 8-5- 7--- 9-5- 7-46 8-6- ----",
                                ROLL(CHAT): "---- ---- ---- ---- ---- ---- --46 ---- ---- ---- ---- --57 ---- ---- ---- ----",
                                OHAT: "---- ---- ---- ---- ---- ---- ---- ---o ---- ---- ---- ---- ---- ---- ---- ----", B(6): "---- ---- --x- ----"}) # 1.0.13 (Eetu: the hats "too monotonous", "more flow and swing"); its triplet burst is in TRIPROWS
G(6, 1, "Trap Bounce", 145, 0, {B(0): "X--- --X- ---- -X-- X--- ---- --X- ----", CLAP: "---- ---- X--- ----", CHAT: "x-x- x-x- x-xx x-x- x-x- xxxx x-x- x-xx", B(7): "---- --x- ---- ---x", OHAT: "---- ---- ---- --o-"})
G(6, 2, "Trap Dark", 130, 0, {B(1): "X--- ---- ---- --X- ---- ---- X--- ----", SNARE: "---- ---- X--- ----", B(4): "x-x- x-x- x-x- x-x-", B(3): "---- ---- ---- --xx ---- ---- ---- ----", B(7): "---x ---- ---- -x--", B(6): "---- x--- ---- ----"}) # 1.0.7 (Eetu: less Bell Perc): the rim click here
G(6, 3, "Trap Drill", 142, 0, {B(0): "X--- ---- --X- ---- ---X ---- --X- ----", SNARE: "---- ---- X--- ---- ---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- ---- ---- ---- ---- ooxX", CHAT: "x-xx -xx- x-xx -xx-", B(7): "---x ---- ---- ---x", OHAT: "---- ---- ---- -o--"})
G(6, 4, "Trap Fill", 140, 0, {B(0): "X--- ---- --X- ----", SNARE: "---- ---- X--- ----", ROLL(SNARE): "---- ---- ---- oxxX", B(3): "---- xxxx ---- XXXX", CHAT: "xxxx ---- xx-- ----"})
# 7 Synthwave
G(7, 0, "Synthwave Main", 118, 0, {KICK: "X--- x--- X--- x---", SNARE: "---- X--- ---- X---", CHAT: "8-5- 7-6- 8-5- 7-5-", B(5): "---- x--- ---- x---", B(0): "---- x--- ---- x---"}) # 1.0.13 (Eetu: the hats too far right, "dragging"): the tambourine on two and four, it doubled the hats
G(7, 1, "Synthwave Drive", 110, 0, {KICK: "X--- ---x X-x- ----", B(0): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(6): "x--- --x- --x- x---"})
G(7, 2, "Synthwave Outrun", 124, 0, {KICK: "X-x- X-x- X-x- X-x-", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", B(4): "---- x--- ---- x---", B(3): "---- ---- ---- ---- ---- ---- ---x --x-"})
G(7, 3, "Synthwave Ballad", 92, 0, {KICK: "X--- ---- X-x- ----", B(0): "---- ---- X--- ----", CHAT: "x-x- x-x- x-x- x---", OHAT: "---- ---- ---- --x-", B(5): "--o- --o- --o- --o-", B(13): "---- ---- ---- --x-"}) # 1.0.7 (Eetu: more open hat than ride)
G(7, 4, "Synthwave Tom Fill", 118, 0, {KICK: "X--- x--- X--- ----", B(2): "x-x- ---- ---- ----", HTOM: "---- x-x- ---- ----", MTOM: "---- ---- x-x- ----", B(1): "---- ---- ---- x-x-", B(0): "---- ---- ---- --XX"})
# 8 Electro
G(8, 0, "Electro Main", 128, .05, {KICK: "X--- ---X --X- ---- X--- ---X ---- -X--", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-xx", B(0): "---- ---- --o- ---- ---- ---- ---- ---o ---- ---- --o- ---- ---o ---- --.- -o--",
                                 B(1): "o--o --.- ---- ---- ---- ---- o--o --.- o--o --.- ---- ---- ---- --.- o--. ----"}) # 1.0.13 (Eetu): they answer each other, softer
G(8, 1, "Electro Planet", 126, 0, {KICK: "X--- --X- --X- ----", SNARE: "---- X--- ---- X---", CHAT: "xxxx xxxx xxxx xxxx", OHAT: "---- ---- ---- --x-", B(0): "x-x- --x- x--- --x-", CLAP: "---- ---- ---- X---"})
G(8, 2, "Electro Funk", 112, .1, {KICK: "X--x ---- --X- -x--", CLAP: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", B(2): "---- --x- ---- ---x", B(3): "--x- ---- -x-- ----", B(4): ".x.x .x.x .x.x .x.x"})
G(8, 3, "Electro Breaker", 132, 0, {KICK: "X--- ---- X-X- ---- X--X ---- --X- ----", SNARE: "---- X--- ---- X--x", CHAT: "x-xx x-xx x-xx x-xx", B(5): "---- ---- ---- ---- ---- ---- ---x ----", B(7): "--x- ---- ---- -x--"})
G(8, 4, "Electro Fill", 128, 0, {KICK: "X--- ---X --X- ----", SNARE: "---- X--- --xx XXXX", B(9): "---- ---- x--- x---", CHAT: "x-x- x-x- ---- ----", B(5): "---- ---- -x-- ----"})
# 9 Breakbeat
G(9, 0, "Breakbeat Main", 112, .12, {KICK: "X-x- ---- --X- ---- X--- ---x -X-- ----", SNARE: "---- X--. -.-- X--.", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --o-", B(5): "o--- o--- o--- o---"})
# 1.0.13 (Eetu: "breakbeat funky needs improvement as a whole"): it was one bar with a lone cowbell on three. Now a four-bar break as a funk
# drummer plays it: the right hand on eighths, leaning on the beat, the left hand's ghost strokes in the gaps so the two make the sixteenths
# together, a kick that walks (one, its "and", the "and" and the "e" after three), an open hat that answers it, and a pickup on the snare
# into the next pass
G(9, 1, "Breakbeat Funky", 104, .16, {KICK: ph("X-7- ---- --8- -7--", "X--- ---7 --8- ----", "X-7- ---- --8- -7--", "X--- ---7 -78- ----"), SNARE: ph("---- X--3 -3-- 9--2", "-2-- X--3 -3-2 9---", "--2- X--3 -3-- 9--3", "-2-- X--- 3--3 9-68"),
    CHAT: ph("8-5- 7-5- 8-5- 7---", "8-5- 7--- 8-5- 7-5-", "8-5- 7-5- 8-5- 7---", "8-5- 7-5- 8--- 7---"), B(3): ph("---- ---- ---- --6-", REST, "---- ---- ---- --6-", REST), OHAT: ph(REST, "---- --7- ---- ----", REST, "---- ---- --7- ----")})
G(9, 2, "Breakbeat Big Beat", 128, 0, {B(0): "X--- ---X --X- ---- X--- --X- --X- ----", B(1): "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "--x- ---- --x- ----", B(13): "---- X--- ---- X---", B(5): "x--x --x- x--- --x-"})
G(9, 3, "Breakbeat Nu Skool", 135, 0, {KICK: "X--- ---- --X- -X-- ---X ---- --X- ----", SNARE: "---- X--- ---- X---", B(2): "---- --.- -.-- ---.", CHAT: "x-xx x-x- x-xx x-x-", RIDE: "---- ---- ---- ---- x-x- x-x- x-x- x-x-"})
G(9, 4, "Breakbeat Fill", 112, .12, {KICK: "X-x- ---- --X- ----", SNARE: "---- X--. x.xx X-XX", HTOM: "---- ---- x--- ----", LTOM: "---- ---- ---- -x--", CHAT: "x-x- x-x- ---- ----"})
# 10 Lo-fi Chill
G(10, 0, "Lo-fi Main", 84, .2, {KICK: "X--- ---- -.X- ---- X--- ---o --X- ----", SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(3): "..o. ..o. ..o. ..o.", B(6): "---- ---- ---- ---- ---- --.- ---- -o-."}) # 1.0.13 (Eetu: the "cowbell" does not fit): the kalimba gone, a soft wood knock answers in bar 2
# 1.0.13 (Eetu: brushes only in the jazzy grooves built on them): Lo-fi Main's brush flick before each one is gone; Jazzhop, Cafe Loop,
# Late Night, Dusty and Rainy keep the brushed snare as their backbeat
G(10, 1, "Lo-fi Dusty", 78, .26, {B(0): "X--- ---x --X- ----", B(1): "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", B(4): "x--- ---- x--- ----", B(6): "---- ---x ---- ----"})
G(10, 2, "Lo-fi Study", 72, .22, {KICK: "X--- ---- --X- -x--", B(2): "---- x--- ---- x---", B(3): "o.o. o.o. o.o. o.o.", B(8): "---- X--- ---- X---", B(5): "---- ---- ---- ---- --x- ---- -x-- ----"})
G(10, 3, "Lo-fi Rainy", 80, .2, {B(12): "X--- ---- ---- X--- ---- --X- ---- ----", B(1): "---- ---- X--- ----", B(11): "o-o- o-o- o-o- o-o-", B(7): "---x ---- ---- --x-", B(9): "---- ---- ---- ---- ---- ---- ---x ----"})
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
# 1.0.13 (Eetu: the hands): the conga's own marcha now, as congueros play it on two drums: heel, tips, slap, tips, heel, tips, open, open
# (the heel is written as the mute on the beat, touches() plays the tips), and the tumba answers on the "a" of three and on four
G(12, 0, "Latin Tumbao", 100, .05, {0: "---- --ox ---- --ox", 1: "x--- x--- x--- ----", 2: "--x- ---- --x- ----", 3: "---- ---- ---x x---", 5: "x--x --x- x--x --x-", 6: ".--. .--. .--. .--.", 12: "x--x --x- --x- x---",
                                    14: "x.x. x.x. x.x. x.x.", 11: "x--- x--- x--- x---", 18: "X--- ---- X--- ----"})
G(12, 1, "Latin Son Clave", 96, 0, {12: "x--x --x- --x- x---", 14: "x.x. x.x. x.x. x.x.", 0: "---- --x- ---- --xx", 2: "--x- ---- --x- ----", 10: "x--- x--- x--- x---", 13: "x-xx x-xx x-xx x-xx"})
G(12, 2, "Latin Samba", 104, 0, {18: "---- X--- ---- X-x-", 19: "x--- --x- x--- ----", 16: "x-x- -x-x -x-x -x--", 17: "---x ---- x--- --x-", 24: "xoxx xoxx xoxx xoxx", 23: "x--x x-x- -x-x x-x-", 21: "---- ---- --x- -x--"})
G(12, 3, "Latin Mambo Bell", 108, 0, {10: "x-x- xx-x -xx- x-x-", 7: "---- ---- ---x ----", 8: "---- ---- ---- --x-", 0: "---- --x- x--- --x-", 2: "--x- ---- --x- ----", 14: "x.x. x.x. x.x. x.x.", 12: "--x- x--- x--x --x-"})
# 1.0.9 (Eetu: the Afro, Middle Eastern and Indian grooves all new: hand drumming, pleasant and pulsing, no loud single hits that
# break the flow. Then: "not dynamic and rhythmically interesting enough", so each is now a phrase as players play it: two or four
# bars where the basic pattern turns into its filled and walking forms, a lead drum calls or answers, accents and ghost strokes
# move, and a run, roll or tihai leads back to the one. A shaker sits under each; no bells, jingles or finger cymbals.)
# L() writes one drum's strokes as a line, a character a step, through a stroke map (character ->
# pad and velocity, or a list of them for strokes of two drums at once): one hand never plays two strokes of a drum together.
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
G(14, 0, "Maqsum", 96, 0, M(L(ph("D-T- --T- D--- T---", "D-T- k-T- D-k- T-tk", "D-T- --T- D-tk T---", "D-T- k-T- D-tk TtRQ"), DAR),
    {4: ph("--.- --o- --.- --o-", "--.- --o- --.- -.o-", "--.- --o- --.- --o-", "--.- --o- --.- .o.o"), 17: ph("o--- ---- o--- ----", "o--- ---- o--- --.-")})) # 1.0.13 (Eetu: rework, the mix too far right)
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
       "E": (2, "x"), "e": (2, "o"), "r": (2, "."), "K": (6, "x"), "k": (6, "o"),
       "m": (0, "."), "y": (1, "."), "q": (6, ".")} # 1.0.13: a fingertip's touch on Na, Tin and Ka
G(15, 0, "Keherwa", 90, 0, M(L(ph("X-g- n-e- m-k- h-n-", "D-gr n-e- m-kr h-ny", "D-gr n-er y-w- y-nr", "D-er n-er D-er Derr"), TAB),
    {22: ph("o-.- .-.- o-.- .-.-", "o-.- .-.- o-.- .-o-", "o-.- .-.- .-.- .-.-", "o-.- .-.- o-.- o-.-")})) # 1.0.13 (Eetu): the theka plainly, then with touches between, the khali half lighter with the bayan's bend, a tihai into the sam; the shaker a breath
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
G(16, 1, "Orchestral Ostinato", 96, 0, {2: ph("X--o --x- X--o --x-", "X--o --x- X--o --x-", "X--o --x- X--o --x-", "X--o --x- X-x- x-x-"), 3: ph("---- o--- ---- o-.-", "---- x--- ---- x-o-", "---- x--- ---- x-o-", "---- x--- ---- xoxo"),
                                       4: ph("o-.. .-.. o-.. .-..", "o-.. .-.. o-.. .-o.", "x-.. o-.. x-.. o-..", "x-.. o-.. x-oo xoxx"), 0: "X--- ---- ---- ---- X--- ---- ---- --x-",
                                       17: ph(REST, REST, "---- o--- ---- o---", "---- o--- ---- o-o-")}) # 1.0.13 (Eetu)
G(16, 2, "Orchestral Epic", 70, 0, {0: "X--- ---- --x- ---- X--- --o- X--- ----", 23: "---- --o- ---- o-x- ---- ---- ---- ooxX", 2: "---- X--- ---- X--- ---- X--- ---- X---", 8: "o--- ---- ---- ---- ---- ---- ---- ----", ROLL(5): "---- ---- ---- ---- ---- ---- --.. ooxX"})
# 17 Foley
G(17, 0, "Foley Main", 96, .1, {0: "X--- ---- X--- ----", 1: "---- X--- ---- X---", 7: "x.x. x.x. x.x. x.x.", 8: "---- --x- ---- ----", 3: "---- ---- ---x ---- ---x ---- ---- ----", 12: "---x ---- -x-- ----", 25: "---- ---- ---- ---x"})
G(17, 1, "Foley Kitchen", 108, 0, {2: "X--- ---X --X- ----", 11: "---- X--- ---- X---", 20: "x-x- x-x- x-x- x-xx", 10: "---- ---- ---- --x-", 4: "--x- ---- -x-- ----", 14: "---- ---- ---- ---- ---- ---x ---- ----"})
G(17, 2, "Foley Body", 88, .15, {22: "X--- --X- ---- X---", 9: "---- X--- ---- X---", 8: "--x- ---- --x- --x-", 0: "x--- x--- x--- x---", 21: "---x ---- ---- -x--", 23: "---- ---- ---x ----"})
# 18 Metal and Bells
# 1.0.8 (Eetu: horrible; slower, monotonic, cinematic, a sense of pressure): low booms and thuds carry them, one metal sound repeats, bells only mark the bar
G(18, 0, "Bells Main", 80, 0, {5: "X--- ---- X--- --o-", 6: "---- ---- ---- x---", 9: "--o- --o- --o- --o-", 23: "4-2- 3-2- 4-2- 3-3-", 7: "o--- ---- ---- ---- ---- ---- ---- ----", 18: "---- ---- ---- ---- ---- ---- ---- x---"})
G(18, 1, "Bells Gamelan", 72, 0, {10: "x-o- x-o- x-o- x-o-", 17: "---- o--- ---- o---", 7: "o--- ---- ---- ---- ---- ---- ---- ----", 5: "X--- ---- ---- ---- X--- ---- --x- ----"})
G(18, 2, "Bells Factory", 96, 0, {5: "X--- ---- X--- ----", 15: "---- X--- ---- X---", 0: "--o- --o- --o- --ox", 23: "o.o. o.o. o.o. o.o.", 18: "---- ---- ---- ---- ---- ---- ---- x---"})
# 19 Synthetic
# 1.0.13 (Eetu: "the percussion is tinny"): it ran on a glitch at every sixteenth, the same in every bar. Now a soft shaker keeps the time with its
# accent on the "and", the low blip calls and the square answers, the FM tom has the last word, and the glitch only runs into the next bar.
G(19, 0, "Synthetic Main", 126, 0, {11: "X--- x--- X--- x--- X--- x--- X--- x--- X--- x--- X--- x--- X--- x--- X--- x---", 13: "---- 7--- ---- 8---",
                                    20: "3264 3253 3264 3254 3264 3253 3265 3-4- 3264 3253 3264 3254 3264 3253 3265 ----",
                                    5: "--8- -5-- ---- ---- --7- -5-- ---- 6--- --8- -5-- 6--- ---- --7- ---- ---- ----", 9: "---- ---- ---7 --5- ---- ---- --7- ---- ---- ---- ---7 --5- ---- --6- ---- ----",
                                    7: "---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- 7--6 --8-", 15: "---- ---- ---- ---- ---- ---- ---- -345 ---- ---- ---- ---- ---- ---- ---- ----",
                                    16: "---- ---- ---- ---- ---5 ---- ---- ---- ---- ---- ---- ---- ---5 --4- ---- ----", 6: "o--- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ---- ----"})
G(19, 1, "Synthetic Glitch", 140, 0, {19: "X--- ---X --X- ---- X--X ---- --X- ----", 18: "---- X--- ---- X---", 15: "7-43 -6-4 7-5- 64-5", 14: ".x.. .x.x ..x. .x..", 2: "---- ---- ---x ----", 9: "--x- ---- ---- -x--"})
G(19, 2, "Synthetic IDM", 110, .08, {11: "X--- ---- -X-- --X- ---X ---- X--- ----", 18: "---- X--- ---- ---- ---- X--- ---- -X--", 20: "7-4- 635- 6-4- 7-35", 5: "---x ---- x--- ----", 17: "--x- ---- ---- ---x", 7: "---- ---- ---- x-x-"})

# ---------------------------------------------------------------- acoustic kits (1.0.1)
# Jazz and shuffle grooves swing on triplets: a swing of -1/3 moves the last sixteenth of each beat onto the third
# triplet (the ride's "ding ding-a ding"), so only a beat's first and last sixteenth are used in them.
T = -1 / 3
# 20 GM Acoustic (bank B: 0 Chinese, 1 Ride Bell, 2 Tambourine, 3 Splash, 4 Cowbell, 5 Crash 2, 6 Vibraslap, 7 Ride 2,
# 8 Hi Bongo, 9 Low Bongo, 10 Mute Hi Conga, 11 Open Hi Conga, 12 Low Conga, 13 Hi Timbale)
G(20, 0, "GM Pop", 100, 0, {KICK: "X--- ---- X-x- ---- X--- ---x X--- ----", SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- ---- ---- ---- ---- --o-"})
G(20, 1, "GM Rock", 122, 0, {KICK: "X--- --x- X--- ---- X--- --x- X-x- ----", SNARE: "---- X--- ---- X---", CHAT: "X-x- X-x- X-x- X-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
# 1.0.13 (Eetu: "make the flow better"): one bar four times over became a phrase of two and two. The hat hand plays eighths that lean on the beat, the
# ghost strokes sit between them and lead into the backbeat, the kick asks in one bar and answers in the next, and the hat opens where the
# bar turns
G(20, 2, "GM Funk", 98, .08, {KICK: ph("X--6 --8- --7- ----", "X--6 ---- --8- -6--", "X--6 --8- --7- ---5", "X--6 ---- --8- ----"), SNARE: ph("---- X--3 -2-- 9--2", "-2-- X--3 -3-- 9---", "---- X--3 -2-2 9--3", "-2-- X--3 -3-- 9---"),
    CHAT: ph("8-5- 7-5- 8-5- 7-5-", "8-5- 7-5- 8-5- 7---", "8-5- 7--- 8-5- 7-5-", "8-5- 7-5- 8-5- 7-5-"), OHAT: ph(REST, "---- ---- ---- --6-", "---- --6- ---- ----", REST)})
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
# 1.0.13 (Eetu: "metal double bass sounds awful"): eight bars of sixteenths without a breath under the same ride. Now the feet play bursts that
# answer the snare (four, a breath with the snare in it, a pickup of two), one bar runs all the way as the lift, and the fill takes the last half
# bar; the hands keep quarters on the half-open hat, then on the ride's bell with lighter eighths between, a crash where each half starts
G(22, 0, "Metal Double Bass", 170, 0, {KICK: ph("X-8- --8- X-8- --8-", "X-8- --8- X-8- --8-", "X-8- 8-8- X-8- 8-8-", "X-8- --8- X--- x---"), B(0): ph("-7-7 ---7 -7-7 ----", "-7-7 ---7 ---7 -7-7", "-7-7 -7-7 -7-7 -7-7", "-7-7 ---7 ---- ----"),
    SNARE: ph("---- X--- ---- X---", "---- X--- ---- X---", "---- X--- ---- X---", "---- X--- ---- ----"), B(12): ph("---- 7--- 9--- 7---", "9--- 7--- 9--- 7-6-", REST, REST),
    B(7): ph(REST, REST, "---- 8--- 9--- 8---", "9--- 8--- ---- ----"), RIDE: ph(REST, REST, "--5- --5- --5- --5-", "--5- --5- ---- ----"), CRASH: ph("X--- ---- ---- ----", REST, "9--- ---- ---- ----", REST)})
G(22, 1, "Metal Thrash", 200, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", CRASH: "X--- ---- ---- ----", B(12): "--x- x-x- x-x- x-x-"})
G(22, 2, "Metal Groove", 110, 0, {KICK: "X--x --X- X-x- ---- X--- --xx -X-- ----", SNARE: "---- X--- ---- X---", B(12): "x-x- x-x- x-x- x-x-", B(2): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(22, 3, "Metal Blast Beat", 190, 0, {KICK: "x-x- x-x- x-x- x-x-", SNARE: "-9-7 -8-7 -9-7 -8-6", RIDE: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ----"})
G(22, 4, "Metal Breakdown", 90, 0, {KICK: "X--- --X- -X-- ---- X-X- --X- ---- ----", OHAT: "x--- x--- x--- x---", B(2): "X--- ---- ---- ---- ---- ---- ---- ----", SNARE: "---- ---- X--- ----"})
G(22, 5, "Metal Gallop", 150, 0, {KICK: "X-xx X-xx X-xx X-xx", SNARE: "---- X--- ---- X---", B(12): "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 6, "Metal Djent", 120, 0, {KICK: "X--X --X- -X-- X--- X-X- --X- ---X ----", SNARE: "---- ---- X--- ----", B(12): "x-x- x-x- x-x- x-x-", B(2): "X--- ---- ---- ---- ---- ---- ---- ----", B(5): "---- ---- ---- ---- ---- ---- ---- --x-"})
G(22, 7, "Metal D-Beat", 160, 0, {KICK: "X--- --X- X--- --X-", SNARE: "---- X--- ---- X---", OHAT: "x-x- x-x- x-x- x-x-", B(3): "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 8, "Metal Fill", 170, 0, {KICK: "x-x- x-x- x-x- x-x-", B(0): "-x-x -x-x -x-x -x-x", SNARE: "xxxx ---- ---- ----", HTOM: "---- xx-- ---- ----", MTOM: "---- --xx ---- ----", B(10): "---- ---- xxxx ----", B(11): "---- ---- ---- xx--", B(2): "---- ---- ---- ---X"})

# ---------------------------------------------------------------- more grooves (1.0.2)
# Eetu: more grooves for every kit. New places after the old ones, so no number moves; each gets its family of variations below.
# 0 House
G(0, 5, "House Garage", 130, .22, {KICK: "X--- ---- --X- ---- X--- ---x ---- ----", SNARE: "---- X--- ---- X---", CHAT: "x.x. x.x. x.x. x.x.", OHAT: "--o- ---- --o- ----", B(0): "..o. ..o. ..o. ..o.", B(7): "---- ---- ---x ----"})
# 1.0.13 (long run, B5, the house rule: layered claps): Disco and Soulful lay the Clap Room under the clap, French Touch a snap,
# Jack Track a second snare, softer, so the backbeat is two sounds as a producer stacks it
G(0, 6, "House Disco", 122, .08, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", B(6): "---- o--- ---- o---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", B(1): "x.x. x.x. x.x. x.x.", B(3): "---- ---- --x- -x-- ---- ---x --x- ----"})
G(0, 7, "House Afro", 122, .12, {KICK: "X--- x--- X--- x---", B(2): "--x- -x-- --x- ---x", B(3): "x--- ---x -x-- --x-", B(4): "---- ---- x--- ----", B(9): "x--x --x- --x- x---", B(0): "x.x. x.x. x.x. x.x.", STICK: "---- x--- ---- x---"})
G(0, 8, "House Minimal", 124, .06, {KICK: "X--- X--- X--- X---", STICK: "---- --x- ---- ---x", CHAT: "--x- --x- --x- --x-", B(0): ".-.- .-.- .-.- .-.-", B(7): "---- x--- ---- x---", B(14): "---- ---- ---- ----"})
G(0, 9, "House Piano", 124, .1, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", B(6): "---- x--- ---- x---", OHAT: "--x- --x- --x- --x-", CHAT: "x.x. x.x. x.x. x.xx", B(1): "---- x--- ---- x---"})
G(0, 10, "House Soulful", 120, .16, {KICK: "X--- x--- X--- x---", CLAP: "---- x--- ---- x---", B(6): "---- o--- ---- o---", CHAT: "x-.- x-.- x-.- x-.x", OHAT: "--o- --o- --o- --o-", B(1): "o.o. o.o. o.o. o.o.", B(5): "---- ---- ---- --x- ---- ---- ---- ----"})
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
G(10, 10, "Lo-fi Late Night", 70, .26, {B(12): "X--- ---- --X- ----", B(14): "---- ---- ---- ----", B(1): "---- X--- ---- X---", B(11): "o--o o--o o--o o--o", B(9): "---- ---- ---- ---."}) # 1.0.13 (Eetu)
G(10, 11, "Lo-fi Bossa", 84, .1, {KICK: "X--x X--x X--x X--x", B(2): "x--x --x- --x- ---- --x- -x-- x--- ----", CHAT: "x-x- x-x- x-x- x-x-", B(3): "..o. ..o. ..o. ..o."})
# 11 Pop Rock
G(11, 6, "Rock Anthem", 128, 0, {KICK: "X--- --x- X--- ----", SNARE: "---- X--- ---- X---", B(7): "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(11, 7, "Pop Ballad", 72, 0, {KICK: "X--- ---- X-x- ----", STICK: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(9): "..o. ..o. ..o. ..o."})
G(11, 8, "Rock Punk", 170, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", CHAT: "x-x- x-x- x-x- x-x-", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(11, 9, "Pop Funk", 108, .06, {KICK: "X--x --x- --X- -x--", SNARE: "---- X--. -.-- X--.", CHAT: "x.x. x.x. x.x. x.xo", B(8): "---- x--- ---- x---"})
G(11, 10, "Rock Indie", 124, 0, {KICK: "X--- X--- X--- X---", SNARE: "---- X--- ---- X---", OHAT: "x-x- x-x- x-x- x-x-", B(8): "---- X--- ---- X---"})
G(11, 11, "Rock Tom Groove", 110, 0, {KICK: "X--- ---- X--- ----", SNARE: "---- X--- ---- X---", B(11): "9-6- 7-5- 8-6- 7-6-", LTOM: "---- ---- ---- --x-"})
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
G(16, 5, "Orchestral Suspense", 70, 0, {2: "x--- ---- ---- ---- o--- ---- ---- --.-", 1: "---- ---- x--- ---- ---- ---- ---- ----", 15: "o--- .--- o--- .---", ROLL(5): "---- ---- ---- ---- ---- ---- ---- ..oo", 7: "---- ---- ---- ---- ---- ---- ---. ----"}) # 1.0.14: the new soft roll takes 1.1 s to its peak, five sixteenths here, so it starts that much before the one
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
G(18, 6, "Bells Pressure", 76, 0, {5: ph("X--- ---- --o- ----", "X--- ---o ---- ----", "X--- ---- --o- --x-", "X--- ---o --x- ----"), 18: ph("---- ---- X--- ----", "---- ---- X--- ----", "---- ---- X--- ----", "---- ---- X--- --oo"),
                                  6: ph("---- --.- ---- -o--", "---- --o- ---. ----", "---- --.- ---- -o--", "---- --o- ---- ----"), 12: ph("o-.- x-.- o-.- x-.-", "o-.- x-.- o-.- x-o-", "o-.- x-.- o-.- x-.-", "o-.- x-.- o-.- ----"),
                                  15: ph(REST, "---- ---- ---- --.-", REST, "---- ---- ---- x-x-"), 2: ph("o--- ---- ---- ----", REST, "o--- ---- ---- ----", REST)}) # 1.0.13 (Eetu)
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
G(21, 9, "Jazz Two Feel", 120, T, {RIDE: "x--- X--x x--- X--x", PHAT: "---- x--- ---- x---", KICK: "4--- ---- 4--- ----"}) # 1.0.13 (B5): the kick feathered on one and three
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
# 1.0.13: a crash ridden for four bars on one side leaned the whole groove; the left one for two bars, then the right one, the beat over the "ands"
G(22, 9, "Metal Power", 140, 0, {KICK: "X--- ---- X-X- ---- X--- --X- X--- ---- X--- ---- X-X- ---- X--- --X- X--- ----", SNARE: "---- X--- ---- X---",
    CRASH: "9-5- 8-5- 9-5- 8-6- 9-5- 8-5- 9-5- 8-6- ---- ---- ---- ---- ---- ---- ---- ----", B(3): "---- ---- ---- ---- ---- ---- ---- ---- 9-5- 8-5- 9-5- 8-6- 9-5- 8-5- 9-5- 8-6-"})
G(22, 10, "Metal Doom", 66, 0, {KICK: "X--- ---- ---- ---- X--- ---- X--- ----", SNARE: "---- ---- X--- ----", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----", B(3): "---- ---- ---- ---- X--- ---- ---- ----", RIDE: "x--- x--- x--- x---"})
G(22, 11, "Metal Skank", 180, 0, {KICK: "X--- X--- X--- X---", SNARE: "--X- --X- --X- --X-", B(7): "X--- X--- X--- X---"})
G(22, 12, "Metal Half Time", 140, 0, {KICK: "X-x- ---- X-x- ---- X--- --x- X--- ----", SNARE: "---- ---- X--- ----", B(12): "x--- x--- x--- x---", B(2): "---- ---- ---- ---- X--- ---- ---- ----", CRASH: "X--- ---- ---- ---- ---- ---- ---- ----"})
G(22, 13, "Metal Tom Groove", 120, 0, {KICK: "X-x- X-x- X-x- X-x-", SNARE: "---- X--- ---- X---", B(10): "9-6- --7- 8-6- --7-", HTOM: "---- ---- ---- -x--"})

# ---------------------------------------------------------------- grooves after famous drum parts (1.0.2)
# Eetu: mimic grooves from famous songs. Written from memory of well-known drum parts, in each kit's last free places;
# the names hint at the style and never use a song's or an artist's name.
# 0 House
G(0, 12, "House French Touch", 121, .06, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", B(7): "---- o--- ---- o---", OHAT: "--x- --x- --x- --x-", CHAT: "xxox xxox xxox xxox", B(1): "---- x--- ---- x---"})
G(0, 13, "House Jack Track", 122, .12, {KICK: "X--- X--- X--- X---", CLAP: "---- X--- ---- X---", SNARE2: "---- o--- ---- o---", SNARE: "---- ---- ---- ---- ---- ---- --.. xxxx", CHAT: "x-x- x-x- x-x- x-x-", OHAT: "--x- --x- --x- --x-", B(5): "x--x --x- --x- x---"})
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
G(22, 14, "Metal Teen Riot", 116, 0, {KICK: "X-X- ---- -XX- ---- X-X- ---- -XX- --X- X-X- ---- -XX- ---- X-X- ---- -XX- --X-", SNARE: "---- X--- ---- X---",
    CRASH: "9-6- 8-5- 9-6- 8-5- 9-6- 8-5- 9-6- 8-5- ---- ---- ---- ---- ---- ---- ---- ----", B(3): "---- ---- ---- ---- ---- ---- ---- ---- 9-6- 8-5- 9-6- 8-5- 9-6- 8-5- 9-6- 8-5-"})
G(22, 15, "Metal Battery Ram", 190, 0, {KICK: "X--- X--- X--- X---", B(0): "--x- --x- --x- --x-", SNARE: "--X- --X- --X- --X-", RIDE: "x-x- x-x- x-x- x-x-", B(2): "X--- ---- ---- ---- ---- ---- ---- ----"})

# ---------------------------------------------------------------- variations (1.0.1)
# Eetu: variations of the same groove, so a song's drum track can change from part to part. Every groove that is
# not a fill gets a family: Variation, Busy, Intro, Break, Fill, Crash in and (drum kits) Half time. A variation's
# number is 4096 + its groove's number * 8 + its place in the family; never renumber, only add.
LABELS = {1: "Variation", 2: "Busy", 3: "Intro", 4: "Break", 5: "Fill", 6: "Crash in", 7: "Half time"}
BACK, HATS_, TOMS = (SNARE, CLAP, SNARE2, STICK), (CHAT, PHAT, OHAT, RIDE), (HTOM, MTOM, LTOM, HTOM2, MTOM2, LTOM2)
# 1.0.13 (long run): the timelines a whole band plays to (clave, bells, agogo, the cymbals that keep the tala) never move, in a phrase or a variation
TIMELINE = ("Clave", "Cowbell", "Bell", "Agogo", "Tamborim", "Woodblock", "Triangle", "Zills", "Manjira", "Khartal", "Chimta", "Kalimba", "Balafon",
            "Glockenspiel", "Xylophone", "Marimba", "Tubular", "Crotale", "Bowl", "Gong", "Chimes", "Castanets", "Whistle", "Cuica")
def timeline(kit, p): pads = KITPADS[kit][2]; return p % 100 < len(pads) and any(w in pads[p % 100][0] for w in TIMELINE)
FAMILY = {}  # number -> (family number, label)

def put(s, i, c): return s[:i] + c + s[i + 1:]
def hits(s): return sum(c in V for c in s)
def nhits(parts): return sum(hits(r) * (2 if 100 <= p < 200 else 1) for p, r in parts.items())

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
def variants(kit, name, bpm, swing, steps, parts, num=0):
    drum = kit < 12 or kit >= 20; bars = steps // 16
    busiest = max((p for p in parts if p != KICK and p < 300), key=lambda p: hits(parts[p]), default=None)
    lead = max((p for p in parts if p != KICK and p < 300 and p % 100 not in SHAKERS.get(kit, ())), key=lambda p: hits(parts[p]), default=busiest)
    back = [p for p in BACK if p in parts] if drum else []
    hats = [p for p in HATS_ if p in parts] if drum else []
    out = {}
    brush = kit == 21 and any(32 <= p % 100 < 48 for p in parts) # 1.0.10: a brush groove (the Jazz kit's bank C): its variations stay on brush strokes, no sticks or toms.
    # 1.0.13 (Eetu: "The brushes should only be played in specific jazzy grooves that utilize them"): only bank C (32-47) is brushes; the
    # Jazz kit's Low Tom 3 to 5 on 48-50 (1.0.12) made nine stick grooves look like brush grooves, so their Variation, Fill and Crash in
    # played a brush flick, brush fill and brush crash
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
    slow = kit == 22 and bpm >= 140 # 1.0.13: one hand keeps time in metal: at this speed eighths, and only in the bars where that cymbal is the one played
    plays = lambda i: not slow or (i % 2 == 0 and hits(parts[target][i // 16 * 16:i // 16 * 16 + 16]) and not any(p not in (target, CRASH) and family(kit, p % 100) == "cymbal" and p < 300 and parts[p][i] in V for p in parts))
    if target is not None: v[target] = "".join("." if c == "-" and (swing >= 0 or i % 4 in (0, 3)) and plays(i) else c for i, c in enumerate(v[target])) # triplet swing: swung eighths, not sixteenths
    for p in back[:1]:
        for b in range(bars):
            for i in ((7, 10) if swing >= 0 else (7, 11)):
                if v[p][b * 16 + i] == "-": v[p] = put(v[p], b * 16 + i, ".")
    out[2] = v
    # 3 Intro: the kick and the hats only (percussion: the two busiest parts)
    if drum: v = {p: s for p, s in parts.items() if p == KICK or p in hats}
    else: v = {p: parts[p] for p in sorted(parts, key=lambda p: -hits(parts[p]))[:2]}
    if brush: v = {p: s for p, s in parts.items() if 200 <= p < 300 or p == PHAT} or v # 1.0.13 (long run, B4): a brush ballad starts on the sweep and the foot, the ride comes in with the verse
    # 1.0.13 (long run, B4): the intro is the lightest section, under the Sparse verse: its time-keeping part plays half as much,
    # as in Sparse (a programmed kit keeps the off-beats, a drummer the beats; a shaker keeps its eighths)
    for t in [t for t in (hats[:1] if drum else sorted(v, key=lambda p: -hits(v[p]))[:1]) if t in v]:
        r = v[t]; at = [i for i, c in enumerate(r) if c in V]; ons = sum(1 for i in at if i % 4 == 0)
        if not drum and kind_of(kit, t % 100) in ("shaker", "tamb"): keep = lambda i: i % 2 == 0
        elif ons and len(at) > ons: keep = (lambda i: i % 4 == 2) if kit in (0, 1, 2, 6, 7, 8, 19) and any(i % 4 == 2 for i in at) else (lambda i: i % 4 == 0)
        else: keep = lambda i, a=at: a.index(i) % 2 == 0
        q = "".join(c if c not in V or keep(i) else "-" for i, c in enumerate(r))
        if hits(q) >= bars * 2 and q != r: v[t] = q
    if sum(hits(s) for s in v.values()) >= 4: out[3] = v
    # 4 Break: no kick and no backbeat. 1.0.13 (long run, B4): by what each pad is, so a Sub Kick, a Kick Room, a Snare Brush or a Hand
    # Clap leaves too (three breaks kept theirs, added hats and came out louder than their main); a brush's sweep stays
    role = lambda p: KITPADS[kit][2][p % 100][1] if p % 100 < len(KITPADS[kit][2]) else ""
    v = {p: s for p, s in parts.items() if p != KICK and p not in back and not (drum and not 200 <= p < 300 and role(p) in ("kick", "snare", "clap"))}
    if drum and not brush and not any(not 200 <= p < 300 and role(p) in ("hat", "ohat", "ride") for p in v): v[CHAT] = "x-x-" * (steps // 4)
    if sum(hits(s) for s in v.values()) >= 4: out[4] = v
    # 5 Fill: the last half bar turns into a fill
    v = {p: s[:steps - 8] + "-" * 8 for p, s in parts.items()}
    if KICK in parts: v[KICK] = put(v[KICK], steps - 8, "o" if brush else "X")
    if brush: # accents on three and four, a short roll, a slap into the one; the left hand's sweep goes on under it
        for q, f in ((C(1), "x-o-x---"), (C(8), "------o-"), (C(2), "-------X")): v[q] = v.get(q, "-" * steps)[:steps - 8] + f
    elif drum: # 1.0.12: one of its genre's fills, at a speed a drummer can play, two beats or now and then a whole bar in the band
        # kits, not the one the main groove plays
        v = dict(PREFILL.get(num, parts)); rnd = random.Random(num * 31 + 5)
        W = 16 if kit in BAND and bpm <= 130 and steps >= 32 and rnd.random() < .3 else 8
        voc = [q for q in F.VOCAB[kit] if q != (FILLWIN.get(num) or DRAWN.get(num, (0, 0, None)))[2]]; shape = voc[(num % 16 + kit) % len(voc)]
        if swing < 0 and shape in ("pairs", "snaretom", "gated"): shape = "triplets"
        w = put_fill(v, kit, 4096 + num * 8 + 5, bpm, swing, steps, steps - W, W, shape, rnd, False)
        if w: FILLWIN[4096 + num * 8 + 5] = w; CHANGES.setdefault(4096 + num * 8 + 5, []).append("%s, %s" % (F.SAYS[shape], {8: "two beats", 16: "a whole bar"}[W]))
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
        if sum(1 for i in range(4, steps, 8) if any(parts[p][i] in V for p in back)) >= bars: # a backbeat in every bar
            for p in back: v[p] = "-" * steps
            v[main] = ("-" * 8 + "X" + "-" * 7) * bars
            if KICK in v: v[KICK] = ("X" + "-" * 9 + "x" + "-" * 5) * bars
        elif KICK in v: # 1.0.13 (long run, B4): a breakdown without one keeps its own claps, and the kick plays every other one
            v[KICK] = ("X" + "-" * 31) * (bars // 2) if bars % 2 == 0 else ("X" + "-" * 15) * bars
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
    if kit == 16 and pad == 7: return -60, 5 # 1.0.14: a swell sounds loudest a moment after its peak, so the roll starts a little sooner still
    if kit == 21 and 200 <= pad < 300 and 32 <= pad % 100 < 48: return 0, 12
    if KITPADS[kit][1] == 1 and pad < 200 and kind_of(kit, pad % 100) in ("anchor", "perc"): return -3, 5 # 1.0.13: the drums of a percussion kit lean ahead together, a hand apart
    if pad < 200 and kind_of(kit, pad % 100) in ("shaker", "tamb", "perc"): return -8, 4
    if family(kit, pad % 100) == "tom" and kit in TOM_FEEL: return TOM_FEEL[kit] # 1.0.12: tom fills rush a little in rock, lay back in hip-hop and lo-fi
    if kit in LEAN and (family(kit, pad % 100) == "snare" or KITPADS[kit][2][pad % 100][1] == "clap"): return LEAN[kit], DRIFT.get(kit, {}).get("snare", 0)
    if pad in FEET.get(kit, {}): return FEET[kit][pad]
    q = pad % 100
    if kit in DRIFT and q < len(KITPADS[kit][2]) and KITPADS[kit][2][q] and KITPADS[kit][2][q][1] in DRIFT[kit]: return 0, DRIFT[kit][KITPADS[kit][2][q][1]]
    return 0, 0
# 1.0.13 (Eetu on Breakbeat Main, more natural): the hat hand, the snare hand and the foot wander a few ms of their own, on top of the feel
DRIFT = {9: {"hat": 5, "ohat": 5, "ride": 5, "kick": 4, "snare": 3}}
# 1.0.13 (Eetu on Metal Double Bass: "no human drummer is completely on-time or strikes the drum exactly the same especially with
# tight/fast timings"): the two feet wander a few ms, the left (Kick 2, which plays only in the double bass runs) a touch late
FEET = {22: {0: (0, 3), 16: (1.5, 4)}}
# 1.0.13 (long run, Stage 1): where the snare hand sits behind the kick, in ms, measured from real drummers (Groove MIDI Dataset:
# funk 5.4, hip-hop 6.9, rock 2.5); lo-fi lazier still, DnB nearly on it. Written in the snare and clap rows (pad@ms) for these
# kits, so it is the same at every tempo and every pad that plays the backbeat (the engine's old lean took only pads 2 and 3).
LEAN = {3: 2.5, 4: 5, 9: 5, 5: 7, 10: 9}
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
# ---------------------------------------------------------------- 1.0.12: toms played like a drummer plays them
# Eetu: "many of the tom fills are way too fast", the toms should sound like real playing and improve the grooves. The fills come
# from fills.py (speed rules, shapes, each genre's vocabulary). In a main groove a fill closes bar 4 only (two-bar and one-bar
# grooves that get one become four bars), bar 2 at most one tom accent; the hands leave the hats and ride for it, a snare stroke
# that would crowd it goes, and in the band kits the kick keeps the quarter notes. It lands on the one with a crash and the kick.
# House plays its toms as syncopated percussion lines, techno as rolling loops, electro as stabs, trance builds in eighths.
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fills as F
def family(kit, pad):
    name = KITPADS[kit][2][pad][0] if pad < len(KITPADS[kit][2]) else ""
    if "Tom" in name: return "tom"
    if any(w in name for w in ("Pedal Hat", "Foot Hat")): return "other"
    if any(w in name for w in ("Hat", "Ride", "Crash", "China", "Splash", "Stack", "Cymbal")): return "cymbal"
    if any(w in name for w in ("Snare", "Rim", "Side Stick", "Cross Stick", "Stick Click")): return "snare"
    if any(w in name for w in ("Kick", "808", "Sub")): return "kick"
    return "other"
TOM_FEEL = {9: (-2, 1), 11: (-3, 1.5), 20: (-2, 1), 22: (-3, 1), 5: (5, 2), 10: (6, 2)} # push and drift in ms for tom rows where a groove has feel
BAND = (9, 11, 20, 21, 22) # the kits a drummer plays: every main groove fills, the kick keeps time under it
LAND = BAND + (7,)         # these land a fill on the one with a crash
MAINFILL = {3: .5, 4: .5, 5: .65, 6: .5, 7: .6, 9: 1, 10: .65, 11: 1, 20: 1, 21: 1, 22: 1} # the share of main grooves that end bar 4 with a fill
LINES = {1: "house", 3: "house", 7: "house", 8: "house", 18: "techno", 21: "techno", 23: "techno", 31: "techno", 129: "electro", 134: "electro",
         139: "electro", 140: "electro", 34: "build", 39: "build", 43: "build"}
TOM_VOICE = {187: {B(11): 7}, 365: {B(10): 8}, 350: {LTOM: 6, LTOM2: 8}} # tom grooves moved onto the nine toms (nine() index)
MAINVOCAB = {3: ("answer", "answer", "edit", "ghosts", "sroll", "drop"), 4: ("sroll", "answer", "answer", "edit", "ghosts", "drop"),
             5: ("space", "space", "pickup"), 10: ("space", "space", "pickup"), 9: ("edit", "edit", "ghosts", "answer", "drop"),
             6: ("glide", "glide", "space", "pickup"), 11: ("pairs", "pairs", "pairs", "kicktom", "unison", "triplets", "pickup"),
             21: ("triplets", "triplets", "triplets", "pickup", "space", "kicktom"),
             22: ("unison", "unison", "kicktom", "kicktom", "triplets", "triplets", "pairs")} # main grooves in these genres answer with a tom or two and leave space; their Fill variations go further
FORCE_FILL = {123: ("gated", 8), 124: ("gated", 8), 187: ("pairs", 4), 365: ("unison", 4)}
SPECIAL_FILL = {4: "pickup", 20: "roll", 52: "answer", 68: "answer", 84: "snaretom", 100: "glide", 116: "gated", 132: "stab", 148: "snaretom",
                164: "pickup", 181: "pairs", 330: "kicktom", 344: "triplets", 360: "unison"} # the hand-written Fill grooves, by number
FILLWIN = {} # groove number -> (first note, end, shape): where its fill is, for the variations made from it
FILLS = []   # (kit, groove number, shape, notes) for the checks
PREFILL = {} # groove number -> its rows before the fill went in (the Fill variation starts from these)
# part 2b (Eetu: the house groove's percussion "did not feel natural or fit the groove... maybe use lower register toms at a
# lower volume"): house toms are low and soft. Without hand drums, a fixed line on two low toms, locked to the kick and clap (the
# steps of each bar for the higher and the lower tom, then bar 4's); with congas or bongos, one low tom in the holes they leave.
HOUSE_LINES = [(([6, 14], [3]), ([6], [3, 13])), (([7], [10, 15]), ([7, 13], [10])), (([3, 10], [14]), ([3], [10, 14]))]
HOLES = [14, 7, 15, 3, 11, 6, 10, 2, 5, 13, 9, 1] # where a house tom may go, the "and" of four and the "a" of two first
HAND_DRUM_WORDS = ("Conga", "Bongo")
PERC_HIT_WORDS = ("Conga", "Bongo", "Clave", "Cowbell", "Timbale", "Block", "Agogo")
def pads_named(kit, words): return {p for p, pad in enumerate(KITPADS[kit][2]) if any(w in pad[0] for w in words)}
TECHNO_ROLLS = ["5-35 -53- 5-35 -53-", "4-5- -45- -4-5 4-5-", "5--5 --5- -5-- 5-5-", "3-53 -3-5 3-53 -3-5"]

def sec(t, swing): return F.real(t, swing)
def notes_of(parts, steps, swing, pick):
    """(real time, pad, row, index) of every hit on the rows pick(pad) accepts"""
    out = []
    for p, r in parts.items():
        if not pick(p % 100): continue
        for i, c in enumerate(r):
            if c not in V: continue
            if p >= 300: out.append((i / 1.5, p % 100, p, i))
            elif 100 <= p < 200: out += [(i, p % 100, p, i), (i + .5, p % 100, p, i)]
            else: out.append((sec(i, swing), p % 100, p, i))
    return out

def put_fill(parts, kit, num, bpm, swing, steps, start, W, shape, rnd, land, log=None, uses_kick=None):
    """a fill of W sixteenths ending at start + W: the hands make room for it, then it is written in"""
    notes = F.make(shape, kit, W, bpm, swing, rnd)
    if not notes: return None
    end = start + W
    first = start + min(t for t, p, v in notes)
    hand = []
    for t, p, v in notes:
        if p in (KICK, -1): continue
        hand += [(start + t, SNARE), (start + t + .5, SNARE)] if p == F.SROLL else [(sec(start + t, swing), p)]
    kicks = any(p == KICK for t, p, v in notes)
    snare_led = shape in F.SNARE_LED or shape == "answer" # part 2b: the break kits' snare fills replace the break's snare
    toms_at = [start + t for t, p, v in notes if p in F.nine(kit)]
    perc = pads_named(kit, PERC_HIT_WORDS) if kit == 0 else set()
    def clear(p, i): parts[p] = put(parts[p], i, "-")
    def near(at, pad): # another drum within 100 ms of a fill note, or the same drum within 75 ms, round the loop
        for h, q in hand:
            d = abs(at - h) % steps; d = min(d, steps - d) * 15000 / bpm
            if d < 1e-6 and q != pad and family(kit, pad) == "snare" and kit not in BAND and not snare_led: continue # the other hand keeps the backbeat
            if d < (F.SAME_MS if q == pad else F.CHANGE_MS) - F.TOL: return True
        return False
    f0 = sec(first, swing)
    for at, pad, p, i in notes_of(parts, steps, swing, lambda q: True):
        fam = family(kit, pad)
        if shape == "drop" and start + W - 4 - 1e-6 <= at < end and p != CRASH: clear(p, i) # the drop: the last beat empty
        elif fam == "cymbal" and f0 - CHANGE_S(bpm) <= at < end: clear(p, i)
        elif fam == "tom" and (f0 - 1e-6 <= at < end or near(at, pad)): clear(p, i)
        elif fam == "snare" and ((kit in BAND and f0 - 1e-6 <= at < end) or (snare_led and f0 - 1e-6 <= at < end) or near(at, pad)): clear(p, i)
        elif fam == "kick" and pad == KICK and kicks and f0 - 1e-6 <= at < end: clear(p, i)
        elif pad in perc and p < 300 and any(min(abs(i - a), steps - abs(i - a)) <= 1 + 1e-6 for a in toms_at): clear(p, i) # house: the percussion leaves room
    if kit in BAND and KICK in parts and not kicks and W >= 4 and shape != "drop": # the kick keeps the quarter notes under the fill
        for i in range(start, end):
            if i >= first - 1e-6: parts[KICK] = put(parts[KICK], i, ("x" if parts[KICK][i] == "-" else parts[KICK][i]) if i % 4 == 0 else "-")
    for t, pad, v in notes:
        if pad < 0: continue
        a = start + t
        if abs(a - round(a)) < 1e-6: p, i = pad, int(round(a))
        else: p, i = TRIP(pad), int(round(a * 1.5)); assert abs(i / 1.5 - a) < 1e-6, (a, i)
        row = parts.get(p, "-" * rowlen(p, steps)); c = digit(v)
        if row[i] in V and V[row[i]] >= V[c]: continue
        parts[p] = put(row, i, c)
    if land: # out of the fill: a crash and the kick on the one
        parts[CRASH] = put(parts.get(CRASH, "-" * steps), 0, "x")
        if KICK in parts: parts[KICK] = put(parts[KICK], 0, "X")
        for p in (CHAT, RIDE):
            if p in parts: parts[p] = put(parts[p], 0, "-")
    FILLS.append((kit, num, shape, notes, start, W, bpm, swing))
    return (first, end, shape)
def CHANGE_S(bpm): return F.CHANGE_MS * bpm / 15000.0 # 100 ms in sixteenths

def tile(parts, steps, to):
    return {p: r * (rowlen(p, to) // len(r)) for p, r in parts.items()}

DRAWN = {}; RUNS_ON = {322} # 1.0.13: GM Funk's loop flows on, its fills are in the Fill variation and in Flair (Eetu: "make the flow better")
def toms_1012(num, kit, name, bpm, swing, steps, parts, log, drawn=False):
    rnd = random.Random(num * 7919 + 1012); T = F.nine(kit)
    # tom grooves onto the nine toms
    for p, k in TOM_VOICE.get(num, {}).items():
        if p in parts: parts[T[k]] = parts.pop(p); log.append("%s part on the %s" % (KITPADS[kit][2][p][0] if p < 48 else "tom", F.TOM_NAMES[k]))
    if kit in (20, 21) and LTOM in parts and any(w in name for w in ("Latin", "Mambo", "Songo", "Afro")) and parts[LTOM].replace("-", "").replace("6", "") == "":
        parts[T[6]] = parts.pop(LTOM); log.append("the low tom ostinato moves to the floor tom (Low Tom 3)")
    line = LINES.get(num)
    if line in ("house", "techno", "electro") or (line == "build"):
        if steps < 64 and line in ("techno", "build", "electro"): parts = tile(parts, steps, 64); log.append("now four bars (was %d)" % (steps // 16)); steps = 64
        if line == "house":
            parts, steps = house_toms(num, kit, steps, parts, rnd, log)
        elif line == "techno":
            r = rnd.choice(TECHNO_ROLLS).replace(" ", ""); i = rnd.choice((4, 5, 6)); j = i + 1
            parts[T[i]] = r * 3 + r[:8] + "-" * 8 # bars 1 to 3 and the first half of bar 4 on one tom, the rest of bar 4 a tom lower
            parts[T[j]] = "-" * 56 + r[8:]
            log.append("a rolling tom loop on the %s that drops to the %s in bar 4" % (F.TOM_NAMES[i], F.TOM_NAMES[j]))
        elif line == "electro":
            row = list("-" * steps); k = 0
            for b in range(1, steps // 16, 2):
                for st in rnd.choice(((6,), (6, 14), (14,), (3, 11))):
                    row[b * 16 + st] = "7"
            i = (3, 4, 5)[num % 3]; parts[T[i]] = "".join(row)
            log.append("tom stabs on the off-beats (%s)" % F.TOM_NAMES[i])
        if line != "build": make_room(parts, None, kit, steps, swing, bpm)
        if line == "build":
            w = put_fill(parts, kit, num, bpm, swing, steps, steps - 8, 8, "build", rnd, False)
            if w: FILLWIN[num] = w; log.append("bar 4 ends with %s" % F.SAYS["build"])
        return parts, steps
    make_room(parts, None, kit, steps, swing, bpm)
    # fills that close bar 4
    if num in RUNS_ON and not drawn: # its fill is drawn and left out: no two grooves in a row get the same one, so the next ones keep theirs
        toms_1012(num, kit, name, bpm, swing, steps, dict(parts), [], True); FILLS.pop(); PREFILL.pop(num); DRAWN[num] = FILLWIN.pop(num); return parts, steps
    forced = FORCE_FILL.get(num)
    if not forced and (rnd.random() >= MAINFILL.get(kit, 0) or any(w in name for w in ("Waltz",))): return parts, steps
    if steps < 64 and 64 % steps == 0: parts = tile(parts, steps, 64); log.append("now four bars (was %d)" % (steps // 16)); steps = 64
    if steps != 64: return parts, steps
    if num in (123,): # Synthwave Big Toms: its big toms move into the fill
        for p in (B(1), B(2)): parts.pop(p, None)
    PREFILL[num] = dict(parts)
    shape = forced[0] if forced else F.pick(kit, rnd) if kit not in MAINVOCAB else rnd.choice(MAINVOCAB[kit])
    W = forced[1] if forced else (8 if rnd.random() < (.7 if shape in ("pairs", "gated", "triplets", "snaretom") else .35) else 4) if kit in LAND else 4
    if swing < 0 and shape in ("pairs", "snaretom", "gated"): shape = "triplets"
    air = W == 8 and kit in BAND and shape in ("pairs", "triplets", "gated") and rnd.random() < .2 # sometimes the last eighth before the crash stays empty
    land = (kit in LAND and shape not in ("space", "answer", "stab", "pickup")) or (kit in F.BREAK and shape in F.SNARE_LED)
    w = put_fill(parts, kit, num, bpm, swing, steps, steps - W, W - 2 if air else W, shape, rnd, land)
    if not w: return parts, steps
    FILLWIN[num] = (w[0], steps, shape)
    span = steps - w[0]; length = "the last sixteenth" if span <= 1 else "the last beat" if span <= 4 else "two beats" if span <= 8 else "the bar"
    log.append("bar 4 ends with %s, %s%s%s" % (F.SAYS[shape], length, ", the last eighth left open" if air else "", ", landing with a crash" if land else ""))
    if kit in BAND and rnd.random() < .35: # bar 2: one tom accent on the "a" of four, where the hands are free for it
        k = rnd.choice((6, 7, 8)); i = 31
        if any(abs(at - sec(31, swing)) * 15000 / bpm < F.CHANGE_MS for at, pad, p, j in notes_of(parts, steps, swing, lambda q: family(kit, q) == "tom")): return parts, steps
        for at, pad, p, j in notes_of(parts, steps, swing, lambda q: family(kit, q) in ("cymbal", "snare")):
            if 30 - 1e-6 <= at < 32: parts[p] = put(parts[p], j, "-")
        parts[T[k]] = put(parts.get(T[k], "-" * steps), i, "7"); log.append("bar 2: one %s accent on the a of four" % F.TOM_NAMES[k])
    return parts, steps

def house_toms(num, kit, steps, parts, rnd, log):
    """part 2b: house toms low, soft and locked to the groove, the same every bar with one change in bar 4"""
    T = F.nine(kit)
    for p in [p for p in parts if family(kit, p % 100) == "tom"]: parts.pop(p)
    if steps < 64: parts = tile(parts, steps, 64); log.append("now four bars (was %d)" % (steps // 16)); steps = 64
    drums = pads_named(kit, HAND_DRUM_WORDS); perc = pads_named(kit, PERC_HIT_WORDS)
    busy, close = set(), set()
    for p, r in parts.items():
        q = p % 100
        if not (q == KICK or family(kit, q) == "snare" or any(w in KITPADS[kit][2][q][0] for w in ("Clap", "Snap")) or q in perc): continue
        for i, c in enumerate(r):
            if c in V:
                s16 = (i * 2 // 3 if p >= 300 else i) % 16; busy.add(s16)
                if q in perc: close |= {(s16 - 1) % 16, (s16 + 1) % 16}
    rows = {}
    if any(p % 100 in drums for p in parts): # one low tom in the holes the hand drums leave
        holes = [h for h in HOLES if h not in busy]; clean = [h for h in holes if h not in close]
        pool = clean or holes
        if not pool: log.append("no house tom: the percussion fills every sixteenth"); return parts, steps
        a = pool[0]; b = next((h for h in pool[1:] if min(abs(h - a), 16 - abs(h - a)) >= 3), None)
        main = [a] + ([b] if b is not None and rnd.random() < .6 else [])
        glued = {(b_ + d) % 16 for b_ in busy for d in (-1, 1)} - close # next to the kick, clap or stick
        extra = next((h for h in pool if h not in main and h not in glued and all(min(abs(h - m), 16 - abs(h - m)) >= 2 for m in main)), None)
        k = rnd.choice((6, 7, 8)); row = list("-" * steps)
        for bar in range(4):
            for j, h in enumerate(main + ([extra] if bar == 3 and extra is not None else [])): row[bar * 16 + h] = ("5" if bar == 3 and extra is None else "4") if j == 0 else "3"
        rows[T[k]] = "".join(row)
        log.append("one %s, soft (30-40 %%), in the holes the congas and bongos leave, %s in bar 4" % (F.TOM_NAMES[k], "a note more" if extra is not None else "a touch louder"))
    else: # a fixed line on two low toms
        (hi_, lo_), (hi4, lo4) = HOUSE_LINES[num % len(HOUSE_LINES)]; i = rnd.choice((5, 6)); j = rnd.choice((7, 8))
        for k, bars_ in ((i, (hi_, hi4)), (j, (lo_, lo4))):
            row = list("-" * steps)
            for bar in range(4):
                for h in bars_[1 if bar == 3 else 0]:
                    if h not in busy: row[bar * 16 + h] = "4" if k == i else "3"
            rows[T[k]] = "".join(row)
        log.append("a soft line on the %s and %s, locked to the kick and clap, a change in bar 4" % (F.TOM_NAMES[i], F.TOM_NAMES[j]))
    parts.update({p: r for p, r in rows.items() if hits(r)})
    return parts, steps

def make_room(v, base, kit, steps, swing, bpm):
    """where a tom and a stroke of the snare hand come too close to play: without base (a main groove) the tom line gives way,
    with base (a variation) the stroke the variation added gives way"""
    hand = sorted(notes_of(v, steps, swing, lambda q: family(kit, q) in ("snare", "tom")))
    for k, (at, pad, p, i) in enumerate(hand):
        for at2, pad2, p2, i2 in hand[max(0, k - 3):k + 4]:
            if (p2, i2) == (p, i) or "tom" not in (family(kit, pad), family(kit, pad2)): continue
            d = abs(at - at2) * 15000 / bpm
            if d < 1e-6 or d >= (F.SAME_MS if pad == pad2 else F.CHANGE_MS) - F.TOL: continue
            if base is None: drop = (p, i) if family(kit, pad) == "tom" and family(kit, pad2) != "tom" else (p2, i2) if family(kit, pad2) == "tom" and family(kit, pad) != "tom" else (p, i) if at > at2 else None
            else: drop = (p, i) if base.get(p, "-" * len(v[p]))[i] == "-" else (p2, i2) if base.get(p2, "-" * len(v[p2]))[i2] == "-" else None
            if drop and drop[0] in v: v[drop[0]] = put(v[drop[0]], drop[1], "-")
    return v
def restore_window(v, parts, kit, steps, swing, bpm, win):
    """a variation keeps its family's fill: within the fill the hands play only what the main groove plays"""
    first, end, shape = win
    for p in set(v) | set(parts):
        fam = family(kit, p % 100)
        if fam not in ("cymbal", "snare", "tom") or p >= 300: continue
        row = v.get(p, "-" * rowlen(p, steps)); base = parts.get(p, "-" * rowlen(p, steps))
        lo = max(0, int(math.floor(first - CHANGE_S(bpm))))
        new = row[:lo] + base[lo:end] + row[end:]
        if new != row: v[p] = new
    return {p: r for p, r in v.items() if hits(r)}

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
    if kit in (20, 21) and not special and any(w in name for w in ("Latin", "Mambo", "Songo", "Afro")) and LTOM not in parts and F.nine(kit)[6] not in parts:
        parts[LTOM] = "".join("6" if i % 16 in (0, 6, 12) else "-" for i in range(steps)); log.append("low tom ostinato")
    # 5 toms: comping (jazz) and, 1.0.12, fills and lines as a drummer plays them (toms_1012)
    brushg = kit == 21 and any(32 <= p % 100 < 48 for p in parts)
    if kit == 21 and swing < 0 and steps >= 32 and not special and not brushg and "Toms" not in name:
        for b in range(0, bars, 2):
            if parts.get(MTOM, "-" * steps)[b * 16 + 7] == "-": parts[MTOM] = put(parts.get(MTOM, "-" * steps), b * 16 + 7, "6")
        log.append("mid tom comping on the and of two")
    if (kit < 12 or kit >= 20) and not special and not brushg:
        parts, steps = toms_1012(num, kit, name, bpm, swing, steps, parts, log); bars = steps // 16
    if num in SPECIAL_FILL and kit in F.BREAK: # part 2b: the break kits' fill grooves keep their hand-written snare build; one low tom
        for p in [p for p in parts if family(kit, p % 100) == "tom"]: parts.pop(p)   # joins it (electro: a stab on an off-beat)
        rnd = random.Random(num * 7919 + 1012); T = F.nine(kit)
        sn = [i for p, r in parts.items() if family(kit, p % 100) == "snare" and p < 100 for i, c in enumerate(r) if c in V]
        far = lambda i: all(abs(F.gap(min(i, j), max(i, j), bpm, swing)) >= F.GAP_MS - F.TOL for j in sn if j != i)
        stab = next((i for i in (6, 2, 14, 10) if i not in sn and far(i)), None) if kit == 8 else None
        if stab is not None: at, k, c = stab, rnd.choice((3, 4)), "7"
        else: at, k, c = max(sn), rnd.choice((7, 8)), "X"
        parts[T[k]] = put("-" * steps, at, c)
        FILLS.append((kit, num, "written", [(i - (steps - 8), SNARE, V[parts[SNARE][i]]) for i in sorted(set(sn)) if i >= steps - 8 and SNARE in parts and parts[SNARE][i] in V] +
                      ([(at - (steps - 8), T[k], V[c])] if at >= steps - 8 else []), steps - 8, 8, bpm, swing))
        log.append("the snare build stays; %s" % ("one %s stab on the and of %d" % (F.TOM_NAMES[k], at // 4 + 1) if stab is not None else "its toms are now one %s with the last snare" % F.TOM_NAMES[k]))
    elif num in SPECIAL_FILL: # the one-bar fill grooves: their second half is now one of the genre's fills
        for p in [p for p in parts if family(kit, p % 100) == "tom"]: parts.pop(p)
        w = put_fill(parts, kit, num, bpm, swing, steps, steps - 8, 8, SPECIAL_FILL[num], random.Random(num * 7919 + 1012), False)
        if w: FILLWIN[num] = w; log.append("the fill is now %s over the last two beats" % F.SAYS[SPECIAL_FILL[num]])
    # 6 the four-bar arc (percussion kits)
    if kind == 1 and steps == 64 and not special:
        def arc(i):
            b, j = divmod(i, 16)
            return (.7, .85 * (1.18 if j == 12 else 1), .85 + .15 * j / 15, 1)[b]
        parts = {p: "".join(c if c not in V or V[c] <= .35 else digit(V[c] * arc(i)) for i, c in enumerate(r)) for p, r in parts.items()}
        log.append("four-bar arc 70, 85 (accent on four), swell, full")
    parts = {p: r for p, r in parts.items() if hits(r)}
    for p, r in parts.items(): assert set(r) <= set(HITCHARS) and len(r) == rowlen(p, steps), (name, p)
    assert nhits(parts) <= 512, name
    CHANGES[num] = log
    return (num, kit, name, bpm, swing, steps, dict(sorted(parts.items())))
CHANGES = {}
GROOVES[:] = [remake(g) if g[0] < 4096 else g for g in GROOVES]
# 1.0.13: rows on the triplet grid (24 steps a bar) for the grooves written by hand above, which hold sixteenths only
TRIPROWS = {96: {TRIP(CHAT): "-" * 21 + "xxx" + "-" * 72}} # Trap Main: a triplet burst into bar 2
GROOVES[:] = [(g[0], g[1], g[2], g[3], g[4], g[5], {**g[6], **TRIPROWS[g[0]]}) if g[0] in TRIPROWS else g for g in GROOVES]

# 1.0.13 (long run, B5, the trap rule: hats roll in thirty-seconds or triplets, the velocity ramping up into the last note): the nine
# trap grooves that never rolled get one where their two bars turn, on the last beat of the second bar (of the first, where a snare
# roll is already there), half a beat in bar 2 of a four-bar groove and a whole beat into the next phrase; the drill grooves roll in
# triplets, the rest in thirty-seconds. Written into the main, so every variation keeps it (the intro, kick and hats, leaves it out)
TRAP_HAT = {1: CHAT, 3: CHAT, 6: CHAT, 8: B(4), 9: CHAT, 11: CHAT, 13: CHAT, 14: CHAT, 15: B(4)} # slot: the hat that rolls
def traproll(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit != 6 or num >= 4096 or num % 16 not in TRAP_HAT: return g
    hat = TRAP_HAT[num % 16]; v = dict(parts); bars = steps // 16; drill = "Drill" in name; at = []
    def taken(s): # another roll in that beat: the snare's, the Hat Roll pad's
        return any(c in V for p, r in v.items() if p != hat and (100 <= p < 200 or p >= 300 or "Roll" in KITPADS[6][2][p % 100][0])
                   for c in (r[s * 3 // 2:s * 3 // 2 + 6] if p >= 300 else r[s:s + 4]))
    for b in range(1, bars, 2):
        s = b * 16 + 12
        if taken(s): s -= 16
        if taken(s): continue
        a, n = (s, 4) if b == bars - 1 else (s + 2, 2)
        v[hat] = v[hat][:a] + "-" * n + v[hat][a + n:]
        if drill:
            t = a * 3 // 2; ramp = "345678"[-n * 3 // 2:]; r = v.get(TRIP(hat), "-" * (steps * 3 // 2))
            v[TRIP(hat)] = r[:t] + ramp + r[t + len(ramp):]
        else:
            ramp = "4567"[-n:]; r = v.get(ROLL(hat), "-" * steps)
            v[ROLL(hat)] = r[:a] + ramp + r[a + n:]
        at.append(a)
    if not at: return g
    CHANGES.setdefault(num, []).append("hat rolls in %s rising into the beat (the trap rule), from step %s" % ("triplets" if drill else "thirty-seconds", " and ".join(str(a + 1) for a in at)))
    return (num, kit, name, bpm, swing, steps, v)
GROOVES[:] = [traproll(g) for g in GROOVES]
# 1.0.13 (long run, B5): a jazz drummer's swing straightens as the tempo rises. Measured: the short note of the pair stays near
# 100 ms while the beat shrinks (Friberg and Sundstrom 2002, four drummers, 110 to 330 BPM), and the ratio holds near 2:1 up to
# about 200 BPM (Honing and de Haas 2008). So above 200 BPM the long note gets what is left of the beat: 1.7 to 1 at 220 (Up Tempo).
def jazz_swing(bpm):
    r = min(2.0, (60000 / bpm - 100) / 100); return round(4 * r / (r + 1) - 3, 4)
GROOVES[:] = [(n, k, nm, b, jazz_swing(b) if k == 21 and abs(s - T) < 1e-6 and b > 200 else s, st, p) for (n, k, nm, b, s, st, p) in GROOVES]

for g in list(GROOVES):
    num, kit, name, bpm, swing, steps, parts = g
    if num >= 4096 or "Fill" in name or "Roll" in name or steps % 16 or "Waltz" in name: continue
    FAMILY[num] = (num, "Main")
    for k, v in variants(kit, name, bpm, swing, steps, parts, num).items():
        if not v: continue
        n = 4096 + num * 8 + k; label = LABELS[k]
        full = name + " " + label
        assert len(full) < 48, full # Pattern::name. 1.0.15: until then a long name lost its last letters ("Techno Monday Machi Ghost notes")
        v = {p: s for p, s in one_hand(kit, v, parts).items() if hits(s)}
        if num in FILLWIN and k not in (3, 5): v = restore_window(v, parts, kit, steps, swing, bpm, FILLWIN[num]) # 1.0.12: the family's fill stays clean
        if kit < 12 or kit >= 20: v = {p: r for p, r in make_room(v, parts, kit, steps, swing, bpm).items() if hits(r)}
        if num in FILLWIN and k == 3: # the intro's hats go on through the bar the fill would be in
            lo = int(FILLWIN[num][0])
            v = {p: (r[:lo] + "".join(r[i] if r[i] != "-" else r[i - 16] for i in range(lo, len(r))) if family(kit, p % 100) == "cymbal" else r) for p, r in v.items()}
        assert all(len(s) == rowlen(p, steps) and set(s) <= set(HITCHARS) for p, s in v.items()), full
        assert all(OK_PAD(p) for p in v), full
        GROOVES.append((n, kit, full, bpm, swing, steps, dict(sorted(v.items()))))
        FAMILY[n] = (num, label)

# ---------------------------------------------------------------- feel (1.0.1)
# Eetu: more humanising for the groovy and shuffled grooves (start times, volume, length); techno and the other
# machine styles stay straight. 0 is a machine, 1 a loose player; the engine (Groove.h) turns it into small moves.
KIT_FEEL = [.25, 0, 0, .2, .45, .7, .1, 0, .1, .75, .8, .4, .6, .6, .5, .9, .3, .5, .3, 0, .4, .85, .3, .2, .3, .1, .3] # 1.0.13: Metal .2 -> .3 (Eetu: no drummer is exactly on time), Breakbeat .6 -> .75 (Eetu: more natural)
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

KEEP = {int(l) for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "groove_numbers.txt")) if l.strip() and l[0] != "#"} # 1.0.12
def variants2(kit, name, bpm, swing, steps, parts, num=0):
    num_ = 16384 + num * 16 + 3
    drum = kit < 12 or kit >= 20; bars = steps // 16; tri = swing < 0
    by = sorted((p for p in parts if p != KICK), key=lambda p: -hits(parts[p]))
    back = [p for p in BACK if p in parts] if drum else []
    hats = [p for p in HATS_ if p in parts] if drum else by[:1]
    out = {0: dict(parts), 1: dict(parts)}
    # 2 Ghost notes: quiet strokes around the backbeat (percussion: around the second busiest part)
    for t in [back[0]] if back else by[1:2] if drum else [q for q in by[1:] + by[:1] if not timeline(kit, q)]: # 1.0.13 (B5): never on the clave or a bell; 1.0.11: the next part along when this one has no room (the hand drums already carry 40 % ghosts)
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
    for t in hats[:1] + [B(12)] * (kit == 22 and B(12) in parts) if v == parts and drum and num_ in KEEP else (): # 1.0.12: where the rule above finds nothing to thin, every other stroke goes
        st = [i for i, c in enumerate(parts[t]) if c in V]; s = "".join("-" if i in st[1::2] else c for i, c in enumerate(parts[t]))
        if s != parts[t] and hits(s) >= bars: v[t] = s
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
    # 5 in the Jazz kit, whose grooves are on the ride already: its bell. 1.0.14: no groove played it. With a triplet feel the beats go to the bell and the
    # skipped strokes stay on the bow, as in a shuffle's last chorus; in straight time the off-beats do, as in Latin and funk
    if kit == 21 and RIDE in parts and not any(p >= C(0) and p < C(16) for p in parts):
        v = dict(parts); on = 0 if tri else 2; v[B(1)] = "".join(c if i % 4 == on else "-" for i, c in enumerate(parts[RIDE])); v[RIDE] = "".join("-" if i % 4 == on else c for i, c in enumerate(parts[RIDE]))
        if hits(v[B(1)]): out[5] = v
    # 6 Syncopated: the low drum pushes ahead of the beat
    low = KICK if KICK in parts else (min((p for p in parts if not timeline(kit, p)), default=min(parts)) if not drum else next((p for p in parts if hits(parts[p]) and p not in BACK + HATS_ + TOMS and p != CRASH), None))
    if low is not None:
        v = dict(parts); s = v[low]
        for b in range(bars):
            for i, c in ((3, "o"), (10, "x")) if not tri else ((3, "o"), (11, "x")):
                if s[b * 16 + i] in "-2" and (b % 2 == 1 or i == 10 or i == 11): s = put(s, b * 16 + i, c) # 1.0.11: a ghost stroke there becomes the push
            if b % 2 == 1 and s[b * 16 + 8] != "-" and hits(s[b * 16:b * 16 + 16]) > 3 and s[b * 16 + 4] == "-": s = put(s, b * 16 + 8, "-") # not on a four-to-the-floor kick
        if s == v[low] and drum and num_ + 3 in KEEP: # 1.0.13: a kick that pushes there already (GM Funk) pushes into three and into the next bar as well
            for b in range(bars):
                for i in (6, 13):
                    if s[b * 16 + i] == "-" and s[b * 16 + i + 1] == "-": s = put(s, b * 16 + i, "o" if i == 6 else "5")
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
    for t in sorted(hats, key=lambda p: -hits(parts[p]))[:1] if drum else hats[:1]: # 1.0.13 (B5): the busiest keeps time (a jazz drummer's ride, not the foot)
        at = [i for i, c in enumerate(v[t]) if c in V]
        acc = set(at[::3]) if kit == 1 and len(at) >= 12 * bars else {i for i in at if i % 4 == 0} # techno: the accent cycles in threes across the bar line
        v[t] = "".join("X" if i in acc else SOFTER.get(c, c) for i, c in enumerate(v[t]))
    if v != parts: out[7] = v
    return out

for g in list(GROOVES):
    num, kit, name, bpm, swing, steps, parts = g
    if num >= 4096 or "Fill" in name or "Roll" in name or steps % 16 or "Waltz" in name: continue
    base = feel(kit, name, swing)
    for k, v in variants2(kit, name, bpm, swing, steps, parts, num).items():
        if k == 0 and base == 0: continue # a machine groove is tight already
        n = 16384 + num * 16 + k; label = "Ride bell" if k == 5 and kit == 21 else LABELS2[k]
        full = name + " " + label
        assert len(full) < 48, full # Pattern::name. 1.0.15: until then a long name lost its last letters ("Techno Monday Machi Ghost notes")
        v = {p: s for p, s in one_hand(kit, v, parts).items() if hits(s)}
        if num in FILLWIN: v = restore_window(v, parts, kit, steps, swing, bpm, FILLWIN[num]) # 1.0.12
        if kit < 12 or kit >= 20: v = {p: r for p, r in make_room(v, parts, kit, steps, swing, bpm).items() if hits(r)}
        assert all(len(s) == rowlen(p, steps) and set(s) <= set(HITCHARS) for p, s in v.items()), full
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

# ---------------------------------------------------------------- 1.0.12: a rock drummer's hands (Pop Rock)
# Eetu on Rock Anthem: "the groove sounding not realistic and dynamics". Written, its half-open hats were one velocity all the
# way, the backbeat and the kick too: a machine. Measured on 64 rock and pop beats by real drummers (Groove MIDI Dataset, measured
# only): the hat on the "and" is played at 0.71 of the hat on the beat (16ths at 0.69), the hat on the beat varies 20 % from stroke
# to stroke, the backbeat 10 %. So in Pop Rock's grooves the time-keeping cymbal leans on the beat, the snare's backbeat and the
# kick vary a little, ghost strokes stay ghosts, the fills keep theirs; a Tight variation gets the accents without the variance, an
# Accents variation is left as written (its own accents are stronger).
HANDS = (11,)
def hands(g):
    num, kit, name, bpm, swing, steps, parts = g
    label = FAMILY.get(num, (num, ""))[1]
    if kit not in HANDS or label == "Accents" or swing < 0: return g
    vary = 0 if label == "Tight" else 1; out = {}
    for p, row in parts.items():
        if p >= 100: out[p] = row; continue
        fam = family(kit, p); at = [i for i, c in enumerate(row) if c in V]
        keeper = fam == "cymbal" and len(at) >= 4 * (steps // 16) # the hats or the ride that keep time, not a crash
        if not keeper and fam not in ("snare", "kick"): out[p] = row; continue
        rnd = random.Random(num * 7919 + p * 31); r = list(row)
        for i in at:
            v = V[row[i]]
            if v <= .35: continue # a ghost stays a ghost
            if keeper: f = 1.1 if i % 4 == 0 else .8 if i % 4 == 2 else .7; j = .05
            elif fam == "snare":
                if i % 8 != 4: continue
                f = 1 if i % 16 == 12 else .95; j = .04
            else: f = 1 if i % 16 == 0 else .95 if i % 4 == 0 else .9 if i % 4 == 2 else .85; j = .04
            r[i] = digit(min(1, max(.2, v * f + vary * j * rnd.uniform(-1, 1))))
        out[p] = "".join(r)
    if out != parts and num in CHANGES: CHANGES[num].append("played with a rock drummer's hands: the hats lean on the beat, the backbeat and kick vary a little")
    return (num, kit, name, bpm, swing, steps, out)
GROOVES[:] = [hands(g) for g in GROOVES]

# ---------------------------------------------------------------- 1.0.13 long run, Stage 1: the player (House first, Eetu's choice)
# House is programmed music, so its player is a producer at a drum machine: accents written step by step, the same each time,
# with a little life on top, never a drummer's slop. Numbers from real dance drummers (Groove MIDI Dataset, measured only: the
# hat on the "and" 1.25 of the hat on the beat, the "e" .72, the "a" .92; the clap on the grid, 1 ms ahead of the kick) and from
# the Stage 0 audit (bars all alike, the hats flat). Velocities only; the kick stays a steady floor and the toms stay as approved.
# Eetu (Stage 0 demo): percussion must never be pervasive, so the percussion's accents stay as written and the strokes between
# them get softer, never louder.
PULSE, HAND = (.85, .7, 1.0, .75), (.95, .85, 1.0, .88) # shaker and tambourine sixteenths; congas, bongos, cowbell, clave (their written accents stay)
PLAYER = {0: dict(
    hat=(1.0, .8, 1.15, .9),      # closed hat (and a ride that keeps time) on the beat, "e", "and", "a": times the written velocity
    beat=(1.0, .86, .95, .84),    # the bar's four beats: an accent cycle across the bar for hats, open hats and percussion
    back=(.94, 1.0),              # clap or snare on 2, on 4
    arc={2: (1.0, .91), 4: (1.0, .9, .96, 1.0)},   # bar to bar: real bars differ by .5 to .8 dB
    jit=.06)}
# Stage 1, the machine kits (Eetu: techno and the monotonic grooves stay standardised): programmed like a drum machine, every bar the
# same, on the grid, no random. The hats get an accent pattern a producer would step in (two or three levels where they had one);
# the kick, snare and clap stay flat, as the genre has them; trap's flat hat rolls ramp up into their last note.
# Their percussion lines (Eetu on the machine-kit demo: Techno's side stick and metal hit, Synthwave's cowbell, at one level: "no groove
# or movement to it", "more movement, dynamics... reduce the overall emphasis") get a producer's accents, the bar's first stroke on top
# and the rest stepping down and up, and move from bar to bar as a hand riding a velocity knob would; never louder than written.
# The kit's floor (kick, snare, clap, hats) stays a machine.
MACHINE = dict(beat=(1, 1, 1, 1), back=None, arc={}, jit=0, ohat=(1.0, .9, .96, .88), line=(1.0, .7, .85, .66), move={2: (1.0, .86), 3: (1.0, .86, .94), 4: (1.0, .86, .94, .8)})
PLAYER.update({
    1: dict(MACHINE, hat16=(1, .72, .84) * 5 + (1,)),                                   # Techno: a three-step accent cycle across the four beats
    2: dict(MACHINE, hat=(.82, .66, 1.0, .72), beat=(1.0, .9, .96, .88)),               # Trance: the off-beat bounce, the "and" on top
    6: dict(MACHINE, hat=(1.0, .6, .72, .66), beat=(1.0, .86, .95, .84), ramp=True, ohat=(1, 1, 1, 1)), # Trap: the beat, then the "and", sixteenths soft; rolls rise; 1.0.13 (Eetu: "too monotonous"): deeper, and an accent cycle across the bar
    7: dict(MACHINE, hat=(.86, .62, 1.0, .66), beat=(1.0, .9, .96, .88)),               # Synthwave: the eighties machine's off-beat accent
    8: dict(MACHINE, hat=(.9, .64, 1.0, .7), beat=(1.0, .9, .96, .88))})               # Electro: off-beat accents and an accent cycle across the bar
CLAPS = ("Clap", "Snap")
def ramp(r, row, at, lo=.55):
    """flat runs of three or more neighbouring hits (a programmed roll) rise from lo to the written velocity"""
    runs, cur = [], [at[0]] if at else []
    for i in at[1:]:
        if i - cur[-1] == 1: cur.append(i)
        else: runs.append(cur); cur = [i]
    if cur: runs.append(cur)
    for run in runs:
        vs = [V[row[i]] for i in run]
        if len(run) < 3 or max(vs) - min(vs) > .05: continue # short, or already shaped by hand
        for n, i in enumerate(run): r[i] = digit(min(1, max(.1, vs[n] * (lo + (1 - lo) * n / (len(run) - 1)))))
# 1.0.13 (Eetu on Breakbeat Main: "improve the dynamics/natural nature of the breakbeat grooves"): a drummer's strength is not a
# dice throw per stroke, it moves: a little harder for a bar, easing off the next. walk() is that: a slow random walk over the
# sixteenths (about a bar to turn), its spread sd; one for the player and one for each limb (the hat hand, the snare hand, the foot).
LIMB = {"hat": 1, "ohat": 1, "back": 2, "kick": 3}
def walk(seed, n, sd):
    rnd = random.Random(seed); x, out, k = 0.0, [], .95
    for _ in range(n): x = k * x + rnd.gauss(0, sd * math.sqrt(1 - k * k)); out.append(max(-2.2 * sd, min(2.2 * sd, x)))
    return out
def player(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit not in PLAYER: return g
    label = FAMILY.get(num, (num, ""))[1]
    if label == "Accents" or num in SPECIAL_FILL or steps % 16: return g
    if kit == 21 and any(200 <= p < 300 for p in parts): return g # the brush grooves stay as made by hand
    P = PLAYER[kit]; vary = 0 if label == "Tight" else 1; bars = steps // 16; arc = P["arc"].get(bars, (1.0,) * bars)
    song = FAMILY.get(num, (num, ""))[0] # 1.0.13 (B4): the strength rises and falls the same way in every section of a song, so a section is louder or softer by what it plays
    bw = walk(song * 977 + 5, steps * 2, P["wander"][0]) if P.get("wander") and vary else None
    out = {}
    for p, row in parts.items():
        q = p % 100; nm = KITPADS[kit][2][q][0] if q < len(KITPADS[kit][2]) else ""; fam = family(kit, q); kind = kind_of(kit, q)
        at = [i for i, c in enumerate(row) if c in V]; trip = p >= 300
        back = fam == "snare" or any(w in nm for w in CLAPS)
        if P.get("ramp") and fam == "cymbal" and "Crash" not in nm and at and (100 <= p < 300 or trip or "Roll" in nm):
            r = list(row); ramp(r, row, at); out[p] = "".join(r); continue
        if P["jit"] == 0 and fam == "cymbal" and len({V[row[i]] for i in at if V[row[i]] > .35}) > 1: out[p] = row; continue # a machine's hats already stepped in with accents
        if kind in ("shaker", "tamb"): what = "pulse" if len(at) > 4 * bars else "accent" # a tambourine on 2 and 4 is an accent: it keeps its level
        elif kind == "perc": what = "line" if P.get("line") and len(at) >= 2 * bars else "hand" # a machine kit's cowbell, clave, congas: accented lines that move
        elif fam == "cymbal" and "Crash" not in nm and len(at) >= 2 * bars: what = "ohat" if "Open" in nm and not P.get("openkeeps") else "hat"
        elif P.get("line") and p < 100 and len(at) >= 2 * bars and (KITPADS[kit][2][q][1] == "perc" and kind == "kit" or any(w in nm for w in ("Side Stick", "Rim"))): what = "line"
        elif P.get("tomline") and fam == "tom" and p < 100 and sum(1 for i in at if i < steps - 16) >= 2 * max(1, bars - 1): what = "tomline" # a tom that plays a line (a tumbao), not a fill
        elif back and P["back"]: what = "back"
        elif P.get("kick") and fam == "kick" and p < 100 and len(at) >= 2 * bars: what = "kick"
        else: out[p] = row; continue # kick, toms, crash, pedal hat, risers (and a machine's snare and clap): as written
        rnd = random.Random(num * 7919 + p * 31 + 13); r = list(row); shaped = len({row[i] for i in at if V[row[i]] > .35}) > 1
        lw = walk(song * 131 + LIMB.get(what, 9), steps * 2, P["wander"][1]) if P.get("wander") and vary and what in LIMB else None
        for i in at:
            v = V[row[i]]; s = i / 1.5 if trip else i; b = min(bars - 1, int(s // 16)); pos = int(s) % 4; beat = int(s) % 16 // 4
            mood = 1 + bw[int(s)] + lw[int(s)] if lw else 1.0 # the player's strength rises and falls over a bar or two, all limbs and each its own
            if what == "back" and v <= .35 and P.get("ghostvar") and s == int(s): # ghost notes: no two alike, softest just before the backbeat
                k = int(s) % 8; f = (.78 if k == 3 else .88 if k == 5 else 1.06 if k in (6, 7) else 1.0) * (1 + vary * .22 * rnd.uniform(-1, 1))
                r[i] = digit(min(.4, max(.12, v * f * mood * P["ghostvar"]))); continue
            if what in ("hat", "back", "kick") and v <= .35: continue # a ghost stays a ghost
            if what == "back":
                if int(s) % 8 != 4 or s != int(s): continue
                f = P["back"][int(s) % 16 // 8]
            elif what == "ohat": f = P.get("ohat", P["beat"])[beat]
            elif what == "accent": f = 1.0
            elif what == "hand": f = (P.get("hand", HAND)[pos] if s == int(s) else P.get("hand", HAND)[1]) * P.get("move", {}).get(bars, (1.0,) * bars)[b] # hand drums phrase for themselves: no accent cycle
            elif what == "tomline":
                k = sum(1 for j in at if j < i and j // 16 == b); f = P["tomline"][k % 4] * arc[b]
            elif what == "line": # the bar's first stroke leads, the rest step down and back up in turn (whatever the places), and the bars move
                k = sum(1 for j in at if j < i and (j / 1.5 if trip else j) // 16 == b); f = P["line"][k % 4] * P["move"].get(bars, (1.0,) * bars)[b]
            elif what == "pulse": f = PULSE[pos] * P["beat"][beat] if s == int(s) else PULSE[1]
            elif what == "kick":
                f = P["kick"][0 if int(s) % 16 == 0 else 1 if pos == 0 else 2 if pos == 2 else 3] if s == int(s) else P["kick"][3]
                if P.get("feet"): f *= P["beat"][beat] * (P["feet"] if "Kick 2" in nm else 1) # two feet: the run follows the bar, the weaker foot a little softer
            elif P.get("swingride") and swing < 0 and "Ride" in nm and s == int(s): # absolute: the written 2-and-4 accent and loud skip note give way
                top = max(V[row[j]] for j in at) / max(P["swingride"]); f = top * P["swingride"][2 if pos else 1 if beat % 2 else 0] / v
            elif "hat16" in P: f = P["hat16"][int(s) % 16] if s == int(s) else P["hat16"][1]
            elif P.get("shape") and shaped: f = P["beat"][beat] # written with accents already: they stay, the bar's accent cycle on top
            else: f = P["hat"][pos] * P["beat"][beat] if s == int(s) else P["hat"][1]
            nv = v * f * arc[b] * mood + vary * (P.get("kickjit", P["jit"]) if what == "kick" else P["jit"]) * rnd.uniform(-1, 1) * v
            if what == "tomline" and i >= steps - 16 and sum(1 for j in at if j >= steps - 16) < 3: continue # the last bar's fill notes stay
            if what in ("pulse", "hand", "accent", "line", "tomline"): nv = min(nv, v) # never louder than written
            r[i] = digit(min(1, max(.1, nv)))
        out[p] = "".join(r)
    if out != parts and num in CHANGES: CHANGES[num].append(PLAYED.get(kit, "programmed accents"))
    return (num, kit, name, bpm, swing, steps, out)
# Stage 1, the break and hip-hop kits: a drummer's hands. Hats on the beat lead, the "and" and the sixteenths between are softer, by
# the ratios real funk and hip-hop drummers play (Groove MIDI Dataset: funk "e" .54, "and" .72, "a" .59; hip-hop .52, .72, .47),
# a little less deep for the programmed DnB. Hats already written with accents keep their shape. The kick leans on the one,
# the backbeat varies a little, bars breathe; percussion is never louder than written.
DRUMMER = dict(beat=(1.0, .9, .96, .88), back=(.94, 1.0), kick=(1.0, .96, .93, .9), arc={2: (1.0, .92), 4: (1.0, .92, .97, 1.0)}, shape=True)
PLAYER.update({
    3: dict(DRUMMER, hat=(1.0, .75, .88, .75), jit=.04),    # DnB
    4: dict(DRUMMER, hat=(1.0, .66, .8, .68), jit=.06),     # Jungle
    9: dict(DRUMMER, hat=(.92, .46, .7, .5), beat=(1.0, .86, .95, .84), back=(.94, 1.0), kick=(1.0, .88, .82, .76), jit=.05, kickjit=.06, wander=(.08, .07), ghostvar=.8), # Breakbeat (1.0.13: Eetu, more natural, then "improve dynamics a bit")
    5: dict(DRUMMER, hat=(1.0, .62, .76, .56), jit=.07),    # Hip-Hop
    10: dict(DRUMMER, hat=(1.0, .62, .76, .56), jit=.07)})  # Lo-fi Chill
# The live kits: GM Acoustic a rock drummer (GMD rock: "e" .61, "and" .79, "a" .75); Metal tight, the cymbal hand accenting the beat,
# the double bass two feet (Eetu on Metal Double Bass: "too monotonous, not enough flow and movement"; it was one velocity all the
# way): the beat leads, the "and" and the sixteenths between a little softer, the left foot some 5 % under the right, no two strokes
# alike (6 %), the run following the bar's accent cycle; half-open hats keeping time like closed ones; Jazz: on a swung ride the
# quarter notes nearly even, 2 and 4 a touch over 1 and 3, the skip note softer than the beat (it was louder), the feathered
# kick and the hat foot as written, brush grooves (hand-made in 1.0.11) untouched.
PLAYER.update({
    20: dict(DRUMMER, hat=(1.0, .72, .82, .72), jit=.06),
    22: dict(DRUMMER, hat=(1.0, .72, .8, .72), beat=(1.0, .95, .98, .94), kick=(1.0, 1.0, .96, .92), feet=.95, kickjit=.06, back=(.96, 1.0), arc={2: (1.0, .96), 4: (1.0, .96, .98, 1.0)},
         jit=.03, openkeeps=True),
    21: dict(DRUMMER, hat=(1.0, .8, .88, .8), kick=None, back=None, jit=.06, swingride=(.82, .92, .66), hand=(1.0, .58, .8, .58), tomline=(1.0, .72, .84, .7))})
# Jazz's Latin grooves (Eetu on the live-kit demo, Jazz Mambo at 2:45: "the rapid bongos are too much, tone them down in emphasis and add
# more dynamics"): the bell's sixteenth pickups and the tumbao on the low tom were near the bell's beats in level. A bell player leans
# on the beat and touches the pickups; the tumbao's first stroke leads. Never louder than written.
LEAN[20] = 3 # GM Acoustic: between rock (2.5) and soul (2.9); it was 5.4 from the engine's lean
# B2, never a third hand (acoustic kits): where three hands would play at once, the drummer leaves out what matters least: a
# ghost stroke first, then the hat or ride (the hand goes to the crash, the tom or the snare), then a tom. A roll takes both.
LIMBS_KITS = (20, 21, 22)
def limb_of(kit, pad):
    name, role, beads = (KITPADS[kit][2][pad][:3] if pad < len(KITPADS[kit][2]) else ("", "", False))
    if "Pedal Hat" in name or "Foot Hat" in name: return "foot"
    if role == "hat" and beads: return "perc"
    if any(w in name for w in ("Rim", "Side Stick", "Cross Stick", "Stick Click")): return "rim"
    return role if role in ("kick", "snare", "clap", "hat", "ohat", "ride", "cym", "tom") else "perc"
def two_hands(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit not in LIMBS_KITS or any(200 <= p < 300 for p in parts): return g
    at = collections.defaultdict(list)
    for p, row in parts.items():
        l = limb_of(kit, p % 100)
        if l not in ("snare", "rim", "hat", "ohat", "ride", "cym", "tom"): continue
        for i, c in enumerate(row):
            if c not in V: continue
            v = V[c]; pos = i / 1.5 if p >= 300 else i
            keep = 1 if l in ("snare", "rim") and v <= .47 else 5 if l == "cym" else 4 if l in ("snare", "rim") and p < 100 and i % 8 == 4 else 3 if l in ("snare", "rim", "tom") else 2
            at[round(pos * 6)].append((keep + v / 10, p, i, 2 if 100 <= p < 200 else 1))
    out = {p: list(r) for p, r in parts.items()}; gone = 0
    for k, hs in at.items():
        hs.sort(); n = sum(h[3] for h in hs)
        while n > 2 and len(hs) > 1:
            keep, p, i, w = hs.pop(0); out[p][i] = "-"; n -= w; gone += 1
    if not gone: return g
    if num in CHANGES: CHANGES[num].append("two hands: %d stroke%s a third hand would have played left out" % (gone, "s" if gone > 1 else ""))
    return (num, kit, name, bpm, swing, steps, {p: "".join(r) for p, r in out.items()})
# B2, ghost notes where the genre has them: a soft snare stroke where the hands are free, around the backbeat, so the main groove
# carries the share real drummers play (hip-hop 27 % of snare notes; funk about half, the chopped-break kits a third here).
# Bar 1 states the groove; the ghosts come in the bars after it and move from bar to bar. Only where a groove has fewer.
GHOST = {5: (.2, (7, 15, 9, 13)), 10: (.2, (7, 15, 13, 9)), 3: (.3, (7, 15, 9, 3)), 9: (.35, (7, 11, 15, 3, 9)), 4: (.35, (7, 11, 15, 3, 9)), 20: (.15, (7, 15, 11, 3))}
HANDS_ROLES = ("snare", "clap", "hat", "ohat", "ride", "cym", "tom")
def ghosts(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit not in GHOST or steps % 16: return g
    label = FAMILY.get(num, (num, ""))[1]
    if label in ("Sparse", "Intro", "Break", "Half time") or num in SPECIAL_FILL: return g # 1.0.13 (B5): Accents keeps its ghosts
    floor, places = GHOST[kit]; roles = KITPADS[kit][2]; bars = steps // 16
    role = lambda p: roles[p % 100][1] if p % 100 < len(roles) else ""
    sn = [p for p in parts if p < 100 and family(kit, p) == "snare" and role(p) == "snare"]
    back = [p for p in sn if sum(parts[p][i] in V and V[parts[p][i]] > .35 for i in range(4, steps, 8)) >= bars] # the row that plays 2 and 4
    if not back: return g
    snare = max(back, key=lambda p: sum(parts[p][i] in V for i in range(4, steps, 8)))
    hits = lambda p: [i for i, c in enumerate(parts[p]) if c in V]
    notes = [i for p in sn + [q for q in parts if q < 100 and role(q) == "clap"] for i in hits(p)]
    gh = sum(1 for p in sn for i in hits(p) if V[parts[p][i]] <= .47 and i % 16 not in (4, 12))
    if not notes or gh / len(notes) >= floor: return g
    row = list(parts[snare]); added = 0
    hats = [p for p in parts if p < 100 and role(p) == "hat" and kind_of(kit, p) == "kit"]
    for b in list(range(1, bars)) + [0]:
        if (gh + added) / (len(notes) + added) >= floor: break
        for n in range(len(places)):
            i = b * 16 + places[(n + b) % len(places)]
            if b == bars - 1 and i % 16 >= 12: continue # the last beat sets up the next phrase: as written
            if any(p < 300 and parts[p][i] in V and role(p) in ("snare", "clap") for p in parts): continue
            busy = sum(1 for p in parts if p < 300 and role(p) in HANDS_ROLES and kind_of(kit, p % 100) == "kit" and parts[p][i] in V)
            near = any(p < 300 and role(p) == "tom" and any(parts[p][j] in V for j in (i - 1, i, i + 1) if 0 <= j < steps) for p in parts)
            fast = bpm > 125 and any(all(parts[h][j] in V for j in (i - 1, i, i + 1) if 0 <= j < steps) for h in hats) # sixteenth hats at speed take both hands
            if busy > 1 or near or fast: continue
            row[i] = "3"; added += 1; break
    if not added: return g
    out = dict(parts); out[snare] = "".join(row)
    if num in CHANGES: CHANGES[num].append("ghost notes on the snare where the hands are free")
    return (num, kit, name, bpm, swing, steps, out)
PLAYED = {0: "played by a producer's hand: hat accents on the \"and\", an accent cycle across the bar, bars that breathe, percussion softer between its accents",
          6: "programmed accents: hats on the beat, sixteenths soft, rolls that rise; percussion softer between its accents",
          **{k: "programmed accents on the hats; percussion lines accented, softer between, moving from bar to bar" for k in (1, 2, 7, 8)},
          **{k: "played by a drummer's hands: hats lead on the beat, the backbeat and kick vary a little, bars that breathe; percussion softer between its accents" for k in (3, 4, 5, 10, 20)},
          9: "played by a funk drummer: hats lead on the beat, the strength rising and falling over a bar or two, ghost notes no two alike, each hand and the foot a few ms off the grid in its own way",
          22: "played by a metal drummer: the cymbal hand accents the beat, the double bass two feet that differ in strength and time, bars that breathe a little",
          21: "played by a jazz drummer: ride quarter notes nearly even, 2 and 4 a touch over, the skip note softer than the beat"}
# 1.0.13 (Eetu on Keherwa in the layering demo: "the tablas/toms are not dynamic enough, make them more like human playing"): the hand
# drums had two levels, the written strokes and ghost taps all at .2, the same in every bar. A hand drummer's soft strokes are not one
# level: the hand comes off an open stroke softer, grows into the next one, a run of taps swells towards where it is going, no two the
# same; the open strokes lean on the bar's one and follow the player's strength, which rises and falls over a bar or two (walk(), as
# Breakbeat's); the shakers move with it but never above their written level.
HANDPLAY = {12: 1.0, 13: 1.0, 14: 1.1, 15: 1.2, 16: .7, 17: .8, 18: .7} # how far each kit's player moves (Indian the most: tabla is all touch)
SHAKE = ((1.0, .85, .78, 1.0), (.9, .85, .84, .92), (.96, .85, .78, 1.0), (.88, .92, .84, 1.1))  # by beat, by sixteenth
GUIRO = ((1.0, .8, .66, .8), (.92, .8, .7, .84), (.97, .8, .66, .8), (.9, .8, .72, .88))       # the long scrape on the beat, the two short ones under it
def handplay(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit not in HANDPLAY or steps % 16: return g
    label = FAMILY.get(num, (num, ""))[1]
    if label == "Accents": return g
    amt = HANDPLAY[kit]; vary = 0 if label == "Tight" else 1; bars = steps // 16
    body = walk(num * 389 + 7, steps * 2, .08 * amt) if vary else [0.0] * (steps * 2)
    pads = KITPADS[kit][2]; out = dict(parts); changed = False
    drums = [p for p in parts if p < 300 and p % 100 < len(pads) and kind_of(kit, p % 100) in ("perc", "anchor") and pads[p % 100][3] in (4, 11, 13)]
    groups = {}
    for p in drums: groups.setdefault(next((tuple(sorted(g_)) for g_ in ONE_HAND.get(kit, []) if p % 100 in g_), (p % 100,)), []).append(p)
    for gi, (key, rows) in enumerate(sorted(groups.items())):
        lw = walk(num * 613 + gi * 31 + 3, steps * 2, .05 * amt) if vary else [0.0] * (steps * 2)
        rnd = random.Random(num * 7349 + gi * 17 + 1)
        strokes = sorted((i / 1.5 if p >= 300 else i, p, i) for p in rows for i, c in enumerate(parts[p]) if c in V)
        for n, (t, p, i) in enumerate(strokes):
            v = V[parts[p][i]]; mood = 1 + body[int(t)] + lw[int(t)]
            prev = strokes[n - 1] if n else None; nxt = strokes[n + 1] if n + 1 < len(strokes) else None
            if v >= .5: # an open stroke: the bar's one a touch over, the player's strength, a little difference each time
                f = (1.06 if int(t) % 16 == 0 else 1.0) * mood * (1 + vary * .08 * amt * rnd.uniform(-1, 1))
                nv = min(1.0, max(.45, v * f))
            else: # a tap: off an open stroke softer, into one stronger, a run of taps swelling towards the next open stroke
                f = 1.0
                if prev and V[parts[prev[1]][prev[2]]] >= .5 and t - prev[0] <= 1.01: f *= .7
                if nxt and V[parts[nxt[1]][nxt[2]]] >= .5 and nxt[0] - t <= 1.01: f *= 1.5
                run_to = next((m for m in range(n + 1, len(strokes)) if V[parts[strokes[m][1]][strokes[m][2]]] >= .5), None)
                run_from = max((m for m in range(n) if V[parts[strokes[m][1]][strokes[m][2]]] >= .5), default=None)
                if run_to is not None and run_from is not None and run_to - run_from > 3: f *= .75 + .8 * (n - run_from) / (run_to - run_from)
                f *= mood * (1 + vary * .35 * amt * rnd.uniform(-1, 1))
                nv = min(.45, max(.1, max(v, .24) * f)) # the 1.0.11 taps sat at .2, a shade under a hand's light touch
            r = out[p]; out[p] = r[:i] + digit(nv) + r[i + 1:]
    for p in parts: # shakers and rattles: moved by the player's strength, never above what is written
        if p >= 300 or p % 100 >= len(pads): continue
        kind = kind_of(kit, p % 100); at = [i for i, c in enumerate(parts[p]) if c in V]; r = list(parts[p])
        if not at or kind not in ("shaker", "perc") or p in drums: continue
        rnd = random.Random(num * 2671 + p); top = max(V[parts[p][i]] for i in at)
        for i in at:
            v = V[parts[p][i]]; beat, pos = i % 16 // 4, i % 4; in_bar = sum(1 for j in at if j // 16 == i // 16)
            if kind == "shaker": # 1.0.13 (Eetu: "more of a human sound"): an arm leans on the one and the three, passes lightly over the "and" and swings into the next beat; it was strong, weak, strong, weak
                f = (GUIRO if "Guiro" in pads[p % 100][0] else SHAKE)[beat][pos] if in_bar > 4 else 1.0
            else: # bells, clave, blocks: the bar's first stroke leads, the others step under it and lean towards the next bar
                k = sum(1 for j in at if j // 16 == i // 16 and j < i); f = 1.0 if k == 0 or in_bar < 3 else (.84, .94)[k % 2 == 0] if k < in_bar - 1 else .9
            r[i] = digit(min(top if v < .5 and kind == "shaker" else v, max(.1, v * f * (1 + vary * body[i]) * (1 + vary * .07 * rnd.uniform(-1, 1)))))
        out[p] = "".join(r)
    if out != parts:
        if num in CHANGES: CHANGES[num].append("played by a hand drummer: taps that grow into the open strokes and come off them, the strength rising and falling over the bars" if kit < 16 else "the players' strength rising and falling over the bars")
        return (num, kit, name, bpm, swing, steps, out)
    return g
# Stage 3 (long-run C1): the families stepped in loudness the way a drummer plays them. A Sparse groove is played softer, a Busy one and a
# Crash in one harder, most of all on the hats, ride and percussion (the kick and snare keep their top, so the limiter takes no more).
# Against their base groove, Sparse -0.2 -> -1.3, Busy +0.1 -> +0.7, Crash in +0.1 -> +0.5 LU (Intro -2.6, Break -2.9, Half time -1.9 already were);
# the steps are big because velocities are written in tenths. The limiter takes no more (90th percentile +0.3 dB in Busy).
FAMILY_LEVEL = {"Sparse": (.86, .86), "Busy": (1.06, 1.22), "Crash in": (1.05, 1.26)} # (kick, snare and clap; everything else)
# 1.0.13 (long run, B4): a song's sections in order, measured as each loop's loudness with its gaps (K-weighted, ungated, like
# short-term loudness; the gated kind reads a kick-only intro as loud as the groove): the intro the lightest, under the Sparse verse,
# the break and the half-time section under the main. Before: 112 of 284 intros were within 2 dB of their main, 94 louder than or
# level with their Sparse, 100 of 293 breaks within 1 dB of the main, 13 half-time sections over it. A programmed intro keeps its
# kick at the main's level (a DJ mixes on it); a drummer plays the whole intro softer.
FAMILY_LEVEL.update({"Intro": (.8, .8), "Break": (.8, .8), "Half time": (.9, .9)})
PROGRAMMED_LEVEL = {"Intro": (1.0, .8), "Sparse": (1.0, .86)} # 1.0.13 (B4): a producer's kick is the same in every section; the parts around it come and go
def familylevel(g):
    num, kit, name, bpm, swing, steps, parts = g
    label = FAMILY.get(num, (num, ""))[1]
    if label not in FAMILY_LEVEL: return g
    hard, rest = PROGRAMMED_LEVEL[label] if kit in (0, 1, 2, 6, 7, 8, 19) and label in PROGRAMMED_LEVEL else FAMILY_LEVEL[label]; pads = KITPADS[kit][2]; out = {}
    for p, row in parts.items():
        q = p % 100; f = hard if q < len(pads) and (family(kit, q) in ("kick", "snare") or pads[q][1] == "clap") else rest
        out[p] = "".join(digit(min(1.0, max(.1, V[c] * f))) if c in V else c for c in row)
    return (num, kit, name, bpm, swing, steps, out)
# ---------------------------------------------------------------- 1.0.13 (long run, B3): phrases, and the crash where a section starts
# A drummer states the groove in bar 1, changes a note or two in bars 2 and 3 (an open hat, a kick pickup, a ghost moved) and sets up
# the next phrase in bar 4 (an open hat, a pickup, a drag into the one): in live genres no two neighbouring bars are the same, yet
# they are nearly. Measured before: 96 of 191 intros, 62 breaks and 21 main grooves of the live kits played one bar over and over.
# Machine genres change by parts entering and leaving every 4 or 8 bars (the families do that in a song), so their bars stay as
# programmed; the orchestral and the cinematic kit keep their ostinati and only set up the next phrase. A hand drummer moves a soft
# stroke and adds a pickup; the timelines (clave, bells, agogo, the cymbals that keep the tala) never move. And a crash comes on the
# one after a fill or a section change (the Crash in variation), not on every pass of a loop: a lone crash on the loop's one goes
# wherever the loop does not end in a fill to land (65 families crashed every two or four bars).
PROGRAMMED = (0, 1, 2, 6, 7, 8, 19)
OSTINATO = (16, 18)
PHRASE_OPS = {5: ("kick", "ghost", "ohat"), 10: ("kick", "ghost", "ohat"), 3: ("ghost", "kick", "ohat"), 4: ("ghost", "kick", "ohat"), 9: ("ghost", "kick", "ohat"),
              11: ("ohat", "kick", "ghost"), 20: ("ohat", "kick", "ghost"), 21: ("kick", "comp", "ghost"), 22: ("kick", "ghost")}  # bars 2 and 3, most idiomatic first
SETUP_OPS = {5: ("kick", "ohat", "drag"), 10: ("kick", "ohat", "drag"), 3: ("drag", "ohat", "kick"), 4: ("ruff", "drag", "ohat", "kick"), 9: ("ruff", "drag", "ohat", "kick"),
             11: ("ohat", "drag", "kick"), 20: ("ohat", "drag", "kick"), 21: ("drag", "comp", "kick"), 22: ("drag", "kick")}  # bar 4
def bar_notes(parts, b, half=False):
    out = set()
    for p, r in parts.items():
        w = 24 if p >= 300 else 16
        for i in range(b * w, min(len(r), (b + 1) * w)):
            if r[i] in V and (not half or i % w >= w // 2): out.add((p % 100, (i % w) * 16 / w))
    return frozenset(out)
def ends_in_fill(kit, parts):
    return any(any(c in V for c in r[len(r) - (12 if p >= 300 else 8):]) for p, r in parts.items() if 100 <= p < 200 or p >= 300 or family(kit, p % 100) == "tom")
def phrase(g):
    num, kit, name, bpm, swing, steps, parts = g
    label = FAMILY.get(num, (num, ""))[1]
    if label == "Fill" or num in SPECIAL_FILL or steps % 16 or any(w in name for w in ("Fill", "Roll", "Waltz")): return g
    pads = KITPADS[kit][2]; log = []; v = dict(parts)
    if label != "Crash in" and not ends_in_fill(kit, v): # the crash on every pass of the loop: left to Crash in
        lone = [p for p, r in v.items() if p < 100 and p < len(pads) and any(w in pads[p][0] for w in ("Crash", "China", "Splash", "Clash")) and [i for i, c in enumerate(r) if c in V] == [0]]
        for p in lone: del v[p]
        if lone: log.append("the crash on the one left to the Crash in variation, for where a section starts")
    bars = steps // 16; tri = swing < 0; fam = FAMILY.get(num, (num, ""))[0]
    if kit in PROGRAMMED or bars < 2 or any(200 <= p < 300 for p in v) or kit == 21 and any(32 <= p % 100 < 48 for p in list(v) + list(MAINPARTS.get(fam, {}))): # brushes (bank C) stay as made by hand, in every section of their family
        return g if not log else (num, kit, name, bpm, swing, steps, v)
    drum = kit < 12 or kit >= 20; role = lambda p: pads[p % 100][1] if p % 100 < len(pads) else ""
    nm = lambda p: pads[p % 100][0] if p % 100 < len(pads) else ""
    hands = lambda w, i: sum(1 for p, r in w.items() if p < 100 and limb_of(kit, p) in ("snare", "rim", "clap", "hat", "ohat", "ride", "cym", "tom") and r[i] in V)
    def snare_row(w):
        sn = [p for p in w if p < 100 and family(kit, p) == "snare" and role(p) == "snare" and sum(w[p][i] in V and V[w[p][i]] > .47 for i in range(4, steps, 8)) >= 1]
        return max(sn, key=lambda p: sum(w[p][i] in V for i in range(4, steps, 8)), default=None)
    def op_ohat(w, b, places):
        if CHAT not in w or kind_of(kit, CHAT) != "kit" or OHAT >= len(pads) or role(OHAT) != "ohat": return None
        for a in places:
            i = b * 16 + a
            if w[CHAT][i] in V and w.get(OHAT, "-" * steps)[i] not in V:
                u = dict(w); c = w[CHAT][i]; u[CHAT] = put(w[CHAT], i, "-"); u[OHAT] = put(w.get(OHAT, "-" * steps), i, c if V[c] > .35 else "o"); return u
    def op_kick(w, b, places):
        if KICK not in w: return None
        k = w[KICK]
        for a in places:
            i = b * 16 + a
            if any(k[j] in V for j in (i - 1, i, i + 1) if 0 <= j < steps): continue
            if any(p < 100 and (family(kit, p) == "snare" or role(p) == "clap") and w[p][i] in V and V[w[p][i]] > .47 for p in w): continue
            u = dict(w); u[KICK] = put(k, i, "o"); return u
    def op_ghost(w, b):
        p = snare_row(w)
        if p is None: return None
        r = w[p]
        for i in [i for i in range(b * 16, b * 16 + 16) if r[i] in V and V[r[i]] <= .47 and i % 8 != 4]:
            for d in (1, -1, 2, -2):
                j = i + d
                if not b * 16 <= j < b * 16 + 16 or j % 8 == 4 or r[j] != "-" or (tri and j % 4 == 1): continue
                if any(q < 100 and (role(q) in ("clap", "tom") or family(kit, q) in ("snare", "tom")) and w[q][j] in V for q in w) or hands(w, j) > 1: continue
                u = dict(w); u[p] = put(put(r, i, "-"), j, r[i]); return u
    def op_drag(w, b):
        p = snare_row(w); i = b * 16 + 15
        if p is None or any(w[p][j] in V for j in (i - 1, i)) or hands(w, i) > 1: return None
        if any(q < 300 and family(kit, q % 100) == "tom" and any(w[q][j] in V for j in (i - 2, i - 1, i)) for q in w): return None
        u = dict(w); u[p] = put(w[p], i, "."); return u
    def op_ruff(w, b): # 1.0.13 (B5, chopped breaks): a short roll into the next phrase, three snare strokes or a drag in thirty-seconds
        p = snare_row(w); s = b * 16; three = (fam + b) % 2 == 0; span = (13, 14, 15) if three else (14, 15)
        if p is None or any(w[p][s + a] in V and V[w[p][s + a]] > .47 for a in span): return None
        if any(w[p][s + a] not in V and hands({q: r for q, r in w.items() if q != p}, s + a) > 1 for a in span): return None
        if any(q < 300 and family(kit, q % 100) == "tom" and any(w[q][s + a] in V for a in (12,) + span) for q in w): return None
        u = dict(w)
        if three: u[p] = put(put(put(w[p], s + 13, "."), s + 14, "."), s + 15, "o")
        else: u[p] = put(put(w[p], s + 14, "-"), s + 15, "-"); u[ROLL(p)] = put(put(w.get(ROLL(p), "-" * steps), s + 14, "."), s + 15, "o")
        return u
    def lead(w):
        rows = [p for p in w if p < 100 and kind_of(kit, p) in ("perc", "anchor") and role(p) not in ("cym", "fx", "riser", "hat") and not any(t in nm(p) for t in TIMELINE)]
        return sorted(rows, key=lambda p: -hits(w[p]))
    def group(p): return next((s for s in ONE_HAND.get(kit, []) if p in s), {p})
    def free(w, p, i): return all(w[q][i] not in V for q in w if q < 100 and q in group(p))
    def op_pmove(w, b):
        for p in lead(w)[:2]:
            r = w[p]
            for i in [i for i in range(b * 16, b * 16 + 16) if r[i] in V and V[r[i]] <= .35]:
                for d in (1, -1):
                    j = i + d
                    if b * 16 <= j < b * 16 + 16 and free(w, p, j) and (not tri or j % 4 != 1):
                        u = dict(w); u[p] = put(put(r, i, "-"), j, r[i]); return u
        for p in lead(w)[:3]: # a dense part: one soft stroke left out, a breath
            r = w[p]; soft = [i for i in range(b * 16 + 1, b * 16 + 16) if r[i] in V and V[r[i]] <= .4 and r[i - 1] in V]
            if soft: u = dict(w); u[p] = put(r, soft[len(soft) // 2], "-"); return u
        for p in lead(w)[:1]: # no soft stroke to move: one more, between the strokes
            for a in ((7, 13, 9, 3) if not tri else (7, 11, 3)):
                i = b * 16 + a
                if free(w, p, i) and (i == 0 or w[p][i - 1] not in V or i + 1 >= steps or w[p][i + 1] not in V): u = dict(w); u[p] = put(w[p], i, "2"); return u
    def op_ppick(w, b, low=False):
        rows = lead(w)
        if low: rows = sorted(rows, key=lambda p: (role(p) not in ("kick",), -hits(w[p])))
        for p in rows[:3]:
            for a in ((15, 14, 13) if not tri else (15, 11)):
                i = b * 16 + a
                if free(w, p, i) and w[p][i - 1] not in V: u = dict(w); u[p] = put(w[p], i, "6" if low else "5"); return u
    def change(w, b, setup):
        rnd = random.Random(fam * 7907 + b * 31 + setup)
        if not drum: ops = ("ppick", "pmove", "drop") if setup else ("pmove",)
        else:
            ops = (SETUP_OPS if setup else PHRASE_OPS).get(kit, ("ohat", "kick", "ghost"))
            ops = sorted(ops, key=lambda o: ops.index(o) + 1.6 * rnd.random()) + ["hat", "pmove" if not setup else "ppick"]
        for o in ops:
            if o == "ohat": u = op_ohat(w, b, (14, 15, 13) if setup else (6, 7, 10) if not tri else (7, 11, 6))
            elif o == "kick": u = op_kick(w, b, ((14, 15) if not tri else (15, 14)) if setup else (10, 7) if not tri else (11, 7))
            elif o == "ghost": u = op_ghost(w, b)
            elif o == "drag": u = op_drag(w, b)
            elif o == "ruff": u = op_ruff(w, b)
            elif o == "pmove": u = op_pmove(w, b)
            elif o == "ppick": u = op_ppick(w, b)
            elif o == "drop": # shakers and scrapers alone: they stop for the last eighth, a breath before the one
                u = None
                for p in sorted((p for p in w if p < 100 and role(p) == "hat"), key=lambda p: -hits(w[p]))[:1]:
                    i = b * 16 + 14
                    if sum(w[p][j] in V for j in (i, i + 1)) >= 1 and hits(w[p][b * 16:i]) >= 4: u = dict(w); u[p] = w[p][:i] + "--" + w[p][i + 2:]
            elif o == "hat": # a bar of hats or ride alone (an intro, a break): a skip note on the time-keeping cymbal
                u = None
                for t in [t for t in (CHAT, RIDE) if t in w and kind_of(kit, t) == "kit"][:1]:
                    for a in ((15, 13) if setup else (7, 9)) if not tri else ((15, 11) if setup else (7, 11)):
                        i = b * 16 + a
                        if w[t][i] not in V and hands(w, i) == 0: u = dict(w); u[t] = put(w[t], i, "."); break
            elif o == "comp": # jazz: the left hand comps a soft stroke on the snare, somewhere new
                u = None
                if SNARE < len(pads) and role(SNARE) == "snare":
                    for a in ((15, 11) if setup else (7, 11, 3)) if tri else ((15, 14) if setup else (6, 10, 3)):
                        i = b * 16 + a; r = w.get(SNARE, "-" * steps)
                        if r[i] not in V and r[i - 1] not in V and hands(w, i) <= 1: u = dict(w); u[SNARE] = put(r, i, "."); break
            if u: return u, o
        return None, None
    said = set()
    if kit not in OSTINATO:
        for b in range(1, bars):
            if bar_notes(v, b) == bar_notes(v, b - 1):
                u, o = change(v, b, b == bars - 1)
                if u: v = u; said.add(o)
    if bar_notes(v, bars - 1, True) == bar_notes(v, 0, True): # bar 4 sets up the next phrase
        u, o = (op_ppick(v, bars - 1, True), "ppick") if kit in OSTINATO else change(v, bars - 1, True)
        if u: v = u; said.add(o)
    if kit in (4, 9) and "ruff" not in said and label not in ("Intro", "Break") and not any(100 <= p < 200 for p in v):
        u = op_ruff(v, bars - 1)
        if u: v = u; said.add("ruff")
    if said: log.append("a four-bar phrase: " + ", ".join({"ohat": "an open hat", "kick": "a kick pickup", "ghost": "a ghost note moved", "drag": "a drag into the one", "ruff": "a short snare roll into the next phrase",
                                                          "hat": "a skip note on the hat or ride", "comp": "a comping stroke on the snare", "pmove": "a soft stroke moved or left out", "ppick": "a pickup stroke", "drop": "the shaker stopping for the last eighth"}[o] for o in sorted(said)) +
                        " where a bar repeated the one before, bar 4 setting up the next")
    if v == parts: return g
    if num in CHANGES: CHANGES[num].extend(log)
    return (num, kit, name, bpm, swing, steps, {p: r for p, r in v.items() if hits(r)})
# ---------------------------------------------------------------- 1.0.13: open hats (Eetu on the one-song-per-kit demo)
# "Utilize more open hat in general in many grooves; the use of only closed makes for a monotonous and machine-like sound." Measured
# before: a third of the main grooves had an open hat at all (DnB, Electro and Lo-fi under one in five). A drummer lifts the hat
# where a phrase turns: so wherever two bars go by on the closed hat alone, the second one opens it, on the "and" of four (in a
# live kit's first pair now and then on the "and" of two, the disco bark), and the closed stroke after it goes so it can ring
# until the foot or the next stroke closes it. Machine kits get it as a producer would step it in: the same place every two bars.
# Not in the Intro (thin on purpose), Open hats, Ride, fills, the jazz kit (its foot keeps two and four) or the brushed grooves.
OPEN_SKIP = ("Intro", "Open hats", "Ride", "Fill")
def openhats(g):
    num, kit, name, bpm, swing, steps, parts = g
    fam, label = FAMILY.get(num, (num, ""))
    drum = kit < 12 or kit >= 20; pads = KITPADS[kit][2]
    if not drum or kit == 21 or label in OPEN_SKIP or num in SPECIAL_FILL or steps % 16 or steps < 32 or any(w in name for w in ("Fill", "Roll", "Waltz")): return g
    if CHAT not in parts or kind_of(kit, CHAT) != "kit" or OHAT >= len(pads) or pads[OHAT][1] != "ohat": return g
    if any(200 <= p < 300 for p in parts) or any("Brush" in pads[p % 100][0] for p in parts if p % 100 < len(pads)): return g
    v = dict(parts); bars = steps // 16; tri = swing < 0
    if hits(v[CHAT]) < 3 * bars: return g # a hat that only marks the beat now and then: nothing to open
    role = lambda p: pads[p % 100][1] if p % 100 < len(pads) else ""
    def busy(i): # a cymbal or both hands already there, or a fill around it (toms, rolls, triplets: the hands are on the drums)
        if any(p < 100 and role(p) in ("cym", "ride") and v[p][i] in V for p in v if p != CHAT): return True
        lo, hi = i - 2, min(steps, i + 2)
        for p, r in v.items():
            if p >= 100 or role(p) == "tom" or family(kit, p % 100) == "tom":
                a, z = (lo * 3 // 2, hi * 3 // 2) if p >= 300 else (lo, hi)
                if any(c in V for c in r[max(0, a):z]): return True
        return sum(1 for p, r in v.items() if p < 100 and p != CHAT and limb_of(kit, p) in ("snare", "rim", "clap", "hat", "ohat", "ride", "cym", "tom") and r[i] in V) > 1
    rnd = random.Random(fam * 7919 + 17); added = 0
    o = v.get(OHAT, "-" * steps)
    for u in range(0, bars - 1, 2):
        if any(o[i] in V for i in range(u * 16, u * 16 + 32)): continue
        b = u + 1; last = b == bars - 1
        places = (14, 10) if kit in PROGRAMMED or last or rnd.random() < .7 else (6, 14)
        if tri: places = (15, 11) if places[0] == 14 else (7, 15)
        for a in places:
            i = b * 16 + a
            if busy(i): continue
            c = v[CHAT][i]
            vel = min(.8, max(.5, V[c] if c in V else .6))
            o = put(o, i, digit(vel)); v[CHAT] = put(v[CHAT], i, "-")
            if i + 1 < steps and v[CHAT][i + 1] in V and (i + 1) % 4: v[CHAT] = put(v[CHAT], i + 1, "-") # let it ring into the next beat
            added += 1; break
    if not added: return g
    v[OHAT] = o
    if num in CHANGES: CHANGES[num].append("an open hat where two bars went by on the closed hat alone")
    return (num, kit, name, bpm, swing, steps, v)
MAINPARTS = {g[0]: g[6] for g in GROOVES if g[0] < 4096}
GROOVES[:] = [familylevel(handplay(player(openhats(phrase(ghosts(two_hands(g))))))) for g in GROOVES]

# ---------------------------------------------------------------- 1.0.13 (Eetu on the reel's percussion kits): the hands
# "Many of these instruments are played directly with hands, and that feel of five finger/palm/backhand differing touches is not there,
# too robotic." The kits' hand drums are now the Hand model with a pad for each touch, and here the strokes find their hands:
# - A hand drummer's hands never stop: between the open strokes, slaps and basses they rock on the skin. The conga plays its marcha
#   (heel on the beat, fingertips between: heel, tips, slap, tips, heel, tips, open, open), the bongos the martillo's finger taps, the
#   darbuka its left hand's ka, the tabla ti against te, the tombak rolls five fingers (riz). These are light: 10 to 18 dB under the
#   open strokes, growing into them, and a stroke that should ring keeps the step after it free.
# - Phrases end on something only a hand does: the back of the hand on its way up, or all five fingers rolled into the one.
# - A flam now and then: the other hand lands some 26 ms before an accent (a row of its own with that push, EXTRA).
# - The two hands differ: the left, on the sixteenths between the eighths, is a little softer and later, and every player has a clock of
#   their own that wanders over a beat or two (a row marked ^player, see readGroove).
# - The lilt of the style, measured as each sixteenth's place against the beat in the Groove MIDI Dataset (medians of 41 Latin, 7
#   Afro-Cuban, 13 Afrobeat, 2 highlife and 1 Middle Eastern takes at up to 130 BPM; measured only): samba's third and fourth
#   sixteenths come 0.06 to 0.17 early, Afro-Cuban's 0.06 to 0.09, Afrobeat's second and fourth late, highlife's third early.
LILTS = [("none", 0, 0, 0), ("samba", -.02, -.09, -.13), ("Afro-Cuban", -.04, -.07, -.09), ("bossa", -.02, -.02, -.05), ("Afrobeat", .08, -.03, .04),
         ("highlife", .04, -.06, -.04), ("Middle Eastern", -.02, -.02, .03), ("Indian", .04, -.01, .05)]
def lilt_of(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit not in HAND_KITS or swing < 0: return 0
    if kit == 12: return 1 if "Samba" in name else 3 if "Bossa" in name else 2
    if kit == 13: return 0 if "Amapiano" in name else 5 if any(w in name for w in ("Highlife", "Soukous")) else 4
    if kit == 14: return 6
    return 7 if swing == 0 else 0
# each drum: its player, the pads of its strokes, the pads its light touches fall on (right hand, left hand; the conga: heel, tips), how much
# of the room between the strokes they fill, the strokes that ring on, the pads that end a phrase (bar 2, bar 4)
TOUCHES = {12: [dict(who=1, pads=(0, 1, 2, 32), also=(3, 4), heel=33, tips=34, fill=.9, ring=(), end=(36, 37), flam=(0, 2)), dict(who=2, pads=(5, 6), tips=35, left=35, fill=.45, ring=(), flam=(5, 6))],
           13: [dict(who=1, pads=(0, 1, 2), tips=32, left=32, fill=.4, ring=(0,), end=(35, None), flam=(1, 2)), dict(who=2, pads=(24, 25, 26), tips=34, left=34, fill=.4, ring=(24,), flam=(25, 26)),
                dict(who=3, pads=(10, 11), tips=33, left=33, fill=.35, ring=(10, 11)), dict(who=4, pads=(21,), flam=(21,)), dict(who=5, pads=(29, 30))],
           14: [dict(who=1, pads=(0, 1, 2, 3, 21, 22), tips=32, left=2, fill=.4, ring=(0, 22), half=2, flam=(1, 3)), dict(who=2, pads=(5, 6)), dict(who=3, pads=(7, 27), tips=27, left=35, fill=.4, ring=(7,), half=35, flam=(27,)),
                dict(who=4, pads=(8, 26), tips=33, left=33, fill=.35, ring=(8,), flam=(26,)), dict(who=5, pads=(23, 24), tips=24, left=24, fill=.3, ring=(23,), roll=34, end=(None, 34), flam=(24,)), dict(who=6, pads=(17,))],
           15: [dict(who=1, pads=(0, 1, 2, 3), tips=2, left=32, fill=.3, ring=(3,), flam=(2,)), dict(who=2, pads=(4, 5, 6)), dict(who=3, pads=(7,)), dict(who=4, pads=(8,), accent=33, flam=(8, 33)), dict(who=5, pads=(10, 11), tips=34, left=34, fill=.3, ring=()),
                dict(who=5, pads=(9,)), dict(who=6, pads=(12, 13), left=13), dict(who=7, pads=(14, 28), flam=(14,)), dict(who=8, pads=(21,)), dict(who=8, pads=(26, 27))]}
PLAYERS = {k: {p: d["who"] for d in ds for p in d["pads"] + tuple(x for x in (d.get("heel"), d.get("tips"), d.get("left"), d.get("roll"), d.get("accent"), d.get("half")) + tuple(d.get("end", ())) if x)} for k, ds in TOUCHES.items()}
FILLMORE = {"Sparse": .35, "Intro": .5, "Break": .6, "Busy": 1.25, "Ghost notes": 1.3}
EXTRA = {} # groove number -> rows that sit off the grid: (pad, push in ms, drift in ms, row): the first stroke of a flam, the left hand's half of a roll
def touches(g):
    num, kit, name, bpm, swing, steps, parts = g
    if kit not in TOUCHES or steps % 16: return g
    fam, label = FAMILY.get(num, (num, "")); more = FILLMORE.get(label, 1.0); bars = steps // 16; out = dict(parts); extra = []
    blank = "-" * steps
    def write(p, i, v): out[p] = put(out.get(p, blank), i, digit(v))
    def clear(p, i): out[p] = put(out[p], i, "-")
    for d in TOUCHES[kit]:
        rows = [p for p in out if p < 200 and p % 100 in d["pads"] + d.get("also", ()) and hits(out[p])]
        if not any(p % 100 in d["pads"] for p in rows): continue
        rnd = random.Random(fam * 977 + d["who"]); lane = {}
        for p in rows:
            for i, c in enumerate(out[p]):
                if c in V and V[c] > lane.get(i, (0, 0))[1]: lane[i] = (p, V[c])
        for p in rows: # a tap under a stroke of the same player goes: the hand that would tap is on its way
            if p % 100 in d["pads"] and p < 100:
                for i, c in enumerate(out[p]):
                    if c in V and V[c] < .4 and lane[i][0] != p: clear(p, i)
        mine = {i for i, (p, v) in lane.items() if p % 100 in d["pads"]}
        # a roll: five fingers where the drum has them, otherwise the left hand takes every other stroke with a touch of its own
        for p in [p for p in rows if p >= 100]:
            if "roll" in d:
                for i, c in enumerate(out[p]):
                    if c in V: write(d["roll"], i, min(1, V[c] * 1.05)); lane[i] = (d["roll"], V[c])
                del out[p]
            elif "half" in d:
                left = blank
                for i, c in enumerate(out[p]):
                    if c in V: write(p - 100, i, V[c]); left = put(left, i, digit(V[c] * .85)); lane[i] = (p - 100, V[c])
                extra.append((d["half"], 7500.0 / bpm, 3, left)); del out[p]
        soft = {}
        for i in sorted(mine):
            p, v = lane[i]
            if p >= 100: continue
            if "accent" in d and i % 8 == 4 and v >= .6: clear(p, i); write(d["accent"], i, v); lane[i] = (d["accent"], v); continue
            if "heel" in d and p == 1 and i % 4 == 0: q = d["heel"]; v = min(v, .6) # the mute on the beat is the heel
            elif v >= .4 or p % 100 in d.get("ring", ()): # an open stroke: the left hand's a shade softer
                if i & 1 and v >= .4: write(p, i, max(.4, v * .93))
                continue
            else: q = d.get("heel") if "heel" in d and i % 4 == 0 else d.get("left") if i & 1 else d.get("tips")
            if not q or q == p: continue
            clear(p, i); soft[i] = q; lane[i] = (q, v)
            if q in d["pads"]: v = max(v, .3)
            write(q, i, max(v, .3 if q != 13 else .1))
        # the hands go on between the strokes
        strong = {i for i in mine if i not in soft and lane[i][1] >= .4}
        for b in range(bars):
            here = [i for i in strong if i // 16 == b]
            if not d.get("fill") or len(here) < 2: 
                for _ in range(16): rnd.random(), rnd.random()
                continue
            level = sum(lane[i][1] for i in here) / len(here) # as strong as the player is in this bar
            for i in range(b * 16, b * 16 + 16):
                r, w = rnd.random(), rnd.random()
                if i in lane: continue
                prev, nxt = lane.get(i - 1 if i else steps - 1), lane.get((i + 1) % steps)
                if prev and prev[0] % 100 in d["ring"] and prev[1] >= .4: continue # let it ring
                into = nxt and nxt[1] >= .4
                chance = d["fill"] * more * (1 if "heel" in d else 1.3 if into and i & 1 else .7 if i & 1 else .5)
                if r > chance: continue
                q = d["heel"] if "heel" in d and i % 4 == 0 else d["left"] if "left" in d and i & 1 else d["tips"]
                v = level * (.5 if "heel" in d and i % 4 == 0 else .42) * (1.15 if into else .95) * (.85 + .3 * w)
                write(q, i, min(.5, max(.2, v)))
                soft[i] = q
        # the end of a phrase: the back of the hand, five fingers rolled into the one
        for b in range(1, bars, 2):
            q = d.get("end", (None, None))[1 if b % 4 == 3 else 0]
            if not q or more < .6: continue
            for i in (b * 16 + 15, b * 16 + 13, b * 16 + 11):
                if i in lane and i not in soft: continue
                if i in soft: clear(soft[i], i)
                write(q, i, .5); soft[i] = q; break
        # a flam: the other hand just before an accent with room in front of it, at most one in every second bar
        for b in range(bars):
            r = rnd.random()
            can = [i for i in sorted(strong) if i // 16 == b and i and lane[i][1] >= .7 and lane[i][0] in d.get("flam", ()) and (i - 1 not in lane or i - 1 in soft)]
            if label in ("Tight", "Sparse", "Intro") or not can or r > (.55 if b % 2 else .2): continue
            i = can[int(r * 97) % len(can)]; extra.append((lane[i][0], -26, 3, put(blank, i, digit(lane[i][1] * .45))))
            if i - 1 in soft and soft[i - 1] in out: clear(soft[i - 1], i - 1)
    out = {p: r for p, r in out.items() if hits(r)}
    if extra: # one row for each pad and push
        ex = {}
        for p, push, drift, r in extra: k = (p, round(push, 1), drift); ex[k] = "".join(b if b in V else a for a, b in zip(ex.get(k, blank), r))
        EXTRA[num] = [(p, push, drift, r) for (p, push, drift), r in sorted(ex.items()) if hits(r)]
    if out != parts and num in CHANGES: CHANGES[num].append("played hand by hand: light touches of heel, fingers and backhand between the open strokes, two hands that differ")
    li = lilt_of(g)
    if li and num in CHANGES: CHANGES[num].append("the lilt of real %s playing" % LILTS[li][0])
    return (num, kit, name, bpm, 0 if li else swing, steps, dict(sorted(out.items())))
LILT = {g[0]: lilt_of(g) for g in GROOVES} # before the pass: the written swing gives way to the lilt
GROOVES[:] = [touches(g) for g in GROOVES]

# ---------------------------------------------------------------- writing
# ---------------------------------------------------------------- 1.0.12 checks: the toms are playable and every kit uses them
def tom_checks(verbose=False):
    """every tom note keeps the speed rules (100 ms to move to another drum, 75 ms on the same one, two hands at once allowed),
    every fill keeps the fill rules (fills.faults, part 2c: 110 ms to move between toms, 85 on one, no sextuplets, the high rack
    tom down, the caps, snare-led break fills) and rises to its last note, house toms are soft and never with a hand drum, each drum kit plays all
    toms of its fills' range (fills.fill_range) and has at least four fill shapes"""
    bad, used, shapes, rules, house = [], {}, {}, [], []
    perc0 = pads_named(0, PERC_HIT_WORDS)
    for num, kit, name, bpm, swing, steps, parts in GROOVES:
        if not (kit < 12 or kit >= 20): continue
        used.setdefault(kit, set()).update(p % 100 for p in parts if family(kit, p % 100) == "tom")
        hand = sorted(notes_of(parts, steps, swing, lambda q: family(kit, q) in ("snare", "tom")))
        if kit == 0:
            ph = {i % steps for p, r in parts.items() if p % 100 in perc0 and p < 100 for i, c in enumerate(r) if c in V}
            for p, r in parts.items():
                if family(kit, p % 100) != "tom": continue
                for i, c in enumerate(r):
                    st = i * 2 // 3 if p >= 300 else i
                    if c in V and (V[c] > .5 + 1e-6 or (p < 300 and st in ph) or (p >= 300 and i % 3 == 0 and st in ph)): house.append((num, name, i, c))
        if len(hand) < 2: continue
        for a, b in zip(hand, hand[1:] + [(h[0] + steps,) + h[1:] for h in hand[:1]]):
            if "tom" not in (family(kit, a[1]), family(kit, b[1])): continue
            dt = (b[0] - a[0]) * 15000 / bpm
            if dt < 1e-6: continue
            if (a[1] != b[1] and dt < F.CHANGE_MS - F.TOL) or (a[1] == b[1] and dt < F.SAME_MS - F.TOL): bad.append((num, name, round(a[0], 2), a[1], b[1], round(dt)))
    flat = []
    for kit, num, shape, notes, start, W, bpm, swing in FILLS:
        shapes.setdefault(kit, set()).add(shape)
        f = F.faults(kit, W, notes, bpm, swing, shape)
        if f: rules.append((num, shape, f))
        vs = [v for t, p, v in sorted(notes) if p not in (KICK, -1)]
        if vs and shape not in ("ghosts", "written") and (vs[-1] < max(vs) or (len(vs) > 1 and vs[-1] <= vs[0])): flat.append((num, shape, vs))
    nine = {kit: [F.nine(kit)[i] for i in F.fill_range(kit) if F.nine(kit)[i] not in used.get(kit, set())] for kit in used}
    few = {kit: sorted(s) for kit, s in shapes.items() if len(s) < 4}
    print("tom checks: %d speed faults, %d fills off the fill rules, %d fills that do not rise, %d house tom faults, kits missing toms %s, kits with under four shapes %s, %d fills" %
          (len(bad), len(rules), len(flat), len(house), {k: v for k, v in nine.items() if v}, few, len(FILLS)))
    if verbose:
        for b in bad[:40]: print("  speed", b)
        for r in rules[:40]: print("  rule", r)
        for f in flat[:20]: print("  flat", f)
        for h in house[:20]: print("  house", h)
    return bad, flat + rules + house, nine, few

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    assert len({g[0] for g in GROOVES}) == len(GROOVES)
    bad, flat, nine, few = tom_checks("-v" in sys.argv)
    gone = sorted(KEEP - {g[0] for g in GROOVES}); assert not gone, ("groove numbers a project may have saved are gone", gone)
    # 1.1.0: the Jazz kit's brush grooves are written in brushes.py; the 49 from before stay for the projects that play them, out of the menu
    old = {n for n, (fam, _) in FAMILY.items() if fam in (337, 338, 346, 349)}; assert len(old) == 49
    third = variations.make(globals()); old |= {n for n, _ in third}; GROOVES.extend(g for _, g in third) # 1.1.0
    GROOVES.extend(rolls.make(globals())); old.add(rolls.UK_MAIN); GROOVES.extend(cinema.make(globals()))
    brush, last = [], max(i for i, g in enumerate(sorted(GROOVES, key=lambda g: g[1])) if g[1] == 21)
    for f, (family, some) in enumerate(brushes.FAMILIES):
        for i, (label, g) in enumerate(some):
            assert i < 16; brush.append('    {%d, 21, %d, "%s", "%s", %g, %.6g, 1, %d, 0, "%s"},' % (brushes.FIRST + f * 16 + i, brushes.FIRST + f * 16, family + " " + label if i else family, label, g.bpm, g.swing, g.steps, brushes.pack(g)))
    rows = []
    def order(g):
        fam, label = FAMILY.get(g[0], (g[0], ""))
        return (g[1], fam if g[0] in FAMILY else 10000 + g[0], g[0])
    for g in sorted(GROOVES, key=order):
        num, kit, name, bpm, swing, steps, parts = g
        fam, label = FAMILY.get(num, (-1, ""))
        fl = feel_of(num, kit, name, swing)
        def head(p):
            push, drift = rowfeel(kit, p, fl); who = PLAYERS.get(kit, {}).get(p % 100, 0) if fl > 0 and p < 200 else 0
            if who: push, drift = -2, 7 # 1.0.13: a hand drum's player, on a clock of their own
            return "%d%s%s%s" % (p, "@%g" % push if push else "", "~%g" % drift if drift else "", "^%d" % who if who else "")
        own = ["%d@%g~%g:%s" % (p, push, drift, s) for p, push, drift, s in EXTRA.get(num, ()) if fl > 0 or push > 0] # first: a pad's own row comes after its flams (readGroove keeps the last push)
        rows.append('    {%d, %d, %d, "%s", "%s", %g, %g, %g, %d, %d, "%s"%s},' % (num, kit, fam, name, label, bpm, swing, fl, steps, LILT.get(num, 0) if fl > 0 else 0, ";".join(own + ["%s:%s" % (head(p), s) for p, s in parts.items()]), ", true" if num in old else ""))
    rows[last + 1:last + 1] = brush
    out = ["// Written by niilbongo/tools/grooves.py. Do not edit: change the script and run it again.", "#pragma once", "", "namespace nb {",
           "// number: kit * 16 + place, or for a variation 4096 + groove * 8 + place or (1.0.2) 16384 + groove * 16 + place: what a project saves (1.1.0: a brush groove 32768 + family * 16 + place). family: the groove a variation",
           "// belongs to (-1: none, as for fills); label: its name in the family's menu. In the window's order. hits: pad:pattern;...,",
           "// one character a sixteenth (X x o . are hits from hard to ghost). feel: how much a player's timing and touch it has (0 straight).",
           "// lilt: the style's own timing, a row of kLilt: how far a beat's four sixteenths sit off the grid, in sixteenths, measured from real drummers (1.0.13).",
           "constexpr float kLilt[%d][4] = {%s};" % (len(LILTS), ", ".join("{0, %gf, %gf, %gf}" % l[1:] if i else "{}" for i, l in enumerate(LILTS)).replace("-0.", "-.").replace(" 0.", " .")),
           "struct FactoryGroove { int number, kit, family; const char* name; const char* label; float bpm, swing, feel; int steps, lilt; const char* hits; bool hidden = false; };",
           "// hidden (1.1.0): only for the projects that have it. No menu shows it, no arrow steps to it.",
           "inline const FactoryGroove kFactoryGrooves[] = {"] + rows + ["};", "constexpr int kNumFactoryGrooves = %d;" % len(rows)]
    # 1.0.13 (long run, B6): the player's accent map per kit for Flair's own notes, so a Flair groove is played by the same drummer:
    # the time-keeping hand's map times the bar's accent cycle (the hand drums: a hand's map), the loudest place 1; and how much
    # a stroke varies (0: a machine)
    acc, jit = [], []
    for k in range(len(KITPADS)):
        P = PLAYER.get(k, dict(hat=(1, .69, .71, .69), beat=(1, 1, 1, 1), jit=.1) if k in HANDS else None) # Pop Rock: its hands() map (GMD rock and pop)
        a = list(P["hat16"]) if P and "hat16" in P else [P["hat"][i % 4] * P["beat"][i // 4] for i in range(16)] if P else [HAND[i % 4] for i in range(16)]
        acc.append("    {%s}," % ", ".join("%.3ff" % (x / max(a)) for x in a)); jit.append("%.3ff" % (P["jit"] if P else .1))
    out += ["// 1.0.13 (B6): a sixteenth's strength in the bar as each kit's player plays it (Flair's notes follow it), and how much a stroke varies.",
            "constexpr float kPlayerAccent[%d][16] = {" % len(KITPADS)] + acc + ["};", "constexpr float kPlayerJitter[%d] = {%s};" % (len(KITPADS), ", ".join(jit))]
    # 1.0.15: what each pad of a kit is to Flair (the groups of Kit.h's tuneGroupOf, by role and name): its kicks, 808s and subs; its snares, claps
    # and rims; and every drum an extra note may fall on. Cymbals, rides, risers and effects are in none of them. A groove knows its own kit, so
    # what Flair deals doesn't change when somebody moves a pad to another tuning knob
    def group(role, name):
        if role == "hit": return "kick" if name.endswith(" Sub") and name.startswith(CINEMA_DRUMS) else "drum" if name.startswith(CINEMA_DRUMS) else "" # 1.1.0: a cinematic kit's drums; steel, doors, cymbals and tones are in none
        if role == "kick": return "kick"
        if role in ("snare", "clap") or name.startswith(("Side Stick", "Cross Stick", "Rim", "Brush Rim")): return "snare"
        return "drum" if role in ("hat", "ohat", "tom", "perc") else ""
    CINEMA_DRUMS = ("Taiko", "Solo Giant", "Concert Bass", "Low Tom", "Frame", "Stick", "Wood", "Crushed Boom", "Digital Slam", "Electric Discharge", "Drums in the Deep", "Fire Demon", "War Forge", "Stone Giant", "Listeners'") # 1.2.0: and the machines' strikes, 1.3.0: and the drums of old tales
    masks = lambda *kinds: ", ".join("0x%xull" % sum(1 << i for i, q in enumerate(pads) if q[0] and group(q[1], q[0]) in kinds) for _, _, pads in KITPADS)
    out += ["// 1.0.15: the pads of each kit as Flair sees them, a bit for each: its kicks, its snares and claps, and all drums that an extra note may fall on.",
            "constexpr uint64_t kKicksOf[%d] = {%s};" % (len(KITPADS), masks("kick")), "constexpr uint64_t kSnaresOf[%d] = {%s};" % (len(KITPADS), masks("snare")),
            "constexpr uint64_t kDrumsOf[%d] = {%s};" % (len(KITPADS), masks("snare", "drum"))]
    # 1.1.0 (the owner, 2026-12-25: the hat and ride hand goes into the drummers' kits): the pads on which a drummer's hand keeps the time, the
    # open hats among them once more, for timeHand in Groove.h. Not the foot's hat, no shaker or tambourine, and nothing that a brush plays.
    # None in the machines' kits, in House and DnB, whose hats are programmed, and in the percussion kits.
    timing = lambda name: any(w in name for w in ("Hat", "Ride")) and not any(w in name for w in ("Pedal", "Foot", "Brush", "Swish"))
    hands = lambda word: ", ".join("0x%xull" % sum(1 << i for i, q in enumerate(pads) if k in (4, 5, 9, 10, 11, 20, 21, 22) and q[0] and timing(q[0]) and word in q[0]) for k, (_, _, pads) in enumerate(KITPADS))
    out += ["// 1.1.0: the pads of each drummer's kit on which a hand keeps the time (hats and rides played with a stick), and the open hats among them.",
            "constexpr uint64_t kTimeOf[%d] = {%s};" % (len(KITPADS), hands("")), "constexpr uint64_t kOpenOf[%d] = {%s};" % (len(KITPADS), hands("Open"))]
    # 1.1.0 (the owner, 2026-12-25: "Yes, in all 46 grooves"): what a drummer's two hands play in the drum kits with a drummer's grooves, for twoHands in
    # Groove.h: hats, rides, snares with their rims and sticks, toms, crashes. No clap, no percussion, and nothing that a brush plays.
    def held(role, name):
        has = lambda *w: any(x in name for x in w)
        if has("Brush", "Swish", "Swirl", "Pedal", "Foot", "Clap", "Snap", "Reverse", "Verse"): return -1
        return 0 if has("Hat") else 1 if has("Ride") else 2 if group(role, name) == "snare" else 3 if role == "tom" else 4 if has("Crash", "China", "Chinese", "Splash", "Stack") else -1
    out += ["// 1.1.0: what two hands play in the drummers' kits: hats, rides, snares and rims, toms, crashes.",
            "constexpr uint64_t kHeldOf[%d][5] = {%s};" % (len(KITPADS), ", ".join("{%s}" % ", ".join("0x%xull" % sum(1 << i for i, q in enumerate(pads) if q[0] and held(q[1], q[0]) == h) for h in range(5)) if k in (3, 4, 5, 9, 10, 11, 20, 21, 22) else "{}" for k, (_, _, pads) in enumerate(KITPADS))),
            "} // namespace nb", ""]
    open(os.path.join(here, "..", "engine", "Grooves.h"), "w").write("\n".join(out))
    print("%d grooves, %d of them out of the menu" % (len(rows), len(old)))

main()
