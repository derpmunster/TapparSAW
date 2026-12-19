#!/usr/bin/env python3
"""Measures single drum hits of the demo kit, since nobody listens here: for each drum the length (to -30 dB), the peak, the pitch of the
body at 10 ms and 100 ms (strongest partial under 500 Hz), the centroid and the share of energy per band. Usage: python3 dev/bench/drum16.py [kit args as python dict]"""
import sys, os, wave, numpy as np
sys.argv = ['x', '/tmp/drum16'] + sys.argv[1:]; sys.path.insert(0, 'tools'); import demo_16 as d
names = sys.argv[2:] or list(d.DRUMS)
print('%-8s  len(ms) peak   f@10ms f@100ms  cent   sub  low  mid high  air   rms' % 'drum')
for what in names:
    s = d.Song(120, 1, -14); k = d.kit(s); d.hit(s, k, what, 0, .9); f = '/tmp/drum16/%s.txt' % what
    open(f, 'w').write('song 120 4 -14\n' + '\n'.join(s.lines) + '\n'); os.system('/tmp/render_16 "%s" /tmp/drum16/%s.wav /tmp/drum16 >/dev/null' % (f, what))
    x = sum(np.fromfile('/tmp/drum16/%d.f32' % t, dtype=np.float32).reshape(-1, 2) for t, _ in k[what]); m = x.mean(1)
    env = np.abs(m); pk = env.max(); win = 480; e = np.array([env[i:i + win].max() for i in range(0, len(env) - win, win)]); last = np.nonzero(e > pk * 10 ** (-30 / 20))[0]; length = (last[-1] + 1) * 10 if len(last) else 0
    def pitch(t0):
        seg = m[int(t0 * 48):int(t0 * 48) + 2400]; sp = np.abs(np.fft.rfft(seg * np.hanning(len(seg)), 48000)); return int(np.argmax(sp[20:500])) + 20
    seg = m[:int(max(length, 50) * 48)]; sp = np.abs(np.fft.rfft(seg)) ** 2; fr = np.fft.rfftfreq(len(seg), 1 / 48000); tot = sp.sum() + 1e-20; band = lambda a, b: 100 * sp[(fr >= a) & (fr < b)].sum() / tot
    print('%-8s  %6d %5.1f   %5d  %5d  %5.0f  %3.0f  %3.0f  %3.0f  %3.0f  %3.0f  %5.1f' % (what, length, 20 * np.log10(pk + 1e-9), pitch(10), pitch(100), (sp * fr).sum() / tot, band(0, 60), band(60, 200), band(200, 2000), band(2000, 8000), band(8000, 30000), 10 * np.log10((seg ** 2).mean() + 1e-12)))
