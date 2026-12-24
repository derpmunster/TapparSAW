// Small tools the voices share: a random number generator, white noise in a table, a filter, an inverse FFT.
#pragma once
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>
#include <algorithm>
#include "../../engine/Simd.h"

namespace nb {

constexpr float kTau = 6.2831853f;

// Four numbers at a time. On Apple Silicon the compiler joins a product and a sum into one step with one rounding, and so do these two: a loop that is written with them keeps every bit there, too.
#if defined(__aarch64__) || defined(_M_ARM64)
inline engine::F4 plus(engine::F4 s, engine::F4 a, engine::F4 b) { return vfmaq_f32(s.v, a.v, b.v); } // s + a * b
inline engine::F4 less(engine::F4 a, engine::F4 b, engine::F4 s) { return vfmaq_f32(vnegq_f32(s.v), a.v, b.v); } // a * b - s
inline engine::F4 minus(engine::F4 s, engine::F4 a, engine::F4 b) { return vfmsq_f32(s.v, a.v, b.v); } // s - a * b
inline engine::F4 four(float a, float b, float c, float d) { const float t[4] = {a, b, c, d}; return vld1q_f32(t); }
inline engine::F4 join(float a, float b, engine::F4 x) { const float t[2] = {a, b}; return vcombine_f32(vld1_f32(t), vget_low_f32(x.v)); } // a, b and the first two of x
inline void high2(engine::F4 x, float& a, float& b) { a = vgetq_lane_f32(x.v, 2); b = vgetq_lane_f32(x.v, 3); } // the last two
inline engine::F4 flip(engine::F4 x, engine::F4 signs) { return vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(x.v), vreinterpretq_u32_f32(signs.v))); } // the other sign wherever signs is -0
inline engine::F4 upper(engine::F4 x) { const float32x2_t h = vget_high_f32(x.v); return vcombine_f32(h, h); } // the last two, twice
inline engine::F4 upperTurned(engine::F4 x) { const float32x2_t h = vrev64_f32(vget_high_f32(x.v)); return vcombine_f32(h, h); } // the last one and the one before it, twice
inline engine::F4 stir4(engine::F4 x) { // each of the four into every other: (a + b) + (c + d), (a - b) + (c - d), (a + b) - (c + d), (a - b) - (c - d)
    const engine::F4 h = engine::F4(vtrn1q_f32(x.v, x.v)) + flip(vtrn2q_f32(x.v, x.v), four(0, -0.f, 0, -0.f)); return engine::F4(vcombine_f32(vget_low_f32(h.v), vget_low_f32(h.v))) + flip(vcombine_f32(vget_high_f32(h.v), vget_high_f32(h.v)), four(0, 0, -0.f, -0.f)); }
#else
inline engine::F4 plus(engine::F4 s, engine::F4 a, engine::F4 b) { return s + a * b; }
inline engine::F4 less(engine::F4 a, engine::F4 b, engine::F4 s) { return a * b - s; }
inline engine::F4 minus(engine::F4 s, engine::F4 a, engine::F4 b) { return s - a * b; }
inline engine::F4 four(float a, float b, float c, float d) { return _mm_setr_ps(a, b, c, d); }
inline engine::F4 join(float a, float b, engine::F4 x) { return _mm_movelh_ps(_mm_unpacklo_ps(_mm_set_ss(a), _mm_set_ss(b)), x.v); }
inline void high2(engine::F4 x, float& a, float& b) { const __m128 h = _mm_movehl_ps(x.v, x.v); a = _mm_cvtss_f32(h); b = _mm_cvtss_f32(_mm_shuffle_ps(h, h, 1)); }
inline engine::F4 flip(engine::F4 x, engine::F4 signs) { return _mm_xor_ps(x.v, signs.v); }
inline engine::F4 upper(engine::F4 x) { return _mm_movehl_ps(x.v, x.v); }
inline engine::F4 upperTurned(engine::F4 x) { return _mm_shuffle_ps(x.v, x.v, _MM_SHUFFLE(2, 3, 2, 3)); }
inline engine::F4 stir4(engine::F4 x) {
    const __m128 h = _mm_add_ps(_mm_shuffle_ps(x.v, x.v, _MM_SHUFFLE(2, 2, 0, 0)), _mm_xor_ps(_mm_shuffle_ps(x.v, x.v, _MM_SHUFFLE(3, 3, 1, 1)), _mm_setr_ps(0, -0.f, 0, -0.f))); return _mm_add_ps(_mm_movelh_ps(h, h), _mm_xor_ps(_mm_movehl_ps(h, h), _mm_setr_ps(0, 0, -0.f, -0.f))); }
