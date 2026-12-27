// What Cutoff does on each preset: the knob a fifth, two fifths and three fifths of its travel below where the preset has it, and a fifth above, against the preset as it is.
// A change is the difference of two spectra in third octaves, averaged over those within 40 dB of the loudest, in dB; then how much softer or louder the sound gets.
// Presets with the filter off and those with a lick of their own are left out. A line: category|name|group|sequence|filter|Cutoff in Hz|FEnv|InsModel|change at -.6 -.4 -.2 +.2|level at the same
#include <atomic>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Heard { float band[30]; double level; };
static Heard hear(int p, float at) {
    auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(48000); s.setMulticore(false); s.setTempo(126); in->loadPreset(p); s.set(DlMix, 0); s.set(RvMix, 0); s.set(Cutoff, at);
    const Preset& q = kPresets[p]; const int c = q.category; std::vector<int> keys = c == 0 ? std::vector<int>{36} : c == 2 ? std::vector<int>{64} : std::vector<int>{57, 60, 64}; const int len = 96000, one = q.sequence || c == 3 ? len : len / 4; std::vector<float> L(len), R(len);
    for (int t = 0; t < len; t += one) { std::vector<int> v; for (int k : keys) { VoiceInput x; x.velocity = .8f; x.gainL = x.gainR = keys.size() > 1 ? .45f : .7f; x.pitchCents = 100.f * k; v.push_back(s.noteOn(x)); } const int hold = one * 3 / 5; s.render(&L[t], &R[t], hold); for (int h : v) if (h >= 0) s.noteOff(h); s.render(&L[t + hold], &R[t + hold], one - hold); }
    Heard h{}; double e = 0; for (int i = 0; i < len; ++i) e += L[i] * L[i] + R[i] * R[i]; h.level = 10 * std::log10(e / len + 1e-12);
    constexpr int N = 4096; double sum[30] = {}; std::vector<std::complex<float>> f(N);
    for (int t = 0; t + N <= len; t += N) { for (int i = 0; i < N; ++i) f[i] = {L[t + i] * (.5f - .5f * std::cos(6.2831853f * i / N)), R[t + i] * (.5f - .5f * std::cos(6.2831853f * i / N))};
        for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(f[i], f[j]); }
        for (int m = 2; m <= N; m <<= 1) { const std::complex<float> w = std::polar(1.f, -6.2831853f / m); for (int i = 0; i < N; i += m) { std::complex<float> x = 1; for (int j = 0; j < m / 2; ++j, x *= w) { const auto a = f[i + j], b = f[i + j + m / 2] * x; f[i + j] = a + b; f[i + j + m / 2] = a - b; } } }
        for (int i = 3; i < N / 2; ++i) { const int b = (int)(3 * std::log2(i * 48000. / N / 32)); if (b >= 0 && b < 30) sum[b] += std::norm(f[i]) + std::norm(f[N - i]); } }
    for (int b = 0; b < 30; ++b) h.band[b] = (float)(10 * std::log10(sum[b] + 1e-9)); return h;
}
int main(int c, char** a) {
    if (c > 1) { for (int k = 1; k < c; ++k) for (int p = 1; p < kNumPresets; ++p) if (!std::strcmp(kPresets[p].name, a[k])) { float v[NumParams]; applyPreset(p, [&](int i, float x) { v[i] = x; }); puts(a[k]); for (float d : {0.f, -.2f, -.4f, -.6f}) { const Heard h = hear(p, std::clamp(v[Cutoff] + d, 0.f, 1.f)); std::printf("%5.0f Hz:", toReal(Cutoff, std::clamp(v[Cutoff] + d, 0.f, 1.f))); for (int b = 0; b < 27; ++b) std::printf(" %.0f", h.band[b] - 60); puts(""); } } return 0; } // names: every third octave from 32 Hz
    std::vector<int> all; for (int i = 1; i < kNumPresets; ++i) { bool off = false; for (auto& q : kPresets[i].set) off |= q.first == FType && (int)q.second == Filter::Off; if (!off && !(kPresets[i].sequence && !*kPresets[i].pattern) && kPresets[i].category != 5) all.push_back(i); }
    std::vector<std::string> out(all.size()); std::atomic<size_t> next{0}; std::vector<std::thread> t;
    for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); ++k) t.emplace_back([&] { for (size_t n; (n = next++) < all.size();) {
        const int p = all[n]; float v[NumParams]; applyPreset(p, [&](int i, float x) { v[i] = x; }); const Heard was = hear(p, v[Cutoff]); float top = -200; for (float b : was.band) top = std::max(top, b); std::string change, level;
        for (float d : {-.6f, -.4f, -.2f, .2f}) { const Heard now = hear(p, std::clamp(v[Cutoff] + d, 0.f, 1.f)); double sum = 0; int c = 0; for (int b = 0; b < 30; ++b) if (std::max(was.band[b], now.band[b]) > top - 40) { sum += std::fabs(was.band[b] - now.band[b]); ++c; } char x[32]; std::snprintf(x, 32, " %.1f", sum / std::max(1, c)); change += x; std::snprintf(x, 32, " %.1f", now.level - was.level); level += x; }
        char line[300]; std::snprintf(line, sizeof line, "%d|%s|%s|%d|%d|%.0f|%.2f|%d|%s|%s", kPresets[p].category, kPresets[p].name, kPresets[p].sub ? kPresets[p].sub : "", (int)kPresets[p].sequence, (int)toReal(FType, v[FType]), toReal(Cutoff, v[Cutoff]), toReal(FEnv, v[FEnv]), (int)toReal(InsModel, v[InsModel]), change.c_str(), level.c_str()); out[n] = line; } });
    for (auto& x : t) x.join(); for (auto& l : out) puts(l.c_str());
}
