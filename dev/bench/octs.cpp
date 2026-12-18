#include <cstdio>
#include <algorithm>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main() { std::vector<std::vector<float>> v[5]; for (int c = 0; c < 5; ++c) v[c].resize(kOctaves9 + 4); for (int p = 1; p < kNumPresets; ++p) { auto i = std::make_unique<Instrument>(); i->loadPreset(p); const Heard h = listen(*i, kPresets[p].category); auto& t = v[kPresets[p].category]; for (int o = 0; o < kOctaves9; ++o) t[o].push_back(h.octave[o]); t[9].push_back(h.loud); t[10].push_back(h.peak); t[11].push_back(h.side); t[12].push_back(h.lowSide); }
  for (int c = 0; c < 5; ++c) for (double q : {.5, .85, .97}) { printf("%-7s %3.0f%%:", kCategories[c], q * 100); for (auto& x : v[c]) { std::sort(x.begin(), x.end()); printf(" %6.1f", x[(size_t)(q * (x.size() - 1))]); } puts(""); } }
