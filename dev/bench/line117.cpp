// Is every preset the same whatever block the host asks for (1.17)? A line of notes with accents and overlaps, chords, bend, wheel and pedal, each event at a multiple of 2,048 samples, played in blocks of 128, 512 and 2,048.
//   line117 [0 to 4]  ->  loudest difference in any 10 ms (dB): 2,048 against 128 | 512 against 128 | where (in blocks of 2,048) | the whole difference (dB) | voice mode | kind | name
//   0 overlapping notes, soft and hard; 1 chords struck at once; 2 bend, wheel, pedal; 3 and 4: 0 and 1 with the presets' own patterns and licks. 7 to 18 s each.
//   g++ -std=c++17 -O2 -w -I. dev/bench/line117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -march=native -lpthread -o /tmp/line117
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Ev { int at; int what; int key; float x; }; // what: 0 on, 1 off, 2 bend, 3 wheel, 4 pedal
int main(int argc, char** argv) { const int kind = argc > 1 ? atoi(argv[1]) : 0; std::vector<Ev> ev;
    if (kind == 0 || kind == 3) ev = {{0, 0, 57, .5f}, {4, 0, 64, 1.f}, {5, 1, 57, 0}, {8, 0, 60, .4f}, {9, 1, 64, 0}, {11, 1, 60, 0}, {12, 0, 57, 1}, {14, 0, 69, .3f}, {16, 0, 57 + 7, .9f}, {18, 1, 57, 0}, {18, 1, 69, 0}, {20, 1, 64, 0}, {21, 0, 45, 1}, {22, 1, 45, 0}}; // overlapping notes, soft and hard
    if (kind == 1 || kind == 4) ev = {{0, 0, 57, .8f}, {0, 0, 64, .8f}, {4, 1, 57, 0}, {4, 1, 64, 0}, {5, 0, 60, .8f}, {8, 1, 60, 0}, {9, 0, 57, .8f}, {9, 0, 60, .8f}, {9, 0, 64, .8f}, {16, 1, 57, 0}, {16, 1, 60, 0}, {16, 1, 64, 0}};
    if (kind == 2) ev = {{0, 0, 57, .8f}, {3, 2, 0, 1}, {6, 2, 0, 0}, {8, 3, 0, 1}, {12, 3, 0, 0}, {14, 4, 0, 1}, {15, 1, 57, 0}, {18, 4, 0, 0}};
    std::vector<std::string> out(kNumPresets); std::atomic<int> next{1}; std::vector<std::thread> th; const int sizes[3] = {128, 512, 2048};
    for (int t = 0; t < 4; ++t) th.emplace_back([&] { for (int p; (p = next++) < kNumPresets;) { if (kind >= 3) { auto j = std::make_unique<Instrument>(); j->loadPreset(p); if (toReal(SeqOn, j->synth.get(SeqOn)) < .5f && !j->synth.chops().on) continue; } std::vector<float> x[3];
        for (int w = 0; w < 3; ++w) { auto i = std::make_unique<Instrument>(); Synth& s = i->synth; s.setSampleRate(48000); s.setTempo(128); s.setMulticore(false); i->loadPreset(p); if (kind < 3) { s.setChops(ChopSettings()); s.set(SeqOn, 0); } float l[2048], r[2048]; for (int k = 0; k < 5; ++k) s.render(l, r, 2048); int id[128]; std::fill(id, id + 128, -1); size_t e = 0;
            for (int b = 0; b < 26; ++b) { for (; e < ev.size() && ev[e].at == b; ++e) { const Ev& q = ev[e]; const int key = q.key - (kPresets[p].category == 0 ? 21 : 0); if (q.what == 0) { VoiceInput in; in.pitchCents = key * 100.f; in.velocity = q.x; in.gainL = in.gainR = .15f + .65f * q.x * q.x; id[key] = s.noteOn(in); } else if (q.what == 1) { if (id[key] >= 0) s.noteOff(id[key]); } else if (q.what == 2) s.setBend(q.x); else if (q.what == 3) s.setWheel(q.x); else s.setPedal(q.x > .5f); }
                for (int at = 0; at < 2048; at += sizes[w]) { s.render(l, r, sizes[w]); for (int k = 0; k < sizes[w]; ++k) x[w].push_back(l[k] + r[k]); } } }
        double worst[2] = {}; int where[2] = {}; double whole = 1e-9; for (float v : x[0]) whole = std::max(whole, (double)std::fabs(v)); for (int w = 1; w < 3; ++w) for (size_t k = 0; k + 480 <= x[0].size(); k += 240) { double a = 0, b = 0; for (int q = 0; q < 480; ++q) { a += x[0][k + q] * x[0][k + q]; b += x[w][k + q] * x[w][k + q]; } const double floor = whole * whole * 480 * 1e-4; const double d = std::fabs(10 * std::log10((a + floor) / (b + floor))); if (d > worst[w - 1]) { worst[w - 1] = d; where[w - 1] = (int)k; } }
        double e = 0, d = 0; for (size_t k = 0; k < x[0].size(); ++k) { e += x[0][k] * x[0][k]; d += (x[0][k] - x[2][k]) * (x[0][k] - x[2][k]); }
        auto j = std::make_unique<Instrument>(); j->loadPreset(p); char line[200]; snprintf(line, sizeof line, "%5.1f\t%5.1f\t%.2f\t%6.1f\t%d\t%d\t%s", worst[1], worst[0], where[1] / 2048., 10 * std::log10(d / e + 1e-20), (int)toReal(VMode, j->synth.get(VMode)), kPresets[p].category, kPresets[p].name); out[p] = line; } });
    for (auto& t : th) t.join(); for (auto& l : out) if (!l.empty()) puts(l.c_str());
}
