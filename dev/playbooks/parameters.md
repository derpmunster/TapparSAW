# Parameters and lists of choices

Read this before you add or change anything a host can automate or a project saves. A mistake here damages songs that people have already made.

What is kept: a project stores each parameter by its **position** in `enum Param`, as a number from 0 to 1. Hosts know it by the same position (FL Studio by index, VST3 by ID, which is the index). A choice is stored as **its place between the first and the last of its list**, so the same number means another entry when the list is longer.

**A released parameter keeps its range (`lo`, `hi`), kind and default.** Projects and automation hold the fraction, so another range turns every knob. Built-in presets and shared preset texts hold only what differs from the default, so another default changes all the others. No test guards this.

## Add a parameter

As in `df08eb7` (1.23) and `0d036b1` (1.25).

1. `engine/Params.h`: append to the end of `enum Param`, before `NumParams`, with the version in a comment. Append its row to the end of `kParams[]`. **Its default must be the old sound**, because older projects get the default.
2. `ui/Hints.h`: one line at the end of `kHints[]`, the same position. If you forget it, the last hint is a null pointer and the window falls over when the mouse is on that control (from the code). The compiler says nothing, and `window.sh` misses it for controls that only an instrument shows (tried).
3. The sound, in `engine/Voice.h`, `Synth.h` or `Effects.h`, skipped at its default. Rules: [sound.md](sound.md).
4. `ui/Panel.cpp`: a control in the tall **and** the low window, and `idle()` for when it does nothing. Rules: [window.md](window.md).
5. Decide for each: may New sound use it (`engine/Maker.h`); is it said in the note in words (`engine/Note.h`); does it belong to the player and stay when a preset is picked (`playersChoice()` in `Params.h`); is it a whole number (`isCount()`).
6. `tests/EngineTest.cpp`: that it works, and that its default changes nothing. If no preset uses it, add it to `made[]` in the block "no knob is dead", or that test fails.
7. Guide text for Windows and Mac, release notes.

**Check:** the engine test, above all "every knob does something where it is used" and "a saved project loads back identically"; `bash dev/old.sh v<last release>` ends with "0 not"; `dev/fltest.sh "0 1 2"` and `dev/fuzz/window.sh`.

Never insert, remove, rename or reorder. No test compares the order with a release; those that load `tests/state-*.bin` catch a shift among older parameters.

## Add a choice to a list

Never insert, reorder or remove: both what projects hold and what automation holds would mean another entry. Append at the end, then:

1. The array in `Params.h`. Then **`hi` of every row in `kParams[]` that uses the array**: some rows compute it (`kNumInstruments - 1`, `kNumSyncs - 1`, `kNumTargets - 1`, `kRise`), the others have a plain number. (`kRise` is itself the last LFO wave: after it the three rows need another.) Too small, and nobody can reach the new entry; too large, and it reads past the array.
2. **`lastThen()` in `Params.h`: the length the list had in 1.16.** Projects from 1.17 on say how long their lists were, those up to 1.16 don't. For a list that grows for the first time since 1.16 you must add its old length, or those projects open with other choices. 1.24.0 shipped that fault: 25 of the 34 instruments of 1.16.0 opened as another one (`549b133`).

| Lists | What to do in `lastThen()` |
| --- | --- |
| Filter Type, Instrument, Osc Wave, Stack, LFO Wave, LFO Sync, LFO 2 and 3 Target, Sequencer Rate, Chorus Type, Mod Wheel Target | Nothing, the length of 1.16 is there |
| Sequencer Fill, Noise Type, Cross, a wavetable's Table and Stepped | Nothing, they are younger than 1.16 |
| Distortion Type | `... !(flags & 32) ? kDist112 : 0` becomes `... !(flags & 32) ? kDist112 : !(flags & 256) ? 22 : 0` |
| Delay Time | `count <= SeqKeys ? 8 : 0` becomes `count <= SeqKeys ? 8 : !(flags & 256) ? 9 : 0` |
| Every other list (Arp Order, Drive Type, Tuning, Microphones, Low End Note, Spread, Delay Routing, Delay Filter, Sequencer Keys ...) | In the last branch, `else if (!(flags & 256)) had = ...`, add `p == <Param> ? <how many entries it had> :` |
| A larger whole number (`isCount()`: voices, steps, arpeggio octaves) | The same, with the old last value plus one |

   Give a number only for states without flag 256. For a newer state `lastThen()` must return today's length, or `Instrument::load()` ignores what the state says about itself.
3. What the choice does, wherever its enum is used, and the tables that run beside the list: `kSyncBeats` (LFO Sync), `kPerBeat` (Sequencer Rate; Fill's `kFillLines` in `engine/Voice.h` knows only its present values), `kFillBars` (Fill), `kTuningOffsets` (Tuning), `waveName()` in `ui/Panel.cpp` (waves). `shownAt()` shows the last LFO Sync second in the menu: change it when you add one.
4. **An LFO target** also needs its row in `kTargets[]` (`Params.h`) and its place in `kTargetOrder[]` (`ui/Panel.cpp`). Without the latter it cannot be picked, and "Off" is in the menu twice.
5. `tests/EngineTest.cpp`, in the block on automation clips: add `{256, <Param>, <how many entries it had>}` to `older`. That block does not find a forgotten list by itself (tried).
6. `tests/FakeHost.cpp` writes some choices as fractions of the list's length, for Osc 1 Wave, Osc 2 Wave and LFO 2 Target A (`3 / 5.`, `4 / 6.`, `4 / 28.`): put in the new length.

An entry may stand elsewhere **on screen**: keep it last in the list and change only `shownAt()` in `ui/Panel.cpp`, as LFO Sync and the LFO targets do.

A list holds at most 256 entries: the number of its last one is saved in one byte.

**Check:** the engine test's three blocks on lists: "every list of every version before 1.17 is read by the length it had" fails when step 2 is missing and names the list (tried); "projects with shorter and longer lists find their entries again"; "an automation clip on a list means the same entries in an older project". One by one: `bash dev/enginetest.sh <from line> <to line>`.

## Automation of lists

Each project remembers the lists its clips were made with (`Instrument::hostLast`). Whoever hands a parameter's value to a host or takes one from it goes through `hostSees()`, `toHost()`, `fromHost()` or `byHost()` in `engine/Instrument.h`, never `Synth::get()` and `set()`. The window, presets and Undo go by today's lists.

## A complete answer or change also covers

- Three memories: the project's fraction, the automation's fraction, and the number in presets and shared texts.
- An older version (from 1.17) that meets a new entry takes the list's default.
- FL, VST3, app; tall and low window; three looks; width of words.
- MIDI learn, New sound, Vary, the note in words, search.
- Load, at the default too.
- Guide (its lists of choices), release notes, counts in `README.md`, `dev/ARCHITECTURE.md` for a new flag.
