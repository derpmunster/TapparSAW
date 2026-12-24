// One cycle out of any sound file, for the wave editor.
#pragma once
#include "Body.h"

namespace engine {

// Short files are one cycle, and long ones made of 2048-sample frames are wavetables, which give their first frame.
// A recording gives the tone of four of its cycles, from a place where it is loud and its note is clear: the level and
// the place of every harmonic, put together again to one cycle. Cutting one out would leave a jump at its seam, and
// steps between its few samples, and both buzz.
inline bool waveFromAudio(const std::vector<float>& x, double rate, Wave& w) {
    using namespace bodyscan; size_t n = x.size(); if (n < 8) return false;
    if (!(rate >= 4000 && rate <= 800000)) rate = 44100;
    const bool frames = n % 2048 == 0 && n <= 2048 * 256; float top = 0;
    if (frames && n > 4096) n = 2048;
    if (frames || n <= std::max(4096., rate * .06)) {
        double mean = 0; for (size_t i = 0; i < n; ++i) mean += x[i] / (double)n;
        for (int i = 0; i < kPoints; ++i) { // the average of what falls into each point
            const double a = (double)i * n / kPoints, b = (double)(i + 1) * n / kPoints; double s = 0; for (size_t k = (size_t)a; k < n && k < b; ++k) s += (x[k] - mean) * (std::min(b, k + 1.) - std::max(a, (double)k)); w[i] = (float)(s / (b - a)); top = std::max(top, std::fabs(w[i])); }
        if (top < 1e-4f) return false;
        for (float& v : w) v /= top;
        return true;
    }
    n = std::min(n, (size_t)(rate * 30)); const size_t hop = (size_t)(rate * .01); const double tau = 6.283185307179586;
    std::vector<double> e; double most = 0; for (size_t t = 0; t + hop * 5 < n; t += hop) { double s = 0; for (size_t k = 0; k < hop * 5; k += 2) s += x[t + k] * x[t + k]; e.push_back(s); most = std::max(most, s); }
    std::vector<size_t> loud; for (size_t i = 0; i < e.size(); ++i) if (e[i] > most * .25) loud.push_back(i);
    if (loud.empty() || most < 1e-7) return false;
    // its note: the one that most of two dozen loud places agree on, and the clearest of them
    struct Place { double hz, weight; size_t at; }; std::vector<Place> places; double all = 0, hz = 0, mid = 0, best = 0; size_t at = loud[0] * hop;
    for (size_t k = 0; k < 24; ++k) { const size_t i = loud[k * loud.size() / 24]; double sure; const double f = pitchAt(x, i * hop, rate, sure); if (f > 0) places.push_back({f, sure * std::sqrt(e[i]), i * hop}), all += places.back().weight; }
    std::sort(places.begin(), places.end(), [](const Place& a, const Place& b) { return a.hz < b.hz; }); { double sum = 0; for (auto& p : places) if ((sum += p.weight) >= .5 * all) { mid = p.hz; break; } }
    for (auto& p : places) if (std::fabs(p.hz / mid - 1) < .03 && p.weight > best) best = p.weight, hz = p.hz, at = p.at;
    if (hz <= 0) hz = 130.8; // noise: any length will do
    else for (int part = 6; part > 1; --part) { // very high notes: pitchAt() takes two or more cycles for one
        const double gap = rate / hz / part; if (gap < 4) continue;
        double off = 0, own = 1e-12; for (size_t k = 0; k < (size_t)(rate / hz * 2) && at + k + (size_t)gap + 3 < x.size(); ++k) { const double a = x[at + k], d = a - lookup(x, at + k + gap); off += d * d; own += a * a; }
        if (off < .06 * own) { hz *= part; break; } }
    const double span = 4 * rate / hz; if (at + span + 1 > x.size()) at = x.size() > span + 1 ? (size_t)(x.size() - span - 1) : 0;
    const size_t N = std::min((size_t)span, x.size() - at); std::vector<Cx> a(kPoints, 0.);
    for (int h = 1; h < kPoints / 2 && h * hz < rate * .49; ++h) {
        const Cx turn = std::polar(1., -tau * h * hz / rate); Cx z = 1, sum = 0; for (size_t k = 0; k < N; ++k) { sum += (double)x[at + k] * (.5 - .5 * std::cos(tau * k / span)) * z; z *= turn; }
        const double q = .5 * tau * h / kPoints, s = q / std::sin(q); a[h] = sum * s * s * std::polar(1., q); // the straight lines between a wave's points (WaveStack::build) take away as much
    }
    fft(a, true); size_t peak = 0; for (int i = 0; i < kPoints; ++i) if (std::fabs(a[i].real()) > top) top = (float)std::fabs(a[i].real()); for (size_t i = 0; i < a.size(); ++i) if (a[i].real() > a[peak].real()) peak = i;
    if (top * kPoints / N < 1e-6f) return false;
    size_t from = peak; for (size_t k = 0; k < a.size() && a[(from + kPoints - 1) % kPoints].real() > 0; ++k) from = (from + kPoints - 1) % kPoints; // it begins where it rises to its peak
    for (int i = 0; i < kPoints; ++i) w[i] = (float)(a[(from + i) % kPoints].real() / top);
    return true;
}

} // namespace engine
