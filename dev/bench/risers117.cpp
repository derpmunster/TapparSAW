// Does a riser land on the bar (1.17)? One key held for `bars` bars at each tempo, and how loud and how bright the sound is in every half bar.
//   risers117 <bars> <tempo,tempo,...> names...   ->   name | bpm | when it is within 1.5 dB of its loudest, in bars | when within a sixth of an octave of its brightest | rise in dB | rise in octaves | loudest sample | dB per half bar | octaves over 100 Hz per half bar
// Brightness is the middle of the spectrum weighted towards the treble. Versions as in versions117.h.
#include <algorithm>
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
constexpr int SR = 48000, N = 4096;
using Cx = std::complex<float>;
static void fft(std::vector<Cx>& a) {
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (int len = 2; len <= N; len <<= 1) { const Cx turn = std::polar(1.f, -6.2831853f / len);
        for (int i = 0; i < N; i += len) { Cx w(1); for (int k = 0; k < len / 2; ++k, w *= turn) { const Cx u = a[i + k], v = a[i + k + len / 2] * w; a[i + k] = u + v; a[i + k + len / 2] = u - v; } } }
}
static std::string look(const std::string& v, int bars, double bpm) {
    const int p = versions::preset(v), kind = versions::kind(v); auto in = std::make_unique<Instrument>(); Synth& s = in->synth;
    s.setSampleRate(SR); s.setTempo(bpm); s.setMulticore(false); in->loadPreset(p); versions::put(s, v);
    VoiceInput n; n.pitchCents = (kind == 0 ? 36 : 57) * 100; n.gainL = n.gainR = .5f; n.velocity = .78f; s.noteOn(n);
    const double half = 2 * 60 / bpm * SR; std::vector<float> x; float l[128], r[128], top = 0; double beat = 0;
    while (x.size() < bars * 2 * half) { s.setTransport(true, beat); s.render(l, r, 128); beat += 128. / SR * bpm / 60; for (int i = 0; i < 128; ++i) { x.push_back(.5f * (l[i] + r[i])); top = std::max({top, std::fabs(l[i]), std::fabs(r[i])}); } }
    std::vector<double> loud, bright; for (int h = 0; h < bars * 4; ++h) { // quarter bars for the times, two of them for the line that is printed
        std::vector<double> P(N / 2, 0); std::vector<Cx> f(N); const size_t from = (size_t)(h * half / 2), to = std::min(x.size(), (size_t)((h + 1) * half / 2));
        for (size_t a = from; a + N <= to; a += N / 2) { for (int i = 0; i < N; ++i) f[i] = x[a + i] * (.5f - .5f * std::cos(6.2831853f * i / N)); fft(f); for (int i = 1; i < N / 2; ++i) P[i] += std::norm(f[i]); }
        double w = 0, m = 0, e = 0; for (int i = 2; i < N / 2; ++i) { const double hz = (double)i * SR / N; w += P[i] * hz; m += P[i] * hz * std::log2(hz / 100); } for (size_t i = from; i < to; ++i) e += (double)x[i] * x[i];
        loud.push_back(10 * std::log10(e / (to - from) + 1e-12)); bright.push_back(m / (w + 1e-30)); }
    auto when = [&](const std::vector<double>& a, double near) { const double most = *std::max_element(a.begin(), a.end()); for (size_t i = 0; i < a.size(); ++i) if (a[i] > most - near) return (i + 1) / 4.; return 0.; };
    std::string a, b; char t[32]; for (size_t i = 0; i < loud.size(); i += 2) { snprintf(t, 32, " %.0f", (loud[i] + loud[i + 1]) / 2); a += t; snprintf(t, 32, " %.1f", (bright[i] + bright[i + 1]) / 2); b += t; }
    char line[900]; std::snprintf(line, sizeof line, "%-22s|%3.0f| %.2f | %.2f | %4.1f dB | %4.1f oct | %.2f |%s |%s", v.c_str(), bpm, when(loud, 1.5), when(bright, 1 / 6.), *std::max_element(loud.begin(), loud.end()) - loud[0], *std::max_element(bright.begin(), bright.end()) - bright[0], top, a.c_str(), b.c_str());
    return line;
}
int main(int argc, char** argv) {
    const int bars = atoi(argv[1]); std::vector<double> bpm; for (char* t = strtok(argv[2], ","); t; t = strtok(nullptr, ",")) bpm.push_back(atof(t));
    std::vector<std::pair<std::string, double>> todo; for (int i = 3; i < argc; ++i) for (auto& v : versions::of(argv[i])) for (double b : bpm) todo.push_back({v, b});
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> crew; for (int t = 0; t < 4; ++t) crew.emplace_back([&] { for (size_t k; (k = next++) < todo.size();) out[k] = look(todo[k].first, bars, todo[k].second); });
    for (auto& t : crew) t.join(); for (auto& l : out) puts(l.c_str());
}
