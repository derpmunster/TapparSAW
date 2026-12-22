"""The 1.14 reel: put the sections from tools/reel_114.cpp in order, make them equally loud and write the MP3 and the timings.

    python3 tools/reel_114.py <sections> <out dir> <version>      (dev/reel.sh runs all of it)

Every section is as loud as the next to the ear (the broadcast loudness curve, over the parts that sound), half a second between a solo
and the same solo with its band, 1.2 seconds between the rest; -14 dB RMS over the whole, peaks held under -0.5 dB.
"""
import sys, wave, subprocess, numpy as np
SR = 48000
def read(path):
    with wave.open(path) as w: a = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, 2).astype(np.float32) / 32768
    on = np.nonzero(np.abs(a).max(axis=1) > 5e-4)[0]; return a[:on[-1] + int(.05 * SR)]
def loudness(a):  # ITU-R BS.1770: a shelf and a high-pass, then the blocks of .4 s within 10 dB of the mean
    n = 1 << int(np.ceil(np.log2(len(a)))); z = np.exp(-2j * np.pi * np.fft.rfftfreq(n)); H = np.ones(len(z), complex)
    for b, c in (((1.53512485958697, -2.69169618940638, 1.19839281085285), (-1.69065929318241, .73248077421585)), ((1, -2, 1), (-1.99004745483398, .99007225036621))): H *= (b[0] + b[1] * z + b[2] * z * z) / (1 + c[0] * z + c[1] * z * z)
    y = np.fft.irfft(np.fft.rfft(a, n, axis=0) * H[:, None], n, axis=0)[:len(a)]; w = int(.4 * SR); p = np.array([(y[i:i + w] ** 2).sum(1).mean() for i in range(0, len(y) - w, w // 4)])
    return 10 * np.log10(p[p > .1 * p.mean()].mean())
def limit(x, ceil=.94):  # the peaks over the ceiling turned down for a few milliseconds
    hop = 48; n = len(x) // hop + 1; pk = np.array([np.abs(x[i * hop:(i + 1) * hop]).max(initial=0) for i in range(n)]); need = np.minimum(1, ceil / np.maximum(pk, 1e-9))
    g = need.copy()
    for d in range(1, 6): g[:-d] = np.minimum(g[:-d], need[d:])  # 5 ms ahead
    for i in range(1, n): g[i] = min(g[i], 1 - (1 - g[i - 1]) * .98)  # and about 50 ms to let go
    return x * np.interp(np.arange(len(x)), np.arange(n) * hop, g)[:, None]
def main():
    src, out, ver = sys.argv[1:4]; name = f'TapparSAW-{ver}-Demo-reel'; parts, lines, t = [], [], 0.
    stamp = lambda: f'{int(t // 60)}:{int(t % 60):02d}'
    for f, label in (l.rstrip('\n').split('\t') for l in open(f'{src}/reel.txt')):
        if f == 's01a': lines += ['Part 1. Ten of the 170 new guitar solos, one of each style: alone, then with the band', '']
        if f == 'r01': lines += ['', 'Part 2. The riffs', '']
        a = read(f'{src}/{f}.wav'); a = a * 10 ** ((-16 - loudness(a)) / 20); lines.append(f'{stamp()}  {label}'); gap = .5 if f.endswith('a') else 1.2
        parts += [a, np.zeros((int(gap * SR), 2), np.float32)]; t += len(a) / SR + gap
    x = np.concatenate(parts)
    for _ in range(3): x = limit(x * (10 ** (-14 / 20) / np.sqrt((x ** 2).mean())))  # the limiter takes a little off, so again
    with wave.open(f'{src}/{name}.wav', 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes())
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', f'{src}/{name}.wav', '-b:a', '192k', f'{out}/{name}.mp3'], check=True)
    open(f'{out}/{name}-timings.txt', 'w').write(f'TapparSAW {ver} demo reel: guitar solos and riffs, {stamp()}\nEvery sound is a preset as it opens, playing Axechops phrases. No Flair, no other instruments.\n\n' + '\n'.join(lines) + '\n')
    print(stamp(), 'rms %.1f dB, peak %.2f' % (20 * np.log10(np.sqrt((x ** 2).mean())), np.abs(x).max()))
main()
