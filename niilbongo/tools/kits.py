#!/usr/bin/env python3
"""NiilBongo's factory kits: 12 genre drum kits, 8 percussion kits and (1.0.1) 3 acoustic kits, all synthesized.

Writes niilbongo/engine/FactoryKits.h. Pad levels come from niilbongo/tools/levels.txt, which the bench
niilbongo/tools/level.cpp writes by measuring every pad (run it after changing a sound, then run this again):

    python3 niilbongo/tools/kits.py && g++ -std=c++17 -O2 -w -I. niilbongo/tools/level.cpp engine/Imprints.cpp \
        engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nblevel && /tmp/nblevel > niilbongo/tools/levels.txt \
        && python3 niilbongo/tools/kits.py

Bank A follows the General MIDI drum map (36 kick, 38 snare, 42 closed hat ...), bank B holds each kit's extras.
"""
import math, os, re

SOUND = "model tune decay tone snap body noise drive pitch pitchTime chr spread noiseDecay noiseMode noiseRes attack velLevel velTone vary level velLo velHi pan on players begins attackCurve decayCurve".split()
SOUND_DEF = [0, 55, .4, .5, .3, 1, 0, 0, 24, .04, .5, .5, .15, 1, .2, 0, .7, .5, .2, 1, 0, 1, 0, 1, 0, -1, 0, 0]
FX = "level pan tune decay filter cutoff reso grit gritAmt punch sustain eqLow eqMid eqMidHz eqHigh reverb delay output choke note mute solo width group character".split()
FX_DEF = [0, 0, 0, 1, 0, 18000, .1, 0, 0, 0, 0, 0, 0, 1000, 0, 0, 0, 0, 0, None, 0, 0, 1, None, 0]
MASTER = "volume revSize revDecay revTone revLevel dlyTime dlyFeed dlyTone dlyLevel dlyPing comp compPunch tape glue limit velocity".split()
MASTER_DEF = [0, .45, 1.6, .5, 1, 2, .35, .5, 1, 1, 0, .5, 0, 0, 1, 1]
MODELS = {m: i for i, m in enumerate("analog fm metal pair membrane plate bar bell tube string cymbal tom block hand bronze hit".split())}
NOISE = {"low": 0, "band": 1, "high": 2, "clap": 3, "brush": 4, "sweep": 5, "beads": 6, "stir": 7, "wires": 8}
LOW, BAND, HIGH, CLAP, BEADS = "low", "band", "high", "clap", "beads"

class D(dict):
    def o(self, k): # a recipe's own values, then the caller's on top
        self.update(k)
        if isinstance(self.get("noiseMode"), str): self["noiseMode"] = NOISE[self["noiseMode"]]
        return self

def S(model="analog", **k):
    return D(model=MODELS[model]).o(k)

# ---------------------------------------------------------------- recipes
# Each returns a list of layers. Keyword arguments override any field.
def kick808(tune=48, decay=1.4, **k): return [S(tune=tune, decay=decay, pitch=14, pitchTime=.045, snap=.12, drive=.12, chr=.05, velTone=.3).o(k)]
def kick909(tune=52, decay=.45, **k):
    return [S(tune=tune, decay=decay, pitch=32, pitchTime=.025, snap=.45, noise=.18, noiseMode=HIGH, tone=.75, noiseDecay=.012, drive=.28, chr=.08).o(k)]
def kickPunch(tune=55, decay=.3, **k): return [S(tune=tune, decay=decay, pitch=36, pitchTime=.018, snap=.62, drive=.35, chr=.1, noise=.08, noiseMode=HIGH, tone=.8, noiseDecay=.008).o(k)]
def kickRumble(tune=46, decay=.9, **k): return [S(tune=tune, decay=decay, pitch=28, pitchTime=.03, snap=.35, drive=.55, chr=.2, spread=.6).o(k)]
def kickAcoustic(tune=58, decay=.32, **k): # head, the air inside, and the beater on the shell (set against recordings, see dev/measure.py)
    # 1.0.10: the beater's click (third layer) rises faster with velocity than the boom, as on a real kick (measured: some 13 dB more from pp to ff)
    return [S("membrane", tune=tune, decay=decay, pitch=6, pitchTime=.02, chr=.45, spread=.3, snap=.7, tone=.5, noise=.15, noiseMode=LOW, noiseDecay=.04, velHi=1, velLevel=.6).o(k),
            S(tune=tune * .9, decay=decay * .9, pitch=10, pitchTime=.03, snap=0, level=.55, chr=0, velLevel=.6),
            S("membrane", tune=tune * 3, decay=.1, pitch=4, pitchTime=.01, chr=.55, spread=.5, snap=1, tone=.8, noise=.6, noiseMode=BAND, noiseDecay=.012, noiseRes=.05, level=.45, velTone=.8, velLevel=1)]
# 1.0.13 (Eetu: Metal Double Bass "sounds awful"): the metal kick was the acoustic one made tight, boxy between 180 and 720 Hz, its click a 3 kHz
# tick with a pitch (a typewriter at sixteen strokes a bar). Now it is made as a metal record's kick is: a short, clean low end at 60 Hz that is
# 20 dB down before the next sixteenth at 170 BPM (88 ms), the box scooped out, a little of the head, and the beater a slap of noise at 2 to 6 kHz.
def kickMetal(tune=60, decay=.17, beater=1, tone=.64, vary=.25):
    return [S(tune=tune, decay=decay, pitch=16, pitchTime=.008, snap=0, chr=.05, drive=.25, level=.55, velLevel=.6, vary=vary),
            S("membrane", tune=tune, decay=decay * .7, pitch=6, pitchTime=.02, chr=.45, spread=.3, snap=.5, tone=.5, level=.3, velLevel=.6, vary=vary),
            S(body=0, snap=0, noise=1, noiseMode=BAND, tone=tone, noiseRes=.25, noiseDecay=.02, level=beater, velTone=.8, velLevel=.9, vary=vary),
            S("membrane", tune=1700, decay=.02, chr=.3, spread=.5, snap=.9, tone=.6, pitch=0, level=.6 * beater, velTone=.8, velLevel=.9, vary=vary)]
def kickLofi(tune=54, decay=.32, **k): return [S(tune=tune, decay=decay, pitch=20, pitchTime=.03, snap=.3, drive=.3, chr=.15, tone=.3).o(k),
                                              S("membrane", tune=tune * 1.6, decay=.12, pitch=3, chr=.1, snap=.2, level=.4, tone=.2)]
def snare909(tune=190, **k):
    return [S(tune=tune, decay=.16, pitch=10, pitchTime=.02, snap=.35, noise=.75, noiseMode=HIGH, tone=.72, noiseDecay=.2, noiseRes=.1, body=.65, chr=.2).o(k)]
def snare808(tune=175, **k): return [S(tune=tune, decay=.12, pitch=8, pitchTime=.015, snap=.25, noise=.6, noiseMode=HIGH, tone=.7, noiseDecay=.14, body=.8, chr=.1).o(k)]
def snareTight(tune=210, **k): return [S(tune=tune, decay=.11, pitch=14, pitchTime=.012, snap=.7, noise=.85, noiseMode=BAND, tone=.78, noiseDecay=.13, noiseRes=.15, body=.6, chr=.25, drive=.2).o(k)]
def snareAcoustic(tune=185, ring=.22, wires=.24, **k): # the head leads and rings in several modes; the wires sit some 6 dB under it and are not bright
    soft = S("membrane", tune=tune, decay=ring * 1.35, pitch=2, pitchTime=.02, chr=.75, spread=.35, snap=.35, tone=.52, noise=.4, noiseMode=BAND, noiseDecay=wires * 1.1, noiseRes=.1, velLo=0, velHi=.55, velLevel=.5, vary=.5) # 1.0.13: every stroke a little different (was .2)
    hard = S("membrane", tune=tune, decay=ring * 1.45, pitch=3, pitchTime=.015, chr=.82, spread=.42, snap=.7, tone=.58, noise=.4, noiseMode=BAND, noiseDecay=wires * 1.25, noiseRes=.12, velLo=.55, velHi=1, velLevel=.35, vary=.5)
    for l in (soft, hard): l.update(k)
    return [soft, hard]
def clap(tone=.58, decay=.28, **k): return [S(body=0, snap=0, noise=1, noiseMode=CLAP, tone=tone, noiseDecay=decay, noiseRes=.32).o(k)]
def rim(tune=1650, **k): return [S("bar", tune=tune, decay=.05, chr=.55, spread=.3, pitch=0, snap=.85, tone=.8).o(k)]
def rim808(**k): return [S("pair", tune=460, spread=.9, decay=.045, chr=.2, tone=.8, pitch=0, snap=.6).o(k)]
def stick(**k): return [S("bar", tune=1100, decay=.07, chr=.35, spread=.2, pitch=0, snap=.9, tone=.75).o(k)]
# 1.0.7 (Eetu, GM Acoustic: dull, no tone, atonal wood): a knock of filtered noise over a wooden thud too short to have a note
def stickDull(**k): return [S(body=0, snap=.9, noise=1, noiseMode=BAND, tone=.42, noiseDecay=.016, noiseRes=.12, vary=.3).o(k), S("bar", tune=760, decay=.018, chr=.08, spread=.55, pitch=0, snap=.8, tone=.4, level=.4)]
def hat(decay=.06, tune=320, tone=.75, **k):
    return [S("metal", tune=tune * 1.35, decay=decay, pitch=0, tone=tone - .17, chr=.25, spread=.5, snap=.15, noise=.25, noiseMode=HIGH, noiseDecay=decay * .9, velTone=.6, vary=.3).o(k)]
# The cymbal model, set by measuring real cymbals (dev/measure.py). decay here is the time to silence; callers give the
# short figures the older recipes took, so the kits read as before.
def hatAcoustic(decay=.07, tone=.85, tune=3600, **k): # 1.0.2: body tune x1.12 (was x.83), Eetu found the hats too low in every kit.
    # 1.0.3: measured (a spectrum of every kit's hats, crash and ride), 1.0.2 had moved the hats' peak only from 5.2 to 5.2-6 kHz and left 2-6 % above
    # 10 kHz, where the bright 808-style Trap hats they did not fault peak near 8 kHz. Now x1.62 and a brighter tone: peak near 8 kHz, centre 7.4 kHz,
    # 8-14 % above 10 kHz (open hats a little darker, as they found bright open hats harsh). Crash x7 (cap 3700) and ride x1.3 likewise.
    # Eetu found the open hats harsh (2026-12-19): darker body (tone .6 at the default, was 1), a lower body and
    # less wash, so the energy sits around 5-6 kHz instead of 8-9 kHz with a hiss above 10 kHz.
    return [S("cymbal", tune=min(8000, tune * 1.62), decay=decay * 3.2, pitch=0, tone=max(.3, min(.95, .6 - (.85 - tone) * .8 + (.3 if decay < .1 else .2))), chr=min(.3, .05 + decay * .4), spread=.9, snap=.2, noise=.25 if decay < .1 else .1, noiseMode=HIGH,
              noiseDecay=min(.2, .02 + decay * .4), velTone=.6, vary=.4).o(k)]
# 1.0.7 (Eetu: more air): a breath of the highest noise over a hat or ride, short for a closed hat, long for an open one or a ride
def air(decay=.05, level=.5, **k): return [S(body=0, snap=0, tone=1, noise=1, noiseMode=HIGH, noiseDecay=decay, level=level, vary=.4).o(k)]
def openHi(layers): layers[0]["tune"] = 8000; return layers # 1.0.8 (Eetu, Trance open hat brighter and higher): the cymbal body at the top of its range (was 7290 Hz)
def hatReal(decay=.06, tune=360, tone=.85, **k): return hatAcoustic(decay, min(1, tone), tune * 10, **k) # for the kits whose hats were recordings of real ones
# ---------------------------------------------------------------- the cymbals (1.0.14)
# Eetu, from 1.0.0 to 1.0.13: crashes "brighter and less metallic drone", "lighter and more airy", "a midrange splash at the start, but that should decay
# quickly", "too tonal"; rides "tuned too low" kit after kit, "more air, less tone"; no cymbal harsh. The Cymbal type (384 steady tones) can't be all that,
# so every crash, ride, splash and china is now one layer of the Bronze type (engine/Bronze.h: noise and metal in one shape; why: dev/HANDOFF.md).
# Its Pitch says which cymbal of the list it is. A recipe starts from the cymbal as made; st moves it in semitones, mul its length.
# The machine kits' cymbals are mono, as on the machines; the live ones have a left and a right (Spread) and grow darker when played softly.
# Eetu on them, 23 December 2026: "Crashes sound a lot better, great improvement", "marked improvement" (rides), "Every other cymbal sounds better".
BRONZES = {m[0]: (i,) + tuple(float(v) for v in m[1:]) for i, m in enumerate(re.findall(r'^    \{"([^"]+)", (?:[-\d.]+f?, ){5}([\d.]+)f?, ([\d.]+)f?, ([\d.]+)f?, ',
           open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "engine", "Bronze.h")).read(), re.M))}
def bronze(name, st=0, mul=1, **k):
    i, decay, splash, swell = BRONZES[name]
    return S("bronze", **{**dict(pitch=i, tune=float("%.5g" % (1000 * 2 ** (st / 12))), decay=round(decay * mul, 2), noiseDecay=splash, attack=swell, snap=.5, body=.5, noise=.5, noiseMode=LOW, spread=0, velTone=.5), **k})
LIVE = dict(spread=.88, velTone=.8)
def crash(name, **k): return [bronze(name, **k)] # a kit's first crash
def cym(name, **k): return [bronze(name, **{**dict(velLevel=1, vary=.3), **k})] # every other cymbal: a loud one is a good deal louder
def ride(name, **k): return [bronze(name, **{**dict(vary=.25), **k})]
def rideBell(name, hz, ring, level=1, step=1.24, **k): # the kit's ride under the bell's own ring: two dozen partials from 1.5 to 8 kHz, all about as strong, so that it rings and no note leads
    bell = dict(pitch=0, chr=.97, snap=.8, tone=.9, level=level, velTone=.6, vary=.25)
    return ride(name, **{**dict(mul=.8, snap=.6), **k}) + [S("membrane", tune=hz, decay=ring, spread=.35, **bell), S("membrane", tune=round(hz * step), decay=round(ring * .8, 2), spread=.2, **bell)]
# 1.0.11 (Eetu's brief for real toms): the Tom model (engine/Voice.h). A floor tom rings 600-900 ms, a high tom 300-500 ms: with no
# decay given, it follows the drum's size. The pitch falls some 30 % over 120-180 ms (less on a soft hit), the shell sits 18 dB under.
def tomDecay(tune): return max(.28, min(.9, .7 * (98 / tune) ** .9))
def tom(tune=110, decay=None, **k):
    return [S("tom", tune=tune, decay=tomDecay(tune) if decay is None else decay, pitch=4.5, pitchTime=.045, chr=.5, spread=.5, snap=.55, tone=.55, noise=.05, noiseMode=LOW, noiseDecay=.04, velTone=.7, vary=.25).o(k)]
def tomAnalog(tune=110, decay=.35, **k): return [S(tune=tune, decay=decay, pitch=10, pitchTime=.06, snap=.25, chr=.05, noise=.06, noiseMode=LOW, tone=.4, noiseDecay=.03).o(k)]
def cowbell(tune=540, **k): return [S("pair", tune=tune, spread=.48, decay=.32, chr=0, tone=.55, pitch=0, snap=.2).o(k)]
def cowbellPlate(tune=470, **k): return [S("plate", tune=tune, decay=.5, pitch=0, chr=.8, spread=.35, snap=.7, tone=1, velTone=.5).o(k)] # 1.0.3 to 1.0.10 (kept for the record)
# 1.0.11 (Eetu's brief: a cowbell is 3-4 inharmonic partials, 800, 1150 and 1450 Hz, about 150 ms): the Block model at full metal
def cowbellReal(tune=800, **k): return [S("block", tune=tune, decay=.26, pitch=0, chr=1, spread=.5, snap=.65, tone=.8, velTone=.55, vary=.4).o(k)]
def clave(tune=2400, **k): return [S("bar", tune=tune, decay=.07, chr=.6, spread=.25, pitch=0, snap=.6, tone=.8).o(k)]
def shakerBand(decay=.07, tone=.86, attack=.012, **k): return [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.72 + (tone - .86) * .5, noiseDecay=decay, attack=attack, noiseRes=.1, vary=.6).o(k)] # 1.0.10's shaker
# 1.0.11 (Eetu's brief): a shaker is its beads, 6 to 8 of them 1-3 ms apart (Attack spreads them) and the sand they set off.
# Played with alternating hands: a shake down (velocity 90-110) sits at 5-8 kHz, one up (50-70) at 4-6 kHz, looser and softer.
def shaker(decay=.07, tone=.86, attack=.012, **k): return [S(body=0, snap=0, noise=1, noiseMode=BEADS, tone=.83 + (tone - .86) * .5, noiseDecay=decay, attack=attack, noiseRes=.3, velTone=.6, vary=.6).o(k)]
def tambourine(decay=.22, tone=.95, **k):
    return [S("cymbal", tune=5200, decay=decay * 3.4, pitch=0, tone=1 - (.95 - tone), chr=.7, spread=.9, snap=.2, noise=.3, noiseMode=HIGH, noiseDecay=.05, attack=.002, vary=.5).o(k)]
# 1.0.11 (Eetu's brief: a tambourine hit and a continuous shake are different sounds): up to velocity 88 it is shaken, the jingles
# swelling over some 45 ms as they and the beads of its frame rattle; from 89 up it is hit, all its jingles at once.
SHAKE_TOP = .695
def tamb(decay=.22, tone=.95, **k):
    return [S("cymbal", tune=5200, decay=decay * 2.2, pitch=0, tone=1 - (.95 - tone) - .05, chr=.7, spread=.9, snap=0, attack=.012, level=.63, vary=.6, velHi=SHAKE_TOP).o(k),
            S(body=0, snap=0, noise=1, noiseMode=BEADS, tone=.86 - (.95 - tone) * .5, noiseRes=.25, noiseDecay=decay * .45, attack=.018, level=.69, velTone=.4, vary=.6, velHi=SHAKE_TOP)] + \
           [dict(l, velLo=SHAKE_TOP + .005) for l in tambourine(decay, tone, **k)]
# 1.0.13 (Eetu, Synthwave Main: the hat sound "dragging"): the shake swelled over 35-45 ms, so on a steady eighth it sounded late. Now
# 12-18 ms, in the programmed kits as quick as a machine's sample; 4 dB down, as a quicker swell is that much louder to the ear.
def tambMachine(decay=.22, tone=.95, **k):
    l = tamb(decay, tone, **k); l[0]["attack"] = .003; l[1]["attack"] = .005; return l
# 1.0.11 (Eetu's brief): a conga's pitch starts 15 % (2.4 semitones) above its note and settles within 30-50 ms. Three strokes: open
# (the note, 250-400 Hz), slap (cupped fingers at the edge: a crack of noise at 0.8-1.2 kHz over a short, choked head) and bass
# (the palm in the middle: 120-150 Hz, a thud with few overtones).
def conga(tune=220, slap=False, **k):
    if slap: return [S("membrane", tune=tune * 1.1, decay=.1, pitch=2.4, pitchTime=.012, chr=.45, spread=.45, snap=.85, tone=.8, vary=.35).o(k),
                     S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.37, noiseRes=.35, noiseDecay=.045, attack=.001, level=.9, vary=.4)]
    return [S("membrane", tune=tune, decay=.6, pitch=2.4, pitchTime=.012, chr=.7, spread=.3, snap=.6, tone=.7, noise=.1, noiseMode=BAND, noiseDecay=.03, vary=.3).o(k)]
def congaBass(tune=135, **k): return [S("membrane", tune=tune, decay=.32, pitch=2.4, pitchTime=.015, chr=.3, spread=.08, snap=.35, tone=.35, noise=.08, noiseMode=LOW, noiseDecay=.03, vary=.3).o(k)]
def bongo(tune=420, **k): return [S("membrane", tune=tune, decay=.28, pitch=2, pitchTime=.02, chr=.6, spread=.3, snap=.65, tone=.7).o(k)]
# 1.0.13 (long run, Eetu on the House grooves: the shaker "needs less crunch, more dynamics and less click, also maybe some eq";
# the congas and bongo "a more atonal wooden sound"). Real shakers (CC0 recordings) swell over 20 to 60 ms with their energy at 9 to
# 14 kHz and next to none at 2 to 5 kHz; the House shaker clicked 9 to 11 dB over its body and sat at 4 to 7 kHz, its beads grainy.
# So a smooth band of air that swells, the beads quieter on top for the grain, and more level change with velocity.
def shakerAir(decay=.07, **k):
    return [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.93, noiseRes=.08, noiseDecay=decay, attack=.022, velTone=.25, velLevel=1, vary=.5).o(k),
            S(body=0, snap=0, noise=1, noiseMode=BEADS, tone=.95, noiseRes=.12, noiseDecay=decay * .8, attack=.03, velTone=.25, velLevel=1, level=.35, vary=.6)]
# The House congas rang 310 ms as near sines at their note; a hand drum here is a short knock: the head damped by the hand, a woody
# crack at 1 to 2 kHz, the note only a hint.
def congaWood(tune=330, decay=.12, **k):
    return [S("membrane", tune=tune, decay=decay, pitch=2.4, pitchTime=.01, chr=.3, spread=.85, snap=.85, tone=.45, body=.55, noise=.8, noiseMode=BAND, noiseDecay=.03, noiseRes=.45, velTone=.5, vary=.35).o(k),
            S("block", tune=round(tune * 3.1), decay=.045, chr=0, spread=.6, pitch=0, snap=.6, tone=.5, level=1, velTone=.5, vary=.3)]
# 1.0.13 (Eetu: "many of these instruments are played directly with hands, and that feel of five finger/palm/backhand differing touches is
# not there, too robotic"): every drum played with bare hands uses the Hand model (Voice.h): fingers that land one after another, soft or
# hard, somewhere between the middle and the rim, the left hand never quite like the right. Set against CC0 recordings of congas, bongos, a
# darbuka and frame drums. where: 0 the middle, 1 the rim. flesh: 0 a palm, .3 flat fingers, .6 fingertips, .8 a slap. apart: ms from the
# first finger to the last (0: one finger). shell: 0 deep and open (a breath of low air), .5 small and closed, 1 a loaded skin in tune.
# The strokes of one drum share a choke group: a whole hand on the skin stops what still rings there, one finger at the rim hardly does.
def hand(tune, decay, where, flesh, apart=0, rustle=.2, shell=.1, **k):
    return S("hand", tune=tune, decay=decay, spread=where, tone=flesh, attack=apart / 1000, snap=rustle, chr=shell, pitch=.4, pitchTime=.025, vary=.5, velTone=.6).o(k)
def openHand(tune, decay=.42, shell=.05, **k): return [hand(tune, decay, .43, .28, 2, .22, shell, **k)]   # the open tone: four flat fingers at the edge, off again at once
def palm(tune, decay=.42, shell=.05, **k): return [hand(tune, decay, .06, .14, 3, .2, shell, **k)]        # the bass: the palm in the middle, bouncing off
def heel(tune, shell=.05, **k): return [hand(tune * .97, .08, .22, .12, 0, .2, shell, **k)]               # the heel of the hand, which stays on the skin
def tips(tune, shell=.05, **k): return [hand(tune * 1.03, .065, .6, .5, 2, .4, shell, **k)]               # the fingertips, rocking down after the heel
def finger(tune, decay=.2, shell=.05, **k): return [hand(tune, decay, .93, .68, 0, .4, shell, **k)]       # one finger snapped at the rim
def backhand(tune, shell=.05, **k): return [hand(tune * 1.04, .06, .62, .8, 4, .72, shell, **k)]           # the back of the hand on its way up: nails and knuckles, a dry tick
def fingers(tune, decay=.1, shell=.05, **k): return [hand(tune * 1.02, decay, .75, .5, 45, .35, shell, **k)] # all five rolled off, little finger to thumb
def slapHand(tune, decay=.13, shell=.05, crack=.5, **k): # cupped fingers whipped at the edge: a bright, choked head and a crack of noise at 0.8 to 1.5 kHz
    return [hand(tune * 1.06, decay, .93, .62, 1.5, .7, shell, **k), S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.4, noiseRes=.3, noiseDecay=.045, attack=.0015, level=crack, vary=.5, velTone=.5)]
def gut(decay=.3, tone=.5, level=.5, **k): return [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=tone, noiseRes=.15, noiseDecay=decay, attack=.004, level=level, vary=.5, velLevel=1, velTone=.6).o(k)] # a frame drum's snares or rings, answering the skin
def timbale(tune=420, **k): return [S("membrane", tune=tune, decay=.5, pitch=1, chr=.75, spread=.45, snap=.7, tone=.7, noise=.1, noiseMode=HIGH, noiseDecay=.05).o(k)]
def agogo(tune=900, **k): return [S("bell", tune=tune, decay=.6, pitch=0, chr=.9, spread=.25, snap=.5, tone=.7, vary=.65, velTone=.7).o(k)] # 1.0.7 (Eetu): more change in tone from hit to hit
def woodblockBar(tune=900, **k): return [S("bar", tune=tune, decay=.08, chr=.3, spread=.15, pitch=0, snap=.6, tone=.6).o(k)] # 1.0.10's (kept for the record)
# 1.0.11 (Eetu's brief: wood blocks with 3-4 inharmonic partials): the Block model as wood, set against a CC0 wood block: two close
# modes at the note that beat, partials at 1.63 and 2.3 times about 17 dB under it, some 180 ms to fade by 40 dB
def woodblock(tune=900, **k): return [S("block", tune=tune, decay=.26, chr=0, spread=.5, pitch=0, snap=.6, tone=.6, vary=.3).o(k)]
def triangle(decay=3, **k): return [S("bar", tune=1250, decay=decay, chr=.99, spread=.07, pitch=0, snap=.6, tone=.95).o(k)]
def zap(tune=180, **k): return [S(tune=tune, decay=.25, pitch=40, pitchTime=.06, snap=.1, chr=0).o(k)]
def blip(tune=880, **k): return [S("fm", tune=tune, decay=.12, pitch=0, chr=.45, spread=.5, snap=.2).o(k)]
def noiseSweep(decay=1.2, attack=.6, **k): return [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.6, noiseRes=.55, noiseDecay=decay, attack=attack).o(k)]
def subDrop(tune=42, **k): return [S(tune=tune, decay=1.8, pitch=24, pitchTime=.35, snap=0, chr=0, drive=.1).o(k)]
# 1.0.8 (Eetu: make the tonal percussion of the Trance kit, like Perc Pluck, atonal by default): a click of filtered noise over a body too short
# and too inharmonic to carry a note (FM at an uneven ratio, a fast pitch drop). Measured: the share of energy in the three strongest partials falls
# from .9-1 to about .2-.4 (snares sit near .45, the GM Acoustic side stick .3).
def pluckAtonal(tune=330, decay=.09, **k):
    return [S("fm", tune=tune, decay=decay, pitch=12, pitchTime=.012, chr=.85, spread=.71, snap=.5, tone=.6, vary=.3).o(k),
            S(body=0, snap=.6, noise=1, noiseMode=BAND, tone=.62, noiseDecay=decay * .5, noiseRes=.2, level=.7, vary=.4)]
