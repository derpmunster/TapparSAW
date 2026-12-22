// How loud every Guitars preset is at its loudest 400 ms (K-weighted), for keeping presets where they were when the strings change
// (1.14): built and run in the old tree and in the new one, the difference is what a trim has to take back. A chord (E2 E3 E4, a bass an
// octave down) for a sound that plays chords, A4 for one that plays a line; three strokes each, since no two notes are alike.
//   g++ -std=c++17 -O2 -w -I. dev/bench/gmoment.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/gmoment && /tmp/gmoment
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct K { double b[2][3] = {{1.53512485958697, -2.69169618940638, 1.19839281085285}, {1, -2, 1}}, a[2][2] = {{-1.69065929318241, .73248077421585}, {-1.99004745483398, .99007225036621}}, z[2][2] = {};
    double run(double x) { for (int k = 0; k < 2; ++k) { const double y = b[k][0] * x + z[k][0]; z[k][0] = b[k][1] * x - a[k][0] * y + z[k][1]; z[k][1] = b[k][2] * x - a[k][1] * y; x = y; } return x; } };
int main() {
    std::vector<int> list; for (int p = 0; p < kNumPresets; ++p) if (kPresets[p].sub && !std::strcmp(kPresets[p].sub, "Guitars")) list.push_back(p);
    std::vector<std::string> out(list.size()); std::atomic<int> next{0}; std::vector<std::thread> crew;
    for (int t = 0; t < 3; ++t) crew.emplace_back([&] { for (int q; (q = next++) < (int)list.size();) {
        const int p = list[q]; double mean = 0, pk = 0; auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); s.setTempo(120); i->loadPreset(p); s.set(SeqOn, 0);
        const bool bass = toReal(O1Oct, s.get(O1Oct)) < 1.5f, line = (int)std::lround(toReal(VMode, s.get(VMode))) != 0;
        for (int stroke = 0; stroke < 3; ++stroke) {
            std::vector<float> L(48000), R(L); std::vector<int> ids; VoiceInput v; v.gainL = v.gainR = .7f; v.velocity = .85f; const std::vector<int> notes = line ? std::vector<int>{bass ? 45 : 69} : bass ? std::vector<int>{28, 40, 52} : std::vector<int>{40, 52, 64};
            for (int n : notes) { v.pitchCents = 100.f * n; ids.push_back(s.noteOn(v)); } for (size_t k = 0; k < L.size(); k += 480) s.render(&L[k], &R[k], 480);
            K kl, kr; std::vector<double> e(L.size() / 480); for (size_t k = 0; k < L.size(); ++k) { const double l = kl.run(L[k]), r = kr.run(R[k]); e[k / 480] += .5 * (l * l + r * r) / 480; pk = std::max(pk, (double)std::max(std::fabs(L[k]), std::fabs(R[k]))); }
            double top = 0; for (size_t k = 0; k + 40 <= e.size(); ++k) { double m = 0; for (int j = 0; j < 40; ++j) m += e[k + j] / 40; top = std::max(top, m); } mean += top / 3;
            for (int id : ids) s.noteOff(id); std::vector<float> a(48000), b(48000); for (size_t k = 0; k < a.size(); k += 480) s.render(&a[k], &b[k], 480); }
        char l[160]; std::snprintf(l, sizeof l, "%-28s peak %.2f  loud %6.1f dB  trim %+5.1f  model %d  amp %d", kPresets[p].name, pk, 10 * std::log10(mean + 1e-12), kPresets[p].trimDb, (int)std::lround(toReal(InsModel, s.get(InsModel))), toReal(DistMix, s.get(DistMix)) > .01f ? (int)std::lround(toReal(DistType, s.get(DistType))) : -1); out[q] = l; } });
    for (auto& t : crew) t.join(); for (auto& l : out) std::puts(l.c_str());
}
