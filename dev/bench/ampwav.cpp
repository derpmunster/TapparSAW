// A recording of a guitar's raw signal through one of the synth's amps, for setting them against the same playing through a real amp.
//   g++ -std=c++17 -O2 -w -DTAPPARSAW_BENCH -I. dev/bench/ampwav.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/ampwav
//   /tmp/ampwav in.f32 out.f32 <level dB> <type 18-21, 0 none> <drive> <tone> <cabinet 0/1>     raw mono float32, 44.1 kHz
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
#include <sstream>
#include <string>
#include <atomic>
#include <thread>
#include <functional>
#include <map>
#define private public
#include "engine/Instrument.h"
using namespace engine;
int main(int argc, char** argv) {
    if (argc < 8) return 1; std::vector<float> x; { FILE* f = std::fopen(argv[1], "rb"); if (!f) return 1; std::fseek(f, 0, SEEK_END); x.resize(std::ftell(f) / 4); std::rewind(f); std::fread(x.data(), 4, x.size(), f); std::fclose(f); }
    const float g = (float)std::pow(10., std::atof(argv[3]) / 20); const int type = std::atoi(argv[4]); const float drive = (float)std::atof(argv[5]), tone = (float)std::atof(argv[6]); const bool cab = std::atoi(argv[7]);
    auto fx = std::make_unique<Effects>(); fx->sr = 44100; std::vector<float> v(NumParams, 0.f); v[InsModel] = 28; v[DistType] = (float)type; v[DistMix] = 1; v[DistTone] = tone; v[O1Oct] = 2; // a humbucker's box
    std::vector<float> L(x), R; for (float& s : L) s *= g; R = L; fx->toneNow = tone;
    for (size_t i = 0; i + 64 <= L.size(); i += 64) { if (type >= 18) fx->distort(&L[i], &R[i], 64, type, drive, tone, 1); if (cab) fx->cabinet(&L[i], &R[i], 64, v.data()); }
    FILE* f = std::fopen(argv[2], "wb"); std::fwrite(L.data(), 4, L.size(), f); std::fclose(f);
}
