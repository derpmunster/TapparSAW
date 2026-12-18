// The effects, in an order the user chooses. Each one is skipped while its mix is at zero.
#pragma once
#include <array>
#include <atomic>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include "Compressor.h"
#include "Voice.h"

namespace engine {

struct Line { // delay line with interpolated reads
    struct Free { void operator()(float* p) const { std::free(p); } };
    std::unique_ptr<float[], Free> b; int w = 0, mask = 0; bool used = false; // the system hands out calloc's memory as it is touched, so an effect that is off costs almost none
    void size(int n) { int s = 1; while (s < n + 4) s <<= 1; if (b && mask == s - 1) { clear(); w = 0; return; } b.reset((float*)std::calloc(s, sizeof(float))); if (!b) throw std::bad_alloc(); mask = s - 1; w = 0; used = false; }
    void clear() { if (used) std::memset(b.get(), 0, (mask + 1) * sizeof(float)); used = false; }
    void push(float x) { used = true; b[w] = x; w = (w + 1) & mask; }
    float at(int d) const { return b[(w - d) & mask]; } // d = 1 is the newest sample
    float read(float d) const { const int i = (int)d; const float f = d - i; return at(i) + (at(i + 1) - at(i)) * f; }
};

enum Fx { FxDistort, FxPhaser, FxChorus, FxDelay, FxReverb, FxComp, kNumFx };
using FxOrder = std::array<uint8_t, kNumFx>;
constexpr FxOrder kFxDefault = {FxDistort, FxPhaser, FxChorus, FxDelay, FxReverb, FxComp};
inline bool validOrder(const FxOrder& o) { unsigned seen = 0; for (uint8_t f : o) { if (f >= kNumFx || seen >> f & 1) return false; seen |= 1u << f; } return true; }
inline uint32_t packOrder(const FxOrder& o) { uint32_t u = 0; for (int i = 0; i < kNumFx; ++i) u |= (uint32_t)o[i] << (4 * i); return u; }
inline FxOrder unpackOrder(uint32_t u) { FxOrder o; for (int i = 0; i < kNumFx; ++i) o[i] = u >> (4 * i) & 15; return o; }

class Effects {
public:
    std::atomic<uint32_t> order{packOrder(kFxDefault)};
    Compressor comp;
    void settle() { now = unpackOrder(order); dip = 1; } // silent: take a new order at once

    void prepare(double rate) {
        sr = (float)rate;
        for (auto& l : ch) l.size((int)(.05f * sr));
        for (auto& l : dl) l.size((int)(4.1f * sr));
        static const float ms[8] = {31.7f, 37.3f, 41.9f, 47.1f, 53.9f, 59.3f, 67.1f, 73.7f};
        for (int i = 0; i < 8; ++i) { base[i] = ms[i] * .001f * sr; rv[i].size((int)(base[i] * 1.7f) + 64); }
        static const float ap[4] = {4.7f, 7.9f, 5.3f, 8.7f};
        for (int i = 0; i < 4; ++i) { apLen[i] = (int)(ap[i] * .001f * sr); diff[i].size(apLen[i]); }
        pre[0].size((int)(.03f * sr)); pre[1].size((int)(.03f * sr)); comp.prepare(rate);
        flush();
    }
    void flush() {
        for (auto& l : ch) l.clear();
        for (auto& l : dl) l.clear();
        for (auto& l : rv) l.clear();
        for (auto& l : diff) l.clear();
        for (auto& l : pre) l.clear();
        for (auto& s : apz) for (float& x : s) x = 0;
        for (int i = 0; i < 2; ++i) { dx[i] = dF[i] = phFb[i] = dlLp[i] = dlHp[i] = 0; }
        for (float& x : lp) x = 0;
        dlNow = -1; comp.reset();
    }

