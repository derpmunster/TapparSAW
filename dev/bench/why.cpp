// loudness and peak of one preset with parts switched off, to see what makes it quiet
#include <cstdio>
#include <cstring>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main(int c, char** a) { for (int k = 1; k < c; ++k) for (int p = 1; p < kNumPresets; ++p) if (!std::strcmp(a[k], kPresets[p].name)) { auto run = [&](const char* what, std::vector<std::pair<int, float>> set) { Instrument i; i.loadPreset(p); for (auto& s : set) put(i, s.first, s.second); const Heard h = listen(i, kPresets[p].category); printf("   %-18s loud %.1f peak %.2f |", what, h.loud, h.peak); for (float o : h.octave) printf(" %.0f", o); puts(""); };
  puts(a[k]); run("as is", {}); run("filter open", {{Cutoff, 20000}, {FType, 1}}); run("no fx", {{DistMix, 0}, {CMix, 0}, {PhMix, 0}, {ChMix, 0}, {RvMix, 0}, {DlMix, 0}}); run("no eq", {{EOn, 0}}); run("no low cut", {{HiPass, 10}, {ELoCut, 10}}); run("sustain", {{ASus, 1}}); } }
