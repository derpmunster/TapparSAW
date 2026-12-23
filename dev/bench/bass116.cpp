// The Bass Guitar's bare string (1.16): single notes straight from the Guitar model, before the amp and the speaker, to hold against
// recorded bass notes (dev/run-116). Writes 16-bit wavs named <hand>_<string>_<fret>_<take>.wav.
//   g++ -std=c++17 -O2 -w -DTAPPARSAW_BENCH -I. dev/bench/bass116.cpp -o /tmp/bass116
//   /tmp/bass116 <out dir> [vel] [takes] [seconds]
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "engine/Models.h"
using namespace engine;

static void wav(const std::string& path, const std::vector<float>& x, int sr) {
    FILE* f = std::fopen(path.c_str(), "wb"); const uint32_t n = (uint32_t)x.size() * 2; uint32_t u; uint16_t h; std::fwrite("RIFF", 1, 4, f); u = 36 + n; std::fwrite(&u, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f); u = 16; std::fwrite(&u, 4, 1, f);
    h = 1; std::fwrite(&h, 2, 1, f); std::fwrite(&h, 2, 1, f); u = sr; std::fwrite(&u, 4, 1, f); u = sr * 2; std::fwrite(&u, 4, 1, f); h = 2; std::fwrite(&h, 2, 1, f); h = 16; std::fwrite(&h, 2, 1, f); std::fwrite("data", 1, 4, f); std::fwrite(&n, 4, 1, f);
    for (float v : x) { const int16_t s = (int16_t)std::lround(std::clamp(v, -1.f, 1.f) * 32767); std::fwrite(&s, 2, 1, f); } std::fclose(f);
}
int main(int argc, char** argv) {
    const std::string dir = argv[1]; const float vel = argc > 2 ? std::atof(argv[2]) : .7f; const int takes = argc > 3 ? std::atoi(argv[3]) : 1; const float secs = argc > 4 ? std::atof(argv[4]) : 1.2f; const int sr = 44100;
    struct Hands { const char* name; float pick, pickup, mute, tone, human; };
    auto env = [](const char* n, float d) { const char* e = std::getenv(n); return e ? (float)std::atof(e) : d; };
    const Hands hands[] = {{"FS", env("BFSPICK", .35f), env("BFSPU", .5f), .3f, env("BFSTONE", .5f), .35f}, {"PK", env("BPKPICK", .8f), env("BPKPU", .5f), .3f, env("BPKTONE", .5f), .35f}, {"MU", env("BMUPICK", .35f), env("BMUPU", .5f), env("BMUMUTE", .6f), env("BMUTONE", .5f), .35f}, {"TH", 0, .5f, .3f, .5f, .35f}, {"FL", .35f, .5f, .3f, 0, .35f}, {"NW", .35f, .5f, .3f, 1, .35f}};
    const int open[5] = {28, 33, 38, 43, 23};
    for (const Hands& h : hands) for (int s = 0; s < 5; ++s) for (int fret : {0, 1, 2, 3, 5, 7, 9, 12, 15}) { FretHand fh; for (int t = 0; t < takes; ++t) {
        Guitar g; ModelIn in; in.sr = sr; in.hz = 440 * std::exp2((open[s] + fret - 69) / 12.f); in.vel = in.dyn = vel; const float k[6] = {h.pick, h.pickup, h.mute, h.tone, h.human, .4f}; std::memcpy(in.k, k, sizeof k); in.low = true; in.string = s; in.hand = &fh;
        const int lead = sr / 20; std::vector<float> x(lead + (size_t)(secs * sr)); g.strike(MBass, in, 12345u + 977 * t + 31 * s + fret, false);
        for (size_t i = lead; i + 16 <= x.size(); i += 16) g.render(&x[i], 16, in, .5f);
        wav(dir + "/" + h.name + "_" + std::to_string(s + 1) + "_" + std::to_string(fret) + "_" + std::to_string(t) + ".wav", x, sr);
    } }
}
