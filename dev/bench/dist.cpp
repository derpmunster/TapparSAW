// How much each preset's distortion changes its sound (1.10.1, the owner: "use distortion more sparingly, with a lower mix").
// Plays every preset as it is and again clean: the Distortion effect off, the filter drive at most the default 15 % and Soft.
// Both takes start alike (the engine has no hidden randomness), so their difference is what the distortion adds:
//   dirt   = K-weighted energy of (as is - g * clean) against the K-weighted energy as is, in dB, g the best scale
//            (-30 subtle, -20 audible warmth, -10 plainly distorted, above -6 the distortion is most of the sound)
//   added  = share of the energy that moved into other third-octave bands, both takes at the same loudness
// for one key and for a chord (bass: octave, lead: fifth, others: a five-note minor seventh). Also the loudness as is and clean.
//   dist <lane> <lanes> [file of changes: Name|Param=value|...]   (values plain, as in Presets.h)
//   dist same <preset number>                                     (checks that two takes alike are alike)
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>
#include <algorithm>
#include <complex>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; using Buf = std::vector<float>; using Cx = std::complex<double>;
constexpr int SR = 48000;
static std::map<std::string, std::vector<std::pair<int, float>>> changes;
static const std::pair<const char*, int> kIds[] = {{"DistMix", DistMix}, {"DistDrive", DistDrive}, {"DistType", DistType}, {"DistTone", DistTone}, {"FDrive", FDrive}, {"FDriveType", FDriveType}, {"Volume", Volume}};
static VoiceInput note(float key, float gain, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = gain; v.velocity = vel; return v; }
using Set = std::vector<std::pair<int, float>>;
static void play(int p, bool clean, const std::vector<int>& keys, double hold, Buf& L, Buf& R, const Set* set = nullptr) {
    auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(SR); s.setTempo(124); i->loadPreset(p); s.setMulticore(false);
    auto c = changes.find(kPresets[p].name); if (c != changes.end()) for (auto& [k, v] : c->second) s.set(k, toNorm(k, v));
    if (set) for (auto& [k, v] : *set) s.set(k, toNorm(k, v));
    if (clean) { s.set(DistMix, 0.f); if (s.get(FDrive) > toNorm(FDrive, .15f)) s.set(FDrive, toNorm(FDrive, .15f)); s.set(FDriveType, 0.f); }
    const size_t h = (size_t)(hold * SR); L.clear(); R.clear(); Buf l(256), r(256);
    auto run = [&](size_t n) { while (n) { const int m = (int)std::min<size_t>(n, 256); s.render(l.data(), r.data(), m); L.insert(L.end(), l.begin(), l.begin() + m); R.insert(R.end(), r.begin(), r.begin() + m); n -= m; } };
    run(256); std::vector<int> v; for (int q : keys) v.push_back(s.noteOn(note((float)q, .7f, .78f))); run(h); for (int q : v) if (q >= 0) s.noteOff(q); run(SR / 4);
}
static Buf kweight(const Buf& x) { Buf o(x.size()); double h = 0, sl = 0; for (size_t k = 0; k < x.size(); ++k) { const double v = x[k]; h += (v - h) * .0049; const double y = v - h; sl += (y - sl) * .18; o[k] = (float)(y + .6 * (y - sl)); } return o; }
static double energy(const Buf& x, size_t a, size_t b) { double e = 0; for (size_t k = a; k < b && k < x.size(); ++k) e += (double)x[k] * x[k]; return e; }
static double dirt(const Buf& aL, const Buf& aR, const Buf& bL, const Buf& bR, size_t a, size_t b) {
    const Buf AL = kweight(aL), AR = kweight(aR), BL = kweight(bL), BR = kweight(bR); double ab = 0, bb = 0;
    for (size_t k = a; k < b && k < AL.size(); ++k) { ab += (double)AL[k] * BL[k] + (double)AR[k] * BR[k]; bb += (double)BL[k] * BL[k] + (double)BR[k] * BR[k]; }
    const double g = bb > 0 ? ab / bb : 0; double r = 0; for (size_t k = a; k < b && k < AL.size(); ++k) { const double x = AL[k] - g * BL[k], y = AR[k] - g * BR[k]; r += x * x + y * y; }
    return 10 * std::log10((r + 1e-18) / (energy(AL, a, b) + energy(AR, a, b) + 1e-18));
}
static std::vector<double> bands(const Buf& L, const Buf& R, size_t a, size_t b) {
    const int N = 8192; std::vector<double> o(N / 2); std::vector<Cx> f(N);
    for (size_t t = a; t + N <= b && t + N <= L.size(); t += N / 2) { for (int i = 0; i < N; ++i) { const double w = .5 - .5 * std::cos(6.283185307 * i / N); f[i] = Cx(L[t + i] * w, R[t + i] * w); } fft(f, false); for (int k = 1; k < N / 2; ++k) o[k] += .5 * (std::norm(f[k]) + std::norm(f[N - k])); }
    std::vector<double> e; for (double lo = 35.4; lo < 18000; lo *= std::pow(2., 1. / 3)) { const double hi = lo * std::pow(2., 1. / 3); double s = 0; for (int k = std::max(1, (int)(lo * N / SR)); k < N / 2 && k < (int)(hi * N / SR); ++k) s += o[k]; e.push_back(s); }
    return e;
}
static double added(const Buf& aL, const Buf& aR, const Buf& bL, const Buf& bR, size_t a, size_t b) {
    const auto A = bands(aL, aR, a, b), B = bands(bL, bR, a, b); double sa = 0, sb = 0; for (size_t k = 0; k < A.size(); ++k) { sa += A[k]; sb += B[k]; }
    const double g = sb > 0 ? sa / sb : 0; double add = 0; for (size_t k = 0; k < A.size(); ++k) add += std::max(0., A[k] - g * B[k]); return add / std::max(1e-18, sa);
}
static double loud(const Buf& L, const Buf& R, size_t a, size_t b) { return 10 * std::log10((energy(kweight(L), a, b) + energy(kweight(R), a, b)) * .5 / std::max<size_t>(1, b - a) + 1e-18); }
// fit <file> <lane> <lanes>: lines Name|DistType=..|DistDrive=..|FDrive=..|FDriveType=..|target=dB|maxmix=..
// Finds the most Distortion mix up to maxmix whose dirt stays at or under the target. When the filter drive alone is over it, the
// drive comes down first (steps of .05, not under .15), and if its type is still too rough there, the next gentler type takes over
// from the top again (Fuzz, Bite, Warm, Soft). A mix under .04 turns the effect off. A target of 50 or more keeps the settings as
// given (names that are about grit). Prints the settings and the dirt.
struct Takes { Buf L1, R1, LC, RC; };
static int fit(const char* file, int lane, int lanes) {
    std::ifstream f(file); std::string line; int n = 0;
    while (std::getline(f, line)) {
        if (n++ % lanes != lane) continue; std::stringstream ss(line); std::string name, kv; std::getline(ss, name, '|'); Set base; float target = -16, maxmix = .2f;
        while (std::getline(ss, kv, '|')) { const auto eq = kv.find('='); if (eq == std::string::npos) continue; const std::string k = kv.substr(0, eq); const float v = std::stof(kv.substr(eq + 1));
            if (k == "target") target = v; else if (k == "maxmix") maxmix = v; else for (auto& [id, pp] : kIds) if (k == id) base.push_back({pp, v}); }
        int p = -1; for (int i = 0; i < kNumPresets; ++i) if (name == kPresets[i].name) p = i; if (p < 0) { fprintf(stderr, "no preset %s\n", name.c_str()); continue; }
        const Preset& q = kPresets[p]; const int cat = q.category; const bool bass = cat == 0, lead = cat == 2; const int home = bass ? 36 : lead ? 67 : 60; const double hold = q.sequence ? 3 : 1.5;
        const std::vector<int> one{home}, chord = bass ? std::vector<int>{home, home + 12} : lead ? std::vector<int>{home, home + 7} : std::vector<int>{home - 12, home, home + 3, home + 7, home + 10};
        const size_t a0 = 256 + SR / 20, a1 = 256 + (size_t)(hold * SR); Takes clean; play(p, true, one, hold, clean.L1, clean.R1); play(p, true, chord, hold, clean.LC, clean.RC);
        auto get = [&](int k) { for (auto& [pp, v] : base) if (pp == k) return v; for (auto& [pp, v] : q.set) if (pp == k) return v; return kParams[k].def; };
        const float cap = get(FDrive); float fd = cap; int ft = (int)get(FDriveType), evals = 0;
        auto dirtAt = [&](float mix, float drv) { Set s = base; s.push_back({DistMix, mix}); s.push_back({FDrive, drv}); s.push_back({FDriveType, (float)ft}); Buf L, R; ++evals;
            play(p, false, one, hold, L, R, &s); const double d1 = dirt(L, R, clean.L1, clean.R1, a0, a1); play(p, false, chord, hold, L, R, &s); return std::max(d1, dirt(L, R, clean.LC, clean.RC, a0, a1)); };
        float mix = maxmix;
        if (target < 50) {
            for (;;) { fd = cap; while (fd > .151f && dirtAt(0, fd) > target) fd = std::max(.15f, fd - .05f); if (ft == 0 || dirtAt(0, fd) <= target) break; --ft; }
            if (dirtAt(mix, fd) > target) { float lo = 0, hi = maxmix; for (int it = 0; it < 9; ++it) { const float m = .5f * (lo + hi); if (dirtAt(m, fd) > target) hi = m; else lo = m; } mix = lo; }
            if (mix < .04f) mix = 0;
        }
        mix = std::round(mix * 100) / 100; const double d = dirtAt(mix, fd);
        printf("%s|DistType=%g|DistDrive=%g|FDrive=%g|FDriveType=%d|DistMix=%g|dirt=%.1f|evals=%d\n", name.c_str(), get(DistType), get(DistDrive), std::round(fd * 100) / 100, ft, mix, d, evals); fflush(stdout);
    }
    return 0;
}
int main(int argc, char** argv) {
    if (argc > 4 && !strcmp(argv[1], "fit")) return fit(argv[2], atoi(argv[3]), atoi(argv[4]));
    if (argc > 2 && !strcmp(argv[1], "same")) { const int p = atoi(argv[2]); Buf aL, aR, bL, bR; play(p, false, {48, 60}, 1.5, aL, aR); play(p, false, {48, 60}, 1.5, bL, bR); printf("%s: two takes alike differ by %.1f dB\n", kPresets[p].name, dirt(aL, aR, bL, bR, 256, aL.size())); return 0; }
    const int lane = argc > 1 ? atoi(argv[1]) : 0, lanes = argc > 2 ? atoi(argv[2]) : 1;
    if (argc > 3) { std::ifstream f(argv[3]); std::string line; while (std::getline(f, line)) { std::stringstream ss(line); std::string name, kv; std::getline(ss, name, '|'); while (std::getline(ss, kv, '|')) { const auto eq = kv.find('='); if (eq == std::string::npos) continue; const std::string k = kv.substr(0, eq); for (auto& [id, pp] : kIds) if (k == id) changes[name].push_back({pp, std::stof(kv.substr(eq + 1))}); } } }
    if (lane == 0) printf("name,cat,seq,mix,type,drive,tone,fdrive,fdtype,dirt1,added1,dirtC,addedC,loud,loudClean\n");
    for (int p = 1 + lane; p < kNumPresets; p += lanes) {
        const Preset& q = kPresets[p]; const int cat = q.category; const bool bass = cat == 0, lead = cat == 2; const int home = bass ? 36 : lead ? 67 : 60; const double hold = q.sequence ? 3 : 1.5;
        Buf aL, aR, bL, bR; const size_t a0 = 256 + SR / 20, a1 = 256 + (size_t)(hold * SR);
        play(p, false, {home}, hold, aL, aR); play(p, true, {home}, hold, bL, bR);
        const double d1 = dirt(aL, aR, bL, bR, a0, a1), s1 = added(aL, aR, bL, bR, a0, a1), la = loud(aL, aR, a0, a1), lb = loud(bL, bR, a0, a1);
        const std::vector<int> chord = bass ? std::vector<int>{home, home + 12} : lead ? std::vector<int>{home, home + 7} : std::vector<int>{home - 12, home, home + 3, home + 7, home + 10};
        play(p, false, chord, hold, aL, aR); play(p, true, chord, hold, bL, bR);
        const double dC = dirt(aL, aR, bL, bR, a0, a1), sC = added(aL, aR, bL, bR, a0, a1);
        auto val = [&](int k) { for (auto& [pp, v] : changes[q.name]) if (pp == k) return v; for (auto& [pp, v] : q.set) if (pp == k) return v; return kParams[k].def; };
        printf("%s,%d,%d,%.2f,%s,%.2f,%.2f,%.2f,%s,%.1f,%.3f,%.1f,%.3f,%.1f,%.1f\n", q.name, cat, (int)q.sequence, val(DistMix), kDist[(int)val(DistType)], val(DistDrive), val(DistTone), val(FDrive), kDriveTypes[(int)val(FDriveType)], d1, s1, dC, sC, la, lb);
        fflush(stdout);
    }
}
