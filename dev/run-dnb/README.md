# Drum and bass basses: the brief

Drafts are text here, never in `engine/Presets.h`, until the owner has picked them. Nobody here can hear: say what was measured. No artist, label, pack, song or brand names. Everything is made with our own engine; no other synth's presets or wavetables.

**Files.** `recipe.py` has the common settings (`SOLO`, `SUB`, `bands()`, `row()`). `lead/first.py` has the first eight sounds and is the pattern to copy. A designer's script prints a changes file (`# solo` and `# subs` are marks for the bench) and there is a page file beside it: `+Name|phrase|what it is, for a musician|family. how it is built`.

**Numbers.** From the repository root:

```sh
python3 dev/run-dnb/level.py <changes file>                 # writes each Volume into the file
bash dev/bench/dnb.sh <changes file> "drop call" > out.txt  # everything but the two below, 15 s for 20 sounds
SYNTHS117=<changes file> /tmp/alike117 "Init@Name" ...      # nearest presets
SYNTHS117=<changes file> python3 dev/bench/dnb.py -load     # share of one core
```

What the columns mean stands at the top of `dev/bench/dnb.py`.

| Target | Solo basses | Subs |
| --- | --- | --- |
| top | -24 to -12, horns and reeses from -30 | none |
| bite | -18 to -8 | none |
| low and body | | those for a phone: 100 to 400 Hz at -18 to -10 |
| <30 | under -25 | under -25 |
| sub | within 1.5, no `!` | the same |
| side, mono | under -30, under 1.5 | under -30, under .5 |
| front | 10 ms, not horns and slow reeses | one cycle, no click |
| `cutoff117` | down + up .35 or more | the same |
| `loud117` | under -42 | under -42 |
| `alike117` | 3 dB from the nearest, drafts too | 1.5 |
| load | under 1.5 % (the heaviest tenth of basses) | under 1 % (the middle bass) |
| grit in `clean117` | the lower the better at a low Cutoff; the first eight are at -10 to -28 | |

**What makes the top** (G1, filter off, dB): a saw -27, the tables Tear from .5 -20, Glass .9 -11, Clang .9 -17, Pulses .9 -25; FM Bass with all knobs up -27; Opening, Pipes, Folds and low positions nothing. So a bright source, Cutoff 2 to 3 kHz, drive after the filter, `bands(.45)`, and a wide bell of 2 to 5 dB at 3.5 kHz. Cutoff closes all of it again, which is wanted: grit opens with the filter. A notch or vowel filter does not close: grit stays at a low Cutoff.

**The sub** comes from Low end alone: `SubLevel` 0 (it plays an octave under the note), `LowNote` 0 (Octave down falls an octave between two keys of a line).

**The owner's taste,** from their notes on earlier basses: nearly every note on a bass asks for more movement of the filter, slow and deep. Not too low at the bottom. No click or white noise, above all not in echoes. Simple lines, rests. One root. Distortion varied, never one type in more than a quarter of the solo basses. Presets good without Morph. On Titan Reese: "the filter should fluctuate higher other than that great". They dropped Tunnel Gallop because "the filter doesn't stay in the sweetspot, also no wow to the sound at all".

**Names:** two or three plain words, a picture rather than a boast, free in `engine/Presets.h` and in the other drafts, at most 20 letters.

**Scripts here:** `judge.py` a blind folder, `dive.py` how far Cutoff closes the top, `wander.py` how steady the pitch is (`SYNTHS117=<changes> python3 dev/run-dnb/wander.py "Init@Name"`, under 10 cents), `open.py` settings that let Cutoff close. What is on the page stands in `rounds/` and `pairs/`; the folders of the designers hold the older drafts.
