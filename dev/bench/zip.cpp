#include <cstdio>
#include <memory>
#include <vector>
#include <complex>
#include "engine/Instrument.h"
using namespace engine; using Cx = std::complex<double>;
static double win(size_t i, size_t n) { const double p = 6.283185307179586 * i / n; return .35875 - .48829 * std::cos(p) + .14128 * std::cos(2 * p) - .01168 * std::cos(3 * p); }
int main() { // a pure sine through a fast moving filter: what appears around multiples of the control rate (3 kHz)?
    for (int type : {0, 4, 6, 8}) for (float reso : {.15f, .6f}) for (int wave : {1, 2}) {
        auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); auto put = [&](int p, float r) { s.set(p, toNorm(p, r)); };
        put(O1Level, 0); put(O2Level, 1); put(O2Wave, 3); put(Drift, 0); put(FType, type); put(Reso, reso); put(FDrive, 0); put(Cutoff, 900); put(FEnv, 0); put(FKey, 0); put(ASus, 1); put(LFilter, .5f); put(LRate, 8); put(LWave, wave);
        const size_t N = 65536; VoiceInput v; v.pitchCents = 7237; v.gainL = v.gainR = .2f; s.noteOn(v); std::vector<float> L(N + 24000), R(L); for (size_t k = 0; k < L.size(); k += 256) s.render(&L[k], &R[k], (int)std::min<size_t>(256, L.size() - k));
        std::vector<Cx> f(N); for (size_t k = 0; k < N; ++k) f[k] = L[24000 + k] * win(k, N); fft(f, false); const double b = 48000. / N; double in = 0, spur = 0, floor = 0; for (size_t k = 60; k < N / 2; ++k) { const double hz = k * b, e = std::norm(f[k]); if (hz < 2000) in += e; const double d = std::fabs(hz - 3000 * std::round(hz / 3000)); if (hz > 2300 && std::fabs(d - 535) < 120) spur += e; else if (hz > 2300) floor += e; }
        printf("filter %d reso %.2f lfo %s: at the control rate %.1f dB, rest above 2.3 kHz %.1f dB\n", type, reso, wave == 1 ? "triangle" : "saw", 10 * std::log10(spur / in), 10 * std::log10(floor / in)); } }
