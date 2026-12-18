#include <cstdio>
#include <memory>
#include <algorithm>
#include "engine/Instrument.h"
using namespace engine;
static double lev(int p, int st) { auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(48000); i->loadPreset(p); if (st >= 0) for (int k = 0; k < 24; ++k) i->synth.set(CPush + k, toNorm(CPush + k, kCompStyles[st].v[k])); VoiceInput v; v.gainL = v.gainR = .7f; std::vector<float> L(72000), R(L); for (int n : {0, 7}) { v.pitchCents = 100.f * ((kPresets[p].category ? 60 : 36) + n); if (n && !kPresets[p].category) break; i->synth.noteOn(v); } i->synth.render(L.data(), R.data(), 72000); double e = 0; for (int k = 0; k < 72000; ++k) e += L[k] * L[k] + R[k] * R[k]; return 10 * log10(e / 144000 + 1e-12); }
int main() { std::vector<double> base; for (int p = 0; p < kNumPresets; ++p) base.push_back(lev(p, -1)); for (int s = 0; s < 6; ++s) { std::vector<double> d; for (int p = 0; p < kNumPresets; ++p) d.push_back(lev(p, s) - base[p]); std::sort(d.begin(), d.end()); printf("%-14s median %.1f dB, 10-90%% %.1f .. %.1f\n", kCompStyles[s].name, d[d.size() / 2], d[30], d[270]); } }
