// Stage 0 audit helpers (long-run prompt, 2026-12-21): filters, BS.1770 loudness, true peak, busy share. Used by mixaudit.cpp and layering.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
static Bq rbj(bool hp, double f, double sr, double q = .7071) { const double w = 2 * M_PI * f / sr, c = std::cos(w), al = std::sin(w) / (2 * q), a0 = 1 + al; Bq b;
    if (hp) { b.b0 = (1 + c) / 2 / a0; b.b1 = -(1 + c) / a0; b.b2 = b.b0; } else { b.b0 = (1 - c) / 2 / a0; b.b1 = (1 - c) / a0; b.b2 = b.b0; }
    b.a1 = -2 * c / a0; b.a2 = (1 - al) / a0; return b; }
static std::vector<double> filt(const std::vector<double>& x, double lo, double hi, double sr) { // 4th order each side (two Butterworth sections, q .54 and 1.31)
    std::vector<Bq> f; for (double q : {.5412, 1.3066}) { if (lo > 0) f.push_back(rbj(true, lo, sr, q)); if (hi > 0) f.push_back(rbj(false, hi, sr, q)); }
    std::vector<double> y(x); for (auto& b : f) for (auto& s : y) s = b.run(s); return y; }
static double energy(const std::vector<double>& x) { double e = 0; for (double s : x) e += s * s; return e; }
static double busy(const std::vector<double>& x, int w) { // share of 10 ms windows within 12 dB of the 99th percentile
    std::vector<double> env; double acc = 0; for (size_t i = 0; i < x.size(); ++i) { acc += x[i] * x[i]; if (i >= (size_t)w) acc -= x[i - w] * x[i - w]; if (i % 48 == 0) env.push_back(10 * std::log10(std::max(acc / w, 1e-12))); }
    std::vector<double> s(env); std::sort(s.begin(), s.end()); const double top = s[(size_t)(s.size() * .99)] - 12; return std::count_if(env.begin(), env.end(), [&](double v) { return v > top; }) / (double)env.size(); }
static void kweight(std::vector<double>& x) { Bq s1{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585}, s2{1, -2, 1, -1.99004745483398, .99007225036621}; for (auto& v : x) v = s2.run(s1.run(v)); }
static void loud(std::vector<double> L, std::vector<double> R, double& integ, double& stmax) {
    kweight(L); kweight(R); const int blk = 19200, hop = 4800; std::vector<double> z;
    for (size_t a = 0; a + blk <= L.size(); a += hop) { double e = 0; for (size_t i = a; i < a + blk; ++i) e += L[i] * L[i] + R[i] * R[i]; z.push_back(e / blk); }
    double m = 0; int n = 0; for (double e : z) if (-.691 + 10 * std::log10(e + 1e-15) > -70) { m += e; ++n; }
    const double rel = n ? -.691 + 10 * std::log10(m / n) - 10 : -70; m = 0; n = 0; for (double e : z) { const double l = -.691 + 10 * std::log10(e + 1e-15); if (l > -70 && l > rel) { m += e; ++n; } }
    integ = n ? -.691 + 10 * std::log10(m / n) : -99; stmax = -99; const int st = 144000;
    for (size_t a = 0; a + st <= L.size(); a += hop) { double e = 0; for (size_t i = a; i < a + st; ++i) e += L[i] * L[i] + R[i] * R[i]; stmax = std::max(stmax, -.691 + 10 * std::log10(e / st + 1e-15)); } }
static double truePeak(const std::vector<double>& x) { // 4x oversampling, windowed sinc, 16 taps a phase
    double pk = 0; const int T = 16; for (size_t i = T; i + T < x.size(); ++i) { pk = std::max(pk, std::fabs(x[i]));
        for (int ph = 1; ph < 4; ++ph) { const double fr = ph / 4.0; double s = 0; for (int k = -T / 2 + 1; k <= T / 2; ++k) { const double t = k - fr, w = .5 + .5 * std::cos(M_PI * t / (T / 2 + 1)); s += x[i + k] * (std::fabs(t) < 1e-9 ? 1 : std::sin(M_PI * t) / (M_PI * t)) * w; } pk = std::max(pk, std::fabs(s)); } }
    return 20 * std::log10(pk + 1e-12); }
