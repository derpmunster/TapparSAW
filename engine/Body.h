// Body: the physical side of Morph. A recording is taken apart into
//   - modes: the pitches its source rings at, how loud each one is and how long it lasts,
//   - grains: what is left when those are removed, the knock of the attack and the breath, bow or buzz after it.
// Each note then gets its own body. The synth drives the modes, a strike sets them ringing, and small grains of the
// recording keep them alive. This is modal synthesis, with the recording itself as the player's hand.
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <vector>
#include "Simd.h"
#include "WaveTable.h"

namespace engine {

struct Rng {
    uint32_t s = 1;
    float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s * (1.f / 2147483648.f); }
};

struct BodyModel {
    static constexpr int kModes = 32, kStrike = 6144, kBreath = 8192, kNoise = kStrike + kBreath; // samples at kRate
    static constexpr float kRate = 22050;
    int modes = 0;                                          // 0: the recording had nothing that rings
    float held = 0;                                         // 0: struck and left alone, 1: blown or bowed all the way
    float knock = 0, breath = 0;                            // loudness of the two noise parts against the modes
    float swell = .01f, fade = .3f;                         // struck: seconds until the noise is at its fullest, and to fall 60 dB after that
    float ratio[kModes] = {}, gain[kModes] = {}, ring[kModes] = {}; // times the note's pitch, level (squares add to 1), seconds to fall 60 dB
    std::array<uint8_t, kNoise> noise{};                    // strike, then breath, 8 bits each
    static uint8_t pack(float x) { const float a = std::min(1.f, std::fabs(x)); const int v = (int)std::lround(std::log1p(255 * a) / 5.5451774f * 127); return (uint8_t)(x < 0 ? 128 + v : v); }
    static float unpack(uint8_t b) { const float a = std::expm1((b & 127) / 127.f * 5.5451774f) / 255; return b & 128 ? -a : a; }
};

namespace bodyscan {
using Cx = std::complex<double>;
inline double window(size_t i, size_t n) { const double p = 6.283185307179586 * i / n; return .35875 - .48829 * std::cos(p) + .14128 * std::cos(2 * p) - .01168 * std::cos(3 * p); } // Blackman-Harris: no skirts to mistake for modes

// Pitch of one frame in Hz, or 0. `sure` is how periodic it is, 0..1.
inline double pitchAt(const std::vector<float>& x, size_t from, double sr, double& sure) {
    const int W = (int)(sr * .035), lo = (int)(sr / 1400), hi = (int)(sr / 55); sure = 0; if (from + W + hi >= x.size()) return 0;
    std::vector<double> d(hi + 2, 1.); double run = 0, best = 1; int at = 0;
    for (int t = 1; t <= hi; ++t) { double s = 0; for (int i = 0; i < W; i += 2) { const double q = x[from + i] - x[from + i + t]; s += q * q; } run += s; d[t] = run > 0 ? s * t / run : 1; }
    for (int t = std::max(2, lo); t < hi; ++t) if (d[t] < .16 && d[t] <= d[t - 1] && d[t] <= d[t + 1]) { best = d[t]; at = t; break; }
    if (!at) for (int t = std::max(2, lo); t < hi; ++t) if (d[t] < best && d[t] <= d[t - 1] && d[t] <= d[t + 1]) { best = d[t]; at = t; }
    if (!at) return 0;
    sure = std::max(0., 1 - best); const double a = d[at - 1], b = d[at], c = d[at + 1], den = a - 2 * b + c; return sr / (at + (den > 1e-12 ? .5 * (a - c) / den : 0));
}
inline float lookup(const std::vector<float>& x, double at) { // four-point curve between samples
    const long i = (long)std::floor(at); const double f = at - i; auto g = [&](long k) { return k >= 0 && k < (long)x.size() ? (double)x[k] : 0.; };
    const double a = g(i - 1), b = g(i), c = g(i + 1), d = g(i + 2); return (float)(b + .5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a))));
}
struct Peak { double hz, amp, score; };
constexpr int kMostHarmonics = 40;
} // namespace bodyscan

