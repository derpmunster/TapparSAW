# The wrappers: FL Studio, VST3, the app

Read this before you touch `fl/`, `vst3/`, `app/` or how notes and automation reach the engine. The pretend hosts in `tests/` speak as the real ones do; when you learn something about a real host, teach it to them first.

## For all three

- A value to or from a host goes through `hostSees()` and `byHost()` of `engine/Instrument.h`, not `Synth::get()` and `set()`: a project remembers the lists its automation was made with. Guard: "an automation clip on a list means the same entries in an older project", and one test in FakeHost and Vst3Host each.
- A new way for the host to move a knob calls `bySong()`; a turn in the window calls `byHand()`. Undo leaves alone what the song moves.
- The transport goes in by `setTransport()`; the host's Stop ends a phrase on Play (`hostStopped()`).
- The plugin must go on when no notes come: a phrase on Hold, Play in the window. So FL's Smart disable leaves it alone (`FPF_CantSmartDisable`), and the VST3's tail is endless.

## FL Studio (`fl/TapparSAW_FL.cpp`)

The owner plays this one. Each note is a voice of FL's with its own pitch, pan, volume, Mod X and Mod Y.

| The number | What it is |
| --- | --- |
| `InitLevels.Vol` | A level on a curve, not the velocity: 1 at velocity 100, 2.05 at 128. `velocityOf()` turns it back. Projects from before 1.16 keep the wrong reading (flag 512) |
| `InitLevels.Pitch` | Counted from C0, in cents |
| `FinalLevels.Pitch` | Counted from C5 (`kC5`), in cents |
| Note volume to the piano roll | A float from 0 to 1, though the SDK's header says int |
| Knob values | 0 to 65,536 (`kScale`). To Dispatcher 50 (finer numbers, 0 to 2^30) we answer 0. Answer 1 only if you read 2^30, never go by the host's version: that nearly shipped every automated knob stuck at its bottom |

`Voice_Kill` is called outside our lock: FL calls back into the plugin from it.

**Check:** `bash dev/fltest.sh "0 1 2"`, `bash dev/machost.sh`, `bash dev/fuzz/hosts.sh`.

## VST3 (`vst3/TapparSAW_VST3.cpp`)

- Parameter IDs are positions in `enum Param`. Other controls begin at 1000 (`kBend`), 2000 (`kCC`) and 2200 (`kFinger`), so parameters may be appended.
- **`kUID` never changes:** projects find the plugin by it. The pictures in `vst3/Snapshots/` carry the ID in their names, so `tests/OpenTest.cpp` fails if it alone changes.
- What you read from `processContext` must be asked for in `initialize()` (`processContextRequirements`), or a host may leave it out. `tests/Vst3Host.cpp` leaves out what was not asked for.
- Automation points count at their own samples; a moving knob splits the block into pieces of 128. What the window turned comes back a block later and is passed over once (`ours()`).
- MPE comes channel by channel through 45 hidden parameters (`engine/Fingers.h`). Not tried in the real Live.

**Check:** `bash dev/vsttest.sh` (validator 47 of 47), `bash dev/realhosts.sh`, `bash dev/fuzz/hosts.sh`.

## The app (`app/`, Windows only)

`Player.h` is the MIDI side and portable, `Standalone.cpp` the audio output. Windows does not say when an output is free again: the app tries every two seconds. A key struck more than .3 s ago is passed over. The computer keyboard plays only where no text box has the keys.

**Check:** `bash dev/apptest.sh`.

## Wine forgives, Windows does not

Freed memory, a full stack and wrong clipping pass under Wine and crash or show on real Windows. Before a release and after work on windows or memory, run the tests alone on GitHub's machines with `inputs[look]` ([build-test.md](build-test.md#github)): `plain`, `walls`, `pictures`, `mac-walls`, `mac-pictures`.

## A complete answer or change also covers

- The same case in all three wrappers, or why it is only one's.
- Playing, stopped, exporting offline, the song looping; blocks of odd length, another sample rate.
- Automation in a project from 1.16, saved again; Undo beside automation.
- Slides and per-note values in FL; note expression, MPE and the pedal in VST3; two plugins open at once.
- The lock: nothing calls the host while it is held.
- The behavior taught to the pretend host with a test; what only the owner can try in the real FL Studio, as a line in the release's test list.
