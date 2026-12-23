"""The 1.16 reel: put the sections from tools/reel_116.cpp in order, make them equally loud and write the MP3 and the timings.

    python3 tools/reel_116.py <sections> <out dir> <version>      (dev/reel.sh runs all of it)

What is played stands in tools/reel_116.txt. Every section is as loud as the next to the ear (the broadcast loudness curve, over the parts that sound), only the
softly played piano pieces stay up to 3 dB softer, and a second lies between two. Peaks are held under -1 dB, and never by more than 3 dB: a section with sharper
strokes than that is turned down instead, so that no attack is flattened.
"""
import subprocess, sys, wave, numpy as np
SR, LEVEL, CEIL = 48000, -16., 10 ** (-1 / 20)
def read(path):
    a = np.fromfile(path, dtype=np.float32).reshape(-1, 2); on = np.nonzero(np.abs(a).max(axis=1) > 5e-4)[0]; return a[max(on[0] - 480, 0):on[-1] + int(.05 * SR)]
def loudness(a):  # ITU-R BS.1770: a shelf and a high-pass, then the blocks of .4 s within 10 dB of the mean
    n = 1 << int(np.ceil(np.log2(len(a)))); z = np.exp(-2j * np.pi * np.fft.rfftfreq(n)); H = np.ones(len(z), complex)
    for b, c in (((1.53512485958697, -2.69169618940638, 1.19839281085285), (-1.69065929318241, .73248077421585)), ((1, -2, 1), (-1.99004745483398, .99007225036621))): H *= (b[0] + b[1] * z + b[2] * z * z) / (1 + c[0] * z + c[1] * z * z)
    y = np.fft.irfft(np.fft.rfft(a, n, axis=0) * H[:, None], n, axis=0)[:len(a)]; w = int(.4 * SR); p = np.array([(y[i:i + w] ** 2).sum(1).mean() for i in range(0, len(y) - w, w // 4)])
    return -.691 + 10 * np.log10(p[p > .1 * p.mean()].mean())
def limit(x):  # the peaks over the ceiling turned down for a few milliseconds
    hop = 48; n = len(x) // hop + 1; pk = np.array([np.abs(x[i * hop:(i + 1) * hop]).max(initial=0) for i in range(n)]); need = np.minimum(1, CEIL / np.maximum(pk, 1e-9)); g = need.copy()
    for d in range(1, 6): g[:-d] = np.minimum(g[:-d], need[d:])  # 5 ms ahead
    for i in range(1, n): g[i] = min(g[i], 1 - (1 - g[i - 1]) * .98)  # and about 50 ms to let go
    return np.clip(x * np.interp(np.arange(len(x)), np.arange(n) * hop, g)[:, None], -CEIL, CEIL), 20 * np.log10(g.min())
def main():
    src, out, ver = sys.argv[1:4]; name = f'TapparSAW-{ver}-Demo-reel'; parts, lines, t = [], [], 0.
    stamp = lambda: f'{int(t // 60)}:{int(t % 60):02d}'
    for f, label in (l.rstrip('\n').split('\t') for l in open(f'{src}/reel.txt', encoding='utf-8')):
        if not f: lines += ['', label]; continue
        a = read(f'{src}/{f}'); own = loudness(a); want = LEVEL + max(-3., min(0., (own + 29) * .25)); gain = min(want - own, 20 * np.log10(CEIL / np.abs(a).max()) + 3); a, held = limit(a * 10 ** (gain / 20))
        print(f'{stamp():>5}  {len(a) / SR:5.1f} s  {own:6.1f} -> {own + gain:6.1f} LUFS, peaks held {-held:.1f} dB  {label}')
        lines.append(f'{stamp()}  {label}'); parts += [a, np.zeros((SR, 2), np.float32)]; t += len(a) / SR + 1
    x = np.concatenate(parts[:-1])
    with wave.open(f'{src}/{name}.wav', 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x * 32767 + np.random.default_rng(1).triangular(-1, 0, 1, x.shape)).round().clip(-32768, 32767).astype(np.int16).tobytes())
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', f'{src}/{name}.wav', '-b:a', '192k', f'{out}/{name}.mp3'], check=True)
    open(f'{out}/{name}-timings.txt', 'w', encoding='utf-8').write(f'TapparSAW {ver} demo reel: basses, licks and riffs, and acoustic pianos, {stamp()}\nEvery sound is a preset as it opens. No Flair, no other instruments.\n' + '\n'.join(lines) + '\n')
    print(stamp(), 'peak %.2f' % np.abs(x).max())
if __name__ == '__main__': main()
