// What a dropped recording goes through, with sounds nobody would record: Morph's analysis and the wave editor's cycle.
//   SoundFuzz <rounds> <seed>    every number that comes out must be one, and within its range
#include <cstdio>
#include <cmath>
#include <vector>
#include "engine/Cycle.h"
#include "engine/Imprint.h"
using namespace engine;
struct Dice { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } double f(double a, double b) { return a + (b - a) * (u() / 4294967296.); } bool one(int in) { return u() % in == 0; } };
int main(int argc, char** argv) {
    const int rounds = argc > 1 ? atoi(argv[1]) : 60; const uint32_t seed = argc > 2 ? (uint32_t)atoi(argv[2]) : 1; int bad = 0, bodies = 0, waves = 0, none = 0;
    for (int r = 0; r < rounds; ++r) {
        Dice g{seed * 7919u + (uint32_t)r * 104729u + 17u}; for (int k = 0; k < 5; ++k) g.u();
        static const double rates[] = {8000, 11025, 22050, 44100, 48000, 88200, 96000, 192000}; double rate = rates[g.u() % 8]; if (g.one(9)) rate = std::exp(g.f(0, 14));
        const double most = g.one(12) ? 3 : 1.2; const size_t n = g.one(6) ? g.u() % 6000 : g.one(10) ? 2048 * (1 + g.u() % 12) : (size_t)(g.f(.02, most) * std::clamp(rate, 4000., 96000.)); std::vector<float> x(n, 0.f);
        const int parts = g.u() % 7; for (int p = 0; p < parts; ++p) {
            const int kind = g.u() % 7; const double loud = std::exp(g.f(-9, 1)), hz = std::exp(g.f(2.5, 9.5)), fall = g.one(2) ? g.f(0, 30) : 0, bend = g.one(3) ? g.f(-2, 2) : 0, from = g.one(3) ? g.f(0, 1) * n : 0, to = g.one(3) ? g.f(0, 1) * n : n; double at = g.f(0, 1); const int most2 = 1 + g.u() % 20;
            for (size_t i = (size_t)from; i < (size_t)to && i < n; ++i) { const double t = (i - from) / std::max(rate, 1.), e = loud * std::exp(-t * fall); at += hz * std::exp2(bend * t) / std::max(rate, 1.); double y = 0;
                switch (kind) { case 0: y = std::sin(6.283185 * at); break; case 1: for (int h = 1; h <= most2; ++h) y += std::sin(6.283185 * h * at) / h; break; case 2: y = g.f(-1, 1); break; case 3: y = i % (size_t)(1 + 4000 / most2) == 0; break; case 4: y = 1; break; case 5: y = at - std::floor(at) < .5 ? 1 : -1; break; default: y = std::sin(6.283185 * at + 5 * std::sin(6.283185 * at * 1.414)); }
                x[i] += (float)(y * e); } }
        for (float& v : x) v = std::isfinite(v) ? std::clamp(v, -8.f, 8.f) : 0; // as readAudio() hands them over
        bool ok = true; auto good = [&](double v, double a, double b) { ok &= std::isfinite(v) && v >= a && v <= b; };
        Wave w{}; if (waveFromAudio(x, rate, w)) { ++waves; float top = 0; for (float v : w) good(v, -1.0001, 1.0001), top = std::max(top, std::fabs(v)); ok &= top > .99f; }
        Imprint im; if (analyse(x.data(), x.size(), rate, "Test", im)) { const BodyModel& b = *im.body; ++bodies; none += !b.modes; good(b.modes, 0, BodyModel::kModes); good(b.ref, 10, 20000); good(b.held, 0, 1); good(b.knock, 0, 100); good(b.breath, 0, 100); good(b.swell, 0, 100); good(b.fade, 0, 100); double all = 0; for (int k = 0; k < b.modes; ++k) { good(b.ratio[k], .001, 2000); good(b.gain[k], 0, 1.001); good(b.ring[k], 0, 1000); all += b.gain[k] * b.gain[k]; } if (b.modes) good(all, .98, 1.02); for (float v : b.tone) good(v, -200, 200); good(b.hit, 0, 1e4); good(b.sing, 0, 1e4); }
        if (!ok) { ++bad; if (bad < 6) printf("FAIL  round %d of seed %u: %zu samples at %.0f Hz\n", r, seed, n, rate); }
    }
    printf("%d sounds, %d bodies (%d with nothing that rings), %d waves, %d failed\n", rounds, bodies, none, waves, bad); return bad;
}
