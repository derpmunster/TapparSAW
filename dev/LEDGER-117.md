# The 1.17 run: synths

A long run of its own, by a plan the owner approved on 2026-12-23 (a Claude Doc, copied in short in the project's notes). This file is the
run's diary: what was measured, what was tried, what was kept and why.

**What holds for the whole run**
- One message a day, with sounds to play on a phone and one thing to pick. Nothing is published or installed, their website and NiilBongo stay
  as they are, and older projects keep their sound.
- A preset gets a new sound only after they have picked it on the listening page or in words. Until then a suggestion lives in
  `dev/run-117/`, never in `engine/Presets.h`.
- Order: super saws and the other synth sounds (107 presets), the acid pack (new), leads (84), pads and synth strings (104), plucks and basses
  (338), voices, effects and risers (87). No more work on acoustic instruments other than guitars and pianos.
- The version is built when they write "back".

## The bench

| Tool | What it does |
|---|---|
| `dev/bench/versions117.h` | Other versions of a preset from a text file (`Name@new\|Setting=value\|...`), without touching the presets |
| `dev/bench/synths117.py out.tsv` | Plays all 720 synth presets the way a producer would try them (held, soft, hard, eight stabs, octaves, six keys, a 10 ms tap) and measures 29 things, in two minutes |
| `dev/bench/synths117_vs.py changes.txt "Name"` | The same for presets and their other versions, side by side |
| `dev/bench/cutoff117.cpp` | How far the cutoff knob can be moved before a sound is gone or twice as bright |
| `dev/listening/play.cpp`, `phrases.py` | Real phrases on any preset or version |
| `dev/listening/pairs.py` | Makes a round of the listening page where each sound has two versions, both equally loud |
| `dev/listening/index.html` | The page: Good, Nearly, No for a sound; Keep now, Take new, Neither for a pair |

For comparing, never shipped: Vital's engine (`vita` from PyPI) and Surge XT 1.3.2 (from the NixOS cache, played through `pedalboard`), both
GPL, and the AudioCommons timbre models, which were fitted to people's ratings of hardness, depth, brightness, roughness, warmth, sharpness and boominess.

## Super saws, what the measuring found (2026-12-23)

- **They are narrow.** Half of the 71 synth presets built on super saws have sides more than 8.5 dB under the middle. In 227 unison saw
  patches that about 25 sound designers made for Surge XT the middle one is at 4.7 dB, the wider half reaches from 4.7 to 2.1. The cause is
  known: the pans of a super saw stop at 35, 65 and 90 % of Width, so Width at 100 % gives about 8 dB. Separation (a second copy on the right, since
  1.5) takes the sides up to 2 dB under the middle and costs 0.2 % of a core for a chord, but few presets used it.
- **Mono is not in danger.** Surge's patches lose 0.7 to 2.2 dB in mono, ours 0.4 to 0.8. A suggestion may lose up to about 2 dB.
- **They hold still and stop soon.** Slow movement while a chord is held: ours 0.25 octaves, theirs 0.35, pads 0.33 against 0.65. After the
  keys go up ours are 30 dB down in 0.7 s, theirs in 1.4 s.
- **They are bright enough.** Ours are brighter than Surge's (centre of the spectrum 1,520 Hz against 1,070), so more treble is not what they need.
- **They answer to the player better than theirs**: 9.4 dB between soft and hard, against 1.7.

## Round 1: twelve super saws (2026-12-24)

`dev/run-117/round1.txt` has the twelve suggestions, `round1-page.txt` the phrases and the words on the page. All of them: Separation 0.5 to 0.9 on
the saws, a quiet low octave or sub for body where the sound was thin, a slow drift, a little more hall, less distortion, more brightness from
velocity. Then each its own: see the words on the page. Level with the preset within 0.1 LUFS on a held chord.

| | sides against middle | lost in mono | moves | cutoff range |
|---|---|---|---|---|
| as they are | -10.6 to -4.9 dB | 0.4 to 1.1 dB | 0.13 to 0.75 oct | 0.40 down, 0.14 to 0.35 up |
| suggestions | -6.7 to -2.5 dB | 0.9 to 2.0 dB | 0.13 to 0.85 oct | 0.40 down, 0.11 to 0.37 up |

Round 2 is drafted: `dev/run-117/round2-draft.txt` (22 presets: stabs, chord patterns and the rest of the Synth group's super saws) with their phrases in `round2-phrases.txt`.
It waits for the picks in round 1. `Arctic Supersaw` and `Festival Stack` are in 1.16's reel, which they approved, and stay.

## Fault 1: a loud chord ran into the limiter (2026-12-23)

The limiter's gain follows every peak at once, so a chord far over 1.0 gets rough in its first milliseconds: `Pizzicato Strings` in the first reel of 1.16. `dev/bench/loud117.cpp` plays five keys on
every preset (two where a preset builds the chord by itself, one on basses) at its level and 12 dB quieter, and gives what the limiter added. At velocity .8 the pizzicato they heard as distorted had -35 dB.
73 presets were over -42 dB. Tried first: a limiter that eases in over 0.2 to 2 ms. It gains 1 to 8 dB on some presets, loses as much on others, and lets peaks of +7 dB out, so the limiter stays as it is.
Done: these presets are 0.5 to 4 dB quieter (`dev/run-117/loud-chords.txt`, `tools/loud_117.py`), 45 of them by 1.5 dB or less. All synth presets are under -42 dB now, except `Hard Pluck` and `Exact Pluck` (-38, they were at -24 and -21;
more than 4 dB would make them too quiet next to the others). Guitars and acoustic pianos were not touched. A project saves its own level, so older ones are as loud as they were.
**For a new preset:** `HARD=.8 /tmp/loud117 "Name"` must stay under -42.

## Fault 2: a very quick tap was silent on synth sounds (2026-12-23)

A key that goes down and up inside one audio block had ended before anything was rendered. 1.16 gave such a tap 20 ms on pianos, guitars and basses; now every sound has it (`Synth::noteOff`, `taps`). Older projects have it off
(flag 128 in the header is missing) and play such a note as before, silent, until a preset is picked in them. Test: "a tap shorter than an audio block sounds on the synth's own sounds too".

## The acid pack 1: how a 303 behaves (2026-12-23)

The owner's words: "303 like basses, acid leads, bass, stabs, pads, and synth strings". First the machine itself, then the sounds. New is one filter type, `Acid 24 LP` (19, at the end of the list, so that saved projects are read
with `from116()` and flag 256), and what it brings along: the Velocity knob is the 303's Accent, and in Mono and Legato only notes that overlap slide. No new knob. Every other filter does what it did.

- **The ladder** (`Filter::acid`): four coupled stages, the first capacitor half as large, 17 times feedback until it sings, a high-pass of 150 Hz in the loop so that the lows never hear the resonance. Solved for each sample, not
  one sample late. Within 0.45 dB of the circuit's curve. Costs 4.9 % of a core for 16 voices, Poly 24 4.2 %.
- **The accent** (`Voice::sweepNow`): envelope, diode, 47 k, the second half of the resonance pot, 1 uF. Accents that follow each other add up, over gaps and in chords (`Patch::charge`). An accented note has the shortest decay (68 ms, 205 to 5 %) and starts louder.
- **Measured against a real circuit**: eleven one-bar loops of an x0xb0x (a 303 built part for part) with the knob positions in their names, "x0xb0x 20080322 Corrected" by laban (CC BY 3.0), out of the Freesound Loop Dataset (Zenodo 3967852; single
  files can be read out of its zip with range requests). Only for measuring, nothing of them ships. The line was read out of them (134 BPM, gate half a step, slides of 23 ms) and played on our synth.
  - The ladder's curve fits their overtones within 0.5 to 0.9 dB, up to 48 of them. Resonance at 50, 75 and 100 % is a feedback of 8.4, 11.3 and about 17: our knob gets there at 29, 43 and 100 %, so a 303's squelch has the upper half of the knob. The accent circuit follows the same scale (`acidPot`).
  - The filter's way through all ten bars follows from the circuit within 0.034 octaves (median), with only the knob positions free. Decay at 50, 75 and 100 % is 500, 1,090 and 2,150 ms on our knob; Env Mod at 50 and 75 % is 1.2 and 1.4 octaves, at 100 % about 4.
  - An accent starts 4.4 dB louder at 50 % of their knob, 6.3 at 75 and about 8 at 100. It opens the filter not at all at 50 %, then steeply. Our knob: 6 dB in the middle (their 75 %; 1.5 of them are what an accented step gets on every sound), their full at about 70 %, and twice as far at the top.
  - In a pattern or an arpeggio the steps are the accents, however hard the key is hit (`VoiceInput::step`). Without one it is the key: over 80 % velocity a note becomes an accent, more and more up to 100 %.
  - Before, every new note in Mono and Legato glided from the last one. With this filter it only does when the notes overlap. That is what makes a line from the piano roll sound like a 303's.
  - What we leave out: the 303's output loses the lows (a high-pass of about 230 Hz). Ours keeps them, they want low end under basses.
- For comparing, 24 acid patches of Surge XT by a dozen sound designers: the resonance starts at 1.5 to 8 kHz, is down to 0.7 to 2.6 kHz after 120 ms and 330 to 590 Hz after half a second, and stands 12 to 19 dB over the lows. Almost all are mono and dry.

### A first taste (2026-12-24)

Ten drafts, one or more of each kind they asked for, on the listening page as "Acid, a first taste": `dev/run-117/acid-taste.txt`, the words in `acid-taste-page.txt`, the phrases in `dev/listening/phrases.py`. They are not in the preset list. Four are
303 lines with their own 16 steps (`Silver Box`, `Hollow Box` with the square, `Filter Ride`, `Warehouse Box`), two are basses for the piano roll (`Round Box`, `Acid Floor`), then a lead, a stab, a pad and synth strings. Set so that the resonance starts, moves and
ends where the reference patches have it (3.1 to 1.5 kHz, 0.4 to 0.3 after half a second, 10 to 18 dB high), Low end as on 1.16's synth basses, no distortion except a little on the hard one, the lead and the floor. The Cutoff is turned in the phrases, because that is
how such a line is played, and the root moves, because a line on one note was too monotonous for them in 1.16's reel.

### The rest of the pack as drafts (2026-12-23, evening)

48 more in `dev/run-117/acid-pack.txt`, their words in `acid-pack-page.txt`: twelve lines with their own pattern, eight basses, seven leads, five stabs, five pads, three synth strings, five plucks, three effects. Not on the page yet and not in the preset list: they wait for what they say about the first ten.
Every kind starts from one base (resonance, decay, low end, hall), so that a word of their about a kind can go into all of it at once.

- Checked: a loud chord stays under -42 dB on all of them, the Cutoff is useful over at least three and a half octaves, the low end of the lines and basses is that of the first ten, and their spectrograms were looked at one by one.
- Corrected on the way: eleven with too little or too much resonance; `Squelch Drop` jumped open again when the key was let go exactly after four bars, because its fall was an LFO tied to the tempo (it is the filter's envelope now, with the pitch on the same envelope); `Slow Burn` opened within a second and a half
  (five now, over the whole phrase); `Glass Squelch` played its envelope on the first note of a phrase only (Mono instead of Legato); two of the synth strings stood still and now have a slow LFO on the filter.
- `Kind=` in a file of changes (`dev/bench/versions117.h`) says what a new sound is, so that the benches play a bass as a bass: until then every new sound got a chord in the middle of the keyboard.

### Axechops on an acid sound, and a fault hunt (2026-12-23, late evening)

- A phrase on an acid sound in Mono or Legato slid into every note, also after a rest, and 71 % of the notes of the 284 bass phrases are written over 80 % velocity, so most of them were accents. Now a phrase slides where its notes overlap, as keys do, and its accents are the notes louder than its median
  (`chopUsual`; 13 points above it is a full accent, because most phrases are written at 75 and 88 or at 81 and 94). Tests: "a phrase slides like that too", "in a phrase the accents are the notes louder than most of it".
- Random playing for faults: a throwaway program loads presets and the new sounds, turns random knobs (the new filter and the new pump above all), plays, bends, jumps in the song, changes the tempo, the block size, the sample rate and the phrase, saves and loads, then lets go. 391 sessions of 20 seconds, and 174 shorter ones in a build that
  finds memory faults and undefined behaviour: no number that is not one, nothing over the output stage's ceiling, nothing that goes on after the keys are up.

## Gritty saws, part of the super saws (2026-12-23, 20:26 UTC)

The owner's words: "Let's also add gritty saw sounds something from the soundscape of benny Benassi's "Satisfaction", and Kernkraft 400", "This is part of the Supersaw additions". New sounds with names and tunes of our own, never those melodies or titles.

- **How the two were made.** Satisfaction (2002): one saw, mono legato, a glide of about 130 ms, a band-pass that moves ("bending"), distortion, a big hall, and a compressor that makes everything pump (Syntorial's recipe of the lead; 12edit's story of the track).
  Kernkraft 400 (1999): an Elektron SidStation, the sound chip of the Commodore 64, sampled into an Akai MPC2000. The bass is the same patch "through a filter ... without any resonance", after the chorus the melody gets an envelope on the filter, and "it distorted a little bit" (Florian Senfter in Sound on Sound).
- **New in the engine: LFO 2 and 3 can move `Output`**, the finished sound after all effects (`TOutput`, last in the list of targets; `from116()` and flag 256 read older projects; `Patch::pump`). `Volume` moves each voice before the effects, so the hall and the echo went on under a pump:
  on a hall, a pump now dips 27 dB where Volume's dips 6. While the song plays, an LFO on Output that is tied to the tempo follows the song's beat, wherever the first note came (`Synth::songAt`), and only that one, so older projects keep theirs. A Saw at 1/4 with a minus amount is the sidechain pump.
- **Thirteen drafts** in `dev/run-117/gritty-saws.txt`, their words in `gritty-saws-page.txt`. Electro house: `Table Saw` (the riff), `Circular Saw` (its band goes round twice a bar), `Chainsaw` (fuzz, the hall in front of it), `Belt Sander` (the bass), `Jigsaw` (its own pattern), `Chop Saw` and `Power Tool` (chords), `Sawmill` (low
  chords, no pump). The sound chip: `Cooling Tower` (two saws and a pulse, dry), `Control Room` (its bass, a low-pass without resonance), `Meltdown` (the filter's envelope), `Chain Reaction` (its own pattern), `Turbine Hall` (wide). Grit on chords sits in every voice (Filter drive), with only a little distortion after them, so that a chord doesn't turn to mud.
  The limiter stays asleep on loud chords, the Cutoff is useful over a quarter to over 80 % of its way, a sound chip lead starts nearly open.
- Under the pumping phrases a kick joins in the middle: their rule from today, "let's do a dry run, then accompaniment". The kick is the synth's own (`Init@Kick`; a phrase with a sixth part, `dev/listening/pairs.py`). A phrase can now turn a knob from where the sound has it (`'Cutoff*', 1, 1.8`).

## An evening on the listening page (2026-12-23, 21:00 to 22:32 UTC)

The owner listened as fast as new versions came: 166 answers in ninety minutes, eight rounds. What they said is worked in one step at a time; every version's settings are in `dev/run-117/` (`second.txt` to `eighth.txt`, the words in the `-page.txt` beside each).

- **What they took** stands in `dev/run-117/taken.txt`, and `tools/sounds_117.py` writes it into `engine/Presets.h` (safe to run again): 35 presets that changed (34 super saws and the Trance Engine) and 23 new ones, 13 `Gritty Saws` and 10 `Acid`, as subcategories of the role they play. 1,313 presets. The seven older acid presets moved into the same group, their sounds untouched.
  Checked: 57 of the 58 play as the version they picked did (the difference of the two under -60 dB with the level matched); the last, `Trance Engine`, got the pattern of octaves of its reel part, so that any chord stays what it is; and the four acid sounds they took before Acid 24's Drive moved behind the ladder still measure within 0.4 dB in every band of the file they heard.
- **Levels of the new ones**: each in the phrase they heard, against eight ordinary presets of its kind playing the same notes, and once more as a held note; from -4 dB (`Warehouse Box`) to +8 dB (`Acid Stab`). `Hoover Classic` plays one note at a time now and got 3 dB. The loud chord stays under -42 dB on all 58.
- **The browser** has a nineteenth style, Acid, at the end of the list. `tools/tags_15.py` missed rows whose level is written without a fraction or that have a group but no order of effects.
- **How a filter should move, in their words**: it dives very low, comes back up, slowly and in step with the bars; "more variation" is a lower bottom, never a higher top. One wave in four bars is their pace. The owner's percent are the Cutoff knob's own: ten octaves, so 1 % is a tenth of an octave.
- **Noise in a bass**: the edges of a 27 to 55 Hz wave through a wide open filter are heard as clicks, and distortion or an upward compressor lifts them. A 24 dB filter, the warmth in front of it (Drive, not Distortion) and a high shelf took 16 dB off them and left the body as it was.
- **Drums around a sound**: a thump and no click under house, a driven kick with a long fall under rave, a little to the left; few soft hats on the right, moved by a slow pan (`pairs.py` places what plays along: a number, or the middle, the swing and its length in beats). Chords strike only where the sound's own rhythm opens.

## Two faults in FL Studio (2026-12-23, 22:54 UTC on)

Found by the NiilBongo thread on its own plugin and checked here: both were in TapparSAW too, and no test could see them, because the pretend host handed over what its author believed.

- **How hard a note is played.** FL gives a plugin a level, not the velocity: 1.0 at velocity 100 and 2.05 at 128. Read as the velocity, everything from 100 up was a full hit. On a sound with Velocity at 50 % the harmonics over the cutoff were 16 dB louder than they should be at 100, the same as at 128; now 50, 100 and 128 are three different notes. So in FL the sounds
  are now as on the listening page, in the reel and in the VST3 version, all of which had it right. An older project keeps the old reading (flag 512), also when it is saved again, until a preset is picked in it.
- **To piano roll** (Axechops, since 1.9) sent every note with velocity 0. Now each arrives with its own, .62 to 1.00 on the phrase of the test, and none rings past the last bar line.
- The pretend host uses FL's own curve for levels and the channel's volume knob where it usually stands. One of its older checks leaned on the sound being bright (it counted zero crossings through a resonance): it uses one plain wave now. 135 checks pass.

## An LFO that follows the song, and the first ten of the acid pack (2026-12-23, 23:00 UTC on)

- **Why.** The owner asked again and again for one slow, deep filter wave in four bars. The older tempo settings start over with the first note after silence, so on a stab or a line with a rest the wave began anew every bar and never left its start: in a phrase with a pause, "4 bars" had the same brightness on every note (.0006, .0006), "Song 4 bars" goes on (.0206, then .0000 at the bottom).
- **What.** `Song 8 bars`, `Song 4 bars`, `Song 2 bars`, `Song 1 bar` at the end of the Sync list of all three LFOs. The wave is where the song is, also after a jump, and in a looping pattern shorter than the wave it goes on into the next round. Older projects keep their settings (flag 256), all fifteen come back as saved.
- **The first ten** of the 48 drafts, written anew by what they said about the first taste: `dev/run-117/acid-one.txt`, the words in `acid-one-page.txt`. `Rubber Line`, `Night Bus`, `Basement Box`, `Hard Turn` (lines with their own steps), `Sub Acid` (a bass), `Rave Box`, `Square Acid Stab` (stabs), `Screaming Box` (a lead), `Slow Squelch` (a pad), `Silver Strings` (synth strings).
  All of them: one wave in four bars that goes very low (LFO 1, Triangle, Song 4 bars, the filter's LFO at .30 to .42), Drive behind the ladder in one of its four kinds, a light distortion of a different kind on each, hardly any echo and that without lows, an airy hall, and simple lines on the root.
  Measured: the resonance travels 1.7 to 3.0 octaves in four bars, the level stays within 5 dB on the way, loud chords are far from the output stage, the Cutoff is useful over .35 to .80 of its way.
- **An amp in the distortion hides a filter wave**: its presence at 3.7 kHz stays wherever the filter goes. `Screaming Box` has an overdrive instead.
- **On the page** they start alone, then a kick a little to the left, then a few soft hats on the right.
- **Pianos.** The owner took the Concert Grand's light multiband compression in the reel ("Worked like a charm!"). The same recipe, fitted to each by measuring (`pno/fit.py` of that night: thresholds under the piano's own level in three bands, the bass and the middle 1 to 2 dB up), on seven more, as pairs: `dev/run-117/pianos-comp.json`, `pianos-page.txt`. 11 of the 67 acoustic pianos have a compressor already and stay.
- **The second ten** (`dev/run-117/acid-two.txt`, `acid-two-page.txt`), by the same rules, ready for the page once they have said something about the first: `Goa Spiral`, `Sunday Acid`, `Two Machines` (its square comes and goes over eight bars, LFO 2 on Song 8 bars), `Deep Box`, `Acid Reese`, `Acid Fifths`, `Basement Chord`, `Acid Sunrise`, `Hollow Strings`, `Acid Rain`.
  The resonance travels 1.8 to 3.0 octaves (the pad opens over each chord instead), loud chords stay at -88 dB in the limiter check, the Cutoff is useful over .35 to .80 of its way. Lines on the beat, on one or three roots.

## The owner's answers of 23:27 to 23:35 UTC, and the window under a random hand (2026-12-23)

- **The reel is complete**: `Tech Roller`, `Halftime Wobble`, `Acid Wire` and `Hoover Classic` are good, so all 39 sounds of the site reel are, and all 34 super saws have their new sound.
- **The first ten of the acid pack**: `Screaming Box` and `Slow Squelch` stay as they are. The other eight are nearly there, and six of their eight notes are about the kick in the demo, not about the sound: it covered the bass. The second versions are in `acid-one-2.txt`, with the words in `acid-one-2-page.txt`:
  `Rubber Line` two notes up, its -2 step a fifth now, so nothing goes under B0; `Night Bus` three notes up, one wave in two bars, the peak half an octave higher; `Basement Box` without the hall, ten notes a bar, Low end .50; `Sub Acid` with a ping-pong echo through a high-pass at 700 Hz; `Rave Box` a third of an octave lower at the bottom, the same peak; `Silver Strings` half as long and without drums, over the whole way of the filter.
- **Drums in a demo**: `Short Thump` and `Short Rave` in `phrases.py` (helpers `short` and `quick`): about 90 ms, 6 dB further back than before, over before the bass speaks.
- **The Ballad Grand** ("just a smidgeon of brightness, vary on the brightness with different key velocities"). More Hardness is the wrong knob: it brightens soft notes most, so touch counts for less. A softer hammer (.34), a high shelf over 1.8 kHz (+4.5 dB) and a Cutoff of 5 kHz that follows the velocity (Velocity > filter .5): soft notes are 1.2 dB up in presence, hard ones 2.9 dB and 5.4 dB in the treble. With the light compression of the seven they took (`Concert Grand`, `Soft Grand`, `Stadium Piano`, `Upright Piano`, `Honky-Tonk`, `Felt Piano`, `Intimate Felt`).
- **The second ten** went on the page together with these: roots not under G#0 plus an octave, the short kicks, `Acid Fifths` without its tenth step.
- **`dev/fuzz/PanelFuzz.cpp`**: the whole window (`ui/`, with drawing calls that need no screen) under random clicks, drags, wheel turns, menus, typed values, dropped files and page changes, while an audio thread plays, under the sanitizers. Its first long run found a real one, in every version since the wave editor: when the mouse button's release gets lost while drawing a wave (a menu, another window) and the page changes, the next move wrote to an eleventh wave slot of three. The window now lets go of what it holds before it takes something new, and a drag survives a new layout only if its control does. 32 sessions of 4,000 events pass; both window tests too (135 and 29).

### 2026-12-24, 00:00 to 00:20 UTC: 207 answers, 1.16.0 made anew, their sounds in the presets

- **The card**: "New reel, its sounds, two FL fixes". So 1.16.0 gets a new draft from its own branch (d8791c9): the finished reel, FL Studio's velocities read right, To piano roll with velocities, the wave editor's fault, and Acid Wire, Tech Roller, Halftime Wobble, Trance Engine and Concert Grand as they tuned them. Its whole reel against the parts they approved: the same to the sample where nothing had changed, -34 to -120 dB elsewhere.
- **The owner's 19 newest answers**: eleven of the acid pack good (Basement Box, Hard Turn, Sub Acid, Square Acid Stab, Goa Spiral, Two Machines, Deep Box, Acid Reese, Basement Chord, Acid Sunrise, Acid Rain). Eight with notes: Rubber Line ("rework it, take inspiration from classic acid lines"), Night Bus ("it doesn't scream "classic acid""), Rave Box ("a bit of variation every 4 bars"), Silver Strings ("tone down the filtler resonance by 5%"), Ballad Grand ("tone down the compressor", "shorten the decay times a bit"), Sunday Acid ("stick to one base note with a bit of bassline type variation"), Acid Fifths ("a few pauses, more variation in note hold timings"), Hollow Strings ("a suspenseful three chord sequence", "less resonance and noise on the high end"). All eight worked in (`acid-notes.txt`) and on the page as the round `2026-12-24-notes-2`.
- **What a classic acid line is to them**: one root all the way, sixteenths with few rests, slides to the octave and back, accents beside the kick, short notes against held ones, and a small change every four bars. A pattern in a preset is one bar long, so the change is played: the last two beats an octave higher. An own knob for that ("vary every 4 bars") is worth asking them about.
- **In the presets now** (`taken.txt`, `tools/sounds_117.py`): thirteen new acid sounds, Acid Wire with the slow wave built in (Song 4 bars, 121 to 1,060 Hz as their hand on the reel), Tech Roller, Halftime Wobble without Grain, and the light compression on 31 acoustic pianos, the seven they took and 24 relatives, each with its own thresholds (`pianos-comp.json`; Study Felt has next to no treble, so it got the other felts' ones). 1,326 presets.
- Levels: every new one plays its own phrase against eight ordinary presets of its kind with the same notes (trims from -3 to +7.5 dB). The limiter stays below -87 dB on all of them. A single hard chord on a compressed piano is 1 to 3 dB softer than before, a whole piece is equally loud.
- The whole engine test: 256 passed, 0 failed.
- **The third ten** (`acid-three.txt`): Mirror Ball Acid, Breakbeat Box, Ghost Notes, Octave Box, Biting Acid, Wide Acid Lead, Glass Squelch, House Acid Stab, Moving Strings, Corner Pluck.

### 2026-12-24, 00:20 to 00:45 UTC: 215 answers, seven more taken, a pattern that changes by itself

- **1.16.0's new draft** is ready and checked: six files, both installers tested, the reel level and in every octave the same as my own render, version 1.16.0 everywhere, no 1.17 filter in it.
- **The owner's eight answers**: `Rubber Line`, `Night Bus`, `Sunday Acid`, `Acid Fifths`, `Silver Strings`, `Hollow Strings` ("let's not use this sequence anywhere but the sound is good to go") and the `Ballad Grand` with less compression ("sound is great now") are taken and in the presets: 1,332 now. Levels by each one's own phrase against eight ordinary presets of its kind (-.6 to +7.8 dB), the limiter below -89 dB on the six acid sounds.
- **Rave Box** nearly: "let's get rid of some of the distortion artifacts at the top end". A drive on a stack of notes makes sums and differences of their partials, a hiss between the notes that a single line does not have. Measured on a held chord as what stands between the partials (`rave/between.py` of that night): Bite .45 with Overdrive .18 had it at -31.9 dB (5 to 9 kHz) and -31.7 dB (over 9 kHz); Bite .28 with Tape .12 at -41.3 and -46.1. It is on the page again. **Rule: on chords little drive, on single lines more.**
- **Fill** (new, their to take or leave): `Sequencer Fill`, Off, 2, 4 or 8 bars. The last two beats of every 2nd, 4th or 8th bar are played another way, only with the pattern's own notes struck again or an octave away: octaves in threes, a roll, two leaps that slide back, a breath; the four take turns. In a song the bars are the song's own, otherwise they count from the key. It answers what they asked for four times in one evening ("a bit of variation every 4 bars").
  Off in every preset: with it off all 337 presets with a pattern play bit for bit as before. On the page as four pairs (`fill.txt`, `fill-page.txt`).
- The whole engine test: 257 passed, 0 failed. The FL window: 135 passed. The Mac window: 29 passed.
- **The last eighteen** of the acid pack are drafted (`acid-four.txt`) and not yet checked.

### 2026-12-24, 00:45 to 01:00 UTC: the pack's last eighteen checked, and the leads begun

- **The last eighteen** of the acid pack against the 19 they have approved, each alone in its own phrase. The approved ones: basses travel from 530 to 690 Hz up to 4.4 to 10 kHz (2.5 to 3.2 octaves, the middle of the treble-weighted spectrum of each half bar), leads from 950 to 1,700 Hz up to 7.3 to 8.3 kHz, pads from 290 to 660 Hz up to 1.8 to 3 kHz.
  `Goa Soloist`, `Pinball`, `Wooden Box` and `Drip` stood still too high (1.0 to 1.5 octaves) and dive now (2.4 to 2.6), `Hard Acid Stab` has the milder drive of the new Rave Box, `Wooden Box` plays a third higher. `acid-four-page.txt` (ten) and `acid-five-page.txt` (eight): 48 sounds in all, ready for the page.
- **Leads: ours against 401 lead patches** by about 28 sound designers for Surge XT, measured with the takes of `synths117.py`. Ours answer to the hand (9.3 dB from soft to hard against .3), are as wide (-10 dB against -13.8) and ring as long. What they lack: their filters stand still (.23 octaves of slow movement in the middle and .34 in the livelier quarter, against .28 and .65), the brightness is much the same on all of them (1.2 to 3.1 kHz, theirs .5 to 3.3), and 25 of the 84 shake from the first moment of a note.
- **Fade** (new): `LFO Fade` for LFO 1, 0 to 60 s, after Fill at the end of the list. The LFO comes in over each note, on Pitch, Filter and PWM, and starts over with a new note in Legato. 2,829 checks of all presets give the same samples as before with it at 0. On the Synth page beside Rate.
  Found on the way: on LFO 2 and 3 the first target hid the name under the Rate knob (since the new look, 1.13). The knob stands a little higher there now.
- **The first twelve leads** as pairs (`leads-one.txt`, `leads-one-page.txt`): a filter wave over four bars that follows the song (1.7 to 2.7 octaves, before: 0 to .4, but Progressive Saw), late vibrato, a quiet octave below, Separation, half the echo and that without lows, a lighter hall with more air. Six leads of the site reel are approved and stay (`Stadium Lead`, `Square Hero`, `Classic Trance`, `Velvet Solo`, `Talk Box`, `Bell Lead`), and so do seven that imitate acoustic instruments.
- The whole engine test: 258 passed, 0 failed. The FL window 135, the Mac window 29.

### 2026-12-24, 01:00 to 01:15 UTC: 1.16.0 merged in, the second twelve leads

- **1.16.0 as it was made anew** (d8791c9) is merged into this branch: its reel, guide, release notes and words on FL Studio's velocities. The code of 1.17 stayed as it was, so no sound changed.
- **The second twelve leads** (`leads-two.txt`, `leads-two-page.txt`), by the recipe of the first twelve. Their filters move .9 to 1.4 octaves within a phrase (before: .1 to .4), except `Silk Triangle`, which has no overtones for a filter to move.

### 2026-12-24, 01:06 to 01:30 UTC: the third ten of the acid pack and Fill are taken; no more previews for now

- **The owner's answers**: Rave Box, Mirror Ball Acid, Breakbeat Box, Ghost Notes, Octave Box, Wide Acid Lead, Glass Squelch and Moving Strings are taken (the lines of Wide Acid Lead and Glass Squelch are not to be used again, only the sounds). All four pairs with Fill: new, so **Fill stays**. Three were nearly there, and they asked to finish them with their notes, without another preview (`acid-three-2.txt`).
- **House Acid Stab, Corner Pluck**: "find a way to reduce the distortion clicks/noise especially when at a lower cutoff". The drive sits behind this filter, so what it adds is not filtered, and where the filter is low nothing covers it. The way: no Distort, and LFO 2 moves the filter's drive with the same wave over four bars that moves the filter. While the filter is low there is no grit, while it is open there is all of it. In the half bars where the filter is lowest the energy from 5 to 9 kHz falls from -42.7 to -57.1 dB on the stab and from -37.6 to -47.1 dB on the pluck, the loudest millisecond over 4 kHz from -14.6 to -23.4 and from -12.1 to -19.4 dB against the level. With the Cutoff turned down by hand it is 10 to 20 dB better too. The start of a note takes 2 ms instead of 0.
- **Biting Acid**: "pauses needed, shorter release decay so the sounds don't overlap". Four rests in every bar of its line, a decay of 520 ms instead of 2.5 s down to a fifth, a release of 10 ms, half the hall, and the same grit that comes with the open filter. Just before the next sixteenth it has fallen by 35 dB, before it was 9.
- **A yardstick for the eighteen that are left**: the loudest millisecond over 4 kHz in the lowest half bars lies at -16 to -26 dB in the sounds they took and at -10 to -15 in those they complained about. Goa Soloist (-10.7), Hard Acid Stab (-11.5), Pinball (-5.9), Box Alarm (-14.5), Bubble Box (-15.3) and Drip (-16.1) need the same treatment before they hear them.
- **All eleven in the presets**: 1,343 now, with levels from their own phrases, styles by hand, nothing for the limiter to do (-50.8 to -90 dB), the Cutoff knob's range as in the ones they took before.
- **The whole window under a random hand** with Fade and Fill in it: 36 sessions, 144,000 events, 645 dropped files, 0 failed.

### 2026-12-24, 01:20 to 02:00 UTC: their notes as a check on every synth preset, pads against other people's, all drafts once more

- **The two sounds with a grit that follows the filter, settled lower**: with a drive of .3 in the middle of the wave, turning the Cutoff knob down by hand still added 5 to 6 dB from 5 to 9 kHz. At .15 with .6 on LFO 2 it does not: `House Acid Stab` -57.6 dB there in its lowest half bars, loudest millisecond over 4 kHz -23.9; `Corner Pluck` -48.5 and -20.0. `Biting Acid` keeps more bite, .3 with .7.
- **An audit of all 774 synth presets** (`dev/bench/clean117.cpp`, 37 s) by what they have said in 230 answers: noise of a drive while the filter is low, clicks at the end of a note, a hiss with the filter closed, notes that run into each other, patterns without a rest; and the range of the Cutoff knob (`cutoff117.cpp`). Grit at a low cutoff shows up in 22. Seventeen of them are gritty sounds they took themselves, the other five promise dirt by name or style (`Lo-Fi Chord`, `Talking Roller`, `Knuckle`, `Twin Pulse Grind`, `Hard Screech`). The two clicks it named (`Jump Up`, `Widescreen Wobble`) are their LFO opening after the key is let go. Six lead sequences run their notes together, by style. No preset has a narrow Cutoff knob. **So nothing to repair there.**
- **Pads, basses and plucks against 1,024 patches** by other sound designers for Surge XT (404, 408 and 212), measured with the same takes:
  - Pads: ours answer to the hand (9.9 dB from soft to hard against 1.3), but stand stiller (.32 octaves of slow movement against .49, 2.3 dB of swell against 4.8) and ring out a second sooner (1.74 s against 2.74).
  - Basses: more under 80 Hz (-.7 dB against -2.0) and less from 80 to 200 Hz (-11 against -7). That is the Low end they asked for. Left alone.
  - Plucks: shorter tails (1.7 s against 2.9), otherwise alike, ours wider. Left alone: a pluck with a long tail gets in the way of the next chord, and they asked for less of that twice.
- **Fifteen pads and synth strings** as pairs (`pads-one.txt`, `pads-one-page.txt`): the ones that stood stillest and are neither in the site reel nor a likeness of an acoustic instrument. A slow filter wave that follows the song (.9 to 1.6 octaves, before .1 to .3), a longer and airier hall, and an answer to the touch where they were squeezed flat (`Pressure Front` 4.5 to 6.9 dB, `Velvet Fog` 7.1 to 8.8, `Minor Nebula` 6.1 to 8.4). Pads stay clean: `Vinyl Pad` has half its crackle, `Tape Memories` and `Cloud Nine Saws` less hiss.
- **The 24 leads dive lower**: they have asked for a wave that can be heard again and again, and theirs turned round at 1.7 to 2.9 kHz. Sixteen start half an octave lower now and open to where they did (`Cutoff` × .7 with .125 more on the LFO, or × .8 with .08). Slow movement 1.35 to 2.2 octaves, before .1 to .4, loudest millisecond over 4 kHz in the lowest half bars from -3 to -12 dB down to -10 to -22.
- **Their tunes are simpler** (`phrases.py`): one short figure that comes back and ends on the root, with rests. "Not a fan of the sequence" was about roaming lines, in a lead's demo too.
- **The last eighteen of the acid pack** have the same grit that comes with the open filter instead of a Distort behind it: `Goa Soloist`, `Hard Acid Stab`, `Pinball`, `Bubble Box`, `Drip`; `Box Alarm` and `Acid Siren` a milder drive. `Triplet Trip` has three rests, `Goa Soloist` stays on its root.
- **Waiting for their ear**, 57 sounds: 18 of the acid pack, 24 leads, 15 pads and synth strings. All rendered, none shown.

### 2026-12-24, 01:45 to 02:05 UTC: what the release of 1.17 needs but their ear

- **The version is 1.17.0** on this branch (CMake, the app, the VST3, About). Nothing is released.
- **A first cut of 1.17's reel** (`tools/site_117.txt`): 39 sounds in 6:24, only what they have taken: seven super saws, three gritty saws, eight of the acid pack, then leads, basses, pads and voices from 1.16's reel, a best of the guitars and pianos, and a big finish. The new ones play the very phrases they heard on the page, with their drums. Peaks are held by 3 dB at most, nothing clips. The lines of Hollow Strings, Wide Acid Lead and Glass Squelch are not in it.
- `tools/site_116.py` is `tools/site.py` now and takes the list as an argument; 1.16's list still plays the same 39 sounds in 6:11.
- **Release notes, README** and the guide's texts are written for 1,343 presets. On Acid 24 the window calls the Velocity knob Accent, and the guide's text says so now.
- Both window tests again after the new number: FL 135 passed, Mac 29 passed.

### 2026-12-24, 01:55 to 02:05 UTC: patterns that repeat the same bar, the code read once more

- **How much a pattern changes from bar to bar** (`dev/bench/patterns117.cpp`, 14 s for all 224 presets with one): brightness over eight bars of one held key. In the 33 they have taken it travels .42 octaves in the middle, in all others .11 (leads), .12 (plucks), .16 (basses, synths) and .24 (pads). Sixteen of them play the same bar to the last sample or nearly so. "Still too monotonous" was their word for exactly that (Tech Roller, 2026-12-23), and what they took in its place each time had a filter that dives over the bars.
- **Twenty-four of the stillest** as pairs (`patterns-one.txt`, `patterns-one-page.txt`): eight basses, five leads, three synths, six plucks, two gates. A filter wave over four bars that follows the song, started lower so that the top stays where it is now (.4 to 1.4 octaves of travel, before 0 to .12), less echo and that without lows, and Fill every four bars except on the gates. `Rolling Sixteenths` and `Trance Bassline` had sixteen equal steps and get accents between the kicks. `Chord Runner` plays the chords of the key instead of minor on every step.
- Left alone: patterns on sounds that imitate something struck or blown, low basses without overtones, chip sounds that are meant to stand still, and everything in the site reel.
- **All code from 1.16 to 1.17 read once more** (engine, window; 1,190 lines of changes): nothing to repair.
- **What a preset costs**: a chord of six takes 2.5 % of one core of this machine in the middle and 5.1 % at most (`Bronze Mist`), a bass or a lead .9 %.
- **Waiting for their ear**: 81 sounds now, in six rounds (18 of the acid pack, 24 leads, 15 pads and synth strings, 24 patterns).

### 2026-12-24, 02:05 to 02:25 UTC: false tones, and risers that land on the bar

- **False tones of the drives** (`dev/bench/alias117.cpp`, 13 s): each of the 773 presets without a real instrument held at its brightest with everything at rest, and what is no overtone of the note weighed against what the note itself hides. On the keys a sound is usually played on (C2 for basses, C4 for the rest) nothing is over the mark but lo-fi and bitcrush, which are made of it. Two octaves higher twelve driven sounds have a faint tone under the note: `Cooling Tower`, `Chainsaw`, `Squeezed Screech`, `Power Tool`, `Sawmill`, `Circular Saw`, `Meltdown`, `Yapper`, `Talking Steps`, `Talk Box`, `Bitter Square`, `Chop Saw`. The cure is the next entry.
- **Risers** (`dev/bench/risers117.cpp`): the eight that rise had envelopes in milliseconds. In four bars at 126 they were at their loudest after .75 to 2.5 bars and at their brightest after 1.25 to 4, and then stood still; at 90 earlier, at 174 later.
- **Rise**, a sixth shape for the LFOs: up once over exactly the bars of its rate, then it stays. With it **8 bars** among the tempos that start with the note. An engine test at 96 and 174 with 4 and 8 bars on all three LFOs: never more than .1 semitones from the line. Every preset sounds as before, to the sample (2,840 lines of `same116` the same). In the window's menu 8 bars stands after Free, although it is saved as the last one.
- **As pairs** (`risers-one.txt`): the eight risers over exactly four bars (Reverse Swell two), quieter and darker at the start, still rising at the last beat, and with a short release so that the drop is clean; three falls that are gone after exactly two bars. **Five new builds** over eight bars: Acid Build (a line on one root whose filter opens, its grit only at the end), Gate Build, Shaker Build, Snare Build, Siren Build (LFO 3 makes LFO 1 turn faster).
- Each demo leads into a beat, so that it can be heard whether the riser arrives on time.
- **Waiting for their ear**: 97 sounds in seven rounds.

### 2026-12-24, 02:25 to 02:35 UTC: Bite and Fuzz without false tones

- **Where they came from**: the filter runs at twice the sample rate, but a straight line between two samples on the way up and a two-point mean on the way down let mirror images through, and Bite and Fuzz are steep enough to bend them, and their own overtones over 48 kHz, down under the note.
- **What was done** (`engine/Voice.h`): the two curves give their mean between the last sample and this one, from the area under them (`Filter::Bend`), and two short chains of all-pass stages take the mirror images out on both ways (`Filter::Twice`, 60 dB). Each alone helps by half: the chains leave the lowest tones, the mean leaves those over the note. The gentle fall in the treble of the old way is kept on purpose. Soft and Warm stay as they were.
- **What it gives**, all false tones together against the sound, at C6: `Power Tool` -32 to -45 dB, at C4 -39 to -53; `Meltdown` at C4 -38 to -60; `Chop Saw` at C4 -40 to -61. The loudest tone over what the note hides: `Chainsaw` 18 to 6 dB, `Circular Saw` 14 to 0, `Cooling Tower` 23 to 3. What is left in `Squeezed Screech`, `Bitter Square` and `Yapper` comes from the Distort effect, not from the filter.
- **What it does not change**: the 61 presets that use the two drives are as loud as before within .03 dB and as bright: single thirds of an octave differ by .12 dB in the middle and .6 at most, but for one very quiet one in `Talking Steps` (1.2).
- **What it costs**: these 61 take a tenth more time, 4.2 % of one core at most for a chord of six (`Sawmill`, 3.8 before); the heaviest preset of all is still another one.
- **Older projects** keep the old way to the sample (flag 128 in the saved state, `taps`; 2,840 renders compared) until a preset is picked anew.
- **Four riser drafts** had their second LFO target one line off (Pan where the phaser was meant): corrected, and the round made again.

### 2026-12-24, 02:35 to 02:52 UTC: knobs that glide, and automation as it is drawn

- **Measured** (a clean saw at G#5, what is heard between its partials while a knob moves): automation in steps of 5 ms, as FL Studio hands it to the native plugin, leaves -60 dB in a sweep of nearly five octaves in a second, which nobody hears. In steps of a whole audio block, as the VST3 took them, it is -46 dB with blocks of 512 samples, -34 with 1,024 and -30 with 2,048: an audible row of steps. And a **hardware knob** sends 127 steps for the whole turn, eight cents short of a semitone each on the Cutoff knob: -37 dB, with some resonance -25.
- **The knob glides** (`Synth::Hand`): a value that keeps changing walks in a straight line from step to step, for as long as the steps are apart (up to 50 ms for small ones). A single large change, a drawn jump or a gate, still counts at once (a jump of 24 dB is there after 30 ms, as before). The same for the mod wheel and the pitch wheel. Now: -57 to -61 dB for the hardware knob, -79 to -81 for automation in blocks of up to 1,024 samples.
- **The VST3 takes automation as it is drawn** (`Line` in `vst3/TapparSAW_VST3.cpp`): every point a host sends counts at its own sample, with a straight line between them, as Steinberg's rules have it. Until 1.16 only the last point of a block counted, from the block's start. A host that sends one value for each block gets a glide over the block.
- **The sustain pedal in the VST3** and all other controllers count at their own sample too. A pedal lifted and put down again within one block never came up before, so the old notes rang on into the next chord, above all when a song is exported in large blocks.
- **Tests**: two in the engine test, six in the VST3's stand-in host (four of them fail on the VST3 as it was), 47 of 47 in Steinberg's validator. New: `bash dev/vsttest.sh`. Every preset sounds as before, to the sample (2,840 renders).

### 2026-12-24, 02:52 to 03:15 UTC: the same sound at every sample rate, and memory

- **Every preset at 44.1, 96 and 192 kHz against 48** (`dev/bench/rates117.cpp`, a chord for 1.6 s and its end). At 44.1 the 1,344 sounds are as loud as at 48 within a hundredth of a dB in the middle. At 96 two things were not: **noise** was 3 dB softer (white noise spreads over twice the width), and an **acoustic guitar's body and other strings** rang twice as loud, 1.3 to 2.5 dB in the whole sound, at 192 kHz up to 8.8 (`Steel Arp`), because a resonance adds up sample by sample and gets twice the kicks.
- **Repaired** (`Patch::hiss`, `GuitarChamber::setup`): noise within .05 dB, the guitars within .2 in the middle, `Steel Arp` at 192 kHz +.6. At 48 kHz every factor is exactly 1. Projects from before 1.17 keep the old levels. An engine test for both. Everything else differs by less than .7 dB and stays as it is.
- **Knobs in the VST3** follow a drawn line without the 15 ms they lagged behind it in the first version; only the mod wheel keeps them, because its messages come unevenly.
- **Random playing into the VST3** (`tests/Vst3Host.cpp`): 1,500 blocks of 0 to 4,800 samples with 5,700 points of automation on every knob, the pedal, the wheels and program changes, in any order and some beyond the block's end. No harm done.
- **Memory**: 5 MB for each instance that plays, whatever the preset.
- **The test script** compiles in parts and only what is asked for: one block of the engine test is there in 20 s instead of 40, all of it in 2:10 instead of 3 minutes.

### 2026-12-24, 03:15 to 03:35 UTC: more notes than voices, and what a block costs at worst

- **More notes than voices**: two bars of sixteenths on `Concert Grand` with the pedal down want 76 voices, a pad with a long release 130. With all 48 in use the **oldest** note was cut off from one sample to the next: under a pedal that is the bass, and it clicked (over 5 kHz up to 17 dB more than the music itself in those 2 ms). Now the **softest** makes room and fades out in 10 ms. In the piano piece the loudest click went from -15 dB to -52 against the level, and what is lost of the music from -20 to -30 dB. Costs .1 to .3 % of a preset's processor time and .3 MB. On pads nothing was to be heard before either.
- **What one block costs at worst** (a quarter of the presets, blocks of 128 samples): the first block of a chord of six is the dearest, 19 % of the time there is on one core at most (`Alternative Rock Riff`), 14 on the pianos, and less than twice the usual everywhere else. The first instance is made in 4 ms, the next in 1, a preset is loaded in 3.5 at most.
- **The open window** draws nothing while nothing sounds and nothing moves, but for the effects page, whose spectrum was drawn 15 times a second over silence: repaired.
- **Random tests** (`dev/fuzz/run.sh`, now side by side and with knobs that move, five sample rates and values that are no numbers): nothing found in project data, presets, audio files and 144,000 events in the window. One value that is no number, sent to a knob by a host, would have silenced an instance for good; such values are left out now.

### 2026-12-24, 03:35 to 04:05 UTC: the first note, and the button New sound

- **The first note after another preset was picked** (336 presets, each picked while the synth slept, then the same chord five times): on 17 of them the first chord's first 25 ms were off by 2 to 5 dB (`Overdriven Lead`, `Octave Monster`, `Exact Pluck`), because the effects' mixes, the compressor and the equalizer glide in over 10 ms, and nobody had told them that there was nothing to glide from. The output's volume did the same over 16 samples, so a preset 20 dB softer than the one before began with a tick 15 dB too loud. After a rest everything is in place from the first sample now (`Effects::wake()`, `Compressor::wake()`, `rested` in `Synth`). What is left differs by the preset's own movement. Projects from before 1.17 keep the old start.
- **Morph's start** (227 presets, the first chord after a project has been opened against the next ones): one is off by more than 2 dB. Tried: Morph waiting for the first sound, and a quicker levelling. Neither came closer, so it stays as it is.
- **The button New sound**, 192 sounds in all kinds, measured like the factory presets: 14 went over the point where the output is held back when a chord is struck hard, by up to 5.4 dB, half of them over the factory presets' own mark. `polish()` plays that chord now (`hardChord`) and turns such a sound down, by .2 to 1.8 dB here. Grit at a low cutoff: 2 of the 123 that can have it, and five that are noise by design. Notes that run together: 2. Making one takes .31 s.
- **What a preset leaves behind** (every third one): all are asleep 5 to 26 s after the keys are up, none leaves a constant voltage, and none costs more while it fades.
- **Tests**: three more in the engine test, 266 in all.
- **The demo reel** did not build on GitHub: `tools/render_16.cpp` still called `oldest()`, which is `quietest()` since the night's work on many notes. Repaired there and in four other players, and `dev/toolcheck.sh` reads all 83 tools against the engine now.

### 2026-12-24, 04:05 to 04:25 UTC: our hall against others'

- **Measured**: a click through our Reverb, through both reverbs of Surge XT and through Vital's, at the settings our pads, leads and plucks use, and the reverb settings of 735 of Surge's patches by about 25 sound designers.
- **The treble dies too soon**: at 4 kHz our hall rings .42 times as long as at 1 kHz, at 8 kHz .2 times. Theirs, at the middle of what the designers chose, .65 to .76 and .38 to .5; the darkest tenth of theirs is where ours always is. The reason is simple: all 1,094 presets with a reverb have Damp where the knob starts, at 40 %. At 10 % ours is .63 and .34.
- **What was done**: the 62 waiting drafts with a hall have Damp at 10 % (20 % on strings, driven and very resonant sounds) and 7 to 12 % less of the hall. While a note is held nothing changes (.1 dB), a second after it the tail is 4 to 10 dB brighter between 2 and 8 kHz. The presets themselves stay as they are: `dev/run-117/halls-one.txt` is a round of eight pairs that asks.
- **Ringing** (how far single tones of a late tail stand out, 2.0 for a perfectly even one): ours 2.4, Surge's 2.5, Vital's 2.04. With the acoustic pianos' second set of eight lines ours comes to 2.15, with longer ones to 2.05, for .1 % of a core. Left as it is: it is a fine point, and it would change every sound with a hall.
- **How soon it is dense**: 60 to 95 ms, like Vital's.

### 2026-12-24, 04:25 to 05:00 UTC: from one sound to the next

- **Measured** (300 pairs of presets by chance, a chord of four): the next preset is picked while something still sounds, as with the Next button of a controller. **150 ms after the keys went up**, 53 of 300 were more than 3 dB louder for a moment than the sound that was ringing out, 44 by more than 6, `Mandolin Pick` to `Minor Stab Bass` by 36; 51 clicked. **With the keys down** 9 went more than 3 dB over both sounds, by 10.9 at worst, 15 clicked.
- **Why**: a preset is about 250 knobs that arrive one by one, some jump and some glide, and the filters, the echo and the hall were still full of the old sound when the new volume and the new mixes came.
- **Repaired** (`Synth::Change`, `turn()`, `take()`): the old sound keeps its knobs and fades out in 5 ms, then all of the new one counts at once, with empty effects. After the keys went up: none of 300 louder, no click. With the keys down: 2 over 3 dB, 3.9 at worst, which is the new sound's own attack.
- **Held keys** (648 pairs, two for every kind of preset against every other: keys, mono, legato, patterns, arpeggios, pianos, guitars and licks): in 96 the new sound stayed more than 20 dB softer than when the chord is played in it, because a piano or a guitar was never struck, an arpeggio waited for new keys, and a chord from a lead stayed one note; 237 were more than 6 dB off. Now the keys that are down are played anew in the new sound, but a synth's note starts from the loudness it had, so a slow pad is there at once. None silent, one more than 6 dB off, no note hangs after the keys go up.
- **Not touched**: a single knob, one step of Undo or a host's (up to 12 knobs) glides as before; a phrase of the player's own goes on in time; where nothing sounds the new preset is there at once, to the sample. Older projects 0 of 2,840 differ.
- **Two more, found on the way**: switching the arpeggiator off under a held chord left the key silent whose turn had just been, and switching it on let the chord drone on until new keys came. A piano's hall kept its second set of lines when a host asked for silence.
- **Tests**: five more in the engine test, 271 in all; 1,492 changes from one thread while another plays, under ThreadSanitizer, and 1,817 under AddressSanitizer: nothing.

### 2026-12-24, 05:00 to 05:20 UTC: every preset over the keys

- **The bench** (`dev/bench/keys117.cpp`): nine keys over the range that suits the kind of sound, for every preset but the effects: is it in tune, does it stand in the middle, does it come in time, and are its low keys as loud as the high ones. New drafts can go through it too.
- **In tune**: 1,263 of 1,282 within 8 cents once a fall at the start is over; the rest are tape wobbles, vibratos, sirens and scoops that are meant. One fault: `Steel Pan` (and `Steel Sunset`, the pattern made of it) starts 90 cents sharp and is still 36 too high after 150 ms, because its pitch envelope of a semitone has the filter's long decay. Ten more fall by more than a semitone at the start, which is what a drop, a log drum or a hoover does.
- **Low keys**: `Liquid Tines`, `Cassette Keys` and `Roller Keys` lose 11 to 14 dB towards the left hand, `Male Choir` 7: their high-pass stands at 160 to 300 Hz. A dub chord, a bubble and two frosty pads do the same, and there it belongs to the sound.
- **In the middle**: super saws, basses, leads and pads within half a decibel to one. Seven kalimbas and wood bars lean 2 to 2.5 dB to the right, because one strong tone of theirs stands there (`Body::tune`); swapping sides does not help, and it is little. The pianos have their low strings on one side, as a player or an audience hears them: 3 to 5 dB in the lower half, nothing over the whole keyboard (recorded ones 1 to 3). Left as they are.
- **In time**: 41 come later than 45 ms (pads 150), all of them swells, bows and choirs.
- **Six repairs wait as pairs** (`dev/run-117/repairs-one.txt`): Steel Pan and Steel Sunset with a fall of 20 cents, the three electric pianos with the high-pass at 90 Hz, Male Choir at 80. No preset changes before the owner has picked.
- **An echo while the tempo changes**, at once or as a ramp: no click with any route.
- **From one piano or guitar to the next** something of the old one's case and open strings rang on at -50 dB. `flush()` clears them too now, and the test has two more pairs.

### 2026-12-24, 05:20 to 05:45 UTC: high sample rates, and do patterns keep time

- **Patterns and arpeggios keep time** (`dev/bench/timing117.cpp`): sixteenths and thirty-seconds over 64 bars at 126.37 beats a minute, in blocks of 64 to 2,048 samples at 44.1 to 96 kHz. Every step is there, at worst .8 ms after its time with the sound's own rise in it, and nothing drifts.
- **A held note at high sample rates**: a piano's low E went from -24 to -47 dB in 15 seconds at 48 kHz, stayed at -24 at 96, and at 192 kHz it grew from -22 to -6. Every modelled instrument but the organ-like ones has partials that are turned by a complex number each sample, and the sine that makes this number is up to 3.5 millionths too long. At 48 kHz a low partial loses 1.5 dB a second less by that, and with this the instruments were fitted by ear and to recordings; at 96 kHz it was 3 dB and at 192 six. Above 48 kHz the number has its right length now, times what 48 kHz adds in the same time (`Modes::tune(…, even)`). The same notes now fade alike to a tenth of a decibel or two at every rate.
- **The boxes were too small**: the echoes inside the acoustic guitars' body (up to 5.9 ms), the pianos' case (24 ms) and the electric guitars' room (26 ms) have lines of 512 and 2,048 samples, enough for 48 kHz. At 96 kHz the longest of them, at 192 most, were cut to the same length, so they rang in step: a steel guitar with Body up was hollow and 6 dB softer. The lines are as long as the rate needs now (`prepare()` in `GuitarChamber`, `PianoCase` and `Effects`).
- **Measured** (`dev/bench/rates117.cpp`, every modelled preset at 192 kHz against 48, mean difference over thirds of an octave, the middle preset of each instrument): tines 2.7 dB before and .2 now, reeds 1.8 and .2, the grand 1.8 and .4, steel guitars 1.6 and .8, the bass guitar 2.0 and .1. In level a steel guitar's drone was 7.7 dB softer and a reed bass 4.5 louder; now most presets are within .3 dB, and what is left (up to 1.2 on a short sax) is chance.
- **Who hears it**: whoever works at 88.2 kHz or more, and the standalone app on a PC whose output runs at 96 kHz, as a gaming headset's mixer does. At 44.1 and 48 kHz all 1,344 presets are the same to the sample as before, and so are projects from before 1.17 at every rate (flag 128 keeps the old lengths and the old fade). A new block in the engine's test holds three notes for 3.5 seconds at three rates.

### 2026-12-24, 05:45 to 06:10 UTC: the audio thread and memory

- **No request for memory while sound is made**: every preset, every phrase, on one core and on several, with each request counted. Only Axechops made any: `std::stable_sort` asks for a buffer, several times whenever a phrase is built (at a key and at each round), 5,200 times over all presets and phrases. On a busy PC such an answer can take too long and crackle. `inOrder()` in `Chops.h` sorts without memory now; the notes are nearly in order already, so it is as quick. All 1,904 phrases with 24 settings each (5.6 million notes) and all presets are the same as before.
- `tests/PlayerTest.cpp` counts the requests over every third preset and every phrase from now on (7 s here; the engine before fails it with 10,450).
- **The slowest block while a phrase plays**, at a buffer of 64 samples: .23 ms of the 1.33 there are (a house piano's first chord), 20 thousandths for the middle phrase.
- **A step to the next preset** takes .07 ms, up to 3.5 for one with a Morph instrument, which is unpacked then. With the window closed FL Studio's audio thread does this at the press of a button: left as it is.
- **FL Studio's Smart disable** stops processing a plugin while it is inactive; FL's manual warns that notes may then not start when expected and that things drift out of step. TapparSAW says now that it can't be switched off like that (`FPF_CantSmartDisable`): it falls asleep by itself five seconds after the last sound and costs nothing then, and Play in the window, the window's keyboard and whatever is on Hold work without a note of FL's. Tried: patterns, arpeggios and phrases with rests of 6 to 24 seconds go on in time, with the key held or on Hold.
- **In mono** (a phone, a club's bass): no preset loses more than 3 dB, basses nothing, and where a sound has weight under 120 Hz the low end keeps all but 1 dB at worst.
- **The same note sixteen times**: the basses are .4 to .5 dB apart in the middle, whole and in the low end. Reeses beat by 4 to 5, as they are meant to, and bass guitars vary by 4 to 6, which is their player's hand. Pads and choirs are heard here while they still fade in.
- **The synth presets at 96 kHz against 48**: 13 of 772 differ by more than 1.5 dB in the mean of the thirds, and that is chance: two notes at the same rate with another random start differ as much.
- **The largest saved sound**: a Morph recording is kept as 12 seconds of 24 bands, 29 kB, far under the megabyte that a project may bring.


### 2026-12-24, 06:00 to 06:15 UTC: the answers as a measure for the drafts

- **All 230 answers against the sound itself**: 19 measures of every clip's first eight seconds (brightness and how it moves, low end, notes a second, rests, pitches, how much rings between the notes, width), 206 of them synth sounds, 124 of those taken. The taken ones use fewer pitches and change pitch less, are a little wider and have a little room between the notes. A simple model of these measures guesses a round it has not seen right seven times in ten, and on single lines only six: it is a hint, not a judge.
- **The clearest single thing is room**: of 16 single lines without any reverb or echo 3 were taken, of 108 with a little 54. Eight of the waiting patterns were bone dry (Rolling Sixteenths, Trance Bassline, Octave Disco, Offbeat Bounce, Bass Chase, Jump Up Bounce, Electro Robot, Disco Chops). They have the light room of the acid basses that were taken now, 6 % and 1.4 seconds, with its lows out, so the low end stays dry.
- **The demos of 17 leads still wandered** through four chords or over eight different notes. They stay on one root now, the same bar three times and a small change in the fourth, four or five different notes in all (`dev/listening/phrases.py`).

### 2026-12-24, 06:15 to 07:10 UTC: the window, names, and projects of the published versions

- **1.16.0 is published** (01:05 UTC), so nothing waits for that any more.
- **Four faults of the window**, looked for after NiilBongo's thread had found their like, all of them in the published versions:
  - A new window size picked on the Presets page left the search box where it was (`refit()`, `placeSearch()` in `ui/Panel.cpp`).
  - With several windows open, a size, a look or the keyboard picked in one left the others half drawn: these three belong to all windows. Each looks at every tick now if they changed (`changed()`).
  - FL Studio may close the window while one of its menus, questions or file dialogs is open. The menu stayed on the screen, and what it was opened from read memory that was gone (shown with AddressSanitizer, `maybeClose()` in `dev/fuzz/PanelFuzz.cpp`). The platform's four waiting calls end by `PanelGone` now (`ui/Platform.h`), and the menu closes with the window.
  - Numbers were read with the C library, which a plugin on a Mac shares with its host: once a host has set Finnish or German, "0.5" was 0 (shown with a real Finnish locale). `readNumber()` in `engine/Text.h` takes a point or a comma, also in the app's tempo box, which read 128,5 as 128.
- **Names** (`wholeText()` in `engine/Text.h`, `cleanName()`): New sound cut a recording's name after 22 bytes, which can halve an ä; the Mac makes no text of that and its save dialog raises an error, and Windows' file library throws at it. Names out of files and projects are in whole letters now, a name Windows keeps for a device ("Aux", "Con", "Com1") gets a mark behind it, and a file whose name is no text at all is passed over. The damaged-files test reads 60,000 made-up names with C++'s own reader.
- **A net at the window's edge**: any error thrown in the window ends there (`proc()` in `ui/PlatformWin.cpp`, `hand()` in `ui/PlatformMac.mm`) and no longer ends the host.
- **Projects of the published versions** (`dev/old.sh <tag>`, `dev/bench/old117.cpp`: both engines in one program): every preset of 1.10.2, 1.11.1, 1.12.0, 1.13.0, 1.14.0, 1.15.0 and 1.16.0, saved by that version and opened by both, plays a note with a bend and the wheel, short notes, a chord under the pedal, and a phrase saved with it. **1.16.0: all 1,291 the same to the sample**, also with the song running. Before 1.16 all 987 presets that are not guitars, basses or acoustic pianos are the same too (1.10.2: all 718); those three were changed on purpose in 1.16.
- Tests: engine 274, FL window 142, Mac window 29, VST3 23 and 47, player 17.

### 2026-12-24, 07:10 to 07:37 UTC: edges of time, and several cores at once

- **Real Windows and Macs**: the window's repairs of 06:15 passed on GitHub's Windows and on its Macs with Intel and Apple chips.
- **Below 20 kHz Morph gave no numbers at all** (NaN from the first sample): at 8, 11 and 16 kHz all 227 presets with Morph were silent for good. The bands above .44 of the sample rate have no place there, all fell on the same frequency, and the sum that shares the sound out among the bands had no answer. They get no bell now (`MorphBank::solve()` in `engine/Imprint.h`). A headset used as a phone runs at 16 kHz, so this could happen in the standalone app; from 22.05 kHz up nothing changes, to the sample.
- **A tempo or a place in the song that is no number** (or 1e30 beats) read outside the pattern: `setTempo()` and `setTransport()` take only what a song can have.
- **A net at the engine's end**: one sample that is no number stayed in the hall and the filters for good, and in FL Studio it silences the whole mixer. `block()` sees it now, gives silence for that block and starts afresh (`startOver()`); the next key plays. `Synth::rescued` counts how often that was needed, and every test fails if it was needed at all.
- **Odd time** (`dev/fuzz/TimeFuzz.cpp`, now in `dev/fuzz/run.sh`): counts before the first bar, jumps, loops, tempos from 1.5 to 5,000, blocks of 1 to 8,192 samples, sample rates of 8 to 384 kHz; 2,814 sessions, none failed. Twelve sounds held or playing for up to an hour end as loud as they began.
- **Several cores** (`dev/fuzz/threads.sh`: the window, the audio thread and the helpers under the thread sanitizer) found three places, all repaired:
  - A wave that is drawn while a note sounds: the table it fades out of was given free in the middle of a block, while the first steps of the block still read it, so the window could build the next wave in it. It is given free at the start of the next block (`WaveSlot::settle()`).
  - What guitar strings leave for each other (`FretHand`: how hard the hand moved, whose turn it is of a bassist's fingers) was written from several cores at once. It is atomic now, and the hardest move counts, as before.
  - How many helpers there are was read while they were being started. FL Studio, the VST3 and the app hold a lock there, only the test's own host did not; it does now, and the count is atomic too.
- **1.16.0's projects**: all 1,291 the same to the sample with all of this. Tests: engine 277, FL window 142, Mac window 29, VST3 23 and 47, player 17, every tool fits.

### 2026-12-24, 07:37 to 07:57 UTC: the standalone app's outputs and keyboards, and saving

NiilBongo's thread had found these in its app, which is built the same way. All of them were in 1.16.0 too.

- **An output another program has to itself** was tried once, and then the app stayed silent until somebody picked an output: Windows doesn't tell when an output is free again. The title says what is wrong now, and the app tries every two seconds (`over` in `app/Standalone.cpp`).
- **With the chosen output unplugged**, every message about any device started the sound anew, a cut each time. It starts anew only when nothing plays or the chosen output is there. While it is away the app follows the Windows default.
- **Notes played without an output** waited, up to 1,024 messages, and came all at once when it was back. A key struck more than .3 s ago is passed over, and a queue that ran over is thrown away whole (`Player::drain()`).
- **A keyboard pulled out** with the pedal down left notes hanging and every later note held: its pedal and wheels go back now. The list of keyboards is read .3 s after Windows says that something changed, not only every two seconds, so one that is pulled out and put back is opened again, and after sleep all are opened anew.
- **Closed and started again at once**, the second start found the first still on its way out and ended itself. It waits for it now, up to five seconds.
- **Saving** (`engine/Files.h`): a file was emptied first and then written, so a full disk cost the old preset. It is written whole beside the old one now and takes its place only then. The app's own sound was kept like that already, but asked whether the writing had failed before the last bytes were out.
- **Saving under another preset's name** replaced it without a word. A small menu asks now: replace it, or save with a number behind the name. A preset's own name asks nothing.
- **Favourites and the recent presets** are one list for all windows and the app, but each window wrote the list it had read when it opened, so stars set in two windows cost each other. The list is read again before it changes (`toggle()`, `remember()` in `ui/Panel.cpp`).
- `tests/AppTest.cpp` is new: the app's own source with a pretend sound card, also on GitHub's Windows. The app before fails it at nine places. Tests: engine 280, FL window 144, Mac window 29, player 19, the app under Wine 15 and 15.

### 2026-12-24, 08:00 to 08:55 UTC: the computer's keys, a host's panic button, an export, and effects that come on again

Found by reading the window and the wrappers, then proved by checks that fail on the version of this morning. All of it was in 1.16.0 too.

- **The app and the saving** of 07:37 passed on GitHub's Windows and Mac.
- **The computer's keys stayed with our window** after a typed value, and with the search box for as long as the Axechops page was open, because opening the page took them. In a host the space bar and the typing keyboard do nothing then until you click on the host. The standalone app could not play a phrase from the computer keyboard on that page at all, though the guide says it can. The window remembers who had the keys and gives them back after a typed value, after Enter and Esc in a search box, and at any click beside it. A key that reaches the window and has no use there goes on to the host's.
- **On a Mac** the search box's class had one name in all our plugins (FL Studio version, VST3, NiilBongo): with two of them loaded, one plugin's box ran the other's code. The name carries the plugin's own now, and a test looks at every class.
- **All notes off, all sound off, reset controllers** (CC 123, 120 and 121, what a stop or a panic button sends): the VST3 passed over the first two, and the third left the wheels and the pedal where they were. In the app, all sound off left a phrase on Play running. `Synth::silence()` ends everything the way one sound makes room for the next: silent after 5 ms, nothing echoes on, and a key pressed with it plays.
- **An export at another sample rate** stopped a phrase on Play, so it was missing in the file (`setSampleRate()`). It goes on now, and one on Pause keeps its place. A plugin that is switched off and on again, as some hosts do before an export, began with a click of up to -21 dB from the sound before; `drop()` and `flush()` empty the last stages too now.
- **Delay, reverb, chorus, phaser and distortion with their mix at 0** stand still, and what was in them stayed there. Automated up again, a delay first played the echo of whatever had sounded when it was last on (-18 dB, the note itself was -12), a reverb its old tail (-19). An effect that comes on again starts empty (`Effects::empty()`). Projects from before 1.17 keep it as it was.
- Tests: engine 282, FL window 149, Mac window 47 (the 29 above were only the end of its list), VST3 25 and 47, player 21, the app under Wine 16 and 15. Random: 16,000 clicks, keys and drags in the window with four starts, 6,000 projects, 6,000 files and 63 odd songs, 0 failed; no warning from the thread checker. 1.16.0's projects: all 1,291 the same to the sample.

### 2026-12-24, 08:55 to 09:24 UTC: what a host sends, and typing on a Mac

GitHub's Windows passed everything of 08:55. Its Mac failed two of the 47 window checks, and that led to an old fault (last point).

- **Automation clips in FL Studio**: the numbers of `REC_FromMIDI` were taken for 2^30 by the host's version here. **That was wrong**, see 09:28.
- **Max polyphony** in FL Studio's channel settings needs nothing from us: "Fruity manages polyphony" (the SDK's header).
- **FL Studio's hint bar** names the preset after Next, Previous or a click on a preset, also with the window closed (`PanelHost::loaded()`). It stopped at whichever knob FL was told of last.
- **A panic button in FL Studio** (CC 120) reached nothing that FL knows nothing about: a phrase on Play, an echo, a key held in the window. CC 121 puts the wheel and the pedal back too.
- **The VST3**, three things NiilBongo's thread had found in its own:
  - What the window turns comes back from the host a block later, like automation. Of two presets picked one right after the other, the first one's 31 knobs came once more over the second. A value that was sent from here less than a second ago is passed over once (`tell()`, `ours()`).
  - A loop that jumps back in the middle of a block: the host only says where the loop is. The song's place jumps at the loop's own sample now, so an LFO on the song or a phrase no longer runs on for the rest of the block (measured with a falling wave on the volume: -50 dB right after the jump against -38, now -38).
  - A host at rest (stopped, its audio off) keeps what is turned in its own list of knobs for the next block, so a project saved then had the old value. It counts at once when no block has come for half a second.
- **Typing on a Mac.** The two failed checks both open the box for a value first. It was opened with `makeFirstResponder:` and then `selectText:`, and Apple's page says of the second: "Ends editing in the text field". So on a real Mac the box took its own end for the user's and closed at once: no value could be typed, no preset named and saved, since the first Mac version. GNUstep, on which the Mac window is tested here, only marks the text. The box is opened once now and its text marked through the text view. The Mac test types a value, gives one up with Esc, turns the wheel, drops a preset on the window, searches with the keys and, on a real Mac, saves a preset through the menu.
- Tests: FL window 151, Mac window 52 here, VST3 28 and 47, player 21, the app under Wine 16 and 15; random hands in the window, three starts with 4,000 events each, 0 failed. The engine is the one of 08:55.

### 2026-12-24, 09:28 to 09:33 UTC: FL Studio's automation numbers, put right

The change of an hour before would have held every automated knob at its bottom. NiilBongo's thread found it by reading on, before any build with it was out.

- **What holds.** FL Studio 20 and later has finer numbers for clips, its own LFOs and linked controllers (0 to 1,073,741,824 instead of 65,536), but asks each plugin first whether it takes them: Dispatcher 50, `FPD_UseIncreasedMIDIResolution`, "return 1 if increased MIDI resolution is supported" in the newer header. Dplug's source answers 1 there and says "this seems related to REC_FromMIDI having an updated range" (https://dplug.dpldocs.dlang.org/source/dplug.flp.client.d.html). Our Dispatcher has answered 0 to it since 1.0, so FL sends 0 to 65,536, which is what 1.0 to 1.16 read. Nothing was broken in them.
- **What was wrong.** 207fcdd read 2^30 from the host's version alone, without having said yes: a clip at its very top would have given 4 of 65,536.
- **Now** as in 1.16. We go on answering 0, since 65,536 steps are more than anybody hears, and a number far above our range is still read as one of the finer ones, should it ever come unasked.
- **The test** asks as FL does: the stand-in host puts question 50 to the plugin, sends the numbers that go with the answer, and wants the knob at every hundredth of a clip where it was drawn. A plugin that says one thing and reads the other fails now. A second one is never asked, like in FL Studio 12.
- The lesson: a number in two documents is half of an agreement. The other half is what the plugin has said about itself.

### 2026-12-24, 09:33 to 09:55 UTC: Undo, and what a project keeps

A new random test (`dev/fuzz/UndoFuzz.cpp`): the real window without a screen, a click, a drag, a wheel, a menu, a typed value or a dropped file, and after each change one Undo must give back the saved state to the byte, and Redo the change. Rows of steps too, and the host must have heard of every knob that moved. It found, one after the other:

- **A recording in Morph in which nothing rings** got a body when its project was opened again. The analysis finds no modes in it (a steady hiss, for one), the project says "none", and opening it took that for a project from before 1.4 and made a body from the map: 24 harmonics that were never there. With one second of white noise the difference was as loud as the sound (-22.9 dB against -21.4). The same after Undo, and in Vary and Polish. Projects of 1.17 stay without one. Projects of 1.4 to 1.16 play as those versions opened them.
- **A drawn wave left over.** Opening a sound without one left the last sound's wave in the slot, unheard, until somebody picked Drawn from the menu: then it played, but the project didn't save it, and after opening it was a saw. It is a saw from the start now.
- **Trying presets, Undo, trying another**: the second one was no step of its own, so Undo did nothing. `travel()` ends the trying now.
- **Empty steps.** A click on a knob without turning it, a turn of the wheel at the end of a knob's way, a right-click that chose nothing: each was a step in which nothing changed, and emptied Redo. One of twelve random actions left such a step. None does now.
- **An own preset that was no longer playing.** After one of your own presets and then a built-in one, the window still held the own one's file: the arrows lit the wrong row on the Presets page, More like this started from it, Save offered its category, and saving under its name replaced it without asking.
- Also: a preset that could not be written gave the sound its name all the same, and a damaged own preset, tried right after an Undo, could take a step from an empty list.
- **Result**: 63,000 random actions in 42 sessions, 9,983 changes, all of them back and forth to the byte, 0 failed. The test is part of `dev/fuzz/run.sh`.
- GitHub's Mac did not build 207fcdd: `sel_isEqual()` wants `<objc/runtime.h>` there. The typing box still waits for its proof.


### 2026-12-24, 09:55 to 10:58 UTC: GitHub's answers, and the note of a recording

**GitHub on fd149c1.** Windows stopped at the engine test after half a second: one new check put a whole `Instrument` on the stack, which has 1 MB there. Mac: the typing boxes are proven at last ("a value box: opens, stays, 6 of 6 letters marked, 440 typed gives 440.0 Hz", "Save: asks for a name"), and two new checks failed. One had been fitted to the stand-in Mac here, where the text of a box comes late. The other was real: a Mac gives the name of a dropped file with its marks apart ("a" and two dots), a typed name has them in one letter.

- **The search** took Ä and ä for two letters, so "äijä" did not find an own preset called Äijä Bass. It compares letters without case and marks now (`browse::plain()`), and "aija" finds it too. Names of dropped files are put together (`platform::composed()`).
- **An arrow key right after the last typed letter** stepped through the list from before that letter. The window looks at the box first (`words()`).

**Which note does a recording sit on in Morph?** Measured with recordings whose notes are known: 491 of pianos, guitars, basses and strings, a real Stratocaster's 88 chords, 97 chords mixed from single notes of pianos and guitars, and 1,330 made-up ones (chords, deep basses, 808s, bells, vibrato, noise). In tune and in their own octave, before and now:

| | before | now |
|---|---|---|
| real recordings, in tune | 432 of 491 | 480 |
| the same, in their own octave | 329 of 491 | 480 |
| a Stratocaster's chords | 56 of 88 | 88 |
| chords mixed from real notes | 36 of 97 | 93 |
| made-up chords, basses, drums, bells | 427 of 842 | 790 |

- **Deep notes**: the pitch was looked for down to 55 Hz only, so the open E of a bass sat an octave or a twelfth off. A second look goes down to 27 Hz when nothing above repeats itself. The cut into single sounds took the quiet moment between two swings of a deep string for a pause.
- **Chords**: the loudest partial of any note gave the key. It is the deepest partial louder than a tenth of the loudest now, and a still deeper one when its 5th and 7th partial are heard. All the chord's notes stay in the body.
- **Falling pitch** (808s, toms): the pitch is followed from the note it settles on, in both directions, and the recording is straightened only if that makes its lines sharper.
- **Vibrato**: what the straightening missed went into knock and breath. A sung note with vibrato had a breath of .90; it has .02 now.
- Not solved: four piano chords on C2 or with a weak lowest note, and dead notes, which have no pitch.
- Projects keep the body they have, and the built-in instruments are ready-made: only a recording dropped into 1.17 is heard anew. 121 ms instead of 107 for each.

Tests: engine 289, FL window 151, Mac window here 52, VST3 28 and the validator's 47.

### 2026-12-24, 10:58 to 11:02 UTC: a wave out of a recording

The wave editor takes one cycle out of a recording dropped on it. It cut out the samples of one cycle, between 40 and 1,200 Hz: whatever was deeper or higher came out in another octave, the cut left a jump at the seam, and a cycle of 50 samples stretched over 512 points gave steps. All of that buzzes on low keys.

- Now (`engine/Cycle.h`): the note that most of two dozen loud places agree on, then the harmonics of four cycles at the clearest of them, put together again to one cycle.
- Made-up notes from A0 to C8, seven kinds at four sample rates: 834 of 840 in their own octave (525 before). 491 real recordings: the tone is off by -25 dB instead of -18.5, and what the wave has and the recording has not went from -31 to -70 dB (middle value of all; in the worst tenth from -15 to -47).
- Single cycles and wavetables from other synths are read as before, and own saved waves come back exactly.
- A random test for both analyses (`dev/fuzz/SoundFuzz.cpp`, part of `dev/fuzz/run.sh`): 600 sounds nobody would record, at odd rates, under the memory checks: 0 failed.

### 2026-12-24, 11:06 to 11:30 UTC: two clicks in the window

GitHub built 1f1f810: every test passed on Windows and on the Mac, the typing boxes and the search included.

- **A double click on an oscillator's wave** opened the wave editor with its first click and drew a dent into the wave with its second, or hit the editor's Undo, whatever lay there. The random test for Undo came across it. The second of two clicks belongs to what the first one hit now: if that opened another page, it does nothing (`downOn` in `ui/Panel.cpp`).
- **New sound, Vary, Polish and Turn it into** listen for .2 to .8 s in the background. A knob turned or a preset picked meanwhile was lost when their sound came in. The later word counts now (`hands`): what was done by hand stays, and the sound that comes late is let go.
- Tests: two more in FL's window (154), and in one of two such moments the random test picks another preset while a sound is being made. 24,000 actions, 0 failed.

### 2026-12-24, 11:30 to 11:45 UTC: Undo beside an automation clip

Undo brings back the whole sound as it was, so it put a knob that the song's automation had moved since then back too. The next point of the clip moved it again, but where a clip stands still for some bars the knob stayed wrong that long. NiilBongo's thread had seen the same there.

- **Now**: a knob that the song moves while it plays is left where the song has it, by Undo, by Redo and by Esc after trying presets (`Instrument::bySong()`, `withSong()`). While the song stands still one Undo brings the whole sound back, as before. What the window turned in the last three seconds counts as the player's own, because a host may hand it back.
- A click on a knob while a clip moves another one is no step for Undo either.
- **Tests**: in FL's window and in the VST3 (156 and 29), and the random test lets a song move knobs before, between and after everything else: 8,366 changes with 5,000 such moves, 0 failed.
- **Two lines of tests were asleep**: a comment in the middle of a long line hid the rest of it (`tests/FakeHost.cpp`, found by NiilBongo's thread, and one more in `tests/EngineTest.cpp`). Awake again, both pass. A search through all sources found no other.
- Tests: engine 291, FL window 156, Mac window here 52, VST3 29 and the validator's 47, the app 21, 16 and 15, threads 4 times without a warning.

### 2026-12-24, 11:45 to 11:58 UTC: the mouse wheel and the trackpad

NiilBongo's thread had left two notes on the file both windows share (`ui/PlatformMac.mm`); a look at the rest of it found three more. All are in the published versions.

- **A touchpad's small steps.** A touchpad or a freely spinning wheel sends one notch in many parts. The lists of presets and phrases and the LFOs' tempos rounded each part by itself, to nothing, so they did not move at all. The parts add up now (`notches()` in `ui/Panel.cpp`).
- **Lists on a Mac's trackpad** ran about six times as far as the fingers. They go row for row with them now, and roll out when the fingers leave (`PanelEvents::onScroll()`).
- **Knobs on a Mac's trackpad** went on turning after the fingers had left it: macOS lets a page roll out. A knob stays where it was left (`momentumPhase`).
- **Up was down.** With "natural" scrolling, which is on from the start on every Mac, two fingers up turned a knob down. Apple gives an event a mark for that (`isDirectionInvertedFromDevice`), so a knob goes up when fingers or wheel go up now, and a list still goes the way the player has set.
- **Shift for fine steps** did nothing with the wheel: macOS turns the wheel sideways while Shift is held. That sideways turn is taken now.
- Tests: one more in FL's window (157) and four in the Mac's (56). The stand-in events answer what a real trackpad's do, so all of this also runs here, without a Mac. The random hand scrolls with two fingers too: 8,000 events in the window and 3,600 with Undo under the memory checks, 0 failed.

### 2026-12-24, 12:04 to 12:12 UTC: what the VST3 must say about itself

GitHub built e2dd2e5: every test passed on Windows and on the Mac. A note of NiilBongo's thread on hosts that put a silent plugin to sleep led to a look at every question that Steinberg's helper class answers for us.

- **The song's tempo.** Since SDK 3.7 a host may leave out the tempo, the place in the song and the transport unless a plugin asks for them, and Steinberg's test host does. The helper class has a field for it (`processContextRequirements`), which nobody had filled, so TapparSAW said that it needs nothing. In such a host patterns, arpeggios, synced echoes and LFOs run at a tempo of their own, and phrases don't follow the song. True for every version until 1.16; FL Studio's own version has its own way and was right. It asks for four things now: tempo, transport, place, loop.
- **Sleep.** Cubase and its family stop asking an instrument for sound when it is silent and the time it names has passed (12 s until 1.16), until their next note. A key clicked in the window, a preset's notes on the Presets page or a phrase on Play then stayed silent. The answer is "for ever" now, as Steinberg says for plugins that sound by themselves. It costs nothing: a synth without a sound sleeps by itself.
- **One key twice.** When two notes of one key overlap and the host gives them no numbers, the first end took the note in the lower voice, often the newer one. It takes the older one now, also in the app.
- Tests: the pretend host leaves out whatever was not asked for. On the plugin as it was five of its checks fail, on the new one none (32, and the validator's 47). The app's player has 22.

### 2026-12-24, 12:12 to 12:17 UTC: a phrase as a MIDI file

- In 124 of the 1,904 phrases a key is struck again before its last note has ended: a chord's common notes last a little into the next chord. In Axechops both sound, each in a voice of its own. In a MIDI file one key is one note, and a program that takes the first of the two ends for the new note's cuts that one down to nothing: the chord lost its common notes. A note ends where its key is struck again now (`chopMidiFile()`).
- The file is as long as the phrase's bars, also when the phrase ends with a rest. It ended with the last note before, so a loop made of it could come round too early.
- FL Studio's piano roll gets the notes as they are: each is a voice of its own there.
- The MIDI files in the zips are made with the same code. All 1,904 checked: 143,609 notes, none struck while it is down.

### 2026-12-24, 12:16 to 12:27 UTC: lists that will grow again

- A choice is saved as its place between the first and the last of its list. So a filter type picked in 1.17 shows as another one in 1.16, because 1.17's list is longer (Regal 24 becomes Howl 12). That can't be helped any more, but the same would happen again between 1.17 and every later version whose lists are longer.
- A saved state now says how long each of its 56 lists was: 1 byte for each parameter, their size and "LST1", right before Axechops at the very end. Older versions never look there: 36 states saved by this version open in 1.16.0 with the same knobs, waves, Morph recording and phrase.
- When a list's length differs from today's, the entry is found by its number. What only a later version knows gets its default, and the window says so once: "Made with a later TapparSAW. What this version doesn't know is left out, so it may sound different here". The same line comes when a state has more parameters than this version.
- Preset text stores choices by number already. One with an entry this version doesn't have is refused now, as one with an unknown parameter was; before, it got the last entry of the list.
- So a list may grow at its end from now on without a function like `from116()`.
- Tested: 744 entries in shorter and longer lists found again, 56 of 56 unknown ones at their default and told, none told for nothing.

### 2026-12-24, 12:26 to 12:32 UTC: the effects at half their Mix

Does a mix of dry and wet thin out what neither of them lacks? Noise through every effect, dry, wet and half and half, in third octaves.

- **Compressor**: no hole. Mix weighs the gains, not two signals, so its crossovers can't cancel anything. EQ, reverb and phaser: nothing beyond their purpose.
- **Distortion**: with Tone below 100 % the half mix lies up to 2.7 dB under the sum of both between 2 and 8 kHz (22 types, 132 settings): the wet side is turned by its own tone filter. Left as it is.
- **Chorus**: its delay lines of 3 to 9 ms take from the lowest tone of some keys, as in the hardware they are modelled on (the quick June I+II around D3 most). Over all 286 presets with a chorus that sound at these keys: basses lose nothing on average (-0.1 dB, 2 of 40 have one key with 6 dB less), pads 1.5 dB. Left alone: this is the colour of a chorus, and the presets were chosen by ear with it.
- The effects may be given 16 samples at a time at most (`kStep`): the compressor's buffers end there.

### 2026-12-24, 12:30 to 12:34 UTC: a real host for the VST3

- `dev/realhosts.sh` runs the VST3 in pluginval 1.0.3, the tester that many plugin makers use, at its strictest setting (level 10) and with two seeds: 25 groups of tests each, passed. It opens and closes the window, moves every knob from several threads, changes sample rates and block sizes, and saves and loads while it does so.
- Four lines tidied that the compilers warn about: a bool mixed with a number, a negative number shifted, a field nobody used. No sound changes by it.
- Tests with the lists' lengths in: engine 293, FL window 157, Mac window 56, VST3 32 and the validator's 47, player 22, the app 16 and 15, 3,000 damaged projects, every tool.
- The handoff had grown to 135 KB, most of it about versions long published. It is 32 KB now, with a table that says where to look; the rest stands word for word in `dev/HISTORY.md`, and `CLAUDE.md` is half as long.

### 2026-12-24, 12:38 to 12:52 UTC: everything read again, a second real host, and a test too big for Windows

- All code that 1.17 has changed since 1.16.0 (engine, both plugins, the app, the window on Windows and Mac) read once more, line by line. Nothing found.
- `dev/carla.cpp`: the VST3 inside Carla 2.5.10, a real host program, driven as a person would: put in, played, a knob turned, the next preset and Undo in the window, the keyboard under it, the project saved and opened again, in a new TapparSAW too, a pattern at 90 and 180 BPM, a phrase on Play before, during and after the song, put in and taken out six times. 31 checks each with blocks of 64, 512 and 4,096 samples, all passed. `dev/realhosts.sh` runs it beside pluginval, 40 s together.
- Two things there are Carla's own: it shows every knob of any plugin at 0 until a state comes in (its copy of the values starts at 0), and without a sound card it waits whole milliseconds only, so with blocks of 64 samples the song runs a third too fast.
- GitHub's Windows stopped at the start of the engine test: the newest block had a whole `Instrument` on the stack, 3 MB where a program on Windows has 1. The same mistake as in the night before, so `dev/enginetest.sh` runs with a stack of 1 MB from now on: it falls over here too, before anything is pushed. All 293 pass with it.

### 2026-12-24, 12:53 to 13:08 UTC: memory read before it is set, a tool's reading of the code, and what 1.17 costs

- **valgrind** over the random tests (27 sessions of odd tempos and sample rates, 27 sounds nobody would record, 960 damaged projects, 560 random clicks and drags in the window): not one read of memory that was never set. That is what makes a sound differ from one start to the next, and the sanitizers don't look for it.
- **clang-tidy** (its analyser and its list of typical mistakes) over the engine, the window, both plugins, the app and the Windows part: one unused variable, taken out; nothing else that is real.
- **Room on the stack**: no function of the engine or the window needs more than 51 KB; a Mac's second thread has 512.
- **What 1.17 costs**: all 1,291 presets of 1.16.0, a chord of four each on a fresh synth: 3.5 % more than 1.16.0 together. The six that rose most (`French Touch` 1.8 to 2.7 % of a core) have Bite or Fuzz in their filter, whose false tones under high notes are gone since 9a77a60. The dearest of all is `Flamenco Rasgueado` at 4.6 %. (A first run seemed to show choirs three times as light: in 1.16.0 the last preset's notes were still ringing. A synth of its own for each preset puts that right.)
- **pluginval on real Windows and a real Mac**: two more jobs at GitHub, `hosts-windows` and `hosts-mac` (`dev/pluginval.sh`), at the strictest level with two seeds. Nothing waits for them, and a release build leaves them out.

### 2026-12-24, 13:09 to 13:25 UTC: Undo outlives the window

- A host closes a plugin's window whenever another one is looked at. Until 1.16 all steps for Undo and Redo were gone then, and the window had forgotten which of the player's own preset files the sound came from, so Save asked whether to replace the very preset it had been made from.
- The window now leaves its steps with the instrument (`Instrument::history`) and the next window goes on with them. Nothing of it is saved with a project. If a controller's buttons or the host brought another sound while no window was open, that is one step more.
- **Closed in the middle of a turn**: the host never heard that the knob was let go (VST3's `endEdit`), so some hosts would have gone on writing automation. The knob is let go now before the window goes.
- Tests: the VST3's window closed in the middle of a turn (1.16.0 fails it on both counts), FL's stand-in closes and opens it between Undo and Redo, and the random test of Undo closes it once in 50 events, with the song or a controller changing something meanwhile: 34,400 events with 6,225 changes, no failure.

### 2026-12-24, 13:28 to 15:45 UTC: what the window draws

- **A long day**: 210 windows opened and closed, 120 channels put in and taken out: 0.7 MB more on the heaps, and no clock in the synth runs over on a PC that stays on for weeks (the window's milliseconds are only ever compared by their difference).
- **A window that nobody sees.** With the plugin's window open and FL Studio minimised, every move of the level meter was noted for the next drawing, and nothing was ever drawn, so the list only grew: 11 ms for each tick of the window's clock after 20 seconds of sound, 44 after 50, and so on. FL grew slower by the minute. In every version until 1.16. Each box is noted once now, at most 64 of them; then it is simply everything (`hurt()`).
- **Only what moves is drawn.** For every move of the level meter most pages were drawn nearly whole, because their helpers didn't ask what was wanted, and the still parts (the equalizer's grid, Morph's heat picture) were made anew each time. Share of a core at thirty pictures a second while a chord sounds, under Wine: Sequencer 73 % before and 2.6 now, Morph 26 and 4, FX 67 and 23, Synth 11 and 2.5, Presets 6 and 2.7. On a Mac AppKit's own wish was ignored and all of the window drawn; now it is the part it asks for (on the stand-in Mac 0.1 ms instead of 2 to 5 on most pages).
- **Windows cut a drawing off.** What was found to have changed during `WM_PAINT`, after `BeginPaint`, went into the kept picture but not onto the screen. The picture is brought up to date first now, and what else it needs is asked for before `BeginPaint`.
- **Two windows open.** When one showed or hid the keyboard, the other followed inside its own drawing, and `resize()` threw away the very picture it was drawing into. A real Windows may end the program there; under Wine nothing happened. `resize()` keeps the picture, and `WM_PAINT` makes a new one when the size is another.
- **Two tests that compare pictures** (`dev/fuzz/PaintFuzz.mm`, `bash dev/fuzz/paint.sh`, 85 s): the window drawn in parts, as AppKit lets it, against one drawn whole. The first moves the mouse over every place of every page (1,859 looks), the second works the window at random (clicks, drags, wheel, menus, notes, presets, knobs the host turns, sizes and looks). They found, in all versions until now unless it says otherwise:
  - a preset's row stayed lit when the mouse left the window, and the settings and Flair boxes on Axechops lit up only when something else was drawn (`under()`, `hoverBox()`);
  - bits of what reaches over its own box stayed behind: the handles at the ends of the compressor's borders and of the long Morph slider, the foot of the pattern's length marker, a name or value wider than its knob (`reach()`);
  - the last sliver of the level meter;
  - a message at the bottom could stay after its six seconds, if they ended in the middle of a drawing: what is on the screen is noted before it is drawn now, not after.
  - The first version of the page test missed three faults put back on purpose: it looked when the mouse had left again, and GNUstep lets the whole box around several parts through. It looks at each thing while it is lit now, and copies the asked parts only.
- **The line at the bottom**: all 7,295 texts it can show measured with the window's own font (`dev/fuzz/Hints.cpp`, part of `dev/fuzz/run.sh`). One, for the controller's Previous button, was 34 pixels too long and ran into the Keyboard button. It is shorter, and whatever is too long ends in dots.
- **Test scripts** (`dev/*test.sh`, `dev/build*.sh`) take the old program away first: a test that did not compile was run as it was before, and passed.
- GitHub's Windows has no `unzip` in its shell; `dev/pluginval.sh` uses Windows' own `tar`.
- Tests: FL window 163, Mac window 57, VST3 33 and the validator's 47, Carla 3 × 31, pluginval at level 10 twice, the app's player 22 and the app 31, 13,800 random events under the sanitizers, and after the repairs 1,859 places and 64,000 random events with the same picture.

### 2026-12-24, 15:48 to 16:20 UTC: a crash on a real Windows, and tests that see more

- **GitHub's real Mac** passes the new drawing in full: the pictures drawn in parts and whole on every page, and pluginval twice more.
- **GitHub's real Windows stopped in the window test** with nothing but "SegFault". The test says where a crash was from now on: the place in its module, the names and the lines on the way there. It was the test itself: the new check of ten pages read the plain sound once more from a stream that had been given back 55 checks earlier. Wine leaves such memory as it was, so it passed here. The plugin was not at fault.
- **What an open window costs on a real Windows** while a chord sounds, in % of a core at thirty pictures a second: .2 on Presets, Synth, a wave, Unison, Sequence and Arpeggiator, .5 on Axechops, .6 on Morph, 1.8 on FX, 2.9 on the bands. A window nobody sees: two millionths of a second for each tick, however long it lasts. A hundred windows and thirty channels later: 31 handles before and after, and the same memory.
- **Freed memory is marked here too** (`dev/mark.sh`): Wine fills it with FEEEFEEE and new memory with BAADF00D when a program's `GlobalFlag` asks for it. With the marks: FL window 163, VST3 33 and the validator's 47, app 31, Carla 3 × 31, pluginval twice; nothing found.
- **A quick look at Windows alone** (the workflow's "look"): the window's tests on GitHub's Windows, as they are and with a wall behind every piece of memory.
- **A program change that a host sends by itself.** Other makers report that Cubase picks a program number once more after it has opened a project, which throws the project's sound away. TapparSAW offers no program list to a host, only its own reading of a keyboard's program change, by a number that hosts don't ask for: nothing to repair.

### 2026-12-24, 16:20 to 16:50 UTC: a real Windows with walls, and Microsoft's reading of the code

- **With a wall behind every piece of memory** (full page heap) on GitHub's Windows: the window test 163, the app's tests and pluginval at level 10 twice, nothing found.
- **Our test programs have 1 MB of stack** as programs on Windows do (zig gives 16): all pass.
- **Microsoft's own reading of the code** (`/analyze`, "read" in the workflow's look): 170 remarks, read one by one. Most are guesses about numbers it can't follow, names that hide others on purpose, and the tests. One was a real gap:
  - *No drawing handles left.* Windows gives a program 10,000 of them, which a project with a great many plugin windows can use up. A window opened just then stayed black for good, even when others had been closed. It asks again at every tick until it has its picture now. The window test takes all handles away and gives them back.
- **Documents on a drive or a server that is away**: Windows checks the folder, fails and gives no name at all, so own presets went to `TapparSAW\Presets` beside whatever the host had open last. The name is taken unchecked now, and saving says that it didn't work.
- Three small warnings of Microsoft's compiler are gone.

### 2026-12-24, 16:50 to 18:25 UTC: a lighter synth, the same to the sample

"Keep CPU and memory low" is one of the project's rules, and 1.17 had grown 3.5 % heavier than 1.16. A profile over all presets said where the time goes: the filters 17 %, the reverb 9 %, the maths library 11 %, and 6 % only to look which of the knobs had moved. Fourteen steps, after each one a sum over every bit of what all 1,343 presets play (four sample rates, blocks of any length, bends, moving knobs, note ends): always the same as before.

- **Four notes of a chord go through the filter side by side**, until now two. The low cut goes with them, in the same loop.
- **The knobs are gone through only when one was turned**, not 3,000 times a second.
- **The reverb** writes and reads its eight long lines a whole step at a time, and works its settings out again only when a knob has moved: 36 to 21 billionths of a second for each sample, 52 to 30 for the pianos' denser one.
- **Oscillators** make four samples of one copy at a time, so numbers no longer have to be gathered from four places.
- **Brass, strings and winds, the partials of pianos and plucked instruments, a guitar's other strings that ring along, a Morph recording's body**: eight at a time. Each sample of theirs waits for the one before, and the processor did nothing meanwhile.
- **Four numbers from four places** were written one by one and loaded together all over the engine, which makes an Intel processor wait. They go straight into the vector now.
- Two things that promised more were not worth their code: the 24 bells of a Morph recording in a wave of four (a tenth of a percent of a core), and keeping each partial's fade while only the pitch moves (a tenth more memory).
- **What it comes to**, built with the flags of a release, over 156 presets that both versions have, a chord held for a second: 1.85 % of a core with 1.16.0, 1.39 % now, a quarter less; the dearest 3.6 % then and 3.0 % now. `bash dev/speed.sh v1.16.0` measures it, with any version and whatever compiler the machine has.
- **Apple's processors run other code** (NEON), which until now nobody saw before GitHub's Mac. `bash dev/arm.sh` plays the presets on an ARM processor that qemu imitates and on this one: all 1,343 the same to the last bit. On a real Mac the last digit is another one, because Apple's compiler joins a times b plus c into one step.
- **On a real Windows** (GitHub's, Microsoft's compiler): 1.62 % with 1.16.0, 1.78 % with 1.17 this afternoon, 1.30 % now, a fifth less than 1.16.0.
- Projects saved by 1.16.0: 1,291 the same to the sample, 0 not.
- **Multicore, on from the start, woke three helpers for every chord of four notes.** With a pause between two blocks, as in a song: a small chord then took the audio thread 12 % less time and all cores together 36 % more. They are woken now only when one core would need more than 6 % of a block's time (and at least .15 ms), which `Synth` measures on its own share as it goes; a block in which the system gave the core to somebody else doesn't count. Four notes: 3.1 % of a core in all, before 3.7. Sixteen notes of a choir: 10 % on one core, 3.6 % with the helpers, as before. With one long block after the other the sound is the same in either case but for the last digits of a number (-125 dB).
- Microsoft's address sanitizer is out of the workflow's look again: it takes 15 minutes to build and slows the tests so much that they fail for it, and the walls see the same.

### 2026-12-24, 18:20 to 18:50 UTC: a stop in pluginval, and what a knob says at nothing
- **One of GitHub's runs of the VST3 in pluginval stopped in the middle** (18:20, seed 2 of cb95ec8), while the tester went through the plugin's knobs, when the plugin itself does nothing but write "35 %". Twenty runs before it had passed, and 72 after it did, 24 of them with full page heap. The place and the rarity are those of a fault in JUCE, the library pluginval is built with: a lock on a thread's stack is used once more after its end (https://forum.juce.com/t/race-condition-i-e-crash-in-messagemanager-lock-with-fix/55870, found by somebody else in pluginval, "when fuzzing the parameters of the VST3 versions of our plugins"). Repaired there in May 2023. pluginval 1.0.3 is older, 1.0.4 has the repair, so GitHub's machines use that one now.
- **The proof**: 492 more whole runs on six of GitHub's Windows machines passed. But with the quick tests alone, a thousand times in a row (`--strictness-level 2 --skip-gui-tests --repeat 1000`, under Wine), 1.0.3 falls over after a few hundred passes over the knobs, and it does so too with a VST3 that holds nothing but 199 knobs made of Steinberg's own classes: the same address, the same place.
- **For the next rare crash**: `dev/pluginval.ps1`, the look "pluginval 60 1 4" (sixty runs from seed 1 on, four at once), has Microsoft's debugger watch each run and say where every thread was.
- **A knob in its middle** read "+0 %" and, a hair beside it, "-0 %"; a frequency turned past "999 Hz" read "1000 Hz" and then "1.00 kHz". No sign before a 0 now, and the digits change where the rounded number does. Of 398,199 values that knobs show, 230 read otherwise when typed back; none does now.
- A sleeping TapparSAW takes .05 millionths of a second for each block: .0005 % of a core at 512 samples.
- **Another compiler for Windows?** The same engine built by clang (`"speed v1.16.0 here+ClangCL"`) takes 5 % less than by Microsoft's compiler on the same machine: 1.71 % of a core for a chord, 1.80, and 2.22 with 1.16.0. Not worth a change of what every release was built and tested with. Apple Silicon again: 20.0 % less than 1.16.0.
- **Many in one song**: 24 instances that take turns cost 10 % more each than one alone (their memory no longer fits into the nearest cache). Nothing to win there.

### 2026-12-24, 19:10 to 19:45 UTC: careless hosts under a memory checker
- **The code between a host and the synth** had only met polite hosts and pluginval. `dev/fuzz/hosts.sh` builds the VST3 and the FL Studio version on Linux with the address and undefined-behaviour checks and puts each into the hands of a careless host: blocks of 0 to 9,000 samples up to the very end of their memory, outputs that are missing, notes ended in any order or twice, places in a block before its start and after its end, numbers that are none, projects cut short or damaged, and the window opened, clicked and closed meanwhile, while another thread asks for sound.
- What it found, all in the VST3 and all from numbers that no real host should send:
  - *A note with an endless velocity or a tuning that is no number* went into the sound. The net at the end of the synth caught it (`Synth::rescued`), which costs a moment of silence. Knobs, tempo and place in the song were guarded already; velocity, tuning, key, per-note expression and key pressure are now.
  - *The text of a value that is no number* was looked up outside of a list of names, and a host that asks for it could have crashed.
  - Two automation points further apart than a whole number can say made an overflow, without any harm.
- The FL Studio version: nothing. A fault put back on purpose (a note's levels read after FL has taken them back) is found at once.
- **FL Studio in French, German or Chinese**: its own entries in a knob's right-click menu went letter by letter from bytes to characters, so "Créer" came out broken. They are read as UTF-8 now, or as Windows' old letters where they are not. (FL Studio's own words, seen only in the stand-in: which of the two it sends is not known here.)
- pluginval 1.0.4 on GitHub's Windows, sixty runs at level 10 with Microsoft's debugger beside each: none ended badly.

### 2026-12-24, 19:45 to 20:00 UTC: a light on the Sequencer's steps
- **The number of the step that plays lights up**, with its piece of the length bar, in Sequence and in the Arpeggiator. The Axechops page has had a line that shows the place in a phrase since 1.9, and the grid beside it showed nothing. In Sequence every key has its own place in the pattern: the light follows the newest one and goes out with the last. It costs one number that the synth writes down after each block, and two small boxes to draw when the step changes.
- The engine test compares it with the step that one hears, for patterns of 1 to 16 steps and lengths that change while they play. The picture test finds it at once in all four seeds when the step that has passed is not asked for again.
- **A trap in two scripts**: a virtual screen started by a script is its child, and a plain `wait` at the end then waits for it for ever. They had only ever run beside one that was there already. And the picture test has a screen of its own now: beside it the app's test took its windows for changes in the app.

### 2026-12-24, 19:55 to 20:03 UTC: a picture for the host's list
- **Cubase and Nuendo show their instruments as pictures**, and for a plugin that brings none the player has to take one by hand (https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/Change+History/3.6.10/UI+Snapshots.html). The VST3 has one now, the Synth page with a super saw in 280 x 168 and twice that, 120 KB in all, in `Contents/Resources/Snapshots` under the processor's number. `bash dev/pictures/guide.sh <folder> snapshot` makes it anew when the window's look changes.
- `OpenTest`, which opens the finished files on GitHub's systems and after each installer, looks for it there, and Steinberg's validator says "Found snapshots for 'TapparSAW'". Not seen in Cubase itself.

### 2026-12-24, 20:10 to 20:42 UTC: every list and every knob changed under a held chord
- **A new measure, `dev/bench/turns117.cpp`**: in eleven sounds, a dark one and pure sines among them, every list goes to each of its entries and back and every knob to five places and back while a chord is held, and every knob is swept as a controller does it: 25,238 changes. What sounds then is held against the same chord with the old and with the new setting from the start: how far the loudness rises over both, and what lies over 6 kHz for a millisecond, which is where a click is.
- **Nothing bursts**: 5 dB at the most (Unison Drift, which makes a sine beat). But dark sounds clicked, where no harmonics of their own hide it:
  - *Another filter*: 87 of 418 changes, up to 17 dB under the chord. The new filter went on with the numbers that the old one had stored, which mean something else in it. *Its drive*: 14 of 66, up to 25 dB under.
  - *Another wave, or one turned upside down*: up to 22 dB under, a step in the wave itself.
  - *The equalizer's High Cut and Low Cut* on their way from or to their ends, where they are out of the circuit: up to 33 dB under. An automation line that closes the High Cut like a DJ's filter starts there.
- **The cure**: the old filter goes on beside the new one and makes room within 6 ms, in each note by itself (`Voice::change`); the equalizer does the same when a cut or a band comes or goes (`Effects::equalize`); the step in a wave slides away in a millisecond, as it already did where a pattern starts its waves anew. Of the 418 changes of the filter none clicks now, nor does one of its drive or of the High Cut. It costs nothing while no list changes, and 440 bytes a voice.
- First tried: the step behind the filter slid away as well, which left the filters' clicks as they were (their new sound is wrong for some milliseconds, not only for one sample), and the new filter fed with the last moment a few times before its turn, which took 20 dB off the clicks but made bursts of 4.7 dB with Fuzz.
- Left as they are: another *instrument* under a held note (27 dB under the chord: the old one's body goes when the new one is picked, and the whole sound with it), a piano that goes up two octaves while its strings ring, and Reverb Size from 0 to 75 % in one step.
- No preset sounds different: with these lists and the equalizer left alone, all 1,343 presets are the same to the bit as before (`same117 1 0 calm`), and older projects keep the old way (`Patch::clean`). The engine test changes eight things under a held note and listens for clicks, in a new sound and in one from before.
- Beside it: two keys held for 32 seconds in every preset, and for every eighth at 192 kHz: no sound grows. What moves over that time are arpeggios, slow LFOs and one slow beat between two sines (Stereo Whistle).

### 2026-12-24, 20:44 to 21:03 UTC: which presets are the same sound under two names
- **A new measure, `dev/bench/alike117.cpp`**: every preset plays two keys with its pattern off, four times with other starting phases, and what is heard (26 bands over 2.6 s) is held against every other preset of its group. The same preset is 1.4 dB from itself by chance; within 3 dB two sounds pass for one.
- **One group repeats itself: Plucks > Trance.** Its 75 presets hold 44 different sounds (30 when 4.5 dB count as one), and the nearest neighbour of the middle one is 1.9 dB away; in every other group of synths it is 3.5 to 13 dB. They were made in one go for 1.5 from seven recipes. Of the 25 arps ten are one sound with another order of the notes, seven a second and six a third; Comet Tail is Arc Light, Open Sky is Weightless.
- Near neighbours elsewhere are meant that way: the same piano by another microphone place, three felt pianos, baritone and bass guitars, the soft DNB basses.
- **Twelve pairs for their ear** (`dev/run-117/plucks-one.txt`): eight arps and four plucks get a sound of their own, 6 to 23 dB from what they are now, and none of the twelve is nearer than 4.4 dB to another preset or draft. Their names led the way (Rising Arp opens over four bars, Comet Tail gets thinner while it rings, through a high-pass that its envelope moves), and names, patterns and the order of the arpeggios stay. Echo without lows, an airier hall and a slow filter wave as in the sounds they have taken. Endless Arp, Sky Pluck and Glass Sky, which they have approved in the reel, stay, and so do the four arps that wait in the round of patterns.
- If they like the idea, the other near twins of the group follow the same way.

### 2026-12-24, 21:03 to 21:20 UTC: the search finds what players type
- **184 usual words typed into the search of the Presets page**: 50 found nothing, and most of them stand for things the synth has: pads, leads, basses, guitars, pianos, supersaws, 303, dnb, drum and bass, hip-hop, lofi, e-piano, vocals, arpeggio, legato, effects, distortion, and *gritty saws*, the name of a group of our own (the new guide would have said "13 sounds, search gritty": it found two). The search looked for the letters as typed, in the name and the tags only.
- **Now** (`browse::Typed`, `builtInWords()` in engine/Browse.h): a word in the plural finds the singular, unless it is a word of our own tags ("strings" are no Twelve-String); hyphens and blanks make no difference; "and" may stand for "&"; about forty other words lead to ours (303 to acid, vocals to voice, 80s to synthwave, rhodes to the tine piano); and a preset is found by its group, its instrument and how it plays (arpeggio, mono, legato, glide, lick, and sidechain where an LFO turns it down on every beat). None of this is shown, it is only searched. Whatever found something before finds at least the same now.
- **What is called so comes first**: "piano" began with FM Slap Bass, because the list is sorted by kind and it has the tag; now Piano Bass and the others with the word in their name lead, and the rest follow as before.
- **Among the phrases** of Axechops the whole text typed had to stand in one piece: "house bass" found four phrases by chance of their names, "bass house" the style. Every word is looked for by itself now, in any order, and the role (Bass, Chords, Lead, Arp) is searched too.
- Eight words still find nothing (moog, juno, jupiter, edm, fat, phat, sine, downlifter): names of others, or nothing the presets say about themselves.
- A typed letter costs 1.5 ms, as before: the words are looked for once in each preset, not five times for the five counts.
- Tests: the engine's looks for 28 such words, FL's window types "pianos" on the Presets page and "basses uplifting" among the phrases.

### 2026-12-24, 21:16 to 21:58 UTC: what a hand does with a knob
- **The Variance knob on the Axechops page did not answer to the mouse in 1.16.0**: a press on it ended in the page behind it (`chopDown()` took every press on the page), its wheel and its double click were switched off for the whole page. Only Ctrl and a click to type, the right-click menu and automation moved it. Tried with the published file in a pretend FL Studio: a drag, the wheel and a double click all left it at 50 %. Now it is a knob like all others.
- **`dev/fuzz/Habits.cpp`, a new test**, so that this cannot happen again: every knob, slider and list on every page, 165 different ones, gets a drag, the wheel, fine steps, a double click, a typed value and a right-click, and so do the points of the equalizer. Only Variance failed. It runs with `dev/fuzz/run.sh`; FL's and the Mac's window tests turn Variance too.
- **FL Studio's own ways with a knob**: its manual names Ctrl and a drag for fine steps, Alt and a click or the middle button to set a control back (https://www.image-line.com/fl-studio-learning/fl-studio-online-manual/html/basics_interface.htm). Our window knew Shift and the double click only, and Ctrl with a press opened the box for typing at once. All of FL's ways work now beside ours: Ctrl and a press waits until the button comes up (a value to type) or the mouse moves (fine steps). On a Mac it is Command and Option. Ctrl or Alt and a click on a button is a click; until now Ctrl did nothing there.
- **The Alt key in the standalone app**: pressed and let go alone, Windows waits for the letter of a menu, and the next key played no note. `App::on` leaves that out; Alt and the space bar still open the window's own menu. The app's test fails without it.
- **A test of mine was too quick for a real Windows** (98b527d): the window reads the search box 30 times a second, and the click on a phrase came before that. The tests wait .12 s after a search now.
- "8 bit" in two words finds what "8-bit" does.
- **Thirteen buttons had no line at the bottom of the window**, which promises one for whatever is under the mouse: On and Off on the Sequencer, Done, and eleven in the wave editor. They have one now, and `Habits.cpp` looks at every button on every page: is there a line for it, and can it be hit in its middle (3,058 looks, none covered).
- **`dev/names.py`** finds names that Windows' headers have taken for themselves (`small`, `near`, `far`, `interface`), before `dev/buildfl.sh` builds: Microsoft's compiler stopped at one in a test, ten minutes after it had passed here.

### 2026-12-24, 21:58 to 22:12 UTC: the line at the bottom over what is neither a knob nor a button
- Over the steps of the Sequencer, a wave to draw, the bars of its harmonics and the picture of a controller, the line at the bottom said "Drag to change. Shift for fine, double-click to reset, Ctrl+click to type a value, right-click to automate": all of it wrong there. Now it names the step and what it does ("Step 2: 14 semitones above the key. Drag it up or down, or across the steps to draw a line"), the harmonic and how strong it is, and what a click on a controller's knob is for. It follows the hand while it drags across the steps.
- **`Habits.cpp` looks for such places by itself**: it goes over every page in steps of 7 pixels, and wherever the general line stands, a press may change nothing (120,154 presses). On the window of before it found all of them, 1,500 places on five pages with a grid of 30 pixels.
- The widest of 7,534 lines still fits (951 of 988 pixels). FL's window test 173, the Mac's 60, the picture test with four new seeds: no fault.

### 2026-12-24, 22:12 to 23:30 UTC: Polish on a riser, the first chord with Morph, chords that get rough late, and two words
- **The longest single block** (`dev/bench/peaks117.cpp`, 256 samples at 48 kHz, one core): four keys struck at once after a rest take at most 0.5 ms of the 5.3 there are, six more at once 0.75, another preset picked under ten keys 0.86; the preset in the middle 0.1, 0.17 and 0.22. A quarter less than 1.16.0 for the first two. Nothing to repair.
- **Polish made a riser 3 to 9 dB too loud.** It listened to the first two seconds, and a riser over four or eight bars has its top at the end. The same goes for a slow filter wave, a slow attack and Fade. While it listens, no wave is slower than a bar now, no attack longer than 1.2 s and Fade is off (`Quicker` in engine/Maker.h); afterwards everything is back as it was. 36 risers made by hand from presets, polished as an effect, a pad and a lead, come out between -1.3 and +2.3 dB of where they belong. New sound and Vary use the same ears. And of 96 new sounds with a pattern 15 got rough under a hard chord sooner or later, now four, and only just: their hard chord is heard for 8 s instead of 0.85, which takes a tenth of a second more, and it may take up to 6 dB off them instead of 4.
- **With Morph the first chord in another sound began too loud**, by 6 dB in the middle of the 227 presets that have it and by 17 at most, for some hundredths of a second. The part that keeps Morph as loud as what goes into it was emptied with the rest when another sound was picked, but for two samples of the old sound: it saw something going in and nothing coming out, and turned up by 18 dB. In 1.16.0 the old state stayed as a whole, which made up to 10 dB on a few choirs; the emptying is new in 1.17, so this one was ours. Now -3.3 to +1.7 dB, which is what other starting phases make. The same samples were left when a host switches the plugin off while it sounds. A test holds four pairs of presets; it fails without the repair (+7 to +10 dB).
- **What else is left of an old sound?** Every byte of the engine after another sound was picked, held against an engine that never played the old one (329 pairs): only the noise gate in front of the driven guitar amps still knew how loud the last guitar was, and shut a little early on a softer one for a second. It starts afresh now. The first chord of the 1,116 presets without Morph, against a later one: the middle one is the same, nine in ten are at most 1.2 dB louder, and the rest are guitars whose strokes differ by themselves, the same way every time.
- **21 presets with a pattern are 0.5 to 3.5 dB quieter** (`dev/run-117/loud-later.txt`): five keys at velocity .8 were clean in the first second, which is all that was measured on the 24th, and ran into the limiter later, when the echoes of the pattern had piled up (`LONG=13` in `dev/bench/loud117.cpp` listens for 16 s). With the first list 86 presets in all. Stab Pattern Two would have needed 1 dB and stays as the owner took it. Every other preset is the same to the last bit (`same117`, 1,344 rows, 21 differ). Four of the pattern drafts got 0.5 to 1 dB less for the same reason and were rendered again.
- **The words Punchy and Soft on the Presets page.** Soft says "a soft, slow attack", and it stood under Classic Trance, Neuro Growl, Fuzz Pedal and 76 others that are there within 30 ms: the measure (since 1.11) was the time to 90 % of the loudest 5 ms of a single note, and a detuned sound is loudest when its waves happen to meet, half a second later as like as not. The same preset came out as 5 or 53 of 100 by chance. Now it is the mean loudness of seven notes, from where the sound sets in to 70 % of its top, without the preset's pattern or lick (a pattern that opens with a rest was "slow" too). Soft holds 205 presets, before 336, and among them the violins, the horns and the pads; Punchy 295, before 218, among them the pizzicato and the marimba that were "soft". 344 presets change a word (`dev/bench/character.cpp`, `tools/character_111.py`).
- Tests: 300 in the engine, FL's window 173, the VST3's 33 and 47, the Mac's 60, player and app 22 and 32, projects of 1.16.0 the same to the sample (1,291).

### 2026-12-24, 23:30 to 00:05 UTC: a filter played by itself, and the same sound at every buffer size
- **A filter that rings by itself.** The guide says that at the top of Resonance the Poly, Ladder, Grit, Regal and Thick filters whistle on their own. With every oscillator turned down nine of the twelve that do stayed silent: nothing at all went in. A note gives them a push now, as long as one wave of their own, and a breath of hiss 100 dB down for a Resonance that is turned up later. They ring in tune with the keys (from 440 Hz to 10 kHz within a cent, Howl within 9; at 55 Hz Howl, the Poly and the Regal types are the quickest, and Grit does not get there), and at 100 % Key the keys play them. No preset has all its sources down, so none changes. Test: "at full resonance a filter rings by itself".
- **Does a preset sound the same whatever block the host asks for?** (`dev/bench/line117.cpp`: a line with accents and overlaps, chords, bend, wheel and pedal in blocks of 128, 512 and 2,048 samples.) The 970 presets that play chords do. Of the 373 in Mono or Legato, 366 were up to 17 dB apart for some hundredths of a second, and up to 8 dB between 128 and 512 samples:
  - **A note that takes over** went from the old note's loudness to its own over the rest of the host's block: an accent came 5 ms late in FL Studio, which asks for short blocks, and up to 40 ms late in a VST3 host with 2,048 samples. It takes 2 ms now, always (`brisk` in engine/Synth.h). It does not click: what is heard over 5 kHz stays 62 dB under the sound at least on the darkest basses.
  - **Two keys struck at the same moment** in Mono faded in over a whole block, from the loudness of whatever the first key's voice had played before (22 dB softer in their first 5 ms with 2,048 samples).
  - **A pattern's step on another key**, when only one key was left, did the same.
  - **A step could change its key half-way**: press A, press B, let A go, press C, let B go, while a step on A still sounds; C had got A's old place, and the step slid to C. It ends on A now.
  - All 1,343 presets, their patterns and licks too, are the same now to 0.1 dB, except the driven guitars, whose hands let go a few milliseconds earlier or later (they were chosen so and stay). Projects from before 1.17 keep the old way. Test: "a line of notes is the same whatever the host's block".
- **The mod wheel**, looked at and left: it opens the filter, as asked for in 1.6, and in 62 leads, 38 other synths and 22 pads the filter is open already, so nothing is heard. Vibrato there would be a question for the owner.

### 2026-12-25, 00:05 to 00:35 UTC: older projects under a careless hand
- **Are projects of older versions really the same?** `dev/old.sh` had played each preset a note, short notes, a chord and a phrase, one after the other. Tonight's changes are about notes that overlap, which it never played. Now it can play carelessly (`WILD=<seed>`): keys that overlap or come together, all 48 voices taken, bend, wheel, pedal, volume, pan and pitch of single notes, knobs and lists turned by the song, its place in the song, blocks of 1 to 4,096 samples, two seconds for each of 1.16.0's 1,291 presets, in both engines at once.
- **One difference, and it was meant**: since the 24th a moving knob, the bend and the mod wheel glide between their steps (`Synth::Hand`), in every project. That is smoother, but it is not what an older project was made with, and the rule for all other repairs is that they begin when a preset is picked. It is the same here now (`joins`).
- **1,291 of 1,291 the same to the sample**, automation and all. Versions 1.11.1, 1.13.0 and 1.15.0, a sixth of the presets each: only guitars, basses and acoustic pianos differ, which were changed on purpose in 1.16; 1.10.2 has none of them and is the same throughout. (A first run found 72 more. That was the test: with all voices taken it asked for a voice and did not free one, as the plugins do.)
- The release notes and the guide say it in one sentence: an older project, and an own preset from an older version, play exactly as they always did; what is new in the sound begins with a preset picked from the list.

### 2026-12-25, 00:33 to 00:41 UTC: every word in its place
- **Does every word in the window fit, and does none run into another?** `dev/fuzz/Texts.cpp` paints the window without a screen and notes every word with its box: every page, instrument, preset, phrase and style, every choice of every list and every knob from end to end, all controllers, own presets, categories and recordings with the longest names there can be. 8,490 pictures, 1,067,754 words. Until now only the line at the bottom had been measured.
- **Found**: the word Mid in the small picture of the compressor, 3 pixels wider than its band when the two borders nearly meet (it is left out there now). And an own preset with a name of more than 27 letters or so ends in dots in the header; the line at the bottom says the whole name now when the mouse is over it, as it did for the rows of the Presets page.
- `dev/fuzz/window.sh` runs it with the two others that need no screen (hints, habits) in half a minute, and `run.sh` calls it.
### 2026-12-25, 00:41 to 00:55 UTC: every preset under a careless hand
- **Does any preset of this version burst, or go on sounding, when somebody turns whatever they like while it plays?** `dev/bench/wild117.cpp` takes the careless player that compared older projects (overlapping keys, bend, wheel, pedal, any knob or list turned by the song, blocks of any length) and lets it loose for two seconds on each of the 1,343 presets and Init, then lets every key go. Two seeds, 2,688 takes: none over the limiter's ceiling, the net at the engine's end never needed, and all silent again but two. One of the two is a delay with its Feedback at 97 %, which sings on at a steady -22 dB as the guide says it does; the other (75 %, Reso 59 %) dies away by 11 dB in 20 seconds.
- The careless player of `old117.cpp` lets every key go at its end too now, and a quarter of a second more is compared.
- **Checked** with the change to the words: FL's window 173 passed, the Mac's 60, random hands on every page (`paint.sh 401`, 16,000 events) 0 failed.

### 2026-12-25, 00:55 to 01:10 UTC: Hold ends with the song
- **An arpeggio or a phrase on Hold played on and on after the song was stopped.** A player who presses Stop wants silence, and had to find the Hold switch, or play another chord, to get it. Spectrasonics does it the same way for its Latch: "it stops as soon as the host transport stops" (https://support.spectrasonics.net/manual/Trilian/1.5/en/topic/latch).
- **Repaired** (`songEnds`, engine/Synth.h): when the host says that the song stands still, keys that only Hold keeps are forgotten, and so are keys that the host lets go within the next quarter of a second, because some hosts say it first and end their notes afterwards. A key pressed while the song stands still is held as before, also when the synth slept through the stop. An older project keeps its endless arpeggio.
- **Checked**: every order of stop and key in the engine's test (304 passed), in the pretend FL Studio (174 passed) and in the pretend VST3 host (34, and Steinberg's 47); the Mac's window 60. The hint lines, the menu and the guide say it.
- A check of the pretend FL Studio lived on the edge (1.62 where 1.6 was asked): a phrase bent an octave has 1.6 times as many zero crossings, not twice as many, because the filter stays where it is. It asks for 1.4 now.
- **What each of the 199 knobs does from one end to the other**, in six presets that use it (a throwaway program, 48 s): no dead one, no jump, and the big swings in loudness are those of the level knobs, the filter and the drives.

### 2026-12-25, 01:10 to 01:40 UTC: the user's guide read as a player would, and Grit
- **Every promise of the guide, tried.** What the guide or a hint says and the synth does not do is a fault like any other (the filter that should ring by itself was one). From here on the guide is read from its first line, and what no test has tried yet is tried.
- **The eight Shape knobs at both ends on every preset** (throwaway programs, 2 minutes): seven go where their labels say, and none of them silences a sound but Weight, which takes a pure sub's lows away as it says. **Grit** did not: its right end was 7.8 dB louder in the middle of 448 presets, more than 11.8 on one in ten and 19.4 on the softest (White Lift), because distortion lifts everything to the same loudness. A knob for roughness that is mostly a volume knob fools the ear, and the limiter had to catch it. To the left it took all noise away, and 2 of 336 presets, risers made of noise alone, fell silent.
- **Repaired** (`asLoud()`, engine/Effects.h; `Patch::grit`): what the distortion that Grit adds has gained is taken off again, measured before and after it over a fifth of a second. Now 3.8 dB in the middle at the right end, 5.8 on one in ten, 7.5 at most, and a pluck keeps its own fall. Noise stays where it is all there is. Only the share that Grit adds is weighed: a distortion set by hand is as loud as it was, and so is everything in older projects.
- **Proof**: with Grit left alone all 1,344 presets are the same to the sample; a new test in the engine's. Run at 01:29 to 01:37 UTC: the engine 305 passed, FL Studio's window 174, the Mac's 60, the VST3 34 and Steinberg's 47, the app 32, the player 22, nothing failed.
- **Tried from the guide so far and right**: 1 to 16 voices keep their loudness within .2 dB, Separate's 17 cents and its loss in mono, the sub under Osc 1 and its octave, Glide in all three modes, Pitch env, Bass focus, the filters' slopes, Key, LFO amounts, the envelopes' times. Two sentences are out of date: three separated stacks of seven cost about twice as much as the standard seven, not 70 % more (the standard seven has become cheaper), and "Key pressure (aftertouch) works too" is true only for pressure sent for each key.

### 2026-12-25, 01:40 to 02:00 UTC: chords without a gap under the arpeggiator
- **Tried**: chords of one bar each, as a producer draws them in a piano roll, one ending where the next begins. The new chord began with its second or third note, because the turns went on where they stood (after sixteen steps over three keys that is the second), and one that came a single sample after the step was due had a note of the OLD chord on its whole first step. On Hold, when the host pressed the new keys before it let the old ones go, both at the same moment, the two chords piled up into one of six notes and stayed so. In Sequence mode the pattern begins anew with each chord, so the two modes did not even agree.
- **What others do**: Korg's Key Sync starts an arpeggio from its beginning on "the first note-on you play after all the keys had been previously released" (the X50's manual, page 111), and players of Cubase ask for just that, and that no extra note is heard when a chord's notes come a tick apart.
- **Repaired** (`arpAnew()`, `chordGone()`, engine/Synth.h), for sounds of 1.17: once the last of the old keys is up, the turns begin with the new chord's own first note, and the rhythm goes on: rests and accents stay on their steps when the chord changes in the middle of a pattern. A chord that comes up to 30 ms after the beat, as a hand's does, takes the step that has just begun. Which the host sends first no longer matters: a chord counts as gone when all that is still down was pressed at the same moment (on Hold), or within 30 ms (without it). Whoever keeps a key down while the others change goes on in the running turns, as before. A pattern in Legato played its new chord's first note twice in that case: it does no more.
- **In FL Studio** the wrong note was rare: its ticks are rounded so that a chord never comes after its step, as long as the tempo stands still. The new order of the notes is what one hears there.
- **Proof**: a new block in the engine's test (36 changes: three kinds, Poly and Legato, both orders of the host, 10 ms early to 27 ms late), and a single held chord is the same to the sample in all 1,344 presets.

### 2026-12-25, 02:00 to 02:10 UTC: a knob that is off says Off, and more of the guide's promises
- **Volume** read -36.0 dB at its left end and was silent there. It says Off now, and so do Hi-pass and the EQ's Low cut and High cut at the end where they do nothing (`offAt()`, engine/Params.h). A host reads the same word, and "off" can be typed. Nothing in the sound has changed.
- **Tried from the guide and right**: the six rates in both modes, Gate, Swing (up to 60 %), the delay's eight times and its Free time from 1 ms to 4 s, Ping-pong, Stereo and Mono, all seven of its filters, Feedback, Tone, the distortion's Tone on all 22 types, the phaser's rate, the reverb's Damp and Size. The compressor's six ready-made settings are within .7 dB of the sound without it in the middle of 224 presets, but 2 to 5 dB apart on a single one: the guide says so now. Low End's octave does nothing under a low B, as the guide says, which is why it had seemed to do little in the tour of all knobs.
- **Tests**: the engine 309, FL Studio's window 174, the Mac's 60, the VST3 34 and Steinberg's 47, the app 32, the player 22, the window's words 1,067,754: nothing failed. The app's test builds its four programs side by side now (2 minutes instead of 3).

### 2026-12-25, 02:10 to 02:30 UTC: a song played at 44.1 kHz and exported at 96
- **Why**: NiilBongo's Low, Mid, High and its reverb's tone stayed at the old rate when only the rate had changed, up to 4.6 dB off, because nobody had moved a knob. Nobody had looked at TapparSAW.
- **Tried**: a synth that begins at one rate and goes on at another, beside one that only ever knew the second, with a note played before the change and without, 44.1 to 96 kHz, 96 to 44.1 and 96 to 48. At first everything seemed to differ. Every byte of the two compared and named: what differed were clocks (the LFOs, the chorus, the phaser, the hall's slow motion) and dice. With those put level by hand 1,307 of 1,344 presets are the same to the sample, and the other 37 differ by less than -86 dB.
- **Nothing to repair.** A new block in the engine's test keeps it so: 31 presets that between them hold every kind of effect and nearly every filter, .2 seconds. Each of the five `prepare()` calls left out on purpose makes it fail.

### 2026-12-25, 02:30 to 03:20 UTC: false tones, and a finer amp for the driven guitars
- **The 22 distortion types measured** with a pure tone from 523 to 4,186 Hz: the loudest tone that is no overtone of it, the ones a computer adds when a curve makes more overtones than half the sample rate can hold. Most are 58 to 98 dB down at Drive 40 %. Zigzag and Lo-fi have them by design. Two stood out: Lead Amp at -28 dB whatever the note, Crunch Amp at -31 to -56. They have up to sixty dB of gain, and until now one sample at a time went through each of their two curves.
- **In the presets**: 37 play through one of the two. A held E5 has 23 (Screaming Lead) to 30 dB (Shred Arpeggios) between its partials, a held E3 nothing that matters.
- **A finer amp** (`Effects::ampFine()`): the same amp at four times the rate, both sides side by side, with the halfbands of the filter's drives (`Twice` in engine/Voice.h stands outside the filter now, so both can use it). A low-pass at 14.5 kHz stands for what the old curve took off the top. **Measured**: E5 -24 to -35 dB before, -40 to -52 now; the tone within .3 dB in third octaves, .7 in one preset; 7 % less time than the old amp. Dry and wet are mixed inside, or the way up and down would comb them.
- **Can it be heard?** Eight bars of a solo, old against new, held against what the notes themselves hide: Screaming Lead lets the false tones through for half of the time, Singing Lead for 44 %, Stacked Lead for 28, two others for 20, a low riff never.
- **Switched off.** The guitars are approved as they are, so nothing changes until the owner has heard both: six pairs wait (`amps-one.txt`), one of them the low riff. All 1,344 presets are the same to the sample with the switch in place. `Amp=4` and `Phrase=<name>` are two new words for the changes files (dev/bench/versions117.h).
- **A name that Windows' headers have taken** (`near`) was caught by the check in dev/buildfl.sh before it went to GitHub.
- **Tests**: a new block (between the partials of E5 at least 7 dB less, the tone within .4 dB by octaves, off by itself), the engine 311 passed, FL Studio's window 174, the Mac's 60, the VST3 34 and Steinberg's 47, the app 32, and 1,343 of 1,343 presets the same on an ARM processor.

### 2026-12-25, 03:00 to 03:30 UTC: three audits with nothing to repair, and shorter release notes
- **The Cutoff of every preset** (`dev/bench/cutoff117.cpp`, all 1,343 in 69 s): between twelve decibels quieter than the preset and twice as bright there are at least 3.5 octaves of the knob in every one. The narrowest are Basement Chord, Rave Box, House Acid Stab, Screaming Box and Acid Sunrise; the largest step between two places of the knob is 12.3 dB (Slow Squelch).
- **False tones of the oscillators**: saws, pulses and the sub 44 to 58 dB under the note, triangles, sines and drawn waves 80 to 94. Held against what the note itself hides, 23 of 1,546 takes of the synth presets (two keys each) stand out by 6 dB, 14 of them Lo-fi, which is made of such tones; the others only far above the range they are made for.
- **The mod wheel** opens the filter, as asked for in 1.6, and does nothing one can hear in 401 of 1,343 presets, whose filter is open already: 71 of the 772 synths, and 330 of the 571 with a real instrument. A question for the owner.
- **The release notes** had grown to 1,425 words. They have 751 now, and the long list is `dev/run-117/changes-117.md`.

### 2026-12-25, 03:20 to 03:50 UTC: the window as a real Windows and a real Mac draw it
- **Two new looks of GitHub's build**, `pictures` and `mac-pictures`: they run the window's tests, which take a picture of every page, and print the pictures into the job's log; `python3 dev/logpics.py <job id> <folder>` takes them out again. 38 pictures of 0f2a683, looked at one by one. Everything stands where it should, and three things showed that Wine and GNUstep had hidden:
- **On a light Mac** the words "Search names and tags" in the empty search box were nearly black on our dark field, and a value being typed, which is marked at first, stood in white on a pale ground. The system writes these with its own colours. The words have a colour made of ours now, and marked letters and the caret get the field's own two (`Lent`, ui/PlatformMac.mm). The text view that writes them belongs to the host's window, which lends it to its own boxes too: it goes back as it was.
- **On Windows** the empty search box was empty. Its message for such words (EM_SETCUEBANNER) needs "a manifest specifying" version 6.0 of the controls in the program (https://learn.microsoft.com/en-us/Windows/Win32/controls/em-setcuebanner): the standalone app has one, a plugin's host may not. The panel's own box writes them itself now (`showCue()`, ui/PlatformWin.cpp).
- **A name or a value being typed** stood 3 pixels too high, because such a box writes at its top. It is one line high now and stands in the middle, as the search box has since 1.13, and the panel draws the ground around it (`typeAt()`, ui/Panel.cpp).
- GitHub's Windows has a screen of 1024 x 768, so the pictures ended there: the pretend FL Studio asks for a larger one there.
- **Tests**: one more in the Mac's window (contrast of what one types, marked or not, and of the empty box; the host's own box as it was; it fails with the window of 1.16) and one more in FL Studio's (the words are there, go with the first letter and come back). FL Studio's window 175 passed, the Mac's 61, the VST3 34 and Steinberg's 47, the app 32, the window's words and random hands: nothing failed.

### 2026-12-25, 03:30 to 04:13 UTC: a rehearsal with all the drafts in the presets
- **Why**: 123 drafts of synth sounds wait for the owner. What they pick must become a build quickly, and a draft that breaks something should be found now.
- **The way from an answer to a preset** was handwork: settings written once more, a level found by ear of the meter, tags. `tools/take_117.py` does it from the names: it turns drafts into the lines that `sounds_117.py` puts into the presets, and sets each level. A changed preset is as loud as it was in the very phrase they heard, a new one as loud as its kind, and both stay clear of the limiter. All 123 in 80 seconds. `rows_116.py` had not seen five presets whose level is a whole number, and `sounds_117.py` gave a new preset without a subcategory one called "None": both are mended, and run again on the branch they change nothing.
- **All 123 at once, in a copy of the tree**: 1,366 presets, no name twice, none shared with a phrase or a lick. The engine's test 310 of 311 at first: `Shaker Build` was at -40.5 dB in its first two seconds, softer than any preset may begin. It starts louder now. FL Studio's window 175 passed, 8,514 pictures of the window with every name in its place, and two seconds of a careless hand on each: three sang on, and all three had been given an echo with a Feedback of 97 % or a Reso of 67 %, as the guide says they would. The bench says so itself now.
- **Drafts mended on the way**: `Bubble Box` and `Goa Soloist` had 2.5 and 3 octaves of useful Cutoff, less than any preset has. They rest higher now with less of an envelope, their tops are where they were, and both have 4. `Star Chaser`, `Moon Runner`, `Silver Rain` and `Bubble Box` would have needed more than the Volume knob gives, so their oscillators are turned up. `Gate Build` too. Their rounds are rendered again.
- **Styles** for the 23 new names are written in `tools/tags_15.py`. The rules made Techno of all of them.

### 2026-12-25, 04:15 to 04:50 UTC: faults that NiilBongo's hunt found, looked for here
- **Why**: the two plugins share the window's system files and many habits, and NiilBongo's tests on a real Windows had found things that Wine forgives.
- **The clipboard** can be open in another program for a moment, as Windows' own clipboard history does after each copy. Then Copy preset as text only beeped, and Paste preset from text said that there was none. It is tried for half a second now (`openClipboard()`, ui/PlatformWin.cpp). The test holds the clipboard open while the menu's item runs; it fails with the old way.
- **Explorer** opens another folder when a path is handed to it with forward slashes. Ours come with backslashes from everywhere so far; the line that turns them is NiilBongo's (`revealFile()`).
- **A knob turned while nothing sounds** (a hand on a silent synth, or an automation line in a rest). Five seconds after its last sound the synth sleeps, and what glides stood still until the next note woke it. So the echo's time slid over under that note and its first repeat came late and out of tune, the hall's echoes walked to the new Size for up to a second, and when a cut or a bell of the EQ came or went, the first 6 ms were the old sound's, a tick when the new one is dark. All three are in place with the first sample now (`woke`, engine/Effects.h), in sounds of 1.17 only.
- **How it was found**: 24 presets and every knob but the LFOs', the pattern's and the oscillators', turned while the synth slept, beside the same synth with everything emptied right before the chord. In the three kinds the difference was between 2 dB over the wanted sound and 29 under it. All others were below -60 dB, and so are these now.
- **Tests**: one more in the engine (six of these turns below -60 dB, and at least -30 in a project from before 1.17, which keeps its way), and each of the three repairs taken out makes it fail. The engine 312 passed, FL Studio's window 175, the Mac's 61, the VST3 34 and Steinberg's 47, the app 32. All 1,343 presets and all 1,291 projects of 1.16.0 play the same to the sample.

### 2026-12-25, 04:50 to 05:15 UTC: a test that waited for the wrong window, New sound, and hoovers that slid into their notes
- **GitHub's real Windows said no** to the new check of the clipboard, three times (push, `walls`, `plain`), and took 65 seconds for it. The synth was right, the test was not: its helper kept the clipboard open until no menu window was left, and a real Windows keeps a hidden one for the next menu. It asks the window's own thread now whether a menu is open. With the copy of before it still fails, as it should. (This was not the reason yet, see the next entry.)
- **New sound** (the button) against the rules for a preset: 320 sounds in all kinds, with and without steps, in every character. No Cutoff range under .36 of the knob, no soft starts, one step of 13 dB in a Vowel pad, loudness -12.5 (basses) to -20.4 dB (effects) in the middle. Nothing to repair.
- **The owner's words on Hoover Classic**, "less pitch bend on initialization of the sound" and a faster one, held against all 772 synth presets. They took one semitone that is over in 88 ms. Nine others slid for 200 to 350 ms before they were within 20 cents of their key: Hoover Low, Hoover Dive, Old Skool Rasp, Ravescape, Raw Style, Hard Screech, Hard Melody, Laser Edge and Big Room Saw. The first eight are a new round of pairs (`bends-one.txt`, 75 to 107 ms; Laser Edge keeps its octave, but falls it in 82 ms instead of 274), and Big Room Saw's waiting version has the smaller bend too. Left as they are, because the slide is the sound: Speed Garage Warp, Donk, Metal Drop, Rubber Saws, kicks, sirens and effects.
- The eight new versions: the limiter at rest, the Cutoff's range as before, their loudness within .3 dB.

### 2026-12-25, 05:15 to 05:45 UTC: a light on the Cutoff's ring, how loud the presets are, and the clipboard's test once more
- **Why a light**: the owner's notes ask again and again for a filter that dives slowly and comes back, and nothing in the window showed where it is. An LFO, the envelope, Key, the mod wheel and how hard one plays all move it.
- **What it is**: a small light on the ring of the large Cutoff knob (Synth and Presets pages) stands where the newest held key's filter is while a note sounds, and goes out after it (`filterNow()`, engine/Synth.h: one number from the audio thread to the window; `ringLight()`, ui/Panel.cpp). Only the two small boxes around its old and its new place are drawn again. If it stays at the right end, the filter is open and the knob has room only downwards.
- **Tests**: one in the engine's (Key and an LFO, the newest key's, out when all is quiet), one in FL Studio's window (none in silence, .500 under a plain note at Cutoff 50 %, .26 to .74 with an LFO, gone after it). The engine 313 passed, FL Studio's window 176, the Mac's 61, the VST3 34 and Steinberg's 47, the app 32, 12,000 random clicks with the pictures compared, 7,534 hints (the widest 951 of 988 pixels). All presets sound the same to the sample.
- **How loud each preset is when one tries it**: all 1,343, a chord or a note for eight seconds, BS.1770. 82 % lie within 2 dB of their kind's middle, 93 % within 3, 97.5 % within 4. Those that stand out have a reason: Biting Acid is soft when it is played softly, as the owner took it, and there are drones and effects that sound once. Nothing to repair.
- **Read again**: the window's and the instruments' new code (ui/Panel.cpp, engine/Body.h), the names of all presets (no brand, no song), the tools against the engine (dev/toolcheck.sh). Nothing to repair. GitHub's machines have Node 24 and Visual Studio 2026 since this year, and our build runs on both.
- **The clipboard's test failed on GitHub's real Windows again**, so a hidden menu window was not the reason. Its helper waited until it saw the quick menu open. But all the keys lie ready before the click, so a real Windows opens and closes that menu within milliseconds: the helper missed it and held the clipboard for three seconds, longer than any copy tries. It holds it for .4 seconds from right before the click now, and the test prints how long the copy took (407 ms here). With the copy of before 1.17 the text is lost, as it should be. GitHub's real Windows passes it since 7bf1cb2, all five programs, FL Studio's window in 58 seconds.

### 2026-12-25, 05:45 to 06:00 UTC: a guard for every knob, and waiting sounds held against the presets
- **Each of the 199 knobs does something** (a new block in the engine's test, 3 seconds). A knob is set back to its default in a preset that uses it, or turned in a sound made for it where no preset does (31, among them Keys, Fit chord, Repeat, Hold, Routing, Free time, Invert, the eight Shape knobs, Fade, Fill and Variance), and the sound has to change. All of them do. 65 had stood in no test of the engine by their name, so a knob that lost its wire would have gone unnoticed there.
- **Do the waiting sounds repeat what is there?** `alike117` with all of them, patterns off: `Fifteen Steps` was 1.1 dB from `Basement Box`, which is as near as a sound is to itself, and `Triplet Trip` 2.5 from `Breakbeat Box`. Only their lines were new. Each has a colour of its own now: a thin pulse with a longer squelch through a transformer (3.0 from the nearest), and a saw with a square beside it (3.8). A first try with a tube was 13 dB more grit with the filter low, just what the owner had complained of in others (`clean117`); the transformer has 8 dB less than `Basement Box`. All others are 3 dB or more from any preset, but `Drip Bass` (2.6 from `Biting Acid`, which has no line of its own).
- **The 56 voices**, measured as the leads and pads were (`synths117.py`: loudness, mono, movement, touch, hall, tail, three octaves). None stands out but the seven chopped ones, which are meant to be over in a moment. Nothing to repair. None of them answers to touch in its tone, only in loudness: with a Vowel filter the Velocity knob would move the vowel.
- **What belongs before a release, on today's version**: Carla with three buffer sizes and pluginval at its hardest level with two seeds, all passed; all 1,291 projects of 1.16.0 under a careless hand, not one differs. GitHub's real Windows and real Mac passed everything (7bf1cb2). All 1,343 presets on a Mac's kind of processor (`dev/arm.sh 1`): the same to the last bit.

### 2026-12-25, 06:00 to 06:30 UTC: the FL Studio version, played on a Mac
- **Why**: on GitHub's Mac the FL version was only opened so far. What it does for FL is tested on Windows, but a Mac has its own view for the window, its own mouse and typing, and numbers of another length in FL's SDK. The drum synth on the other branch has had such a test since December 23, and this is its brother.
- **What it is**: `tests/MacHost.mm`, a pretend FL Studio in Objective-C++ that loads the finished file. It plays notes and eighty at once, asks for every knob by its name, saves and opens projects (one of version 1.9 too), opens the window in a view of its own, turns a knob, types "1,5 kHz", plays the keyboard strip, sends a phrase to the piano roll, looks where the light on the Cutoff's ring stands, closes and opens over and over while a mixer plays in another thread, takes its own view away first, and deletes one of two channels. `bash dev/machost.sh` runs it here on GNUstep (a minute), every push on GitHub's Mac (`fl_plugin`).
- **With walls**: `dev/walls.sh`, the look `mac-walls`: this test and the window's with zombies, with Guard Malloc, with the compiler's checks and with a look for leaks.
- **Found on the way**: the level meter beside Out showed for a second how loud the loudest moment had been since the window was last open, as if that were now. It begins with now.
- **On GitHub's real Mac** the new test passed at its first run, and its pictures and the real Windows' show the light on the ring where it belongs.
- **A test that was wrong**: in the Light look the check of a touchpad's small steps failed once. It compares two pictures of the whole window, and between them the level meter was still falling after the light's loud note: the two differ in one column of the meter, x 1066, and nowhere else. The test waits until the window stands still now and says where two pictures differ. The limit for what drawing may cost under Wine went from 80 to 160 % of a core: the page with the live bands stood at 77 to 92 there, and takes 3 % on a real Windows, where the limit stays 30.

### 2026-12-25, 06:30 to 07:15 UTC: an automation clip on a list means the same in an older project
- **Why**: a host keeps an entry of a list as its place between the first and the last, 0 to 1. Lists grow at their end, five of them in 1.17 (filter type 19 to 20, stacks 9 to 13, LFO targets 25 to 26, syncs 11 to 16, waves 5 to 6), so in an older project the same clip would have meant other entries: an LFO's Sync that went to 1/8 would have stopped at Song 4 bars. Every version so far had that fault, and the guide asked people to check their clips by hand.
- **What it is**: a project keeps the lists its clips were made with. `lastThen()` (engine/Params.h) knows how long each list was in the version that saved a project, `Instrument::hostLast` remembers it, and a project that is saved again carries it along ("HST1", 207 bytes, only while it differs from today's lists). FL Studio and VST3 hosts are spoken to in those lists: what a knob stands at, the words beside a clip, how many steps a list has (a VST3 host is told when a project changes that). The window, the presets and Undo go by today's lists, so the new entries can be chosen by hand in every project, and a clip reaches them on a new channel. A host that only repeats what it was told changes nothing (`byHost()`), or an entry new in the list would jump to its neighbour.
- **Six functions less**: `from14`, `from19`, `from112`, `from1112`, `from115` and `from116` were one for each version. One table and one loop do it for all.
- **How it was checked**: the loader of before against today's, 1,842 states saved by the real 1.10.2, 1.11.1, 1.12.0 and so on to 1.16.0, and the projects in `tests/`: every knob the same, every entry and every number for the host what they were. A test in the engine's (14 older lists, 663 places of a clip, saved again in between), one in FL Studio's window test (a clip at .8 on an LFO's Sync is 1/8 in a project of 1.16 and Song 4 bars in one of today) and one in the VST3's (the length of the list, its words, a point of automation, a knob in the window). Each part taken out makes them fail.
- **Tests**: the engine 315 passed, FL Studio's window 177, the VST3 35 and Steinberg's 47, FL's version on the pretend Mac 22, careless hosts with 3,781 projects under the memory checker 0 failed, all 1,291 presets of 1.16.0 the same to the sample.

### 2026-12-25, 07:00 to 08:10 UTC: what is new was read again, the two lists of presets were compared, and the Low end of a bass guitar
- **All code that is new since 1.16.0** read once more from the top, about 3,000 lines in engine/, vst3/, fl/, app/ and ui/: nothing to repair.
- **Tempos**: 11,448 steps of patterns and arpeggios at 60, 87.5, 100, 128, 140, 174 and 200 BPM start at most 1.7 ms after their beat (blocks of 1.3 ms), echoes are .02 ms off.
- **The presets beside 1.16.0's own list**, for whoever picks them anew: all 1,291 names are there. 156 have new settings, each with a reason (72 the owner's picks, among them the pianos' light compression, and 86 quieter ones; two are in both). The others sound as they did. That has become a check of its own, `LIST=1 bash dev/old.sh <tag>`: a first note, then a held one, six short ones and a chord out of both lists, level and tone. The first note has to be thrown away: until 1.16 it began before the effects were there.
- **A sentence of mine was wrong**: of the 86 quieter presets four are sounds the owner knows (Sky Pluck 1.9 dB, Phase Locked Keys 1.3, Afro Marimba .9, Acid Pluck .5), not none.
- **The Low end under a plucked string.** Four Mono basses differed between the lists by chance: the tone that Low end adds may start on either side of the wave. So every sound with Low end (256) played the same key sixteen times, on E1, A1, D2 and G2: is its lowest tone as loud in every note? In most to .3 dB, where it jumps by 4 without the knob. But four bass guitars (Dub, Hip Hop, Muted Electric, Nylon Low Strings) *lost* lows by it on E1 and A1, up to 7 dB in single short notes.
  - *Why*: the tone turns into step with the sound at the start of a note (`settle`), and it learned of a start from the step in which the string is struck. In that step a string is still silent, a note without loudness is not looked at, and so the start was lost: the tone kept the phase it had. Below B1 it plays the string's own pitch, so it could stand against the string.
  - *Now* a start counts when its note is the one to follow (`take`, one number for each start of each voice), for sounds of 1.17 only. 46 of 16,384 notes lost more than 1.5 dB before, none does now. A test keeps it so (6.6 dB before, none now).
  - *In real lines* (192, on E and A) the change is small: half a dB in the lowest octave on average, more than 3 dB in one moment of twenty. Because these are basses the owner has approved, it waits as a pair in the round of repairs too: a line of Axechops in which two notes were thin.
  - The engine's test 316 passed, projects of 1.16.0 the same to the sample.

### 2026-12-25, 08:10 to 08:20 UTC: even notes, two hours of song, and three small things
- **Is each note of a line as loud as the one before?** The same key fourteen times on all 1,343 presets, patterns off, LFOs still, whole notes by BS.1770's curve. The middle preset strays by .2 dB (keys), .3 (basses), .4 (leads), .6 to .7 (synths, plucks) and 1.0 (pads, whose notes hardly come in within a quarter of a second); nine of ten stay under 2. What strays more is a section of strings or horns, a twelve-string guitar or a stack of triangles: few partials that meet by chance, as they do in the real ones. Nothing to repair.
- **Two hours of the same song** on sixteen presets (super saws, pads with Morph, arpeggio, acid, a Mono bass with a hall, a bass guitar, a felt piano): the last minute sounds as the first, in loudness and in tone, within what chance does (a bass guitar strays by .3 dB from five minutes to five minutes, without a trend). No clock, dice or filter runs away.
- **A list's entry can be typed without its blanks**: 1/8T for 1/8 T, song2bars. The window and VST3 hosts read values with the same function (`parseValue()`), a test asks for every entry of every list.
- **The listening page was 12 to 17 pixels wider than a phone**, so it could slip sideways: a round's count did not shrink and stood out to the right beside a long title. Found because a pretend phone tapped beside the button. The next round brings the repaired page along.

### 2026-12-25, 08:20 to 08:40 UTC: a yes to the airier hall, ready before it is given
- **Why**: the round of the halls asks one question for hundreds of presets. Nobody had looked at what New would do to them one by one.
- **`tools/halls_117.py`** prints the lines for `taken.txt` (or, with `--draft`, for the benches): Damp 40 to 10 %, 12 % less of the hall. 327 presets: 110 plucks, 84 pads, 51 voices, 41 synths and 41 leads. Left alone: what the owner has approved with the hall it has, instruments, basses (three with a tiny room), risers, and noise, whose hall would only hiss longer.
- **Measured on each**, a chord for a second and a half and three seconds of what comes after: the chord is as loud as it was (-.24 to +.29 dB), the tail .2 dB louder in the middle and 2 dB louder between 5 and 14 kHz. The brightest tails stay 28 to 35 dB under the chord. A hard chord that lasts: five would touch the limiter by less than a dB more than the mark (Hey Pluck, Brass Pluck, Pizzicato, Ascension, Tropical Bounce), so those five get one dB less volume and stay 5 dB clear of it.
- **Rehearsed in a copy of the tree**: 327 rows changed and nothing else, the tool finds nothing more to do when it is run again, the engine's test 317 passed.
- **The waiting basses were rendered once more** with the repaired Low end, so that what is heard on the page is what the draft plays.

### 2026-12-25, 08:25 to 09:15 UTC: a button that writes lines
- **Why**: the Sequencer opens with 16 empty steps. Whoever is no keyboard player draws them one by one, and the owner's notes on more than two hundred sounds say very exactly what a good line is: one root, its octaves, accents beside or on the kick, slides, rests, no roaming melody.
- **New line**, beside Clear: each click writes a bar from the key that is held, switches the Sequencer on and the length to 16. Undo brings the last one back. Rate, Gate, Swing and Fill stay as they are.
- **How**: the twelve acid lines the owner took were cut into their 48 beats, each kept with its place in the bar. A new line takes four of them and must pass the rules (`goodLine()`): 3 to 5 rests and never two in a row, at least three accents and never two in a row, no slide after a rest, seven to ten steps on the key itself, one to four slides, at most two kinds of other notes, a note on at least two of the four beats (none of the twelve rests on more than two, and lines that hop beside the kick were sent back), no beat twice in a row, and at least five steps other than the line before. In Poly and for the arpeggiator the beats hold octaves and accents only, so that every chord fits.
- **Checked**: 20,000 clicks of each kind gave 5,454 and 5,620 different lines, none against the rules. A first try with dice for every step gave lines nobody would play: the beats must come from lines that somebody liked.
- **Random hands** over the whole window with the button in it: 32,000 events under the memory checker, and 6,000 more with an Undo and a Redo after every change. 0 failed.
- **Twelve wait for the owner's ear**, the button's first eight lines and its first four rhythms for chords, none left out. If they don't want it, it goes again before 1.17 is out (dev/HANDOFF.md says what goes with it).
- **How long New sound, Vary and Polish take** (they listen longer than in 1.16, to the end of a riser and to a pattern's echoes): .3 to .8 s in the middle on a 2.3 GHz server core, up to 1.5 s, against .2 to 1.0 s and 1.5 s in 1.16. They work beside the window, which goes on answering. Left as it is.
- **The TB-303 is from 1981**, not 1982, as three texts for the release had it (Roland's own pages).

### 2026-12-25, 09:20 to 10:10 UTC: under the lowest keys
- **Before a release, once more on 08d58a3**: threads clean, the list beside 1.16.0's as expected (1,118 as they were, 173 for known reasons), FL Studio's version on the stand-in Mac 22 of 22, every tool fits the engine, and all 1,343 presets the same to the last bit on an emulated ARM. GitHub: Windows, both kinds of Mac and all installers passed.
- **Direct current and rumble** in every preset: none carries more than -55 dBFS of direct current. Under 18 Hz only one stands out.
- **Knuckle** played a sine two octaves under its key, as loud as the sound itself: 16 Hz on C2, which nobody hears and which takes room from a mix. It is also the only preset whose Low end lies two octaves down, so its tone fell by an octave between B2 and C3. The repair is a pair in the round of repairs: Osc 3 off, Low end one octave down. As loud as before (.05 dB), the same over 80 Hz.
- **A hole in the Low end.** With "Octave down" the added tone can't go under a low B, so the keys up to A#1 have it at their own pitch and B1 is the first with it an octave down. On speakers that end at 45 Hz the middle one of 165 basses gets 3.4 dB thinner from A#1 to B1, 99 of them more than 3 dB, Clean 808 15 (little else sounds in it). With every low heard it is 2.4 dB still. Every line that climbs from A to C or D goes over it.
  - *Not the cure*: moving the lowest tone up (to C#1, E1 or G1) only moves the step to another key.
  - *The cure*: the two octaves share the keys from B1 to G#2, the lower one stronger from key to key, together as strong as one. The keys from A1 to A2 then lie within half a dB in the middle bass, and the largest step down is .8 dB (before 3.4). Peaks stay, loudness rises by half a dB on those keys.
  - *Switched off* (`evenLow`), because basses the owner knows would change: every preset is the same to the last bit without it. Three pairs ask, on a line over A, C, D and E: Night Drive, Concrete Reese, Clean 808. A test keeps both ways (-10.2 dB without, -.5 with).
  - *If the answer is yes*, nothing else has to change: all 139 played hard on C2 stay at least 10 dB clear of where the limiter would be heard.
  - Real instruments are left out: a bass guitar's lowest notes are what they are.
  - The engine's test 319 passed, projects of 1.16.0 the same to the sample.
- **Without Morph**, the owner's oldest rule beside the Cutoff's: all 227 presets that use it were played with Morph off. The middle one is .9 dB softer, the largest loss 7 dB (Pizz Dance), none falls silent. Pads run it at .2 to .5 of the knob, the slow way they asked for, four with short stabs at 1. Nothing to repair.
- **Do the leads cut through?** (the owner's wish from 1.5) All 140 and the 24 that wait, on C5 and C4: in the middle a note is there after 5 ms, and three tenths of its energy lie around 2.7 kHz, where the ear is keenest. Slow or dark are only those that mean it: violins, cellos, horns, flutes, a theremin, three saws that swell. Nothing to repair.
- **The guide's new parts** know their exact places in the online guide now, and every list and table there that 1.17 makes longer.

### 2026-12-25, 10:15 to 10:45 UTC: what the old last step of every preset looked after
- **Lows in the middle.** All 255 basses with a note on C2 or F2: the sides lie at least 18 dB under the middle below 120 Hz, 40 in the middle bass. Until 1.16 every synth preset got the switch Mono low when its lows were wider than -9 dB (`polish()` in engine/Maker.h); the acoustic pianos keep the width their microphones give them. The sounds made for 1.17 were written by hand and heard by the owner, so nobody had looked: 22 taken ones are wider. They stay as they are, because they are approved, and the switch would change them by little: their lowest notes lie near the corner of 120 Hz. Eleven drafts have it now, before anyone hears them.
- **Too sharp or too muddy?** The same step weighs a sound octave by octave against what sounds of its kind stay under. Of 106 drafts one was out of the range of what the owner took: `Silver Rain`, small metallic drops, 6 dB over at 3 to 6 kHz. It is 3 now. Taken acid lines go up to 11 dB over there, which is their squelch, and leads up to 9 dB over between 90 and 180 Hz, which is their lower octave.
- **A bench for both**: `dev/bench/edges117.cpp`. New sounds go through it before they are heard.
- **The front page on GitHub** shows `main`, which still stands at version 1.3 with 380 presets. A question for the owner.

### 2026-12-25, 10:35 to 11:00 UTC: from key to key
- **Why**: the hole in the Low end was found by chance, on a line that climbs. Nobody had asked the same of every sound: does a melody jump in loudness between two keys that lie side by side?
- **All 581 synth presets and 127 drafts**, every semitone of the range a kind is played in, the first third of a second, with the waves and the hall off. Voices that are detuned never sound the same twice, so what stood out was played again with twelve notes a key: nothing steps by more than 3 dB, but for the basses at B1, where the Low end changes its octave and whose cure waits for an ear. With the cure on, Clean 808's largest step is .9 dB, without it 4.9.
- **A mistake of my own on the way**: a weight with an edge at 1.5 kHz makes a step of 4 dB on every key whose overtone crosses it (G4, G5, G6). A weight must be as smooth as what it is to measure.
- **A bench for it**: `dev/bench/neighbours117.cpp`.
- **What a preset costs**, looked at once for all 1,343: picking one takes 7 ms at most, a chord of four notes 2 % of a core in the middle and 7 % in the heaviest (Funk Guitar Chops, Bronze Mist, Heaven Gate). A whole new instance is there after 7 ms, the next after 2.
- **The compressor's numbers** (threshold, ratio, attack, release, upward) have had their own tests since 1.3.
