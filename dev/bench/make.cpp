#include <cstdio>
#include <chrono>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main() { auto now = [] { return std::chrono::steady_clock::now(); };
  for (int src : {1, 8, 10, 15, 16, 17, 23, 27, 29, 32}) for (int r = 0; r < kNumRoles; ++r) { auto i = std::make_unique<Instrument>(); i->synth.imprint.set(builtInImprint(src)); auto t = now(); turnInto(*i, r); const double ms = std::chrono::duration<double>(now() - t).count() * 1000; const Heard h = listen(*i, kRoleKind[r]); printf("%-24s %4.0f ms loud %6.1f peak %.2f side %5.1f vol %+5.1f | eq", i->name, ms, h.loud, h.peak, h.side, real(*i, Volume)); if (real(*i, E1G)) printf(" %.0f Hz %.1f", real(*i, E1F), real(*i, E1G)); if (real(*i, E2G)) printf(" %.0f Hz %.1f", real(*i, E2F), real(*i, E2G)); if (real(*i, EHiG)) printf(" shelf %.1f", real(*i, EHiG)); printf(" | trouble %.1f | octaves", trouble(*i, h, kRoleKind[r])); for (float o : h.octave) printf(" %.0f", o); puts(""); }
  for (int k = 0; k < 5; ++k) for (int c = 0; c < 10; ++c) { auto i = std::make_unique<Instrument>(); auto t = now(); breed(*i, k, c % 3 == 2, c, 100 * k + c); const double ms = std::chrono::duration<double>(now() - t).count() * 1000; const Heard h = listen(*i, k); printf("%-7s %-8s %-20s %4.0f ms loud %6.1f peak %.2f side %5.1f vol %+5.1f trouble %.1f | octaves", kCategories[k], kCharacters[c], i->name, ms, h.loud, h.peak, h.side, real(*i, Volume), trouble(*i, h, k)); for (float o : h.octave) printf(" %.0f", o); puts(""); } }
