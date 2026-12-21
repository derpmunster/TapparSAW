// The acoustic guitar's body (1.12, dev/GUITAR.md). Stage 1: the body as a filter on the string's partials (the air in the box
// near 100 Hz, the top near 200 Hz, the wood's resonances up to 3.5 kHz, a low cut where the box stops radiating, the top radiating
// the higher partials better) and the knock of the pick on the top. Stage 2 adds the chamber itself, run once per synth after the
// voices: the Helmholtz air resonance, the top plate's modes, the box's short dense reverb, and the open strings ringing along.
#pragma once
#include <algorithm>
#include <cmath>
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

} // namespace engine
