// The synth plus everything a project needs to save: settings, drawn waves, preset name.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include "Presets.h"
#include "Synth.h"

namespace engine {

struct Instrument {
    Synth synth;
    char name[32] = "Init";          // window / host thread only
    std::atomic<int> revision{0};    // bumped when many things change at once, so the window redraws
    std::atomic<bool> newer{false};  // what was loaded comes from a later version and has something in it that this one doesn't know (1.17): the window says so once
    std::atomic<bool> knobs{false};  // the controller's knobs are mapped in this project (since 1.5): off until the user maps them
    std::atomic<bool> velocities{true}; // FL Studio plays a note as hard as its velocity says (1.16). Off in a sound saved before: it keeps the reading it was made with
    std::atomic<bool> mpe{false};    // each finger of an MPE controller plays its note alone, see Fingers.h (1.17): the VST3's and the app's, saved with the project
    std::atomic<uint32_t> lit[4] = {}; // the keys held now, for the window's keyboard (since 1.6). Each version sets them as notes come and go

    std::atomic<int> steps{0};       // preset steps asked for by a controller's Next and Previous buttons (since 1.8): the window takes them, or the plugin itself while no window is open
    std::atomic<bool> window{false}; // a window is open and looks after `steps`
    std::shared_ptr<void> history;   // while no window is open: its steps for Undo and Redo, for the next one (1.17). Only the window itself knows what is in it

    void light(int note, bool on) { if (note < 0 || note > 127) return; const uint32_t b = 1u << (note & 31); if (on) { if (!(lit[0] | lit[1] | lit[2] | lit[3])) for (auto& l : lately) l = 0; lately[note >> 5] |= b; lit[note >> 5] |= b; } else lit[note >> 5] &= ~b; }
    std::vector<int> lastKeys() const { std::vector<int> k; for (int n = 0; n < 128; ++n) if (lately[n >> 5] >> (n & 31) & 1) k.push_back(n); return k; } // the keys that were last down together, lowest first (1.22)
    std::atomic<uint32_t> lately[4] = {};
    bool isLit(int note) const { return note >= 0 && note < 128 && (lit[note >> 5] >> (note & 31) & 1); }
    void unlight() { for (auto& l : lit) l = 0; }

    // Knobs the song moves while it plays (automation). Undo takes back the player's work, and leaves these where the song has them (1.17).
    // A value that comes back from the host within three seconds of a turn in the window is the player's own.
    struct Song { std::atomic<uint32_t> at{0}; std::atomic<float> to{0}; std::atomic<int64_t> hand{-10000}; }; Song song[NumParams]; std::atomic<uint32_t> songMoves{0};
    static int64_t ms() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
    void byHand(int p) { song[p].hand.store(ms(), std::memory_order_relaxed); }
    void bySong(int p) { Song& s = song[p]; if (ms() - s.hand.load(std::memory_order_relaxed) < 3000) return; s.to.store(synth.get(p), std::memory_order_relaxed); s.at.store(songMoves.fetch_add(1) + 1, std::memory_order_release); }
    std::vector<uint8_t> withSong(std::vector<uint8_t> state, uint32_t since) const { // what save() gave when `songMoves` was at `since`, with the knobs the song has moved after that
        for (int p = 0; p < NumParams; ++p) if ((int32_t)(song[p].at.load(std::memory_order_acquire) - since) > 0) { const float v = song[p].to.load(std::memory_order_relaxed); std::memcpy(state.data() + 16 + sizeof name + (size_t)p * 4, &v, 4); }
        return state;
    }

