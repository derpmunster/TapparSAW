// Body: the physical side of Morph. A recording is taken apart into
//   - modes: the pitches its source rings at, how loud each one is and how long it lasts,
//   - grains: what is left when those are removed, the knock of the attack and the breath, bow or buzz after it.
//   - tone colour: the shape of its spectrum, which a voice, a string or a horn keeps from note to note.
// Each note then gets its own body. A strike sets the modes ringing, or the synth keeps them singing, and small grains of
// the recording keep them alive. This is modal synthesis, with the recording itself as the player's hand.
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

constexpr int kBands = 24; // tone colour is told in steps of about a third of an octave
inline float bandHz(int b) { return 90 * std::pow(11000.f / 90, b / (kBands - 1.f)); }

struct BodyModel {
    static constexpr int kModes = 32, kStrike = 6144, kBreath = 8192, kNoise = kStrike + kBreath; // samples at kRate
    static constexpr float kRate = 22050;
    int modes = 0;                                          // 0: the recording had nothing that rings
    float held = 0;                                         // 0: struck and left alone, 1: blown or bowed all the way
    float knock = 0, breath = 0;                            // loudness of the two noise parts against the modes
    float swell = .01f, fade = .3f;                         // struck: seconds until the noise is at its fullest, and to fall 60 dB after that
    float ratio[kModes] = {}, gain[kModes] = {}, ring[kModes] = {}; // times the note's pitch, level (squares add to 1), seconds to fall 60 dB
    float ref = 261.6f, tone[kBands] = {};                  // the pitch it was recorded at, and its spectrum's outline in dB; only for sources that are blown or bowed
    float hit = 1, sing = 1;                                // bring a strike, and a body driven by the synth, to the synth's loudness; worked out by calibrate(), not saved
    std::array<uint8_t, kNoise> noise{};                    // strike, then breath, 8 bits each
    static uint8_t pack(float x) { const float a = std::min(1.f, std::fabs(x)); const int v = (int)std::lround(std::log1p(255 * a) / 5.5451774f * 127); return (uint8_t)(x < 0 ? 128 + v : v); }
    static float unpack(uint8_t b) { const float a = std::expm1((b & 127) / 127.f * 5.5451774f) / 255; return b & 128 ? -a : a; }
};

