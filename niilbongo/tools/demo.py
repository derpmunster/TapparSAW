#!/usr/bin/env python3
"""A short groove for every factory kit, rendered by niilbongo/tools/demo.cpp.

    python3 niilbongo/tools/demo.py <out folder> [kit numbers]

Writes one WAV per kit and "NiilBongo - All Kits.wav/.mp3" with every groove in a row.
Patterns are 16 steps a bar: X accent, x normal, o soft, . ghost, - rest. A pad's lines cycle bar by bar.
"""
import os, subprocess, sys

V = {"X": 1.0, "x": .85, "o": .65, ".": .4}
# bank A pads (General MIDI order)
KICK, STICK, SNARE, CLAP, SNARE2, LTOM2, CHAT, LTOM, PHAT, MTOM2, OHAT, MTOM, HTOM2, CRASH, HTOM, RIDE = range(16)
B = lambda i: 16 + i  # bank B extras, in the order kits.py lists them

def groove(bpm, swing, bars, parts, fills=None, crash=True):
    """parts: {pad: [bar patterns]}; fills: {bar number: {pad: pattern}} replace parts in that bar."""
    ev, step = [], 60 / bpm / 4
    for bar in range(bars):
        use = dict(parts)
        if fills and bar in fills: use = {**{p: v for p, v in parts.items() if p in (KICK,)}, **fills[bar]}
        for pad, pats in use.items():
            pat = pats[bar % len(pats)] if isinstance(pats, list) else pats
            pat = pat.replace(" ", "")
            for i, c in enumerate(pat):
                if c in V:
                    t = (bar * 16 + i) * step + (swing * step if i % 2 else 0)
                    ev.append((t, pad, V[c]))
        if crash and bar in (0, 4): ev.append((bar * 16 * step, CRASH, .9))
    return bpm, sorted(ev)

