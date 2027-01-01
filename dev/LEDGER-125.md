# Ledger of 1.25, the Keys version

**History, never required reading.** 1.25, keys. What holds now: `dev/ARCHITECTURE.md`, `dev/TRAPS.md`, `dev/playbooks/`. Topics: `dev/INDEX.md`.

Work notes: what was measured, decided and left out. The plan is the build prompt of 2026-12-29 (rows 3, 5, 7 and 9: a drawbar organ with a rotary speaker, a clav, an electric grand, an electric sitar, about 46 presets). Working number 1.25.0. Baseline: 1.24.0 (a8cf019), 357 engine checks, 1,681 presets.

## A fault of 1.24.0, found on 2026-12-30 while reading how lists grow
- `lastThen()` had no length for the Instrument list of **1.16.0** (published 2026-12-24, replaced by 1.17.0 the day after). Such a project has flag 64, no flag 256 and no `LST1`; until 1.23 "as long as today" was right by luck (34 entries), and 1.24 made the list 36 long. Proven with states saved by 1.16.0's own engine: 25 of its 34 instruments opened as another one (Harp as Plucked Bass, Parlor Guitar as Single Coil Guitar, Bass Guitar as FM Bell). A project that was opened and saved in 1.24.0 keeps the wrong one.
- Every choice of every list saved by 1.10.2, 1.12.0, 1.13.0, 1.16.0, 1.20.0 and 1.23.0 was loaded: only this one was wrong. Fixed with `kInstruments116`.
- So that it can't happen again: `tests/lists-then.txt` holds how long every list was in ten published versions from 1.3 to 1.16, and `tests/state-116.bin` is a project saved by 1.16.0 itself with every list at its last entry. A list that grows without its old length in `lastThen()` fails the engine test.

## Row 3: the organ and the rotary speaker
**What was built.** Instrument 36 "Organ" (`engine/Organ.h`), nine drawbars as parameters (`Bar1` to `Bar9`, at the end of the list, so a song can move them), its amplifier and the last chorus type, "Rotary" (`engine/Rotary.h`), a third choice for the mod wheel, "Rotor speed". On an organ whose filter stands open the wheel does that by itself, as it brings vibrato on a synth.

**Sources** (nothing of them ships; they were measured)
- A real rotary speaker, 44 notes through its horn and 32 through its drum, dry and at both speeds: Zenodo 3562442 (Martinez Ramirez, Benetos and Reiss, CC BY 4.0), the dry notes from IDMT-SMT-Audio-Effects (CC BY-SA 4.0). Another one winding up to speed: freesound 136652 and 136653 (stomachache, CC0).
- Organs, all CC0 on freesound: 244711 (Olichite, a drawbar organ straight into the desk), 522566 (r0cket_fuel), 333768 (hammondman, through a slow rotary speaker), 504950 (Najvrtson, a transistor organ), 399771 and 396815 (cabled_mess). Each one's page was read first; loops, whole pieces and processed ones were left out.

