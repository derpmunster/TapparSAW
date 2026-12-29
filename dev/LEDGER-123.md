# TapparSAW 1.23: the analog version

The owner's picks and the build prompt: https://claude.ai/artifact/9WDsja78YM1eKvVYyyNbX2 (tab "Build prompt"). 2026-12-29 02:15 UTC, on the card "Start building, with the Moog, Korg and Roland sounds first?": "Yes, analog first". This version is rows 2, 4 and 11 to 18; Digital (1, 6, 8, 19, 20) and Keys (3, 5, 7, 9) follow. Branch `claude/project-thread-5ipa0n`, from `tapparsaw-1.17` at 60a26b3.

## The engine (done, tested)
Appended parameters: `CrossMode`, `CrossAmt`, `CrossEnv`, `HpReso`, `FFeed`, `ArpRotate`; LFO target `TCross`. All 1,487 presets play as in 1.22.0 to the sample (`dev/old.sh v1.22.0`). Engine test 346 passed (337 before).
- **Cross** (`crossed()` in `Voice.h`), Osc 2 only. Sync: the note leads, copy by copy, and the ratio is 2^(4 x Amount), held under .2 cycles a sample. Every sample is worked out from the leader's phase alone, each jump near it rounded by its true height. Ring: one Osc 1 at full level, whatever its Level says, times Osc 2, at twice the sample rate. Cross mod: a sine at Osc 1's pitch moves Osc 2's phase (0 to 1 cycle, Amount squared).
- Measured by `dev/bench/cross123.cpp`: false tones under 12 kHz at -53 dB or better in Sync and -57 in Ring, C2 to C6 (a Triangle at 100 % on C6: -39). Cross mod with Saw or Pulse is -61 or better up to C4, but -39 to -54 at 70 % and up on C6. Two waves in step in Ring, both triangles, are 5.7 dB softer; a fifth apart they are not.
- CPU of Osc 2 with seven voices: Saw .26 % of a core without, .43 in Sync, .35 in Ring, .41 in Cross mod.
- **Hi-pass resonance** (`peak()`): in front of the filter, only the peak that the plain Hi-pass (still behind the filter) lacks, so it grows from nothing. Sings at the top, clipped in the loop.
- **Feedback** (`Filter::Feed`): the output, through a soft limit, into the input. What it adds to the level is measured note by note and taken off. Against more Drive with Thick 24 LP it is another thing: it lifts the lows and softens the resonance, Drive lifts the highs. `dev/bench/filter123.cpp`: within 3.5 dB. The Acid filter gets 40 % of it, or its resonance motorboats.
- **Rotate** (`nextSolo()`, `Voice::solo`): each arpeggio note has one oscillator or the sub, as loud as all together; noise, instrument and Morph play on every note.

## Window
Cross is a list in Osc 2's title row ("No cross" when off); Amount and Envelope appear under a lower wave picture only while it is on. The filter has two rows of five knobs (Reso, Feedback, Drive, Hi-pass, HP reso / Env, Velocity, Key, LFO amt, LFO: the long words stand between short ones, or they run into each other). Rotate stands before Hold in the arpeggiator.

## First test sounds
Round `2026-12-29-analog-one` on the listening page since 02:46 UTC 2026-12-29: 18 sounds, texts in `dev/run-123/first.txt` and `first-page.txt`, written by `tools/first_123.py` (its output goes there). Waits for the owner's Good, Nearly or No. The page has 504 of 512 files (live version 1798512399-91bf); the two rounds of leads of 2026-12-25 came off, copies in the project's listening-archive.

**Answered 09:46 UTC 2026-12-29:** 17 of 18 Good (Glass Relay "really nice FM sound"). Clang Report nearly: "Maybe a bit too distorted/granular sounding, tone down the FM a bit and clean it up". The 17 go into `engine/Presets.h` together with the next picks (`tools/take_117.py dev/run-123/first.txt dev/run-123/first-page.txt --level ...`).

## The other 107, and Clang Report again
Five rounds on the listening page since 10:00 UTC 2026-12-29 (live version 1798538397-035e, 502 of 512 files): `2026-12-29-analog-sync` 18, `-ladder` 19, `-twin` 24, `-big` 24, `-june` 23. Written by `tools/analog_123.py` into `dev/run-123/analog-*.txt`. The rounds chip-two, chip-three and chip-rough came off; they are answered and can be rendered again from `dev/run-117/chip-*.txt`.
- The owner's rule since 09:46 UTC that day: learn a sound from many recordings together, never from one. For the three-oscillator ladder sounds: WaivOps SYN-SE1 (zenodo 13993751, CC BY 4.0, 40 sounds, 25 keys each), measured by `dev/bench/learn123.py`; nothing of it ships. In common: up at 20 to 30 ms, a first moment much brighter than our drafts had, partials that beat less, sides 5 to 14 dB under the middle. The basses follow that part of the way (the Cutoff's range and the owner's Low end come first). For the other synths no set of free recordings was within reach of this workspace's network (Wikimedia Commons refused the searches as too many), so those come from documents about how they are built.
- Measured: `cutoff117` (down .35 or more; no loudness step over 6 dB but Whistle Stop 6.3, Acid Cousin 7.4 and the two effects), `loud117`, `clean117`, `edges117`, `alike117` (nearest neighbor 3 dB or more away).

## Next
Take the picks into the presets, the guide, `tools/site_123.txt`, the release draft after "build it". Not run yet for this version: `dev/speed.sh v1.22.0`, `dev/fuzz/paint.sh`, `run.sh`, `hosts.sh`, `dev/arm.sh`. Pictures of the Synth and Arpeggiator pages looked at in Wine 03:29 UTC 2026-12-29, good. The build of df08eb7: Mac green, Windows failed only on two checks in `tests/FakeHost.cpp` that clicked where knobs stood in 1.22; corrected, with the new knobs added, and `dev/fltest.sh 0` says 0 failed. Wine and ziglang install here: `apt-get install wine wine64 imagemagick xvfb`, `pip install ziglang --break-system-packages`, `cmake -P fetch_sdk.cmake` (then delete `fpsdk*` from the root).
