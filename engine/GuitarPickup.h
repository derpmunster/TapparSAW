// The electric guitar's pickup (1.12, dev/GUITAR.md): the microphone of an electric. It hears the string from where it sits under
// it (a comb: a partial with a node over the pickup is not heard; the place moves with the fret as the sounding length shortens),
// rings at the coil's own resonance and falls off above it (a single coil high and sharp, a humbucker lower and wider), a hollow
// body adds its wood under that, and the tone pot rounds the top off. Hum is left out on purpose.
#pragma once
#include <algorithm>
#include <cmath>
#include "GuitarString.h"

namespace engine {

struct GuitarPickup {
    // Where the pickup sits under the string, as a share of its sounding length: Pickup 0 at the neck, 1 at the bridge; higher frets bring the neck pickup nearer the middle of what still sounds.
    static float place(float pickup, float fret) { return .22f * std::exp2(-2.14f * pickup) * std::exp2(fret / 12); }
    // The coil's response at f Hz: its resonance, its fall above it, and the hollow body's resonances when there is one.
    static float shape(const GuitarKind::Kind& K, float f) {
        const auto& p = K.body[0]; const float r = f / p[0] - p[0] / f; float g = std::exp2(p[2] / 6.02f / (1 + p[1] * p[1] * r * r)) / std::sqrt(1 + std::pow(f / (1.7f * p[0]), 4.f));
        for (int i = 1; i < 6; ++i) { const auto& b = K.body[i]; if (b[0] <= 0) break; const float q = f / b[0] - b[0] / f; g *= std::exp2(b[2] / 6.02f / (1 + b[1] * b[1] * q * q)); }
        const float h = (f / K.hpHz) * (f / K.hpHz), rd = (f / K.radHz) * (f / K.radHz);
        return g * h / (1 + h) * std::pow(rd / (1 + rd), .18f); // a pickup hears the string's speed: the higher partials come out better
    }
    static float comb(int n, float xp) { return std::fabs(std::sin(n * 3.14159265f * xp)) + .08f; } // the pickup hears nothing of a partial with a node over it
    // 1.14: with its sign, so the pulses that pass the pickup keep their shape. A humbucker has a second coil beside the first (`coils` further along, as a share of the sounding length): the top a little softer, the nodes less deep
    static float combSigned(int n, float xp, float coils) { const float w = n * 3.14159265f, c = coils > 0 ? .5f * (std::sin(w * xp) + std::sin(w * (xp + coils))) : std::sin(w * xp); return c + (c < 0 ? -.08f : .08f); }
    static float toneK(float tone, double sr) { return 1 - std::exp(-6.2832f * std::min(800 * std::exp2(3.6f * tone), .45f * (float)sr) / (float)sr); } // the tone pot: a one-pole from 800 Hz (0) to open (1)
};

} // namespace engine
