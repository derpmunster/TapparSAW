// The FM bass and the FM bell (1.24): sines whose phase other sines push, as the digital synths of the 80s made them, but with six plain knobs instead of operators, ratios and envelopes.
// Color walks through tuned recipes and blends neighbors. What many players' sounds have in common (dev/bench/learnfm124.py) sets the rest: a hard note begins about twice as bright as a soft
// one, the highs fade three to four times as fast as the fundamental, and half of all bells keep whole or half multiples of the note.
//   Bass: one carrier on the note, pushed by two modulators (neighbors in the recipes, whose ratio decides which harmonics there are: 2 gives only odd ones, the hollow tone) and by a third,
//         eight times the note and gone in a moment, the knock. A plain sine under it keeps the note's weight when the tone gets bright. Dirt bends the modulators' own waves towards a saw.
//   Bell: two recipes at a time of two pairs each; the first pair twice, a little apart in tune and to both sides (Shimmer), and a tick for the strike.
// A modulator only gets as deep as fits under half the sample rate (deepest()), so high notes lose brightness and never fold back.
#pragma once
#include "Models.h"

namespace engine {

struct FmTone {
    static constexpr float kTurn = .159155f; // radians to cycles
    // How deep a modulator at m times the note may push a carrier at c times it: the first sideband past half the sample rate stays under -60 dB. A sideband k away is about (depth / 2)^k / k!.
    static float deepest(float hz, double sr, float c, float m) { const float x = (.49f * (float)sr / hz - c) / m; return x < .5f ? 0.f : 2 * std::exp(std::min((std::lgamma(x + 1) - 6.9f) / x, 4.f)); }
    struct Pair { // a carrier and its modulator
        float c = 1, m = 1, depth = 0, depthFall = 0, level = 0, fall = 0, side = 0, most = 0, deep = 1, less = 1; double pc = 0, pm = 0; // falls in nepers a second; the deepest it may go at this pitch, and what one step leaves of depth and level
    };
    struct Recipe { float m1, depth1, c2, m2, depth2, level2, fall2; };
    static const Recipe& recipe(int i) { // the bells: the first pair's modulator; the second pair, its level and how many times faster it fades
        static const Recipe r[4] = {{4, .55f, 4, 9, .35f, .3f, 5}, {14, .5f, 1, 7, .45f, .5f, 3}, {3.5f, 1.35f, 2, 7, .9f, .4f, 1.6f}, {1.414f, 1.5f, 2.756f, 3.9f, 1.3f, .42f, 1.4f}}; return r[i]; // music box, glass, tubes, metal
    }
    static constexpr float kBassRatio[4] = {1, 2, 3, 3.5f}, kBassDepth[4] = {1.25f, 1.9f, 1.45f, 1.7f}; // round, hollow, reedy, metal
    Pair p[7]; int pairs = 0; bool bass = false, rings = false; double ph[6] = {}; float env = 0, now = 0, soft = 1, amp = 0, ampFree = 0, body = 0, bodyFall = 0, first = 0, knock = 0, blip = 0, blipFall = 0, tick = 0, tickMost = 0, most[5] = {}, was[5] = {}, atHz = 0; bool fresh = true; int atLen = 0; double tp[2] = {};

