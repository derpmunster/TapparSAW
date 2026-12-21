// Grooves: drum patterns that play the pads in time, alone or with the host's song, and leave as MIDI files.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "Grooves.h"

namespace nb {

constexpr int kMaxHits = 512;
struct GrooveHit { float at; uint8_t pad; uint8_t step; float vel; float len = 2; }; // at, len: in sixteenths (at from the start, swing and feel included)
struct Pattern {
    int number = -1, kit = -1, steps = 0, count = 0; float bpm = 120, swing = 0, feel = 0; char name[32] = "No groove";
    GrooveHit hit[kMaxHits];
};

inline int grooveIndex(int number) { for (int i = 0; i < kNumFactoryGrooves; ++i) if (kFactoryGrooves[i].number == number) return i; return -1; }
inline int firstGrooveOf(int kit) { for (int i = 0; i < kNumFactoryGrooves; ++i) if (kFactoryGrooves[i].kit == kit) return i; return -1; }

// number: as saved. An unknown number gives the empty pattern.

// 1.0.5 Flair (Eetu: fills, variations, hits and pauses added to any groove, each with how often, how long, where in the
// bar and how much): the groove is laid out over eight bars and each part works on a window of the bars it is due in.
// The same seed gives the same groove every time; Roll again takes a new seed.
enum { FFill, FVary, FHits, FPause, kFlairParts };
struct FlairPart { int32_t every, len, pos; float amount; }; // every: 0 off, else each 1, 2, 4 or 8 bars; len: sixteenths (2, 4, 8, 16); pos: 0 start, 1 middle, 2 end of the bar; amount 0..1
struct Flair { int32_t on = 0; uint32_t seed = 1; FlairPart part[kFlairParts] = {{4, 8, 2, .5f}, {2, 16, 0, .5f}, {1, 16, 0, .25f}, {0, 4, 2, 1.f}}; };
static_assert(sizeof(Flair) == 72, "Flair is saved as it is");
inline bool flairOk(const Flair& f) { for (auto& p : f.part) if (p.every < 0 || p.every > 8 || p.len < 1 || p.len > 16 || p.pos < 0 || p.pos > 2 || !(p.amount >= 0 && p.amount <= 1)) return false; return true; }
// 1.0.12 (Eetu: the tom fills were "way too fast", fills should sound like real playing): on a drum groove Flair's fill is a
// drummer's fill, by the rules tools/fills.py writes the library's fills with. A hand moves to another drum only after 100 ms and
// plays the same drum again after 75 ms (where the notes come faster, the note before a move is left out while the hand travels);
// the subdivision follows the tempo (sixteenths up to 140 BPM, two to a drum above 100, sixteenth triplets where they are slow
// enough, eighths and eighth triplets above); the run goes down the kit's nine toms to a floor tom, starting at 70-90 and growing
// to an accent on its last note; the shape is one of the genre's. t counts sixteenths from the window's start.
struct FillNote { float t; uint8_t pad; float vel; };
template <class R> inline int drummerFill(FillNote* o, int maxNotes, int kit, uint64_t mask, float bpm, float swing, int L, float a, R&& rnd) {
    int T[9], nt = 0; for (int pad : {14, 12, 11, 9, 7, 5, kit == 21 ? 50 : 34, kit == 21 ? 49 : 33, kit == 21 ? 48 : 32}) if (mask >> pad & 1) T[nt++] = pad;
    if (nt == 0 || L < 1) return 0;
    const float ms = 15000.f / std::clamp(bpm, 40.f, 400.f), tol = .5f;
    auto real = [&](float t) { const float r = std::round(t); return std::fabs(t - r) < 1e-4f && ((int)r & 1) ? t + swing : t; };
    enum { Pairs, Trip, KickTom, Unison, SnareTom, Space, Pickup, Roll, Glide };
    static const int8_t voc[23][4] = {{Pickup, Pairs, Unison, Space}, {Roll, Unison, Pickup, Pairs}, {Unison, Pickup, Pairs, Space}, {Space, Trip, Pairs, Pickup},
        {Space, Trip, Pairs, Pickup}, {Space, Pickup, SnareTom, Pairs}, {Glide, Space, Pickup, Pairs}, {Pairs, Unison, Pickup, Trip}, {Pickup, Space, Pairs, SnareTom},
        {SnareTom, Pairs, Space, Pickup}, {Space, Pickup, Pairs, Trip}, {Pairs, KickTom, Unison, Trip}, {}, {}, {}, {}, {}, {}, {}, {},
        {Pairs, Trip, KickTom, SnareTom}, {Trip, Pickup, Space, KickTom}, {Unison, KickTom, Trip, Pairs}};
    const int8_t* v4 = voc[std::clamp(kit, 0, 22)]; int shape = v4[0];
    if (a < .34f || L <= 2) shape = rnd() < .5f ? Space : Pickup; // a light fill: a tom or two
    else for (int tries = 0; tries < 8; ++tries) { shape = v4[rnd() < .4f ? 0 : 1 + std::min(2, (int)(rnd() * 3))]; if (a <= .66f || (shape != Space && shape != Pickup)) break; }
    const bool tri = swing < 0, quick = ms * (1 - std::fabs(swing)) >= 100 - tol; // quick: the hands can move every sixteenth
    if (tri && (shape == Pairs || shape == SnareTom)) shape = Trip;
    if (shape == SnareTom && !quick) shape = Pairs;
    float tt[64], kickU = 0; int n = 0, per = 1, kickEvery = 0; bool snareFirst = false, unison = false, ghosts = false;
    auto grid = [&](float u) { n = 0; for (float t = 0; t < L - 1e-3f && n < 64; t += u) tt[n++] = std::round(t * 3) / 3; };
    switch (shape) {
    case Pairs: if (bpm <= 140) { grid(1); per = bpm <= 100 && rnd() < .35f ? 1 : 2; } else { grid(2); } snareFirst = rnd() < .5f; break;
    case Trip: if (2.f / 3 * ms >= 100 - tol) { grid(2.f / 3); per = rnd() < .5f ? 1 : 2; } else if (4.f / 3 * ms >= 100 - tol) grid(4.f / 3); else { grid(4.f / 3); per = 2; } snareFirst = rnd() < .35f; break;
    case KickTom: { const float u = 2.f / 3 * ms >= 75 - tol ? 2.f / 3 : 4.f / 3; const int g = std::max(1, (int)(L / (3 * u) + 1e-3f)); n = 0;
        for (int k = 0; k < g && n < 62; ++k) { const float t = L - (g - k) * 3 * u; tt[n++] = t; tt[n++] = t + u; } per = 2; kickEvery = 1; kickU = u; break; }
    case Unison: grid(bpm <= 120 && !tri && rnd() < .5f ? 1.f : 2.f); per = 64; unison = true; break;
    case SnareTom: grid(2); per = 2; ghosts = true; break;
    case Roll: grid(ms >= 75 - tol ? 1.f : 2.f); per = 4; break;
    case Glide: grid(4.f / 3); per = 4.f / 3 * ms >= 100 - tol ? 1 : 2; break;
    case Space: { const int k = L >= 4 ? (int)(rnd() * (quick && !tri ? 3 : 2)) : 0; n = 0; if (k == 1) tt[n++] = L - 4.f; else if (k == 2) tt[n++] = L - 2.f; tt[n++] = L - 1.f; break; }
    default: /* Pickup */ n = 0; if (tri) { if (L >= 3) tt[n++] = L - 8.f / 3; tt[n++] = L - 4.f / 3; } else if (quick) { if (L >= 3) tt[n++] = L - 3.f; if (L >= 2) tt[n++] = L - 2.f; tt[n++] = L - 1.f; } else { if (L >= 3) tt[n++] = L - 3.f; tt[n++] = L - 1.f; } snareFirst = n > 2 && rnd() < .4f; break;
    }
    struct W { float t; int g; } w[64]; int nw = 0, k = 0, c = 0;
    for (int i = 0; i < n; ++i) { const float t = tt[i]; if (t < 0) continue;
        if (nw) { const float g = (real(t) - real(w[nw - 1].t)) * ms; if (c >= per) { if (g < 100 - tol) continue; ++k; c = 0; } if (g < 75 - tol) continue; }
        w[nw++] = {t, k}; ++c; }
    if (nw == 0) return 0;
    const int G = w[nw - 1].g + 1, sn = snareFirst && G > 2 && (mask >> 2 & 1) ? 1 : 0;
    const int lo = std::max(0, nt - 1 - (int)(rnd() * std::min(3, nt))), hi = std::min(lo, (int)(rnd() * std::min(4, nt)));
    const float v0 = .56f + .14f * rnd(); int m = 0;
    for (int i = 0; i < nw && m < maxNotes - 3; ++i) {
        const int g = w[i].g; int pad;
        if (g < sn) pad = 2; else { const int G2 = G - sn, j = g - sn; pad = T[unison ? lo : G2 <= 1 ? lo : hi + (int)std::lround((lo - hi) * j / (float)(G2 - 1))]; }
        const float f = nw > 1 ? i / (float)(nw - 1) : 1.f, vel = i == nw - 1 ? (a < .34f ? .9f : 1.f) : v0 + (.9f - v0) * std::pow(f, 1.2f);
        o[m++] = {w[i].t, (uint8_t)pad, vel};
        if (ghosts && w[i].t + 1 < L - 1 && (mask >> 2 & 1) && rnd() < .75f) o[m++] = {w[i].t + 1, 2, .3f + .1f * rnd()};
        if (kickEvery && (i + 1 == nw || w[i + 1].g != w[i].g) && (mask & 1)) o[m++] = {w[i].t + kickU, 0, .8f}; // tom, tom, kick
        if (unison && (mask & 1)) o[m++] = {w[i].t, 0, std::min(1.f, vel + .1f)};
        if (unison && i == nw - 1 && (mask >> 2 & 1)) o[m++] = {w[i].t, 2, 1.f};
    }
    int out = 0; for (int i = 0; i < m; ++i) if (o[i].t < L - 1e-3f) o[out++] = o[i];
    return out;
}

// mask: the pads the kit has. drums: the groove is written for the drum kits' pad layout (kick 0, snare 2, toms 5 7 9 11 12 14 and 1.0.12 C1-C3, crash 13).
inline void applyFlair(Pattern& p, const Flair& f, uint64_t mask, bool drums, float swing) {
    if (!f.on || p.count == 0 || p.steps < 16 || p.steps % 16) return;
    const int reps = std::max(1, std::min((128 + p.steps - 1) / p.steps, 240 / p.steps)), total = p.steps * reps, bars = total / 16;
    std::vector<GrooveHit> v; for (int r = 0; r < reps; ++r) for (int i = 0; i < p.count; ++i) { GrooveHit h = p.hit[i]; h.at += r * p.steps; h.step = (uint8_t)std::min(255, (int)h.step + r * p.steps); v.push_back(h); }
    uint32_t seed = f.seed * 2654435761u + (uint32_t)p.number * 97u + 1; auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (seed >> 8 & 0xFFFF) / 65536.f; }; // 0..1
    uint64_t used = 0; for (int i = 0; i < p.count; ++i) used |= 1ull << (p.hit[i].pad & 63);
    const bool brush = drums && p.kit == 21 && (used >> 32 & 0xFFFF) != 0; // 1.0.11 (Eetu: the toms in the brush fills sound bad): a brush groove (the Jazz kit's bank C) fills with brush strokes, no sticks or toms. 1.0.12: only the Jazz kit's bank C, the other kits' C1 to C3 are toms
    const int crash = brush ? 47 : 13;
    std::vector<int> extra; for (int pad = 0; pad < 64; ++pad) if ((used & mask) >> pad & 1 && !(drums && (pad == 0 || pad == 13 || pad == 15 || pad == 47))) extra.push_back(pad); // ghost hits: what the groove plays, not the kick or the big cymbals
    if (drums && !brush && (mask >> 2 & 1) && !(used >> 2 & 1)) extra.push_back(2);
    std::vector<int> run; if (brush) { for (int pad : {32, 33, 33, 34}) if (mask >> pad & 1) run.push_back(pad); } /* tap, accents, a slap */ else if (drums) { for (int pad : {2, 2, 14, 11, 9, 7, 5}) if (mask >> pad & 1) run.push_back(pad); } if (run.empty()) run = extra; if (run.empty()) for (int pad = 0; pad < 64; ++pad) if (used >> pad & 1) run.push_back(pad);
    auto stepOf = [](const GrooveHit& h) { return (int)h.step; };
    auto put = [&](int s, int pad, float vel) { if (s < 0 || s >= total || s > 255) return; for (auto& h : v) if (stepOf(h) == s && h.pad == pad) { h.vel = std::max(h.vel, vel); return; } v.push_back({s + (s & 1 ? swing : 0.f), (uint8_t)pad, (uint8_t)s, std::clamp(vel, .05f, 1.f)}); };
    auto putAt = [&](float at, int pad, float vel) { if (at < 0 || at >= total || at > 255) return; for (auto& h : v) if (std::fabs(h.at - at) < .01f && h.pad == pad) { h.vel = std::max(h.vel, vel); return; } v.push_back({at, (uint8_t)pad, (uint8_t)at, std::clamp(vel, .05f, 1.f)}); };
    for (int part : {FVary, FHits, FFill, FPause}) { const FlairPart& q = f.part[part]; if (q.every <= 0 || q.amount <= 0) continue;
        const int len = std::clamp((int)q.len, 1, 16);
        for (int b = 0; b < bars; ++b) { if ((b + 1) % q.every) continue;
            const int w0 = b * 16 + (q.pos == 0 ? 0 : q.pos == 1 ? (16 - len) / 2 : 16 - len), w1 = w0 + len; const float a = q.amount;
            auto in = [&](const GrooveHit& h) { return stepOf(h) >= w0 && stepOf(h) < w1; };
            if (part == FVary) { const size_t n = v.size();
                for (size_t i = 0; i < n; ++i) { if (!in(v[i]) || (v[i].pad == 0 && (drums || v[i].step % 16 == 0)) || (drums && (v[i].pad == 2 || v[i].pad == 3) && v[i].step % 8 == 4)) continue; /* 1.0.7 (Eetu: a side stick where the kick should be): the kick and the backbeat are the groove, a variation leaves them alone */ const float r = rnd(), k = rnd();
                    if (r < a * .45f) { if (k < .4f) v[i].vel = 0; /* dropped */ else if (k < .8f) { const int to = stepOf(v[i]) + (k < .6f ? 1 : -1); if (to >= w0 && to < w1) { v[i].at += to - stepOf(v[i]); v[i].step = (uint8_t)to; } } else v[i].vel = v[i].vel > .7f ? .45f : 1.f; }
                    else if (r > 1 - a * .2f && stepOf(v[i]) + 1 < w1) put(stepOf(v[i]) + 1, v[i].pad, .4f); } }
            else if (part == FHits) { if (!extra.empty()) for (int s = w0; s < w1; ++s) { const float r = rnd(), k = rnd(), l = rnd(); if (r < a * .35f) { bool kick = false; for (auto& h : v) kick |= drums && h.pad == 0 && stepOf(h) == s; if (!kick) put(s, extra[std::min(extra.size() - 1, (size_t)(k * extra.size()))], .3f + .25f * l); } } } /* never on top of a kick */
            else if (part == FFill && drums && !brush) { // 1.0.12: a drummer's fill (drummerFill above)
                FillNote o[96]; const int m = drummerFill(o, 96, p.kit, mask, p.bpm, swing, len, a, rnd); if (m == 0) continue;
                const float ms = 15000.f / std::clamp(p.bpm, 40.f, 400.f); bool kicks = false; float first = 1e9f;
                for (int i = 0; i < m; ++i) { kicks |= o[i].pad == 0; first = std::min(first, w0 + o[i].t); }
                const float from = first + (std::fabs(first - std::round(first)) < 1e-3f && ((int)std::lround(first) & 1) ? swing : 0.f) - 100 / ms; // the hands leave the groove 100 ms before the first note
                for (auto& h : v) { if (h.at < from || stepOf(h) >= w1) continue;
                    if (h.pad != 0) h.vel = 0; /* hats, snare, toms: the hands are on the fill */ else if (h.at >= first - 1e-3f && (kicks || (h.step % 4 && a > .5f))) h.vel = 0; } /* the kick keeps the quarter notes, unless the fill plays it */
                v.erase(std::remove_if(v.begin(), v.end(), [](const GrooveHit& h) { return h.vel <= 0; }), v.end());
                for (int i = 0; i < m; ++i) { const float t = w0 + o[i].t; if (std::fabs(t - std::round(t)) < 1e-3f) put((int)std::lround(t), o[i].pad, o[i].vel); else putAt(t, o[i].pad, o[i].vel); }
                if (q.pos == 2 && a >= .5f) { const int next = w1 % total; if (mask >> crash & 1) put(next, crash, .9f); if (mask & 1) put(next, 0, 1.f); } } // out of a big fill: crash and kick on the one
            else if (part == FFill) {
                bool first = true; for (auto& h : v) if (in(h)) { const float r = rnd(); if (h.pad == 0 ? (a > .8f && !first) : r < .4f + .6f * a) h.vel = 0; if (h.pad == 0) first = false; }
                const int stride = a < .34f && len >= 4 ? 2 : 1; int at = 0;
                for (int s = w0; s < w1; s += stride) { const float t = (s - w0) / (float)len, r = rnd(), k = rnd(); if (r > .75f + .25f * a && s + stride < w1) continue;
                    if (drums) at = std::min((int)run.size() - 1, (int)(t * run.size() + (a > .5f ? k * 1.2f - .2f : 0))); else at = std::clamp(at + (k < .35f ? -1 : k < .7f ? 0 : 1), 0, (int)run.size() - 1);
                    put(s, run[std::max(0, at)], s + stride >= w1 ? 1.f : .55f + .4f * t); }
                if (drums && q.pos == 2 && a >= .5f) { const int next = w1 % total; if (mask >> crash & 1) put(next, crash, .9f); if (mask & 1) put(next, 0, brush ? .6f : 1.f); } } // out of a big fill: crash and kick on the one
            else for (auto& h : v) if (in(h)) { const float r = rnd(); if (a >= 1 || (drums ? h.pad != 0 : r > (1 - a) * .5f)) h.vel = 0; } /* 1.0.7: below 100 % a drum groove's pause keeps the kick going and drops the rest */
            v.erase(std::remove_if(v.begin(), v.end(), [](const GrooveHit& h) { return h.vel <= 0; }), v.end());
        } }
    std::sort(v.begin(), v.end(), [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
    p.count = (int)std::min(v.size(), (size_t)kMaxHits); p.steps = total; for (int i = 0; i < p.count; ++i) { p.hit[i] = v[i]; p.hit[i].at = std::clamp(p.hit[i].at, 0.f, total - .01f); }
}

// 1.0.4: speed 0 half, 1 as written, 2 double; swing kAsWritten or sixteenths (0 straight .. 1/3 triplets); feel kAsWritten or 0 (tight) .. 1.6 (loose)
constexpr float kAsWritten = 99;
// 1.0.11: humanize scales each row's push and drift (the Touch page's Humanize: 0 none, 1 as written, 2 twice), ghosts how loud
// the ghost strokes are (Ghost notes: hits at .35 and under, 0 gone, 1 as written, 2 twice as loud)
inline void readGroove(int number, Pattern& p, int speed = 1, float swingAs = kAsWritten, float feelAs = kAsWritten, const Flair* flair = nullptr, uint64_t mask = ~0ull, float humanize = 1, float ghosts = 1) {
    p = Pattern(); const int at = grooveIndex(number); if (at < 0) return;
    FactoryGroove g = kFactoryGrooves[at]; if (swingAs != kAsWritten) g.swing = std::clamp(swingAs, 0.f, .45f); if (feelAs != kAsWritten) g.feel = std::clamp(feelAs, 0.f, 1.6f);
    p.number = g.number; p.kit = g.kit; p.steps = g.steps; p.bpm = g.bpm; p.swing = g.swing; p.feel = g.feel; std::snprintf(p.name, sizeof p.name, "%s", g.name);
    // 1.0.11 (Eetu's brief): hits can be the digits 1 to 9 as well, velocities .1 to .9 (a ghost stroke at 20-35 is a 2); a row's
    // pad can carry a push and a drift in milliseconds, pad@push~drift: (percussion leaning 8 ms ahead of the beat, a brush's
    // sweeps wandering 10-15 ms either way). The drift is the same each time a groove is read.
    uint32_t dseed = 0x85EBCA6Bu * (uint32_t)(g.number + 1); auto dr = [&] { dseed = dseed * 1664525u + 1013904223u; return (int)(dseed >> 9 & 0xFFFF) / 32767.5f - 1; }; // -1..1
    const float msSteps = g.bpm / 15000.f; // a sixteenth lasts 15000 / bpm ms
    for (const char* s = g.hits; *s;) {
        char* e; int pad = (int)std::strtol(s, &e, 10); float push = 0, drift = 0;
        if (*e == '@') push = std::strtof(e + 1, &e);
        if (*e == '~') drift = std::strtof(e + 1, &e);
        if (*e != ':') break; s = e + 1;
        const bool roll = pad >= 100 && pad < 200, legato = pad >= 200 && pad < 300, trip = pad >= 300; pad %= 100; /* 1.0.7: a row numbered pad + 100 is a roll, two thirty-second notes a step */
        const int limit = trip ? p.steps * 3 / 2 : p.steps; /* 1.0.12: a row numbered pad + 300 is on the triplet grid, 24 steps a bar (fills in triplets) */
        const int first = p.count; /* 1.0.10: a row numbered pad + 200 is legato, each hit held until the next one on it (a brush's sweeps) */
        for (int i = 0; *s && *s != ';'; ++s, ++i) {
            float v = *s == 'X' ? 1.f : *s == 'x' ? .8f : *s == 'o' ? .6f : *s == '.' ? .35f : *s >= '1' && *s <= '9' ? (*s - '0') * .1f : 0.f;
            const float lean = v > 0 && g.feel > 0 && (push != 0 || drift != 0) ? (push + drift * dr()) * msSteps * humanize : 0.f; // none in a tight groove
            if (v > 0 && v < .36f && ghosts != 1) { v *= ghosts; if (v < .02f) v = 0; }
            if (v > 0 && p.count < kMaxHits && i < limit) p.hit[p.count++] = {std::max(0.f, (trip ? i / 1.5f : roll ? (float)i : i + (i & 1 ? g.swing : 0.f)) + lean), (uint8_t)pad, (uint8_t)(trip ? i * 2 / 3 : i), v};
            if (v > 0 && roll && p.count < kMaxHits && i < p.steps) p.hit[p.count++] = {std::max(0.f, i + .5f + lean), (uint8_t)pad, (uint8_t)i, v * .88f};
        }
        if (legato) for (int h = first; h < p.count; ++h) { const float next = h + 1 < p.count ? p.hit[h + 1].at : p.hit[first].at + p.steps; p.hit[h].len = std::clamp(next - p.hit[h].at - .25f, 1.f, 16.f); }
        if (*s == ';') ++s;
    }
    // feel (1.0.1, Eetu: groovy and shuffled grooves played like a person, techno left straight): every hit a little early
    // or late, louder or softer, longer or shorter, the same way each time; the backbeat sits a touch behind the beat.
    if (g.feel > 0) {
        uint32_t seed = 0x9E3779B9u * (uint32_t)(g.number + 1); auto r = [&] { seed = seed * 1664525u + 1013904223u; return (int)(seed >> 9 & 0xFFFF) / 32767.5f - 1; }; // -1..1
        for (int i = 0; i < p.count; ++i) {
            GrooveHit& h = p.hit[i]; const bool back = (h.pad == 2 || h.pad == 3) && h.step % 8 == 4;
            h.at = std::clamp(h.at + g.feel * (.09f * r() + (back ? .06f : 0.f)), 0.f, p.steps - .01f);
            h.vel = std::clamp(h.vel * (1 + g.feel * .14f * r()) * (h.step & 1 ? 1 - g.feel * .06f : 1.f), .05f, 1.f);
            h.len *= 1 + g.feel * .35f * r(); /* 1.0.10: of its own length (2 sixteenths, or a legato hit's) */
        }
    }
    std::sort(p.hit, p.hit + p.count, [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
    if (flair) applyFlair(p, *flair, mask, g.kit < 12 || g.kit >= 20, g.swing);
    if (speed == 0 || (speed == 2 && p.steps % 2 == 0 && p.steps >= 8)) { // half as fast over twice the bars, or twice as fast
        const float k = speed == 0 ? 2.f : .5f; p.steps = (int)std::lround(p.steps * k);
        for (int i = 0; i < p.count; ++i) { GrooveHit& h = p.hit[i]; h.at *= k; h.len *= k; h.step = (uint8_t)std::min(255, (int)h.at); }
    }
}

// A standard MIDI file of the pattern, once through: notes[pad] is the note each pad answers to. Drum channel 10.
inline std::vector<uint8_t> grooveMidi(const Pattern& p, const int* notes, double bpm) {
    struct Ev { int t; int order; uint8_t b[3]; }; std::vector<Ev> ev; const int ppq = 480;
    for (int i = 0; i < p.count; ++i) {
        const GrooveHit& h = p.hit[i]; const int t = (int)std::lround(h.at * ppq / 4), n = std::clamp(notes[h.pad], 0, 127);
        ev.push_back({t, 1, {0x99, (uint8_t)n, (uint8_t)std::clamp((int)std::lround(h.vel * 127), 1, 127)}}); ev.push_back({t + std::max(1, (int)std::lround(h.len * ppq / 4)), 0, {0x89, (uint8_t)n, 0}});
    }
    std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && a.order < b.order); });
    std::vector<uint8_t> trk; auto var = [&](uint32_t v) { uint8_t b[5]; int n = 0; b[n++] = v & 127; while (v >>= 7) b[n++] = (uint8_t)(v & 127) | 128; while (n) trk.push_back(b[--n]); };
    auto bytes = [&](std::initializer_list<int> l) { for (int x : l) trk.push_back((uint8_t)x); };
    const size_t len = std::strlen(p.name); bytes({0, 0xFF, 3}); var((uint32_t)len); trk.insert(trk.end(), p.name, p.name + len);
    const uint32_t us = (uint32_t)std::lround(60000000. / std::clamp(bpm, 20., 999.)); bytes({0, 0xFF, 0x51, 3, (int)(us >> 16 & 255), (int)(us >> 8 & 255), (int)(us & 255), 0, 0xFF, 0x58, 4, 4, 2, 24, 8});
    int last = 0; for (const Ev& e : ev) { var((uint32_t)(e.t - last)); trk.insert(trk.end(), e.b, e.b + 3); last = e.t; }
    var((uint32_t)std::max(0, p.steps * ppq / 4 - last)); bytes({0xFF, 0x2F, 0});
    std::vector<uint8_t> o = {'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, (uint8_t)(ppq >> 8), (uint8_t)(ppq & 255), 'M', 'T', 'r', 'k', (uint8_t)(trk.size() >> 24), (uint8_t)(trk.size() >> 16), (uint8_t)(trk.size() >> 8), (uint8_t)trk.size()};
    o.insert(o.end(), trk.begin(), trk.end()); return o;
}

} // namespace nb
