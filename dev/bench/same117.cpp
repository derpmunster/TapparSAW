// What the presets play, as one number each: a sum over every bit that comes out. For two builds of the same engine (another processor, before and after a change that nobody may hear).
//   same117 <every how manyth preset> <first> [calm: no wave, octave, stack or filter picked anew and no EQ moved under the held keys, which blend since 1.17]
// At four sample rates, with blocks of any length, keys that come one by one, bends, the wheel, knobs that move, notes that end, and a playing song for every fifth.
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;

static bool blends(int i) { for (auto& q : kOsc) if (i == q.wave || i == q.oct || i == q.voices || i == q.stack || i == q.invert) return true; return i == O1Oct || i == FType || i == FDriveType || (i >= EOn && i <= EHiCut); }
int main(int argc, char** argv) {
    const bool calm = argc > 3;
    const int step = argc > 1 ? atoi(argv[1]) : 1, first = argc > 2 ? atoi(argv[2]) : 0; static const int rates[4] = {48000, 44100, 96000, 88200};
    for (int p = first; p < kNumPresets; p += step) {
        std::mt19937 dice(p * 7919 + 13); auto any = std::make_unique<Instrument>(); Synth& s = any->synth; const int sr = rates[p % 4]; uint64_t sum = 1469598103934665603ull; std::vector<float> l(512), r(512);
        s.setSampleRate(sr); s.setTempo(90 + p % 80); s.setMulticore(false); any->loadPreset(p);
        auto play = [&](int n) {
            while (n > 0) { const int m = std::min<int>(n, 1 + dice() % 512); s.render(l.data(), r.data(), m); n -= m;
                for (int k = 0; k < m; ++k) for (float x : {l[k], r[k]}) { uint32_t bits; x += 0.f /* no minus zero */; std::memcpy(&bits, &x, 4); sum = (sum ^ bits) * 1099511628211ull; } } };
        const std::vector<int> keys = kPresets[p].category == 0 ? std::vector<int>{31, 43} : std::vector<int>{45, 57, 64, 72}; std::vector<int> voice; std::vector<VoiceInput> in;
        for (int k : keys) { VoiceInput x; x.pitchCents = k * 100.f; x.velocity = .3f + .1f * (k % 7); x.gainL = x.gainR = .6f; in.push_back(x); voice.push_back(s.noteOn(x)); play(sr / 40); }
        play(sr / 5);
        for (int k = 0; k < 6; ++k) { // the hand bends all keys, moves the wheel and one knob or other
            for (size_t q = 0; q < voice.size(); ++q) { in[q].pitchCents += 25; s.setInput(voice[q], in[q]); }
            s.setWheel(k / 6.f); if (const int knob = (int)(dice() % NumParams); knob != InsModel && !(calm && blends(knob))) s.set(knob, (dice() % 1000) / 999.f); play(sr / 30); }
        for (int k : {RvSize, RvDecay, RvDamp, RvMix, Cutoff, DlTime}) { s.set(k, (dice() % 1000) / 999.f); play(sr / 40); }
        for (int v : voice) s.noteOff(v); play(sr / 4); if (p % 5 == 0) { s.setTransport(true, 3.5); play(sr / 10); }
        printf("%d %016llx %s\n", p, (unsigned long long)sum, kPresets[p].name);
    }
}
