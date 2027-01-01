# Change how it sounds: the engine

Read this before you touch `engine/`. For new parameters, lists or instruments, first [parameters.md](parameters.md) and [instruments.md](instruments.md).

## Older projects sound the same, to the sample

A project holds its settings, and the engine must play them as it did when they were saved. So a change of sound is **switched**: on for a preset that is picked anew, off for a project saved before.

- The switches are flags in the saved state, set in `Instrument::save()` and read in `Instrument::load()` ([ARCHITECTURE](../ARCHITECTURE.md#saved-state)). `Synth::taps` (flag 128, seen by the voices as `Patch::clean`) means "sounds of 1.17 on". A sound changed today cannot use it, because projects of 1.17 to today have it already: it needs a new parameter whose default is the old sound, or a new flag: a free bit (4096 to 32768), written in `save()`, read in `load()`, switched on in `loadPresetExtras()` and where shared text is read (`engine/PresetFile.h`, beside `taps = true`), and passed to the voices in `Patch`. Older versions pass over it. A line in ARCHITECTURE's table.
- A change that every ear would call a fault (a burst, a hanging note) may go to everyone. Say so in the release notes.
- `polish()` and New sound may change freely: they make new sounds.

**The order: switched off until the owner has heard both** (D5). As with the finer guitar amp of 1.17, `b40704a` then `99a98c3`:

1. Build it beside the old code with a trial switch that is off, is saved nowhere, and is set only by a word in the drafts' changes file (there `Synth::fineAmps` and `Amp=4` in `dev/bench/versions117.h`). `old.sh` still says "0 not".
2. Measure old against new: level, tone, false tones, load.
3. `dev/listening/pairs.py` renders pairs, equally loud ([presets.md](presets.md#new-or-changed-sounds)).
4. Picked: the trial switch goes, and the change hangs on the flag or parameter above. A flag reaches every preset that is picked anew. If the owner refuses some presets, they keep the old sound: then it has to be a parameter, set only in those that were taken.
5. Refused: the code goes, with a line in DECISIONS.

**Check:** the [full set for engine work](build-test.md#the-full-set-for-engine-work). `old.sh` must end with "0 not", also with `WILD=1`; with `LIST=1` every difference needs a reason.

## Rules for code in `render()`

| Rule | Why | Guard |
| --- | --- | --- |
| No allocation, no `std::stable_sort`, no strings. Line lengths are set in `prepare()` | The audio thread must not wait | PlayerTest: "making sound never asks the system for memory". `enginetest.sh` does not run it, see below |
| Whoever sets many knobs at once holds a `Synth::Change` while doing so | Else the old sound bursts through half of the new one, or held keys go silent | "keys held while another preset is picked play on in it" |
| `norm[]` is written only by `Synth::set()`, or `turns` is raised too | Knobs are looked at only after a turn (`atRest`) | none |
| What moves `from[]` towards `target[]` honors `brisk` | A new note must be loud after 2 ms, whatever the host's block | "a line of notes is the same whatever the host's block" |
| Noise, kicks into a resonance and line lengths are weighed by the sample rate | Fitted at 48 kHz, they were 3 to 6 dB off at 96 | `dev/bench/rates117.cpp`, by hand |
| Every stage behind the voices is emptied in `flush()`; a distortion starts with `dType = -1` | A curve's integral isn't 0 at 0: a burst on the first note | "every distortion starts clean after a flush" |
| At most 16 samples (`kStep`) for each call of the effects | Settings change once a step | none |
| Loops keep the order of their operations | Rounding differs, and `old.sh` finds it | `old.sh` |
| After `Simd.h`: `bash dev/arm.sh` | Apple's processors take the other half of the file | `arm.sh`, by hand |

**Ending sound** in `Synth.h`: `kill(i)` one note in 10 ms; `silence()` everything in 5 ms (all sound off); `drop()` at once, when nobody hears it; `flush()` empties the stages after the voices. A phrase on Play outlives `drop()`, not `silence()`.

**More notes than voices:** `quietest()` gives way, held notes count twice, and it fades in one of six extra voices.

**Never regenerate** `Bodies.cpp` or `Imprints.cpp` ([instruments.md](instruments.md#morph-sounds)).

**Compilers:** `near`, `far`, `small`, `interface` and a few more names belong to Windows' headers (`dev/names.py` finds them; `dev/buildfl.sh` runs it). A large array that is `static` in a header is written into the Mac's files once for each processor: put it into a `.cpp`. Never put an `Instrument` (5.8 MB) on the stack: a Windows program has 1 MB.

**Text and files:** `readNumber()` instead of `strtof` or `atof` (a Mac host's language may have a decimal comma), `wholeText()` for names out of files, `cleanName()` for names that become files, `writeFile()` for saving (whole beside the old one, then swapped). No `tolower()`: it goes by the host's language. These are in `engine/Text.h`, `PresetFile.h` and `Files.h`.

**PlayerTest alone,** no Wine, two minutes with building:

```sh
g++ -std=c++17 -O2 -w tests/PlayerTest.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/pt && /tmp/pt | grep -c ^FAIL     # 0
```

**Load:** [measure.md](measure.md). After any change here also `bash dev/toolcheck.sh`: the benches and the reel use the engine, and the tests don't build them.

**Other products copied code from here** (`Simd.h`, `Compressor.h`, `Effects.h` above all): a fix may concern them, see [carry-over.md](carry-over.md).

## A complete answer or change also covers

- Which projects hear it: saved before 1.17, saved by the last release, new; and presets picked anew.
- `old.sh` plain, `WILD=1`, `LIST=1`, and [what it cannot see](measure.md#what-oldsh-cannot-see), phrases above all.
- Mono, Legato, chords, arpeggiator, phrases and MPE; Stop, a change of preset under held keys, an export at another sample rate.
- Load, Apple's processors, the picture in the window that shows this sound.
- The owner's ears before a preset sounds different; release notes and guide.
