// What a producer would try on a synth preset (1.17): plays every one of them in the same few situations and hands the takes to dev/bench/synths117.py, which measures them.
//   synths117 <lane> <lanes> [names...]        presets with a real instrument are left out; names: only these
//   other versions of a preset come from the file in SYNTHS117, see versions117.h
// To stdout for each preset: a line (number|name|category|sequence|sub|one note at a time|frames), then the takes one after the other,
// 48 kHz stereo floats. TAKES in the script has to agree with the lengths here.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
constexpr int SR = 48000;
static VoiceInput note(float key, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
int main(int argc, char** argv) {
    const int lane = atoi(argv[1]), lanes = atoi(argv[2]); std::vector<std::string> only; for (int i = 3; i < argc; ++i) only.push_back(argv[i]);
    int seen = 0;
    for (int p = 0; p < kNumPresets; ++p) {
        const Preset& q = kPresets[p]; bool real = false; for (auto& kv : q.set) if (kv.first == InsModel && kv.second > 0) real = true; if (real) continue;
        for (const std::string& version : versions::of(q.name)) {
        if (!only.empty()) { bool want = false; for (auto& n : only) want |= n == version || n == q.name; if (!want) continue; }
        if (seen++ % lanes != lane) continue;
        auto fresh = [&] { auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(SR); i->synth.setTempo(128); i->synth.setMulticore(false); i->loadPreset(p); versions::put(i->synth, version); return i; };
        std::vector<float> all; auto run = [&](Synth& s, double sec) { int n = (int)std::lround(sec * SR); float l[256], r[256]; while (n > 0) { const int m = std::min(n, 256); s.render(l, r, m); for (int k = 0; k < m; ++k) { all.push_back(l[k]); all.push_back(r[k]); } n -= m; } };
        const int kind = versions::kind(version); const bool bass = kind == 0, one = bass || kind == 2 || kind == 5; const std::vector<int> chord = bass ? std::vector<int>{36} : one ? std::vector<int>{69} : std::vector<int>{57, 60, 64, 69};
        auto on = [&](Synth& s, const std::vector<int>& keys, float vel, int up = 0) { std::vector<int> v; for (int k : keys) { int a = s.noteOn(note((float)(k + up), vel)); if (a < 0) { s.kill(s.quietest()); a = s.noteOn(note((float)(k + up), vel)); } v.push_back(a); } return v; };
        auto off = [&](Synth& s, const std::vector<int>& v) { for (int a : v) if (a >= 0) s.noteOff(a); };
        { auto i = fresh(); Synth& s = i->synth; run(s, .05); auto v = on(s, chord, .78f); run(s, 7.95); off(s, v); run(s, 3); }                                        // 0: held for eight seconds, then let go: 11 s
        for (float vel : {.4f, 1.f}) { auto i = fresh(); Synth& s = i->synth; run(s, .05); auto v = on(s, chord, vel); run(s, 1.45); off(s, v); run(s, .5); }            // 1, 2: soft and hard: 2 s each
        { auto i = fresh(); Synth& s = i->synth; run(s, .05); for (int h = 0; h < 8; ++h) { auto v = on(s, chord, .78f); run(s, .234375); off(s, v); run(s, .234375); } run(s, .2); }  // 3: the same stab eight times, a beat apart: 4 s
        for (int o : {-12, 12}) { auto i = fresh(); Synth& s = i->synth; run(s, .05); auto v = on(s, chord, .78f, o); run(s, 1.45); off(s, v); run(s, .5); }              // 4, 5: an octave down and up: 2 s each
        { auto i = fresh(); Synth& s = i->synth; s.set(Volume, toNorm(Volume, std::max(-36.f, toReal(Volume, s.get(Volume)) - 18))); run(s, .05); auto v = on(s, one ? chord : std::vector<int>{45, 57, 60, 64, 69, 72}, 1.f); run(s, 1.95); off(s, v); } // 6: six keys played hard, 18 dB down, so that the limiter leaves it alone: 2 s
        { auto i = fresh(); Synth& s = i->synth; s.set(DistMix, 0.f); if (s.get(FDrive) > toNorm(FDrive, .15f)) s.set(FDrive, toNorm(FDrive, .15f)); s.set(FDriveType, 0.f); run(s, .05); auto v = on(s, chord, .78f); run(s, 1.95); off(s, v); }              // 7: without its distortion: 2 s
        { auto i = fresh(); Synth& s = i->synth; s.set(DlMix, 0.f); s.set(RvMix, 0.f); run(s, .05); auto v = on(s, chord, .78f); run(s, 1.95); off(s, v); }              // 8: without echo and hall: 2 s
        { auto i = fresh(); Synth& s = i->synth; run(s, .05); auto v = on(s, chord, .78f); run(s, .01); off(s, v); run(s, .94); }                                       // 9: a tap of 10 ms: 1 s
        printf("%d|%s|%d|%d|%s|%d|%zu\n", p, version.c_str(), kind, (int)q.sequence, q.sub ? q.sub : "", (int)one, all.size() / 2); fwrite(all.data(), 4, all.size(), stdout); fflush(stdout);
        }
    }
}
