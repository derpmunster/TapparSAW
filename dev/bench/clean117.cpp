// What the owner has called a fault in a sound (1.17, their notes on the listening page), looked for in every synth preset:
//   grit    "distortion clicks/noise especially when at a lower cutoff": the knob turned down by 2 octaves, eight short notes; the loudest millisecond over 4 kHz against the level of the notes (dB),
//           then the same with every drive off, then what the drives add
//   leak    the same place, a held note: what is left over 5 kHz against the whole note with the knob where the preset has it (dB; -99 where the filter is no low-pass). Noise or Morph beside the filter shows here
//   stop    the loudest millisecond over 5 kHz in the 8 ms after a note is let go, against the loudest one in the 60 ms before (dB): a click at the end
//   gap     presets with a pattern: how far the sound falls just before the next step, for steps that are not slid into and follow a sounding one (dB, the middle one), and the share of steps that rest
//   clean117 [names...]     versions as in versions117.h; presets with a real instrument are left out
#include <algorithm>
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
constexpr int SR = 48000;
struct HP { double z1 = 0, z2 = 0, y1 = 0, y2 = 0, b0, b1, b2, a1, a2; HP(double f, double q) { const double w = 6.283185307 * f / SR, a = std::sin(w) / (2 * q), c = std::cos(w), n = 1 + a; b0 = (1 + c) / 2 / n; b1 = -(1 + c) / n; b2 = b0; a1 = -2 * c / n; a2 = (1 - a) / n; }
    double go(double x) { const double y = b0 * x + b1 * z1 + b2 * z2 - a1 * y1 - a2 * y2; z2 = z1; z1 = x; y2 = y1; y1 = y; return y; } };
static std::vector<float> high(const std::vector<float>& x, double f) { HP a(f, .5176), b(f, .7071), c(f, 1.9319); std::vector<float> o(x.size()); for (size_t i = 0; i < x.size(); ++i) o[i] = (float)c.go(b.go(a.go(x[i]))); return o; } // 36 dB an octave
static double power(const std::vector<float>& x, size_t a, size_t b) { double e = 0; b = std::min(b, x.size()); for (size_t i = a; i < b; ++i) e += (double)x[i] * x[i]; return e / std::max<size_t>(1, b - a) + 1e-14; }
static double loudest(const std::vector<float>& x, size_t a, size_t b) { double m = 1e-14; for (size_t i = a; i + 48 <= std::min(b, x.size()); i += 24) m = std::max(m, power(x, i, i + 48)); return m; }
static double dB(double r) { return 10 * std::log10(r); }
struct Play { std::unique_ptr<Instrument> ins; std::vector<float> x;
    Play(int p, const std::string& v) : ins(std::make_unique<Instrument>()) { Synth& s = ins->synth; s.setSampleRate(SR); s.setTempo(128); s.setMulticore(false); ins->loadPreset(p); versions::put(s, v); for (int m : {DlMix, RvMix}) s.set(m, 0.f); }
    void run(double sec) { int n = (int)std::lround(sec * SR); float l[64], r[64]; while (n > 0) { const int m = std::min(n, 64); ins->synth.render(l, r, m); for (int i = 0; i < m; ++i) x.push_back(.5f * (l[i] + r[i])); n -= m; } }
    int on(float key, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return ins->synth.noteOn(v); } };
