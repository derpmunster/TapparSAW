// One plain sentence per control, shown along the bottom edge while the mouse is over it.
#pragma once
#include "../engine/Params.h"

inline const wchar_t* const kHints[engine::NumParams] = {
    L"The basic shape of the seven stacked oscillators", L"Moves oscillator 1 and the sub up or down in octaves", L"How far apart the seven oscillators are tuned", L"Balance between the centre oscillator and the six around it", L"Spreads the stack across left and right", L"Loudness of oscillator 1",
    L"The shape of oscillator 2", L"Moves oscillator 2 up or down in octaves", L"Moves oscillator 2 in semitones. Try +7 for a fifth", L"Fine tuning. A few cents adds slow movement", L"Width of the Pulse wave. 50 % is a square", L"Loudness of oscillator 2",
    L"Adds a square wave one octave below oscillator 1", L"Adds white noise", L"Lets the tuning wander slightly, like warm analogue circuits", L"Slides from the last note's pitch to the next",
    L"The filter's character and shape", L"Where the filter starts to work. The main brightness control", L"Emphasises the cutoff. High settings whistle", L"Pushes sound into the filter for warmth, then grit", L"How far the filter envelope opens or closes the filter", L"Makes higher notes brighter", L"Removes lows below this point to clear space in a mix",
    L"Filter envelope: time to open", L"Filter envelope: time to fall to the sustain level", L"Filter envelope: level while the note is held", L"Filter envelope: time to close after the note ends",
    L"Loudness: time to reach full level", L"Loudness: time to fall to the sustain level", L"Loudness while the note is held", L"Loudness: time to fade after the note ends",
    L"Shape of the repeating movement", L"Speed of the movement. Not used while the LFO is synced", L"Vibrato depth", L"How far the LFO moves the cutoff", L"How far the LFO moves oscillator 2's pulse width",
    L"Warm rounds, Hard clips, Fold turns metallic", L"How hard the distortion is pushed", L"Blend of the distorted sound. Zero turns it off",
    L"Speed of the phaser sweep", L"Range of the phaser sweep", L"Sharper, more vocal phasing", L"Blend of the phaser. Zero turns it off",
    L"Speed of the chorus", L"Amount of stereo thickening", L"Blend of the chorus. Zero turns it off",
    L"Echo length, in time with the project", L"Number of echoes", L"Brightness of the echoes", L"Loudness of the echoes. Zero turns the delay off",
    L"From a small room to a large hall", L"Length of the reverb tail", L"Darkens the reverb tail", L"Loudness of the reverb. Zero turns it off",
    L"Plays the pattern while you hold notes", L"Speed of the steps, in time with the project", L"How many steps play before the pattern starts over", L"How long each step sounds", L"Delays every second step for a shuffled feel",
    L"Sends the filter envelope to pitch, for zaps and donks",
    L"Off, once per note, or looping", L"How strongly the recording colours the synth", L"How fast it moves through the recording", L"Shifts the colour lower or higher", L"Blurs the movement over time",
    L"Final loudness",
    L"Poly plays chords. Mono restarts each note, Legato joins them", L"Play harder for a brighter sound", L"Ties the LFO to the project tempo. Free uses the Rate knob", L"Keeps everything under 120 Hz in the centre, for clubs and vinyl", L"How far the pitch wheel bends",
    L"How many voices oscillator 1 stacks on each note. Few are punchy, many are smooth", L"How the voices are spaced. Tight keeps the centre in tune, Random differs on every note", L"Tunes the voices to a chord, so one key plays all of it",
    L"How many voices oscillator 2 stacks on each note", L"How far apart oscillator 2's voices are tuned", L"Balance between oscillator 2's centre and outer voices", L"Spreads oscillator 2's voices across left and right", L"How oscillator 2's voices are spaced", L"Tunes oscillator 2's voices to a chord",
    L"At 0 % every note starts differently. At 100 % every note has the same hard attack", L"Lets each voice wander in pitch by itself, so long notes keep moving", L"Narrows the detune on low notes for a tighter bass",
    L"Drives the sound harder into the compressor", L"Blend of the compressor. Zero turns it off", L"Where the low band ends and the mid band begins", L"Where the mid band ends and the high band begins", L"Rounds the start of compression. Higher is gentler", L"Loudness after the compressor",
    L"Level where compression of the lows starts", L"How firmly the lows are held back above the threshold", L"How fast the lows are turned down. Slower lets hits through", L"How fast the lows recover", L"Lifts quiet lows below the threshold, for a dense, finished sound", L"Loudness of the lows after compression",
    L"Level where compression of the mids starts", L"How firmly the mids are held back above the threshold", L"How fast the mids are turned down. Slower lets hits through", L"How fast the mids recover", L"Lifts quiet mids below the threshold, for a dense, finished sound", L"Loudness of the mids after compression",
    L"Level where compression of the highs starts", L"How firmly the highs are held back above the threshold", L"How fast the highs are turned down. Slower lets hits through", L"How fast the highs recover", L"Lifts quiet highs below the threshold, for a dense, finished sound", L"Loudness of the highs after compression",
};
