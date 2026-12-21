// The cabinet alone (1.13 cycle 6): its impulse response by Tone (the mic) and its tilt. Build like ampnote.cpp.
// the cabinet's impulse response: direct vs reflections, and its spectral tilt by Tone
#include <complex>
#include <sstream>
#include <string>
#define private public
#include "engine/Instrument.h"
#undef private
#include <cstdio>
#include <memory>
#include <vector>
#include <cmath>
using namespace engine;
int main(int argc, char** argv) {
    const float tone = argc > 1 ? atof(argv[1]) : .5f; const int model = argc > 2 ? atoi(argv[2]) : MHumbucker;
    auto fxp = std::make_unique<Effects>(); Effects& fx = *fxp; fx.prepare(48000); float v[NumParams]; for (int p = 0; p < NumParams; ++p) v[p] = kParams[p].def;
    v[InsModel] = model; v[DistType] = Effects::CleanAmp; v[DistMix] = .7f; v[DistTone] = tone; v[O1Oct] = 2;
    const int n = 4096; std::vector<float> L(n, 0.f), R(n, 0.f); L[0] = R[0] = 1;
    for (int i = 0; i < n; i += 256) fx.cabinet(&L[i], &R[i], 256, v);
    auto e = [&](int a, int b) { double s = 0; for (int i = a; i < b && i < n; ++i) s += L[i] * L[i]; return 10 * std::log10(s + 1e-12); };
    const double d = e(0, 96);
    std::printf("tone %.2f model %d: direct 0-2 ms %.1f dB, 2-10 ms %+.1f, 10-30 ms %+.1f, 30-80 ms %+.1f dB (rel. direct); L/R diff 10-30 ms ", tone, model, d, e(96, 480) - d, e(480, 1440) - d, e(1440, 3840) - d);
    double diff = 0, sum = 0; for (int i = 480; i < 1440; ++i) { diff += (L[i] - R[i]) * (L[i] - R[i]); sum += L[i] * L[i] + R[i] * R[i]; } std::printf("%.2f\n", sum > 0 ? diff / sum : 0);
    // the tilt: a 1 kHz and a 5 kHz tone's gain
    for (float hz : {200.f, 1000.f, 3000.f, 5000.f, 8000.f}) { std::vector<float> a(48000), b(48000); for (int i = 0; i < 48000; ++i) a[i] = b[i] = .1f * std::sin(6.2832f * hz * i / 48000); auto gp = std::make_unique<Effects>(); gp->prepare(48000); for (int i = 0; i < 48000; i += 256) gp->cabinet(&a[i], &b[i], std::min(256, 48000 - i), v); double s = 0; for (int i = 24000; i < 48000; ++i) s += a[i] * a[i]; std::printf("  %5.0f Hz %+.1f dB", hz, 10 * std::log10(s / 24000 / (.1 * .1 / 2))); }
    std::printf("\n");
}
