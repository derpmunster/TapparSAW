// The orchestra hits of 1.24 (Morph: Hit Minor, Hit Major, Hit Open), made here and nowhere else: one short chord by the synth's own brass and strings (engine/Models.h; no preset uses them since 1.17), with a drum's
// weight under it, brought down to 8 bits and 16 kHz as an early sampler did. No recording goes in, and the voicings are our own. How long and how dark such a hit is: medians of free recordings
// (dev/bench/freesound124.py "orchestra hit"): at its top within 10 to 60 ms, 10 dB down after 120 to 250 ms and 20 dB down after 300 to 900, 5 dB less at 1 kHz than at 200 Hz, 10 to 12 less at 4 kHz.
//   hits_124 <folder>  ->  <folder>/hit_minor.wav and so on, for the tone maps, and bodies.txt: rows for engine/Bodies.cpp. tools/hits_124.sh puts both in.
#include <complex>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include "engine/Synth.h"
using namespace engine; using Buf = std::vector<float>; constexpr double SR = 44100; constexpr int N = (int)(1.6 * SR);
static double hzOf(double note) { return 440 * std::pow(2., (note - 69) / 12.); }
struct Dice { uint32_t s = 124124; float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s / 2147483648.f; } };
static void writeWav(const std::string& path, const Buf& x) { float peak = 1e-9f; for (float v : x) peak = std::max(peak, std::fabs(v)); std::ofstream f(path, std::ios::binary); auto u32 = [&](uint32_t v) { f.write((const char*)&v, 4); }; auto u16 = [&](uint16_t v) { f.write((const char*)&v, 2); };
    f.write("RIFF", 4); u32(36 + (uint32_t)x.size() * 2); f.write("WAVEfmt ", 8); u32(16); u16(1); u16(1); u32((uint32_t)SR); u32((uint32_t)SR * 2); u16(2); u16(16); f.write("data", 4); u32((uint32_t)x.size() * 2); for (float v : x) u16((uint16_t)(int16_t)std::lround(v / peak * .89f * 32767)); }
// One player section, one short hard note.
static Buf section(int model, double note, double secs, float vel) { auto s = std::make_unique<Synth>(); s->setSampleRate(SR); s->setMulticore(false); auto set = [&](int p, float v) { s->set(p, toNorm(p, v)); }; for (int p : {Drift, UDrift, O1Detune, O1Mix, SubLevel, NoiseLevel, ChMix, DlMix, RvMix, DistMix, LPitch, LFilter, FEnv, AAtt}) set(p, 0);
    set(InsModel, (float)model); set(O1Level, 1); set(FType, Filter::Off); set(ASus, 1); set(ARel, 160); for (int k = 0; k < 6; ++k) s->set(Ins1 + k, kModels[model].def[k]); VoiceInput v; v.pitchCents = (float)note * 100; v.gainL = v.gainR = .5f; v.velocity = vel; const int id = s->noteOn(v);
    Buf l(N), r(N); const int off = (int)(secs * SR); for (int i = 0; i < N; i += 64) { if (i <= off && off < i + 64) s->noteOff(id); s->render(&l[i], &r[i], std::min(64, N - i)); } for (int i = 0; i < N; ++i) l[i] = .5f * (l[i] + r[i]); return l; }
