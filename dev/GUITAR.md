# The guitars: how they are built (1.12)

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

## Measuring

`dev/bench/guitar_cmp.py` scores a guitar against recordings (partials over time, attack, noise, brightness), `guitar_fit.py`
fits the constants, `dev/bench/models.cpp` renders single notes. The owner listens; the bench keeps the numbers honest.