**What the real ones do**
| | Real | Here |
|---|---|---|
| Overtones of the drawbars | even semitones: 2.9975 and 5.0398, not 3 and 5 | the same ratios |
| A wheel's own unevenness | its level swings once a turn of its shaft, sidebands at -25 to -38 dB | `lean`, up to 12 % with Age |
| Neighbors leaking in | -42 to -50 dB | none at Age 0, about -40 dB at Age 1 |
| Key click, first milliseconds, against the held tone at 3 to 6 and 6 to 12 kHz | -15 and -14 dB for 7 ms straight out; -28 and -35 through a speaker | -61/-84 at Click 0, -20/-41 at 35 %, about -11 to -16 at 100 % for 8 ms |
| Combo organ's overtones | plain square waves, or a reed's: -14 -15 -19 -23 -24 -25 dB | odd overtones, each .72 times the one before at most |
| Horn, level swing close by | 14 to 18 dB in every band | 13 to 16 dB at Depth 50 % (with the wall's echo), about 17 at 100 % |
| Horn, way to the microphone | .2 to .45 ms fast, .45 to .95 slow | about .45 ms at 50 % |
| Drum under 220 Hz, 220 to 320, 320 to 620 | 1.6 to 3 dB, 6 to 7, 15 to 18 | 2.4 to 3.4, 4.6, 8 to 14 at 50 % |
| Speeds | horn .8 and 6.97 turns a second, drum .8 and 6.74 | horn .8 and 7, drum .85 of the horn |
| Winding up | a horn: 1.4 to 5.9 turns in 25 s, a smooth exponential (a slow one-rotor box) | the same curve: horn .45 s up and .8 down, drum 2.2 and 2.6, as the build prompt asks |
| Highs through the horn | -8.5 dB at 7.2 kHz, -17 at 11.4 | a 12 dB low-pass at 6.5 kHz |

**Measured** (`dev/bench/organ125.cpp`, `dev/bench/rotary125.cpp`, and two blocks in the engine test)
- A drawbar alone: the other eight at -119 dB or less, 3 dB a step. Percussion -23.3 dB on the first key, -51.8 on one that joins it. Soft to hard: 0 dB, house organ 12.5. Two keys on one wheel add up to the last hundredth of a dB, whenever they are played.
- False tones -93 dB with the amplifier in, -85 at full Drive (its curve is taken through its integral). A chord keeps its loudness within 1.6 dB over all of Drive.
- Eight notes 2.2 % of a core (Grand Piano 2.4, FM Bell 2.5), with vibrato 2.9; the speaker .15 %, the amplifier .09 %.

**Decided**
- Velocity: a host plays soft notes softer (`.15 + .65 v²`), so the organ gives exactly that back, but for the house organ.
- The amp envelope is the organ's, as an oscillator's: a short release is an organ, a long one a pad.
- Percussion and Vibrato are two knobs in one. Percussion: left half second harmonic, right half third. Vibrato: left half the scanner's chorus, right half its vibrato.
- The first key: a key strikes the percussion when no other one is held at that moment. Keys that come within the same block count as one chord and all ring.
- Rate means the horn's turns a second. The wheel pushes it up to 7, by equal ratios.
- In the window the drawbars stand where a wave is drawn. Whole steps, finer ones with Shift. Light and dark grips as on the real thing.

**Old sounds**: all 1,682 presets of 1.24.0 play the same to the sample (`dev/old.sh v1.24.0`).

**A trap**: `kBars` was the name of the window's 32 harmonics too; the window's own won, and 32 drawbars froze it. The engine's is `kDrawbars` now.

## Row 5: the clav
**What was built.** Instrument 37 "Clav" (`engine/Clav.h`), knobs Pickup, Tone, Bite, Decay, Mute, Release. It is a string of its own in modes, not the guitar's: the strike makes the string's end, so all overtones start alike in its speed, and two pickups near that end hear them through two combs.

**Sources.** No free recording of a real one was found (freesound, Zenodo, Commons, the web, 2026-12-30). The numbers are from Gabrielli, Välimäki, Penttinen, Squartini and Bilbao, "A digital waveguide-based approach for Clavinet modeling and synthesis" (EURASIP J. Adv. Signal Process. 2013:103, CC BY), the rest is physics. Said so to the owner beside the test sounds.

**Measured** (`dev/bench/clav125.cpp` and a block in the engine test)
- The four pickup settings: at least 6.6 dB apart in the first eight harmonics.
- Letting go: a real one's note falls three semitones while the yarn stops it, and so did the first drafts. The owner heard "a pitchy drag" (2026-12-30), so it falls .6 of a semitone (`Clav::kDrop`). Sixteenths at one key are even within .1 dB, -27 dB between them.
- No false tones. A chord of eight costs 1.53 % of a core.

**Traps.** With all overtones in cosine phase the strike was one big spike: they are in sine phase, a quarter turn back. Guitar amplifiers made the first drafts 7 dB too sharp at 3 to 6 kHz: a light Tube drive does it.

## Row 7: the electric grand
**What was built.** Instrument 38 "Electric Grand" (`engine/StageGrand.h`), knobs Hammer, Tone, Shimmer, Decay, Electric, Release. The build prompt wanted a variant inside `engine/Piano.h`; it stands on the clav's strings (`Wires`) instead, so that the three acoustic pianos aren't touched at all.

**Sources.** No free recording of a real one was found either. Physics: short, thick bass strings, a piezo at each string's end, no board.

**Measured** (`dev/bench/stage125.cpp` and a block in the engine test)
- The twelfth overtone of G1 is 95 cents sharp, 13 on the Grand Piano. A G3 is 17 dB down after 3.7 s, the Grand Piano 28.
- Level over the keyboard within about 2 dB. A chord costs 1.73 % of a core.
- The first drafts had a Noise knob (the hammers' knock, 25 dB under the note) in place of Electric. Two of eight came back as "a badly modeled acoustic" and one as "make more electronic", so **Electric** took its place: at 0 the strings as they were (the four that were taken stay there), at 1 the overtones lie where a tone generator has them (the twelfth of G2 5 cents sharp, not 43), the second to the sixth stand 5 to 20 dB further out, and the pickup bends what is loud.

## Row 9: the electric sitar
**What was built.** Instrument 39 "Electric Sitar", a kind of guitar (`KSitar`, `engine/GuitarSitar.h`), knobs Pick, Buzz, Mute, Halo, Human, Strum. The build prompt wanted the bridge to shorten the string while it swings wide. Modes have no wide swings, so the result is made instead: every swing's touch feeds the overtones up to about 3 kHz, which swell after the pluck, and the note starts a few cents sharp.

**Sources**, all on freesound, measured only: sitars 87435 and 87436 (zgump, CC0), 32803 (JOHNWALLY, CC0), 35476 (marvman, CC0), 148850 (iluppai, CC0), 147895 and 147896 (mannhawks, CC BY), 36935 (Kaiho, CC BY, the strings that ring along), 165830 (Jaturo, CC BY); a tanpura 416606 (luckylittleraven, CC0). Ten recordings by eight people. They are acoustic sitars; an electric one was not found.

**Measured** (`dev/bench/sitar125.py` on the real ones, `dev/bench/sitar125.cpp` on ours, a block in the engine test)
| Middle of the spectrum, Hz | .02 s | .1 | .25 | .5 | .9 |
|---|---|---|---|---|---|
| Real sitars | 1100 to 2000 | | 1900 to 2340 | | about 1500 |
| Ours, Buzz 100 % | 1563 | 1690 | 1773 | 1540 | 1042 |
| Ours, Buzz 50 % | 843 | 929 | 976 | 838 | 636 |
- Without Buzz it is a plain solid guitar: the middle at 490 Hz, and it falls. The halo is 22 dB under the note after it is let go.
- Eight strings cost 2.70 % of a core (Single Coil 2.27).

**A trap.** The buzz was a fixed amount, so a soft pick sounded brighter than a hard one. It follows the strength of the pluck now.

**Old sounds**, after rows 5, 7 and 9: all 1,682 presets of 1.24.0 play the same to the sample (`dev/old.sh v1.24.0`), so the guitars and pianos of before are untouched.

## The 46 sounds (drafts, 2026-12-30)
- On the listening page (the owner has it) in six rounds: `2026-12-30-organ` (6), `-clav` (5), `-stage` (4), `-sitar` (3), `-organ-set` (16) and `-keys-set` (12). Written by `tools/organ_125.py`, `clav_125.py`, `stage_125.py`, `sitar_125.py` and `keys_125.py`, phrases at the end of `dev/listening/phrases.py`.
- Half of them the sound of their time, half for house, trance, and drum and bass, by the owner's word on 1.24's reel.
- Measured: cutoff down .35 octave steps or more on every one, chords as loud as their category's middle (`dev/level.py` writes the volumes), peaks under +2 dB on a hard chord of five, nearest neighbor 4.2 dB away or more (chance alone is 1.4).
- They go into the subcategory **Vintage Keys**, the sitar's into Guitars. Tags: `tools/tags_125.py`. When the owner has picked: `tools/take_117.py <changes> <page> --sub "Vintage Keys" --level` into `dev/run-125/taken-125.txt`, then `tools/sounds_117.py dev/run-125/taken-125.txt`, `tools/tags_15.py`, `tools/character_111.py`.
- **Traps.** Kind 4 is Plucks and 7 is Keys: `K` in `tools/analog_123.py` means Plucks. A clav with much Mute under a short filter envelope is one spike of a millisecond, 20 dB over the note: less Mute, 2 ms of attack.

## A smaller Mac file
The wavetables' memory (2.9 MB of zeros) stood in a header, so the Mac's files carried it, once for each processor. It is in `engine/Bodies.cpp` now and takes no room in a file.

## Tests with the four instruments in, before the presets (2026-12-30)
Engine 377 of 377, FL window 195 of 195, VST3 validator 47 of 47, the Mac's window 65 and host 23 under GNUstep, the window's words and controls, all tools and benches compile. `dev/wintest.sh` failed seven clicks at first: a picture run had left the window at 120 %. It sets 100 % itself now, as `dev/fltest.sh` does.

## The owner's answers and what came of them (2026-12-30, 13:15 UTC)
"listened, noted": 33 Good, 10 Nearly, 3 No.
- **The clav**: "there is a "pitchy drag" in the sound, lessen, lose some of the grit", "lose pitchiness", "too pitchy", "tone down the harshness a bit". The fall on letting go is .6 of a semitone now; less Tube, a gentler wah, Sideways Strut on another pickup (it had come within 1.7 dB of Corner Strut).
- **The electric grand**: "Sounds like a badly modeled acoustic" (twice), "Make more electorniic", "getting there, more electronic sound a bit". The knob Electric, .8 to 1 in these four.
- **The organ**: less Drive on Burning Cabinet and Iron Pipes, less low end and room on Island Bubble, and Rink Lights starts with 21 cents of swing (74 before), which grows to 47 over the note by LFO 1's Fade.
- **Velvet Thread**: "sounds too much like a piano on long decays": more Buzz, a shorter fade, a sway that comes in.
- On Checkered Combo: "Very cheesy, but we do need some cheesy sounds as well".
All 13 are round `2026-12-30-keys-notes` on the listening page. The 33 are in (`dev/run-125/taken-125.txt`).

**The second round**, 14:02 UTC, "listened to reworked keys": 11 Good; Corner Strut "could use a bit of reverb" (Mix .06 to .15, a second and a half), Sideways Strut "subtle increase to phaser mix" (.5 to .62). All 46 are in: 1,727 presets.

**Tests with the first 33 presets in**: engine 378 of 378, `dev/wintest.sh` 0 failed and the validator 47 of 47, the Mac's window 65 and host 23, `dev/fuzz/window.sh` 0 failed, `dev/old.sh v1.24.0` 1682 the same to the sample.

**The first reel** (25 sounds, 13 of them new, 3:51) was turned down at 14:21 UTC: saws, techno, trance, drum and bass, and house come first, too much new on display, a noise riser is missing (word for word in the handoff, "The demo reel").

**The second**, `tools/site_125.txt`: 28 sounds of the whole library in four parts, 4:15, two of them new (Knuckle Organ, Liquid Pipes). Techno is new as a part: four loops of NiilBongo's techno kit (`tools/drums/techno-*.ogg`; kit 1, grooves 17, 24, 31 and 25, 134 BPM, seed 5) in G minor, where its kick sits. White Lift, the noise riser, has a place of its own between the breakdown and the drop: its brightness goes from 500 to 7,400 Hz in four bars. **The owner at 15:02 UTC**: "I like the pacing a lot more", and six changes, all in: Euro Anthem "sounds off pitch at the start" (it is a mono sound that was given chords, and PEnv bends .7 semitone into every note; Titanium Wall opens now, within 8 cents of pitch), new melodies for Turbine Hall and Diva Chop, Funk Guitar Chops in the place of Talking Stairs, a higher floor for the Cutoff of Warehouse Reese and Bass Chase. 15:40 UTC: "good to go, for future reels bass chase and warehouse reese, 3 keys up, too low to be pleasing". The release build started then, from cc92219.

**The draft** (16:16 UTC, run 52783148820 from cc92219): eight files, whole; both installers tried by GitHub; the draft's own plugins here: VST3 36 of 36 and the validator 47 of 47, the FL version 192 of 192; the reel is the approved one. The owner tests it with the release test, section 7 is this version's.
