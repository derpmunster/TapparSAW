"""The release's videos: TapparSAW's real window, filmed while it plays the demo reel, under the reel's own sound. dev/video.sh runs it.

    python3 tools/video.py <reel.mp3> <plan.json> <film.exe> <out dir> <version> <tools/site_xy.txt> [wide|tall]      (from the repository's root)

wide is the whole reel, 1920 x 1080. tall is a short for phones, 1080 x 1920 and under a minute: the sounds that the reel's list names in its line "# short: A, B, C".
The plan comes from tools/site.py (VIDEO=plan.json): when each sound starts and what plays it. tools/film.cpp plays it again and hands over its window 30 times a second; here the
first oscillator and the filter are cut out of it and set beside the sound's name, its notes and, in the wide one, the wave that is heard. Colors, type and wordmark are the window's own.
If the Synth page changes, look at PART and MARK. Needs Pillow, numpy, ffmpeg, and Wine with a screen of 3000 x 1800 (DISPLAY).
"""
import json, os, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np
from PIL import Image, ImageDraw, ImageFont
reel, plan, film, out, V, rows = sys.argv[1:7]; TALL = sys.argv[7:] == ["tall"]; FPS, END, SR = 30, 3.0, 48000; W, H, ZOOM = (1080, 1920, 2.6) if TALL else (1920, 1080, 2.25)
WORDS, QUIET, ACCENT = (255, 255, 255), (184, 202, 242), (247, 130, 32); GROUND, BAND, EDGE, WELL, GRID, TRACK, LAMP = (16, 38, 107), (9, 22, 70), (255, 255, 255), (6, 13, 44), (34, 56, 124), (48, 76, 156), (150, 200, 255)  # kSkins[0] in ui/Skins.h
px = lambda *b: [int(round(v * ZOOM)) for v in b]; MARK, PART = px(20, 12, 252, 60), px(8, 78, 380, 496)  # in the window at 100 %: the wordmark; the first oscillator over the filter
font = lambda size, bold=True: ImageFont.truetype("ui/fonts/IBMPlexSansCondensed-%s.ttf" % ("SemiBold" if bold else "Medium"), size)
if TALL: HEAD, X, COL, NAME_Y, NAME = 150, 60, 960, 180, 112; ROLL, WAVE, AT = (X, 1536, COL, 180), None, ((W - PART[2] + PART[0]) // 2, 432)
else: HEAD, X, COL, NAME_Y, NAME = 104, 64, 900, 150, 116; ROLL, WAVE, AT = (X, 470, COL, 300), (X, 794, COL, 150), (W - 40 - (PART[2] - PART[0]), HEAD + 4 + (H - 10 - HEAD - 4 - (PART[3] - PART[1])) // 2)
show = json.load(open(plan)); name = os.path.join(out, "TapparSAW-%s-%s.mp4" % (V, "Short" if TALL else "Demo-reel"))
if TALL:
    want = next((l.split(":", 1)[1] for l in open(rows, encoding="utf-8") if l.startswith("# short:")), None); assert want, rows + ' needs a line "# short: A, B, C", the sounds of the short'
    show = [next(s for s in show if s["name"] == n.strip()) for n in want.split(",")]; assert sum(s["to"] - s["at"] for s in show) + END < 60, "the short is longer than a minute"
sound = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", reel, "-ac", "1", "-ar", str(SR), "-f", "f32le", "-"], capture_output=True, check=True).stdout, np.float32)
t = 0
for s in show: long = s["to"] - s["at"]; s["frames"] = round((t + long) * FPS) - round(t * FPS); t += long  # whole pictures that never drift from the sound
LONG = sum(s["frames"] for s in show); work = tempfile.mkdtemp()
CODE = ["-c:v", "libx264", "-preset", "medium", "-crf", "21", "-tune", "animation", "-pix_fmt", "yuv420p", "-colorspace", "bt709", "-color_primaries", "bt709", "-color_trc", "bt709", "-video_track_timescale", "15360"]

def words(d, text, size, wide):  # in as many lines as it takes
    lines = [""]
    for w in text.split(): lines = lines[:-1] + [(lines[-1] + " " + w).strip()] if d.textlength((lines[-1] + " " + w).strip(), font=font(size, False)) <= wide else lines + [w]
    return "\n".join(lines)
def roll(notes, beats):  # the notes as they wait, and once they are played
    x, y, w, h = ROLL; keys = [n[3] for n in notes] or [60]; low, high = min(keys), max(keys); pad = max(0, 14 - (high - low)) / 2; low -= pad + 1; high += pad + 1; lane = h / (high - low + 1); both = []
    for lit in (False, True):
        im = Image.new("RGB", (w, h), WELL); d = ImageDraw.Draw(im)
        for b in range(0, int(beats) + 1, 1 if beats <= 17 else 4): d.line((w * b / beats, 0, w * b / beats, h), fill=GRID if b % 4 == 0 else (16, 28, 72))
        for a, n, v, k in notes:
            if a < beats: top = (high - k) * lane; d.rectangle((w * a / beats + 1, top + 1, max(w * a / beats + 8, w * (a + n) / beats - 2), top + max(4, lane - 2)), ACCENT if lit else (128, 150, 210))
        both.append(np.asarray(im))
    return both
def wave(at, full):  # what is heard at this moment, 25 ms of it, held still by its rising zero crossing. full: the sound's own peak
    n = int(.025 * SR); a = max(0, int(at * SR) - n); part = sound[a:a + 2 * n]; x, y, w, h = WAVE; im = Image.new("RGB", (w, h), WELL); d = ImageDraw.Draw(im); d.line((0, h // 2, w, h // 2), fill=GRID)
    if len(part) < 2 * n: return np.asarray(im)
    up = np.nonzero((part[:n] <= 0) & (part[1:n + 1] > 0))[0]; k = max(up, key=lambda i: part[i:i + 48].sum()) if len(up) else 0; p = part[k:k + n]
    d.line([(w * i / (n - 1), h / 2 - float(np.clip(v / full, -1, 1)) * (h / 2 - 6)) for i, v in enumerate(p)], fill=WORDS, width=3, joint="curve"); return np.asarray(im)

def segment(k):
    s = show[k]; n = s["frames"]
    p = subprocess.Popen(["wine", film, str(round(ZOOM * 100)), "%.4f" % (n / FPS)], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.PIPE, env=dict(PATH="/usr/bin:/bin", HOME=os.environ["HOME"], LC_ALL="C.UTF-8", DISPLAY=os.environ["DISPLAY"], WINEDEBUG="-all"))  # nothing else: Wine trips over some of what a cloud workspace sets
    p.stdin.write("\n".join(["clip x %g %s" % (s["bpm"] or 120, s["name"])] + s["words"]).encode()); p.stdin.close(); size, bpm, notes, said = None, 0, [], b""
    for line in iter(p.stderr.readline, b""):
        said += line; w = line.split()
        if w[:1] == [b"size"]: size = tuple(map(int, w[1:]))
        elif w[:1] == [b"bpm"]: bpm = float(w[1])
        elif w[:1] == [b"note"]: notes.append(tuple(map(float, w[1:])))
        elif w[:1] == [b"go"]: break
    else: raise SystemExit("the film of %s did not start: %s" % (s["name"], said.decode("latin-1")))
    off = (s["lead"] - .05) * bpm / 60; beats = (s["to"] - s["at"] - s["lead"]) * bpm / 60  # the film's own breath before the first note is .05 s
    if not s["lead"]: notes = [(max(0, a - off), l, v, q) for a, l, v, q in notes]
    if abs(beats - round(beats / 4) * 4) < 1.2: beats = round(beats / 4) * 4  # whole bars, where it rings a little longer
    fw, fh = size; take = lambda: np.frombuffer(p.stdout.read(fw * fh * 4), np.uint8).reshape(fh, fw, 4)[:, :, 2::-1]; now = take()
    if now[PART[1]:PART[3], PART[0]:PART[2]].std() < 5: raise SystemExit("the window of %s is not in the picture: is there a screen on DISPLAY?" % s["name"])
    im = Image.new("RGB", (W, H), GROUND); d = ImageDraw.Draw(im); d.rectangle((0, 0, W, HEAD), BAND); d.rectangle((0, HEAD, W, HEAD + 3), EDGE)
    mark = Image.fromarray(now[MARK[1]:MARK[3], MARK[0]:MARK[2]].copy()); tall = 118 if TALL else 88; mark = mark.resize((mark.width * tall // mark.height, tall), Image.LANCZOS); im.paste(mark, (X - 14, (HEAD - tall) // 2)); part = s.get("part", "")
    if part and TALL: d.text((W - X, HEAD // 2 - 26), part, font=font(46), fill=ACCENT, anchor="rm"); d.text((W - X, HEAD // 2 + 28), V, font=font(36, False), fill=QUIET, anchor="rm")  # the style that plays
    else: d.text((W - X, HEAD // 2), V, font=font(44), fill=WORDS, anchor="rm"); d.text((W // 2, HEAD // 2), part, font=font(52), fill=ACCENT, anchor="mm")
    z = NAME
    while d.textlength(s["name"], font=font(z)) > COL: z -= 2
    d.text((X - 4, NAME_Y), s["name"], font=font(z), fill=WORDS); says = s["says"][:1].upper() + s["says"][1:]; d.multiline_text((X, 322 if TALL else 312), words(d, says, 38 if TALL else 40, COL), font=font(38 if TALL else 40, False), fill=QUIET, spacing=0 if TALL else 6)
    if not TALL: d.text((X, H - 74), "Drums: NiilBongo. All else: TapparSAW" if s.get("drums") else "Every sound is TapparSAW, the drums too", font=font(32, False), fill=QUIET); d.text((X + COL, H - 74), "%d bpm" % round(bpm), font=font(32), fill=QUIET, anchor="ra")
    for j in range(len(show)): a, b = (W * sum(q["frames"] for q in show[:m]) / LONG for m in (j, j + 1)); d.rectangle((a, H - 10, b - 3, H), ACCENT if j < k else TRACK)
    full = float(np.abs(sound[int(s["at"] * SR):int(s["to"] * SR)]).max()) * .65; ground = np.asarray(im); left = W * sum(q["frames"] for q in show[:k]) / LONG; dim, lit = roll(notes, beats); rx, ry, rw, rh = ROLL
    enc = subprocess.Popen(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "%dx%d" % (W, H), "-r", str(FPS), "-i", "-", "-vf", "scale=out_color_matrix=bt709:out_range=tv", *CODE, "-threads", "2", "%s/%02d.mp4" % (work, k)], stdin=subprocess.PIPE)
    for f in range(n):
        if f: now = take()
        page = ground.copy(); part = now[PART[1]:PART[3], PART[0]:PART[2]]; page[AT[1]:AT[1] + part.shape[0], AT[0]:AT[0] + part.shape[1]] = part; sec = f / FPS
        at = min(rw, max(0, int(rw * (sec - s["lead"]) * bpm / 60 / beats))); lap = page[ry:ry + rh, rx:rx + rw]; lap[:] = dim; lap[:, :at] = lit[:, :at]; lap[:, at:at + 4] = LAMP
        if WAVE: wx, wy, ww, wh = WAVE; seen = seen if f % 2 else wave(s["at"] + sec, full); page[wy:wy + wh, wx:wx + ww] = seen  # 15 a second: calmer, and a much smaller file
        page[H - 10:, int(left):max(int(left) + 1, int(left + W * (f + 1) / LONG))] = ACCENT; enc.stdin.write(page.tobytes())
    enc.stdin.close(); assert enc.wait() == 0; p.stdout.close(); p.wait()
    if k == 0:
        big = Image.fromarray(now[MARK[1]:MARK[3], MARK[0]:MARK[2]].copy()); end = Image.new("RGB", (W, H), BAND); d = ImageDraw.Draw(end); end.paste(big, ((W - big.width) // 2, H // 2 - 200))
        d.text((W // 2, H // 2 + 30), "Free for Windows and Mac", font=font(76), fill=WORDS, anchor="mm"); d.text((W // 2, H // 2 + 118), "FL Studio plugin and VST3", font=font(50, False), fill=QUIET, anchor="mm"); d.text((W // 2, H // 2 + 230), "eetusalin.fi/projects/tapparsaw", font=font(50), fill=ACCENT, anchor="mm"); end.save(work + "/end.png")
    print("%2d  %5.1f s  %s" % (k + 1, n / FPS, s["name"]), flush=True)
with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) - 1)) as crew: list(crew.map(segment, range(len(show))))
subprocess.run(["ffmpeg", "-v", "error", "-y", "-loop", "1", "-r", str(FPS), "-t", str(END), "-i", work + "/end.png", "-vf", "scale=out_color_matrix=bt709:out_range=tv", *CODE, work + "/end.mp4"], check=True)
open(work + "/list.txt", "w").write("".join("file '%02d.mp4'\n" % k for k in range(len(show))) + "file 'end.mp4'\n"); cuts = []  # [from, to, seconds of fading out]: neighbors in the reel stay in one piece, any other cut is faded this fast
for s in show:
    if cuts and abs(cuts[-1][1] - s["at"]) < 1e-3: cuts[-1][1] = s["to"]
    else: cuts.append([s["at"], s["to"], .02])
if abs(cuts[-1][1] - max(s["to"] for s in json.load(open(plan)))) < 1e-3: cuts[-1][1:] = cuts[-1][1] + END, 1.5  # the reel's last sound rings out under the end card
heard = "".join("[0:a]atrim=%.4f:%.4f,asetpts=PTS-STARTPTS,afade=t=in:d=0.02,afade=t=out:st=%.4f:d=%g[a%d];" % (a, b, b - a - f, f, k) for k, (a, b, f) in enumerate(cuts)) + "".join("[a%d]" % k for k in range(len(cuts))) + "concat=n=%d:v=0:a=1,apad=whole_dur=%.4f[a]" % (len(cuts), LONG / FPS + END)
subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", reel, "-f", "concat", "-i", work + "/list.txt", "-filter_complex", heard, "-map", "1:v", "-map", "[a]", "-c:v", "copy", "-c:a", "aac", "-b:a", "256k", "-movflags", "+faststart", name], check=True)
print("%s: %.1f s, %.1f MB" % (name, LONG / FPS + END, os.path.getsize(name) / 1e6))
