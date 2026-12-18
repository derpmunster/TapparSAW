// How a sound moves over time: loudness and brightness (spectral centre) every 250 ms while a note is held, then after release.
// Arguments: preset names. Note: C3 for presets made for low notes (name has Sub, Boom, Drop, Thunder), else C4. Writes /tmp/fx/<name>.wav.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
static void writeWav(const char* path, const float* L, const float* R, size_t n, int rate) { // 16-bit stereo, for listening and for the demo reel
    FILE* f = std::fopen(path, "wb"); if (!f) return; auto u32 = [&](uint32_t x) { std::fwrite(&x, 4, 1, f); }; auto u16 = [&](uint16_t x) { std::fwrite(&x, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + (uint32_t)n * 4); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(rate); u32(rate * 4); u16(4); u16(16); std::fwrite("data", 1, 4, f); u32((uint32_t)n * 4);
    for (size_t i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { const int v = (int)std::lrint(std::max(-1.f, std::min(1.f, x)) * 32767); u16((uint16_t)(int16_t)v); }
    std::fclose(f);
}
int main(int argc, char** argv) {
    for (int a = 1; a < argc; ++a) {
        int at = -1; for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, argv[a])) at = i; if (at < 0) { printf("? %s\n", argv[a]); continue; }
        auto ins = std::make_unique<Instrument>(); ins->loadPreset(at); Synth& s = ins->synth; s.setMulticore(false); s.setSampleRate(48000); s.setTempo(126);
        const std::string n = argv[a]; const bool low = n.find("Sub") != n.npos || n.find("Boom") != n.npos || n.find("Drop") != n.npos || n.find("Thunder") != n.npos;
        const double hold = 4, tail = 2.5; const size_t N = (size_t)((hold + tail) * 48000) / 256 * 256; std::vector<float> L(N), R(N);
        VoiceInput v; v.velocity = .8f; v.pitchCents = low ? 4800 : 6000; v.gainL = v.gainR = .7f; const int id = s.noteOn(v);
        for (size_t p = 0; p < N; p += 256) { if (p == (size_t)(hold * 48000) / 256 * 256) s.noteOff(id); s.render(&L[p], &R[p], 256); }
        printf("%-22s", argv[a]); const size_t W = 12000; double peak = 0;
        for (size_t p = 0; p + W <= N; p += W) {
            double e = 0, d = 0, x0 = 0; for (size_t i = p; i < p + W; ++i) { const double m = .5 * (L[i] + R[i]); e += m * m; d += (m - x0) * (m - x0); x0 = m; peak = std::max(peak, (double)std::fabs(L[i])); }
            const double db = 10 * std::log10(e / W + 1e-12), bright = e > 0 ? 48000 / 6.2832 * 2 * std::asin(std::min(1., .5 * std::sqrt(d / e))) : 0; // centre of the spectrum from the slope's energy
            printf(" %4.0f/%-5.0f", db, bright);
        }
        printf(" peak %.2f\n", peak); writeWav(("/tmp/fx/" + n + ".wav").c_str(), L.data(), R.data(), N, 48000);
    }
}
