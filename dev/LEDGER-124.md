# TapparSAW 1.24: the digital version

Rows 1, 6, 20, 8 and 19 of the owner's picks (https://claude.ai/artifact/9WDsja78YM1eKvVYyyNbX2, tab "Build prompt"), about 72 presets. 2026-12-29 13:37 UTC: "Let's go!" Branch `claude/project-thread-5ipa0n`, from 1.23.0. Baseline: engine test 347 passed, 1,610 presets.

## The engine
All 1,611 presets of 1.23.0 play the same to the sample (`dev/old.sh v1.23.0`, after the wavetables and again after the starts). Engine test 355 passed.
- **FM Bass, FM Bell** (`engine/FmTone.h`, instruments 35 and 36): learned from the medians of 31,000 players' sounds together (`dev/bench/learnfm124.py`; nothing ships). False tones -58 dB or better (bass), -80 (bell). About 1.2 times a Grand's CPU.
- **Moving wavetables** (`engine/Tables.h`; "Wavetable" at the end of both wave lists): twelve rows, 127 waves, made on first use in 9.8 ms, 2.89 MB, shared. Position, Envelope, Smooth or Stepped for each oscillator; LFO target "Wave position". Read with a cubic spline whose loss is given back in the spectrum: with straight lines the false tones were at -43 to -60 dB, now -65 or better at C2 and -81 above. `dev/bench/tables124.cpp`.
- **How a note begins** (`engine/Attack.h`): Noise type has six more kinds. Breath and Bottle are blown, Pluck, Bell, Wood and Glass struck (twelve partials). They go through a filter of their own with the note's settings, and past the loudness envelope's attack, so a slow pad still starts at once; Cutoff closes them. Noise hit: how much of a blown one is only its start, and how short a struck one is. Learned from about 130 free recordings (`dev/bench/freesound124.py`, `learnattack124.py`; nothing ships). The partials begin as sines at 0: begun at their tops they clicked. `dev/bench/attacks124.cpp`, `starts124.cpp`.
- **Orchestra hits** (`tools/hits_124.cpp`, `.sh`): Morph's Hit Minor, Hit Major, Hit Open, instruments 55 to 57. One chord by the synth's own brass and strings, at 8 bits and 16 kHz; the body's 32 modes are measured in it, the first eight doubled a few cents apart. A soft beater strikes a body, so the high modes are made louder before. Length and tone against free recordings: 10 dB down after 120 to 230 ms, 20 dB after 290 to 480. The Maker does not pick them: they are whole chords.

## Test sounds
On the listening page, answers in `verdicts`. Settings in `dev/run-124/`, written by `tools/first_124.py`, `first_tables_124.py`, `first_attacks_124.py`, `first_hits_124.py`.
- `2026-12-29-digital-fm`: six, all Good 14:09 UTC. `2026-12-29-digital-waves`: six, all Good 14:21. `2026-12-29-digital-starts`: six, all Good 14:35. `2026-12-29-digital-hits`: six, there since 14:44, live version 1798555456-95bc, 425 of 512 files.
- Taken off the page, all answered, to be rendered again from `dev/run-123/`: analog-one, -two, -sync, -ladder, -twin, -june. analog-big stays: Circuit Choir has no answer.