def stickTick(tune=1800, **k): # a bright electronic side stick with no note: noise knock over a very short inharmonic bar
    return [S(body=0, snap=.9, noise=1, noiseMode=BAND, tone=.62, noiseDecay=.02, noiseRes=.15, vary=.3).o(k), S("bar", tune=tune, decay=.02, chr=.1, spread=.55, pitch=0, snap=.85, tone=.7, level=.4)]
def cowbellAtonal(tune=620, **k): # the cowbell's clank and metal without its two notes
    return [S("metal", tune=tune, decay=.2, pitch=0, chr=.6, spread=.8, snap=.55, tone=.6, noise=.3, noiseMode=BAND, noiseDecay=.03, vary=.3).o(k)]
def snap(**k): return [S(body=0, snap=.9, tone=.8, noise=.9, noiseMode=BAND, noiseDecay=.035, noiseRes=.4).o(k)]

# ---------------------------------------------------------------- kits
GM = ["Kick", "Side Stick", "Snare", "Clap", "Snare 2", "Low Tom 2", "Closed Hat", "Low Tom", "Pedal Hat", "Mid Tom 2", "Open Hat", "Mid Tom", "Hi Tom 2", "Crash", "Hi Tom", "Ride"]
KITS = []

def kit(name, kind, master, a, b=()):
    """a: bank A, 16 pads in GM order; b: up to 16 extras. Each pad is (name, role, layers, fx) or None."""
    KITS.append((name, kind, master, list(a) + [None] * (16 - len(a)) + list(b)))

def P(name, role, layers, **fx): return (name, role, layers, fx)
HATS = 1 # choke group for every kit's hats

def drumKit(name, master, kick, snare, clapL, snare2, toms, chat, phat, ohat, crash, rideL, stickL, extras, tomNames=None):
    if len(toms) == 9: LOW3[name] = toms[:3]; toms = toms[3:] # 1.0.12: nine toms, (layers, effects) each; the deepest three go on bank C
    t = [x if isinstance(x, tuple) else (x, {}) for x in toms]
    T = lambda n, i: P(n, "tom", t[i][0], **t[i][1])
    a = [P("Kick", "kick", kick), P("Side Stick", "perc", stickL), P("Snare", "snare", snare), P("Clap", "clap", clapL), P("Snare 2", "snare", snare2),
         T("Low Tom 2", 0), P("Closed Hat", "hat", chat, choke=HATS), T("Low Tom", 1), P("Pedal Hat", "hat", phat, choke=HATS),
         T("Mid Tom 2", 2), P("Open Hat", "ohat", ohat, choke=HATS), T("Mid Tom", 3), T("Hi Tom 2", 4),
         P("Crash", "cym", crash), T("Hi Tom", 5), P("Ride", "cym", rideL)]
    kit(name, 0, master, a, extras)

# 1.0.11 (Eetu: toms tuned by intervals, fills ending in tune with the chord): the six toms from the floor up are D G A B C D of a
# G major scale on the lowest (1.0.10 and before: equal minor thirds, a diminished chord with a tritone in it). Low Tom, Mid Tom and
# Hi Tom, the three most played, are G B D, a major chord (98, 123, 147 Hz in GM Acoustic). decay: of the lowest tom; the smaller ones ring shorter.
TOM_CHORD = (1, 1.335, 1.498, 1.682, 1.782, 2.0)
def toms(fn, base, decay=None, **k):
    if fn is tom: return [fn(base * r, decay=None if decay is None else decay * r ** -.9, **k) for r in TOM_CHORD]
    return [fn(base * r, **({"decay": decay} if decay is not None else {}), **k) for r in TOM_CHORD]

# ---------------------------------------------------------------- the nine toms (1.0.12)
# Eetu (21 Dec 2026): every kit's toms distinctly its own, with pizzazz, and three lower toms on top of the six: nine per drum
# kit. 1.0.11 and before had six toms in one octave or less (heard as three), every electronic kit the same Analog recipe and
# every acoustic kit the same Tom recipe. Now each kit has a tom voice of its own and nine toms over two octaves, from the
# deepest floor tom (Low Tom 5, pad C1) to the smallest rack tom (Hi Tom, A15), tuned to an interval set of its genre.
# Soft hits are darker and bend less (the engine's velocity model); the size of the drum sets its ring and its bend.
SETS = dict(m7=(0, 3, 7, 10, 12, 15, 19, 22, 24),        # a minor seventh chord over two octaves: tom lines that sing
            maj6=(0, 4, 7, 9, 12, 16, 19, 21, 24),       # a major sixth chord: bright and open (jazz, the studio kit)
            fourths=(0, 5, 7, 12, 14, 17, 19, 24, 26),   # fourths and fifths: distinct, powerful drums (rock)
            rock=(0, 5, 7, 12, 16, 19, 21, 24, 26),      # a fourth and a fifth under the octave, a major chord over it: Pop Rock's own (1.0.12 third pass)
            power=(0, 5, 7, 10, 12, 17, 19, 22, 24),     # fifths and the minor seventh (metal, breaks)
            sus=(0, 2, 7, 9, 12, 14, 19, 21, 24),        # suspended, no third: clean and bright (trance)
            dark=(0, 3, 6, 10, 12, 15, 18, 22, 24),      # half-diminished: dark and hypnotic (techno)
            minor=(0, 3, 5, 8, 12, 15, 17, 20, 24),      # natural minor with its flat sixth (trap)
            pent=(0, 3, 5, 10, 12, 15, 17, 22, 24))      # the minor pentatonic, wide (synthwave, electro)
LOW_TOMS = ("Low Tom 5", "Low Tom 4", "Low Tom 3") # the three new pads, deepest first (C1, C2, C3; Jazz D1, D2, D3)
NINE_NAMES = LOW_TOMS + ("Low Tom 2", "Low Tom", "Mid Tom 2", "Mid Tom", "Hi Tom 2", "Hi Tom")
def tomPan(i): return round(.4 - .7 * i / 8, 3) # from the drummer's seat: the deepest floor tom 40 % right, the smallest rack tom 30 % left

def nineHz(root, kind): return [root * 2 ** (s / 12) for s in SETS[kind]]
def size(i): return i / 8 # 0 the deepest floor tom, 1 the smallest rack tom
def tomRing(f, scale=1, lo=.25, hi=1.6): return max(lo, min(hi, .78 * (98 / f) ** .9)) * scale # a floor tom rings 0.8-1.6 s, a rack tom 0.3-0.8 s

def acousticToms(root, kind, ring=1, bendLo=6.5, bendHi=4, pitchTime=(.075, .045), **k):
    """The Tom model: one head that falls in pitch as it rings, its shell, the stick. A floor tom bends more and for longer."""
    out = []
    for i, f in enumerate(nineHz(root, kind)):
        s = size(i)
        l = dict(tune=round(f, 2), decay=round(tomRing(f, ring), 3), pitch=round(bendLo + (bendHi - bendLo) * s, 2), pitchTime=round(pitchTime[0] + (pitchTime[1] - pitchTime[0]) * s, 3),
                 chr=.5, spread=.5, snap=.55, tone=.55, noise=.05, noiseMode=LOW, noiseDecay=.04, velTone=.7, vary=.25)
        l.update({a: (v(s) if callable(v) else v) for a, v in k.items()})
        out.append([S("tom", **l)])
    return out

def analogToms(root, kind, decay=(.5, .25), **k):
    """The Analog model: a drum machine's tom, a sine (Char adds a triangle) that dives in pitch, with a noise tick."""
    out = []
    for i, f in enumerate(nineHz(root, kind)):
        s = size(i)
        l = dict(tune=round(f, 2), decay=round(decay[0] + (decay[1] - decay[0]) * s, 3), pitch=10, pitchTime=.04, snap=.3, chr=.05, noise=.06, noiseMode=LOW, tone=.4, noiseDecay=.03, velTone=.6)
        l.update({a: (v(s) if callable(v) else v) for a, v in k.items()})
        out.append([S(**l)])
    return out

def withFx(sets, **fx): return [(layers, dict(fx, pan=tomPan(i))) for i, layers in enumerate(sets)]
def addLayer(sets, fn): return [layers + fn(i, layers[0]) for i, layers in enumerate(sets)]
def rimLayer(level=.45): # the hardest hits (velocity 115 and up) catch the rim too: a brighter, cutting crack over the head
    return lambda i, l: [S("tom", tune=l["tune"] * 1.02, decay=round(l["decay"] * .3, 3), pitch=l["pitch"] * .6, pitchTime=.02, chr=.25, spread=.95, snap=1, tone=.95, velLo=.9, level=level, vary=.3)]
def headLayer(level=2, ring=1, chr=.95, upper=1.3, slap=.9, slapDecay=.07, slapTone=.56, velLevel=.7): # 1.0.12 second pass: a recorded tom is never three partials.
    # The head's other modes ring under it (a struck membrane's, 1.6 to 4.6 times the note, and its higher ones up to some ten times), and the stick
    # slaps the head: a band of noise at 1.5-4 kHz that dies in some 25 ms. (A layer's level goes to 2, so the tom's own layer sits at .91 under these.)
    return lambda i, l: [S("membrane", tune=l["tune"], decay=round(l["decay"] * ring, 3), pitch=l["pitch"], pitchTime=l["pitchTime"], chr=chr, spread=.85, snap=0, tone=.8, level=level, vary=.3, velLevel=velLevel),
                         S("membrane", tune=round(l["tune"] * 2.3, 2), decay=round(l["decay"] * ring * .8, 3), pitch=l["pitch"], pitchTime=l["pitchTime"], chr=chr, spread=.6, snap=0, tone=.8, level=upper, vary=.3, velLevel=velLevel),
                         S(body=0, snap=0, noise=1, noiseMode=BAND, tone=slapTone, noiseRes=.35, noiseDecay=slapDecay, velTone=.8, level=slap, vary=.3, velLevel=velLevel)]
def triggerClick(level=.32): # a metal drummer's triggered tom: a hard, short click on top of every hit
    return lambda i, l: [S("bar", tune=2600 + 60 * i, decay=.012, chr=.2, spread=.3, snap=1, tone=.9, pitch=0, level=level)]

def nine(kit):
    """Each kit's nine toms, deepest first: a list of (layers, pad effects)."""
    if kit == "House": # punchy drum-machine toms: a short sine that dives fast, a bright tick, tight tails; a minor seventh for tom percussion lines
        # 1.0.13 (long run, Stage 2; Eetu after House: "keep working on the tom sounds"): measured, they were a sine and a 7 ms tick, -43 to -63 dB
        # at 0.7-2 kHz. A drum machine's tom has a burst of filtered noise that dies with the note: a band near 1.3 kHz, longer on the big toms,
        # and some triangle in the sine. Still a machine's tom, darker than the live kits'. Cm7 sits with the kick (Ab) and the snare (G).
        return withFx(analogToms(65.41, "m7", decay=(.36, .15), pitch=12, pitchTime=.022, chr=.3, snap=.5, tone=.42, noise=.5, noiseMode=BAND, noiseRes=.3,
                                 noiseDecay=lambda s: round(.1 - .055 * s, 3), drive=.12))
    if kit == "Techno": # dark and hypnotic: an FM edge at an uneven ratio, a long dive, dry and driven
        # 1.0.13 (long run, Stage 2): heard, the FM tom sits 127 cents above its tune; the root moves so they land on A half-diminished,
        # with the kick (A1) and the snare (A3)
        return withFx([[S("fm", tune=round(f, 2), decay=round(.5 - .25 * size(i), 3), pitch=18, pitchTime=.06, chr=.24, spread=.62, snap=.3, tone=.4, drive=.35, velTone=.6)] for i, f in enumerate(nineHz(51.1, "dark"))])
    if kit == "Trance": # clean, tight and bright: some triangle in the sine, a crisp click, a short dive, suspended tuning
        # 1.0.13 (long run, Stage 2): measured, a sine and a click (-24 to -41 dB at 0.7-2 kHz). A drum machine's tom has a burst of noise
        # that dies with the note; Trance's is high and short (near 3 kHz, where House's sits near 1.3 kHz), so they stay bright and tight.
        # D suspended sits in G major pentatonic with the kick's tail (G) and the snare (B)
        return withFx(analogToms(73.42, "sus", decay=(.3, .12), pitch=8, pitchTime=.018, chr=.6, snap=.9, tone=.62, noise=.55, noiseMode=BAND, noiseRes=.35,
                                 noiseDecay=lambda s: round(.06 - .03 * s, 3)))
    if kit == "DnB": # 1.0.12 second pass (Eetu: the break kits' toms did not fit the kit): tight modern live toms tuned under the snare, a hard stick that cracks, a short dead ring, the attack pushed
        # 1.0.13 (long run, Stage 2): a semitone above the kit; on A now, with the kick (A1) and the snare (A3)
        return withFx(addLayer(acousticToms(55, "fourths", ring=.5, bendLo=4, bendHi=2.5, pitchTime=(.04, .025), chr=.55, spread=.6, snap=1, tone=.9, noise=0, drive=.15, level=.91), headLayer(ring=.8, upper=1.1, slap=1.55, slapTone=.68)), punch=.15, sustain=-.25)
    if kit == "Tech DnB": # 1.1.0 (Eetu: "with synth toms and a more synthetic sound"): two oscillators that modulate each other, diving an octave onto the
        # note, over a sine that carries the weight, with a burst of filtered noise as the stick. Tuned a tone under DnB's, to the kick's G and in the same steps, so that
        # DnB's fills and tom lines keep their shape
        sets = []
        for i, f in enumerate(nineHz(49, "fourths")):
            d = round(.42 - .2 * size(i), 3)
            sets.append([S(tune=round(f, 2), decay=d, pitch=13, pitchTime=round(.05 - .022 * size(i), 3), snap=.35, chr=.3, drive=.35, vary=.12),
                         S("fm", tune=round(f * 2, 2), decay=round(d * .55, 3), pitch=16, pitchTime=round(.04 - .015 * size(i), 3), chr=.7, spread=.31, snap=.4, drive=.45, level=1.1, vary=.2),
                         S(body=0, snap=.5, noise=1, noiseMode=BAND, tone=round(.5 + .1 * size(i), 2), noiseRes=.35, noiseDecay=.045, level=.95, vary=.35)])
        return withFx(sets, punch=.2)
    if kit == "Jungle": # 1.0.12 second pass: chopped 70s break toms as a 12-bit sampler gives them back: a crisp stick, a short dead ring, the crunch, the top rolled off, tuned to a minor
        # 1.0.13 (long run, Stage 2): B minor clashed with the snare's G sharp; B major sixth (G sharp minor seventh over B) holds the kick (B1),
        # the snare and the minor colour; they sat 25 cents sharp
        return withFx(addLayer(acousticToms(60.85, "maj6", ring=.45, bendLo=8, bendHi=5.5, pitchTime=(.05, .035), chr=.7, spread=.55, snap=.85, tone=.8, noise=0, drive=.2, level=.91), headLayer(upper=.82, slap=.64, slapTone=.52)), grit=1, gritAmt=.25, filter=1, cutoff=4500, reso=.15)
    if kit == "Hip-Hop": # dusty, warm funk toms: a round stick, tape-like saturation, the top rolled off
        # 1.0.13 (long run, Stage 2): a funk record's toms have a head and a stick, not one tone: the head's other modes and the stick's slap
        # (headLayer), the top rolled off at 3.2 kHz (was 1.4, which left a thud); tuned to A minor seventh with the kick (A) and the snare (G)
        return withFx(addLayer(acousticToms(55, "m7", ring=.6, bendLo=8, bendHi=6, pitchTime=(.07, .05), chr=.5, spread=.35, snap=.3, tone=.35, drive=.35, level=.91, velLevel=.55),
                               headLayer(ring=.7, chr=.75, upper=.85, slap=.6, slapDecay=.045, slapTone=.5, velLevel=.55)), filter=1, cutoff=3200, reso=.12)
    if kit == "Trap": # long sub toms with a deep glide, an octave down over some 300 ms, for triplet tom rolls
        # 1.0.13 (long run, Stage 2): measured, pure sines (-50 to -105 dB at 0.7-2 kHz: gone on a phone) ringing 0.5-0.85 s, too long for
        # triplet rolls at 140. The drum machine's tom has a short burst of noise and some grit; the tails shorter, the glide kept. Tuned
        # to F sharp minor with the 808 (F#1) and the snare (C#4); they sat a quarter tone between notes
        return withFx(analogToms(40.02, "minor", decay=(1.05, .5), pitch=12, pitchTime=.11, chr=.15, snap=.25, tone=.4, noise=.6, noiseMode=BAND, noiseRes=.2,
                                 noiseDecay=.03, drive=.35))
    if kit == "Synthwave": # early-80s pad toms: a sine with noise, a big sweep, the noise blooming behind it like a gated room
        # 1.0.13 (long run, Stage 2): rang 0.46-0.8 s, longer than a beat at 110; shorter, the sweep and the bloom kept. In B major with the kick (B1)
        return withFx(analogToms(68.78, "pent", decay=(.95, .5), pitch=16, pitchTime=.085, chr=.12, snap=.3, tone=.62, noise=.5, noiseMode=BAND, noiseDecay=.2, noiseRes=.1), reverb=.35)
    if kit == "Electro": # 1.0.12 second pass: the drum machine's own toms, a near-pure sine with a short, gentle drop and a breath of noise, under the congas
        # 1.0.13 (long run, Stage 2): measured, near sines (-43 dB at 0.7-2 kHz) ringing 0.4-0.75 s: some triangle and grit give the drum machine's
        # tom a body on small speakers, the tails shorter; A minor pentatonic over the kick's G, 21 cents lower to land on it
        return withFx(analogToms(54.34, "pent", decay=(.9, .45), pitch=3, pitchTime=.06, chr=.22, snap=.25, tone=.55, noise=.9, noiseMode=BAND, noiseDecay=.06, drive=.38))
    if kit == "Breakbeat": # 1.0.12 second pass: 70s funk toms in a small room, round wooden shells, a medium ring, a natural bend, a stick you can hear, squeezed a little
        # 1.0.13 (long run, Stage 2): they sat 20-70 cents flat of G sharp, the snare's note; 46 cents up
        return withFx(addLayer(acousticToms(50.32, "power", ring=.9, bendLo=8.5, bendHi=6, pitchTime=(.07, .05), chr=.75, spread=.5, snap=.75, tone=.7, noise=0, drive=.12, level=.91), headLayer(ring=1.1, upper=1.45)), punch=.25, reverb=.2)
    if kit == "Lo-fi Chill": # felt-damped and muffled: short, warm, saturated, the top gone
        # 1.0.13 (long run, Stage 2): measured, a muffled sine (-43 to -62 dB at 0.7-2 kHz, a thud). A felt-damped tom still has a head: its
        # other modes and a soft stick (headLayer, darker and gentler than Hip-Hop's), the top rolled off at 1.8 kHz (was 0.9);
        # G sharp minor seventh with the kick (B, its tail G#) and the snare (F#3); they sat a semitone and a quarter above
        return withFx(addLayer(acousticToms(51.16, "m7", ring=.55, bendLo=3, bendHi=2, chr=.3, spread=.25, snap=.1, tone=.1, drive=.2, level=.91, velLevel=.5),
                               headLayer(ring=.6, chr=.7, upper=.6, slap=.35, slapDecay=.04, slapTone=.42, velLevel=.5)), filter=1, cutoff=1800, reso=.1)
    if kit == "Pop Rock": # big modern rock toms: a hard stick, a long ring, deep floors with a long bend
        # 1.0.12 third pass (Eetu on the 1.0.12 reel, Rock Anthem's fill: "the bongos sound off still"): measured against recorded toms they were
        # a sine and a click, with nothing between 1 and 2 kHz (-50 dB against -20); the head's other modes and the stick's slap (headLayer, as the
        # break kits got) give them a drum's body, the click is darker and the bend nearer a real tom's (about 5 semitones on a hard floor hit)
        # Then (Eetu: "Improvement, dynamics are still a bit off"): a tom answered velocity twice as steeply as the kit's snare (5 dB from 72 to
        # 127 against 3), so a fill that rises from soft jumped out of the groove; velLevel .45 brings them near the snare (real drummers' toms
        # in fills: median velocity .94 of the snare's)
        return withFx(addLayer(acousticToms(55, "rock", ring=1.35, bendLo=6.4, bendHi=4, pitchTime=(.1, .06), chr=.55, spread=.62, snap=.7, tone=.35, level=.91, velLevel=.45), headLayer(ring=1.5, chr=.7, upper=.75, slap=.45, slapTone=.55, velLevel=.45)))
    if kit == "GM Acoustic": # the neutral studio reference: the 1.0.11 Tom, extended down
        # 1.0.13 (long run, Stage 2): they were a sine and a click (-60 to -70 dB at 0.7-2 kHz against a recorded tom's -15). A studio tom:
        # the head's modes and the stick (headLayer), a medium ring, a natural bend, stepping with velocity as the kit's snare does;
        # G major sixth, with the kick's tail (G) and the snare (G)
        return withFx(addLayer(acousticToms(49, "maj6", ring=.9, bendLo=5, bendHi=3, pitchTime=(.08, .05), chr=.55, spread=.55, snap=.6, tone=.5, level=.91, velLevel=.6),
                               headLayer(ring=1.05, chr=.85, upper=1.05, slap=.75, slapDecay=.06, slapTone=.6, velLevel=.6)))
    if kit == "Jazz": # a small bop kit: high, open, singing single tones with little bend, the rim on the hardest hits
        # 1.0.13 (Eetu on the Stage 1 live-kit demo, Jazz Blues Shuffle's fill at 2:30: "the percussion is off"): measured, they were a sine
        # (all their energy in one peak, -51 to -56 dB at 0.7-2 kHz against Pop Rock's -18 and a recorded tom's -20) and louder than the
        # snare. As Pop Rock's got in 1.0.12: the head's other modes and the stick's slap (headLayer), velocity as gentle as the snare's;
        # a bop tom stays high, open and singing, with a lighter, brighter stick than rock (the rim layer goes: four layers at most)
        return withFx(addLayer(acousticToms(87.31, "maj6", ring=1.2, bendLo=2.5, bendHi=1.5, pitchTime=(.06, .04), chr=.6, spread=.4, snap=.4, tone=.5, level=.91, velLevel=.45),
                               headLayer(ring=1.3, chr=.75, upper=.9, slap=.55, slapDecay=.05, slapTone=.62, velLevel=.45)))
    if kit == "Metal": # huge low toms: a triggered click on top, a tight gated tail, massive floors
        # 1.0.13 (long run, Stage 2): they were a sine with a click on top. Now the head's modes and a hard, bright stick that cuts like a
        # trigger (headLayer; the click layer goes, four layers at most), velocity as gentle as the snare's; B major notes with the kick (B)
        return withFx(addLayer(acousticToms(46.25, "power", ring=.6, bendLo=6, bendHi=4, chr=.6, spread=.6, snap=1, tone=.85, level=.91, velLevel=.45),
                               headLayer(ring=.7, chr=.8, upper=1.3, slap=1.6, slapDecay=.045, slapTone=.64, velLevel=.45)), sustain=-.5)
    raise KeyError(kit)
LOW3 = {} # each kit's three new toms, put on bank C (Jazz: D) once every kit is made
# Orchestral: single-headed concert toms, a focused pitch, bright, little bend (D2 F#2 A2 under the Concert Tom's D3)
def concertTom(f): return [S("tom", tune=f, decay=round(tomRing(f, .8), 3), pitch=1.5, pitchTime=.04, chr=.25, spread=.6, snap=.65, tone=.65, velTone=.7, vary=.25)]
# Synthetic: three synth toms of different kinds under its FM Tom (A1 C#2 E2 under A2): a sub sine, a ring of two squares, FM
LOW_EXTRA = {"Orchestral": [P("Concert Tom 4", "tom", concertTom(73.42), reverb=.2, pan=.3), P("Concert Tom 3", "tom", concertTom(92.5), reverb=.2, pan=.15), P("Concert Tom 2", "tom", concertTom(110), reverb=.2)],
             "Synthetic": [P("Sub Tom", "tom", [S(tune=55, decay=.8, pitch=24, pitchTime=.05, snap=.25, chr=0, drive=.3)], pan=.3),
                           P("Ring Tom", "tom", [S("pair", tune=69.3, spread=.41, decay=.45, chr=.3, tone=.4, pitch=14, pitchTime=.07, snap=.3)], pan=.15),
                           P("FM Tom 2", "tom", [S("fm", tune=82.41, decay=.5, chr=.5, spread=.35, pitch=20, pitchTime=.06, snap=.3)])]}

