# The 1.16 run: guitars and basses, then acoustic pianos

**History, never required reading.** Guitars, basses, licks and acoustic pianos of 1.16. Topics: `dev/INDEX.md`.

The owner tested 1.15.0 on 2026-12-23 and asked for two runs ("Run the guitar and bass prompt first, when done, acoustic pianos",
02:06 UTC). The prompts are their Claude Docs, with copies in the project files (tapparsaw-1.16/). This file is the run's memory: what
was measured, what was tried, what was kept and why. No release is built before they say so.

## The bench

`dev/bench/guitars116.cpp` plays every guitar and bass preset and measures it, `guitars116.py` runs it on four cores and holds the
ten checks (`guitars116_check.py`) and the listening program (`guitars116_hear.py`, YAMNet).

```
python3 dev/bench/guitars116.py build                                              # /tmp/g116
python3 dev/bench/guitars116.py rows /tmp/t.tsv --wav /tmp/w                       # all 210, about two minutes; --only Bass, --names "A,B" for some
python3 dev/bench/guitars116.py hears /tmp/w /tmp/h.json /tmp/t.tsv
python3 dev/bench/guitars116.py check /tmp/t.tsv dev/run-116/before.tsv --heard /tmp/h.json --heardbefore dev/run-116/before-heard.json
/tmp/g116 range ; /tmp/g116 low "Fingered Electric Bass"
```

Recordings (measuring only, nothing of them ships): IDMT-SMT-Bass and its single tracks, a precision bass, GuitarSet, the raw guitar
signals of 1.14. Real players on the listening program: all 17 bass lines are "Bass guitar" at .32 to .66, 43 of 48 acoustic takes are
a guitar first of all instruments, median .17.

## Step 0: 1.15.0 (736a95d), `dev/run-116/before.tsv`

None of the 210 presets passes all ten checks. How many fail each:

| Check | All 210 | 18 basses | 48 patterned |
| --- | --- | --- | --- |
| Stops when let go | 108 | 14 | 16 |
| Low end | 19 | 18 | 1 |
| Squeaks and buzz | 186 | 13 | 43 |
| Room (left a second later) | 104 | 14 | 19 |
| Loudness against neighbours | 97 | 8 | 30 |
| Soft to hard | 84 | 12 | 10 |
| The same note twice | 181 | 18 | 45 |
| Plays its brief | 48 | - | 48 |
| Heard as itself | 85 | 16 | 26 |

Phrases against the instruments' ranges (1,800 phrases, 12 keys, 787,764 notes an instrument): lowest note E0 on a guitar and E-1 on a
bass; under the lowest string 32,562 notes on every six-string and bass (all 284 plain bass phrases), 77,312 on the baritone, 217,273 on
the ukulele, 150,059 on the mandolin, 101,770 on the banjo; over the neck 99,378 on a bass.

Found on the way: in the sequencer and the arpeggiator every stroke of a voice is struck with the same random numbers, because nothing
moves the voice's dice on between two steps. All the variation the engine has (loudness, brightness, fades, the pick's place) is rolled
once and repeated: a good part of "Morse code". Mandolin Tremolo is heard as a car horn, Banjo Roll as a ring tone, Flamenco Rasgueado as
a synthesizer.

## Part 1: the five faults (their notes of 01:24 UTC), all kept

| Step | Hypothesis | Change | Result |
| --- | --- | --- | --- |
| 1.1 | A phrase knows no instrument: written for a synth or a standard guitar, it runs off the strings of everything else | `ChopNeck` (Chops.h): the strings of what plays, as keys. `chopOnNeck` moves a pass by whole octaves to where the fewest notes fall outside, folds the rest in, and finds strings and frets again; a bass keeps its root in the lowest octave of its own strings; a baritone's shapes lie five semitones higher, as its player fingers them. The Baritone Guitar got a baritone's strings (B to B), basses start at low E | Notes off the strings, 1,800 phrases in 12 keys: 0 on every instrument (were 32,562 to 217,273). Your own keys still sound as pressed |
| 1.2 | The "reverb" on basses is six open strings nobody damps | `GuitarChamber`: on a bass the hands lie on the other strings always, on an electric (the jazz box too) as soon as nothing is held, 40 dB in a seventh of a second; an acoustic's ring along while a chord is held and fade in a third of a second after it, later and later to the left of Mute .3, five seconds at 0 | Ring after release: basses .05 to .15 s (were .7 to 2.2), electrics .06 to .2, acoustics .1 to .3. Presets that ring too long: 108, now 5: Clean Delay Lead (2.0 s, an echo by name), Drifting Nylon (2.0 s, its long room), and Rockabilly Slap, Country Bender and Surf Guitar at .21 to .27 s against a limit of .2 (a slap echo or a spring) |
| 1.3 | Two of three jumps of three frets or more squeak | The squeak on a jump is gone; only a played slide whistles | 0 squeaks on plain keys in 210 presets (were in 186) |
| 1.4 | Fret buzz is a loud habit | Only over velocity .85, on a wound string under D3, one hard note in 25, 18 dB under the note; the soft-note buzz is gone | None at normal strength; hard notes: one of 32 in one preset (Nylon and Saws, 26 dB under the note), none in the other 209 (were up to 9) |
| 1.5 | Rooms and echoes were given by genre, not by need | `tools/rooms_116.py`: basses dry, small rooms (.06 to .15, .5 to 1.2 s), long ones only for pads, effects and ambient names, echoes only where the name says so; the synth saw or sparkle under four guitar presets taken out. The reverb's echoes stand still around a guitar up to 1.5 s of decay (a moving one detunes the string by up to two cents) | Heard a second after letting go: 2 presets that aren't space sounds (were 104): Clean Delay Lead and Drifting Nylon |
| 1.6 | Every stroke of a pattern had the same random numbers | A guitar voice counts its strokes, and each gets dice of its own | The same step again differs by -10 to -19 dB (was a copy) |

After Part 1 (`dev/run-116/part1.tsv`): stops 5, low end 19, noises 0, room 2, loudness 99, soft to hard 86, same note 184, pattern 48,
heard as itself 91 (five more than before: without the rooms some sounds are barer; Parts 2 to 4 are about those).
What isn't a guitar: `dev/bench/same116.cpp`, 1,054 presets and 1,800 phrases on synth sounds, identical to 1.15.0 bit for bit.

## Part 2: the Bass Guitar (`engine/GuitarBass.h`, `tools/basses_116.py`), all kept

Measured against 192 single notes of three basses (fingers, pick, palm) and 17 recorded lines played again on ours, note for note.
The listening program's score for "Bass guitar" on those lines, median: recorded .49, ours .12 at first and .33 now, first of all
instruments in every line. Lines put together from single recorded notes score .24 to .53 with fingers (ours .27 to .39), .17 to .30
with a pick (ours .30 to .33), .11 to .25 under the palm (ours .22 to .33), so what is left is mostly in what players do between notes.

| Step | Hypothesis | Change | Result |
| --- | --- | --- | --- |
| 2.1 | A bass is geometry: two fixed places, the hand's and the pickup's, decide every partial, and a fret only moves the partials along that curve | A new instrument with five strings (a low B under the four), up to 88 partials to 7 kHz, stiffness per string, the pluck and the pickup as places | Partials follow the recordings within a few dB; .12 |
| 2.2 | The highs ring too long and too evenly | Fades fitted to the recordings: 3 dB a second at the bottom, 15 at 500 Hz, then with the cube of the frequency, by the age of the strings (Tone) | .25 |
| 2.3 | A note's end clicks | A bass's note ends in a soft thud under 170 Hz | .30 |
| 2.4 | Starts are too sharp, and every stroke is the same | A finger rolls off in 6 to 9 ms (slower under the palm), a pick in 1.2; two fingers take turns; dice for loudness, brightness and place | .33 |
| 2.5 | A fuzz eats the bottom it stands on | What lies under 130 Hz goes past the distortion clean, crossed over in step (`BassRig::bottom`) | Low E's deepest tone under the fuzz -18 to -6 dB under the strongest; soft to hard 2.6 to 3.6 dB |
| 2.6 | A muted string's highs are gone at once, so notes made equal at the start are not equal | Made equal over the first half second | Steps between neighbouring semitones, low B up two octaves: 2 dB or less on 15 presets, 2.5 on Palm Mute Bass (C#2 to D2, onto the next string) |

The amp (`BassRig`): a light compressor, Low (a shelf under 100 Hz, 0 to 10 dB), a bass speaker. Low at 0 gives the recorded balance
(E1 +3.9, G1 +.5, A1 -.5, B1 -1.3, C2 +5.3, D2 -.9, E2 +.9 dB under 120 Hz). The owner asked for more bottom, so the presets turn Low up, and the
low-end check asks for no less than a real bass and allows 9 dB more. Asked of a driven amp in the checks: soft to hard 1.5 dB and the
same note .3 dB apart, since an overdriven amp levels strokes on a real one too.

