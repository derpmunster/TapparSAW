// Three-band compressor. Loud parts come down and, if wanted, quiet parts come up.
// The bands always add back up to the input exactly in level, so doing nothing sounds like nothing.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include "Params.h"
#include "Simd.h"

namespace engine {

constexpr int kStepMax = 16; // longest call

// Ready-made settings, in the order of the parameters from CPush on. Output is matched to the factory presets' loudness.
struct CompStyle { const char* name; float v[24]; };
inline const CompStyle kCompStyles[] = { // push, mix, low split, high split, knee, output, then threshold, ratio, attack, release, upward, gain per band
    {"Glue",        {0, 1, 120, 2500, 12, 3.5f,   -15, 2, 30, 200, 0, 0,   -16, 2, 30, 180, 0, 0,   -20, 2, 15, 120, 0, 0}},
    {"Punch",       {0, 1, 140, 2500, 6, 7.5f,   -20, 4, 40, 120, 0, 0,   -20, 4, 30, 90, 0, 0,   -26, 4, 15, 60, 0, 0}},
    {"Wall",        {0, 1, 120, 2500, 6, 10.5f,   -20, 10, 10, 120, .7f, 0,   -22, 10, 5, 90, .7f, 0,   -28, 10, 2, 60, .7f, 2}},
    {"Tight bass",  {0, 1, 160, 2500, 6, 5.0f,   -22, 8, 4, 90, 0, 0,   -18, 2, 15, 120, 0, 0,   -24, 1.5f, 5, 80, 0, 0}},
    {"Smooth highs",{0, 1, 120, 3500, 18, 2.5f,   -12, 1.5f, 20, 200, 0, 0,   -14, 1.5f, 15, 150, 0, 0,   -30, 5, 1, 100, 0, 0}},
    {"Air",         {0, 1, 120, 4000, 12, 4.5f,   -16, 1.5f, 20, 200, 0, 0,   -18, 2, 15, 150, .15f, 0,   -30, 2, 3, 90, .7f, 2}},
};

class Compressor {
public:
    static constexpr int kSettings = C2Thr - C1Thr; // per band: threshold, ratio, attack, release, upward, gain

    // Gain change in dB for a level in dB. The window draws its curves with this too.
    static float change(float level, float thr, float ratio, float knee, float up) {
        const float over = level - thr; auto bend = [&](float x) { return knee > 0 && std::fabs(x) < knee / 2 ? (x + knee / 2) * (x + knee / 2) / (2 * knee) : std::max(0.f, x); }; // rounded corner
        const float lift = up > 0 ? std::min(24.f, bend(-over) * .8f * up) * std::clamp((level + 84) / 24, 0.f, 1.f) : 0; // leaves near-silence alone, so tails still end
        return lift - bend(over) * (1 - 1 / ratio);
    }

    std::atomic<int> solo{-1};                       // a band to hear by itself; not saved
    std::atomic<float> level[3] = {-90.f, -90.f, -90.f}, moved[3] = {0.f, 0.f, 0.f}; // for the meters

    void prepare(double rate) { sr = (float)rate; low = high = 0; reset(); }
    void reset() { for (auto& f : f4) f = {}; for (auto& b : band) b = {}; in = 0; }
    void wake(bool on) { if (on != (in > 0)) reset(); in = on ? 1.f : 0.f; anew = true; } // after silence it is in the circuit at once

