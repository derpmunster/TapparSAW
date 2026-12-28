// A sequence or an arpeggio as notes (since 1.22), for FL Studio's piano roll and MIDI files. A copy of the sound without its
// weight plays the pattern under the given keys, and every note it plays is written down: rests, accents, ties, swing, rolls,
// fills and the order of the keys are what the synth does, not a second reading of the settings.
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "ChopMidi.h"
#include "Instrument.h"

namespace engine {

struct PatternNotes { std::vector<ChopEvent> notes; double beats = 0; bool chords = false; }; // chords: the oscillators' chords in the key are written out as notes, so Stack has to go off

// The velocity that plays a note `gain` times as loud as velocity .8, on FL Studio's curve.
inline float patternVelocity(float gain) { return std::clamp((float)(std::log(1 + gain * (std::pow(11.0, .8) - 1)) / std::log(11.0)), .05f, 1.f); }

// `keys` held from the start of a song at `bpm`. It is as long as the pattern takes to come round, up to eight bars; one that never does so gets four.
inline PatternNotes patternNotes(const std::vector<uint8_t>& state, const std::vector<int>& keys, double bpm) {
    PatternNotes out; auto own = std::make_unique<Instrument>(); Instrument& ins = *own; Synth& s = ins.synth; if (keys.empty() || !ins.load(state.data(), state.size())) return out;
    { ChopSettings off; off.on = 0; s.setChops(off); }
    constexpr double kRate = 48000; constexpr int kBeats = 64, kHop = 48; s.setSampleRate(kRate); s.setMulticore(false); s.setTempo(bpm);
    const int mode = (int)toReal(VMode, s.get(VMode)); int inKeyStack = 0; for (int p : {O1Stack, O2Stack, O3Stack}) if (const int c = (int)toReal(p, s.get(p)); c >= kKeyStacks && toReal(p == O1Stack ? O1Level : p == O2Stack ? O2Level : O3Level, s.get(p == O1Stack ? O1Level : p == O2Stack ? O2Level : O3Level)) > 0) inKeyStack = c;
    out.chords = inKeyStack && !mode;
    for (int p : {MAmount, RvMix, DlMix, ChMix, PhMix, DistMix, CMix, LowEnd, Glide, InsModel, O2Level, O3Level, NoiseLevel, O1Voices, O1Stack, O1Sep}) s.set(p, toNorm(p, p == O1Voices ? 1.f : 0.f));
    s.set(O1Level, 1); s.set(ASus, 1); s.set(SeqOn, 1);
    float l[kHop], r[kHop]; s.render(l, r, kHop);
    for (int k : keys) { VoiceInput in; in.pitchCents = 100.f * k; in.velocity = .8f; in.gainL = in.gainR = .5f; s.noteOn(in); }
    struct Open { bool on = false; uint32_t age = 0, plays = 0; size_t at = 0; } open[Synth::kVoices]; struct Raw { double at, end; float cents, gain; bool tied; }; std::vector<Raw> raw;
    const double hop = kHop * bpm / 60 / kRate; auto tick = [](double b) { return std::round(b * 96) / 96; };
    for (double at = 0; at < kBeats - hop; at += hop) {
        s.render(l, r, kHop);
        for (int i = 0; i < Synth::kVoices; ++i) {
            Synth::PatternNote n; const bool on = s.patternNote(i, n); Open& o = open[i];
            if (o.on && (!on || n.age != o.age || n.plays != o.plays)) { raw[o.at].end = tick(at + hop / 2); o.on = false; }
            if (on && !o.on && (n.age != o.age || n.plays != o.plays)) { o = {true, n.age, n.plays, raw.size()}; raw.push_back({tick(at + hop / 2), (double)kBeats, n.cents, n.gain, n.tied}); }
            if (o.on) { raw[o.at].cents = n.cents; raw[o.at].gain = n.gain; }
        }
    }
    std::vector<Raw> line; constexpr double kTick = 1 / 96.; // a step tied to the one before at the same pitch is one longer note
    for (const Raw& n : raw) {
        Raw* before = nullptr; if (n.tied) for (Raw& b : line) if (std::fabs(b.end - n.at) < kTick / 2 && std::lround(b.cents / 100) == std::lround(n.cents / 100)) before = &b;
        if (before) before->end = n.end; else line.push_back(n);
    }
    // how long until it comes round
    auto round = [&](double beats) { size_t found = 0, asked = 0; for (const Raw& a : line) if (a.at < kBeats - beats - kTick) { ++asked; for (const Raw& b : line) if (std::fabs(b.at - a.at - beats) < 1.5 * kTick && std::fabs(b.cents - a.cents) < 50 && std::fabs(b.gain - a.gain) < .02f && (b.end > kBeats - kTick || std::fabs(b.end - b.at - a.end + a.at) < 2.5 * kTick)) { ++found; break; } }
        size_t late = 0; for (const Raw& b : line) late += b.at > beats - kTick; return asked && found == asked && late == asked; };
    out.beats = 16; for (double b : {4., 8., 16., 32.}) if (round(b)) { out.beats = b; break; }
    for (size_t i = 0; i < line.size(); ++i) {
        const Raw& n = line[i]; if (n.at > out.beats - kTick / 2) continue;
        double end = std::max(n.end, n.at + kTick); if (mode) for (const Raw& b : line) if (b.tied && &b != &n && std::fabs(b.at - n.end) < kTick / 2) end += 2 * kTick; // in Mono and Legato notes that overlap are tied
        const int note = (int)std::lround(n.cents / 100); end = std::min(end, out.beats);
        if (!out.chords) { out.notes.push_back({n.at, end - n.at, std::clamp(note, 0, 127), patternVelocity(n.gain)}); continue; }
        const int root = note - keys[0]; const KeyChord& c = kKeyChords[(inKeyStack - kKeyStacks) & 1][((root % 12) + 12) % 12];
        for (int up : {0, c.third, c.fifth, c.seventh}) out.notes.push_back({n.at, end - n.at, std::clamp(note + up, 0, 127), patternVelocity(.6f * n.gain)});
    }
    std::stable_sort(out.notes.begin(), out.notes.end(), [](const ChopEvent& a, const ChopEvent& b) { return a.at != b.at ? a.at < b.at : a.note < b.note; });
    if (out.chords) out.notes.erase(std::unique(out.notes.begin(), out.notes.end(), [](const ChopEvent& a, const ChopEvent& b) { return a.at == b.at && a.note == b.note; }), out.notes.end()); // two keys' chords share notes
    return out;
}

} // namespace engine
