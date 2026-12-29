// How much a note's beginning (1.24, Noise type Breath to Glass) stands out in a sound: the loudest 20 ms with it against the same moment without it, and against the note a second later (dB, over 200 Hz).
//   SYNTHS117=<changes file> starts124 "Init@Name"...
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
#include "versions117.h"
using namespace engine;
static std::vector<float> play(const std::string& n, bool with) { auto R = std::make_unique<Synth>(); Synth& s = *R; s.setSampleRate(48000); s.setMulticore(false); applyPreset(versions::preset(n), [&](int i, float v) { s.set(i, v); }); versions::put(s, n); if (!with) s.set(NoiseLevel, 0); s.set(RvMix, 0); s.set(DlMix, 0);
    std::vector<int> v; for (float k : {57.f, 60.f, 64.f}) { VoiceInput in; in.pitchCents = k * 100; in.gainL = in.gainR = .5f; v.push_back(s.noteOn(in)); } std::vector<float> l(72000), r(72000), o(72000); for (int i = 0; i < 72000; i += 240) s.render(&l[i], &r[i], 240); double a = 0; for (int i = 0; i < 72000; ++i) { const double x = .5 * (l[i] + r[i]); a += (x - a) * .026; o[i] = (float)(x - a); } return o; }
static double at(const std::vector<float>& x, int ms) { double e = 1e-12; for (int i = ms * 48; i < (ms + 20) * 48; ++i) e += x[i] * x[i]; return 10 * std::log10(e / 960); }
int main(int c, char** v) { for (int i = 1; i < c; ++i) { const auto a = play(v[i], true), b = play(v[i], false); double most = -99, plain = -99; int when = 0; for (int t = 0; t < 400; t += 10) if (at(a, t) - at(b, t) > 3 && at(a, t) > most) { most = at(a, t); plain = at(b, t); when = t; } int end = 0; for (int t = 0; t < 1400; t += 10) if (at(a, t) - at(b, t) > 1) end = t; printf("%-28s start %5.1f dB at %3d ms, without it %5.1f, the note at 1 s %5.1f; over it by 1 dB until %d ms\n", v[i], most, when, plain, at(b, 1000), end); } }
