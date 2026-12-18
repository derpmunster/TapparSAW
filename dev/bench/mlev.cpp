#include <cstdio>
#include <memory>
#include <vector>
#include <algorithm>
#include "engine/Instrument.h"
using namespace engine;
static double loud(const std::vector<float>& L, const std::vector<float>& R, size_t win, size_t from, size_t to) { std::vector<double> w(L.size()); for (auto* b : {&L, &R}) { double h = 0, sl = 0; for (size_t k = 0; k < L.size(); ++k) { const double x = (*b)[k]; h += (x - h) * .0049; const double y = x - h; sl += (y - sl) * .18; const double z = y + .6 * (y - sl); w[k] += z * z * .5; } } double e = 0, best = 0; for (size_t k = from; k < to; ++k) { e += w[k]; if (k >= from + win) e -= w[k - win]; best = std::max(best, e); } return 10 * log10(best / win + 1e-12); }
int main() { // loudness along the way from synth to instrument, for every built-in recording
    printf("%-18s", "source"); for (float m : {0.f, .2f, .4f, .6f, .8f, 1.f}) printf("  %4.0f%%", m * 100); printf("   (first 300 ms / after 1 s)\n");
    for (int src = 0; src < kNumBuiltIns; ++src) { printf("%-18s", kBuiltIns[src].name); for (int part = 0; part < 2; ++part) { for (float m : {0.f, .2f, .4f, .6f, .8f, 1.f}) { auto i = std::make_unique<Instrument>(); Synth& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); auto set = [&](int p, float r) { s.set(p, toNorm(p, r)); };
            s.imprint.set(builtInImprint(src)); const float held = s.imprint.get().body->held; set(MMode, held > .5f ? 2 : 1); set(MAmount, m); set(MBody, 1); set(MStrike, held > .5f ? .3f : .9f); set(MGrain, .3f); set(Cutoff, 9000); set(FEnv, 0); set(ASus, .85f);
            std::vector<float> L(48000 * 2), R(L); VoiceInput v; v.pitchCents = 6000; v.gainL = v.gainR = .5f; s.noteOn(v); s.render(L.data(), R.data(), (int)L.size()); printf(" %6.1f", part ? loud(L, R, 14400, 48000, 96000) : loud(L, R, 14400, 0, 24000)); } printf(part ? "" : "   |"); } printf("   held %.2f\n", builtInBody(src)->held); } }
