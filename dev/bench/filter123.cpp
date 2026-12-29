// The Hi-pass's resonance and the Feedback knob (1.23): level (dB against the knob at 0), highest peak, and for Feedback what it does to lows, middle and highs.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Out { double rms, peak, lo, mid, hi; };
static Out play(std::vector<std::pair<int, float>> set, float key) {
    auto s = std::make_unique<Synth>(); s->setSampleRate(48000); s->setMulticore(false); auto put = [&](int p, float x) { s->set(p, toNorm(p, x)); };
    for (int p : {Drift, UDrift, FEnv, O2Level, SubLevel, NoiseLevel, ChMix, DlMix, RvMix, PhMix, DistMix, FKey}) put(p, 0); put(O1Voices, 1); put(O1Level, .8f); put(ASus, 1); put(AAtt, 0); for (auto& x : set) put(x.first, x.second);
    VoiceInput n; n.pitchCents = key * 100; n.gainL = n.gainR = .5f; s->noteOn(n); std::vector<float> l(48128), r(48128); for (int i = 0; i + 256 <= 48128; i += 256) s->render(&l[i], &r[i], 256);
    Out o{}; double a = 0, b = 0, c = 0, d = 0; const double k1 = 1 - std::exp(-6.2832 * 200 / 48000), k2 = 1 - std::exp(-6.2832 * 2000 / 48000); for (int i = 0; i < 48128; ++i) { a += (l[i] - a) * k1; b += (a - b) * k1; c += (l[i] - c) * k2; d += (c - d) * k2; if (i < 9600) continue; o.rms += l[i] * l[i]; o.lo += b * b; o.mid += (d - b) * (d - b); o.hi += (l[i] - d) * (l[i] - d); o.peak = std::max(o.peak, (double)std::fabs(l[i])); if (!std::isfinite(l[i])) o.peak = 1e9; }
    for (double* x : {&o.rms, &o.lo, &o.mid, &o.hi}) *x = 10 * std::log10(*x / 38528 + 1e-20); return o;
}
int main() {
    puts("Hi-pass resonance: hi-pass Hz, key, LP reso -> level/peak at 0 .25 .5 .75 .9 1");
    for (float lr : {0.f, 1.f}) for (float hz : {150.f, 600.f, 2000.f}) for (float key : {36.f, 60.f}) { printf("%5.0f %2.0f %.0f ", hz, key, lr); double was = 0; for (float a : {0.f, .25f, .5f, .75f, .9f, 1.f}) { const Out o = play({{HiPass, hz}, {HpReso, a}, {FType, Filter::GritLP}, {Cutoff, 1500}, {Reso, lr}}, key); if (!a) was = o.rms; printf(" %+5.1f/%.2f", o.rms - was, o.peak); } puts(""); }
    puts("Feedback: type, drive, reso, cutoff -> level (low/mid/high) at .25 .5 .75 1");
    for (int t : {4, 14, 0, 6, 8, 12, 19}) for (float dr : {0.f, .4f}) for (float re : {0.f, .5f}) for (float hz : {300.f, 2000.f}) { printf("%-12s %.1f %.1f %4.0f ", kFilters[t], dr, re, hz); const std::vector<std::pair<int, float>> s = {{FType, (float)t}, {FDrive, dr}, {Reso, re}, {Cutoff, hz}}; const Out w = play(s, 36); for (float a : {.25f, .5f, .75f, 1.f}) { auto q = s; q.push_back({FFeed, a}); const Out o = play(q, 36); printf("  %+5.1f(%+3.0f%+3.0f%+3.0f)", o.rms - w.rms, o.lo - w.lo, o.mid - w.mid, o.hi - w.hi); } puts(""); }
}
