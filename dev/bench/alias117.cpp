// False tones of the drives (1.17): what sounds beside the note's own overtones when a preset is held at its brightest.
// Every preset without a real instrument plays one key with all that moves or detunes it at rest (one voice for each oscillator, no LFOs, no noise, no Morph, no hall), the filter where its envelope and its LFOs
// open it most and the drives where those turn them up most. Whatever isn't a multiple of the lowest octave then is aliasing.
//   alias117 [chord] [names...]  ->  name | kind | key | total: all false tones against the whole (dB) | heard: how far the loudest one lies above what the note itself hides (dB, over 0 can be heard) | hz of that one | drive | distort
// "Hidden" is a plain masking curve: 27 dB a Bark towards the bass, 24 + 230/f - level/5 towards the treble, 14.5 + Bark below each overtone, and the ear's own limit with the note at 80 dB. Versions as in versions117.h.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
using Cx = std::complex<double>;
constexpr int SR = 48000, N = 1 << 17;
static void fft(std::vector<Cx>& a) {
    static const std::vector<Cx> turns = [] { std::vector<Cx> t(N / 2); for (int k = 0; k < N / 2; ++k) t[k] = std::polar(1., -6.283185307179586 * k / N); return t; }();
    for (int i = 1, j = 0; i < N; ++i) { int b = N >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (int len = 2; len <= N; len <<= 1) for (int i = 0; i < N; i += len) for (int k = 0; k < len / 2; ++k) { const Cx u = a[i + k], v = a[i + k + len / 2] * turns[(size_t)k * (N / len)]; a[i + k] = u + v; a[i + k + len / 2] = u - v; }
}
static double bark(double f) { return 13 * std::atan(.00076 * f) + 3.5 * std::atan(f / 7500 * f / 7500); }
static double quiet(double f) { f /= 1000; return 3.64 * std::pow(f, -.8) - 6.5 * std::exp(-.6 * (f - 3.3) * (f - 3.3)) + .001 * f * f * f * f; }
static std::string look(const std::string& v, float key, bool chord) {
    const int p = versions::preset(v), kind = versions::kind(v); auto in = std::make_unique<Instrument>(); Synth& s = in->synth;
    s.setSampleRate(SR); s.setTempo(128); s.setMulticore(false); in->loadPreset(p); versions::put(s, v); if (s.get(InsModel) > 0) return "";
    auto real = [&](int q) { return toReal(q, s.get(q)); }; auto put = [&](int q, double r) { s.set(q, toNorm(q, (float)r)); };
    double open = std::fabs(real(LFilter)) * 4, more = 0; const int to[4] = {L2To, L2To2, L3To, L3To2}, amt[4] = {L2Amt, L2Amt2, L3Amt, L3Amt2}; for (int i = 0; i < 4; ++i) { if ((int)real(to[i]) == 4) open += std::fabs(real(amt[i])) * 4; if ((int)real(to[i]) == 6) more += .5 * std::fabs(real(amt[i])); }
    put(Cutoff, std::min(20000., real(Cutoff) * std::exp2(open))); put(FDrive, std::min(1., real(FDrive) + more));
    for (int q : {SeqOn, Drift, UDrift, O1Detune, O2Detune, O3Detune, O1Sep, O2Sep, O3Sep, O2Fine, O3Fine, PEnv, Glide, LPitch, LFilter, LPwm, L2Amt, L2Amt2, L3Amt, L3Amt2, NoiseLevel, MAmount, ChMix, PhMix, DlMix, RvMix, CMix, XMotion, XSpace, O1Stack, O2Stack, O3Stack}) put(q, 0);
    for (int q : {O1Voices, O2Voices, O3Voices, FSus, ASus}) put(q, 1); for (int q : {O2Semi, O3Semi}) put(q, std::round(real(q) / 12) * 12); for (int q : {FAtt, AAtt}) put(q, 1); put(FDec, 1);
    VoiceInput n; n.pitchCents = key * 100; n.gainL = n.gainR = .5f; n.velocity = .9f; s.noteOn(n); if (chord) for (float over : {1.25f, 1.5f}) { VoiceInput m = n; m.pitchCents += 1200 * std::log2(over); s.noteOn(m); } // a pure triad: all that its notes make together lies on the same grid
    std::vector<float> l(N + SR), r(l); for (size_t k = 0; k < l.size(); k += 256) s.render(&l[k], &r[k], (int)std::min<size_t>(256, l.size() - k));
    std::vector<Cx> f(N); for (int k = 0; k < N; ++k) { const double w = 6.283185307179586 * k / N; f[k] = .5 * (l[SR + k] + r[SR + k]) * (.35875 - .48829 * std::cos(w) + .14128 * std::cos(2 * w) - .01168 * std::cos(3 * w)); } fft(f);
    const double bin = (double)SR / N, f0 = 440 * std::exp2((key - 69) / 12) / (chord ? 16 : 4); double in_ = 0, out = 0; std::vector<double> own(27 * 4, 0), hz(27 * 4, 0); std::vector<std::pair<double, double>> wrong; // energy of the note by quarter Barks
    for (int k = (int)(25 / bin); k < N / 2 - 6; ++k) { const double h = k * bin, e = std::norm(f[k]); if (std::fabs(h - std::round(h / f0) * f0) < 6 * bin) { in_ += e; const int b = std::min(26 * 4 + 3, (int)(bark(h) * 4)); own[b] += e; hz[b] += e * h; } else { out += e; if (h < 16000 && e > std::norm(f[k - 1]) && e >= std::norm(f[k + 1])) wrong.push_back({h, e * 2.0}); } }
    const double full = 80 - 10 * std::log10(in_ + 1e-30); double most = -99, at = 0; // the whole note at 80 dB
    for (auto& w : wrong) { const double z = bark(w.first), level = 10 * std::log10(w.second + 1e-30) + full; double hide = quiet(w.first); if (level < hide) { if (level - hide > most) most = level - hide, at = w.first; continue; } double sum = std::pow(10, hide / 10);
        for (size_t b = 0; b < own.size(); ++b) if (own[b] > 0) { const double c = hz[b] / own[b], zb = bark(c), L = 10 * std::log10(own[b]) + full, d = z - zb; sum += std::pow(10, (L - 14.5 - zb * .5 - (d < 0 ? -27 * d : d * std::max(4., 24 + 230 / c - .2 * L))) / 10); }
        const double over = level - 10 * std::log10(sum); if (over > most) most = over, at = w.first; }
    char line[300]; std::snprintf(line, sizeof line, "%s|%d|%.0f|%.1f|%.1f|%.0f|%d %.2f %d|%s", v.c_str(), kind, key, 10 * std::log10(out / (in_ + 1e-30)), most, at, (int)real(FType), real(FDrive), (int)real(FDriveType), real(DistMix) > .001f ? (std::to_string((int)real(DistType)) + " " + std::to_string((int)std::lround(real(DistDrive) * 100)) + " " + std::to_string((int)std::lround(real(DistMix) * 100))).c_str() : "-");
    return line;
}
int main(int argc, char** argv) {
    const bool chord = argc > 1 && !strcmp(argv[1], "chord"); if (chord) --argc, ++argv; // three keys at once, for what is played in chords
    std::vector<std::string> todo; for (int i = 1; i < argc; ++i) for (auto& v : versions::of(argv[i])) todo.push_back(v);
    if (argc < 2) for (int p = 0; p < kNumPresets; ++p) todo.push_back(kPresets[p].name);
    std::vector<std::string> out(todo.size() * 2); std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) crew.emplace_back([&] { for (size_t k; (k = next++) < out.size();) { const int kind = versions::kind(todo[k / 2]); out[k] = look(todo[k / 2], (kind == 0 ? 36.37f : 60.37f) + (k & 1 ? 24 : 0), chord); } });
    for (auto& t : crew) t.join(); puts("name|kind|key|total|heard|hz|filter|distort"); for (auto& l : out) if (!l.empty()) puts(l.c_str());
}