    void strike(int model, const ModelIn& in, bool again) {
        bass = model == MFmBass; const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k, x = 3 * std::clamp(k[1], 0.f, 1.f), rel = .04f * std::exp2(k[5] * 4.6f) * std::exp2((60 - note) / 40); // Release: 40 ms to 1 s
        if (!again || !rings) { std::memset(ph, 0, sizeof ph); tp[0] = tp[1] = 0; for (Pair& q : p) q.pc = q.pm = 0; now = blip = 0; fresh = true; }
        atHz = 0; atLen = 0; env = std::pow(.1f + .9f * v, 1.25f); rings = true; const int i = std::min(2, (int)x); const float u = x - i, hard = .22f + 1.03f * v, up = std::exp2((48 - note) / 36);
        if (bass) {
            const float t60 = byKey(note, 6, 26) * around(k[4], 4); amp = 6.9f / t60; ampFree = std::max(amp, 6.9f / rel); body = hard * std::min(1.f, up); bodyFall = amp * 1.3f; first = 1; soft = .0012f; pairs = 0;
            knock = k[2] * (.4f + 2.6f * v * v); const float dip = .55f * k[2] * k[2] * (.3f + .7f * v); ph[0] += dip - blip; blip = dip; blipFall = 6.9f / .05f; // the note begins a little sharp and drops, without a jump in the wave
        } else {
            const float t60 = byKey(note, 11, 22) * around(k[4], 4); amp = 6.9f / t60; ampFree = std::max(amp, 6.9f / rel); soft = .0006f + .009f * (1 - k[2]) * (1 - k[2]); pairs = 6; const float apart = 5.5f * k[3], wide = std::min(1.f, 1.6f * k[3]);
            for (int j = 0; j < 2; ++j) { const Recipe& r = recipe(i + j); const float w = j ? u : 1 - u;
                for (int s = 0; s < 2; ++s) { Pair& q = p[3 * j + s]; q.c = std::exp2((s ? -apart : apart) / 1200); q.m = r.m1 * q.c; q.depth = r.depth1 * hard; q.depthFall = amp * 1.7f; q.level = .5f * w; q.fall = amp; q.side = s ? -wide : wide; }
                Pair& q = p[3 * j + 2]; q.c = r.c2; q.m = r.m2; q.depth = r.depth2 * hard; q.depthFall = amp * 2.5f; q.level = r.level2 * w * (.45f + .55f * v) * (.5f + k[0]); q.fall = amp * r.fall2; q.side = 0; }
            tick = .5f * k[2] * k[2] * v * v;
        }
    }
    static F4 ramp(double from, double by, int i) { const float a = (float)(from + i * by); return F4(a - std::floor(a)) + F4((float)by) * F4::of(0, 1, 2, 3); }
    static F4 bent(F4 t, float b) { F4 y = sinCycles(t); if (b > 0) { const F4 f(b); y = sinCycles(t + f * y); y = sinCycles(t + f * y); } return y; } // a sine that pushes itself: two rounds stand for the loop of the real thing, and it can't break into noise
    void step(double& at, double by, int len) { at += len * by; at -= std::floor(at); }
    void render(float* mid, float* sd, int len, const ModelIn& in, float gain) {
        const float per = (float)(1 / in.sr), dt = len * per, one = 1.f / len, *k = in.k; const double f = in.hz * (double)per; alignas(16) float x[16] = {}, y[16] = {};
        const float to = env * std::exp(-dt * (in.up ? ampFree : amp));
        if (std::fabs(in.hz - atHz) > .002f * atHz) { atHz = in.hz; // worked out again only when the pitch has moved
            if (bass) { for (int i = 0; i < 4; ++i) most[i] = deepest(in.hz, in.sr, 1, kBassRatio[i]); most[4] = .8f * deepest(in.hz, in.sr, 2, 8); }
            else { for (int q = 0; q < pairs; ++q) p[q].most = deepest(in.hz, in.sr, p[q].c, p[q].m); tickMost = std::min(1.6f, deepest(in.hz, in.sr, 8.7f, 5.3f)); } }
        if (len != atLen) { atLen = len; if (!bass) for (int q = 0; q < pairs; ++q) { p[q].deep = std::exp(-dt * p[q].depthFall); p[q].less = std::exp(-dt * (p[q].fall - amp)); } }
        if (bass) {
            const float c = 3 * std::clamp(k[1], 0.f, 1.f), dirt = k[3], slow = std::exp(-dt * bodyFall), quick = std::exp(-dt / .12f), gone = std::exp(-dt / .014f), sink = std::exp(-dt * blipFall);
            // How deep each may go: they share the room under half the sample rate, and a bent wave takes more of it. Bright for a tenth of a second, then about 60 % of that.
            const float room = 1 - .45f * dirt, over = in.hz * per * 60, bend = kTurn * .95f * dirt / (1 + over * over), open = std::exp2(2.3f * (k[0] - .5f)) * 1.75f; body *= slow; first *= quick; knock *= gone; const float want = open * body * (.6f + .4f * first);
            float to5[5]; for (int i = 0; i < 4; ++i) to5[i] = std::min(std::max(0.f, 1 - std::fabs(c - i)) * kBassDepth[i] * want, most[i] * room) * kTurn; to5[4] = std::min(knock, most[4]) * kTurn; if (fresh) { fresh = false; for (int i = 0; i < 5; ++i) was[i] = to5[i]; }
            for (int j = 0; j < len; j += 4) { const F4 g = (F4((float)j) + F4::of(0, 1, 2, 3)) * F4(one), base = ramp(ph[0], f, j) - F4(blip) * (F4(1.f) + g * F4(sink - 1)); F4 push(0.f); auto deep = [&](int i) { return F4(was[i]) + g * F4(to5[i] - was[i]); };
                if (was[4] + to5[4] > 0) push = push + deep(4) * sinCycles(ramp(ph[5], 8 * f, j)); for (int i = 0; i < 4; ++i) if (was[i] + to5[i] > 0) push = push + deep(i) * bent(ramp(ph[1 + i], kBassRatio[i] * f, j), bend);
                (F4(.72f) * sinCycles(base + push) + F4(.4f) * sinCycles(base)).store(x + j); }
            step(ph[0], f, len); for (int i = 0; i < 4; ++i) { step(ph[1 + i], kBassRatio[i] * f, len); was[i] = to5[i]; } was[4] = to5[4]; step(ph[5], 8 * f, len); blip *= sink;
        } else { const float open = std::exp2(3.4f * (k[0] - .5f)) * 1.3f; // Bright, as it stands now
            for (int q = 0; q < pairs; ++q) { Pair& a = p[q]; if (a.level < 1e-5f) { step(a.pc, a.c * f, len); step(a.pm, a.m * f, len); continue; }
                const float d0 = std::min(a.depth * open, a.most), d1 = d0 * a.deep, l1 = a.level * a.less; const F4 high(a.c * f < .45 ? 1.f : 0.f);
                for (int j = 0; j < len; j += 4) { const F4 g = (F4((float)j) + F4::of(0, 1, 2, 3)) * F4(one), z = high * (F4(a.level) + g * F4(l1 - a.level)) * sinCycles(ramp(a.pc, a.c * f, j) + F4(kTurn) * (F4(d0) + g * F4(d1 - d0)) * sinCycles(ramp(a.pm, a.m * f, j)));
                    (F4::load(x + j) + z).store(x + j); (F4::load(y + j) + z * F4(a.side)).store(y + j); }
                a.depth *= a.deep; a.level = l1; step(a.pc, a.c * f, len); step(a.pm, a.m * f, len); }
            for (int j = 0; j < len; j += 4) (F4::load(x + j) + F4(.2f) * sinCycles(ramp(ph[0], f, j))).store(x + j); step(ph[0], f, len); // the note itself stays when the tone gets bright
            if (tick > 1e-4f) { const float t1 = tick * std::exp(-dt / .006f), d = tickMost, high = 8.7f * f < .45 ? 1.f : 0.f; for (int j = 0; j < len; j += 4) { const F4 g = (F4((float)j) + F4::of(0, 1, 2, 3)) * F4(one);
                    (F4::load(x + j) + F4(high) * (F4(tick) + g * F4(t1 - tick)) * sinCycles(ramp(tp[0], 8.7 * f, j) + F4(kTurn * d) * sinCycles(ramp(tp[1], 5.3 * f, j)))).store(x + j); }
                step(tp[0], 8.7 * f, len); step(tp[1], 5.3 * f, len); tick = t1; }
        }
        // The level: struck, falling, let go. A new note on one that still rings takes over within a moment.
        const float rise = 1 - std::exp(-per / soft), slope = (to - env) * one, loud = gain * (bass ? 1.f : .95f); for (int j = 0; j < len; ++j) { now += (env + slope * j - now) * rise; mid[j] += loud * now * x[j]; sd[j] += loud * now * y[j]; }
        env = to; rings = env > 1e-5f || now > 1e-5f;
    }
    bool quiet() const { return !rings; }
};

} // namespace engine
