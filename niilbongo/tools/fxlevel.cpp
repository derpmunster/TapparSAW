// Level match of the FX states (1.0.8): every factory kit's first groove, 8 bars, in Dry, Room, Mix and Big, K-weighted (BS.1770).
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/fxlevel.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbfx && /tmp/nbfx [aggro] > /tmp/nbfx.txt
// Prints: kit state loudness(dB) limiter-deepest(dB) limiter-busy(%); fxlevel.py turns it into tools/fxtrims.txt (Dry is the reference since 1.0.13, so a kit sounds as loud in every state).
#include <atomic>
#include <cstdio>
#include <cmath>
#include <memory>
#include <string>
#include <thread>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
static Bq kShelf() { return {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585}; }
static Bq kHp() { return {1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621}; }
int main(int argc, char** argv) {
    const float aggro = argc > 1 ? (float)atof(argv[1]) : .5f;
    std::vector<std::string> out(kNumFactoryKits * kFxStates); std::atomic<int> next{0}; std::vector<std::thread> hands; // four at a time: a kit in a state is a job of its own
    for (int t = 0; t < 4; ++t) hands.emplace_back([&] { for (int job; (job = next++) < (int)out.size();) { const int k = job / kFxStates, st = job % kFxStates;
            auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
            { std::lock_guard<std::mutex> g(d->edit); Kit kit = factoryKit(k); kit.applyFx(st, false); kit.aggro = aggro; d->kit = kit; d->setGroove(kFactoryGrooves[firstGrooveOf(k)].number); }
            d->setTempo(d->groove.bpm); d->grooveOn = true; const int total = (int)(48000 * 60.0 / d->groove.bpm * 4 * 8);
            Bq s1 = kShelf(), h1 = kHp(), s2 = kShelf(), h2 = kHp(); float L[480], R[480]; float* o[2] = {L, R}; double e = 0; long n = 0; float gmin = 1; int blocks = 0, squeezed = 0;
            for (int at = 0; at < total; at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480; ++i) { const double l = h1.run(s1.run(L[i])), r = h2.run(s2.run(R[i])); if (at > 48000) { e += l * l + r * r; ++n; } } const float gr = d->limiting.load(); gmin = std::min(gmin, gr); ++blocks; squeezed += gr < .8f; }
            char line[80]; std::snprintf(line, sizeof line, "%d %d %.2f %.1f %.1f", k, st, -0.691 + 10 * std::log10(e / n + 1e-12), 20 * std::log10(gmin + 1e-9), 100.0 * squeezed / blocks); // and the limiter: its deepest cut in dB, % of the time beyond 2 dB
            out[job] = line; } });
    for (auto& h : hands) h.join(); for (auto& l : out) std::puts(l.c_str());
}
