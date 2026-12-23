// 1.16: the measuring bench for every guitar and bass preset. guitars116.py runs it on four cores, writes the table and compares runs.
//   guitars116 rows <from> <step> [wav folder]    one line of numbers a preset (tab separated, the names on the first line), and its test line as a wav
//   guitars116 one "<preset>" [wav folder]        the same for one preset
//   guitars116 range [from step]                  every phrase in every key on every guitar and bass: notes outside the instrument
//   guitars116 notes "<preset>" <wav folder> [vel]  single notes from the lowest string up two octaves, 1.2 s each, as wavs named by the note they sound
//   guitars116 line "<preset>" <notes.txt> <out.wav>  plays a list of notes (seconds on, seconds off, note as it sounds, velocity 0..1), one a line
//   guitars116 low "<preset>"                     every semitone from low B up two octaves, three velocities: loudness, deepest tone
// Compile from the repository root: g++ -std=c++17 -O2 -w dev/bench/guitars116.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/g116
#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#define private public
#include "../../engine/Instrument.h"
#undef private
using namespace engine;
typedef std::vector<float> Vec;
static const double SR = 48000;

static void fft(std::vector<std::complex<float>>& a) {
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j |= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const double an = -6.283185307179586 / len; std::vector<std::complex<float>> w(len / 2); for (size_t k = 0; k < len / 2; ++k) w[k] = {(float)std::cos(an * k), (float)std::sin(an * k)};
        for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { const auto u = a[i + k], v = a[i + k + len / 2] * w[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; } }
}
struct Spec { std::vector<float> p; double hz; double band(double lo, double hi) const { double s = 0; for (size_t i = (size_t)std::ceil(lo / hz); i < p.size() && i * hz < hi; ++i) s += p[i]; return s; } double peak(double f, double w) const { double m = 0; for (size_t i = (size_t)std::max(1., std::floor(f * (1 - w) / hz)); i < p.size() && i * hz <= f * (1 + w) + hz; ++i) m = std::max(m, (double)p[i]); return m; } };
static Spec spec(const Vec& x, double from, double len, size_t pad = 0) { // a Hann window's power spectrum
    const long a = (long)(from * SR), n = (long)(len * SR); size_t N = 1; while (N < (size_t)n) N <<= 1; N = std::max(N, pad); std::vector<std::complex<float>> b(N); double w2 = 0;
    for (long i = 0; i < n; ++i) { const float w = (float)(.5 - .5 * std::cos(6.283185307 * (i + .5) / n)); w2 += w * w; if (a + i >= 0 && a + i < (long)x.size()) b[i] = x[a + i] * w; } fft(b);
    Spec s; s.hz = SR / N; s.p.resize(N / 2); for (size_t i = 0; i < N / 2; ++i) s.p[i] = (float)(2 * std::norm(b[i]) / (w2 * N)); return s;
}
static double dB(double p) { return 10 * std::log10(p + 1e-14); }

