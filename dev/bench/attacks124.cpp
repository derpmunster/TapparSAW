// The six new kinds of noise (1.24, engine/Attack.h): how loud each one is beside a saw, how long it lasts, whether it still starts at once under a slow envelope, whether Cutoff closes it, clicks at a new stroke
// and at the end, and what it costs.
//   g++ -std=c++17 -O2 -w -I. dev/bench/attacks124.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/a124 && /tmp/a124 [folder for WAVs]
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; constexpr int SR = 48000;
struct Rig { std::unique_ptr<Synth> s = std::make_unique<Synth>(); std::vector<float> l, r;
    void put(int p, float x) { s->set(p, toNorm(p, x)); }
    Rig(int kind, float hit = 1, float level = 1) { s->setSampleRate(SR); s->setMulticore(false); for (int p : {Drift, O1Level, UDrift, FEnv, SubLevel, ChMix, DlMix, RvMix, LPitch, LFilter, DistMix, AAtt}) put(p, 0); put(FType, Filter::Off); put(NoiseLevel, level); put(NoiseKind, kind); put(NoiseHit, hit); put(ASus, 1); put(ARel, 50); }
    uint64_t on(float key, float vel = .78f) { VoiceInput n; n.pitchCents = key * 100; n.gainL = n.gainR = .5f; n.velocity = vel; return s->noteOn(n); }
    void run(int n) { const size_t a = l.size(); l.resize(a + n); r.resize(a + n); for (int i = 0; i < n; i += 256) s->render(&l[a + i], &r[a + i], std::min(256, n - i)); } };
static double level(const std::vector<float>& x, size_t a, size_t n) { double e = 1e-14; for (size_t i = a; i < std::min(a + n, x.size()); ++i) e += x[i] * x[i]; return 10 * std::log10(e / n); }
static double peakOf(const std::vector<float>& x) { double m = 1e-7; for (float v : x) m = std::max(m, (double)std::fabs(v)); return 20 * std::log10(m); }
static double jump(const std::vector<float>& x, size_t a, size_t b) { double m = 0; for (size_t i = std::max<size_t>(a, 3); i < std::min(b, x.size()); ++i) m = std::max(m, (double)std::fabs(x[i] - 3 * x[i - 1] + 3 * x[i - 2] - x[i - 3])); return m; }
static void wav(const std::string& f, const std::vector<float>& l, const std::vector<float>& r) { FILE* o = fopen(f.c_str(), "wb"); if (!o) return; auto u32 = [&](uint32_t v) { fwrite(&v, 4, 1, o); }; auto u16 = [&](uint16_t v) { fwrite(&v, 2, 1, o); }; const uint32_t n = (uint32_t)l.size() * 8;
    fwrite("RIFF", 1, 4, o); u32(36 + n); fwrite("WAVEfmt ", 1, 8, o); u32(16); u16(3); u16(2); u32(SR); u32(SR * 8); u16(8); u16(32); fwrite("data", 1, 4, o); u32(n); for (size_t i = 0; i < l.size(); ++i) { fwrite(&l[i], 4, 1, o); fwrite(&r[i], 4, 1, o); } fclose(o); }
int main(int c, char** v) {
    Rig saw(0, 0, 0); saw.put(O1Level, 1); saw.on(60); saw.run(24000); const double ref = level(saw.l, 0, 9600), top = peakOf(saw.l);
    for (int k = 0; k < 9; ++k) {
        printf("%-7s", kNoises[k]); for (float key : {36.f, 48.f, 60.f, 72.f, 84.f, 96.f}) { Rig r(k); r.on(key); r.run(48000); printf(" %5.1f/%5.1f", level(r.l, 0, 9600) - ref, peakOf(r.l) - top); }
        for (float h : {0.f, .5f, 1.f}) { Rig r(k, h); r.on(60); r.run(4 * SR); double most = -200; for (int i = 0; i < 40; ++i) most = std::max(most, level(r.l, i * 480, 480)); int last = 0; for (int i = 0; i < 398; ++i) if (level(r.l, i * 480, 480) > most - 30) last = i; printf(" | hit %.1f: -30 dB at %4d ms", h, last * 10); }
        double slow, fast; { Rig r(k); r.on(60); r.run(9600); fast = level(r.l, 0, 4800); } { Rig r(k); r.put(AAtt, 1500); r.on(60); r.run(9600); slow = level(r.l, 0, 4800); }
        double open, shut; { Rig r(k); r.put(FType, 0); r.put(Cutoff, 18000); r.on(60); r.run(9600); open = level(r.l, 0, 9600); } { Rig r(k); r.put(FType, 0); r.put(Cutoff, 150); r.on(60); r.run(9600); shut = level(r.l, 0, 9600); }
        printf(" | slow envelope %.1f dB, Cutoff 150 Hz %.1f dB", slow - fast, shut - open);
        { Rig r(k, 0); r.on(60); r.run(1); auto t0 = std::chrono::steady_clock::now(); for (int j = 0; j < 40; ++j) { r.on(60 + j % 12); r.run(1200); } double t = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); printf(" | CPU %.2f %%", t / (40 * 1200. / SR) * 100); }
        // strokes on strokes in Mono, let go early, taken up again: the sharpest corner against the first stroke's
        { Rig r(k, .3f); r.put(VMode, 1); r.put(ARel, 30); r.on(60); r.run(4800); const double first = jump(r.l, 0, 4800); for (int j = 0; j < 12; ++j) { auto id = r.on(60 + j % 3); r.run(1500); r.s->noteOff(id); r.run(j * 137); } r.run(24000); printf(" | corner %.3f, again %.3f\n", first, jump(r.l, 4800, r.l.size())); }
        if (c > 1 && k > 2) { Rig r(k, .3f, .8f); for (float key : {48.f, 60.f, 72.f, 84.f, 60.f, 64.f, 67.f}) { auto id = r.on(key); r.run(SR / 2); r.s->noteOff(id); r.run(SR / 8); } wav(std::string(v[1]) + "/" + kNoises[k] + ".wav", r.l, r.r); }
    }
}