#endif

inline void mixIn(float* to, const float* x, int n, float gain) { const engine::F4 g(gain); int i = 0; for (; i + 4 <= n; i += 4) plus(engine::F4::load(to + i), engine::F4::load(x + i), g).store(to + i); for (; i < n; ++i) to[i] += x[i] * gain; } // to += x * gain
inline float loudest(const float* x, int n) { // of n samples
    engine::F4 m(0.f); int i = 0; for (; i + 4 <= n; i += 4) m = max4(m, abs4(engine::F4::load(x + i))); float t[4]; m.store(t);
    float a = std::max(std::max(t[0], t[1]), std::max(t[2], t[3])); for (; i < n; ++i) a = std::max(a, std::fabs(x[i])); return a;
}
inline bool sane(const float* x, int n) { engine::F4 s(0.f); int i = 0; for (; i + 4 <= n; i += 4) s = s + engine::F4::load(x + i); float t[4]; s.store(t); float a = t[0] + t[1] + t[2] + t[3]; for (; i < n; ++i) a += x[i]; return std::isfinite(a); } // every sample is a number

struct Rng { // xorshift, one per voice: cheap and different for every hit
    uint32_t s = 22222;
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s * (1.f / 2147483648.f); }
};

// 1.0.11: one table of white noise that every brush stroke reads from its own place (cheaper than a generator per voice)
constexpr int kNoiseTab = 1 << 15;
inline const float* noiseTable() {
    static const std::vector<float> t = [] { std::vector<float> v(kNoiseTab); uint32_t s = 0x2545F491u; for (auto& x : v) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; x = (int32_t)s * (1.f / 2147483648.f); } return v; }();
    return t.data();
}