template <class H> auto squeakOf(H& h, int) -> decltype(h.squeak) { return h.squeak; } // up to 1.15 the hand squeaked at every jump
template <class H> float squeakOf(H&, long) { return 0; }
struct Rig {
    std::unique_ptr<Instrument> ins = std::make_unique<Instrument>(); Synth& s = ins->synth; Vec L, R; uint32_t last[Synth::kAll] = {}, sq[Synth::kAll] = {}, bz[Synth::kAll] = {}; float hit[Synth::kAll]; 
    int squeaks = 0, buzzes = 0; double buzzTop = -99, squeakTop = -99; struct On { double t; float cents, vel; int v; }; std::vector<On> ons;
    Rig(int preset) { std::fill(hit, hit + Synth::kAll, 1.f); s.setSampleRate(SR); ins->loadPreset(preset); s.setMulticore(false); s.set(ModWheel, 0);
        if (const char* e = std::getenv("SET")) { int p, k; float v; while (std::sscanf(e, " %d=%f%n", &p, &v, &k) == 2) { s.set(p, toNorm(p, v)); e += k; } } } // SET="53=.1 54=.6": settings by their place in the list, tried on without a preset
    void run(double seconds) { const long from = (long)L.size(), n = std::lround(seconds * SR); L.resize(from + n); R.resize(from + n);
        for (long i = from; i < from + n; i += 48) { s.render(&L[i], &R[i], (int)std::min<long>(48, from + n - i)); look(i / SR); } }
    void look(double t) { for (int v = 0; v < Synth::kAll; ++v) { Voice& x = s.voices[v]; if (!x.active || x.parked) continue; auto& h = x.ins.gt.human;
        const float rise = x.ins.gt.riseT, was = hit[v]; hit[v] = rise; if (rise >= was) continue; ons.push_back({t, 6900 + 1200 * std::log2(std::max(x.ins.gt.struckHz, 1.f) / 440), x.ins.gt.x0, v}); // a stroke: the string comes up again from nothing
        const float ref = std::max(1e-6f, h.x0); if (const float q = squeakOf(h, 0); q > 1e-4f) { ++squeaks; squeakTop = std::max(squeakTop, 20 * std::log10((double)q / ref)); } if (h.buzz > 1e-4f) { ++buzzes; buzzTop = std::max(buzzTop, 20 * std::log10((double)h.buzz / ref)); } } }
    int on(int key, float vel) { VoiceInput v; v.pitchCents = 100.f * key; v.gainL = v.gainR = .7f; v.velocity = vel; return s.noteOn(v); }
    Vec mono() const { Vec m(L.size()); for (size_t i = 0; i < m.size(); ++i) m[i] = .5f * (L[i] + R[i]); return m; }
    Vec env() const { const size_t h = 480; Vec e(L.size() / h); for (size_t k = 0; k < e.size(); ++k) { double p = 0; for (size_t i = k * h; i < (k + 1) * h; ++i) p += .5 * ((double)L[i] * L[i] + (double)R[i] * R[i]); e[k] = (float)dB(p / h); } return e; }
};
static double loudness(const Vec& L, const Vec& R) { // K weighting, 400 ms blocks, the two gates (ITU-R BS.1770)
    double sum[2] = {}; const size_t n = L.size(), hop = 4800; std::vector<double> z(n / hop + 1); 
    for (int c = 0; c < 2; ++c) { const Vec& x = c ? R : L; double a1 = 0, a2 = 0, b1 = 0, b2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0; (void)a1; (void)a2; (void)b1; (void)b2; double u1 = 0, u2 = 0, v1 = 0, v2 = 0;
        for (size_t i = 0; i < n; ++i) { const double in = x[i], y = 1.53512485958697 * in - 2.69169618940638 * x1 + 1.19839281085285 * x2 + 1.69065929318241 * y1 - .73248077421585 * y2; x2 = x1; x1 = in; y2 = y1; y1 = y; const double w = y - 2 * u1 + u2 + 1.99004745483398 * v1 - .99007225036621 * v2; u2 = u1; u1 = y; v2 = v1; v1 = w; z[i / hop] += w * w; } }
    std::vector<double> b; for (size_t k = 0; k + 4 <= n / hop; ++k) b.push_back((z[k] + z[k + 1] + z[k + 2] + z[k + 3]) / (4 * hop)); (void)sum;
    auto mean = [&](double gate) { double s = 0; int m = 0; for (double v : b) if (-.691 + dB(v) > gate) s += v, ++m; return m ? -.691 + dB(s / m) : -99.; }; return mean(mean(-70) - 10);
}
static void wav(const std::string& f, const Vec& L, const Vec& R) { FILE* o = std::fopen(f.c_str(), "wb"); if (!o) return; const uint32_t n = (uint32_t)L.size() * 4; auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, o); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, o); };
    std::fwrite("RIFF", 1, 4, o); u32(36 + n); std::fwrite("WAVEfmt ", 1, 8, o); u32(16); u16(1); u16(2); u32(48000); u32(192000); u16(4); u16(16); std::fwrite("data", 1, 4, o); u32(n);
    for (size_t i = 0; i < L.size(); ++i) for (float x : {L[i], R[i]}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); } std::fclose(o); }

