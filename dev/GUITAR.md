# The guitars: how they are built (1.12)

**A diary of 1.12 to 1.16: the latest "as built" section wins.** The table and the stage plan below are the plan of 1.12. Replaced since: the amp is built (four Distort types and `cabinet()` in `engine/Effects.h`, 1.13); squeaks come only on a slide or a real jump, a buzz only on the hardest low notes (1.16); basses have a model of their own (`engine/GuitarBass.h`, 1.16); levels of acoustic chord presets come from `dev/bench/gpeaks.cpp`. The electric sitar of 1.25 is in `dev/LEDGER-125.md`. What must hold: `dev/playbooks/instruments.md`.

The owner's brief (2026-12-21): a guitar is a system, not a sound. Excitation, string, body, air and the human hand for an acoustic;
string, pickup, cable, amp and cabinet for an electric; a gesture engine on top. No samples, no generic reverb standing in for a
body, human noises left in. Inside TapparSAW that means: six knobs on the main view, the sounds in the Guitars subcategory, the
synth's own filter, effects and sequencer around the instrument, and no brand names. This note says where each part lives, what
is built and what each stage adds. The code is in `engine/Guitar*.h`, the measurements in `dev/bench/guitar_*.py`.

## The parts

| Part | Where | What it does |
| --- | --- | --- |
| Excitation (the hand) | `GuitarString.h`, `Pluck` | Position (over the neck to the bridge) sets the comb of the pluck point, `sin(n pi place) / n`. Pick runs from a thumb (wide, bassy, pushed towards the neck) through a finger and a nail to a hard pick: a low-pass whose corner rises with the pick and with velocity, rounder for soft things. Velocity sets loudness, brightness, scrape and the odds of a buzz. |
| The human hand's noises | `GuitarHuman.h`, `Humanizer` | On the Human knob (0 a robot, 1 a cottage): the pick's scrape 5 to 15 ms before the string sounds (the string waits for it), a fret squeak on slides and when the hand jumps frets on a wound string, a fret buzz on soft low notes (5 to 10 % of them), a thump on the top when a note is hit very hard, 3 to 8 ms of timing slop per string in a strum, and a pitch wobble of up to 3 cents while the note rings. Also the fingers coming off the strings. |
| String | `GuitarString.h` | Modal, which is the waveguide's linear case written as its partials: the string a guitarist would use for the note (lowest fret, higher strings kept for a chord's higher notes), its gauge's stiffness stretching the partials (`r_n = n sqrt(1 + B n^2)`, B doubling every six frets), each partial fading at its own rate (faster up high and above `fd`, a wound string's fundamental faster through the body), in two swings a fraction of a hertz apart (the string's two planes of motion: the slow swell of a held note). Courses for the twelve-string and the mandolin. Why not a delay-line Karplus-Strong: the partials give exact inharmonicity and per-partial damping with no fractional-delay tuning, and 16 notes cost about 2 % of a core. |
| Body (acoustic) | `GuitarBody.h` | Stage 1: the body as a filter on the partials (its resonances per guitar: the air in the box near 100 Hz, the top near 200 and the wood up to 3.5 kHz, lifted or flattened by the Body knob), a low cut where the box stops radiating, the top radiating better the higher the partial, and a knock. Stage 2: the chamber itself, run once per synth after the voices like the piano's case: the Helmholtz air resonance, the top plate's modes, and the box's short dense reverb (delays of 1.5 to 4.5 ms, 60 to 200 ms long), sized per guitar from the parlour to the dreadnought; and the six open strings ringing along with what is played (sympathetic resonance). |
| Pickup (electric) | `GuitarPickup.h` | A comb from where the pickup sits under the string (it moves with the fret), the coil's resonance and roll-off (single coil high and sharp, humbucker lower and wider, the jazz box's wood under it), and the tone pot. Hum is left out on purpose. |
| Cable, amp, cabinet | the FX chain | Stage 3: a Guitar Amp distortion type (preamp, an interactive bass-mid-treble tone stack on Tone, power-amp sag on hard attacks), cabinets as equalizer settings with the low-pass as the speaker's top (1x12 combo, 2x12, 4x12, a small practice amp), and the chain's other effects as pedals before it (drag the tiles to order them). Until then the driven presets use the existing distortions as the amp and the EQ as the cabinet. |
| Gesture | `Voice.h`, `Synth.h` | Single notes: in Legato voice mode a note played over another hammers on or slides (Glide) without a new pluck, and a pull-off is the same the other way. Strums (`Synth::strumAssign`): notes arriving within 45 ms are a chord; each goes to its own string, lowest first, 5 to 15 ms apart on Strum plus the human slop, down strokes, and up strokes in turn for quick chords, a little softer and brighter. Stage 3: a pick sweep across the strings, the velocity curve of a stroke, a fingerpicking mode (thumb and fingers alternating through the chord), and a choke (CC 64 up with Mute at the top, or a key switch). |

