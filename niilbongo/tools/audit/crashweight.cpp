// 1.0.14: does the crash carry the one, and is it out of the way of the snare after it (the cymbal prompt's part C)? Every drum kit's crash
// (pad A14) is laid over its kick on the one, with its snare a beat later at the tempo of the kit's first groove, all of it dry.
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/crashweight.cpp -lpthread -o /tmp/nbcrashweight && /tmp/nbcrashweight
// Prints: kit, tempo | first 100 ms to the ear (K-weighted): kick alone, with the crash, how much more, and how many times as loud it is when
// every third octave counts for itself, as in an ear (energy to the power of .3, added up) | the snare's first 80 ms over what is left of the
// crash, in its body (150 to 400 Hz), its crack (1 to 4 kHz) and its wires (4 to 10 kHz), in dB | the least of the third octaves that make it
#include <cstdio>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "measure.h"
using namespace nb;
struct Two { std::vector<double> l, r; };
static Two pad(const Kit& kit, int i, float vel, size_t n) { const auto x = renderPad(kit, i, vel, 48000, n / 48000.f); Two t{std::vector<double>(n), std::vector<double>(n)}; for (size_t k = 0; k < n && 2 * k + 1 < x.size(); ++k) t.l[k] = x[2 * k], t.r[k] = x[2 * k + 1]; return t; }
static double part(const Two& t, double lo, double hi, size_t from, size_t len) { double e = 1e-15; for (auto* s : {&t.l, &t.r}) { const auto y = filt(*s, lo, hi, 48000); for (size_t k = from; k < from + len; ++k) e += y[k] * y[k]; } return 10 * std::log10(e); }
static double ear(const Two& a, const Two* b, size_t len) { double e = 1e-15; for (int c = 0; c < 2; ++c) { std::vector<double> x = c ? a.r : a.l; if (b) for (size_t k = 0; k < x.size(); ++k) x[k] += (c ? b->r : b->l)[k]; kweight(x); for (size_t k = 0; k < len; ++k) e += x[k] * x[k]; } return 10 * std::log10(e / len); }
static double sones(const Two& a, const Two* b, size_t len) { Two m = a; if (b) for (size_t k = 0; k < m.l.size(); ++k) m.l[k] += b->l[k], m.r[k] += b->r[k]; kweight(m.l); kweight(m.r);
    double n = 0; for (double f = 50; f < 14000; f *= 1.26) n += std::pow(std::pow(10, part(m, f / 1.122, f * 1.122, 0, len) / 10), .3); return n; }
int main() {
    for (int k = 0; k < kNumFactoryKits; ++k) {
        Kit kit = factoryKit(k); if (std::string(kit.pad[13].name).find("Crash") == std::string::npos) continue; kit.applyFx(0, false);
        const double bpm = kFactoryGrooves[grooveIndex(k * 16)].bpm; const size_t beat = (size_t)(48000 * 60 / bpm), n = beat + 48000 / 4;
        const Two kick = pad(kit, 0, .92f, n), crash = pad(kit, 13, .88f, n), snare = pad(kit, 2, .92f, n);
        const double alone = ear(kick, nullptr, 4800), both = ear(kick, &crash, 4800); const size_t w = 3840;
        auto over = [&](double lo, double hi) { return part(snare, lo, hi, 0, w) - part(crash, lo, hi, beat, w); };
        double least = 99, at = 0, top = -99; std::vector<std::pair<double, double>> third; for (double f = 160; f < 11000; f *= 1.26) { const double s = part(snare, f / 1.122, f * 1.122, 0, w); top = std::max(top, s); third.push_back({f, s}); }
        for (auto& t : third) if (t.second > top - 15) { const double d = t.second - part(crash, t.first / 1.122, t.first * 1.122, beat, w); if (d < least) least = d, at = t.first; } // the third octaves that make the snare: within 15 dB of its strongest
        std::printf("%-15s %3.0f BPM | kick %6.1f with crash %6.1f  %+4.1f dB, %.2f times | snare over the crash: body %5.1f crack %5.1f wires %5.1f | least %5.1f at %5.0f Hz\n", kit.name, bpm, alone, both, both - alone, sones(kick, &crash, 4800) / sones(kick, nullptr, 4800), over(150, 400), over(1000, 4000), over(4000, 10000), least, at);
    }
}
