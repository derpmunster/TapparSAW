"""Assemble a checkpoint MP3 for the 1.13 guitar run: before/after pairs of probe renders.

    python3 dev/bench/checkpoint_113.py <before dir> <after dir> <out.mp3> <label> [name ...]

Each name is a probe render (n_..., c_..., p_...); the before plays, a .5 s gap, the after, then 1.2 s to the next pair.
The whole is set to -14 dB RMS and written with ffmpeg; a timings text file sits next to the MP3.
"""
import sys, wave, subprocess, numpy as np
SR = 48000
def read(path):
    with wave.open(path) as w:
        a = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, w.getnchannels()).astype(np.float32) / 32768
    return a if a.shape[1] == 2 else np.repeat(a, 2, axis=1)
def trim(a, tail=.08):  # drop the silence after the last sound, keep a short tail
    env = np.abs(a).max(axis=1); nz = np.nonzero(env > 1e-4)[0]
    return a[: (nz[-1] + int(tail * SR)) if len(nz) else len(a)]
def main():
    before, after, out, label, names = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[5:]
    parts, times, t = [], [], 0.
    for n in names:
        b, a = trim(read(f"{before}/{n}.wav")), trim(read(f"{after}/{n}.wav"))
        times.append((t, n.replace('_', ' '), len(b) / SR, len(a) / SR))
        parts += [b, np.zeros((int(.5 * SR), 2), np.float32), a, np.zeros((int(1.2 * SR), 2), np.float32)]
        t += (len(b) + len(a)) / SR + 1.7
    x = np.concatenate(parts); rms = np.sqrt((x ** 2).mean()); x *= 10 ** (-14 / 20) / max(rms, 1e-9)
    pk = np.abs(x).max()
    if pk > .98: x *= .98 / pk
    raw = (np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes()
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-f', 's16le', '-ar', str(SR), '-ac', '2', '-i', '-', '-b:a', '192k', out], input=raw, check=True)
    with open(out.rsplit('.', 1)[0] + ' timings.txt', 'w') as f:
        f.write(f"{label}\nEach item: before (1.12.0), half a second, after; -14 dB RMS.\n\n")
        for t0, n, lb, la in times: f.write(f"{int(t0 // 60)}:{t0 % 60:04.1f}  {n}  (before {lb:.1f} s, after {la:.1f} s)\n")
        f.write(f"\nLength {int(t // 60)}:{t % 60:04.1f}\n")
main()