// Takes a recording in mono. Never fails: one without any ring gives a model with no modes.
// `blown` is for sources known to be blown or bowed, whatever the recording looks like.
inline BodyModel analyseBody(const float* in, size_t count, double rate, bool blown = false) {
    using namespace bodyscan; BodyModel m;
    if (rate < 8000 || count < (size_t)(rate * .04)) return m;
    float peak = 0; for (size_t i = 0; i < count; ++i) if (std::isfinite(in[i])) peak = std::max(peak, std::fabs(in[i]));
    if (peak < 1e-4f) return m;
    size_t start = 0; while (start < count && !(std::fabs(in[start]) > peak * .04f)) ++start; start = start > (size_t)(rate * .003) ? start - (size_t)(rate * .003) : 0;
    const double sr = 44100; const size_t len = std::min((size_t)((count - start) / rate * sr), (size_t)(sr * 8)); // eight seconds tell everything
    std::vector<float> src(count - start), x(len); for (size_t i = 0; i < src.size(); ++i) src[i] = std::isfinite(in[start + i]) ? in[start + i] / peak : 0;
    if (rate > sr * 1.02) { const float a = (float)(1 - std::exp(-6.2832 * 18000 / rate)); float z = 0, y = 0; for (float& v : src) { z += (v - z) * a; y += (z - y) * a; v = y; } }
    for (size_t i = 0; i < len; ++i) x[i] = lookup(src, i * rate / sr);

    // 1. pitch over time, where it is clear
    const int hop = 882; std::vector<double> f0, sure; std::vector<double> loud;
    for (size_t t = 0; t + 2500 < len; t += hop) { double s, e = 0; const double f = pitchAt(x, t, sr, s); for (int i = 0; i < hop; ++i) e += x[t + i] * x[t + i]; f0.push_back(f); sure.push_back(s); loud.push_back(e); }
    double top = 1e-12; for (double e : loud) top = std::max(top, e);
    std::vector<double> clear; double total = 0, good = 0; for (size_t i = 0; i < f0.size(); ++i) if (loud[i] > top * 1e-3) { total += std::sqrt(loud[i]); if (f0[i] > 0 && sure[i] > .8) { good += std::sqrt(loud[i]); clear.push_back(f0[i]); } }
    double ref = 0; const bool pitched = total > 0 && good > .6 * total && clear.size() >= 3; double sway = 0;
    if (pitched) { std::vector<double> s = clear; std::nth_element(s.begin(), s.begin() + (long)s.size() / 2, s.end()); ref = s[s.size() / 2]; std::sort(s.begin(), s.end()); sway = 1200 * std::log2(s[s.size() * 9 / 10] / s[s.size() / 10]); }
    // 2. a note that bends or shivers is straightened first, so its partials stand still
    if (pitched && sway > 12 && sway < 2600) {
        std::vector<double> r(f0.size(), 1.); double last = 1; bool any = false; for (size_t i = 0; i < f0.size(); ++i) { if (f0[i] > 0 && sure[i] > .75 && loud[i] > top * 1e-4) { double q = f0[i] / ref; while (q > last * 1.6) q /= 2; while (q < last / 1.6) q *= 2; if (!any) { for (size_t k = 0; k < i; ++k) r[k] = q; any = true; } last = q; } r[i] = last; }
        std::vector<double> sm(r); for (size_t i = 1; i + 1 < r.size(); ++i) sm[i] = .25 * r[i - 1] + .5 * r[i] + .25 * r[i + 1];
        std::vector<float> y; y.reserve(len); for (double at = 0; at < (double)len - 2 && y.size() < len; ) { y.push_back(lookup(x, at)); const double c = at / hop; const size_t i = std::min((size_t)c, sm.size() - 1), j = std::min(i + 1, sm.size() - 1); at += 1 / std::clamp(sm[i] + (sm[j] - sm[i]) * (c - i), .2, 5.); }
        x.swap(y);
    }
    const size_t n = x.size(); if (n < 2048) return m;

    // 3. modes: the peaks of a fine spectrum, held at their loudest
    size_t N = 16384; while (N > n * 2 && N > 2048) N >>= 1; const size_t half = N / 2; std::vector<double> mag(half, 0.); std::vector<Cx> f(N);
    double wsum = 0; for (size_t i = 0; i < N; ++i) wsum += window(i, N); const size_t step = N / 4, frames = n > N ? (n - N) / step + 1 : 1;
    for (size_t t = 0; t < std::min<size_t>(frames, 60); ++t) { for (size_t i = 0; i < N; ++i) { const size_t k = t * step + i; f[i] = k < n ? x[k] * window(i, N) : 0.; } fft(f, false); for (size_t k = 1; k < half; ++k) mag[k] = std::max(mag[k], 2 * std::abs(f[k]) / wsum); }
    const double bin = sr / N; std::vector<Peak> found; double big = 0; for (size_t k = 2; k < half; ++k) if (k * bin > 45 && k * bin < 14000) big = std::max(big, mag[k]);
    if (big <= 0) return m;
    std::vector<double> calm(half); { const int w = (int)std::max(12., 60 / bin); std::vector<double> q; for (size_t k = 0; k < half; k += 4) { q.clear(); for (long j = (long)k - w * 2; j <= (long)k + w * 2; j += 2) if (j > 0 && j < (long)half) q.push_back(mag[j]); std::nth_element(q.begin(), q.begin() + (long)q.size() / 2, q.end()); for (size_t j = k; j < std::min(k + 4, half); ++j) calm[j] = q[q.size() / 2]; } }
    for (size_t k = 3; k + 3 < half; ++k) {
        const double hz = k * bin; if (hz < 45 || hz > 14000 || mag[k] < big * 1.2e-3 || mag[k] <= mag[k - 1] || mag[k] < mag[k + 1] || mag[k] < mag[k - 2] || mag[k] < mag[k + 2] || mag[k] < calm[k] * 3.2) continue;
        const double a = std::log(mag[k - 1] + 1e-12), b = std::log(mag[k]), c = std::log(mag[k + 1] + 1e-12), den = a - 2 * b + c, d = den < 0 ? std::clamp(.5 * (a - c) / den, -.5, .5) : 0;
        found.push_back({(k + d) * bin, std::exp(b - .25 * (a - c) * d), 0});
    }
    if (found.empty()) return m;
    if (!ref) { // no clear pitch: the ear takes the strongest low mode
        double best = 0; for (auto& p : found) { const double w = p.amp / std::sqrt(1 + std::pow(p.hz / 900, 2)); if (w > best) { best = w; ref = p.hz; } } }
    else { double best = 1e9, at = ref; for (auto& p : found) if (p.amp > big * .03 && std::fabs(std::log2(p.hz / ref)) < best) { best = std::fabs(std::log2(p.hz / ref)); at = p.hz; } if (best < .03) ref = at; }
    for (auto& p : found) p.score = p.amp * std::pow(std::max(p.hz, 100.) / 1000, .35);
    std::sort(found.begin(), found.end(), [](const Peak& a, const Peak& b) { return a.score > b.score; });
    std::vector<Peak> keep; for (auto& p : found) { bool skip = p.hz < ref * .24 || p.hz > ref * 40; for (auto& k : keep) skip |= std::fabs(p.hz - k.hz) < std::max(9., .012 * k.hz); if (!skip) keep.push_back(p); if ((int)keep.size() == BodyModel::kModes) break; }
    if (keep.empty()) return m;
    std::sort(keep.begin(), keep.end(), [](const Peak& a, const Peak& b) { return a.hz < b.hz; });

    // 4. how each mode starts and fades
    const int win = 2048, hop2 = 441; std::vector<double> w2(win); double ws = 0; for (int i = 0; i < win; ++i) ws += w2[i] = .5 - .5 * std::cos(6.283185307 * i / win);
    const int rows = (int)((n - 1) / hop2); double energy = 0, heldE = 0; m.modes = (int)keep.size(); std::vector<double> first(keep.size());
    for (size_t k = 0; k < keep.size(); ++k) {
        std::vector<double> db(rows); double mx = -200; int at = 0; const Cx turn = std::polar(1., -6.283185307179586 * keep[k].hz / sr);
        for (int t = 0; t < rows; ++t) { Cx s = 0, ph = 1; const long o = (long)t * hop2 - win / 4; for (int i = 0; i < win; ++i, ph *= turn) { const long q = o + i; if (q >= 0 && q < (long)n) s += (double)x[q] * w2[i] * ph; } db[t] = 20 * std::log10(2 * std::abs(s) / ws + 1e-9); if (db[t] > mx) mx = db[t], at = t; }
        double sx = 0, sy = 0, sxx = 0, sxy = 0; int c = 0; for (int t = at; t < rows && db[t] > mx - 42 && db[t] > -85; ++t) { const double u = (double)(t - at) * hop2 / sr; sx += u; sy += db[t]; sxx += u * u; sxy += u * db[t]; ++c; }
        const double den = c * sxx - sx * sx, slope = c >= 4 && den > 0 ? (c * sxy - sx * sy) / den : -1200; // dB per second
        double ring = slope < -5 ? std::min(60 / -slope, 14.) : 99; if (c < 4) ring = std::max(.03, 1.4 * c * hop2 / sr);
        const double a = std::pow(10., mx / 20), late = (double)at * hop2 / sr; first[k] = a; const bool on = ring > 14 || (late > .35 && ring > 2.5); energy += a * a; if (on) heldE += a * a;
        m.ratio[k] = (float)(keep[k].hz / ref); m.ring[k] = on ? -1.f : (float)std::clamp(ring, .03, 14.);
    }
    m.held = (float)(heldE / std::max(energy, 1e-12)); m.held = blown ? 1 : m.held > .5f ? std::min(1.f, .5f + m.held * .5f) : m.held;
    for (int k = 0; k < m.modes; ++k) { m.gain[k] = (float)(first[k] / std::sqrt(std::max(energy, 1e-12))); const float breathing = .34f / std::sqrt(std::max(.5f, m.ratio[k])); if (m.ring[k] < 0 || m.held > .5f) m.ring[k] = breathing; } // a blown or bowed body follows the player at once

    { double w = 0; for (int k = 0; k < m.modes; ++k) w += first[k] * first[k] / std::max(energy, 1e-12) * m.ring[k]; const float most = (float)std::max(.08, std::min(2.2 * w, 2.5 * n / sr)); for (int k = 0; k < m.modes; ++k) m.ring[k] = std::min(m.ring[k], most); } // faint modes are hard to time; none outlasts the rest by far
    if (pitched && m.held > .5f) { // a steady tone has exact harmonics; what wavered in the recording is gathered back onto them
        double sum[kMostHarmonics + 1] = {}; for (int k = 0; k < m.modes; ++k) { const double h = std::round(m.ratio[k]); if (h >= 1 && h <= kMostHarmonics && std::fabs(m.ratio[k] - h) < .02 + .05 * std::sqrt(h)) sum[(int)h] += (double)m.gain[k] * m.gain[k]; }
        double all = 0; for (double s : sum) all += s; int q = 0; for (int h = 1; h <= kMostHarmonics && all > .2; ++h) if (sum[h] > all * 1e-6 && q < BodyModel::kModes) { m.ratio[q] = (float)h; m.gain[q] = (float)std::sqrt(sum[h] / all); m.ring[q++] = .34f / std::sqrt((float)h); }
        if (q) { m.modes = q; for (int k = q; k < BodyModel::kModes; ++k) m.ratio[k] = m.gain[k] = m.ring[k] = 0; }
    }

    // 5. the rest: take the modes out and keep the noise
    const int L = 2048, H = 512; std::vector<float> rest(n + L, 0.f); std::vector<Cx> g(L); std::vector<uint8_t> tonal(L / 2 + 1, 0); const double b2 = sr / L;
    auto mark = [&](double hz, int wide) { const int k = (int)std::lround(hz / b2); for (int j = std::max(0, k - wide); j <= std::min(L / 2, k + wide); ++j) tonal[j] = 1; };
    for (auto& p : keep) mark(p.hz, 3);
    for (auto& p : found) if (p.amp > big * .004) mark(p.hz, 2);
    if (pitched) for (int h = 1; h * ref < 9000; ++h) mark(h * ref, ref > 6 * b2 ? 2 : 1);
    mark(0, 2);
    for (size_t o = 0; o < n; o += H) {
        for (int i = 0; i < L; ++i) { const double w = std::sqrt(.5 - .5 * std::cos(6.283185307179586 * i / L)); const size_t q = o + i; g[i] = q < n ? x[q] * w : 0.; } fft(g, false);
        for (int k = 0; k <= L / 2; ++k) if (tonal[k]) { int a = k, b = k; while (a > 0 && tonal[a]) --a; while (b < L / 2 && tonal[b]) ++b; const double want = std::min(tonal[a] ? 1e9 : std::abs(g[a]), tonal[b] ? 1e9 : std::abs(g[b])), is = std::abs(g[k]); const double s = is > 1e-12 ? std::min(1., (want > 1e8 ? 0 : want) / is) : 0; g[k] *= s; if (k && k < L / 2) g[L - k] *= s; }
        fft(g, true); for (int i = 0; i < L; ++i) { const double w = std::sqrt(.5 - .5 * std::cos(6.283185307179586 * i / L)); if (o + i < rest.size()) rest[o + i] += (float)(g[i].real() * w * .5); }
    }
    auto part = [&](size_t from, int size, int to, bool fade) { // at half the rate, loudness evened; returns how loud it was
        std::vector<float> p(size); double z = 0, y = 0, e = 0; const double a = 1 - std::exp(-6.2832 * 9500 / sr); size_t q = 0; for (size_t i = from; i < from + (size_t)size * 2; ++i) { const double v = i < rest.size() ? rest[i] : 0; z += (v - z) * a; y += (z - y) * a; if ((i - from) & 1) p[q++] = (float)y; }
        float big2 = 1e-9f; for (float v : p) { big2 = std::max(big2, std::fabs(v)); e += (double)v * v; } for (int i = 0; i < size; ++i) { const float u = fade ? std::min({1.f, i / 24.f, (size - i) / (size * .35f)}) : 1.f; m.noise[to + i] = BodyModel::pack(p[i] / big2 * u); } return std::make_pair((double)big2, std::sqrt(e / size)); };
    const double modal = std::sqrt(energy / 2); // rms of all modes together
    const auto k1 = part(0, BodyModel::kStrike, 0, true); m.knock = (float)std::clamp(k1.first / std::max(modal, 1e-6), 0., 1.6);
    size_t best = std::min(n, (size_t)(sr * .12)); double most = -1; const size_t span = BodyModel::kBreath * 2; // the fullest stretch of noise after the attack
    for (size_t o = best; o + span < n; o += 2205) { double e = 0; for (size_t i = o; i < o + span; i += 3) e += rest[i] * rest[i]; if (e > most) most = e, best = o; }
    if (most < 0) best = 0; // too short: the attack serves for both
    if (m.held < .5f) { // after a strike, what hums low belongs to the modes; the wash lies above it
        const double a = 1 - std::exp(-6.2832 * std::clamp(3 * ref, 700., 1500.) / sr); for (int twice = 0; twice < 2; ++twice) { double z = 0; for (float& v : rest) { z += (v - z) * a; v -= (float)z; } }
    }
    { // how the noise grows and dies away
        const int F = 882; const int rows2 = (int)(n / F); std::vector<double> e(rows2, 0.); for (int t = 0; t < rows2; ++t) { double s = 0; for (int i = 0; i < F; ++i) s += rest[(size_t)t * F + i] * rest[(size_t)t * F + i]; e[t] = 10 * std::log10(s / F + 1e-12); }
        int at = 0; for (int t = 1; t < rows2; ++t) if (e[t] > e[at] + 1) at = t;
        double sx = 0, sy = 0, sxx = 0, sxy = 0; int c = 0; for (int t = at; t < rows2 && e[t] > e[at] - 36; ++t) { const double u = (double)(t - at) * F / sr; sx += u; sy += e[t]; sxx += u * u; sxy += u * e[t]; ++c; }
        const double den = c * sxx - sx * sx, slope = c >= 4 && den > 0 ? (c * sxy - sx * sy) / den : -400; m.swell = (float)std::clamp((double)at * F / sr, .004, 1.5); m.fade = (float)std::clamp(slope < -4 ? 60 / -slope : 12., .08, 12.);
    }
    const auto k2 = part(best, BodyModel::kBreath, BodyModel::kStrike, false); m.breath = (float)std::clamp(k2.first / std::max(modal, 1e-6), .02, 1.2);
    return m;
}

