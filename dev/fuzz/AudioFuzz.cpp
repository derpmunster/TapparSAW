#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include "engine/Imprint.h"
using namespace engine;
struct Dice { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } };
static std::vector<uint8_t> wav(int fmt, int ch, int bits, int rate, int frames, Dice& g) {
    std::vector<uint8_t> o; auto p32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back(uint8_t(v >> 8 * i)); }; auto p16 = [&](uint32_t v) { o.push_back(uint8_t(v)); o.push_back(uint8_t(v >> 8)); }; auto tag = [&](const char* t) { o.insert(o.end(), t, t + 4); };
    const uint32_t bytes = (uint32_t)frames * ch * bits / 8; tag("RIFF"); p32(36 + bytes); tag("WAVE"); tag("fmt "); p32(16); p16(fmt); p16(ch); p32(rate); p32(rate * ch * bits / 8); p16(ch * bits / 8); p16(bits); tag("data"); p32(bytes); for (uint32_t i = 0; i < bytes; ++i) o.push_back((uint8_t)g.u()); return o;
}
int main(int argc, char** argv) {
    const int rounds = argc > 1 ? atoi(argv[1]) : 20000; Dice g{4242}; int read = 0, bad = 0;
    for (int r = 0; r < rounds; ++r) {
        const int bitsOf[] = {8, 16, 24, 32, 64, 0, 12}; std::vector<uint8_t> d = wav(r % 7 == 0 ? 3 : r % 11 == 0 ? 0xFFFE : 1, 1 + g.u() % 3, bitsOf[g.u() % 7], 8000 + g.u() % 90000, g.u() % 3000, g);
        const int how = g.u() % 5;
        if (how == 0) d.resize(g.u() % (d.size() + 1)); else if (how == 1) for (int k = 0; k < 6; ++k) d[g.u() % std::min<size_t>(d.size(), 48)] = (uint8_t)g.u();
        else if (how == 2) { const uint32_t v[] = {0xFFFFFFFFu, 0x7FFFFFFFu, 0x80000000u, 0u, 1u, 0xFFFFu}; const size_t at = 4 * (g.u() % 11); std::memcpy(&d[at], &v[g.u() % 6], 4); }
        else if (how == 3) { d.assign(200 + g.u() % 4000, 0); for (auto& b : d) b = (uint8_t)g.u(); if (g.u() & 1) { d[0] = 0xFF; d[1] = 0xFB; } if (g.u() % 3 == 0) std::memcpy(d.data(), "ID3\3\0\0\x7f\x7f\x7f\x7f", 10); }
        std::vector<float> m; double rate = 0; if (d.empty()) d.push_back(0);
        if (readAudio(d.data(), d.size(), m, rate)) { ++read; bool ok = rate > 0 && std::isfinite(rate); for (float x : m) ok &= std::isfinite(x); if (!ok) { ++bad; if (bad < 5) printf("FAIL  round %d how %d: rate %g or a sample is not a number\n", r, how, rate); } }
    }
    printf("%d rounds, %d read, %d failed\n", rounds, read, bad); return bad;
}
