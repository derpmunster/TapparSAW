# Level match of the FX states (1.0.8): reads fxlevel.cpp's output and adds to tools/fxtrims.txt what each state needs to be as loud as Dry
# (1.0.13: Dry, the default and the open state, is the reference; until 1.0.12 it was Mix, which held Dry up into the limiter).
#   python3 niilbongo/tools/fxlevel.py /tmp/nbfx.txt [--write]   then kits.py, build again, measure again (twice is enough)
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
here = os.path.dirname(os.path.abspath(__file__)); path = os.path.join(here, "fxtrims.txt")
lv, deep = {}, {}
for l in open(sys.argv[1]):
    k, s, v, g, _ = l.split(); lv.setdefault(int(k), [0] * 4)[int(s)] = float(v); deep.setdefault(int(k), [0] * 4)[int(s)] = float(g)
# A state is not made louder by more than the limiter takes: where matching would make the limiter cut over 2 dB deeper than in Dry,
# that state stays a little quieter instead (the limiter is only there for overloads).
def over(k, s): return max(0.0, deep[k][0] - deep[k][s] - 2.0)
old = {}
if os.path.exists(path):
    for l in open(path):
        if "|" in l and not l.startswith("#"): n, t = l.rstrip("\n").split("|"); old[n] = [float(x) for x in t.split()]
import importlib.util
spec = importlib.util.spec_from_file_location("kits", os.path.join(here, "kits.py")); kits = importlib.util.module_from_spec(spec); spec.loader.exec_module(kits)
names = [x[0] for x in kits.KITS]
worst = 0
for k in sorted(lv):
    d = [lv[k][0] - x for x in lv[k]]; give = [round(.7 * (a - over(k, i)), 2) for i, a in enumerate(d)]; worst = max(worst, max(abs(x) for x in d))
    n = names[k] if names else str(k); t = old.get(n, [0] * 4); old[n] = [round(a + b, 2) for a, b in zip(t, give)]
    print("%-22s" % n, " ".join("%6.2f" % x for x in lv[k]), "  off by", " ".join("%+5.2f" % x for x in d), "  limiter", " ".join("%5.1f" % x for x in deep[k]))
print("largest difference %.2f dB" % worst)
if "--write" in sys.argv:
    with open(path, "w") as f:
        f.write("# FX state trims in dB (Dry Room Mix Big), written by fxlevel.py; kits.py puts them into FactoryKits.h\n")
        for n, t in old.items(): f.write("%s|%s\n" % (n, " ".join("%.2f" % x for x in t)))
