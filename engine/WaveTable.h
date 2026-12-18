// User-drawn single-cycle waves. A wave is kPoints values; playback uses a stack of
// band-limited copies, two per octave, so high notes do not alias.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <memory>
#include <mutex>
#include <vector>
#include <algorithm>
#include <cstdio>

namespace engine {

constexpr int kPoints = 512;
using Wave = std::array<float, kPoints>; // -1..1

inline void fft(std::vector<std::complex<double>>& a, bool inverse) {
    const size_t n = a.size();
    for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) {
        const std::complex<double> w = std::polar(1.0, (inverse ? 6.283185307179586 : -6.283185307179586) / len);
        for (size_t i = 0; i < n; i += len) { std::complex<double> t = 1; for (size_t k = 0; k < len / 2; ++k, t *= w) { auto u = a[i + k], v = a[i + k + len / 2] * t; a[i + k] = u + v; a[i + k + len / 2] = u - v; } }
    }
    if (inverse) for (auto& x : a) x /= (double)n;
}

enum class Shape { Sine, Triangle, Saw, Square, Pulse25 };
inline Wave makeShape(Shape s, float width = .5f) {
    Wave w;
    for (int i = 0; i < kPoints; ++i) {
        const float p = (i + .5f) / kPoints;
        switch (s) {
            case Shape::Sine: w[i] = std::sin(6.2831853f * p); break;
            case Shape::Triangle: w[i] = p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; break;
            case Shape::Saw: w[i] = 2 * p - 1; break;
            case Shape::Square: w[i] = p < width ? .85f : -.85f; break;
            default: w[i] = p < .25f ? .85f : -.85f;
        }
    }
    return w;
}

struct WaveStack {
    static constexpr int kSize = 2048, kLevels = 20;
    float t[kLevels][kSize + 1];

    static int harmonics(int level) { return std::max(1, (int)(1023 * std::exp2(-.5 * level))); }
    static float limit(int level) { static const struct T { float v[kLevels]; T() { for (int i = 0; i < kLevels; ++i) v[i] = (float)(std::exp2(i * .5) / 2046); } } t; return t.v[level]; } // fastest playback each level is clean at
    static int levelFor(double inc) { // highest level count that keeps every harmonic under Nyquist
        const double need = std::log2(1023 * inc / .5) * 2;
        return need <= 0 ? 0 : std::min(kLevels - 1, (int)std::ceil(need));
    }
    float read(int level, double phase) const {
        const double x = phase * kSize; const int i = (int)x; const float f = (float)(x - i);
        return t[level][i] + (t[level][i + 1] - t[level][i]) * f;
    }
    void build(const Wave& w) {
        std::vector<std::complex<double>> spec(kSize), b;
        for (int i = 0; i < kSize; ++i) { // straight lines between the drawn points
            const double x = (double)i * kPoints / kSize - .5 + kPoints; const int k = (int)x; const double f = x - k;
            spec[i] = w[k % kPoints] * (1 - f) + w[(k + 1) % kPoints] * f;
        }
        fft(spec, false);
        for (int l = 0; l < kLevels; ++l) {
            const int h = harmonics(l);
            b = spec; b[0] = 0; // no DC, so an off-centre drawing does not thump
            for (int k = h + 1; k < kSize - h; ++k) b[k] = 0;
            fft(b, true);
            for (int i = 0; i < kSize; ++i) t[l][i] = (float)b[i].real();
            t[l][kSize] = t[l][0];
        }
    }
};

struct WaveRef { const WaveStack* a = nullptr; const WaveStack* b = nullptr; float mix = 1; }; // a fades into b

// Hands new waves from the window to the audio thread without locks on the audio side.
class WaveSlot {
public:
    WaveSlot() { wave = makeShape(Shape::Saw); plain(); }

    // window or host thread
    void set(const Wave& w) {
        std::lock_guard<std::mutex> g(m);
        wave = w; edited = true;
        int free = -1; // latest, plus up to two in use, leaves at least one of four
        for (int i = 0; i < 4; ++i) if (i != latest.load() && i != hold[0].load() && i != hold[1].load()) { free = i; break; }
        if (free < 0) return;
        if (!stacks) stacks.reset(new WaveStack[4]);
        stacks[free].build(w);
        latest = free;
    }
    Wave get() const { std::lock_guard<std::mutex> g(m); return wave; }
    std::atomic<bool> edited{false};

    // audio thread, once per control step
    WaveRef ref(float fadeStep) {
        if (fade >= 1) {
            hold[0] = cur; // the old source is no longer needed
            const int want = latest;
            if (want != cur) {
                hold[1] = want;
                if (latest == want) { prev = cur; cur = want; fade = 0; } // still the newest, so it cannot be rebuilt under us
            }
        }
        fade = std::min(1.f, fade + fadeStep);
        return {at(prev), at(cur), fade};
    }

private:
    static const WaveStack* plain() { static const std::unique_ptr<WaveStack> s = [] { std::unique_ptr<WaveStack> p(new WaveStack); p->build(makeShape(Shape::Saw)); return p; }(); return s.get(); } // one for every plugin in the project
    const WaveStack* at(int i) const { return i < 0 ? plain() : &stacks[i]; }
    std::unique_ptr<WaveStack[]> stacks; // 640 KB, only once a wave has been drawn
    mutable std::mutex m;
    Wave wave{};
    std::atomic<int> latest{-1}, hold[2] = {{-1}, {-1}};
    int cur = -1, prev = -1; float fade = 1;
};

} // namespace engine