    void process(float* L, float* R, int n, const Patch& p, double bpm) {
        const float* v = p.v;
        // mixes glide, so automation and preset changes do not click
        auto ease = [&](float& m, float target) { m += (target - m) * (1 - std::exp(-n / (.01f * sr))); if (m < 1e-4f && target == 0) m = 0; return m; };
        static const int mixes[kNumFx] = {DistMix, PhMix, ChMix, DlMix, RvMix, CMix}; bool any = false; for (int f = 0; f < kNumFx; ++f) any |= ease(mx[f], v[mixes[f]]) > 0;
        const uint32_t want = order; const bool change = want != packOrder(now); if (change && !any) settle();
        for (uint8_t f : now) {
            if (f == FxComp) { comp.process(L, R, n, v, v[CMix] > 0 || mx[f] > 0, mx[f]); continue; }
            if (mx[f] <= 0) continue;
            switch (f) {
                case FxDistort: distort(L, R, n, (int)v[DistType], v[DistDrive], mx[f]); break;
                case FxPhaser: phase(L, R, n, v[PhRate], v[PhDepth], v[PhFeed], mx[f]); break;
                case FxChorus: chorus(L, R, n, v[ChRate], v[ChDepth], mx[f]); break;
                case FxDelay: delay(L, R, n, (int)v[DlTime], v[DlFeed], v[DlTone], mx[f], bpm); break;
                default: reverb(L, R, n, v[RvSize], v[RvDecay], v[RvDamp], mx[f]);
            }
        }
        if (change || dip < 1) { // a new order takes over in a 5 ms dip, so it never clicks
            const float d = n / (.005f * sr), next = std::clamp(dip + (change ? -d : d), 0.f, 1.f); for (int i = 0; i < n; ++i) { const float g = dip + (next - dip) * (i + 1) / n; L[i] *= g; R[i] *= g; } dip = next; if (change && dip <= 0) now = unpackOrder(want);
        }
    }

private:
    // Waveshaping through the antiderivative, which keeps aliasing down without oversampling.
    static float shape(int t, float x) { return t == 0 ? std::tanh(x) : t == 1 ? std::clamp(x, -1.f, 1.f) : std::sin(x * 1.5f); }
    static double shapeF(int t, double x) {
        const double a = std::fabs(x);
        if (t == 0) return a + std::log1p(std::exp(-2 * a)) - .69314718056;
        if (t == 1) return a < 1 ? .5 * x * x : a - .5;
        return -std::cos(x * 1.5) / 1.5;
    }
    void distort(float* L, float* R, int n, int type, float drive, float mix) {
        const float g = 1.2f * std::exp2(drive * 6), out = type == 2 ? .5f : .75f / (.6f + .5f * drive);
        if (type != dType) { dType = type; for (int c = 0; c < 2; ++c) dF[c] = shapeF(type, dx[c]); }
        for (int c = 0; c < 2; ++c) {
            float* s = c ? R : L;
            for (int i = 0; i < n; ++i) {
                const float x = s[i] * g, diffx = x - dx[c];
                const double F = shapeF(type, x);
                const float y = std::fabs(diffx) > 1e-3f ? float((F - dF[c]) / ((double)x - dx[c])) : shape(type, .5f * (x + dx[c]));
                dx[c] = x; dF[c] = F;
                s[i] += (y * out - s[i]) * mix;
            }
        }
    }
    void phase(float* L, float* R, int n, float rate, float depth, float feed, float mix) {
        for (int i = 0; i < n; ++i) {
            phPos += rate / sr; if (phPos >= 1) phPos -= 1;
            if ((i & 7) == 0) for (int c = 0; c < 2; ++c) {
                float t = phPos + c * .25f; t -= std::floor(t);
                const float tri = t < .5f ? 4 * t - 1 : 3 - 4 * t;
                const float g = std::tan(3.14159f * std::min(.45f, 700.f * std::exp2(tri * depth * 2.4f) / sr));
                phA[c] = (g - 1) / (g + 1);
            }
            for (int c = 0; c < 2; ++c) {
                float& s = c ? R[i] : L[i];
                float x = s + phFb[c] * feed * .85f;
                for (float& z : apz[c]) { const float y = phA[c] * x + z; z = x - phA[c] * y; x = y; }
                phFb[c] = fastTanh(x);
                s += (x - s) * mix * .5f;
            }
        }
    }
    void chorus(float* L, float* R, int n, float rate, float depth, float mix) {
        for (int i = 0; i < n; ++i) {
            chPos += rate / sr; if (chPos >= 1) chPos -= 1;
            const float tri = chPos < .5f ? 4 * chPos - 1 : 3 - 4 * chPos;
            const float sweep = tri * depth * .0035f * sr, mid = .0075f * sr;
            ch[0].push(L[i]); ch[1].push(R[i]);
            // left and right sweep in opposite directions, as in the classic string and poly choruses
            const float l = ch[0].read(mid + sweep), r = ch[1].read(mid * 1.07f - sweep);
            L[i] += (l - .3f * L[i]) * mix * .8f; R[i] += (r - .3f * R[i]) * mix * .8f;
        }
    }
    void delay(float* L, float* R, int n, int div, float feed, float tone, float mix, double bpm) {
        static const double beats[8] = {.25, 1 / 3., .5, .75, 2 / 3., 1, 1.5, 2};
        const float target = std::clamp((float)(beats[div] * 60 / std::max(20., bpm) * sr), 32.f, 4 * sr);
        if (dlNow < 0) dlNow = target;
        const float a = 1 - std::exp(-6.2832f * (800 * std::exp2(tone * 4.2f)) / sr), h = 6.2832f * 120 / sr, slew = 1 - std::exp(-1 / (.08f * sr));
        for (int i = 0; i < n; ++i) {
            dlNow += (target - dlNow) * slew;
            const float l = dl[0].read(dlNow), r = dl[1].read(dlNow);
            dlLp[0] += (l - dlLp[0]) * a; dlLp[1] += (r - dlLp[1]) * a;
            dlHp[0] += (dlLp[0] - dlHp[0]) * h; dlHp[1] += (dlLp[1] - dlHp[1]) * h;
            const float wl = dlLp[0] - dlHp[0], wr = dlLp[1] - dlHp[1], g = feed * .95f;
            dl[0].push(fastTanh((.5f * (L[i] + R[i]) + wr * g) * .5f) * 2); // ping-pong: the repeats cross sides
            dl[1].push(fastTanh(wl * g * .5f + .0f) * 2);
            L[i] += wl * mix; R[i] += wr * mix;
        }
    }
    void reverb(float* L, float* R, int n, float size, float decay, float damp, float mix) {
        const float sc = .4f + 1.2f * size, a = 1 - std::exp(-6.2832f * (14000 * std::exp2(-damp * 3.6f)) / sr);
        float len[8], g[8];
        for (int i = 0; i < 8; ++i) { len[i] = base[i] * sc; g[i] = std::pow(10.f, -3 * len[i] / (decay * sr)); }
        rvSize += (sc - rvSize) * .02f;
        for (int i = 0; i < 8; ++i) len[i] = base[i] * rvSize;
        const int pd = (int)(.012f * sr);
        for (int i = 0; i < n; ++i) {
            rvPos += .37f / sr; if (rvPos >= 1) rvPos -= 1;
            const float tri = rvPos < .5f ? 4 * rvPos - 1 : 3 - 4 * rvPos, mod = tri * .00025f * sr;
            pre[0].push(L[i]); pre[1].push(R[i]);
            float x[2] = {pre[0].at(pd), pre[1].at(pd)};
            for (int c = 0; c < 2; ++c) for (int j = 0; j < 2; ++j) {
                const int q = c * 2 + j; const float z = diff[q].at(apLen[q]), y = x[c] + .6f * z;
                diff[q].push(y); x[c] = z - .6f * y;
            }
            float s[8];
            for (int j = 0; j < 8; ++j) { const float d = rv[j].read(len[j] + ((j & 1) ? mod : -mod)); lp[j] += (d - lp[j]) * a; s[j] = lp[j] * g[j]; }
            const float wl = s[0] - s[2] + s[4] - s[6], wr = s[1] - s[3] + s[5] - s[7];
            for (int h = 1; h < 8; h <<= 1) for (int j = 0; j < 8; ++j) if (!(j & h)) { const float p = s[j], q = s[j | h]; s[j] = p + q; s[j | h] = p - q; }
            for (int j = 0; j < 8; ++j) rv[j].push(s[j] * .35355339f + x[j & 1] * .5f);
            L[i] += (wl * .9f - .35f * L[i]) * mix; R[i] += (wr * .9f - .35f * R[i]) * mix;
        }
    }

    float sr = 44100, mx[kNumFx] = {}; FxOrder now = kFxDefault; float dip = 1;
    int dType = 0; float dx[2] = {}; double dF[2] = {};
    float phPos = 0, phA[2] = {}, phFb[2] = {}, apz[2][6] = {};
    Line ch[2]; float chPos = 0;
    Line dl[2]; float dlNow = -1, dlLp[2] = {}, dlHp[2] = {};
    Line rv[8], diff[4], pre[2]; float base[8] = {}, lp[8] = {}, rvPos = 0, rvSize = 1; int apLen[4] = {};
};

} // namespace engine