What a voice costs: .53 to .79 % of a core (a guitar's .78 to .95, the bass presets of 1.15.0 .80 to .92). Projects from 1.12 to 1.15
keep their instrument (flag 64 in the state's header). What isn't a guitar: identical to 1.15.0 bit for bit.

After Part 2 (`dev/run-116/part2.tsv`): 14 presets pass everything (9 after Part 1, none before). Failing: stops 5, low end 10, noises 0,
room 2, loudness 92, soft to hard 73, same note 162, pattern 48, heard as itself 86.

## Part 3: phrases that a player plays

### 3a. The 459 bass phrases on a bass (`engine/ChopHands.h`)

Hypothesis: a bass phrase is a synth's line, one bar of notes copied, so no sound can save it. A bass player who is handed it keeps the
harmony and the rhythm and makes a line of it. `chopBassLine` plans four bars at a time from the phrase's own notes: as written; an octave
answers (a fifth where the line jumps octaves already); a breath, one weak note only touched, and a short push into the next bar; a walk
of up to four strokes back to the top. A line that moves already keeps its notes and only leans on the bar that follows. Dead notes where
the line is silent, more in soul and funk than in trance. `chopBassFeel`, after the swing: the weight of a stroke by its place in the
beat and the bar, a lean behind the beat by style, small dice for time, loudness and length, all of it more with Human.

Measured over all 459 on Fingered Electric Bass (`dev/bench/chops116.cpp audit bass`), eight bars each, medians:

| | 1.15.0's phrases | Through the hands | Recorded lines |
| --- | --- | --- | --- |
| Different rhythms in 8 bars | 1 | 4 | - |
| Loudest to softest stroke | 3.4 dB | 6.9 dB | - |
| Timing, spread | 0 ms | 8.2 ms | 17.8 ms |
| Dead notes | 0 % | 8 % | about 3 % |
| Phrases whose bars are more than 60 % alike | 42 | 9, all riffs written that way | - |
| Notes outside the scale | 0 % | 0 % | - |

Decision (mine): the 175 bass phrases that had a written performance go through the same hands, because those were two bars repeated.
A bass that glides from note to note (Fretless) keeps its own legato. A guitar playing a bass phrase isn't changed yet.
Eclipse Bass: bar 1 three weights after each kick, bar 2 the A an octave up answers, bar 3 a breath, bar 4 A E C B back to A.

Three basses were still taken for a synthesizer on their line, by the listening program ("Bass guitar" against before):

| Preset | Change | Score |
| --- | --- | --- |
| Palm Mute Bass | Mute .73 to .57, softer pick, a little more Tone: under a palm that heavy only a thud was left | .01 to .12 |
| Hip Hop Bass Guitar | The tape is gone, Mute .50 to .45 | .05 to .31 |
| Drop Riff | A bass amp in place of the crunch amp, Mute .62 to .42 | .01 to .09 (Iron Bass), .02 to .24 (Renegade Bass) |

Left as they are: Octave Bass Guitar (an octave pedal does make a bass sound like a synth) and the two fuzzes, heard as "Distortion".
Listening file 1 (`Basses-116.mp3`, every bass, a scale and a line) went to them at 04:14 UTC.
Checked: engine test 202 passed, Mac window test 0 failed, what isn't a guitar or bass identical to 1.15.0 (2,854 lines).

## Part 3b: licks

The owner, 02:53 UTC: "I want an easy way to incorporate realistic sounding guitar performances, which is hard to do in midi/attribute editing
alone." So a guitar or a bass has a list of licks by name on the Sequencer tab. Hold a key: the guitarist plays the whole lick in that key.
Hold a chord, in any inversion: the lick follows it (minor or major, a fourth or a second, sevenths, sixths). Let go: it stops.

- Licks are written as tab in `tools/licks_116.txt` (fret and string, down and up strokes, palm, damped strokes, accents, rolls) and turned
  into `engine/LickLibrary.h` by `tools/licks_116.py`, which refuses what a hand can't play. The order in the text is the lick's number: after a
  release new licks go to the END of the text, because a project remembers the number.
- A preset whose name is a lick's name opens with that lick. It leaves with the preset. A phrase the player chose stays, whatever is loaded.
- A lick starts at its first note when the key goes down in silence, and keeps its place when the chord changes under it.
- `*` in the tab: this stroke alone goes into the echo (Dub Guitar Skank).
- Preset text carries the lick at its end, where 1.15 doesn't look. Projects saved with the old steps keep their steps.

The 13 named presets without steps now (`tools/patterned_116.py`), -16.5 LUFS on their own lick. Eight bars each, before and after:

| | 1.15.0 | Now | Recorded players |
| --- | --- | --- | --- |
| Bars that are the same as another | 100 % | 1 to 37 % | 24 % (basses) |
| Different rhythms in 8 bars | 1 | 4 to 8 | 7 to 8 |
| Loudest to softest stroke | 0 to 4 dB | 7 to 15 dB, a driven riff 2 | 7.7 to 13.8 dB |

The hands, against recordings (IDMT-SMT-Guitar 2, Fraunhofer, for measuring only: 164 short pieces on two electric guitars, 400 palm-muted
notes, 216 dead notes and every fret of three more):

| | 1.15.0 | Now | Real |
| --- | --- | --- | --- |
| Palm-muted low string, 30, 60, 100, 200 ms after the top | -9, -13, -25, -46 dB | -4, -7, -8, -13 | -4 to -6, -6 to -9, -7 to -12, -10 to -15 |
| Its overtones 1 to 6, dB a second | 94 to 270 | 25, 65, 140, 250, 380, 480 | 30, 100, 200, 300, 330, 660 |
| How loud against an open note | -3 to -5 dB | 0 | +0.7 on average |
| Dead note, 30 and 60 ms | -23, -35 | -16 to -20, -22 to -37 | -11 to -30, -18 to -39 |
| Damped strokes under the chops of a skank | 14 dB | 8 | 7 to 9 |

The palm lies near the bridge, where overtone n moves n times as far as the first and so loses n squared as fast (`GuitarString::palmLoss`). A plain
string is held two to three times as hard as a wound one. Before, a muted riff was a row of ticks: the low tone was damped with the rest.

Dubstep Guitar Riff is a guitar at its own pitch now; an octave down it had become a bass. New sound (the button) leaves these presets out
when it looks for steps to borrow.
Listening file 2 (`Licks-116.mp3`) went to them at 05:20 UTC.
Checked: engine test 207 passed after two fixes (preset text, one level), Mac window test 0 failed, what isn't a guitar or a bass
identical to 1.15.0 (2,854 lines).

### 3c. Licks for the other 35 presets that play by themselves

Every one of the 48 plays eight bars of its own by its brief in the prompt's appendix; the 13 above and these 35 are `tools/licks_116.txt`. Grooves and
arpeggios stay on one chord (the player's own chords move them), loops, the waltz and rock riffs move by themselves. New in the tab: `p` (a voicing
plucked by the fingers at once), `z` (a pick scrape), `time 3` (eight bars of three, shown as such in the window).

| What | Hypothesis | Change | Before | Now |
| --- | --- | --- | --- | --- |
| Double stops | two strings hit at exactly the same time sound like a keyboard | a pick crosses to the next string in 5 to 12 ms, fingers land 0 to 4 ms apart | 0 ms | as real players |
| Pick Scrape Riser | a riser was a filtered note, heard as a synthesizer | the edge of the pick along the winding: a click for each turn, 85 to 930 a second, no note under it, through a lead amp | centre 360 to 1,200 Hz | 800 to 3,100 Hz, rising |
| Clean electrics | the pickup sat near the bridge: thin, plucked-synth like | pickup nearer the neck (Place .30 to .42) | guitar score up on 10 of 16 | kept |
| A lick in another key | two notes of a chord could need the same string | a moved note takes a string that the rest of the stroke leaves free | 41 clashes in 48 licks and 12 keys | 0 |

On their own lick all 48 are at -16.5 LUFS (damped riffs -17 to -17.5). Bars alike 0 to 58 % (most: Pop Strum Pattern, Island Ukulele, Travis Picking,
which repeat on purpose), 2 to 8 rhythms, 4 to 18 dB between the softest and the loudest stroke (driven riffs 2 to 5).
The listening program is surer of the instrument in 30 of 48 than with 1.15.0; the short chops stay low, but it is just as unsure of recorded
reggae and ska chops (.05 and .01), so chops are judged by their strokes. Open for Part 4: Highlife, Synthwave, New Wave, Progressive, Techno.
Checked: engine test 207 passed, Mac window test 0 failed, the rest identical to 1.15.0 (2,854 lines).

### 3d. Licks for the bass, and how a stopped string ends

21 licks for the Bass Guitar at the end of `tools/licks_116.txt`, two or three a style: soul, funk, disco, afrobeat, walking, boogie, rock, punk, metal,
country, bossa, salsa, dub, one drop, hip-hop, lo-fi, indie, synthwave, a fretless ballad, house, drum and bass. They stay on one chord unless the line
itself moves, so the next key you hold carries the line on there. Loudest to softest stroke 6 to 11 dB.

Two findings from comparing them with recorded lines:

| What | Recorded | Before | Now |
| --- | --- | --- | --- |
| A stopped bass note, 40, 100, 200, 300 ms after it is 15 dB down | -21, -26, -33, -38 dB | -38, -73, -121, silence | -27, -36, -50, -65 |

- A finger stops most of the string, not all of it: `BassString::pluck` leaves its second plane (18 dB down) to fade in half a second, and the bass
  presets' own release (200 ms) no longer cuts that off. Electric guitars were right already (-32, -45, -55, -60 recorded, -32, -40, -46, -56 ours).
  The stop check for basses asks for 40 dB in .3 s now, not .15: no recorded bass did that.
- The listening program takes dead silence for a synthesizer. Every recording has a floor of noise 45 to 60 dB down, a synth has none, and with that floor
  added (-50 dB, only for the test) our lines score .35 to .66 for "Bass guitar", recorded players .32 to .66. `guitars116_hear.py` adds it to everything of ours
  from now on; `before-heard.json` was made again the same way. Short disco and house notes are heard as a synthesizer even when they are cut from recorded
  single notes (.00 to .05; ours .01 to .19), so those are judged by their strokes.

### 3e. A guitarist's hands for the plain phrases

826 chord, lead and arp phrases have only plain notes. On a guitar each of them now goes through `engine/ChopGuitarist.h` (on a synth nothing changes, on a
bass see 3a): chords become grips a hand can take (open strings near the nut, two or three notes for short chops, a power chord behind a driven amp), rolled in
10 to 30 ms, with strokes back up, lighter strokes between long chords and damped ones between short ones; an arpeggio is one grip a bar whose strings ring on;
a melody stays in one place on the neck, with a hammer-on here and there and one vibrato in four bars at most. What is heard again is never played the same:
a stroke doubled, a weak note let go, two quick steps into the next line. No slides, no bends.

| Median over eight bars | 1.15.0 | Now | Real players |
| --- | --- | --- | --- |
| Chords: bars alike, softest to loudest, off the grid | 100 %, 0 to 4 dB, 0 ms | 20 %, 9 dB, 7 ms | 0 to 40 %, 8 to 14 dB, 7 to 20 ms |
| Arps | 100 %, 3 dB, 0 ms | 13 %, 9 dB, 10 ms | |
| Leads | 100 %, 3 dB, 0 ms | 19 %, 7 dB, 7 ms | |
| "Guitar" for the listening program, 30 phrases (with 3f) | .10 | .25 | .01 to .40 |

A test plays all 826 on six guitars, eight bars each (484,000 notes): none off the strings, none twice on one string, no grip over five frets, none late. It found
double strokes 10 ms apart and strokes after the last bar in the first version; both are gone.

### 3f. The strings themselves

Strummed chords were heard as a keyboard, whatever the rhythm. The same rhythm built from recorded single chords and from ours took that apart: recorded Strat
.35, recorded single Strat notes strummed by us .17, ours .04 to .09. Not the rhythm, not the tone, not the open strings: three things in each note.

| What | Recorded | 1.15.0 | Now |
| --- | --- | --- | --- |
| The same overtone one fret higher | 3 to 5 dB apart | 1.6 dB | 3 to 5 dB: the hand picks at a fixed place, the string gets shorter under it |
| The same note again, each overtone for itself | 0.7 dB (first), 3, 4, 5, 6 dB (from the fifth) | 0.5 dB | as recorded (`touch` in `Guitar::strike`), more with Human |
| How fast overtones fade at 0.5, 1, 2, 4 kHz (steel) | 17, 25, 45, 88 dB a second | 22, 22, 24, 35 | 17, 30, 43, 57; wound strings two to five times faster than plain ones |
| The same on three electrics | 14, 25, 40, 40 | 3, 7, 20, 38 | 10, 20, 41, 63 |
| The pick's click, 3 to 5 kHz in the first 10 ms | 21 dB under the note (steel), 43 (nylon), 31 (banjo) | 5, 8, 8 | 21, 32, 11 |
| Unplayed strings of an electric, 0.2 s after the pick | 52 dB down | 40 | 48 |

Set against (measuring only, nothing of it ships): GuitarSet's microphone (2,239 single notes, six players), 45 scales of a classical guitar from the University of
Iowa, single notes of four electrics (IDMT-SMT-Guitar), a guitar banjo (56 notes, CC0). Where no recording is at hand (ukulele, mandolin) the values follow
from the nylon's and the steel's and were chosen by ear of the listening program.

The banjo's missing part was the ring of its head around 650 Hz: with it the same roll scores .14, recorded notes .08, before .01. The ukulele is strummed
where the neck meets the body (a third of the string, not a fifth): heard as a ukulele (.26) instead of a piano. Clean electrics want the middle or neck
pickup: .21 against .10 at the bridge, for their presets in Part 4.

| 48 licks | Before 3f | Now | | Before 3f | Now |
| --- | --- | --- | --- | --- | --- |
| Flamenco Rasgueado | .04 | .29 | Nylon Bossa | .11 | .37 |
| Pop Strum Pattern | .07 | .28 | Bluegrass Banjo ("banjo") | .03 | .15 |
| Travis Picking | .07 | .31 | Island Ukulele ("ukulele") | .00 | .26 |
| Chillout Nylon Arp | .06 | .35 | Mandolin Ostinato ("mandolin") | .34 | .5 |

Every guitar was brought back to its loudness of 1.15.0 (`level` of each kind), so old projects stay balanced. Harder strokes are 9 dB louder and 1 to 2 dB brighter
on the acoustics (a recorded classical guitar 9.5 and 0.3).
All 210 presets with no preset touched yet: 47 pass every measured check (14 after Part 2). Open for Part 4: loudness among neighbours, soft to hard, stops.
Checked: engine test 208 passed, Mac window test 0 failed, what isn't a guitar or a bass identical to 1.15.0 (2,854 lines).

### 3g. The 690 performances that were already written

They keep every written note (a test compares: 109,000 notes on two guitars, none that isn't in the text). `chopPerfHands` in `engine/ChopGuitarist.h` plays them:
the beat over what lies between, a walking bass on two and four, a melody louder as it climbs, the thumb and the top string over the inner ones, no two chords of a
slow song alike; and where a bar comes round again, each four bars: as written, a chug in two or a stroke back up, a weak stroke let go, and at the end a stop, a
ringing chord, a scratch or one stroke more. A solo gets the accents only.

| Median over eight bars, softest to loudest | 1.15.0 | Now |
| --- | --- | --- |
| Rock: bass, chords, leads, arps | 3.5, 4.4, 3.0, 4.0 dB | 7.7, 9.1, 7.7, 7.6 dB |
| Acoustic: bass, chords, leads, arps | 3.2, 9.1, 2.8, 4.8 dB | 6.2, 11.5, 7.5, 6.8 dB |
| Different rhythms in eight bars, chords and basses | 1 to 2 | 4 to 5 |

Three soul basses asked one string for two notes at once: one of them goes to a free string now. Five blues basses had two picks 50 ms apart on a string: the
left hand plays the second.

Solos: Dustbowl Lead is written again (a three-note pick-up that comes back, an answer that ends on the chord, one climb to the top E, the same ending an octave
up; "guitar" .32 to .36 on Overdriven Lead, .19 to .26 on Singing Lead). No solo has more than two bends or vibratos in eight bars (up to six before): 10 bends
and 88 vibratos taken out, ten of the twenty blues leads have no bend at all.

50 performances on fitting presets, "guitar": .20 before and after. The low ones are their presets' doing (Country Twang .02, Bright Steel Strum .03, Punk
Downstrokes .03): Part 4.
Checked: engine test 209 passed (one limit was for the old number of bends), Mac window test 0 failed, the rest identical to 1.15.0.

### Part 4: all 210 presets

First round. All 210 rendered on the same lines (notes, scales, one note 33 times, eleven notes from soft to hard, their own pattern), ten checks each:
`python3 dev/bench/guitars116.py rows|hears|check`. Reasons for each preset's change stand beside it in `tools/presets_116.py`.

| | 1.15.0 | Start of Part 4 | Now |
| --- | --- | --- | --- |
| Presets that pass all ten checks | 0 | 55 | 207 of 210 |

What the round found:

1. **Too loud.** The synth's plucks, keys, pads and leads read -13.8, -13.9, -14.4 and -13.1 LUFS on the same line; the acoustic guitars read -7.5 to -12 and stood at
   the 1.5 ceiling on hard strums. Now -14 (chords and patterns -16.5 to -14, leads -13.3, the small ones -16), peak 1.3 at most.
2. **Mute.** On the solid electrics .31 to .4 already took 5 dB and most of the ring away, and a third of the clean and country presets stood there: "guitar" .28 at
   .30, .14 at .31, .04 at .35. It eases in now (.27, .23) and is unchanged from .58 up. Lo-fi Guitar .08 to .44, Wah .02 to .16, Phaser .07 to .30.
3. **Two equal notes** differed by .24 to .5 dB on leads and by the drift of the overtones alone on the others. A stroke's strength and lean (more treble or less) are
   drawn for each stroke: acoustics 1.0 to 2.1 dB and 1.6 to 4.1 dB of brightness, leads .7 to 1.4 dB, mandolins 2.2 to 3.3 dB.
4. **Drive.** Real driven amps make a soft and a hard stroke almost equally loud (12 dB softer in, .3 dB softer out of a small valve amp; a fuzz even louder; an
   overdrive pedal 9 dB in, 2.7 out), so that check asks only what a real amp does. The crunch presets have less drive: "guitar" .07 to .15 before, .20 to .25 now.
5. **Mandolin.** Two strings of a pair 1.5 to 4 cents and .1 to .3 ms apart, strokes 2.2 to 3.3 dB apart; level .92 for the same loudness as before.
6. Twelve licks written again (more movement, fewer steps): Trance Guitar Arp, Pop Strum Pattern, Indie Arp, Nylon Arp, Highlife Guitar, Palm Mute Eighths, Mandolin
   Ostinato, Progressive Guitar Pluck, Synthwave Guitar Arp, New Wave Pick Arp, Techno Guitar Loop, Afrobeat Guitar.

Left on purpose: Stoner Fuzz (heard as a bass guitar .23, it is a fuzz), Steel Dead Notes (dead strings have no pitch: recorded ones read .02 too).
Recorded muted and dead electric notes read .02 to .19 as a plucked string, single banjo notes .02: the limits follow them.
Also: GitHub's Windows build of 3g failed on a variable named `near` (windows.h has a macro of that name); it is `together` now.
Checked: engine test 209 passed, Mac window test 0 failed, what isn't a guitar or a bass identical to 1.15.0 (2,854 lines).

### Low end (asked for on 2026-12-23, after the bass demo)

"For the basses, much better. Lets make sure we have a low-end/sub enhancer for all bass patches so we can ensure they provide the low end we need."

Measured first (`dev/bench/lowend116.cpp`): each of the 231 presets under Bass on nine keys, its power from 30 to 120 Hz against its own loudness (LUFS). A recorded
electric bass reads -2.4 to -2.7 dB on E1 and G1, a pure sine on a low E +5.

| dB, over the octave from low E | thinnest tenth | middle | fullest tenth | uneven from key to key | Now: thinnest tenth | middle | uneven |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Synth basses (104) | -4.8 | -3.0 | .6 | 1.7 | -1.0 | -.6 | .4 |
| Drum and bass (75) | -5.9 | -2.8 | .9 | 1.6 | -.7 | -.3 | .3 |
| Bass guitars (18) | -4.6 | -3.8 | -1.1 | 4.3 | -1.7 | -1.4 | 3.6 |
| Real instruments (34) | -11.7 | -2.9 | -.4 | 2.4 | -4.3 | -2.1 | 2.3 |

`engine/LowTone.h`: one sine under the note, after every effect and before the volume, to both sides alike. It follows the lowest key held, with the note's pitch,
loudness and envelope (a real instrument's own fading). It measures how much of that tone the sound has already (the middle, turned back by the tone itself, two
poles at .3 of its pitch) and plays the difference to what the knob asks, in the phase the sound has. So it can't cancel, doesn't double, fills the holes of a
beating stack (Warehouse Reese wavered 3 dB, now .4), and a sound with plenty of its own is left alone. Never under a low B (31 Hz): there it plays an octave
higher. At 0 it doesn't run at all; nothing older changes. Two settings at the end of the list: Low End (0 to 100 %) and Low End Note (same note, one or two octaves
down); in the window the knob stands beside Volume on every page. Weight turns it too where there is some; New sound and Turn into Bass use it.

`tools/lowend_116.py` sets each preset: the octave where its own lowest tone is, the level against its loudness (synth +1.5 dB, drum and bass +2.5, bass guitars
-.5, real instruments -3), then the preset goes back to the loudness it had.
Checked: 212 tests, three of them new; what isn't a bass or a guitar identical to 1.15.0 (2,854 lines); 15 of the 18 bass
guitars pass all ten checks. Driven Bass Guitar (.29) and Drop Riff (.25) fell just under the .30 for being heard as a bass guitar, Stoner Fuzz (.23) was under it before.

### The Variance knob (asked for on 2026-12-23, after the licks demo)

"Let's work on adding more human flair as well [...] while keeping the premise of each touch producing sound being a human hand with the variance of a professional
guitarist. Maybe add a knob for performance variance which can be set to affect the links and riff produced."

One setting at the end of the list (Variance, 50 % at first), a knob beside Flair on the Axechops page. 0: the phrase the same every time. The middle: as written the
first time, then a little different each time round, as a session player does. 100: other choices from the first bar, never twice the same.

- **What a guitarist changes** (`engine/ChopTurns.h`, 18 kinds): strikes a long note twice, leaves one out, a grace note, a pair instead of one note, a scratch with the
  damped hand, a chord a sixteenth early, a stop, a walk to the next chord, leans on or lifts a stroke, a thumb note, a rake, a mordent, a slur, a push before the beat,
  a late note, another string of the same grip, a bass note an octave up. Each lick style likes other ones. Every change is checked against the hand: on the strings,
  nothing on a string that still sounds something else, the grip at most one fret wider than written.
- **What the hands do** (timing, loudness, lengths, the pick's place) grows with the knob too.
- Every press of a key is the next take. In a running song the same bar always plays the same, so an export and a playback agree.
- It is the player's own setting, like the mod wheel: presets, New sound and Vary leave it alone, projects save it.

Set against 180 accompaniments by six guitarists (GuitarSet, `dev/bench/again116.py`): when a bar comes back on the same chord, how much of it is played otherwise.

| | strokes at another place | other notes | bars with the same strokes as another |
| --- | --- | --- | --- |
| Rock, six players | 9 % | 27 % | 36 % |
| Singer-songwriter | 7 % | 27 % | 33 % |
| Bossa nova | 13 % | 32 % | 34 % |
| Funk | 23 % | 42 % | 9 % |
| Our chords, knob at 25 | 4 % | 23 % | 63 % |
| Our chords, knob at 50 | 8 % | 30 % | 40 % |
| Our chords, knob at 75 | 11 % | 34 % | 26 % |
| Our chords, knob at 100 | 13 % | 35 % | 21 % |

Found on the way: plain chord phrases on a guitar let 47 notes ring on while the same string was struck again (fixed in `ChopGuitarist.h`).
GitHub's Windows job of the low end had failed on one click of the window test: the new knob had moved the Shape row, the test still clicked its old place. Spots fixed in
`tests/FakeHost.cpp`, and the FL window test (Wine, `dev/buildfl.sh`, `dev/fltest.sh 0`) now runs here before each push.
Checked: engine test 216 passed, the FL window 130, the Mac window 29, what isn't a guitar or a bass identical to 1.15.0 (2,854 lines).

### Metal, punk and the other distorted guitars (asked for on 2026-12-23)

"[...] make sure we include metal, punk, and other distorted ones as well while keeping the premise of each touch producing sound being a human hand with the variance
of a professional guitarist."

27 licks more (`tools/licks_116.txt`, the last part), 96 in all, and a preset for each with its own guitar and amp (`tools/riffs_116.py`): 1,290 presets. Metal: Thrash
Riff, Pedal Tone Riff, Breakdown Riff, Djent Chug, Black Metal Tremolo, Doom Riff, Groove Metal Riff, Nu Metal Riff, Metal Lead Run, Shred Arpeggios. Punk (a style of
its own now): Punk Riff, Hardcore Riff, Pop Punk Riff, Skate Punk Lead, Garage Rock Riff, Post Punk Drive. Rock: Hard Rock, Boogie Rock, Grunge, Stoner, Alternative
Rock, Southern Rock and Fuzz Riff, Glam Rock Stomp, Hard Rock Lead. Blues: Blues Rock Riff, Blues Rock Lead. All original. The preset browser has Rock and Metal as styles;
the older driven guitars, filed under Synthwave and Hardstyle until now, carry them too.

Measured against 48 recorded metal and rock performances (IDMT-SMT-Guitar 4, the guitar's own signal; `dev/bench/chugs116.py`), before the amp:

| | recorded metal | recorded rock | our first drafts | now |
| --- | --- | --- | --- | --- |
| two strokes in a row on one note, level | 2.3 dB | 1.4 dB | 7.9 dB | 4.9 dB |
| brightness | 5.9 dB | 1.9 dB | 6.3 dB | 7.4 dB |
| loudest to softest (10th to 90th stroke) | 13.0 dB | 12.7 dB | 15.3 dB | 14.4 dB |
| the same through our lead amp | 2.3 dB (1.3 to 3.9) | | | 2.3 dB |

1. **Accents three times too strong.** A driven guitar is picked far more evenly than an acoustic one. A lick says now how far its accents go (`accents 45`).
2. **Muted strings cut off.** Palm-muted notes that ended after a sixteenth made riffs sound like a synth: "guitar" .04 (Breakdown) and .05 (Djent). A recorded palm-muted
   low string is 7 dB down after a tenth of a second and 13 after three tenths, and dies under the palm by itself. Left to ring: .11 and .12.
3. The palm itself fits: heavy (.84) falls 3, 7, 11, 14, 19 dB after 50, 100, 150, 200, 300 ms, 59 recorded notes 4, 7, 9, 11, 13 (from 6 to 24 at the tenth). The balance of
   low, middle and high on our strings lies within 1 to 3 dB of the recordings, through the same amp within 2 dB.
4. Open chords with a third turn to mush in a high-gain amp, on record too: hard rock, glam, southern and blues riffs run a clean amp turned up (.6 to .8) instead.
5. Real metal playing through our lead amp is heard as a guitar with .16 on average (.09 to .25). Ours: .12 to .37, .19 on average. All 27 pass the ten checks (limits for a clean amp
   that is turned up and for a high-gain amp's evenness come from these recordings).
6. With the Variance knob up a hand could be in two places: the next chord came early while the bass note of the old one rang on. A stroke on far frets ends now what
   the hand was holding (`chopOneHand`).

### More human flair in the licks (asked for on 2026-12-23)

All 96 licks ranked by how lively they are written (rhythms in eight bars, how alike two bars in a row are, ghost strokes, hammer-ons, off-beats, note lengths, evenness). The 25 stiffest
are written again: Punk, Indie, Rock, Bossa, Synthwave, Boogie, Walking and Country Two-Step Bass, Metal Bass Gallop, Mandolin Ostinato, Banjo Roll, Bluegrass Banjo, Nylon Waltz, Nylon
Bossa, Indie Arp, Steel Shuffle (a real eight-bar blues now), Palm Mute Eighths, Metal Gallop, Boogie Rock Riff, Travis Picking (C, A minor, F, G), Pop Strum Pattern (four chords), Island
Ukulele (four chords), Synthwave Guitar Arp, Steel Arp and Twelve String Arp (chord changes). What went in: walk-ups, pushes over the bar line, ghost notes, hammer-ons, fills in bars four and eight, and
air. Two bars in a row had 8 to 50 % in common, now 2 to 47 %. All their presets pass the ten checks. From one time round to the next, at the middle of the Variance knob: 4 to 8 % other strokes and
9 to 26 % other notes; recorded players (GuitarSet) 7 to 23 and 27 to 44.

Listening file 3 (Distorted-116.mp3) went out at 10:41 UTC: 13 distorted licks, the knob at 0 and at 100, four of the livelier licks, four basses.

### Part 4, the second round: a job for every preset

"What would I use this for?" has an answer of one line for all 237 guitar and bass presets now (`dev/run-116/uses.tsv`). To find the ones without an answer of their own, every preset plays the
same six notes and a chord, and 20 bands of its spectrum in four moments are compared with every other preset on the same guitar (`dev/bench/alike116.cpp`; `TRY=<file>` tries settings on):

| | 1.16 before this round | now |
| --- | --- | --- |
| closest two presets | .30 dB apart (Clean Single Coil, Tube Edge Clean) | 1.34 dB (Drop Riff, Bright Pick Bass) |
| pairs less than 1.3 dB apart | 14 | 0 |
| middle of all 1,717 pairs | 6.12 dB | 6.20 dB |

45 presets were moved, each towards its line (`SECOND` in `tools/presets_116.py`): the neck, both and the bridge pickup among the cleans, an amp at the edge of break-up, a real spring for surf; pedal, small
amp, chiming amp and high gain among the crunches; thumb, pick, tone knob at zero, both pickups with chorus, and no amp at all among the five jazz boxes; a small hall, an echo and a wash among the nylons;
popped octaves, a fuzz with its mids pushed, tape, and a shorter dub among the basses.

**A fault found on the way.** Single notes of the acoustic guitars leaned to the right: a steel guitar's A by 14 dB, by 4 dB on average, and both channels were alike by only .56. The box's eight paths
carried a plus into the left channel and a minus into the right, so what a string's own sound gained on one side it lost on the other. A stereo recording (56 notes of a banjo guitar) moves by .5 dB from
note to note, 2 at most, and its channels are alike by .91. Now: .5 to .8 dB, no lean, .92 to .97. In mono nothing changed (difference 127 dB down). Every project with an acoustic guitar gets it.
Tried and dropped: only cutting the low end of the difference (still a lean of .8 dB), and two other patterns of signs (leans up to 2 dB).

235 of the 237 pass all ten checks. The other two stay as they are on purpose: Stoner Fuzz (the owner likes the sound; a fuzz this thick is heard as a bass guitar with .23, not .30) and Steel Dead Notes
(damped strings only: a listening program hears a keyboard's clack). Solos that play by themselves are levelled with the other playing presets, not with the lead voices.
The hammer-on test listened to the left channel only; it takes both together now (hammer-on x1.2, a new pluck x2.9).

A third look at the whole table (237 presets, ten checks) found nothing new: 235 pass, the same two stay on purpose. One more full table belongs before the release.

## Run B: the acoustic pianos

Prompt: "TapparSAW 1.16 prompt: acoustic pianos" (Claude Doc and project files). Asked for by the owner after testing 1.15.0: a "chorus-like" electric piano sound in the low and middle keys, probably in the
high ones too; very subtle felt noise that differs; hands on the keys as the microphones would catch them; subtle character for each key.

### Step 0: the baseline

One yardstick for our pianos and recorded ones: `dev/bench/pianos116.cpp`. All 88 keys of Concert Grand, Upright Piano and Felt Piano, soft, normal and loud, and the 67 presets at ten keys, as 1.15.0 plays
them: `dev/run-116/pianos-keys-1.15.0.tsv`, `pianos-presets-1.15.0.tsv`. 126 notes of three recorded grands and an upright, measured the same way: `pianos-recorded.tsv`. Six test pieces, written for the
run: `tools/pieces_116.py`, played by `dev/bench/play116.cpp`.

The first yardstick (the prompt's) had a window whose skirts let the next overtone leak in: in the lowest octaves it read wobble where there was none, on recordings too. The new one has skirts 92 dB down, and
each overtone counts as much as it is heard (`swimP`; `swimA` is the plain mean over twelve overtones, as in the prompt). At the very top the note is over before a wobble can be read (key 104: 40 dB down in
half a second): numbers above key 100 say nothing.

### Part 1: the chorus out

| Wobble of the overtones, cents, with the room | recorded pianos | 1.15.0 grand, upright, felt | now | target |
| --- | --- | --- | --- | --- |
| below C3 | .9 to 1.4 | 1.6, 1.3, 1.4 | .44, .31, .37 | 1.0 |
| C3 to B3 | .33 to .60 | 1.2, 1.0, 1.3 | .42, .24, .41 | .6 |
| C4 to C5 | .43 to .70 | 1.8, 2.0, 1.7 | .45, .24, .57 | .7 |
| the 5th overtone's beat, middle C to A4 | about .6 to 1.1 a second | 4.8, 6.3, 1.9 | .65, .85, .55 | about once a second |

(Medians, normal force; soft and loud lie within .1.) Of 3 x 88 keys x 3 forces a few keys between C4 and C5 still lie between .7 and 1.0, on the felt piano most. The recorded pianos themselves miss the
target on every third note. All 67 presets at ten keys: 1.68 cents before, .60 now.

1. **Strings** (`Bridge` in `engine/Piano.h`, a file of its own now, moved first without changing a sample). A key has one string in the deep bass, two from F1 (grand) or G1 (upright), three from F2 or C3.
   Each string has one tuning for all its overtones. They hang on one bridge that gives way a little (Weinreich 1977): solved per overtone as two or three coupled modes (closed form for two, the cubic's
   roots for three; checked against the strings stepped through time, difference under .001). In tune they fade fast together and leave a slow tail; apart they beat, high overtones faster. Every string
   also swings along the bridge, which hardly moves the board: a weak, slow second mode. Until 1.15 every overtone of every string had a tuning drawn by lot.
   Set by the recordings: how deep the overtones' level sways (dry: 2.0, 2.0, 2.5, 3.9 dB from C2 up; recorded 1.7 to 2.6, 1.3 to 3.0, 2.8 to 4.0, 3.1 to 3.9), how fast they fade, how long 20 dB takes
   (3.4, 1.8, .93, .61 s; recorded 2.8 to 3.6, 1.5 to 1.9, .72 to 1.0, .46 to .68). The top keeps 1.15's length, because the owner likes it.
2. **Shimmer** counts in real cents between the strings: .2 pure, 1.2 in the middle (a well-tuned piano), 5 at three quarters, 14 at .95. The bass gets a little more, the top less, as tuners leave them.
3. **Stereo**: a key has one place and the soundboard's pattern is a matter of pitch, the same for every key. Left and right wander apart by .1 to .4 dB dry, before by up to 3.6.
4. **The room** (`engine/Effects.h`): the reverb's echoes stand still under an acoustic piano. Still echoes alone would ring on a few pitches (the fine spectrum of a tail scatters by 7.6 to 9.3 dB, a real
   room's by 5.6, the moving one 6.2), so a piano's room has sixteen echo lines instead of eight: 6.4. Slow motion instead of none was tried and dropped: it rings as much as no motion.
5. **The recorded layer** is off in all 67 presets (`tools/pianos_116.py --layer`); old projects keep theirs. Rooms a little shorter and quieter (`--rooms`), because a felt note that has died away went on in
   the hall alone; presets whose idea is the long hall keep it. Levels as before (`--level`, K-weighted over the same bars, within .2 dB).
6. **Cost**: a stroke 5.5 to 15 microseconds, a held note as before, ten held notes 5.0 to 3.4 % of a core, because the recorded layer is gone.

Undone or left: motion slowed to an eighth (no help); the first yardstick. Not a gain anywhere else: other instruments are the same to the last sample (2,722 of 2,722 lines).

### Part 2: hammer and felt

Measured first (`dev/bench/pianos116.cpp`, columns q62 to q7936: the sound between the overtones by octave in the first 50 ms, r62 to r7936 the 100 ms after). Under a recorded C5 the knock through the
soundboard lies 16 to 26 dB under the note, comes up over .01 to .04 s and takes half a second to fall 60 dB. Ours was 5 to 8 dB under it and gone after .04 s: a thump. Above 2 kHz ours hissed 10 to 20 dB
too much, and in the bass it had 5 dB too little of everything. Recorded overtones need 5 to 15 ms to come within 3 dB of their peak, ours stood at full level at once.

| Sound between the overtones, first 50 ms, dB against the note (Concert Grand, normal force) | recorded pianos | 1.15.0 | now |
| --- | --- | --- | --- |
| A0 to E1 | -12 (one piano) | -19.1 | -18.0 |
| C2 to F2 | -12 to -17 | -18.9 | -17.6 |
| C3 to F3 | -12 to -18 | -18.4 | -16.7 |
| C4 to F4 | -13 to -16 | -14.9 | -12.5 |
| C5 to F5 | -7 to -12 | -12.2 | -12.6 |

The total had been about right by accident: by octave the mean distance to the recorded pianos' own range is 2.0 dB now over soft, normal and loud (`bands.py` in the working notes: ours soft at 62 to 125 Hz
under C5 was 20 dB too strong). The lowest octave stays 6 dB short of the one recording there is: that Steinway rings lengthwise around 1.4 kHz as loud as its note.

1. **The knock**: sixteen broad resonances of the board (54 to 1650 Hz, an upright's a quarter higher), the same for every key; where the blow lands on them rises by an octave every 19 keys. A key has its own mix
   of them, a stroke moves each by up to 3 dB. Two strokes on one key differ by 1.0 to 1.7 dB in it, neighbours by 1.0 to 1.5 overall and 2.0 to 2.8 by octave (part 4 adds to that).
2. **The strings come up**: each overtone starts at .45 of its level and closes in on the whole of it within 1 to 5 ms, slower low down and when struck softly. The note is within 20 dB of its peak after .3 to
   1.9 ms and within 10 dB after 1.6 to 4.5 ms (a recorded Steinway 2.0 to 2.6, other pianos up to 16), so nothing feels later.
3. **The bass rings lengthwise**: three lines around 1.35 kHz at key 22, higher up the keys, gone by F sharp 3, more the harder it is struck. 
4. **Felt**: a short hiss, darker and softer than before; a brush of felt 44 to 50 dB under the note, pitched by key; on the felt piano a pat and a little cloth.
5. **Soft to loud**: `packed` = v^(3 * 2^(1.2 (.5 - Hardness))): a soft hammer stays round for longer, a hard one is bright soon; the same at Hardness .5. The heavy bass hammers never sound quite as dull (soft low
   notes were 200 Hz too dark by their centre).
6. **Left pedal**: a grand's Hardness under .38 takes the hammer off the third string step by step, at .24 it only sings along (Soft Grand).

### Part 3: hands and mechanism, and Mics

Measured first: the key-release and pedal noises that come with a recorded grand. Low wooden thuds: 62 Hz -9 dB, 125 -3, 250 -8, 500 -12, 1k -19, 2k -30, 4k -43 against the whole, 10 dB down after 50 ms, 20 after
140, 30 after 210. The pedal going down is a rumble at 62 Hz that the strings carry on for seconds, coming up a thud around 125 Hz with some felt.

`Mics` (the last setting, "Microphones": Close, Player, Open lid, Across the room; Open lid by default, so older projects open with the quietest hands and low keys on the right as they had). `MicPlace` in
`engine/Piano.h` holds what each place hears, `Piano::thud` strikes the board's resonances again (key bed, key coming up), `Puff` is a breath of noise (felt, skin, cloth), `PianoCase::pedal` the pedal, once
for the whole piano.

| dB under a normal note at C4 | Close | Player | Open lid | Across |
| --- | --- | --- | --- | --- |
| fingertip, normal / loud (none under a third of the force) | -31 / -24 | -37 / -29 | -45 / -38 | -59 / -51 |
| key bed, 10 ms after a soft note, with a normal one | -31 | -37 | -49 | -63 |
| hammer falling back, 50 to 80 ms later | -38 | -50 | -64 | -78 |
| key coming up (recorded close by: -28 to -36) | -31 | -37 | -43 | -51 |
| pedal down / up (recorded: -32 / -38) | -32 / -39 | -38 / -46 | -44 / -51 | -52 / -60 |

The key coming up lies within 3 dB of the recorded ones in every octave, and falls as they do. When the pedal lets a note go only its damper is heard.

**The stereo picture** (`side.py`): recorded pianos lean by 1.6 to 3.3 dB at the ends of the keyboard, single notes by up to 9, single overtones by 6 to 8 either way. Ours leaned by 9.5 at the low end, and since
part 1 some high keys by 17. Now 3 to 6 at the ends, no key over 7.6. Close and Player hear low keys on the left, as the player does (the code had said so since 1.11.2 and done the opposite), Open lid and Across on
the right, as an audience does.

Presets: `tools/pianos_116.py --presets` gives each of the 67 its place, and the Noise knob goes back to about its middle where it had stood in for a place. Ten held notes cost 3.5 % of a core (1.15.0: 5.0).

### Part 4: every key its own character

The yardstick (`measuring/keys.py`, now over all 88 keys): what is left of a key after the trend of its six neighbours. Recorded are the two grands of step 0, ours are the Concert Grand, the Upright Piano and
the Felt Piano, normal force, with their room.

| Between neighbouring keys | recorded grands | 1.15.0 | now | target |
| --- | --- | --- | --- | --- |
| Overtones, dB | 6.1 to 6.8 | 1.8 to 3.6 | 3.1 to 4.2 (above C5 2.4 to 3.2) | 3 to 4 |
| Fades, dB a second | 3.9 to 4.9 | 2.2 to 5.3 | 3.2 to 4.2 | 4 |
| Loudness, both channels, dB | .7 to 3.8 | .5 to 1.7 | .6 to 1.2 | 1 to 1.5 |
| Tuning, cents | 1.2 to 2.6 | .2 to 1.7 | .9 to 1.5 | 1 |
| The key that stands out most over both its neighbours, dB | 9 (a bad take) | 2.6 to 3.9 | 1.5 to 1.7 | under 2 |

1. **`own88`** in `Piano::strike`: drawn from the key's number and the piano's own seed, the same every time in every project. How the hammer is voiced (its corner up or down by a quarter), where it strikes (3 %),
   how the key is tuned (1.7 cents either way) and how much it gives (1.7 dB either way). The strings' own draws stay as part 1 left them.
2. **`boardFine`**: the soundboard's many small resonances as a pattern over pitch, 1.5 dB on the average and up to 3.7, the same for every key of one piano, half as strong above C5. One overtone lands on a peak and
   the same overtone of the next key in a dip; that alone brings the overtones from 2 to 3.5 dB. What the board takes readily is loud and soon gone (recorded: 3 dB louder fades half a dB a second faster).
3. **Fades** spread by an octave either way instead of seven tenths.
4. **The seams.** On the upright and the felt piano the first plain strings (C3, C sharp 3, D3) are stiffer and duller, B 2.5, 2 and 1.5 times, and the last wound pair stands out a little: C3's overtones lie three times as wide
   as B2's, its centre falls from 780 to 590 Hz. On the grand the same place hides within what neighbours differ anyway.
5. **Evened out.** Found on the way: strings that pull on each other made some keys up to 5.9 dB louder than both neighbours (C sharp 6 on the grand), 1.15 had 2 to 4 dB. `heard` works out what each overtone gives over the first
   .4 s with all its ways to swing, `CaseWalls::lift` what the case adds or swallows at that pitch and place (checked against the case itself: within .6 dB), and the key's level makes up for it. What is left is .3 dB from key to key
   dry and .5 with the room, and then `give` comes on top. The seeds (`Kind::keys`) are the best of 60,000 by the measured rest: no key stands out, no drift in tuning or loudness (`seed2.py` in the working notes).
   Side effect, a good one: the Shimmer knob no longer changes the loudness.

Part 1's numbers hold: medians .24 to .51 cents, 7 of 264 strokes between C4 and C5 over .7. Two strokes on one key differ by .3 to .6 dB in their overtones and .1 to .24 in loudness, more the harder. A stroke costs 16 to 20 microseconds, a held note
the same. Every preset is within .06 dB of its loudness in 1.15.0; older projects within 1 dB in the median of each kind (`Kind::give`).

**No finger or key stands out** (`stand.py`, A-weighted, 40 ms, four of the test pieces with the hands and without): from the open lid the loudest hundredth of the time lies 27 to 38 dB under the music, across the room 35 to 42, at the player's 21 to 32, close by
14 to 27. The only moments nearer than 20 dB are dampers and pedal between two soft chords, where the music has just been stopped.

### Part 5: all 67 presets

The bench is `dev/bench/pianos116.py` (the prompt's nine checks, 100 s for all presets, `SHIFT=1` for the same on other keys) and `pianos116_check.py` (the limits, and which presets may do what for their idea).
1.15.0 through the same checks: `dev/run-116/pianos-before.tsv`, now: `pianos-after.tsv`.

What the table found, and what was done:

1. **A bass overtone 11 dB louder or softer from stroke to stroke.** The hammer wandered along the string by up to 2.5 %, which moves the places where a string can't be struck. A recorded Yamaha: .04 to .3 dB, at most 1.3. The hammer
   finds its place now (`kWander` .004), and every overtone differs by a little instead (`kStroke` .8): .2 to .5 dB. The growl between low fifths (-23 to -26 dB on the uprights) went with it: every plain preset is at -43 dB or under.
2. **The pedal worked only when it was down before the key.** A pianist presses it just after the chord. The other strings now take up what the note still sounds (`Piano::freed`: a swell of .15 s, -18 dB after half a second, -10 after 2.5),
   and the dampers land on them when it comes up.
3. **Felt pianos faded as straight as an electric piano**: their few overtones wavered by 1.2 dB, recorded ones by 2.6 to 4.1. A felt piano is an old upright: Shimmer at .53 to .58 gives 3 dB, and the pitch still wobbles by no more than .6 cents.
4. **Loudness spread over 8 dB.** The compressors of the bright grands let the first 15 to 40 ms of every blow through, so they peaked like the others and were 4 to 6 dB softer. Faster ones, and every plain Keys piano lies
   between -18 and -16.3 now; four can't get there because of their peaks (Jungle, Garage, Lo-fi, Toy).
5. **The halls**: what still moved in them moves in an ideal hall of the same length. Nothing to fix.
6. Single presets: Piano Bass had an old sub oscillator an octave under the note, at 18 to 27 Hz; Bright Studio Grand's hammer was so hard that its low keys were an effect to the listening program; Felt Across Room had 12 dB of low
   middle; Dusty Upright's low strings swam by 1.05 cents on one key.

**The eight that play by themselves** repeated one bar of steps. Each has a part of its own now, eight bars for two hands and a foot (`tools/keys_116.txt`, read by `keys_116.py`, put at the end of the licks by `licks_116.py`).
The engine side is `engine/ChopPiano.h`:

- The writing has everything a grid has not: the highest key of a chord sings and comes 4 to 16 ms ahead, inner ones are lighter, a line grows as it climbs, the pedal comes up as the new chord lands and goes down a tenth of a second later.
- The first time round is as written. Then .6 changes a bar at the middle of Variance: a weak note let go, two neighbours in a broken chord swapped, a chord rolled, a grace note, the bass with or without its lower octave.
- It follows the key you hold and its chord, as the guitars' licks do (`ChopFit`). In twelve keys and under three kinds of chord: 85,188 keys struck, none off the keyboard, none twice at once, no stretch over 17 semitones, no wrong third.
- They work on every sound without strings. A piano lists only them on the Axechops page.
- The listening program calls the felt ones "Piano" and "Electric piano" about equally (.27 and .33). The same parts cut from recorded soft notes of a concert grand: .44 and .41, but without the recordings' own hiss
  .32 and .35, and ours without added hiss .07 and .10. The same leaning in both, so nothing to fix.

**A fault in the phrases for guitars and basses, found on the way.** A stroke written on a bar line came 5 to 7 ms early in half of the bars, which is human, but a song changes its chord exactly on that line: the stroke then
sounded in the old key, for as long as it rang. With one chord a bar that was 47 % of the first strokes, and all of them when the hand on the keyboard came 20 or 40 ms late. Two cures: on a bar line and in the middle of a bar no hand is
early any more (`chopOnLine`: the whole stroke moves onto the line), and a chord that changes in the middle of a phrase gets the stroke it only just missed (`Synth::chopTurn`; what both chords have in common goes on sounding, a
pianist lifts the pedal and strikes the bass again). Now none in 188, at 0, 20 and 40 ms. A chord whose keys come 12 ms apart ends up exactly as one pressed at once.

## The end of both runs: their notes, one by one

Both prompts end with the owner's test notes, word for word. Every one of them measured again on the finished version (1.15.0 → now):

| Their note (2026-12-23, 01:24 and 01:28 UTC) | 1.15.0 | 1.16.0 |
| --- | --- | --- |
| Eclipse Bass: "no variance", "tuned to a way too low" (Baritone Guitar, Bright Pick Bass) | held in A its lowest note was 27.5 Hz; one bar, repeated; one pitch | 55 Hz (in E 41.2, the bass's own low string); four different bars of four, five pitches, force .49 to 1.00 |
| "too much reverb/decay": sound left after letting go, s | Disco 1.03, Driven 2.00, Dub 1.34, Fingered 1.08, Flatwound 1.85, Fretless 2.20, Fuzz 1.77, Hip Hop .70, Nylon Low Strings .78, Octave 2.04, Pick 1.09, Stoner Fuzz 1.73, Synthwave 1.03, Bright Pick 1.21, Baritone 1.98 | .09 to .16, every one of them; no bass has a reverb or an echo |
| "best sounding bass guitar so far": Muted Electric Bass, Palm Mute Bass | .01, .00 (cut off as by a gate) | .04, .09 (a palm) |
| "Not enough low end": under 120 Hz against recorded basses | 7 to 12 dB too little | 6 to 8 dB more than a recorded bass, because they asked for it (Low end) |
| "the lower the note, the worse they sound": the fundamental of a low E against its strongest overtone | 12 to 28 dB under it | the strongest tone itself |
| the same: the click over the note | -8 to -23 dB | -23 to -89 dB |
| "Why is Nylon Low Strings playing a slide noise when I'm not sliding?", New Wave Pick Arp: squeaks in the test lines | 10, 16 | 0, 0, and none on any preset |
| "monotonous", "robotic morse-code": bars alike, % | Banjo Roll 100, Bluegrass Banjo 37, Disco Scratch 100, DNB Guitar Stab 100, Chillout Nylon Arp 11, Dub Guitar Skank 100, Dubstep Guitar Riff 100, Fingerpicked Nylon 100, Flamenco Rasgueado 100, Funk Guitar Chops 100, Funk Sixteenths 100, Mandolin Tremolo 100, New Wave Pick Arp 0 | 13, 18, 23, 1, 9, 21, 10, 3, 20, 14, 31, 15, 12 |
| the same: different rhythms in eight bars | 1 | 4 to 8 |
| "more human variance and touches there to dynamics": loudest to softest stroke, dB, same order | 3.0, 3.4, 4.7, 1.9, 3.3, 1.6, .5, 4.2, 4.4, 3.4, 6.3, 1.1, 3.5 | 9.4, 12.0, 12.1, 7.0, 6.9, 9.7, 3.2, 7.5, 13.5, 14.1, 13.7, 10.5, 5.2 |
| the same note twice on a bass: brightness | .0 to .7 dB apart | 2.0 to 3.9 dB |
| "licks should definitely be a part of the palette" | none | 96, and 75 presets open with one of their own |
| "chorus-like sound in the lower and mid register": how far the pitch of one key wobbles, cents, median | grand 1.17 to 1.66, upright .99 to 1.77, felt 1.31 to 2.19 | .38 to .47, .25 to .32, .36 to .63 |
| "very subtle felt noise difference, hands striking keys based on ... the mic setup" | no fingers, keys or pedal; the key coming up 25 to 35 dB too quiet | from close by 14 to 27 dB under the music, from the open lid 27 to 38, across the room 35 to 42; none at Noise 0 |
| "subtle changes to the character of each key" | neighbours two to four times too alike | as far apart as on recorded pianos, and a scale stays even |

A bass voice's cost (the prompt's limit is a guitar voice of 1.15.0): kept, see Part 2.

### The first stroke of a phrase that starts over

Found while listening to the reel's numbers: with a song running, a phrase that started over sometimes had no first note, on any sound, since 1.9. The host's clock falls between two samples, so the round that began at beat 16.0000
was asked for at 15.9998 or at 16.0003, and the engine took the first stroke for one that had gone by. In 1.15.0, 40 phrases of 194 lost or doubled strokes on one of three clocks; Tech Roller had its first note 46 times in 80 rounds and not
34 times. Now a round that has begun goes on when the clock is a hair behind (`Synth::chopDue`), and `phraseStrokes()` in the test counts every stroke of every round: 0 of 194 lose or double one. It reaches every sound, also in
older projects: a phrase there now starts each round with its first note.

### A piano's voice is free when its string is still

GitHub's reel job died of a segmentation fault (run 51362719914): "loud chords" needs more than the synth's 48 voices, `noteOn` said so with -1, and the reel's own player then let go of voice -1. The plug-ins make room first
(`kill(oldest())`), so nothing but the player was wrong. It plays as they do now, and so does `play116.cpp`. The whole reel ran under `-fsanitize=address,undefined`: 36 sounds, nothing found.

It showed something else: **a piano note that has been let go kept its voice for 2.6 s (median) after it had fallen silent**, because the voice waited for the preset's release envelope (1.6 s) and the instrument was still long before. 1.15.0
does the same. `Voice::hushed()` frees the voice of an acoustic piano when a whole block of it is under 1e-6 and nothing else plays in it.

| | before | now |
| --- | --- | --- |
| a piano voice kept after silence, median | 2.60 s | .03 s |
| "loud chords" (230 notes): notes that push out another, on most of the 67 presets | 128 | 0 |
| Concert Grand, time to play the six pieces: loud chords, repeated notes, nocturne, chorale, low fifths, short notes | 1.80, .51, 1.63, .77, .62, .23 s | 1.06, .23, 1.15, .56, .50, .16 s |

The sound is the same (-122 to -149 dB of difference), all 67 presets still pass the nine checks, and nothing that isn't an acoustic piano changed by a sample. Guitars, electric pianos and the rest keep theirs .5 to 1 s; they were left alone.
The earlier demo "Hands and felt" was made with the old player, so its loud chords may lack notes.

### A tap inside one audio block

With a large audio buffer a quick tap can go down and up inside one block, and the synth hears "note on" and "note off" with nothing rendered in between. The loudness envelope then began its release at zero. How loud such a tap was (peak in dB, key C5,
`Concert Grand`, `Nylon Guitar`, `Fingered Electric Bass`):

| Key up after | 1.15.0 | 1.16 so far | 1.16 now |
|---|---|---|---|
| 0 samples | -22, silent, silent | silent, silent, silent | -16, -18, -10 |
| 20 ms | -9, -10, -10 | -16, -18, -10 | -16, -18, -10 |

`Synth::earlyOff`: on acoustic pianos, guitars and basses a key that comes up within a thousandth of a second counts as the shortest tap a finger makes, 20 ms. Every preset and phrase renders the same as before, sample by sample (3,091 lines compared), because no note is that short
otherwise. The other sounds stay silent on such a tap, as in every version so far: 1.16 promised not to touch them. Two tests: the tap sounds and no voice hangs, and a tap that is cut off doesn't end the note after it.

### Play and a lick's own key

A click on a lick plays it in the key it was written in (the picture and the saved file too), but the Play button took A, as for the phrases. Play does what the click does now; a test holds it.

### The last look at the tables

Guitars and basses: 237 presets, 235 pass all ten checks (`after.tsv`, `after-heard.json`, both versions side by side with a line on each preset's job in `guitars-before-after.md`). Pianos: 67 of 67 pass all nine, after the voice change too
(`pianos-after.tsv`; the change moved six numbers by .004 dB at most), 88 keys of the three pianos before and after in `pianos-keys-1.15.0.tsv` and `pianos-keys-1.16.0.tsv`.

## After the listening files: the evening of 23 December

The owner's notes, in their words, and how each was read:

- 16:10 UTC on file 3: "at 6:10 the bass line needs more variance and maybe all notes just a smidge more sustain or decay to make it more human like". At 6:10 played Tech Roller, a synth bass with steps, so the first answer (4ccd957, file 6) gave
  all 459 bass phrases a player on synth basses too. That was the wrong reading:
- 16:56: "The bass notes were for bass guitars specifically, although synths are good to humanize a bit as well, they need less of this and some synth bass line should and can be robotic in nature."
- 16:58: "So sequences designed for bass guitars and other guitars/pianos should take the human effect into use much more dramatically, and many synth lines, especially for more straightforward genres like trance, can ignore humanization."
- 17:21: "Why does the Pizzicato Strings section in the demo reel have a distorted sound?"
- 17:59 on file 7, the stronger hands: "marked improvement on the guitars and pianos, they sound great".
- 18:08 on the release's reel: "The bass at 1:10 is too monotonous, doesn't sound worthy of the reel, but it can be useful for backing. If we feature stuff like this, let's do a dry run, then accompaniment." and "Other than that, the reel is good to go".

### A player's own time (`engine/ChopTime.h`)

Until now each stroke lay 3 to 7 ms from its place, each for itself. Six recorded guitarists are 17 to 30 ms from it, a bass player 18, and 10 to 16 of those ms come slowly, from bar to bar: a player carries the beat. So the finished pass is bent as a
whole: a slow walk from half bar to half bar, a small stray per stroke, a little behind the beat by style, four bars that swell and sink, and louder and softer strokes further apart (on driven guitars less: recorded players keep those within 2 dB). What
sounds at one stroke moves as one, no stroke overtakes another, the first one is where the key was pressed. Measured by the test over every phrase, lick and part ("a player's own time"), at Variance 50 % and 100 %, and the loudness in the sound itself:

| | ms from its place, 50 % / 100 % | loudest to softest, dB, before | now |
|---|---|---|---|
| Bass licks | 12 / 19 | 11.0 | 11.6 |
| Bass phrases | 10 / 17 | 9.7 | 10.4 |
| Guitar licks | 12 / 19 | 8.4 | 9.6 |
| Guitar performances | 10 / 16 | 9.1 | 10.3 |
| Plain phrases on guitars | 11 / 18 | 6.9 | 8.1 |
| Piano parts | 15 / 21 | 8.4 | 10.2 |
| Plain phrases on pianos | 11 / 17 | 5.8 | 8.8 |
| Recorded players | 17 to 30 | | 7.7 to 13.8 |

The "smidge more sustain": a bass note sounds for 88 % of the way to the next one, it was 76 %. Recorded basses: about 90 %.

### A pianist for every phrase on a piano (`chopPianoPart`)

A plain phrase on an acoustic or electric piano was played key by key, exactly as written. Now the left hand takes the bass and what the right can't span, the top note of a chord sings, no chord goes down as one block, and where chords are meant to ring the
pedal carries them. All 1,800 phrases, 129,564 keys: none off the keyboard, none struck twice at once, no stretch too wide, 4,807 changes of the pedal. One fault found on the way: a part that opens under the pedal was silent for half a beat after the key
(`chopFirst` counted the pedal as the first note).

### Synth lines

`chopKeysVary`: a machine's music (all of Trance, Tech, Progressive, Melodic and Bass house, Trap, Drill, Phonk, Melodic trap, Synthwave, Techno, Drum & Bass: 161 bass phrases) plays exactly as written up to the middle of Variance and loosens only above
it. The other 298 are grooves and get half of what a bass guitar gets; their notes are 8 % longer in the middle. Chords, leads and arps on synth sounds have no player.

`ChopSettings::player` marks a project of 1.16 or a phrase picked in it. Without it (older projects) a phrase on a synth or a piano plays as it did, until Variance moves.

### Pizzicato Strings

A chord went 6 dB over full scale into the output stage, and the reel's mastering bent the peaks again. `Pizzicato Strings` and `Solo Pizz` are 4 dB softer. The same chord at velocity .8 takes 69 presets (without basses and leads) more than 3 dB over, most
of them for 1 to 3 ms: Dub Chord 9.1, Koto Wire 7.2, Metal Pluck 6.9, Wide Reed 6.7, Sky Pluck 6.0. Left as they are in 1.16; a list for the next round.

### The keyboard under the window, in FL Studio

It never lit there. FL counts `InitLevels.Pitch` from C0 (key = value / 100) and `FinalLevels.Pitch` from C5; the window read the first as if it counted from C5. Found by the NiilBongo thread, fixed in `fl/`. The sound was always right.

### The release's reel

"For the site demo reel, let's make it synth heavy and only include a "best of" of the guitars and pianos." `tools/site_116.txt` and `.py`: 39 sounds in 5:33, 31 synths, five guitars and basses, three pianos, no peak clipped (at most 3 dB of limiting).
The reel of only new sounds is still there: `bash dev/reel.sh <folder> reel_116`.

At 1:10 Tech Roller played Eclipse Bass: one note for four bars. A sound that is made for backing now gets what the owner asked for, "a dry run, then accompaniment": two bars alone on Aurora Bass, which moves through four chords, then Trance Pluck
plays the chords, then Classic Trance the lead, and its cutoff opens over the eight bars. In `tools/reel_116.cpp` a part of a band can join at a later bar and open its filter: `preset, what it plays, dB, bar it joins, opens`. -17.8 LUFS alone, -16.0 with
the chords, -15.3 with all three.

### The whole table once more

The ten checks on the day's code: 229 of 237 passed instead of 235. In six licks (Funk Sixteenths, House Guitar Chop, Jungle Guitar Chop, Mandolin Offbeat Chop, Steel Shuffle, Techno Guitar Loop) the loudest and the softest stroke lay 16.3 to 19.0 dB
apart, more than the 16 dB of recorded players: the player's louder and softer strokes had pushed the dead ones down too, and a dead stroke is soft by nature. They stay as written now, and a stroke that is soft already gets only a little softer. Techno
Guitar Loop had its dead strokes written soft on top of that, they are at normal strength. Now 14.0 to 15.7 dB.

On the finished code 234 of 237 pass all ten (`dev/run-116/after.tsv`, `after-heard.json`, `guitars-before-after.*`). Stoner Fuzz and Steel Dead Notes miss "heard as itself" as before, and One Drop Skank now does by a hair: the listening model gives it
.029 where .030 is asked, and thinks of a piano with .13, which is no opinion either. Short choked chords are hard for it. A small thing for the next round.

### What didn't change

`same116.cpp` against 1.15.0: of the 987 presets that are neither guitars nor acoustic pianos, 778 are the same to the last sample. The other 209 are the 207 synth basses with the Low end the owner asked for, `Pizzicato Strings` and `Solo Pizz`.
Phrases on a synth sound in an older project differ only where the first note was lost.
