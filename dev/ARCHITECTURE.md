# Architecture

The parts, how notes and sound flow, and what the parts promise each other. Read it before you change code you do not know. Steps are in the [playbooks](playbooks/), reasons in [DECISIONS](DECISIONS.md).

## Parts

| Path | What |
| --- | --- |
| `engine/Params.h` | **The** table of parameters: `enum Param`, `kParams[]`, every list of choices, `lastThen()` |
| `engine/Synth.h` | The whole synth: who takes which voice, strums, the player of Axechops, arpeggiator, knobs and LFOs, change of sound, `render()` |
| `engine/Voice.h` | One note: oscillators, `Filter`, envelopes, the pattern's steps |
| `engine/Effects.h`, `Compressor.h`, `Rotary.h`, `LowTone.h` | Effects with the guitar amps, the compressor, the rotary speaker, the Low end. Distortion types share curves in `shape()` and its integral `shapeF()`: Warm with Overdrive, Tube with the four amps. Overdrive keeps its lows clean, Transformer drives only them |
| `engine/Models.h` | The real instruments: table `kModels[]`, families. Sounds in `Piano.h`, `Guitar.h` and its parts, `FmTone.h`, `Organ.h`, `Clav.h`, `StageGrand.h` |
| `engine/WaveTable.h`, `Tables.h`, `ChipWaves.h`, `Vowels.h`, `Cycle.h` | Waves: saws without false tones, moving wavetables, chip and vowel waves, a wave out of a recording |
| `engine/Imprint.h`, `Body.h`, `Imprints.cpp`, `Bodies.cpp` | Morph: a recording's tone map and the body that rings. `Bodies.cpp` also holds `Tables::store()`, the wavetables' memory |
| `engine/Chops.h`, `ChopHands.h`, `ChopGuitarist.h`, `ChopPiano.h`, `ChopTurns.h`, `ChopTime.h`, `ChopMidi.h` | Axechops: phrases, and the hands that play them |
| `engine/Instrument.h` | A synth with everything a project saves: `save()`, `load()`, the lists a host knows |
| `engine/Presets.h`, `PresetFile.h`, `Browse.h`, `Note.h`, `Maker.h` | Presets; files and text; search and tags; the note in words; New sound, Vary, Polish |
| `ui/Panel.cpp` | The whole window. `Hints.h` its texts, `Skins.h` its colors, `Controls.h` controller layouts |
| `ui/PlatformWin.cpp`, `ui/PlatformMac.mm` with `MacGdi.h` | Window system: GDI+ on Windows, AppKit under the same calls on the Mac |
| `fl/`, `vst3/`, `app/` | Thin wrappers: FL's SDK, Steinberg's SDK (no JUCE), the Windows app |
| `tests/` | EngineTest, PlayerTest, and pretend hosts: `FakeHost.cpp` (FL), `Vst3Host.cpp`, `MacHost.mm`, `AppTest.cpp` |
| `installer/`, `dev/`, `tools/` | Installers; notes, build scripts and benches; what makes presets, phrases and reels |

`engine/` knows no plugin type, so tests and tools build without an SDK.

## From a key to the output

The wrapper calls `noteOn()` or `noteOnAt()`, then `setInput()` for a note's pitch, pan, volume and Mod X and Y, `byHost()` for knobs, `setTransport()` for the song, and `render()`.

In `Synth::block()`, up to 512 samples, in steps of 16 (`kStep`):

1. `control()` works out the settings of each step: knobs that glide, LFOs, mod wheel.
2. Voices, side by side: 48 for the host's keys, 16 for phrases, 12 for a strummed chord's other strings, 6 that fade out.
3. The piano's case, or the guitar's box and open strings, once for all voices.
4. For each step: Morph, Morph's body, the effects in the user's order, the Low end, Volume with an LFO on Output.
5. Shape's tilt and width, Mono low, nothing below hearing, `hold()` as the last limit. Then the fade from one sound to the next.

## Threads

| Thread | May |
| --- | --- |
| The host's audio thread | `render()`: no allocation, no files |
| The window's | Everything else. Knobs and pictures cross over as atomics |
| `engine/Workers.h` | Helpers that render voices, only when a sound needs more than 6 % of a core |
| Maker's (`make()` in `ui/Panel.cpp`) | New sound, Vary and Polish on an instrument of its own; the result comes in as one step |

Notes, state and render are held apart by a lock in each wrapper: a recursive mutex in FL and VST3, a plain one in the app. The audio thread takes it too. FL's `Voice_Kill` is called outside it.

## Saved state

`Instrument::save()` writes: head with the number of parameters and flags; name; every parameter as 0 to 1 by position; drawn waves 1 and 2; steps; Morph's tone map; order of effects; drawn wave 3; Morph's body (a built-in one as 100 plus its number, others in full); the lengths of all lists ("LST1", and "HST1" for a host with older ones); Axechops at the very end. Newer parts stand at the end with a size and a mark, so older versions pass over them. Never change what is there; add in the same way.

| Flag | Says |
| --- | --- |
| 1, 4, 1024 | Multicore, controller knobs mapped, MPE: the project's own |
| 2 | Pitch envelope as before 1.4 (`Synth::leaning`) |
| 8, 16, 32, 64, 256 | Saved by 1.10, 1.12, 1.13, 1.16, 1.17 or later: how long the lists were |
| 128 | Plays as sounds of 1.17 on (`Synth::taps`, `Patch::clean`) |
| 512 | FL's velocities read right (1.16) |
| 2048 and the upper 16 bits | Where Cutoff stood when the sound was loaded (`Synth::home`, after 1.20) |

A preset file is such a state plus its description. A preset as text holds choices by number.

## Generated files: never edit by hand

| File | Written by |
| --- | --- |
| `engine/PresetTags.h` | `tools/tags_15.py` |
| `engine/PresetCharacter.h` | `tools/character_111.py` |
| `engine/ChopLibrary.h` | `tools/chops_112.py` |
| `engine/LickLibrary.h` | `tools/licks_116.py`, from `licks_116.txt` and `keys_116.txt` |
| `engine/ModelSpectra.h` | `tools/spectra_111.py` |
| `engine/Bodies.cpp`, `engine/Imprints.cpp` | `tools/bodies.sh` and others. **Never again**, see [instruments](playbooks/instruments.md#morph-sounds) |
| `ui/FontData.h`, `ui/Wordmark.h` | `tools/font_113.py`, `tools/wordmark_113.py` |
| `installer/tapparsaw/*.png`, `app/TapparSAW.ico` | `installer/tapparsaw/art.py`, `tools/app_icon.py` |
| `vst3/Snapshots/` | `bash dev/pictures/guide.sh <folder> snapshot` |

`engine/Presets.h` is written by `tools/sounds_117.py` and is itself the master copy.