# 1 House: warm 909 flavour, swung hats, congas and organ-ish percussion
drumKit("House", dict(glue=.35, revSize=.4, revDecay=1.2, comp=.15, compPunch=.7),
        kick909(52, .5, drive=.22), snare909(195), clap(.56, .3), snare909(230, tone=.8, noiseDecay=.14),
        nine("House"), hatReal(.055, 330), hatReal(.03, 330, tone=.7), hatReal(.42, 330), crash("Machine", st=4), ride("Machine ride"), rim(1700),
        [P("Shaker", "hat", shakerAir(.08), eqMid=-4, eqMidHz=3500), P("Tambourine", "hat", tambMachine()), P("Conga Hi", "perc", congaWood(330)), P("Conga Lo", "perc", congaWood(240, .15)),
         P("Conga Slap", "perc", conga(330, slap=True)), P("Cowbell", "perc", cowbell(560, decay=.45) + air(.3, .3, attack=.06)), P("Clap Room", "clap", clap(.5, .6), reverb=.5),
         P("Snap", "clap", snap()), P("Bongo", "perc", congaWood(460, .09)), P("Clave", "perc", clave()), P("Open Hat 2", "ohat", hatReal(.5, 380, tone=.85, chr=.75, noise=.3) + air(.35, .5), choke=HATS), # 1.0.8 fix list (Eetu: too loud and tonal): more wash, shorter ring, quieter
         P("Ride Bell", "cym", rideBell("Machine ride", 2050, 1, step=1.23)), P("Sub Boom", "kick", subDrop(45)), P("Noise Riser", "fx", noiseSweep(1.5, 1.4)), P("Stab Perc", "perc", blip(520, chr=.6, decay=.2)),
         P("Kick Soft", "kick", kick909(50, .6, snap=.2, drive=.1))])

# 2 Techno: rumbling kick, crisp metal, industrial percussion
# 1.0.13 (Eetu on the Stage 1 machine-kit demo, Techno Driving at 0:20: the "cowbell" is "too pronounced, doesn't sound like natural
# playing, there is no groove or movement to it"): it was the Metal Hit, a plate ringing 235 ms on 422 Hz, and the side stick, a pure
# 1500 Hz tone, both at one level. Now the metal hit is a short clank with no note and the side stick a knock with no tone (as
# Trance's in 1.0.8), 3 dB down; the grooves give their lines accents that move from bar to bar (grooves.py, player()).
drumKit("Techno", dict(comp=.35, compPunch=.6, glue=.3, tape=.25, revSize=.45, revDecay=1.3, revTone=.5, dlyTime=3, dlyFeed=.3), # 1.0.1: tighter (Eetu: muddy in grooves)
        kickRumble(48, .5), snareTight(220, tone=.7), clap(.5, .35, drive=.3), snare909(260, noiseDecay=.1, drive=.4),
        nine("Techno"), hatReal(.045, 360, tone=.82), hatReal(.025, 360), hatReal(.35, 360, tone=.82), crash("Short chip"), ride("Dry chip ride"), stickTick(1500, drive=.3),
        [P("Kick Rumble", "kick", kickRumble(44, 1.2, drive=.7), reverb=.2, filter=1, cutoff=900), P("Kick Hard", "kick", kickPunch(52, .4, drive=.6)),
         P("Metal Hit", "perc", [S("metal", tune=420, decay=.22, pitch=0, chr=.7, spread=.85, snap=.7, tone=.62, noise=.3, noiseMode=BAND, noiseDecay=.03, vary=.4)]), P("Industrial Clank", "perc", [S("bar", tune=310, decay=.25, chr=.85, spread=.4, snap=.8, pitch=0, drive=.5)]),
         P("Shaker", "hat", shakerAir(.06), eqMid=-4, eqMidHz=3500), P("Tom Echo", "tom", tomAnalog(140, decay=.3), delay=.45), P("Zap", "fx", zap(220)), P("Blip", "perc", blip(1200)),
         P("Clap Verb", "clap", clap(.55, .5), reverb=.7), P("Hat Noise", "hat", shakerBand(.03, .95, attack=0), choke=HATS), P("Rim Delay", "perc", rim(1900), delay=.5),
         P("Ride Dry", "cym", ride("Dry chip ride", mul=.45, snap=.6)), P("Perc Low", "perc", [S("fm", tune=180, decay=.2, chr=.5, spread=.25, pitch=12, snap=.3)]), P("Noise Sweep", "fx", noiseSweep(2, 1.8)),
         P("Sub Drop", "kick", subDrop(40)), P("Crash Reverse", "cym", cym("Chip backwards", velTone=.3))])

# 3 Trance: punchy kick, long claps, open hats that ride the offbeat
# 1.0.7 (Eetu: more air and a light feeling to the hats): higher, less stick, a breath of air on top
drumKit("Trance", dict(comp=.25, compPunch=.65, glue=.3, revSize=.75, revDecay=3.2, revTone=.6, dlyTime=3, dlyFeed=.4),
        kick909(51, .42, pitch=34, drive=.35, snap=.55), snare909(234, tone=.8), # 1.0.13: tuned up to B3 (was alike House's snare)
         clap(.6, .42), clap(.66, .22, drive=.2),
        nine("Trance"), hatReal(.034, 450, tone=.95, snap=.45, noise=.3, level=.8) + air(.045, .6), hatReal(.02, 450, snap=.4, noise=.3, level=.8) + air(.03, .5), openHi(hatReal(.22, 450, tone=1, snap=.5, noise=.4, level=.7) + air(.26, .85, tone=1)), crash("Long air"), ride("High ride"), stickTick(1800), # 1.0.8 (Eetu): the open hat brighter and higher; the side stick without a note
        [P("Clap Big", "clap", clap(.6, .8), reverb=.6), P("Snare Roll", "snare", snare909(234, tone=.85, noiseDecay=.09, decay=.08)), P("Shaker", "hat", shakerAir(.07), eqMid=-4, eqMidHz=3500),
         P("Open Hat 2", "ohat", hatReal(.45, 410, tone=.9, snap=.7), choke=HATS), P("Crash Long", "cym", cym("Endless air")), P("Noise Riser", "fx", noiseSweep(3, 3)),
         P("Downlifter", "fx", [S(tune=600, decay=2.5, pitch=36, pitchTime=.8, snap=0, chr=.2, noise=.5, noiseMode=BAND, tone=.7, noiseDecay=2)], reverb=.4), P("Impact", "kick", subDrop(38, noise=.6, noiseMode=LOW, tone=.3, noiseDecay=.8), reverb=.5),
         P("Tom Hi", "tom", tomAnalog(220), delay=.3), P("Ride Bell", "cym", rideBell("High ride", 2350, 1.5, step=1.19)), P("Kick Tail", "kick", kick909(49, .8, drive=.3)), P("Zap", "fx", zap(260, decay=.18)),
         P("Perc Pluck", "perc", pluckAtonal(330), delay=.35), P("Snap", "clap", snap()), P("Tambourine", "hat", tambMachine(.18)),
         P("Cowbell", "perc", cowbellAtonal(620))]) # 1.0.8 (Eetu): Perc Pluck, Cowbell and Ride Bell atonal by default

# 4 DnB: tight punchy kick, cracking snares, ghost notes, ride
drumKit("DnB", dict(comp=.4, compPunch=.75, glue=.35, tape=.2, revSize=.35, revDecay=1, revTone=.55),
        # 1.0.7 (Eetu: the kick lacks oomph, hats want air and a notch up, the kit a bit more acoustic): a real kick drum over a sub, a real snare, higher hats
        kickAcoustic(54, .36, drive=.2) + [S(tune=48, decay=.34, pitch=12, pitchTime=.035, snap=.1, drive=.15, chr=.05, level=.9)], snareAcoustic(218, .15, .2, snap=.8, drive=.15), clap(.62, .2), snareTight(240, tone=.7, noiseDecay=.09, decay=.08, level=.6),
        nine("DnB"), hatReal(.04, 430, tone=.9) + air(.05, .5), hatReal(.025, 430) + air(.03, .45), hatReal(.25, 430, tone=.9) + air(.22, .4), crash("Tight 16"), ride("Tight ride"), rim(1750),
        [P("Snare Ghost", "snare", snareAcoustic(215, .1, .14, snap=.3), level=-8), P("Snare Rim", "snare", snareTight(250, snap=.95, noiseDecay=.07, tone=.85)),
         P("Kick Sub", "kick", kick808(44, .7, pitch=10)), P("Kick Knock", "kick", kickPunch(62, .18, snap=.8)), P("Shaker", "hat", shakerAir(.05), eqMid=-4, eqMidHz=3500),
         P("Ride Bell", "cym", rideBell("Tight ride", 2150, .8, step=1.27)), P("Hat Tick", "hat", hatReal(.02, 500, tone=.95), choke=HATS), P("Snare Verb", "snare", snareTight(205), reverb=.6),
         P("Tambourine", "hat", tamb(.15)), P("Bongo", "perc", [hand(470, .24, .6, .56, 1, .35, .42)]), P("Zap", "fx", zap(300, decay=.12)), P("Reese Hit", "fx", [S("fm", tune=55, decay=.6, pitch=12, pitchTime=.2, chr=.7, spread=.0, drive=.6, snap=.2)]),
         P("Crash Short", "cym", cym("Tight 14")), P("Clap Layer", "clap", clap(.65, .25)), P("Sub Drop", "kick", subDrop(41)), P("Noise Riser", "fx", noiseSweep(2, 2))])

# 5 Jungle: breakbeat flavoured acoustic sounds, ragga percussion
drumKit("Jungle", dict(comp=.5, compPunch=.55, glue=.4, tape=.45, revSize=.4, revDecay=1.1, revTone=.45),
        # 1.0.13 (long run, Stage 2): its kick, snare, hats and clap measured as Breakbeat's (the same recipes). A jungle break is a funk
        # break sped up on a sampler: everything a little higher, shorter and crunchier; the snare cracks and rings at B3, the hats crisp
        kickAcoustic(61.74, .22, drive=.35, snap=.85), snareAcoustic(247, .23, .25, snap=.85, tone=.66, drive=.3, noise=.48) + [S(tune=196, decay=.15, pitch=6, pitchTime=.012, snap=0, chr=.1, level=.55, vary=.5)], clap(.66, .17, drive=.25), snareAcoustic(262, .12, .15, tone=.75),
        nine("Jungle"), hatAcoustic(.045, tone=.92, snap=.4), hatAcoustic(.025, tone=.92), hatAcoustic(.32, tone=.88), crash("Old break", st=1, drive=.12), ride("Old break ride", velTone=.8), stick(),
        [P("Kick 808", "kick", kick808(45, 2.2), level=-2), P("Snare Crack", "snare", snareTight(230, snap=.9, drive=.4)), P("Snare Ghost", "snare", snareAcoustic(205, .12, .12, snap=.3), level=-9),
         P("Ride Ping", "cym", ride("Old break ride", st=2, mul=.6, snap=.8, velTone=.8)), P("Rim Shot", "perc", rim(1300, decay=.08)), P("Timbale", "perc", timbale(480)), P("Cowbell", "perc", cowbellReal(860)),
         P("Air Horn Blip", "fx", [S("fm", tune=440, decay=.6, pitch=2, pitchTime=.1, chr=.35, spread=.25, attack=.01, drive=.4, snap=0)]), P("Gunshot", "fx", [S("membrane", tune=70, decay=.5, chr=.1, noise=1, noiseMode=LOW, tone=.5, noiseDecay=.6, snap=1, drive=.6)], reverb=.4),
         P("Shaker", "hat", shakerAir(.06), eqMid=-4, eqMidHz=3500), P("Tambourine", "hat", tamb(.25)), P("Bongo Hi", "perc", [hand(490, .24, .6, .56, 1, .35, .42)]), P("Bongo Lo", "perc", [hand(345, .32, .5, .45, 1.2, .28, .4)]),
         P("Sub Drop", "kick", subDrop(40)), P("Siren Zap", "fx", zap(900, decay=.8, pitch=24, pitchTime=.4), delay=.4), P("Crash Trash", "cym", cym("Trash break", drive=.25))])

# 6 Hip-Hop: boom bap with knock and dusty character
# 1.0.7 (Eetu): Kick Knock punchier; the cowbell varies more from hit to hit, with air and a longer ring
# 1.0.13 (long run, Stage 2, every kit its own): the snare was GM Acoustic's studio snare (same pitch, ring and brightness, measured);
# now a deeper, fatter, darker boom-bap snare on E3, the fifth of the kit's A (kick A, snare E, toms A minor seventh)
drumKit("Hip-Hop", dict(comp=.4, compPunch=.4, glue=.4, tape=.45, revSize=.3, revDecay=.9, revTone=.35),
        kickLofi(55, .36, drive=.35), snareAcoustic(165, .2, .26, tone=.5, drive=.3), clap(.5, .3), snare909(185, tone=.55, drive=.3),
        nine("Hip-Hop"), hatAcoustic(.05, tone=.7), hatAcoustic(.03, tone=.7), hatAcoustic(.35, tone=.7), crash("Dusty 18"), ride("Dusty ride", velTone=.8), stick(),
        [P("Kick Boom", "kick", kick808(46, 1.2, drive=.25)), P("Kick Knock", "kick", kickAcoustic(64, .22, drive=.45, snap=.95, pitch=12, pitchTime=.018) + kickPunch(66, .1, level=.55)), P("Snare Rim", "snare", snareAcoustic(215, .14, .16, snap=.8)),
         P("Snap", "clap", snap()), P("Shaker", "hat", shakerAir(.06, tone=.87), eqMid=-4, eqMidHz=3500), P("Tambourine", "hat", tamb(.2, tone=.75)), P("Conga", "perc", openHand(235, .36)), P("Bongo", "perc", [hand(420, .24, .58, .54, 1, .33, .42)]),
         P("Cowbell", "perc", cowbell(520, tone=.55, decay=.6, vary=.7, velTone=.7) + air(.12, .22)), P("Woodblock", "perc", woodblock(800)), P("Scratch", "fx", [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.65, noiseRes=.75, noiseDecay=.12, attack=.03, vary=1)]),
         P("Vinyl Hit", "perc", [S(body=0, snap=.6, noise=.8, noiseMode=LOW, tone=.35, noiseDecay=.05)]), P("Rim", "perc", rim(1400)), P("Crash Dusty", "cym", cym("Dusty 16")),
         P("Hat Open 2", "ohat", hatAcoustic(.2, tone=.65), choke=HATS), P("Clap Stack", "clap", clap(.52, .35) + snare909(190, level=.4))])

# 7 Trap: long 808s, crisp hats for rolls, snappy claps
# 1.0.7 (Eetu): Bell Perc reworked from a clean bell to a grimy, driven clank, and used less in the grooves
drumKit("Trap", dict(comp=.3, compPunch=.6, glue=.3, revSize=.45, revDecay=1.5, revTone=.6),
        kick808(46, 2.6, drive=.25, snap=.25), [S(tune=236.5, decay=.13, pitch=8, snap=.55, noise=.8, noiseMode=HIGH, tone=.82, noiseDecay=.16, body=.5)] + clap(.62, .2, level=.6), clap(.62, .26),
        snare909(250, tone=.85, noiseDecay=.11), nine("Trap"), hat(.035, 420, tone=.9), hat(.02, 420, tone=.9), hat(.3, 420, tone=.9), crash("Electric"), ride("Electric ride"), rim(1900),
        [P("808 Long", "kick", kick808(43, 4, drive=.3)), P("808 Distorted", "kick", kick808(45, 2.5, drive=.75)), P("Kick Punch", "kick", kickPunch(58, .25)),
         P("Hat Roll", "hat", hat(.02, 480, tone=.95, vary=.1), choke=HATS), P("Hat Soft", "hat", hat(.03, 420, tone=.8), choke=HATS), P("Open Hat Long", "ohat", hat(.6, 420, tone=.9), choke=HATS),
         P("Snap", "clap", snap()), P("Rim Click", "perc", rim(2100, decay=.03)), P("Perc Pluck", "perc", [S("string", tune=520, decay=.25, chr=.4, spread=.2, pitch=0, snap=.3)]),
         P("Bell Perc", "perc", [S("fm", tune=587, decay=.4, chr=.8, spread=.71, pitch=3, pitchTime=.02, snap=.45, drive=.7, tone=.5, vary=.4), S(body=0, snap=.5, noise=.7, noiseMode=LOW, tone=.4, noiseDecay=.03, drive=.5, level=.35)]), P("Shaker", "hat", shakerAir(.05), eqMid=-4, eqMidHz=3500), P("Vox Chop Zap", "fx", zap(500, decay=.15, chr=.4)),
         P("Reverse Crash", "cym", cym("Air backwards", velTone=.3)), P("Riser", "fx", noiseSweep(2.5, 2.4)), P("Sub Drop", "kick", subDrop(38)), P("Clap Verb", "clap", clap(.6, .4), reverb=.5)])

# 8 Synthwave / New Wave: gated snares, big toms, analog sheen
drumKit("Synthwave", dict(comp=.35, compPunch=.55, glue=.4, tape=.3, revSize=.85, revDecay=1.4, revTone=.6, dlyTime=3, dlyFeed=.35),
        # 1.0.13 (long run, Stage 2): the kick, the hats and the clap measured as House's (the same recipes). An early-80s machine's kick is
        # tighter, with a knock of the beater near 1.4 kHz over a body tuned to the kit's B; its hats crisper and a little higher; its clap brighter
        [S(tune=60.3, decay=.36, pitch=22, pitchTime=.03, snap=.6, noise=.45, noiseMode=BAND, tone=.45, noiseRes=.1, noiseDecay=.018, drive=.2, chr=.12)],
        snare909(185, tone=.7, noiseDecay=.3), clap(.64, .36), snareAcoustic(200, .25, .3, vary=.2),
        nine("Synthwave"), hatReal(.04, 390, tone=.88, snap=.4), hatReal(.025, 390, snap=.35), hatReal(.3, 390, tone=.8), crash("8-bit"), ride("Clear 8-bit ride"), rim(1600),
        [P("Gated Snare", "snare", snare909(190, noiseDecay=.35, tone=.75), reverb=.8, sustain=-.6), P("Big Tom Lo", "tom", tomAnalog(80, decay=.9, pitch=16), reverb=.4), P("Big Tom Hi", "tom", tomAnalog(130, decay=.8, pitch=16), reverb=.4),
         P("Syn Tom", "tom", tomAnalog(160, decay=.4, pitch=24, noise=.2)), P("Clap Wide", "clap", clap(.55, .5), reverb=.6), P("Tambourine", "hat", tambMachine(.25)),
         P("Cowbell", "perc", cowbell(560)), P("Shaker", "hat", shakerAir(.08), eqMid=-4, eqMidHz=3500), P("Laser", "fx", zap(1200, decay=.3, pitch=36, pitchTime=.08), delay=.4), P("Snare Electric", "snare", snare808(200)),
         P("Kick Deep", "kick", kick808(48, .9)), P("Crash Shimmer", "cym", cym("Shimmer")), P("Orch Hit Perc", "perc", [S("fm", tune=262, decay=.5, chr=.55, spread=.25, pitch=0, snap=.4, attack=.002)]),
         P("Clave", "perc", clave()), P("Ride Bell", "cym", rideBell("Clear 8-bit ride", 1900, 1.4, step=1.21)), P("Noise Swell", "fx", noiseSweep(1.4, 1.2))])

# 9 Electro: 808 machine, zappy toms, cowbell
drumKit("Electro", dict(comp=.3, compPunch=.6, glue=.3, tape=.15, revSize=.4, revDecay=1.1, dlyTime=1, dlyFeed=.35),
        # 1.0.13 (long run, Stage 2): the snare up to G3 with the kick's G; the hats a longer "tss" than Trap's tight ones, a touch higher
        kick808(50, .6, pitch=20, drive=.2, snap=.3), snare808(191), clap(.6, .25), snare808(220, noiseDecay=.1),
        nine("Electro"), hat(.055, 430, tone=.8), hat(.03, 430, tone=.78), hat(.35, 430, tone=.8), crash("Spark"), ride("Spark ride"), rim808(),
        [P("Cowbell 808", "perc", cowbell(540)), P("Clave", "perc", clave(2500)), P("Conga Hi", "perc", tomAnalog(330, decay=.2, pitch=6)), P("Conga Lo", "perc", tomAnalog(240, decay=.22, pitch=6)),
         P("Maracas", "hat", shakerAir(.035), eqMid=-4, eqMidHz=3500), P("Zap", "fx", zap(250)), P("Zap Hi", "fx", zap(700, decay=.12)), P("Blip", "perc", blip(1500)), P("Kick Short", "kick", kick808(52, .3, pitch=24)),
         P("Laser Tom", "tom", tomAnalog(180, pitch=36, decay=.3), delay=.3), P("Clap Echo", "clap", clap(.6, .25), delay=.5), P("Snare Noise", "snare", snare808(190, body=.2)),
         P("Robot Click", "perc", [S("fm", tune=2200, decay=.03, chr=.7, spread=.75, pitch=0, snap=.5)]), P("Sub Bomb", "kick", subDrop(40)), P("Ride Bell", "cym", rideBell("Spark ride", 2500, .9, step=1.17)), P("Hat Open 2", "ohat", hat(.5, 400), choke=HATS)])

# 10 Breakbeat: funky acoustic kit with room
drumKit("Breakbeat", dict(comp=.45, compPunch=.5, glue=.4, tape=.35, revSize=.35, revDecay=.8, revTone=.45),
        # 1.0.13 (long run, Stage 2): a fatter funk kit than Jungle's: the kick lower (G sharp, the kit's note), the snare at G sharp with
        # a longer ring, a clap with more room
        kickAcoustic(52, .3, drive=.2), snareAcoustic(207.65, .24, .24, drive=.15), clap(.52, .32), snareAcoustic(240, .14, .16),
        nine("Breakbeat"), hatAcoustic(.06), hatAcoustic(.03), hatAcoustic(.38), crash("Funk 16"), ride("Funk ride", velTone=.8), stick(),
        [P("Kick Room", "kick", kickAcoustic(60, .4), reverb=.35), P("Snare Room", "snare", snareAcoustic(205, .22, .25), reverb=.45), P("Snare Ghost", "snare", snareAcoustic(215, .12, .12, snap=.25), level=-10),
         P("Hat Half Open", "ohat", hatAcoustic(.16), choke=HATS), P("Ride Bell", "cym", rideBell("Funk ride", 1600, 1, 1.1, velTone=.8)), P("Tambourine", "hat", tamb()), P("Cowbell", "perc", cowbellReal(800)),
         P("Conga", "perc", openHand(245, .38)), P("Bongo", "perc", [hand(430, .24, .58, .54, 1, .33, .42)]), P("Rim Shot", "perc", rim(1350, decay=.09)), P("Shaker", "hat", shakerAir(.07), eqMid=-4, eqMidHz=3500), P("Crash Splash", "cym", cym("Funk splash")),
         P("Woodblock", "perc", woodblock()), P("Clap Room", "clap", clap(.5, .4), reverb=.4), P("Tom Room", "tom", tom(123.5, .55), reverb=.4), P("Kick Dirty", "kick", kickAcoustic(58, .3, drive=.6))])

# 11 Lo-fi / Chillout: soft, dark, dusty
drumKit("Lo-fi Chill", dict(comp=.25, compPunch=.3, glue=.45, tape=.6, revSize=.55, revDecay=1.6, revTone=.3, dlyTime=4, dlyFeed=.3, dlyTone=.2),
        kickLofi(52, .34, tone=.2), snareAcoustic(185, .2, .22, tone=.4, snap=.25), clap(.45, .3), [S("membrane", tune=200, decay=.12, chr=.3, snap=.2, tone=.3, noise=.5, noiseMode=LOW, noiseDecay=.15)],
        # 1.0.13 (long run, Stage 2): the hats measured as House's; a dusty hat is a softer stick on a smaller, higher pair, a touch shorter
        nine("Lo-fi Chill"), hatAcoustic(.045, tone=.6, snap=.12, tune=4000), hatAcoustic(.028, tone=.55, snap=.1, tune=4000), hatAcoustic(.28, tone=.6, tune=4000), crash("Tape"), ride("Tape ride"), stick(tone=.5),
        [P("Kick Soft", "kick", kickLofi(50, .4, snap=.1)), P("Snare Brush", "snare", [S("membrane", tune=190, decay=.15, chr=.3, snap=.05, noise=.9, noiseMode=BAND, tone=.55, noiseDecay=.3, attack=.015, noiseRes=.05)]),
         P("Rim Soft", "perc", rim(1300, tone=.5, snap=.5)), P("Shaker", "hat", shakerAir(.09, tone=.87), eqMid=-4, eqMidHz=3500), P("Vinyl Crackle", "fx", [S(body=0, snap=.4, noise=.4, noiseMode=HIGH, tone=.7, noiseDecay=.01, vary=1)]),
         P("Kalimba", "perc", [S("bar", tune=587, decay=1.1, chr=.8, spread=.2, pitch=1.2, pitchTime=.05, snap=.4, tone=.55, vary=.55, velTone=.6), S("fm", tune=1174, decay=.45, chr=.3, spread=.62, pitch=0, snap=0, attack=.002, level=.3, vary=.5)], reverb=.35, delay=.25), P("Wood Knock", "perc", woodblock(700, tone=.4)), P("Conga Soft", "perc", [hand(230, .34, .4, .24, 2.5, .16, .05)]),
         P("Finger Snap", "clap", snap(tone=.6)), P("Tambourine", "hat", tamb(.2, tone=.7)), P("Bell Soft", "perc", [S("fm", tune=784, decay=1.2, chr=.2, spread=.62, pitch=0, snap=0, attack=.003)], reverb=.4),
         P("Ride Dark", "cym", ride("Tape ride", mul=1.25, tone=.4, snap=.4)), P("Sub Kick", "kick", kick808(44, 1)), P("Clap Far", "clap", clap(.45, .4), reverb=.6), P("Tom Soft", "tom", tom(110, .5, snap=.15, tone=.25)), P("Rain Swell", "fx", noiseSweep(1.5, 1, tone=.45))])

# 12 Pop / Rock: a real-sounding kit
drumKit("Pop Rock", dict(comp=.35, compPunch=.55, glue=.35, tape=.2, revSize=.5, revDecay=1.3, revTone=.55),
        # 1.0.13 (long run, Stage 2): the snare to G3 with the kick's tail (G); it sat a quarter tone under
        kickAcoustic(56, .34), snareAcoustic(196, .24, .26), clap(.55, .3), snareAcoustic(215, .2, .22, chr=.5),
        nine("Pop Rock"), hatAcoustic(.07), hatAcoustic(.035), hatAcoustic(.45), crash("17 inch", st=4, body=.6, spread=.88, velTone=.75), ride("22 inch ride", **LIVE), stick(),
        [P("Kick Tight", "kick", kickAcoustic(60, .22, snap=.75)), P("Snare Rimshot", "snare", snareAcoustic(205, .25, .24, snap=.95)), P("Snare Ghost", "snare", snareAcoustic(195, .15, .15, snap=.2), level=-10),
         P("Crash 2", "cym", cym("18 inch", **LIVE)), P("China", "cym", cym("China 18", **LIVE)), P("Splash", "cym", cym("Splash 10", **LIVE)), P("Ride Bell", "cym", rideBell("22 inch ride", 1550, 1.8, 1.2, 1.23, **LIVE)),
         P("Hat Half Open", "ohat", hatAcoustic(.18), choke=HATS), P("Tambourine", "hat", tamb(.25)), P("Shaker", "hat", shakerAir(.08), eqMid=-4, eqMidHz=3500), P("Cowbell", "perc", cowbellReal(780)),
         P("Floor Tom", "tom", tom(73.4, .85)), P("Hand Clap", "clap", clap(.5, .35)), P("Kick Room", "kick", kickAcoustic(56, .45), reverb=.3), P("Snare Room", "snare", snareAcoustic(196, .3, .3), reverb=.5), P("Stick Click", "perc", stick(tune=1500))])

