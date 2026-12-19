// Missed keys and CPU load per preset, played through the standalone app's own Player in 10 ms callbacks, as Windows
// audio hands them out (MIDI that arrives during one callback is played at the start of the next, as in the app).
//   g++ -std=c++17 -O2 -w -I. dev/bench/keys.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/keys
//   /tmp/keys cpu [first last]      every preset's cost with 8 notes: share of real time, worst callback
//   /tmp/keys keys [first last]     every preset with six ways of playing: which keys make no difference to the sound
//   /tmp/keys axe ["Preset name"]   every Axechops phrase with Axechops on and no song: does an 80 ms key sound, and how soon
// A key counts as missed when the sound with it and without it differ by less than a quarter of what that key makes alone,
// from the moment it is pressed until 150 ms after it is let go (at least 200 ms). Keys that make nothing alone in that time
// (slow attacks) are not judged.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "../../app/Player.h"
using namespace engine;

namespace platform {
int setting(const char*, int otherwise) { return otherwise; }
void remember(const char*, int) {}
std::vector<std::string> midiInputs() { return {}; }
std::vector<std::string> flMidiInputs() { return {}; }
}

static constexpr int kRate = 48000, kCall = 480; // 10 ms
struct Ev { double t; uint32_t m; int id; };
struct Pattern { const char* name; std::vector<Ev> ev; double len; std::vector<int> probes; };
static uint32_t on(int n, int v) { return (uint32_t)(0x90 | n << 8 | v << 16); }
static uint32_t off(int n) { return (uint32_t)(0x80 | n << 8); }

