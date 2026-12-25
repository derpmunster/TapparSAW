// AGGRO changes the sound, not the loudness (Eetu): how loud one factory kit is at AGGRO 0, 10 ... 100 in each FX state, for aggrotrim.py.
//   aggroloud <kit> [limiter]    prints: state step groove loudness(LUFS) peak(dB) RMS(dB) limiter-deepest(dB)
// Three main grooves of the kit, four bars each, K-weighted (BS.1770). The limiter is off unless asked for, so that a trim in dB is exactly
// the change in loudness and one round of measuring is enough.
#include <cmath>
#include <cstdio>
#include <memory>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
static Bq kShelf() { return {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585}; }
static Bq kHp() { return {1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621}; }
int main(int argc, char** argv) {
    const int k = argc > 1 ? atoi(argv[1]) : 0; const bool limit = argc > 2;
    std::vector<int> mains; for (int i = 0; i < kNumFactoryGrooves; ++i) if (kFactoryGrooves[i].kit == groovesOf(k) && kFactoryGrooves[i].number < kBrushGrooves && (!std::strcmp(kFactoryGrooves[i].label, "Main") || k >= kFirstCinema)) /* a cinematic groove has no variations */ mains.push_back(kFactoryGrooves[i].number);
    const int pick[3] = {mains[0], mains[mains.size() / 3], mains[2 * mains.size() / 3]};
    for (int st = 0; st < kFxStates; ++st) for (int step = 0; step < kAggroSteps; ++step) for (int gr = 0; gr < 3; ++gr) {
        auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
        { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(k); d->kit.applyFx(st, false); d->kit.aggro = (float)step / (kAggroSteps - 1); if (!limit) d->kit.master[MLimit] = 0; d->setGroove(pick[gr]); }
        d->setTempo(d->groove.bpm); d->grooveOn = true; const int total = (int)(48000 * 60.0 / d->groove.bpm * 4 * 4);
        Bq s1 = kShelf(), h1 = kHp(), s2 = kShelf(), h2 = kHp(); float L[480], R[480]; float* o[2] = {L, R}; double e = 0, rms = 0; long n = 0; float peak = 0, deep = 1;
        for (int at = 0; at < total; at += 480) { d->render(o, 1, 480); deep = std::min(deep, d->limiting.load());
            for (int i = 0; i < 480; ++i) { peak = std::max(peak, std::max(std::fabs(L[i]), std::fabs(R[i]))); const double l = h1.run(s1.run(L[i])), r = h2.run(s2.run(R[i])); if (at > 24000) { e += l * l + r * r; rms += L[i] * L[i] + R[i] * R[i]; ++n; } } }
        std::printf("%d %d %d %.2f %.2f %.2f %.2f\n", st, step, gr, -0.691 + 10 * std::log10(e / n + 1e-12), 20 * std::log10(peak + 1e-9), 10 * std::log10(rms / n / 2 + 1e-12), 20 * std::log10(deep + 1e-9));
    }
}
