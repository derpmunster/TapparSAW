// An acoustic piano with Chime at 0 against 100 %: how much the loudness changes, so that Trim can make up for it, and what of the high overtones is left a second
// after a hard stroke. One preset name a line on the standard input. Build from the root: g++ -std=c++17 -O2 -w -I. dev/bench/chime121.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread
#include <atomic>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Heard { double loud, late; }; // the loudest half second as an ear weighs it; over 1.8 kHz against under it, from 1 to 1.4 s
static Heard hear(int preset, float ring, std::initializer_list<int> keys, float vel) {
    auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(48000); s.setMulticore(false); in->loadPreset(preset); s.set(Ring, ring);
    ChopSettings c = s.chops(); c.on = 0; s.setChops(c); VoiceInput v; v.velocity = vel; v.gainL = v.gainR = vel; for (int k : keys) { v.pitchCents = 100.f * k; s.noteOn(v); }
    std::vector<float> L(67200), R(L); s.render(L.data(), R.data(), (int)L.size()); std::vector<double> w(L.size()); double low = 0, high = 0;
    for (auto* b : {&L, &R}) { double h = 0, sl = 0, a = 0, a2 = 0; for (size_t k = 0; k < L.size(); ++k) { const double x = (*b)[k]; h += (x - h) * .0095; const double y = x - h; sl += (y - sl) * .18; const double z = y + .6 * (y - sl); w[k] += z * z;
        a += (x - a) * .21; a2 += (a - a2) * .21; if (k >= 48000) { low += a2 * a2; high += (x - a2) * (x - a2); } } }
    double e = 0, best = 0; for (size_t k = 0; k < w.size(); ++k) { e += w[k]; if (k >= 24000) e -= w[k - 24000]; best = std::max(best, e); }
    return {10 * std::log10(best / 24000 + 1e-12), 10 * std::log10(high / low + 1e-12)};
}
int main() {
    std::vector<std::string> names; for (std::string l; std::getline(std::cin, l);) if (!l.empty()) names.push_back(l);
    std::vector<std::string> out(names.size()); std::atomic<size_t> next{0}; std::vector<std::thread> t;
    for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); ++k) t.emplace_back([&] { for (size_t n; (n = next++) < names.size();) {
        int p = 0; for (int i = 1; i < kNumPresets; ++i) if (names[n] == kPresets[i].name) p = i; if (!p) { out[n] = names[n] + ": no such preset"; continue; }
        double loud = 0, late[2] = {}; int c = 0; for (float vel : {.5f, .75f, .95f}) for (auto keys : {std::initializer_list<int>{48, 55, 60}, {60, 64, 67}, {72}, {79}, {57, 69, 76}}) { const Heard a = hear(p, 1, keys, vel), b = hear(p, 0, keys, vel); loud += b.loud - a.loud; late[0] += a.late; late[1] += b.late; ++c; }
        char line[200]; std::snprintf(line, sizeof line, "%s|%.2f|%.1f|%.1f|%.2f|%.2f", names[n].c_str(), loud / c, late[0] / c, late[1] / c, kPresets[p].trimDb, kPresets[p].trimDb - loud / c); out[n] = line; } });
    for (auto& x : t) x.join(); puts("preset|louder with Chime at 0, dB|high against low after a second, 100 %|0 %|Trim|Trim that keeps it as loud"); for (auto& l : out) puts(l.c_str());
}
