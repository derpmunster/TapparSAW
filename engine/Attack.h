#pragma once
#include <algorithm>
#include <cmath>
#include "Simd.h"

namespace engine {

// The first moment of a note (1.24): six more kinds for Noise, all made here. Breath and Bottle are blown: hiss through a resonance on the key, with a tone in the bottle. Pluck, Bell, Wood
// and Glass are struck: up to twelve partials that ring and fade, tuned to the key. What a string, a bar and a glass have in common, from many free recordings of each (dev/bench/learnattack124.py):
// a glass has its partials near 1, 2.3, 4.3, 6.6 and 9 times the lowest, as loud as the lowest, each in two that beat; a tuned bar 1, 4 and 10, the upper two gone at once; a blown bottle is
// nearly a sine, 25 cents flat for its first 60 ms, behind a puff of hiss at 1 to 4 kHz.
struct Attack {
    enum { Breath = 3, Bottle, Pluck, Bell, Wood, Glass };
    static constexpr int kModes = 12;
    struct Kind { float ratio[kModes], amp[kModes], ms[kModes], knock, knockMs, knockHz, level; }; // `ms`: until 60 dB are gone, at middle C
    static const Kind& of(int kind) {
        static constexpr Kind k[4] = {
            {{1, 2.001f, 3.004f, 4.01f, 5.02f, 6.04f, 7.06f, 8.09f, 9.13f, 10.2f, 11.2f, 12.3f}, {.55f, .8f, 1, .9f, .62f, .4f, .1f, .3f, .34f, .28f, .2f, .12f}, {900, 820, 700, 600, 500, 420, 350, 300, 260, 220, 190, 160}, .5f, 4, 2500, .42f},
            {{1, 2, 2.003f, 3.01f, 4.02f, 4.03f, 5.43f, 6.05f, 8.2f, 8.22f, 10.9f, 13.4f}, {.3f, .55f, .45f, .5f, .5f, .4f, .3f, .4f, .3f, .22f, .2f, .12f}, {2600, 2400, 2400, 1700, 1300, 1300, 900, 800, 520, 520, 330, 220}, .15f, 1.5f, 6000, .5f},
            {{1, 1.62f, 2.45f, 3.97f, 5.3f, 9.6f, 13.7f}, {1, .3f, .2f, .75f, .2f, .42f, .16f}, {380, 130, 110, 190, 90, 85, 50}, 1.1f, 3, 1400, .75f},
            {{2, 2.012f, 4.62f, 4.65f, 8.55f, 8.61f, 13.1f, 13.2f, 17.9f, 18.05f}, {.55f, .45f, .6f, .5f, .62f, .5f, .5f, .4f, .3f, .22f}, {1500, 1500, 900, 900, 520, 520, 300, 300, 170, 170}, .3f, 1.2f, 7000, .55f}};
        return k[std::clamp(kind - Pluck, 0, 3)]; }
    int rings = 0, blows = 0; // the kinds that are heard: struck, blown
    float cent = 0, let = 1;  // how flat the bottle still is; how much of the stroke the released key leaves
    bool on() const { return rings || blows; }
    void clear() { *this = Attack(); }
    // A stroke. What still sounds goes on, so nothing jumps.
    void strike(int k, float vel, float length, double f, float sr) {
        if (let < 1) { for (int i = 0; i < kModes; ++i) { re[i] *= let; im[i] *= let; } knock *= let; knockAt *= let; shape *= let; want *= let; let = 1; }
        if (k < Pluck) { if (blows != k) { blows = k; if (tone == 0) co = 1; } want = 1; stays = true; cent = -28; return; }
        const Kind& q = of(k); const float bright = .775f + .275f * std::clamp(vel, 0.f, 1.f), key = std::clamp(std::sqrt(261.6f / std::max(20.f, (float)f * sr)), .45f, 1.6f); float b = 1, most = 0; stays = false; rings = k; was = 0;
        for (int i = 0; i < kModes; ++i) { const float r = q.ratio[i]; if (r <= 0 || r * f > .42) { if (fall[i] <= 0) fall[i] = .99f; continue; }
            if (i && r > q.ratio[i - 1] * 1.05f) b *= bright; re[i] += q.level * q.amp[i] * b; const float ms = q.ms[i] * key * length; most = std::max(most, ms); fall[i] = std::exp(-6907.8f / (ms * sr)); }
        knock += q.level * q.knock * (.4f + .7f * vel) * std::sqrt(sr / 48000); knockFall = std::exp(-1000 / (q.knockMs * sr)); knockLp = 1 - std::exp(-6.2832f * std::min(.4f, q.knockHz / sr)); left = (int)(.0012f * most * sr);
    }
    // One control step: the stroke goes into hl and hr, which have their own way past the loudness envelope's attack, and what lasts as long as the note is added to l and r. `f`: the note, in cycles per
    // sample. `hit`: how much of a blown sound is only its start. `dice`: white noise, -1 to 1.
    template <class Dice> void render(float* hl, float* hr, float* l, float* r, int n, double f, float hit, float gain0, float gain, float sr, Dice&& dice) {
        std::fill(hl, hl + n, 0.f); std::fill(hr, hr + n, 0.f); if (rings) ring(hl, hr, n, f, gain0, gain, dice); if (blows) blow(hl, hr, l, r, n, f, hit, gain0, gain, sr, dice);
    }
private:
    template <class Dice> void ring(float* hl, float* hr, int n, double f, float gain0, float gain, Dice& dice) {
        const float dg = (gain - gain0) / n; if (std::fabs(f - was) > 1e-5 * f) { was = f; const Kind& q = of(rings); for (int i = 0; i < kModes; ++i) { const double w = std::min(.47, q.ratio[i] * f) * 6.283185307; cs[i] = (float)std::cos(w); sn[i] = (float)std::sin(w); } }
        const F4 pl = F4::of(1, .62f, 1.12f, .8f), pr = F4::of(1, 1.12f, .62f, 1.05f); F4 a[3], b[3], c[3], s[3]; for (int j = 0; j < 3; ++j) { a[j] = F4::load(re + 4 * j); b[j] = F4::load(im + 4 * j); const F4 d = F4::load(fall + 4 * j); c[j] = F4::load(cs + 4 * j) * d; s[j] = F4::load(sn + 4 * j) * d; }
        alignas(16) float x[4], y[4]; for (int i = 0; i < n; ++i) {
            for (int j = 0; j < 3; ++j) { const F4 t = a[j] * c[j] - b[j] * s[j]; b[j] = a[j] * s[j] + b[j] * c[j]; a[j] = t; }
            const F4 sum = b[0] + b[1] + b[2]; (sum * pl).store(x); (sum * pr).store(y); knockAt += (knock * dice() - knockAt) * knockLp; knock *= knockFall; const float g = gain0 + dg * (i + 1);
            hl[i] += g * (x[0] + x[1] + x[2] + x[3] + knockAt); hr[i] += g * (y[0] + y[1] + y[2] + y[3] + knockAt); }
        for (int j = 0; j < 3; ++j) { a[j].store(re + 4 * j); b[j].store(im + 4 * j); }
        if ((left -= n) <= 0) { rings = 0; for (float& v : re) v = 0; for (float& v : im) v = 0; for (float& v : fall) v = 0; knock = knockAt = 0; }
    }
    // How open the breath is follows the stroke within a few ms, then falls to what stays. Two resonances shape the hiss, one on the key and one where the air is loud; each is as loud at every key and sample rate.
    template <class Dice> void blow(float* hl, float* hr, float* l, float* r, int n, double f, float hit, float gain0, float gain, float sr, Dice& dice) {
        const bool bottle = blows == Bottle; const float dg = (gain - gain0) / n, stay = stays ? 1 - hit : 0, up = 1 - std::exp(-1 / ((bottle ? .028f : .007f) * sr)), down = std::exp(-1 / ((bottle ? .2f : .075f) * sr)), slow = 1 - std::exp(-1 / (.05f * sr)), calm = 1 - std::exp(-6.2832f * 7 / sr), wobble = .25f * std::sqrt(2 / calm);
        const double w = std::min(.42, f * (bottle ? std::exp2(cent / 1200) : 1)); cent *= std::exp(-n / (.022f * sr)); const float hz = std::clamp((float)f * sr * (bottle ? 5.f : 7.f), 1500.f, bottle ? 3000.f : 4600.f), f2 = std::min(.4f, hz / sr);
        struct Band { float g, k, a, gain; Band(float f, float k) : g(std::tan(3.14159265f * f)), k(k), a(1 / (1 + g * (g + k))), gain(k * std::sqrt(.318f / (k * f))) {} float operator()(float x, float* z) const { const float v = a * (z[0] + g * (x - z[1])), low = z[1] + g * v; z[0] = 2 * v - z[0]; z[1] = 2 * low - z[1]; return gain * v; } };
        const Band key((float)w, bottle ? .04f : .14f), air(f2, bottle ? 1.1f : 1.3f); const float cw = (float)std::cos(6.283185307 * w), sw = (float)std::sin(6.283185307 * w);
        for (int i = 0; i < n; ++i) {
            const float g = gain0 + dg * (i + 1), x = dice(), x2 = dice(); want *= down; shape += (want - shape) * up; held += (stay - held) * slow; float a, b;
            if (bottle) { const float t = co * cw - tone * sw; tone = co * sw + tone * cw; co = t; sway += (x - sway) * calm; const float puff = .035f + .5f * shape * shape * shape, body = .6f * tone * (1 + .05f * tone + wobble * sway) + .12f * key(x, z[0]); a = body + puff * air(x, z[1]); b = body + puff * air(x2, z[2]); }
            else { const float k = .4f * key(x, z[0]); a = k + .55f * air(.8f * x + .6f * x2, z[1]); b = k + .55f * air(.8f * x - .6f * x2, z[2]); }
            const float o = 1.4f * g * shape, h = g * held; hl[i] += o * a; hr[i] += o * b; l[i] += h * a; r[i] += h * b; }
        const float fix = 1.5f - .5f * (co * co + tone * tone); co *= fix; tone *= fix; // the rounding must not add up
        if (shape < 1e-4f && want < 1e-4f && stay <= 0 && held < 1e-4f) { blows = 0; want = shape = held = tone = sway = 0; for (auto& q : z) q[0] = q[1] = 0; }
    }
    alignas(16) float re[kModes] = {}, im[kModes] = {}, cs[kModes] = {}, sn[kModes] = {}, fall[kModes] = {}; double was = 0; int left = 0; float knock = 0, knockFall = 0, knockLp = 0, knockAt = 0;
    float want = 0, shape = 0, held = 0, co = 1, tone = 0, sway = 0, z[3][2] = {}; bool stays = false;
};
}
