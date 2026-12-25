// The fault hunt: the whole engine used at random, as a player, a host and a broken file would use it. It looks for crashes and memory errors
// (soak.sh builds it with the compiler's own checks), samples that are not numbers or go past the ceiling, sounds that never end, knobs out of
// their range, projects that don't come back as they were, and memory asked for while the audio runs. Every run is told by its seed and can
// be played again: soak <seed> <steps>. The last things it did are printed when something is wrong.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <new>
#include <random>
#include <string>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "niilbongo/engine/KitFile.h"
#include "niilbongo/engine/KitSwitch.h"
#include "Sane.h"
using namespace nb;

static bool audio = false; static long asked = 0; // is the audio running, and how often did it ask for memory?
#ifndef SOAK_CHECKED // the checks of the compiler bring their own new and delete
void* operator new(size_t n) { if (audio) ++asked; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
#endif

struct Soak {
    std::mt19937 g; uint32_t seed; std::unique_ptr<Drums> d = std::make_unique<Drums>(); std::deque<std::string> log; long step = 0; int faults = 0; uint32_t mended = 0; double rate = 44100, seconds = 0, longestTail = 0, slowest = 0;
    std::vector<float> room = std::vector<float>(kOutputs * 2 * 4096); float* outs[kOutputs * 2];
    explicit Soak(uint32_t s) : g(s), seed(s) { for (int i = 0; i < kOutputs * 2; ++i) outs[i] = &room[(size_t)i * 4096]; }

    std::vector<uint32_t> down[128]; // the hits that each note holds: a host lets go of every note it has started, by its number or by its key alone
    void press(int n, float v) { down[n & 127].push_back(d->tapNote(n, v)); }
    void letGo(int n) { auto& h = down[n & 127]; if (h.empty()) { d->releaseNote(n); return; } const auto one = h.begin() + pick((int)h.size()); if (chance(.7f)) d->releaseNote(n, *one); else d->releaseNote(n); h.erase(one); }
    int pick(int n) { return (int)(g() % (uint32_t)n); }
    float unit() { return (g() >> 8) / 16777215.f; }
    bool chance(float p) { return unit() < p; }
    float edge() { const int e = pick(6); return e == 0 ? 0.f : e == 1 ? 1.f : e == 2 ? .5f : unit(); } // knobs are most often at their ends
    template <class... A> void note(const char* f, A... a) { char s[200]; std::snprintf(s, sizeof s, f, a...); log.push_back(s); if (log.size() > 40) log.pop_front(); }
    void fault(const char* what) { if (++faults > 3) return; std::printf("FAULT  seed %u, step %ld: %s\n", seed, step, what); for (auto& l : log) std::printf("         %s\n", l.c_str()); std::fflush(stdout); }

    float render(int n, int pairs) { // the peak of the main pair
        const auto from = std::chrono::steady_clock::now(); const long had = asked; audio = true; d->render(outs, pairs, n); audio = false;
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count(); slowest = std::max(slowest, took / std::max(n / rate, 64 / rate)); seconds += n / rate;
        if (d->mended != mended) { mended = d->mended; fault("a broken sample was caught"); }
        if (asked != had) { char s[80]; std::snprintf(s, sizeof s, "the audio asked for memory %ld times", asked - had); fault(s); }
        float peak = 0; bool fine = true; for (int c = 0; c < pairs * 2; ++c) for (int i = 0; i < n; ++i) { const float v = outs[c][i]; fine &= std::isfinite(v); if (c < 2) peak = std::max(peak, std::fabs(v)); }
        if (!fine) { fault("a sample that is not a number"); d->flush(); }
        else if (peak > .9f && d->kit.master[MLimit] > .5f) { char s[80]; std::snprintf(s, sizeof s, "past the limiter's ceiling: %.3f", peak); fault(s); }
        return peak;
    }
    int block() { static const int sizes[] = {1, 7, 32, 64, 128, 441, 480, 512, 1024, 2048, 4096}; return chance(.8f) ? sizes[pick(11)] : 1 + pick(4096); }
    void field(float* f, const SoundField* fields, int count, const char* of) { const int i = pick(count); const float v = fromNorm(fields[i], edge()); f[i] = v; note("%s %s = %g", of, fields[i].name, v); }

    void known(Sound& s) { if ((int)std::lround(s.model) == Hit && s.pitch > kHitsMade - 1) s.pitch = (float)pick(kHitsMade); } // the window gives a layer that becomes a hit one that there is, too. A project with an unknown one opens with that layer silent
    void sane(const Kit& k, const char* where) { if (!::sane(k)) fault(where); }
    void spoil(std::vector<uint8_t>& s) { // what a damaged file looks like
        const int how = pick(5); if (s.empty()) return;
        if (how == 0) s.resize(pick((int)s.size()));
        else if (how == 1) for (int i = 0, n = 1 + pick(20); i < n; ++i) s[pick((int)s.size())] = (uint8_t)g();
        else if (how == 2) for (int i = 0, n = 1 + pick(40); i < n; ++i) { static const float odd[] = {NAN, INFINITY, -INFINITY, 1e30f, -1e30f, 1e-30f, -1, 2, 1e9f}; const size_t at = (size_t)pick((int)s.size() / 4) * 4; if (at + 4 <= s.size()) std::memcpy(&s[at], &odd[pick(9)], 4); }
        else if (how == 3) s.insert(s.begin() + pick((int)s.size()), 1 + pick(64), (uint8_t)g());
        else { const int from = pick((int)s.size()); s.erase(s.begin() + from, s.begin() + from + pick((int)s.size() - from + 1)); }
    }

    void act() {
        const int a = pick(1000);
        if (a < 420) { const int n = block(), pairs = chance(.5f) ? 1 : kOutputs; note("render %d, %d pairs", n, pairs); render(n, pairs); }
        else if (a < 560) { const int p = pick(kPads); const bool held = chance(.3f); const float v = edge(), at = chance(.2f) ? edge() * 2 - 1 : 0; note("tap %d %.2f%s", p, v, held ? " held" : ""); const uint32_t hit = d->tap(p, v, held, at); if (held) down[(int)d->kit.pad[p].fx.note & 127].push_back(hit); }
        else if (a < 640) { const int n = chance(.8f) ? kFirstNote + pick(64) : pick(128); const float v = edge(); note("note %d %.2f", n, v); press(n, v); }
        else if (a < 700) { const int n = chance(.8f) ? kFirstNote + pick(64) : pick(128); note("let %d go", n); letGo(n); }
        else if (a < 750) { const int p = pick(kNumParams); const float v = chance(.05f) ? edge() * 6 - 3 : edge(); note("%s to %.2f", paramName(p).c_str(), v); d->set(p, v); }
        else if (a < 800) { const int p = pick(kPads); note("pad %d, layer field:", p); { std::lock_guard<std::mutex> q(d->edit); Sound& l = d->kit.pad[p].layer[pick(kLayers)]; const float was = l.attack; field(l.f(), kSoundFields, Sound::kCount, "  layer"); if (l.attack != was && chance(.7f)) { const float to = l.attack; l.attack = was; turnAttack(l, to); note("  by hand"); } known(l); } d->makeReady(); }
        else if (a < 830) { const int p = pick(kPads); std::lock_guard<std::mutex> q(d->edit); note("pad %d, pad field:", p); field(d->kit.pad[p].fx.f(), kPadFields, PadFx::kCount, "  pad"); }
        else if (a < 838) { const int p = pick(kPads); note("pad %d, everything", p); { std::lock_guard<std::mutex> q(d->edit); for (auto& s : d->kit.pad[p].layer) { for (int f = 0; f < Sound::kCount; ++f) s.f()[f] = fromNorm(kSoundFields[f], edge()); known(s); } } d->makeReady(); d->tap(p, 1); }
        else if (a < 850) { const int k = pick(kNumFactoryKits); note("kit %d", k); switchKit(*d, factoryKit(k)); }
        else if (a < 880) { const int n = chance(.95f) ? kFactoryGrooves[pick(kNumFactoryGrooves)].number : pick(70000) - 100; note("groove %d", n); { std::lock_guard<std::mutex> q(d->edit); d->setGroove(n); } d->grooveOn = chance(.7f); }
        else if (a < 890) { const int s = pick(5) - 1; const float w = chance(.3f) ? kAsWritten : edge() * .6f, f = chance(.3f) ? kAsWritten : edge() * 2; note("groove at speed %d, swing %.2f, feel %.2f", s, w, f); std::lock_guard<std::mutex> q(d->edit); d->shapeGroove(s, w, f); }
        else if (a < 902) { std::lock_guard<std::mutex> q(d->edit); Flair f; f.on = chance(.8f) ? 1 + pick(kFlairNow) : 0; f.seed = g(); static const int every[] = {0, 1, 2, 4, 8}, len[] = {2, 4, 8, 16}; for (auto& p : f.part) p = {every[pick(5)], len[pick(4)], pick(3), edge()}; note("flair %d %u", f.on, f.seed); d->flair = f; d->setGroove(d->groove.number); }
        else if (a < 925) { const bool on = chance(.6f); const double at = chance(.2f) ? -unit() * 8 : chance(.1f) ? 1e7 * unit() : unit() * 512; note("the song %s at beat %g", on ? "plays" : "stops", at); d->follow = chance(.6f); d->transport(on, at); }
        else if (a < 935) { const double b = chance(.1f) ? edge() * 2000 - 500 : 20 + 280 * unit(); note("tempo %g", b); d->setTempo(b); }
        else if (a < 945) { const auto s = saveState(*d); note("save and open"); auto e = std::make_unique<Drums>(); e->setSampleRate(rate); if (!loadState(*e, s.data(), s.size())) fault("a project of its own doesn't open"); else { sane(e->kit, "a project opens with a knob out of its range"); if (saveState(*e) != s) fault("a project comes back changed"); if (chance(.5f)) { d = std::move(e); mended = 0; } } }
        else if (a < 960) { auto s = saveState(*d); spoil(s); note("a damaged project of %d bytes", (int)s.size()); if (loadState(*d, s.data(), s.size())) sane(d->kit, "a damaged project leaves a knob out of its range"); }
        else if (a < 966) { std::string t = kitToText(d->kit); for (int i = 0, n = pick(6); i < n; ++i) t[pick((int)t.size())] = (char)g(); note("a kit from text"); Kit k; if (kitFromText(t, k)) { sane(k, "a kit from text has a knob out of its range"); switchKit(*d, k); } }
        else if (a < 972) { const int p = pick(kPads); const std::string t = padToText(d->kit.pad[p]); Pad q; note("a pad from text"); if (padFromText(t, q)) { std::lock_guard<std::mutex> l(d->edit); putSound(d->kit.pad[pick(kPads)], q); } }
        else if (a < 976) { const int p = pick(kPads); static const int rates[] = {44100, 48000, 96000}; const int r = rates[pick(3)]; note("draw pad %d at %d", p, r); const auto w = renderPad(d->kit, p, edge(), r, .5f); for (float v : w) if (!std::isfinite(v)) { fault("a pad's picture holds a sample that is not a number"); break; } }
        else if (a < 981) { static const double rates[] = {8000, 22050, 44100, 48000, 88200, 96000, 176400, 192000, 384000}; rate = rates[pick(9)]; note("sample rate %g", rate); d->setSampleRate(rate); }
        else if (a < 985) { note("flush"); d->flush(); }
        else if (a < 990) { note("the groove as MIDI"); int notes[kPads]; for (int i = 0; i < kPads; ++i) notes[i] = (int)d->kit.pad[i].fx.note; Pattern p = d->groove; wholeBars(p); if (p.count) { const auto m = grooveMidi(p, notes, p.bpm); if (m.size() < 20) fault("an empty MIDI file"); } }
        else if (a < 992) { d->bend = edge() * 48 - 24; note("bend %g", d->bend.load()); }
        else if (a < 994) { // a host that sends a crowd of notes at once, or pads clicked while the audio is stopped
            const int n = 1 + pick(600); note("%d notes at once", n); for (int i = 0; i < n; ++i) { const int k = kFirstNote + pick(64); if (chance(.5f)) letGo(k); else press(k, edge()); } }
        else if (a < 996) { // a brush in each hand, two pads a hand, played by notes that touch or not while a groove may use them too
            { std::lock_guard<std::mutex> q(d->edit); note("two brushes on pads 0 to 3"); for (int i = 0; i < 4; ++i) { Pad& p = d->kit.pad[i]; p = Pad{}; p.fx.note = kFirstNote + i; p.fx.choke = 5 + i / 2; p.fx.group = 2; for (int l = 1; l < kLayers; ++l) p.layer[l].on = 0;
                Sound& b = p.layer[0]; b.model = chance(.5f) ? Membrane : Sine; b.tune = 200; b.noise = .8f; b.body = .5f; b.noiseMode = i % 2 || chance(.5f) ? NoiseStir : NoiseWires; b.spread = unit(); } }
            for (int i = 0, n = 10 + pick(40); i < n; ++i) { const int k = pick(4); if (chance(.45f)) letGo(kFirstNote + k); else if (chance(.7f)) press(kFirstNote + k, unit()); else { std::lock_guard<std::mutex> q(d->edit); d->trigger(k, unit(), chance(.7f) ? 1 + pick(20000) : 0); } if (chance(.7f)) render(block(), 1); } }
        else quiet();
    }
    void quiet() { // everything let go: does it end? Reverb and echo can be long, but not without end
        note("let everything ring out"); d->grooveOn = false; d->transport(false, 0); render(4096, 1); for (int n = 0, sent = 0; n < 128; ++n) while (!down[n].empty()) { letGo(n); if (++sent % 64 == 0) render(64, 1); }
        double at = 0; float peak = 1; const double most = 120; while (at < most && (peak > 1e-4f || d->activeVoices())) { peak = 0; for (int i = 0; i < 16; ++i) { peak = std::max(peak, render(1024, 1)); at += 1024 / rate; } }
        longestTail = std::max(longestTail, at); if (at >= most) { char s[100]; std::snprintf(s, sizeof s, "after two minutes it still sounds: %d voices, peak %.5f", d->activeVoices(), peak); fault(s); d->flush(); }
        sane(d->kit, "a knob is out of its range");
    }
    void every(int part, int of) { // nothing left to chance: each groove once through and a bar more, each pad at three strengths, each knob from end to end under a groove
        rate = 48000; d->setSampleRate(rate); int most = 0, full = 0, grooves = 0, pads = 0, knobs = 0;
        auto start = [&](int g) { const auto& f = kFactoryGrooves[g]; switchKit(*d, factoryKit(f.kit)); { std::lock_guard<std::mutex> q(d->edit); d->setGroove(f.number); } d->follow = false; d->setTempo(f.bpm); d->grooveOn = true; note("kit %d, groove %d", f.kit, f.number); };
        for (int g = part; g < kNumFactoryGrooves && faults < 3; g += of, ++grooves) {
            log.clear(); start(g); int voices = 0; const double length = (d->groove.steps + 16) * 15 / d->tempo();
            for (double t = 0; t < length; t += 512 / rate) { render(512, 1); voices = std::max(voices, d->activeVoices()); }
            if (voices >= kVoices) { ++full; std::printf("groove %d of kit %d takes every voice there is\n", kFactoryGrooves[g].number, kFactoryGrooves[g].kit); } most = std::max(most, voices); quiet();
        }
        for (int i = part; i < kNumFactoryKits * kPads && faults < 3; i += of, ++pads) {
            log.clear(); if (i / kPads != factoryIndexOf(d->kit)) switchKit(*d, factoryKit(i / kPads)); note("kit %d, pad %d", i / kPads, i % kPads); for (float v : {.1f, .6f, 1.f}) { d->tap(i % kPads, v); for (int b = 0; b < 40; ++b) render(512, 1); } quiet();
        }
        auto sweep = [&](auto turn) { for (int b = 0; b < 400; ++b) { turn(b < 200 ? b / 199.f : (399 - b) / 199.f); render(512, kOutputs); } quiet(); ++knobs; };
        const int fields = Sound::kCount + PadFx::kCount; for (int k = part; k < kNumParams + fields + 1 && faults < 3; k += of) { // a knob of a layer or a pad is turned on all pads at once; the last one is Attack once more, turned by hand (turnAttack)
            log.clear(); start(firstGrooveOf(k % kNumFactoryKits) + k % 16); const int s = k - kNumParams, f = s - Sound::kCount; note("knob %s", k < kNumParams ? paramName(k).c_str() : f < 0 ? kSoundFields[s].name : s < fields ? kPadFields[f].name : "Swell");
            if (k < kNumParams) sweep([&](float v) { d->set(k, v); });
            else if (s == fields) sweep([&](float v) { std::lock_guard<std::mutex> q(d->edit); for (Pad& p : d->kit.pad) for (Sound& l : p.layer) turnAttack(l, fromNorm(kSoundFields[kAttackField], v)); });
            else sweep([&](float v) { { std::lock_guard<std::mutex> q(d->edit); for (Pad& p : d->kit.pad) if (f >= 0) p.fx.f()[f] = fromNorm(kPadFields[f], v); else for (Sound& l : p.layer) if (s != 8 || l.model != Bronze) l.f()[s] = fromNorm(kSoundFields[s], v); } d->makeReady(); });
        }
        std::printf("part %d: %d grooves, %d pads, %d knobs, %.0f s of sound, longest tail %.0f s, at most %d voices, %d grooves need more, %d faults\n", part, grooves, pads, knobs, seconds, longestTail, most, full, faults);
    }
};

int main(int argc, char** argv) {
    if (argc > 3 && !std::strcmp(argv[1], "every")) { auto s = std::make_unique<Soak>(1); s->every(std::atoi(argv[2]), std::atoi(argv[3])); return s->faults != 0; } // soak every <part> <of so many>
    const uint32_t seed = argc > 1 ? (uint32_t)std::strtoul(argv[1], nullptr, 10) : 1; const long steps = argc > 2 ? std::atol(argv[2]) : 5000;
    auto s = std::make_unique<Soak>(seed); { std::lock_guard<std::mutex> q(s->d->edit); s->d->kit = factoryKit(s->pick(kNumFactoryKits)); }
    for (; s->step < steps && s->faults < 3; ++s->step) s->act(); s->quiet();
    std::printf("seed %u: %ld steps, %.0f s of sound, longest tail %.0f s, slowest block %.2f of its time, %d faults\n", seed, s->step, s->seconds, s->longestTail, s->slowest, s->faults); return s->faults != 0;
}