static int find(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::fprintf(stderr, "no preset %s\n", n); std::exit(2); }
static int modelIn(const Synth& s) { return (int)std::lround(s.norm[InsModel] * (kNumInstruments - 1)); }
struct Use { bool bass, solo, patterned; int low; int model; }; // low: the key that sounds the instrument's lowest open string (low E on a bass)
static bool ownPart(int preset) { return lickNamed(kPresets[preset].name) >= 0; } // 1.16, Part 3: a preset that plays a lick of its own
static void still(Synth& s) { s.set(SeqOn, 0); s.setChops(ChopSettings()); } // single notes, whatever the preset plays by itself
static Use kindOf(int preset, Synth& s) { const Preset& p = kPresets[preset]; const int m = modelIn(s); const bool low = toReal(O1Oct, s.norm[O1Oct]) < 1.5f; Use k; k.model = m; k.bass = p.category == 0 || low; k.solo = p.category == 1; k.patterned = s.norm[SeqOn] > .5f || ownPart(preset);
    const int oct = 12 * (2 - (int)std::lround(toReal(O1Oct, s.norm[O1Oct]))); k.low = k.bass ? 28 + oct : (m == MUkulele ? 60 : m == MMandolin ? 55 : m == MBanjo ? 50 : 40) + oct; return k; }
static void bright(const Vec& m, double t, bool bass, double& lev, double& br) { const double L = bass ? .075 : .09; const Spec q = spec(m, t + .004, L); double e = 0; const long a = (long)((t + .004) * SR), n = (long)(L * SR); for (long i = a; i < a + n && i < (long)m.size(); ++i) e += (double)m[i] * m[i]; lev = dB(e / n); br = bass ? dB(q.band(600, 5000)) - dB(q.band(30, 300)) : dB(q.band(800, 6000)) - dB(q.band(70, 800)); }
static double median(std::vector<double> v) { if (v.empty()) return NAN; std::sort(v.begin(), v.end()); return v.size() & 1 ? v[v.size() / 2] : .5 * (v[v.size() / 2 - 1] + v[v.size() / 2]); }

