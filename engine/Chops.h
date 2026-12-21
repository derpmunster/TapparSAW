// Axechops (since 1.9): a library of written phrases, bass, chords, lead and arp lines by genre, that play from the key
// you hold, in any key and scale, in time with the song. Flair changes each pass a little: fills, variations, hits and
// pauses, worked out from a seed so the same song plays the same way every time.
// Nothing here touches voices: Synth asks for one pass of a phrase at a time and plays it.
#pragma once
#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "ChopLibrary.h"

namespace engine {

constexpr int kChopTicks = 12;           // per beat, as written
constexpr int kChopScales = 8;
inline const char* const kChopScaleNames[kChopScales] = {"Minor", "Major", "Dorian", "Phrygian", "Mixolydian", "Lydian", "Harmonic minor", "Melodic minor"};
inline const int8_t kChopSteps[kChopScales][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 3, 5, 7, 9, 11}};
inline bool chopMinor(int scale) { return kChopSteps[std::clamp(scale, 0, kChopScales - 1)][2] == 3; }
// Semitones above the root for a scale degree (0 = root, 7 = the octave, negative below) and a chromatic alteration.
inline int chopSemis(int deg, int scale, int alt) { const int q = deg >= 0 ? deg / 7 : -((6 - deg) / 7), r = deg - 7 * q; return kChopSteps[std::clamp(scale, 0, kChopScales - 1)][r] + 12 * q + alt; }
inline bool chopLine(int role) { return role == 0 || role == 2; } // bass and lead are one note at a time

struct ChopNote { float at, len; int8_t deg, alt; float vel; uint8_t str = 0, how = 0; int8_t push = 0; }; // in ticks while written, in beats once a pass is built
// A guitar performance's note (1.12, dev/GUITAR.md): `str` 1 to 6 is the string (low E first) and `deg` the fret, `alt` the capo shift
// for the key, `how` = kind | palm << 3 | stagger << 5, `push` ms off the beat as written. Kinds: 0 picked, 1 strum down, 2 strum up,
// 3 a muted hit, 4 hammer-on or pull-off, 5 slide, 6 harmonic, 7 bend (palm bits: quarter, half, full, bend and release; stagger bit 0: fast).
enum { kPlayPick, kPlayDown, kPlayUp, kPlayChk, kPlayHammer, kPlaySlide, kPlayHarmonic, kPlayBend };
inline int chopKind(const ChopNote& x) { return x.how & 7; }
inline bool chopStrummed(const ChopNote& x) { const int k = chopKind(x); return k == kPlayDown || k == kPlayUp || k == kPlayChk; }
constexpr int kChopMost = 1024; // notes in one pass, Flair included; the longest phrase has about 300

