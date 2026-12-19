// Loudness of every kit's first groove (4 bars) at AGGRO 0, 10 ... 100 %, in one FX state; aggrotrim.py uses it to keep AGGRO from changing the loudness.
//   built and run by aggrotrim.py: aggroloud <state>   prints: step mean-dB
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include <cstdio>
#include <memory>
using namespace nb;
int main(int argc, char** argv) {
  const int state = argc > 1 ? atoi(argv[1]) : 2;
  for (int a = 0; a <= 10; ++a) { double sum = 0; int kits = 0;
    for (int k = 0; k < kNumFactoryKits; ++k) {
      auto d = std::make_unique<Drums>(); d->setSampleRate(44100);
      { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(k); d->kit.applyFx(state, false); d->kit.aggro = a / 10.f; d->setGroove(kFactoryGrooves[firstGrooveOf(k)].number); }
      d->setTempo(d->groove.bpm); d->grooveOn = true; const int total = (int)(44100 * 60.0 / d->groove.bpm * 4 * 4);
      float L[256], R[256]; float* o[2] = {L, R}; double e = 0, hp = 0, last = 0; long n = 0;
      for (int at = 0; at < total; at += 256) { d->render(o, 1, 256); for (int i = 0; i < 256; ++i) { const double x = .5 * (L[i] + R[i]); hp = .995 * (hp + x - last); last = x; if (at > 44100) { e += hp * hp; ++n; } } }
      sum += 10 * std::log10(e / n + 1e-12); ++kits;
    }
    printf("%d %.2f\n", a, sum / kits); }
}
