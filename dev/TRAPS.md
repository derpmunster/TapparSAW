# Traps

What went wrong before, or would, by how it shows. Search for your symptom. "Found" names the commit or note.

## Saved projects

**T1. An old project opens with another instrument, filter or type.** A list has grown and `lastThen()` does not know how long it was in 1.16. 1.24.0 did this to projects of 1.16.0; 1.25.0 mended it, but a project saved again in 1.24.0 keeps the wrong one. See [parameters](playbooks/parameters.md#add-a-choice-to-a-list). Guard: "every list of every version before 1.17 is read by the length it had". `549b133`.

**T2. A draft plays another instrument than it names.** `InsModel` was counted from 1, or a number past the end became the last entry. `dev/listening/pairs.py` and `dev/bench/versions117.h` stop at that now. `dev/LEDGER-124.md`.

**T3. Projects with a piano part play another one.** A lick was added at the end of `tools/licks_116.txt`: the piano parts stand behind the licks and move. Not released so far. See [presets](playbooks/presets.md#phrases-and-licks). The engine test does not notice; `old.sh` over all presets does (tried).

**T4. An LFO target cannot be picked, and "Off" is in its menu twice.** Its row in `kTargetOrder[]` (`ui/Panel.cpp`) is missing. From the code.

## Sound

**T5. A burst on the first note after Stop.** A distortion's curve integral is not 0 at 0. `flush()` sets `dType = -1`. Guard: "every distortion starts clean after a flush". `e88e002`.

**T6. Clicks when a filter type or a preset changes under a held note.** The new filter ran on the old one's state: crossfade (`Voice::change`). A whole new sound comes in under a `Synth::Change`. Guard: "changing a wave, the filter or the EQ under a held note does not click".

**T7. A phrase loses or doubles its first stroke.** The host's clock lay between two samples. `chopDue()`; guard: "a phrase that starts over plays every stroke, and each once".

**T8. A sound is clean at first and rough after seconds.** Echoes pile up in a pattern. Measure with `LONG=13` in `dev/bench/loud117.cpp`.

**T9. A filter wave cannot be heard.** A big filter envelope opens it at each stroke anyway, or an amp behind it has its own presence. Smaller envelope; put the LFO on Drive.

**T10. Nothing happens after `norm[]` was written.** Knobs are looked at only after a turn: use `Synth::set()`, or raise `turns`.

**T11. The Mac's files are megabytes larger.** A large static array in a header is written once for each processor. Put it into a `.cpp`. `dev/LEDGER-125.md`, "A smaller Mac file".

**T12. A loop over an engine's constant freezes the window.** Panel had a name of its own for something else (`kBars`), and its own won. Look for the name in `ui/Panel.cpp` first.

## Hosts

**T13. In FL every note is at full strength, or notes in the piano roll are silent.** `InitLevels.Vol` is a level, not a velocity; note volume to the piano roll is a float from 0 to 1. [hosts](playbooks/hosts.md).

**T14. Automation in FL stays at the bottom.** 2^30 was read without having said yes to Dispatcher 50. Nearly shipped in 1.17: [D32](DECISIONS.md).

**T15. A second preset picked quickly has knobs of the first (VST3).** The host sends back what the window turned: `tell()`, `ours()`.

**T16. A crash on real Windows, none under Wine; or the engine test on GitHub's Windows ends early without a FAIL line.** The stack: 1 MB there, and an `Instrument` has 5.8, so make it with `std::make_unique`. `bash dev/enginetest.sh` has the same limit and says "a process stopped with exit ..."; a plain g++ program has not. Or memory used after its end: the look `walls` ([build-test](playbooks/build-test.md#github)).

**T17. The host crashes when its window closes under an open menu.** `PanelGone` was caught on its way out. [window](playbooks/window.md).

**T18. No value can be typed on a Mac.** `selectText:` after `makeFirstResponder:` ends the typing. GNUstep does not show it.

**T19. The Mac plugin needs a newer macOS than promised.** `CMAKE_OSX_DEPLOYMENT_TARGET` must stand before `project()`. 1.10 to 1.13 needed macOS 26. CI checks it now.

## Tools and tests

**T20. `python3 dev/counts.py` stops with "found 0 places".** Broken since 1.18: it looks for sentences that are gone. It sets the numbers in `README.md` and `dev/release-notes.md` and then stops; up to 2026-12-31 it also wrote today's number into notes on 1.17. Set the numbers by hand, `dev/check_docs.py` compares them.

**T21. All presets have more hall, or presets lost what they had.** An old preset script ran again. The list of scripts that must not: [presets](playbooks/presets.md).

**T22. Window tests click beside everything.** A picture run left Wine's window at 150 %. `fltest.sh` and `wintest.sh` set it back.

**T23. Only "multicore is faster" or "draws only what moves" fails.** They measure time and the machine was busy. Run them alone.

**T24. GitHub's run says "failure", no test failed.** No Apple Silicon machine was free for `setup-mac-silicon`.

**T25. A build tests what it did before your change.** The compile failed quietly. The scripts delete the old program first; keep that in a new one.

**T26. An older tool looks for a preset that is not there.** Six presets were respelled in 1.19 (`nameNow()`), and 166 brass, woodwind and string presets left in 1.18.
