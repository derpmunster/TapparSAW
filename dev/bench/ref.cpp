#include <cstdio>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main() { const char* K[] = {"Bass", "Synth", "Lead", "Pad", "Pluck"};
  for (int kind = 0; kind < 5; ++kind) for (float cut : {20000.f, 12000.f, 7000.f, 4000.f}) { Instrument i; i.synth.setMulticore(false); put(i, Cutoff, cut); put(i, FEnv, 0); put(i, Reso, .05f); put(i, FDrive, 0); put(i, FType, 1); put(i, HiPass, kind ? 110 : 10); if (kind == 3) put(i, AAtt, 300); const Heard h = listen(i, kind);
    printf("%-5s %5.0f loud %.1f |", K[kind], cut, h.loud); for (float o : h.octave) printf(" %6.1f", o); puts(""); }
  puts("ceilings"); for (int kind = 0; kind < 5; ++kind) { printf("%-5s                  |", K[kind]); for (float o : kCeiling[kind]) printf(" %6.1f", o); puts(""); }
}
