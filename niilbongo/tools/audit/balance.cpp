// The energy of every pad at every velocity step (mono, its kit Dry): K-weighted, 300 to 2500 Hz and above 2.5 kHz, for balance.py.
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/balance.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbbal
//   seq 0 22 | xargs -P4 -I{} sh -c '/tmp/nbbal {} > /tmp/nbbal_{}.txt' && cat /tmp/nbbal_*.txt > /tmp/nbbal.txt      (about a minute)
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "measure.h"
using namespace nb;
int main(int argc, char** argv) {
    const int k = argc > 1 ? std::atoi(argv[1]) : 0; Kit base = factoryKit(k); base.applyFx(0, false);
    for (int i = 0; i < kPads; ++i) for (int v = 1; v <= 10 && !base.pad[i].empty(); ++v) {
        auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
        { std::lock_guard<std::mutex> g(d->edit); d->kit = base; Pad& p = d->kit.pad[i]; p.fx.pan = p.fx.reverb = p.fx.delay = 0; for (auto& l : p.layer) l.vary = 0; // the hit as set, without its round-robin difference
          float* m = d->kit.master; m[MComp] = m[MGlue] = m[MTape] = m[MLimit] = 0; }
        d->flush(); d->trigger(i, v / 10.f); const int n = 96000; std::vector<float> L(n), R(n);
        for (int at = 0; at < n; at += 480) { float* o[2] = {L.data() + at, R.data() + at}; d->render(o, 1, 480); }
        std::vector<double> x(n); for (int s = 0; s < n; ++s) x[s] = (L[s] + R[s]) / 2;
        const double mid = energy(filt(x, 300, 2500, 48000)), high = energy(filt(x, 2500, 0, 48000)); kweight(x);
        std::printf("%d %d %d %.6g %.6g %.6g\n", k, i, v, energy(x), mid, high);
    }
}
