# Drum and bass basses, from 2027-01-02

The owner's approved prompt: make drum and bass basses, subs and solo, a working producer would load. Drafts and brief: `dev/run-dnb/`. Bench: `dev/bench/dnb.py` and `dnb.sh` (Python instead of the C++ bench the prompt named: it plays through `dev/listening/play.cpp`, so drafts sound in it exactly as on the page).

## 2027-01-02, 03:50 to 04:05 UTC: the gap and the first eight

- **Measured again**, 55 of the 75 presets in DNB, those without a sequence, a hard G1. Top in the middle of 44 mid basses -51 dB, 43 of 55 under -40; bite -26; a tone under 30 Hz over -25 dB in 38; the sub falls an octave while the line climbs (D2 to E2) in 39.
- **Causes.** Cutoff: Concrete Reese's top goes from -82 to -27 when its filter opens; the distortion's Tone gives 2 to 3 dB. The Sub knob is the tone below hearing (-6 to -57 with it at 0). The fall is Low end's "Octave down"; with "Same note" it is gone, no engine work needed. The cure `evenLow` of LEDGER-117 was switched off for the owner's ear and never came into the code; only the ledger names it.
- **A source map** (filter off) is in `dev/run-dnb/README.md`.
- **Three ways or more were tried for each of the eight** (about 50 tries). Dropped: a notch or vowel filter on neuro (grit stays at a low Cutoff, -6 dB in `clean117`), FM Bass alone (uneven sub, 2.5 to 4.8 dB over the keys), a horn through Regal and Clean Amp (1.9 % of a core).
- **Round `2027-01-02-dnb-first`**, eight sounds, is on the listening page since 04:02 UTC. Round `2026-12-27-strings-two` came off; the answers stay in the page's database and a copy with the project's files. 505 of 512 files, live version 1798862553-f2ca.
- New phrases `drop ...` in `dev/listening/phrases.py`: two bars alone, then drums; the Cutoff closes and opens (the owner has asked for more filter movement in nearly every note on a bass).
- The lead did the Analyst's and the Scout's work; the packs and tutorials had been read for the prompt itself.

## 2027-01-02, 04:05 to 04:50 UTC: blind test, the owner's first answers, two engine trials

- **88 drafts, 57 kept, judged blind** (`judge.py`): closing Cutoff hardly darkened most of them, the first eight too. The distortion stands behind the filter and makes the top anew, and LFO and envelope open the filter in any case. `open.py` searched settings that close, but paid with grit (`DistMix` down to .1).
- **The owner on the first eight** (04:34): Good for Torn Undertow, Ratchet Walk, Harbor Giant, Steel Shutter, Pocket Speaker Sub, Heel Drop Sub. Nearly: Chainmail Jaw "too much pitch variance, more chainsaw like grit", Hands Above "needs to be harder". 04:35: "Let's not rely on presets and the modeling that may be needed." Read as: build engine parts where presets fall short, without waiting for three misses; the owner was told that reading. They stay switched off until picked.
- **Pitch variance measured** (`wander.py`, how far the partials of a held G1 stray): Chainmail Jaw 23 cents, the approved Torn Undertow 6. From 10 to 15 on it is a fault. Causes: an LFO or envelope on Wave pos or Cross, and the phaser. Nine waiting drafts had it; five were corrected, and Runaway Piston, Hydraulic Dog, Three Step Swamp and Paper Shredder were dropped.
- **Trial `Follow`** (`Effects::followed`): what the distortion adds goes through a 24 dB low-pass where the loudest note's filter stands, envelope and LFOs included. Top when Cutoff closes to .3: -16 to -20 dB at full grit, where the same sounds had -4 to -6. About .15 % of a core.
- **Trial `Saw`** (`Effects::chainsaw`): a stage that leans, one with more gain, a dead spot, a hard top, peaks at 868 and 1278 Hz, 4 times the rate, clean under 130 Hz. The order and the two frequencies from https://electricdruid.net/?p=3978; gains and widths are ours. About .3 %. Its first peaks (12 and 14 dB) put the bite at -4; now 6 and 7 dB, -10.
- Both are words in a changes file (`Saw=1`, `Follow=.8`), saved nowhere. `old.sh v1.25.0`: 1728 the same, 0 not. Engine test 378 passed. **Not run:** `arm.sh` (no qemu here), `WILD=1`, PlayerTest.
- **If picked:** Follow becomes a parameter at the end, default 0. It reads the voice through `lowOf`, which is filled only when Low end is above 0: that has to change. Chainsaw goes at the end of Distortion Type: `lastThen()` needs 22, and every `>= CleanAmp` takes it for an amp.
- **Rounds on the page** since 04:46, `2027-01-02-dnb-` parts, neuro, reese-horn, roll-stab, jump-floor, subs, pairs: 52 sounds, files in `dev/run-dnb/rounds/` and `pairs/`. Patterns-one, plucks-one and pads-one came off. 506 of 512 files, live version 1798865177-8b7b.

## 2027-01-02, 14:26 UTC on: the owner's answers, and into the synth

- **52 sounds heard: 48 new ones picked in all** with the six of the morning, all four reworked released basses, both engine parts. No No. Nearly: Zipper Mouth "too much wobble, either reduce at the start or end, have it build or decay"; Saw Mill Radio "lose a bit of pitchiness, very subtle change"; Glass Treads "subtly less wobble"; Wet Pavement "less try with other filter manipulation other than the fast LFO, want to hear how it sounds with a slower speed". Summer Overpass: "good, next time play these lead basses at lower register".
- **Round `2027-01-02-dnb-nearly`**, two versions of each, on the page since 14:28. 510 of 512 files, live version 1798900088-5060. Zipper Mouth's build is LFO 1 with its Fade, as LFO 2 and 3 have none.
- **The trials became real:** `DistFollow` at the end of the parameters, Chainsaw at the end of Distortion Type. Against what the owner heard, the same but for 30 to 42 dB down, which is the mp3. In chords Follow now takes the notes' filters by loudness instead of the loudest one alone.
- Presets by `picked.txt`, `picked-page.txt` and `pairs/`, into `taken.txt`. Levels by `level.py`. `tools/tags_126.py` has their styles. `PresetCharacter.h` measured anew: its numbers are places among the category, so all basses moved a little.
- The 14 subs have Low end at 0: their own oscillator is the low tone, and the owner heard them so. The engine test "every bass preset has its low end" passes DNB Subs over for that.
