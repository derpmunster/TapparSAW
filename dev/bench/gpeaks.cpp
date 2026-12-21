// Every Guitars preset at full velocity (1.13 ledger): E2, E3 and E4 struck together, 3 s. Peak against the 1.5 ceiling, RMS.
//   g++ -std=c++17 -O2 -w -I. dev/bench/gpeaks.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/gpeaks && /tmp/gpeaks
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
int main() { for (int p = 0; p < kNumPresets; ++p) { if (!kPresets[p].sub || std::strcmp(kPresets[p].sub, "Guitars")) continue; auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setTempo(120); i->loadPreset(p); s.set(SeqOn, 0);
    std::vector<float> L(48000 * 3), R(L); VoiceInput v; v.gainL = v.gainR = .7f; v.velocity = 1; const bool bass = s.get(O1Oct) * 4 < 1.5f; for (int n : {40, 52, 64}) { v.pitchCents = 100.f * (bass ? n - 12 : n); s.noteOn(v); } s.render(L.data(), R.data(), (int)L.size());
    float pk = 0; double e = 0; for (size_t k = 0; k < L.size(); ++k) { pk = std::max(pk, std::max(std::fabs(L[k]), std::fabs(R[k]))); e += .5 * (L[k] * L[k] + R[k] * R[k]); }
    std::printf("%-28s peak %.2f  rms %6.1f dB  trim %.1f\n", kPresets[p].name, pk, 10 * std::log10(e / L.size() + 1e-20), kPresets[p].trimDb); } }