    void process(float* L, float* R, int n, const float* v, bool on, float mix) {
        if (!on && in <= 0) { if (running) { running = false; reset(); for (auto& x : level) x = -90; for (auto& x : moved) x = 0; } return; }
        running = true; const float step = 1 / (.01f * sr); // fades in and out of the circuit, because the crossovers turn the phase
        if (v[CLow] != low || v[CHigh] != high) { low = v[CLow]; high = v[CHigh]; tune(one, low); tune(two, std::max(high, low * 1.5f)); }
        const float push = std::pow(10.f, v[CPush] / 20), out = std::pow(10.f, v[COut] / 20); const int alone = solo;
        alignas(16) float a[kStepMax][4], b[kStepMax][4]; float peak[3] = {}; // a: low and mid, b: high; each left, right
        for (int i = 0; i < n; ++i) {
            const F4 x = pairs(L[i], R[i], L[i], R[i]);
            const Out s1 = f4[0].tick(one, x), s2 = f4[1].tick(one, mixLanes(s1.low, s1.high)); // 24 dB per octave from two 12 dB stages
            const F4 split = mixLanes(s2.low, s2.high);                                       // low | rest
            const Out t1 = f4[2].tick(two, split); const F4 lowBand = split - F4(2 * two.k) * t1.band; // the low band gets the same phase turn as the upper crossover
            const Out t2 = f4[3].tick(two, mixHigh(t1.low, t1.high));                          // mid | high
            alignas(16) float l[4], m[4], h[4]; lowBand.store(l); t2.low.store(m); t2.high.store(h);
            a[i][0] = l[0]; a[i][1] = l[1]; a[i][2] = m[0]; a[i][3] = m[1]; b[i][0] = h[2]; b[i][1] = h[3];
            peak[0] = std::max({peak[0], std::fabs(l[0]), std::fabs(l[1])}); peak[1] = std::max({peak[1], std::fabs(m[0]), std::fabs(m[1])}); peak[2] = std::max({peak[2], std::fabs(h[2]), std::fabs(h[3])});
        }
        float from[3], to[3]; static const float hold[3] = {15, 3, 1}, fall[3] = {30, 12, 6}; // ms; half a cycle of the lowest notes, so the level does not follow single cycles
        for (int k = 0; k < 3; ++k) {
            const float* q = v + C1Thr + k * kSettings; Band& c = band[k]; const float p = peak[k] * push;
            if (p >= c.env) { c.env = p; c.wait = hold[k] * .001f * sr; } else if (c.wait > 0) c.wait -= n; else c.env = std::max(p, c.env * std::exp(-n * 1000.f / (fall[k] * sr)));
            const float db = 20 * std::log10(std::max(c.env, 1e-6f)), want = change(db, q[0], q[1], v[CKnee], q[4]);
            c.db += (want - c.db) * (1 - std::exp(-n * 1000.f / ((want < c.db ? q[2] : q[3]) * sr)));
            from[k] = c.gain; const float wet = std::pow(10.f, (c.db + q[5]) / 20) * push * out;
            to[k] = c.gain = (1 + mix * (wet - 1)) * (alone < 0 || alone == k ? 1.f : 0.f); if (in <= 0 || anew) from[k] = to[k];
            level[k].store(db, std::memory_order_relaxed); moved[k].store(c.db, std::memory_order_relaxed);
        }
        anew = false;
        for (int i = 0; i < n; ++i) {
            const float t = (i + 1.f) / n, g0 = from[0] + (to[0] - from[0]) * t, g1 = from[1] + (to[1] - from[1]) * t, g2 = from[2] + (to[2] - from[2]) * t;
            in = std::clamp(in + (on ? step : -step), 0.f, 1.f);
            L[i] += (a[i][0] * g0 + a[i][2] * g1 + b[i][0] * g2 - L[i]) * in; R[i] += (a[i][1] * g0 + a[i][3] * g1 + b[i][1] * g2 - R[i]) * in;
        }
    }

private:
    struct Coef { float k = 1.41421356f, a1 = 0, a2 = 0, a3 = 0; };
    struct Out { F4 low, band, high; };
    struct Svf { F4 p{0.f}, q{0.f}; Out tick(const Coef& c, F4 x) { const F4 v3 = x - q, v1 = F4(c.a1) * p + F4(c.a2) * v3, v2 = q + F4(c.a2) * p + F4(c.a3) * v3; p = F4(2.f) * v1 - p; q = F4(2.f) * v2 - q; return {v2, v1, x - F4(c.k) * v1 - v2}; } };
    struct Band { float wait = 0, env = 0, db = 0, gain = 1; };
    void tune(Coef& c, float hz) { const float g = std::tan(3.14159265f * std::min(hz / sr, .45f)); c.a1 = 1 / (1 + g * (g + c.k)); c.a2 = g * c.a1; c.a3 = g * c.a2; }
    static F4 pairs(float a, float b, float c, float d) { const float t[4] = {a, b, c, d}; return F4::load(t); }
    static F4 mixLanes(F4 a, F4 b) { float x[4], y[4]; a.store(x); b.store(y); return pairs(x[0], x[1], y[2], y[3]); } // first half of a, second half of b
    static F4 mixHigh(F4 a, F4 b) { float x[4], y[4]; a.store(x); b.store(y); return pairs(x[2], x[3], y[2], y[3]); }
    Svf f4[4]; Coef one, two; Band band[3]; float sr = 44100, low = 0, high = 0, in = 0; bool running = false, anew = false;
};

} // namespace engine
