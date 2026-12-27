# The user's guide for the version after 1.19.0

In the online guide since 2026-12-27, shortened. 1.19.0 was never published, so its news stand under New in 1.20 too. Windows and Mac alike.

## New in 1.20 (front table)

| What | Where |
|---|---|
| Chiptune: 120 sounds of old game machines, from leads and basses to coins, lasers and explosions | Presets, subcategory Chiptune, or the style Chiptune |
| Noise type: White, Chip or Metal | Synth, Voice |
| Game chips: ten waves in steps, as old machines drew them | Synth, the wave menus of Osc 1, 2 and 3 |
| Two faster rates, 1/32 T and 1/64: one key plays a chord in a blur | Sequencer, Rate |

## Synth, Voice: after Noise hit

**Noise type** says what the noise is made of. **White** hisses the same on every key. **Chip** is the noise of an old game machine: it rumbles on low keys, hisses on high ones, and follows Pitch env, so an explosion sinks. **Metal** repeats a short piece of that noise and buzzes at the key's own pitch, so it can play a tune. Osc 1's Octave moves Chip and Metal up and down, also when Osc 1 itself is turned down.

## Synth, waves: after the vowel waves

**Game chips** holds ten waves of old game machines. Eight are drawn in 32 steps of 16 heights each, which gives them a fine buzz on top: Step triangle, saw, organ, bell, bass, reed, voice and spike. FM bass and FM reed are the metallic ones of the 16-bit years.

## Sequencer, Rate: the last two

At **1/32 T** and **1/64** the steps are too fast to hear one by one. A pattern of `0 3 7` over three steps turns one key into a buzzing minor chord, `0 4 7` into a major one. Old game machines had only a few voices, and this is how they played chords. Set Gate to 100 % and the voice mode to Mono. In the Arpeggiator the same rates blur the chord you hold.

## A game sound of your own (a short how-to)

1. Osc 1's Level to 0, Osc 2 on **Pulse** with a Pulse width of 25 % or 12.5 %, one voice, Drift at 0.
2. LFO 1 on Pitch, a little, with Fade at 400 ms: the vibrato comes in late.
3. A little noise of the type Metal and some Bitcrush or Lo-fi at 40 % Mix for the rough edge.
