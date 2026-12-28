# The user's guide for the version after 1.21.0

Not in the online guide yet: that one says 1.21, which is published. Windows and Mac alike.

## Sequencer

**To piano roll** (FL Studio) writes the sequence or the arpeggio into the channel's piano roll as notes, from the keys you hold or played last. Rests, accents, ties, swing and fills come along, and the notes are as long as the pattern takes to repeat, up to eight bars. The Sequencer then switches off, so the notes play as written. Undo in TapparSAW switches it on again; the notes you remove in the piano roll.

In the VST3 version and the standalone app the button is called **Save as MIDI...** and saves the same notes as a MIDI file. Drag the file into your program's piano roll and switch the Sequencer off.

A slide is written as two notes that overlap a little in Mono and Legato. In Poly the piano roll has no slide of its own.

New picture of the Sequencer tab.

## Presets

252 presets are louder or quieter than in 1.21, so that they sit at the level of their neighbors. A project keeps the level it was saved with; pick the preset again to get the new one.

## Axechops: Play, Pause, Stop

Stop in FL Studio, or in another music program, also stops a phrase that you started with **Play**, the phrase the Browser plays, and an arpeggio that only Hold keeps going. To have a phrase in a song or an export, give it a note, or send it to the piano roll.

# The layout review: numbers 1 to 8 (the owner's choice, 2026-12-28)

What to change in the guide, in its order. Windows and Mac alike unless it says otherwise. Every picture that shows the Synth page, the Sequencer tab, FX or the groups along the bottom has to be taken anew: `bash dev/pictures/guide.sh`.

## Finding your way around

Instead of "It opens on Browser, where you find, hear and shape a sound on one page; the other tabs hold all of its settings":

> A new channel opens on Browser, where you find, hear and shape a sound on one page; the other tabs hold all of its settings. When you come back to a channel, its window opens on the tab where you left it.

After "A small blue saw tooth on a tab shows that something in it is at work":

> The same mark stands on an LFO that moves something. What makes no sound is drawn quietly: an oscillator with its Level at zero, an effect that is off, a setting that the chosen wave or type does not use. You can still turn it.

In the table, Synth tab:

> Osc 1, Osc 2 and Osc 3 across the top, then the filter, the envelopes, the LFOs and Voice. The tall window shows all three LFOs side by side and each envelope beside its curve

## Making new sounds

Under New sound, before Vary:

> **Init**: Starts over with a plain super saw. One Undo brings your sound back

Played / Sequence is a list now: "Third box". At the end of The Browser, "Init at the top is a plain starting point" gets: "The Init button beside New sound does the same."

## Osc 2 and Osc 3

Instead of the row Pulse W:

> **Detune**: How far apart the stacked voices are tuned, for Super Saw or more than one voice. On a Pulse wave its place is taken by Pulse W, and Detune is on the Unison page
>
> **Pulse W**: Width of the Pulse wave, shown while the wave is Pulse. 50 % is a square

## Voice

Mode and Noise type are lists: Mode at the top right of Voice, Noise type under Noise. "Only one note at a time" in the last chapter: "Set the list at the top right of Voice to Poly".

## The envelopes as pictures

> In the tall window each envelope's sliders stand beside its curve, on Windows and on a Mac.

The list under it stays. The LFO is no longer among these pictures.

## LFOs

Instead of "Click 1, 2 or 3 beside the LFO title to see one":

> In the tall window all three stand side by side, each with a small picture of its wave. In the normal window click 1, 2 or 3 beside the LFO title to see one. The blue saw tooth marks those that move something, and a preset opens on the first of them.

## What each LFO moves

Instead of "Pick a Target and set its Amount":

> Choose under **Moves** and **and**, and set the Amount below each.

The table gets the order of the menu, which is sorted by kind now: Filter, Output, Pitch, Oscillators (with Morph tone), Effects, and LFO 1 rate and Step roll last. Output is called **Output (pumping)** in the menu. The pump's first step: "Choose Output (pumping) under Moves on LFO 2."

## Arpeggiator

Instead of "Click Arpeggiator at the top of the Sequencer tab and hold a chord":

> Click Arpeggiator at the top of the Sequencer tab, which also switches it on, and hold a chord.

In Sequence the first number is called **Steps**, not Length.

## Axechops

To piano roll: instead of "as it plays now":

> as it plays now, in the key you played last while Key is on Your keys,

## Effects

After "Click a tile to switch that effect on or off":

> Or click the effect's name above its panel.

## In the Browser

> A click on the name or the number beside an effect's bar no longer changes it: only the bar does.