namespace bodyscan {
using Cx = std::complex<double>;
inline double window(size_t i, size_t n) { const double p = 6.283185307179586 * i / n; return .35875 - .48829 * std::cos(p) + .14128 * std::cos(2 * p) - .01168 * std::cos(3 * p); } // Blackman-Harris: no skirts to mistake for modes

// Pitch of one frame in Hz, or 0. `sure` is how periodic it is, 0..1. Deeper than 55 Hz, down to a piano's lowest key, it looks only when nothing above repeats itself.
inline double pitchAt(const std::vector<float>& x, size_t from, double sr, double& sure) {
    const int W = (int)(sr * .035), lo = (int)(sr / 1400), hi = (int)(sr / 55); sure = 0; if (from + W + hi >= x.size()) return 0;
    const int deep = std::max(hi, (int)std::min(sr / 27, (double)(x.size() - from - W - 1))); std::vector<double> d(deep + 2, 1.); double run = 0, best = 1; int at = 0;
    auto look = [&](int a, int b, int from2) { for (int t = a; t <= b; ++t) { double s = 0; for (int i = 0; i < W; i += 2) { const double q = x[from + i] - x[from + i + t]; s += q * q; } run += s; d[t] = run > 0 ? s * t / run : 1; }
        for (int t = from2; t < b; ++t) if (d[t] < .16 && d[t] <= d[t - 1] && d[t] <= d[t + 1]) { best = d[t]; at = t; return; } };
    look(1, hi, std::max(2, lo)); if (!at) look(hi + 1, deep, hi);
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
// `blown` is for sources known to be blown or bowed, whatever the recording looks like; `given` is the pitch in Hz, where it is known.
inline BodyModel analyseBody(const float* in, size_t count, double rate, bool blown = false, double given = 0) {
    using namespace bodyscan; BodyModel m;
    if (rate < 8000 || count < (size_t)(rate * .04)) return m;
    float peak = 0; for (size_t i = 0; i < count; ++i) if (std::isfinite(in[i])) peak = std::max(peak, std::fabs(in[i]));
    if (peak < 1e-4f) return m;
    size_t start = 0; while (start < count && !(std::fabs(in[start]) > peak * .04f)) ++start; start = start > (size_t)(rate * .003) ? start - (size_t)(rate * .003) : 0;
    const double sr = 44100; size_t len = std::min((size_t)((count - start) / rate * sr), (size_t)(sr * 8)); // eight seconds tell everything
    std::vector<float> src(count - start), x(len); for (size_t i = 0; i < src.size(); ++i) src[i] = std::isfinite(in[start + i]) ? in[start + i] / peak : 0;
    if (rate > sr * 1.02) { const float a = (float)(1 - std::exp(-6.2832 * 18000 / rate)); float z = 0, y = 0; for (float& v : src) { z += (v - z) * a; y += (z - y) * a; v = y; } }
    for (size_t i = 0; i < len; ++i) x[i] = lookup(src, i * rate / sr);
    { // a phrase or a loop holds several sounds: the body is taken from the fullest one, not from all of them at once
        const int F = 441; const int rows = (int)(len / F); std::vector<double> e(rows); double most = 1e-9; for (int t = 0; t < rows; ++t) { double s = 0; for (int i = 0; i < F; ++i) s += x[(size_t)t * F + i] * x[(size_t)t * F + i]; most = std::max(most, e[t] = s); }
        std::vector<int> cut; double low = 0, lift = 1e9; for (int t = 0; t < rows; ++t) { if (cut.empty()) { if (e[t] > most * .003) { cut.push_back(t); low = e[t]; lift = e[t]; } continue; } low = std::max(low * .97, e[t]);
            lift = std::min(lift, std::max({e[t], e[t - 1], e[std::max(t - 2, cut.back())]}) + most * 1e-6); // three rows in a row: a deep note is quiet between any two of its swings, too
            if (e[t] > lift * 25 && e[t] > most * .02 && t - cut.back() > 8) { int at = t; while (at > cut.back() + 1 && e[at - 1] < e[at] * .7) --at; cut.push_back(at); lift = e[t]; } } // 14 dB up from the quietest moment since the last one
        if (cut.size() > 1 && !blown) { cut.push_back(rows); int best = 0; double top2 = -1; for (size_t k = 0; k + 1 < cut.size(); ++k) { double s = 0; for (int t = cut[k]; t < cut[k + 1]; ++t) s += e[t]; if (cut[k + 1] - cut[k] >= 6 && s > top2) top2 = s, best = (int)k; }
            const size_t a = (size_t)cut[best] * F, b = std::min(len, (size_t)cut[best + 1] * F); if (top2 > 0 && b > a + 2646) { x.erase(x.begin() + (long)b, x.end()); x.erase(x.begin(), x.begin() + (long)a); } }
    }

    len = x.size();
    // 1. pitch over time, where it is clear
    const int hop = 882; std::vector<double> f0, sure; std::vector<double> loud;
    for (size_t t = 0; t + 2500 < len; t += hop) { double s, e = 0; const double f = pitchAt(x, t, sr, s); for (int i = 0; i < hop; ++i) e += x[t + i] * x[t + i]; f0.push_back(f); sure.push_back(s); loud.push_back(e); }
    double top = 1e-12; for (double e : loud) top = std::max(top, e);
    std::vector<std::pair<double, double>> clear; double total = 0, good = 0; for (size_t i = 0; i < f0.size(); ++i) if (loud[i] > top * 1e-3) { const double w = std::sqrt(loud[i]); total += w; if (f0[i] > 0 && sure[i] > .8) { good += w; clear.push_back({f0[i], w}); } }
    double ref = 0; bool pitched = total > 0 && good > .6 * total && clear.size() >= 3; double sway = 0;
    if (pitched) { std::sort(clear.begin(), clear.end()); auto at = [&](double part) { double w = 0; for (auto& c : clear) if ((w += c.second) >= part * good) return c.first; return clear.back().first; }; ref = at(.5); sway = 1200 * std::log2(at(.9) / at(.1)); } // the loud moments count most
    // 2. a note that bends or shivers is straightened first, so its partials stand still
    auto focus = [&](const std::vector<float>& v) { // how sharp the lines of one long spectrum are
        size_t N = 2048; while (N * 2 <= v.size() && N < 131072) N *= 2; std::vector<Cx> g(N); for (size_t i = 0; i < N; ++i) g[i] = i < v.size() ? v[i] * window(i, N) : 0.; fft(g, false);
        double two = 0, four = 0; for (size_t k = 1; k < N / 2; ++k) { const double e = std::norm(g[k]); two += e; four += e * e; } return four / (two * two + 1e-30); };
    if (pitched && sway > 12 && sway < 2600) {
        std::vector<double> r(f0.size(), 1.); size_t mid = 0; double off = 9, last = 1; auto known = [&](size_t i) { return f0[i] > 0 && sure[i] > .75 && loud[i] > top * 1e-4; };
        for (size_t i = 0; i < f0.size(); ++i) if (known(i) && std::fabs(std::log2(f0[i] / ref)) < off) off = std::fabs(std::log2(f0[i] / ref)), mid = i;
        auto walk = [&](size_t i) { if (known(i)) { double q = f0[i] / ref; while (q > last * 1.6) q /= 2; while (q < last / 1.6) q *= 2; last = q; } r[i] = last; }; // a jump of an octave is a mistake, a slow fall of one is not
        for (size_t i = mid; i < f0.size(); ++i) walk(i); last = 1; for (size_t i = mid + 1; i-- > 0;) walk(i); // from where it stands on its note, both ways
        std::vector<double> sm(r); for (size_t i = 1; i + 1 < r.size(); ++i) sm[i] = .25 * r[i - 1] + .5 * r[i] + .25 * r[i + 1];
        const double late = .0175 * sr + .5 * sr / ref; // a frame tells the pitch of its middle, not of its start
        std::vector<float> y; y.reserve(len); for (double at = 0; at < (double)len - 2 && y.size() < len; ) { y.push_back(lookup(x, at)); const double c = std::max(0., (at - late) / hop); const size_t i = std::min((size_t)c, sm.size() - 1), j = std::min(i + 1, sm.size() - 1); at += 1 / std::clamp(sm[i] + (sm[j] - sm[i]) * (c - i), .2, 5.); }
        if (focus(y) > .85 * focus(x)) x.swap(y); // a chord or a bell can look as if it moved: then it stays as it is
    }
    const size_t n = x.size(); if (n < 2048) return m;
    bool falls = false; { // loud at once and quieter ever after: struck, however long it rings
        const size_t F = 1764; const int rows = (int)(n / F); std::vector<double> e(std::max(rows, 1), 0.); int at = 0; for (int t = 0; t < rows; ++t) { for (size_t i = 0; i < F; ++i) e[t] += x[t * F + i] * x[t * F + i]; if (e[t] > e[at]) at = t; }
        if (rows > 6 && at <= 4) { double mid = 0, late = 0; const int a = at + (rows - at) / 3, b = at + (rows - at) * 2 / 3; for (int t = a; t < b; ++t) mid += e[t] / (b - a); for (int t = b; t < rows; ++t) late += e[t] / (rows - b); falls = mid < e[at] * .5 && late < mid * .7; } }

    // 3. modes: the peaks of a fine spectrum, held at their loudest
    size_t N = 16384; while (N > n * 2 && N > 2048) N >>= 1; const size_t half = N / 2; std::vector<double> mag(half, 0.); std::vector<Cx> f(N);
    double wsum = 0; for (size_t i = 0; i < N; ++i) wsum += window(i, N); const size_t step = N / 4, frames = n > N ? (n - N) / step + 1 : 1;
    for (size_t t = 0; t < std::min<size_t>(frames, 60); ++t) { for (size_t i = 0; i < N; ++i) { const size_t k = t * step + i; f[i] = k < n ? x[k] * window(i, N) : 0.; } fft(f, false); for (size_t k = 1; k < half; ++k) mag[k] = std::max(mag[k], 2 * std::abs(f[k]) / wsum); }
    const double bin = sr / N; std::vector<Peak> found; const double least = ref > 0 ? std::min(45., ref * .8) : 45; double big = 0; for (size_t k = 2; k < half; ++k) if (k * bin > least && k * bin < 14000) big = std::max(big, mag[k]);
    if (big <= 0) return m;
    std::vector<double> calm(half); { const int w = (int)std::max(12., 60 / bin); std::vector<double> q; for (size_t k = 0; k < half; k += 4) { q.clear(); for (long j = (long)k - w * 2; j <= (long)k + w * 2; j += 2) if (j > 0 && j < (long)half) q.push_back(mag[j]); std::nth_element(q.begin(), q.begin() + (long)q.size() / 2, q.end()); for (size_t j = k; j < std::min(k + 4, half); ++j) calm[j] = q[q.size() / 2]; } }
    for (size_t k = 3; k + 3 < half; ++k) {
        const double hz = k * bin; if (hz < least || hz > 14000 || mag[k] < big * 1.2e-3 || mag[k] <= mag[k - 1] || mag[k] < mag[k + 1] || mag[k] < mag[k - 2] || mag[k] < mag[k + 2] || mag[k] < calm[k] * 3.2) continue;
        { double left = mag[k], right = mag[k]; for (size_t j = k; j-- > 1 && mag[j] <= mag[k] && k - j < 400;) left = std::min(left, mag[j]); for (size_t j = k + 1; j < half && mag[j] <= mag[k] && j - k < 400; ++j) right = std::min(right, mag[j]); if (mag[k] < 3 * std::max(left, right)) continue; } // ripples on a strong partial's skirt are not partials
        const double a = std::log(mag[k - 1] + 1e-12), b = std::log(mag[k]), c = std::log(mag[k + 1] + 1e-12), den = a - 2 * b + c, d = den < 0 ? std::clamp(.5 * (a - c) / den, -.5, .5) : 0;
        found.push_back({(k + d) * bin, std::exp(b - .25 * (a - c) * d), 0});
    }
    auto has = [&](int m) { for (auto& p : found) if (p.amp > big * .008 && std::fabs(p.hz - m * ref) < std::max(.018 * m * ref, 1.2 * bin)) return true; return false; };
    if (pitched) for (int h = 1; h <= 3; ++h) if (!has(h)) { // those of a short, deep note are too wide to look like lines
        size_t at = 0; for (size_t k = std::max<size_t>(2, (size_t)(h * ref * .97 / bin)); k <= (size_t)(h * ref * 1.03 / bin) + 1 && k + 1 < half; ++k) if (mag[k] >= mag[k - 1] && mag[k] >= mag[k + 1] && (!at || mag[k] > mag[at])) at = k;
        if (at && mag[at] > big * .1) found.push_back({h * ref, mag[at], 0}); }
    if (found.empty()) return m;
    double loudest = 0, stand = 0; for (auto& p : found) loudest = std::max(loudest, p.amp); for (auto& p : found) if (p.amp > loudest * .1 && (!stand || p.hz < stand)) stand = p.hz; // the deepest of the loud partials
    // One note has its own partial, or, without its deepest ones, the fifth and the seventh. If it is too high to follow, all that is loud stands on whole multiples of the deepest partial.
    // The partials of a chord or a bell only share a beat far below: there the deepest one goes to the key, so that a chord rings on the note it stands on. High up it stays an octave or two above the key.
    if (pitched && !has(1) && !(has(5) && has(7))) { for (auto& p : found) pitched &= p.amp < loudest * .1 || std::fabs(p.hz / stand / std::round(p.hz / stand) - 1) < .018; ref = 0; }
    if (!ref) { // a deep string's first partial is often weak: its fifth and seventh tell of it
        auto heard = [&](double hz) { for (auto& p : found) if (p.amp > loudest * .03 && std::fabs(p.hz / hz - 1) < .008) return true; return false; };
        if (!pitched) for (auto& p : found) if (p.amp > loudest * .1) for (int h = 2; h <= 3; ++h) if (const double f = p.hz / h; f > 27 && f < stand && heard(5 * f) && heard(7 * f)) stand = f;
        ref = stand; while (ref > 1400) ref /= 2; }
    else { double best = 1e9, at = ref, amp = 0; for (auto& p : found) if (p.amp > big * .03 && std::fabs(std::log2(p.hz / ref)) < best) { best = std::fabs(std::log2(p.hz / ref)); at = p.hz; amp = p.amp; } if (best < .03 || (best < .08 && amp > big * .25)) ref = at; }
    if (pitched) { double w = 0, sum2 = 0; for (auto& p : found) { const double h = std::round(p.hz / ref); if (h < 1 || h > 8 || std::fabs(p.hz / ref / h - 1) > .022) continue; const double q = p.amp / (1 + .15 * h); sum2 += q * std::log2(p.hz / h); w += q; } if (w > 0) ref = std::exp2(sum2 / w); } // a plucked string starts sharp, so no single partial tells its pitch
    if (given > 0) ref = given;
    for (auto& p : found) p.score = p.amp * std::pow(std::max(p.hz, 100.) / 1000, .35);
    std::sort(found.begin(), found.end(), [](const Peak& a, const Peak& b) { return a.score > b.score; });
    std::vector<Peak> keep; for (auto& p : found) { bool skip = p.hz < ref * .24 || p.hz > ref * 40; for (auto& k : keep) { const double d = std::fabs(p.hz - k.hz); skip |= d < std::max(9., .012 * k.hz) || p.amp < k.amp * .5 * bin / d; } if (!skip) keep.push_back(p); if ((int)keep.size() == BodyModel::kModes) break; }
    if (keep.empty()) return m;
    std::sort(keep.begin(), keep.end(), [](const Peak& a, const Peak& b) { return a.hz < b.hz; });

    // 4. how each mode starts and fades
    const int hop2 = 441;
    const int rows = (int)((n - 1) / hop2); double energy = 0, heldE = 0; m.modes = (int)keep.size(); std::vector<double> first(keep.size());
    for (size_t k = 0; k < keep.size(); ++k) {
        double room = 1e9; for (size_t j = 0; j < keep.size(); ++j) if (j != k) room = std::min(room, std::fabs(keep[j].hz - keep[k].hz)); const int win = (int)std::clamp(2.6 * sr / room, 2048., 11025.); std::vector<double> w2(win); double ws = 0; for (int i = 0; i < win; ++i) ws += w2[i] = .5 - .5 * std::cos(6.283185307 * i / win);
        std::vector<double> db(rows); double mx = -200; int at = 0; const Cx turn = std::polar(1., -6.283185307179586 * keep[k].hz / sr);
        for (int t = 0; t < rows; ++t) { Cx s = 0, ph = 1; const long o = (long)t * hop2 - win / 4; for (int i = 0; i < win; ++i, ph *= turn) { const long q = o + i; if (q >= 0 && q < (long)n) s += (double)x[q] * w2[i] * ph; } db[t] = 20 * std::log10(2 * std::abs(s) / ws + 1e-9); if (db[t] > mx) mx = db[t], at = t; }
        double sx = 0, sy = 0, sxx = 0, sxy = 0; int c = 0; for (int t = at; t < rows && db[t] > mx - 42 && db[t] > -85; ++t) { const double u = (double)(t - at) * hop2 / sr; sx += u; sy += db[t]; sxx += u * u; sxy += u * db[t]; ++c; }
        const double den = c * sxx - sx * sx, slope = c >= 4 && den > 0 ? (c * sxy - sx * sy) / den : -1200; // dB per second
        double ring = slope < -5 ? std::min(60 / -slope, 14.) : 99; if (c < 4) ring = std::max(.03, 1.4 * c * hop2 / sr);
        const double a = std::pow(10., mx / 20), late = (double)at * hop2 / sr; first[k] = a; const bool on = !falls && (ring > 14 || (late > .35 && ring > 2.5)); energy += a * a; if (on) heldE += a * a;
        m.ratio[k] = (float)(keep[k].hz / ref); m.ring[k] = on ? -1.f : (float)std::clamp(ring, .03, 14.);
    }
    m.held = (float)(heldE / std::max(energy, 1e-12)); m.held = blown ? 1 : falls ? std::min(m.held, .4f) : m.held > .5f ? std::min(1.f, .5f + m.held * .5f) : m.held;
    for (int k = 0; k < m.modes; ++k) { m.gain[k] = (float)(first[k] / std::sqrt(std::max(energy, 1e-12))); const float breathing = .34f / std::sqrt(std::max(.5f, m.ratio[k])); if (m.ring[k] < 0 || m.held > .5f) m.ring[k] = breathing; } // a blown or bowed body follows the player at once

    { double w = 0; for (int k = 0; k < m.modes; ++k) w += first[k] * first[k] / std::max(energy, 1e-12) * m.ring[k]; const float most = (float)std::max(.08, std::min(2.2 * w, 2.5 * n / sr)); for (int k = 0; k < m.modes; ++k) m.ring[k] = std::min(m.ring[k], most); } // faint modes are hard to time; none outlasts the rest by far
    std::vector<std::pair<double, double>> outline; // spectrum of a held source: log2 of frequency, dB
    if (pitched && m.held > .5f) { // a steady tone has exact harmonics. Each one's energy is gathered from around its place, so a section of players counts like one
        const size_t W = 8192; std::vector<double> pw(W / 2, 0.); std::vector<Cx> g(W); double most = 0; std::vector<double> rowE; const size_t hopW = W / 2; for (size_t t = 0; t + W <= n || t == 0; t += hopW) { double e = 0; for (size_t i = 0; i < W; i += 4) { const double v = t + i < n ? x[t + i] : 0; e += v * v; } rowE.push_back(e); most = std::max(most, e); if (t + W > n) break; }
        for (size_t r = 0; r < rowE.size(); ++r) { if (rowE[r] < most * .1) continue; for (size_t i = 0; i < W; ++i) { const size_t q = r * hopW + i; g[i] = q < n ? x[q] * (.5 - .5 * std::cos(6.283185307179586 * i / W)) : 0.; } fft(g, false); for (size_t k = 1; k < W / 2; ++k) pw[k] += std::norm(g[k]); }
        const double bw = sr / W; double sum[kMostHarmonics + 1] = {}, all = 0; int last = 0;
        for (int h = 1; h <= kMostHarmonics && h * ref < 15000; ++h) { const double c = h * ref, w = std::max(3 * bw, std::min(.022 * c, .3 * ref)); double in = 0, floor2 = 0; int ni = 0, nf = 0; for (int k = std::max(1, (int)((c - .5 * ref) / bw)); k < (int)(W / 2) && k * bw < c + .5 * ref; ++k) { const double d = std::fabs(k * bw - c); if (d <= w) in += pw[k], ++ni; else if (d > std::max(w * 1.5, .3 * ref)) floor2 += pw[k], ++nf; } if (nf) in = std::max(0., in - floor2 / nf * ni); sum[h] = in; all += in; }
        int q = 0; for (int h = 1; h <= kMostHarmonics && all > 0; ++h) if (sum[h] > all * 2e-7 && q < BodyModel::kModes) { m.ratio[q] = (float)h; m.gain[q] = (float)std::sqrt(sum[h] / all); m.ring[q++] = .34f / std::sqrt((float)h); last = h; outline.push_back({std::log2(h * ref), 10 * std::log10(sum[h] / all)}); }
        (void)last; if (q) { m.modes = q; for (int k = q; k < BodyModel::kModes; ++k) m.ratio[k] = m.gain[k] = m.ring[k] = 0; double kept = 0; for (int k = 0; k < q; ++k) kept += m.gain[k] * m.gain[k]; for (int k = 0; k < q; ++k) m.gain[k] /= (float)std::sqrt(kept); } // more harmonics than modes: the kept ones carry it all
    }

    m.ref = (float)ref;
    if (m.held > .5f) { // the outline of the spectrum, drawn through its loudest partials
        std::vector<std::pair<double, double>>& top = outline; if (top.empty()) for (auto& p : found) { if (p.amp < big * 1.5e-3) continue; bool under = false; for (auto& q : found) under |= q.amp > p.amp * 1.4 && std::fabs(std::log2(q.hz / p.hz)) < .16; if (!under) top.push_back({std::log2(p.hz), 20 * std::log10(p.amp)}); }
        std::sort(top.begin(), top.end());
        for (int b = 0; b < kBands && !top.empty(); ++b) { const double at = std::log2((double)bandHz(b)); size_t i = 0; while (i < top.size() && top[i].first < at) ++i;
            m.tone[b] = (float)(i == 0 ? top[0].second : i == top.size() ? top.back().second - 12 * (at - top.back().first) : top[i - 1].second + (top[i].second - top[i - 1].second) * (at - top[i - 1].first) / (top[i].first - top[i - 1].first)); }
        const float most = *std::max_element(m.tone, m.tone + kBands); for (float& t : m.tone) t = std::max(t - most, -60.f);
        if (!pitched) { // breath, growls, speech: no pitch to follow, so the body is given plain harmonics in the recording's tone colour and stays in tune
            m.ref = 130.8f; m.modes = 28; double all = 0; for (int k = 0; k < 28; ++k) { const float at = std::clamp(std::log2(m.ref * (k + 1) / 90) * ((kBands - 1) / 6.9334f), 0.f, kBands - 1.001f); const int i = (int)at; const double a = std::pow(10., (m.tone[i] + (m.tone[i + 1] - m.tone[i]) * (at - i)) / 20) / std::sqrt(k + 1.); m.ratio[k] = (float)(k + 1); m.gain[k] = (float)a; m.ring[k] = .34f / std::sqrt(k + 1.f); all += a * a; }
            for (int k = 0; k < 28; ++k) m.gain[k] /= (float)std::sqrt(all); }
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
    static float strikeMs(const BodyModel& m, float hard) { return 1.7f * std::exp2(-4.2f * std::clamp(hard, 0.f, 1.f)) * (1 + 1.5f * m.held); }
    void strike(const BodyModel& m, float hard, Rng& r, double sr) {
        const float ms = strikeMs(m, hard); hitLen = std::max(2, (int)(ms * .001f * (float)sr)); hit = hitLen;
        knockAt = m.modes ? 0 : kEnd; knockRate = BodyModel::kRate / (float)sr * (1 + .05f * r.bi()); knockDark = 1 - std::exp(-6.2832f * std::min(900 * std::exp2(4.6f * hard), .45f * (float)sr) / (float)sr); knockLp = 0;
        for (int k = 0; k < kModes; ++k) touch[k] = 1 + .22f * r.bi() * (1 - m.gain[k] * m.gain[k]); // the tone varies, the loudness does not
        since = 0; fresh = true;
    }

    // `drive` is the note in mono with its loudness envelope; adds the body to L and R. `strikes` goes from 0, the synth keeps
    // the body singing, to 1, it is struck and left alone. `shift` moves the tone colour of blown and bowed sources, in semitones.
    void process(const BodyModel& m, const float* drive, float* L, float* R, int n, float hz, double sr, float body, float strikes, float grain, float loud, float damp, float shift, Rng& r) {
        if (!m.modes) return;
        if (&m != from) { from = &m; fresh = true; for (float& t : touch) if (t == 0) t = 1; } // another recording was chosen
        if (hz != pitch || damp != damped || shift != shifted || strikes != struckBy || fresh) tune(m, hz, sr, damp, shift, strikes);
        const float strikeAmt = std::sin(1.5707963f * strikes) * m.hit, push = std::cos(1.5707963f * strikes) * m.sing;
        alignas(16) float in[kStepMax2], hitIn[kStepMax2], direct[2][kStepMax2]; float most = 0;
        const float hitGain = strikeAmt * (1 - .5f * m.held) * 2.f / std::max(2, hitLen) * .95f, knockGain = strikeAmt * m.knock * .9f;
        since += n / (float)sr; wash *= damp < 90 ? std::exp(-6.9078f * n / (damp * (float)sr)) : 1; if (since <= n / (float)sr) wash = strikeAmt; // a struck source keeps its own time, a blown one the player's
        const float air = m.held * loud * std::max(push, .5f * m.sing) + (1 - m.held) * wash * (since < m.swell ? (.25f + .75f * since / m.swell) : std::exp(-6.9078f * (since - m.swell) / m.fade));
        if (grain > 0 && air > 1e-4f) while (grainIn < n) { for (Grain& g : grains) if (g.left <= 0) { // small pieces of the recording, each from another place
                const float ms = 22 + 70 * (.5f + .5f * r.bi()); g.len = g.left = (int)(ms * .001f * (float)sr); g.rate = BodyModel::kRate / (float)sr * (1 + .12f * r.bi()); const float room = BodyModel::kBreath - g.len * g.rate - 4; g.at = BodyModel::kStrike + std::max(0.f, room) * (.5f + .499f * r.bi()); g.pan = .5f + .42f * r.bi(); g.gain = .7f + .3f * r.bi(); g.wait = grainIn; break; }
            grainIn += (int)((.010f + .012f * (1 + r.bi())) * (float)sr); }
        grainIn -= n; const bool struck = hit > 0;
        for (int i = 0; i < n; ++i) {
            float k = 0; if (knockAt < kEnd) { const int a = (int)knockAt; const float f = knockAt - a; const float v = table()[m.noise[a]] + (table()[m.noise[a + 1]] - table()[m.noise[a]]) * f; knockLp += (v - knockLp) * knockDark; k = knockLp * knockGain; knockAt += knockRate; }
            float gl = 0, gr = 0; if (grain > 0) for (Grain& g : grains) { if (g.wait > 0) { --g.wait; continue; } if (g.left <= 0) continue; const float p = (float)g.left / g.len, w = 4 * p * (1 - p); const int a = (int)g.at; const float f = g.at - a, v = (table()[m.noise[a]] + (table()[m.noise[std::min(a + 1, BodyModel::kNoise - 1)]] - table()[m.noise[a]]) * f) * w * w * g.gain; gl += v * (1 - g.pan); gr += v * g.pan; g.at += g.rate; --g.left; }
            const float gg = grain * air * m.breath * 1.8f; gl *= gg; gr *= gg;
            in[i] = drive[i] * push + (gl + gr) * 1.4f + k * .5f; direct[0][i] = k * .5f + gl; direct[1][i] = k * .5f + gr;
            float h = 0; if (hit > 0) { const float p = 1 - (float)hit / hitLen; h = (1 - std::cos(6.2831853f * p)) * .5f; --hit; } hitIn[i] = h * hitGain;
        }
        F4 left[kStepMax2] = {}, right[kStepMax2] = {}; alignas(16) float sl[kStepMax2], sr2[kStepMax2];
        for (int k = 0; k < m.modes; k += 8) if (k + 4 < m.modes) sing<F8>(k, in, struck ? hitIn : nullptr, left, right, n); else sing<F4>(k, in, struck ? hitIn : nullptr, left, right, n);
        across(left, sl, n); across(right, sr2, n);
        for (int i = 0; i < n; ++i) { const float l = sl[i] + direct[0][i], q = sr2[i] + direct[1][i]; L[i] += l * body; R[i] += q * body; most = std::max(most, std::fabs(l) + std::fabs(q)); }
        alive = std::max(most * body, alive * .9f);
    }
    static constexpr int kStepMax2 = 16;

private:
    static constexpr float kEnd = BodyModel::kStrike - 2;
    static const float* table() { static const struct T { float v[256]; T() { for (int i = 0; i < 256; ++i) v[i] = BodyModel::unpack((uint8_t)i); } } t; return t.v; }
    // Four or eight modes side by side, since each sample waits for the one before: driven by `in`, struck by `hits` if there are any.
    template <class V> void sing(int k, const float* in, const float* hits, F4* left, F4* right, int n) {
        V a = V::load(re + k), b = V::load(im + k); const V c = V::load(cr + k), s = V::load(ci + k), d = V::load(gDrive + k), q = V::load(gHit + k), q2 = V::load(gHit2 + k), pl = V::load(panL + k), pr = V::load(panR + k);
        for (int i = 0; i < n; ++i) { V na = a * c - b * s + V(in[i]) * d, nb = a * s + b * c; if (hits) { na = na + V(hits[i]) * q2; nb = nb + V(hits[i]) * q; } a = na; b = nb; const V y = a + b; addTo(left[i], y * pl); addTo(right[i], y * pr); }
        a.store(re + k); b.store(im + k);
    }
    static float toneAt(const BodyModel& m, float hz) { const float at = std::clamp(std::log2(std::max(hz, 20.f) / 90) * ((kBands - 1) / 6.9334f), 0.f, kBands - 1.001f); const int i = (int)at; return m.tone[i] + (m.tone[i + 1] - m.tone[i]) * (at - i); }
    // A voice, a horn or a string keeps its tone colour when the note changes: partials that move to another place in the spectrum take the loudness that belongs there.
    void colour(const BodyModel& m, float hz, float shift) {
        coloured = hz; colourShift = shift; const bool on = m.held > .5f; float was = 0, now = 0; const float s = std::exp2(-shift / 12);
        for (int k = 0; k < m.modes; ++k) { const float d = on ? std::clamp(.8f * (toneAt(m, hz * m.ratio[k] * s) - toneAt(m, m.ref * m.ratio[k])), -24.f, 24.f) : 0; form[k] = std::exp2(d / 6.0206f); was += m.gain[k] * m.gain[k]; now += m.gain[k] * m.gain[k] * form[k] * form[k]; }
        if (on && now > 0) { const float g = std::sqrt(was / now); for (int k = 0; k < m.modes; ++k) form[k] *= g; }
    }
    void tune(const BodyModel& m, float hz, double sr, float damp, float shift, float strikes) {
        if (fresh || shift != colourShift || std::fabs(hz / coloured - 1) > .01f) colour(m, hz, shift);
        pitch = hz; damped = damp; shifted = shift; struckBy = strikes;
        for (int k = 0; k < m.modes; ++k) {
            const float f = hz * m.ratio[k], w = 6.2831853f * f / (float)sr, ok = f < .42f * (float)sr ? 1.f : f < .47f * (float)sr ? (.47f * (float)sr - f) / (.05f * (float)sr) : 0.f;
            // smaller bodies ring shorter, higher ones more so; a let-go key lays a hand on it
            // a long ringing mode is so narrow that a detuned synth would hit or miss it by chance: the more the synth drives it, the more it gives
            const float own = m.ring[k], soft = .34f / std::sqrt(std::max(m.ratio[k], .25f)), gives = own > soft ? own * std::pow(soft / own, 1 - strikes) : own;
            const float ring = std::min(gives * std::clamp(std::sqrt(261.6f / std::max(hz, 20.f)), .35f, 2.5f), damp), z = std::exp(-6.9078f / (std::max(ring, .012f) * (float)sr));
            cr[k] = z * std::cos(w); ci[k] = z * std::sin(w);
            if (fresh) { const float side = k < 2 ? 0 : (k & 1 ? 1.f : -1.f) * std::min(.62f, .1f * k); panL[k] = std::sqrt(.5f * (1 - side)) * 1.15f; panR[k] = std::sqrt(.5f * (1 + side)) * 1.15f; }
            gDrive[k] = ok * m.gain[k] * form[k] * touch[k] * std::clamp(m.ratio[k], .5f, 14.f) * 2.1f * (1 - z) * (m.held > .5f ? 1.f : 1.6f); // the recording's balance, whatever the synth's
            const float hits = ok * m.gain[k] * form[k] * touch[k], turn = std::fabs(m.ratio[k] - 1) < .02f ? 0.f : 2.39996f * k * k; gHit[k] = hits * std::cos(turn); gHit2[k] = hits * std::sin(turn); // partials set off out of step, or a strike would be one big spike
        }
        for (int k = m.modes; k < (m.modes + 3) / 4 * 4; ++k) cr[k] = ci[k] = gDrive[k] = gHit[k] = gHit2[k] = panL[k] = panR[k] = re[k] = im[k] = 0;
        fresh = false;
    }
    struct Grain { float at = 0, rate = 1, pan = .5f, gain = 1; int left = 0, len = 1, wait = 0; };
    alignas(16) float re[kModes] = {}, im[kModes] = {}, cr[kModes] = {}, ci[kModes] = {}, gDrive[kModes] = {}, gHit[kModes] = {}, gHit2[kModes] = {}, panL[kModes] = {}, panR[kModes] = {};
    float form[kModes] = {}, coloured = 1, colourShift = 99, shifted = 0, struckBy = -1;
    float touch[kModes] = {}, pitch = -1, damped = 0, alive = 0, knockAt = kEnd, knockRate = .5f, knockDark = 1, knockLp = 0, since = 99, wash = 0; int hit = 0, hitLen = 0, grainIn = 0; bool fresh = true; Grain grains[4]; const BodyModel* from = nullptr;
};

// Brings every recording to the same loudness: half a second of the body is played, once struck and once driven by three saws, and measured.
inline void calibrate(BodyModel& m) {
    m.hit = m.sing = 1; if (!m.modes) return; constexpr double sr = 48000; constexpr int N = 28800;
    struct Ear { double h = 0, s = 0; double in(double x) { h += (x - h) * .0075; const double y = x - h; s += (y - s) * .18; const double z = y + .6 * (y - s); return z * z; } }; // about how the ear weighs it
    auto run = [&](bool struck, float& peak) { Body b; b.reset(); Rng r{77}; Ear l, q; b.strike(m, .8f, r, sr); double e = 0, best = 0, saw[3] = {0, .37, .71}; std::vector<double> w(N); Ear ref; double se = 0; peak = 0;
        for (int at = 0; at < N; at += 16) { float d[16], L[16] = {}, R[16] = {}; for (int i = 0; i < 16; ++i) { float v = 0; for (int q = 0; q < 3; ++q) { saw[q] += 261.63 * (1 + .006 * (q - 1)) / sr; saw[q] -= std::floor(saw[q]); v += (float)(2 * saw[q] - 1); } d[i] = struck ? 0 : .29f * v; if (at + i >= N / 2) se += ref.in(d[i]); else ref.in(d[i]); }
            b.process(m, d, L, R, 16, 261.63f, sr, 1, struck ? 1 : 0, struck ? .3f : .2f, struck ? 0 : 1, 99, 0, r); for (int i = 0; i < 16; ++i) { w[at + i] = .5 * (l.in(L[i]) + q.in(R[i])); peak = std::max({peak, std::fabs(L[i]), std::fabs(R[i])}); } }
        if (!struck) { for (int i = N / 2; i < N; ++i) e += w[i]; return e / se; }
        const int win = (int)(.2 * sr); for (int i = 0; i < N; ++i) { e += w[i]; if (i >= win) e -= w[i - win]; best = std::max(best, e); } return best / win; };
    float peak; const double held = run(false, peak), hit = run(true, peak); // a strike aims at the loudness of the default super saw, with its peaks kept in bounds
    m.sing = (float)std::clamp(1 / std::sqrt(std::max(held, 1e-9)), .05, 12.); m.hit = (float)std::clamp(std::min(std::sqrt(.105 / std::max(hit, 1e-12)), 1.3 / std::max(peak, 1e-6f)), .02, 30.);
}

} // namespace engine