inline int chopCode(char c) { if (c >= 'A' && c <= 'Z') return c - 'A'; if (c >= 'a' && c <= 'z') return c - 'a' + 26; if (c >= '0' && c <= '9') return c - '0' + 52; return c == '-' ? 62 : 63; }
// A guitar performance as written (ChopInfo::play): the voicings (how many, then six frets + 1 per voicing, 0 for a string not
// played), then events of nine characters: start (2), length (2), the voicing or the fret, the strings as six bits, velocity
// step, kind + 8 x palm, (push + 8) + 16 x stagger. A strum becomes one note per string. Returns the count, 0 without one.
inline int decodePlay(int index, ChopNote* out, int most) {
    if (index < 0 || index >= kNumChops || !kChops[index].play) return 0;
    const char* s = kChops[index].play; int n = 0; const int nv = std::min(chopCode(*s++), 16); int8_t fret[16][6];
    for (int v = 0; v < nv; ++v) for (int k = 0; k < 6; ++k) fret[v][k] = (int8_t)(chopCode(*s++) - 1);
    for (; s[0] && s[1] && s[2] && s[3] && s[4] && s[5] && s[6] && s[7] && s[8] && n < most; s += 9) {
        const int at = chopCode(s[0]) << 6 | chopCode(s[1]), len = chopCode(s[2]) << 6 | chopCode(s[3]), c = chopCode(s[4]), mask = chopCode(s[5]); const float vel = (chopCode(s[6]) + 1) / 64.f;
        const int kp = chopCode(s[7]), ps = chopCode(s[8]); const uint8_t how = (uint8_t)((kp & 7) | ((kp >> 3) & 3) << 3 | (ps >> 4) << 5); const int8_t push = (int8_t)((ps & 15) - 8);
        if ((kp & 7) == kPlayDown || (kp & 7) == kPlayUp || (kp & 7) == kPlayChk) { if (c >= nv) continue; for (int k = 0; k < 6 && n < most; ++k) if ((mask >> k & 1) && fret[c][k] >= 0) out[n++] = {(float)at, (float)len, fret[c][k], 0, vel, (uint8_t)(k + 1), how, push}; }
        else { int k = 0; while (k < 5 && !(mask >> k & 1)) ++k; out[n++] = {(float)at, (float)len, (int8_t)std::min(c, 24), 0, vel, (uint8_t)(k + 1), how, push}; }
    }
    return n;
}
// The phrase as written, in ticks. Returns the count.
inline int decodeChop(int index, ChopNote* out, int most) {
    if (index < 0 || index >= kNumChops) return 0;
    const char* s = kChops[index].notes; int n = 0;
    for (; s[0] && s[1] && s[2] && s[3] && s[4] && s[5] && n < most; s += 6) {
        const int at = chopCode(s[0]) << 6 | chopCode(s[1]), len = chopCode(s[2]) << 6 | chopCode(s[3]), deg = chopCode(s[4]) - 24, x = chopCode(s[5]);
        out[n++] = {(float)at, (float)len, (int8_t)deg, (int8_t)(x / 16 - 1), (x % 16 + 1) / 16.f};
    }
    return n;
}

// What the player chose. Saved with the project, not with a preset: a sound and its phrase are picked separately.
struct ChopSettings {
    struct Part { int32_t every, len, pos, amount; }; // every: bars between (0 = never); len: sixteenths; pos: 0 start, 1 middle, 2 end of the bar; amount: 0..100
    int32_t on = 0, chop = 0;
    int32_t key = -1;      // -1: the key you hold sets it; 0..11: C to B, any key plays
    int32_t scale = 0;     // 0: as written (a held chord picks major or minor); 1..8: kChopScaleNames
    int32_t octave = 0;    // -2..2
    int32_t speed = 1;     // 0 half, 1 as written, 2 double
    int32_t swing = -1;    // -1 as written, else 0..100
    int32_t loose = 0;     // 0 tight, 1 loose: a little human timing and loudness
    int32_t hold = 0;      // keeps playing after you let go
    int32_t flair = 0, seed = 1;
    Part part[4] = {{4, 8, 2, 50}, {2, 16, 0, 50}, {1, 16, 0, 25}, {0, 4, 2, 100}}; // Fills, Variations, Hits, Pauses
    int32_t genre = -1, sub = -1, role = -1, page = 0; // the window's filters, so it opens where you left it
    bool operator==(const ChopSettings& o) const { return !std::memcmp(this, &o, sizeof o); }
    bool operator!=(const ChopSettings& o) const { return !(*this == o); }

