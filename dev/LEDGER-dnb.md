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
