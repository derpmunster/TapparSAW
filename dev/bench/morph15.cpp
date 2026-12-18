// Morph presets at Morph zero (1.5): each must be a finished sound without the instrument. Prints, per preset: loudness as made
// and at zero, how many octaves carry the sound at zero (within 18 dB of the strongest), and the mix trouble at zero.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main(int argc, char** argv) {
    printf("%-24s %6s %6s %5s %6s %6s\n", "preset", "loud", "zero", "octs", "trbl0", "amount");
    for (int i = 1; i < kNumPresets; ++i) {
        const Preset& q = kPresets[i]; bool want = argc < 2; for (int a = 1; a < argc; ++a) want |= !std::strcmp(argv[a], q.name);
        auto ins = std::make_unique<Instrument>(); ins->loadPreset(i); if (!want || ins->synth.get(MMode) < .5f) continue;
        const int kind = q.category; const Heard full = listen(*ins, kind); const float amount = real(*ins, MAmount); put(*ins, MAmount, 0.f); const Heard zero = listen(*ins, kind);
        float top = -200; for (int o = 1; o < 8; ++o) top = std::max(top, zero.octave[o]); int octs = 0; for (int o = 1; o < 8; ++o) octs += zero.octave[o] > top - 18;
        printf("%-24s %6.1f %6.1f %5d %6.1f %6.2f\n", q.name, full.loud, zero.loud, octs, trouble(*ins, zero, kind), amount); fflush(stdout);
    }
}
