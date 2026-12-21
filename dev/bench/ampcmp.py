#!/usr/bin/env python3
"""The electric presets through their effects against the recordings (1.13 ledger): centroid at 50 ms and .4 s, the halo at .15-.4,
.4-.8 and .8-1.6 s, and the even-to-odd harmonic balance over 60 to 260 ms, each the mean over six notes A2 to A4.
    python3 dev/bench/ampcmp.py [preset ...] [Param=value ...]   # /tmp/ampnote built from dev/bench/ampnote.cpp, recordings in /tmp/gref; overrides go to every preset; "fx" keeps the preset's reverb, delay and chorus on
"""
import os, subprocess, sys; sys.path.insert(0, os.path.dirname(__file__)); import numpy as np
from guitar_cmp import features, load, NOTES
PAIRS = (("electric_guitar_clean", "Clean Single Coil"), ("electric_guitar_clean", "Compressed Country"), ("overdriven_guitar", "British Crunch"), ("distortion_guitar", "Stacked Lead"), ("electric_guitar_jazz", "Jazz Hollow Body"), ("acoustic_guitar_steel", "Twelve-String Chime"), ("acoustic_guitar_steel", "Fingerstyle Steel"), ("acoustic_guitar_nylon", "Studio Nylon"),  # 1.13 the eight named sounds
         ("acoustic_guitar_steel", "Steel Guitar"), ("acoustic_guitar_nylon", "Nylon Guitar"), ("acoustic_guitar_steel", "Twelve String"),  # the plain acoustics, for reference
         ("electric_guitar_clean", "Single Coil Clean"), ("electric_guitar_clean", "Humbucker Clean"), ("electric_guitar_jazz", "Jazz Box Ballad"), ("overdriven_guitar", "Overdriven Lead"), ("overdriven_guitar", "Crunch Rhythm"), ("distortion_guitar", "Metal Rhythm"), ("distortion_guitar", "Overdriven Single Coil"))

def evenodd(m, sr, note):
    f0 = 440 * 2 ** ((note - 69) / 12); s = m[int(.06 * sr):int(.26 * sr)]; w = np.hanning(len(s)); S = np.abs(np.fft.rfft(s * w)); fr = np.fft.rfftfreq(len(s), 1 / sr)
    def at(n): return S[np.abs(fr - n * f0) < .03 * f0 + 1.5 * sr / len(s)].max() ** 2
    ev = sum(at(n) for n in (2, 4, 6, 8)); od = sum(at(n) for n in (3, 5, 7, 9)); return 10 * np.log10(ev / (od + 1e-20) + 1e-20)

def main():
    want = [a for a in sys.argv[1:] if "=" not in a and a != "fx"]; over = [a for a in sys.argv[1:] if "=" in a]
    for ins, pre in PAIRS:
        if want and pre not in want: continue
        rc, mc, rh, mh, re, me = [], [], [], [], [], []
        for n in ("A2", "D3", "G3", "B3", "E4", "A4"):
            out = "/tmp/_amp_%d.wav" % os.getpid(); subprocess.run(["/tmp/ampnote", pre, str(NOTES[n]), "3", out, "fx" if "fx" in sys.argv else "nofx"] + over, check=True, stdout=subprocess.DEVNULL)
            ra = load("/tmp/gref/%s/%s.wav" % (ins, n)); mo = load(out); a = features(*ra, NOTES[n]); b = features(*mo, NOTES[n])
            rc.append([a[2][0], a[2][3]]); mc.append([b[2][0], b[2][3]]); rh.append(a[1][2:5]); mh.append(b[1][2:5]); re.append(evenodd(*ra, NOTES[n])); me.append(evenodd(*mo, NOTES[n]))
        rc, mc, rh, mh = np.mean(rc, 0), np.mean(mc, 0), np.mean(rh, 0), np.mean(mh, 0)
        print("%-22s %-22s centroid %+5.1f %+5.1f st  halo real %5.1f %5.1f %5.1f preset %5.1f %5.1f %5.1f  even/odd real %+5.1f preset %+5.1f dB" % ((pre, "vs " + ins) + tuple(12 * np.log2(mc / rc)) + tuple(rh) + tuple(mh) + (np.mean(re), np.mean(me))))
        os.path.exists(out) and os.remove(out)

if __name__ == "__main__": main()
