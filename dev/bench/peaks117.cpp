// How long the longest single block takes, against the usual one: four keys at once after a rest, six more on top, another preset under all ten, and the first key of the next bar. A synth that is light on
// average can still crackle in a song where twenty of them wake at the same beat.
//   g++ -std=c++17 -O2 -w -I. dev/bench/peaks117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/peaks117 && /tmp/peaks117 [every how manyth preset] [first] [samples a block]
#include "engine/Instrument.h"
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
using namespace engine;
int main(int argc, char** argv) {
    const int every = argc > 1 ? atoi(argv[1]) : 8, first = argc > 2 ? atoi(argv[2]) : 0, block = argc > 3 ? atoi(argv[3]) : 256, kReps = 5; const float sr = 48000; std::vector<float> L(4096), R(4096);
    auto ins = std::make_unique<Instrument>(); Synth& s = ins->synth; s.setMulticore(false); s.setSampleRate(sr); using Clock = std::chrono::steady_clock;
    static const int keys[10] = {48, 55, 60, 64, 43, 52, 67, 71, 72, 76}; static const int len[4] = {40, 20, 30, 1}; static const char* what[4] = {"four keys after a rest", "six more at once", "another preset under ten keys", ""};
    for (int p = first; p < kNumPresets; p += every) {
        std::vector<float> best[3]; for (int k = 0; k < 3; ++k) best[k].assign(len[k], 1e9f); int slot[10];
        auto on = [&](int i) { VoiceInput in; in.pitchCents = 100.f * keys[i]; in.gainL = in.gainR = .6f; in.velocity = .8f; slot[i] = s.noteOn(in); if (slot[i] >= 0) s.setInput(slot[i], in); };
        for (int rep = 0; rep < kReps; ++rep) {
            ins->loadPreset(p); for (int i = 0; i < (int)(30 * sr / 1024) && !s.asleep(); ++i) s.render(L.data(), R.data(), 1024); s.render(L.data(), R.data(), 1024);
            for (int k = 0; k < 3; ++k) {
                for (int b = 0; b < len[k]; ++b) {
                    const auto t = Clock::now(); if (!b) { if (k == 0) for (int i = 0; i < 4; ++i) on(i); else if (k == 1) for (int i = 4; i < 10; ++i) on(i); } // the host starts the notes inside its block too
                    if (!b && k == 2) ins->loadPreset((p + 1) % kNumPresets); const auto u = k == 2 && !b ? Clock::now() : t; // a preset is loaded by the window's thread, not by the sound's
                    s.render(L.data(), R.data(), block); best[k][b] = std::min(best[k][b], std::chrono::duration<float, std::micro>(Clock::now() - u).count()); }
            }
            for (int i = 0; i < 10; ++i) if (slot[i] >= 0) s.noteOff(slot[i]);
        }
        for (int k = 0; k < 3; ++k) { std::vector<float> v = best[k]; const int at = (int)(std::max_element(v.begin(), v.end()) - v.begin()); const float top = v[at]; std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); printf("%d\t%.0f\t%.0f\t%d\t%s\t%s\n", k, top, v[v.size() / 2], at, kPresets[p].name, what[k]); }
    }
    return 0;
}
