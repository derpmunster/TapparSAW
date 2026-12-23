// 1.16: how much low end each bass preset has, note by note. lowend116.py runs it on four cores and prints the table.
//   lowend116 rows <from> <step> [keys]      every preset under Bass: a line of numbers for each key (default 24 28 31 33 36 40 43 45 48)
//   lowend116 one "<preset>" <out.wav>       one preset's keys as a wav
// The numbers: loudness (LUFS), power from 30 to 120 Hz in the middle and on both sides, all power, how much the lows waver, the tones at a quarter, a half,
// one, two, three and four times the key's pitch, the peak, how loud the low end's tone was asked to be, and its loudest moment.
// SET="215=.5" turns settings by their place in the list before playing. The sequencer and Axechops are off: the note itself is measured.
// Compile from the repository root: g++ -std=c++17 -O2 -w dev/bench/lowend116.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/low116
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <sstream>
#include <thread>
#define private public
#include "../../engine/Instrument.h"
#undef private
using namespace engine;
typedef std::vector<float> Vec; static const double SR = 48000;
static double dB(double p) { return 10 * std::log10(p + 1e-14); }

// The amplitude of the tone at f, over a window, in one channel: a slow complex average, so neighbours a third away are out.
static std::complex<double> tone(const Vec& x, size_t a, size_t b, double f) { std::complex<double> s = 0; double w = 0; for (size_t i = a; i < b; ++i) { const double h = .5 - .5 * std::cos(6.283185307 * (i - a + .5) / (b - a)), p = -6.283185307 * f * (i - a) / SR; s += h * x[i] * std::complex<double>(std::cos(p), std::sin(p)); w += h; } return 2. * s / w; }
// Fourth-order Butterworth low and high pass as two biquads: the power between lo and hi.
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
static Bq pass(double f, double q, bool high) { const double w = 6.283185307179586 * f / SR, c = std::cos(w), al = std::sin(w) / (2 * q), n = 1 + al; Bq b; if (high) { b.b0 = (1 + c) / 2 / n; b.b1 = -(1 + c) / n; } else { b.b0 = (1 - c) / 2 / n; b.b1 = (1 - c) / n; } b.b2 = b.b0; b.a1 = -2 * c / n; b.a2 = (1 - al) / n; return b; }
static Vec band(const Vec& x, double lo, double hi) { Bq f[4] = {pass(lo, .5412, true), pass(lo, 1.3066, true), pass(hi, .5412, false), pass(hi, 1.3066, false)}; Vec y(x.size()); for (size_t i = 0; i < x.size(); ++i) { double v = x[i]; for (Bq& b : f) v = b.run(v); y[i] = (float)v; } return y; }
static Vec kweight(const Vec& x) { Bq a{1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585}, b{1, -2, 1, -1.99004745483398, .99007225036621}; Vec y(x.size()); for (size_t i = 0; i < x.size(); ++i) y[i] = (float)b.run(a.run(x[i])); return y; }
static double power(const Vec& x, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b && i < x.size(); ++i) s += (double)x[i] * x[i]; return s / (b - a); }

