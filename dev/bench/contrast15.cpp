// Grime against cutoff (1.5): energy above 400 Hz with the cutoff knob 0.2 under the preset's own place, at it, and 0.2 over
// (two octaves each way). A grimy DnB bass should go from almost nothing up there to a lot. Arguments: preset names, or a category.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
static double highs(int i, float knob) {
    auto ins = std::make_unique<Instrument>(); ins->loadPreset(i); Synth& s = ins->synth; s.setMulticore(false); s.setSampleRate(48000); s.setTempo(174);
    if (knob >= 0) s.set(Cutoff, std::clamp(knob, 0.f, 1.f)); const int key = kPresets[i].category == 0 ? 36 : 60;
    const size_t n = 48128; std::vector<float> L(n), R(n); VoiceInput v; v.velocity = .78f; v.pitchCents = key * 100.f; v.gainL = v.gainR = .7f; s.noteOn(v);
    for (size_t p = 0; p < n; p += 256) s.render(&L[p], &R[p], 256);
    double x1 = 0, y1 = 0, e = 0; const double a = std::exp(-6.2832 * 400 / 48000); // one-pole high-pass at 400 Hz, twice
    double x2 = 0, y2 = 0; for (size_t k = 0; k < n; ++k) { const double x = .5 * (L[k] + R[k]); const double y = a * (y1 + x - x1); x1 = x; y1 = y; const double z = a * (y2 + y - x2); x2 = y; y2 = z; if (k > n / 8) e += z * z; }
    return 10 * std::log10(e / (n * 7 / 8) + 1e-12);
}
int main(int argc, char** argv) {
    for (int i = 1; i < kNumPresets; ++i) {
        bool want = false; for (int a = 1; a < argc; ++a) want |= !std::strcmp(argv[a], kPresets[i].name) || (std::strlen(argv[a]) == 1 && kPresets[i].category == atoi(argv[a])); if (!want) continue;
        auto ins = std::make_unique<Instrument>(); ins->loadPreset(i); const float own = ins->synth.get(Cutoff);
        const double lo = highs(i, own - .2f), mid = highs(i, -1), hi = highs(i, own + .2f);
        printf("%-24s|%.1f|%.1f|%.1f|%.1f\n", kPresets[i].name, lo, mid, hi, hi - lo); fflush(stdout);
    }
}