// The body of one note. Runs after the note's loudness envelope, so it keeps ringing when the key is let go.
class Body {
public:
    static constexpr int kModes = BodyModel::kModes;
    void reset() { std::memset(re, 0, sizeof re); std::memset(im, 0, sizeof im); knockAt = kEnd; hit = 0; hitLen = 0; for (Grain& g : grains) g.left = 0; pitch = -1; alive = 0; }
    bool ringing() const { return alive > 2e-5f; }

    // A strike: harder is shorter and brighter, and no two are the same.
    void strike(const BodyModel& m, float hard, Rng& r, double sr) {
        const float ms = 1.7f * std::exp2(-4.2f * std::clamp(hard, 0.f, 1.f)) * (1 + 1.5f * m.held); hitLen = std::max(2, (int)(ms * .001f * (float)sr)); hit = hitLen;
        knockAt = m.modes ? 0 : kEnd; knockRate = BodyModel::kRate / (float)sr * (1 + .05f * r.bi()); knockDark = 1 - std::exp(-6.2832f * std::min(900 * std::exp2(4.6f * hard), .45f * (float)sr) / (float)sr); knockLp = 0;
        for (int k = 0; k < kModes; ++k) { touch[k] = 1 + .22f * r.bi(); }
        since = 0; fresh = true;
    }