    static constexpr int kFields = 31;
    void toInts(int32_t* v) const { int k = 0; for (int32_t x : {on, chop, key, scale, octave, speed, swing, loose, hold, flair, seed}) v[k++] = x; for (const Part& p : part) for (int32_t x : {p.every, p.len, p.pos, p.amount}) v[k++] = x; for (int32_t x : {genre, sub, role, page}) v[k++] = x; }
    // Anything out of range falls back to its default, so a damaged file plays something sensible.
    void fromInts(const int32_t* v, int count) {
        const ChopSettings d; *this = d; int32_t* f[kFields] = {&on, &chop, &key, &scale, &octave, &speed, &swing, &loose, &hold, &flair, &seed};
        int k = 11; for (Part& p : part) for (int32_t* x : {&p.every, &p.len, &p.pos, &p.amount}) f[k++] = x; for (int32_t* x : {&genre, &sub, &role, &page}) f[k++] = x;
        static const int lo[kFields] = {0, 0, -1, 0, -2, 0, -1, 0, 0, 0, INT32_MIN, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, -1, -1, -1, 0};
        static const int hi[kFields] = {1, kNumChops - 1, 11, kChopScales, 2, 2, 100, 1, 1, 1, INT32_MAX, 8, 16, 2, 100, 8, 16, 2, 100, 8, 16, 2, 100, 8, 16, 2, 100, kChopGenres - 1, kChopSubsMost - 1, kChopRoles - 1, 1000};
        for (int i = 0; i < kFields && i < count; ++i) if (v[i] >= lo[i] && v[i] <= hi[i]) *f[i] = v[i];
    }
};
inline const char* const kFlairParts[4] = {"Fills", "Variations", "Hits", "Pauses"};

// Lowest note of a phrase's root for each role, by pitch class: bass from A1, chords and arps from A3, leads from E4.
inline int chopRootNote(int role, int pc) { const int r = ((pc % 12) + 12) % 12; return role == 0 ? 33 + (r - 9 + 12) % 12 : role == 2 ? 64 + (r - 4 + 12) % 12 : 57 + (r - 9 + 12) % 12; }
// The scale a phrase plays in: as written, or the player's, or as written turned major or minor to fit a held chord.
// A minor phrase over a major chord becomes Mixolydian and a major one over a minor chord Dorian: the chords keep their place.
inline int chopScaleFor(const ChopSettings& s, int written, int chordMinor /* -1 none, 0 major, 1 minor */) {
    if (s.scale > 0) return s.scale - 1;
    if (chordMinor < 0 || chopMinor(written) == (chordMinor == 1)) return written;
    return chordMinor == 1 ? 2 : 4;
}

inline uint32_t chopHash(uint32_t a, uint32_t b, uint32_t c, uint32_t d) {
    uint32_t h = 2166136261u; for (uint32_t x : {a, b, c, d}) { h ^= x; h *= 16777619u; h ^= h >> 15; h *= 0x2c1b3c6du; h ^= h >> 12; }
    return h | 1;
}
struct ChopDice { uint32_t s; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) / 16777216.f; } int below(int n) { return std::min(n - 1, (int)(next() * n)); } };

