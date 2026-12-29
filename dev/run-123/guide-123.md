# The user's guide for 1.23, the analog version

Not in the online guide yet: that one says 1.22, which is published. It goes in with the release, for Windows and Mac alike. New pictures: the Synth tab (Osc 2's title row and the filter's two rows) and the arpeggiator on the Sequencer tab, `bash dev/pictures/guide.sh`.

## New in 1.23 (front table)

| What | Where |
|---|---|
| Analog: 124 sounds in the spirit of the great analog synths, from round basses and singing leads to string machines and film brass | Presets, subcategory Analog |
| Cross: sync, ring modulation and cross modulation | Synth, Osc 2 |
| Feedback and a resonance for the Hi-pass | Synth, Filter |
| Rotate: the oscillators take turns | Sequencer, Arpeggiator |

## Synth, Osc 2: after Detune

**Cross** lets Osc 1 and Osc 2 work on each other. The list stands beside Osc 2's name and says **No cross** when it is off. Turn up Osc 2's Level to hear it.

- **Sync** restarts Osc 2 with every wave of the note. The pitch stays, and the tone starts to tear. **Amount** sets how far Osc 2 runs above the note, up to four octaves.
- **Ring** multiplies Osc 1 and Osc 2. This gives bells and metal, most of all when the two are not an octave apart: try Osc 2 at Semi 5, 7 or 11. Osc 1 may be turned down, it still works in the ring. **Amount** sets how much of it you hear.
- **Cross mod** lets Osc 1 bend Osc 2's pitch at audio speed. A little gives brass and warm growl, a lot gives clangs. The note stays in tune.

**Envelope** lets the filter's envelope move Amount. To the right each note starts high and settles, which is the classic sync sweep. To the left it starts low and rises. An LFO can move it too: choose **Cross** as its target.

## Synth, Filter

**Hi-pass resonance** (HP reso) lifts the tones where the Hi-pass begins. With the filter's own Resonance up as well, the sound sings between two peaks. Move both and it says something close to a vowel. An LFO on Hi-pass does it by itself. At 0 the Hi-pass is the one you know.

**Feedback** sends the filter's output back into its input. Up to about 40 % it thickens a bass, above that it growls. The level stays about the same and it can't run away. Drive does something else: it makes the sound brighter, Feedback makes it heavier.

## Sequencer, Arpeggiator: after Octaves

**Rotate** gives each note of the arpeggio to the next oscillator: Osc 1, Osc 2, Osc 3, the sub, and round again. Those with Level at 0 are left out. Give each oscillator its own wave, octave or place in stereo and one chord becomes a small ensemble. Noise, a modeled instrument and Morph play on every note.

## Presets

**Analog** is a subcategory in Bass, Synth, Lead, Pad, Plucks and FX & Risers. The search also finds these sounds under "vintage".

## A sound of your own: the tearing lead (a short how-to)

1. Osc 1 and Osc 2 on Saw, one voice each, Osc 2's Level at 80 %, Osc 1's at 30 %.
2. Cross on Sync, Amount at 20 %, Envelope at 50 %.
3. The filter envelope's Decay at about 400 ms: that is how long each note tears.
4. A little delay, and Mono with some Glide.