# ---------------------------------------------------------------- percussion kits
# 1.0.13 (Eetu on the Breakbeat demo: "improve dynamics a bit"): in Dry the limiter took every backbeat to the same -1 dBFS (16 of 16
# within 0.1 dB), so the player's soft and hard strokes could not be heard. The kit's pads come down so a hard stroke passes the limiter
# untouched (Stage 3 does this for every kit: headroom, <= -1 dBTP in Dry).
HEADROOM = {"Breakbeat": -4.5}
# Stage 3 (long-run C1, the loudness ladder): every kit's level in dB, added to all four FX states' trims (fxlevel.py matches the states
# to Dry), so AGGRO's trims stay as they are. Drum kits' main grooves sit at -18 LUFS in Dry where their hard strokes allow, and lower
# where they don't: in each main groove the backbeat's hardest stroke loses at most about 1 dB to the limiter and the softer ones
# nothing (Breakbeat, which Eetu asked to be more dynamic, loses nothing). Pop Rock and GM Acoustic sit at about -21.3 and Lo-fi Chill at
# -20.2 (with the sub cut, C2): their snare's crack is 20 dB over the groove's loudness (softening it would let them come up; a sound change, not done).
# Percussion kits' grooves sit at -25 (7 LU under). Measured with /tmp/s3/strokes and /tmp/s3/peaks (limiter off, Dry). Without this
# table and with tools/fxtrims.txt from 1.0.12, the kits are as loud as in 1.0.12 (electronic kits about 2 dB louder, Breakbeat 2 dB quieter).
LEVEL = {"House": -2.0, "Techno": -4.6, "Trance": -2.8, "DnB": -.5, "Jungle": -3.2, "Hip-Hop": -2.3, "Trap": -2.5, "Synthwave": -2.9, "Electro": -1.6, "Breakbeat": -.3, "Lo-fi Chill": -3.0, "Pop Rock": -2.2, "Latin": -1.6, "Afro": -1.8, "Middle Eastern": -3.9,
         "Indian": -1.8, "Orchestral": -1.9, "Foley": -2.6, "Metal and Bells": -1.7, "Synthetic": -1.9, "GM Acoustic": -.9, "Jazz": -1.9, "Metal": -2.0}
# Stage 2 (long-run A7): a percussion kit plays along with a drum kit, so its grooves sit a fixed 7 LU under a drum kit's main groove
# (-23 LUFS against -16, Dry, the mean over the kit's own grooves; measured with the limiter off). The kit's Volume carries it, so
# the pads keep their balance and the FX states their trims.
PERC_UNDER = {"Latin": -.7, "Afro": -1.4, "Middle Eastern": 2.1, "Indian": -.6, "Orchestral": -2.4, "Foley": 2.1, "Metal and Bells": -3.4, "Synthetic": -8.5}
def percKit(name, master, pads): kit(name, 1, dict(master, volume=round(master.get("volume", 0) + PERC_UNDER.get(name, 0), 1)), pads[:16], pads[16:])
# 1.0.9 (Eetu: the percussion kits accompany a drum kit, so shakers in place of hats, more hand drums and wood, nothing tinny):
# the shakers' noise is centred at 2.5-4 kHz, under a drum kit's hats (7-9 kHz), soft at the start and never the same twice
# 1.0.11 (Eetu's brief): shakers are beads (see shaker()), down at 5-8 kHz and up at 4-6 kHz, over the 1.0.9 band at 2.5-4 kHz
def eggShaker(decay=.06, tone=.64, **k): return [S(body=0, snap=0, noise=1, noiseMode=BEADS, tone=.8 + (tone - .64) * .5, noiseRes=.3, noiseDecay=decay, attack=.014, velTone=.6, vary=.75).o(k)]
def cabasa(decay=.1, **k): return [S(body=0, snap=.15, noise=1, noiseMode=BEADS, tone=.82, noiseRes=.2, noiseDecay=decay, attack=.016, velTone=.55, vary=.6).o(k)] # steel beads round a cylinder
def caxixi(decay=.07, **k): # seeds in a woven basket, and their knock on its gourd bottom
    return [S(body=0, snap=0, noise=1, noiseMode=BEADS, tone=.76, noiseRes=.3, noiseDecay=decay, attack=.012, velTone=.6, vary=.75).o(k),
            S(body=0, snap=.8, noise=1, noiseMode=BAND, tone=.44, noiseDecay=.014, noiseRes=.2, level=.45, vary=.4)]
def shekere(decay=.12, **k): # a gourd in a net of beads: a lower rattle over the gourd's hollow bump
    return [S(body=0, snap=0, noise=1, noiseMode=BEADS, tone=.72, noiseRes=.3, noiseDecay=decay, attack=.02, velTone=.6, vary=.75).o(k),
            S(tune=170, decay=.07, pitch=3, pitchTime=.02, snap=.1, chr=0, level=.35)]
def handBass(tune=85, decay=.45, **k): return [S("membrane", tune=tune, decay=decay, pitch=4, pitchTime=.04, chr=.28, spread=.08, snap=.4, tone=.35).o(k)]
def handTone(tune=260, decay=.28, **k): return [S("membrane", tune=tune, decay=decay, pitch=2, pitchTime=.02, chr=.4, spread=.28, snap=.55, tone=.5, vary=.3).o(k)]
def handSlap(tune=340, **k): return [S("membrane", tune=tune, decay=.1, chr=.5, spread=.6, snap=.95, tone=.78, noise=.45, noiseMode=BAND, noiseDecay=.035, vary=.35).o(k)]
def stickDrum(tune=120, decay=.45, **k): return [S("membrane", tune=tune, decay=decay, pitch=3, pitchTime=.07, chr=.35, spread=.3, snap=.75, tone=.5, noise=.15, noiseMode=LOW, noiseDecay=.02, vary=.3).o(k)]
def woodClack(tune=1400, **k): # two pieces of hard wood struck together: a dry crack with little ring (spoons, khartal, bak)
    return [S("bar", tune=tune, decay=.03, chr=.2, spread=.55, pitch=0, snap=.9, tone=.55, vary=.4).o(k),
            S(body=0, snap=.9, noise=1, noiseMode=BAND, tone=.5, noiseDecay=.02, noiseRes=.25, level=.6, vary=.4)]
def templeBlock(tune=620, **k): return [S("block", tune=tune, decay=.3, chr=.1, spread=.35, pitch=0, snap=.55, tone=.5, vary=.3).o(k)] # 1.0.11: the Block model (was a bar)
def guiroLong(**k): return [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.66, noiseRes=.55, noiseDecay=.45, attack=.25, vary=.5).o(k)]
CHILL = dict(revSize=.5, revDecay=1.4, comp=.15, glue=.2)

# 1.0.7 (Eetu: the bongos off and too alike, jarring in the boleros): the macho is the small high drum, short and sharp; the hembra a fourth and more below, rounder and longer
percKit("Latin", CHILL, [
    P("Conga Open", "perc", openHand(262, .45), choke=2), P("Conga Mute", "perc", [hand(270, .1, .45, .36, 2, .3, .1)], choke=2), P("Conga Slap", "perc", slapHand(262, .14), choke=2), P("Tumba", "perc", openHand(196, .5)),
    P("Quinto", "perc", openHand(340, .38)), P("Bongo Macho", "perc", [hand(500, .24, .6, .56, 1, .35, .42)]), P("Bongo Hembra", "perc", [hand(335, .34, .5, .45, 1.2, .28, .4)]), P("Timbale Hi", "perc", timbale(560)),
    P("Timbale Lo", "perc", timbale(400)), P("Paila", "perc", [S("bar", tune=1600, decay=.12, chr=.8, spread=.3, pitch=0, snap=.9, tone=.8)]), P("Cowbell Lo", "perc", cowbellReal(620, tone=.75)), P("Cowbell Hi", "perc", cowbellReal(860)),
    P("Clave", "perc", clave(2300)), P("Guiro", "hat", [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.7, noiseRes=.5, noiseDecay=.18, attack=.08, vary=.5)]), P("Maracas", "hat", eggShaker(.045, .66, attack=.006)),
    P("Cabasa", "hat", cabasa()), P("Agogo Hi", "perc", agogo(1050)), P("Agogo Lo", "perc", agogo(780)), P("Surdo Open", "kick", [S("membrane", tune=62, decay=1, pitch=2, chr=.2, spread=.1, snap=.35, tone=.3)]),
    P("Surdo Mute", "kick", [S("membrane", tune=62, decay=.2, pitch=2, chr=.15, spread=.3, snap=.5, tone=.3)]), P("Whistle", "fx", [S("tube", tune=2200, decay=.35, attack=.01, chr=.3, spread=.0, noise=.05, noiseMode=HIGH, pitch=1, pitchTime=.05)]),
    P("Cuica Hi", "perc", [S("tube", tune=600, decay=.25, attack=.02, chr=.6, spread=.1, pitch=7, pitchTime=.12)]), P("Cuica Lo", "perc", [S("tube", tune=330, decay=.3, attack=.03, chr=.6, spread=.1, pitch=5, pitchTime=.15)]),
    P("Tamborim", "perc", [S("membrane", tune=760, decay=.05, chr=.4, spread=.6, snap=.9, tone=.6, pitch=0, vary=.3)]), P("Egg Shaker", "hat", eggShaker()), P("Woodblock", "perc", woodblock(950)),
    P("Caxixi", "hat", caxixi()), P("Guiro Long", "hat", guiroLong()), # 1.0.9: a tamborim, an egg shaker, a caxixi and a long guiro in place of the tambourine, shaker, triangle and chimes
    P("Cuica Mid", "perc", [S("tube", tune=450, decay=.28, attack=.025, chr=.6, spread=.1, pitch=6, pitchTime=.13)]), P("Cuica Deep", "perc", [S("tube", tune=220, decay=.35, attack=.03, chr=.65, spread=.1, pitch=5, pitchTime=.18)]),
    P("Castanets", "perc", woodClack(1900, tone=.7) + woodClack(2050, attack=.03, level=.7)),
    None, P("Conga Bass", "perc", palm(100), choke=2), # 1.0.11 (Eetu's brief: conga open, slap and bass strokes): bank C, pad 1 (B16 is kept free of groove sounds)
    P("Conga Heel", "perc", heel(255), choke=2), P("Conga Tips", "perc", tips(262), choke=2), P("Bongo Tap", "perc", [hand(500, .05, .35, .42, 1.2, .3, .42)]),
    P("Conga Backhand", "perc", backhand(262), choke=2), P("Conga Fingers", "perc", fingers(262), choke=2)]) # 1.0.13: the touches between the open strokes

percKit("Afro", CHILL, [
    P("Djembe Bass", "kick", palm(78, .5), choke=2), P("Djembe Tone", "perc", openHand(320, .32, 0), choke=2),
    P("Djembe Slap", "perc", slapHand(400, .15, 0), choke=2), P("Dundun", "kick", [S("membrane", tune=68, decay=.7, pitch=3, chr=.2, spread=.2, snap=.55, tone=.4)]),
    P("Sangban", "tom", [S("membrane", tune=96, decay=.55, pitch=3, chr=.25, spread=.2, snap=.55, tone=.45)]), P("Kenkeni", "tom", [S("membrane", tune=135, decay=.45, pitch=3, chr=.25, spread=.2, snap=.6, tone=.5)]),
    P("Dundun Bell", "perc", [S("pair", tune=640, spread=.37, decay=.16, chr=.1, tone=.42, pitch=0, snap=.55, vary=.4)]), P("Talking Drum", "perc", [S("membrane", tune=180, decay=.45, pitch=7, pitchTime=.22, chr=.3, spread=.25, snap=.5)]),
    P("Talking Drum Hi", "perc", [S("membrane", tune=260, decay=.35, pitch=9, pitchTime=.2, chr=.3, spread=.25, snap=.5)]), P("Shekere", "hat", shekere()), P("Udu", "perc", [hand(150, .35, .05, .15, 3, .22, .5, pitch=5, pitchTime=.1)], choke=4),
    P("Udu Hi", "perc", [hand(260, .25, .08, .3, 0, .25, .5, pitch=6, pitchTime=.08)], choke=4), P("Balafon Lo", "perc", [S("bar", tune=392, decay=.45, chr=.4, spread=.25, pitch=0, snap=.6, tone=.55, noise=.15, noiseMode=BAND, noiseDecay=.15, noiseRes=.6)]),
    P("Balafon Hi", "perc", [S("bar", tune=587, decay=.4, chr=.4, spread=.25, pitch=0, snap=.6, tone=.55, noise=.15, noiseMode=BAND, noiseDecay=.15, noiseRes=.6)]), P("Kalimba", "perc", [S("bar", tune=659, decay=1, chr=.75, spread=.18, pitch=0, snap=.3, tone=.5)]),
    P("Log Drum", "kick", [S(tune=73, decay=.6, pitch=5, pitchTime=.04, snap=.35, drive=.35, chr=.1)]), P("Agogo Hi", "perc", agogo(980, decay=.35, tone=.5)), P("Agogo Lo", "perc", agogo(740, decay=.35, tone=.5)), P("Clap", "clap", clap(.5, .3)),
    P("Woodblock", "perc", woodblock(820)), P("Egg Shaker", "hat", eggShaker()), P("Conga", "perc", openHand(240, .42)), P("Log Drum Hi", "perc", [S(tune=110, decay=.4, pitch=5, pitchTime=.04, snap=.35, drive=.35, chr=.1)]),
    P("Caxixi", "hat", caxixi()), P("Ashiko Bass", "kick", palm(72, .45), choke=3), P("Ashiko Tone", "perc", openHand(245, .36), choke=3), P("Ashiko Slap", "perc", slapHand(300, .13), choke=3), # 1.0.9: caxixi in place of the ankle bells
    P("Atumpan Lo", "perc", stickDrum(118, .5)), P("Atumpan Hi", "perc", stickDrum(168, .4)), P("Bata Open", "perc", [hand(158, .4, .35, .3, 2, .22, .3)]),
    P("Bata Slap", "perc", slapHand(500, .08, .4, .4)), P("Seed Rattle", "hat", [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.6, noiseRes=.2, noiseDecay=.16, attack=.035, vary=.8)]),
    P("Djembe Touch", "perc", tips(330, 0), choke=2), P("Udu Tap", "perc", [hand(640, .08, .95, .66, 0, .35, .5)], choke=4),
    P("Ashiko Touch", "perc", tips(255, 0), choke=3), P("Djembe Backhand", "perc", backhand(330, 0), choke=2)]) # 1.0.13: fingertips between the djembe's strokes, a finger on the udu's clay

percKit("Middle Eastern", dict(CHILL, volume=3), [ # 1.0.9: the doum 3 dB down (it filled the limiter) and the kit 3 dB up, so the new hand-drum grooves sit with Afro and Indian
    P("Darbuka Doum", "kick", [hand(108, .5, .08, .28, 2, .25, .3)], choke=2), P("Darbuka Tek", "perc", finger(660, .2), choke=2),
    P("Darbuka Ka", "perc", [hand(610, .14, .85, .56, 0, .34, .1)], choke=2), P("Darbuka Slap", "perc", slapHand(470, .13, .05, .6), choke=2),
    P("Riq Jingles", "hat", tambourine(.18, .6, tune=3600)), P("Riq Doum", "perc", [hand(170, .2, .15, .35, 0, .25, .5)] + tambourine(.12, .8, tune=3900, level=.2), choke=3), P("Riq Tek", "perc", finger(540, .1, .5) + tambourine(.15, .8, tune=3900, level=.3), choke=3), # 1.0.9: the jingles darker and shorter
    P("Daf", "kick", [hand(82, .55, .12, .22, 3, .25, .5)] + gut(.18, .3, .3), choke=4), P("Bendir", "tom", [hand(96, .5, .15, .26, 2.5, .25, .5)] + gut(.32, .4, .5), choke=5),
    P("Davul Boom", "kick", [S("membrane", tune=60, decay=.8, pitch=3, chr=.2, spread=.1, snap=.6, tone=.35)]), P("Davul Stick", "perc", [S("membrane", tune=230, decay=.1, chr=.4, spread=.7, snap=.95, tone=.75)]),
    P("Zills", "cym", [S("bell", tune=2600, decay=1.1, chr=1, spread=.2, pitch=0, snap=.5, tone=.7)]), P("Naqqara Hi", "perc", [S("membrane", tune=330, decay=.25, chr=.7, spread=.3, snap=.75, tone=.6)]),
    P("Naqqara Lo", "perc", [S("membrane", tune=200, decay=.3, chr=.7, spread=.3, snap=.75, tone=.6)]), P("Finger Snap", "clap", snap()), P("Hand Clap", "clap", clap(.5, .3)),
    P("Tabl Baladi", "tom", [S("membrane", tune=75, decay=.6, pitch=2, chr=.2, spread=.2, snap=.55, tone=.4)]), P("Tar Frame", "tom", [hand(118, .42, .3, .34, 2, .25, .5)]),
    P("Sagat Muted", "hat", [S("bell", tune=2300, decay=.15, chr=1, spread=.2, pitch=0, snap=.6, tone=.6)]), P("Bell Tree", "perc", [S("bar", tune=2900, decay=1.5, chr=.97, spread=.1, pitch=0, snap=.1, attack=.08, noise=.2, noiseMode=HIGH, tone=.95, noiseDecay=.8, vary=1)], reverb=.3),
    P("Egg Shaker", "hat", eggShaker()), P("Darbuka Roll", "perc", [hand(640, .1, .88, .5, 0, .3, .2)], choke=2), P("Doum Deep", "kick", palm(88, .6, .3), choke=2),
    P("Tombak Tom", "kick", [hand(96, .55, .07, .2, 3, .22, .3, pitch=1)], choke=6), P("Tombak Bak", "perc", finger(690, .1, .2), choke=6),
    P("Kasik", "perc", woodClack(1400) + woodClack(1480, attack=.022, level=.7)), P("Bendir Slap", "perc", [hand(190, .14, .85, .55, 1.5, .5, .5)] + gut(.2, .42, .45), choke=5),
    P("Daf Tek", "perc", finger(400, .12, .5), choke=4), P("Caxixi", "hat", caxixi()), P("Cabasa", "hat", cabasa()),
    None, None, P("Darbuka Touch", "perc", [hand(560, .05, .55, .42, 1.5, .32, .2)], choke=2), P("Bendir Finger", "perc", finger(300, .16, .5) + gut(.1, .45, .12), choke=5),
    P("Tombak Riz", "perc", [hand(600, .09, .85, .52, 38, .34, .2)], choke=6), P("Daf Backhand", "perc", backhand(290, .5) + gut(.08, .5, .1), choke=4)]) # 1.0.9: Persian tombak, Turkish spoons (kasik), frame drum strokes and shakers

percKit("Indian", CHILL, [
    P("Tabla Na", "perc", [hand(300, .42, .9, .7, 0, .3, 1, pitch=0)], choke=2), P("Tabla Tin", "perc", [hand(300, .8, .5, .5, 0, .22, 1, pitch=0)], choke=2),
    P("Tabla Te", "perc", [hand(360, .05, .3, .52, 2, .45, .8, pitch=0)], choke=2), P("Tabla Tun", "perc", [hand(300, .7, .1, .36, 0, .2, 1, pitch=0)], choke=2),
    P("Bayan Ge", "kick", [hand(85, .7, .12, .3, 0, .22, .5, pitch=5, pitchTime=.25)], choke=3), P("Bayan Ge Bend", "kick", [hand(80, .9, .12, .3, 0, .22, .5, pitch=9, pitchTime=.45)], choke=3),
    P("Bayan Ke", "perc", [hand(150, .06, .3, .3, 3, .4, .5)], choke=3), P("Dholak Lo", "kick", [hand(95, .45, .1, .26, 3, .22, .5, pitch=2.5, pitchTime=.05)]),
    P("Dholak Hi", "perc", [hand(390, .2, .85, .56, 1.5, .4, .6)], choke=6), P("Mridangam Tha", "perc", [hand(140, .16, .3, .34, 2.5, .35, .7)]),
    P("Mridangam Dhi", "perc", [hand(250, .55, .55, .56, 0, .25, 1, pitch=0)], choke=4), P("Mridangam Num", "perc", [hand(250, .34, .95, .66, 0, .35, 1, pitch=0)], choke=4),
    P("Ghatam", "perc", [hand(185, .16, .1, .22, 3, .3, .5)], choke=5), P("Ghatam Hi", "perc", [hand(690, .1, .95, .7, 0, .4, .5)], choke=5),
    P("Kanjira", "perc", [hand(250, .25, .4, .42, 2, .28, .5, pitch=4, pitchTime=.1)] + tambourine(.12, .8, tune=4200, level=.25), choke=7), P("Manjira", "cym", [S("bell", tune=2100, decay=1.3, chr=1, spread=.25, pitch=0, snap=.4, tone=.7, vary=.7, velTone=.7)]), # 1.0.9: the metal darker and shorter
    P("Manjira Muted", "hat", [S("bell", tune=2100, decay=.12, chr=1, spread=.25, pitch=0, snap=.6, tone=.65, vary=.7, velTone=.7)]), P("Ghungroo", "hat", eggShaker(.14, .6) + [S("bell", tune=2400, decay=.15, chr=1, spread=.6, pitch=0, snap=.2, tone=.5, level=.25, vary=.8)]),
    P("Chimta", "perc", [S("plate", tune=900, decay=.15, chr=.6, spread=.6, pitch=0, snap=.8, tone=.55, vary=.4), S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.66, noiseRes=.3, noiseDecay=.12, level=.4, vary=.6)]), P("Dhol Dagga", "kick", [S("membrane", tune=70, decay=.6, pitch=4, chr=.3, spread=.15, snap=.65, tone=.4)]),
    P("Dhol Tilli", "perc", [S("membrane", tune=380, decay=.08, chr=.5, spread=.7, snap=.95, tone=.8)]), P("Khol", "tom", [hand(118, .4, .12, .32, 2, .22, .5, pitch=4)]),
    P("Egg Shaker", "hat", eggShaker()), P("Bell", "perc", [S("bell", tune=1100, decay=3, chr=.95, spread=.2, pitch=0, snap=.35)], reverb=.3),
    P("Khartal", "perc", woodClack(1250) + [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.6, noiseRes=.3, noiseDecay=.05, level=.3, vary=.6)]), P("Damru", "perc", [S("membrane", tune=460, decay=.12, pitch=3, pitchTime=.03, chr=.45, spread=.35, snap=.85, tone=.6, vary=.4)]),
    P("Pakhawaj Lo", "kick", [hand(78, .55, .08, .2, 3, .24, .5, pitch=3, pitchTime=.1)]), P("Pakhawaj Hi", "perc", [hand(215, .42, .6, .58, 0, .3, 1, pitch=0)]),
    P("Kanjira Bend", "perc", [hand(230, .35, .35, .4, 2, .28, .5, pitch=6, pitchTime=.15)], choke=7), P("Gourd Shaker", "hat", shekere(.1)),
    None, None, P("Tabla Ti", "perc", [hand(400, .045, .35, .6, 0, .42, .8, pitch=0)], choke=2), P("Dholak Slap", "perc", slapHand(420, .1, .5, .45), choke=6),
    P("Mridangam Ta", "perc", [hand(300, .05, .4, .58, 0, .45, .8, pitch=0)], choke=4)]) # 1.0.9: khartal, damru, pakhawaj, kanjira bend, shakers