## Knobs

Pick, Position (acoustics) or Pickup (electrics), Mute (ringing, natural, palm, dead), Body (acoustics) or Tone (electrics), Human,
Strum. Everything else a guitar needs is the synth around it: the filter and its envelope, the amp envelope, the effects, the
sequencer for patterns. All of them automate and smooth like every TapparSAW parameter.

## Stages

1. The string, the pluck and the humanizer. Judged on a single plucked note: the pick and the finger must be felt. Demo: one note
   per guitar, thumb, finger and pick, soft and hard, with the human noises on and off.
2. The body chamber and the sympathetic strings. Judged on single notes and slow chords: the box must be heard, with no reverb
   effect in the preset.
3. The gesture engine and the amp: strums with their sweep, fingerpicking, choke; the amp and the cabinets. Judged on the
   200 presets, rewritten where the new parts change them, and the eight sounds of the brief: Cottage Acoustic, Nashville
   Fingerpick, Clean Single Coil, British Crunch, Doom Humbucker, Lo-fi Bedroom, Flamenco, Ambient Shimmer.

## Stage 1 as built (2026-12-21)

`Guitar.h` is the facade over `GuitarString.h` (kinds, `GuitarPluck`, `GuitarString`), `GuitarBody.h`, `GuitarPickup.h` and
`GuitarHuman.h` (`Humanizer`). What changed against the first 1.12 engine: the Noise knob became Human (the preset scripts
map the old name); the string waits for the pick's scrape (5 to 15 ms at Human 1, less for a hard stroke); the fret hand is one
per synth (`FretHand` in `Models.h`, reached through `ModelIn::hand`), so a note that comes along the same wound string within
0.6 s of the last one squeaks whichever voice plays it, and a slide squeaks as long as the pitch moves (`Humanizer::block`); the
old engine squeaked on a third of all fretted bass notes, which was the "slide screech"; a hammer-on's tap fires only on a jump
within one step, not during a glide; the slow swing is 0.7 of what was fitted and its beat 0.06 to 0.2 Hz (was up to 0.4: the
ensemble feel); the partials' random fade spread is 2^(+-0.25) (was 0.4); the acoustic low fundamental's faster fade is 0.7 at
C3 (was 0.6); nylon and ukulele fades halve every 33 semitones (was 40); the thumb zone of Pick (below .25) plucks wider and
nearer the neck through a 1.2 to 3.4 kHz pad; a note hit above velocity .86 thumps the top (`Humanizer::thump`); strums get 3 to
8 ms of slop per string times Human (`Synth::strumAssign`). Measured (`/tmp/hchk.cpp`, a steel A2 at velocity .6): Human 1
delays the string 15 ms for a thumb and 9 ms for a pick, the pick's scrape sits 6 dB under the note in its first 10 ms (a thumb's
pad 22 dB under), a three-fret jump on the low E within a moment adds a 1.5 to 3 kHz squeak 12 dB under the note for 70 ms;
Human 0 has none of these. Reference scores after the change (lower is closer): nylon 19.6, steel 15.9, jazz 16.8, single coil
20.7, banjo 20.5. The engine test measures a guitar's ring time 30 dB down (a guitar note loses the pick's brightness 20 dB within
a moment and then rings on); Muted Ukulele's trim went down 1.4 dB (a peak). Demo `TapparSAW 1.12 - Guitars Stage 1, single
notes.mp3` (`/tmp/gdemo/stage1.py`): each guitar with a thumb, a finger and a pick, soft then hard; Human off then full; slides,
hammer-ons and pull-offs. Nobody here can listen: the owner judges.

## Stage 2 as built (2026-12-21, after the owner heard Stage 1 and the Axechops reel)

The owner on Stage 1: picks hiss where real picks click, a pick and fingers differ "but it is never a hiss"; the slide too hissy;
guitars and pianos should get reverb models for the body and the case. On the Axechops reel: "downright terrible", the chords
"did not sound strummed at all, rather just synths played from the pianoroll". Then their guitar performances brief (in the project
files, `tapparsaw-1.12/Guitar performances prompt.md`): a guitar is not a piano (six strings, one hand position, open strings ring,
a third of a strum pattern is muted hits), the fretting and the picking hand are generated apart, every strum event has a
direction, a velocity (down 85 to 110, up 65 to 85, never the same twice), a stagger of 15 to 35 ms slow or 5 to 12 ms punk, the
strings it hits, a palm-mute amount, accents, push or pull against the beat, and a real voicing; fingerpicking by finger; solos
as phrases with bends that land on chord tones and vibrato on held notes.

What Stage 2 built, in the engine:
- `GuitarHuman.h`: the pick's scrape is gone. A pick clicks as it lets the string go (two short rings of the pick itself, 2.5 to
  5.5 kHz by pick hardness and stroke, a millisecond long, peaking 1 to 4 dB under the note's own peak), and touches the string
  first when Human is up (a smaller click 2 to 5 ms before). A finger's pad or a thumb taps dully (350 to 1,000 Hz, 3 ms, 15 dB
  under) after a soft rub of 6 to 12 ms. The fret squeak and the slide are stick-slip whistles now, not noise bands: a sine with
  two overtones and a little jitter, the squeak sweeping 1.5 to 3 kHz over 60 ms, the slide's pitch rising with the speed of the
  hand (1.1 kHz on a wound string, 1.8 on a plain one, up to 1.7 times that) with a narrow noise band at a quarter. Measured at
  Human 1: the slide whistle sits 24 dB under a full-level note while the hand moves.
- `Synth::strumAssign`, the chord voicer and the stroke: with Strum up and two or more notes in a chord, the notes go on their
  strings as before and the guitar's other strings are voiced from the chord's pitch classes in the same hand position (an open
  string where the hand sits below the fifth fret, else within three frets; the lowest string played carries the root, an open
  one if it can; no string doubles a note already there; the strings below the bass stay silent). Three keys C E G become x35553,
  E B E 022x00, A C E x02210, as on a guitar. The voiced strings play in twelve voices of their own after the Axechops voices
  (`kGhosts`, `Ghost`), owned by the chord's lowest note: they follow its bend and loudness (`ghostFollow`, each block) and end
  when it ends or is taken over. The hand then sweeps: a down stroke low to high, each string a little harder up the sweep; when
  chords come within 0.8 s, up and down in turn, an up stroke at 0.78 of the velocity, brighter, and leaving the lowest one or two
  voiced strings alone (never a played note). The sweep over six strings is 8 ms + 70 ms x Strum^1.5, quicker the harder the chord
  is hit (x 1.3 - 0.6 x velocity): 20 ms at Strum .35, 29 at .5, 69 at 1; Human adds 3 to 8 ms of slop per string and keeps any two
  strokes apart in time and velocity. Axechops chords go through the same path (`chopPlay` arms the strum). At Strum 0 nothing
  of this happens: the keys play as they come.
- `GuitarBody.h`, `GuitarChamber`: the box, once per synth after the voices, like `PianoCase`. Eight short delay paths (1.1 to
  5.4 ms in a dreadnought, scaled by the body: parlour 0.8, ukulele 0.5, mandolin 0.55, banjo 0.6) in a Householder feedback,
  each path dulled above the body's corner (nylon 3 kHz, steel 3.5, parlour 4, jazz box 2.5, banjo 7), ringing 0.25 s in the
  nylon, 0.22 in the steel, 0.07 in the banjo's pot, with a lift below 400 Hz for the bigger boxes; wet 0.3 + 1.4 x Body, scaled
  per kind (the jazz box fixed at half, since its knob is Tone). Solid-body electrics get none. The per-voice body shaping and
  knock stay as fitted; the chamber only adds the air in the box. Reference scores after Stage 2: nylon 20.3, steel 16.7, jazz
  16.5, single coil 20.8, banjo 18.2 (the recordings include their bodies; the score weighs steady partials most).

Demo `TapparSAW 1.12 - Guitars Stage 2, plucks and strums.mp3` (`/tmp/gdemo/stage2.py`): single notes with a pick, a finger, a
thumb; C G Am F from three keys each on six guitars, strummed slow then quick, then eighths down and up; the same keys at Strum 0
for comparison; power chords open then palm muted; slides and hammer-ons.

## Stage 3 as built (2026-12-21): the phrases as guitar performances

The owner's brief ("Guitar performances prompt.md" in the project files: a guitar is not a piano; fretting and picking hands
written apart; every strum with a direction, a stagger, its strings, a palm and a push; real voicings; fingerpicking by
finger; solos with bends and vibrato) is built as a second form next to each phrase's notes. The notes stay for the pianos and
the synths; a guitar preset plays the performance.

- `ChopInfo::play` (`engine/ChopLibrary.h`, written by `tools/chops_112.py` with `tools/perf_112.py`): the voicings (six frets
  each, 0 for a string not played), then events of nine characters: start, length, the voicing or the fret, the strings as six
  bits, velocity, kind + palm, push + stagger. Kinds: pick, strum down, strum up, muted hit, hammer-on or pull-off, slide,
  harmonic, bend (its bits: quarter, half, whole tone, up and back; fast or slow). 690 phrases carry one: the 600 of Rock and
  Acoustic, and Electronic's Pop and Ambient. Everything is written in A; `buildChopPass` puts a capo on for the key, as low on
  the neck as the phrase allows (a metal riff on the open E string stays on the open E string in E).
- `decodePlay` (`engine/Chops.h`) turns a strum into one note per string with `str`, `how` and `push`; `buildChopPass` with
  `guitar` set keeps the hands (Flair's Fills and Variations stay out, Hits and Pauses apply), trims a note where the next on its
  string begins, and moves each stroke by its push plus 4 ms of slop, never twice the same.
- `Synth::chopPerform`: the string and the fret as written (on a ukulele, mandolin or banjo the pitch goes on the string the
  instrument would choose); a strum's strings one after the other, down from the low string, up from the high one, by the
  stagger class (the Strum knob's own sweep, or 7, 20 or 70 ms scaled by 0.5 + Strum) with Human slop; the palm on the string
  (light, firm, heavy; a muted hit is dead) over the Mute knob; a hammer-on or slide takes over the voice that rings on the string
  (the written note before it reaches a tick into it), a slide with its own glide time; a harmonic rings five partials, pure; a
  bend and a held lead note's vibrato (4.5 to 6 Hz, up from the note, after 200 to 400 ms) move through `chopExpress` every block;
  the pick landing on a string that still rings chokes it.
- `tools/perf_112.py`: voicings by search (open position when the chord has one, else a barre at the root; shells for jazz,
  triads on the top three for soul and house, power chords), and per style: metal chugs, gallops and half time; hard rock
  accents on 1, the and of 2 and 4; punk downstrokes; country boom-chick and D DU UDU; jazz four to the bar with pushes; soul
  and pop sixteenths with ghost mutes; blues shuffle comps and boogie basses; house offbeat skanks and octave basses; ambient
  whole-note strums at 70 ms. Basses with slides into the next root, walk-ups, walking lines. Leads in one box of the genre's
  scale (minor pentatonic with the flat fifth for blues and rock, major pentatonic with chromatic steps for country, the mode
  for metal and jazz), phrases of one or two bars with a breath, chord tones on the strong beats, hammer-ons and pull-offs
  between close notes, slides over bigger moves, bends from a note under landing on chord tones, dynamics that build, a held
  root to end. Picking: Travis with pinches, p-i-m-a, rolls, alternate picking across a power chord.
- Tests: every performance decodes with its kinds counted, Granite Chords in E sounds on the three low strings; the ghost
  voicing test moved to a phrase written as notes (Celestia Chords).
- Reel `TapparSAW 1.12 - Guitar performances, each role alone then together.mp3` (`tools/perfdemo_112.cpp`): per style, chords,
  picking and lead alone on guitar presets, then the four together; 7:39 with timings.

Slides after the owner heard the reel (13:47 UTC: "Note sliding does not sound like someone is playing with their finger"): a
guitar's glide, whether from the Glide knob in Legato or a performance's slide, now moves at one speed (linear, not the synth's
exponential portamento) and the note steps fret by fret (`Voice::glideHeard`, rounded to the semitone), each step bumping in
the Humanizer and the whistle following the finger's speed (`ModelIn::slideRate`), not the steps. Demo `TapparSAW 1.12 -
Guitars, slides fret by fret.mp3`.

## Round 2 as built (2026-12-21, after the owner heard the performances reel)

The owner's verdict (13:47 and 14:01 UTC): slides did not sound like a finger and were not the norm anyway (active slides are an
electric guitar thing, country mostly); the bass part played with chords sounded horrible; strums too abrupt in both the
attack and the release, the attack should rise on a curve like ease-out quint, a bit more dramatic. The brief that came of it
is `tapparsaw-1.12/Guitar performances prompt 2.md` in the project files; they said "Run it!" at 14:19 UTC.

- **Every stroke has a shape** (`Guitar.h`): after the pick's pre-delay the string comes up over a rise on an ease-out-quint
  curve (`riseT`, `riseStep`; `x *= 1 - (1 - t)^5`): a pick 10 to 20 ms, a finger 20 to 37 ms, a muted stroke 5 to 10 ms,
  softer strokes and the two bass strings slower, electrics a little faster. Measured from the first sound to 90 % of the peak:
  steel hard pick 5 ms, soft pick 11, finger 11, palm 2 to 6; single coil pick 2 to 3, finger 5. The release is the string's
  own: a guitar's amp release is never under 300 ms (`Synth.h`, `patch.ar`), a key let go reaches -40 dB in 51 ms through
  the string's damping, and a choke (the pick landing on a ringing string) fades over 45 ms (was 12), measured 69 ms to -40 dB.
  The strum's stagger follows the same curve in both `strumAssign` and `chopPerform`: the first gaps are the widest, the hand
  gets faster across the strings. Demo `TapparSAW 1.12 - Guitars round 2, strokes with a shape.mp3`.
- **Slides are rare** (`perf_112.py`): none in any rhythm part, none in metal and punk riffs and basses, one a phrase in jazz,
  pop, ambient and house leads, two in blues, soul, country and hard rock leads, always into a note held a beat or more from a
  fret or two under; a bass slides into one chord change in four. Hammer-ons and pull-offs do the rest (563 in the 170 leads,
  34 phrases hold a slide in all). The slide itself is the fret-by-fret finger of the section above.
- **Bass and chords as two players**: the bass sits on the grid (push 0), one note at a time on roots, fifths and walk-ups,
  fills only at the end of a phrase; the chord guitar in country, blues and pop plays the top four strings (the top three in
  soul and house), no boom-chick in the Chords role, power chords only in metal, punk and hard rock. The alternating bass
  (boom-chick, Travis) stays in the Arp role, for a guitar playing alone, with the real fifth under the root (`alt_bass`).
  In the duet demo the bass sits 4 dB under the chords.
- **Patterns repeat, leads breathe**: a rhythm part draws the same pattern every bar from one seed, with one change in the last bar of the phrase (`rb`), so 71 % of
  the bars in the longer Chords phrases repeat the bar before, the change coming with the chord or at the end of the phrase;
  a lead takes a beat (or half of one) before every phrase after the first and drops 30 % of its inner notes, which leaves
  non-riff leads sounding 78 to 84 % of the time with held notes counted as sound (riffs stay continuous on purpose).
- Demo `TapparSAW 1.12 - Guitars round 2, slides and the bass-and-chords duet.mp3`: an acoustic jazz lead with no slide, a
  country lead with one into a held note, a hard rock bass with one change in four, and the country and soul duets, each
  player alone then together.

## Round 3 as built (2026-12-21): every note has its own length

The owner on the round-2 reel (15:26 UTC): the picking guitars still sound like a synth playing a MIDI file; the strums are
mostly fine; what is missing is variance in the release and in the sustain of the notes. The owner's third brief,
`tapparsaw-1.12/Guitar performances prompt 3.md` in the project files (section 2 researched: finger coupling, player
signatures, the pluck's phases, measured chord spreads, the fretting hand), approved 15:36 UTC.

- **A plucked string rings until something stops it** (`Chops.h`, `buildChopPass`, the perf block; the cause lands in
  `ChopNote::endBy`). The generator now writes a picked note as long as its string is free (`R(at, 24)` in `picking`: until
  the string's next use or the chord change), and the pass builder decides the end: the next pluck on the string in place
  (the finger lands first: 12 to 35 ms early, a thumb 25 to 55), the hand moving to another fret on that string (a lift 20 to
  60 ms before the next note plus 0 to 40 ms per finger, one in eight late and ringing into it), a chord let go (the same
  early lift for every fretted note that ends together, the open strings not lifted but left to ring up to a bar until the
  string is used again), a single note let go 20 ms early or late, and once in a while a brushed treble string cut to 80 to
  120 ms. Hammer-ons, slides and bends keep their tick of overlap; muted hits and harmonics stay as written. All of it scales
  with the Human knob (`0.5 + Human`), which the synth now passes in with whether the Pick knob says fingers.
- **One player, two hands.** A per-pass drift (a random walk of up to 6 ms a bar) moves every note alike; on top of it the
  finger offsets by the string that names the finger when the Pick knob is under half: thumb -3 to +1 ms, index -2 to +2,
  middle 0 to +4, ring +2 to +8 and 3 more right after the middle. Measured over 16 bars of Steelwork Arp at Human 50 %:
  thumb mean -2.3 ms (sd 2.9), index +2.2 (3.3), middle +3.0 (2.9), ring +4.3 (4.8). In the guitar (`Guitar.h`, `strike`)
  every pluck draws its depth (level +-6 %, pick corner +-0.2 octave), its fade (+-15 %) and its lift (`liftMul`: the fade
  after the key goes, 40 to 120 ms, bass strings slower, through `Modes::slower`), and with fingers the thumb's flesh rounds
  the wound strings and the ring and middle play lighter and rounder than the index. The generator writes the thumb a touch
  ahead and the ring behind (push), a pinch's finger 3 ms after the thumb, and the country thumb resting on a bass note one
  beat in three.
- **Sustain for every role**: the same end rules reach leads and basses (a let-go note never ends on the grid), the soul
  bass holds its downbeat, and strums ring to the next strum on the same strings before the pick lands.
- Measured (bench `/tmp/ends.cpp`): Steelwork Arp at Human 50 %, note ends against the sixteenth grid spread 23 ms (sd),
  mean -24 ms, bar 1 and bar 2 never the same; causes seen: re-pluck, lift, late lift, open rings. The test checks the same
  (spread over 12 ms, two passes differ, all three causes present).
- Demo `TapparSAW 1.12 - Guitars round 3, picking old and new.mp3`: Travis on the steel-string and p-i-m-a on the nylon
  before and after, the Travis at Human 0, 50 and 100, country and soul picking under their chords.

## Round 4 as built (2026-12-21): play less, say more

The owner on the round-3 reel (16:00 UTC): simple strums and some picking pass; everything with many strings and every
solo-like part still sounds like a synth reading MIDI, the solos slide and shake all the time, the busy patterns need
pauses and the guitar's decay. The owner's fourth brief, `tapparsaw-1.12/Guitar performances prompt 4.md` (written as a session
player who produces), approved 16:04 UTC. Measured before and after with `/tmp/meas4.cpp` over the 170 lead and 69
sixteenth-style rhythm performances:

| | before | after |
|---|---|---|
| lead notes a bar | 6.1 | 4.4 |
| lead sounding share (held notes count) | 84 % | 65 % |
| lead vibrato per 8 bars | every held note (9.1) | 1.9, where the performance asks |
| lead bends per 8 bars | 3.4 | 1.1 (in the five styles that bend, about two) |
| lead slides per 8 bars | 0.4 | 0.3 |
| longest run without a rest | 1.6 bars | 1.1 bars |
| rhythm strings a hit (soul, house, pop, hard rock) | 3.1 | 2.65 |
| empty sixteenths | 47 % | 52 % |
| identical bars | 44 % | 19 % |

- **Solos** (`perf_112.py`, `melody`): phrases of two bars (four in long leads, one or two for riffs), the last bar of a
  phrase a landing note held into a rest in which it decays; a breath before every phrase after the first; a call and a
  response with the same rhythm and another landing; the motif kept with one note left out; sixteenths only in the one run
  at the climax phrase (the one before the last), whose middle note is the solo's peak and hardest pick; the last phrase
  lands low on the root. A density cap in `make`: leads under six notes a bar (riffs eight, hammer-ons counted, slides
  not), notes from the middle of the bar removed first, never a downbeat or a landing; a beat of rest in every two bars; a
  riff stops before the bar turns half the time.
- **Flair is a decision.** Vibrato is written into the performance (a picked note's stagger bit 0; a bend's bit 1 means
  held plain) on the landing of a phrase and one held note in three, within a budget per eight bars by style (rock and
  blues 3, country, soul, pop and house 2, jazz, ambient and riffs 1); the engine (`Synth.h`, `chopPerform`) shakes only
  where asked, slower and wider on a long note, never twice the same. Bends within a budget (rock, blues and country 3 per
  eight bars, soul 2, pop 1, none elsewhere), at most two in a phrase, the whole-tone bend only on a held note; one slide
  in a lead of four bars or more, into a held note.
- **Busy patterns** (`strums`): a two-bar pattern for the section with a change in the last bar of four; every other bar
  leaves its last beat (or the and of four) to the ringing chord (`hole`); soul and pop play the full chord on 1 and 3 only,
  ringing through the ghosts, the rest on two or three strings, ghosts on fewer sixteenths; the hard rock and punk eighths
  and the gallop's quick pair keep to the two low strings with the open accents ringing; the country train beat's ands on
  two strings; blues and house ghosts rarer. `picking`: a roll every other bar with the chord ringing between, the first
  beat after a chord change left to the chord half the time, fewer extra finger notes, sixteenth picking thinner; the Arp
  cap is eight notes a bar.
- **Four parts as a band** (`tools/perfdemo_112.cpp`): the "all four" sections are eight bars in which the parts give way
  (the picking plays the first four, the lead the last four) and the levels follow density (lead -16, strums -18, picking
  -21, bass -21 dB; each part measured over the bars it plays).
- Demo `TapparSAW 1.12 - Guitars round 4, solos and busy patterns old and new.mp3`: a blues and a rock solo of eight bars,
  a soul sixteenth pattern and a metal gallop, each before and after, with the counts in the timings file.

## Round 5 as built (2026-12-21): resonance

The owner on the round-4 reel: "all the recent demos sound like it is a dry synth playing without any resonance". Measured
(`dev/bench/guitar_cmp.py`'s recordings, the energy between the partials frame by frame): a real guitar keeps 25 to 35 dB of
sound between the partials from .15 s on (the body, the other strings, the room), the model had 40 to 55 dB below the partials
there; the chamber of Stage 2 added about 1 dB and rang a quarter of a second at most; electrics had no chamber and no speaker;
lifting a finger dropped a note 18 dB within 60 ms and nothing rang on. Built:

- **Sympathetic strings** (`GuitarChamber`, once per synth, every guitar): each open string's first seven partials as complex
  resonators (stretched by the string's stiffness, fading as that string does: an acoustic's open string 1.2 times its fretted
  ring, an electric's .6 under the hand and the bridge), kicked by the synth's guitar sum through the bridge (the body's response
  at that partial for an acoustic, capped at 1.4 so the air resonance does not boom; .7 flat for a solid body). The drive follows
  the signal only while it rises (a 1 ms envelope over a 60 ms one), with 5 % of the steady tone left in: a stroke kicks the
  strings, a held tone pumps a coincident partial a little, as it does, and never runs away. Level .22 x open x (.6 + .8 Body);
  `open` is 1.6 at Mute 0, 1 at .3 (natural), 0 from .6 on (the palm). Low strings a little left, high ones right.
- **Body modes** (acoustics): the kind's positive body resonances as resonators with three times the Q of the per-voice filter,
  kicked the same way, at a low level (4e-4: at 2e-3 a low nylon note boomed to the ceiling).
- The **chamber** rings 1.4 times longer (steel .33 s) and 1.4 times louder.
- **Speaker cabinet** (`Effects::cabinet`, right after the distortion tile, for every electric guitar model whatever the
  distortion's mix): a resonant high-pass at the box's tuning, a presence bell, two low-passes for the cone's top, two early
  reflections of the box and the floor, by kind: single coil = a bright open-back 1x12 (95 Hz, +4 dB at 3.2 kHz, 7 and 8 kHz),
  humbucker = a closed 2x12 (80 Hz, +3 at 2.4 k, 5.5 and 6.3 k), jazz box = a warm 1x15 (70 Hz, 4.3 and 5 k), and a bass
  cabinet (45 Hz, 3.6 and 4.2 k) when the guitar plays an octave down (O1Oct < 1.5). Acoustics and everything else: nothing.
- **Presets**: the 112 electric rows had their low-pass opened (the cutoff was standing in for the speaker: 7000, 5500, 4800,
  4500 and 5000 Hz to 11000; a bass's 3800 to 8000) and were re-levelled (`finish_14.py --level`, those rows only); the 37 whose
  names promise drive (Overdriven, Crunch, Metal, Fuzz, Lead, Riff...) run their amp at .9 mix (.7 where it was under .25) with
  .12 more drive, since an overdriven guitar is an amp at full mix and the cabinet now takes the fizz off. Baritone Guitar's trim
  10.4 to 8.4 (it peaked).

Measured after: between the partials, nylon within 2 to 5 dB of the recording in every frame, steel within 7, 1 and 3
(`/tmp/res/halo2.py`); fit scores nylon 20.7, steel 18.7, single coil 20.7, jazz 16.2, banjo 20.0 (before 20.3, 16.7, 20.8,
17.0, 20.2: the steel's longer ring costs it a little); through the cabinet a clean single coil's centroid is 2 semitones under
the recording's (it was 3 to 4 under before the cutoffs opened), the jazz box 4 under, the overdriven lead 2 under at the attack;
a quarter second after a chord is let go the eight demo presets ring 6 to 27 dB louder than before (Jazz Box Ballad -50 to -41,
Humbucker Clean -66 to -53, Parlour -81 to -59). EngineTest: the instrument checks allow a guitar's other strings (fall ratio
1.15, 6 % after a lift, the banjo's brightness 1.05, a dead note's tail below -70 dB counts as gone) and name the model that
trips them. Demo `TapparSAW 1.12 - Guitars round 5, resonance before and after.mp3`. Still generic: the distortion as the amp
(no tone stack or sag), the room.

Still to build: the amp as a stage of its own (a tone stack, sag), the eight sounds under brand-free names, open tunings and
drop D, double tracking.

## 1.13 as built (2026-12-21 and 22): the long run

59 cycles, each with its numbers in `dev/LEDGER-113.md`; read the row before changing what it made. In short:

- **Amps** (`Effects.h`): Distortion Types 18 to 21, Clean, Crunch, Lead and Bass Amp. A first stage whose bias slides with the note, a tone stack on Tone, a sagging power stage, the transformer's top. `cabinet()` follows any sound through an amp, its microphone on Tone (up: close on the axis, down: off it and back).
- **Tuning** (`Params.h`, appended): Standard, Drop D, DADGAD for the six-string guitars; `Guitar::openOf(K, s, tuning)`.
- **Strings**: `Kind::tilt` is octaves of the pick's corner per string (single coil and humbucker .8, nylon .45). Applied in `Guitar.h` and left out where Osc 1 plays an octave down (`ModelIn::low`): those presets are basses. Tone on the electrics is also the strings' age.
- **Presets**: `tools/named_113.py` (the eight named sounds) and `tools/tunings_113.py`. Levels of acoustic chord presets come from `dev/bench/gpeaks.cpp`, never from `finish_14.py --level`, which puts them 5 to 9 dB too low.
- **Playing** (`tools/perf_112.py`): every bend lands on a chord tone; the basses' intervals live in `bassline()` (1.12 played its sixths and sevenths a half step or two flat); each style's hands are commented with their cycle.
- **Benches**: `tools/probe_113.cpp` (a fixed set of notes, chords and parts, compared by `probe_113.py`), `tools/perfmeas_113.cpp` (what the hands play, per style and role), `dev/bench/ampcmp.py` (presets through their chains against recordings), `guitar_cmp.py` with knobs as extra arguments. Score the single coil at Pickup .8, where its recording was made.
- **Reel**: `tools/reel_113.cpp` and `reel_113.py`. The 1.12.0 half of the pairs is the same source built in a checkout of `v1.12.0`; `dev/reel.sh` runs it all.
- Left open: the end of the ledger.

## 1.14 as built (2026-12-22): real players instead of a sound font
The owner heard "MIDI files" in every driven guitar. The electrics had been fitted to a sound font's single notes: steady, and all alike. An amp makes an organ of that.
- **References** (measuring only, nothing ships): raw guitar signals people publish for training amp models, real riffs and solos, one with its real amp. `dev/bench/realguitar.py get` fetches them; `lead` and `riff` put ours beside them (held notes, note against note, fades, stops, gaps).
- **The line itself taken out of the comparison:** `realsolo.py write` writes down a real player's picks, stops, bends and vibrato, `replay.cpp` plays them on our string. What still differs is the sound. The fit over three passages went from 7.1 to 3.9 (dB by band, moment and register, plus the depth of the gaps between overtones).
- **What the string needed** (solid electrics, `GuitarString.h`, `Guitar.h`, `GuitarPickup.h`, `GuitarBody.h`): plain strings 3 to 10 times stiffer, so a held driven note is no longer an exact harmonic series; picked nearer the bridge (`place` .08 and .088) with each string clearly brighter than the one below (`tilt` .65); a humbucker's second coil (`combSigned`, 9 thousandths of the string wide at the open string); treble that dips and wears under a shaking finger (`kWorn`, `kShake`); notes that differ from one to the next by about 5 dB in brightness, not .8. A noise under held notes ("murmur") was added and taken out again: it filled the gaps between the overtones 10 to 20 dB too high.
- **Muting:** a riff's note stops when it is written to stop, the palm takes the high partials first, a gate in front of the driven amps closes the gaps. Crunch and Lead were fitted to a real amp's recording of the same riff.
- **Electrics played an octave down are basses** and keep 1.13's strings (`ModelIn::low`).
- **Solos** (`tools/solos_114.txt`): a short idea, its answer, a busier second half, a way home, landing on the chords. The owner's rule stands: slides, bends and vibrato sparing. 36 bends and 5 slides in 170 solos: one bend at the peak of a blues solo, none in jazz, soul, pop, house and ambient. `S.show()` prints a solo's frets and the long notes outside their chord.
- **A second pair of ears:** `realsolo.py hears` runs a classifier trained on real recordings. Real solos through our Lead amp get .11 to .19 for "Electric guitar", 1.13's leads got .05, the new ones .13 to .19.
- Preset levels are 1.13's (`gmoment.cpp`: the loudest 400 ms of a phrase in both versions).

## 1.16 as built (2026-12-23): a bass of its own, licks, and hands that let go

The owner on 1.15.0: basses that ring on and get worse the lower they go, squeaks without a slide, patterns "like Morse code", and "licks should definitely be a part of the palette". The log with every number is `dev/LEDGER-116.md`.

- **Bass Guitar** (`GuitarBass.h`): the places of the hand and the pickup decide every partial, five strings from a low B, fades by the age of the strings, a neck and a bridge pickup, a palm, a thumb, two fingers and a pick.
- **Letting go stops the strings**: an electric or a bass within .16 s, an acoustic within a third of a second. The box no longer rings on under a bass or a solid electric.
- **Strokes differ** in every overtone by 3 to 6 dB, as recorded ones do (they used to share one mix), wound strings lose their treble two to five times faster than plain ones, and the pick's click is 15 dB softer.
- **Squeaks** only on a slide and on a real jump of the hand along a wound string; a buzz only on the hardest low notes.
- **Licks** are written stroke by stroke (`tools/licks_116.txt` explains its own notation), and the hands add what a page can't hold: which string, how long the finger stays, what a repeat does otherwise. Muted strokes die under the palm by themselves: write "-" after them, not ".".
- **Driven riffs**: a player picks a driven guitar far more evenly than a clean one (2 dB between strokes, not 8).
- The box of an acoustic leaned single notes to one side by up to 14 dB. The two channels are alike by .92 to .97 now, as on recordings.

## Measuring

`dev/bench/guitar_cmp.py` scores a guitar against recordings (partials over time, attack, noise, brightness), `guitar_fit.py`
fits the constants, `dev/bench/models.cpp` renders single notes. The owner listens; the bench keeps the numbers honest.
