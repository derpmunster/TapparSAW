# The 1.17 run: synths, while the owner is away

The owner left for Christmas on 2026-12-23 and has only a phone for a couple of days. The plan he approved is a Claude Doc (copied in
short in the project's notes). This file is the run's diary: what was measured, what was tried, what was kept and why.

**What holds for the whole run**
- One message a day, with sounds to play on a phone and one thing to pick. Nothing is published or installed, his website and NiilBongo stay
  as they are, and older projects keep their sound.
- A preset gets a new sound only after he has picked it on the listening page or in words. Until then a suggestion lives in
  `dev/run-117/`, never in `engine/Presets.h`.
- Order: super saws and the other synth sounds (107 presets), the acid pack (new), leads (84), pads and synth strings (104), plucks and basses
  (338), voices, effects and risers (87). No more work on acoustic instruments other than guitars and pianos.
- The version is built when he writes "back".

## The bench

| Tool | What it does |
|---|---|
| `dev/bench/versions117.h` | Other versions of a preset from a text file (`Name@new\|Setting=value\|...`), without touching the presets |
| `dev/bench/synths117.py out.tsv` | Plays all 720 synth presets the way a producer would try them (held, soft, hard, eight stabs, octaves, six keys, a 10 ms tap) and measures 29 things, in two minutes |
| `dev/bench/synths117_vs.py changes.txt "Name"` | The same for presets and their other versions, side by side |
| `dev/bench/cutoff117.cpp` | How far the cutoff knob can be moved before a sound is gone or twice as bright |
| `dev/listening/play.cpp`, `phrases.py` | Real phrases on any preset or version |
| `dev/listening/pairs.py` | Makes a round of the listening page where each sound has two versions, both equally loud |
| `dev/listening/index.html` | The page: Good, Nearly, No for a sound; Keep now, Take new, Neither for a pair |

For comparing, never shipped: Vital's engine (`vita` from PyPI) and Surge XT 1.3.2 (from the NixOS cache, played through `pedalboard`), both
GPL, and the AudioCommons timbre models, which were fitted to people's ratings of hardness, depth, brightness, roughness, warmth, sharpness and boominess.

## Super saws, what the measuring found (2026-12-23)

- **They are narrow.** Half of the 71 synth presets built on super saws have sides more than 8.5 dB under the middle. In 227 unison saw
  patches that about 25 sound designers made for Surge XT the middle one is at 4.7 dB, the wider half reaches from 4.7 to 2.1. The cause is
  known: the pans of a super saw stop at 35, 65 and 90 % of Width, so Width at 100 % gives about 8 dB. Separation (a second copy on the right, since
  1.5) takes the sides up to 2 dB under the middle and costs 0.2 % of a core for a chord, but few presets used it.
- **Mono is not in danger.** Surge's patches lose 0.7 to 2.2 dB in mono, ours 0.4 to 0.8. A suggestion may lose up to about 2 dB.
- **They hold still and stop soon.** Slow movement while a chord is held: ours 0.25 octaves, theirs 0.35, pads 0.33 against 0.65. After the
  keys go up ours are 30 dB down in 0.7 s, theirs in 1.4 s.
- **They are bright enough.** Ours are brighter than Surge's (centre of the spectrum 1,520 Hz against 1,070), so more treble is not what they need.
- **They answer to the player better than theirs**: 9.4 dB between soft and hard, against 1.7.

## Round 1: twelve super saws (2026-12-24)

`dev/run-117/round1.txt` has the twelve suggestions, `round1-page.txt` the phrases and the words on the page. All of them: Separation 0.5 to 0.9 on
the saws, a quiet low octave or sub for body where the sound was thin, a slow drift, a little more hall, less distortion, more brightness from
velocity. Then each its own: see the words on the page. Level with the preset within 0.1 LUFS on a held chord.

| | sides against middle | lost in mono | moves | cutoff range |
|---|---|---|---|---|
| as they are | -10.6 to -4.9 dB | 0.4 to 1.1 dB | 0.13 to 0.75 oct | 0.40 down, 0.14 to 0.35 up |
| suggestions | -6.7 to -2.5 dB | 0.9 to 2.0 dB | 0.13 to 0.85 oct | 0.40 down, 0.11 to 0.37 up |
