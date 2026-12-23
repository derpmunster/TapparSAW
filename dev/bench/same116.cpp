// 1.16: what isn't a guitar or a bass may not change by a single sample. Built from two trees and compared line by line:
//   g++ -std=c++17 -O2 -w -I <tree> dev/bench/same116.cpp <tree>/engine/{Imprints,Bodies,AudioFile}.cpp -lpthread -o /tmp/same_now
//   for i in 0 1 2 3; do /tmp/same_now $i 4 [pianos] > /tmp/now.$i & done; wait; cat /tmp/now.? | sort | diff - /tmp/before.txt
// Every preset that is not a guitar (and with `pianos` not an acoustic piano either): a note, notes back to back, a chord; then the phrases on a synth sound.
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
#include "engine/ChopMidi.h"
using namespace engine;
static VoiceInput note(float st, float vel = .8f) { VoiceInput v; v.pitchCents = st * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
struct Hash { uint64_t h = 1469598103934665603ull; void add(const void* p, size_t n) { for (size_t i = 0; i < n; ++i) h = (h ^ ((const uint8_t*)p)[i]) * 1099511628211ull; } };
int main(int argc, char** argv) {
    const int from = argc > 2 ? atoi(argv[1]) : 0, step = argc > 2 ? atoi(argv[2]) : 1; const bool pianos = argc > 3;
    auto make = [](int p) { auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(48000); i->synth.setMulticore(false); i->loadPreset(p); return i; };
    auto run = [](Synth& s, Hash& h, int n) { std::vector<float> L(n), R(n); for (int i = 0; i < n; i += 256) s.render(&L[i], &R[i], std::min(256, n - i)); h.add(L.data(), 4 * L.size()); h.add(R.data(), 4 * R.size()); };
    int k = 0;
    for (int p = 0; p < kNumPresets; ++p) { float m = 0; for (auto& q : kPresets[p].set) if (q.first == InsModel) m = q.second; const int f = familyOf((int)m); if (f == FamGuitar || (pianos && f == FamPiano) || k++ % step != from) continue;
        auto i = make(p); Hash h; Synth& s = i->synth; const float base = kPresets[p].category ? 60.f : 36.f;
        int a = s.noteOn(note(base)); run(s, h, 9000); s.noteOff(a); run(s, h, 3000);
        for (int j = 0; j < 3; ++j) { a = s.noteOn(note(base + 3 * j, .5f + .1f * j)); run(s, h, 4000 + 100 * j); s.noteOff(a); if (j & 1) run(s, h, 900); }
        int v[4]; for (int j = 0; j < 4; ++j) v[j] = s.noteOn(note(48.f + 4 * j)); run(s, h, 6000); for (int j = 0; j < 4; ++j) { s.noteOff(v[j]); run(s, h, 500); } run(s, h, 2000); std::printf("preset %s %016llx\n", kPresets[p].name, (unsigned long long)h.h); }
    for (int c = from; c < kNumPhrases; c += step) { ChopSettings a; a.on = 1; a.chop = c; a.flair = c & 1; a.player = 0; /* as a project from before 1.16 has it */ Hash h; for (int key = 0; key < 12; key += 5) { a.key = key; for (const ChopEvent& e : chopNotes(a, key, -1, 2)) h.add(&e.at, 8), h.add(&e.len, 8), h.add(&e.note, 4), h.add(&e.vel, 4); }
        if (c % 40 < 4) { auto i = make(1 + c % 60); a.key = -1; i->synth.setChops(a); i->synth.setTempo(128); const int v = i->synth.noteOn(note(45)); run(i->synth, h, 48000); i->synth.noteOff(v); run(i->synth, h, 4000); }
        std::printf("phrase %s %016llx\n", kChops[c].name, (unsigned long long)h.h); }
}
