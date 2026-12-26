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
#include "Text.h"

namespace nb {

constexpr int kMaxHits = 1024; // 1.0.13: was 512; Flair lays a groove out over eight bars, and a hand drum's bar holds many light touches
struct GrooveHit { float at; uint8_t pad; uint8_t step; float vel; float len = 2; float pan = 0; }; // at, len: in sixteenths (at from the start, swing and feel included); pan: how far beside its pad's place it lands, -1 left .. 1 right (placeHits)
struct Pattern {
    int number = -1, kit = -1, steps = 0, count = 0; float bpm = 120, swing = 0, feel = 0; char name[48] = "No groove";
    float push[64] = {}, drift[64] = {}; // 1.0.13 (B6): where the groove's player puts each pad, in sixteenths (its row's pad@push~drift), for Flair's own notes
    float lilt[4] = {}; // 1.0.13: how far the beat's four sixteenths sit off the grid (kLilt), in sixteenths
    int strokes = 0, own = 0; // 1.1.0 (timeHand): how many strokes the hand that keeps the time has in it, as written, 0 where no hand does; and the groove's own steps, once it is laid out over eight bars
    GrooveHit hit[kMaxHits];
};

inline int grooveIndex(int number) { for (int i = 0; i < kNumFactoryGrooves; ++i) if (kFactoryGrooves[i].number == number) return i; return -1; }
// 1.0.13 (Eetu on the hand drums: "too robotic"): a player's own clock, -1..1, the same each time and seamless round the loop. It wanders
// over a beat or two instead of jumping from stroke to stroke: in real percussion playing one stroke's timing follows the last (r .3 to .5).
inline float playerClock(int groove, int who, float step, int steps) {
    const int beats = std::max(1, steps / 4); const float b = step / 4, i = std::floor(b), f = b - i;
    auto at = [&](int k) { uint32_t x = (uint32_t)groove * 2654435761u ^ (uint32_t)(who * 7919 + (k % beats + beats) % beats + 1) * 1597334677u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (int)(x >> 8 & 0xFFFF) / 32767.5f - 1; };
    return at((int)i) + (at((int)i + 1) - at((int)i)) * f * f * (3 - 2 * f);
}
// 1.1.0: the next groove that the menu shows, forwards or backwards round the list
inline int stepGroove(int index, int by) { do index = ((index + by) % kNumFactoryGrooves + kNumFactoryGrooves) % kNumFactoryGrooves; while (kFactoryGrooves[index].hidden); return index; }
// 1.1.0: whose grooves a kit plays. Tech DnB (23) has the DnB kit's pads in the same places, and its grooves are DnB's
inline int groovesOf(int kit) { return kit == 23 ? 3 : kit; }
inline int firstGrooveOf(int kit) { kit = groovesOf(kit); for (int i = 0; i < kNumFactoryGrooves; ++i) if (kFactoryGrooves[i].kit == kit) return i; return -1; }

// number: as saved. An unknown number gives the empty pattern.

// 1.0.5 Flair (Eetu: fills, variations, hits and pauses added to any groove, each with how often, how long, where in the
// bar and how much): the groove is laid out over eight bars and each part works on a window of the bars it is due in.
// The same seed gives the same groove every time; Roll again takes a new seed.
enum { FFill, FVary, FHits, FPause, kFlairParts };
struct FlairPart { int32_t every, len, pos; float amount; }; // every: 0 off, else each 1, 2, 4 or 8 bars; len: sixteenths (2, 4, 8, 16); pos: 0 start, 1 middle, 2 end of the bar; amount 0..1
// on: 0 off, 1 dealt by the rules of 1.0.5 to 1.0.14, 2 by those of 1.0.15 (kFlairNow). Those versions take any number but 0 for on, and play the deal by their own rules.
constexpr int kFlairNow = 2;
struct Flair { int32_t on = 0; uint32_t seed = 1; FlairPart part[kFlairParts] = {{4, 8, 2, .5f}, {2, 16, 0, .5f}, {1, 16, 0, .25f}, {0, 4, 2, 1.f}}; };
static_assert(sizeof(Flair) == 72, "Flair is saved as it is");
inline bool flairOk(const Flair& f) { for (auto& p : f.part) if (p.every < 0 || p.every > 8 || p.len < 1 || p.len > 16 || p.pos < 0 || p.pos > 2 || !(p.amount >= 0 && p.amount <= 1)) return false; return true; }
// 1.0.12 (Eetu: the tom fills were "way too fast", fills should sound like real playing): on a drum groove Flair's fill is a
// drummer's fill, by the rules tools/fills.py writes the library's fills with. Part 2b (Eetu: "very rapid hits of multiple
// bongos", the break fills "not great"): fills breathe. Tom notes at least 150 ms apart (125 for a pair on one drum or the last
// two into the crash); sixteenths only up to 90 BPM, eighths and eighth triplets to 125, eighths above (eighth triplets above 150
// only in metal); at most 4 tom notes a beat, 6 in two beats, 10 in a bar, on two or three drums; Mid Tom 2 down to the floor
// toms, a higher tom at most once as the first note and never in the break kits, House, Hip-Hop or Lo-fi; the break kits fill with
// the snare (an edit, ghosts building to an accent, a roll, a drop, at most two low-tom notes); House plays low and soft. Amount
// sets how many notes and drums, never how fast; below 80 % a half-bar fill rests for an eighth. Notes grow to an accent on the
// last one. w0: the window's first sixteenth in the bar (the grids stay on the beat); t counts sixteenths from the window's start.
// pad 255: the drop's empty beat (nothing is played, the groove is cleared from there). 1.0.13: the floor tom no deeper than a
// drummer's kit has (Low Tom 3, Pop Rock and House Low Tom 4, Metal all nine), Unison moves from a tom to the floor tom, and
// applyFlair plays the notes with two hands (see there).
struct FillNote { float t; uint8_t pad; float vel; };
template <class R> inline int drummerFill(FillNote* o, int maxNotes, int kit, uint64_t mask, float bpm, float swing, int w0, int L, float a, R&& rnd) {
    if (L < 1 || maxNotes < 8) return 0;
    const int tomPads[9] = {14, 12, 11, 9, 7, 5, kit == 21 ? 50 : 34, kit == 21 ? 49 : 33, kit == 21 ? 48 : 32};
    auto tom = [&](int i) { for (int d = 0; d < 9; ++d) for (int j : {i + d, i - d}) if (j >= 0 && j < 9 && (mask >> tomPads[j] & 1)) return tomPads[j]; return -1; };
    const bool hasSnare = (mask >> 2 & 1) != 0, hasKick = (mask & 1) != 0, anyTom = tom(8) >= 0;
    const float ms = 15000.f / std::clamp(bpm, 40.f, 400.f), tol = .5f, GAP = 110, PAIR = 85, LAST = 100, w1 = (float)(w0 + L); // part 2c: real drummers' moves
    const bool brk = kit == 3 || kit == 4 || kit == 8 || kit == 9, noTop = brk || kit == 0 || kit == 5 || kit == 10;
    static const int8_t topOf[23] = {4, 1, 3, 3, 3, 3, 1, 2, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 2, 1}; // the high rack tom: the highest at or under 220 Hz (Jazz 270; fills.top)
    static const int8_t accOf[23] = {1, 0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0}; // the highest tom an accent may use: 250 Hz (Jazz 330)
    const int top = topOf[std::clamp(kit, 0, 22)], capN = L <= 4 ? 4 : L <= 8 ? 6 : 10, maxDr = L > 8 ? 4 : 3;
    auto real = [&](float p) { const float r = std::round(p); return std::fabs(p - r) < 1e-4f && ((int)r & 1) ? p + swing : p; };
    auto gapMs = [&](float p0, float p1) { return (real(p1) - real(p0)) * ms; };
    auto okGap = [&](float p0, float p1, bool same, bool last) { return gapMs(p0, p1) >= (same ? PAIR : last ? LAST : GAP) - tol; };
    float c[48]; int n = 0; // candidate times, absolute sixteenths in the bar
    auto add = [&](float p) { if (p >= w0 - 1e-3f && p < w1 - 1e-3f && n < 48) c[n++] = std::round(p * 3) / 3; };
    auto grid = [&](float u) { n = 0; for (float p = std::ceil(w0 / u - 1e-3f) * u; p < w1 - 1e-3f; p += u) add(p); };
    enum { Pairs, Trip, KickTom, Unison, SnareTom, Space, Pickup, Roll, Glide, Edit, Ghosts, Answer, SRoll, Drop, Stab };
    static const int8_t voc[23][5] = {{Pickup, Pairs, Unison, Space, -1}, {Roll, Unison, Pickup, Pairs, -1}, {Unison, Pickup, Pairs, Space, -1},
        {Answer, Edit, Ghosts, SRoll, Drop}, {SRoll, Answer, Edit, Ghosts, Drop}, {Space, Pickup, SnareTom, Pairs, -1}, {Glide, Space, Pickup, Pairs, -1},
        {Pairs, Unison, Pickup, Trip, -1}, {Stab, Edit, Answer, Ghosts, Drop}, {Edit, Ghosts, Answer, Drop, -1}, {Space, Pickup, Pairs, Trip, -1},
        {Pairs, KickTom, Unison, Trip, -1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1},
        {Pairs, Trip, KickTom, SnareTom, -1}, {Trip, Pickup, Space, KickTom, -1}, {Unison, KickTom, Trip, Pairs, -1}};
    const int8_t* v5 = voc[std::clamp(kit, 0, 22)]; int nv = 0; while (nv < 5 && v5[nv] >= 0) ++nv;
    if (nv == 0) return 0;
    auto light = [&](int s) { return s == Space || s == Pickup || s == Answer || s == Ghosts || s == Drop; };
    int shape = v5[0];
    if (a < .34f || L <= 2) shape = brk ? (rnd() < .5f ? Answer : Ghosts) : (rnd() < .5f ? Space : Pickup); // a light fill: a tom or two
    else for (int tries = 0; tries < 8; ++tries) { shape = v5[rnd() < .4f ? 0 : 1 + std::min(nv - 2, (int)(rnd() * (nv - 1)))]; if (a <= .66f || !light(shape)) break; }
    if (!anyTom && !brk) shape = Ghosts; // a kit with no toms: the snare
    const bool tri = swing < 0;
    if (tri && (shape == Pairs || shape == SnareTom)) shape = Trip;
    if (shape == SnareTom && !(okGap(w1 - 6, w1 - 5, false, false) && okGap(w1 - 5, w1 - 4, false, false))) shape = Pairs;
    if (shape == KickTom && 4.f / 3 * ms < PAIR - tol) shape = Unison;
    int m = 0; auto emit = [&](float p, int pad, float vel) { if (pad >= 0 && m < maxNotes && p >= w0 - 1e-3f && p < w1 - 1e-3f) o[m++] = {p - w0, (uint8_t)pad, std::clamp(vel, .05f, 1.f)}; };
    auto pick2 = [&](int lo, int hi) { return lo + std::min(hi - lo, (int)(rnd() * (hi - lo + 1))); }; // lo..hi
    auto back = [&](float p) { return std::fabs(p - std::round(p)) < 1e-3f && (int)std::lround(p) % 8 == 4; }; // beat 2 or 4: the backbeat stays strong
    auto snareRise = [&](const float* t, int k, float v0) { for (int i = 0; i < k; ++i) if (hasSnare) emit(t[i], 2, std::max(back(t[i]) ? .9f : 0.f, v0 + (1 - v0) * std::pow(i / (float)std::max(1, k - 1), 1.3f))); };
    // the break kits: the snare leads, at most two low-tom notes. A fill that starts after beat 4 keeps its backbeat (Flair clears
    // the groove from 100 ms before a fill's first note)
    auto keepBack = [&] { const float s = w1 - 4; if (s < w0 || !back(s) || !hasSnare) return; float f = 1e9f; for (int i = 0; i < m; ++i) f = std::min(f, o[i].t + w0);
        if (f > s + 1e-3f && m < maxNotes) o[m++] = {s - w0, 2, .9f}; };
    if (shape == Edit || shape == Ghosts || shape == SRoll || shape == Drop || (brk && (shape == Answer || shape == Stab))) {
        if (shape == Drop) { if (L >= 4) { if (rnd() < .6f && hasKick) emit(w1 - 4, 0, .9f); else emit(w1 - 4, 255, 0); } return m; }
        if (shape == Edit) { static const int8_t e8[3][6] = {{8, 7, 4, 3, 2, 1}, {8, 5, 3, 2, 1, 0}, {6, 4, 3, 2, 1, 0}}, e4[3][4] = {{4, 3, 2, 1}, {4, 2, 1, 0}, {3, 2, 1, 0}};
            float t[6]; int k = 0; const int8_t* e = L >= 8 ? e8[pick2(0, 2)] : e4[pick2(0, 2)]; const int len = L >= 8 ? 6 : 4;
            for (int i = 0; i < len && e[i]; ++i) if (w1 - e[i] >= w0) t[k++] = w1 - e[i];
            const int keep = std::max(2, (int)std::lround(k * (.5f + .5f * a))); snareRise(t + (k - keep), keep, .45f + .1f * rnd()); keepBack(); return m; }
        if (shape == Ghosts) { const int g = a < .34f ? 2 : a < .66f ? 3 : L >= 8 ? 5 : 3; const float hit = rnd() < .6f ? w1 - 1 : w1 - 2; float t[8]; int k = 0;
            for (float p = hit - 1; p >= std::max((float)w0, w1 - 6) && k < g; p -= 1) if ((int)p % 2 || rnd() < .3f) t[k++] = p;
            if (k && t[k - 1] < w1 - 4 && w1 - 4 >= w0) { bool has = false; for (int i = 0; i < k; ++i) has |= std::fabs(t[i] - (w1 - 4)) < 1e-3f; if (!has && k < 8) t[k++] = w1 - 4; std::sort(t, t + k, std::greater<float>()); }
            for (int i = k - 1; i >= 0; --i) if (hasSnare) emit(t[i], 2, back(t[i]) ? .9f : .25f + .05f * pick2(0, 3)); if (hasSnare) emit(hit, 2, 1.f); keepBack(); return m; }
        if (shape == SRoll) { const int floor = tom(pick2(7, 8));
            if (floor >= 0 && rnd() < .5f && L >= 3 && 1.5f * ms >= PAIR - tol) { emit(w1 - 3, 2, .6f); emit(w1 - 2.5f, 2, .55f); emit(w1 - 1, floor, 1.f); keepBack(); return m; } // after the backbeat: a short roll, the floor tom
            const int k = std::min(L, a < .5f ? 2 : 3); for (int i = 0; i < 2 * k; ++i) emit(w1 - k + i * .5f, 2, .45f + .45f * (i / 2) / std::max(1, k - 1)); keepBack(); return m; }
        if (shape == Stab) { float t[2]; int k = 0; const int which = pick2(0, a < .5f ? 0 : 2);
            if (which == 0) t[k++] = w1 - 2; else if (which == 1 && L >= 8) { t[k++] = w1 - 6; t[k++] = w1 - 2; } else { t[k++] = w1 - 3; t[k++] = w1 - 1; }
            if (k == 2 && !okGap(t[0], t[1], false, true)) { t[0] = t[1]; k = 1; }
            const int d0 = pick2(top, 6); for (int i = 0; i < k; ++i) emit(t[i], tom(std::min(8, d0 + 2 * i)), i == k - 1 ? 1.f : .7f); return m; }
        // Answer: the snare on four, then one or two low toms on the "and" and the "a"
        float t[2]; int k = 0; const float s = w1 - 4;
        if (a >= .5f && okGap(w1 - 2, w1 - 1, false, true) && rnd() < .5f) { t[k++] = w1 - 2; t[k++] = w1 - 1; }
        else if (a >= .5f && okGap(s, w1 - 3, false, false) && okGap(w1 - 3, w1 - 1, false, true) && rnd() < .5f) { t[k++] = w1 - 3; t[k++] = w1 - 1; }
        else t[k++] = rnd() < .5f ? w1 - 2 : w1 - 1;
        if (s >= w0 && hasSnare) emit(s, 2, .9f);
        const int d0 = pick2(5, k == 2 ? 7 : 8); for (int i = 0; i < k; ++i) emit(t[i], tom(std::min(8, d0 + i)), i == k - 1 ? 1.f : .8f);
        return m;
    }
    // the tom shapes: candidate times on the beat's grid, as many as Amount asks
    int per = 2, nd = a < .34f ? 1 : a < .66f ? 2 : 3; if (L > 8 && a > .85f) nd = 4;
    bool kickEach = false, kickAfter = false, ghosts = false;
    const float tq = 4.f / 3;
    switch (shape) {
    case Pairs: { const bool s16 = ms >= GAP - tol; grid(s16 ? 1.f : 2.f); if (!s16 && L >= 8 && okGap(w1 - 2, w1 - 1, true, true)) add(w1 - 1); per = 2; break; } // sixteenths up to 136 BPM
    case Trip: if (tq * ms >= GAP - tol) grid(tq); else if (tq * ms >= PAIR - tol) { n = 0; for (int b = (w0 + 3) / 4 * 4 - 4; b < w1; b += 4) { add((float)b); add(b + 8.f / 3); } } else grid(8.f / 3);
        per = tq * ms >= GAP - tol ? 1 : 2; break;
    case KickTom: { n = 0; const int g = std::max(1, L / 4), gk = std::clamp((int)std::lround(g * (.4f + .6f * a)), 1, g);
        for (int k = gk; k >= 1; --k) { add(w1 - 4.f * k); add(w1 - 4.f * k + tq); } per = 2; kickAfter = true; nd = gk; break; }
    case Unison: grid(2); per = 2; kickEach = true; nd = L > 8 ? 3 : 2; break; // 1.0.13 (Eetu: "too machine-like"): no longer one drum four times
    case SnareTom: grid(2); per = 1; ghosts = true; break;
    case Space: { n = 0; const int k = (int)(rnd() * 3);
        if (tri) { if (k) add(w1 - 8.f / 3); add(w1 - tq); } else if (k == 1) { add(w1 - 4); add(w1 - 1); } else if (k == 2 && okGap(w1 - 2, w1 - 1, false, true)) { add(w1 - 2); add(w1 - 1); } else add(w1 - 1);
        per = 1; nd = n; break; }
    case Pickup: n = 0; if (tri) { if (L >= 3) add(w1 - 8.f / 3); if (tq * ms >= PAIR - tol) add(w1 - tq); } else { if (L >= 8 && rnd() < .4f) add(w1 - 6); add(w1 - 3); if (ms >= GAP - tol && rnd() < .5f) add(w1 - 2); add(w1 - 1); }
        per = 1; nd = n; break;
    case Roll: n = 0; for (int k = (L >= 16 ? 4 : 2); k >= 0; --k) add(w1 - 2 - 3.f * k); per = std::max(1, n - 1); nd = 2; break;
    case Glide: grid(tq); per = tq * ms >= GAP - tol ? 1 : 2; nd = 3; break;
    }
    if (shape != Space && shape != Pickup && shape != KickTom) { int want = std::clamp((int)std::lround(capN * (.3f + .7f * a)), 1, capN);
        if (shape == Trip && tq * ms >= GAP - tol) want = std::min(capN / 3 * 3, std::max(3, 3 * (int)std::lround(want / 3.f))); // 1.0.13: triplets start on a beat (whole beats of three)
        if (n > want) { std::memmove(c, c + (n - want), want * sizeof(float)); n = want; } }
    if (n == 0) return 0;
    // which drum: down the path, at least `per` notes to a drum, moving on only with 110 ms (100 into the crash), a pair with 85
    int accent = -1; float first = c[0];
    const int accLo = accOf[std::clamp(kit, 0, 22)];
    if (!noTop && accLo < top && n >= 3 && shape != Unison && shape != KickTom && rnd() < .2f) { accent = pick2(accLo, top - 1); int k = 0; for (int i = 1; i < n; ++i) if (okGap(first, c[i], false, false)) c[k++] = c[i]; n = k; if (nd >= maxDr) nd = maxDr - 1; }
    float wt[48]; int wg[48], nw = 0, g = 0, cnt = 0;
    for (int i = 0; i < n; ++i) { const bool last = i == n - 1;
        if (nw) { if (cnt >= per) { if (!okGap(wt[nw - 1], c[i], false, last)) continue; ++g; cnt = 0; } else if (!okGap(wt[nw - 1], c[i], true, false)) continue; }
        wt[nw] = c[i]; wg[nw++] = g; ++cnt; }
    if (nw == 0 && accent < 0) return 0;
    const int G = nw ? wg[nw - 1] + 1 : 0; nd = std::clamp(nd, 1, std::min(maxDr, std::max(1, G)));
    // from the high rack tom (most often) down to the floor tom about an octave under it: three to five toms lower, as a real kit spans
    int hi = rnd() < .7f ? top : pick2(top + 1, std::min(top + 3, 6)), lo = hi + 3 > 8 ? 8 : pick2(hi + 3, std::min(hi + 5, 8));
    // 1.0.13 (Eetu on the GM Rock fill: "not akin to real playing... maybe toms being used"): a fill ends on the floor tom a drummer
    // has, about an octave under the high rack tom; the deepest pads (Low Tom 4 and 5) only in Metal (and House's low lines). fills.floor_cap
    const int floorCap = kit == 22 ? 8 : kit == 0 || kit == 11 ? 7 : std::max(6, top + 3);
    if (!brk && lo > floorCap) { lo = floorCap; hi = std::min(hi, std::max(top, floorCap - 3)); }
    nd = std::max(1, std::min(nd, lo - hi + 1));
    int path[4]; path[0] = hi; path[nd - 1] = lo; // the drums between: any toms on the way down
    if (nd > 2) { int pool[9], np = 0; for (int i = hi + 1; i < lo; ++i) pool[np++] = i; for (int k = 0; k < nd - 2; ++k) { const int j = k + std::min(np - 1 - k, (int)(rnd() * (np - k))); std::swap(pool[k], pool[j]); }
        std::sort(pool, pool + nd - 2); for (int k = 1; k < nd - 1; ++k) path[k] = pool[k - 1]; }
    if (nd == 1) path[0] = lo;
    const bool snareFirst = !kickEach && !ghosts && shape != Roll && shape != Glide && hasSnare && nd >= 3 && G > 2 && rnd() < .3f;
    const int total = nw + (accent >= 0), house = kit == 0;
    const float v0 = .66f + .14f * rnd(); int k = 0; // 1.0.12 third pass: real drummers start a fill at a median 76 % (fills.rise)
    auto velAt = [&](int i) { const float f = total > 1 ? i / (float)(total - 1) : 1.f; const float v = i == total - 1 ? (a < .34f ? .9f : 1.f) : v0 + (.9f - v0) * std::pow(f, 1.2f); return house ? .25f + .25f * v : v; };
    if (accent >= 0) emit(first, tom(accent), velAt(k++));
    for (int i = 0; i < nw; ++i, ++k) {
        const int gi = wg[i]; int pad = tom(path[G <= 1 || nd == 1 ? nd - 1 : (int)std::floor(gi * (nd - 1) / (float)(G - 1) + .5f)]);
        if (snareFirst && gi == 0) pad = 2;
        if (shape == Space && n == 2 && i == 0 && !tri && rnd() < .3f && hasSnare) pad = 2;
        const float vel = velAt(k); emit(wt[i], pad, vel);
        if (ghosts && i + 1 < nw && hasSnare && rnd() < .75f) emit(wt[i] + 1, 2, .3f + .1f * rnd());
        if (kickAfter && hasKick && (i + 1 == nw || wg[i + 1] != gi)) emit(wt[i] + tq, 0, .8f);
        if (kickEach && hasKick) emit(wt[i], 0, std::min(1.f, vel + .1f));
        if (kickEach && i == nw - 1 && hasSnare) emit(wt[i], 2, house ? .5f : 1.f);
    }
    return m;
}

// 1.0.15: a list with all its room from the start. Humanize and Ghost notes read the groove again while the audio runs, and there
// nothing may ask the system for memory: it can keep the sound waiting.
template <class T, int N> struct Few {
    T item[N]; int n = 0;
    void push_back(const T& x) { if (n < N) item[n++] = x; }
    void cut(const T* from) { n = (int)(from - item); } // from here on nothing stays
    T* begin() { return item; }
    T* end() { return item + n; }
    size_t size() const { return (size_t)n; }
    bool empty() const { return n == 0; }
    T& operator[](size_t i) { return item[i]; }
};

// mask: the pads the kit has. drums: the groove is written for the drum kits' pad layout (kick 0, snare 2, toms 5 7 9 11 12 14 and 1.0.12 C1-C3, crash 13).
// 1.0.15 (found by trying the user's guide sentence by sentence), for what is dealt from now on; a deal from before stays as it was:
// - The kick is every kick of the groove's kit, and the backbeat every loud snare or clap on a beat. Until then only pad 1 counted, and the snare
//   and the clap on two and four, so a groove on an 808 or a sub kick had its kicks moved, dropped, doubled and cleared by a fill.
// - Extra notes fall on drums alone, never on a kick, a cymbal, a ride or an effect.
// - A pause of 25, 50 and 75 % was one and the same on every drum kit. Now the kick and the snare go on, the kick alone, or only its first stroke.
// - A waltz has bars of three beats: a fill had come in the middle of one, and the eight bars were nine of another kind.
// - A stroke that a variation moves, or that a fill plays, onto one of the same drum becomes one with it. In four deals of five a drum had been
//   struck twice at a moment, mostly a hat.
constexpr int kFirstCinema = 24, kFlairKits = (int)(sizeof kPlayerJitter / sizeof *kPlayerJitter); // 1.1.0: the cinematic kits come after all others, with one plan of pads
constexpr int kSwellLong = 42, kSwellShort = 43; // the pads of Cinematic Acoustic's cymbal swells
// 1.1.0: a fill in a cinematic kit is an ensemble that swells: one family of drums the groove plays, two pads of it in turn, from soft to hard,
// eighths at a low amount and sixteenths at a high one, never louder than the groove (most) allows, and the last strokes with all hands. A big one leads into a hit, a crash and a cymbal's swell.
struct CinemaFill { int family[4], few, all, first, crash, swell; }; // the drums it may roll on, the one if the groove has none of them; whose second pad joins in at the end, and what of if that rolls already; the hit it leads to, what rings with that, and the swell into it
constexpr CinemaFill kCinemaFills[] = {{{12, 0, 28, 20}, 12, 0, 0, 40, kSwellShort}, {{8, 40, 32, 8}, 8, 32, 32, 53, 60}, {{56, 8, 52, 0}, 56, 8, 0, 44, 42}};
template <class R, class P> inline void cinemaFill(P&& put, uint64_t used, uint64_t mask, int w0, int len, int next, float a, float most, R&& rnd, const CinemaFill& c) {
    int some[4], n = 0; for (int f : c.family) if (used >> f & 15 && (mask >> (f + 1) & 3) == 3) some[n++] = f; if (!n) { if ((mask >> (c.few + 1) & 3) != 3) return; some[n++] = c.few; }
    const int f = some[std::min(n - 1, (int)(rnd() * n))], turn = rnd() < .5f ? 3 : 4; int k = 0;
    for (int s = 0; s < len; ++s) { const float t = len > 1 ? s / (len - 1.f) : 1.f; if (s & 1 && t < 1.2f - a) continue; if (s % 4 == 2 && t < .5f - a) continue;
        const float vel = most * (.34f + (.36f + .25f * a) * t) * (k & 1 ? .84f : 1.f) * (1 + .05f * (2 * rnd() - 1)); put(w0 + s, f + (k % turn == turn - 1 ? 2 : 1), std::min(1.f, vel)); ++k;
        if (a >= .5f && s >= len - 2) put(w0 + s, f == c.all ? c.few + 1 : c.all + 2, vel * .85f); }
    if (next >= 0 && a >= .5f) { if (mask >> c.first & 1) put(next, c.first, most); if (mask >> c.crash & 1) put(next, c.crash, most * (.55f + .35f * a)); if (a >= .75f && mask >> c.swell & 1) put(next, c.swell, most * (.5f + .4f * a)); }
}
inline void applyFlair(Pattern& p, const Flair& f, uint64_t mask, bool drums, float swing) {
    if (!f.on || p.count == 0 || p.steps < 16 || p.steps % 16) return;
    const bool now = f.on >= kFlairNow && p.kit >= 0 && p.kit < kFlairKits; const int bar = now && p.steps % 12 == 0 ? 12 : 16, eight = 8 * bar; // 48 sixteenths are four bars of a waltz: no groove has three bars of four beats
    const uint64_t kickPads = now ? kKicksOf[p.kit] : 1, snarePads = now ? kSnaresOf[p.kit] : 12 /* pads 3 and 4 */; auto low = [&](int pad) { return (kickPads >> (pad & 63) & 1) != 0; }; auto snare = [&](int pad) { return (snarePads >> (pad & 63) & 1) != 0; };
    const int reps = std::max(1, std::min((eight + p.steps - 1) / p.steps, 240 / p.steps)), total = p.steps * reps, bars = total / bar;
    Few<GrooveHit, 2 * kMaxHits> v; for (int r = 0; r < reps; ++r) for (int i = 0; i < p.count; ++i) { GrooveHit h = p.hit[i]; h.at += r * p.steps; h.step = (uint8_t)std::min(255, (int)h.step + r * p.steps); v.push_back(h); }
    uint32_t seed = f.seed * 2654435761u + (uint32_t)p.number * 97u + 1; auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return (seed >> 8 & 0xFFFF) / 65536.f; }; // 0..1
    uint64_t used = 0; for (int i = 0; i < p.count; ++i) used |= 1ull << (p.hit[i].pad & 63);
    const bool brush = drums && p.kit == 21 && (used >> 32 & 0xFFFF) != 0; // 1.0.11 (Eetu: the toms in the brush fills sound bad): a brush groove (the Jazz kit's bank C) fills with brush strokes, no sticks or toms. 1.0.12: only the Jazz kit's bank C, the other kits' C1 to C3 are toms
    const int crash = brush ? 47 : 13;
    // 1.0.13 (long run, B6): the notes Flair adds are played by the groove's own drummer: a note's strength follows the kit's accent
    // map (kPlayerAccent: the time-keeping hand times the bar's accent cycle, as grooves.py plays the written grooves), it varies as
    // much as the player's do, and it sits where that player puts the drum (its row's push and drift, and the feel's give). A note a
    // variation moves takes the strength and the swing of its new place. Its own random numbers, so where Flair puts notes stays.
    const float* accMap = p.kit >= 0 && p.kit < kFlairKits ? kPlayerAccent[p.kit] : nullptr; const float jit = p.kit >= 0 && p.kit < kFlairKits ? kPlayerJitter[p.kit] : 0.f;
    uint32_t ps = seed ^ 0x27D4EB2Fu; auto pr = [&] { ps = ps * 1664525u + 1013904223u; return (int)(ps >> 9 & 0xFFFF) / 32767.5f - 1; }; // -1..1
    auto acc = [&](int s) { return accMap ? accMap[s % bar] : 1.f; };
    Few<int, 72> extra, run; for (int pad = 0; pad < 64; ++pad) if ((used & mask) >> pad & 1 && (now ? (kDrumsOf[p.kit] >> pad & 1) != 0 : !(drums && (pad == 0 || pad == 13 || pad == 15 || pad == 47)))) extra.push_back(pad); // ghost hits: what the groove plays, not the kick or the big cymbals
    if (drums && !brush && (mask >> 2 & 1) && !(used >> 2 & 1)) extra.push_back(2);
    if (now && !drums) for (int pad = 0; pad < 64; ++pad) if ((used & mask & (kKicksOf[p.kit] | kDrumsOf[p.kit])) >> pad & 1) run.push_back(pad); // a percussion kit's fill runs over all drums that the groove plays, the low ones too
    if (brush) { for (int pad : {32, 33, 33, 34}) if (mask >> pad & 1) run.push_back(pad); } /* tap, accents, a slap */ else if (drums) { for (int pad : {2, 2, 14, 11, 9, 7, 5}) if (mask >> pad & 1) run.push_back(pad); } if (run.empty()) run = extra; if (run.empty()) for (int pad = 0; pad < 64; ++pad) if (used >> pad & 1) run.push_back(pad); if (now && extra.empty()) extra = run;
    auto stepOf = [](const GrooveHit& h) { return (int)h.step; };
    auto onto = [&](int s, int pad) { for (auto& h : v) if (h.pad == pad && (stepOf(h) == s || (now && std::fabs(h.at - s - (s & 1 ? swing : 0.f)) < .35f))) return &h; return (GrooveHit*)nullptr; }; // the drum's own stroke at that moment: in a shuffle the last note of a triplet has the number of the step before it
    auto put = [&](int s, int pad, float vel) { if (s < 0 || s >= total || s > 255) return; if (GrooveHit* h = onto(s, pad)) { h->vel = std::max(h->vel, vel); return; } v.push_back({std::max(0.f, s + (s & 1 ? swing : 0.f) + p.lilt[s & 3]), (uint8_t)pad, (uint8_t)s, std::clamp(vel, .05f, 1.f)}); };
    auto played = [&](int s, int pad, float vel) { if (s < 0 || s >= total || s > 255) return; if (GrooveHit* h = onto(s, pad)) { h->vel = std::max(h->vel, vel); return; }
        const float at = s + (s & 1 ? swing : 0.f) + p.lilt[s & 3] + (p.feel > 0 ? p.push[pad & 63] + p.drift[pad & 63] * pr() + p.feel * .09f * pr() : 0.f);
        v.push_back({std::clamp(at, 0.f, total - .01f), (uint8_t)pad, (uint8_t)s, std::clamp(vel * acc(s) * (1 + jit * pr()), .05f, 1.f)}); };
    auto landing = [&](int s, float vel) { if (mask >> crash & 1) put(s, crash, .9f); GrooveHit* own = nullptr; if (now) for (auto& h : v) if (stepOf(h) == s && low(h.pad) && (!own || h.vel > own->vel)) own = &h; if (own) own->vel = std::max(own->vel, vel); else if (mask & 1) put(s, 0, vel); }; // out of a big fill: crash and kick on the one, the groove's own kick if it has one there
    for (int part : {FVary, FHits, FFill, FPause}) { const FlairPart& q = f.part[part]; if (q.every <= 0 || q.amount <= 0) continue;
        const int len = bar == 16 ? std::clamp((int)q.len, 1, 16) : q.len >= 16 ? bar : q.len >= 8 ? bar / 2 : std::max(1, (int)q.len); // the whole bar and half of it, in three beats too
        for (int b = 0; b < bars; ++b) { if ((b + 1) % q.every) continue;
            const int w0 = b * bar + (q.pos == 0 ? 0 : q.pos == 1 ? (bar - len) / 2 : bar - len), w1 = w0 + len; const float a = q.amount;
            auto in = [&](const GrooveHit& h) { return stepOf(h) >= w0 && stepOf(h) < w1; };
            if (part == FVary) { const size_t n = v.size();
                for (size_t i = 0; i < n; ++i) { if (!in(v[i]) || (low(v[i].pad) && (drums || v[i].step % bar == 0)) || (drums && snare(v[i].pad) && (v[i].step % bar % 8 == 4 || (now && v[i].step % 4 == 0 && v[i].vel >= .6f)))) continue; /* 1.0.7 (Eetu: a side stick where the kick should be): the kick and the backbeat are the groove, a variation leaves them alone */ const float r = rnd(), k = rnd();
                    if (r < a * .45f) { if (k < .4f) v[i].vel = 0; /* dropped */ else if (k < .8f) { const int from = stepOf(v[i]), to = from + (k < .6f ? 1 : -1); if (to >= w0 && to < w1) { const bool grid = std::fabs(v[i].at - from - (from & 1 ? swing : 0.f)) < .3f;
                        if (GrooveHit* h = now ? onto(to, v[i].pad) : nullptr) { if (h != &v[i]) { h->vel = std::max(h->vel, v[i].vel); v[i].vel = 0; } continue; } if (now && !grid) continue; /* a triplet or half a roll stays where it is */
                        v[i].at += to - from + (grid ? ((to & 1) - (from & 1)) * swing + p.lilt[to & 3] - p.lilt[from & 3] : 0.f); v[i].vel = std::clamp(v[i].vel * acc(to) / std::max(.05f, acc(from)), .05f, 1.f); v[i].step = (uint8_t)to; } } else v[i].vel = v[i].vel > .7f ? .45f : 1.f; }
                    else if (r > 1 - a * .2f && stepOf(v[i]) + 1 < w1) played(stepOf(v[i]) + 1, v[i].pad, .4f); } }
            else if (part == FHits) { if (!extra.empty()) for (int s = w0; s < w1; ++s) { const float r = rnd(), k = rnd(), l = rnd(); if (r < a * .35f) { bool kick = false; for (auto& h : v) kick |= drums && low(h.pad) && stepOf(h) == s; if (!kick) played(s, extra[std::min(extra.size() - 1, (size_t)(k * extra.size()))], .3f + .25f * l); } } } /* never on top of a kick */
            else if (part == FFill && drums && !brush) { // 1.0.12: a drummer's fill (drummerFill above)
                FillNote o[96]; const int m = drummerFill(o, 96, p.kit, mask, p.bpm, swing, w0 % bar, len, a, rnd); if (m == 0) continue;
                const float ms = 15000.f / std::clamp(p.bpm, 40.f, 400.f); bool kicks = false; float first = 1e9f;
                bool trip = false; for (int i = 0; i < m; ++i) { kicks |= o[i].pad == 0 || o[i].pad == 255; first = std::min(first, w0 + o[i].t); trip |= std::fabs(o[i].t - std::round(o[i].t)) > 1e-3f; } // 255: a drop, the beat cleared
                const float from = first + (std::fabs(first - std::round(first)) < 1e-3f && ((int)std::lround(first) & 1) ? swing : 0.f) - 100 / ms; // the hands leave the groove 100 ms before the first note
                const bool jazz = p.kit == 21; auto tomPad = [&](int q) { return q == 5 || q == 7 || q == 9 || q == 11 || q == 12 || q == 14 || (jazz ? q >= 48 && q <= 50 : q >= 32 && q <= 34); };
                for (auto& h : v) if (stepOf(h) >= w0 && stepOf(h) < w1 && tomPad(h.pad)) h.vel = 0; // 1.0.13: the groove's own fill makes way (two fills never mix)
                for (auto& h : v) { if (h.at < from || stepOf(h) >= w1) continue;
                    if (!low(h.pad)) h.vel = 0; /* hats, snare, toms: the hands are on the fill */ else if (h.at >= first - 1e-3f && (kicks || (h.step % 4 && (a > .5f || trip)))) h.vel = 0; } /* the kick keeps the quarter notes, unless the fill plays it (1.0.13: and never a straight eighth under triplets) */
                v.cut(std::remove_if(v.begin(), v.end(), [](const GrooveHit& h) { return h.vel <= 0; }));
                // 1.0.13 (Eetu on the batch 1 demo: Flair's fills "too machine-like", "not akin to real playing, change dynamics"): two hands
                // play it. The strokes alternate, the second hand some 15 % softer and a touch late, a move to another drum lands a little
                // harder, no two strokes alike; and where the groove has a feel the notes sit where a drummer puts them, some 5 ms either
                // side and pushing a little as the fill goes on (the machine genres stay on the grid). Notes at one moment move together.
                const bool human = p.feel > 0; uint32_t hs = seed ^ 0x5BD1E995u; auto hr = [&] { hs = hs * 1664525u + 1013904223u; return (int)(hs >> 9 & 0xFFFF) / 32767.5f - 1; };
                int ord[96]; for (int i = 0; i < m; ++i) ord[i] = i; std::sort(ord, ord + m, [&](int x, int y) { return o[x].t < o[y].t || (o[x].t == o[y].t && o[x].pad < o[y].pad); });
                int lastHand = -1; for (int j = 0; j < m; ++j) if (o[ord[j]].pad != 0 && o[ord[j]].pad != 255) lastHand = ord[j];
                const float t0 = o[ord[0]].t, span = std::max(1e-3f, o[ord[m - 1]].t - t0), vTop = lastHand >= 0 ? o[lastHand].vel : 1.f;
                float at0 = -1, dt = 0; bool left = true; int prevPad = -1;
                for (int j = 0; j < m; ++j) { FillNote& q = o[ord[j]]; if (q.pad == 255) continue;
                    if (std::fabs(q.t - at0) > 1e-3f) { at0 = q.t; bool hand = false; for (int k = j; k < m && std::fabs(o[ord[k]].t - q.t) < 1e-3f; ++k) hand |= o[ord[k]].pad != 0;
                        if (hand) left = !left; dt = human ? (5 * hr() + (left ? 2.f : 0.f) - 3 * (q.t - t0) / span) / ms : 0.f; }
                    if (q.pad != 0 && ord[j] != lastHand && q.vel >= .45f) { const float was = q.vel; float nv = q.vel * (left ? .85f : 1.f) * (prevPad >= 0 && q.pad != prevPad ? 1.06f : 1.f) + (human ? .04f : .015f) * hr();
                        q.vel = nv > was ? std::min(nv, std::max(was, std::min(.95f, vTop - .03f))) : std::max(.3f, nv); }
                    if (q.pad != 0) prevPad = q.pad;
                    const float t = w0 + q.t; const bool on = std::fabs(t - std::round(t)) < 1e-3f;
                    if (dt == 0 && on) put((int)std::lround(t), q.pad, q.vel);
                    else { const float at = t + (on && ((int)std::lround(t) & 1) ? swing : 0.f) + dt + (human ? p.push[q.pad & 63] : 0.f); /* B6: the snare where the groove's snare sits */ if (at >= 0 && at < total && at <= 255) { bool dup = false; for (auto& h : v) if (std::fabs(h.at - at) < (now ? .35f : .01f) && h.pad == q.pad) { h.vel = std::max(h.vel, q.vel); dup = true; }
                        if (!dup) v.push_back({at, q.pad, (uint8_t)std::clamp((int)std::lround(t), 0, 255), std::clamp(q.vel, .05f, 1.f)}); } } }
                if (q.pos == 2 && a >= .5f) landing(w1 % total, 1.f); }
            else if (part == FFill && now && p.kit >= kFirstCinema) {
                float most = 0; for (auto& h : v) most = std::max(most, h.vel); most = std::clamp(most, .5f, 1.f);
                for (auto& h : v) if (in(h) && (stepOf(h) > w0 || !low(h.pad)) && ((kKicksOf[p.kit] | kDrumsOf[p.kit]) >> (h.pad & 63) & 1)) h.vel = 0;
                cinemaFill(put, used, mask, w0, len, q.pos == 2 ? w1 % total : -1, a, most, rnd, kCinemaFills[p.kit - kFirstCinema]); }
            else if (part == FFill) {
                bool first = true; for (auto& h : v) if (in(h)) { const float r = rnd(); if (low(h.pad) ? (a > .8f && !first) : r < .4f + .6f * a) h.vel = 0; if (low(h.pad)) first = false; }
                const int stride = a < .34f && len >= 4 ? 2 : 1; int at = 0;
                for (int s = w0; s < w1; s += stride) { const float t = (s - w0) / (float)len, r = rnd(), k = rnd(); if (r > .75f + .25f * a && s + stride < w1) continue;
                    if (drums) at = std::min((int)run.size() - 1, (int)(t * run.size() + (a > .5f ? k * 1.2f - .2f : 0))); else at = std::clamp(at + (k < .35f ? -1 : k < .7f ? 0 : 1), 0, (int)run.size() - 1);
                    if (s + stride >= w1) put(s, run[std::max(0, at)], 1.f); else played(s, run[std::max(0, at)], .55f + .4f * t); }
                if (drums && q.pos == 2 && a >= .5f) landing(w1 % total, brush ? .6f : 1.f); }
            else { int one = 1 << 20; if (now) for (auto& h : v) if (in(h) && low(h.pad)) one = std::min(one, stepOf(h)); // 1.0.7: below 100 % a drum groove's pause keeps the kick going and drops the rest. 1.0.15: at 25 % the snare goes on as well, at 75 % the kick's first stroke is all
                for (auto& h : v) if (in(h)) { const float r = rnd(); if (a >= 1 || (!drums ? r > (1 - a) * .5f : low(h.pad) ? a > .66f && stepOf(h) > one : !now || a > .4f || !snare(h.pad))) h.vel = 0; } }
            v.cut(std::remove_if(v.begin(), v.end(), [](const GrooveHit& h) { return h.vel <= 0; }));
        } }
    std::sort(v.begin(), v.end(), [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
    p.count = (int)std::min(v.size(), (size_t)kMaxHits); p.steps = total; for (int i = 0; i < p.count; ++i) { p.hit[i] = v[i]; p.hit[i].at = std::clamp(p.hit[i].at, 0.f, total - .01f); }
}

// 1.0.4: speed 0 half, 1 as written, 2 double; swing kAsWritten or sixteenths (0 straight .. 1/3 triplets); feel kAsWritten or 0 (tight) .. 1.6 (loose)
constexpr float kAsWritten = 99;
// 1.0.11: humanize scales each row's push and drift (the Touch page's Humanize: 0 none, 1 as written, 2 twice), ghosts how loud
// the ghost strokes are (Ghost notes: hits at .35 and under, 0 gone, 1 as written, 2 twice as loud)
// 1.0.15: whole: Humanize scales the feel's part of the timing as well, so that at 0 % every hit is on the grid, as the guide says. Until then a
// groove kept that part, up to 24 ms, wherever the knob stood; a kit from before keeps it still.

} // namespace nb
#include "BrushPlay.h"
namespace nb {
// 1.1.0 (Eetu: "playing that sounds like a jazz drummer actually playing"): the Jazz kit's brush grooves are written stroke by stroke (tools/brushes.py),
// each with its own place, strength and length. Swing moves the skip notes, Feel and Humanize how far a stroke falls beside its place, Ghost notes
// the soft strokes of the hands but not the brushes that stay on the head. Flair speaks brush, and at the end the left brush makes way for its own hand.
constexpr int kNewVariations = 24576; // 1.1.0: 174 variations written anew; the old ones are hidden and stay for the projects that play them
constexpr int kRollGrooves = 28672; // 1.1.0: snare rolls and roll fills for DnB and drill, + groove * 8 + place
constexpr int kBrushGrooves = 32768; // the first one's number; a family has sixteen
inline void readBrushes(const FactoryGroove& g, Pattern& p, int speed, bool swung, const Flair* flair, uint64_t mask, float humanize, float ghosts) {
    using namespace brush; constexpr uint8_t kPadsOf[] = {LSlap, Swish, FootHat, Ride, LTap, Swirl, Kick, Tap, Accent, Slap, Flick, Line, RCircle, Circle, Zip, Roll, Rim, HiTom, FloorTom, 44, 45, 46, 47}; // as PADS in brushes.py
    auto digit = [](char c) { return c - '#' - (c > '?') - (c > '\\'); }; auto two = [&](const char* c) { return digit(c[0]) * 90 + digit(c[1]); }; // 90 of them from '#' on, without '?' and the backslash
    const float ms = g.bpm / 15000; const int bar = g.steps % 12 == 0 ? 12 : 16; Few<GrooveHit, 2 * kMaxHits> v; p.feel = g.feel * humanize;
    for (const char* s = g.hits; *s; s += 9) {
        int pad = digit(s[0]); const bool skip = pad >= 45; pad = kPadsOf[pad % 45]; const float place = two(s + 1) / 30.f; float vel = two(s + 5) / 8000.f;
        if (ghosts != 1 && vel < .36f && !foot(pad) && !glides(pad)) { vel = std::min(1.f, vel * ghosts); if (vel < .02f) continue; }
        const float at = std::clamp(place + (skip ? g.swing : 0.f) + p.feel * ms * (two(s + 3) - 4050) / 20, 0.f, g.steps - .02f);
        v.push_back({at, (uint8_t)pad, (uint8_t)std::min(255, (int)std::lround(place)), vel, std::min(two(s + 7) / 60.f, g.steps - at)});
    }
    if (flair && flair->on) { // laid out over eight bars, as every groove with Flair
        const int laps = std::max(1, 8 * bar / g.steps); const size_t n = v.size(); for (size_t i = n; i < n * laps; ++i) { GrooveHit h = v[i % n]; const int by = (int)(i / n) * g.steps; h.at += by; h.step = (uint8_t)std::min(255, h.step + by); v.push_back(h); }
        p.steps = g.steps * laps; brushFlair(v, *flair, g.number, mask, p.steps, bar, g.bpm, swung, g.swing, p.feel);
    }
    if (speed == 0 || speed == 2) { const float k = speed == 0 ? 2.f : .5f; p.steps = (int)std::lround(p.steps * k); // a stroke that rings as made does so at any speed, one that slides or stays on the head goes with the beat
        for (auto& h : v) { h.at *= k; h.step = (uint8_t)std::min(255, (int)h.at); if (glides(h.pad) || h.len > 200 * ms) h.len *= k; h.len = std::min(h.len, p.steps - h.at); } }
    std::sort(v.begin(), v.end(), [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
    partBrushes(v, p.steps, g.bpm); // the kick under brushes is felt more than heard, 5 dB softer than under sticks, and the foot's hat a small chick
    for (auto& h : v) if (p.count < kMaxHits) { if (foot(h.pad)) h.vel = std::clamp(h.vel * (h.pad == FootHat ? 1.41f : .55f), .02f, 1.f); p.hit[p.count++] = h; }
}
inline void readGroove(int number, Pattern& p, int speed = 1, float swingAs = kAsWritten, float feelAs = kAsWritten, const Flair* flair = nullptr, uint64_t mask = ~0ull, float humanize = 1, float ghosts = 1, bool whole = false) {
    p = Pattern(); const int at = grooveIndex(number); if (at < 0) return;
    FactoryGroove g = kFactoryGrooves[at]; if (swingAs != kAsWritten) g.swing = std::clamp(swingAs, 0.f, .45f); if (feelAs != kAsWritten) g.feel = std::clamp(feelAs, 0.f, 1.6f);
    p.number = g.number; p.kit = g.kit; p.steps = g.steps; p.bpm = g.bpm; p.swing = g.swing; p.feel = whole ? g.feel * humanize : g.feel; std::snprintf(p.name, sizeof p.name, "%s", g.name);
    if (number >= kBrushGrooves) { readBrushes(g, p, speed, kFactoryGrooves[at].swing != 0, flair, mask, humanize, ghosts); return; }
    // 1.0.11 (Eetu's brief): hits can be the digits 1 to 9 as well, velocities .1 to .9 (a ghost stroke at 20-35 is a 2); a row's
    // pad can carry a push and a drift in milliseconds, pad@push~drift: (percussion leaning 8 ms ahead of the beat, a brush's
    // sweeps wandering 10-15 ms either way). The drift is the same each time a groove is read.
    uint32_t dseed = 0x85EBCA6Bu * (uint32_t)(g.number + 1); auto dr = [&] { dseed = dseed * 1664525u + 1013904223u; return (int)(dseed >> 9 & 0xFFFF) / 32767.5f - 1; }; // -1..1
    const float msSteps = g.bpm / 15000.f; // a sixteenth lasts 15000 / bpm ms
    const uint64_t timing = g.feel > 0 && g.kit >= 0 && g.kit < 23 ? kTimeOf[g.kit] : 0; // 1.1.0: see timeHand
    // 1.0.13: the lilt of a style, measured from real drummers (samba's last two sixteenths come early): off in a tight groove, or when the
    // swing is chosen by hand. A row marked ^player is a drum under two hands: its player wanders on a clock of their own (playerClock) and
    // the left hand, on the sixteenths between the eighths, lands a little late. A push of 20 ms or more is written, not felt: a flam's first
    // stroke or the second half of a roll keeps its place in a tight groove and at any Humanize.
    if (g.feel > 0 && swingAs == kAsWritten) for (int i = 0; i < 4; ++i) p.lilt[i] = kLilt[g.lilt][i] * std::min(1.f, humanize);
    for (const char* s = g.hits; *s;) {
        char* e; int pad = (int)std::strtol(s, &e, 10); float push = 0, drift = 0;
        s = e; if (*s == '@') readNumber(++s, push);
        if (*s == '~') readNumber(++s, drift);
        const int hand = *s == '^' ? (int)std::strtol(s + 1, &e, 10) : 0; if (hand) s = e;
        if (*s != ':') break; ++s;
        const bool roll = pad >= 100 && pad < 200, legato = pad >= 200 && pad < 300, trip = pad >= 300; pad %= 100; /* 1.0.7: a row numbered pad + 100 is a roll, two thirty-second notes a step */
        const int limit = trip ? p.steps * 3 / 2 : p.steps; /* 1.0.12: a row numbered pad + 300 is on the triplet grid, 24 steps a bar (fills in triplets) */
        const bool fixed = std::fabs(push) >= 20;
        const int first = p.count; /* 1.0.10: a row numbered pad + 200 is legato, each hit held until the next one on it (a brush's sweeps) */
        if (!roll && !legato && !trip && g.feel > 0 && !fixed) { p.push[pad & 63] = push * msSteps * humanize; p.drift[pad & 63] = drift * msSteps * humanize; } // 1.0.13 (B6): for Flair
        for (int i = 0; *s && *s != ';'; ++s, ++i) {
            float v = *s == 'X' ? 1.f : *s == 'x' ? .8f : *s == 'o' ? .6f : *s == '.' ? .35f : *s >= '1' && *s <= '9' ? (*s - '0') * .1f : 0.f;
            const float own = !hand || v <= 0 ? 0.f : 1.1f * drift * playerClock(g.number, hand, trip ? i / 1.5f : (float)i, p.steps) + (i & 1 ? 3.5f : 0.f);
            float lean = v > 0 && g.feel > 0 && (push != 0 || drift != 0) ? ((fixed ? 0 : push) + own + (hand ? .5f : 1.f) * drift * dr()) * msSteps * humanize : 0.f; // none in a tight groove
            if (fixed) lean += push * msSteps;
            p.strokes += v > 0 && i < limit && (timing >> (pad & 63) & 1); // before the Ghost notes knob can take any away
            if (v > 0 && v < .36f && ghosts != 1) { v *= ghosts; if (v < .02f) v = 0; }
            if (v > 0 && p.count < kMaxHits && i < limit) p.hit[p.count++] = {std::max(0.f, (trip ? i / 1.5f : roll ? i + p.lilt[i & 3] : i + (i & 1 ? g.swing : 0.f) + p.lilt[i & 3]) + lean), (uint8_t)pad, (uint8_t)(trip ? i * 2 / 3 : i), v};
            if (v > 0 && roll && p.count < kMaxHits && i < p.steps) p.hit[p.count++] = {std::max(0.f, i + .5f + p.lilt[i & 3] + lean), (uint8_t)pad, (uint8_t)i, v * .88f};
        }
        if (legato) for (int h = first; h < p.count; ++h) { const float next = h + 1 < p.count ? p.hit[h + 1].at : p.hit[first].at + p.steps; p.hit[h].len = std::clamp(next - p.hit[h].at - .25f, 1.f, 16.f); }
        if (*s == ';') ++s;
    }
    // feel (1.0.1, Eetu: groovy and shuffled grooves played like a person, techno left straight): every hit a little early
    // or late, louder or softer, longer or shorter, the same way each time; the backbeat sits a touch behind the beat.
    if (g.feel > 0) {
        uint32_t seed = 0x9E3779B9u * (uint32_t)(g.number + 1); auto r = [&] { seed = seed * 1664525u + 1013904223u; return (int)(seed >> 9 & 0xFFFF) / 32767.5f - 1; }; // -1..1
        // 1.0.13 (long run, Stage 1): House's clap is programmed on the grid (real dance drummers: 1 ms ahead of the kick); DnB, Jungle,
        // Hip-Hop, Breakbeat, Lo-fi and GM Acoustic write their backbeat's place in ms in the snare and clap rows (pad@ms), so no lean here.
        const float lay = g.kit == 0 || g.kit == 3 || g.kit == 4 || g.kit == 5 || g.kit == 9 || g.kit == 10 || g.kit == 20 ? 0.f : .06f;
        for (int i = 0; i < p.count; ++i) {
            GrooveHit& h = p.hit[i]; const bool back = (h.pad == 2 || h.pad == 3) && h.step % 8 == 4;
            h.at = std::clamp(h.at + p.feel * (.09f * r() + (back ? lay : 0.f)), 0.f, p.steps - .01f);
            h.vel = std::clamp(h.vel * (1 + g.feel * .14f * r()) * (h.step & 1 ? 1 - g.feel * .06f : 1.f), .05f, 1.f);
            h.len *= 1 + g.feel * .35f * r(); /* 1.0.10: of its own length (2 sixteenths, or a legato hit's) */
        }
    }
    std::sort(p.hit, p.hit + p.count, [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
    if (flair) applyFlair(p, *flair, mask, g.kit < 12 || (g.kit >= 20 && g.kit < kFirstCinema), g.swing);
    if (speed == 0 || (speed == 2 && p.steps % 2 == 0 && p.steps >= 8)) { // half as fast over twice the bars, or twice as fast
        const float k = speed == 0 ? 2.f : .5f; p.steps = (int)std::lround(p.steps * k);
        for (int i = 0; i < p.count; ++i) { GrooveHit& h = p.hit[i]; h.at *= k; h.len *= k; h.step = (uint8_t)std::min(255, (int)h.at); }
    }
}

// 1.1.0 (Eetu's pick from a list, heard in eight grooves before and after): the hand that keeps the time on the hats and rides of the drummers'
// kits. Ours was too even and too exact beside ten recorded drummers (the Groove MIDI Dataset, 9,843 times two bars): their strokes lie 8.5 dB
// apart and ours 3 to 5, theirs change by 2 dB from bar to bar and ours by 1, theirs stray by 8 ms and ours by 1 to 3. So the hand leans on
// the accents a groove has, and strokes that are all alike get those that a hand makes by itself: on the beat, a little more on two and four,
// light in between. It swells and eases off over some bars, and no two strokes are the same. For that the groove is laid out over eight bars,
// as Flair does it; what a song plays once keeps its length. Hats and rides together stay as loud as they were, the other drums as they are.
// The same groove is played the same way each time. amount: 0 as written, 1 as approved (Humanize at 50 %). slow: how much longer the groove
// lasts than written (2 at half speed). After oneHat, before placeHits.
inline bool playedOnce(const FactoryGroove& g) { for (const char* l : {"Intro", "Break", "Fill", "Crash in", "Roll fill"}) if (!std::strcmp(g.label, l)) return true; return g.family < 0 && g.steps < 32; }
inline void timeHand(Pattern& p, float amount, float slow = 1) {
    const int at = p.strokes ? grooveIndex(p.number) : -1; if (at < 0 || p.steps <= 0) return;
    const FactoryGroove& g = kFactoryGrooves[at]; const bool once = playedOnce(g), waltz = p.steps % 12 == 0; const int eight = waltz ? 96 : 128, own = p.steps, n = p.count;
    if (p.strokes * (once ? 1 : eight / g.steps) < 8) return; // too few to keep the time
    int laps = 1; if (!once) while (laps * 2 * own <= eight && laps * 2 * n <= kMaxHits) laps *= 2;
    for (int i = n; i < n * laps; ++i) { GrooveHit& h = p.hit[i] = p.hit[i % n]; h.at += i / n * own; h.step = (uint8_t)std::min(255, h.step + i / n * own); }
    if (laps > 1) p.own = own, p.count = n * laps, p.steps = own * laps;
    if (amount <= 0) return;
    // what the groove has: each stroke in dB (v ^ 1.12, as a sound with Vel level at 70 % plays it), its place in two bars, and what is left over
    const uint64_t time = kTimeOf[p.kit], open = kOpenOf[p.kit]; const int two = waltz ? 24 : 32;
    auto mine = [&](const GrooveHit& h) { return h.pad < 64 && (time >> h.pad & 1); }; auto isOpen = [&](const GrooveHit& h) { return (int)(open >> h.pad & 1); };
    auto dB = [](float v) { return 22.4f * std::log10(std::max(v, .03f)); }; auto place = [&](const GrooveHit& h) { return h.step % two + 32 * isOpen(h); };
    float sum[64] = {}, all = 0, power = 0; int many[64] = {}, strokes = 0, closed = 0, beats = 0; bool there[256] = {};
    for (int i = 0; i < p.count; ++i) if (const GrooveHit& h = p.hit[i]; mine(h)) { const float l = dB(h.vel); sum[place(h)] += l; ++many[place(h)]; all += l; power += std::pow(h.vel, 2.24f); ++strokes; there[h.step] = true; if (!isOpen(h)) ++closed, beats += h.step % 4 == 0; }
    if (!strokes) return; // the Ghost notes knob took them all
    int gaps = 0, ones = 0; for (int s = 0, last = -1; s < 256; ++s) if (there[s]) { if (last >= 0) ++gaps, ones += s - last == 1; last = s; }
    const bool sixteenths = gaps && ones * 2 >= gaps; const float mid = all / strokes; float accents = 0, rest = 0, lean = 0, leans = 0;
    auto natural = [&](const GrooveHit& h) { const int k = h.step % 4; return (k == 0 ? 1.3f : k == 2 ? (sixteenths ? .3f : -1.3f) : -2.f) + (!waltz && h.step % 8 == 4 ? .7f : 0.f); };
    for (int i = 0; i < p.count; ++i) if (const GrooveHit& h = p.hit[i]; mine(h)) { const float a = sum[place(h)] / many[place(h)], r = dB(h.vel) - a; accents += (a - mid) * (a - mid); rest += r * r; if (!isOpen(h)) lean += natural(h), leans += natural(h) * natural(h); }
    accents = std::sqrt(accents / strokes); rest /= strokes; if (closed) lean /= closed; leans = std::sqrt(std::max(0.f, (leans - closed * lean * lean) / strokes));
    const float want = sixteenths ? (p.bpm < 125 ? 3.4f : 2.2f) : 2.6f, deeper = accents < want ? (std::min(2.2f, want / std::max(accents, .25f)) - 1) * amount : 0, lacks = want - accents * (1 + deeper);
    const float more = lacks > .3f && closed > 6 && leans > .3f ? amount * std::min(1.f, lacks / leans) * (beats < .95f * closed ? 1.f : .5f) : 0;
    // what no two strokes share: its own numbers for each, whatever the knobs do to the others
    auto dice = [&](uint32_t k) { uint32_t x = (uint32_t)p.number * 2654435761u ^ (k + 1) * 1597334677u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; return x ^ x >> 16; };
    auto bell = [](uint32_t x) { return ((x & 1023) + (x >> 10 & 1023) + (x >> 20 & 1023)) / 511.5f - 3; }; // three dice: -3 to 3, two times in three within 1
    constexpr float kSwells[3][2] = {{64, 1.06f}, {128 / 3.f, .78f}, {25.6f, .5f}}; float turn[3], often[3]; for (int k = 0; k < 3; ++k) turn[k] = dice(~(uint32_t)k) * 1.4629e-9f, often[k] = 6.2831853f * std::max(1.f, std::round(p.steps / kSwells[k][0])) / p.steps; // steps, dB
    const float ms = 15000 / std::max(20.f, p.bpm), drawn = std::sqrt(std::max(0.f, 2.25f - rest)); float last = 0, now = 0; // a stroke's own 1.5 dB and 6 ms, of which the groove's feel has some already
    for (int i = 0; i < p.count; ++i) if (GrooveHit& h = p.hit[i]; mine(h)) {
        uint32_t twin = 0; for (int k = i; k-- > 0 && p.hit[k].step + 1 >= h.step;) twin += p.hit[k].pad == h.pad && p.hit[k].step == h.step;
        const uint32_t x = dice((h.step * 64u + h.pad) * 4 + twin), y = dice(x); const float a = bell(x), b = std::clamp(bell(y), -2.f, 2.f); float l = dB(h.vel) + (sum[place(h)] / many[place(h)] - mid) * deeper + amount * drawn * std::clamp(a - .3f * last, -2.f, 2.f); last = a; // a loud stroke is seldom followed by another
        for (int k = 0; k < 3; ++k) l += amount * kSwells[k][1] * std::sin(often[k] * h.at + turn[k]);
        if (!isOpen(h)) l += (natural(h) - lean) * more;
        const float has = (p.drift[h.pad] * p.drift[h.pad] + .0081f * p.feel * p.feel) / 3 * slow * slow * ms * ms; h.at = std::clamp(h.at + b * std::sqrt(std::max(0.f, 36 * amount * amount - has)) / ms, 0.f, p.steps - .01f);
        h.vel = std::pow(10.f, l / 22.4f); now += std::pow(10.f, l / 10);
    }
    const float level = std::pow(power / now, 1 / 2.24f); for (int i = 0; i < p.count; ++i) if (GrooveHit& h = p.hit[i]; mine(h)) h.vel = std::clamp(h.vel * level, .05f, 1.f);
    std::sort(p.hit, p.hit + p.count, [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
}

// 1.1.0 (Eetu's pick from a list, heard in six grooves before and after): 46 of the drummers' grooves asked for a third hand, most in DnB and
// Breakbeat, and a deal of Flair can ask for one in any. Where three strokes of the hands fall within 25 ms, one rests: a hat where the ride plays,
// else the softer of two hats, else the softer of two strokes on the snare, else the softest, but never a crash. slow: as in timeHand, which goes before.
inline void twoHands(Pattern& p, float slow = 1) {
    if (p.kit < 0 || p.kit >= 23 || p.number >= kBrushGrooves) return; const uint64_t* held = kHeldOf[p.kit]; const float near_ = .025f * std::max(20.f, p.bpm) / 15 * slow;
    auto what = [&](const GrooveHit& h) { for (int k = 0; k < 5; ++k) if (h.pad < 64 && (held[k] >> h.pad & 1)) return k; return -1; }; enum { Hats, Rides, Snares, Toms, Crashes };
    for (int i = 0; i < p.count; ++i) { if (p.hit[i].vel <= 0 || what(p.hit[i]) < 0) continue;
        int end = i; while (end < p.count && p.hit[end].at - p.hit[i].at < near_) ++end;
        for (;;) { int many[5] = {}, all = 0, soft[5] = {-1, -1, -1, -1, -1};
            for (int j = i; j < end; ++j) if (const int k = p.hit[j].vel > 0 ? what(p.hit[j]) : -1; k >= 0) { ++many[k]; ++all; if (soft[k] < 0 || p.hit[j].vel < p.hit[soft[k]].vel) soft[k] = j; }
            if (all < 3) break;
            int rests = many[Hats] && (many[Rides] || many[Hats] > 1) ? soft[Hats] : many[Snares] > 1 ? soft[Snares] : -1;
            if (rests < 0) for (int k = 0; k < Crashes; ++k) if (soft[k] >= 0 && (rests < 0 || p.hit[soft[k]].vel < p.hit[rests].vel)) rests = soft[k];
            if (rests < 0) break; p.hit[rests].vel = 0; } }
    p.count = (int)(std::remove_if(p.hit, p.hit + p.count, [](const GrooveHit& h) { return h.vel <= 0; }) - p.hit);
}

// 1.1.0 (Eetu, 2026-12-26: "DnB Valley Stepper, why no hats at all in the grooves?"): two DnB families kept their time on Hat Tick alone, a
// click too short to be heard as a hat. Now Valley Stepper has closed hats on its eighths, an open one after each backbeat, and the ticks in
// between; Minimal has closed hats on its offbeats. The strokes stay where they are, only their pad and strength change. After twoHands.
// slow: as there.
inline int mainOf(int number) { return number < 0 || number >= kBrushGrooves ? -1 : number < 4096 ? number : number < 16384 ? (number - 4096) / 8 : number < kNewVariations ? (number - 16384) / 16 : number < kRollGrooves ? (number - kNewVariations) / 8 : (number - kRollGrooves) / 8; }
// 1.1.0: Trap UK Drill's main groove was written anew (tools/rolls.py). A project from before keeps the one it was made with; from here on its number
// reads the new one, which no menu shows
constexpr int kUkDrill = 105, kUkDrillAnew = kNewVariations + kUkDrill * 8;
inline int writtenAnew(int number) { return number == kUkDrill ? kUkDrillAnew : number; }
inline void realHats(Pattern& p, float slow = 1) {
    constexpr int kTick = 22, kClosed = 6, kOpen = 10; const int of = mainOf(p.number), kValley = 63, kMinimal = 55; if (of != kValley && of != kMinimal) return;
    for (int i = 0; i < p.count; ++i) { GrooveHit& h = p.hit[i]; if (h.pad != kTick) continue; const int at = (int)std::lround(h.at / slow) % 16;
        if (of == kMinimal) { if (at % 4 == 2) h.pad = kClosed, h.vel = std::min(1.f, h.vel * 1.1f); }
        else if (at % 8 == 6) h.pad = kOpen, h.vel = std::min(1.f, h.vel * 1.05f);
        else if (at % 2 == 0) h.pad = kClosed, h.vel = std::min(1.f, h.vel * 1.1f); }
}

// 1.1.0 (Eetu, 2026-12-26: "Snare rolls need more nuance in timing and volume to sound natural"): the hands that play a snare roll. As written,
// a roll's strokes lie within 3 ms of an even grid and rise in a straight line. In 1,099 rolls of ten recorded drummers (the Groove MIDI Dataset)
// every other stroke is about 2 dB softer, long and short gaps lie 13 to 18 ms apart, and the level strays by 5 dB around its rise. So the
// hands take turns, the weaker one softer and a little late; what is too fast for that is played in double strokes, the bounce softer and close
// behind its stroke. The beats inside carry small accents, a roll holds back before it opens up, and it pushes ahead in the middle but starts
// and ends in its place. The loudest stroke stays as loud as it was. The same groove is played the same way each time. amount: 0 as written,
// 1 with Humanize at 50 %. After twoHands, before placeHits. Heard and picked by Eetu ("A, further"). The rolls of the five kits whose older
// grooves were just as even (DnB, Jungle, Trap, Breakbeat, Orchestral) are played so too, and those that Flair deals there; four strokes of
// ordinary sixteenths are ghost notes, not a roll. Techno, Trance and Electro stay on the grid, and a project from before 1.1.0 plays as it did.
inline bool handRolled(int number) { return number >= kRollGrooves && number < kBrushGrooves; }
inline bool rolledKit(int kit) { return kit == 3 || kit == 4 || kit == 6 || kit == 9 || kit == 16; }
inline void playRolls(Pattern& p, float amount) {
    const bool written = handRolled(p.number); if (!(written || (p.number < kBrushGrooves && rolledKit(p.kit))) || p.kit < 0 || p.kit >= 23 || p.steps <= 0 || amount <= 0) return;
    if (handRolled(p.number) && mainOf(p.number) == kUkDrill) amount *= .45f; // UK Drill's are ruffs and short runs on their way up to a backbeat: with more the way up is lost
    const uint64_t snares = kHeldOf[p.kit][2] | kSnaresOf[p.kit]; const float ms = 15000 / std::max(20.f, p.bpm);
    auto bell = [&](int k, int salt) { uint32_t x = (uint32_t)p.number * 2654435761u ^ (uint32_t)(k * 8 + salt + 1) * 1597334677u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; x *= 3266489917u; x ^= x >> 16; return ((x & 1023) + (x >> 10 & 1023) + (x >> 20 & 1023)) / 511.5f - 3; }; // -3 to 3, two times in three within 1
    auto dB = [](float v) { return 22.4f * std::log10(std::max(v, .03f)); };
    Few<int, 64> run, with; /* with: strokes that fall together with one of the roll, and move as it does */ auto play = [&] {
        const int n = (int)run.size(); if (n < 3 || (!written && (n < 4 || (n == 4 && (p.hit[run[3]].at - p.hit[run[0]].at) * ms > 210)))) return;
        const float from = p.hit[run[0]].at, length = p.hit[run[n - 1]].at - from, gap = length / (n - 1) * ms, size = std::min(1.f, n / 8.f); const bool doubles = gap < 62; const int first = (int)std::lround(p.hit[run[0]].at * 2); const float sway = 3.1415927f * bell(first, 2), way = 3 + bell(first, 3); float before = -99, after = -99, prev = 0, level[64];
        for (int k = 0; k < n; ++k) { GrooveHit& h = p.hit[run[k]]; const float was = dB(h.vel), u = (h.at - from) / length, arc = std::sin(3.1415927f * u), half = h.at * 2; const int eighth = (int)std::lround(half);
            const bool bounce = doubles && (eighth & 1), weak = doubles ? (eighth >> 1 & 1) != 0 : (n - 1 - k) % 2 == 1, beat = eighth % 8 == 0 && !bounce;
            float l = was - 2.6f * size * arc + 1.3f * size * std::sin(sway + way * u), t = -8 * size * arc + 4 * size * arc * std::sin(way + sway * u); // held back in the middle and pushing there, and both sway a little, each roll in its own way
            if (bounce) l -= 2.8f, t -= .15f * gap; if (weak) l -= doubles ? 1.9f : 3.4f, t += doubles ? 3.f : .09f * gap;
            if (beat || k == 0) l += 2.4f;
            const bool ends = k == 0 || k == n - 1; l += 1.8f * std::clamp(bell(eighth, 0), -2.f, 2.f); t += (ends ? 1.f : 3.6f) * std::clamp(bell(eighth, 1), -2.f, 2.f);
            if (k == n - 1) l = was + .4f * (l - was); /* the last one leads into the bar line */ level[k] = was + amount * (l - was); before = std::max(before, was); after = std::max(after, level[k]); const float to = std::clamp(std::max(h.at + amount * t / ms, k ? p.hit[run[k - 1]].at + .45f * (h.at - prev) : 0.f), 0.f, p.steps - .01f) /* no stroke comes closer to the one before than .45 of its gap */, by = to - h.at; for (int w : with) if (w > run[k] && (k == n - 1 || w < run[k + 1])) p.hit[w].at = std::clamp(p.hit[w].at + by, 0.f, p.steps - .01f); prev = h.at; h.at = to; }
        for (int k = 0; k < n; ++k) p.hit[run[k]].vel = std::clamp(std::pow(10.f, (level[k] + before - after) / 22.4f), .05f, 1.f);
    };
    int last = -1; for (int i = 0; i < p.count; ++i) if (const GrooveHit& h = p.hit[i]; h.pad < 64 && (snares >> h.pad & 1)) {
        if (last >= 0 && (h.at - p.hit[last].at) * ms < 12) { with.push_back(i); continue; }
        if (last >= 0 && ((h.at - p.hit[last].at) * ms > 125 || run.size() == 64)) { play(); run.cut(run.begin()); with.cut(with.begin()); } // a roll's strokes follow within an eighth of a second
        run.push_back(i); last = i; }
    play();
    std::sort(p.hit, p.hit + p.count, [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
}

// 1.0.14 (Eetu, 2026-12-23: FL Studio loops a pattern, so a groove must fit its bars): where a hit's note starts and ends in ticks once the
// groove leaves for a piano roll or a MIDI file. No note starts or ends after the last bar line: one that hangs over it, even by a tick, makes
// FL's pattern a whole bar longer, and the loop has a hole there. The plugin's own playing keeps the lengths as written.
// wholeBars: a one-bar groove at double speed lasts half a bar, so it is written out twice; the other half of FL's bar would be silent.
// 1.1.0: and one that timeHand laid out over eight bars leaves at its own length where they are all alike (Humanize at 0 %).
inline void wholeBars(Pattern& p) {
    if (const int n = p.own > 0 ? p.count * p.own / p.steps : 0; n > 0) {
        bool same = true; for (int i = n; i < p.count; ++i) { const GrooveHit &a = p.hit[i - n], &b = p.hit[i]; same &= a.pad == b.pad && std::fabs(b.at - a.at - p.own) < 1e-3f && a.vel == b.vel && a.len == b.len && a.pan == b.pan; }
        if (same) p.count = n, p.steps = p.own, p.own = 0;
    }
    while (p.steps > 0 && p.steps % 16 && p.count * 2 <= kMaxHits) {
        for (int i = 0; i < p.count; ++i) { GrooveHit h = p.hit[i]; h.at += p.steps; h.step = (uint8_t)std::min(255, h.step + p.steps); p.hit[p.count + i] = h; }
        p.count *= 2; p.steps *= 2;
    }
}
struct NoteSpan { int from, length; };
inline NoteSpan noteSpan(const Pattern& p, const GrooveHit& h, int ppq) {
    const int end = std::max(1, p.steps * ppq / 4), from = std::clamp((int)std::lround(h.at * ppq / 4), 0, end - 1);
    return {from, std::clamp((int)std::lround(h.len * ppq / 4), 1, end - from)};
}
// 1.0.15: all of them, in the pattern's order. A note ends a tick before its key is struck again: hosts and samplers disagree about notes that
// overlap on one key, and here the first one's end cut the second one short. Of two hits on one key and one tick (the end of a roll on the
// next stroke, in 16 grooves) only the harder one is a note, the other one's length is 0. notes[pad] is the key each pad answers to.
inline std::vector<NoteSpan> noteSpans(const Pattern& p, const int* notes, int ppq) {
    std::vector<NoteSpan> s; for (int i = 0; i < p.count; ++i) s.push_back(noteSpan(p, p.hit[i], ppq));
    for (int i = 0; i < p.count; ++i) for (int k = i + 1; k < p.count && s[i].length > 0; ++k) {
        if (notes[p.hit[k].pad] != notes[p.hit[i].pad]) continue;
        if (s[k].from > s[i].from) { s[i].length = std::min(s[i].length, std::max(1, s[k].from - s[i].from - 1)); break; }
        s[p.hit[k].vel > p.hit[i].vel ? i : k].length = 0;
    }
    return s;
}

// A standard MIDI file of the pattern, once through: notes[pad] is the note each pad answers to. Drum channel 10.
inline std::vector<uint8_t> grooveMidi(const Pattern& p, const int* notes, double bpm) {
    struct Ev { int t; int order; uint8_t b[3]; }; std::vector<Ev> ev; const int ppq = 480;
    const std::vector<NoteSpan> spans = noteSpans(p, notes, ppq);
    for (int i = 0; i < p.count; ++i) {
        const GrooveHit& h = p.hit[i]; const NoteSpan at = spans[i]; if (!at.length) continue; const int n = std::clamp(notes[h.pad], 0, 127);
        ev.push_back({at.from, 1, {0x99, (uint8_t)n, (uint8_t)std::clamp((int)std::lround(h.vel * 127), 1, 127)}}); ev.push_back({at.from + at.length, 0, {0x89, (uint8_t)n, 0}});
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
