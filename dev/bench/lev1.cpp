#include <cstdio>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main() { for (int wave : {0, 1, 2, 3}) for (int v : {1, 2, 3, 5, 7, 9, 16}) { Instrument i; i.synth.setMulticore(false); put(i, O1Wave, wave); put(i, O1Voices, v); put(i, O1Detune, .25f); put(i, O1Mix, .8f); put(i, Cutoff, 20000); put(i, FEnv, 0); if (wave == 3) i.synth.waves[0].set(presetWave(1)); const Heard h = listen(i, KSynth); printf("wave %d voices %2d loud %.1f peak %.2f\n", wave, v, h.loud, h.peak); }
 for (int w = 1; w < 17; ++w) { Instrument i; i.synth.setMulticore(false); put(i, O1Wave, 3); put(i, O1Voices, 1); put(i, Cutoff, 20000); put(i, FEnv, 0); i.synth.waves[0].set(presetWave(w)); const Heard h = listen(i, KSynth); printf("drawn %d loud %.1f peak %.2f\n", w, h.loud, h.peak); } 
 for (int w : {0, 1, 2, 3, 4}) { Instrument i; i.synth.setMulticore(false); put(i, O1Level, 0); put(i, O2Level, .8f); put(i, O2Wave, w); put(i, Cutoff, 20000); put(i, FEnv, 0); i.synth.waves[1].set(presetWave(1)); const Heard h = listen(i, KSynth); printf("osc 2 wave %d loud %.1f peak %.2f\n", w, h.loud, h.peak); } }
