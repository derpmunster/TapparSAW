// How much a pattern changes from bar to bar (1.17): "still too monotonous" was the owner's word for one that repeats the same bar.
// Every preset with a pattern or an arpeggio of its own (no real instruments, no phrases) plays one held key, or a chord for an arpeggio, for eight bars at 126 while the song runs.
//   patterns117 [names...]  ->  name | kind | arp | rate | steps | fill | octaves: how far the brightness travels over the eight bars | banddb: how far the half-octave bands do, on average | loud | hz: how bright the first bar is
// Brightness is the middle of the spectrum weighted towards the treble. Versions as in versions117.h.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
constexpr int SR = 48000, N = 2048, BANDS = 20, BARS = 8; constexpr double BPM = 126;
using Cx = std::complex<float>;
static void fft(std::vector<Cx>& a) {
    const int n = (int)a.size();
    for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (int len = 2; len <= n; len <<= 1) {
        const Cx turn = std::polar(1.f, -6.2831853f / len);
        for (int i = 0; i < n; i += len) { Cx w(1); for (int k = 0; k < len / 2; ++k, w *= turn) { const Cx u = a[i + k], v = a[i + k + len / 2] * w; a[i + k] = u + v; a[i + k + len / 2] = u - v; } }
    }
}
static std::string look(const std::string& v) {
    const int p = versions::preset(v), kind = versions::kind(v); auto in = std::make_unique<Instrument>(); Synth& s = in->synth;
    s.setSampleRate(SR); s.setTempo(BPM); s.setMulticore(false); in->loadPreset(p); versions::put(s, v);
    if (s.get(InsModel) > 0 || s.get(SeqOn) < .5f || s.chops().on) return "";
    const bool arp = s.get(SeqMode) > .5f;
    for (float key : kind == 0 ? std::vector<float>{36} : arp ? std::vector<float>{57, 60, 64, 69} : std::vector<float>{57}) { VoiceInput n; n.pitchCents = key * 100; n.gainL = n.gainR = .5f; n.velocity = .78f; s.noteOn(n); }
    const int bar = (int)(4 * 60 / BPM * SR); std::vector<float> x; x.reserve(bar * (BARS + 1) + 128); float l[128], r[128]; double beat = 0;
    while ((int)x.size() < bar * (BARS + 1)) { s.setTransport(true, beat); s.render(l, r, 128); beat += 128. / SR * BPM / 60; for (int i = 0; i < 128; ++i) x.push_back(.5f * (l[i] + r[i])); }
    double bright[BARS], loud[BARS], band[BARS][BANDS] = {};
    for (int b = 0; b < BARS; ++b) { // the first bar is left out: the filter and the hall settle in it
        std::vector<double> P(N / 2, 0); std::vector<Cx> f(N);
        for (int a = (b + 1) * bar; a + N <= (b + 2) * bar; a += N / 2) { for (int i = 0; i < N; ++i) f[i] = x[a + i] * (.5f - .5f * std::cos(6.2831853f * i / N)); fft(f); for (int i = 1; i < N / 2; ++i) P[i] += std::norm(f[i]); }
        double w = 0, m = 0, e = 0;
        for (int i = 2; i < N / 2; ++i) { const double hz = (double)i * SR / N; w += P[i] * hz; m += P[i] * hz * std::log2(hz); e += P[i]; if (const int o = (int)(2 * std::log2(hz / 40)); o >= 0) band[b][std::min(o, BANDS - 1)] += P[i]; }
        bright[b] = m / w; loud[b] = 10 * std::log10(e + 1e-12);
    }
    double most = 0, sum = 0; int n = 0; for (auto& b : band) for (double e : b) most = std::max(most, e);
    for (int o = 0; o < BANDS; ++o) { double lo = 1e9, hi = -1e9; for (auto& b : band) { const double d = 10 * std::log10(b[o] + most * 1e-10); lo = std::min(lo, d); hi = std::max(hi, d); } if (hi > 10 * std::log10(most) - 40) { sum += hi - lo; ++n; } } // bands that can be heard
    auto range = [](const double* v) { return *std::max_element(v, v + BARS) - *std::min_element(v, v + BARS); };
    char line[300]; std::snprintf(line, sizeof line, "%s|%d|%d|%d|%d|%d|%.2f|%.1f|%.1f|%.0f", v.c_str(), kind, (int)arp, (int)toReal(SeqRate, s.get(SeqRate)), (int)toReal(SeqSteps, s.get(SeqSteps)), (int)toReal(SeqFill, s.get(SeqFill)), range(bright), sum / std::max(1, n), range(loud), std::exp2(bright[0]));
    return line;
}
int main(int argc, char** argv) {
    std::vector<std::string> todo; for (int i = 1; i < argc; ++i) for (auto& v : versions::of(argv[i])) todo.push_back(v);
    if (argc < 2) for (int p = 0; p < kNumPresets; ++p) todo.push_back(kPresets[p].name);
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) crew.emplace_back([&] { for (size_t k; (k = next++) < todo.size();) out[k] = look(todo[k]); });
    for (auto& t : crew) t.join(); puts("name|kind|arp|rate|steps|fill|octaves|banddb|loud|hz"); for (auto& l : out) if (!l.empty()) puts(l.c_str());
}
