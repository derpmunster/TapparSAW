# TapparSAW 1.23: the analog version

**History, never required reading.** 1.23, analog. What holds now: `dev/ARCHITECTURE.md`, `dev/TRAPS.md`, `dev/playbooks/`. Topics: `dev/INDEX.md`.

The owner's picks and the build prompt: a Claude Doc (the owner has it) (tab "Build prompt"). 2026-12-29 02:15 UTC, on the card "Start building, with the Moog, Korg and Roland sounds first?": "Yes, analog first". This version is rows 2, 4 and 11 to 18; Digital (1, 6, 8, 19, 20) and Keys (3, 5, 7, 9) follow. Branch `claude/project-thread-5ipa0n`, from `tapparsaw-1.17` at 60a26b3.

## The engine (done, tested)
Appended parameters: `CrossMode`, `CrossAmt`, `CrossEnv`, `HpReso`, `FFeed`, `ArpRotate`; LFO target `TCross`. All 1,487 presets play as in 1.22.0 to the sample (`dev/old.sh v1.22.0`). Engine test 346 passed (337 before).
- **Cross** (`crossed()` in `Voice.h`), Osc 2 only. Sync: the note leads, copy by copy, and the ratio is 2^(4 x Amount), held under .2 cycles a sample. Every sample is worked out from the leader's phase alone, each jump near it rounded by its true height. Ring: one Osc 1 at full level, whatever its Level says, times Osc 2, at twice the sample rate. Cross mod: a sine at Osc 1's pitch moves Osc 2's phase (0 to 1 cycle, Amount squared).
- Measured by `dev/bench/cross123.cpp`: false tones under 12 kHz at -53 dB or better in Sync and -57 in Ring, C2 to C6 (a Triangle at 100 % on C6: -39). Cross mod with Saw or Pulse is -61 or better up to C4, but -39 to -54 at 70 % and up on C6. Two waves in step in Ring, both triangles, are 5.7 dB softer; a fifth apart they are not.
- CPU of Osc 2 with seven voices: Saw .26 % of a core without, .43 in Sync, .35 in Ring, .41 in Cross mod.
- **Hi-pass resonance** (`peak()`): in front of the filter, only the peak that the plain Hi-pass (still behind the filter) lacks, so it grows from nothing. Sings at the top, clipped in the loop.
- **Feedback** (`Filter::Feed`): the output, through a soft limit, into the input. What it adds to the level is measured note by note and taken off. Against more Drive with Thick 24 LP it is another thing: it lifts the lows and softens the resonance, Drive lifts the highs. `dev/bench/filter123.cpp`: within 3.5 dB. The Acid filter gets 40 % of it, or its resonance motorboats.
- **Rotate** (`nextSolo()`, `Voice::solo`): each arpeggio note has one oscillator or the sub, as loud as all together; noise, instrument and Morph play on every note.

## Window
Cross is a list in Osc 2's title row ("No cross" when off); Amount and Envelope appear under a lower wave picture only while it is on. The filter has two rows of five knobs (Reso, Feedback, Drive, Hi-pass, HP res / Env, Velocity, Key, LFO amt, LFO: the long words stand between short ones, or they run into each other). Rotate stands before Hold in the arpeggiator.

## First test sounds
Round `2026-12-29-analog-one` on the listening page since 02:46 UTC 2026-12-29: 18 sounds, texts in `dev/run-123/first.txt` and `first-page.txt`, written by `tools/first_123.py` (its output goes there). Waits for the owner's Good, Nearly or No. The page has 504 of 512 files (live version 1798512399-91bf); the two rounds of leads of 2026-12-25 came off, copies in the project's listening-archive.

**Answered 09:46 UTC 2026-12-29:** 17 of 18 Good (Glass Relay "really nice FM sound"). Clang Report nearly: "Maybe a bit too distorted/granular sounding, tone down the FM a bit and clean it up". The 17 go into `engine/Presets.h` together with the next picks (`tools/take_117.py dev/run-123/first.txt dev/run-123/first-page.txt --level ...`).

## The other 107, and Clang Report again
Five rounds on the listening page since 10:00 UTC 2026-12-29 (live version 1798538397-035e, 502 of 512 files): `2026-12-29-analog-sync` 18, `-ladder` 19, `-twin` 24, `-big` 24, `-june` 23. Written by `tools/analog_123.py` into `dev/run-123/analog-*.txt`. The rounds chip-two, chip-three and chip-rough came off; they are answered and can be rendered again from `dev/run-117/chip-*.txt`.
- The owner's rule since 09:46 UTC that day: learn a sound from many recordings together, never from one. For the three-oscillator ladder sounds: WaivOps SYN-SE1 (zenodo 13993751, CC BY 4.0, 40 sounds, 25 keys each), measured by `dev/bench/learn123.py`; nothing of it ships. In common: up at 20 to 30 ms, a first moment much brighter than our drafts had, partials that beat less, sides 5 to 14 dB under the middle. The basses follow that part of the way (the Cutoff's range and the owner's Low end come first). For the other synths no set of free recordings was within reach of this workspace's network (Wikimedia Commons refused the searches as too many), so those come from documents about how they are built.
- Measured: `cutoff117` (down .35 or more; no loudness step over 6 dB but Whistle Stop 6.3, Acid Cousin 7.4 and the two effects), `loud117`, `clean117`, `edges117`, `alike117` (nearest neighbor 3 dB or more away).

