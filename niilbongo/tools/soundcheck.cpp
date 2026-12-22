// The sound check (1.0.8): renders every factory pad as its kit plays it, for soundcheck.py, which weighs it as an ear does.
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/soundcheck.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbsc && /tmp/nbsc .8 /tmp/nbsc.raw [state [kit]] > /tmp/nbsc.txt
// Every factory pad as the kit plays it (its level, effects, master chain, AGGRO 50), hit at velocity v.
// Prints: kit pad LUFS-momentary(400 ms max) LUFS-100ms-max peak raw10ms length
#include <cstdio>
#include <memory>
#include <cmath>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
// BS.1770 K-weighting at 48 kHz
Bq kShelf() { return {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585}; }
Bq kHp() { return {1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621}; }
int main(int argc, char** argv) {
    const float vel = argc > 1 ? (float)atof(argv[1]) : 1.f;
    auto fresh = [] { auto p = std::make_unique<Drums>(); p->setSampleRate(48000); return p; }; std::unique_ptr<Drums> dp = fresh(); /* a fresh engine for each pad: its hit does not depend on what was measured before it */ FILE* dump = argc > 2 ? fopen(argv[2], "wb") : nullptr; const int state = argc > 3 ? atoi(argv[3]) : 2; // 1.0.8: which FX state (0 Dry, 1 Room, 2 Mix, 3 Big); Mix is how the kits were checked before
    const int only = argc > 4 ? atoi(argv[4]) : -1; // and only this kit
    for (int k = 0; k < kNumFactoryKits; ++k) {
        if (only >= 0 && k != only) continue;
        Kit kit = factoryKit(k); kit.applyFx(state, false); for (auto& p : kit.pad) for (auto& l : p.layer) l.vary = 0; // 1.0.13: the hit as set, without its round-robin difference
        for (int i = 0; i < kPads; ++i) {
            if (kit.pad[i].empty()) continue;
            dp = fresh(); Drums& d = *dp;
            { std::lock_guard<std::mutex> g(d.edit); d.kit = kit; }
            d.flush(); d.trigger(i, vel);
            const int n = 48000 * 5; std::vector<float> L(n), R(n);
            for (int at = 0; at < n; at += 480) { float* o[2] = {L.data() + at, R.data() + at}; d.render(o, 1, 480); }
            if (dump) for (int s = 0; s < 96000; ++s) { short v = (short)std::lround(std::clamp((L[s] + R[s]) * .5f, -1.f, 1.f) * 32767); fwrite(&v, 2, 1, dump); }
            Bq s1 = kShelf(), h1 = kHp(), s2 = kShelf(), h2 = kHp();
            std::vector<double> kk(n), aa(n); float peak = 0; int last = 0;
            for (int s = 0; s < n; ++s) {
                double l = h1.run(s1.run(L[s])), r = h2.run(s2.run(R[s])); kk[s] = l * l + r * r;
                peak = std::max(peak, std::max(std::fabs(L[s]), std::fabs(R[s]))); if (std::fabs(L[s]) > 1e-4f) last = s; }
            auto winMax = [&](const std::vector<double>& e, int w) { double sum = 0, best = 0; for (int s = 0; s < n; ++s) { sum += e[s]; if (s >= w) sum -= e[s - w]; best = std::max(best, sum / w); } return best; };
            std::vector<double> raw(n); for (int s = 0; s < n; ++s) raw[s] = (L[s] * L[s] + R[s] * R[s]) / 2;
            const double km = -0.691 + 10 * std::log10(winMax(kk, 19200) + 1e-12), a2 = -0.691 + 10 * std::log10(winMax(kk, 4800) + 1e-12), r10 = 10 * std::log10(winMax(raw, 480) + 1e-12);
            std::printf("%d %d %.2f %.2f %.2f %.2f %.2f\n", k, i, km, a2, 20 * std::log10(peak + 1e-9), r10, last / 48000.);
        }
    }
}