struct Svf { // Simper's trapezoidal state variable filter
    float a1 = 0, a2 = 0, a3 = 0, k = 1, z1 = 0, z2 = 0;
    void tune(float hz, float q, float sr) { const float g = std::tan(3.14159265f * std::min(hz, .45f * sr) / sr); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void run(float x, float& lo, float& band) { const float v3 = x - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; lo = v2; band = v1; }
    float low(float x) { float l, b; run(x, l, b); return l; }
    float bandpass(float x) { float l, b; run(x, l, b); return b * k; } // unity gain at the centre
    float high(float x) { float l, b; run(x, l, b); return x - k * b - l; }
    void clear() { z1 = z2 = 0; }
};

// An inverse FFT of 1024, 2048 or 4096 points, for the cymbals and the tails of the big hits
struct Fft {
    int n; std::vector<int> rev; std::vector<float> c, s;
    explicit Fft(int size) : n(size), rev(size), c(size / 2), s(size / 2) {
        int bits = 0; while ((1 << bits) < n) ++bits;
        for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < bits; ++b) if (i >> b & 1) r |= 1 << (bits - 1 - b); rev[i] = r; }
        for (int i = 0; i < n / 2; ++i) { c[i] = std::cos(kTau * i / n); s[i] = std::sin(kTau * i / n); }
        for (int len = 8; len <= n; len <<= 2) { // the factors in the order in which inverse() reads them
            const int half = len / 2, step = n / len; auto put = [&](const std::vector<float>& from, int first, int by) { for (int j = 0; j < half; ++j) turns.push_back(from[first + j * by]); };
            put(c, 0, step); put(s, 0, step); if (2 * len <= n) { put(c, 0, step / 2); put(s, 0, step / 2); put(c, n / 4, step / 2); put(s, n / 4, step / 2); }
        }
    }
    // In place, not scaled. Two rounds of butterflies in one go and four numbers at a time, but every sum is the one a plain loop would make, in the same order: the cymbals of older versions keep every bit
    void inverse(float* re, float* im) const {
        using engine::F4; float tr[kMost], ti[kMost]; const bool fits = n <= kMost; std::vector<float> br, bi; if (!fits) br.resize(n), bi.resize(n); float *xr = fits ? tr : br.data(), *xi = fits ? ti : bi.data();
        const float c1 = c[n / 4], s1 = s[n / 4]; // the first two rounds, picking the numbers up where they belong
        for (int i = 0; i < n; i += 4) {
            const int *q = rev.data() + i; const float r0 = re[q[0]], r1 = re[q[1]], r2 = re[q[2]], r3 = re[q[3]], i0 = im[q[0]], i1 = im[q[1]], i2 = im[q[2]], i3 = im[q[3]];
            const float ar = r0 + r1, ai = i0 + i1, br_ = r0 - r1, bi_ = i0 - i1, cr = r2 + r3, ci = i2 + i3, dr = r2 - r3, di = i2 - i3, er = dr * c1 - di * s1, ei = dr * s1 + di * c1;
            xr[i] = ar + cr; xi[i] = ai + ci; xr[i + 1] = br_ + er; xi[i + 1] = bi_ + ei; xr[i + 2] = ar - cr; xi[i + 2] = ai - ci; xr[i + 3] = br_ - er; xi[i + 3] = bi_ - ei;
        }
        const float* w = turns.data();
        for (int len = 8; len <= n; len <<= 2) {
            const int h = len / 2;
            if (2 * len <= n) {
                for (int i = 0; i < n; i += 2 * len) for (int j = 0; j < h; j += 4) {
                    const int a = i + j, b = a + h, d = b + h, e = d + h; const F4 c0 = F4::load(w + j), s0 = F4::load(w + h + j), c2 = F4::load(w + 2 * h + j), s2 = F4::load(w + 3 * h + j), c3 = F4::load(w + 4 * h + j), s3 = F4::load(w + 5 * h + j);
                    const F4 ar = F4::load(xr + a), ai = F4::load(xi + a), br_ = F4::load(xr + b), bi_ = F4::load(xi + b), dr = F4::load(xr + d), di = F4::load(xi + d), er = F4::load(xr + e), ei = F4::load(xi + e);
                    const F4 pr = br_ * c0 - bi_ * s0, pi = br_ * s0 + bi_ * c0, qr = er * c0 - ei * s0, qi = er * s0 + ei * c0, Ar = ar + pr, Ai = ai + pi, Br = ar - pr, Bi = ai - pi, Dr = dr + qr, Di = di + qi, Er = dr - qr, Ei = di - qi;
                    const F4 ur = Dr * c2 - Di * s2, ui = Dr * s2 + Di * c2, vr = Er * c3 - Ei * s3, vi = Er * s3 + Ei * c3;
                    (Ar + ur).store(re + a); (Ai + ui).store(im + a); (Ar - ur).store(re + d); (Ai - ui).store(im + d); (Br + vr).store(re + b); (Bi + vi).store(im + b); (Br - vr).store(re + e); (Bi - vi).store(im + e);
                }
                w += 6 * h;
            } else for (int j = 0; j < h; j += 4) {
                const F4 c0 = F4::load(w + j), s0 = F4::load(w + h + j), ar = F4::load(xr + j), ai = F4::load(xi + j), br_ = F4::load(xr + j + h), bi_ = F4::load(xi + j + h), pr = br_ * c0 - bi_ * s0, pi = br_ * s0 + bi_ * c0;
                (ar + pr).store(re + j); (ai + pi).store(im + j); (ar - pr).store(re + j + h); (ai - pi).store(im + j + h);
            }
            xr = re; xi = im;
        }
    }
    static const Fft& of(int size) { static const Fft a(1024), b(2048), c(4096); return size <= 1024 ? a : size <= 2048 ? b : c; }
private:
    static constexpr int kMost = 4096; std::vector<float> turns;
};
} // namespace nb