    // An entry of a list is for a host its place between the first and the last, 0 to 1. So with a list that has grown an automation clip of an older project meant other entries: an LFO that went to 1/8 stopped at
    // Song 4 bars. Since 1.17 each project keeps the lists its clips were made with, also when it is saved again, and the host hears of nothing else. The window and the presets go by today's.
    std::atomic<uint8_t> hostLast[NumParams]; // the last entry of each list as the host knows it, 0 for a knob
    float toHost(int p, float n) const { const int last = hostLast[p].load(std::memory_order_relaxed); return last == lastOf(p) ? n : std::clamp((toReal(p, n) - kParams[p].lo) / (last - kParams[p].lo), 0.f, 1.f); } // what is new in the list stands at its end
    float fromHost(int p, float v) const { const int last = hostLast[p].load(std::memory_order_relaxed); if (last != lastOf(p)) fromList(p, v, last, v); return v; }
    float hostSees(int p) const { return toHost(p, synth.get(p)); }
    void byHost(int p, float v) { if (hostLast[p].load(std::memory_order_relaxed) == lastOf(p) || std::fabs(hostSees(p) - v) > 1e-4f) synth.set(p, fromHost(p, v)); } // a host that only repeats what it was told changes nothing

    Instrument() { synth.imprint.set(builtInImprint(15)); for (int p = 0; p < NumParams; ++p) hostLast[p] = (uint8_t)lastOf(p); } // the piano

