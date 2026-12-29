# The user's guide for 1.24, the digital version

In the online guide since 2026-12-29 16:35 UTC, and in the PDF in `docs/` (96 pages); a few sentences were shortened there. Windows and Mac alike. New pictures: `bash dev/pictures/guide.sh <folder>` (fm, tables, starts and hits are new; concert and padwide show the new numbers of presets, the others stayed as they were).

## New in 1.24 (front table)

| What | Where |
|---|---|
| Digital: 71 sounds in the spirit of the first digital synths, from FM basses and glassy bells to moving pads and orchestra hits | Presets, subcategory Digital |
| FM Bass and FM Bell, two instruments with six knobs each | Synth, Osc 1's list |
| Moving wavetables: twelve rows of waves to travel through | Synth, every oscillator's list |
| Six ways to begin a note: breath, bottle, pluck, bell, wood, glass | Synth, Voice, under Noise |
| Three orchestra hits | Morph, Orchestra hits |

## Synth, Osc 1: the instruments

**FM Bass** and **FM Bell** stand at the end of Osc 1's list, under **FM bass and bell**. They make the clear, percussive tones of the digital synths of the 80s, without pages of numbers. Playing harder makes both brighter.

FM Bass has these knobs:

- **Bite**: how bright and biting the tone gets.
- **Color**: the character, from round over hollow and reedy to metal.
- **Snap**: the knock at the start of each note.
- **Dirt**: roughens the tone, from smooth to a growl.
- **Decay** and **Release**: how long a held note rings, and how fast it stops when you let go.

FM Bell has these knobs:

- **Bright**: how bright the bell is.
- **Color**: from a music box over glass and tubes to metal.
- **Strike**: the mallet, soft and slow to the left, a hard tick to the right.
- **Shimmer**: two bells a little apart in tune, one to each side.
- **Decay** and **Release**: as on the bass. Bells like a long Release.

Osc 2, Osc 3, the filter and the effects work as always, so a saw under a bell makes a pad with a glassy front.

## Synth, the oscillators: moving wavetables

A wavetable is a row of waves that change little by little. Choose one under **Moving wavetables** in the list of any oscillator. The picture shows the wave that plays right now.

| Row | What it does |
|---|---|
| Opening | From a sine to a full saw |
| Pulses | A square that gets as thin as a reed |
| Peak | A resonance that climbs |
| Tear | A saw that starts over faster and faster, like Sync |
| Vowels | From oo to ee |
| Pipes | An organ, one pipe more at a time |
| Hollow | Two saws that move apart |
| Bells | High overtones, one after the other |
| Glass | A thin, glassy tone that climbs |
| Folds | A sine, folded over and over |
| Clang | From a sine to metal |
| Mosaic | Every wave is another one: made for Stepped |

- **Position** is the place in the row. Turn it while you play, or automate it.
- **Envelope** lets the filter's envelope move Position. To the right each note starts further along and comes back, to the left the other way.
- **Smooth** fades from wave to wave. **Stepped** jumps, as the first digital synths did.

For a pad that never stands still, choose **Wave pos** as the target of LFO 2 or 3. It moves all oscillators that play a wavetable.

## Synth, Voice: how a note begins

The list under **Noise** has six new kinds. They give each note a start of its own, and you hear it at once, even when the sound itself has a slow Attack.

- **Breath** and **Bottle** are blown. The air stays while you hold the key. Turn up **Noise hit** and only its start is left.
- **Pluck**, **Bell**, **Wood** and **Glass** are struck and ring out. **Noise hit** makes them shorter.

**Noise** sets how loud the start is. It goes through the filter, so Cutoff works on it too. A slow pad with Bell or Glass in front is a good place to begin.

## Morph: orchestra hits

**Orchestra hits** in Morph's list has **Hit Minor**, **Hit Major** and **Hit Open**: a whole orchestra on one short chord. Play one key at a time, because each key is a full chord. Hit Open has only the root and the fifth, so it fits both minor and major. They are made from TapparSAW's own brass and strings.

## Presets

**Digital** is a subcategory in Bass, Synth, Lead, Pad and Plucks. The search finds these sounds under "wavetable", "FM" and "orchestra hit" too.
