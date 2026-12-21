// Stage 0 audit (long-run prompt, 2026-12-21): every pad of every factory kit, for kitaudit.py (velocity ladders, masking, tuning, uniqueness).
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/kitaudit.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbkit && /tmp/nbkit > kits.txt
// One line a pad: kit pad pan | loudness (BS.1770 momentary max, 400 ms) at velocity .35 .7 1 | at full velocity: pitch early (10-120 ms) and late (150-400 ms) in Hz,
// time to fall 40 dB (s), share over 1 kHz in the first 50 ms (dB), centroid of the first 200 ms (Hz) | 31 third-octave levels of the first 200 ms (dB, 20 Hz to 16 kHz)
// The sound itself: the master limiter off, the pad's reverb and delay off, Dry state, AGGRO as made, |name after the last bar.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
using C = std::complex<double>;
static void fft(std::vector<C>& a) { const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const C w(std::cos(-2 * M_PI / len), std::sin(-2 * M_PI / len)); for (size_t i = 0; i < n; i += len) { C x(1); for (size_t k = 0; k < len / 2; ++k) { const C u = a[i + k], v = a[i + k + len / 2] * x; a[i + k] = u + v; a[i + k + len / 2] = u - v; x *= w; } } } }
static std::vector<double> spec(const std::vector<double>& m, size_t a, size_t b, size_t N = 16384) { std::vector<C> x(N); for (size_t i = a; i < b && i < m.size() && i - a < N; ++i) { const double w = .5 - .5 * std::cos(2 * M_PI * (i - a) / (double)(b - a)); x[i - a] = m[i] * w; }
    fft(x); std::vector<double> p(N / 2); for (size_t i = 0; i < N / 2; ++i) p[i] = std::norm(x[i]); return p; }
static double peakHz(const std::vector<double>& p, double lo, double hi, double sr, size_t N = 16384) { size_t best = 0; for (size_t i = (size_t)(lo * N / sr); i < (size_t)(hi * N / sr) && i < p.size(); ++i) if (!best || p[i] > p[best]) best = i; return best * sr / N; }
static double kloud(const std::vector<float>& lr) { // momentary max, K-weighted
    struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
    Bq s1[2] = {{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585}, {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585}};
    Bq s2[2] = {{1, -2, 1, -1.99004745483398, .99007225036621}, {1, -2, 1, -1.99004745483398, .99007225036621}};
    const size_t n = lr.size() / 2; std::vector<double> e(n); for (size_t i = 0; i < n; ++i) { double s = 0; for (int c = 0; c < 2; ++c) { const double y = s2[c].run(s1[c].run(lr[2 * i + c])); s += y * y; } e[i] = s; }
    double acc = 0, best = 0; const size_t w = 19200; for (size_t i = 0; i < n + w; ++i) { if (i < n) acc += e[i]; if (i >= w && i - w < n) acc -= e[i - w]; best = std::max(best, acc / w); } return -.691 + 10 * std::log10(best + 1e-15); }
int main() {
    const double sr = 48000;
    for (int k = 0; k < kNumFactoryKits; ++k) {
        Kit kit = factoryKit(k); kit.master[MLimit] = 0;
        for (int p = 0; p < kPads; ++p) {
            if (!kit.pad[p].name[0]) continue; Kit kk = kit; kk.pad[p].fx.reverb = 0; kk.pad[p].fx.delay = 0;
            double l[3]; const float vs[3] = {.35f, .7f, 1.f}; std::vector<float> full;
            for (int v = 0; v < 3; ++v) { std::vector<float> o = renderPad(kk, p, vs[v], 48000, 6); l[v] = kloud(o); if (v == 2) full = o; }
            const size_t n = full.size() / 2; std::vector<double> m(n); for (size_t i = 0; i < n; ++i) m[i] = (full[2 * i] + full[2 * i + 1]) / 2;
            const size_t ms = 48; auto at = [&](double s) { return std::min(n, (size_t)(s * sr)); };
            const auto pe = spec(m, at(.01), at(.12)), pl = spec(m, at(.15), at(.4)), p200 = spec(m, 0, at(.2)), p50 = spec(m, 0, at(.05));
            const double f0 = peakHz(pe, 25, 1200, sr), f1 = n > at(.2) ? peakHz(pl, 25, 1200, sr) : 0;
            double env = 0, pk = 0, t40 = 0; { std::vector<double> e; double acc = 0; for (size_t i = 0; i < n; ++i) { acc += m[i] * m[i]; if (i >= 480) acc -= m[i - 480] * m[i - 480]; if (i % ms == 0) e.push_back(acc); }
                for (double x : e) pk = std::max(pk, x); for (size_t i = 0; i < e.size(); ++i) if (e[i] > pk * 1e-4) t40 = i * ms / sr; (void)env; }
            double hi = 0, all = 0, cw = 0, ce = 0; for (size_t i = 1; i < p50.size(); ++i) { const double f = i * sr / 16384; all += p50[i]; if (f > 1000) hi += p50[i]; }
            for (size_t i = 1; i < p200.size(); ++i) { const double f = i * sr / 16384; if (f > 20 && f < 16000) { cw += f * p200[i]; ce += p200[i]; } }
            std::printf("%d %d %.2f | %.2f %.2f %.2f | %.1f %.1f %.3f %.1f %.0f |", k, p, kit.pad[p].fx.pan, l[0], l[1], l[2], f0, f1, t40, 10 * std::log10(hi / (all + 1e-15) + 1e-12), cw / (ce + 1e-15));
            for (int b = 0; b < 31; ++b) { const double fc = 20 * std::pow(2.0, b / 3.0), lo = fc / std::pow(2, 1 / 6.), hi2 = fc * std::pow(2, 1 / 6.); double e = 0; for (size_t i = (size_t)(lo * 16384 / sr); i <= (size_t)(hi2 * 16384 / sr) && i < p200.size(); ++i) e += p200[i]; std::printf(" %.1f", 10 * std::log10(e + 1e-15)); }
            std::printf(" |%s\n", kit.pad[p].name); std::fflush(stdout);
        }
    }
}