static double amp(const Buf& x, double hz, int from, int n) { std::complex<double> s = 0; for (int i = 0; i < n; ++i) s += (double)x[from + i] * (.5 - .5 * std::cos(6.283185307 * i / n)) * std::exp(std::complex<double>(0, -6.283185307 * hz * i / SR)); return std::abs(s) * 4 / n; }
static std::string num(double x) { char t[32]; snprintf(t, sizeof t, "%.4g", x); if (!strpbrk(t, ".e")) strcat(t, "."); return std::string(t) + "f,"; }
struct Part { int model; double up; float level; }; // semitones over the root of the key C4
int main(int argc, char** argv) {
    if (argc < 2) return 1; const std::string dir = argv[1]; FILE* out = fopen((dir + "/bodies.txt").c_str(), "w");
    const double third[3] = {3, 4, 7}; const char* file[3] = {"hit_minor", "hit_major", "hit_open"};
    for (int c = 0; c < 3; ++c) { const double t = third[c]; const bool open = c == 2; Dice d; d.s += c * 977;
        // low: basses, cellos and trombones on root and fifth; middle: horns and the brass section on the chord; top: violins and trumpets, the third doubled once only
        const std::vector<Part> parts = {{MDouble, -24, 1.4f}, {MCello, -12, 1.3f}, {MTrombone, -12, 1.3f}, {MTrombone, -5, .8f}, {MHorn, 0, .9f}, {MHorn, open ? -5 : t, .75f}, {MBrass, 0, 1.f}, {MBrass, open ? 7 : t, .8f}, {MBrass, 7, .9f}, {MStrings, 0, .9f}, {MStrings, 7, .8f}, {MStrings, 12, 1.1f}, {MStrings, open ? 19 : 12 + t, .9f}, {MStrings, 19, .8f}, {MTrumpet, 12, .8f}, {MTrumpet, open ? 7 : t, .6f}, {MStrings, 24, .7f}};
        Buf x(N); for (const Part& p : parts) { const Buf y = section(p.model, 60 + p.up + .05 * d.bi(), .2 + .03 * d.bi(), .95f); double e = 1e-9; for (int i = 0; i < 9000; ++i) e += y[i] * y[i]; const float g = p.level / (float)std::sqrt(e / 9000); const int late = (int)(.006 * SR * (1 + d.bi())); for (int i = late; i < N; ++i) x[i] += g * y[i - late]; }
        const double low = hzOf(36); const double drum[4][3] = {{1, 2.6, .9}, {1.5, 1.5, .55}, {1.99, 1.1, .4}, {2.44, .6, .25}}; for (int i = 0; i < N; ++i) { const double s = i / SR; double v = 0; for (auto& m : drum) v += m[1] * std::exp(-6.9 * s / m[2]) * std::sin(6.283185307 * low * m[0] * s); x[i] += (float)v; }
        // the hall's short tail: a few hundred reflections that fall 60 dB in .9 s
        Buf y = x; for (int k = 0; k < 420; ++k) { const double at = .012 + .5 * std::pow(.5 + .5 * d.bi(), 1.3); const float g = .085f * (float)std::exp(-6.9 * at / .9) * (d.bi() > 0 ? 1.f : -1.f); const int a = (int)(at * SR); for (int i = a; i < N; ++i) y[i] += g * x[i - a]; }
        for (int i = 0; i < N; ++i) y[i] *= (float)((1 + 1.6 * std::exp(-i / SR / .055)) * std::exp(-std::max(0., i / SR - .1) * 3.2)); // hit hard, and let go at once by everybody
        { float a = 0; for (float& v : y) { a += (v - a) * .062f; v = .55f * v + .75f * a; } } // as dark as the recordings are: 5 dB from 450 Hz on
        // the early sampler: 16 kHz held, 8 bits
        float peak = 0, lp = 0, lp2 = 0; for (float& v : y) { lp += (v - lp) * .62f; lp2 += (lp - lp2) * .62f; v = lp2; peak = std::max(peak, std::fabs(v)); } double at = 0; float hold = 0; for (float& v : y) { at += 16000 / SR; if (at >= 1) { at -= 1; hold = std::round(v / peak * 127) / 127; } v = hold; }
        writeWav(dir + "/" + file[c] + ".wav", y);
        // its body: what rings, each harmonic of each player at the level it has in the render and with the length it has there
        struct Mode { double hz, a, t60; }; std::vector<Mode> all; for (const Part& p : parts) for (int h = 1; h <= 14; ++h) { const double hz = hzOf(60 + p.up) * h; if (hz > 6500) break; bool there = false; for (Mode& m : all) there |= std::fabs(1200 * std::log2(m.hz / hz)) < 25; if (there) continue;
            const double a = amp(y, hz, (int)(.03 * SR), (int)(.13 * SR)), b = amp(y, hz, (int)(.23 * SR), (int)(.13 * SR)); all.push_back({hz, a, 1.5 * std::clamp(60 / std::max(6., 20 * std::log10(a / (b + 1e-9)) / .2), .4, .95)}); }
        for (auto& m : drum) { bool there = false; for (Mode& q : all) there |= std::fabs(1200 * std::log2(q.hz / (low * m[0]))) < 25; if (!there) all.push_back({low * m[0], amp(y, low * m[0], (int)(.03 * SR), (int)(.13 * SR)), m[2]}); }
        std::sort(all.begin(), all.end(), [](const Mode& a, const Mode& b) { return a.a * std::pow(a.hz, .3) > b.a * std::pow(b.hz, .3); }); std::vector<Mode> keep; // the loudest to the ear; the first eight twice, a few cents apart: many players are never quite together
        for (const Mode& m : all) { if ((int)keep.size() >= BodyModel::kModes) break; if (keep.size() < 16 && m.hz > 200) { const double q = std::exp2((4 + 2 * d.bi()) / 1200); keep.push_back({m.hz * q, m.a * .75, m.t60}); keep.push_back({m.hz / q, m.a * .65, m.t60 * .92}); } else keep.push_back(m); }
        while ((int)keep.size() > BodyModel::kModes) keep.pop_back(); std::sort(keep.begin(), keep.end(), [](const Mode& a, const Mode& b) { return a.hz < b.hz; }); double sum = 0; for (Mode& m : keep) { m.a *= std::min(5., 1 + std::pow(m.hz / 900, 1.2)); sum += m.a * m.a; } // a body is struck by a soft beater (Body.h), which takes the top off: this gives it back
        // its noise, which has no pitch because a body's noise stays where it is on every key: skin, bows and tongues at the start, then the air of a room, both as coarse as the rest
        BodyModel b; Buf n(BodyModel::kNoise); float a1 = 0, a2 = 0, a3 = 0, top = 0; for (int i = 0; i < BodyModel::kNoise; ++i) { const float w = d.bi(), s = i / BodyModel::kRate; a1 += (w - a1) * .09f; a2 += (w - a2) * .5f; a3 += (a2 - a3) * .2f; n[i] = i < BodyModel::kStrike ? 5 * a1 * std::exp(-s / .035f) * std::min(1.f, s / .002f) + 1.5f * (a2 - a3) * std::exp(-s / .06f) * std::min(1.f, s / .004f) : a2 - a3; }
        for (int part = 0; part < 2; ++part) { const int from = part ? BodyModel::kStrike : 0, to = part ? BodyModel::kNoise : BodyModel::kStrike; float m = 1e-6f; for (int i = from; i < to; ++i) m = std::max(m, std::fabs(n[i])); for (int i = from; i < to; ++i) b.noise[i] = BodyModel::pack(.95f * n[i] / m); }
        fprintf(out, "@%s\n{", file[c]); for (Mode& m : keep) fputs(num(m.hz / hzOf(60)).c_str(), out); for (Mode& m : keep) fputs(num(m.a / std::sqrt(sum)).c_str(), out); for (Mode& m : keep) fputs(num(m.t60).c_str(), out); fprintf(out, "}\n");
        std::string s; for (size_t i = 0; i < b.noise.size(); i += 4) { uint32_t u = 0; for (int k = 0; k < 4; ++k) u = u << 8 | b.noise[i + k]; char q[5]; for (int k = 4; k >= 0; --k) { int v = 40 + u % 85; u /= 85; if (v >= 63) ++v; if (v >= 92) ++v; q[k] = (char)v; } s.append(q, 5); }
        fprintf(out, "%s\n%d, 0.0f, .5f, .3f, .01f, .5f, 261.63f\n", s.c_str(), (int)keep.size()); printf("%s: %d players, %d partials found, %d kept, the longest rings %.2f s\n", file[c], (int)parts.size(), (int)all.size(), (int)keep.size(), [&] { double t = 0; for (Mode& m : keep) t = std::max(t, m.t60); return t; }());
    }
    fclose(out);
}
