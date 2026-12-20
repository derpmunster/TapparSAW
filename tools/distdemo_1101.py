#!/usr/bin/env python3
# Puts the 1.10.1 distortion demo together: each preset's 1.10.0 take, a short gap, its 1.10.1 take, a longer gap.
# One common peak level for all takes, so their loudness compares as the library has it. Writes the MP3 and a timings list.
#   python3 tools/distdemo_1101.py /tmp/dd_before /tmp/dd_after "<out>.mp3" "<out> - timings.txt"
import subprocess, sys
import numpy as np
before, after, mp3, timings = sys.argv[1:5]
RATE, GAP, PAIR = 48000, .6, 1.4
def takes(d):
    rows = [l.rstrip('\n').split('|') for l in open(d + '/takes.txt')]
    return [(r, np.fromfile(f'{d}/{i}.f32', dtype=np.float32).reshape(-1, 2)) for i, r in enumerate(rows)]
old, new = takes(before), takes(after)
peak = max(np.abs(a).max() for _, a in old + new); gain = 10 ** (-1 / 20) / peak  # -1 dBFS for the loudest moment
def k_loud(a):  # a plain RMS in dB, enough to show whether a take got quieter
    return 20 * np.log10(np.sqrt(np.mean(a.astype(np.float64) ** 2)) + 1e-12)
def what(r):
    name, typ, mix, drive, fd, fdt = r
    fx = 'Distortion off' if float(mix) < .005 else f'Distortion {typ}, mix {round(float(mix) * 100)} %, drive {float(drive):.2f}'
    return f'{fx}; filter drive {float(fd):.2f} {fdt}'
out, lines, t = [], ['TapparSAW 1.10.1 - distortion before and after', 'Each preset plays twice: first as 1.10.0 had it, then as 1.10.1 has it. Same notes, 124 BPM, A minor.',
                    'Both takes are at the level the library sets; nothing was evened out between them. Made by measurement: nobody listened to it where it was made.', ''], 0.
silence = lambda s: np.zeros((int(s * RATE), 2), np.float32)
for (ro, a), (rn, b) in zip(old, new):
    lines.append(f'{int(t // 60)}:{t % 60:04.1f}  {ro[0]}, 1.10.0: {what(ro)}'); out += [a, silence(GAP)]; t += len(a) / RATE + GAP
    lines.append(f'{int(t // 60)}:{t % 60:04.1f}  {rn[0]}, 1.10.1: {what(rn)} (level {k_loud(b) - k_loud(a):+.1f} dB)'); out += [b, silence(PAIR)]; t += len(b) / RATE + PAIR
    lines.append('')
mix = (np.concatenate(out) * gain).astype(np.float32)
subprocess.run(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'f32le', '-ar', str(RATE), '-ac', '2', '-i', '-', '-codec:a', 'libmp3lame', '-b:a', '192k', mp3], input=mix.tobytes(), check=True)
open(timings, 'w').write('\n'.join(lines) + f'Length {int(t // 60)}:{t % 60:04.1f}\n')
print('\n'.join(lines))
