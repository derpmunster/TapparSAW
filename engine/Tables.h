// Moving wavetables (1.24): twelve rows of single-cycle waves, and a place in the row, Position, that a knob, an envelope or an LFO moves while a note sounds. Smooth fades from one wave to the next,
// Stepped jumps, as the first digital synths did. All waves come from the formulas below, none from another synth.
// A row is made when it is first heard, wave by wave (about a tenth of a millisecond each) in memory that is there from the start, so it may happen on the audio thread. All plugins of a project share them:
// some 250 KB a row, 3 MB if a project uses all twelve.
#pragma once
#include <atomic>
#include <thread>
#include "Params.h"
#include "Simd.h"
#include "WaveTable.h"

namespace engine {

namespace rows {
constexpr int kCount = (int)(sizeof kTableNames / sizeof kTableNames[0]), kSkip = 4, kLevels = WaveStack::kLevels - kSkip; // levels as in WaveStack, two an octave, without its first four: 255 harmonics are the most
constexpr int kFrames[kCount] = {8, 8, 16, 14, 10, 9, 8, 10, 10, 10, 12, 12}; // waves in each row
constexpr int kBits[kLevels] = {10, 10, 10, 9, 9, 9, 8, 8, 7, 7, 6, 6, 5, 5, 5, 5}; // points of each level: at least four for its highest harmonic, eight where that harmonic can be loud
constexpr int sum(const int* a, int n) { int s = 0; for (int i = 0; i < n; ++i) s += a[i]; return s; }
constexpr int sizeTo(int n) { int s = 0; for (int i = 0; i < n; ++i) s += (1 << kBits[i]) + 3; return s; } // three more points each, so that reading needs no wrapping
constexpr int kWave = sizeTo(kLevels), kAll = sum(kFrames, kCount); constexpr float kPower = .5774f; // as loud as a saw
struct At { int v[kLevels]; }; constexpr At ats() { At a{}; for (int i = 0; i < kLevels; ++i) a.v[i] = sizeTo(i); return a; } constexpr At kAt = ats();
}

struct Tables {
    static int levelOf(int stackLevel) { return std::max(0, stackLevel - rows::kSkip); }