# 1.0.7 (Eetu): the clash cymbals smaller, shorter and airier (a midrange drone); suspended cymbal, anvil and crotale quieter
percKit("Orchestral", dict(revSize=.75, revDecay=1.9, revTone=.5, comp=.2, compPunch=.5, glue=.25), [
    P("Bass Drum", "kick", [S("membrane", tune=48, decay=1.3, pitch=2, pitchTime=.06, chr=.2, spread=.25, snap=.45, tone=.35, noise=.2, noiseMode=LOW, noiseDecay=.6)], reverb=.15),
    P("Bass Drum Soft", "kick", [S("membrane", tune=48, decay=1.3, pitch=1, chr=.2, spread=.25, snap=.05, tone=.15)], reverb=.15), P("Timpani Lo", "tom", [S("membrane", tune=87, decay=1.6, pitch=.5, pitchTime=.08, chr=.55, spread=.22, snap=.5, tone=.5)], reverb=.2),
    P("Timpani Hi", "tom", [S("membrane", tune=131, decay=1.4, pitch=.5, pitchTime=.08, chr=.55, spread=.22, snap=.5, tone=.5)], reverb=.2), P("Snare Drum", "snare", snareAcoustic(220, .18, .3, chr=.45), reverb=.2),
    P("Snare Roll", "snare", snareAcoustic(220, .1, .12, snap=.3), reverb=.2), P("Clash Cymbals", "cym", cym("Clash pair", spread=1, velTone=1)), P("Suspended Cymbal", "cym", cym("Soft roll", spread=1, velTone=.6)),
    P("Tam-tam", "cym", [S("plate", tune=55, decay=7, pitch=0, chr=.97, spread=.35, snap=.25, tone=.5, attack=.03)], reverb=.2), P("Gong", "cym", [S("plate", tune=82, decay=6, pitch=1, pitchTime=.4, chr=.96, spread=.2, snap=.4, tone=.55)], reverb=.2),
    P("Triangle", "perc", triangle(3.5), reverb=.2), P("Glockenspiel", "perc", [S("bar", tune=1568, decay=1.8, chr=.95, spread=.22, pitch=0, snap=.45, tone=.8)], reverb=.2),
    P("Tubular Bell", "perc", [S("bell", tune=392, decay=5, chr=.97, spread=.3, pitch=0, snap=.4, tone=.7)], reverb=.2), P("Xylophone", "perc", [S("bar", tune=1047, decay=.5, chr=.55, spread=.25, pitch=0, snap=.7, tone=.75)], reverb=.2),
    P("Marimba", "perc", [S("bar", tune=262, decay=.9, chr=.35, spread=.25, pitch=0, snap=.3, tone=.45, noise=.1, noiseMode=BAND, noiseRes=.8, noiseDecay=.4)], reverb=.2), P("Woodblock", "perc", woodblock(880), reverb=.2),
    P("Castanets", "perc", [S("bar", tune=1900, decay=.04, chr=.3, spread=.4, pitch=0, snap=.95, tone=.7, noise=.3, noiseMode=HIGH, noiseDecay=.02)], reverb=.2), P("Tambourine", "hat", tamb(.35), reverb=.2),
    P("Sleigh Bells", "hat", [S("metal", tune=1500, decay=.35, pitch=0, tone=.95, chr=.8, spread=1, snap=.2, noise=.5, noiseMode=HIGH, noiseDecay=.3, attack=.02, vary=1)], reverb=.2), P("Anvil", "perc", [S("plate", tune=1100, decay=1.2, chr=.9, spread=.4, pitch=0, snap=1, tone=.85)], reverb=.2),
    P("Whip", "clap", [S(body=0, snap=1, noise=1, noiseMode=HIGH, tone=.85, noiseDecay=.04)], reverb=.25), P("Ratchet", "hat", [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.65, noiseRes=.6, noiseDecay=.3, attack=.02, vary=1)], reverb=.2),
    P("Crotale", "perc", [S("bell", tune=2093, decay=4, chr=1, spread=.15, pitch=0, snap=.4, tone=.85)], reverb=.2), P("Concert Tom", "tom", concertTom(146.83), reverb=.2, pan=-.2),
    P("Castanets Flair", "perc", [S("bar", tune=1900 + 90 * i, decay=.035, chr=.3, spread=.4, pitch=0, snap=.95, tone=.7, noise=.3, noiseMode=HIGH, noiseDecay=.02, attack=.055 * i, level=.55 + .09 * i, vary=.4) for i in range(6)], reverb=.25), # 1.0.7 (Eetu): a rattle of six clicks, growing
    P("Temple Block Hi", "perc", templeBlock(620), reverb=.2), P("Temple Block Lo", "perc", templeBlock(430), reverb=.2), P("Guiro", "hat", guiroLong(noiseDecay=.22, attack=.09), reverb=.2),
    P("Bak", "perc", woodClack(1150, decay=.035, tone=.55) + woodClack(1230, attack=.012, level=.8), reverb=.25), P("Maracas", "hat", eggShaker(.05, .66, attack=.006), reverb=.2)]) # 1.0.9: temple blocks, guiro, the Korean bak, maracas

percKit("Foley", dict(revSize=.3, revDecay=.7, comp=.2, glue=.2), [
    P("Footstep", "kick", [S("membrane", tune=70, decay=.08, chr=.1, spread=.4, snap=.5, tone=.3, noise=.6, noiseMode=LOW, noiseDecay=.06, vary=.8)]), P("Door Knock", "perc", [S("plate", tune=140, decay=.1, chr=.15, spread=.3, snap=.75, tone=.45, pitch=0, vary=.5)]),
    P("Table Thump", "kick", [S("plate", tune=90, decay=.12, chr=.1, spread=.2, snap=.4, tone=.3, pitch=1, noise=.3, noiseMode=LOW, noiseDecay=.05)]), P("Glass Clink", "perc", [S("bell", tune=2400, decay=.7, chr=1, spread=.35, pitch=0, snap=.7, tone=.9, vary=.6)]),
    P("Bottle Tap", "perc", [S("tube", tune=520, decay=.3, chr=.85, spread=0, snap=.6, tone=.6, pitch=0)]), P("Bottle Blow", "fx", [S("tube", tune=220, decay=.5, attack=.08, chr=.2, spread=0, pitch=0, snap=0)]),
    P("Keys Jingle", "hat", [S("metal", tune=1800, decay=.3, pitch=0, tone=.95, chr=.8, spread=1, snap=.3, noise=.3, noiseMode=HIGH, noiseDecay=.25, vary=1)]), P("Paper Rustle", "hat", [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.75, noiseRes=.1, noiseDecay=.15, attack=.03, vary=1)]),
    P("Finger Snap", "clap", snap()), P("Hand Clap", "clap", clap(.52, .22)), P("Pot Lid", "cym", [S("plate", tune=380, decay=1.2, chr=.85, spread=.4, pitch=0, snap=.8, tone=.75)]), P("Pan Hit", "perc", [S("bell", tune=650, decay=.8, chr=.75, spread=.4, pitch=0, snap=.85, tone=.65)]),
    P("Stick Click", "perc", stick()), P("Book Drop", "kick", [S("plate", tune=60, decay=.1, chr=.05, spread=.5, snap=.9, tone=.4, noise=.7, noiseMode=LOW, noiseDecay=.08)]), P("Coin Drop", "perc", [S("bell", tune=3100, decay=.5, chr=1, spread=.4, pitch=0, snap=.6, tone=.9, vary=1)]),
    P("Match Strike", "fx", [S(body=0, snap=.4, noise=1, noiseMode=HIGH, tone=.7, noiseRes=.2, noiseDecay=.25, attack=.04, vary=.8)]), P("Water Drop", "perc", [S(tune=1100, decay=.08, pitch=0, snap=0, chr=0, attack=.001)]),
    P("Chair Creak", "fx", [S("string", tune=180, decay=.4, chr=.2, spread=.05, pitch=2, pitchTime=.2, snap=.1, attack=.05)]), P("Box Hit", "kick", [S("plate", tune=110, decay=.18, chr=.15, spread=.25, pitch=1, snap=.6, tone=.35)]),
    P("Zipper", "hat", [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.8, noiseRes=.65, noiseDecay=.2, attack=.1, vary=1)]), P("Spoon Tap", "perc", [S("bar", tune=1500, decay=.5, chr=.95, spread=.3, pitch=0, snap=.8, tone=.8)]),
    P("Rubber Band", "perc", [S("string", tune=110, decay=.5, chr=.1, spread=.15, pitch=5, pitchTime=.08, snap=.2)]), P("Body Slap", "clap", [S("membrane", tune=180, decay=.06, chr=.2, spread=.5, snap=.7, noise=.6, noiseMode=BAND, tone=.5, noiseDecay=.04)]),
    P("Window Tap", "perc", [S("plate", tune=900, decay=.2, chr=.6, spread=.3, pitch=0, snap=.6, tone=.75)]),
    P("Rice Jar", "hat", eggShaker(.09, .6, noiseRes=.35)), P("Matchbox", "hat", eggShaker(.04, .66, attack=.005, snap=.3)), P("Pencil Tap", "perc", woodClack(1700, level=.8)[:1])]) # 1.0.9

# 1.0.8 (Eetu: the kit "bad": wants low end, lower metal, quieter, less chromatic): big low hits to carry a groove, the metal an octave
# or so down and inharmonic (plates and bars with wide spread, no clean bell notes in a scale), everything 3 dB under the other kits' percussion
percKit("Metal and Bells", dict(revSize=.75, revDecay=2.2, revTone=.4, comp=.25, compPunch=.5, glue=.3, tape=.15), [
    P("Anvil", "perc", [S("plate", tune=520, decay=.9, chr=.9, spread=.55, pitch=0, snap=1, tone=.7, vary=.4)]), P("Great Bell", "perc", [S("bell", tune=98, decay=7, chr=.98, spread=.42, pitch=0, snap=.6, tone=.55, vary=.3)], reverb=.3),
    P("Iron Bell", "perc", [S("plate", tune=330, decay=2.2, chr=.95, spread=.5, pitch=0, snap=.6, tone=.6, vary=.4)]), P("Cowbell Lo", "perc", cowbellReal(330, tone=.7, vary=.4)), P("Cowbell", "perc", cowbellReal(459, tone=.8, vary=.4)),
    P("Low Boom", "kick", [S("membrane", tune=40, decay=1.4, pitch=4, pitchTime=.06, chr=.2, spread=.2, snap=.45, tone=.3, noise=.2, noiseMode=LOW, noiseDecay=.4), S(tune=36, decay=.9, pitch=10, pitchTime=.04, snap=.1, chr=0, level=.7)], reverb=.2),
    P("Metal Thud", "kick", [S("plate", tune=82, decay=.5, chr=.7, spread=.5, pitch=2, pitchTime=.05, snap=.8, tone=.45, drive=.3), S(tune=55, decay=.3, pitch=8, pitchTime=.03, snap=.2, chr=0, level=.6)]),
    P("Gong", "cym", [S("plate", tune=55, decay=7, pitch=1, pitchTime=.5, chr=.97, spread=.3, snap=.4, tone=.45)], reverb=.3), P("Singing Bowl", "perc", [S("bell", tune=196, decay=8, chr=1, spread=.12, pitch=0, snap=0, tone=.3, attack=.04)], reverb=.3),
    P("Pipe Hit", "perc", [S("bar", tune=165, decay=1.4, chr=.9, spread=.5, pitch=0, snap=.85, tone=.6, vary=.5, velTone=.6)]), P("Oil Drum", "perc", [S("plate", tune=110, decay=1.1, chr=.85, spread=.6, pitch=1, pitchTime=.08, snap=.8, tone=.55, drive=.2, vary=.5, velTone=.6)]),
    P("Triangle", "perc", triangle(3)), P("Triangle Muted", "hat", triangle(.12)), P("Wind Chimes", "perc", [S("bar", tune=2400, decay=2.5, chr=.98, spread=.1, pitch=0, snap=.15, noise=.2, noiseMode=HIGH, tone=.95, noiseDecay=1.2, attack=.1, vary=1)], reverb=.3),
    P("Spring Hit", "fx", [S("string", tune=70, decay=1.4, chr=.9, spread=.05, pitch=12, pitchTime=.15, snap=.6, tone=.7)], reverb=.3), P("Brake Drum", "perc", [S("plate", tune=380, decay=.5, chr=.85, spread=.5, pitch=0, snap=.95, tone=.7, vary=.4)]),
    P("Sheet Metal", "cym", [S("plate", tune=95, decay=2.8, chr=.95, spread=.6, pitch=.5, pitchTime=.3, snap=.6, tone=.5, noise=.3, noiseMode=LOW, noiseDecay=1)]), P("Rail Hit", "perc", [S("bar", tune=520, decay=1.1, chr=.9, spread=.55, pitch=0, snap=.8, tone=.65, vary=.5)]),
    P("Tank Hit", "perc", [S("plate", tune=140, decay=2, chr=.92, spread=.65, pitch=1, pitchTime=.1, snap=.9, tone=.5, drive=.3), S(tune=48, decay=.5, pitch=6, pitchTime=.04, snap=.1, chr=0, level=.5)], reverb=.3),
    P("Tubular Bell", "perc", [S("bell", tune=196, decay=5, chr=.97, spread=.36, pitch=0, snap=.4, tone=.6)]),
    P("Sleigh Bells", "hat", [S("metal", tune=1500, decay=.35, pitch=0, tone=.95, chr=.8, spread=1, snap=.2, noise=.5, noiseMode=HIGH, noiseDecay=.3, attack=.02, vary=1)]),
    P("Chain Drop", "perc", [S("metal", tune=420, decay=.5, pitch=0, tone=.6, chr=.9, spread=1, snap=.6, noise=.6, noiseMode=LOW, noiseDecay=.35, vary=1)]),
    P("Dark Bell", "perc", [S("bell", tune=147, decay=5, chr=.97, spread=.45, pitch=0, snap=.3, tone=.4, vary=.3)], reverb=.3), P("Chain Rattle", "hat", [S("metal", tune=700, decay=.25, pitch=0, tone=.75, chr=.9, spread=1, snap=.4, noise=.5, noiseMode=HIGH, noiseDecay=.2, attack=.01, vary=1)])])

percKit("Synthetic", dict(revSize=.55, revDecay=1.5, dlyTime=3, dlyFeed=.45, comp=.25, glue=.25, tape=.15), [
    P("Zap Lo", "fx", zap(120)), P("Zap Mid", "fx", zap(300)), P("Zap Hi", "fx", zap(800, decay=.15)), P("Laser", "fx", zap(1500, decay=.3, pitch=36, pitchTime=.1), delay=.35),
    P("Blip", "perc", blip(900), eqHigh=-3), P("Blip Lo", "perc", blip(440)), P("FM Bell", "perc", [S("fm", tune=880, decay=1.5, chr=.35, spread=.62, pitch=0, snap=.2)], reverb=.3), P("FM Tom", "tom", [S("fm", tune=110, decay=.4, chr=.4, spread=.25, pitch=18, pitchTime=.06, snap=.3)], pan=-.2),
    P("Ring Metal", "perc", [S("metal", tune=500, decay=.4, pitch=0, tone=.5, chr=.95, spread=.2, snap=.3)]), P("Square Perc", "perc", [S("pair", tune=400, spread=.33, decay=.18, chr=0, tone=.48, pitch=4, snap=.3)]),
    P("Sub Drop", "kick", subDrop(40)), P("Boom", "kick", kick808(42, 2, pitch=30, pitchTime=.08, drive=.4)), P("Noise Riser", "fx", noiseSweep(2, 1.9)), P("Noise Burst", "clap", [S(body=0, snap=.5, noise=1, noiseMode=BAND, tone=.52, noiseRes=.35, noiseDecay=.13)]),
    P("Click", "hat", [S(body=0, snap=1, tone=.7, noise=0)]), P("Glitch", "perc", [S("fm", tune=1400, decay=.06, chr=.9, spread=.9, pitch=12, pitchTime=.01, snap=.4)], grit=1, gritAmt=.5, eqHigh=-4),
    P("Pluck Perc", "perc", [S("string", tune=440, decay=.3, chr=.5, spread=.3, pitch=0, snap=.4)], delay=.3), P("Resonant Ping", "perc", [S("tube", tune=900, decay=.3, chr=.9, spread=.1, attack=0, snap=.5, pitch=0)]),
    P("Bit Crush Snare", "snare", snare909(200), grit=1, gritAmt=.7), P("Fold Kick", "kick", kick909(55, .4), grit=2, gritAmt=.5), P("Synth Shaker", "hat", [S(body=0, snap=.1, noise=1, noiseMode=BAND, tone=.62, noiseRes=.3, noiseDecay=.05, attack=.004, vary=.5)], choke=HATS), # 1.0.9 (Eetu: shakers, not hats)
    P("Synth Cabasa", "hat", [S(body=0, snap=.1, noise=1, noiseMode=BAND, tone=.69, noiseRes=.5, noiseDecay=.2, attack=.03, vary=.5)], choke=HATS), P("Wobble Hit", "fx", [S("fm", tune=70, decay=.8, chr=.8, spread=.03, pitch=12, pitchTime=.2, snap=.2, drive=.5)]),
    P("Downlifter", "fx", [S(tune=900, decay=2, pitch=40, pitchTime=.7, snap=0, chr=.3)], reverb=.4)])

# ---------------------------------------------------------------- acoustic kits (1.0.1)
# Eetu: three acoustic-style drum kits with their own grooves. Added after the percussion kits so that no kit or
# groove number moves; the kit menu still lists them with the drum kits.
def brush(decay=.16, attack=.004, **k): # 1.0.1 to 1.0.9: a brush on the snare as a soft head under band noise (kept for the record)
    return [S("membrane", tune=220, decay=.1, chr=.4, snap=.15, body=.45, noise=.9, noiseMode=BAND, tone=.48, noiseDecay=decay, attack=attack, noiseRes=.05, vary=.5).o(k)]
# 1.0.10 (Eetu: the brushes are not authentic and way too loud; research real playing, more brush strokes to play like a jazz drummer).
# A wire brush on a coated snare head is mostly friction: the bristles catch on the coating in a fine crackle that is brighter while
# the stroke is fast (the engine's Brush noise). A tap lands the tips over a few milliseconds, so it has no stick crack, only a soft
# push of the head and a breath of the snare wires; a slap lays the whole brush flat. Sweeps, stirs and zips are the left hand's
# strokes, played as long as the note is held (a groove's sweeps run until the next one). Brushes are played far softer than sticks.
BRUSH = "brush"
def friction(decay=.07, attack=.004, tone=.62, grit=.35, level=1, hold=.01, **k): # 1.0.10's brush noise (kept for kits saved with it)
    return S(body=0, snap=0, noise=1, noiseMode=BRUSH, tone=tone, noiseRes=grit, noiseDecay=decay, decay=hold, attack=attack, spread=0, level=level, vary=.6, velTone=.6).o(k)
# 1.0.11 (Eetu's brief: a sweep, a tap and a slap are three different sounds). A sweep is the Sweep noise (engine/Voice.h): it swells over
# attack (80-150 ms), its band rises from 1.5 to about 4 kHz at the fastest point of the stroke and falls back, the head and the snare
# wires under it, and it lifts off over release (150-300 ms) when the note ends. hold: how long a tap on the pad keeps it moving.
SWEEP = "sweep"
def sweep(release=.22, attack=.11, hold=.12, tone=.6, grit=.3, level=1, **k):
    return S(body=0, snap=0, noise=1, noiseMode=SWEEP, attack=attack, decay=max(hold, .01), noiseDecay=release, tone=tone, noiseRes=grit, spread=0, level=level, vary=.5, velTone=.5, velLevel=.8).o(k)
# A tap: the tips of the wires on the head. 2-5 ms to its peak, gone in 80-120 ms: the head's thud near 180 Hz, the tick of the
# wires at 2-3 kHz, a short breath of the bristles and the snare wires (the Sweep noise, short).
def brushTap(tune=180, decay=.11, **k): return [S("tom", tune=tune, decay=decay, pitch=1.2, pitchTime=.02, chr=.25, spread=.3, snap=.45, tone=.5, body=.18, noise=1, noiseMode=SWEEP, attack=.003, noiseDecay=.1, noiseRes=.25, vary=.4, velTone=.6).o(k)]
def brushAccent(**k): return brushTap(decay=.13, snap=.6, body=.25, noiseDecay=.12, tone=.55, **k)                       # a firmer tap
# A slap: the brush laid flat on the head, a "pah": a burst of noise at 300-600 Hz over the head's thump near 150 Hz. No wires.
def brushSlap(**k): return [S("tom", tune=150, decay=.15, pitch=2, pitchTime=.02, chr=.3, spread=.6, snap=.3, tone=.3, body=.28, vary=.4, velTone=.6).o(k), S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.24, noiseRes=.3, noiseDecay=.1, attack=.001, level=2, vary=.4, velTone=.6)]
def brushFlick(**k): return [sweep(.06, .016, 0, tone=.75, grit=.5)]                                                           # flicked off the head
def brushSwish(release=.22, attack=.1, hold=.15, **k): return [sweep(release, attack, hold, **k)]                               # a sweep across the head
def brushStir(**k): return [sweep(.3, .2, 2.4, spread=.2, grit=.25, **k)]                                                       # circles round the head, slow
def brushZip(**k): return [sweep(.05, .075, 0, tone=.7, grit=.5)]                                                              # a fast pull that stops dead
def brushRoll(**k): return [sweep(.25, .03, .9, spread=.85, grit=.4), S("tom", tune=180, decay=.06, pitch=0, chr=.2, snap=.05, tone=.3, body=.25, vary=.4)] # a fanned roll, the wrist shaking
def brushRim(**k): return [S("bar", tune=1250, decay=.04, chr=.45, spread=.3, pitch=0, snap=.35, tone=.5, vary=.4).o(k), sweep(.04, .003, 0, tone=.7, grit=.4, level=.6)] # the brush across the rim
def brushTom(tune=150, decay=None, **k): return tom(tune, decay, snap=.08, tone=.3, chr=.4, noise=.5, noiseMode=SWEEP, attack=.003, noiseDecay=.08, noiseRes=.3, **k) # a tom with brushes: the boom and a breath
def brushHat(**k): return hatAcoustic(.05, tone=.6, snap=.05) + [sweep(.05, .004, 0, tone=.76, grit=.4, level=.7)]
def brushRide(**k): return ride("Dark 21 ride", snap=.12, spread=.88, velTone=.6) + [sweep(.05, .004, 0, tone=.74, grit=.35, level=.45)]
def brushRideSwish(**k): return ride("Dark 21 ride", snap=0, chr=.8, attack=.5, spread=.88, velTone=.6, level=.8) + [sweep(.3, .08, .2, tone=.8)] # the brush swept on the ride
def brushCrash(**k): return cym("Dark 20", st=2, snap=.1, body=.4, level=.8, **LIVE) + [sweep(.08, .006, 0, tone=.7, grit=.35, level=.6)]
def vibraslap(**k): return [S("metal", tune=1900, decay=.9, pitch=0, tone=.6, chr=.6, spread=.9, snap=.3, noise=.5, noiseMode=BAND, noiseRes=.5, noiseDecay=.8, vary=1).o(k)]

# 21 GM Acoustic: a plain studio kit, and bank B carries on with the General MIDI drum map (Chinese cymbal to agogo)
drumKit("GM Acoustic", dict(comp=.25, compPunch=.5, glue=.25, tape=.1, revSize=.45, revDecay=1.2, revTone=.55),
        kickAcoustic(57, .34), snareAcoustic(195, .22, .26), clap(.55, .3), snareAcoustic(222, .18, .22, chr=.5),
        nine("GM Acoustic"), hatAcoustic(.065), hatAcoustic(.03), hatAcoustic(.42), crash("16 inch", spread=.88, velTone=1), ride("20 inch ride", **LIVE), stickDull(),
        [P("Chinese Cymbal", "cym", cym("China thin", **LIVE)), P("Ride Bell", "cym", rideBell("20 inch ride", 1700, 1.6, 1.2, 1.25, **LIVE)), P("Tambourine", "hat", tamb(.22)), P("Splash", "cym", cym("Splash 11", **LIVE)),
         P("Cowbell", "perc", cowbellReal(800)), P("Crash 2", "cym", cym("17 inch thin", **LIVE)), P("Vibraslap", "perc", vibraslap()), P("Ride 2", "cym", ride("22 inch ride", st=-1, mul=.9, tone=.55, **LIVE)),
         P("Hi Bongo", "perc", [hand(480, .24, .6, .56, 1, .35, .42)]), P("Low Bongo", "perc", [hand(340, .32, .5, .45, 1.2, .28, .4)]), P("Mute Hi Conga", "perc", [hand(290, .1, .45, .36, 2, .3, .1)], choke=2), P("Open Hi Conga", "perc", openHand(282, .42), choke=2),
         P("Low Conga", "perc", openHand(205, .48)), P("Hi Timbale", "perc", timbale(560)), P("Low Timbale", "perc", timbale(400)), P("High Agogo", "perc", agogo(1000))])

# 22 Jazz: a small bop kit tuned high, a singing snare, brushes, and the ride carrying the time
JT9 = nine("Jazz"); LOW3["Jazz"] = JT9[:3]; JT = JT9[3:] # 1.0.12: nine toms (1.0.11: six, A D E F# G A)
J = lambda n, i: P(n, "tom", JT[i][0], **JT[i][1])
kit("Jazz", 0, dict(comp=.1, compPunch=.4, glue=.2, tape=.15, revSize=.5, revDecay=1.3, revTone=.5), [
    P("Kick", "kick", kickAcoustic(66, .4, snap=.4, tone=.4)), P("Cross Stick", "perc", stickDull() + [S(body=0, snap=.3, noise=.7, noiseMode=HIGH, tone=.6, noiseDecay=.055, noiseRes=.05, level=.3, vary=.4)]), P("Snare", "snare", snareAcoustic(235, .3, .2, chr=.85)),
    P("Brush Slap", "snare", brushSlap()), P("Brush Swish", "snare", brushSwish()), J("Low Tom 2", 0),
    P("Closed Hat", "hat", hatAcoustic(.06, tone=.72), choke=HATS), J("Low Tom", 1), P("Foot Hat", "hat", hatAcoustic(.03, tone=.65), choke=HATS), J("Mid Tom 2", 2),
    P("Open Hat", "ohat", hatAcoustic(.35, tone=.72), choke=HATS), J("Mid Tom", 3), J("Hi Tom 2", 4), P("Crash", "cym", crash("Dark 19", spread=.88, velTone=1)), J("Hi Tom", 5),
    P("Ride", "cym", ride("Dark 21 ride", **LIVE))], [
    P("Ride Sizzle", "cym", ride("Dark 21 ride", mul=1.1, **LIVE) + ride("20 inch ride", mul=1.6, snap=0, tone=.62, noise=.9, level=.35, **LIVE)), P("Ride Bell", "cym", rideBell("Dark 21 ride", 1350, 2, 1.1, 1.26, **LIVE)), P("Brush Tap", "snare", brushTap()), P("Brush Swirl", "snare", brushStir()),
    P("Snare Ghost", "snare", snareAcoustic(235, .2, .15, snap=.2), level=-10), P("Rim Shot", "perc", rim(1250, decay=.09)), P("Splash", "cym", cym("Splash 8 thin", **LIVE)), P("Crash Dark", "cym", cym("Dark 20", spread=.88, velTone=1)),
    P("Kick Feather", "kick", kickAcoustic(66, .3, snap=.2, tone=.3), level=-8), P("Mallet Tom", "tom", tom(98, .8, snap=.1, tone=.3, spread=.3)), P("Hat Half Open", "ohat", hatAcoustic(.16, tone=.7), choke=HATS),
    P("Finger Snap", "clap", snap(tone=.6)), P("Shaker", "hat", shakerAir(.08, tone=.87), eqMid=-4, eqMidHz=3500), P("Cowbell", "perc", cowbellReal(740, tone=.7)), None, None,
    # 1.0.10: bank C, the brushes: every stroke a jazz drummer plays with them, from the bottom row up
    P("Brush Tap", "snare", brushTap()), P("Brush Accent", "snare", brushAccent()), P("Brush Slap", "snare", brushSlap()), P("Brush Flick", "snare", brushFlick()),
    P("Swish Short", "snare", brushSwish()), P("Swish Long", "snare", brushSwish(.3, .15, .45)), P("Brush Stir", "snare", brushStir()), P("Brush Zip", "snare", brushZip()),
    P("Brush Roll", "snare", brushRoll()), P("Brush Rim", "perc", brushRim()), P("Brush Hi Tom", "tom", brushTom(165)), P("Brush Floor Tom", "tom", brushTom(110)),
    P("Brush Hat", "hat", brushHat(), choke=HATS), P("Brush Ride", "ride", brushRide()), P("Ride Swish", "ride", brushRideSwish()), P("Brush Crash", "cym", brushCrash())])

