// Small tools the voices share: a random number generator, white noise in a table, a filter, an inverse FFT.
#pragma once
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>
#include <algorithm>

namespace nb {

constexpr float kTau = 6.2831853f;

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

// An inverse FFT of 1024, 2048 or 4096 points, for the cymbals
struct Fft {
    int n; std::vector<int> rev; std::vector<float> c, s;
    explicit Fft(int size) : n(size), rev(size), c(size / 2), s(size / 2) {
        int bits = 0; while ((1 << bits) < n) ++bits;
        for (int i = 0; i < n; ++i) { int r = 0; for (int b = 0; b < bits; ++b) if (i >> b & 1) r |= 1 << (bits - 1 - b); rev[i] = r; }
        for (int i = 0; i < n / 2; ++i) { c[i] = std::cos(kTau * i / n); s[i] = std::sin(kTau * i / n); }
    }
    void inverse(float* re, float* im) const { // in place, not scaled
        for (int i = 0; i < n; ++i) if (rev[i] > i) { std::swap(re[i], re[rev[i]]); std::swap(im[i], im[rev[i]]); }
        for (int len = 2; len <= n; len <<= 1) {
            const int half = len / 2, step = n / len;
            for (int i = 0; i < n; i += len) for (int j = 0, k = 0; j < half; ++j, k += step) {
                const int a = i + j, b = a + half; const float xr = re[b] * c[k] - im[b] * s[k], xi = re[b] * s[k] + im[b] * c[k];
                re[b] = re[a] - xr; im[b] = im[a] - xi; re[a] += xr; im[a] += xi;
            }
        }
    }
    static const Fft& of(int size) { static const Fft a(1024), b(2048), c(4096); return size <= 1024 ? a : size <= 2048 ? b : c; }
};
} // namespace nb
