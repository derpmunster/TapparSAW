// The electric guitar models' own strings, straight from the pickup: one file per note, for dev/bench/realguitar.py.
//   g++ -std=c++17 -O2 -w -DTAPPARSAW_BENCH -I. dev/bench/gnotes.cpp -o /tmp/gnotes
//   [GKIND=...] /tmp/gnotes <model name> <velocity> <seconds> <pick> <pickup> <mute> <tone> note:string ...   raw float32 mono 44.1 kHz on stdout, note after note
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "engine/Models.h"
using namespace engine;
int main(int argc, char** argv) {
    if (argc < 9) return 1; int m = -1; for (int i = 0; i < kNumInstruments; ++i) if (!std::strcmp(kInstruments[i], argv[1])) m = i; if (m < 0) return 2;
    const float vel = (float)std::atof(argv[2]), secs = (float)std::atof(argv[3]); float k[6] = {(float)std::atof(argv[4]), (float)std::atof(argv[5]), (float)std::atof(argv[6]), (float)std::atof(argv[7]), 0, 0};
    for (int a = 8; a < argc; ++a) { int note = 40, s = 0; std::sscanf(argv[a], "%d:%d", &note, &s);
        Guitar g; ModelIn in{}; in.hz = 440 * std::exp2((note - 69) / 12.f); in.vel = vel; std::copy(k, k + 6, in.k); in.sr = 44100; in.string = s - 1; const int n = (int)(secs * 44100); std::vector<float> x(n + 64, 0.f);
        g.strike(m, in, 7 + a, false); for (int i = 0; i < n; i += 16) g.render(&x[i], 16, in, 1.f);
        std::fwrite(x.data(), 4, n, stdout); }
}
