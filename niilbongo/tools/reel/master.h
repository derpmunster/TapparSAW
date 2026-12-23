// The reel's mastering (1.0.13, Eetu: the examples "sound unfinished", they should be "more like final mixes"): what goes on a drum bus when a
// track is finished, on top of the kit's own Mix. In order: the hits held a little (a quick 3:1), parallel compression (a hard-squeezed copy
// under the drums, so the room and the ghost strokes come up while the hits stay), a slow 2:1, tone and width, a soft clip that takes the
// tips off the sharpest hits (a millisecond or two of each), and a look-ahead limiter. The balance of lows, middle and highs is measured before and
// after and set back to the kit's own: squeezing would bring the hats up. 48 kHz stereo, offline: groovereel.cpp runs it on every segment.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace master {
constexpr double SR = 48000, PI = 3.14159265358979;
using Stereo = std::vector<double>; // interleaved
inline double lin(double db) { return std::pow(10, db / 20); }
struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    static Biquad peak(double f, double db, double q) {
        const double A = std::pow(10, db / 40), w = 2 * PI * f / SR, al = std::sin(w) / (2 * q), c = std::cos(w), n = 1 + al / A;
        Biquad b; b.b0 = (1 + al * A) / n; b.b1 = b.a1 = -2 * c / n; b.b2 = (1 - al * A) / n; b.a2 = (1 - al / A) / n; return b;
    }
    static Biquad shelf(double f, double db, bool high) {
        const double A = std::pow(10, db / 40), w = 2 * PI * f / SR, c = std::cos(w), k = 2 * std::sqrt(A) * std::sin(w) * .7071, s = high ? 1 : -1, n = (A + 1) - s * (A - 1) * c + k;
        Biquad b; b.b0 = A * ((A + 1) + s * (A - 1) * c + k) / n; b.b1 = -2 * s * A * ((A - 1) + s * (A + 1) * c) / n; b.b2 = A * ((A + 1) + s * (A - 1) * c - k) / n;
        b.a1 = 2 * s * ((A - 1) - s * (A + 1) * c) / n; b.a2 = ((A + 1) - s * (A - 1) * c - k) / n; return b;
    }
    static Biquad pass(double f, bool high, double q = .7071) {
        const double w = 2 * PI * f / SR, c = std::cos(w), al = std::sin(w) / (2 * q), n = 1 + al, g = high ? (1 + c) / 2 : (1 - c) / 2;
        Biquad b; b.b0 = b.b2 = g / n; b.b1 = (high ? -2 : 2) * g / n; b.a1 = -2 * c / n; b.a2 = (1 - al) / n; return b;
    }
};
inline double lufs(const Stereo& x, size_t n) { // BS.1770, gated, of the first n frames
    Biquad s[2], h[2]; for (int c = 0; c < 2; ++c) { s[c].b0 = 1.53512485958697; s[c].b1 = -2.69169618940638; s[c].b2 = 1.19839281085285; s[c].a1 = -1.69065929318241; s[c].a2 = .73248077421585; h[c].b1 = -2; h[c].b2 = 1; h[c].a1 = -1.99004745483398; h[c].a2 = .99007225036621; }
    std::vector<double> hop, e; double sum = 0; int k = 0;
    for (size_t i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { const double y = h[c].run(s[c].run(x[2 * i + c])); sum += y * y; } if (++k == 4800) { hop.push_back(sum / 4800); sum = 0; k = 0; } }
    for (size_t i = 0; i + 4 <= hop.size(); ++i) { const double m = (hop[i] + hop[i + 1] + hop[i + 2] + hop[i + 3]) / 4; if (-.691 + 10 * std::log10(m + 1e-15) > -70) e.push_back(m); }
    if (e.empty()) return -99;
    double m = 0; for (double v : e) m += v;
    m /= e.size();
    double t = 0; int q = 0; for (double v : e) if (v > m / 10) t += v, ++q; return -.691 + 10 * std::log10(t / std::max(1, q));
}
// how loud the lows (under 120 Hz) and the highs (over 4 kHz) are against the middle, in dB
inline void balance(const Stereo& x, size_t n, double& low, double& high) {
    Biquad l[2][2], h[2][2], m[2][2]; for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) l[c][k] = Biquad::pass(120, false), h[c][k] = Biquad::pass(4000, true), m[c][k] = Biquad::pass(k ? 4000 : 120, !k);
    double a = 1e-12, b = 1e-12, e = 1e-12;
    for (size_t i = 0; i < n; ++i) for (int c = 0; c < 2; ++c) { const double v = x[2 * i + c], p = l[c][1].run(l[c][0].run(v)), q = h[c][1].run(h[c][0].run(v)), r = m[c][1].run(m[c][0].run(v)); a += p * p; b += q * q; e += r * r; }
    low = 10 * std::log10(a / e); high = 10 * std::log10(b / e);
}
// stereo-linked; the threshold in dBFS, times in ms, the side-chain high-passed. Returns the deepest reduction in dB
inline double compress(Stereo& x, double thr, double ratio, double att, double rel, double hp, double knee = 6) {
    Biquad f[2] = {Biquad::pass(hp, true), Biquad::pass(hp, true)}; double g = 0, most = 0; const double a = std::exp(-1 / (att * .001 * SR)), r = std::exp(-1 / (rel * .001 * SR));
    for (size_t i = 0; i + 1 < x.size(); i += 2) {
        const double p = std::max(std::fabs(f[0].run(x[i])), std::fabs(f[1].run(x[i + 1]))), o = 20 * std::log10(p + 1e-9) - thr;
        const double w = o <= -knee / 2 ? 0 : (o < knee / 2 ? (o + knee / 2) * (o + knee / 2) / (2 * knee) : o) * (1 - 1 / ratio);
        g = w > g ? w + (g - w) * a : w + (g - w) * r; most = std::max(most, g); const double k = lin(-g); x[i] *= k; x[i + 1] *= k;
    }
    return most;
}
// at four times the rate: straight up to the knee, then rounded into the ceiling. longest: the most time in ms that any 10 ms spend over the ceiling
inline void clip(Stereo& x, double knee, double ceil, double& longest) {
    static constexpr int T = 48, U = 4; static const std::vector<double> h = [] {
        std::vector<double> v(T * U); double sum = 0; for (int i = 0; i < T * U; ++i) { const double t = (i - (T * U - 1) / 2.) / U * .92, w = .42 - .5 * std::cos(2 * PI * i / (T * U - 1)) + .08 * std::cos(4 * PI * i / (T * U - 1)); v[i] = std::sin(PI * t) / (PI * t) * w; sum += v[i]; }
        for (double& y : v) y /= sum;
        return v; }();
    const long n = (long)x.size() / 2; std::vector<double> up((n + T) * U), y(n); longest = 0; { const long w = 480; long in = 0; std::vector<char> o(n); for (long i = 0; i < n; ++i) { o[i] = std::max(std::fabs(x[2 * i]), std::fabs(x[2 * i + 1])) > ceil; in += o[i]; if (i >= w) in -= o[i - w]; longest = std::max(longest, in / (SR / 1000)); } }
    for (int c = 0; c < 2; ++c) { // only what the clip takes away is filtered back down and added, so where nothing is loud nothing changes
        std::fill(up.begin(), up.end(), 0.); std::vector<char> touched(n + T); long loud = -T - 1;
        for (long i = 0; i < n + T; ++i) { if (i < n && std::fabs(x[2 * i + c]) > knee * .7) loud = i; if (i - loud > T) continue;
            for (int u = 0; u < U; ++u) { double s = 0; for (int k = std::max(0L, i - n + 1); k < T && k <= i; ++k) s += x[2 * (i - k) + c] * h[k * U + u]; s *= U; const double a = std::fabs(s); if (a > knee) { up[i * U + u] = std::copysign(knee + (ceil - knee) * std::tanh((a - knee) / (ceil - knee)), s) - s; touched[i] = 1; } } }
        std::vector<long> soon(n + T + 1, n + 2 * T); for (long i = n + T - 1; i >= 0; --i) { soon[i] = touched[i] ? i : soon[i + 1]; }
        for (long i = 0; i < n; ++i) { double s = 0; if (soon[i] < i + T) for (int k = 0; k < T * U; ++k) { const long at = i * U + k; if (at < (long)up.size()) s += up[at] * h[T * U - 1 - k]; } y[i] = s; }
        for (long i = 0; i < n; ++i) x[2 * i + c] += y[i];
    }
}
// Nothing over 19 kHz (1.0.14): the MP3 cuts it anyway, and a gated snare's noise, clipped with it and then cut, came back 3 dB over the ceiling
inline void band(Stereo& x) {
    static constexpr int H = 64; static const std::vector<double> h = [] { // a windowed sinc, half of it: the middle first
        std::vector<double> v(H + 1); double sum = 0; for (int i = 0; i <= H; ++i) { const double t = 2 * 19000 / SR * i, w = .42 + .5 * std::cos(PI * i / (H + 1)) + .08 * std::cos(2 * PI * i / (H + 1)); v[i] = (i ? std::sin(PI * t) / (PI * t) : 1) * w; sum += i ? 2 * v[i] : v[i]; }
        for (double& y : v) y /= sum;
        return v; }();
    const long n = (long)x.size() / 2; std::vector<double> in(n + 2 * H);
    for (int c = 0; c < 2; ++c) {
        std::fill(in.begin(), in.end(), 0.); for (long i = 0; i < n; ++i) in[i + H] = x[2 * i + c];
        for (long i = 0; i < n; ++i) { const double* m = &in[i + H]; double s = m[0] * h[0]; for (int k = 1; k <= H; ++k) s += (m[k] + m[-k]) * h[k]; x[2 * i + c] = s; }
    }
}
// 2 ms look-ahead; the longer it has worked, the slower it lets go. Returns the deepest reduction in dB
inline double limit(Stereo& x, double ceil) {
    const size_t look = 96, n = x.size() / 2; std::vector<double> need(n + look, 1), g(n + look, 1); for (size_t i = 0; i < n; ++i) need[i] = std::min(1., ceil / std::max(1e-9, std::max(std::fabs(x[2 * i]), std::fabs(x[2 * i + 1]))));
    std::vector<size_t> q; size_t head = 0; double now = 1, slow = 1, most = 1; const double fast = std::exp(-1 / (.05 * SR)), lazy = std::exp(-1 / (.35 * SR));
    for (size_t j = 0; j < n + look; ++j) { // the least gain needed within the next 2 ms
        while (q.size() > head && need[q.back()] >= need[j]) q.pop_back();
        q.push_back(j); if (j < look) continue;
        const size_t i = j - look; while (q[head] < i) ++head; const double w = need[q[head]]; slow = w + (slow - w) * lazy; const double back = std::min(1., .5 * slow + .5); now = w < now ? w : std::min(w, back + (now - back) * fast); g[i] = now; most = std::min(most, now);
    }
    double run = 0; for (size_t i = 0; i < n; ++i) { run += g[i]; if (i >= look) run -= g[i - look]; const double k = std::min(run / std::min(look, i + 1), need[i]); x[2 * i] *= k; x[2 * i + 1] *= k; } // the gain walks down over those 2 ms
    return 20 * std::log10(most);
}
struct Settings { double to = -13, squash = .35, low = .3, high = .4, mud = -.8, wide = 2, ceil = -2, most = 4, longest = 2.5; }; // most: the limiter's deepest in dB, longest: the clip's in ms of any 10
struct Report { double in, out, hits, squeezed, glued, over, limited, low, high; };
inline Report run(Stereo& x, size_t n, const Settings& s) { // n: the frames of music, the rest is tail
    Report r{}; r.in = lufs(x, n); { const double g = lin(-18 - r.in); for (double& v : x) v *= g; }
    double low0, high0; balance(x, n, low0, high0);
    r.hits = compress(x, -9, 3, .25, 45, 30, 8);
    Stereo w = x; r.squeezed = compress(w, -34, 8, 2, 90, 90); { const double k = lin(-18 - lufs(w, n)) * s.squash; for (size_t i = 0; i < x.size(); ++i) x[i] = x[i] * (1 - s.squash) + w[i] * k; }
    r.glued = compress(x, -16, 2, 25, 160, 60);
    double lean = 0; { Biquad a = Biquad::pass(2500, true), b = a; double sm = 0, mm = 1e-12; for (size_t i = 0; i < n; ++i) { const double m = a.run(x[2 * i] + x[2 * i + 1]), d = b.run(x[2 * i] - x[2 * i + 1]); sm += m * d; mm += m * m; } lean = sm / mm; } // how far the highs lean to one side (the hats): the widening would push them further out
    band(x); constexpr int kPasses = 20; const double ceil = lin(s.ceil); Stereo y; double push = s.to - lufs(x, n), to = s.to;
    for (int pass = 0; pass < kPasses; ++pass) { // tone, width, clip and limiter, until it is as loud as asked and as bright and deep as the kit's own mix
        Biquad hp[2], lo[2], mu[2], ai[2], sh = Biquad::pass(140, true), sa = Biquad::shelf(2500, s.wide, true), up = Biquad::pass(2500, true); const double g = lin(push); y = x;
        for (int c = 0; c < 2; ++c) hp[c] = Biquad::pass(26, true), lo[c] = Biquad::shelf(120, r.low, false), mu[c] = Biquad::peak(360, s.mud, .8), ai[c] = Biquad::shelf(4500, r.high, true);
        for (size_t i = 0; i + 1 < y.size(); i += 2) { double v[2]; for (int c = 0; c < 2; ++c) v[c] = ai[c].run(mu[c].run(lo[c].run(hp[c].run(y[i + c])))); const double m = (v[0] + v[1]) / 2, d = sa.run(sh.run((v[0] - v[1]) / 2) - .6 * lean * up.run(m)); y[i] = (m + d) * g; y[i + 1] = (m - d) * g; }
        clip(y, ceil * .63, ceil * 1.12, r.over);
        band(y); double again; clip(y, ceil * .8, ceil * 1.04, again); band(y); // cut off, bright noise comes back over the edge: once more, and what is left is the limiter's
        r.limited = limit(y, ceil); r.out = lufs(y, n); if (pass == kPasses - 1) break;
        const double worst = std::max(-r.limited / s.most, r.over / s.longest); // a very spiky or very deep one stays a little softer rather than squashed: down until both limits hold, up again in small steps while there is room (1.0.14)
        if (pass >= 3 && worst > 1) to = std::max(s.to - 2, std::min(to, r.out) - .2); else if (pass >= 3 && pass < kPasses - 4 && worst < .94) to = std::min(s.to, to + .1);
        double a, b; balance(y, n, a, b); r.low = std::clamp(r.low + low0 + s.low - a, -4., 4.); r.high = std::clamp(r.high + high0 + s.high - b, -4., 4.); push += (to - r.out) * 1.1;
    }
    x = y; return r;
}
} // namespace master
