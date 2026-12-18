#include <cstdio>
#include <memory>
#include <vector>
#include <fstream>
#include "engine/Instrument.h"
using namespace engine;
int main(int c, char** v) { // impulse responses of the reverb alone, at a few settings
    const float set[][4] = {{.6f, 2.5f, .4f, 0}, {.3f, 1.2f, .4f, 0}, {.9f, 6, .4f, 0}, {.6f, 2.5f, .2f, .5f}}; std::ofstream f(v[1], std::ios::binary);
    for (auto& s : set) { auto fx = std::make_unique<Effects>(); fx->prepare(48000); Patch p{}; for (int i = 0; i < NumParams; ++i) p.v[i] = kParams[i].def; p.v[RvMix] = 1; p.v[RvSize] = s[0]; p.v[RvDecay] = s[1]; p.v[RvDamp] = s[2]; p.v[RvAir] = s[3]; p.sr = 48000;
        std::vector<float> L(48000 * 4), R(L); for (int k = 0; k < 4000; ++k) { float a[16] = {}, b[16] = {}; fx->process(a, b, 16, p, 120); } for (size_t i = 0; i < L.size(); i += 16) { float a[16] = {}, b[16] = {}; if (!i) a[0] = b[0] = 1; fx->process(a, b, 16, p, 120); std::copy(a, a + 16, &L[i]); std::copy(b, b + 16, &R[i]); }
        f.write((char*)L.data(), L.size() * 4); f.write((char*)R.data(), R.size() * 4); } }
