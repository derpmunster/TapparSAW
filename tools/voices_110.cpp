// The sources of the Morph voices added in 1.10, sung here and nowhere else: formant synthesis from the singers' table in
// engine/Vowels.h. Each singer is a glottal tone (every harmonic, shaped by the vowel's five formants at the frequency it
// has at that moment, so vibrato makes the harmonics shimmer through the formants as a real voice does), with breath:
// noise through the same formants, puffing with each cycle of the voice. A choir is several singers, each a few cents off,
// with their own vibrato, wander and timing. No recording goes in, so they are as free as the code.
// tools/voices_110.sh turns them into instruments.
//   g++ -std=c++17 -O2 -w -I. tools/voices_110.cpp -o /tmp/voices && /tmp/voices <folder>
#include <complex>
#include <cstdio>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
#include "engine/Vowels.h"
using namespace engine;

constexpr double kRate = 44100, kSecs = 4;
using Buf = std::vector<float>;

static void writeWav(const std::string& path, const Buf& x) {
    float peak = 1e-9f; for (float v : x) peak = std::max(peak, std::fabs(v));
    std::ofstream f(path, std::ios::binary); auto u32 = [&](uint32_t v) { f.write((const char*)&v, 4); }; auto u16 = [&](uint16_t v) { f.write((const char*)&v, 2); };
    f.write("RIFF", 4); u32(36 + (uint32_t)x.size() * 2); f.write("WAVEfmt ", 8); u32(16); u16(1); u16(1); u32((uint32_t)kRate); u32((uint32_t)kRate * 2); u16(2); u16(16); f.write("data", 4); u32((uint32_t)x.size() * 2);
    for (float v : x) u16((uint16_t)(int16_t)std::lround(v / peak * .89f * 32767));
}
struct Noise { uint32_t s; explicit Noise(uint32_t seed) : s(seed * 2654435761u | 1) {} float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s / 2147483648.f; } };
// Slow random wander: noise through two gentle low-passes, about -1..1.
struct Wander { Noise n; double a, z1 = 0, z2 = 0; Wander(uint32_t seed, double hz) : n(seed), a(1 - std::exp(-6.283185307 * hz / kRate)) {} double next() { z1 += (n.bi() - z1) * a; z2 += (z1 - z2) * a; return z2 * std::sqrt(.5 / a) * 1.2; } };

// The five formants at a point between vowels: `at` runs 0 = U, 1 = O, 2 = A, 3 = E, 4 = I, as on the Vowel filter's Cutoff.
struct Formants { double f[kFormants], level[kFormants], bw[kFormants]; };
static Formants formantsAt(int voice, double at, double scale = 1, double hum = 0) {
    at = std::clamp(at, 0., 4.); const int i0 = std::min(3, (int)at); const double w = at - i0; Formants r;
    for (int k = 0; k < kFormants; ++k) {
        const float* a = kVowelFormants[voice][i0][k]; const float* b = kVowelFormants[voice][i0 + 1][k];
        r.f[k] = a[0] * std::pow(b[0] / a[0], w) * scale; r.bw[k] = a[2] * std::pow(b[2] / a[2], w); double db = a[1] + (b[1] - a[1]) * w;
        if (hum > 0) { if (k == 0) r.f[k] *= 1 - .3 * hum; else db -= 22 * hum; } // lips closed: the hum of the first formant, little above it
        r.level[k] = std::pow(10., db / 20);
    }
    return r;
}
// How strongly the formants pass `hz`: two-pole band-passes side by side, each peaking at its level.
static double through(const Formants& v, double hz) {
    std::complex<double> s = 0;
    for (int k = 0; k < kFormants; ++k) s += v.level[k] * std::complex<double>(0, hz * v.bw[k]) / std::complex<double>(v.f[k] * v.f[k] - hz * hz, hz * v.bw[k]);
    return std::abs(s);
}