# 1.0.7 (Eetu): Crash 2 and China higher with more air; Jazz cross stick atonal and snare-like
# 23 Metal: a tight clicky kick for double bass, a cracking snare, big toms, chinas and stacks
# 1.0.13 (long run, Stage 2, every kit its own): the kick and the hats measured as GM Acoustic's. A tighter kick (decay .2, was .24)
# for fast double bass; heavy hats, brighter and higher with more chick from the stick, shorter, played hard
drumKit("Metal", dict(comp=.45, compPunch=.7, glue=.35, tape=.2, revSize=.45, revDecay=1.2, revTone=.5),
        kickMetal(60),
        snareAcoustic(205, .24, .22, snap=.9, drive=.25), clap(.55, .3), snareAcoustic(228, .2, .2, snap=.95, chr=.6),
        nine("Metal"), hatAcoustic(.04, tone=.95, tune=4100, snap=.45), hatAcoustic(.025, tone=.95, tune=4100, snap=.4), hatAcoustic(.34, tone=.9, tune=4100), crash("Bright 18", spread=.88, velTone=.85), ride("Bright ride", **LIVE), stick(),
        [P("Kick 2", "kick", kickMetal(59, .17, .92, .62, .3)),
         P("Kick Tight", "kick", kickPunch(60, .18, snap=.9)), P("China", "cym", cym("China loud", **LIVE)), P("Crash 2", "cym", cym("Bright 19", **LIVE)), P("Splash", "cym", cym("Splash 8", **LIVE)),
         P("Stack", "cym", cym("Stack", **LIVE)), P("Crash Choked", "cym", cym("Choked 18", **LIVE)), P("Ride Bell", "cym", rideBell("Bright ride", 1800, 1.5, 1.2, 1.22, **LIVE)), P("Snare Ghost", "snare", snareAcoustic(205, .15, .15, snap=.2), level=-10),
         P("Snare Crack", "snare", snareAcoustic(215, .22, .2, snap=1, drive=.45)), P("Floor Tom", "tom", tom(61.7, .95, snap=.75, tone=.6)), P("Floor Tom Lo", "tom", tom(55, 1, snap=.75, tone=.6)),
         P("Hat Half Open", "ohat", hatAcoustic(.14, tone=.9, tune=4100), choke=HATS), P("Cowbell", "perc", cowbellReal(760)), P("Tambourine", "hat", tamb(.2))])

# 24 Tech DnB (1.1.0; Eetu: "a synth DnB kit "Tech DnB", with synth toms and a more synthetic sound, it should still be able to play all DnB grooves"):
# the DnB kit's pads in the same places with the same parts, so its grooves are DnB's (kGroovesOf in Kit.h), and every sound a machine's: a kick that
# is one hard sweep into a short sub on G, a short dry snare as tech house has it, hats and shakers of filtered noise, clicks for wood and skin.
def kickTech(tune=49, decay=.24, **k):
    return [S(tune=tune, decay=decay, pitch=30, pitchTime=.022, snap=.5, drive=.4, chr=.12, vary=.06).o(k), S(tune=tune * 2, decay=.05, pitch=36, pitchTime=.009, snap=.7, drive=.5, chr=.3, level=.4, vary=.1),
            S(body=0, snap=.8, noise=1, noiseMode=HIGH, tone=.6, noiseDecay=.006, level=.35, vary=.2)]
def snareTech(tune=228, size=1, bright=0): # Eetu: "a more tech house like snare"; of three, "the driest": two small oscillators, noise that stops at once, next to no bass
    wires = lambda level, tone, decay, res: S(body=0, snap=.4, noise=1, noiseMode=BAND, tone=tone + bright, noiseDecay=decay * size, noiseRes=res, level=level, vary=.2)
    return [S(tune=tune, decay=.08 * size, pitch=9, pitchTime=.01, snap=.55, chr=.25, drive=.3, level=.55, vary=.12), S(tune=tune * 1.5, decay=.05 * size, pitch=6, pitchTime=.008, snap=.4, chr=.1, level=.3, vary=.12),
            wires(1.3, .74, .13, .05), wires(.9, .56, .045, .15)]
def hatTech(decay=.05, tune=520, tone=.95, **k): # metal under a cut of the highest noise
    return [S("metal", tune=tune * 1.35, decay=decay, pitch=0, tone=tone - .2, chr=.35, spread=.7, snap=.2, noise=.4, noiseMode=HIGH, noiseDecay=decay * .8, vary=.3).o(k), S(body=0, snap=0, tone=1, noise=1, noiseMode=HIGH, noiseDecay=decay * 1.3, level=.32, vary=.4)]
def shakerTech(decay=.05, **k): return [S(body=0, snap=0, noise=1, noiseMode=BAND, tone=.94, noiseRes=.3, noiseDecay=decay, attack=.014, velTone=.25, velLevel=1, vary=.5).o(k)]
drumKit("Tech DnB", dict(comp=.4, compPunch=.75, glue=.35, tape=.2, revSize=.35, revDecay=1, revTone=.55),
        kickTech(decay=.3, pitchTime=.026, decayCurve=.12) + [S(tune=73.4, decay=.12, pitch=12, pitchTime=.02, snap=0, chr=0, drive=.2, level=.5, vary=.06)], # Eetu, 2026-12-26: "the kick could maybe use a bit of oompth": it holds a little longer, over a short thump in the chest
        snareTech(), clap(.56, .2), snareTech(262, .6, .05),
        nine("Tech DnB"), hatTech(), hatTech(.024), hatTech(.24, tone=.92), crash("Machine", st=7, mul=.6), ride("High ride", st=1, mul=.32), stickTick(2100),
        [P("Snare Ghost", "snare", snareTech(215, .45, -.08), level=-8), P("Snare Rim", "snare", snareTech(300, .5, .06)),
         P("Kick Sub", "kick", kick808(43.65, .7, pitch=12, chr=.12, drive=.25)), P("Kick Knock", "kick", kickTech(61, .14, pitch=38, pitchTime=.014, drive=.6)), P("Shaker", "hat", shakerTech()),
         P("Ride Bell", "cym", rideBell("High ride", 2500, .5, mul=.3, step=1.21)), P("Hat Tick", "hat", hatTech(.016, 600), choke=HATS), P("Snare Verb", "snare", snareTech(210, 1.7), reverb=.6),
         P("Tambourine", "hat", tambMachine(.12)), P("Synth Bongo", "perc", pluckAtonal(400, .07)), P("Zap", "fx", zap(340, decay=.11, drive=.3)), P("Reese Hit", "fx", [S("fm", tune=49, decay=.6, pitch=12, pitchTime=.2, chr=.7, spread=.0, drive=.6, snap=.2)]),
         P("Crash Short", "cym", cym("Short chip", st=2)), P("Clap Layer", "clap", clap(.72, .2, drive=.3)), P("Sub Drop", "kick", subDrop(41, drive=.25)), P("Noise Riser", "fx", noiseSweep(2, 2, noiseRes=.5))])

# 25 Cinematic Acoustic (1.1.0; Eetu's prompt "Add cinematic hits to NiilBongo" and the approved plan). A cinematic kit is written another way: a pad is one hit of
# tools/hits.py as that was made, sixteen families of four, one family a row: four sizes from the largest to the smallest, or a tonal family's root, fifth,
# octave and twelfth. gain: dB that bring the families into the balance Eetu heard and approved. The kit opens in its own hall (Hall.h) at Huge, which has Big's place.
import hits
HIT_AT = {}
for fam in hits.FAMILIES:
    for i in range(len(fam[4])): HIT_AT[(fam[0], i)] = (len(HIT_AT), fam[2], i)
def hitFamily(short, family, gains, role="hit", names=("Sub", "Low", "Mid", "High"), pan=(0, 0, 0, 0), **fx):
    pads = []; one = role == "tone" and names[0] == "Sub" # four notes of one hit; a tone with names of its own is four hits
    for i, name in enumerate(("Root", "Fifth", "Octave", "Twelfth") if one else names):
        at, body, col = HIT_AT[(family, 0 if one else i)]; of = lambda n: body[n][col] if isinstance(body[n], tuple) else body[n]
        semis = (0, 7, 12, 19)[i] if one else 0; title = short + " " + name; assert len(title) <= 23, title
        layer = dict(model="hit", pitch=at, tune=of("hz") * 2 ** (semis / 12), decay=of("wallT"), tone=.5, snap=.5, body=.5, noise=.5, drive=.5, chr=.5, spread=.5, noiseRes=.5, velLevel=1, velTone=.5)
        pads.append((title, role, [layer], dict(fx, level=gains[i] if isinstance(gains, tuple) else gains, pan=pan[i])))
    return pads
# Reverb size, decay, tone and every pad's send, in Room, Mix and Huge; then comp, glue and tape
CINEMA = {name: (((.3, 1.7, .5, .3), (.5, 3.2, .47, .32), (.75, 5.5, .45, .42)), (0, 0, 0)) for name in ("Cinematic Acoustic", "Cinematic Synthetic", "Cinematic Fantasy")}
KITS.append(("Cinematic Acoustic", 3, {}, sum([
    hitFamily("Taiko Ensemble", "Taiko Ensemble", (-1.5, -1.7, -1.4, -2.4)), hitFamily("Solo Giant Drum", "Solo Giant Drum", (-1, -1.5, -2.3, -2.4)),
    hitFamily("Concert Bass Drum", "Concert Bass Drum", (-1.5, -4.3, -2.4, -1.4)), hitFamily("Low Tom Ensemble", "Low Tom Ensemble", (.1, -.4, .3, .3)),
    hitFamily("Timpani", "Timpani", -3.8, "tone"), hitFamily("Frame Drums", "Frame Drum Ensemble", (-5, -6.5, -5.3, -5.3)), hitFamily("Stick Clacks", "Stick and Rim Clacks", (-5.6, -5.7, -5.3, -7.3)), hitFamily("Wood Slam", "Log and Wood Slam", (.1, -1.8, -2.5, -1.4)),
    hitFamily("Tam-Tam", "Tam-Tam", (-4.3, -4.7, -4.9, -5.2), "cym"), hitFamily("Struck Steel", "Anvil and Struck Steel", (-4.2, -4.3, -3.6, -5.5)),
    hitFamily("Cymbal", "Cymbal Crash and Swell", (-9, -10.5, -10.1, -11.6), "cym", ("Crash Low", "Crash High", "Swell Long", "Swell Short")), hitFamily("Bowed Metal", "Bowed Metal", -12.1, "tone"),
    hitFamily("Low Piano Slam", "Low Piano String Slam", -3.8, "tone"), hitFamily("Snapped Strings", "Snapped String Ensemble", -4, "tone"), hitFamily("Tubular Bell", "Tubular Bell", -10.4, "tone"),
    hitFamily("Heavy Door", "Door and Container Slam", (-3.7, -4.3, -4.5, -3))], [])))
# 26 Cinematic Synthetic (1.2.0; the owner: "What I am looking for is more Cyberpunk and Scifi"): booms, braams, impacts and transitions out of machines.
# The last bank's sounds last a number of the song's beats: a riser, a fly-by and a reverse suck lead to a hit, a downlifter falls away from one.
BEATS = ("1 Beat", "2 Beats", "1 Bar", "2 Bars")
KITS.append(("Cinematic Synthetic", 3, {}, sum([
    hitFamily("Pulse Boom", "Pulse Boom", .1, "tone"), hitFamily("Power Down", "Power Down", (-.7, -3.5, -3.8, -2.4)), hitFamily("Crushed Boom", "Crushed Boom", (0, -1.6, -2.2, -2.8)), hitFamily("Reactor Rumble", "Reactor Rumble", (.1, -2.3, -3.2, -2.9)),
    hitFamily("Neon Brass", "Neon Brass", -4.4, "tone"), hitFamily("Android Braam", "Android Braam", -4.7, "tone"), hitFamily("Hologram Braam", "Hologram Braam", -2.6, "tone"), hitFamily("Glitch Braam", "Glitch Braam", -2.6, "tone"),
    hitFamily("Digital Slam", "Digital Slam", (1, -.4, .1, .4)), hitFamily("Glitch Burst", "Glitch Burst", (-1.3, -.6, -2.4, -5.3)), hitFamily("Electric Discharge", "Electric Discharge", (.1, -.5, 0, .3)), hitFamily("Imploding Hit", "Imploding Hit", (1, -.6, -1.6, -2.8)),
    hitFamily("Riser", "Riser", (1, 1, -1.5, -1.7), "tone", ("1 Bar", "2 Bars", "4 Bars", "8 Bars"), group=1), hitFamily("Downlifter", "Downlifter", (-1.3, -3.2, -4.2, -4.7), names=BEATS), hitFamily("Whoosh-By", "Whoosh-By", (-1.9, -4.5, -4.6, 1), names=BEATS),
    hitFamily("Reverse Suck", "Reverse Suck", (-.1, -3.1, 1, 1), names=BEATS)], [])))
# 27 Cinematic Fantasy (1.3.0; the owner: "I want some iconic hits", out of old tales): halls, forges, beasts, fire, ice, a horn, an organ, voices.
# A Stormwall and Ten Heartbeats lead up to their blow for a number of the song's beats, as a riser does.
AHEAD = BEATS[::-1]
KITS.append(("Cinematic Fantasy", 3, {}, sum([
    hitFamily("Drums in the Deep", "Drums in the Deep", (1, -1, -1.1, -0.2)), hitFamily("Fire Demon", "Fire Demon", (-0.2, -2.8, -3.4, -3.5)), hitFamily("War Forge", "War Forge", (0.5, -1.8, -2.5, -0.8)), hitFamily("The Lure", "The Lure", (-3.4, -6.5, -7.3, -8.1)),
    hitFamily("Wraith Scream", "Wraith Scream", (-7, -8.3, -9.2, -10.3)), hitFamily("Dragon Wings", "Dragon Wings", (-2.3, -3.4, -3.3, -3.3)), hitFamily("Dragon Fire", "Dragon Fire", (-3.2, -4.4, -6.8, -7.1), names=("Hot Long", "Hot Short", "Cold Long", "Cold Short")), hitFamily("Ice Walker", "Ice Walker", -7.8, "tone"),
    hitFamily("Watch Horn", "Watch Horn", -5.8, "tone"), hitFamily("Fateful Organ", "Fateful Organ", -4.7, "tone"), hitFamily("Stormwall", "Stormwall", (1, 1, -0.7, -1.8), names=AHEAD), hitFamily("Crashing Light", "Crashing Light", -5.0, "tone"),
    hitFamily("Ten Heartbeats", "Ten Heartbeats", (0.2, -1.5, -5.6, -5.4), names=AHEAD), hitFamily("Stone Giant", "Stone Giant", (-0.9, -2.9, -4, -4)), hitFamily("Listeners' Drums", "Listeners' Drums", (1, 1, 1, 1), names=("Low", "Mid", "High", "Shell")), hitFamily("Deep Voices", "Deep Voices", -5.0, "tone")], [])))

# ---------------------------------------------------------------- writing
ROLE_TARGET = {"riser": -24, "ride": -24, "kick": -7, "snare": -9, "clap": -10, "tom": -10, "hat": -18.5, "ohat": -18, "cym": -19, "perc": -12, "fx": -13}

def num(v):
    s = ("%.4f" % v).rstrip("0").rstrip(".")
    return s if s not in ("-0", "") else "0"

def encode(fields, defaults, values):
    out = []
    for i, f in enumerate(fields):
        if f in values and (defaults[i] is None or abs(values[f] - defaults[i]) > 1e-6): out.append("%d=%s" % (i, num(values[f])))
    unknown = set(values) - set(fields)
    assert not unknown, unknown
    return " ".join(out)

# 1.0.1 (Eetu): risers and swells must not play in grooves, and any groove plays on any kit. So every kit keeps
# its effect pads in the last two slots (B15, B16), which grooves.py never uses; and risers and rides are quieter.
TRIM = {("Techno", "Metal Hit"): -3, ("Jazz", "Cowbell"): -3, ("Synthwave", "Cowbell"): -7.5, ("Electro", "Cowbell 808"): -8, ("Electro", "Clave"): -2, ("Electro", "Conga Hi"): -1.5, ("Electro", "Conga Lo"): -1.5, ("Electro", "Blip"): -2, ("Electro", "Robot Click"): -2, ("Electro", "Maracas"): -1.5, ("Breakbeat", "Kick"): 1.5, ("Breakbeat", "Closed Hat"): -3, ("Breakbeat", "Pedal Hat"): -3, ("Breakbeat", "Open Hat"): -2, ("Breakbeat", "Hat Half Open"): -2, ("Breakbeat", "Tambourine"): -3, ("Jazz", "Brush Swirl"): -7, ("Afro", "Dundun"): -4, ("Afro", "Kalimba"): -5, ("Middle Eastern", "Riq Jingles"): -5, ("Middle Eastern", "Darbuka Doum"): -3, ("Afro", "Dundun Bell"): -3, ("Indian", "Ghungroo"): -3, ("Middle Eastern", "Bell Tree"): -9, ("Indian", "Manjira"): -6, ("Indian", "Manjira Muted"): -4, ("Indian", "Mridangam Dhi"): -5, ("Orchestral", "Anvil"): -8, ("Orchestral", "Crotale"): -8, ("Orchestral", "Tam-tam"): -5, ("Orchestral", "Gong"): -5, ("Orchestral", "Tubular Bell"): -5, ("Orchestral", "Glockenspiel"): -5, ("Orchestral", "Sleigh Bells"): -3, ("Orchestral", "Xylophone"): -2, ("Synthetic", "FM Bell"): -7, ("House", "Cowbell"): -2.5, ("House", "Conga Hi"): -8, ("House", "Conga Lo"): -7, ("House", "Open Hat 2"): -4, ("House", "Conga Slap"): -3, ("House", "Bongo"): -4, ("House", "Tambourine"): -2} # 1.0.7 and 1.0.8 (Eetu: too loud): decibels on top of the role's level
# The places (1.0.13). A kit is seen from the drummer's seat: hats a little left, ride and floor toms right, kick, snare and clap in the middle;
# the machine kits narrower, as a programmed record is mixed; percussion around the kit, so nothing stacks on the hats or the snare.
# A percussion kit has one place for all the strokes of a drum, its low drums within .1 of the middle (surdo, dundun, doums, bayan, dhol, booms), and
# its shakers a little right, away from a drum kit's hats.
# Eetu then heard four songs "panned too much to the right": one busy shaker or tambourine far out carries most of a groove's top, so the whole
# groove leaned with it (by 6 dB at worst). So the closer to the middle, the more a sound carries: shakers and tambourines within .2-.25,
# lead drums within .15, only sounds that play now and then as far as .35, a crash that hits alone no further than .3. Every one of the
# 3,980 grooves was added up: tools/audit/balance.py; the percussion kits' places are the ones that keep each groove nearest the middle.
# Metal alone goes wider, as Eetu asked ("more panning and a wider distribution").
PAN = {"House": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Open Hat 2": -.2, "Shaker": .2, "Tambourine": .2, "Conga Hi": .25, "Conga Lo": .15,
                 "Conga Slap": .25, "Bongo": .3, "Cowbell": -.3, "Clave": -.3, "Ride": .2, "Ride Bell": .2},
       "Hip-Hop": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Hat Open 2": -.15, "Ride": .2, "Crash": -.15, "Crash Dusty": .2, "Shaker": .2,
                   "Tambourine": .2, "Conga": .25, "Bongo": .3, "Cowbell": -.3, "Woodblock": -.3, "Rim": -.15},
       "GM Acoustic": {"Closed Hat": -.2, "Pedal Hat": -.2, "Open Hat": -.2, "Crash": -.3, "Ride": .25, "Ride 2": .3, "Ride Bell": .25, "Crash 2": .3,
                       "Splash": -.35, "Chinese Cymbal": .35, "Tambourine": .25, "Cowbell": -.3, "Vibraslap": .35, "Hi Bongo": -.35, "Low Bongo": -.3,
                       "Mute Hi Conga": .3, "Open Hi Conga": .3, "Low Conga": .35, "Hi Timbale": .4, "Low Timbale": .35, "High Agogo": -.35},
       "Metal": {"Closed Hat": -.3, "Pedal Hat": -.3, "Open Hat": -.3, "Hat Half Open": -.3, "Crash": -.4, "Crash Choked": -.4, "Splash": -.5,
                 "Ride": .35, "Ride Bell": .35, "Crash 2": .45, "China": .55, "Stack": .3, "Floor Tom": .55, "Floor Tom Lo": .6, "Cowbell": -.35, "Tambourine": .3,
                 "Low Tom 5": .55, "Low Tom 4": .45, "Low Tom 3": .33, "Low Tom 2": .2, "Low Tom": .08, "Mid Tom 2": -.06, "Mid Tom": -.2, "Hi Tom 2": -.32, "Hi Tom": -.44,
                 "Kick 2": -.12}, # the left foot's drum beside the right one (Eetu on the double bass: "mixing/panning"); the main kick stays in the middle
       "Techno": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Hat Noise": -.15, "Shaker": .2, "Ride": .2, "Ride Dry": .2, "Crash": -.15,
                  "Crash Reverse": .15, "Metal Hit": -.25, "Industrial Clank": .25, "Blip": -.25, "Perc Low": .2, "Rim Delay": -.2},
       "Trance": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Open Hat 2": -.15, "Shaker": .2, "Tambourine": .2, "Ride": .2, "Ride Bell": .2,
                  "Crash": -.15, "Crash Long": .15, "Cowbell": -.3, "Perc Pluck": -.25, "Tom Hi": -.2},
       "Trap": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Hat Roll": -.15, "Hat Soft": -.15, "Open Hat Long": -.15, "Ride": .2, "Crash": -.15,
                "Reverse Crash": .15, "Shaker": .2, "Bell Perc": -.25, "Perc Pluck": .25, "Rim Click": -.2},
       "Electro": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Hat Open 2": -.15, "Ride": .2, "Ride Bell": .2, "Crash": -.15, "Cowbell 808": -.25,
                   "Clave": -.3, "Conga Hi": .25, "Conga Lo": .15, "Maracas": .2, "Blip": .2, "Robot Click": .25},
       "DnB": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Hat Tick": -.15, "Ride": .2, "Ride Bell": .2, "Crash": -.15, "Crash Short": .2,
               "Shaker": .2, "Tambourine": .2, "Bongo": .3},
       "Jungle": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Ride": .2, "Ride Ping": .2, "Crash": -.15, "Crash Trash": .2, "Shaker": .2,
                  "Tambourine": .2, "Bongo Hi": -.3, "Bongo Lo": -.2, "Timbale": .3, "Cowbell": -.3},
       "Breakbeat": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Hat Half Open": -.15, "Ride": .2, "Ride Bell": .2, "Crash": -.15, "Crash Splash": .2,
                     "Tambourine": .2, "Shaker": .2, "Cowbell": -.3, "Conga": .25, "Bongo": .3, "Woodblock": -.3},
       "Lo-fi Chill": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Ride": .15, "Ride Dark": .15, "Crash": -.15, "Shaker": .2, "Tambourine": .2,
                       "Kalimba": -.25, "Wood Knock": -.3, "Conga Soft": .25, "Bell Soft": .3},
       "Pop Rock": {"Closed Hat": -.2, "Pedal Hat": -.2, "Open Hat": -.2, "Hat Half Open": -.2, "Crash": -.25, "Ride": .25, "Ride Bell": .25, "Crash 2": .3,
                    "Splash": -.35, "China": .35, "Tambourine": .25, "Shaker": .25, "Cowbell": -.3, "Floor Tom": .4},
       "Jazz": {"Closed Hat": -.2, "Foot Hat": -.2, "Open Hat": -.2, "Hat Half Open": -.2, "Brush Hat": -.2, "Crash": -.25, "Crash Dark": .3, "Splash": -.35,
                "Ride": .15, "Ride Sizzle": .2, "Ride Bell": .15, "Brush Ride": .15, "Ride Swish": .15, "Brush Crash": -.25, "Shaker": .25, "Cowbell": -.3},
       "Synthwave": {"Closed Hat": -.15, "Pedal Hat": -.15, "Open Hat": -.15, "Ride": .2, "Ride Bell": .2, "Crash": -.15, "Crash Shimmer": .2, "Tambourine": .15,
                     "Shaker": .2, "Cowbell": -.25, "Clave": -.3, "Big Tom Lo": .3, "Big Tom Hi": -.15, "Syn Tom": -.25},
       "Latin": {"Conga Open": .15, "Conga Mute": .15, "Conga Slap": .15, "Conga Bass": .15, "Conga Heel": .15, "Conga Tips": .15, "Conga Backhand": .15, "Conga Fingers": .15, "Bongo Tap": -.2, "Quinto": .1, "Tumba": .3, "Bongo Macho": -.2, "Bongo Hembra": -.3,
                 "Timbale Hi": .3, "Timbale Lo": .3, "Paila": .3, "Cowbell Lo": -.3, "Cowbell Hi": -.3, "Clave": -.25, "Guiro": .15, "Guiro Long": .15,
                 "Maracas": .15, "Cabasa": -.2, "Egg Shaker": .15, "Caxixi": .15, "Agogo Hi": .2, "Agogo Lo": .15, "Tamborim": -.3, "Woodblock": -.25,
                 "Castanets": -.3, "Whistle": .1, "Cuica Hi": .25, "Cuica Mid": .25, "Cuica Lo": .25, "Cuica Deep": .25},
       "Afro": {"Djembe Bass": -.1, "Djembe Tone": -.1, "Djembe Slap": -.1, "Djembe Touch": -.1, "Djembe Backhand": -.1, "Ashiko Touch": -.15, "Udu Tap": -.15, "Dundun": 0, "Sangban": .3, "Kenkeni": -.25, "Dundun Bell": .25, "Talking Drum": .15,
                "Talking Drum Hi": .15, "Shekere": .15, "Seed Rattle": -.25, "Egg Shaker": .15, "Caxixi": .15, "Udu": -.15, "Udu Hi": -.15, "Balafon Lo": .25,
                "Balafon Hi": .3, "Kalimba": -.3, "Log Drum": -.1, "Log Drum Hi": -.1, "Agogo Hi": .3, "Agogo Lo": .3, "Woodblock": -.3, "Conga": .2,
                "Ashiko Bass": -.1, "Ashiko Tone": -.15, "Ashiko Slap": -.15, "Atumpan Lo": -.05, "Atumpan Hi": -.1, "Bata Open": .1, "Bata Slap": .1},
       "Middle Eastern": {"Darbuka Doum": -.05, "Darbuka Tek": -.05, "Darbuka Ka": -.05, "Darbuka Slap": -.05, "Darbuka Roll": -.05, "Darbuka Touch": -.05, "Bendir Finger": -.15, "Tombak Riz": -.05, "Daf Backhand": -.15, "Riq Jingles": .2, "Riq Doum": .2,
                          "Riq Tek": .2, "Daf": -.15, "Daf Tek": -.15, "Bendir": -.15, "Bendir Slap": -.15, "Tar Frame": .15, "Davul Boom": 0, "Davul Stick": 0,
                          "Zills": -.3, "Naqqara Hi": .3, "Naqqara Lo": .25, "Finger Snap": .3, "Sagat Muted": -.3, "Bell Tree": .3, "Egg Shaker": .2,
                          "Tombak Tom": -.05, "Tombak Bak": -.05, "Kasik": .1, "Caxixi": .2, "Cabasa": .2},
       "Indian": {"Tabla Na": -.15, "Tabla Tin": -.15, "Tabla Te": -.15, "Tabla Tun": -.15, "Tabla Ti": -.15, "Dholak Slap": .05, "Mridangam Ta": -.1, "Bayan Ge": .1, "Bayan Ge Bend": .1, "Bayan Ke": .1,
                  "Dholak Lo": .05, "Dholak Hi": .05, "Mridangam Tha": -.1, "Mridangam Dhi": -.1, "Mridangam Num": -.1, "Ghatam": .15, "Ghatam Hi": .15,
                  "Kanjira": -.05, "Kanjira Bend": -.05, "Manjira": .3, "Manjira Muted": .3, "Ghungroo": -.3, "Egg Shaker": .15, "Gourd Shaker": .15,
                  "Chimta": -.3, "Dhol Dagga": 0, "Dhol Tilli": 0, "Khol": .1, "Bell": .3, "Khartal": -.25, "Damru": -.25, "Pakhawaj Lo": -.05, "Pakhawaj Hi": -.05},
       "Orchestral": {"Bass Drum": .05, "Bass Drum Soft": .05, "Timpani Lo": -.15, "Timpani Hi": -.1, "Snare Drum": .05, "Snare Roll": .05, "Clash Cymbals": -.2,
                      "Suspended Cymbal": .2, "Tam-tam": .3, "Gong": .3, "Triangle": .3, "Glockenspiel": -.3, "Tubular Bell": -.3, "Xylophone": -.25,
                      "Marimba": -.25, "Woodblock": .15, "Castanets": -.2, "Castanets Flair": -.2, "Tambourine": .15, "Sleigh Bells": .2, "Anvil": .3,
                      "Whip": .2, "Ratchet": -.3, "Crotale": -.3, "Temple Block Hi": .3, "Temple Block Lo": .25, "Guiro": .25, "Bak": .25, "Maracas": .2},
       "Foley": {"Door Knock": -.1, "Glass Clink": .3, "Bottle Tap": -.3, "Bottle Blow": -.25, "Keys Jingle": .15, "Paper Rustle": .15, "Finger Snap": -.05,
                 "Pot Lid": .3, "Pan Hit": .3, "Stick Click": .15, "Coin Drop": .3, "Match Strike": -.3, "Water Drop": .3, "Chair Creak": -.3, "Zipper": -.3,
                 "Spoon Tap": -.1, "Rubber Band": .3, "Window Tap": -.3, "Rice Jar": -.15, "Matchbox": -.25, "Pencil Tap": -.3},
       "Metal and Bells": {"Anvil": -.25, "Iron Bell": .3, "Cowbell Lo": .3, "Cowbell": .3, "Gong": .25, "Singing Bowl": .3, "Pipe Hit": -.15, "Oil Drum": -.05,
                           "Triangle": -.1, "Triangle Muted": -.1, "Wind Chimes": -.3, "Spring Hit": -.3, "Brake Drum": .3, "Sheet Metal": -.3, "Rail Hit": .1,
                           "Tank Hit": -.1, "Tubular Bell": .3, "Sleigh Bells": .2, "Chain Drop": -.25, "Dark Bell": -.25, "Chain Rattle": .15},
       "Synthetic": {"Zap Mid": .3, "Zap Hi": -.25, "Laser": -.15, "Blip": .15, "Blip Lo": .3, "FM Bell": .3, "Ring Metal": -.1, "Square Perc": -.2,
                     "Click": -.3, "Glitch": .1, "Pluck Perc": -.3, "Resonant Ping": -.25, "Synth Shaker": .15, "Synth Cabasa": .2}}