static std::vector<Pattern> patterns() {
    std::vector<Pattern> ps;
    auto line = [](const char* name, std::vector<int> notes, double every, double hold, int vel) {
        Pattern p{name, {}, notes.size() * every + .3, {}}; for (size_t i = 0; i < notes.size(); ++i) { p.ev.push_back({i * every, on(notes[i], vel), (int)i}); p.ev.push_back({i * every + hold, off(notes[i]), (int)i}); }
        for (size_t i = 1; i < notes.size(); i += 2) p.probes.push_back((int)i); return p; };
    ps.push_back(line("taps", {60, 64, 67, 72, 67, 64, 60, 62}, .25, .08, 100));
    ps.push_back(line("fast", {60, 62, 64, 65, 67, 65, 64, 62}, .125, .04, 100));
    ps.push_back(line("legato", {60, 62, 64, 65, 67, 69, 71, 72}, .3, .33, 100));
    ps.push_back(line("repeat", {64, 64, 64, 64, 64, 64}, .12, .06, 100));
    ps.push_back(line("soft", {60, 64, 67, 72, 67, 64, 60, 62}, .25, .08, 25));
    { Pattern p{"chord+tune", {}, 1.9, {3, 4, 5, 6}}; int id = 0; for (int n : {48, 55, 60}) { p.ev.push_back({0, on(n, 90), id}); p.ev.push_back({1.6, off(n), id}); ++id; }
      double t = .4; for (int n : {72, 74, 76, 79}) { p.ev.push_back({t, on(n, 100), id}); p.ev.push_back({t + .2, off(n), id}); ++id; t += .3; } ps.push_back(p); }
    for (auto& p : ps) std::stable_sort(p.ev.begin(), p.ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    return ps;
}

// The sound of one preset playing a pattern: all of it, all but key `skip`, or only key `only`. Mono, after a 0.3 s lead-in.
static std::vector<float> play(int preset, const Pattern& pat, int skip, int only, bool multi = false) {
    auto p = std::make_unique<Player>(); p->start(kRate); p->ins.loadPreset(preset); p->ins.synth.setMulticore(multi);
    std::vector<float> buf(kCall * 2), out; const int lead = (int)(.3 * kRate) / kCall, calls = lead + (int)((pat.len + .5) * kRate) / kCall; size_t e = 0;
    for (int c = 0; c < calls; ++c) {
        const double t = (double)(c - lead) * kCall / kRate; // what has arrived before this callback starts
        while (e < pat.ev.size() && pat.ev[e].t <= t) { const Ev& x = pat.ev[e++]; if (x.id == skip || (only >= 0 && x.id != only)) continue; p->midi(x.m); }
        p->render(buf.data(), kCall, 2); if (c >= lead) for (int i = 0; i < kCall; ++i) out.push_back(.5f * (buf[2 * i] + buf[2 * i + 1]));
    }
    return out;
}
static double rms(const std::vector<float>& a, const std::vector<float>* b, size_t from, size_t n) {
    double s = 0; n = std::min(n, a.size() - std::min(from, a.size())); if (!n) return 0;
    for (size_t i = from; i < from + n; ++i) { const double d = a[i] - (b ? (*b)[i] : 0.f); s += d * d; } return std::sqrt(s / n);
}

int main(int argc, char** argv) {
    const std::string what = argc > 1 ? argv[1] : "keys"; int first = argc > 2 ? atoi(argv[2]) : 1, last = argc > 3 ? atoi(argv[3]) : kNumPresets - 1;
    first = std::max(first, 1); last = std::min(last, kNumPresets - 1);
    if (what == "cpu") { // 4 held + 4 played on top, the way a player leans on a pad or a lead
        Pattern p{"cpu", {}, 2.6, {}}; int id = 0; for (int n : {48, 60, 64, 67}) { p.ev.push_back({0, on(n, 100), id}); p.ev.push_back({2.2, off(n), id}); ++id; }
        for (int k = 0; k < 4; ++k) { p.ev.push_back({.4 + .45 * k, on(72 + 2 * k, 100), id}); p.ev.push_back({.75 + .45 * k, off(72 + 2 * k), id}); ++id; }
        struct Row { int i; double share, worst, shareMc; }; std::vector<Row> rows;
        for (int i = first; i <= last; ++i) {
            for (int mc = 0; mc < 2; ++mc) {
                auto pl = std::make_unique<Player>(); pl->start(kRate); pl->ins.loadPreset(i); pl->ins.synth.setMulticore(mc != 0);
                std::vector<float> buf(kCall * 2); const int calls = (int)(p.len * kRate) / kCall; size_t e = 0; double total = 0, worst = 0;
                for (int c = 0; c < calls; ++c) {
                    const double t = (double)c * kCall / kRate; while (e < p.ev.size() && p.ev[e].t <= t) pl->midi(p.ev[e++].m);
                    const auto a = std::chrono::steady_clock::now(); pl->render(buf.data(), kCall, 2); const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count();
                    total += s; worst = std::max(worst, s);
                }
                if (!mc) rows.push_back({i, total / p.len, worst / (kCall / (double)kRate), 0}); else rows.back().shareMc = total / p.len;
            }
        }
        std::sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) { return a.share > b.share; });
        double sum = 0; for (auto& r : rows) sum += r.share;
        printf("%zu presets, 8 notes: mean %.1f %% of real time on one core\nheaviest (one core %%, worst 10 ms callback %%, multicore %%):\n", rows.size(), 100 * sum / rows.size());
        for (size_t k = 0; k < rows.size() && k < 40; ++k) printf("  %5.1f  %6.1f  %5.1f  %s / %s\n", 100 * rows[k].share, 100 * rows[k].worst, 100 * rows[k].shareMc, kCategories[kPresets[rows[k].i].category], kPresets[rows[k].i].name);
        return 0;
    }
    if (what == "axe") {
        int preset = 1; if (argc > 2) for (int i = 1; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, argv[2])) preset = i;
        std::atomic<int> next{0}; std::mutex m; std::vector<double> soon; std::vector<int> silent;
        auto work = [&] {
            for (int c; (c = next++) < kNumChops;) {
                auto p = std::make_unique<Player>(); p->start(kRate); p->ins.loadPreset(preset); ChopSettings s; s.on = 1; s.chop = c; p->ins.synth.setChops(s);
                std::vector<float> buf(kCall * 2); const int lead = (int)(.3 * kRate) / kCall, calls = lead + (int)(.6 * kRate) / kCall; double heard = -1;
                for (int k = 0; k < calls && heard < 0; ++k) {
                    const double t = (double)(k - lead) * kCall / kRate; if (k == lead) p->midi(on(60, 100)); if (k == lead + (int)(.08 * kRate) / kCall) p->midi(off(60));
                    p->render(buf.data(), kCall, 2); if (k >= lead && t < .23) for (int i = 0; i < kCall; ++i) if (std::fabs(buf[2 * i]) > 1e-3f || std::fabs(buf[2 * i + 1]) > 1e-3f) { heard = t + (double)i / kRate; break; }
                }
                std::lock_guard<std::mutex> g(m); if (heard < 0) silent.push_back(c); else soon.push_back(heard);
            }
        };
        std::vector<std::thread> ts; for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); ++k) ts.emplace_back(work); for (auto& t : ts) t.join();
        std::sort(soon.begin(), soon.end()); std::sort(silent.begin(), silent.end());
        printf("%s, %d phrases, an 80 ms key: %zu silent, the rest sound after %.1f ms (median), %.1f ms (worst)\n", kPresets[preset].name, kNumChops, silent.size(), soon.empty() ? 0 : 1000 * soon[soon.size() / 2], soon.empty() ? 0 : 1000 * soon.back());
        for (size_t k = 0; k < silent.size() && k < 8; ++k) printf("  silent: %s\n", kChops[silent[k]].name);
        return 0;
    }
    const auto pats = patterns(); std::atomic<int> next{first}; std::mutex out; int missed = 0, judged = 0, unjudged = 0;
    auto work = [&] {
        for (int i; (i = next++) <= last;) {
            std::string line;
            for (const auto& pat : pats) {
                const auto all = play(i, pat, -1, -1);
                for (int k : pat.probes) {
                    double t = -1, u = 0; for (auto& x : pat.ev) if (x.id == k) { if ((x.m & 0xF0) == 0x90 && t < 0) t = x.t; else if ((x.m & 0xF0) == 0x80) u = x.t; }
                    const size_t from = (size_t)(std::ceil(t * kRate / kCall) * kCall), n = (size_t)(std::max(.2, u - t + .15) * kRate);
                    const auto without = play(i, pat, k, -1), alone = play(i, pat, -1, k);
                    const double made = rms(alone, nullptr, from, n), diff = rms(all, &without, from, n);
                    std::lock_guard<std::mutex> g(out);
                    if (made < 3e-4) { ++unjudged; continue; }
                    ++judged; if (diff < .25 * made) { ++missed; char s[96]; std::snprintf(s, sizeof s, " %s#%d(%.2f)", pat.name, k, diff / made); line += s; }
                }
            }
            if (!line.empty()) { std::lock_guard<std::mutex> g(out); printf("MISSED %3d %s / %s%s:%s\n", i, kCategories[kPresets[i].category], kPresets[i].name, kPresets[i].sequence ? " (sequence)" : "", line.c_str()); fflush(stdout); }
        }
    };
    std::vector<std::thread> ts; for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); ++k) ts.emplace_back(work); for (auto& t : ts) t.join();
    printf("presets %d to %d: %d keys judged, %d missed, %d not judged (nothing in 200 ms even alone)\n", first, last, judged, missed, unjudged);
    return 0;
}