int main(int argc, char** argv) {
    std::vector<std::string> todo; for (int i = 1; i < argc; ++i) for (auto& v : versions::of(argv[i])) todo.push_back(v);
    if (argc < 2) for (int p = 0; p < kNumPresets; ++p) todo.push_back(kPresets[p].name);
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> th;
    for (unsigned t = 0; t < std::min(4u, std::max(1u, std::thread::hardware_concurrency())); ++t) th.emplace_back([&] { for (size_t k; (k = next++) < todo.size();) {
        const std::string& v = todo[k]; const int p = versions::preset(v), kind = versions::kind(v); { Play a(p, v); if (a.ins->synth.get(InsModel) > 0) continue; }
        const std::vector<float> keys = kind == 0 ? std::vector<float>{36} : kind == 2 || kind == 5 ? std::vector<float>{69} : std::vector<float>{57, 60, 64}; bool seq; { Play a(p, v); seq = a.ins->synth.get(SeqOn) > .5f; }
        double grit[2], leak = -99, own; { Play a(p, v); a.ins->synth.set(SeqOn, 0.f); for (float key : keys) a.on(key, .78f); a.run(1.5); own = power(a.x, SR / 50, a.x.size()); } for (int clean = 0; clean < 2; ++clean) { // the knob two octaves lower; clean: no drive anywhere
            Play a(p, v); Synth& s = a.ins->synth; s.set(SeqOn, 0.f); s.set(Cutoff, std::max(0.f, s.get(Cutoff) - .2f)); if (clean) { s.set(DistMix, 0.f); s.set(FDrive, 0.f); for (int to : {L2To, L3To, L2To2, L3To2}) if ((int)toReal(to, s.get(to)) == 6) s.set(to, 0.f); }
            a.run(.02); for (int i = 0; i < 8; ++i) { std::vector<int> n; for (float key : keys) n.push_back(a.on(key, i % 4 == 0 ? 1.f : .7f)); a.run(.12); for (int h : n) s.noteOff(h); a.run(.12); }
            const size_t end = a.x.size(); auto h = high(a.x, 4000); grit[clean] = dB(loudest(h, 0, end) / power(a.x, 960, end));
            static const bool low[20] = {1, 1, 0, 0, 1, 1, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0, 0, 0, 0, 1}; if (!clean && low[(int)toReal(FType, s.get(FType))]) { a.run(1.5); const size_t from = a.x.size(); std::vector<int> n; for (float key : keys) n.push_back(a.on(key, .78f)); a.run(1.5); auto g = high(a.x, 5000); leak = dB(power(g, from + SR / 2, a.x.size()) / own); } }
        double stop = -99; { Play a(p, v); Synth& s = a.ins->synth; s.set(SeqOn, 0.f); a.run(.02); std::vector<int> n; for (float key : keys) n.push_back(a.on(key, .78f)); a.run(.5); const size_t off = a.x.size(); for (int h : n) s.noteOff(h); a.run(.1); auto h = high(a.x, 5000); const double lev = power(a.x, off - 2880, off), b = loudest(h, off - 2880, off - 48), c = loudest(h, off, off + 384); stop = lev > 1e-9 && dB(c / lev) > -45 ? dB(c / b) : -99; }
        double gap = 0; float rests = 0; if (seq) { Play a(p, v); Synth& s = a.ins->synth; const int len = std::clamp((int)std::lround(toReal(SeqSteps, s.get(SeqSteps))), 1, 64); static const double per[6] = {1, 2, 3, 4, 6, 8}; const double step = 60. / 128 / per[(int)toReal(SeqRate, s.get(SeqRate))];
            const size_t from = 0; for (float key : keys) a.on(key, .78f); a.run(step * len * 2 + .05); std::vector<double> g; auto cell = [&](int i) { return s.step(((i % len) + len) % len); };
            for (int i = 0; i < len; ++i) rests += !cell(i).on; rests /= len;
            for (int i = len; i < 2 * len; ++i) { if (!cell(i).on || cell(i).slide || !cell(i - 1).on) continue; const size_t at = from + (size_t)(i * step * SR); double top = 1e-14, low = 1; for (size_t j = at - (size_t)(step * SR); j + 192 < at; j += 96) top = std::max(top, power(a.x, j, j + 192)); for (size_t j = at - 720; j + 192 < at + 96; j += 48) low = std::min(low, power(a.x, j, j + 192)); g.push_back(dB(low / top)); }
            if (!g.empty()) { std::nth_element(g.begin(), g.begin() + g.size() / 2, g.end()); gap = g[g.size() / 2]; } }
        char line[300]; snprintf(line, sizeof line, "%s|%d|%d|%.1f|%.1f|%.1f|%.1f|%.1f|%.1f|%.2f", v.c_str(), kind, (int)seq, grit[0], grit[1], grit[0] - grit[1], leak, stop, gap, rests); out[k] = line; } });
    for (auto& t : th) t.join(); puts("name|kind|sequence|grit|clean|added|leak|stop|gap|rests"); for (auto& l : out) if (!l.empty()) puts(l.c_str());
}
