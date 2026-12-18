// Leads in a mix (1.5): how fast a note speaks, how much of it sits where the ear is keenest (1.5-5 kHz),
// and how much playing harder changes it. Arguments: category (default 2, Lead) or preset names.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Take { double attack, presence, loud, bright; };
static Take take(int at, float vel, int key) {
    auto ins = std::make_unique<Instrument>(); ins->loadPreset(at); Synth& s = ins->synth; s.setMulticore(false); s.setSampleRate(48000); s.setTempo(124);
    const size_t N = 48128; std::vector<float> L(N), R(N); VoiceInput v; v.velocity = vel; v.pitchCents = key * 100.f; v.gainL = v.gainR = .7f; s.noteOn(v);
    for (size_t p = 0; p < N; p += 256) s.render(&L[p], &R[p], 256);
    std::vector<double> m(N); for (size_t i = 0; i < N; ++i) m[i] = .5 * (L[i] + R[i]);
    // envelope in 5 ms windows over the first 600 ms
    const int W = 240; double top = 0; std::vector<double> e; for (size_t p = 0; p + W <= 28800; p += W) { double q = 0; for (int i = 0; i < W; ++i) q += m[p + i] * m[p + i]; e.push_back(q / W); top = std::max(top, q / W); }
    double attack = 600; for (size_t k = 0; k < e.size(); ++k) if (e[k] >= .5 * top) { attack = k * 5.0; break; }
    // presence: a band-pass around 2.7 kHz against everything, over 100-600 ms
    const double w0 = 6.2832 * 2700 / 48000, al = std::sin(w0) / (2 * .7), b0 = al, b2 = -al, a0 = 1 + al, a1 = -2 * std::cos(w0), a2 = 1 - al; double x1 = 0, x2 = 0, y1 = 0, y2 = 0, band = 0, all = 0, d = 0, x0 = 0;
    for (size_t i = 0; i < 28800; ++i) { const double x = m[i], y = (b0 * x + b2 * x2 - a1 * y1 - a2 * y2) / a0; x2 = x1; x1 = x; y2 = y1; y1 = y; if (i >= 4800) { band += y * y; all += x * x; d += (x - x0) * (x - x0); } x0 = x; }
    return {attack, 10 * std::log10(band / (all + 1e-12) + 1e-12), 10 * std::log10(all / 24000 + 1e-12), 48000 / 6.2832 * 2 * std::asin(std::min(1., .5 * std::sqrt(d / (all + 1e-12))))};
}
int main(int argc, char** argv) {
    std::vector<int> which; int cat = 2;
    if (argc > 1 && std::strlen(argv[1]) == 1) cat = atoi(argv[1]);
    if (argc > 1 && std::strlen(argv[1]) > 1) { for (int a = 1; a < argc; ++a) for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, argv[a])) which.push_back(i); }
    else for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == cat) which.push_back(i);
    printf("%-24s %7s %8s %8s %8s %7s\n", "preset", "attack", "presence", "vel dB", "vel tone", "bright");
    for (int i : which) { const Take hard = take(i, 1, 72), soft = take(i, .35f, 72), mid = take(i, .78f, 72);
        printf("%-24s%c %5.0fms %7.1f %8.1f %7.0f%% %7.0f\n", kPresets[i].name, kPresets[i].sequence ? '*' : ' ', mid.attack, mid.presence, hard.loud - soft.loud, 100 * (hard.bright / soft.bright - 1), mid.bright); fflush(stdout); }
}
