# Presets, phrases and licks

Read this to add or change a sound, a phrase of Axechops, a lick or a piano part.

**No preset gets a new or changed sound before the owner has picked it** (owner, 2026-12-23). Until then a sound is a line of text in `dev/run-<version>/`, never in `engine/Presets.h`. No test guards this.

`engine/Presets.h` is the master copy, and `tools/sounds_117.py` is what writes to it. The older scripts in `tools/` are records: **don't run them**. In particular never again `space_117.py` (its lines add hall and echo each time), `halls_117.py`, `lowend_116.py` on rows it has done, `pianos_116.py --rooms` or `--layer`, and `finish_14.py` without names (it goes over the whole library). Never run `sounds_117.py` without a file name: it then takes the outdated list of 1.17.

## New or changed sounds

1. **Drafts.** Copy the last script of its kind (`tools/keys_125.py`) and let it write two files into `dev/run-<v>/`:
   - changes: `Init@New Name|Kind=2|Setting=value|...` for a new sound, `Preset@new|Setting=value|...` for a change. Settings are the names in `enum Param`, values in real units, choices by number from 0, `Morph` from 1 (0 is none). The words `Pattern`, `Wave`, `Morph`, `Order`, `Phrase` are explained at the top of `dev/bench/versions117.h`.
   - page: `+New Name|phrase|what is played|what it is` or `Preset|phrase|...`; ready phrases are `PHRASES` in `dev/listening/phrases.py`, drum loops `tools/drums/*.ogg`, used there by `club()`.

   Kinds: 0 Bass, 1 Synth, 2 Lead, 3 Pad, 4 Plucks, 5 FX, 6 Voices, 7 Keys.
2. **Measure before anyone hears it.** Each bench in `dev/bench/` has its build line or usage at the top; give it the drafts with `SYNTHS117=<changes file>`.

| Bench | Asks | Aim |
| --- | --- | --- |
| `cutoff117` | Does Cutoff have a wide useful range? The owner's oldest rule | .35 or more |
| `loud117` with `HARD=.8`, and `LONG=13` for patterns and echoes | Does a hard chord run into the limiter? | under -42 dB |
| `clean117`, `edges117` | Grit at a low Cutoff, clicks, hiss; too sharp, too muddy, wide lows | see their headers |
| `keys117`, `neighbours117` | In tune and even over the keys | no step over 3 dB |
| `alike117` | Is it a sound of its own? | 3 dB or more from the nearest |

3. **Level.** `take_117.py --level` compares in each sound's own phrase and was up to 7 dB off for thick sounds. In 1.25 `dev/level.py` did it: a chord as loud as those of its category. That script has 1.25's preset names in it (`PEAK`), stops at FX and Voices (kinds 5 and 6), needs a `Volume=` in every line, needs `dev/bench/volumes122.cpp` built as `/tmp/volumes122`, and rewrites the line `VOL = {...}` in the script you name. Edit it for a new version, and leave `--level` out in step 5.
4. **The owner listens.** `dev/listening/pairs.py` renders a round for the private listening page (the owner has it): Good, Nearly or No. An answered round never changes; what comes back is a new round. The page holds 512 files: old answered rounds come off first.
5. **Into the synth**, only the names that were taken:

```sh
python3 tools/take_117.py <changes> <page> --sub "<Subcategory>" "Name" "Name" >> <run folder>/taken-<v>.txt
python3 tools/sounds_117.py <run folder>/taken-<v>.txt   # into engine/Presets.h; says how many are changed, new, gone. The same list again changes nothing
python3 tools/tags_15.py                                  # styles, into PresetTags.h: first write a tools/tags_<v>.py like tags_125.py and read it there as those are
python3 tools/character_111.py                            # plays the new presets and writes PresetCharacter.h, minutes
```

   In a taken file `+Name|...` is new, `Name|...` changes, `Name|Sub=...` moves, `-Name` removes. A new preset lands after the last one of its category; presets are saved by name, so their order may move.
6. **The number of presets** by hand: twice in `README.md` (`dev/check_docs.py` compares), `dev/release-notes.md`, the guide with its table of categories. `dev/counts.py` is broken, see [TRAPS](../TRAPS.md).

**Renaming** a released preset: add the old name to `nameNow()` in `engine/Presets.h`, or favorites and projects lose it (owner, 2026-12-26). Names carry no brands, songs or artists.

**Check:** engine test (every preset sounds, stays in range, has a style and measured character), `dev/fltest.sh "0 1 2"`, `dev/mactest.sh`, `dev/fuzz/window.sh` (do the names fit?), and `bash dev/old.sh v<last release>`: projects are untouched by a changed preset. With `LIST=1` in front it lists the presets that differ by more than .3 dB; only yours may be there.

`python3 dev/show.py "Night Drive"` prints one preset in a line.

## What the owner likes

From hundreds of answers (`dev/LEDGER-117.md`):

- One slow, deep filter wave over four bars that follows the song. It dives low; its top is not raised.
- One root, simple lines, rests. Grit that comes with the open filter, not behind it.
- A small airy hall (Damp 10 %), echo without lows, clean pads, basses with low end.
- Pitch envelopes over in about 90 ms, no pitch drift on leads over about 25 cents.
- No hiss from Grain or Strike. Distortion sparingly, in varied types: little drive on chords, more on lines.

## Phrases and licks

Projects save a phrase by its number in `kChops[]`: 1,800 phrases, then 96 licks, then eight piano parts. So a number must never move, and only the very end is free.

| New | How | Safe? |
| --- | --- | --- |
| Piano part | At the end of `tools/keys_116.txt`, then `python3 tools/licks_116.py` | Yes, it becomes the last one |
| Lick | At the end of `tools/licks_116.txt` | **No.** The script writes the piano parts behind the licks, so all eight move by one, and projects that play one get another. The script's header says it is safe and is wrong (tried on 2026-12-31). First change `write()` in `tools/licks_116.py` so that new licks go behind the piano parts |
| Phrase | At the end of `tools/chops_112.py`'s library | **No**, all licks and piano parts move, and `kNumPhrases` divides them. It needs a design of its own; ask the owner whether it is wanted |

- The headers of the two text files explain their notation. `licks_116.py` runs in a second and writes `engine/LickLibrary.h`; `chops_112.py` writes `engine/ChopLibrary.h` in seconds.
- **A lick or part with a preset's name is lent to that preset** (`lickNamed()`), 83 are: a new one with such a name changes how the preset opens, and that is the owner's to pick.
- Existing phrases keep notes and place. Guard: "the 900 phrases of 1.9 keep their places", by name. `dev/old.sh` over all presets catches moved licks and piano parts, through those 83 (tried). **Nothing holds the other 900 phrases:** look at the `git diff`, where only lines at the end of `kChops[]` may be new.
- No acid lines in Axechops, and no knob movement inside phrases: the owner turned both down ([D13, D14](../DECISIONS.md)).

## A complete answer or change also covers

- The owner's yes for each name.
- Mono or chords (`VMode`), register, tempo sync, velocity, mod wheel.
- Category, subcategory, style, "sounds like", search words, a name that is free and fits.
- Old names and favorites.
- Counts, release notes, guide, website text; the reel, if it plays the sound.
