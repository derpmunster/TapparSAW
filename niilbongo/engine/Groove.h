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
// 1.0.4: speed 0 half, 1 as written, 2 double; swing kAsWritten or sixteenths (0 straight .. 1/3 triplets); feel kAsWritten or 0 (tight) .. 1.6 (loose)
constexpr float kAsWritten = 99;
inline void readGroove(int number, Pattern& p, int speed = 1, float swingAs = kAsWritten, float feelAs = kAsWritten) {
    p = Pattern(); const int at = grooveIndex(number); if (at < 0) return;
    FactoryGroove g = kFactoryGrooves[at]; if (swingAs != kAsWritten) g.swing = std::clamp(swingAs, 0.f, .45f); if (feelAs != kAsWritten) g.feel = std::clamp(feelAs, 0.f, 1.6f);
    p.number = g.number; p.kit = g.kit; p.steps = g.steps; p.bpm = g.bpm; p.swing = g.swing; p.feel = g.feel; std::snprintf(p.name, sizeof p.name, "%s", g.name);
    for (const char* s = g.hits; *s;) {
        char* e; const int pad = (int)std::strtol(s, &e, 10); if (*e != ':') break; s = e + 1;
        for (int i = 0; *s && *s != ';'; ++s, ++i) {
            const float v = *s == 'X' ? 1.f : *s == 'x' ? .8f : *s == 'o' ? .6f : *s == '.' ? .35f : 0.f;
            if (v > 0 && p.count < kMaxHits && i < p.steps) p.hit[p.count++] = {i + (i & 1 ? g.swing : 0.f), (uint8_t)pad, (uint8_t)i, v};
        }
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
            h.len = 2 * (1 + g.feel * .35f * r());
        }
    }
    std::sort(p.hit, p.hit + p.count, [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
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
