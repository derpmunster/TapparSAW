// Broken project data must never crash the synth or make it produce anything but numbers.
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Dice { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } };
static bool play(Instrument& in, float& peak) {
    VoiceInput v; v.pitchCents = 6000; v.gainL = v.gainR = .5f; v.velocity = .8f; in.synth.setSampleRate(48000); int h = in.synth.noteOn(v);
    float L[256], R[256]; bool fin = true; for (int b = 0; b < 12; ++b) { in.synth.render(L, R, 256); for (int i = 0; i < 256; ++i) { fin &= std::isfinite(L[i]) && std::isfinite(R[i]); peak = std::max(peak, std::fabs(L[i])); } if (b == 8) in.synth.noteOff(h); }
    return fin;
}
int main(int argc, char** argv) {
    const int rounds = argc > 1 ? atoi(argv[1]) : 4000; Dice g{argc > 2 ? (uint32_t)atoi(argv[2]) : 12345u}; int bad = 0, loaded = 0; float peak = 0;
    std::vector<std::vector<uint8_t>> seeds;
    for (int p : {1, 40, 120, 250, 335, 400, 520, 600, 655}) { auto a = std::make_unique<Instrument>(); a->loadPreset(p); if (p % 2) { ChopSettings c; c.on = 1; c.chop = p * 7 % kNumChops; c.flair = 1; c.speed = p % 3; c.swing = p % 101; a->synth.setChops(c); } seeds.push_back(a->save()); } // some with Axechops on (since 1.9)
    for (int i = 3; i < argc; ++i) if (FILE* f = fopen(argv[i], "rb")) { std::vector<uint8_t> d(1 << 20); d.resize(fread(d.data(), 1, d.size(), f)); fclose(f); seeds.push_back(d); }
    auto ins = std::make_unique<Instrument>();
    for (int r = 0; r < rounds; ++r) {
        std::vector<uint8_t> d = seeds[g.u() % seeds.size()]; const int kind = r % 6;
        if (kind == 0) d.resize(g.u() % (d.size() + 1));                                                  // cut short
        else if (kind == 1) for (int k = 0, n = 1 + g.u() % 40; k < n; ++k) d[g.u() % d.size()] = (uint8_t)g.u(); // bytes changed anywhere
        else if (kind == 2) for (int k = 0, n = 1 + g.u() % 12; k < n; ++k) d[16 + g.u() % std::min<size_t>(d.size() - 16, 1400)] = (uint8_t)g.u(); // in the parameters
        else if (kind == 3) { for (int k = 0, n = 1 + g.u() % 6; k < n; ++k) { const uint32_t v[] = {0xFFFFFFFFu, 0x7FFFFFFFu, 0x80000000u, 0x7FC00000u, 0x7F800000u, 0xFF800000u, 100000u, 0x7F7FFFFFu}; const size_t at = (g.u() % (d.size() / 4)) * 4; std::memcpy(&d[at], &v[g.u() % 8], 4); } }
        else if (kind == 5) for (int k = 0, n = 1 + g.u() % 10; k < n; ++k) d[d.size() - 1 - g.u() % std::min<size_t>(d.size(), 140)] = (uint8_t)g.u(); // the Axechops tail at the very end
        else { const size_t at = d.size() - 1 - g.u() % std::min<size_t>(d.size() - 1, 6000); for (size_t i = at; i < d.size() && i < at + 64; ++i) d[i] = (uint8_t)g.u(); } // near the end: body, order, waves
        if (kind != 0 && kind != 1) std::memcpy(&d[0], seeds[0].data(), 4); // keep the magic so the rest is read
        int mc = 0; bool knobs = false; const bool ok = r % 2 ? ins->load(d.data(), d.size(), &mc, &knobs) : ins->load(d.data(), d.size()); loaded += ok; // as a project (with Axechops) or as a preset
        if (!play(*ins, peak)) { ++bad; printf("FAIL  round %d kind %d: not a number\n", r, kind); FILE* f = fopen("/tmp/statefuzz-bad.bin", "wb"); fwrite(d.data(), 1, d.size(), f); fclose(f); if (bad > 3) break; ins = std::make_unique<Instrument>(); }
        auto again = ins->save(); auto two = std::make_unique<Instrument>(); if (!two->load(again.data(), again.size())) { ++bad; printf("FAIL  round %d: its own save does not load\n", r); }
    }
    printf("%d rounds, %d loaded, loudest %.2f, %d failed\n", rounds, loaded, peak, bad); return bad;
}