    // The built-in presets in the order of the window's quick menu: a category's sounds, its sequences, then each subcategory, and on into the next category.
    static std::vector<int> presetOrder() {
        std::vector<int> order;
        for (int c = 0; c < kNumCategories; ++c) {
            std::vector<const char*> subs{nullptr}; for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == c && kPresets[i].sub && std::find_if(subs.begin(), subs.end(), [&](const char* t) { return t && !std::strcmp(t, kPresets[i].sub); }) == subs.end()) subs.push_back(kPresets[i].sub);
            for (const char* sc : subs) for (int seq = 0; seq < 2; ++seq) for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == c && kPresets[i].sequence == (seq == 1) && (sc ? kPresets[i].sub && !std::strcmp(kPresets[i].sub, sc) : !kPresets[i].sub)) order.push_back(i);
        }
        return order;
    }
    // One step along that order with no window open. What the mod wheel does stays the player's choice, as in the window. Returns the preset.
    int step(int d) {
        const int now = presetNamed(name);
        const std::vector<int> order = presetOrder(); const int n = (int)order.size(); if (!n) return 0;
        const auto at = std::find(order.begin(), order.end(), now); const int to = at == order.end() ? order[d > 0 ? 0 : (size_t)n - 1] : order[(size_t)((((int)(at - order.begin()) + d) % n + n) % n)];
        const Synth::Change all(synth); const float wheel = synth.get(ModWheel), vary = synth.get(Variance); loadPreset(to); synth.set(ModWheel, wheel); synth.set(Variance, vary); return to;
    }
    // Some guitars and basses open with a lick of their own (1.16): it comes with the preset and leaves with it. A phrase you have chosen yourself stays, whatever sound you load.
    ChopSettings chosen; // what Axechops had before a preset lent it a lick
    void lend(int lick, const ChopSettings& as) {
        ChopSettings c = synth.chops(); if (c.on && !c.lent) return; if (!c.lent) chosen = c;
        if (lick >= 0) { c = as; c.on = c.lent = 1; c.chop = lick; c.genre = kLicks; c.sub = c.role = -1; c.page = 0; } else if (c.lent) { c = chosen; c.on = c.lent = 0; } else return;
        synth.setChops(c);
    }
    void loadPreset(int i) { const Synth::Change all(synth); applyPreset(i, [&](int p, float v) { synth.set(p, v); }); loadPresetExtras(i); }
    // everything in a preset that is not a parameter
    void loadPresetExtras(int i) {
        const Preset& p = kPresets[i];
        Step steps[kSeqSteps]; parsePattern(p.pattern, steps);
        for (int s = 0; s < kSeqSteps; ++s) synth.setStep(s, steps[s]);
        static const char* kLetters = "DPCERXQ"; uint8_t some[kNumFx]; int n = 0; if (p.order) for (const char* c = p.order; *c && n < kNumFx; ++c) if (const char* at = std::strchr(kLetters, *c)) some[n++] = (uint8_t)(at - kLetters);
        synth.setFxOrder(n ? fillOrder(some, n) : kFxDefault);
        if (p.morph) synth.imprint.set(builtInImprint(p.morph - 1));
        if (p.wave) for (int o = 0; o < 2; ++o) synth.waves[o].set(presetWave(p.wave));
        std::snprintf(name, sizeof name, "%s", kPresets[i].name); synth.leaning = false; synth.taps = true; velocities = true; newer = false; applyPreset(i, [&](int q, float v) { if (q == Cutoff) synth.home = v; }); lend(lickNamed(kPresets[i].name), ChopSettings());
        ++revision;
    }

    static constexpr int32_t kChopMark = 0x31455841, kListMark = 0x3154534C, kHostMark = 0x31545348;
    static constexpr int kHomeFlag = 2048; // and the upper 16 bits of the flags: Synth::home (after 1.20), which older versions pass over
    static int32_t homeBits(float home) { return home < 0 ? 0 : (int32_t)((uint32_t)std::lround(std::clamp(home, 0.f, 1.f) * 65535) << 16 | kHomeFlag); }
    std::vector<uint8_t> save() const {
        std::vector<uint8_t> o;
        auto put = [&](const void* p, size_t n) { auto* b = (const uint8_t*)p; o.insert(o.end(), b, b + n); };
        const int32_t head[4] = {0x57415354, 1, NumParams, (synth.isMulticore() ? 1 : 0) | (synth.leaning ? 2 : 0) | (knobs ? 4 : 0) | 8 | 16 | 32 | 64 | (synth.taps ? 128 : 0) | 256 | (velocities ? 512 : 0) | (mpe ? 1024 : 0) | homeBits(synth.home)}; // "TSAW", version; flag 8: the filter list of 1.10; flag 16: the instrument list of 1.12; flag 32: the distortion list of 1.13; flag 64: the instrument list of 1.16; flag 128: a quick tap sounds on every instrument (1.17); flag 256: the filter list of 1.17; flag 512: FL Studio's velocities read right (1.17); flag 1024: an MPE controller (1.17)
        put(head, sizeof head); put(name, sizeof name);
        for (int i = 0; i < NumParams; ++i) { const float v = synth.get(i); put(&v, 4); }
        auto putWave = [&](const WaveSlot& slot) {
            const int32_t e = slot.edited; put(&e, 4);
            for (float x : slot.get()) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); put(&q, 2); }
        };
        putWave(synth.waves[0]); putWave(synth.waves[1]);
        for (int i = 0; i < kSeqSteps; ++i) { const uint32_t u = synth.step(i).pack(); put(&u, 4); }
        const Imprint im = synth.imprint.get(); const int32_t frames = im.frames; put(im.name, sizeof im.name); put(&frames, 4); put(im.level.data(), im.level.size());
        const FxOrder fx = synth.fxOrder(); put(fx.data(), fx.size()); putWave(synth.waves[2]); // since 1.3
        const BodyModel* b = im.body.get(); int32_t kind = b && b->modes ? 2 : 0; if (const int i = builtInBodyIndex(b); i >= 0 && i < kNumBuiltIns) kind = 100 + i; // since 1.4: 0 none, 2 in full, 100 and up built in
        put(&kind, 4); if (kind == 2) { const int32_t modes = b->modes; put(&modes, 4); put(&b->held, 4); put(&b->knock, 4); put(&b->breath, 4); put(&b->swell, 4); put(&b->fade, 4); put(&b->ref, 4); put(b->tone, sizeof b->tone); put(b->ratio, modes * 4); put(b->gain, modes * 4); put(b->ring, modes * 4); put(b->noise.data(), b->noise.size()); }
        { uint8_t last[NumParams], known[NumParams]; bool older = false; for (int i = 0; i < NumParams; ++i) { last[i] = (uint8_t)lastOf(i); known[i] = hostLast[i].load(std::memory_order_relaxed); older |= known[i] != last[i]; }
          auto lists = [&](const uint8_t (&l)[NumParams], int32_t mark) { put(l, sizeof l); const int32_t tail[2] = {(int32_t)sizeof l, mark}; put(tail, sizeof tail); }; if (older) lists(known, kHostMark); lists(last, kListMark); } // since 1.17: how long each list is, its size and "LST1". Before it in an older project, with "HST1", how long the host knows them
        { int32_t c[ChopSettings::kFields + 1]; c[0] = ChopSettings::kFields; synth.chops().toInts(c + 1); put(c, sizeof c); const int32_t tail[2] = {(int32_t)sizeof c, kChopMark}; put(tail, sizeof tail); } // since 1.9, at the very end: Axechops, then its size and "AXE1"
        return o;
    }
    // Accepts states from older versions with fewer parameters. Returns false and changes nothing if it is not ours.
    bool load(const uint8_t* d, size_t size, int* multicoreOut = nullptr, bool* knobsOut = nullptr) { // the last two belong to the project, not to a preset
        size_t at = 0;
        auto get = [&](void* p, size_t n) { if (size - at < n) return false; if (n) std::memcpy(p, d + at, n); at += n; return true; };
        int32_t head[4]; char nm[32];
        if (!get(head, sizeof head) || head[0] != 0x57415354 || head[2] < 0 || head[2] > 10000 || !get(nm, sizeof nm)) return false;
        std::vector<float> v(head[2]);
        if (!get(v.data(), v.size() * 4)) return false;
        int other = 0; for (int i = 0; i < NumParams; ++i) other += (i < head[2] ? v[i] : defaultNorm(i)) != synth.get(i);
        std::optional<Synth::Change> all; if (other > 12) all.emplace(synth); // another sound (1.17). An undo step, or a host's, moves a knob or two, and those glide
        nm[31] = 0; std::snprintf(name, sizeof name, "%s", wholeText(nm, 31).c_str());
        // What stands at the end, last first: Axechops (1.9), and how long each list was (1.17), each with its size and its mark behind it
        size_t end = size, chopSize = 0, listSize = 0; auto piece = [&](int32_t mark, size_t& n) -> const uint8_t* { int32_t t[2]; if (end < 8) return nullptr; std::memcpy(t, d + end - 8, 8); if (t[1] != mark || t[0] < 4 || t[0] > 4096 || (size_t)t[0] + 8 > end) return nullptr; n = (size_t)t[0]; end -= n + 8; return d + end; };
        size_t hostSize = 0; const uint8_t* const chopAt = piece(kChopMark, chopSize); const uint8_t* const lists = head[3] & 256 ? piece(kListMark, listSize) : nullptr; const uint8_t* const known = lists ? piece(kHostMark, hostSize) : nullptr;
        for (int i = 0; i < NumParams; ++i) { const float x = i < head[2] ? v[i] : defaultNorm(i); synth.set(i, !std::isfinite(x) ? defaultNorm(i) : upgrade(head[2], i, x)); }
        bool later = head[2] > NumParams; const bool project = multicoreOut || knobsOut; for (int p = 0; p < NumParams; ++p) { // a list that has grown since, or one of a later version
            int last = lastThen(p, head[2], head[3]); if (last == lastOf(p) && last && p < head[2] && (size_t)p < listSize && lists[p]) last = lists[p];
            if (last != lastOf(p) && std::isfinite(v[p])) { float x; later |= !fromList(p, v[p], last, x); synth.set(p, x); }
            if (project) hostLast[p] = last && (size_t)p < hostSize && known[p] ? known[p] : (uint8_t)last; // the lists the host's automation was made with
        }
        newer = later;
        auto getWave = [&](WaveSlot& slot) {
            int32_t e = 0; int16_t q[kPoints];
            if (get(&e, 4) && get(q, sizeof q) && e) { Wave w; for (int i = 0; i < kPoints; ++i) w[i] = q[i] / 32767.f; slot.set(w); } else slot.clear(); // until 1.16 the last sound's wave stayed in it, and was heard when Drawn was picked, but not in the saved project
        };
        getWave(synth.waves[0]); getWave(synth.waves[1]);
        for (int i = 0; i < kSeqSteps; ++i) { uint32_t u; if (!get(&u, 4)) break; synth.setStep(i, Step::unpack(u)); }
        Imprint im; { int32_t frames; if (get(im.name, sizeof im.name) && get(&frames, 4) && frames >= 0 && frames <= kMaxFrames) { im.name[sizeof im.name - 1] = 0; const std::string whole = wholeText(im.name, sizeof im.name - 1); std::snprintf(im.name, sizeof im.name, "%s", whole.c_str()); im.frames = frames; im.level.resize((size_t)frames * kBands); if (!get(im.level.data(), im.level.size())) im.frames = 0; } else im.frames = 0; }
        { uint8_t some[kNumFx]; const int n = head[2] <= SeqKeys ? kNumFx13 : kNumFx; synth.setFxOrder(get(some, n) ? fillOrder(some, n) : kFxDefault); } getWave(synth.waves[2]);
        if (im.frames) { // the body, or one worked out from the map for older projects
            int32_t kind = -1, modes = 0; if (get(&kind, 4) && kind >= 100 && kind < 100 + kNumBuiltIns) im.body = builtInBody(kind - 100);
            else if (kind == 2) { auto m = std::make_shared<BodyModel>(); auto fine = [&](float* p, int n, float lo, float hi) { bool ok = get(p, (size_t)n * 4); for (int i = 0; ok && i < n; ++i) ok = p[i] >= lo && p[i] <= hi; return ok; };
                if (get(&modes, 4) && modes > 0 && modes <= BodyModel::kModes && fine(&m->held, 1, 0, 1) && fine(&m->knock, 1, 0, 4) && fine(&m->breath, 1, 0, 4) && fine(&m->swell, 1, 0, 4) && fine(&m->fade, 1, .01f, 60) && fine(&m->ref, 1, 10, 20000) && fine(m->tone, kBands, -90, 20) && fine(m->ratio, modes, .01f, 100) && fine(m->gain, modes, 0, 1.01f) && fine(m->ring, modes, .001f, 60) && get(m->noise.data(), m->noise.size())) { m->modes = modes; calibrate(*m); im.body = m; } }
            if (!im.body) im.body = kind == 0 && (head[3] & 256) ? std::make_shared<BodyModel>() : bodyFromMap(im); // a recording in which nothing rings stays without a body (1.17). Until 1.16 it got one when its project was loaded, and those projects keep it
            synth.imprint.set(im);
        }
        if (head[2] <= SeqKeys) for (int p : {MBody, MStrike, MGrain}) synth.set(p, 0); // Morph as it was
        synth.leaning = head[2] <= SeqKeys || (head[3] & 2); synth.home = head[3] & kHomeFlag ? ((uint32_t)head[3] >> 16) / 65535.f : -1; synth.taps = (head[3] & 128) != 0; velocities = (head[3] & 512) != 0;
        { ChopSettings c; // a project's own: a preset or an undo step leaves the phrase you chose as it is, and brings its own lick if it has one (1.16)
            if (chopAt) { std::vector<int32_t> v(chopSize / 4); std::memcpy(v.data(), chopAt, v.size() * 4); if (v[0] > 0) c.fromInts(v.data() + 1, std::min<int>(v[0], (int)v.size() - 1)); }
            if (knobsOut) synth.setChops(c); else lend(c.on && c.lent && chopIsLick(c.chop) ? c.chop : -1, c); }
        if (multicoreOut) *multicoreOut = head[3] & 1;
        if (knobsOut) { *knobsOut = (head[3] & 4) != 0; mpe = (head[3] & 1024) != 0; }
        ++revision;
        return true;
    }
};

} // namespace engine
