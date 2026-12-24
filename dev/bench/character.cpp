// What each preset measures like (1.11), for the browser's character words and "More like this". Plays every preset the way the
// sound maker listens to its kind (a bass or a lead one note, the rest a chord; a sequence held longer) and once more clean (the
// Distortion effect off, the filter drive at most 15 % and Soft), then prints one line a preset:
//   centroid  where the held sound's power sits, in Hz (spectral centroid from 40 Hz to 16 kHz)
//   side      share of the energy in the stereo difference, 0 (mono) to 1
//   motion    how much the held sound keeps changing: spectral flux between 85 ms frames after the attack, plus level wobble
//   dirt      the distortion's share of the sound in dB, as dev/bench/dist.cpp measures it (-30 subtle, -10 plainly distorted)
//   attack    ms from where the sound sets in (5 % of its top) to 70 % of it, in the first 1.2 s of a held key without the preset's own
//             pattern or lick, and how far the top stands over the level 300 ms later (dB). Taken from the mean loudness of seven strikes:
//             the waves of a detuned sound meet anew each time. Until 1.16 it was the time to 90 % of the loudest 5 ms of one strike, so a
//             lead that is there at once but beats a little louder half a second later counted as slow
// tools/character_111.py turns the lines into engine/PresetCharacter.h.
//   g++ -std=c++17 -O2 -I. dev/bench/character.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/character
//   /tmp/character <lane> <lanes> > part<lane>.csv
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
#include "engine/WaveTable.h"
using namespace engine; using Buf = std::vector<float>; using Cx = std::complex<double>;
constexpr int SR = 48000;
static VoiceInput note(float key, float gain, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = gain; v.velocity = vel; return v; }
static void play(int p, bool clean, const std::vector<int>& keys, double hold, Buf& L, Buf& R) {
    auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(SR); s.setTempo(124); i->loadPreset(p); s.setMulticore(false);
    if (clean) { s.set(DistMix, 0.f); if (s.get(FDrive) > toNorm(FDrive, .15f)) s.set(FDrive, toNorm(FDrive, .15f)); s.set(FDriveType, 0.f); }
    L.clear(); R.clear(); Buf l(256), r(256);
    auto run = [&](size_t n) { while (n) { const int m = (int)std::min<size_t>(n, 256); s.render(l.data(), r.data(), m); L.insert(L.end(), l.begin(), l.begin() + m); R.insert(R.end(), r.begin(), r.begin() + m); n -= m; } };
    run(256); std::vector<int> v; for (int q : keys) v.push_back(s.noteOn(note((float)q, keys.size() > 1 ? .45f : .7f, .78f))); run((size_t)(hold * SR)); for (int q : v) if (q >= 0) s.noteOff(q); run(SR / 4);
}
// The mean loudness of a few strikes, in steps of 5 ms from the key
static std::vector<double> strikes(int p, const std::vector<int>& keys, int takes) {
    auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(SR); s.setTempo(124); i->loadPreset(p); s.set(SeqOn, 0); s.setChops(ChopSettings()); s.setMulticore(false);
    constexpr int step = SR / 200; std::vector<double> env(240, 0.); float l[256], r[256];
    for (int t = 0; t < takes; ++t) { s.drop(); s.render(l, r, 256); for (int q : keys) s.noteOn(note((float)q, keys.size() > 1 ? .45f : .7f, .78f));
        for (double& e : env) { s.render(l, r, step); for (int k = 0; k < step; ++k) e += (double)l[k] * l[k] + (double)r[k] * r[k]; } }
    for (double& e : env) e = std::sqrt(e / (takes * step)); return env;
}
static Buf kweight(const Buf& x) { Buf o(x.size()); double h = 0, sl = 0; for (size_t k = 0; k < x.size(); ++k) { const double v = x[k]; h += (v - h) * .0049; const double y = v - h; sl += (y - sl) * .18; o[k] = (float)(y + .6 * (y - sl)); } return o; }
static double energy(const Buf& x, size_t a, size_t b) { double e = 0; for (size_t k = a; k < b && k < x.size(); ++k) e += (double)x[k] * x[k]; return e; }
static double dirt(const Buf& aL, const Buf& aR, const Buf& bL, const Buf& bR, size_t a, size_t b) {
    const Buf AL = kweight(aL), AR = kweight(aR), BL = kweight(bL), BR = kweight(bR); double ab = 0, bb = 0;
    for (size_t k = a; k < b && k < AL.size(); ++k) { ab += (double)AL[k] * BL[k] + (double)AR[k] * BR[k]; bb += (double)BL[k] * BL[k] + (double)BR[k] * BR[k]; }
    const double g = bb > 0 ? ab / bb : 0; double r = 0; for (size_t k = a; k < b && k < AL.size(); ++k) { const double x = AL[k] - g * BL[k], y = AR[k] - g * BR[k]; r += x * x + y * y; }
    return 10 * std::log10((r + 1e-18) / (energy(AL, a, b) + energy(AR, a, b) + 1e-18));
}
int main(int argc, char** argv) {
    const int lane = argc > 1 ? atoi(argv[1]) : 0, lanes = argc > 2 ? atoi(argv[2]) : 1, only = argc > 3 ? atoi(argv[3]) : -1;
    if (lane == 0) printf("name,cat,seq,centroid,side,motion,dirt,attack,stand\n");
    const int N = 4096, hop = 4096; std::vector<Cx> f(N); std::vector<double> win(N); for (int i = 0; i < N; ++i) win[i] = .5 - .5 * std::cos(6.283185307 * i / N);
    for (int p = 1 + lane; p < kNumPresets; p += lanes) {
        if (only >= 0 && p != only) continue;
        const Preset& q = kPresets[p]; const int cat = q.category; const bool one = cat == 0 || cat == 2 || cat == 5; const int home = cat == 0 ? 36 : cat == 2 ? 67 : 60;
        const std::vector<int> keys = one ? std::vector<int>{home} : std::vector<int>{home - 12, home, home + 3, home + 7, home + 10};
        const double hold = q.sequence ? 3 : 2.5; Buf L, R, cL, cR; play(p, false, keys, hold, L, R); play(p, true, keys, hold, cL, cR);
        const size_t a0 = 256 + SR / 4, a1 = 256 + (size_t)(hold * SR); // the held part, after the first quarter second
        // spectrum frames: centroid of the summed power, and how much the frames differ one to the next
        std::vector<double> sum(N / 2, 0), prev; double flux = 0; int frames = 0; std::vector<double> lev;
        for (size_t t = a0; t + N <= a1; t += hop) {
            for (int i = 0; i < N; ++i) f[i] = Cx((L[t + i] + R[t + i]) * .5 * win[i], 0); fft(f, false);
            std::vector<double> mag(N / 2); double e = 0; for (int k = 1; k < N / 2; ++k) { mag[k] = std::abs(f[k]); sum[k] += mag[k] * mag[k]; e += mag[k] * mag[k]; }
            lev.push_back(10 * std::log10(e + 1e-18));
            if (!prev.empty()) { double d = 0, s = 0; for (int k = 1; k < N / 2; ++k) { d += std::fabs(mag[k] - prev[k]); s += mag[k] + prev[k]; } flux += s > 0 ? 2 * d / s : 0; ++frames; }
            prev = mag;
        }
        double c = 0, w = 0; for (int k = 1; k < N / 2; ++k) { const double hz = (double)k * SR / N; if (hz < 40 || hz > 16000) continue; c += hz * sum[k]; w += sum[k]; }
        const double centroid = w > 0 ? c / w : 0;
        double mean = 0; for (double v : lev) mean += v; mean /= std::max<size_t>(1, lev.size()); double sd = 0; for (double v : lev) sd += (v - mean) * (v - mean); sd = std::sqrt(sd / std::max<size_t>(1, lev.size()));
        const double motion = (frames ? flux / frames : 0) + sd / 12; // a 12 dB wobble counts like frames that are all new
        double em = 0, es = 0; for (size_t k = a0; k < a1; ++k) { const double m = .5 * (L[k] + R[k]), s = .5 * (L[k] - R[k]); em += m * m; es += s * s; }
        const double side = es / std::max(1e-18, em + es);
        const double d = dirt(L, R, cL, cR, a0, a1);
        // attack: 5 ms loudness steps from the key
        const std::vector<double> env = strikes(p, keys, 7);
        double top = 0; size_t at = 0; for (size_t k = 0; k < env.size(); ++k) if (env[k] > top) { top = env[k]; at = k; }
        size_t sets = 0, reach = 0; while (env[sets] < .05 * top) ++sets; while (env[reach] < .7 * top) ++reach;
        const size_t later = std::min(env.size() - 1, at + 60); const double stand = 20 * std::log10((top + 1e-9) / (env[later] + 1e-9));
        printf("%s,%d,%d,%.0f,%.3f,%.3f,%.1f,%.0f,%.1f\n", q.name, cat, (int)q.sequence, centroid, side, motion, d, (reach - sets + 1) * 5.0, stand); fflush(stdout);
    }
}
