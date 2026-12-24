// What the synth's own limiter does to a loud chord, for every preset (1.17). Its gain follows each peak at once, so a chord far over 1.0 gets rough. The chord is one that people play: five keys at full velocity (HARD sets another one);
// two keys an octave apart where a preset builds the chord by itself (Stack) or plays a lick or a phrase; one key on basses and on presets that play one note at a time.
// It is played at the preset's level and 24 dB quieter, where the limiter does nothing: what is left after matching the levels is the limiter's work.
//   LONG=13 listens on for thirteen times as long and gives the worst of the thirteen pieces: a pattern's loudest step, or the top of a slow wave, may come seconds after the first note.
//   [HARD=0.8] [LONG=13] loud117 [names...]  ->  name | kind | keys | highest peak against 1.0 (dB) | rough: what the limiter adds to the first second (dB, ear-weighted) | down: how much it turns the chord down at most (dB)
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
constexpr int SR = 48000, PIECE = SR * 5 / 4; static const int N = PIECE * (std::getenv("LONG") ? std::max(1, std::atoi(std::getenv("LONG"))) : 1); static const float hard = std::getenv("HARD") ? (float)std::atof(std::getenv("HARD")) : 1.f;
static std::vector<int> keysOf(const Preset& q, int kind, const Synth& s) {
    bool stack = false; for (int p : {O1Stack, O2Stack, O3Stack}) stack |= toReal(p, s.get(p)) > .5f; const bool one = toReal(VMode, s.get(VMode)) > .5f; const std::string sub = q.sub ? q.sub : "";
    if (kind == 0) return {36}; if (one) return {60}; if (s.chops().on) return {57}; if (stack) return {57, 69}; if (kind == 2) return {57, 69}; return {45, 57, 60, 64, 69};
}
static std::vector<float> play(const std::string& v, float down, std::vector<int>& keys) {
    auto i = std::make_unique<Instrument>(); Synth& s = i->synth; const int p = versions::preset(v); s.setSampleRate(SR); s.setTempo(128); s.setMulticore(false); i->loadPreset(p); versions::put(s, v); keys = keysOf(kPresets[p], versions::kind(v), s);
    s.set(Volume, toNorm(Volume, toReal(Volume, s.get(Volume)) - down)); std::vector<float> o(2 * N); float l[256], r[256];
    for (int k = 0; k < 8; ++k) s.render(l, r, 256); // the volume knob has arrived
    for (int k : keys) { VoiceInput in; in.pitchCents = k * 100.f; in.velocity = hard; in.gainL = in.gainR = .15f + .65f * hard * hard; s.noteOn(in); }
    for (int t = 0; t < N; t += 256) { const int m = std::min(256, N - t); s.render(l, r, m); for (int k = 0; k < m; ++k) { o[2 * (t + k)] = l[k]; o[2 * (t + k) + 1] = r[k]; } } return o;
}
struct Ear { double z[4] = {}; double go(double x) { double y = 1.53512485958697 * x + z[0]; z[0] = -2.69169618940638 * x + 1.69065929318241 * y + z[1]; z[1] = 1.19839281085285 * x - .73248077421585 * y; double q = y + z[2]; z[2] = -2 * y + 1.99004745483398 * q + z[3]; z[3] = y - .99007225036621 * q; return q; } };
int main(int argc, char** argv) {
    std::vector<std::string> todo; if (argc > 1) for (int k = 1; k < argc; ++k) for (auto& v : versions::of(argv[k])) todo.push_back(v); else for (int p = 1; p < kNumPresets; ++p) for (auto& v : versions::of(kPresets[p].name)) todo.push_back(v);
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> th;
    for (unsigned t = 0; t < std::min(4u, std::thread::hardware_concurrency()); ++t) th.emplace_back([&] { for (size_t k; (k = next++) < todo.size();) {
        std::vector<int> keys; const auto a = play(todo[k], 0, keys), b = play(todo[k], 12, keys); double top = 0; for (float x : b) top = std::max(top, std::fabs((double)x)); const double up = std::pow(10., 12 / 20.);
        Ear ea[2], eb[2]; std::vector<double> A(a.size()), B(b.size()); for (size_t i = 0; i < a.size(); ++i) { A[i] = ea[i & 1].go(a[i]); B[i] = eb[i & 1].go(b[i] * up); }
        // the limiter's slow turning down is not roughness: levels are matched every 5 ms, and what is left inside them counts
        double err = 0, all = 0, least = 1, worst = 0, whole = 0; const size_t W = 2 * SR / 200; for (size_t i = 0; i + W <= A.size(); i += W) { if (i % (2 * (size_t)PIECE) == 0) { if (all > .02 * whole) worst = std::max(worst, err / (all + 1e-12)); whole = std::max(whole, all); err = all = 0; } double ab = 0, bb = 0, aa = 0; for (size_t j = i; j < i + W; ++j) { ab += A[j] * B[j]; bb += B[j] * B[j]; aa += A[j] * A[j]; } const double g = bb > 0 ? ab / bb : 1; if (aa > 1e-4 * W) least = std::min(least, g); for (size_t j = i; j < i + W; ++j) { const double d = A[j] - g * B[j]; err += d * d; } all += aa; } if (all > .02 * whole) worst = std::max(worst, err / (all + 1e-12));
        char line[240]; const int p = versions::preset(todo[k]); snprintf(line, sizeof line, "%s|%d|%d|%.1f|%.1f|%.1f", todo[k].c_str(), versions::kind(todo[k]), (int)keys.size(), 20 * std::log10(top * up + 1e-9), 10 * std::log10(worst + 1e-9), 20 * std::log10(least)); out[k] = line; } });
    for (auto& t : th) t.join(); for (auto& l : out) puts(l.c_str());
}
