// User-drawn single-cycle waves. A wave is kPoints values; playback uses a stack of
// band-limited copies, two per octave, so high notes do not alias.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstring>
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

enum class Shape { Sine, Triangle, Saw, Square, Pulse25, SuperSaw };
inline Wave makeShape(Shape s, float width = .5f) {
    Wave w;
    for (int i = 0; i < kPoints; ++i) {
        const float p = (i + .5f) / kPoints;
        switch (s) {
            case Shape::Sine: w[i] = std::sin(6.2831853f * p); break;
            case Shape::Triangle: w[i] = p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; break;
            case Shape::Saw: w[i] = 2 * p - 1; break;
            case Shape::Square: w[i] = p < width ? .85f : -.85f; break;
            case Shape::SuperSaw: { // seven saws caught at one moment of their drifting
                static const float at[7] = {0, .318f, .071f, .533f, .787f, .167f, .641f}, size[7] = {1, .52f, .52f, .52f, .52f, .52f, .52f}; float s = 0; for (int k = 0; k < 7; ++k) { const float q = p + at[k]; s += size[k] * (2 * (q - std::floor(q)) - 1); } w[i] = s * .52f; break; }
            default: w[i] = p < .25f ? .85f : -.85f;
        }
    }
    return w;
}

// One cycle as a WAV file: 2048 samples, what most synths expect. Our own points travel along in a chunk others skip, so nothing is lost on the way back.
inline std::vector<uint8_t> waveToWav(const Wave& w) {
    std::vector<uint8_t> o; auto put = [&](const void* p, size_t n) { auto* b = (const uint8_t*)p; o.insert(o.end(), b, b + n); }; auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back((uint8_t)(v >> (8 * i))); }; auto u16 = [&](uint32_t v) { o.push_back((uint8_t)v); o.push_back((uint8_t)(v >> 8)); };
    const int N = 2048; const uint32_t data = N * 2, mine = kPoints * 2; put("RIFF", 4); u32(4 + 24 + 8 + mine + 8 + data); put("WAVEfmt ", 8); u32(16); u16(1); u16(1); u32(44100); u32(88200); u16(2); u16(16);
    auto i16 = [&](float x) { u16((uint16_t)(int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767)); };
    put("tsaw", 4); u32(mine); for (float x : w) i16(x);
    put("data", 4); u32(data); for (int i = 0; i < N; ++i) { const double x = (double)i * kPoints / N - .5 + kPoints; const int k = (int)x; const double f = x - k; i16((float)(w[k % kPoints] * (1 - f) + w[(k + 1) % kPoints] * f)); } return o;
}
// Reads our own chunk. Returns false when there is none.
inline bool wavePoints(const uint8_t* d, size_t size, Wave& w) {
    if (size < 12 || std::memcmp(d, "RIFF", 4)) return false;
    for (size_t p = 12; p + 8 <= size;) { const size_t len = d[p + 4] | d[p + 5] << 8 | d[p + 6] << 16 | (size_t)d[p + 7] << 24; if (!std::memcmp(d + p, "tsaw", 4) && len == kPoints * 2 && p + 8 + len <= size) { for (int i = 0; i < kPoints; ++i) w[i] = (int16_t)(d[p + 8 + 2 * i] | d[p + 9 + 2 * i] << 8) / 32767.f; return true; } if (len > size) return false; p += 8 + len + (len & 1); }
    return false;
}
// Any other sound: short files are one cycle, long ones made of 2048-sample frames are wavetables and give their first frame,
// and from a recording one cycle is cut out where it is loudest.
inline bool waveFromAudio(const std::vector<float>& x, double rate, Wave& w) {
    size_t from = 0, n = x.size(); if (n < 8) return false;
    if (n > 4096) {
        if (n % 2048 == 0 && n <= 2048 * 256) n = 2048;
        else {
            const size_t win = 4096; double top = -1; size_t at = 0; for (size_t i = 0; i + win < x.size() && i < (size_t)(rate * 30); i += 1024) { double e = 0; for (size_t k = 0; k < win; k += 4) e += x[i + k] * x[i + k]; if (e > top) top = e, at = i; }
            const int lo = (int)(rate / 1200), hi = std::min(2000, (int)(rate / 40)); double best = 0; int period = lo; std::vector<double> r(hi + 1);
            for (int t = lo; t <= hi; ++t) { double s = 0, e = 1e-9; for (size_t k = 0; k + hi < win; k += 2) { s += x[at + k] * x[at + k + t]; e += x[at + k + t] * x[at + k + t]; } r[t] = s / std::sqrt(e); best = std::max(best, r[t]); }
            for (int t = lo + 1; t < hi; ++t) if (r[t] > .9 * best && r[t] >= r[t - 1] && r[t] >= r[t + 1]) { period = t; break; }
            from = at; for (int k = 1; k < period; ++k) if (x[at + k - 1] < 0 && x[at + k] >= 0) { from = at + k; break; }
            n = (size_t)period;
        }
    }
    double mean = 0; for (size_t i = 0; i < n; ++i) mean += x[from + i] / (double)n; float top = 0;
    for (int i = 0; i < kPoints; ++i) { // the average of what falls into each point
        const double a = (double)i * n / kPoints, b = (double)(i + 1) * n / kPoints; double s = 0; for (size_t k = (size_t)a; k < n && k < b; ++k) s += (x[from + k] - mean) * (std::min(b, k + 1.) - std::max(a, (double)k)); w[i] = (float)(s / (b - a)); top = std::max(top, std::fabs(w[i])); }
    if (top < 1e-4f) return false;
    for (float& v : w) v /= top;
    return true;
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
    void clear() { std::lock_guard<std::mutex> g(m); if (!edited) return; wave = makeShape(Shape::Saw); edited = false; latest = -1; } // as if nothing had ever been drawn (1.17)
    Wave get() const { std::lock_guard<std::mutex> g(m); return wave; }
    std::atomic<bool> edited{false};

    // audio thread, at the start of a block: all of the last one has been played, so a wave that has faded out can be built anew
    void settle() { if (fade >= 1) hold[0] = cur; }
    // audio thread, once per control step
    WaveRef ref(float fadeStep) {
        if (fade >= 1 && hold[0] == cur) { // not before this block's first steps, which may still fade out of the last one, have been played (1.17)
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