static void line(int preset, const char* folder) {
    const Preset& P = kPresets[preset]; Use K; double mute, rv, rvd, dl; int oct;
    { Rig r(preset); K = kindOf(preset, r.s); mute = r.s.norm[Ins3]; rv = toReal(RvMix, r.s.norm[RvMix]); rvd = toReal(RvDecay, r.s.norm[RvDecay]); dl = toReal(DlMix, r.s.norm[DlMix]); oct = (int)std::lround(toReal(O1Oct, r.s.norm[O1Oct])); }
    std::printf("%s\t%s\t%d\t%d\t%.2f\t%.2f\t%.1f\t%.2f\t%d", P.name, kCategories[P.category], K.model, oct, mute, rv, rvd, dl, K.patterned);
    auto plain = [&](Rig& r) { still(r.s); };
    // letting go: three keys held a second; when the sound is last heard over 40 dB under the note, and what is left a second later
    double worst[2] = {}, left = -99; const int keys[3] = {K.low, K.low + (K.bass ? 5 : 12), K.low + (K.bass ? 12 : 24)};
    double f0[2] = {}, lowAll[7] = {}, a1 = 0, sub = 0;
    for (int i = 0; i < 3; ++i) { Rig r(preset); plain(r); r.run(.05); const int v = r.on(keys[i], .75f); r.run(1); r.s.noteOff(v); r.run(2.2); const Vec e = r.env(); double pk = -99; for (int k = 5; k < 35; ++k) pk = std::max(pk, (double)e[k]); double t = 0; for (int k = 105; k < (int)e.size(); ++k) if (e[k] > pk - 40) t = (k - 104) * .01; worst[i > 0] = std::max(worst[i > 0], t); if (e[205] > pk - 90) left = std::max(left, (double)e[205] - pk);
        const Vec m = r.mono(); if (K.bass && i < 2) { const Spec q = spec(m, .10, .4, 1 << 17); const double hz = 440 * std::exp2((keys[i] - 12 * (2 - oct) - 69) / 12.); double top = 0; for (int h = 1; h <= 10; ++h) top = std::max(top, q.peak(h * hz, .015)); f0[i] = dB(q.peak(hz, .015)) - dB(top); }
        if (!K.bass && !i) { const Spec q = spec(m, .05, .5); sub = dB(q.band(16, 70)) - dB(q.band(16, 16000)); } }
    double lowOff = 0, clack = 0; if (K.bass) { static const int st[7] = {0, 3, 5, 7, 8, 10, 12}; static const double fing[7] = {-5.4, -2.0, -2.0, -3.6, -8.5, -8.0, -6.2}, pick[7] = {-10.1, -5.3, -4.5, -9.0, -14.6, -12.2, -11.1}; double lo[7], tot = 0;
        for (int i = 0; i < 7; ++i) { Rig r(preset); plain(r); r.run(.05); r.on(K.low + st[i], .75f); r.run(.6); const Spec q = spec(r.mono(), .08, .47); lo[i] = q.band(20, 120); if (i == 2) tot = q.band(20, 10000); if (!i) clack = dB(q.band(800, 1600)) - dB(q.band(20, 10000)); }
        double n1 = 99, x1 = -99, n2 = 99, x2 = -99; for (int i = 0; i < 7; ++i) { const double v = dB(lo[i]) - dB(tot); n1 = std::min(n1, v - fing[i]); x1 = std::max(x1, v - fing[i]); n2 = std::min(n2, v - pick[i]); x2 = std::max(x2, v - pick[i]); }
        const double o1 = n1 < -3 ? n1 : x1, o2 = n2 < -3 ? n2 : x2; lowOff = std::fabs(o1) < std::fabs(o2) ? o1 : o2; } // the thinnest of the seven notes if it is too thin, or else the fattest
    std::printf("\t%.2f\t%.2f\t%.0f\t%.1f\t%.1f\t%.1f\t%.1f\t%.1f", worst[0], worst[1], left, K.bass ? f0[0] : 0., K.bass ? f0[1] : 0., K.bass ? lowOff : 0., K.bass ? clack : 0., K.bass ? 0. : sub);
    // squeaks and buzz: a plain low line of 32 eighths, normal, then hard
    static const int jump[32] = {0, 3, 5, 7, 0, 7, 10, 5, 0, 5, 3, 8, 7, 3, 0, 7, 12, 17, 13, 20, 15, 12, 19, 14, 12, 18, 15, 24, 19, 12, 16, 13}; int sq = 0, bzN = 0, bzH = 0; double bzT = -99, sqT = -99;
    for (int h = 0; h < 2; ++h) { Rig r(preset); plain(r); r.run(.05); for (int i = 0; i < 32; ++i) { const int v = r.on(K.low + jump[i], h ? .95f : .7f); r.run(.2); r.s.noteOff(v); r.run(.05); } sq += r.squeaks; (h ? bzH : bzN) = r.buzzes; bzT = std::max(bzT, r.buzzTop); sqT = std::max(sqT, r.squeakTop); }
    std::printf("\t%d\t%.0f\t%d\t%d\t%.0f", sq, sqT, bzN, bzH, bzT);
    // soft to hard, and the same note again
    { double lv[3], br[3]; const int key = K.low + (K.bass ? 5 : 12); const float vel[3] = {.35f, .65f, .95f}; for (int i = 0; i < 3; ++i) { std::vector<double> a, b; Rig r(preset); plain(r); r.run(.05); for (int k = 0; k < 11; ++k) { const double t = r.L.size() / SR; const int v = r.on(key, vel[i]); r.run(.26); r.s.noteOff(v); r.run(.16); double x, y; bright(r.mono(), t, K.bass, x, y); a.push_back(x); b.push_back(y); } lv[i] = median(a); br[i] = median(b); }
      std::printf("\t%.1f\t%.1f", lv[2] - lv[0], br[2] - br[0]);
      Rig r(preset); plain(r); r.run(.05); std::vector<double> t, a, b; for (int k = 0; k < 33; ++k) { t.push_back(r.L.size() / SR); const int v = r.on(key, .7f); r.run(.26); r.s.noteOff(v); r.run(.08); } const Vec m = r.mono(); double x0, y0; bright(m, t[0], K.bass, x0, y0); for (int k = 1; k < 33; ++k) { double x, y; bright(m, t[k], K.bass, x, y); a.push_back(std::fabs(x - x0)); b.push_back(std::fabs(y - y0)); x0 = x; y0 = y; } std::printf("\t%.2f\t%.2f", median(a), median(b)); }
    // the test line: what the preset is for, and how loud it is
    { Rig r(preset); r.run(.05); const int o = 12 * (2 - oct);
      if (K.patterned) { const int lick = lickNamed(P.name); const double bpm = lick >= 0 ? kChops[lick].bpm : 100; r.s.setTempo(bpm); std::vector<int> v; const bool chord = r.s.norm[SeqMode] > .5f && lick < 0; const int c = lick >= 0 ? K.low + ((kChops[lick].root - K.low) % 12 + 12) % 12 : K.bass ? K.low + 8 : K.low + (K.model == MUkulele ? 0 : 8); /* a lick in the key it was written in */ v.push_back(r.on(c, .8f)); if (chord) { v.push_back(r.on(c + 4, .8f)); v.push_back(r.on(c + 7, .8f)); } r.run(8 * 4 * 60 / bpm); for (int k : v) r.s.noteOff(k); r.run(1.5);
          // how it is played: the strokes (notes starting within 40 ms are one), bar by bar
          struct St { double t; float vel; std::set<int> notes; }; std::vector<St> st; for (auto& q : r.ons) { if (st.empty() || q.t - st.back().t > .04) st.push_back({q.t, q.vel, {}}); st.back().notes.insert((int)std::lround(q.cents / 100)); st.back().vel = std::max(st.back().vel, q.vel); }
          const Vec e = r.env(); const double beat = 60 / bpm, t0 = st.empty() ? 0 : st[0].t; std::map<int, std::set<std::pair<int, int>>> bars; std::map<int, std::set<int>> rhythm; std::vector<double> lev, off; for (auto& q : st) { const double pos = (q.t - t0) / beat * 4, g = std::round(pos); const int b = (int)g / 16; if (b >= 8) continue; off.push_back((pos - g) * beat / 4 * 1000); for (int n : q.notes) bars[b].insert({(int)g % 16, n}); rhythm[b].insert((int)g % 16); double top = -99; for (int k = (int)(q.t * 100); k < (int)(q.t * 100) + 6 && k < (int)e.size(); ++k) top = std::max(top, (double)e[k]); lev.push_back(top); }
          double alike = 0; int pairs = 0; for (int b = 1; b < 8; ++b) { size_t both = 0; for (auto& x : bars[b]) both += bars[b - 1].count(x); const size_t all = bars[b].size() + bars[b - 1].size() - both; if (all) alike += (double)both / all, ++pairs; } std::set<std::set<int>> kinds; for (int b = 0; b < 8; ++b) kinds.insert(rhythm[b]); std::sort(lev.begin(), lev.end()); double sd = 0; for (double x : off) sd += x * x;
          std::printf("\t%.0f\t%d\t%.1f\t%.1f\t%.1f", pairs ? 100 * alike / pairs : 0., (int)kinds.size(), lev.empty() ? 0. : lev[(size_t)(.9 * (lev.size() - 1))] - lev[(size_t)(.1 * (lev.size() - 1))], off.empty() ? 0. : std::sqrt(sd / off.size()), st.size() / 8.);
      } else {
          auto play = [&](std::vector<int> k, double len, double gap, float vel) { std::vector<int> v; for (int x : k) v.push_back(r.on(x, vel)); r.run(len); for (int x : v) r.s.noteOff(x); r.run(gap); };
          if (K.bass) { static const int n[16] = {0, 0, 12, 0, 3, 3, 5, 7, 8, 8, 20, 8, 10, 10, 7, 5}; static const float ve[16] = {.8f, .55f, .7f, .6f, .75f, .55f, .7f, .6f, .8f, .55f, .7f, .6f, .75f, .55f, .7f, .6f}; for (int q = 0; q < 2; ++q) for (int i = 0; i < 16; ++i) play({K.low + n[i]}, i % 4 == 3 ? .15 : .22, i % 4 == 3 ? .1 : .03, ve[i]); }
          else if (K.solo) { static const int n[14] = {17, 20, 22, 24, 22, 20, 17, 15, 17, 20, 24, 27, 24, 22}; static const double le[14] = {.5, .25, .25, 1, .25, .25, .5, 1, .5, .25, .25, .75, .25, 1.25}; for (int i = 0; i < 14; ++i) play({K.low + n[i]}, le[i] * .95, le[i] * .05, .72f + .06f * (i % 3)); }
          else { const int b = K.model == MUkulele ? 0 : K.model == MMandolin ? 5 : K.model == MBanjo ? 5 : 0; static const int c[4][4] = {{5, 12, 17, 20}, {1, 13, 17, 20}, {8, 12, 15, 20}, {3, 10, 15, 19}}; for (int q = 0; q < 4; ++q) { const int k0 = K.low + b; play({k0 + c[q][0] + (K.model == MUkulele ? 0 : 0), k0 + c[q][1], k0 + c[q][2], k0 + c[q][3]}, .9, .1, .75f); play({k0 + c[q][2]}, .23, .02, .7f); play({k0 + c[q][3]}, .23, .02, .75f); play({k0 + c[q][3] + 2}, .23, .02, .65f); play({k0 + c[q][3] + 4}, .23, .02, .8f); } }
          r.run(1); std::printf("\t\t\t\t\t");
      }
      double top = 0; for (size_t i = 0; i < r.L.size(); ++i) top = std::max(top, (double)std::max(std::fabs(r.L[i]), std::fabs(r.R[i]))); const int dt = (int)std::lround(toReal(DistType, r.s.norm[DistType])); std::printf("\t%.1f\t%.2f\t%.2f\n", loudness(r.L, r.R), top, dt == Effects::CleanAmp ? (toReal(DistDrive, r.s.norm[DistDrive]) >= .55f ? .25 : 0.) /* turned up: on the edge */ : toReal(DistMix, r.s.norm[DistMix]));
      if (folder) { std::string n = P.name; for (char& ch : n) if (ch == ' ' || ch == '/') ch = '_'; wav(std::string(folder) + "/" + n + ".wav", r.L, r.R); } }
    std::fflush(stdout);
}
static const char* kHead = "name\tcat\tmodel\toct\tmute\trv\trvdec\tdl\tpat\ttail_lo\ttail_mid\tleft1s\tf0_E1\tf0_A1\tlow_off\tclack\tsub\tsqueaks\tsqueak_db\tbuzz_n\tbuzz_h\tbuzz_db\tvel_lev\tvel_bri\tsame_lev\tsame_bri\talike\trhythms\tdyn\ttiming\tstrokes\tloud\tpeak\tdrive";

