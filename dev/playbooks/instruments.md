# Instruments, filters, effects, Morph sounds

Read this to add one of them, or to change how a guitar, bass or piano sounds. The lists they stand in: [parameters.md](parameters.md#add-a-choice-to-a-list), which binds here too.

## Add an instrument

As in `0d036b1` (organ, a family of its own) and `0925190` (clav, electric grand, electric sitar).

1. `engine/Params.h`: its name at the end of `kInstruments`. `hi` and `lastThen()` need nothing more.
2. `engine/Models.h`: `M...` at the end of `enum ModelId`, its row at the end of `kModels[]` (family, six knob names, their roles, their defaults). The `static_assert` names the last model: change it.
3. The sound in a header of its own (`Clav.h`, `Organ.h`), called from `strike` and `render` in `Models.h` by family. A new family also needs its word in `kFamilies[]`.
4. `ui/Panel.cpp`, `instrumentMenu()`: its place in a group. **Without it nobody can pick it.** `ui/Hints.h`: hints for its six knobs by family and knob name.
5. `engine/Browse.h`: words people type for it (`kOtherWords`); its presets' styles by hand in a `tools/tags_<version>.py` ([presets](presets.md#new-or-changed-sounds)): `MODEL_LIKE` in `tools/tags_15.py` ends at the Banjo, and the script stops at a newer instrument without them.
6. A bench in `dev/bench/`, a block in `tests/EngineTest.cpp`, sources of what was measured in `CREDITS.md`.

`InsModel` counts from 0, and 0 is Off: Organ is 36. A draft that counted from 1 played another instrument, and a number past the end is quietly the last one.

Brass, bowed strings and woodwinds (12 to 24) left the menu in 1.18; their models stay for older projects (`heldModel()`). Do not remove or offer them.

**Check:** engine test; `dev/old.sh`: every older preset the same to the sample; load of a chord ([measure.md](measure.md)); then test sounds for the owner ([presets.md](presets.md)).

## Add a filter type, distortion, chorus type or wave

Append to the list, then the sound: filters in `engine/Voice.h` (`Filter`), effects in `engine/Effects.h`, drawn waves in `engine/Presets.h` (`presetWave()`, numbers are saved in presets: append), wavetables in `engine/Tables.h`. Four notes go through a filter side by side and must stay equal to one alone.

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

`engine/Bodies.cpp` and `engine/Imprints.cpp` hold 57 built-in sounds. Projects and presets name them by number: append only.

**Never run `tools/bodies.sh`, `tools/bodies_15.sh` or `tools/voices_110.sh` again.** The analysis changed in 1.17, so every preset with Morph would change, and each of the three throws away the blocks that came after its own. A new sound gets a script of its own on the pattern of `tools/hits_124.sh`, which appends its block at the end and replaces only that one. Its source must be CC0 or made here, and named in `CREDITS.md`.