// One pass of a phrase: the notes in beats from the start of the pass, sorted by start. `pass` counts passes from the start
// of the song (or from the key press), so Flair falls on the same bars every time. Returns the count.
// With `guitar` set, a phrase written as a guitar performance plays that way (its strings, frets, strokes), the capo shift for the
// key of pitch class `rootPc` in each note's `alt`; otherwise, and for any other instrument, its notes.
inline int buildChopPass(const ChopSettings& s, long pass, ChopNote* out, int most, bool guitar = false, int rootPc = 9) {
    const int index = std::clamp((int)s.chop, 0, kNumChops - 1); const ChopInfo& info = kChops[index];
    const int bars = std::max(1, (int)info.bars), end = bars * 4 * kChopTicks, role = info.role; const bool perf = guitar && info.play; const bool line = chopLine(role) && !perf;
    int n = perf ? decodePlay(index, out, most) : decodeChop(index, out, most); if (!n) return 0;
    int lo = 99, hi = -99; for (int i = 0; i < n; ++i) { lo = std::min(lo, (int)out[i].deg); hi = std::max(hi, (int)out[i].deg); }
    if (perf) { int shift = ((rootPc - 9) % 12 + 12) % 12; if (shift > 4) shift -= 12; if (lo + shift < 0) shift += 12; for (int i = 0; i < n; ++i) out[i].alt = (int8_t)shift; } // written in A: the capo moves it to the key, as low on the neck as the phrase allows (a riff on the open E string stays there)
    auto remove = [&](int i) { out[i] = out[--n]; };
    auto add = [&](float at, float len, int deg, int alt, float vel, const ChopNote* like = nullptr) { if (n < most && len > 0 && at < end) { out[n] = {at, std::min(len, end - at), (int8_t)std::clamp(deg, -24, 39), (int8_t)std::clamp(alt, -1, 2), std::clamp(vel, 1 / 16.f, 1.f)}; if (like) { out[n].alt = like->alt; out[n].str = like->str; out[n].how = like->how; out[n].push = like->push; } ++n; } };
    auto sounding = [&](float t, int* got, int max) { int k = 0; for (int i = 0; i < n && k < max; ++i) if (out[i].at <= t && out[i].at + out[i].len > t) got[k++] = i; return k; };
    auto keep = [&](int i) { return out[i].at < .5f; }; // the first note (or chord) of the phrase never changes

    if (s.flair) for (int b = 0; b < bars; ++b) for (int p = 0; p < 4; ++p) {
        const ChopSettings::Part& f = s.part[p]; if (f.every <= 0 || f.amount <= 0 || (perf && p < 2)) continue; // a performance keeps its hands: Hits and Pauses only
        const long bar = pass * bars + b; if ((bar + 1) % f.every) continue; // the last bar of each group
        ChopDice dice{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)bar, (uint32_t)p)}; const float amt = f.amount / 100.f;
        const float w = std::clamp((int)f.len, 1, 16) * 3.f, b0 = b * 48.f, from = b0 + (f.pos == 0 ? 0 : f.pos == 1 ? 24 - w / 2 : 48 - w), to = from + w;
        auto inside = [&](int i) { return out[i].at >= from - .01f && out[i].at < to - .01f && !keep(i); };
        if (p == 0) { // Fills: a run into what comes next, or chords struck again
            int before = -1, after = -1; for (int i = 0; i < n; ++i) { if (out[i].at < from - .01f && (before < 0 || out[i].at > out[before].at)) before = i; if (out[i].at >= to - .01f && (after < 0 || out[i].at < out[after].at)) after = i; }
            if (line || role == 3) {
                bool any = false; for (int i = 0; i < n; ++i) any |= inside(i); if (!any && before < 0) continue;
                const int start = before >= 0 ? out[before].deg : out[0].deg, goal = after >= 0 ? out[after].deg : out[0].deg;
                if (before >= 0 && out[before].at + out[before].len > from) out[before].len = std::max(1.f, from - out[before].at);
                for (int i = n - 1; i >= 0; --i) if (inside(i)) remove(i); // indices move from here on
                const float stepT = role == 0 && amt < .5f ? 6.f : 3.f; const int count = std::max(1, (int)(w / stepT)); const float vel = before >= 0 ? out[before].vel : .7f;
                const int dir = goal > start ? 1 : goal < start ? -1 : (dice.next() < .5f ? 1 : -1); int deg = goal - dir * count; if (std::abs(deg - start) > 7) deg = start; // walk in from below or above
                for (int k = 0; k < count; ++k) {
                    if (k > 0 && dice.next() > .45f + .55f * amt) { deg += dir; continue; } // a rest keeps the run from being a scale exercise
                    const bool last = k == count - 1; int d = deg, alt = 0;
                    if (last && amt > .7f && after >= 0 && line) { d = goal; alt = dir > 0 ? -1 : 1; if (chopSemis(goal, info.scale, alt) == chopSemis(goal - dir, info.scale, 0)) alt = 0, d = goal - dir; } // a chromatic step into the target
                    if (role == 3 && dice.next() < .3f * amt) d += dice.next() < .5f ? 7 : -7;
                    add(from + k * stepT, stepT * .9f, d, alt, vel * (k == 0 ? 1.f : .85f + .15f * dice.next())); deg += dir;
                }
            } else {
                int ch[12]; const int c = sounding(from, ch, 12); int degs[12], m = 0; float vel = .7f;
                if (c) for (int k = 0; k < c; ++k) { degs[m++] = out[ch[k]].deg; vel = out[ch[k]].vel; } else if (before >= 0) for (int i = 0; i < n && m < 12; ++i) if (out[i].at == out[before].at) { degs[m++] = out[i].deg; vel = out[i].vel; }
                if (!m) continue;
                for (int k = 0; k < c; ++k) if (out[ch[k]].at < from) out[ch[k]].len = std::max(1.f, from - out[ch[k]].at);
                for (int i = n - 1; i >= 0; --i) if (inside(i)) remove(i); // indices move from here on
                const float stepT = amt < .4f ? 6.f : 3.f;
                for (float t = from; t < to - .01f; t += stepT) if (t == from || dice.next() < .35f + .5f * amt) for (int k = 0; k < m; ++k) add(t, stepT * .7f, degs[k], 0, vel * (t == from ? 1.f : .8f));
            }
        } else if (p == 1) { // Variations: the same idea said another way
            if (line || role == 3) {
                for (int i = n - 1; i >= 0; --i) {
                    if (!inside(i) || dice.next() > amt) continue;
                    ChopNote& x = out[i]; const int move = dice.below(role == 0 ? 2 : 4);
                    if (role == 0) { if (move == 0) x.deg = (int8_t)(x.deg + (x.deg < (lo + hi) / 2 ? 7 : -7)); else x.deg = (int8_t)(x.deg + (x.deg + 4 <= hi + 2 ? 4 : -3)); } // the octave, or the fifth
                    else if (move == 0 && x.len >= 6) { const float h = x.len / 2; x.len = h; add(x.at + h, h, x.deg + (dice.next() < .5f ? 1 : -1), 0, x.vel * .85f); } // a neighbour note
                    else if (move == 1 && x.len >= 9) { const float t = x.len / 3, a = x.at; const int d = x.deg; const float v = x.vel; x.len = t; add(a + t, t, d + 1, 0, v * .85f); add(a + 2 * t, t, d, 0, v * .9f); } // a turn
                    else if (move == 2) x.deg = (int8_t)(x.deg + (dice.next() < .5f ? 2 : -2)); // another note of the chord
                    else x.deg = (int8_t)(x.deg + (x.deg + 7 <= hi + 3 ? 7 : -7)); // up or down the octave
                }
            } else {
                for (int i = 0; i < n; ++i) {
                    if (!inside(i)) { continue; } bool first = true; for (int j = 0; j < i; ++j) first &= !(out[j].at == out[i].at && inside(j)); if (!first || dice.next() > amt) continue;
                    int grp[12], g = 0; for (int j = 0; j < n && g < 12; ++j) if (out[j].at == out[i].at) grp[g++] = j; if (g < 2) continue;
                    int low = grp[0], top = grp[0]; for (int k = 1; k < g; ++k) { if (out[grp[k]].deg < out[low].deg) low = grp[k]; if (out[grp[k]].deg > out[top].deg) top = grp[k]; }
                    const int move = dice.below(3);
                    if (move == 0) out[low].deg = (int8_t)(out[low].deg + 7); // inversion up
                    else if (move == 1) out[top].deg = (int8_t)(out[top].deg - 7); // inversion down
                    else { const int d = out[top].deg + 2; bool have = false; for (int k = 0; k < g; ++k) have |= (out[grp[k]].deg - d) % 7 == 0; if (!have) add(out[i].at, out[i].len, d, 0, out[i].vel * .8f); } // an added seventh or ninth
                }
            }
        } else if (p == 2) { // Hits: accents and quick repeats
            const int count = n;
            for (int i = 0; i < count; ++i) {
                if (!inside(i)) { continue; } ChopNote& x = out[i]; const float roll = dice.next();
                if (roll < amt) x.vel = std::min(1.f, x.vel + .2f);
                if (roll < amt * .6f && x.len >= 6) { const int k = x.len >= 12 && dice.next() < .5f ? 3 : 2; const float t = x.len / k; x.len = t * .8f; for (int r = 1; r < k; ++r) add(x.at + r * t, t * .8f, x.deg, x.alt, x.vel * (1 - .12f * r), &x); }
            }
        } else { // Pauses: room to breathe, sometimes a held note instead
            const bool tie = dice.next() < .4f;
            for (int i = n - 1; i >= 0; --i) if (inside(i) && dice.next() < amt) remove(i);
            if (tie) for (int i = 0; i < n; ++i) if (out[i].at < from && out[i].at + out[i].len > from - 3 && out[i].at + out[i].len < to) out[i].len = to - out[i].at;
        }
    }

    std::sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at != b.at ? a.at < b.at : a.deg < b.deg; });
    if (line) { // one at a time: a note ends where the next begins (a written overlap of a tick is a slide and stays)
        int k = 0; for (int i = 0; i < n; ++i) { if (k && out[k - 1].at == out[i].at) { out[k - 1] = out[i]; continue; } out[k++] = out[i]; } n = k;
        for (int i = 0; i + 1 < n; ++i) if (out[i].at + out[i].len > out[i + 1].at + 1.01f) out[i].len = std::max(.5f, out[i + 1].at - out[i].at);
        for (int i = 0; i < n; ++i) { while (out[i].deg > hi + 3) out[i].deg = (int8_t)(out[i].deg - 7); while (out[i].deg < lo - 3) out[i].deg = (int8_t)(out[i].deg + 7); }
    } else { // the same note twice at once is one note
        int k = 0; for (int i = 0; i < n; ++i) { bool twice = false; for (int j = k - 1; j >= 0 && out[j].at == out[i].at; --j) twice |= out[j].deg == out[i].deg && out[j].alt == out[i].alt && out[j].str == out[i].str; if (!twice) out[k++] = out[i]; } n = k;
    }
    if (perf) { // one note at a time on a string: it ends where the next on that string begins; the hand is never dead on the beat
        for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) if (j != i && out[j].str == out[i].str && out[j].at > out[i].at + .01f && out[i].at + out[i].len > out[j].at + 1.01f) out[i].len = std::max(.5f, out[j].at - out[i].at);
        ChopDice d{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)pass, 77)}; const float tick = info.bpm / 5000.f; // ms to ticks at the written tempo
        float last = -1, move = 0; for (int i = 0; i < n; ++i) { if (out[i].at != last) { last = out[i].at; move = (out[i].push + (d.next() - .5f) * 8) * tick; } if (out[i].at > .5f) out[i].at = std::max(.5f, out[i].at + move); } // pushed or pulled as written, and never twice the same
    }

    // swing: every second eighth (or sixteenth, if the phrase has any) comes late; at 100 it is a triplet
    const int sw = s.swing >= 0 ? s.swing : info.swing;
    if (sw > 0) {
        bool six = false; for (int i = 0; i < n; ++i) six |= std::fmod(out[i].at, 6.f) > 2.5f && std::fmod(out[i].at, 6.f) < 3.5f;
        const float grid = six ? 3.f : 6.f, late = sw / 100.f * grid / 3;
        auto shift = [&](float t) { const float q = t / grid, r = std::round(q); return std::fabs(q - r) < .02f && ((long)r & 1) ? t + late : t; };
        for (int i = 0; i < n; ++i) { const float a = shift(out[i].at), e = shift(out[i].at + out[i].len); out[i].at = a; out[i].len = std::max(.5f, e - a); }
    }
    if (s.loose) { ChopDice d{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)pass, 99)}; for (int i = 0; i < n; ++i) { const float j = (d.next() - .5f) * .5f, v = (d.next() - .5f) * .16f; if (out[i].at > .5f) out[i].at += j; out[i].vel = std::clamp(out[i].vel + v, 1 / 16.f, 1.f); } }
    const float beat = (s.speed == 0 ? 2.f : s.speed == 2 ? .5f : 1.f) / kChopTicks; // ticks to beats
    for (int i = 0; i < n; ++i) { out[i].at = std::max(0.f, out[i].at) * beat; out[i].len *= beat; }
    std::sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
    return n;
}
inline double chopPassBeats(const ChopSettings& s) { const int i = std::clamp((int)s.chop, 0, kNumChops - 1); return kChops[i].bars * 4.0 * (s.speed == 0 ? 2 : s.speed == 2 ? .5 : 1); }

} // namespace engine
