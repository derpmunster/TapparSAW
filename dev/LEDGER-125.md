# Ledger of 1.25, the Keys version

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
