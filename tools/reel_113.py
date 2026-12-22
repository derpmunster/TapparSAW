"""The 1.13 guitar reel: put the sections from tools/reel_113.cpp in order, level them and write the MP3 and the timings.

    python3 tools/reel_113.py <new dir> <before dir> <out dir> <version> <before version>      (dev/reel.sh runs all of it)

<new dir> holds the sounds, styles and pairs of this version, and gets the WAV; <before dir> the pairs rendered by the version before.
Half a second inside a group, 1.2 seconds between groups; -14 dB RMS over the whole, peaks held under -0.5 dB.
"""
import sys, wave, subprocess, numpy as np
SR = 48000
def read(path):
    with wave.open(path) as w: a = np.frombuffer(w.readframes(w.getnframes()), dtype=np.int16).reshape(-1, 2).astype(np.float32) / 32768
    on = np.nonzero(np.abs(a).max(axis=1) > 5e-4)[0]; return a[:on[-1] + int(.05 * SR)]
def limit(x, ceil=.94):  # the peaks over the ceiling turned down for a few milliseconds
    hop = 48; n = len(x) // hop + 1; pk = np.array([np.abs(x[i * hop:(i + 1) * hop]).max(initial=0) for i in range(n)]); need = np.minimum(1, ceil / np.maximum(pk, 1e-9))
    g = need.copy()
    for d in range(1, 6): g[:-d] = np.minimum(g[:-d], need[d:])  # 5 ms ahead
    for i in range(1, n): g[i] = min(g[i], 1 - (1 - g[i - 1]) * .98)  # and about 50 ms to let go
    return x * np.interp(np.arange(len(x)), np.arange(n) * hop, g)[:, None]
def main():
    new, old, out, ver, before = sys.argv[1:6]; name = f'TapparSAW-{ver}-Demo-reel'
    rows = lambda d, w: [l.rstrip('\n').split('\t') for l in open(f'{d}/{w}.txt')]
    parts, lines, t = [], [], 0.
    def add(a, gap): nonlocal t; parts.extend([a, np.zeros((int(gap * SR), 2), np.float32)]); t += len(a) / SR + gap
    stamp = lambda: f'{int(t // 60)}:{int(t % 60):02d}'
    lines += ['Part 1. The named sounds and the amps', '']; sounds = rows(new, 'sounds')
    for i, (f, label, what) in enumerate(sounds): lines.append(f'{stamp()}  {label} ({what})'); add(read(f'{new}/{f}.wav'), .5 if i >= 8 and i < len(sounds) - 1 else 1.2)
    lines += ['', 'Part 2. The ten styles, each part alone and then all four', '']
    for f, label, what in rows(new, 'styles'): lines.append(f'{stamp()}  {label} ({what})'); add(read(f'{new}/{f}.wav'), 1.2 if f.endswith('e') else .5)
    lines += ['', f'Part 3. Before and after: {before} first, then {ver}', '']
    for f, label, what in rows(new, 'pairs'):
        a = stamp(); add(read(f'{old}/{f}.wav'), .5); lines.append(f'{a}  {label}: {before}, then {stamp()}  {ver} ({what})'); add(read(f'{new}/{f}.wav'), 1.2)
    x = np.concatenate(parts)
    for _ in range(3): x = limit(x * (10 ** (-14 / 20) / np.sqrt((x ** 2).mean())))  # the limiter takes a little off, so again
    raw = (np.clip(x, -1, 1) * 32767).astype(np.int16).tobytes()
    with wave.open(f'{new}/{name}.wav', 'wb') as w: w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(raw)
    subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', f'{new}/{name}.wav', '-b:a', '192k', f'{out}/{name}.mp3'], check=True)
    open(f'{out}/{name}-timings.txt', 'w').write(f'TapparSAW {ver} demo reel: guitars, {stamp()}\nEvery sound is a preset as it opens, playing Axechops phrases. No Flair, no other instruments.\n\n' + '\n'.join(lines) + '\n')
    print(stamp(), 'rms %.1f dB, peak %.2f' % (20 * np.log10(np.sqrt((x ** 2).mean())), np.abs(x).max()))
main()
