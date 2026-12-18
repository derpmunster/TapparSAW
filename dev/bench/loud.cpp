#include <cstdio>
#include <memory>
#include <algorithm>
#include "engine/Instrument.h"
using namespace engine;
int main() { for (int p = 0; p < kNumPresets; ++p) { auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setTempo(124); i->loadPreset(p); VoiceInput v; v.gainL = v.gainR = .7f; std::vector<float> L(48000 * 4), R(L); const bool bass = !kPresets[p].category;
  for (int n : {0, 3, 7}) { if (n && (bass || kPresets[p].category == 2)) break; v.pitchCents = 100.f * ((bass ? 36 : 60) + n); v.gainL = v.gainR = bass || kPresets[p].category == 2 ? .7f : .45f; s.noteOn(v); } s.render(L.data(), R.data(), (int)L.size());
  double best = 0; float pk = 0; std::vector<double> w(L.size()); for (auto* b : {&L, &R}) { double h = 0, sl = 0; for (size_t k = 0; k < L.size(); ++k) { const double x = (*b)[k]; pk = std::max(pk, std::fabs((*b)[k])); h += (x - h) * .0095; const double y = x - h; sl += (y - sl) * .18; const double z = y + .6 * (y - sl); w[k] += z * z; } } double e = 0; for (size_t k = 0; k < w.size(); ++k) { e += w[k]; if (k >= 24000) e -= w[k - 24000]; best = std::max(best, e); }
  double m = 0; for (size_t k = 0; k < L.size(); ++k) m += L[k] * R[k]; printf("%s|%d|%d|%.2f|%.3f|%.1f\n", kPresets[p].name, kPresets[p].category, (int)kPresets[p].sequence, 10 * log10(best / 48000 + 1e-12), pk, kPresets[p].trimDb); } }
