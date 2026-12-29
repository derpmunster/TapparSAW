// Play on click (1.23): walks through all presets in the browser's order, clicking after a random .3 to 6 s, and counts the clicks at which the
// window's rule would have kept quiet although nobody holds a key: the old rule, `hearing() || !ringing()`.
//   g++ -std=c++17 -O2 -w -I. dev/bench/click123.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/click && /tmp/click
#include "engine/Instrument.h"
#include <algorithm>
#include <cstdio>
#include <thread>
#include <random>
using namespace engine;
int main() {
    const int parts = 4; std::vector<int> order; for (int i = 1; i < kNumPresets; ++i) order.push_back(i);
    std::sort(order.begin(), order.end(), [](int a, int b) { return strcasecmp(kPresets[a].name, kPresets[b].name) < 0; });
    int old[parts] = {}, now[parts] = {}, clicks[parts] = {}; double wait[parts] = {}; std::vector<std::thread> ts;
    for (int t = 0; t < parts; ++t) ts.emplace_back([&, t] {
        auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(48000); s.setTempo(130); s.setMulticore(false); VoiceInput d; d.velocity = .8f; d.gainL = d.gainR = .7f; s.setDeckInput(d);
        std::mt19937 r(7 + t); std::vector<float> L(256), R(256); const size_t n = order.size();
        for (size_t k = n * t / parts; k < n * (t + 1) / parts; ++k) { const int i = order[k], role = kPresets[i].category; in->loadPreset(i); ++clicks[t];
            const bool quiet = !(s.hearing() || !s.ringing()); old[t] += quiet; now[t] += s.played();
            const bool own = s.get(SeqOn) > .5f || s.chops().on; s.hear({{0, own ? 7.5 : role == 3 || role == 5 ? 7.5 : 3., role == 0 ? 36 : 60, .8f}});
            const double secs = std::uniform_real_distribution<>(.3, 6)(r); for (int b = 0; b < secs * 48000; b += 256) s.render(L.data(), R.data(), 256); }
    });
    for (auto& t : ts) t.join(); int o = 0, c = 0, w = 0; for (int t = 0; t < parts; ++t) { o += old[t]; w += now[t]; c += clicks[t]; }
    printf("%d of %d clicks would have been silent with the old rule (%.0f %%), %d with the new one\n", o, c, 100. * o / c, w);
}
