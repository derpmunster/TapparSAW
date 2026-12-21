// The real instruments (1.11) on the bench: each model alone in place of Osc 1 (filter open, no effects, the amp envelope held open),
// played the way a host plays it (gain .15 + .65 velocity squared, as the VST3 and the app do).
//   g++ -std=c++17 -O2 -w -I. dev/bench/models.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/models
//   /tmp/models lev [model [k1..k6]]   by velocity: peak, first 300 ms and 300-600 ms (dBFS), harmonics 1-8 over 60-260 ms (dB under the first), centroid
//   /tmp/models decay [model]          by key (velocity .7): ms until 20 and 40 dB under the peak, and after the key is let go at 1 s
//   /tmp/models dyn [model]            held models: one note at velocity .5 while expression (CC 11) goes 0 -> 1 -> 0 over 4 s
//   /tmp/models bright [model]         held models: the centroid of the held part at velocity .2 and 1, by key
//   /tmp/models cpu [model [k1..k6]]   16 notes held 3 s, each model against the heaviest presets: share of one core
//   /tmp/models wav model note vel seconds out.wav [k1 .. k6]   one note to a file (the key goes up 1 s before the end)
// `model` is a number (1 = Tine Piano) or a name.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
#include "engine/WaveTable.h"
using namespace engine; using Buf = std::vector<float>; using Cx = std::complex<double>;
constexpr int SR = 48000;

