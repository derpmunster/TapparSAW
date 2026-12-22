// Player noises (1.13 cycle 13, track A5): the hard fret buzz and the pick scrape, measured on the bare model through the synth.
//   g++ -std=c++17 -O2 -w -I. dev/bench/noises_113.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/noises && /tmp/noises [model] [human]
//   /tmp/noises wav <model> <human> out.wav   four hard E2 hits then four fast E chords to a file (a checkpoint item)
// buzz: the hand alone (Humanizer) struck 100 times a velocity on the low strings at Human `human` (default .35): how many slap a fret, and the rattle's RMS over 25 to 120 ms
//   under the bare string's peak at the same velocity (Human 0). The scrape the same way, in a 5 ms down stroke, the click muted.
// chords: six-string chords (E major, open) strummed down by the note-on strum at Strum .05 (a 7 ms sweep), .25 (18 ms) and .6 (52 ms, the control: no scrape),
//   velocity .9, twenty chords each: the 2.5 to 6 kHz energy over the first 25 ms from the first onset, Human against Human 0, and the scrape's level under the chord's peak.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; using Buf = std::vector<float>;
constexpr int SR = 48000;
static VoiceInput note(float key, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
struct Run {
    std::unique_ptr<Instrument> ins = std::make_unique<Instrument>(); Synth& s = ins->synth; Buf L, R;
    Run(int model, float human, float strum) { s.setSampleRate(SR); s.setTempo(120); ins->loadPreset(0); s.setMulticore(false);
        s.set(InsModel, toNorm(InsModel, (float)model)); s.set(Cutoff, toNorm(Cutoff, 20000.f)); s.set(Reso, 0.f); s.set(FEnv, toNorm(FEnv, 0.f)); s.set(FDrive, 0.f);
        s.set(Drift, 0.f); s.set(AAtt, toNorm(AAtt, 0.f)); s.set(ASus, 1.f); s.set(ARel, toNorm(ARel, 4000.f)); s.set(O1Level, toNorm(O1Level, .8f));
        for (int k = 0; k < 6; ++k) s.set(Ins1 + k, kModels[model].def[k]); s.set(Ins5, human); s.set(Ins6, strum); go(SR / 50); L.clear(); R.clear(); }
    void go(size_t n) { Buf l(256), r(256); while (n) { const int m = (int)std::min<size_t>(n, 256); s.render(l.data(), r.data(), m); L.insert(L.end(), l.begin(), l.begin() + m); R.insert(R.end(), r.begin(), r.begin() + m); n -= m; } }
    Buf mono() const { Buf m(L.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = .5f * (L[i] + R[i]); return m; }
};
static double db(double x) { return 20 * std::log10(std::max(x, 1e-9)); }
// the energy of x[a, b) between lo and hz hi, by a 4096-point FFT per hop (Hann), as an RMS
static double band(const Buf& x, size_t a, size_t b, double lo, double hi) {
    const int N = 4096; double e = 0; int hops = 0; b = std::min(b, x.size());
    for (size_t p = a; p + N / 4 <= b; p += N / 4) { std::vector<std::complex<double>> f(N); for (int i = 0; i < N; ++i) { const double w = .5 - .5 * std::cos(6.283185307 * i / N); f[i] = p + i < b ? x[p + i] * w : 0; }
        fft(f, false); for (int k = 1; k < N / 2; ++k) { const double hz = (double)k * SR / N; if (hz >= lo && hz <= hi) e += std::norm(f[k]); } ++hops; }
    return hops ? std::sqrt(e / hops) / N : 0;
}
static size_t onset(const Buf& x, size_t from, double thr) { for (size_t i = from; i < x.size(); ++i) if (std::fabs(x[i]) > thr) return i; return from; }
static double peak(const Buf& x, size_t a, size_t b) { double p = 0; b = std::min(b, x.size()); for (size_t i = a; i < b; ++i) p = std::max(p, (double)std::fabs(x[i])); return p; }
static int modelOf(const char* a) { for (int m = 1; m < kNumInstruments; ++m) if (!strcasecmp(a, kInstruments[m])) return m; return atoi(a); }
static void wav(const std::string& f, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(f.c_str(), "wb"); const uint32_t n = (uint32_t)L.size(), bytes = n * 4, sr = 48000, br = sr * 4; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, o); const uint32_t sz = 36 + bytes; std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); const uint32_t fl = 16; std::fwrite(&fl, 4, 1, o);
    std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&sr, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i] * .5f, R[i] * .5f}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
