// Axechops phrases as notes and as Standard MIDI Files (since 1.9): for Save as MIDI, FL Studio's piano roll and the
// MIDI files that come in the zip.
#pragma once
#include <string>
#include <vector>
#include "Chops.h"

namespace engine {

struct ChopEvent { double at, len; int note; float vel; }; // beats, MIDI note, 0..1

// `passes` passes of the chosen phrase from the start of the song, as Axechops would play them from a key of pitch class
// rootPc (with a held chord of the other kind if chordMinor is 0 or 1). Flair, swing, speed and octave included. A guitar's
// phrase is the part it plays (1.14): a muted hit has no pitch and stays out, and one key holds one note at a time. With `neck`
// the notes lie where that guitar or bass has them (1.16).
inline std::vector<ChopEvent> chopNotes(const ChopSettings& s, int rootPc, int chordMinor = -1, int passes = 1, bool guitar = false, int tuning = 0, const ChopNeck* neck = nullptr, float vary = .5f) {
    std::vector<ChopEvent> out; ChopNote buf[kChopMost]; bool feet = false; const int index = std::clamp((int)s.chop, 0, kNumChops - 1); const ChopInfo& info = kChops[index];
    const bool perf = guitar && info.play && !chopByPiano(index); const int pc = s.key >= 0 ? s.key : rootPc;
    const double len = chopPassBeats(s, perf), end = len * passes; const int scale = chopScaleFor(s, info.scale, chordMinor), root = chopRootNote(info.role, pc) + 12 * s.octave;
    for (int p = 0; p < passes; ++p) {
        const int n = buildChopPass(s, p, buf, kChopMost, guitar, pc, .35f, true, tuning, neck, chordMinor, 1, vary); // a bass phrase with its player's hands too, and any phrase on a piano (1.16)
        if (!chopByPiano(index)) for (int f = 0; f < n; ++f) if (buf[f].str == kChopFoot) { feet = true; for (int i = 0; i < n; ++i) if (const float stop = buf[f].at + buf[f].len, e = buf[i].at + buf[i].len; buf[i].str != kChopFoot && e > buf[f].at && e < stop) buf[i].len = stop - buf[i].at; } // the pedal holds what a pianist's fingers let go; a piano part is written that long
        for (int i = 0; i < n; ++i) {
            if (buf[i].str == kChopFoot || (guitar && chopKind(buf[i]) == kPlayChk && !chopScrapes(buf[i]))) continue; // a pianist's notes are as long as the pedal holds them
            const double at = p * len + buf[i].at; const int note = buf[i].key >= 0 ? buf[i].key : perf ? chopPitch(buf[i], tuning) + 12 * s.octave : root + chopSemis(buf[i].deg, scale, buf[i].alt);
            if (at < end) out.push_back({at, std::max(1 / 96., std::min((double)buf[i].len, end - at)), std::clamp(note, 0, 127), buf[i].vel});
        }
    }
    if (guitar || feet) for (size_t i = 0; i < out.size(); ++i) for (size_t j = i + 1; j < out.size() && out[j].at < out[i].at + out[i].len; ++j) if (out[j].note == out[i].note) { // two strings on one pitch
        if (out[j].at - out[i].at < 1 / 24.) { out[i].len = std::max(out[i].len, out[j].at + out[j].len - out[i].at); out.erase(out.begin() + (long)j--); } else { out[i].len = out[j].at - out[i].at; break; } }
    return out;
}

// How long those passes are, in beats.
inline double chopBeats(const ChopSettings& s, bool guitar, int passes) { const int i = std::clamp((int)s.chop, 0, kNumChops - 1); return passes * chopPassBeats(s, guitar && kChops[i].play && !chopByPiano(i)); }

// A type 0 file at 96 ticks a beat on channel 1, with the tempo and the phrase's name. It is `beats` long, also when the phrase ends with a rest (1.17). In a MIDI file one key is one note: a note
// that is struck again ends there. Until 1.16 it went on under the new one, as it does in Axechops, and a program that took the first of the two ends for the new note's cut that one short.
inline std::vector<uint8_t> chopMidiFile(const std::vector<ChopEvent>& ev, double bpm, const std::string& name, double beats = 0) {
    struct E { long t; int order; uint8_t a, b, c; }; std::vector<E> es; const int q = 96; struct N { long on, off; int key, vel; }; std::vector<N> notes; int last[128]; std::fill(last, last + 128, -1);
    for (const auto& e : ev) { const long on = std::lround(e.at * q); notes.push_back({on, std::max(on + 1, std::lround((e.at + e.len) * q)), std::clamp(e.note, 0, 127), std::clamp((int)std::lround(e.vel * 127), 1, 127)}); }
    std::stable_sort(notes.begin(), notes.end(), [](const N& x, const N& y) { return x.on < y.on; });
    for (int i = 0; i < (int)notes.size(); ++i) { N& n = notes[i]; int& l = last[n.key];
        if (l >= 0 && notes[l].on == n.on) { notes[l].off = std::max(notes[l].off, n.off); notes[l].vel = std::max(notes[l].vel, n.vel); n.vel = 0; continue; } // twice at the same moment: one of them is enough
        if (l >= 0) notes[l].off = std::min(notes[l].off, n.on);
        l = i; }
    for (const N& n : notes) if (n.vel) { es.push_back({n.on, 1, 0x90, (uint8_t)n.key, (uint8_t)n.vel}); es.push_back({n.off, 0, 0x80, (uint8_t)n.key, 0}); }
    std::stable_sort(es.begin(), es.end(), [](const E& x, const E& y) { return x.t != y.t ? x.t < y.t : x.order < y.order; }); // a note ends before the same note starts again
    std::vector<uint8_t> trk; auto var = [&](unsigned long v) { uint8_t b[5]; int n = 0; do { b[n++] = (uint8_t)(v & 127); v >>= 7; } while (v); while (n--) trk.push_back((uint8_t)(b[n] | (n ? 128 : 0))); };
    const std::string nm = name.substr(0, 120); var(0); trk.insert(trk.end(), {0xFF, 0x03, (uint8_t)nm.size()}); trk.insert(trk.end(), nm.begin(), nm.end());
    const unsigned long us = (unsigned long)std::lround(60000000.0 / std::clamp(bpm, 20.0, 999.0)); var(0); trk.insert(trk.end(), {0xFF, 0x51, 0x03, (uint8_t)(us >> 16), (uint8_t)(us >> 8), (uint8_t)us});
    var(0); trk.insert(trk.end(), {0xFF, 0x58, 0x04, 4, 2, 24, 8});
    long now = 0; for (const E& e : es) { var((unsigned long)(e.t - now)); now = e.t; trk.insert(trk.end(), {e.a, e.b, e.c}); }
    var((unsigned long)std::max(0L, std::lround(beats * q) - now)); trk.insert(trk.end(), {0xFF, 0x2F, 0x00});
    std::vector<uint8_t> f{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 0, 0, 1, 0, (uint8_t)q, 'M', 'T', 'r', 'k'}; const uint32_t n = (uint32_t)trk.size();
    f.insert(f.end(), {(uint8_t)(n >> 24), (uint8_t)(n >> 16), (uint8_t)(n >> 8), (uint8_t)n}); f.insert(f.end(), trk.begin(), trk.end());
    return f;
}

} // namespace engine
