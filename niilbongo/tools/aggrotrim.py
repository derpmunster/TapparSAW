# AGGRO changes the sound, not the loudness (Eetu): what each kit needs, in dB, to be as loud at every AGGRO setting as at 50, in each FX
# state (1.0.13; until 1.0.12 one curve served all kits, and single kits moved by up to 9 dB). Run from the repository root after any
# change to a kit or to AGGRO, then kits.py:
#   python3 niilbongo/tools/aggrotrim.py [--write]     measures (three minutes on four cores), prints, writes tools/aggrotrims.txt
#   python3 niilbongo/tools/aggrotrim.py --kit "Cinematic Acoustic" [--write]   one kit alone, half a minute
#   python3 niilbongo/tools/aggrotrim.py --check       the same with the limiter in, to hear it as a user does; writes nothing
import os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
STATES, STEPS, MID = ["Dry", "Room", "Mix", "Big"], 11, 5
CEILING, PEAKS, BODY = -1.0, 2, 2 # the limiter's ceiling; how far a raised kit's peaks and its RMS level may go, see below
here = os.path.dirname(os.path.abspath(__file__)); path = os.path.join(here, "aggrotrims.txt"); prog = "/tmp/nbaggro"

def read():
    t = {}
    if os.path.exists(path):
        for l in open(path):
            if "|" in l and not l.startswith("#"): n, s, v = l.rstrip("\n").split("|"); t[n, s] = [float(x) for x in v.split()]
    return t
def names(): return re.findall(r'^    \{"([^"]*)", \d+, "', open(os.path.join(here, "..", "engine", "FactoryKits.h"), encoding="utf8").read(), re.M)
def measure(kit, limiter): # [state][step][groove] = loudness, peak, RMS, limiter
    out = subprocess.run([prog, str(kit)] + (["limiter"] if limiter else []), stdout=subprocess.PIPE, check=True).stdout.decode()
    m = [[[None] * 3 for _ in range(STEPS)] for _ in STATES]
    for l in out.splitlines(): s, a, g, *v = l.split(); m[int(s)][int(a)][int(g)] = [float(x) for x in v]
    return m

if __name__ == "__main__":
    subprocess.check_call("g++ -std=c++17 -O3 -march=native -w -I. niilbongo/tools/aggroloud.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o " + prog, shell=True)
    check, kits, trims, worst = "--check" in sys.argv, names(), read(), []
    only = sys.argv[sys.argv.index("--kit") + 1] if "--kit" in sys.argv else None; every_kit = kits; pick = [i for i, k in enumerate(kits) if only in (None, k)]; kits = [kits[i] for i in pick]
    with ThreadPoolExecutor(os.cpu_count()) as pool: every = list(pool.map(lambda k: measure(k, check), pick))
    for kit, m in zip(kits, every):
        for s, state in enumerate(STATES):
            mid, old, row, new = m[s][MID], trims.get((kit, state), [0] * STEPS), [], []
            for a in range(STEPS):
                off = sum(m[s][a][g][0] - mid[g][0] for g in range(3)) / 3; worst.append((abs(off), kit, state, a * 10)); row.append(off)
                # A mellow kit has lost its highs, which the ear counts most. It is not raised until its kick booms (its RMS level, mostly the low
                # end, stays within BODY dB of 50) or the limiter works (its peaks within PEAKS dB of the ceiling, or of the same groove's at 50).
                room = min(sum(mid[g][2] - m[s][a][g][2] for g in range(3)) / 3 + BODY, min(max(mid[g][1], CEILING) + PEAKS - m[s][a][g][1] for g in range(3)))
                want = old[a] - off; new.append(round(want if want <= 0 else min(want, max(old[a] + room, 0)), 1) + 0.0 if a != MID else 0)
            trims[kit, state] = new
            print("%-16s%-5s" % (kit, state), " ".join("%+5.1f" % x for x in row), "  limiter %5.1f" % min(m[s][a][g][3] for a in range(STEPS) for g in range(3)))
    worst.sort(reverse=True); print("largest", *("%s %s at %d: %.1f dB" % (k, s, a, d) for d, k, s, a in worst[:3]), sep="  "); print("over 1 dB: %d of %d" % (sum(x[0] > 1 for x in worst), len(worst)))
    if "--write" in sys.argv and not check:
        with open(path, "w") as f:
            f.write("# AGGRO's level match in dB at 0, 10 ... 100, kit by kit and FX state, on top of the curve in Drums.h. Written by aggrotrim.py;\n# kits.py puts it into FactoryKits.h\n")
            for kit in every_kit:
                for s in STATES: f.write("%s|%s|%s\n" % (kit, s, " ".join("%.1f" % x for x in trims.get((kit, s), [0] * STEPS))))
