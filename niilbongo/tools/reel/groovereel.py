# The groove reel (1.0.10, a tool since 1.0.11): renders reel.txt's examples with the groovereel binary, which masters each like a finished
# track (master.h, 1.0.13), sets them one after the other and writes NiilBongo-<V>-Groove-reel.mp3 and NiilBongo-<V>-Groove-reel-timings.txt.
#   python3 groovereel.py <groovereel binary> <work folder> <output folder> <version>        (dev/reel.sh does it all)
# 1.0.14: every example rings out by itself, then there is a short silence. Before, the next one began on its last bar line, over its tail.
import os, re, subprocess, sys
import numpy as np
binary, work, outdir, V = sys.argv[1:5]
sr = 48000; GAP, MOST = .3, 2.8 # the silence between two examples and the longest ringing out before it, in seconds
here = os.path.dirname(os.path.abspath(__file__))
head, rows = [], []
for line in open(os.path.join(here, "reel.txt"), encoding="utf-8"):
    line = line.rstrip("\n")
    if line.startswith("> "): head.append(line[2:])
    elif line.strip() and not line.startswith("#"):
        parts = [p.strip() for p in line.split("|")]
        rows.append(dict(spec=parts[0], name=parts[1], what=parts[2], steps=parts[3].split(";") if len(parts) > 3 else []))
got = subprocess.run([binary, os.path.join(work, "seg")] + [r["spec"] for r in rows], check=True, capture_output=True, text=True).stdout.split("\n")

def rings(x, n, last): # how long what sounds at n goes on (until it is 40 dB under the example for good), and how long it is faded out at its end
    hop = sr // 100; e = (x[: len(x) // hop * hop] ** 2).sum(1).reshape(-1, hop).mean(1); loud = np.sort(e[: n // hop])[int(n // hop * .9):].mean()
    over = np.nonzero(e[n // hop:] > loud * 10 ** -4.)[0]; end = (over[-1] + 1) * .01 if len(over) else 0
    return (end, .3) if last or end < MOST else (MOST - 1.2, 1.2) # a long crash is let go over its last second: only the reel's last one rings all the way

out, lines, t = [], [], 0.0
ts = lambda t: "%d:%04.1f" % (int(round(t * 10)) // 600, int(round(t * 10)) % 600 / 10) # rounded first: never 3:60.0

for r, line in zip(rows, got):
    print(line); f = r["spec"].split("@")[0].split(":"); song = [int(x.split("/")[1].rstrip("!")) for x in f[1].split(",")] if "," in f[1] else [] # a song: the bars of its sections
    i, length = int(line.split()[0]), float(line.split()[1]); n = int(round(length * sr)); bars = sum(song) or int(f[3]); bar = length / bars
    x = np.fromfile(os.path.join(work, "seg%02d.raw" % i), dtype=np.float32).reshape(-1, 2).astype(np.float64)
    said = re.search(r"(\d+) BPM", r["what"]); assert not said or abs(240 / bar - int(said[1])) < .6, "reel.txt: %s plays at %.0f BPM" % (r["name"], 240 / bar)
    lines.append("%s  %s  %s" % (ts(t), r["name"], r["what"]))
    for k, step in enumerate(r["steps"]): lines.append("    %s  %s" % (ts(t + (sum(song[:k]) if song else k * bars / len(r["steps"])) * bar), step)) # in a song a step is a section
    on, fade = rings(x, n, r is rows[-1]); end = n + int(on * sr); y = x[:end + int(fade * sr)].copy(); y[end:] *= np.linspace(1, 0, len(y) - end)[:, None] ** 2
    out += [y, np.zeros((int(GAP * sr), 2))]; t += (len(y) + int(GAP * sr)) / sr
y = np.concatenate(out); ceil = 10 ** (-2 / 20); assert np.abs(y).max() <= ceil * 1.001, "an example is over the ceiling" # master.h's limiter holds it there: an MP3 comes back up to 1.5 dB higher
os.makedirs(outdir, exist_ok=True)
name = os.path.join(outdir, "NiilBongo-%s-Groove-reel" % V)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(sr), "-ac", "2", "-i", "-", "-codec:a", "libmp3lame", "-b:a", "256k", name + ".mp3"],
               input=(y * 32767).astype(np.int16).tobytes(), check=True)
back = np.abs(np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", name + ".mp3", "-f", "f32le", "-"], check=True, capture_output=True).stdout, np.float32)).max(); assert back < 1, "the MP3 comes back over full scale"
end = len(y) / sr; length = "%d:%02d" % (int(end) // 60, int(round(end)) % 60)
open(name + "-timings.txt", "w", encoding="utf-8").write("\n".join(h.replace("{V}", V).replace("{LEN}", length) for h in head) + "\n\n" + "\n".join(lines) + "\n")
print("%s.mp3: %s, peak %.2f dBFS, %.2f once decoded" % (name, length, 20 * np.log10(np.abs(y).max()), 20 * np.log10(back)))
