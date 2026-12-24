// Does a sound stay the same at every sample rate (1.17)? Every preset, a note or a chord for 1.6 s and .6 s of its end, at 44.1, 96 or 192 kHz against 48.
//   rates117 <lane> <lanes> <rate> [names...]   ->   whole level, difference in dB | the third of an octave that differs most: Hz, dB | mean of all thirds | name
// Thirds from 40 Hz to 14 kHz that lie within 50 dB of the sound's loudest third. Noise and free phases make up to about 1 dB of difference between two takes at the same rate (rate 48001 shows it).
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
static std::vector<double> thirds(const std::vector<float>& x, double sr) { // power in thirds of an octave, from 40 Hz
    const int N = sr > 100000 ? 65536 : sr > 60000 ? 32768 : 16384; std::vector<double> p(26, 0); std::vector<std::complex<double>> f(N); int frames = 0; static std::vector<double> w; if ((int)w.size() != N) { w.resize(N); for (int i = 0; i < N; ++i) w[i] = .5 - .5 * std::cos(6.283185307179586 * i / N); }
    for (size_t at = 0; at + N <= x.size(); at += N / 2, ++frames) { for (int i = 0; i < N; ++i) f[i] = x[at + i] * w[i]; fft(f, false); for (int k = 1; k < N / 2; ++k) { const double hz = k * sr / N; const int b = (int)std::floor(3 * std::log2(hz / 40) + .5); if (b >= 0 && b < 26) p[b] += std::norm(f[k]); } }
    for (double& v : p) v = 10 * std::log10(v * 2 / (.375 * N * (double)N * std::max(1, frames)) + 1e-14); return p; }
static std::vector<double> take(const std::string& v, double sr, double& whole) {
    const int p = versions::preset(v), kind = versions::kind(v); auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(sr); s.setMulticore(false); s.setTempo(126); in->loadPreset(p); versions::put(s, v);
    const std::vector<int> keys = kind == 0 ? std::vector<int>{36} : kind == 2 || kind == 5 ? std::vector<int>{69} : std::vector<int>{57, 60, 64, 69}; std::vector<int> on;
    const int hold = (int)(1.6 * sr), tail = (int)(.6 * sr); std::vector<float> L(hold + tail), R(L.size()); for (int k : keys) { VoiceInput n; n.pitchCents = k * 100; n.gainL = n.gainR = .5f; n.velocity = .78f; on.push_back(s.noteOn(n)); }
    s.render(L.data(), R.data(), hold); for (int o : on) s.noteOff(o); s.render(&L[hold], &R[hold], tail);
    double e = 0; for (size_t i = 0; i < L.size(); ++i) e += L[i] * L[i] + R[i] * R[i]; whole = 10 * std::log10(e / L.size() + 1e-14); auto a = thirds(L, sr), b = thirds(R, sr); for (size_t i = 0; i < a.size(); ++i) a[i] = 10 * std::log10(std::pow(10, a[i] / 10) + std::pow(10, b[i] / 10)); return a; }
int main(int c, char** a) {
    const int lane = std::atoi(a[1]), lanes = std::atoi(a[2]); const double rate = std::atof(a[3]); std::vector<std::string> all; if (c > 4) for (int i = 4; i < c; ++i) all.push_back(a[i]); else for (int i = 0; i < kNumPresets; ++i) all.push_back(kPresets[i].name);
    for (size_t k = lane; k < all.size(); k += lanes) { double x, y; const auto p = take(all[k], 48000, x), q = take(all[k], rate, y); const double top = *std::max_element(p.begin(), p.end()); double worst = 0, sum = 0; int at = 0, n = 0;
        for (int b = 0; b < 26; ++b) if (p[b] > top - 50) { const double d = q[b] - p[b]; sum += std::fabs(d); ++n; if (std::fabs(d) > std::fabs(worst)) { worst = d; at = b; } }
        if (c > 4 && c < 8) { for (int b = 0; b < 26; ++b) if (p[b] > top - 50) printf("%.0f:%+.1f(%.0f) ", 40 * std::pow(2, b / 3.), q[b] - p[b], p[b] - top); printf("\n"); } // a few names: every third, the difference and in brackets how far under the loudest
        printf("%+6.2f | %5.0f %+6.2f | %5.2f | %s\n", y - x, 40 * std::pow(2, at / 3.), worst, sum / std::max(1, n), all[k].c_str()); }
}