struct Rig { std::unique_ptr<Instrument> ins = std::make_unique<Instrument>(); Synth& s = ins->synth; Vec L, R, asked; // asked: how loud the low end's tone was meant to be, every 64 samples
    Rig(int preset) { s.setSampleRate(SR); ins->loadPreset(preset); s.setMulticore(false); s.set(ModWheel, 0); s.set(SeqOn, 0);
        if (const char* e = std::getenv("SET")) { int p, k; float v; while (std::sscanf(e, " %d=%f%n", &p, &v, &k) == 2) { s.set(p, toNorm(p, v)); e += k; } } }
    void run(double sec) { const size_t from = L.size(), n = (size_t)std::lround(sec * SR); L.resize(from + n); R.resize(from + n); for (size_t i = from; i < from + n; i += 64) { s.render(&L[i], &R[i], (int)std::min<size_t>(64, from + n - i)); asked.push_back(s.low.level * s.gain); } }
    int on(int key, float vel) { VoiceInput v; v.pitchCents = 100.f * key; v.gainL = v.gainR = .7f; v.velocity = vel; return s.noteOn(v); } };

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : ""; std::vector<int> keys; if (const char* e = std::getenv("KEYS")) { int k, n; while (std::sscanf(e, " %d%n", &k, &n) == 1) { keys.push_back(k); e += n; } } if (keys.empty()) keys = {24, 28, 31, 33, 36, 40, 43, 45, 48};
    const double hold = 1.0, rest = .45; std::string only = std::getenv("ONLY") && *std::getenv("ONLY") ? std::string("|") + std::getenv("ONLY") + "|" : "";
    if (what == "rows") { int k = 0; const int from = std::atoi(argv[2]), step = std::atoi(argv[3]);
        for (int i = 0; i < kNumPresets; ++i) { const Preset& p = kPresets[i]; if (p.category != 0) continue; if (!only.empty() && only.find(std::string("|") + p.name + "|") == std::string::npos) continue; if (k++ % step != from) continue;
            Rig r(i); r.run(.05); std::vector<size_t> at; for (int key : keys) { at.push_back(r.L.size()); const int h = r.on(key, .8f); r.run(hold); r.s.noteOff(h); r.run(rest); }
            Vec m(r.L.size()); for (size_t j = 0; j < m.size(); ++j) m[j] = .5f * (r.L[j] + r.R[j]); const Vec lm = band(m, 30, 120), ll = band(r.L, 30, 120), lr = band(r.R, 30, 120), kl = kweight(r.L), kr = kweight(r.R);
            for (size_t q = 0; q < keys.size(); ++q) { const size_t a = at[q] + (size_t)(.04 * SR), b = at[q] + (size_t)(.7 * SR); const double f0 = 440 * std::exp2((keys[q] - 69) / 12.);
                double lo = 1e9, hi = -1e9; for (size_t w = at[q] + (size_t)(.15 * SR); w + 4800 < at[q] + (size_t)(.95 * SR); w += 2400) { const double v = dB(power(lm, w, w + 4800)); lo = std::min(lo, v); hi = std::max(hi, v); }
                float pk = 0; for (size_t j = at[q]; j < at[q] + (size_t)(hold * SR); ++j) pk = std::max({pk, std::fabs(r.L[j]), std::fabs(r.R[j])});
                std::printf("%s\t%s\t%d\t%d\t%.2f\t%.2f\t%.2f\t%.2f\t%.2f", p.name, p.sub ? p.sub : "", (int)std::lround(toReal(InsModel, r.s.get(InsModel))), keys[q], -.691 + dB(power(kl, a, b) + power(kr, a, b)), dB(power(lm, a, b)), dB(.5 * (power(ll, a, b) + power(lr, a, b))), dB(.5 * (power(r.L, a, b) + power(r.R, a, b))), hi - lo);
                for (double h : {.25, .5, 1., 2., 3., 4.}) std::printf("\t%.2f", dB(.5 * std::norm(tone(m, a, b, f0 * h)))); double ask = 0; int na = 0; for (size_t j = a / 64; j < b / 64 && j < r.asked.size(); ++j) ask += (double)r.asked[j] * r.asked[j], ++na; float most = 0; for (size_t j = at[q] / 64; j < (at[q] + (size_t)(hold * SR)) / 64 && j < r.asked.size(); ++j) most = std::max(most, r.asked[j]); std::printf("\t%.3f\t%.2f\t%.3f\n", pk, dB(.5 * ask / std::max(1, na)), most); } }
    } else if (what == "one") { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, argv[2])) { Rig r(i); r.run(.05); for (int key : keys) { const int h = r.on(key, .8f); r.run(hold); r.s.noteOff(h); r.run(rest); }
        FILE* o = std::fopen(argv[3], "wb"); const uint32_t n = (uint32_t)r.L.size() * 4; auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, o); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, o); }; std::fwrite("RIFF", 1, 4, o); u32(36 + n); std::fwrite("WAVEfmt ", 1, 8, o); u32(16); u16(1); u16(2); u32(48000); u32(192000); u16(4); u16(16); std::fwrite("data", 1, 4, o); u32(n);
        for (size_t j = 0; j < r.L.size(); ++j) for (float x : {r.L[j], r.R[j]}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); } std::fclose(o); } }
}
