// The acoustic guitar's body (1.12, dev/GUITAR.md). Per voice, the body as a filter on the string's partials (the air in the box
// near 100 Hz, the top near 200 Hz, the wood's resonances up to 3.5 kHz, a low cut where the box stops radiating, the top radiating
// the higher partials better) and the knock of the pick on the top. Once per synth, after the voices, the chamber itself
// (`GuitarChamber`): the air inside the box as a small dense reverb of eight short paths, as long as the box is wide and deep,
// ringing a fifth of a second in a big steel body, a tenth in a ukulele, duller in the nylon and the jazz box, bright and short in
// the banjo's pot; Body sets how much of it is heard. Not a generic reverb: a solid-body electric gets none.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "GuitarString.h"

namespace engine {

struct GuitarBody {
    // What the body does to a partial at f Hz; `amount` is the Body knob doubled (1 = the measured body, 0 = flat, 2 = twice the lifts and dips in dB).
    static float shape(const GuitarKind::Kind& K, float f, float amount) {
        float g = 1;
        for (const auto& b : K.body) { if (b[0] <= 0) break; const float r = f / b[0] - b[0] / f; g *= std::exp2(amount * b[2] / 6.02f / (1 + b[1] * b[1] * r * r)); }
        const float h = (f / K.hpHz) * (f / K.hpHz), rd = (f / K.radHz) * (f / K.radHz);
        return g * h / (1 + h) * std::pow(rd / (1 + rd), .18f); // the box radiates little below hpHz, and the top gives the higher partials out better
    }
    // The pick or the finger meets the string and the top takes the blow: the body's resonances ring briefly, louder when the strings give little (muted, dead).
    static void knock(Modes& md, const GuitarKind::Kind& K, float hz, float thump, Rng& rng) {
        for (const auto& b : K.body) { if (b[0] <= 0 || b[2] <= 0) continue; md.add(b[0] / hz, thump * b[2] * (rng.bi() < 0 ? -1 : 1), 3.14159265f * b[0] / b[1] * 1.5f, 3.14159265f * b[0] / b[1] * 1.5f); }
    }
};

// The box, run once per synth (Synth::block), as the piano has its case. It costs nothing without an acoustic guitar.
struct GuitarChamber {
    static constexpr int kLines = 8, kLen = 512; std::vector<float> line = std::vector<float>(kLines * kLen, 0.f); int pos = 0; float lp[kLines] = {}, mid[2] = {}; bool busy = false; int was = -1;
    void process(float* L, float* R, int n, int model, float body, double sr) {
        const bool on = familyOf(model) == FamGuitar && (GuitarKind::kind(model).electric == 0 || GuitarKind::kind(model).electric == 3);
        if (!on) { if (busy) { std::fill(line.begin(), line.end(), 0.f); std::fill(lp, lp + kLines, 0.f); mid[0] = mid[1] = 0; busy = false; } return; }
        if (model != was) { std::fill(line.begin(), line.end(), 0.f); was = model; }
        const int k = GuitarKind::kindOf(model); // size (of a dreadnought), ring in s, where it dulls, how full below 400 Hz, and how much at Body 1
        static const float size[GuitarKind::kKinds] = {1.f, 1.05f, .8f, 1.05f, 1, 1, 1.1f, .5f, .55f, .6f}, rt[GuitarKind::kKinds] = {.25f, .22f, .17f, .22f, 0, 0, .2f, .09f, .1f, .07f},
            damp[GuitarKind::kKinds] = {3000, 3500, 4000, 3500, 1, 1, 2500, 5000, 6000, 7000}, full[GuitarKind::kKinds] = {.3f, .35f, .2f, .35f, 0, 0, .3f, .1f, .1f, 0}, most[GuitarKind::kKinds] = {.5f, .55f, .45f, .55f, 0, 0, .3f, .4f, .4f, .4f};
        static const float ms[kLines] = {1.13f, 1.61f, 2.27f, 2.93f, 3.47f, 4.19f, 4.73f, 5.39f}; int d[kLines]; float g[kLines];
        for (int j = 0; j < kLines; ++j) { d[j] = std::clamp((int)(ms[j] * size[k] * .001 * sr), 4, kLen - 1); g[j] = std::pow(10.f, -3 * d[j] / (float)sr / rt[k]); }
        const float a = 1 - std::exp(-6.2832f * damp[k] / (float)sr), wet = (GuitarKind::kind(model).electric ? .5f : .3f + 1.4f * body) * most[k], bm = 1 - std::exp(-6.2832f * 400 / (float)sr), box = full[k];
        for (int i = 0; i < n; ++i) {
            float y[kLines], h = 0; for (int j = 0; j < kLines; ++j) { const float v = line[j * kLen + ((pos - d[j]) & (kLen - 1))]; lp[j] += (v - lp[j]) * a; y[j] = lp[j] * g[j]; h += y[j]; }
            h *= .25f; const float in = .5f * (L[i] + R[i]); // Householder feedback: every path hears every other, which keeps the energy and spreads it
            for (int j = 0; j < kLines; ++j) line[j * kLen + pos] = y[j] - h + (j & 1 ? -in : in);
            float oL = .35f * (y[0] - y[3] + y[4] - y[7]), oR = .35f * (y[1] - y[2] + y[5] - y[6]);
            mid[0] += (oL - mid[0]) * bm; mid[1] += (oR - mid[1]) * bm; oL += box * mid[0]; oR += box * mid[1]; // the box: fuller below 400 Hz
            L[i] += wet * oL; R[i] += wet * oR; pos = (pos + 1) & (kLen - 1);
        }
        busy = true;
    }
};

} // namespace engine