# 1.0.10 (Eetu: the brushes way too loud): brushes are played far softer than sticks. A tap sits some 9 dB under the kit's
# stick snare, a slap 4 dB (loudest 10 ms). A sweep lasts, so an ear hears it far louder than its loudest moment says: the sweeps, stirs
# and the roll are set by the sound check's ear-weighted 200 ms instead, level with the taps (13-16 dB under the snare), so the hands'
# taps carry the time over a soft bed of sweeps, as on the records. The brushes on toms and cymbals sit a little under the sticks'.
BRUSH_TRIM = {"Brush Tap": -9, "Brush Accent": -6, "Brush Slap": -4, "Brush Flick": -10, "Brush Swish": -25.4, "Swish Short": -25.4, "Swish Long": -27.1, "Brush Swirl": -28.6,
              "Brush Stir": -28.6, "Brush Zip": -16.6, "Brush Roll": -23.9, "Brush Rim": -3, "Brush Hi Tom": -5, "Brush Floor Tom": -5, "Brush Hat": -4}
TRIM.update({("Jazz", n): d for n, d in BRUSH_TRIM.items()})
# Stage 2 (long-run A7): layered under a drum kit, the percussion kits filled 2-6 kHz, where a drum kit is thin and an ear is most
# sensitive (a pair added 2-3 dB there; tools/audit/layering.cpp). The pieces that fill it most come down, the shakers first
# (Eetu: percussion never pervasive, small percussion never too loud); the drums and the low strokes keep their level.
PERC_BAND = {("Latin", "Clave"): -5, ("Latin", "Maracas"): -4.5, ("Latin", "Egg Shaker"): -3, ("Latin", "Guiro"): -3, ("Afro", "Egg Shaker"): -2.5, ("Afro", "Caxixi"): -2.5,
             ("Middle Eastern", "Darbuka Tek"): -3, ("Middle Eastern", "Egg Shaker"): -3, ("Middle Eastern", "Caxixi"): -3, ("Middle Eastern", "Cabasa"): -3,
             ("Indian", "Egg Shaker"): -3.5, ("Orchestral", "Snare Drum"): -2.5, ("Foley", "Finger Snap"): -4.5, ("Foley", "Stick Click"): -3, ("Foley", "Paper Rustle"): -4,
             ("Foley", "Matchbox"): -3.5}
assert not set(PERC_BAND) & set(TRIM); TRIM.update(PERC_BAND)
# 1.0.13: the touches between a hand drum's strokes (the heel and the tips that keep a conga's time, a finger resting on the skin) sit under them
TRIM.update({("Latin", "Conga Heel"): -8, ("Latin", "Conga Tips"): -7, ("Latin", "Conga Mute"): -3, ("Latin", "Bongo Tap"): -7, ("Latin", "Conga Backhand"): -8, ("Latin", "Conga Fingers"): -5, ("Afro", "Djembe Touch"): -7, ("Afro", "Udu Tap"): -5, ("Afro", "Ashiko Touch"): -7, ("Afro", "Djembe Backhand"): -8,
             ("Middle Eastern", "Darbuka Touch"): -7, ("Middle Eastern", "Darbuka Roll"): -3, ("Middle Eastern", "Bendir Finger"): -5, ("Middle Eastern", "Tombak Riz"): -4, ("Middle Eastern", "Daf Backhand"): -6,
             ("Indian", "Tabla Ti"): -4, ("Indian", "Dholak Slap"): -1, ("Indian", "Mridangam Ta"): -3})
# 1.0.13 (Eetu on the machine-kit demo: the cowbell "too pronounced", "reduce the overall emphasis/prevalence"): Synthwave's and Electro's
# cowbells 3 dB further down (their lines also got accents that move, grooves.py); Techno's metal hit 3 dB down with its new sound
NAME_TRIM = [("Agogo", -6), ("Cuica", -6), ("^Triangle$", -7), ("Chimes", -8), ("Zill", -6)] # 1.0.7 (Eetu: way too loud), in every kit that has them
# 1.0.7: Eetu found one high ringing sound after another "way too loud" (triangle, chimes, zills, crotale, coin drop, glass clink,
# spoon tap): the loudness bench hears a thin high ring as quieter than an ear does. So every such sound without a trim of its own gets one.
# 1.0.14: a new cymbal is set by ear and not by its loudest 10 ms, which are the stick: as loud over its loudest 0.4 s (K-weighted, the third number
# level.cpp prints) as the cymbal it replaces was in 1.0.13, with every trim that one had. The sound check's cuts come on top.
CYM_LOUD = {"House": {"Crash": -15.8, "Ride": -23.6, "Ride Bell": -20.8},
            "Techno": {"Crash": -16.2, "Ride": -23.4, "Ride Dry": -25.1, "Crash Reverse": -13.6},
            "Trance": {"Crash": -14.8, "Ride": -22.5, "Crash Long": -14.1, "Ride Bell": -19.9},
            "DnB": {"Crash": -17, "Ride": -23.6, "Ride Bell": -25.5, "Crash Short": -17.4},
            "Jungle": {"Crash": -15.8, "Ride": -22.8, "Ride Ping": -22.9, "Crash Trash": -13.8},
            "Hip-Hop": {"Crash": -17.1, "Ride": -23.6, "Crash Dusty": -16.7},
            "Trap": {"Crash": -15.5, "Ride": -23.6, "Reverse Crash": -14},
            "Synthwave": {"Crash": -15.3, "Ride": -27.6, "Crash Shimmer": -14.4, "Ride Bell": -19.5},
            "Electro": {"Crash": -15.9, "Ride": -23.4, "Ride Bell": -20.1},
            "Breakbeat": {"Crash": -20.9, "Ride": -28.2, "Ride Bell": -27.7, "Crash Splash": -21.1},
            "Lo-fi Chill": {"Crash": -16.7, "Ride": -22.9, "Ride Dark": -23.9},
            "Pop Rock": {"Crash": -15.7, "Ride": -22.8, "Crash 2": -14.8, "China": -16.3, "Splash": -17.3, "Ride Bell": -21.7},
            "Orchestral": {"Clash Cymbals": -22.1, "Suspended Cymbal": -24.4},
            "GM Acoustic": {"Crash": -16.6, "Ride": -23, "Chinese Cymbal": -21.9, "Ride Bell": -21, "Splash": -17.5, "Crash 2": -16.1, "Ride 2": -22.5},
            "Jazz": {"Crash": -15.5, "Ride": -20.4, "Ride Sizzle": -22.2, "Ride Bell": -18.3, "Splash": -17.7, "Crash Dark": -15, "Brush Ride": -24.1, "Ride Swish": -30.9, "Brush Crash": -20.5},
            "Metal": {"Crash": -16, "Ride": -23, "China": -15.9, "Crash 2": -15.4, "Splash": -17.7, "Stack": -18.9, "Crash Choked": -19.9, "Ride Bell": -23.4}}
# 1.0.13: the hand drums' new sound rings where the old one clicked, so at the same peak it was up to 9 dB louder as an ear hears a whole
# stroke (K-weighted). Eetu: percussion never more present. So each pad is as loud as it was before (a palm's low note 1.5 dB over that).
HANDLEVEL = {"DnB": {"Bongo": -1}, "Jungle": {"Bongo Hi": -1.5, "Bongo Lo": -2}, "Hip-Hop": {"Conga": 1.5, "Bongo": -1}, "Breakbeat": {"Conga": 1.5, "Bongo": -1}, "Lo-fi Chill": {"Conga Soft": 2},
             "Latin": {"Conga Open": 1, "Conga Mute": 1, "Conga Slap": -1, "Quinto": 2.5, "Bongo Macho": -4.5, "Bongo Hembra": -.5, "Conga Bass": -1.5},
             "Afro": {"Djembe Bass": -5.5, "Djembe Tone": -1.5, "Djembe Slap": .5, "Udu": -1, "Udu Hi": .5, "Conga": 1, "Ashiko Bass": -4.5, "Ashiko Tone": -2, "Bata Open": -2, "Bata Slap": -1.5},
             "Middle Eastern": {"Darbuka Doum": -7.5, "Darbuka Tek": -4.5, "Darbuka Ka": -7, "Darbuka Slap": 2, "Riq Doum": -1, "Riq Tek": -3, "Daf": -4.5, "Bendir": -1.5, "Tar Frame": -3.5, "Darbuka Roll": -3.5, "Doum Deep": -6,
                                "Tombak Tom": -6.5, "Tombak Bak": -6, "Daf Tek": -7, "Darbuka Touch": -4, "Bendir Finger": -5, "Tombak Riz": -6, "Daf Backhand": -7.5},
             "Indian": {"Tabla Na": -2, "Tabla Tin": -2, "Tabla Te": -2.5, "Tabla Tun": -2.5, "Bayan Ge": -6.5, "Bayan Ge Bend": -7, "Bayan Ke": -3, "Dholak Lo": -6, "Dholak Hi": -3.5, "Mridangam Tha": -2.5, "Mridangam Dhi": 2,
                        "Mridangam Num": .5, "Ghatam": 2.5, "Ghatam Hi": 1, "Kanjira": -3.5, "Khol": -3, "Pakhawaj Lo": -5.5, "Pakhawaj Hi": -1.5, "Kanjira Bend": -5.5, "Tabla Ti": -4, "Dholak Slap": 1.5, "Mridangam Ta": -4.5},
             "GM Acoustic": {"Hi Bongo": -1.5, "Low Bongo": -2, "Mute Hi Conga": -2, "Open Hi Conga": 1, "Low Conga": .5}}
def trimOf(kit, pname, role, layers):
    t = TRIM.get((kit, pname), 0) + sum(d for n, d in NAME_TRIM if re.search(n, pname))
    t += SOUNDCHECK.get((kit, pname), 0) + HANDLEVEL.get(kit, {}).get(pname, 0)
    t += TOMTRIM.get((kit, pname), 0) # 1.0.12: the toms by ear (tomlevel.py)
    if kit == "Metal and Bells" and role != "kick": t -= 3
    l = layers[0]
    if t in (0, -3) and kit + pname != "Metal and BellsTriangle" and "Ride" not in pname and role in ("perc", "cym", "hat", "fx") and l.get("model") in (MODELS["bell"], MODELS["bar"], MODELS["plate"], MODELS["fm"]) and l.get("tune", 0) >= 1200 and l.get("decay", 0) >= .3:
        t = -7 if l.get("tune", 0) >= 2000 else -5
        AUTO.append(kit + " " + pname)
    return t
AUTO = []
# 1.0.8: the sound check's cuts (soundcheck.py: loudness as an ear weighs it, against the rest of the kit)
# 1.0.14 Character: from a clear note (-1) over the sound as made (0) to noise in the sound's own shape (1). Eetu, 2026-12-23, on the cinematic
# hits: "sounds that should be atonal, have more noise like character and less of a total done and that tonal sound have at least half an octave
# of tone selection", and a minute later: "Let's also add similar tone and character options to percussion sounds." Measured against 180 CC0
# recordings (tools/audit/note.py): a struck model was 55 to 95 % note where the real thing is 5 to 50, and .3 to .4 is where a drum, a bell or
# a block comes closest to its recordings. So what has a note keeps it, with a real one's share of noise; what should have none goes further.
CHARACTER = {n: v for v, names in {
    # no note: sticks and rims, clappers, slaps and closed strokes, struck metal
    .85: "Side Stick|Cross Stick|Rim Click|Rim Soft|Rim|Rim Delay|Stick Click|Pencil Tap|Castanets|Castanets Flair|Kasik|Khartal|Bak",
    .7: "Rim Shot|Brush Rim|Robot Click",
    .6: "Industrial Clank|Oil Drum|Tank Hit|Door Knock|Window Tap|Darbuka Ka|Paila",
    .5: "Conga Slap|Conga Mute|Conga Heel|Conga Tips|Conga Backhand|Conga Fingers|Mute Hi Conga|Bongo Tap|Djembe Slap|Djembe Touch|Djembe Backhand|Ashiko Slap|Ashiko Touch|Bata Slap|Udu Tap|"
        "Darbuka Slap|Darbuka Roll|Darbuka Touch|Davul Stick|Tombak Bak|Tombak Riz|Bendir Slap|Bendir Finger|Daf Tek|Daf Backhand|Tabla Te|Tabla Ti|Bayan Ke|Dholak Slap|Mridangam Tha|Mridangam Ta|"
        "Dhol Tilli|Chimta|Anvil|Brake Drum|Pipe Hit|Rail Hit|Pan Hit|Metal Thud|Coin Drop|Spoon Tap|Wood Knock|Table Thump|Box Hit|Footstep",
    # a note, with a real one's noise around it
    .4: "Cowbell|Cowbell Lo|Cowbell Hi|Dundun Bell|Agogo Hi|Agogo Lo|High Agogo|Woodblock|Clave|Tamborim|Triangle|Triangle Muted|Sagat Muted|Manjira Muted|Glass Clink|Iron Bell|Timbale|Timbale Hi|"
        "Timbale Lo|Hi Timbale|Low Timbale|Darbuka Tek|Ghatam Hi|Damru|Temple Block Hi|Temple Block Lo",
    .3: "Conga|Conga Open|Conga Soft|Tumba|Quinto|Low Conga|Open Hi Conga|Bongo|Bongo Hi|Bongo Lo|Bongo Macho|Bongo Hembra|Hi Bongo|Low Bongo|Djembe Tone|Ashiko Tone|Bata Open|Atumpan Hi|Log Drum Hi|"
        "Kenkeni|Tabla Na|Tabla Tin|Tabla Tun|Dholak Hi|Mridangam Dhi|Mridangam Num|Pakhawaj Hi|Ghatam|Bell Tree|Wind Chimes|Zills|Manjira",
    .2: "Conga Bass|Atumpan Lo|Log Drum|Dundun|Sangban|Surdo Open|Surdo Mute|Darbuka Doum|Doum Deep|Davul Boom|Tabl Baladi|Tar Frame|Dhol Dagga|Khol",
}.items() for n in names.split("|")}
# the machines' own notes stay as pure as a machine's (a cowbell of two square waves, a clave that is one short beep); House's hand drums are wooden and dry on Eetu's word
KIT_CHARACTER = {"House": {"Conga Hi": .5, "Conga Lo": .5, "Bongo": .5, "Cowbell": .15, "Clave": .3}, "Synthwave": {"Cowbell": 0, "Clave": .3}, "Electro": {"Clave": .3}, "Hip-Hop": {"Cowbell": .15},
                 "Trance": {"Cowbell": 0}}
def characterOf(kit, pad): return KIT_CHARACTER.get(kit, {}).get(pad, CHARACTER.get(pad, 0))
SOUNDCHECK = {}
if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), "soundcheck.txt")):
    for _l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "soundcheck.txt")):
        if "|" in _l and not _l.startswith("#"): _k, _p, _d = _l.rstrip("\n").split("|"); SOUNDCHECK[(_k, _p)] = float(_d)
for _name, _low in LOW3.items(): # 1.0.12: the three new toms, Low Tom 5 (deepest) on C1, then Low Tom 4 and Low Tom 3; Jazz's bank C is its brushes, so D1 to D3
    _pads = next(k[3] for k in KITS if k[0] == _name); _at = 48 if _name == "Jazz" else 32
    _pads += [None] * (_at + 3 - len(_pads)); assert not any(_pads[_at:_at + 3]), _name
    for _j, (_layers, _fx) in enumerate(_low): _pads[_at + _j] = P(LOW_TOMS[_j], "tom", _layers, **_fx)
for _name, _low in LOW_EXTRA.items():
    _pads = next(k[3] for k in KITS if k[0] == _name); _pads += [None] * (35 - len(_pads)); assert not any(_pads[32:35]), _name
    _pads[32:35] = _low
# 1.0.12: the toms' levels by ear, next to the snare and the kick (tomlevel.py)
TOMTRIM = {}
if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), "tomtrims.txt")):
    for _l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "tomtrims.txt")):
        if "|" in _l and not _l.startswith("#"): _k, _p, _d = _l.rstrip("\n").split("|"); TOMTRIM[(_k, _p)] = float(_d)
def swap(kit, a, b):
    pads = next(k[3] for k in KITS if k[0] == kit)
    pads += [None] * (32 - len(pads)); pads[a], pads[b] = pads[b], pads[a]
for kit, a, b in [("House", 29, 31), ("Techno", 29, 30), ("Trance", 21, 31), ("Trance", 30, 21), ("Trap", 28, 30), ("Trap", 29, 31),
                  ("Lo-fi Chill", 30, 29), ("Synthetic", 12, 31)]:
    swap(kit, a, b)
for _, _, _, pads in KITS:
    for i, pad in enumerate(pads):
        if pad and re.search("Riser|Sweep|Swell", pad[0]) and not pad[0].startswith("Brush"): pads[i] = (pad[0], "riser") + pad[2:]
        elif pad and pad[0].startswith("Ride") and "Bell" not in pad[0]: pads[i] = (pad[0], "ride") + pad[2:]
for _, _, _, pads in KITS:
    for i, pad in enumerate(pads):
        assert not (pad and (pad[1] == "riser" or "Reverse" in pad[0])) or i >= 30, (pad[0], i)

# ---------------------------------------------------------------- FX states (1.0.8)
# Eetu: every kit dry by default, with four effect states to pick from that work with AGGRO. Dry and Mix come from the kit
# itself (Mix is the kit as made above, Dry is it with the reverb, echo, compressor, tape and glue off and no sends); Room
# and Big are written here: a short room for every kit, and a big space and echo in each genre's own idiom.
# sends by role: (reverb, delay)
ROOM_SEND = dict(kick=(.04, 0), snare=(.2, 0), clap=(.24, 0), tom=(.16, 0), hat=(.06, 0), ohat=(.1, 0), cym=(.12, 0), ride=(.08, 0), perc=(.18, 0), fx=(.2, 0), riser=(.2, 0))
BIG_SEND = dict(kick=(.05, 0), snare=(.34, .14), clap=(.4, .16), tom=(.3, .06), hat=(.08, .06), ohat=(.16, .08), cym=(.24, .04), ride=(.12, .04), perc=(.3, .14), fx=(.36, .2), riser=(.3, .2))
# Big per kit: reverb size, decay, tone; delay time (0 1/16, 1 1/8T, 2 1/8, 3 1/8D, 4 1/4T, 5 1/4, 6 1/4D, 7 1/2), feedback, level (0: no echo)
BIG = {"House": (.7, 2.2, .62, 3, .35, .8), "Techno": (.85, 2.8, .46, 3, .45, .9), "Trance": (.9, 3.2, .65, 3, .4, 1), "DnB": (.7, 2, .68, 2, .3, .7),
       "Jungle": (.75, 2.2, .43, 6, .55, 1), "Hip-Hop": (.6, 1.8, .43, 2, .3, .6), "Trap": (.7, 2.4, .38, 1, .35, .7), "Synthwave": (.9, 3, .34, 3, .4, .9),
       "Electro": (.7, 2, .35, 0, .35, .7), "Breakbeat": (.65, 2, .47, 3, .35, .7), "Lo-fi Chill": (.7, 2.4, .45, 5, .45, .8),
       "Pop Rock": (.55, 1.8, .68, 2, .2, .4), "Latin": (.6, 1.8, .48, 2, .25, .5), "Afro": (.6, 1.8, .43, 2, .25, .5),
       "Middle Eastern": (.7, 2.2, .5, 2, .25, .5), "Indian": (.7, 2.2, .62, 2, .25, .5), "Orchestral": (.95, 3.5, .45, 2, 0, 0),
       "Foley": (.5, 1.4, .35, 2, .25, .4), "Metal and Bells": (.95, 4, .55, 6, .4, .6), "Synthetic": (.8, 2.5, .4, 3, .5, .9),
       "GM Acoustic": (.6, 1.8, .65, 2, .2, .4), "Jazz": (.55, 1.6, .65, 2, 0, 0), "Metal": (.6, 1.8, .6, 2, 0, 0)}
