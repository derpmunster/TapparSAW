// Where a held note ends up with a pitch envelope, before and after: prints cents against the key over time.
#include <cstdio>
#include <memory>
#include "engine/Instrument.h"
using namespace engine;
static double cents(const std::vector<float>& x, double near) { double best = 0, at = 0; for (double c = -900; c <= 900; c += 2) { const double w = 6.283185307179586 * near * std::exp2(c / 1200) / 48000; double a = 0, b = 0; for (size_t i = 0; i < x.size(); ++i) { const double h = .5 - .5 * std::cos(6.2831853 * i / x.size()); a += x[i] * h * std::cos(w * i); b += x[i] * h * std::sin(w * i); } if (a * a + b * b > best) best = a * a + b * b, at = c; } return at; }
int main() {
    for (int old = 0; old < 2; ++old) for (float att : {0.f, 40.f}) for (float sus : {0.f, .3f, 1.f}) { auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); auto set = [&](int p, float v) { s.set(p, toNorm(p, v)); };
        set(O1Level, 0); set(O2Wave, 3); set(O2Level, 1); set(Cutoff, 20000); set(FEnv, 0); set(Drift, 0); set(PEnv, -5); set(FAtt, att); set(FDec, 200); set(FSus, sus); set(ARel, 800); s.leaning = old; VoiceInput v; v.pitchCents = 6000; v.gainL = v.gainR = .5f; const int n = s.noteOn(v); printf("%s attack %2.0f sustain %.1f:", old ? "before" : "now   ", att, sus);
        for (int k = 0; k < 10; ++k) { std::vector<float> L(4800), R(4800); if (k == 7) s.noteOff(n); s.render(L.data(), R.data(), 4800); printf(" %5.0f", cents(L, 261.626)); } puts(""); }
}