**Answered 10:15 UTC 2026-12-29:** 102 of the 108 good. Four nearly, each with "let's highllight the sound charesteristic a bit more": Clang Report, Arena Tear, Flint Tongue, Glass Orbit. Night Drive Sequence nearly: "a bit higher floor for the cutoff lfo". Hacker Bass: "change the sequence, if this is not going in, sound is good to go"; the sequence was only the page's phrase, so the sound went in as it was. Circuit Choir has no answer.

## The five again, two ways each
Round `2026-12-29-analog-two` (10:17 UTC), written by `tools/analog_two_123.py`. Answered 10:29 UTC: Clang Report "Much more" (sines, Amount 33 %, Envelope 42 %), Arena Tear, Flint Tongue and Glass Orbit "A little more", Night Drive Sequence "Higher floor" (the slow wave turns between about 560 Hz and the old top).

## In the synth
124 presets, subcategory **Analog**, 1,610 in all: `dev/run-123/taken-123.txt` (made by `take_117.py --level`, put in by `sounds_117.py`, which now also marks an arpeggio without a pattern as one that plays by itself). Styles in `tools/tags_123.py`. Circuit Choir is **not** in. West Side Whistle, Patch Cable Bass, Dusty Fifths and Tag Team have their oscillators turned up by 2.5 to 3.5 dB against the page, because Volume ends at 12. The search finds the subcategory also under "vintage" and what players type for the old synths (`kOtherWords`).

## The reel
`tools/site_123.txt`, 29 sounds in 4:53, on the listening page since 10:48 UTC (round `2026-12-29-reel-123`, live version 1798542977-a58e, 508 of 512 files). The owner, 12:06 UTC: "good to go, let's remember the reel is a video deliverable always now". So a reel goes to the owner as its two videos from now on, also for approval.

## Checks for this version
Engine test 347 passed. `dev/old.sh v1.22.0`: 1,487 the same to the sample (run again after the Play on click fix). `dev/speed.sh v1.22.0`: no heavier (1.51 % of a core for a chord, 1.74 before). `dev/fuzz/window.sh`, `hosts.sh`, `paint.sh`: 0 failed. `dev/fuzz/run.sh` found that Ring's own oscillator was only filled for its first copy while `render()` works on four: a read past a table, silent and now gone (`Osc o{}`). Its Undo part counted Axechops going on or off as no change (1.22 the same): the tool's mistake, corrected. GitHub's build of bf010c4 (run 52508199905): Windows, Mac, real hosts, zips and installers green. A trial run of both videos looked right. Guide pictures taken 11:10 UTC, in the project's files under `tapparsaw-1.23/pictures` (`cross` and `rotate` are new in `dev/pictures/guide.sh`).

## Play on click, after the first draft
The owner's first draft (64ca7ce, 12:45 UTC) kept quiet when a preset was clicked while the one before it still rang out: `tryRow` asked `ringing()`, which counts releases. `dev/bench/click123.cpp` walks down the whole list with a click each few seconds: 194 of 1,610 clicks were silent (12 %), now none. The rule is `Synth::played()`: a key is held, or the song or an arpeggio on Hold plays; the Browser's own note and what rings out don't count. The Browser's note also no longer stays latched when the preset's arpeggio is on Hold (`hearOff`). Checked in the engine test and, with real clicks, in `tests/FakeHost.cpp`. Only Brass Ascent, a riser, starts so softly that a click may seem silent.

## Next
1.23.0 was published on 2026-12-29 at 13:37 UTC (commit 61ef2cd, run 52526826524; the eight public files are the checked ones). Next come Digital (FM basses and bells, moving wavetables, the orchestra hit, the two digital synths) and Keys (drawbar organ with a rotary speaker, clav, electric grand, electric sitar), when the owner asks. If the owner says that a click in the Browser is still silent, begin with `Synth::played()` and `dev/bench/click123.cpp`. Wine and ziglang install here: `apt-get install wine wine64 imagemagick xvfb gnustep-devel gobjc++`, `pip install ziglang --break-system-packages`, `cmake -P fetch_sdk.cmake` (then delete `fpsdk*` from the root). Don't run a test that measures time (`fltest.sh`: "the open window draws only what moves") beside others: it fails on a busy machine.