static VoiceInput note(float key, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
static void bare(Synth& s, int model, const float* knobs) {
    s.set(InsModel, toNorm(InsModel, (float)model)); s.set(Cutoff, toNorm(Cutoff, 20000.f)); s.set(Reso, 0.f); s.set(FEnv, toNorm(FEnv, 0.f)); s.set(FDrive, 0.f);
    s.set(Drift, 0.f); s.set(AAtt, toNorm(AAtt, 0.f)); s.set(ASus, 1.f); s.set(ARel, toNorm(ARel, 4000.f)); s.set(O1Level, toNorm(O1Level, .8f));
    for (int k = 0; k < 6; ++k) s.set(Ins1 + k, knobs ? knobs[k] : kModels[model].def[k]);
}
struct Run {
    std::unique_ptr<Instrument> ins = std::make_unique<Instrument>(); Synth& s = ins->synth; Buf L, R;
    Run(int model, const float* knobs = nullptr) { s.setSampleRate(SR); s.setTempo(120); ins->loadPreset(0); s.setMulticore(false); bare(s, model, knobs); go(SR / 50); L.clear(); R.clear(); }
    void go(size_t n) { Buf l(256), r(256); while (n) { const int m = (int)std::min<size_t>(n, 256); s.render(l.data(), r.data(), m); L.insert(L.end(), l.begin(), l.begin() + m); R.insert(R.end(), r.begin(), r.begin() + m); n -= m; } }
};
static Buf mono(const Run& r) { Buf m(r.L.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = .5f * (r.L[i] + r.R[i]); return m; }
static double db(double x) { return 20 * std::log10(std::max(x, 1e-9)); }
static double rms(const Buf& x, size_t a, size_t b) { double e = 0; b = std::min(b, x.size()); for (size_t i = a; i < b; ++i) e += (double)x[i] * x[i]; return std::sqrt(e / std::max<size_t>(1, b - a)); }
static double peak(const Buf& x, size_t a, size_t b) { double p = 0; b = std::min(b, x.size()); for (size_t i = a; i < b; ++i) p = std::max(p, (double)std::fabs(x[i])); return p; }
// Harmonic levels: the strongest bin within 3 % of each multiple of f0, in dB under the first. And the centroid (40 Hz .. 16 kHz).
static void harmonics(const Buf& x, size_t a, double f0, double* h, int nh, double& centroid) {
    const int N = 8192; std::vector<Cx> f(N); for (int i = 0; i < N; ++i) { const double w = .5 - .5 * std::cos(6.283185307 * i / N); f[i] = Cx(a + i < x.size() ? x[a + i] * w : 0, 0); }
    fft(f, false); std::vector<double> mag(N / 2); for (int k = 0; k < N / 2; ++k) mag[k] = std::abs(f[k]);
    double c = 0, w = 0; for (int k = 1; k < N / 2; ++k) { const double hz = (double)k * SR / N; if (hz < 40 || hz > 16000) continue; c += hz * mag[k] * mag[k]; w += mag[k] * mag[k]; } centroid = w > 0 ? c / w : 0;
    for (int j = 1; j <= nh; ++j) { const double hz = f0 * j; int lo = (int)(hz * .97 * N / SR), hi = (int)(hz * 1.03 * N / SR) + 1; double m = 0; for (int k = std::max(1, lo); k <= hi && k < N / 2; ++k) m = std::max(m, mag[k]); h[j - 1] = m; }
    const double one = std::max(h[0], 1e-12); for (int j = 0; j < nh; ++j) h[j] = db(h[j] / one);
}
static int modelOf(const char* a) { for (int m = 1; m < kNumInstruments; ++m) if (!strcasecmp(a, kInstruments[m])) return m; return atoi(a); }
static double hz(float key) { return 440 * std::exp2((key - 69) / 12); }

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "lev"; const int only = argc > 2 ? modelOf(argv[2]) : 0;
    if (what == "lev") {
        printf("%-14s %4s %7s %7s %7s  %s  %s\n", "model", "vel", "peak", "rms300", "held", "harmonics 1..8 (dB under 1)", "centroid");
        for (int m = 1; m < kNumInstruments; ++m) { if (only && m != only) continue;
            for (float v : {.1f, .25f, .4f, .55f, .7f, .85f, 1.f}) {
                float kn[6]; for (int k = 0; k < 6; ++k) kn[k] = argc > 3 + k ? (float)atof(argv[3 + k]) : kModels[m].def[k];
                Run r(m, kn); const int id = r.s.noteOn(note(60, v)); r.go(SR * 6 / 10); if (id >= 0) r.s.noteOff(id); r.go(SR / 10); const Buf x = mono(r);
                double h[8], c; harmonics(x, SR * 6 / 100, hz(60), h, 8, c);
                printf("%-14s %4.2f %7.1f %7.1f %7.1f  ", kInstruments[m], v, db(peak(x, 0, SR / 2)), db(rms(x, 0, SR * 3 / 10)), db(rms(x, SR * 3 / 10, SR * 6 / 10))); for (double d : h) printf("%5.0f", d); printf("  %6.0f\n", c);
            }
        }
    } else if (what == "decay") {
        printf("%-14s %4s %8s %8s %8s %9s\n", "model", "key", "peak", "-20dB ms", "-40dB ms", "release ms");
        for (int m = 1; m < kNumInstruments; ++m) { if (only && m != only) continue;
            for (int key : {36, 48, 60, 72, 84, 96}) {
                auto frames = [&](bool let) { Run r(m); const int id = r.s.noteOn(note((float)key, .7f)); if (let) { r.go(SR); if (id >= 0) r.s.noteOff(id); r.go(SR * 3); } else r.go(SR * 12); const Buf x = mono(r);
                    std::vector<double> e; for (size_t t = 0; t + SR / 100 <= x.size(); t += SR / 100) e.push_back(rms(x, t, t + SR / 100)); return e; };
                const auto e = frames(false); double top = 0; size_t at = 0; for (size_t i = 0; i < e.size(); ++i) if (e[i] > top) { top = e[i]; at = i; }
                auto fall = [&](const std::vector<double>& f, size_t from, double ref, double by) { for (size_t i = from; i < f.size(); ++i) if (f[i] < ref * std::pow(10, -by / 20)) return (double)(i * 10); return -1.0; };
                const auto g = frames(true); const double at1 = g.size() > 100 ? g[99] : 0; const double rel = fall(g, 100, at1, 40);
                printf("%-14s %4d %8.1f %8.0f %8.0f %9.0f\n", kInstruments[m], key, db(top), fall(e, at, top, 20), fall(e, at, top, 40), rel < 0 ? -1 : rel - 1000);
            }
        }
    } else if (what == "dyn") {
        for (int m = 1; m < kNumInstruments; ++m) { if ((only && m != only) || !heldModel(m)) continue;
            Run r(m); const int id = r.s.noteOn(note(60, .5f)); printf("%s:", kInstruments[m]);
            for (int step = 0; step <= 40; ++step) { const float x = step <= 20 ? step / 20.f : (40 - step) / 20.f; r.s.setExpression(11, x); const size_t a = r.L.size(); r.go(SR / 10);
                const Buf y = mono(r); double h[8], c; harmonics(y, y.size() > 8192 ? y.size() - 8192 : 0, hz(60), h, 8, c); if (step % 4 == 0) printf("  cc11 %.1f: %.1f dB %.0f Hz", x, db(rms(y, a, y.size())), c); }
            if (id >= 0) r.s.noteOff(id); printf("\n");
        }
    } else if (what == "bright") { // held models: centroid of the held part at velocity .2 and 1, by key
        for (int m = 1; m < kNumInstruments; ++m) { if ((only && m != only) || !heldModel(m)) continue; printf("%-14s", kInstruments[m]);
            for (int key : {36, 48, 60, 72, 84, 96}) { double c[2];
                for (int i = 0; i < 2; ++i) { Run r(m); const int id = r.s.noteOn(note((float)key, i ? 1.f : .2f)); r.go(SR / 2); if (id >= 0) r.s.noteOff(id); const Buf x = mono(r); double h[8]; harmonics(x, SR * 3 / 10, hz((float)key), h, 8, c[i]); }
                printf("  %d: %4.0f>%4.0f (x%.2f)", key, c[0], c[1], c[1] / c[0]); }
            printf("\n"); }
    } else if (what == "cpu") {
        const int keys[16] = {36, 43, 48, 52, 55, 60, 64, 67, 70, 72, 74, 76, 79, 82, 84, 88};
        auto cost = [&](Run& r) { std::vector<int> ids; for (int k : keys) ids.push_back(r.s.noteOn(note((float)k, .7f))); const auto t0 = std::chrono::steady_clock::now(); r.go(SR * 3); const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); for (int id : ids) if (id >= 0) r.s.noteOff(id); return 100 * sec / 3; };
        for (const char* name : {"Bronze Mist", "Night Drive"}) { int p = -1; for (int i = 0; i < kNumPresets; ++i) if (!strcmp(kPresets[i].name, name)) p = i; if (p < 0) continue;
            Run r(1); r.ins->loadPreset(p); r.s.setMulticore(false); printf("%-14s %5.1f %% of a core with 16 notes\n", name, cost(r)); }
        for (int m = 1; m < kNumInstruments; ++m) { if (only && m != only) continue; float kn[6]; for (int k = 0; k < 6; ++k) kn[k] = argc > 3 + k ? (float)atof(argv[3 + k]) : kModels[m].def[k];
            Run r(m, kn); printf("%-14s %5.1f %% of a core with 16 notes\n", kInstruments[m], cost(r)); }
    } else if (what == "ref") { // presets for comparison: one note at velocity .7, as lev measures it
        for (int a = 2; a < argc; ++a) { int p = -1; for (int i = 0; i < kNumPresets; ++i) if (!strcmp(kPresets[i].name, argv[a])) p = i; if (p < 0) continue;
            Run r(1); r.ins->loadPreset(p); r.s.setMulticore(false); r.go(SR / 50); r.L.clear(); r.R.clear(); const int id = r.s.noteOn(note(60, .7f)); r.go(SR * 6 / 10); if (id >= 0) r.s.noteOff(id); const Buf x = mono(r);
            double h[8], c; harmonics(x, SR * 6 / 100, hz(60), h, 8, c); printf("%-14s peak %6.1f rms300 %6.1f  ", argv[a], db(peak(x, 0, SR / 2)), db(rms(x, 0, SR * 3 / 10))); for (double d : h) printf("%5.0f", d); printf("  %6.0f\n", c); }
    } else if (what == "wav" && argc >= 7) {
        const int m = modelOf(argv[2]); const float key = (float)atof(argv[3]), vel = (float)atof(argv[4]), secs = (float)atof(argv[5]); float knobs[6]; for (int k = 0; k < 6; ++k) knobs[k] = argc > 7 + k ? (float)atof(argv[7 + k]) : kModels[m].def[k];
        Run r(m, knobs); const int id = r.s.noteOn(note(key, vel)); r.go((size_t)(std::max(0.f, secs - 1) * SR)); if (id >= 0) r.s.noteOff(id); r.go(SR);
        std::vector<int16_t> pcm(r.L.size() * 2); for (size_t i = 0; i < r.L.size(); ++i) { pcm[2 * i] = (int16_t)std::clamp(r.L[i] * 32767.f, -32767.f, 32767.f); pcm[2 * i + 1] = (int16_t)std::clamp(r.R[i] * 32767.f, -32767.f, 32767.f); }
        FILE* f = fopen(argv[6], "wb"); if (!f) return 1; const uint32_t data = (uint32_t)(pcm.size() * 2), riff = 36 + data, sr = SR, br = SR * 4, fmt = 16; const uint16_t pcmTag = 1, ch = 2, al = 4, bits = 16;
        fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f); fwrite(&pcmTag, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f); fwrite(&br, 4, 1, f); fwrite(&al, 2, 1, f); fwrite(&bits, 2, 1, f);
        fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f); fwrite(pcm.data(), 2, pcm.size(), f); fclose(f);
    } else { fprintf(stderr, "lev | decay | dyn | cpu | wav model note vel seconds out.wav [knobs]\n"); return 1; }
}
