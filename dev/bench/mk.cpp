#include <chrono>
#include <cstdio>
#include <memory>
#include "engine/Maker.h"
using namespace engine;
int main() { // how the sound maker does: time, trouble left, loudness
    for (int kind = 0; kind < kNumKinds; ++kind) for (int seq = 0; seq < 2; ++seq) { double ms = 0, worst = 0, sum = 0, lo = 99, hi = -99; const int N = 8; for (int k = 0; k < N; ++k) { auto i = std::make_unique<Instrument>(); auto t = std::chrono::steady_clock::now(); breed(*i, kind, seq, k % kNumCharacters, 100 + k * 7 + kind * 1000 + seq * 100); ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); const Heard h = listen(*i, kind); const float q = trouble(*i, h, kind); worst = std::max<double>(worst, q); sum += q; lo = std::min<double>(lo, h.loud - kLoudness[kind]); hi = std::max<double>(hi, h.loud - kLoudness[kind]); }
        printf("%-7s %s: %.0f ms each, trouble left %.1f on average, worst %.1f, loudness %+.1f..%+.1f dB\n", kCategories[kind], seq ? "sequence" : "played  ", ms / N, sum / N, worst, lo, hi); }
    for (int role = 0; role < kNumRoles; ++role) { double ms = 0, worst = 0, lo = 99, hi = -99; for (int src = 0; src < kNumBuiltIns; ++src) { auto i = std::make_unique<Instrument>(); i->synth.imprint.set(builtInImprint(src)); auto t = std::chrono::steady_clock::now(); turnInto(*i, role); ms += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t).count(); const Heard h = listen(*i, kRoleKind[role]); worst = std::max<double>(worst, trouble(*i, h, kRoleKind[role])); const double d = h.loud - kLoudness[kRoleKind[role]]; if (std::fabs(d) > 1.5) printf("   %s %s: %+.1f dB, volume %.1f, peak %.2f\n", kBuiltIns[src].name, kRoles[role], d, real(*i, Volume), h.peak); lo = std::min(lo, d); hi = std::max(hi, d); }
        printf("turn into %-6s: %.0f ms, worst trouble %.1f, loudness %+.1f..%+.1f dB\n", kRoles[role], ms / kNumBuiltIns, worst, lo, hi); }
}