# 1.0.13 (Eetu on the reel's examples in Mix: "now they sound unfinished"): measured, the reverb in Mix was 55 to 67 dB under the drums in 18 of
# the 23 kits, because Mix only sent the few pads that had a send of their own. A finished drum mix has every drum in one room. So Mix now
# sends every pad by its role into a small room made for the genre: size, decay, tone, and how much of the table below. The kick stays
# nearly dry. Room and Big are sent by role too, as strongly as each kit needs (SPACE: Room, Mix, Big), measured with niilbongo/tools/audit/space.cpp.
# Then Eetu on that reel: the reverb needs "more air, the damping/tone of the reverb doesn't do most of the grooves justice". Against the
# drums it was 8 to 10 dB down at 1 kHz but 20 to 28 dB down from 8 kHz up, in every kit. With the new reverb (engine/Reverb.h) the Tones here
# and in BIG are set so that its highs (8 to 16 kHz) sit 3 to 5 dB lower under the drums' than its middle does, as in a live room with hard
# walls; warmer in Lo-fi Chill, Jazz and Hip-Hop, brighter in Trance and House. A kit whose snare or clap is mostly noise needs a lower Tone
# for the same air. niilbongo/tools/audit/tilt.cpp prints it.
# Then: "let's cut down on the reverb in most of the grooves", and on the lighter one: "let's go for a more dry mix and only use the space settings when
# showing it off". So Mix is a dry mix, and Room and Big are the space settings. The reverb alone, under a kit's main groove: in Mix 30 dB in the acoustic
# and the hand drum kits and 31 to 32 in the electronic ones, from a small room that rings .4 to .55 s: a trace that joins the hits and is not heard as a
# room (Synthwave and Metal and Bells 28, Trance 30 with .8 s, Orchestral 23, which plays in a hall). It was 15 dB at first. Between the hits the mastered
# reel is now within 1 to 4 dB of the same mix with no reverb at all. Mix's compressor, glue and tape stay: they are what makes it sound finished. With the
# reel's grooves in Dry instead, 7 of 22 fell short of the others' loudness. Room has 20 dB in the acoustic and hand drum kits and 23 in the electronic
# ones, Big 16 and 18; more where the space is part of the style (Synthwave 17 and 14, Orchestral 19 and 13, Trance 22 and 16), less in Metal and Bells.
MIX_SEND = dict(kick=(.04, 0), snare=(.42, 0), clap=(.45, 0), tom=(.42, 0), hat=(.2, 0), ohat=(.26, 0), cym=(.24, 0), ride=(.2, 0), perc=(.36, 0), fx=(.4, 0), riser=(.3, 0))
MIX_ROOM = {"House": (.32, .45, .7), "Techno": (.35, .5, .5), "Trance": (.45, .8, .72), "DnB": (.28, .4, .75), "Jungle": (.3, .4, .46), "Hip-Hop": (.26, .38, .47), "Trap": (.32, .5, .4),
            "Synthwave": (.5, .7, .34), "Electro": (.3, .4, .35), "Breakbeat": (.28, .38, .5), "Lo-fi Chill": (.32, .5, .5), "Pop Rock": (.35, .5, .75), "Latin": (.32, .5, .52),
            "Afro": (.32, .48, .46), "Middle Eastern": (.35, .55, .55), "Indian": (.35, .55, .7), "Orchestral": (.65, 1.5, .46), "Foley": (.26, .38, .35), "Metal and Bells": (.65, 1.4, .62),
            "Synthetic": (.35, .55, .4), "GM Acoustic": (.32, .48, .72), "Jazz": (.32, .5, .75), "Metal": (.28, .4, .65)}
# And its bus: Comp, Glue, Tape. At 30 to 50 % the compressor held the body of a hit down and let its first spike through, which made the kits
# spikier in Mix than in Dry; what makes them dense is Tape, which rounds the spikes off. So Mix now has a light Comp, some Glue and more Tape:
# the peaks sit 2 to 4 dB lower at the same loudness. Room has the same light Comp and no Tape.
MIX_BUS = {"House": (.12, .35, .4), "Techno": (.15, .3, .45), "Trance": (.12, .3, .35), "DnB": (.18, .35, .5), "Jungle": (.2, .4, .6), "Hip-Hop": (.15, .4, .6), "Trap": (.12, .3, .4), "Synthwave": (.15, .4, .62),
           "Electro": (.12, .3, .4), "Breakbeat": (.18, .4, .65), "Lo-fi Chill": (.12, .45, .65), "Pop Rock": (.15, .35, .5), "Latin": (.1, .2, .35), "Afro": (.1, .2, .35), "Middle Eastern": (.1, .2, .35), "Indian": (.1, .2, .35),
           "Orchestral": (.08, .25, .15), "Foley": (.1, .2, .3), "Metal and Bells": (.12, .3, .25), "Synthetic": (.12, .25, .35), "GM Acoustic": (.12, .3, .5), "Jazz": (.06, .2, .3), "Metal": (.15, .35, .55)}
# 1.0.14 (Eetu: "Most electronic kits should be very dry without reverb"): no reverb and no echo at all in Mix for these kits, so that what makes them
# finished is the bus above and the space between the hits. Only a pad named after its echo keeps it. Room and Big are as they were, and so is every
# other kit's trace of a room. The reverb and the delay themselves stay set in Mix, for whoever turns up a pad's own Reverb or Delay.
DRY_MIX = {"House", "Techno", "Trance", "DnB", "Jungle", "Hip-Hop", "Trap", "Synthwave", "Electro", "Breakbeat", "Lo-fi Chill", "Synthetic"}
NAMED_ECHO = {"Tom Echo", "Rim Delay", "Clap Echo"}
OWN = {"Synthwave": .5} # Room and Big: how much is kept of the reverb a pad was given of its own (Clap Verb, Snare Room, Gated Snare); .65 in the other kits
OWN_MIX = {"Synthwave": .1} # and in Mix; .25 in the other kits
SPACE = {"House": (1.02, .16, .95), "Techno": (.88, .18, .82), "Trance": (.97, .2, 1.02), "DnB": (.87, .11, .81), "Jungle": (.88, .11, .7), "Hip-Hop": (.85, .13, .67), "Trap": (1.02, .19, .97),
         "Synthwave": (1, .14, .99), "Electro": (1.11, .18, .97), "Breakbeat": (.84, .12, .74), "Lo-fi Chill": (.88, .16, .85), "Pop Rock": (.93, .14, .79), "Latin": (.92, .15, .75),
         "Afro": (1.03, .15, .81), "Middle Eastern": (1.11, .19, .96), "Indian": (.91, .18, .8), "Orchestral": (1.09, .32, 1.1), "Foley": (.95, .17, .84), "Metal and Bells": (1.26, .48, 1.39),
         "Synthetic": (1.07, .23, .99), "GM Acoustic": (.86, .14, .81), "Jazz": (1.22, .16, .99), "Metal": (.81, .13, .73)}
def fxStates(name, mvals, pads):
    mix = {m: mvals[m] for m in ("revSize", "revDecay", "revTone", "revLevel", "dlyTime", "dlyFeed", "dlyTone", "dlyLevel", "dlyPing", "comp", "compPunch", "tape", "glue")}
    def sends(table, scale, keep):
        out = []
        for i, pad in enumerate(pads):
            if not pad: continue
            r, d = table[pad[1]]; own = pad[3]
            r = max(r * scale, own.get("reverb", 0) * OWN.get(name, .65) * keep); d = max(d, own.get("delay", 0) * keep)
            if r or d: out.append("%d:%s:%s" % (i, num(min(1, r)), num(min(1, d))))
        return " ".join(out)
    room = dict(mix, revSize=.3, revDecay=.6, revLevel=1, dlyLevel=0, tape=0, comp=mix["comp"] * .6, glue=max(mix["glue"], .15))
    sz, dc, tn, dt, fb, dl = BIG[name]
    big = dict(mix, revSize=sz, revDecay=dc, revTone=tn, revLevel=1, dlyTime=dt, dlyFeed=fb, dlyLevel=dl, glue=min(1, mix["glue"] + .15))
    bigT = BIG_SEND if dl else {k: (v[0], 0) for k, v in BIG_SEND.items()}
    enc = lambda st: " ".join("%d=%s" % (MASTER.index(k), num(v)) for k, v in st.items())
    a, _, c = SPACE.get(name, (1, 1, 1))
    return enc(room) + "|" + sends(ROOM_SEND, a, .6), enc(big) + "|" + sends(bigT, c, 1)

# 1.0.10 (Eetu: hats, snares, kicks and percussion change their sound with velocity in every kit: like real drums in the acoustic
# kits, a synthetic take in the electronic ones). How far each kind of sound moves (a layer's Vel tone) where its recipe does not
# say: the engine decides the way it moves by the layer's model (physical models like a struck drum, analog and FM like an accent).
ACOUSTIC = {"Pop Rock", "Breakbeat", "Jungle", "Latin", "Afro", "Middle Eastern", "Indian", "Orchestral", "Foley", "Metal and Bells", "GM Acoustic", "Jazz", "Metal"}
VEL_TONE = {True: dict(kick=.75, snare=.7, clap=.5, tom=.75, hat=.8, ohat=.75, cym=.6, ride=.6, perc=.7, fx=.3, riser=0),
            False: dict(kick=.6, snare=.65, clap=.5, tom=.6, hat=.7, ohat=.65, cym=.5, ride=.5, perc=.6, fx=.3, riser=0)}
def velocityTone():
    for name, _, _, pads in KITS:
        for pad in pads:
            if not pad: continue
            for l in pad[2]:
                if "velTone" not in l: l["velTone"] = VEL_TONE[name in ACOUSTIC][pad[1]]

# 1.1.0 (Eetu, heard pad by pad and in a groove of each kit: "Yes, all of them"): what 22 pads of the four acoustic kits lacked beside 411 recorded hits.
# A snare's wires go on for half a second under and after the stroke, a pedalled hat is the clap of two cymbals and the air between them, a firm
# kick makes the rest of the kit rattle a little, and Jazz's rim shot is the snare's own head struck hard under the rim's crack.
def breath(**k): return S(**{**dict(body=0, snap=0, noise=1, noiseMode=BAND, vary=.4), **k})
def wiresOn(): return breath(tone=.2, noiseDecay=.5, level=.35, velLevel=.55, velTone=.5, noiseRes=.22, attack=.001)
def wiresGhost(): return breath(tone=.15, noiseDecay=.5, level=.2, velLevel=.15, velTone=.1, noiseRes=.24, attack=.001)
def kitAnswers(): return breath(tone=.35, noiseDecay=.42, level=.045, velLevel=1, velTone=1, noiseRes=.14, attack=.012)
def footHat(low=.7, air=.4, tone=.15, bright=.64, ring=.3):
    return [breath(tone=tone, noiseDecay=.2, level=low, velTone=.3, noiseRes=.1, attack=.001), breath(tone=bright, noiseDecay=ring, level=air, velTone=.5, noiseRes=.05, noiseMode=HIGH, attack=.008)]
def rimShot():
    return [S("membrane", tune=235 * 1.15, decay=.7, pitch=3, pitchTime=.012, chr=.9, spread=.8, snap=.9, tone=.48, noise=.3, noiseMode=BAND, noiseDecay=.5, noiseRes=.12, velLevel=.7, velTone=.5, vary=.4, level=.8),
            S("bar", tune=1250, decay=.14, chr=.55, spread=.3, pitch=0, snap=.85, tone=.8, level=.32, velLevel=.9, velTone=.5, vary=.3), breath(tone=.59, noiseDecay=.044, level=.32, velLevel=1, velTone=.8, noiseRes=.09, attack=.002)]
CLOSER = {"Pop Rock": (["Snare", "Snare 2", "Snare Room", "Snare Rimshot"], "Pedal Hat", {}), "GM Acoustic": (["Snare", "Snare 2"], "Pedal Hat", {}),
          "Jazz": (["Snare"], "Foot Hat", dict(low=.55, tone=.17, air=.36, ring=.27)), "Metal": (["Snare", "Snare 2", "Snare Crack"], "Pedal Hat", dict(low=.75, bright=.7, ring=.25))}
FOOT_LEVEL = {"Pop Rock": -8, "GM Acoustic": -7.7, "Jazz": -7.7, "Metal": -7.5} # by ear, not by the loudest 10 ms: the clap is softer and longer than the tick was
def closerToRecorded():
    for name, _, _, pads in KITS:
        if name not in CLOSER: continue
        snares, foot, how = CLOSER[name]; done = set()
        for pad in pads:
            if not pad: continue
            n, layers = pad[0], pad[2]; was = len(layers)
            if n in snares: layers.append(wiresOn())
            elif n == "Snare Ghost": layers.append(wiresGhost())
            elif n == foot: layers += footHat(**how)
            elif n == "Rim Shot" and name == "Jazz": layers[:] = rimShot()
            elif n == "Kick" and name == "Metal": layers[1].update(noise=.12, noiseDecay=.3, noiseRes=.14) # its fourth layer is the beater's click
            elif n == "Kick": layers.append(kitAnswers())
            else: continue
            assert n in ("Rim Shot", "Kick") or was == (1 if n == foot else 2), (name, n, was); done.add(n)
        assert done >= set(snares) | {foot, "Kick"}, (name, done)

# 1.1.0 (Eetu: "the end result target is playing that sounds like a jazz drummer actually playing"; "Let's take C, but make sure we can also control the
# decay with midi/the pianoroll by assigning note length and note velocity determines how soft or harsh the brushing sound is"; "Let's aim for a more
# natural sound"): the Jazz kit's twenty brush pads played by one wire brush (engine/Voice.h: Stir and Wires) in two hands, set against recorded brushes
# and approved stroke by stroke. A stir stays on the head for as long as its note, a tap is the drum under the wires. The recipes from before are above.
def wire(model="analog", **k): return S(model, **{**dict(tune=200, decay=.3, body=1, noise=0, pitch=0, pitchTime=.03, noiseDecay=.1, noiseRes=0, velTone=.5, begins=-1), **k})
def stir(**k): return wire("hand", **{**dict(tune=199, noise=1, noiseMode="stir", noiseRes=.45, snap=0, spread=1, attack=.03, decay=.6, noiseDecay=.5, vary=.4, velTone=1, tone=.68), **k})
def tapWire(**k): return wire("membrane", **{**dict(noiseMode="wires", snap=0, level=2, vary=.4, tune=179, chr=1, decay=.5, tone=.68, velTone=1, velLevel=.9, noiseRes=.5, body=.32, noise=.15, noiseDecay=.265, attack=.005, spread=.05), **k})
def slapWire(**k): return tapWire(**{**dict(tune=196, chr=.93, decay=.3, body=.8, noise=.123, noiseDecay=.24, attack=.0038, tone=.52, noiseRes=.4, spread=.2), **k})
def wiresAlone(**k): return wire(**{**dict(body=0, snap=0, noise=1, noiseMode="wires", tune=2000, tone=.9, noiseRes=.4, attack=.012, noiseDecay=.12, velLevel=.9, velTone=1, vary=.4), **k})
def tomWire(tune, ring): # the kit's own drum under the wires: the head that rings and its shell
    q = dict(noiseMode="wires", snap=0, velTone=1, velLevel=.9, vary=.35, pitch=1.5, pitchTime=.04, tune=tune, attack=.0035, noiseDecay=.1, level=2)
    return [wire("tom", **q, decay=ring, spread=.4, tone=.67, body=.56, noise=.21, noiseRes=.42), wire("membrane", **q, decay=ring * 1.3, chr=.75, spread=.85, tone=.8, body=.9)]
def cymbalWire(name, mul, roll, **k): # roll: seconds the whole of it takes to come up under a brush's wires
    swell = BRONZES[name][3]; return bronze(name, mul=mul, **{**dict(pitchTime=.03, attack=swell + roll, begins=swell, snap=0, spread=.88, velLevel=.9), **k})
LEFT, RIGHT = 5, 6 # a hand's strokes cut each other off, as one brush does
# 1.1.0 (Eetu: "Bring Key to other kits, not only the cinematic one"): the pads that ring on a note long enough to sound right or wrong in a song. "Most drum kits should still be atonal, so let's not start tuning them": only percussion kits
KEYED = {
    "Latin": "Agogo Hi, Agogo Lo, Surdo Open", "Afro": "Balafon Lo, Balafon Hi, Kalimba, Log Drum, Log Drum Hi, Agogo Hi, Agogo Lo", "Indian": "Tabla Na, Tabla Tin, Tabla Tun, Bell",
    "Orchestral": "Timpani Lo, Timpani Hi, Glockenspiel, Tubular Bell, Xylophone, Marimba, Crotale", "Foley": "Bottle Blow, Rubber Band", "Metal and Bells": "Great Bell, Iron Bell, Singing Bowl, Tubular Bell, Dark Bell",
    "Synthetic": "FM Bell, Square Perc, Pluck Perc",
}
NEW_BRUSHES = { # pad: its layers, level, pan, choke group
    3: ([slapWire(), wiresAlone(noiseMode=BAND, tone=.19, noiseRes=.15, noiseDecay=.14, attack=.0038, velTone=.6, level=.23)], 6.8, -.06, LEFT), # laid flat on the head: a "pah" at 300 to 600 Hz
    4: ([stir(spread=0)], -29.4, .06, RIGHT), 18: ([tapWire()], 4.6, -.06, LEFT), 19: ([stir(attack=.06, noiseDecay=.6, decay=1.2, tone=.62)], -29.1, -.05, LEFT),
    32: ([tapWire()], 4.6, .06, RIGHT), 33: ([tapWire(tone=.72, body=.35, noise=.245, spread=.23, noiseDecay=.37, attack=.0085)], 6.1, .06, RIGHT),
    35: ([tapWire(tone=.7, body=.4, noise=.135, spread=.39, noiseDecay=.46, attack=.015)], 4.6, .06, RIGHT),
    36: ([stir(spread=0)], -28.5, -.05, LEFT), 37: ([stir()], -28.5, .06, RIGHT), 38: ([stir()], -28.5, -.05, LEFT),
    39: ([stir(spread=0, attack=.012, decay=.09, noiseDecay=.035, noiseRes=.5, tone=.74, body=.7)], -14.4, .06, RIGHT),
    40: ([stir(spread=.05, snap=.5, decay=.5, noiseDecay=.12, noiseRes=.5, tone=.7, body=.8)], -24.9, -.05, LEFT),
    41: ([wire("bar", tune=1180, decay=.075, spread=.4, tone=.6, body=.5, noise=.2, noiseMode="wires", noiseRes=.6, noiseDecay=.07, attack=.004, snap=0, velLevel=.9, velTone=.8, vary=.4, level=2), slapWire(chr=.8, decay=.2, tone=.5, body=.3, noise=.05, noiseRes=.35, noiseDecay=.1, attack=.0025, level=1)], 1.4, .1, RIGHT),
    42: (tomWire(174.62, .62), -4.2, -.15, 0), 43: (tomWire(110, .93), -.1, .31, 0),
    44: ([wire("cymbal", tune=5832, decay=1.2, tone=.45, chr=.15, spread=.9, snap=0, noise=.3, noiseMode=HIGH, noiseDecay=.3, attack=.004, begins=0, velTone=.8, velLevel=.9, vary=.4), wiresAlone(tone=.95, noiseRes=.45, attack=.0105, noiseDecay=.6, level=1.1)], -17.8, -.2, HATS),
    45: ([cymbalWire("Dark 21 ride", 1, .03, body=.36, tone=.6, velTone=.8, vary=.25), wiresAlone(tone=.8, noiseRes=.3, attack=.018, level=.09)], -8.8, .15, 0),
    46: ([stir(spread=0, body=0, tone=.92, noiseRes=.35, attack=.07, decay=.4, noiseDecay=.35), cymbalWire("Dark 21 ride", 1, .22, body=.3, noise=.6, tone=.55, velTone=.8, vary=.25)], -22.9, .15, RIGHT),
    47: ([cymbalWire("Dark 19", 1.13, .007, body=.45, noise=.6, tone=.72, chr=.03, vary=.3, velTone=.8, velLevel=1, level=2), wiresAlone(tone=.93, attack=.015, noiseDecay=.23, level=.22)], -10.7, -.25, 0)}
NEW_BRUSHES[34] = (NEW_BRUSHES[3][0], 6.8, .06, RIGHT)

# 1.1.0: Tech DnB stands where DnB does: its pads are the same ones
PAN["Tech DnB"] = {("Synth Bongo" if n == "Bongo" else n): x for n, x in PAN["DnB"].items()}; CYM_LOUD["Tech DnB"] = CYM_LOUD["DnB"]
for table in (BIG, MIX_ROOM, MIX_BUS, SPACE): table["Tech DnB"] = table["DnB"]
DRY_MIX.add("Tech DnB"); LEVEL["Tech DnB"] = -1.2

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    velocityTone()
    closerToRecorded()
    jazz = next(pads for name, _, _, pads in KITS if name == "Jazz") # the brush pads keep their places, names and notes
    for i, (layers, *_) in NEW_BRUSHES.items(): jazz[i] = (*jazz[i][:2], layers, *jazz[i][3:])
    levels = {}
    lf = os.path.join(here, "levels.txt")
    if os.path.exists(lf):
        for line in open(lf):
            m = re.match(r"(\d+) (\d+) (-?[\d.]+) (-?[\d.]+)(?: (-?[\d.]+))?(?: c(-?[\d.]+))?", line)
            if m: levels[(int(m[1]), int(m[2]))] = (float(m[3]), float(m[4]), float(m[5] or 0), float(m[6] or 0))
    rows, fxrows, trims = [], [], {}
    tf = os.path.join(here, "fxtrims.txt") # written by fxlevel.cpp: each state's trim, so that switching keeps the loudness
    if os.path.exists(tf):
        for line in open(tf):
            if "|" in line and not line.startswith("#"): n, v = line.rstrip("\n").split("|"); trims[n] = [float(x) for x in v.split()]
    import aggrotrim; matched = aggrotrim.read() # 1.0.13: AGGRO's level match, kit by kit
    for k, (name, kind, master, pads) in enumerate(KITS):
        assert len(pads) <= 64, name
        if kind == 3: # a cinematic kit: its pads as they stand, its three rooms all in the hall
            rooms, bus = CINEMA[name]; at = MASTER.index; ag = [matched.get((name, s), [0] * aggrotrim.STEPS) for s in aggrotrim.STATES]
            state = lambda q, comp: dict(zip(("revSize", "revDecay", "revTone"), q), revLevel=1, **dict(zip(("comp", "glue", "tape"), comp)))
            text = lambda st: " ".join("%d=%s" % (at(n), num(v)) for n, v in sorted(st.items(), key=lambda x: at(x[0]))); sends = lambda q: " ".join("%d:%s:0" % (i, num(q[3])) for i in range(len(pads)))
            enc = ['"%s|%s|f %s|s %s"' % (n, role, encode(FX, FX_DEF, dict(fx, reverb=rooms[1][3])), encode(SOUND, SOUND_DEF, dict(layers[0], model=MODELS["hit"]))) for n, role, layers, fx in pads]
            rows.append('    {"%s", %d, "%s", {\n        %s}},' % (name, kind, text(dict(state(rooms[1], bus), **master)), ",\n        ".join(enc))); t = trims.get(name, [0, 0, 0, 0])
            fxrows.append('    {"%s", "%s", {%s},\n        {%s}},' % (text(state(rooms[0], (0, 0, 0))) + "|" + sends(rooms[0]), text(state(rooms[2], (0, 0, 0))) + "|" + sends(rooms[2]),
                ", ".join("%.2ff" % x for x in t), ", ".join("{" + ", ".join("%.1ff" % x if x else "0" for x in r) + "}" for r in ag))); continue
        mvals = dict(zip(MASTER, MASTER_DEF)); mvals.update(master); mvals.update(zip(("revSize", "revDecay", "revTone", "comp", "glue", "tape"), MIX_ROOM[name] + MIX_BUS[name]))
        enc = []
        for i, pad in enumerate(pads):
            if not pad: enc.append('""'); continue
            pname, role, layers, fx = pad
            fx = dict(fx)
            if pname in PAN.get(name, {}): fx["pan"] = PAN[name][pname]
            send = round(min(1, max(MIX_SEND[role][0] * SPACE.get(name, (1, 1, 1))[1], fx.get("reverb", 0) * OWN_MIX.get(name, .25))), 3) # 1.0.13: Mix
            if name in DRY_MIX:
                send = 0; fx.pop("reverb", None)
                if pname not in NAMED_ECHO: fx.pop("delay", None)
            if send: fx["reverb"] = send
            measured = levels.get((k, i))
            if measured is not None: # the role's loudness, but never peaking above -1 dBFS
                loud, peak, ear, more = measured # more: what the pad's Character adds to the ear
                if pname in CYM_LOUD.get(name, {}): fx["level"] = round(min(CYM_LOUD[name][pname] - ear, -1 - peak) + SOUNDCHECK.get((name, pname), 0), 1)
                else: fx["level"] = round(max(-30, min(12, min(ROLE_TARGET[role] - loud, -1 - peak) + fx.get("level", 0))) + trimOf(name, pname, role, layers) + HEADROOM.get(name, 0) - more, 1)
            if name in CLOSER and pname == CLOSER[name][1]: fx["level"] = FOOT_LEVEL[name]
            if characterOf(name, pname): fx["character"] = characterOf(name, pname)
            if name == "Jazz" and i in NEW_BRUSHES: fx.update(zip(("level", "pan", "choke"), NEW_BRUSHES[i][1:]), character=0)
            if pname in KEYED.get(name, "").split(", "): fx["group"] = 1 # follows Key, besides its own tuning knob (Factory.h)
            s = pname + "|" + role + "|f " + encode(FX, FX_DEF, fx)
            for l in layers: s += "|s " + encode(SOUND, SOUND_DEF, l)
            enc.append('"%s"' % s)
        rows.append('    {"%s", %d, "%s", {\n        %s}},' % (name, kind, encode(MASTER, MASTER_DEF, mvals), ",\n        ".join(enc)))
        room, big = fxStates(name, mvals, pads); t = [x + LEVEL.get(name, 0) for x in trims.get(name, [0, 0, 0, 0])]
        ag = [matched.get((name, s), [0] * aggrotrim.STEPS) for s in aggrotrim.STATES]
        fxrows.append('    {"%s", "%s", {%s},\n        {%s}},' % (room, big, ", ".join("%.2ff" % x for x in t), ", ".join("{" + ", ".join("%.1ff" % x if x else "0" for x in r) + "}" for r in ag)))
    out = ["// Written by niilbongo/tools/kits.py. Do not edit: change the script and run it again.", "#pragma once", "", "namespace nb {",
           "struct FactoryKit { const char* name; int kind; const char* master; const char* pads[64]; };",
           "// Each pad: name|role|f <pad fields>|s <layer fields>|s ... Fields are index=value, defaults left out.",
           "inline const FactoryKit kFactoryKits[] = {"] + rows + ["};", "constexpr int kNumFactoryKits = %d;" % len(KITS),
           "// 1.0.8: each kit's Room and Big (master fields index=value|pad:reverb:delay ...), and every state's trim in dB (Dry, Room, Mix, Big)",
           "// 1.0.13: and what each state needs at AGGRO 0, 10 ... 100 to stay as loud as at 50, in dB (tools/aggrotrim.py)",
           "struct FactoryFx { const char* room; const char* big; float trim[4]; float aggro[4][11]; };",
           "inline const FactoryFx kFactoryFx[] = {"] + fxrows + ["};", "} // namespace nb", ""]
    open(os.path.join(here, "..", "engine", "FactoryKits.h"), "w").write("\n".join(out))
    if "-v" in __import__("sys").argv: print("ringing sounds turned down:", ", ".join(AUTO))
    print("%d kits, %d pads" % (len(KITS), sum(1 for _, _, _, p in KITS for x in p if x)))

if __name__ == "__main__": main()
