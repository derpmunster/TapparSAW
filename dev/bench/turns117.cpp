// Does anything burst or click when one knob or one list is changed while a chord sounds (1.17)?
// Every list goes to each of its entries and back, every knob to five places and back, at once, as a click on the window or a step drawn in automation does it; and every knob is swept up, down and home in steps
// of 10 ms, as a controller or an automation line does it. What sounds then is held against the same chord with the old and with the new setting from the start:
//   turns117 [+sound ...] [parameter ...]  ->  sound | parameter | from > to | burst: how far the loudness (5 ms) rises over both, dB | click: the same for what is over 6 kHz (1 ms), dB, | where that click stands under the sound, dB
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
constexpr int SR = 48000, AT = SR * 6 / 10, BACK = SR * 11 / 10, END = SR * 16 / 10, BLOCK = 240;
struct Look { std::vector<float> loud, high; }; // per 5 ms, per 1 ms
struct Base { const char* name; const char* preset; bool all; };
static const Base kBases[] = {{"plain saws", "Init", false}, {"every effect", "Init", true}, {"Aurora Supersaw", nullptr, false}, {"Stadium Lead", nullptr, false}, {"Acid Strings", nullptr, false}, {"Living Strings", nullptr, false}, {"Infinite Wall", nullptr, false}, {"Concert Grand", nullptr, false}, {"dark saws", "Init", false}, {"a sine", "Init", false}, {"a sine and every effect", "Init", true}};
static std::unique_ptr<Instrument> open(const Base& b) {
    auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(SR); s.setTempo(120); s.setMulticore(false); int p = 0; const std::string n = b.preset ? b.preset : b.name;
    for (int i = 0; i < kNumPresets; ++i) if (n == kPresets[i].name) p = i; if (p || n == "Init") in->loadPreset(p); else std::printf("no %s\n", n.c_str());
    auto put = [&](int q, float r) { s.set(q, toNorm(q, r)); };
    if (b.all) { put(DistMix, .4f); put(DistDrive, .4f); put(PhMix, .4f); put(ChMix, .4f); put(DlMix, .3f); put(DlFeed, .5f); put(RvMix, .3f); put(CMix, .5f); put(EOn, 1); put(E1G, 5); put(E2G, -5); put(Reso, .5f); put(SubLevel, .4f); put(O2Level, .6f); put(O3Level, .5f); put(LFilter, .1f); put(L2To, 5); put(L2Amt, .1f); put(MMode, 1); put(MAmount, .5f); }
    if (!std::strcmp(b.name, "dark saws")) { put(Cutoff, 220); put(FEnv, 0); put(FKey, 0); put(Reso, .2f); } // where nothing hides a click
    if (!std::strncmp(b.name, "a sine", 6)) { put(O1Level, 0); put(O2Level, .8f); put(O2Wave, 3); put(O3Level, 0); put(SubLevel, 0); if (b.all) { put(DistMix, 0); put(LFilter, 0); put(L2Amt, 0); put(MMode, 0); } }
    put(Volume, toReal(Volume, s.get(Volume)) - 12); return in; // far from where the output is held back
}
template <class Turn> static Look play(const Base& b, Turn turn) {
    auto in = open(b); Synth& s = in->synth; turn(s, -1); static thread_local std::vector<float> L(END), R(END); int k = 0;
    const bool one = toReal(VMode, s.get(VMode)) > .5f;
    for (int key : one ? std::vector<int>{57} : std::vector<int>{45, 57, 60, 64}) { VoiceInput v; v.pitchCents = 100.f * key; v.velocity = .8f; v.gainL = v.gainR = .5f; s.noteOn(v); }
    for (int i = 0; i < END; i += BLOCK) { turn(s, i); s.render(&L[i], &R[i], BLOCK); }
    Look x; float a[2] = {}, c[2] = {}, e = 0, h = 0; (void)k;
    for (int i = 0; i < END; ++i) {
        const float in2[2] = {L[i], R[i]}; for (int q = 0; q < 2; ++q) { const float g = .54f; /* two one-pole high-passes at 6 kHz */ a[q] += (in2[q] - a[q]) * g; const float y = in2[q] - a[q]; c[q] += (y - c[q]) * g; const float z = y - c[q]; e += in2[q] * in2[q]; h += z * z; }
        if (i % 48 == 47) { x.high.push_back(std::sqrt(h / 96)); h = 0; } if (i % 240 == 239) { x.loud.push_back(std::sqrt(e / 480)); e = 0; }
    }
    return x;
}
static float most(const std::vector<float>& v, int at, int reach) { float m = 0; for (int i = std::max(0, at - reach); i < std::min((int)v.size(), at + reach); ++i) m = std::max(m, v[i]); return m; }
static float db(float x) { return 20 * std::log10(std::max(x, 1e-9f)); }
struct Bad { float burst = -99, click = -99, under = -99; };
static Bad compare(const Look& s, const std::vector<const Look*>& still, int from, int to) { // samples
    Bad b; for (int i = from / 240; i < to / 240; ++i) { float m = 1e-5f; for (auto* x : still) m = std::max(m, most(x->loud, i, 20)); b.burst = std::max(b.burst, db(s.loud[i] / m)); }
    for (int i = from / 48; i < to / 48; ++i) { float m = 1e-5f, l = 1e-5f; for (auto* x : still) { m = std::max(m, most(x->high, i, 100)); l = std::max(l, most(x->loud, i / 5, 20)); } const float c = db(s.high[i] / m); if (c > b.click) { b.click = c; b.under = db(s.high[i] / l); } }
    return b;
}
int main(int argc, char** argv) {
    struct Job { int b, p; }; std::vector<Job> jobs; int sounds = 0; for (int a = 1; a < argc; ++a) sounds += argv[a][0] == '+';
    for (int b = 0; b < (int)std::size(kBases); ++b) { bool in = !sounds; for (int a = 1; a < argc; ++a) in |= argv[a][0] == '+' && !std::strcmp(argv[a] + 1, kBases[b].name); if (!in) continue;
        for (int p = 0; p < NumParams; ++p) { bool on = argc < 2 + sounds; for (int a = 1; a < argc; ++a) on |= !std::strcmp(argv[a], kParams[p].id); if (on && p != Volume) jobs.push_back({b, p}); } }
    std::vector<Look> stills(std::size(kBases)); std::atomic<size_t> next{0}; std::vector<std::vector<std::string>> out(jobs.size()); std::vector<std::thread> t;
    { std::atomic<int> n{0}; std::vector<std::thread> w; for (int q = 0; q < 4; ++q) w.emplace_back([&] { for (int b; (b = n++) < (int)std::size(kBases);) stills[b] = play(kBases[b], [](Synth&, int) {}); }); for (auto& x : w) x.join(); }
    for (int q = 0; q < 4; ++q) t.emplace_back([&] { for (size_t j; (j = next++) < jobs.size();) {
        const Base& b = kBases[jobs[j].b]; const int p = jobs[j].p; const float home = open(b)->synth.get(p); std::vector<float> places;
        if (jumps(p)) { const int n = (int)std::lround(kParams[p].hi - kParams[p].lo); for (int i = 0; i <= n; ++i) places.push_back((float)i / std::max(1, n)); } else places = {0, .25f, .5f, .75f, 1};
        std::vector<Look> held; char line[256], from[64], to[64]; formatValue(p, home, from, 64);
        for (float v : places) { held.push_back(play(b, [&](Synth& s, int i) { if (i < 0) s.set(p, v); }));
            if (std::fabs(v - home) < 1e-4f) continue; const Look s = play(b, [&](Synth& x, int i) { if (i == AT) x.set(p, v); if (i == BACK) x.set(p, home); });
            const std::vector<const Look*> two{&stills[jobs[j].b], &held.back()}; const Bad go = compare(s, two, AT, BACK), back = compare(s, two, BACK, END); formatValue(p, v, to, 64);
            std::snprintf(line, sizeof line, "%s\t%s\t%s > %s\t%.1f\t%.1f\t%.1f", b.name, kParams[p].id, from, to, go.burst, go.click, go.under); out[j].push_back(line);
            std::snprintf(line, sizeof line, "%s\t%s\t%s > %s\t%.1f\t%.1f\t%.1f", b.name, kParams[p].id, to, from, back.burst, back.click, back.under); out[j].push_back(line); }
        if (!jumps(p)) { // home, up to the top, down to the bottom, home again
            const Look s = play(b, [&](Synth& x, int i) { if (i < AT / 3 || i % 480) return; const float u = std::min(1.f, (float)(i - AT / 3) / (END - AT / 3)) * 3; x.set(p, u < 1 ? home + (1 - home) * u : u < 2 ? 2 - u : home * (u - 2)); });
            std::vector<const Look*> all{&stills[jobs[j].b]}; for (auto& h : held) all.push_back(&h); const Bad z = compare(s, all, AT / 3, END);
            std::snprintf(line, sizeof line, "%s\t%s\tsweep\t%.1f\t%.1f\t%.1f", b.name, kParams[p].id, z.burst, z.click, z.under); out[j].push_back(line); }
    } });
    for (auto& x : t) x.join(); for (auto& o : out) for (auto& l : o) std::puts(l.c_str());
}
