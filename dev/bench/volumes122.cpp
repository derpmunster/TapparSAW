// How loud every preset is, as a player meets it while browsing: single keys in the register its kind is played in, and a chord, with the preset's own effects on.
// Loudness is BS.1770's ear weighting over the loudest 400 ms (momentary) and over the loudest 1.6 s, in LUFS; each number is the mean of its keys.
//   volumes122 [names or versions...]  ->  category|name|group|kind of play|InsModel|one key at velocity .5, .8, 1 (400 ms)|.8 (1.6 s)|chord at .8 (400 ms, 1.6 s)|peak of that chord in dB
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Maker.h"
#include "dev/bench/versions117.h"
using namespace engine;
constexpr int SR = 48000;
struct Ear { double z[4] = {}; double go(double x) { double y = 1.53512485958697 * x + z[0]; z[0] = -2.69169618940638 * x + 1.69065929318241 * y + z[1]; z[1] = 1.19839281085285 * x - .73248077421585 * y; double q = y + z[2]; z[2] = -2 * y + 1.99004745483398 * q + z[3]; z[3] = y - .99007225036621 * q; return q; } };
struct Loud { double shortest, longer, peak; };
static Loud play(const std::string& v, const std::vector<int>& keys, float hard) {
    auto i = std::make_unique<Instrument>(); Synth& s = i->synth; const int p = versions::preset(v), N = SR * 4; s.setSampleRate(SR); s.setTempo(126); s.setMulticore(false); i->loadPreset(p); versions::put(s, v); float l[256], r[256]; for (int k = 0; k < 8; ++k) s.render(l, r, 256);
    for (int k : keys) { VoiceInput in; in.pitchCents = k * 100.f; in.velocity = hard; in.gainL = in.gainR = .15f + .65f * hard * hard; s.noteOn(in); }
    Ear a, b; std::vector<double> sum(1, 0.); double run = 0, peak = 1e-9; for (int t = 0; t < N; t += 256) { const int m = std::min(256, N - t); s.render(l, r, m); for (int k = 0; k < m; ++k) { const double x = a.go(l[k]), y = b.go(r[k]); run += x * x + y * y; peak = std::max({peak, (double)std::fabs(l[k]), (double)std::fabs(r[k])}); } sum.push_back(run); }
    auto top = [&](double sec) { const size_t w = (size_t)(sec * SR / 256); double best = 0; for (size_t k = w; k < sum.size(); ++k) best = std::max(best, sum[k] - sum[k - w]); return -.691 + 10 * std::log10(best / (w * 256) + 1e-12); };
    return {top(.4), top(1.6), 20 * std::log10(peak)};
}
int main(int argc, char** argv) {
    std::vector<std::string> todo; if (argc > 1) for (int k = 1; k < argc; ++k) for (auto& v : versions::of(argv[k])) todo.push_back(v); else for (int p = 1; p < kNumPresets; ++p) todo.push_back(kPresets[p].name);
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> t;
    for (int k = 0; k < 4; ++k) t.emplace_back([&] { for (size_t n; (n = next++) < todo.size();) {
        const std::string& v = todo[n]; const int p = versions::preset(v), kind = versions::kind(v); const Preset& q = kPresets[p]; auto i = std::make_unique<Instrument>(); i->loadPreset(p); Synth& s = i->synth; versions::put(s, v);
        const bool one = toReal(VMode, s.get(VMode)) > .5f, phrase = s.chops().on; bool stack = false; for (int w : {O1Stack, O2Stack, O3Stack}) stack |= toReal(w, s.get(w)) > .5f;
        const std::vector<int> keys = kind == KBass ? std::vector<int>{36, 43} : std::vector<int>{57, 64}; const std::vector<int> chord = kind == KBass || one || phrase || stack ? std::vector<int>{keys[0]} : std::vector<int>{48, 60, 64, 67};
        double g[4] = {}; for (int k : keys) { g[0] += play(v, {k}, .5f).shortest / keys.size(); const Loud m = play(v, {k}, .8f); g[1] += m.shortest / keys.size(); g[3] += m.longer / keys.size(); g[2] += play(v, {k}, 1.f).shortest / keys.size(); } const Loud c = play(v, chord, .8f);
        char line[400]; std::snprintf(line, sizeof line, "%d|%s|%s|%s|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f", kind, v.c_str(), q.sub ? q.sub : "", phrase ? "phrase" : q.sequence ? "pattern" : one ? "mono" : stack ? "stack" : "poly", (int)toReal(InsModel, s.get(InsModel)), g[0], g[1], g[2], g[3], c.shortest, c.longer, c.peak); out[n] = line; } });
    for (auto& x : t) x.join(); for (auto& l : out) puts(l.c_str());
}
