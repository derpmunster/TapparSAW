// The cutoff knob across each preset (1.5): loudness and brightness with the knob moved from the preset's own place, in steps
// of 0.05 of the knob (half an octave). Prints: how far the knob goes down before the sound loses 12 dB, how far up before it
// is twice as bright, the largest loudness step between neighbours (anywhere, and within 1.5 octaves of its own place), and where the preset's own cutoff sits on the knob.
// Arguments: lane lanes (to run in parallel), or preset names.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include "engine/Maker.h"
using namespace engine;
static void hear(Instrument& ins, int kind, double& loud, double& bright) {
    Synth& s = ins.synth; s.setSampleRate(48000); s.setTempo(124); const bool seq = s.get(SeqOn) > .5f, one = kind == KBass || kind == KLead || kind == KFx;
    const size_t n = 48000 / 256 * 256 * (seq ? 2 : 1); std::vector<float> L(n), R(n); VoiceInput v; v.velocity = .78f; int ids[3], k = 0;
    for (int st : {0, 3, 7}) { if (st && one) break; v.pitchCents = 100.f * ((kind == KBass ? 36 : 60) + st); v.gainL = v.gainR = one ? .7f : .45f; ids[k++] = s.noteOn(v); }
    for (size_t p = 0; p < n; p += 256) s.render(&L[p], &R[p], 256);
    double e = 0, d = 0, x0 = 0; for (size_t i = n / 8; i < n; ++i) { const double m = .5 * (L[i] + R[i]); e += m * m; d += (m - x0) * (m - x0); x0 = m; }
    loud = 10 * std::log10(e / (n * 7 / 8) + 1e-12); bright = e > 0 ? 48000 / 6.2832 * 2 * std::asin(std::min(1., .5 * std::sqrt(d / e))) : 0;
}
int main(int argc, char** argv) {
    const bool lanes = argc == 3 && std::isdigit((unsigned char)argv[1][0]); const int lane = lanes ? atoi(argv[1]) : 0, of = lanes ? atoi(argv[2]) : 1;
    for (int i = 1; i < kNumPresets; ++i) {
        if (i % of != lane) continue; bool want = lanes || argc < 2; for (int a = 1; a < argc && !lanes; ++a) want |= !std::strcmp(argv[a], kPresets[i].name); if (!want) continue;
        auto ins = std::make_unique<Instrument>(); ins->loadPreset(i); ins->synth.setMulticore(false); const float own = ins->synth.get(Cutoff); const int kind = kPresets[i].category;
        double l0, b0; hear(*ins, kind, l0, b0); double down = 0, up = 0, jump = 0, near = 0, lp = l0, bp = b0; bool downDone = false, upDone = false;
        for (int s = 1; s <= 8; ++s) { // down
            auto t = std::make_unique<Instrument>(); t->loadPreset(i); t->synth.setMulticore(false); const float k = own - .05f * s; if (k < 0) { if (!downDone) down = own; break; } t->synth.set(Cutoff, k);
            double l, b; hear(*t, kind, l, b); jump = std::max(jump, std::fabs(l - lp)); if (s <= 3) near = std::max(near, std::fabs(l - lp)); lp = l; if (!downDone && l < l0 - 12) { down = .05 * s; downDone = true; break; } }
        if (!downDone && down == 0) down = .4;
        lp = l0;
        for (int s = 1; s <= 8; ++s) { // up
            auto t = std::make_unique<Instrument>(); t->loadPreset(i); t->synth.setMulticore(false); const float k = own + .05f * s; if (k > 1) { if (!upDone) up = 1 - own; upDone = true; break; } t->synth.set(Cutoff, k);
            double l, b; hear(*t, kind, l, b); jump = std::max(jump, std::fabs(l - lp)); if (s <= 3) near = std::max(near, std::fabs(l - lp)); lp = l; if (b > 2 * b0) { up = .05 * s; upDone = true; break; } }
        if (!upDone) up = .4;
        printf("%-24s|%d|%.2f|%.2f|%.1f|%.2f|%.0f|%.1f\n", kPresets[i].name, kind, down, up, jump, own, toReal(Cutoff, own), near); fflush(stdout);
    }
}