int main(int argc, char** argv) {
    if (argc > 4 && !strcmp(argv[1], "wav")) { // wav <model> <human> out.wav: four hard E2 hits (some slap a fret), then four fast E chords (the pick scrapes), on the bare model
        const int model = modelOf(argv[2]); const float human = (float)atof(argv[3]); Run r(model, human, .05f);
        for (int k = 0; k < 4; ++k) { const int id = r.s.noteOn(note(40, 1.f)); r.go(SR * 45 / 100); if (id >= 0) r.s.noteOff(id); r.go(SR * 15 / 100); }
        r.go(SR / 4); static const int keys[6] = {40, 47, 52, 56, 59, 64};
        for (int k = 0; k < 4; ++k) { int id[6]; for (int j = 0; j < 6; ++j) id[j] = r.s.noteOn(note((float)keys[j], .9f)); r.go(SR * 55 / 100); for (int j = 0; j < 6; ++j) if (id[j] >= 0) r.s.noteOff(id[j]); r.go(SR * 20 / 100); }
        r.go(SR); wav(argv[4], r.L, r.R); return 0; }
    const int model = argc > 1 ? modelOf(argv[1]) : 8; const float human = argc > 2 ? (float)atof(argv[2]) : .35f;
    std::printf("%s, Human %.2f against 0\n", kInstruments[model], human);
    std::printf("buzz (the hand alone, keys 40 and 45 on the low strings, 100 strikes a velocity): how many slap a fret, the rattle's RMS over 25 to 120 ms under the bare string's peak (dB)\n");
    for (float v : {.5f, .8f, .9f, 1.f}) for (int key : {40, 45}) {
        const float hz = 440 * std::exp2((key - 69) / 12.f); const Guitar::Kind& K = Guitar::kind(model); const float x0 = std::pow(.1f + .9f * v, 1.25f) * K.level; int fired = 0; double lev = 0;
        for (int seed = 1; seed <= 100; ++seed) {
            Rng rng; rng.s = 12345u * seed | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; auto hp = std::make_unique<Humanizer>(); Humanizer& h = *hp;
            h.strike(K, x0, kModels[model].def[0], v, human, true, K.electric != 0, 0, false, hz, (float)key, rng, stroke, SR, 0, 1, 0); if (!(h.buzz > 0)) continue; ++fired;
            Buf x(SR / 5, 0.f); Rng r2; r2.s = 77u * seed | 1; for (size_t i = 0; i < x.size(); i += 16) h.render(x.data() + i, 16, r2);
            double e = 0; for (size_t i = SR * 25 / 1000; i < SR * 120 / 1000; ++i) e += x[i] * x[i]; lev += db(std::sqrt(e / (SR * 95 / 1000)) / x0); }
        auto gp = std::make_unique<Guitar>(); Guitar& g = *gp; ModelIn in; in.sr = SR; in.hz = hz; in.vel = in.dyn = v; for (int k = 0; k < 6; ++k) in.k[k] = kModels[model].def[k]; in.k[4] = 0; g.strike(model, in, 5u, false);
        Buf y(SR * 3 / 10, 0.f); for (size_t i = 0; i < y.size(); i += 16) g.render(y.data() + i, 16, in, 1.f); const double pk = db(peak(y, 0, y.size()) / x0);
        std::printf("  v %.2f key %d  slapped %3d of 100  rattle %6.1f dB under the peak\n", v, key, fired, fired ? lev / fired - pk : 0);
    }
    std::printf("scrape (the hand alone, a wound string in a 5 ms down stroke, velocity .9, 20 strokes): the scrape's RMS over its first 8 ms under the bare string's peak, the click muted\n");
    { const Guitar::Kind& K = Guitar::kind(model); const float v = .9f, x0 = std::pow(.1f + .9f * v, 1.25f) * K.level; double lev = 0;
      for (int seed = 1; seed <= 20; ++seed) { Rng rng; rng.s = 12345u * seed | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; auto hp = std::make_unique<Humanizer>(); Humanizer& h = *hp;
        h.strike(K, x0, kModels[model].def[0], v, human, true, K.electric != 0, 0, false, 82.4f, 40, rng, stroke, SR, 0, 0.f, 5.f); Buf x(SR / 20, 0.f); Rng r2; r2.s = 77u * seed | 1; for (size_t i = 0; i < x.size(); i += 16) h.render(x.data() + i, 16, r2);
        double e = 0; for (size_t i = 0; i < SR * 8 / 1000; ++i) e += x[i] * x[i]; lev += db(std::sqrt(e / (SR * 8 / 1000)) / x0); }
      auto gp = std::make_unique<Guitar>(); Guitar& g = *gp; ModelIn in; in.sr = SR; in.hz = 82.4f; in.vel = in.dyn = v; for (int k = 0; k < 6; ++k) in.k[k] = kModels[model].def[k]; in.k[4] = 0; g.strike(model, in, 5u, false);
      Buf y(SR * 3 / 10, 0.f); for (size_t i = 0; i < y.size(); i += 16) g.render(y.data() + i, 16, in, 1.f);
      std::printf("  scrape %6.1f dB under the peak\n", lev / 20 - db(peak(y, 0, y.size()) / x0)); }
    std::printf("chords through the synth (E chord, six strings, 20 down strokes a setting, velocity .9): the 2.5 to 6 kHz energy in the first 25 ms, Human against 0, and its level under the chord's peak\n");
    for (float strum : {.05f, .25f, .6f}) {
        Run a(model, human, strum), b(model, 0.f, strum); std::vector<size_t> at; static const int keys[6] = {40, 47, 52, 56, 59, 64};
        for (int k = 0; k < 20; ++k) { int ia[6], ib[6]; at.push_back(a.L.size()); for (int j = 0; j < 6; ++j) { ia[j] = a.s.noteOn(note((float)keys[j], .9f)); ib[j] = b.s.noteOn(note((float)keys[j], .9f)); }
            a.go(SR * 6 / 10); b.go(SR * 6 / 10); for (int j = 0; j < 6; ++j) { if (ia[j] >= 0) a.s.noteOff(ia[j]); if (ib[j] >= 0) b.s.noteOff(ib[j]); } a.go(SR * 9 / 10); b.go(SR * 9 / 10); }
        const Buf xa = a.mono(), xb = b.mono(); double rise = 0, lev = 0; int n = 0;
        for (size_t o : at) { const size_t s = std::min(onset(xa, o, 1e-3), onset(xb, o, 1e-3)), e = s + SR * 25 / 1000; const double ea = band(xa, s, e, 2500, 6000), eb = band(xb, s, e, 2500, 6000); rise += db(ea / std::max(eb, 1e-12)); lev += db(std::sqrt(std::max(ea * ea - eb * eb, 1e-18)) / peak(xa, o, o + SR / 4)); ++n; }
        std::printf("  Strum %.2f (sweep %4.0f ms)  band rise %+5.2f dB  scrape level %6.1f dB under the peak\n", strum, 6 + 100 * std::pow(strum, 1.5), rise / n, lev / n);
    }
}
