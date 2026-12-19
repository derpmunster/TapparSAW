// The Vowel filters, measured: loudness across the Cutoff against a plain low-pass, and where the formants land.
//   g++ -std=c++17 -O2 -w -I. dev/bench/vowel.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/vowel && /tmp/vowel
#include <complex>
#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Synth.h"
using namespace engine;

static int gVoices = 1; static float gDetune = 0; static int gChord = 0; // unison and a chord, for the typical-use rows
static std::vector<float> play(int ftype, float cutoff, float reso, int note, double secs = 1.0, float drive = 0) {
    auto s = std::make_unique<Synth>(); s->setSampleRate(48000);
    auto put = [&](int p, float v) { s->set(p, toNorm(p, v)); };
    put(O1Voices, (float)gVoices); put(O1Detune, gDetune); put(O1Mix, gVoices > 1 ? .5f : 0); put(O1Width, 0); put(O1Level, .7f); put(FType, (float)ftype); put(Cutoff, cutoff); put(Reso, reso); put(FDrive, drive);
    put(FEnv, 0); put(FKey, 0); put(VelFilter, 0); put(AAtt, 0); put(ASus, 1); put(ARel, 50); put(SubLevel, 0); put(NoiseLevel, 0); put(DistMix, 0); put(ChMix, 0); put(DlMix, 0); put(RvMix, 0); put(PhMix, 0); put(Drift, 0);
    VoiceInput v; v.pitchCents = note * 100.f; v.gainL = v.gainR = .7f; v.velocity = .78f; s->noteOn(v);
    if (gChord) for (int up : {4, 7}) { VoiceInput w = v; w.pitchCents = (note + up) * 100.f; s->noteOn(w); }
    const int n = (int)(secs * 48000); std::vector<float> L(n), R(n), out(n); s->render(L.data(), R.data(), n); for (int i = 0; i < n; ++i) out[i] = .5f * (L[i] + R[i]); return out;
}
static double rmsDb(const std::vector<float>& x, size_t from) { double e = 0; for (size_t i = from; i < x.size(); ++i) e += x[i] * x[i]; return 10 * std::log10(e / (x.size() - from) + 1e-20); }
static void fft(std::vector<std::complex<double>>& a) { const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const double ang = -2 * M_PI / len; const std::complex<double> wl(std::cos(ang), std::sin(ang)); for (size_t i = 0; i < n; i += len) { std::complex<double> w(1); for (size_t j = 0; j < len / 2; ++j) { auto u = a[i + j], v = a[i + j + len / 2] * w; a[i + j] = u + v; a[i + j + len / 2] = u - v; w *= wl; } } } }
// The levels of the harmonics of `f0`, in dB, up to 6 kHz.
static std::vector<double> harmonics(const std::vector<float>& x, double f0) {
    const size_t N = 32768; std::vector<std::complex<double>> a(N); for (size_t i = 0; i < N; ++i) a[i] = x[x.size() - N + i] * (.5 - .5 * std::cos(2 * M_PI * i / N)); fft(a);
    std::vector<double> h; for (int k = 1; k * f0 < 6000; ++k) { const double bin = k * f0 * N / 48000; double m = 0; for (int b = (int)bin - 2; b <= (int)bin + 2; ++b) m = std::max(m, std::abs(a[b])); h.push_back(20 * std::log10(m + 1e-12)); } return h;
}
int main() {
    const char* voices[4] = {"Bass", "Tenor", "Alto", "Soprano"}; const char* vowels[5] = {"U", "O", "A", "E", "I"};
    const double ref = rmsDb(play(Filter::Ladder24, 1000, 0, 48), 9600); printf("reference: a saw at C3 through Ladder 24 LP at 1 kHz: %.1f dB\n", ref);
    printf("other filters at C3, reso .35 (dB against the reference):\n");
    const char* names[15] = {"Poly 24", "Poly 12", "Poly BP", "Poly HP", "Ladder 24", "Ladder 12", "Grit LP", "Grit HP", "State LP", "State BP", "Notch", "Howl 12", "Regal 24", "Silk 24", "Thick 24"};
    for (int t = 0; t < 15; ++t) { printf("  %-10s", names[t]); for (float hz : {500.f, 1000.f, 2000.f, 4000.f, 8000.f}) printf(" %5.0f:%5.1f", hz, rmsDb(play(t, hz, .35f, 48), 9600) - ref); printf("\n"); }
    for (int voice = 0; voice < 4; ++voice) {
        printf("%-8s", voices[voice]);
        for (float hz : {50.f, 100.f, 200.f, 283.f, 400.f, 566.f, 800.f, 1131.f, 1600.f, 2263.f, 3200.f, 6400.f, 12800.f}) printf(" %5.1f", rmsDb(play(Filter::VowelBass + voice, hz, .35f, voice < 2 ? 48 : 60), 9600) - ref);
        printf("   (dB against the reference, Cutoff 50 Hz to 12.8 kHz)\n");
    }
    for (int mode = 1; mode <= 2; ++mode) {
        gVoices = mode == 1 ? 7 : 1; gDetune = mode == 1 ? .3f : 0; gChord = mode == 2; const double r2 = rmsDb(play(Filter::Ladder24, 1000, 0, 48), 9600);
        printf("%s\n", mode == 1 ? "seven saws, detune .3:" : "a C major chord, one saw each:");
        for (int voice = 0; voice < 4; ++voice) {
            printf("%-8s", voices[voice]);
            for (float hz : {50.f, 100.f, 200.f, 283.f, 400.f, 566.f, 800.f, 1131.f, 1600.f, 2263.f, 3200.f, 6400.f, 12800.f}) printf(" %5.1f", rmsDb(play(Filter::VowelBass + voice, hz, .35f, voice < 2 ? 48 : 60), 9600) - r2);
            printf("\n");
        }
    }
    gVoices = 1; gDetune = 0; gChord = 0;
    printf("reso at A, Tenor, C3: "); for (float q : {0.f, .2f, .35f, .5f, .7f, .85f, 1.f}) printf(" %.2f:%5.1f", q, rmsDb(play(Filter::VowelTenor, 800, q, 48), 9600) - ref); printf("\n");
    printf("pitch at A, Tenor: "); for (int note : {36, 43, 48, 55, 60, 67, 72}) printf(" %d:%5.1f", note, rmsDb(play(Filter::VowelTenor, 800, .35f, note), 9600) - ref); printf("\n");
    // formants: the two strongest peaks of the harmonic envelope of a low note
    for (int voice = 0; voice < 4; ++voice) for (int vw = 0; vw < 5; ++vw) {
        const int note = voice < 2 ? 36 : 45; const double f0 = 440 * std::pow(2., (note - 69) / 12.);
        const auto h = harmonics(play(Filter::VowelBass + voice, 200 * std::pow(2.f, (float)vw), .35f, note), f0);
        // peaks: local maxima of the harmonic levels, the strongest below 1.2 kHz as F1 and the strongest from 600 Hz to 2.6 kHz above it as F2
        int f1 = 0; for (size_t k = 0; k < h.size(); ++k) if ((k + 1) * f0 < 1100 && h[k] > h[f1]) f1 = (int)k;
        int f2 = -1; for (size_t k = f1 + 2; k < h.size(); ++k) if ((k + 1) * f0 > 550 && (k + 1) * f0 < 2600 && k > 0 && k + 1 < h.size() && h[k] >= h[k - 1] && h[k] >= h[k + 1] && (f2 < 0 || h[k] > h[f2])) f2 = (int)k;
        printf("%-8s %s: F1 near %4.0f Hz, F2 near %4.0f Hz (%.0f dB below F1)\n", voices[voice], vowels[vw], (f1 + 1) * f0, f2 >= 0 ? (f2 + 1) * f0 : 0., f2 >= 0 ? h[f1] - h[f2] : 0.);
    }
    // stability at the edges
    double worst = 0; bool finite = true;
    for (int voice = 0; voice < 4; ++voice) for (float hz : {10.f, 30000.f}) for (float q : {0.f, 1.f}) for (float dr : {0.f, 1.f}) { const auto x = play(Filter::VowelBass + voice, hz, q, 84, .3, dr); for (float v : x) { finite &= std::isfinite(v); worst = std::max(worst, (double)std::fabs(v)); } }
    printf("edges: %s, highest sample %.2f\n", finite ? "finite" : "NOT FINITE", worst);
}
