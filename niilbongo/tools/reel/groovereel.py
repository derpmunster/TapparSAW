# The groove reel (1.0.10, a tool since 1.0.11): renders reel.txt's segments with the groovereel binary, matches their loudness, joins them
# bar to bar under one look-ahead limiter, and writes NiilBongo-<V>-Groove-reel.mp3 and NiilBongo-<V>-Groove-reel-timings.txt.
#   python3 groovereel.py <groovereel binary> <work folder> <output folder> <version>        (dev/reel.sh does it all)
import os, subprocess, sys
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
    x = np.fromfile(os.path.join(work, "seg%02d.raw" % int(out.split()[0])), dtype=np.int16).reshape(-1, 2).astype(np.float64) / 32768
    segs.append(dict(r, len=float(out.split()[1]), x=x, kit=int(f[0]), flags=int(f[4]), pair=len(f) > 5, song=song))

def kw(x): # K-weighting (BS.1770, 48 kHz)
    n = 1 << int(np.ceil(np.log2(len(x) + 4800))); fr = np.fft.rfftfreq(n, 1 / sr); z = np.exp(-2j * np.pi * fr / sr)
    H = lambda b, a: (b[0] + b[1] * z + b[2] * z * z) / (a[0] + a[1] * z + a[2] * z * z)
    h = H([1.53512485958697, -2.69169618940638, 1.19839281085285], [1, -1.69065929318241, 0.73248077421585]) * H([1.0, -2.0, 1.0], [1, -1.99004745483398, 0.99007225036621])
    return np.fft.irfft(np.fft.rfft(x, n, axis=0) * h[:, None], n, axis=0)[: len(x)]
def lufs(x):
    y = kw(x); blk = int(.4 * sr); hop = int(.1 * sr); ms = np.array([(y[s:s + blk] ** 2).sum(1).mean() for s in range(0, len(y) - blk, hop)])
    l = -.691 + 10 * np.log10(ms + 1e-12); ms = ms[l > -70]
    rel = -.691 + 10 * np.log10(ms.mean()) - 10; l = -.691 + 10 * np.log10(ms + 1e-12)
    return -.691 + 10 * np.log10(ms[l > rel].mean())
def limit(x, ceil=10 ** (-1 / 20)): # look-ahead peak limiter to -1 dBFS: 1 ms blocks, 3 ms look-ahead, 80 ms release
    B = 48; nb = len(x) // B + 1; pad = np.zeros((nb * B, 2)); pad[:len(x)] = x
    pk = np.abs(pad).reshape(nb, B, 2).max(axis=(1, 2)); need = np.minimum(1, ceil / np.maximum(pk, 1e-9)); m = need.copy()
    for sh in range(1, 4): m[:-sh] = np.minimum(m[:-sh], need[sh:]); m[sh:] = np.minimum(m[sh:], need[:-sh])
    rel = np.exp(-1 / 80.); g = np.empty(nb); cur = 1.0
    for i in range(nb): cur = m[i] if m[i] < cur else min(m[i], 1 - (1 - cur) * rel); g[i] = cur
    return np.clip(x * np.interp(np.arange(nb * B), np.arange(nb) * B + B / 2, g)[:len(x), None], -ceil, ceil)

TARGET, LIMIT = -16.5, 4.0 # LUFS, and the most the limiter may take off a drum's peak, dB: the grooves' dynamics are what the reel shows (1.0.13; it was -15 and no bound)
total = int((sum(s["len"] for s in segs) + 2.5) * sr); out = np.zeros((total, 2)); t = 0.0; lines = []
ts = lambda t: "%d:%04.1f" % (int(t) // 60, t % 60)
for k, s in enumerate(segs):
    n = int(round(s["len"] * sr)); x = s["x"]; body = x[:n]
    solo = not s["pair"] and 12 <= s["kit"] <= 19 # a percussion kit alone: a little quieter, as accompaniment
    tgt = TARGET - 4 if "Brushes" in s["name"] else TARGET - 2.5 if solo else TARGET
    g = 10 ** ((tgt - lufs(body[3 * n // 4:] if s["flags"] & 32 else body)) / 20) # soft to hard: its full-strength last bar is matched to the others
    cap = 10 ** (((6 if solo and not s["flags"] & 64 else LIMIT) - 1) / 20) / np.abs(body).max()
    while solo and g < cap and lufs(limit(body * g)) < tgt: g *= 10 ** (.25 / 20) # short hand-drum strokes lose loudness in the limiter: raise the gain until the limited segment is there
    g = min(g, cap)
    tl = 2.0 if k == len(segs) - 1 else .9
    y = x[: n + int(tl * sr)].copy() * g; y[n:] *= np.linspace(1, 0, len(y) - n)[:, None] ** 2 # the tail fades under the next groove
    a = int(round(t * sr)); out[a:a + len(y)] += y[: total - a]
    lines.append("%s  %s  %s" % (ts(t), s["name"], s["what"]))
    bar = s["len"] / (sum(s["song"]) or 4 + (.25 if s["flags"] & 4 else 0)) # a step is a bar, in a song a section
    for i, step in enumerate(s["steps"]): lines.append("    %s  %s" % (ts(t + (sum(s["song"][:i]) if s["song"] else i) * bar), step))
    print("%-40s %+5.1f dB  %5.1f LUFS, limited %.1f dB" % (s["name"], 20 * np.log10(g), lufs(limit(body * g)), max(0, 20 * np.log10(g * np.abs(body).max()) + 1)))
    t += s["len"]
y = limit(out); end = len(y) / sr
os.makedirs(outdir, exist_ok=True)
name = os.path.join(outdir, "NiilBongo-%s-Groove-reel" % V)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-f", "s16le", "-ar", str(sr), "-ac", "2", "-i", "-", "-codec:a", "libmp3lame", "-b:a", "256k", name + ".mp3"],
               input=(y * 32767).astype(np.int16).tobytes(), check=True)
length = "%d:%02d" % (int(end) // 60, int(round(end)) % 60)
open(name + "-timings.txt", "w", encoding="utf-8").write("\n".join(h.replace("{V}", V).replace("{LEN}", length) for h in head) + "\n\n" + "\n".join(lines) + "\n")
print("%s.mp3: %s, peak %.2f dBFS" % (name, length, 20 * np.log10(np.abs(y).max())))
