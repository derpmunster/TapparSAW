#include <cstdio>
#include <memory>
#include <vector>
#include <complex>
#include "engine/Instrument.h"
using namespace engine; using Cx = std::complex<double>;
static double win(size_t i, size_t n) { const double p = 6.283185307179586 * i / n; return .35875 - .48829 * std::cos(p) + .14128 * std::cos(2 * p) - .01168 * std::cos(3 * p); }
// everything that is not a harmonic of f, against the whole, A-weighted roughly by leaving out < 30 Hz
static void measure(const char* what, double key, std::initializer_list<std::pair<int, float>> set, double sr = 48000) {
    auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(sr); s.setMulticore(false); auto put = [&](int p, float r) { s.set(p, toNorm(p, r)); };
    put(O1Voices, 1); put(O1Mix, 0); put(O1Detune, 0); put(O1Width, 0); put(Drift, 0); put(Cutoff, 20000); put(FType, 8); put(Reso, 0); put(FDrive, 0); put(FEnv, 0); put(FKey, 0); put(ASus, 1); for (auto& p : set) put(p.first, p.second);
    const size_t N = 65536; VoiceInput v; v.pitchCents = (float)(key * 100); v.gainL = v.gainR = .5f; s.noteOn(v); std::vector<float> L(N + 24000), R(L); for (size_t k = 0; k < L.size(); k += 256) s.render(&L[k], &R[k], (int)std::min<size_t>(256, L.size() - k));
    std::vector<Cx> f(N); for (size_t k = 0; k < N; ++k) f[k] = L[24000 + k] * win(k, N); fft(f, false); const double f0 = 440 * std::exp2((key - 69) / 12), b = sr / N; double in = 0, out = 0, worst = 0, whz = 0, low = 0; for (size_t k = (size_t)(30 / b); k < N / 2; ++k) { const double hz = k * b, h = std::round(hz / f0), e = std::norm(f[k]); if (h >= 1 && std::fabs(hz - h * f0) < 6 * b) in += e; else { out += e; if (hz < 12000) low += e; if (e > worst) worst = e, whz = hz; } }
    printf("%-34s key %5.1f (%6.0f Hz): aliasing %6.1f dB, below 12 kHz %6.1f dB, strongest %6.1f dB at %5.0f Hz\n", what, key, f0, 10 * std::log10(out / in), 10 * std::log10(low / in), 10 * std::log10(worst / in * 3), whz);
}
int main() {
    for (double k : {60.37, 72.37, 84.37, 96.37}) measure("saw, clean filter", k, {});
    for (double k : {72.37, 84.37, 96.37}) measure("square", k, {{O1Wave, 1}});
    for (double k : {72.37, 84.37, 96.37}) measure("triangle", k, {{O1Wave, 2}});
    for (double k : {60.37, 72.37, 84.37}) measure("saw, Poly 24 LP default drive", k, {{FType, 0}, {FDrive, .15f}});
    for (double k : {60.37, 72.37, 84.37}) measure("saw, Poly 24 LP drive 50 %", k, {{FType, 0}, {FDrive, .5f}});
    for (double k : {60.37, 72.37, 84.37}) measure("saw, Ladder drive 70 %, 3 kHz", k, {{FType, 4}, {FDrive, .7f}, {Cutoff, 3000}, {Reso, .5f}});
    for (double k : {60.37, 72.37, 84.37}) measure("saw, Grit LP drive 50 %, reso 50 %", k, {{FType, 6}, {FDrive, .5f}, {Cutoff, 4000}, {Reso, .5f}});
    for (double k : {72.37, 84.37}) measure("saw, distortion Warm 40 %", k, {{DistMix, 1}, {DistDrive, .4f}});
    for (double k : {72.37, 84.37}) measure("saw, distortion Hard 40 %", k, {{DistMix, 1}, {DistDrive, .4f}, {DistType, 1}});
}
