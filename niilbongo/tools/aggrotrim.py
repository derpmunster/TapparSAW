# AGGRO changes the sound, not the loudness (Eetu): measures every kit's groove at each AGGRO step and writes the trim table in Drums.h,
# one row for Dry and one for the states with effects (1.0.8). Run from the repository root after any kit or AGGRO change:
#   python3 niilbongo/tools/aggrotrim.py
import re, subprocess
p = 'niilbongo/engine/Drums.h'
def run(states):
    subprocess.check_call("g++ -std=c++17 -O2 -w -I. niilbongo/tools/aggroloud.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbaggro", shell=True)
    procs = [subprocess.Popen(["/tmp/nbaggro", str(s)], stdout=subprocess.PIPE) for s in states]
    outs = [[float(l.split()[1]) for l in pr.communicate()[0].decode().split("\n") if l.strip()] for pr in procs]
    return [sum(o[i] for o in outs) / len(outs) for i in range(11)]
def get():
    s = open(p).read(); m = re.search(r"static const float trims\[2\]\[11\] = \{\{([^}]*)\}, \{([^}]*)\}\};", s)
    return [[float(x.rstrip("f")) for x in g.split(",")] for g in (m[1], m[2])]
def put(t):
    s = open(p).read(); f = lambda r: ", ".join(("%.2ff" % x) if x else "0" for x in r)
    s = re.sub(r"static const float trims\[2\]\[11\] = \{\{[^}]*\}, \{[^}]*\}\};", "static const float trims[2][11] = {{" + f(t[0]) + "}, {" + f(t[1]) + "}};", s); open(p, "w").write(s)
for rnd in range(2):
    t = get()
    for row, states in ((0, [0]), (1, [1, 2, 3])):
        m = run(states); print(row, " ".join("%.2f" % x for x in m))
        t[row] = [round(t[row][i] + m[5] - m[i], 2) if i != 5 else 0 for i in range(11)]
    put(t); print(t)
for row, states in ((0, [0]), (1, [1, 2, 3])): m = run(states); print("now", row, " ".join("%.2f" % x for x in m))
