// What the benches of 1.25's instruments share: the whole synth with one instrument and nothing after it, a tone's level, loudness, spectra.
#pragma once
#include <array>
#include <chrono>
#include <complex>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "../../engine/Instrument.h"
using namespace engine;
using Buf = std::vector<float>;
struct Rig {
    std::unique_ptr<Instrument> in = std::make_unique<Instrument>(); Synth& s = in->synth; Buf l, r; double sr;
    explicit Rig(int model, double rate = 48000) : sr(rate) { s.setSampleRate(rate); for (int p = 0; p < NumParams; ++p) s.set(p, defaultNorm(p)); set(InsModel, (float)model); for (int i = 0; i < 6; ++i) set(Ins1 + i, kModels[model].def[i]); set(O1Level, .8f); set(FType, 20); set(AAtt, 0); set(ASus, 1); set(ARel, 1000); set(Volume, 0); set(RvMix, 0); set(DlMix, 0); set(ChMix, 0); set(PhMix, 0); set(DistMix, 0); }
    void set(int p, float real) { s.set(p, toNorm(p, real)); }
    int on(float key, float vel = .7f) { VoiceInput v; v.pitchCents = key * 100; v.velocity = vel; v.gainL = v.gainR = .15f + .65f * vel * vel; return s.noteOn(v); }
    void off(int id) { s.noteOff(id); }
    void run(double sec) { int n = (int)std::lround(sec * sr); while (n > 0) { const int m = std::min(n, 256); const size_t at = l.size(); l.resize(at + m); r.resize(at + m); s.render(&l[at], &r[at], m); n -= m; } }
    size_t at(double sec) const { return (size_t)std::lround(sec * sr); }
};
inline double dB(double x) { return 10 * std::log10(x + 1e-20); }
inline double rms(const Buf& x, size_t a, size_t n) { double e = 0; for (size_t i = a; i < a + n && i < x.size(); ++i) e += x[i] * x[i]; return dB(e / n); }
inline double tone(const Buf& x, double hz, double sr, size_t from, size_t n) { std::complex<double> z = 0; double w = 0; for (size_t i = 0; i < n && from + i < x.size(); ++i) { const double g = .5 - .5 * cos(2 * M_PI * (i + .5) / n); z += g * x[from + i] * std::polar(1., -2 * M_PI * hz * i / sr); w += g; } return 20 * std::log10(2 * std::abs(z) / w + 1e-10); }
// Power in each of N/2 bins (Blackman), a sine of size 1 gives its power 0.5 in all.
inline std::vector<double> spectrum(const Buf& x, size_t at, int N) { std::vector<double> p(N / 2); std::vector<std::complex<double>> f(N); double ww = 0; for (int i = 0; i < N; ++i) { const double w = .42 - .5 * cos(2 * M_PI * i / N) + .08 * cos(4 * M_PI * i / N); ww += w * w; f[i] = at + i < x.size() ? x[at + i] * w : 0.; }
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j |= b; if (i < j) std::swap(f[i], f[j]); } for (int L = 2; L <= N; L <<= 1) { const std::complex<double> w = std::polar(1., -2 * M_PI / L); for (int i = 0; i < N; i += L) { std::complex<double> t = 1; for (int k = 0; k < L / 2; ++k, t *= w) { const auto a = f[i + k], b = f[i + k + L / 2] * t; f[i + k] = a + b; f[i + k + L / 2] = a - b; } } }
    for (int i = 0; i < N / 2; ++i) p[i] = 2 * std::norm(f[i]) / N / ww; return p; }
inline double weight(double f) { const double a = f * f; const double k = 12194. * 12194 * a * a / ((a + 20.6 * 20.6) * std::sqrt((a + 107.7 * 107.7) * (a + 737.9 * 737.9)) * (a + 12194. * 12194)); return k * k * 1.585; } // the ear's, A
// What the ear makes of a piece: its loudness (dB, A-weighted), the middle of its spectrum (Hz, by loudness) and its bands.
struct Heard { double loud, centre, band[8]; };
inline Heard heard(const Buf& x, size_t at, double sr, int N = 16384) { const auto p = spectrum(x, at, N); Heard h{}; double e = 0, c = 0; for (int i = 1; i < N / 2; ++i) { const double f = i * sr / N, w = p[i] * weight(f); e += w; c += w * std::log2(f); const int b = std::clamp((int)std::floor(std::log2(f / 45) - 1) + 0, 0, 7); h.band[b] += p[i]; } double all = 0; for (double b : h.band) all += b; for (double& b : h.band) b = dB(b / all); h.loud = dB(e); h.centre = std::exp2(c / e); return h; }
// The pitch near `hz` in a piece, by the turning of its phase, in cents off it.
inline double centsOff(const Buf& x, double hz, double sr, size_t at, size_t n) { auto z = [&](size_t a) { std::complex<double> q = 0; for (size_t i = 0; i < n; ++i) q += (.5 - .5 * cos(2 * M_PI * (i + .5) / n)) * (a + i < x.size() ? x[a + i] : 0.f) * std::polar(1., -2 * M_PI * hz * (double)(a + i) / sr); return q; }; const size_t hop = std::max<size_t>(1, n / 8); const double d = std::arg(z(at + hop) * std::conj(z(at))); return 1200 * std::log2(1 + d / (2 * M_PI * hz * hop / sr)); }
inline bool wants(int argc, char** argv, const char* w) { if (argc < 2) return true; for (int i = 1; i < argc; ++i) if (!strcmp(argv[i], w)) return true; return false; }
inline double hzOf(double key) { return 440 * std::exp2((key - 69) / 12); }