FILL = {7: {SNARE: "---- ---- x.x. xxxx", HTOM: "x.x. ---- ---- ----", MTOM: "---- x.x. ---- ----", CHAT: "x-x- x-x- ---- ----"}}
TOMFILL = {7: {HTOM: "x-x- ---- ---- ----", MTOM: "---- x-x- ---- ----", LTOM: "---- ---- x-x- ----", SNARE: "---- ---- ---- xxXX"}}
KITS = {
    0: groove(124, .1, 8, {KICK: "X--- x--- X--- x---", CLAP: "---- x--- ---- x---", OHAT: "--x- --x- --x- --x-", CHAT: "x-.- x-.x x-.- x-.-",
                           B(0): ["..o. ..o. ..o. ..o."], B(2): ["---- ---- --x- -x--", "---x ---- --x- ----"], B(3): ["---- --x- ---- ----"]}, FILL),
    1: groove(130, 0, 8, {KICK: "X--- X--- X--- X---", B(0): ["---- ---- ---- --o-"], CHAT: "--x- --x- --x- --x-", RIDE: "x.x. x.x. x.x. x.x.",
                          CLAP: "---- x--- ---- x---", B(3): ["-x-- ---x --x- ----"], B(10): ["---- ---- ---- x---", "---- ---- -x-- ----"], B(4): "x.x. x.xx x.x. x.x."}, None),
    2: groove(138, 0, 8, {KICK: "X--- X--- X--- X---", OHAT: "--x- --x- --x- --x-", CHAT: "x--- x--- x--- x---", CLAP: "---- x--- ---- x---",
                          B(2): "o.o. o.o. o.o. o.o.", B(15): ["---- ---- ---- ----", "---- ---- --x- ----"]},
               {7: {B(1): "x-x- x-x- xxxx XXXX", OHAT: "--x- --x- ---- ----"}}),
    3: groove(174, 0, 8, {KICK: ["X--- ---- --X- ----", "X--- ---- --x- -x--"], SNARE: "---- X--- ---- X---", B(0): "---- ---. -.-- ---.",
                          CHAT: "x-x- x-x- x-x- x-xo", RIDE: ["---- ---- ---- ----", "x-x- x-x- x-x- x-x-"], B(4): "..o. ..o. ..o. ..o."}, FILL),
    4: groove(165, 0, 8, {KICK: ["X--- ---- --X- ----", "X-X- ---- --x- ----"], SNARE: ["---- X--. -.-- X---", "---- X--. -X-. X--."], B(2): "-.-- ---- -.-. ----",
                          CHAT: "x-x- x-x- x-x- x-x-", OHAT: "---- ---- ---- --x-", B(0): ["X--- ---- ---- ----", "---- ---- ---- ----"], RIDE: ["---- ----", "x-x- x-x-"]}, FILL),
    5: groove(90, .18, 8, {KICK: ["X--- ---x --X- ----", "X--x ---- --X- -x--"], SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-",
                           OHAT: "---- ---- ---- --o-", B(4): "-.-. -.-. -.-. -.-.", B(10): ["---- ---- ---- ----", "---- ---- ---- ---x"]}, None),
    6: groove(140, 0, 8, {B(0): ["X--- ---- --X- ----", "X--- ---- ---- X-x-"], SNARE: "---- ---- X--- ----", CHAT: ["xxxx xxxx xxxx xxxx", "xxxx xx.x xxxx x.xx"],
                          B(3): ["---- ---- ---- ----", "---- ---- ---- xxxx"], OHAT: "---- ---- ---- ---o", B(6): "---- ---- --x- ----"}, None),
    7: groove(118, 0, 8, {KICK: "X--- x--- X--- x---", SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-", B(5): "o-o- o-o- o-o- o-o-",
                          B(0): "---- x--- ---- x---"}, TOMFILL),
    8: groove(128, .05, 8, {KICK: ["X--- ---X --X- ----", "X--- ---X ---- -X--"], SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-xx",
                            B(0): ["---x ---- --x- ----", "---- --x- ---x ----"], B(1): "x--x --x- --x- ----", B(5): ["---- ---- ---- ----", "---- ---- --x- -x--"]}, None),
    9: groove(112, .12, 8, {KICK: ["X-x- ---- --X- ----", "X--- ---x -X-- ----"], SNARE: "---- X--. -.-- X--.", CHAT: "x-x- x-x- x-x- x-x-",
                            OHAT: "---- ---- ---- --o-", B(5): "o--- o--- o--- o---", B(7): ["---- ---- ---- ----", "--x- ---- -x-- ----"]}, FILL),
    10: groove(84, .2, 8, {KICK: ["X--- ---- -.X- ----", "X--- ---o --X- ----"], SNARE: "---- X--- ---- X---", CHAT: "x-o- x-o- x-o- x-o-",
                           B(3): "..o. ..o. ..o. ..o.", B(5): ["---- ---- ---- ----", "x--- ---- ---- ----"], B(1): "---- ---- ---- ---o"}, None, crash=False),
    11: groove(100, 0, 8, {KICK: ["X--- ---- X-x- ----", "X--- ---x X--- ----"], SNARE: "---- X--- ---- X---", CHAT: "x-x- x-x- x-x- x-x-",
                           B(8): "---- o--- ---- o---", B(2): ["---- ---- ---- ---.", "---- ---- ---. ----"]}, TOMFILL),
    # percussion kits: grooves in the kit's own idiom
    12: groove(100, .05, 8, {0: "---- --x- x--- ----", 1: "x--- x--- ---x ----", 2: "--x- ---- --x- --x-", 3: "---- ---- ---- x-x-", 5: "x--x --x- x--x --x-",
                             6: ".--. .--. .--. .--.", 12: "x--x --x- --x- x---", 14: "x.x. x.x. x.x. x.x.", 11: ["x--- x--- x--- x---"], 18: "X--- ---- X--- ----"}, None, crash=False),
    13: groove(110, .1, 8, {0: "X--- ---- X--- ----", 1: "---- x-x- ---- x-x-", 2: "--x- ---- --x- ---x", 6: "x-x- xx-x -xx- x-x-", 9: "x.x. x.x. x.x. x.x.",
                            3: "X--- --X- ---- X---", 4: "---- X--- --X- ----", 7: ["---- ---- ---- ----", "x--- ---- x-x- ----"]}, None, crash=False),
    14: groove(96, 0, 8, {0: "X--- ---- X--- ----", 1: "---x --x- ---x ----", 2: "---- x--- ---- x.x.", 4: "x.x. x.x. x.x. x.x.", 9: "X--- ---- --X- ----",
                          11: ["---- ---- ---- ----", "x--- ---- x--- ----"], 14: "---- x--- ---- x---"}, None, crash=False),
    15: groove(90, 0, 8, {4: "X--- ---- X--- ----", 0: "--x- x-x- --x- x-x-", 1: ["---- ---- ---- ----", "x--- ---- ---- x---"], 2: "-x-x ---x -x-- -x-x",
                          6: "---- -x-- ---- -x--", 16: "x-x- x-x- x-x- x-x-", 17: ".-.- .-.- .-.- .-.-"}, None, crash=False),
    16: groove(80, 0, 8, {0: ["X--- ---- ---- ----", "X--- ---- X--- ----"], 2: ["---- ---- ---- ----", "---- ---- ---- x---"], 4: "---- X--- ---- X---", 6: ["x--- ---- ---- ----", "---- ---- ---- ----"],
                          11: "---- ---- ---- ----", 12: ["x--- x--- --x- ----", "--x- ---- x--- x---"], 10: ["---- ---- ---- ----", "---- ---- ---- x---"]}, None, crash=False),
    17: groove(96, .1, 8, {0: "X--- ---- X--- ----", 1: "---- X--- ---- X---", 7: "x.x. x.x. x.x. x.x.", 8: ["---- --x- ---- ----"], 3: ["---- ---- ---x ----", "---x ---- ---- ----"],
                           12: "---x ---- -x-- ----", 6: "---- ---- ---- ---x"}, None, crash=False),
    18: groove(92, 0, 8, {3: "x--- --x- ---- x---", 5: "---- x--- ---- ---x", 0: ["---- ---- ---- ----", "x--- ---- ---- ----"], 11: ".-.- .-.- .-.- .-.-",
                          9: "x--- ---- --x- ----", 10: ["--x- ---- ---- -x--", "---- --x- ---- ----"], 15: "---- -x-- ---- ----"}, None, crash=False),
    19: groove(126, 0, 8, {11: "X--- X--- X--- X---", 15: "x.x. x.x. x.x. x.x.", 13: "---- x--- ---- x---", 4: "--x- ---x --x- ----", 6: ["x--- ---- ---- ----", "---- ---- x--- ----"],
                           0: ["---- ---- ---- ---x", "---- ---- ---- ----"], 16: "---x ---- --x- ----", 20: "--x- --x- --x- --x-"}, None, crash=False),
}

def main():
    out = sys.argv[1]; os.makedirs(out, exist_ok=True)
    which = [int(x) for x in sys.argv[2:]] or sorted(KITS)
    here = os.path.dirname(os.path.abspath(__file__))
    names = [l.split('"')[1] for l in open(os.path.join(here, "..", "engine", "FactoryKits.h")) if l.startswith('    {"')]
    files = []
    for k in which:
        bpm, ev = KITS[k]
        text = "tempo %g\n" % bpm + "".join("%.5f %d %.2f\n" % e for e in ev)
        path = os.path.join(out, "%02d %s.wav" % (k + 1, names[k]))
        subprocess.run(["/tmp/nbdemo", str(k), path], input=text.encode(), check=True)
        files.append(path)
    if len(which) > 1:
        lst = os.path.join(out, "list.txt"); open(lst, "w").write("".join("file '%s'\n" % os.path.abspath(f) for f in files))
        allw = os.path.join(out, "NiilBongo - All Kits.wav")
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", lst, allw], check=True)
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-i", allw, "-b:a", "256k", allw[:-4] + ".mp3"], check=True)
        os.remove(lst)

main()
