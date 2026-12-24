// Every preset over the keys (1.17): is it in tune, in the middle, quick enough, and are its low keys as loud as the high ones?
//   g++ -std=c++17 -O2 -w -I. dev/bench/keys117.cpp engine/{Imprints,Bodies,AudioFile}.cpp -lpthread -o /tmp/keys117      from the repository root
//   /tmp/keys117 "Name" "Name@new" ...      these presets or versions (versions117.h), with their level at nine keys
//   /tmp/keys117                            all presets on all cores (a minute), and only those with something to look at
// Nine keys over the range that suits the kind of sound, velocity .78, the pattern off, echo and hall off, .9 s each.
//   cents    how far the sound lies from equal temperament between 150 and 750 ms, the middle of the nine keys (a fall at the start is part of many sounds, but by then it should be over)
//   side     right against left, dB, all keys together (a piano has its low strings on one side, so these keys may lean by up to 6)
//   late     ms until it comes within 9 dB of its loudest 40 ms
//   low      the three lowest keys against the middle of the others, dB
// What it brought up on 2026-12-24: Steel Pan began 90 cents sharp and was 40 too high after a tenth of a second; four presets lost their low keys to their own high-pass (repairs-one.txt).
#include "versions117.h"
#include <algorithm>
#include <cmath>
#include <complex>
#include <memory>
#include <thread>
using namespace engine;
static double db(double x) { return 10 * std::log10(x + 1e-14); }
static void fft(std::vector<std::complex<float>>& a) {
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { std::vector<std::complex<float>> w(len / 2); for (size_t k = 0; k < len / 2; ++k) w[k] = std::polar(1.f, -6.2831853f * k / len); for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { const auto u = a[i + k], v = a[i + k + len / 2] * w[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; } } }
struct Row { double cents = 0, side = 0, late = 0, low = 0, lev[9] = {}; bool pitch = false, piano = false; };
static Row measure(const std::string& name) {
    static const int first[8] = {28, 45, 52, 40, 48, 48, 45, 33}, apart[9] = {0, 3, 7, 10, 14, 17, 21, 26, 31}; /* uneven: every fourth key would hit the same spot of a piano's soundboard again and again */ const int kind = versions::kind(name); Row o; double l = 0, r = 0; std::vector<double> cents, late;
    for (int k = 0; k < 9; ++k) { const int key = first[kind] + apart[k]; auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(48000); s.setMulticore(false); s.setTempo(126); in->loadPreset(versions::preset(name)); versions::put(s, name); s.set(SeqOn, 0); s.set(RvMix, 0); s.set(DlMix, 0);
        VoiceInput n; n.pitchCents = key * 100; n.velocity = .78f; n.gainL = n.gainR = .4f; s.noteOn(n); std::vector<float> x; std::vector<double> e; float L[96], R[96];
        for (int b = 0; b < 450; ++b) { s.render(L, R, 96); double z = 0; for (int i = 0; i < 96; ++i) { l += L[i] * L[i]; r += R[i] * R[i]; z += L[i] * L[i] + R[i] * R[i]; x.push_back(.5f * (L[i] + R[i])); } e.push_back(z / 192); }
        double top = 0, soon = 0; for (int i = 0; i + 20 <= 450; ++i) { double z = 0; for (int j = 0; j < 20; ++j) z += e[i + j] / 20; top = std::max(top, z); if (i < 180) soon = std::max(soon, z); } o.lev[k] = db(top);
        int at = 0; for (; at < 445; ++at) { double z = 0; for (int j = 0; j < 5; ++j) z += e[at + j] / 5; if (z > soon * .125) break; } late.push_back(2. * at);
        std::vector<std::complex<float>> F(1 << 17); for (int i = 0; i < 28800; ++i) F[i] = x[7200 + i] * (.5f - .5f * std::cos(6.2831853f * i / 28800)); fft(F); o.piano = familyOf((int)toReal(InsModel, s.get(InsModel))) == FamPiano; const double hz = 48000. / (1 << 17), f0 = 440 * std::exp2((key - 69) / 12.); double all = 1e-20, num = 0, den = 0;
        for (int i = (int)(30 / hz); i < (int)(6000 / hz); ++i) all += std::norm(F[i]);
        for (double m : {.5, 1., 2., 4.}) { const double f = f0 * m; double p = 0, c = 0; for (int i = (int)(f * .96 / hz); i <= (int)(f * 1.0415 / hz); ++i) { const double q = std::norm(F[i]); p += q; c += q * 1200 * std::log2(i * hz / f); } if (p > .03 * all) { num += c; den += p; } }
        if (den > .3 * all) cents.push_back(num / den); }
    const auto mid = [](std::vector<double> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; };
    if (cents.size() > 4) { o.cents = mid(cents); o.pitch = true; } o.late = mid(late); o.side = db(r) - db(l); o.low = (o.lev[0] + o.lev[1] + o.lev[2]) / 3 - mid({o.lev + 3, o.lev + 9}); return o; }
int main(int c, char** a) {
    std::vector<std::string> names(a + 1, a + c); const bool every = names.empty(); if (every) for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category != 5) names.push_back(kPresets[i].name); // effects have a pitch, a side and a start of their own
    if (!every) versions::all(); std::vector<Row> rows(names.size()); std::vector<std::thread> t; const int lanes = std::max(1u, std::thread::hardware_concurrency()); for (int q = 0; q < lanes; ++q) t.emplace_back([&, q] { for (size_t i = q; i < names.size(); i += lanes) rows[i] = measure(names[i]); }); for (auto& x : t) x.join();
    int many[4] = {}; for (size_t i = 0; i < names.size(); ++i) { const Row& r = rows[i]; const bool f[4] = {std::fabs(r.cents) > 8, std::fabs(r.side) > (r.piano ? 6 : 1.5), r.late > (versions::kind(names[i]) == 3 ? 150 : 45), r.low < -6}; for (int k = 0; k < 4; ++k) many[k] += f[k]; if (every && !(f[0] || f[1] || f[2] || f[3])) continue;
        std::printf("%-26s cents %+6.1f%s  side %+5.1f  late %4.0f  low %+5.1f  |", names[i].c_str(), r.cents, r.pitch ? "" : "?", r.side, r.late, r.low); for (double x : r.lev) std::printf(" %.0f", x); std::printf("\n"); }
    if (every) std::printf("%zu presets: %d over 8 cents, %d lean by more than 1.5 dB, %d come late, %d with weak low keys\n", names.size(), many[0], many[1], many[2], many[3]); }
