// How long the presets take, one line each: seconds for a second and a half of sound, and the name. Built once for each version of the engine by dev/speed.sh.
//   speed <every how manyth name>
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;

int main(int argc, char** argv) {
    const uint32_t every = argc > 1 ? (uint32_t)atoi(argv[1]) : 8; float l[128], r[128];
    for (int p = 1; p < kNumPresets; ++p) {
        uint32_t h = 2166136261u; for (const char* c = kPresets[p].name; *c; ++c) h = (h ^ (uint8_t)*c) * 16777619u;
        if ((h >> 8) % every) continue; // chosen by name: the same ones in every version, whatever stands between them
        auto any = std::make_unique<Instrument>(); Synth& s = any->synth; s.setSampleRate(48000); s.setTempo(128); s.setMulticore(false); any->loadPreset(p); for (int k = 0; k < 16; ++k) s.render(l, r, 128);
        const bool bass = kPresets[p].category == 0, one = bass || toReal(VMode, s.get(VMode)) > .5f; std::vector<int> v; const auto start = std::chrono::steady_clock::now();
        for (int k : one ? std::vector<int>{bass ? 36 : 60} : std::vector<int>{48, 60, 64, 67}) { VoiceInput in; in.pitchCents = k * 100.f; in.velocity = .8f; in.gainL = in.gainR = .6f; v.push_back(s.noteOn(in)); }
        for (int t = 0; t < 48000; t += 128) s.render(l, r, 128); // a chord held for a second, or one note of a bass or a lead
        for (int k : v) s.noteOff(k); for (int t = 0; t < 24000; t += 128) s.render(l, r, 128);
        printf("%.6f\t%s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count(), kPresets[p].name);
    }
}
