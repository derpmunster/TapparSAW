// Renders the same events with two versions of the engine and prints a hash per case, to prove what did not change.
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
static VoiceInput note(float st, float vel = .8f) { VoiceInput v; v.pitchCents = st * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
struct Hash { uint64_t h = 1469598103934665603ull; void add(const std::vector<float>& b) { for (float f : b) { uint32_t u; std::memcpy(&u, &f, 4); h = (h ^ u) * 1099511628211ull; } } };
static void lastKey(Synth& s) {
#ifdef NEW
    s.set(SeqKeys, toNorm(SeqKeys, (float)kLastKey));
#else
    (void)s;
#endif
}
int main() {
    auto make = [](int p) { auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(48000); i->synth.setMulticore(false); i->loadPreset(p); return i; };
    auto run = [](Synth& s, Hash& h, int n) { std::vector<float> L(n), R(n); for (int i = 0; i < n; i += 256) s.render(&L[i], &R[i], std::min(256, n - i)); h.add(L); h.add(R); };
    for (int p = 0; p < kNumPresets; ++p) { // every preset as it is: one note, then notes back to back
        auto i = make(p); Hash h; Synth& s = i->synth; const float base = kPresets[p].category ? 60.f : 36.f;
        int a = s.noteOn(note(base)); run(s, h, 14000); s.noteOff(a); run(s, h, 6000);
        for (int k = 0; k < 4; ++k) { a = s.noteOn(note(base + 3 * k, .5f + .1f * k)); run(s, h, 7000 + 100 * k); s.noteOff(a); if (k & 1) run(s, h, 900); }
        run(s, h, 4000); std::printf("A %s %016llx\n", kPresets[p].name, (unsigned long long)h.h);
    }
    for (int p = 0; p < kNumPresets; ++p) { // chords in Poly
        auto i = make(p); Synth& s = i->synth; s.set(VMode, 0); Hash h; int v[4]; for (int k = 0; k < 4; ++k) v[k] = s.noteOn(note(48.f + 4 * k)); run(s, h, 9000); for (int k = 0; k < 4; ++k) { s.noteOff(v[k]); run(s, h, 700); } run(s, h, 3000);
        std::printf("B %s %016llx\n", kPresets[p].name, (unsigned long long)h.h);
    }
    for (int seq = 0; seq < 2; ++seq) for (int t = 0; t < 300; ++t) { // Mono and Legato with random keys: sequencer off, and on with Last key
        auto i = make(t * 7 % kNumPresets); Synth& s = i->synth; s.set(VMode, t & 1 ? .5f : 1.f); s.set(SeqOn, (float)seq); if (seq) lastKey(s); Hash h; Rng g{(uint32_t)(t + 11)}; std::vector<int> held;
        for (int k = 0; k < 24; ++k) {
            const float r = g.bi(); if (r > -.1f || held.empty()) { const int v = s.noteOn(note(std::round(55 + 14 * g.bi()), .55f + .4f * g.bi())); if (v >= 0) held.push_back(v); }
            else { const size_t q = (size_t)((held.size() - 1) * (.5f + .49f * g.bi()) + .5f); s.noteOff(held[q]); held.erase(held.begin() + (long)q); }
            run(s, h, 300 + (int)(1400 * (1 + g.bi())));
        }
        for (int v : held) s.noteOff(v); run(s, h, 3000); std::printf("%c %d %016llx\n", seq ? 'D' : 'C', t, (unsigned long long)h.h);
    }
}