// Every phrase in every key: what the synth would play on each guitar and bass, without making the sound.
static int range(int from, int step) {
    int out = 0; struct T { const char* name; const char* preset; int lo, hi; }; static const T t[] = {{"Nylon", "Nylon Guitar", 40, 40 + 24 + 19}, {"Steel", "Steel Guitar", 40, 40 + 24 + 20}, {"Bass (fingers)", "Fingered Electric Bass", 28, 52 + 22}, {"Bass (jazz box)", "Flatwound Bass", 28, 52 + 20}, {"Baritone", "Baritone Guitar", 35, 59 + 20}, {"Nylon low", "Nylon Low Strings", 28, 52 + 19}, {"Ukulele", "Ukulele", 60, 69 + 15}, {"Mandolin", "Mandolin", 55, 76 + 20}, {"Banjo", "Banjo", 50, 62 + 22}, {"Jazz box", "Jazz Box Ballad", 40, 64 + 20}, {"Single coil", "Funk Single Coil", 40, 64 + 22}};
    int at = 0; for (const T& q : t) { if (at++ % step != from) continue; int p = -1; for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, q.preset)) p = i; if (p < 0) { std::printf("%s: no preset %s\n", q.name, q.preset); continue; }
        Rig r(p); still(r.s); const int oct = 12 * (2 - (int)std::lround(toReal(O1Oct, r.s.norm[O1Oct]))); long notes = 0, under = 0, over = 0; int lowest = 999, highest = 0; std::set<int> bad;
        for (int c = 0; c < kNumChops; ++c) for (int key = 0; key < 12; ++key) { for (int v = 0; v < Synth::kAll; ++v) r.s.voices[v].active = false; for (int v = 0; v < Synth::kVoices; ++v) r.s.isKey[v] = r.s.keyDown[v] = false; r.s.chop = {}; ChopSettings cs; cs.on = 1; cs.chop = c; r.s.setChops(cs); r.s.setTransport(false, 0); r.s.chopTake(); r.on(48 + key, .8f); 
            const double len = chopPassBeats(r.s.chopLive, true); for (double b = 0; b < len; b += 1 / 24.) { r.s.chopDue(); for (int v = Synth::kVoices; v < Synth::kChopEnd; ++v) if (r.s.voices[v].active && r.s.voices[v].age != r.last[v]) { r.last[v] = r.s.voices[v].age; const int n = (int)std::lround(r.s.target[v].pitchCents / 100) - oct; ++notes; lowest = std::min(lowest, n); highest = std::max(highest, n); if (n < q.lo) ++under, bad.insert(c); if (n > q.hi + (chopKind(r.s.chopPass[std::max(0, r.s.chop.next - 1)]) == kPlayHarmonic ? 12 : 0)) ++over, bad.insert(c); } r.s.chop.beat += 1 / 24.; } }
        std::printf("%-16s %8ld notes, lowest %d highest %d (range %d to %d): under %ld, over %ld, in %d phrases\n", q.name, notes, lowest, highest, q.lo, q.hi, under, over, (int)bad.size()); out += under + over > 0; std::fflush(stdout); }
    return out;
}
static void low(int preset) { Rig a(preset); const Use K = kindOf(preset, a.s); const int oct = 12 * (2 - (int)std::lround(toReal(O1Oct, a.s.norm[O1Oct])));
    std::printf("note | loudness soft normal hard (dB RMS of the first half second) | step to the next note (normal) | deepest tone under the strongest | under 120 Hz, dB of the note | 800-1600 Hz\n"); double was = 0;
    for (int n = 23; n <= 47; ++n) { double lv[3], f = 0, lo = 0, cl = 0; for (int i = 0; i < 3; ++i) { Rig r(preset); still(r.s); r.run(.05); r.on(n + oct, i == 0 ? .35f : i == 1 ? .7f : .95f); r.run(.6); const Vec m = r.mono(); const Spec q = spec(m, .06, .5, 1 << 17); lv[i] = dB(q.band(20, 16000)); if (i == 1) { const double hz = 440 * std::exp2((n - 69) / 12.); double top = 0; for (int h = 1; h <= 10; ++h) top = std::max(top, q.peak(h * hz, .015)); f = dB(q.peak(hz, .015)) - dB(top); lo = dB(q.band(20, 120)) - dB(q.band(20, 16000)); cl = dB(q.band(800, 1600)) - dB(q.band(20, 16000)); } }
        static const char* nm[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; std::printf("%2s%d  %6.1f %6.1f %6.1f  %+5.1f  %6.1f  %6.1f  %6.1f\n", nm[n % 12], n / 12 - 1, lv[0], lv[1], lv[2], n > 23 ? lv[1] - was : 0., f, lo, cl); was = lv[1]; } }

int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : ""; if (mode == "range") return range(argc > 3 ? atoi(argv[2]) : 0, argc > 3 ? atoi(argv[3]) : 1); if (mode == "low" && argc > 2) return low(find(argv[2])), 0;
    if (mode == "notes" && argc > 3) { const int p = find(argv[2]); Rig a(p); const Use K = kindOf(p, a.s); const int oct = 12 * (2 - (int)std::lround(toReal(O1Oct, a.s.norm[O1Oct])));
        for (int n = K.low - (K.model == 33 ? 5 : 0); n <= K.low + 24; ++n) { Rig r(p); still(r.s); r.run(.05); r.on(n, argc > 4 ? atof(argv[4]) : .7f); r.run(1.2); wav(std::string(argv[3]) + "/" + std::to_string(n - oct) + ".wav", r.L, r.R); } return 0; }
    if (mode == "line" && argc > 4) { const int p = find(argv[2]); Rig r(p); const int oct = 12 * (2 - (int)std::lround(toReal(O1Oct, r.s.norm[O1Oct]))); struct N { double a, b; float n, v; int id = -1; }; std::vector<N> q; if (FILE* f = std::fopen(argv[3], "r")) { N x; while (std::fscanf(f, "%lf %lf %f %f", &x.a, &x.b, &x.n, &x.v) == 4) q.push_back(x); std::fclose(f); }
        still(r.s); double end = 0; for (auto& x : q) end = std::max(end, x.b); const long total = (long)((end + 1) * SR); for (long i = 0; i < total; i += 96) { const double t = i / SR; for (auto& x : q) if (x.id >= 0 && t >= x.b) { r.s.noteOff(x.id); x.id = -2; } for (auto& x : q) if (x.id == -1 && t >= x.a) x.id = r.on((int)x.n + oct, x.v); r.run(96 / SR); }
        wav(argv[4], r.L, r.R); return 0; }
    if (mode == "one" && argc > 2) { std::puts(kHead); line(find(argv[2]), argc > 3 ? argv[3] : nullptr); return 0; }
    if (mode != "rows" || argc < 4) return std::fprintf(stderr, "see the head of dev/bench/guitars116.cpp\n"), 2;
    const int from = atoi(argv[2]), step = atoi(argv[3]); std::puts(kHead); int k = 0;
    for (int i = 0; i < kNumPresets; ++i) { float m = 0; for (auto& q : kPresets[i].set) if (q.first == InsModel) m = q.second; if (familyOf((int)m) == FamGuitar && (argc <= 5 || !std::strcmp(kCategories[kPresets[i].category], argv[5])) && k++ % step == from) line(i, argc > 4 && argv[4][0] ? argv[4] : nullptr); }
}
