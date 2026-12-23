// The electric bass (1.16, dev/LEDGER-116.md). Until 1.15 a bass was a guitar an octave down: six strings, forty partials (which end
// at 1.6 kHz on a low E) and a tone drawn against frequency, so the lower the note, the thinner and duller it was. A real bass is
// geometry first: where the hand plucks and where the pickup listens are two fixed places over the string, and they decide how strong
// every partial is; a fret only moves the partials along that one curve. The curve, the stiffness and the fades here are fitted to
// 192 single notes of three basses played with fingers, a pick and the palm (recordings for measuring only, nothing of them ships).
#pragma once
#include <algorithm>
#include <cmath>
#include "GuitarString.h"

namespace engine {

struct BassString {
    static constexpr int kParts = 88;
    // What plucks: Pick from a thumb over the end of the neck (0) through two fingers (.35) to a pick (.8 and up). `place` and `edge` are this stroke's own.
    struct Hand {
        float q, p, flesh, round, steep, low, tilt, pads; // where it plucks and where the pickup sits, of the open string's length from the bridge; what is left at the pluck's nodes; how far up and how steeply the partials fall; how much the lowest holds back; how much rounder (above 0) or sharper this stroke is than the last; 1 for fingers, 0 for a pick
        static Hand of(float pick, float pickup, float v, float palm, float place, float edge, float tilt, int s) { // s: the string, E A D G and the low B (4); the thick ones growl higher up their partials
            const float thumb = std::clamp((.35f - pick) / .35f, 0.f, 1.f), hard = std::clamp((pick - .35f) / .45f, 0.f, 1.4f); Hand h;
            h.q = .142f * std::exp2(.5f * thumb) * place; h.p = .097f * std::exp2(pickup < .5f ? 1.9f * (.5f - pickup) : -1.2f * (pickup - .5f)); h.flesh = .3f - .18f * std::min(hard, 1.f);
            h.round = 1.88f * std::exp2(-.6f * thumb + 1.93f * hard + 1.1f * (v - .7f) + edge + (s == 4 ? .55f : s == 0 ? .42f : 0.f)); h.steep = .78f + .15f * thumb - .5f * std::min(hard, 1.f); h.low = 3.54f - .9f * std::min(hard, 1.f) - 1.5f * thumb; h.tilt = tilt; h.pads = std::clamp((.6f - pick) / .25f, 0.f, 1.f); return h;
        }
        float at(float u) const { // u: the partial, counted on the open string
            const float a = std::sin(3.14159265f * u * q), b = std::sin(3.14159265f * u * p), x = u / round;
            return (a + (a < 0 ? -flesh : flesh)) * std::copysign(std::sqrt(b * b + .163f), b) / u * std::pow(1 + x * x, -steep) * std::pow(1 + u * u / 9, -tilt) * u * u / (u * u + low);
        }
    };
    // The string's own fade for a partial at f Hz, in dB a second: a few for the lowest, some 15 at 500 Hz, and from there on the windings' friction takes over, with the cube of the frequency:
    // little of it on new roundwounds (age 1), more on played-in strings (0), most on old flatwounds (-1).
    static float fade(float f, bool open, float age) { const float x = f / 500; return 3 + (open ? 9.f : 11.f) * std::pow(x, .9f) + 3.f * std::exp2(-3.f * age) * x * x * x; }
    // The palm on the bridge: `grip` dB a second at 500 Hz, little on the lowest partial, which is a muted bass's thump. (Recorded: 6 at 65 Hz, 40 at 180, 65 at 350, 100 at 500.)
    static float palmFade(float f, float grip, float palm) { return grip * (.02f + .33f * std::max(0.f, palm - .667f) + std::pow(f / 500, 1.24f)); } // a firm palm (Mute over .6) shortens the thump too
    // Plucks the string at `fret`: every partial with the level the geometry gives it and a fade of its own, the same each time this fret is played (`rng` is the fret's).
    static void pluck(Modes& md, const GuitarKind::Kind& K, float hz, int s, float fret, float ny, float x0, const Hand& h, float tone, float palm, float grip, float lift, Rng& rng) {
        const float span = std::exp2(fret / 12), B = K.stiff[s] * std::exp2(fret / 6), age = 2 * tone - 1, soft = 800 * std::exp2(2 * (.667f - palm)), flesh = std::min(1.f, palm / .3f) * h.pads; // soft: from where the flesh of a palm and of the fingers takes the highs before they start; a pick bites through it
        float r[kParts], a[kParts], d[kParts], sum = 0; int n = 0; const bool open = fret < .5f;
        auto dice = [&] { return std::clamp(.9f * (rng.bi() + rng.bi() + rng.bi()), -2.f, 2.f); };
        for (int i = 1; i <= kParts; ++i, ++n) {
            r[n] = i * std::sqrt((1 + B * i * i) / (1 + B)); const float f = hz * r[n]; if (f > ny || f > 7000) break; const float w = f / 700, m = f / soft;
            a[n] = h.at(i * span) * std::exp2((i < 4 ? .08f : .3f) * dice()) * std::pow(1 + w * w, age < 0 ? .6f * age - .25f : .45f * age - .25f); if (flesh > 0) a[n] *= std::pow(1 + m * m * m * m, -.6f * flesh); 
            d[n] = (fade(f, open, age) * std::exp2((i < 3 ? .3f : .7f) * dice()) + palmFade(f, grip, palm)) / 8.686f; const float t = .9f * d[n]; sum += a[n] * a[n] * (1 - std::exp(-t)) / t; // as loud as the next note over its first half second (450 ms), not just at the start: a muted string's highs are gone at once
        }
        const float g = x0 / std::sqrt(std::max(sum, 1e-12f)), least = std::sqrt(sum) * 6e-4f;
        for (int i = 0; i < n; ++i) {
            const float beat = (.12f + .4f * std::fabs(rng.bi())) * (1 + .15f * i) / hz, up = rng.bi(); if (std::fabs(a[i]) < least) continue;
            const float f = hz * r[i], held = d[i], gone = held + 70 * std::pow(std::max(f, 60.f) / 250, .3f) * lift;
            const float aft = i < 12 && grip < 60 ? .13f : 0; // the string's second plane, a little weaker and slower, makes a held note swell
            md.add(r[i], g * a[i] * (1 - aft), held, gone); if (aft > 0) md.add(r[i] + (up < 0 ? -beat : beat), g * a[i] * aft, held * .5f, held * .5f + 10 * std::pow(std::max(f, 60.f) / 100, .35f) * std::exp2(.4f * up), 0, rng.bi()); // and a little of it is left under the finger that stops the string: 20 dB down and gone in half a second. Without it every note ended in dead silence
        }
    }
};

// The bass's own amp, one for the synth, after the effects' distortion: a light compressor, which evens a line out as every bass on a record is, and Low, a shelf under 100 Hz from
// natural (0) to heavy (1, 10 dB). The speaker itself is Effects::cabinet's. A distortion works on what lies over 130 Hz: under it the clean string goes past, as in every pedal made for a bass, or
// a fuzz eats the bottom it should stand on.
struct BassRig {
    float under[2][4][2] = {}, uw = 0; double usr = 0; // the crossing between the clean bottom and the distortion
    float env = 0, z[2][2] = {}, b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, low = -1; double sr = 0;
    void reset() { env = 0; for (auto& c : z) c[0] = c[1] = 0; for (auto& c : under) for (auto& q : c) q[0] = q[1] = 0; low = -1; }
    // `x` was distorted into `y`: under 130 Hz y becomes x times g. Twelve plus twelve dB an octave on either side (Linkwitz and Riley's crossing), so the two halves stay in step where they meet and no note falls into a hole there.
    void bottom(const float* x, float* y, int n, int c, float g, double rate) {
        if (rate != usr) { usr = rate; uw = std::tan(3.14159265f * 130 / (float)rate); }
        const float w = uw, k = 1 / (1 + 1.41421356f * w + w * w), l = w * w * k, h = k, a1 = 2 * (w * w - 1) * k, a2 = (1 - 1.41421356f * w + w * w) * k;
        auto step = [&](float in, float b, float mid, float* z) { const float o = b * in + z[0]; z[0] = mid * b * in - a1 * o + z[1]; z[1] = b * in - a2 * o; return o; };
        auto& u = under[c]; for (int i = 0; i < n; ++i) y[i] = step(step(g * x[i], l, 2, u[0]), l, 2, u[1]) + step(step(y[i], h, -2, u[2]), h, -2, u[3]);
    }
    void process(float* L, float* R, int n, float knob, double rate) {
        if (knob != low || rate != sr) { low = knob; sr = rate; const float A = std::pow(10.f, 10 * knob / 40), w = 6.2831853f * 95 / (float)sr, c = std::cos(w), al = std::sin(w) * .7071f, q = 2 * std::sqrt(A) * al, a0 = (A + 1) + (A - 1) * c + q; // a low shelf
            b0 = A * ((A + 1) - (A - 1) * c + q) / a0; b1 = 2 * A * ((A - 1) - (A + 1) * c) / a0; b2 = A * ((A + 1) - (A - 1) * c - q) / a0; a1 = -2 * ((A - 1) + (A + 1) * c) / a0; a2 = ((A + 1) + (A - 1) * c - q) / a0; }
        const float up = 1 - std::exp(-1 / (.006f * (float)sr)), down = 1 - std::exp(-1 / (.11f * (float)sr));
        for (int i = 0; i < n; ++i) {
            const float x = std::max(std::fabs(L[i]), std::fabs(R[i])); env += (x - env) * (x > env ? up : down); const float o = env / .16f, g = 1.25f * std::pow(1 + o * o, -.2f); // 1.7 to 1 above -16 dB, with a wide knee
            for (int c = 0; c < 2; ++c) { float& s = c ? R[i] : L[i]; const float in = s * g, y = b0 * in + z[c][0]; z[c][0] = b1 * in - a1 * y + z[c][1]; z[c][1] = b2 * in - a2 * y; s = y; }
        }
    }
};

} // namespace engine
