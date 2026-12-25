// Projects made by an older engine, played by it and by today's: bash niilbongo/dev/old.sh <commit or tag>
//   old make <folder>   writes six projects of every kit: as it is, with an FX state and a low AGGRO, with a high AGGRO and another master section, with
//                       pads, layers and host knobs turned at random
//   old play <folder>   opens them and prints one line for each sound: every pad at two strengths, held and short; the pads of two of the six kinds at
//                       96 kHz (since 1.0.15 a new kit sounds up there as it does at 48 kHz, and an old one as it did); and one long session with notes
//                       that come and go, on nine outputs. After every few notes the project is saved, opened again, and a knob, the FX state or AGGRO
//                       is another. (Not while something rings: since 1.0.15 a setting that changes then goes over in 5 ms.) The number is made of all
//                       samples. And its groove, eight bars of it, unless the third word is "no-grooves": up to 1.0.13 they were written anew
#include <atomic>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "niilbongo/engine/KitFile.h"
#include "niilbongo/engine/KitSwitch.h"
using namespace nb;

#ifndef LAST_NOISE // the last noise type that version's window offered: 1.0.15 had the new brush's two in the engine already, unfinished and out of reach
#define LAST_NOISE 99
#endif
static constexpr int kLastNoise = LAST_NOISE;
static constexpr int kKits = 23, kKinds = 6; // the kits of 1.0.2 to 1.0.14
static std::string project(const std::string& folder, int kit, int kind) { return folder + "/" + std::to_string(kit) + "-" + std::to_string(kind); }
struct Rolls { std::mt19937 rng; int pick(int n) { return (int)(rng() % (unsigned)n); } float knob() { return (float)pick(10001) / 10000; } };

static void make(const std::string& folder, int kit, int kind) {
    Rolls r{std::mt19937((unsigned)(kit * 100 + kind))}; auto d = std::make_unique<Drums>(); d->setSampleRate(48000); switchKit(*d, factoryKit(kit)); { std::lock_guard<std::mutex> g(d->edit); d->setGroove(kit * 16 + kind); }
    if (kind == 1) { d->kit.applyFx(1 + kit % 3, false); d->kit.aggro = .15f; }
    if (kind == 2) { d->kit.aggro = .9f; for (int m = 1; m < kNumMaster; ++m) d->kit.master[m] = fromNorm(kMasterFields[m], r.knob()); }
    if (kind == 3 || kind == 4) for (auto& p : d->kit.pad) if (!p.empty()) for (int n = 0; n < 3; ++n) {
        if (kind == 3) { const int f = r.pick(23); if (f < 19 || f > 21) p.fx.f()[f] = fromNorm(kPadFields[f], r.knob()); } // not the note, Mute and Solo
        else { const int f = r.pick(24); float v = fromNorm(kSoundFields[f], r.knob()); if (f == 13) v = std::min(v, (float)kLastNoise); p.layer[r.pick(kLayers)].f()[f] = v; } }
    if (kind == 5) for (int p = 0; p < kNumParams; ++p) if (!r.pick(6) && p != kFxParam) d->set(p, r.knob());
    const auto s = saveState(*d); std::ofstream(project(folder, kit, kind), std::ios::binary).write((const char*)s.data(), (std::streamsize)s.size());
}

static std::unique_ptr<Drums> open(const std::vector<uint8_t>& project, float rate) { auto d = std::make_unique<Drums>(); d->setSampleRate(rate); d->follow = false; if (!loadState(*d, project.data(), project.size())) d.reset(); return d; }

static bool grooves = true;
static void play(const std::string& folder, int kit, int kind, std::string& out) {
    std::ifstream in(project(folder, kit, kind), std::ios::binary); const std::vector<uint8_t> data((std::istreambuf_iterator<char>(in)), {}); auto d = open(data, 48000);
    char s[96]; if (!d) { std::snprintf(s, sizeof s, "kit %d project %d does not open\n", kit, kind); out += s; return; }
    std::vector<float> buffer(18 * 256); float* o[18]; for (int c = 0; c < 18; ++c) o[c] = buffer.data() + c * 256; uint64_t h = 0;
    auto render = [&](int pairs, int n) { d->render(o, pairs, n); for (int c = 0; c < pairs * 2; ++c) for (int i = 0; i < n; ++i) { uint32_t bits; std::memcpy(&bits, &o[c][i], 4); h = (h ^ bits) * 1099511628211ull; } };
    auto line = [&](const char* what, int pad, float vel) { std::snprintf(s, sizeof s, "kit %d project %d %s %d %.2f %016llx\n", kit, kind, what, pad, vel, (unsigned long long)h); out += s; };
    for (int i = 0; i < kPads; ++i) if (!d->kit.pad[i].empty()) for (float v : {.45f, 1.f}) { h = 1469598103934665603ull; d = open(data, 48000); d->trigger(i, v, v < 1 ? 6000 : 0); for (int b = 0; b < 130; ++b) render(1, 256); line("pad", i, v); }
    if (kind == 0 || kind == 4) for (int i = 0; i < kPads; ++i) if (!d->kit.pad[i].empty()) { h = 1469598103934665603ull; d = open(data, 96000); d->trigger(i, .8f); for (int b = 0; b < 200; ++b) render(1, 256); line("pad at 96 kHz", i, .8f); }
    Rolls r{std::mt19937((unsigned)(kit * 100 + kind + 7))}; h = 1469598103934665603ull; std::vector<int> down; const float rate = kind & 1 ? 44100.f : 48000.f; d = open(data, rate);
    for (int n = 0; n < 2600; ++n) {
        if (!r.pick(7)) { const Pad& p = d->kit.pad[r.pick(kPads)]; if (!p.empty()) { down.push_back((int)p.fx.note); d->tapNote(down.back(), .2f + .8f * r.knob()); } }
        if (!r.pick(9) && !down.empty()) { const int at = r.pick((int)down.size()); d->releaseNote(down[at]); down.erase(down.begin() + at); }
        const int turn = !r.pick(60) ? r.pick(kAggroParam) : !r.pick(200) ? kAggroParam : !r.pick(300) ? kFxParam : -1;
        if (turn >= 0) { d = open(saveState(*d), rate); down.clear(); d->set(turn, turn == kFxParam ? r.pick(4) / 3.f : r.knob()); }
        render(9, 1 + r.pick(256)); }
    line("session", 0, 0);
    if (grooves) { h = 1469598103934665603ull; d = open(data, 48000); d->setTempo(d->groove.bpm); d->grooveOn = true; for (int b = (int)(128 * 15 / d->groove.bpm * 48000 / 256); b >= 0; --b) render(1, 256); line("groove", d->groove.number, 1); }
}

int main(int argc, char** argv) {
    if (argc < 3) return 1; const std::string what = argv[1], folder = argv[2]; grooves = argc < 4 || std::strcmp(argv[3], "no-grooves"); std::vector<std::string> out(kKits * kKinds); std::atomic<int> next{0}; std::vector<std::thread> workers;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency()); ++w) workers.emplace_back([&] { for (int j; (j = next++) < kKits * kKinds;) if (what == "make") make(folder, j / kKinds, j % kKinds); else play(folder, j / kKinds, j % kKinds, out[j]); });
    for (auto& t : workers) t.join(); for (auto& s : out) std::fputs(s.c_str(), stdout);
}
