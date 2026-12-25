// From key to key (1.17): does a melody jump in loudness between two keys that lie side by side? Every semitone of the range a kind of sound is played in,
// some notes each, the first third of a second. Waves, chorus, phaser, delay and hall are off, so that only the sound itself counts.
//   g++ -std=c++17 -O2 -w -I. dev/bench/neighbours117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/neighbours117
//   /tmp/neighbours117 4                               every synth sound, four notes a key (80 s each two notes on four cores)
//   SYNTHS117=dev/run-117/leads-one.txt /tmp/neighbours117 12 "Init@Tin Whistle"
// A line: name | kind | the largest step in dB (weighted like the ear) and the first key after it | the largest step of one group of partials, its key and the group (0 = the key's own tone, 1 = the octave over it).
// A sound of many detuned voices is never the same twice: with two notes a key 3 to 4 dB are chance, so what stands out is played again with twelve.
// In 1.17 no synth sound has a step of more than 3 dB but where the Low end changes its octave (B1).
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "dev/bench/versions117.h"
#include "engine/Maker.h"
#include "engine/WaveTable.h"
using namespace engine;

constexpr int kRate = 48000, kFrom = 2400, kLook = 16384, kGroups = 10;

static double middle(double a, double b, double c) { return std::max(std::min(a, b), std::min(std::max(a, b), c)); }

int main(int argc, char** argv) {
    const int takes = argc > 1 ? std::max(1, atoi(argv[1])) : 2; std::vector<std::string> todo(argv + std::min(argc, 2), argv + argc);
    if (todo.empty()) for (int p = 1; p < kNumPresets; ++p) { bool real = kPresets[p].category == KFx; for (auto& [knob, value] : kPresets[p].set) real |= knob == InsModel && value > .5f; if (!real) todo.push_back(kPresets[p].name); }
    std::vector<float> window(kLook); for (int i = 0; i < kLook; ++i) window[i] = .5f - .5f * std::cos(6.2831853f * i / kLook);
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) crew.emplace_back([&] {
        std::vector<float> L(kFrom + kLook), R(L); std::vector<std::complex<double>> f(kLook);
        for (size_t n; (n = next++) < todo.size();) {
            auto i = std::make_unique<Instrument>(); Synth& s = i->synth; s.setMulticore(false); s.setSampleRate(kRate); i->loadPreset(versions::preset(todo[n])); versions::put(s, todo[n]);
            const int kind = versions::kind(todo[n]), low = kind == KBass ? 28 : kind == KLead ? 48 : 40, high = kind == KBass ? 64 : kind == KLead ? 96 : 91; // E1 to E4, C3 to C7, E2 to G6
            s.set(SeqOn, 0); s.setChops(ChopSettings()); s.set(Variance, 0); s.setTempo(120); for (int p : {LPitch, LFilter, LPwm, FLfo, L2Amt, L2Amt2, L3Amt, L3Amt2}) s.set(p, toNorm(p, 0)); for (int p : {PhMix, ChMix, DlMix, RvMix}) s.set(p, 0);
            std::vector<std::vector<double>> loud(kGroups + 1, std::vector<double>(high - low + 1)); // one line for each group, then the whole
            for (int key = low; key <= high; ++key) {
                double sum[kGroups + 1] = {}; const double tone = 440 * std::exp2((key - 69) / 12.);
                for (int k = 0; k < takes; ++k) {
                    s.flush(); VoiceInput in; in.pitchCents = key * 100; in.velocity = .8f; in.gainL = in.gainR = .7f; const int v = s.noteOn(in); s.setInput(v, in);
                    std::fill(L.begin(), L.end(), 0.f); std::fill(R.begin(), R.end(), 0.f); for (int at = 0; at < (int)L.size(); at += 512) s.render(&L[at], &R[at], std::min(512, (int)L.size() - at)); s.noteOff(v);
                    for (int j = 0; j < kLook; ++j) f[j] = {L[kFrom + j] * window[j], R[kFrom + j] * window[j]};
                    fft(f, false);
                    for (int j = 1; j < kLook / 2; ++j) { const double hz = j * (double)kRate / kLook, x = std::norm(f[j]) + std::norm(f[kLook - j]), q = hz * hz, bright = q / 2.25e6, cut = q / (q + 3600);
                        sum[std::clamp((int)std::floor(std::log2(hz / tone) + 2.5), 0, kGroups - 1)] += x; sum[kGroups] += x * cut * cut * (1 + 2.5 * bright * bright) / (1 + bright * bright); } } // roughly the weight of LUFS
                for (int g = 0; g <= kGroups; ++g) loud[g][key - low] = 10 * std::log10(sum[g] / takes / kLook + 1e-9); }
            struct Step { double db = 0; int key = 0, group = 0; } whole, part; // the middle one of three keys on each side, and the two keys themselves: the smaller difference counts
            for (int g = 0; g <= kGroups; ++g) for (int k = 3; k + 2 <= high - low; ++k) {
                auto side = [&](int line, int from) { return middle(loud[line][from], loud[line][from + 1], loud[line][from + 2]); };
                const double before = side(g, k - 3), after = side(g, k), over = after - before, next = loud[g][k] - loud[g][k - 1]; if (over * next <= 0) continue;
                if (g < kGroups && std::max(before, after) < std::max(side(kGroups, k - 3), side(kGroups, k)) - 14) continue; // too soft to matter
                const double step = std::fabs(over) < std::fabs(next) ? over : next; Step& most = g == kGroups ? whole : part; if (std::fabs(step) > std::fabs(most.db)) most = {step, low + k, g - 2}; }
            char line[240]; snprintf(line, sizeof line, "%s|%d|%.1f %d|%.1f %d %d", todo[n].c_str(), kind, whole.db, whole.key, part.db, part.key, part.group); out[n] = line; } });
    for (auto& t : crew) t.join(); for (const auto& l : out) puts(l.c_str());
}