    static int frames(int table) { return rows::kFrames[std::clamp(table, 0, rows::kCount - 1)]; }
    // One wave with all its levels, made now if nobody has played it yet.
    static const float* wave(int table, int frame) {
        table = std::clamp(table, 0, rows::kCount - 1); const int i = rows::sum(rows::kFrames, table) + std::clamp(frame, 0, rows::kFrames[table] - 1); std::atomic<uint8_t>& s = state()[i]; float* w = store() + (size_t)i * rows::kWave;
        if (s.load(std::memory_order_acquire) == 2) return w;
        uint8_t none = 0; if (s.compare_exchange_strong(none, 1)) { make(table, i - rows::sum(rows::kFrames, table), w); s.store(2, std::memory_order_release); }
        else while (s.load(std::memory_order_acquire) != 2) std::this_thread::yield(); // another plugin is making this very wave: a tenth of a millisecond
        return w;
    }
    // One wave that isn't there yet, for a row that plays: called once a block, so that the rest of the row is ready before Position gets there.
    static void ahead(int table) { table = std::clamp(table, 0, rows::kCount - 1); const int a = rows::sum(rows::kFrames, table); for (int i = 0; i < rows::kFrames[table]; ++i) if (state()[a + i].load(std::memory_order_relaxed) == 0) { wave(table, i); return; } }
    // Four samples: each place in the wave from the four points around it, on a cubic spline, from both waves at once. Straight lines between so few points would add false tones 45 dB down; these are 30 dB lower, for the same number of loads.
    // The spline rounds the wave a little, and make() has given that back beforehand.
    static F4 read4(const float* a, const float* b, const uint32_t* at, F4 t, F4 toA, F4 toB) {
        alignas(16) float x[4], y[4]; toA.store(x); toB.store(y); auto four = [&](int k) { return F4::load(a + at[k]) * F4(x[k]) + F4::load(b + at[k]) * F4(y[k]); }; F4 p = four(0), q = four(1), r = four(2), s = four(3); turn4(p, q, r, s);
        const F4 one(1.f), u = one - t, t2 = t * t, w0 = u * u * u, w3 = t2 * t, w1 = F4(4.f) + t2 * (F4(3.f) * t - F4(6.f)), w2 = F4(6.f) - w0 - w1 - w3; return p * w0 + q * w1 + r * w2 + s * w3;
    }
    static float read(const float* a, int at, float t) { const float u = 1 - t, w0 = u * u * u, w3 = t * t * t, w1 = 4 + t * t * (3 * t - 6); a += at; return a[0] * w0 + a[1] * w1 + a[2] * (6 - w0 - w1 - w3) + a[3] * w3; }
    // How much two waves lean the same way, -1 to 1: halfway between two that don't, the sum would be up to 3 dB quieter. gain() evens that out.
    static float alike(const float* a, const float* b) { const float *x = a + rows::kAt.v[3], *y = b + rows::kAt.v[3]; float xx = 1e-9f, yy = 1e-9f, xy = 0; for (int i = 0; i < 1 << rows::kBits[3]; ++i) { xx += x[i] * x[i]; yy += y[i] * y[i]; xy += x[i] * y[i]; } return std::clamp(xy / std::sqrt(xx * yy), -.5f, 1.f); }
    static float gain(float mix, float like) { return 1 / std::sqrt(std::max(.2f, 1 - 2 * mix * (1 - mix) * (1 - like))); }
    // For the window: the wave at a place in the row.
    static Wave picture(int table, float position) {
        const float at = std::clamp(position, 0.f, 1.f) * (frames(table) - 1); const int i = std::min((int)at, frames(table) - 2); const float m = at - i, *a = wave(table, i), *b = wave(table, i + 1), g = gain(m, alike(a, b)); Wave w; float top = 1e-6f;
        for (int k = 0; k < kPoints; ++k) { w[k] = g * ((1 - m) * read(a, 2 * k, .5f) + m * read(b, 2 * k, .5f)); top = std::max(top, std::fabs(w[k])); } if (top > 1) for (float& x : w) x /= top; return w;
    }

private:
    struct C { float r, i; };
    static float* store(); // all zero: it takes no memory until a wave is written there. In Bodies.cpp, because in a header its 2.9 MB of zeros went into the Mac files as they are (1.25)
    static std::atomic<uint8_t>* state() { static std::atomic<uint8_t> s[rows::kAll]; return s; }
    static void turn(C* a, int bits, bool back) { // a plain Fourier transform in place, no memory of its own
        const int n = 1 << bits; for (int i = 1, j = 0; i < n; ++i) { int b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
        for (int len = 2; len <= n; len <<= 1) { const double by = (back ? 6.283185307179586 : -6.283185307179586) / len, cr = std::cos(by), ci = std::sin(by); double wr = 1, wi = 0;
            for (int k = 0; k < len / 2; ++k) { const float r = (float)wr, m = (float)wi; for (int i = k; i < n; i += len) { C &u = a[i], &v = a[i + len / 2]; const C t{v.r * r - v.i * m, v.r * m + v.i * r}; v = {u.r - t.r, u.i - t.i}; u = {u.r + t.r, u.i + t.i}; }
                const double x = wr * cr - wi * ci; wi = wr * ci + wi * cr; wr = x; } }
    }
    static float dice(uint32_t& s) { s = s * 1664525u + 1013904223u; return (int32_t)s * (1 / 2147483648.f); }
    static float bump(float x, float wide) { x /= wide; return std::exp(-.5f * x * x); }
    static constexpr int kH = 255, kN = 2048; static constexpr float kTau = 6.2831853f; // the harmonics of a wave, and the points it is drawn with
    template <class F> static void drawn(C* h, const F& f) { // the harmonics of a drawn wave. A template of its own: as a lambda it stopped Microsoft's compiler
        C x[kN]; for (int i = 0; i < kN; ++i) { x[i].r = f((i + .5f) / kN); x[i].i = 0; } turn(x, 11, false);
        for (int k = 1; k <= kH; ++k) { const float c = std::cos(kTau * .5f * k / kN), s = std::sin(kTau * .5f * k / kN); /* half a point late */ const C z{x[k].r * c + x[k].i * s, x[k].i * c - x[k].r * s}; h[k] = {z.r, -z.i}; }
    }
    static void make(int table, int frame, float* out) {
        C h[kH + 1] = {}; const float u = (float)frame / (rows::kFrames[table] - 1); // each harmonic: r times its cosine and i times its sine
        switch (table) {
            case 0: { const float d = .3f * std::exp2(9.5f * u); for (int k = 1; k <= kH; ++k) h[k].i = std::exp(-(k - 1) / d) / k; break; } // Opening: from a sine to a full saw
            case 1: { const float w = .5f * std::exp2(-3.6f * u); for (int k = 1; k <= kH; ++k) h[k].r = std::sin(.5f * kTau * k * w) / k; break; } // Pulses: a square that gets as thin as a reed
            case 2: { const float p = 1.2f * std::exp2(5.2f * u); for (int k = 1; k <= kH; ++k) { const float r = k / p, a = 1 - r * r, b = r / 7; h[k].i = 1 / (k * std::sqrt(a * a + b * b)); } h[1].i = std::min(h[1].i, 1.6f); break; } // Peak: one loud overtone climbs through a saw
            case 3: { const float r = 1 + .5f * frame; drawn(h, [&](float x) { const float y = x * r; return 2 * (y - std::floor(y)) - 1; }); break; } // Tear: a saw that starts over with every cycle, faster and faster
            case 4: { static const float f[5][3] = {{300, 870, 2240}, {500, 860, 2450}, {730, 1090, 2440}, {530, 1840, 2480}, {270, 2290, 3010}}; const float x = 4 * u; const int v = std::min(3, (int)x); const float m = x - v; // Vowels: oo, oh, ah, eh, ee, as at the C below middle C
                for (int k = 1; k <= kH; ++k) { const float hz = 131.f * k; float a = .16f / (1 + hz / 400); for (int q = 0; q < 3; ++q) { const float at = f[v][q] * std::pow(f[v + 1][q] / f[v][q], m), g = q == 0 ? 1.f : q == 1 ? .55f : .3f; a += g / (1 + std::pow((hz - at) / (70.f + 25 * q), 2.f)); } h[k].i = a * (k & 2 ? -1.f : 1.f); } break; }
            case 5: { static const int k[9] = {1, 2, 3, 4, 6, 8, 10, 12, 16}; static const float a[9] = {1, .8f, .62f, .5f, .36f, .4f, .22f, .22f, .26f}; for (int i = 0; i <= frame; ++i) h[k[i]].i = a[i]; break; } // Pipes: one more drawn with every wave
            case 6: for (int k = 1; k <= kH; ++k) { const float t = .5f * kTau * k * (.03f + .47f * u); h[k].i = std::cos(t) / k; } break; // Hollow: two saws that move apart until only every other overtone is left
            case 7: { static const int k[9] = {1, 3, 5, 9, 13, 19, 25, 33, 41}; const float at = 5.4f * u; for (int i = 0; i < 9; ++i) h[k[i]].i = bump(std::log2((float)k[i]) - at, .75f) + (i == 0 ? .45f : 0); break; } // Bells: a few far-apart overtones, higher and higher
            case 8: { const float at = 1.6f + 3.6f * u; for (int k = 1; k <= 96; ++k) { const float o = std::log2((float)k), a = bump(o - at, .16f) + .6f * bump(o - at - 1, .1f) + .3f * bump(o - at - 1.585f, .08f); h[k].i = a * (k % 3 ? 1.f : -.8f); } h[1].i += 1.f; h[2].i += .25f; break; } // Glass: the note, and a thin shine that rises above it
            case 9: { const float d = .4f + 6.6f * u; drawn(h, [&](float x) { return std::sin(d * std::sin(kTau * x) + .5f * u); }); break; } // Folds: a sine that is folded over and over
            case 10: { const float d = 5.5f * u * std::sqrt(u); drawn(h, [&](float x) { return std::sin(kTau * x + d * std::sin(kTau * 3 * x + .35f * d * std::sin(kTau * 7 * x))); }); break; } // Clang: a sine pushed by faster ones
            default: { uint32_t s = 7919u * (frame + 3); float v[32]; const int n = frame % 3 == 0 ? 8 : frame % 3 == 1 ? 16 : 32; float m = 0; for (int i = 0; i < n; ++i) { v[i] = dice(s) + .9f * std::sin(kTau * (i + .5f) / n); m += v[i] / n; } drawn(h, [&](float x) { return v[(int)(x * n)] - m; }); break; } // Mosaic: every wave a stair of its own
        }
        double e = 0; for (int k = 1; k <= kH; ++k) e += .5 * ((double)h[k].r * h[k].r + (double)h[k].i * h[k].i); const float g = rows::kPower / (float)std::sqrt(std::max(e, 1e-12));
        for (int l = 0; l < rows::kLevels; ++l) { // a harmonic's share in a point is r cos + i sin: with its mirror image in the upper half the result is real
            const int n = 1 << rows::kBits[l], top = std::min(kH, WaveStack::harmonics(l + rows::kSkip)); C x[1024] = {}; for (int k = 1; k <= top; ++k) { const float q = 3.14159265f * k / n, c = q / std::sin(q), more = .5f / 6 * g * c * c * c * c; /* what the spline takes */ x[k] = {more * h[k].r, -more * h[k].i}; x[n - k] = {x[k].r, -x[k].i}; }
            turn(x, rows::kBits[l], true); float* o = out + rows::kAt.v[l]; for (int i = 0; i < n + 3; ++i) o[i] = x[(i + n - 1) & (n - 1)].r; }
    }
};

} // namespace engine
