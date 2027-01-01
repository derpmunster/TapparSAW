# Parameters and lists of choices

Read this before you change anything a host can automate or a project saves. A mistake damages people's songs.

A project stores each parameter by its **position** in `enum Param`, as a number from 0 to 1. Hosts know it by the same position. A choice is stored as **its place between the first and the last of its list**, so in a longer list the same number means another entry.

**A released parameter keeps its range (`lo`, `hi`), kind and default.** Projects and automation hold the fraction, so another range turns every knob. Presets and shared texts hold only what differs from the default, so another default changes the rest. No test guards this.

## Add a parameter

As in `df08eb7` (1.23) and `0d036b1` (1.25).

1. `engine/Params.h`: append to the end of `enum Param`, before `NumParams`, with the version in a comment. Append its row to the end of `kParams[]`. **Its default must be the old sound**, because older projects get the default. `Kind`: `Percent` 0 to 1, `Bipolar` -1 to 1, `Log` for Hz and rates (`lo` above 0), `Square` from exactly 0 with a fine bottom, `Time` for envelopes, `Linear` for the rest.
2. `ui/Hints.h`: one line at the end of `kHints[]`, the same position. Forgotten, the window crashes when the mouse is on that control. The compiler says nothing, and `window.sh` misses it for controls that only an instrument shows (tried).
3. The sound, in `engine/Voice.h`, `Synth.h` or `Effects.h`, skipped at its default. Rules: [sound.md](sound.md).
4. `ui/Panel.cpp`: a control in the tall **and** the low window. Rules: [window.md](window.md).
5. By name into `idle()` there and `partOf()` in `engine/Maker.h`: both go by ranges, which a parameter at the end falls out of. Then it is never drawn quiet, and New sound does not take it over from a preset.
6. Decide for each: may New sound use it; is it said in the note in words (`engine/Note.h`); does it belong to the player and stay when a preset is picked (`playersChoice()` in `Params.h`); is it a whole number (`isCount()`).
7. `tests/EngineTest.cpp`: that it works, and that its default changes nothing. If no preset uses it, add it to `made[]` in the block "no knob is dead", or that test fails.
8. Guide text for Windows and Mac, release notes.

**Check:** the [full set for engine work](build-test.md#the-full-set-for-engine-work), above all "every knob does something where it is used" and "a saved project loads back identically".

## Add a choice to a list

Never insert, reorder or remove. Append at the end, then:

1. The array in `Params.h`. Then **`hi` of every row in `kParams[]` that uses the array**: some rows compute it (`kNumInstruments - 1`, `kNumSyncs - 1`, `kNumTargets - 1`, `kRise`), the others have a plain number. (`kRise` is itself the last LFO wave: after it the three rows need another.)
2. **`lastThen()` in `Params.h`: the length the list had in 1.16.** Projects from 1.17 on say how long their lists were, those up to 1.16 don't. For a list that grows for the first time since 1.16 you must add its old length, or those projects open with other choices. 1.24.0 forgot one ([T1](../TRAPS.md)).

| Lists | What to do in `lastThen()` |
| --- | --- |
| Filter Type, Instrument, Osc Wave, Stack, LFO Wave, LFO Sync, LFO 2 and 3 Target, Sequencer Rate, Chorus Type, Mod Wheel Target | Nothing, the length of 1.16 is there |
| Sequencer Fill, Noise Type, Cross, a wavetable's Table and Stepped | Nothing, they are younger than 1.16 |
| Distortion Type | `... !(flags & 32) ? kDist112 : 0` becomes `... !(flags & 32) ? kDist112 : !(flags & 256) ? 22 : 0` |
| Delay Time | `count <= SeqKeys ? 8 : 0` becomes `count <= SeqKeys ? 8 : !(flags & 256) ? 9 : 0` |
| Every other list (Arp Order, Drive Type, Tuning, Microphones, Low End Note, Spread, Delay Routing, Delay Filter, Sequencer Keys ...) | In the last branch, `else if (!(flags & 256)) had = ...`, add `p == <Param> ? <how many entries it had> :` |
| A larger whole number (`isCount()`: voices, steps, arpeggio octaves) | The same, with the old last value plus one |

   All this only for states without flag 256. For newer ones `lastThen()` must return today's length, or `Instrument::load()` ignores what the state says about itself.
3. What the choice does, and every place that knows the list's length, order or last entry. Search for the parameter, its array, its enum's names and constants:

```sh
grep -rnE --include=*.h --include=*.cpp --exclude=Presets.h '\b(DlTime|kTimes|kFreeTime)\b' engine ui fl vst3 app tests
```

   - Comparisons: `div >= kFreeTime` (`Effects.h`) takes all after Free for Free. Plain numbers too: `type >= 15` in `Note.h`.
   - Tables beside it, also inside functions: `beats[8]` (`Effects.h`, Delay Time), `kSyncBeats`, `kPerBeat` (Sequencer Rate), `kFillLines` and `kFillBars` (Fill), `kTuningOffsets`, `waveName()` in `Panel.cpp`, words in `Note.h`.
   - A plain 1 that means "the last entry": `freeTime()` in `Panel.cpp`.
4. **An LFO target** also needs its row in `kTargets[]` (`Params.h`) and its place in `kTargetOrder[]` (`ui/Panel.cpp`). Without the latter it cannot be picked, and "Off" is in the menu twice.
5. `tests/EngineTest.cpp`, in the block on automation clips: add `{256, <Param>, <how many entries it had>}` to `older`. That block does not find a forgotten list by itself (tried).
6. `tests/FakeHost.cpp` writes some choices as fractions of the list's length, for Osc 1 Wave, Osc 2 Wave and LFO 2 Target A (`3 / 5.`, `4 / 6.`, `4 / 28.`): put in the new length.

An entry may stand elsewhere **on screen**: keep it last in the list and change `shownAt()` in `ui/Panel.cpp`. That alone is enough only for LFO Sync (its last entry stands second: change that when you add one) and the LFO targets. For another list `wheel()` needs it too, or the mouse wheel steps in saved order: see its `isSync(p) || isTarget(p)`. Waves and instruments have menus of their own (`waveMenu()`, `instrumentMenu()`).

A list holds at most 256 entries: its last one is saved in a byte.

**Check:** the [full set for engine work](build-test.md#the-full-set-for-engine-work), above all the engine test's three blocks on lists: "every list of every version before 1.17 is read by the length it had" fails when step 2 is missing and names the list (tried); "projects with shorter and longer lists find their entries again"; "an automation clip on a list means the same entries in an older project".

Hosts go by the lists a project's clips were made with ([hosts.md](hosts.md#for-all-three)); the window, presets and Undo by today's.

## A complete answer or change also covers

- Three memories: the project's fraction, the automation's fraction, and the number in presets and shared texts.
- An older version (from 1.17) that meets a new entry takes the list's default.
- FL, VST3, app; tall and low window; three looks; width of words.
- MIDI learn, New sound, Vary, the note in words, search.
- Load, at the default too.
- Guide (its lists of choices), release notes, counts in `README.md`, `dev/ARCHITECTURE.md` for a new flag.