struct Singer {
    int voice = kTenor; double hz = 130.81, cents = 0; // the note, and how far this singer is off it
    double vibRate = 5.5, vibCents = 35, vibDelay = .35; // vibrato comes in after the note settles
    double attack = .15, breath = .08, voiced = 1, scale = 1, hum = 0; uint32_t seed = 1; double start = 0;
    std::function<double(double)> vowel = [](double) { return 2.; }; // the vowel over time
};
// One singer, added into `out`. Counts the energy of the tone and of the breath, to set how breathy a source is.
static double gTone = 0, gAir = 0;
static void sing(const Singer& s, Buf& out) {
    const int n = (int)out.size(), block = 32; Wander drift(s.seed, 2.5), flutter(s.seed + 7, 18), swell(s.seed + 13, 1.2); Noise air(s.seed + 21);
    std::vector<double> phase(400, 0.), amp(400, 0.), was(400, 0.); for (size_t h = 0; h < phase.size(); ++h) phase[h] = Noise(s.seed * 31 + (uint32_t)h).bi() * .5; // a glottal pulse is not all in sine phase
    // breath: noise through the same formants, as biquad band-passes updated every block
    struct Band { double b0 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0, g = 0; double run(double x) { const double y = b0 * x - b0 * x2 - a1 * y1 - a2 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; return y * g; } } band[kFormants];
    double f0 = s.hz, cyc = 0;
    for (int i0 = 0; i0 < n; i0 += block) {
        const double t = i0 / kRate - s.start; if (t < 0) continue;
        const double vib = s.vibCents * std::clamp((t - s.vibDelay) / .6, 0., 1.) * std::sin(6.283185307 * s.vibRate * t + s.seed);
        f0 = s.hz * std::pow(2., (s.cents + vib + 7 * drift.next() + 1.2 * flutter.next()) / 1200);
        const Formants v = formantsAt(s.voice, s.vowel(t), s.scale, s.hum);
        const double env = (t < s.attack ? .5 - .5 * std::cos(3.14159265 * t / s.attack) : 1) * std::pow(10., .6 * swell.next() / 20), tilt = 1; (void)tilt;
        const int top = std::min((int)phase.size() - 1, (int)(19000 / f0));
        for (int h = 1; h < (int)phase.size(); ++h) { was[h] = amp[h]; amp[h] = h <= top ? env * through(v, h * f0) * (h * f0 > 15000 ? (19000 - h * f0) / 4000 : 1) : 0; }
        for (int k = 0; k < kFormants; ++k) { const double w = 6.283185307 * std::min(v.f[k], 18000.) / kRate, q = v.f[k] / v.bw[k], al = std::sin(w) / (2 * q), a0 = 1 + al; band[k].b0 = al / a0; band[k].a1 = -2 * std::cos(w) / a0; band[k].a2 = (1 - al) / a0; band[k].g = v.level[k] * env; }
        for (int i = i0; i < std::min(n, i0 + block); ++i) {
            const double x = (double)(i - i0) / block; double y = 0;
            for (int h = 1; h <= top + 1 && h < (int)phase.size(); ++h) { phase[h] += h * f0 / kRate; phase[h] -= std::floor(phase[h]); const double a = was[h] + (amp[h] - was[h]) * x; if (a > 0) y += a * std::sin(6.283185307 * phase[h]); }
            cyc += f0 / kRate; cyc -= std::floor(cyc); const double puff = .35 + .65 * std::pow(.5 + .5 * std::cos(6.283185307 * cyc), 3); // the breath comes with each opening of the folds
            double b = 0; const double nz = air.bi() * puff; for (auto& q : band) b += q.run(nz);
            out[i] += (float)(s.voiced * .02 * y + s.breath * b); gTone += (s.voiced * .02 * y) * (s.voiced * .02 * y); gAir += s.breath * b * s.breath * b;
        }
    }
}
static Buf render(const std::vector<Singer>& choir) { Buf out((size_t)(kSecs * kRate), 0.f); gTone = gAir = 0; for (const Singer& s : choir) sing(s, out); fprintf(stderr, "breath %.1f dB against the tone\n", 10 * std::log10(gAir / gTone + 1e-12)); const int fade = (int)(.02 * kRate); for (int i = 0; i < fade; ++i) out[out.size() - 1 - i] *= (float)i / fade; return out; }
// A choir of `count` singers on one note: each a few cents off, with their own vibrato and timing.
static std::vector<Singer> choir(int count, int voice, double hz, std::function<double(int, double)> vowel, double breath, uint32_t seed, int voice2 = -1) {
    std::vector<Singer> c; Noise r(seed);
    for (int k = 0; k < count; ++k) {
        Singer s; s.voice = voice2 >= 0 && k % 2 ? voice2 : voice; s.hz = hz; s.cents = 11 * r.bi(); s.vibRate = 5.2 + .9 * r.bi(); s.vibCents = 22 + 14 * r.bi(); s.vibDelay = .25 + .2 * r.bi();
        s.attack = .18 + .1 * r.bi(); s.start = .04 * (.5 + .5 * r.bi()); s.breath = breath * (1 + .3 * r.bi()); s.scale = 1 + .04 * r.bi(); s.seed = seed * 100 + (uint32_t)k;
        s.vowel = [vowel, k](double t) { return vowel(k, t); }; c.push_back(s);
    }
    return c;
}

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "voices <folder>\n"); return 1; }
    const std::string dir = argv[1]; const double C2 = 65.41, C3 = 130.81, C4 = 261.63;
    writeWav(dir + "/choir_aah.wav", render(choir(8, kTenor, C3, [](int k, double) { return 2 + .12 * ((k % 3) - 1); }, .05, 1, kBass)));          // men's choir, "aah"
    writeWav(dir + "/choir_ooh.wav", render(choir(8, kTenor, C3, [](int k, double) { return .45 + .1 * ((k % 3) - 1); }, .05, 2, kBass)));         // "ooh", towards "oh"
    writeWav(dir + "/angel_eeh.wav", render(choir(8, kSoprano, C4, [](int k, double) { return 3.55 + .1 * ((k % 3) - 1); }, .06, 3, kAlto)));     // women's choir, "eeh" towards "ee"
    { Singer s; s.voice = kTenor; s.hz = C3; s.vibCents = 38; s.breath = .06; s.seed = 4; writeWav(dir + "/solo_aah.wav", render({s})); }       // one tenor, "aah"
    { Singer s; s.voice = kTenor; s.hz = C3; s.vibCents = 30; s.breath = .05; s.seed = 5; s.attack = .08;                                      // one voice through A, E, I, O and U, half a second each
      s.vowel = [](double t) { static const double path[6] = {2, 3, 4, 1, 0, 0}; const double p = std::clamp((t - .05) / .55, 0., 4.999); const int i = (int)p; const double w = std::clamp((p - i - .78) / .22, 0., 1.); const double e = w * w * (3 - 2 * w); return path[i] + (path[i + 1] - path[i]) * e; };
      writeWav(dir + "/vowel_walk.wav", render({s})); }
    { Singer s; s.voice = kAlto; s.hz = C4; s.vibCents = 18; s.vibRate = 4.8; s.breath = .3; s.attack = .3; s.seed = 6; s.vowel = [](double t) { return 1.8 + .15 * std::sin(6.283185307 * .4 * t); }; writeWav(dir + "/breathy_aah.wav", render({s})); } // a soft alto, half breath
    { Singer s; s.voice = kTenor; s.hz = C3; s.vibCents = 14; s.breath = .02; s.hum = 1; s.seed = 7; s.vowel = [](double) { return .3; }; writeWav(dir + "/hum.wav", render({s})); } // lips closed
    writeWav(dir + "/bass_ooh.wav", render(choir(6, kBass, C2, [](int k, double) { return .9 + .15 * ((k % 3) - 1); }, .04, 8)));                // low basses, "oh" towards "ooh"
    return 0;
}
