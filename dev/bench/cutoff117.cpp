// The cutoff knob across presets and their other versions (1.17), measured as dev/bench/sweep15.cpp does: how far down the knob goes before
// the sound loses 12 dB, how far up before it is twice as bright, the largest loudness step of 0.05 on the way, and where the knob stands.
// The owner's rule: every preset has a wide useful range of its cutoff. Arguments: names of presets; versions as in versions117.h.
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
static void hear(const std::string& v, float knob, double& loud, double& bright, float* own = nullptr) {
    auto ins = std::make_unique<Instrument>(); Synth& s = ins->synth; const int p = versions::preset(v), kind = kPresets[p].category; ins->loadPreset(p); versions::put(s, v); s.setMulticore(false); s.setSampleRate(48000); s.setTempo(124); if (own) *own = s.get(Cutoff); else s.set(Cutoff, knob);
    const bool seq = s.get(SeqOn) > .5f, one = kind == 0 || kind == 2 || kind == 5; const size_t n = 48000 / 256 * 256 * (seq ? 2 : 1); std::vector<float> L(n), R(n); VoiceInput in; in.velocity = .78f;
    for (int st : {0, 3, 7}) { if (st && one) break; in.pitchCents = 100.f * ((kind == 0 ? 36 : 60) + st); in.gainL = in.gainR = one ? .7f : .45f; s.noteOn(in); }
    for (size_t k = 0; k < n; k += 256) s.render(&L[k], &R[k], 256);
    double e = 0, d = 0, x0 = 0; for (size_t i = n / 8; i < n; ++i) { const double m = .5 * (L[i] + R[i]); e += m * m; d += (m - x0) * (m - x0); x0 = m; }
    loud = 10 * std::log10(e / (n * 7 / 8) + 1e-12); bright = e > 0 ? 48000 / 6.2832 * 2 * std::asin(std::min(1., .5 * std::sqrt(d / e))) : 0;
}
int main(int argc, char** argv) {
    std::vector<std::string> todo; for (int i = 1; i < argc; ++i) for (auto& v : versions::of(argv[i])) todo.push_back(v); std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> th;
    for (unsigned t = 0; t < std::min(4u, std::thread::hardware_concurrency()); ++t) th.emplace_back([&] { for (size_t k; (k = next++) < todo.size();) { const std::string& v = todo[k]; float own; double l0, b0, down = 0, up = 0, jump = 0; hear(v, 0, l0, b0, &own); bool found = false; double last = l0;
        for (int s = 1; s <= 8 && !found; ++s) { const float x = own - .05f * s; if (x < 0) { down = own; found = true; break; } double l, b; hear(v, x, l, b); jump = std::max(jump, std::fabs(l - last)); last = l; if (l < l0 - 12) { down = .05 * s; found = true; } } if (!found) down = .4;
        found = false; last = l0; for (int s = 1; s <= 8 && !found; ++s) { const float x = own + .05f * s; if (x > 1) { up = 1 - own; found = true; break; } double l, b; hear(v, x, l, b); jump = std::max(jump, std::fabs(l - last)); last = l; if (b > 2 * b0) { up = .05 * s; found = true; } } if (!found) up = .4;
        char line[200]; snprintf(line, sizeof line, "%-30s down %.2f  up %.2f  step %.1f dB  at %.0f Hz", v.c_str(), down, up, jump, toReal(Cutoff, own)); out[k] = line; } });
    for (auto& t : th) t.join(); for (auto& l : out) puts(l.c_str());
}
