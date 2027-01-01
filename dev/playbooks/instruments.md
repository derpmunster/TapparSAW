# Instruments, filters, effects, Morph sounds

Read this to add one of them, or to change how a guitar, bass or piano sounds. The lists they stand in: [parameters.md](parameters.md#add-a-choice-to-a-list), which binds here too.

## Add an instrument

As in `0d036b1` (organ, a family of its own) and `0925190` (clav, electric grand, electric sitar).

1. `engine/Params.h`: its name at the end of `kInstruments`. `hi` and `lastThen()` need nothing more.
2. `engine/Models.h`: `M...` at the end of `enum ModelId`, its row at the end of `kModels[]` (family, six knob names, their roles, their defaults). The `static_assert` names the last model: change it.
3. The sound in a header of its own (`Clav.h`, `Organ.h`), called from `strike` and `render` in `Models.h` by family. The [rules for `render()`](sound.md#rules-for-code-in-render) bind it: no allocation, and noise, kicks and line lengths weighed by the sample rate. A new family also needs its word in `kFamilies[]`.
4. `ui/Panel.cpp`, `instrumentMenu()`: its place in a group. **Without it nobody can pick it.** `ui/Hints.h`: hints for its six knobs by family and knob name.
5. `engine/Browse.h`: words people type for it (`kOtherWords`); its presets' styles by hand in a `tools/tags_<version>.py` ([presets](presets.md#new-or-changed-sounds)): `MODEL_LIKE` in `tools/tags_15.py` ends at the Banjo, and the script stops at a newer instrument without them.
6. Whatever asks for a family or model by name: `grep -rnE '\bFam[A-Z]|familyOf\(|heldModel\(|[!=]= M[A-Z][a-z]|case M[A-Z]' engine ui | grep -vE 'Hints.h|Models.h'`, 60 lines in 1.25: strums, pedal, mod wheel, release, amp, the knobs' pictures in the window.
7. A bench in `dev/bench/`; a block in `tests/EngineTest.cpp`, where "every knob of the organ, the clav, the electric grand and the sitar does something" has a fixed list of models: add yours; sources of what was measured in `CREDITS.md`.

`InsModel` counts from 0, and 0 is Off: Organ is 36. A draft that counted from 1 played another instrument, and a number past the end is quietly the last one.

Brass, bowed strings and woodwinds (12 to 24) left the menu in 1.18; their models stay for older projects (`heldModel()`). Do not remove or offer them.

**Check:** the [full set for engine work](build-test.md#the-full-set-for-engine-work); every older preset the same to the sample. `rates117` and `old.sh` play presets, so a new instrument needs its own bench at 44.1, 48, 96 and 192 kHz. Then test sounds for the owner ([presets.md](presets.md)).

## Add a filter type, distortion, chorus type or wave

Append to the list **and to the enum beside the code** (`Filter::Type` in `engine/Voice.h`, `Dist` in `engine/Effects.h`), then the sound. Two traps, from the code: Filter's last entry is Off, so a new type stands after it, and `type >= VowelBass` and `T >= Regal24` in `engine/Voice.h` take it for a vowel or a ladder; and everything from Clean Amp on counts as a guitar amp (`type >= CleanAmp`), so a new distortion after Bass Amp needs those places changed. Filters are in `engine/Voice.h` (`Filter`), effects in `engine/Effects.h`, drawn waves in `engine/Presets.h` (`presetWave()`, numbers are saved in presets: append), wavetables in `engine/Tables.h`. Four notes go through a filter side by side and must stay equal to one alone.

## What must hold for guitars, basses and pianos

From the runs of 1.13 and 1.16, still binding:

- They are models, no samples (owner, 2026-12-21). Recordings are measured and never shipped.
- Slides, bends and vibrato are rare in solos; bends land on chord tones (owner). Human feel is strong for guitars, basses and pianos, small for synth lines, none for trance and the like (owner, 2026-12-23).
- The owner dislikes pick noise and hiss. Squeaks come only on slides and real jumps.
- An electric guitar played an octave down is a bass and keeps other strings (`ModelIn::low`).
- Set levels of chord presets on acoustic guitars with `dev/bench/gpeaks.cpp`, not with `finish_14.py --level`, which puts them 5 to 9 dB too low.
- Compare the single coil with its recording at Pickup .8, where that was made.
- Chime (`Ring` in code) is 0 on pianos that mean to be real, 100 % on house, lo-fi and effect pianos (owner, 2026-12-27). Never repair a ringing overtone with a filter: it takes the resonance with it.

Older projects changed on purpose once, in 1.16, for guitars, basses and acoustic pianos. That is no precedent.

## Morph sounds

`engine/Bodies.cpp` and `engine/Imprints.cpp` hold 57 built-in sounds. Presets name them by number. A project stores the tone map in full, but the body of a built-in only as 100 plus its number (`Instrument::save()`): a changed or moved body changes saved songs. Append only.

**Never run `tools/bodies.sh`, `tools/bodies_15.sh` or `tools/voices_110.sh` again.** The analysis changed in 1.17, so every preset with Morph would change, and each of the three throws away the blocks that came after its own. `bodies.sh` writes the whole file anew, so `Tables::store()` at its end, the memory of the wavetables, goes too. A new sound gets a script of its own on the pattern of `tools/hits_124.sh`, which appends its block at the end. Once another block follows, that script must not run again either: a second run cuts away everything from its own mark on. Its source must be CC0 or made here, and named in `CREDITS.md`.

## A complete answer or change also covers

- The old length in `lastThen()`, and automation of the list in older projects.
- The whole keyboard, soft to hard, chords, short notes, bends, pedal, mod wheel, release; New sound, Vary and Shape on it.
- How Axechops plays it: as a hand on a guitar or piano, or as a synth.
- All looks, the icon and picture, hints that fit (`dev/fuzz/window.sh`); its Habits part tries only Off and three instruments, so try yours by hand.
- Load, Apple's processors, presets with the owner's yes, their styles and search words.
- Guide, release notes, the count and list of instruments in `README.md`, `CREDITS.md`, website text.
