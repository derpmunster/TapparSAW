// Cross (1.23): false tones, level and speed of Osc 2 in Sync, Ring and Cross mod. One voice, no filter, nothing that moves or detunes. The note and Osc 1 share a pitch, so every true tone is a multiple of it and the rest is aliasing.
//   cross123  ->  mode | wave | key | for each Amount: false tones under 12 kHz against the whole (dB) / level against Cross off (dB)
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; using Cx = std::complex<double>; constexpr int SR = 48000, N = 1 << 15;
static void fft(std::vector<Cx>& a) { for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); } for (int len = 2; len <= N; len <<= 1) { const Cx w = std::polar(1., -6.283185307179586 / len); for (int i = 0; i < N; i += len) { Cx t = 1; for (int k = 0; k < len / 2; ++k, t *= w) { const Cx u = a[i + k], v = a[i + k + len / 2] * t; a[i + k] = u + v; a[i + k + len / 2] = u - v; } } } }
struct Out { double alias, level, us; };
static Out play(int mode, int wave, float key, float amount, int voices = 1, int other = 0) {
    auto s = std::make_unique<Synth>(); s->setSampleRate(SR); s->setMulticore(false); auto put = [&](int p, float x) { s->set(p, toNorm(p, x)); };
    for (int p : {Drift, O1Level, UDrift, FEnv, SubLevel, NoiseLevel, ChMix, DlMix, RvMix, PhMix, DistMix}) put(p, 0); put(FType, Filter::Off); put(O1Wave, (float)other); put(O2Wave, (float)wave); put(O2PW, 50); put(O2Level, .8f); put(O2Voices, (float)voices); put(O2Detune, voices > 1 ? .3f : 0); put(O2Fine, 0); put(ASus, 1); put(AAtt, 0); put(CrossMode, (float)mode); put(CrossAmt, amount);
    VoiceInput n; n.pitchCents = key * 100; n.gainL = n.gainR = .5f; s->noteOn(n); std::vector<float> l(N + 9600), r(N + 9600); const auto t = std::chrono::steady_clock::now(); for (int i = 0; i + 256 <= N + 9600; i += 256) s->render(&l[i], &r[i], 256); const double us = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / (N + 9600) * SR * 100;
    std::vector<Cx> a(N); for (int i = 0; i < N; ++i) { const double x = 6.283185307179586 * i / N; a[i] = l[9400 + i] * (.35875 - .48829 * std::cos(x) + .14128 * std::cos(2 * x) - .01168 * std::cos(3 * x)); } fft(a);
    const double f = 440 * std::exp2((key - 69) / 12) * N / SR; double all = 1e-30, bad = 1e-30; for (int i = 4; i < N / 2; ++i) { const double e = std::norm(a[i]), off = i - std::round(i / f) * f; all += e; if (std::fabs(off) > 5 && i < N / 4) bad += e; } return {10 * std::log10(bad / all), 10 * std::log10(all), us};
}
int main(int c, char** v) {
    const char* modes[] = {"off", "sync", "ring", "bend"}; const char* waves[] = {"saw", "pulse", "tri", "sine", "drawn", "punch"};
    for (int m = 0; m < 4; ++m) for (int w = 0; w < 6; ++w) for (float key : {36.3f, 60.3f, 84.3f}) { const double was = play(0, w, key, 0).level; printf("%-4s %-5s %.0f ", modes[m], waves[w], key); for (float a : {0.f, .2f, .45f, .7f, 1.f}) { const Out o = play(m, w, key, a); printf(" %6.0f/%+5.1f", o.alias, o.level - was); if (!m) break; } puts(""); }
    for (int n : {1, 7}) for (int w : {0, 1, 4}) { printf("%% of a core, %d voices, %s:", n, waves[w]); for (int m = 0; m < 4; ++m) { double best = 1e9; for (int k = 0; k < 5; ++k) best = std::min(best, play(m, w, 60, .5f, n).us); printf(" %s %.2f", modes[m], best); } puts(""); }
}
