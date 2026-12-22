# The groove reel (1.0.10, a tool since 1.0.11): renders reel.txt's segments with the groovereel binary, which masters each like a finished
# track (master.h, 1.0.13), joins them bar to bar under one look-ahead limiter for the tails that overlap, and writes NiilBongo-<V>-Groove-reel.mp3 and NiilBongo-<V>-Groove-reel-timings.txt.
#   python3 groovereel.py <groovereel binary> <work folder> <output folder> <version>        (dev/reel.sh does it all)
import os, re, subprocess, sys
import numpy as np
binary, work, outdir, V = sys.argv[1:5]
sr = 48000
here = os.path.dirname(os.path.abspath(__file__))
head, rows = [], []
for line in open(os.path.join(here, "reel.txt"), encoding="utf-8"):
    line = line.rstrip("\n")
    if line.startswith("> "): head.append(line[2:])
    elif line.strip() and not line.startswith("#"):
        parts = [p.strip() for p in line.split("|")]
        rows.append(dict(spec=parts[0], name=parts[1], what=parts[2], steps=parts[3].split(";") if len(parts) > 3 else []))
got = subprocess.run([binary, os.path.join(work, "seg")] + [r["spec"] for r in rows], check=True, capture_output=True, text=True).stdout.split("\n")
segs = []
for r, out in zip(rows, got):
    f = r["spec"].split(":"); song = [int(x.split("/")[1].rstrip("!")) for x in f[1].split(",")] if "," in f[1] else [] # a song: the bars of its sections
    x = np.fromfile(os.path.join(work, "seg%02d.raw" % int(out.split()[0])), dtype=np.float32).reshape(-1, 2).astype(np.float64)
    print(out); segs.append(dict(r, len=float(out.split()[1]), x=x, kit=int(f[0]), flags=int(f[4]), pair=len(f) > 5, song=song))

def limit(x, ceil=10 ** (-1 / 20)): # look-ahead peak limiter to -1 dBFS: 1 ms blocks, 3 ms look-ahead, 80 ms release
    B = 48; nb = len(x) // B + 1; pad = np.zeros((nb * B, 2)); pad[:len(x)] = x
    pk = np.abs(pad).reshape(nb, B, 2).max(axis=(1, 2)); need = np.minimum(1, ceil / np.maximum(pk, 1e-9)); m = need.copy()
    for sh in range(1, 4): m[:-sh] = np.minimum(m[:-sh], need[sh:]); m[sh:] = np.minimum(m[sh:], need[:-sh])
    rel = np.exp(-1 / 80.); g = np.empty(nb); cur = 1.0
    for i in range(nb): cur = m[i] if m[i] < cur else min(m[i], 1 - (1 - cur) * rel); g[i] = cur
    return np.clip(x * np.interp(np.arange(nb * B), np.arange(nb) * B + B / 2, g)[:len(x), None], -ceil, ceil)

total = int((sum(s["len"] for s in segs) + 2.5) * sr); out = np.zeros((total, 2)); t = 0.0; lines = []
ts = lambda t: "%d:%04.1f" % (int(t) // 60, t % 60)
for k, s in enumerate(segs):
    n = int(round(s["len"] * sr)); x = s["x"]
    tl = 2.0 if k == len(segs) - 1 else .9
    y = x[: n + int(tl * sr)].copy(); y[n:] *= np.linspace(1, 0, len(y) - n)[:, None] ** 2 # the tail fades under the next groove
    a = int(round(t * sr)); out[a:a + len(y)] += y[: total - a]
    lines.append("%s  %s  %s" % (ts(t), s["name"], s["what"]))
    bars = sum(s["song"]) or int(s["spec"].split(":")[3]); bar = s["len"] / (bars + (.25 if s["flags"] & 4 else 0))
    said = re.search(r"(\d+) BPM", s["what"]); assert not said or abs(240 / bar - int(said[1])) < .6, "reel.txt: %s plays at %.0f BPM" % (s["name"], 240 / bar)
    for i, step in enumerate(s["steps"]): lines.append("    %s  %s" % (ts(t + (sum(s["song"][:i]) if s["song"] else i * bars / len(s["steps"])) * bar), step)) # in a song a step is a section
    t += s["len"]
y = limit(out); end = len(y) / sr
os.makedirs(outdir, exist_ok=True)
name = os.path.join(outdir, "NiilBongo-%s-Groove-reel" % V)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(sr), "-ac", "2", "-i", "-", "-codec:a", "libmp3lame", "-b:a", "256k", name + ".mp3"],
               input=(y * 32767).astype(np.int16).tobytes(), check=True)
length = "%d:%02d" % (int(end) // 60, int(round(end)) % 60)
open(name + "-timings.txt", "w", encoding="utf-8").write("\n".join(h.replace("{V}", V).replace("{LEN}", length) for h in head) + "\n\n" + "\n".join(lines) + "\n")
print("%s.mp3: %s, peak %.2f dBFS" % (name, length, 20 * np.log10(np.abs(y).max())))