    // `drive` is the note in mono with its loudness envelope; adds the body to L and R.
    void process(const BodyModel& m, const float* drive, float* L, float* R, int n, float hz, double sr, float body, float strikeAmt, float grain, float loud, float damp, Rng& r) {
        if (!m.modes) return;
        if (&m != from) { from = &m; fresh = true; for (float& t : touch) if (t == 0) t = 1; } // another recording was chosen
        if (hz != pitch || damp != damped || fresh) tune(m, hz, sr, damp);
        alignas(16) float in[kStepMax2], hitIn[kStepMax2], direct[2][kStepMax2]; float most = 0;
        const float hitGain = strikeAmt * (1 - .85f * m.held) * 2.f / std::max(2, hitLen) * .95f, knockGain = strikeAmt * m.knock * .9f;
        since += n / (float)sr; wash *= damp < 90 ? std::exp(-6.9078f * n / (damp * (float)sr)) : 1; if (since <= n / (float)sr) wash = strikeAmt; // a struck source keeps its own time, a blown one the player's
        const float air = m.held * loud + (1 - m.held) * wash * (since < m.swell ? (.25f + .75f * since / m.swell) : std::exp(-6.9078f * (since - m.swell) / m.fade));
        if (grain > 0 && air > 1e-4f) while (grainIn < n) { for (Grain& g : grains) if (g.left <= 0) { // small pieces of the recording, each from another place
                const float ms = 22 + 70 * (.5f + .5f * r.bi()); g.len = g.left = (int)(ms * .001f * (float)sr); g.rate = BodyModel::kRate / (float)sr * (1 + .12f * r.bi()); const float room = BodyModel::kBreath - g.len * g.rate - 4; g.at = BodyModel::kStrike + std::max(0.f, room) * (.5f + .499f * r.bi()); g.pan = .5f + .42f * r.bi(); g.gain = .7f + .3f * r.bi(); g.wait = grainIn; break; }
            grainIn += (int)((.010f + .012f * (1 + r.bi())) * (float)sr); }
        grainIn -= n;
        for (int i = 0; i < n; ++i) {
            float k = 0; if (knockAt < kEnd) { const int a = (int)knockAt; const float f = knockAt - a; const float v = table()[m.noise[a]] + (table()[m.noise[a + 1]] - table()[m.noise[a]]) * f; knockLp += (v - knockLp) * knockDark; k = knockLp * knockGain; knockAt += knockRate; }
            float gl = 0, gr = 0; if (grain > 0) for (Grain& g : grains) { if (g.wait > 0) { --g.wait; continue; } if (g.left <= 0) continue; const float p = (float)g.left / g.len, w = 4 * p * (1 - p); const int a = (int)g.at; const float f = g.at - a, v = (table()[m.noise[a]] + (table()[m.noise[std::min(a + 1, BodyModel::kNoise - 1)]] - table()[m.noise[a]]) * f) * w * w * g.gain; gl += v * (1 - g.pan); gr += v * g.pan; g.at += g.rate; --g.left; }
            const float gg = grain * air * m.breath * 1.8f; gl *= gg; gr *= gg;
            in[i] = drive[i] + (gl + gr) * 1.4f + k * .5f; direct[0][i] = k * .5f + gl; direct[1][i] = k * .5f + gr;
            float h = 0; if (hit > 0) { const float p = 1 - (float)hit / hitLen; h = (1 - std::cos(6.2831853f * p)) * .5f; --hit; } hitIn[i] = h * hitGain;
        }
        alignas(16) float sl[kStepMax2 * 4] = {}, sr2[kStepMax2 * 4] = {};
        for (int k = 0; k < m.modes; k += 4) {
            F4 a = F4::load(re + k), b = F4::load(im + k); const F4 c = F4::load(cr + k), s = F4::load(ci + k), d = F4::load(gDrive + k), q = F4::load(gHit + k), pl = F4::load(panL + k), pr = F4::load(panR + k);
            for (int i = 0; i < n; ++i) { const F4 na = a * c - b * s + F4(in[i]) * d, nb = a * s + b * c + F4(hitIn[i]) * q; a = na; b = nb; const F4 y = a + b; (F4::load(sl + 4 * i) + y * pl).store(sl + 4 * i); (F4::load(sr2 + 4 * i) + y * pr).store(sr2 + 4 * i); }
            a.store(re + k); b.store(im + k);
        }
        for (int i = 0; i < n; ++i) { const float l = sl[4 * i] + sl[4 * i + 1] + sl[4 * i + 2] + sl[4 * i + 3] + direct[0][i], q = sr2[4 * i] + sr2[4 * i + 1] + sr2[4 * i + 2] + sr2[4 * i + 3] + direct[1][i]; L[i] += l * body; R[i] += q * body; most = std::max(most, std::fabs(l) + std::fabs(q)); }
        alive = std::max(most * body, alive * .9f);
    }
    static constexpr int kStepMax2 = 16;

private:
    static constexpr float kEnd = BodyModel::kStrike - 2;
    static const float* table() { static const struct T { float v[256]; T() { for (int i = 0; i < 256; ++i) v[i] = BodyModel::unpack((uint8_t)i); } } t; return t.v; }
    void tune(const BodyModel& m, float hz, double sr, float damp) {
        pitch = hz; damped = damp;
        for (int k = 0; k < m.modes; ++k) {
            const float f = hz * m.ratio[k], w = 6.2831853f * f / (float)sr, ok = f < .42f * (float)sr ? 1.f : f < .47f * (float)sr ? (.47f * (float)sr - f) / (.05f * (float)sr) : 0.f;
            // smaller bodies ring shorter, higher ones more so; a let-go key lays a hand on it
            const float ring = std::min(m.ring[k] * std::clamp(std::sqrt(261.6f / std::max(hz, 20.f)), .35f, 2.5f), damp), z = std::exp(-6.9078f / (std::max(ring, .012f) * (float)sr));
            cr[k] = z * std::cos(w); ci[k] = z * std::sin(w);
            if (fresh) { const float side = k < 2 ? 0 : (k & 1 ? 1.f : -1.f) * std::min(.62f, .1f * k); panL[k] = std::sqrt(.5f * (1 - side)) * 1.15f; panR[k] = std::sqrt(.5f * (1 + side)) * 1.15f; }
            gDrive[k] = ok * m.gain[k] * touch[k] * std::clamp(m.ratio[k], .5f, 14.f) * 2.1f * (1 - z) * (m.held > .5f ? 1.f : 1.6f); // the recording's balance, whatever the synth's
            gHit[k] = ok * m.gain[k] * touch[k];
        }
        for (int k = m.modes; k < (m.modes + 3) / 4 * 4; ++k) cr[k] = ci[k] = gDrive[k] = gHit[k] = panL[k] = panR[k] = re[k] = im[k] = 0;
        fresh = false;
    }
    struct Grain { float at = 0, rate = 1, pan = .5f, gain = 1; int left = 0, len = 1, wait = 0; };
    alignas(16) float re[kModes] = {}, im[kModes] = {}, cr[kModes] = {}, ci[kModes] = {}, gDrive[kModes] = {}, gHit[kModes] = {}, panL[kModes] = {}, panR[kModes] = {};
    float touch[kModes] = {}, pitch = -1, damped = 0, alive = 0, knockAt = kEnd, knockRate = .5f, knockDark = 1, knockLp = 0, since = 99, wash = 0; int hit = 0, hitLen = 0, grainIn = 0; bool fresh = true; Grain grains[4]; const BodyModel* from = nullptr;
};

} // namespace engine
