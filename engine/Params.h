// Every sound parameter, in one table. All values are stored 0..1 and mapped here.
// Saved projects refer to parameters by position: only ever ADD to the end.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "Unison.h"

namespace engine {

constexpr int kDrawn1 = 3, kDrawn2 = 4; // choice index of the user-drawn wave

enum Param {
    O1Wave, O1Oct, O1Detune, O1Mix, O1Width, O1Level,
    O2Wave, O2Oct, O2Semi, O2Fine, O2PW, O2Level,
    SubLevel, NoiseLevel, Drift, Glide,
    FType, Cutoff, Reso, FDrive, FEnv, FKey, HiPass,
    FAtt, FDec, FSus, FRel, AAtt, ADec, ASus, ARel,
    LWave, LRate, LPitch, LFilter, LPwm,
    DistType, DistDrive, DistMix,
    PhRate, PhDepth, PhFeed, PhMix,
    ChRate, ChDepth, ChMix,
    DlTime, DlFeed, DlTone, DlMix,
    RvSize, RvDecay, RvDamp, RvMix,
    SeqOn, SeqRate, SeqSteps, SeqGate, SeqSwing,
    PEnv,
    MMode, MAmount, MSpeed, MShift, MSmooth,
    Volume,
    VMode, VelFilter, LSync, BassMono, BendRange, // 1.0
    O1Voices, O1Shape, O1Stack, O2Voices, O2Detune, O2Mix, O2Width, O2Shape, O2Stack, UPhase, UDrift, UFollow, // 1.2
    CPush, CMix, CLow, CHigh, CKnee, COut, C1Thr, C1Ratio, C1Att, C1Rel, C1Up, C1Gain, C2Thr, C2Ratio, C2Att, C2Rel, C2Up, C2Gain, C3Thr, C3Ratio, C3Att, C3Rel, C3Up, C3Gain,
    O3Wave, O3Oct, O3Semi, O3Fine, O3PW, O3Level, O3Voices, O3Detune, O3Mix, O3Width, O3Shape, O3Stack, O1Sep, O2Sep, O3Sep, O1Pan, O2Pan, O3Pan, // 1.3
    SeqKeys, SeqFit, DistTone, ChType, DlFree, DlRoute, DlFilter, DlCut, DlRes, RvLow, RvLowHz, // 1.4
    NumParams
};

enum class Kind { Percent, Bipolar, Log, Square, Linear, Choice, Time }; // Time: from exactly 0, then even steps in ratio like Log, 250 ms half-way

struct ParamInfo {
    const char* id;     // long name, shown by hosts
    const char* label;  // short name, shown under the knob
    Kind kind;
    float lo, hi, def;  // in real units
    const char* unit;
    const char* const* choices; // Choice only; hi = count - 1
};

inline const char* const kOsc1Waves[] = {"Super Saw", "Super Square", "Super Triangle", "Drawn"};
inline const char* const kOsc2Waves[] = {"Saw", "Pulse", "Triangle", "Sine", "Drawn"};
inline const char* const kOctaves[] = {"-2", "-1", "0", "+1", "+2"};
inline const char* const kFilters[] = {"Poly 24 LP", "Poly 12 LP", "Poly BP", "Poly 24 HP", "Ladder 24 LP", "Ladder 12 LP",
                                       "Grit LP", "Grit HP", "State LP", "State BP", "State Notch"};
inline const char* const kLfoWaves[] = {"Sine", "Triangle", "Saw", "Square", "Random"};
inline const char* const kDist[] = {"Warm", "Hard", "Fold", "Tube", "Tape", "Diode", "Overdrive", "Fuzz", "Octave", "Zigzag", "Bitcrush", "Lo-fi"};
inline const char* const kChorus[] = {"Wide", "June I", "June II", "June I+II", "Jove 4", "Solana", "Polyhex", "C-sharp 80", "Space D"}; // after classic synths, loosely
inline const char* const kTimes[] = {"1/16", "1/8 T", "1/8", "1/8 D", "1/4 T", "1/4", "1/4 D", "1/2", "Free"};
constexpr int kFreeTime = 8; // the delay runs on its own time in ms, not on the tempo
inline const char* const kRoutes[] = {"Ping-pong", "Stereo", "Mono"};
inline const char* const kEchoFilters[] = {"Soft", "Low-pass 12", "Low-pass 24", "High-pass 12", "High-pass 24", "Band-pass", "Notch"}; // Soft is the Tone knob, the others use Cutoff and Reso

inline const char* const kOffOn[] = {"Off", "On"};
inline const char* const kMorph[] = {"Off", "Stab", "Loop"};
inline const char* const kModes[] = {"Poly", "Mono", "Legato"};
inline const char* const kSync[] = {"Free", "4 bars", "2 bars", "1 bar", "1/2", "1/4 D", "1/4", "1/4 T", "1/8", "1/8 T", "1/16"};
inline const double kSyncBeats[] = {0, 16, 8, 4, 2, 1.5, 1, 2 / 3., .5, 1 / 3., .25};
inline const char* const kKeyOrders[] = {"Up", "Down", "Up + down", "As played", "Random", "Last key"};
constexpr int kLastKey = 5; // only the newest key counts
inline const char* const kRates[] = {"1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"};

inline const ParamInfo kParams[NumParams] = {
    {"Osc 1 Wave", "Wave", Kind::Choice, 0, 3, 0, "", kOsc1Waves},
    {"Osc 1 Octave", "Octave", Kind::Choice, 0, 4, 2, "", kOctaves},
    {"Osc 1 Detune", "Detune", Kind::Percent, 0, 1, .35f, "%", nullptr},
    {"Osc 1 Mix", "Mix", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 1 Width", "Width", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 1 Level", "Level", Kind::Percent, 0, 1, .8f, "%", nullptr},
    {"Osc 2 Wave", "Wave", Kind::Choice, 0, 4, 1, "", kOsc2Waves},
    {"Osc 2 Octave", "Octave", Kind::Choice, 0, 4, 2, "", kOctaves},
    {"Osc 2 Semitones", "Semi", Kind::Linear, -12, 12, 0, "st", nullptr},
    {"Osc 2 Fine", "Fine", Kind::Linear, -50, 50, 0, "ct", nullptr},
    {"Osc 2 Pulse Width", "Pulse W", Kind::Linear, 5, 95, 50, "%", nullptr},
    {"Osc 2 Level", "Level", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Sub Level", "Sub", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Noise Level", "Noise", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Drift", "Drift", Kind::Percent, 0, 1, .2f, "%", nullptr},
    {"Glide", "Glide", Kind::Square, 0, 2000, 0, "ms", nullptr},
    {"Filter Type", "Type", Kind::Choice, 0, 10, 0, "", kFilters},
    {"Filter Cutoff", "Cutoff", Kind::Log, 20, 20000, 6000, "Hz", nullptr},
    {"Filter Resonance", "Reso", Kind::Percent, 0, 1, .15f, "%", nullptr},
    {"Filter Drive", "Drive", Kind::Percent, 0, 1, .15f, "%", nullptr},
    {"Filter Envelope", "Env", Kind::Bipolar, -1, 1, .2f, "%", nullptr},
    {"Filter Key Track", "Key", Kind::Percent, 0, 1, .3f, "%", nullptr},
    {"High Pass", "Hi-pass", Kind::Log, 10, 2000, 10, "Hz", nullptr},
    {"Filter Attack", "A", Kind::Time, 0, 60000, 1, "ms", nullptr},
    {"Filter Decay", "D", Kind::Time, 0, 60000, 500, "ms", nullptr},
    {"Filter Sustain", "S", Kind::Percent, 0, 1, .3f, "%", nullptr},
    {"Filter Release", "R", Kind::Time, 0, 60000, 300, "ms", nullptr},
    {"Amp Attack", "A", Kind::Time, 0, 60000, 2, "ms", nullptr},
    {"Amp Decay", "D", Kind::Time, 0, 60000, 600, "ms", nullptr},
    {"Amp Sustain", "S", Kind::Percent, 0, 1, .85f, "%", nullptr},
    {"Amp Release", "R", Kind::Time, 0, 60000, 250, "ms", nullptr},
    {"LFO Wave", "Wave", Kind::Choice, 0, 4, 0, "", kLfoWaves},
    {"LFO Rate", "Rate", Kind::Log, .05f, 20, 5, "Hz", nullptr},
    {"LFO to Pitch", "Pitch", Kind::Square, 0, 1200, 0, "ct", nullptr},
    {"LFO to Filter", "Filter", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"LFO to Pulse Width", "PWM", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Distortion Type", "Type", Kind::Choice, 0, 11, 0, "", kDist},
    {"Distortion Drive", "Drive", Kind::Percent, 0, 1, .4f, "%", nullptr},
    {"Distortion Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Phaser Rate", "Rate", Kind::Log, .02f, 8, .3f, "Hz", nullptr},
    {"Phaser Depth", "Depth", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Phaser Feedback", "Feedbk", Kind::Percent, 0, 1, .4f, "%", nullptr},
    {"Phaser Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Chorus Rate", "Rate", Kind::Log, .05f, 8, .5f, "Hz", nullptr},
    {"Chorus Depth", "Depth", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Chorus Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Delay Time", "Time", Kind::Choice, 0, 8, 3, "", kTimes},
    {"Delay Feedback", "Feedbk", Kind::Percent, 0, 1, .4f, "%", nullptr},
    {"Delay Tone", "Tone", Kind::Percent, 0, 1, .6f, "%", nullptr},
    {"Delay Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Reverb Size", "Size", Kind::Percent, 0, 1, .6f, "%", nullptr},
    {"Reverb Decay", "Decay", Kind::Log, .2f, 20, 2.5f, "s", nullptr},
    {"Reverb Damping", "Damp", Kind::Percent, 0, 1, .4f, "%", nullptr},
    {"Reverb Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Sequencer", "Seq", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Sequencer Rate", "Rate", Kind::Choice, 0, 5, 3, "", kRates},
    {"Sequencer Length", "Length", Kind::Linear, 1, 16, 16, "", nullptr},
    {"Sequencer Gate", "Gate", Kind::Linear, 5, 100, 60, "%", nullptr},
    {"Sequencer Swing", "Swing", Kind::Linear, 0, 60, 0, "%", nullptr},
    {"Envelope to Pitch", "To pitch", Kind::Linear, -24, 24, 0, "st", nullptr},
    {"Morph Mode", "Mode", Kind::Choice, 0, 2, 0, "", kMorph},
    {"Morph Amount", "Amount", Kind::Percent, 0, 1, .6f, "%", nullptr},
    {"Morph Speed", "Speed", Kind::Log, .1f, 4, 1, "x", nullptr},
    {"Morph Tone Shift", "Tone", Kind::Linear, -12, 12, 0, "st", nullptr},
    {"Morph Smooth", "Smooth", Kind::Log, 1, 400, 12, "ms", nullptr},
    {"Master Volume", "Volume", Kind::Linear, -36, 12, 0, "dB", nullptr},
    {"Voice Mode", "Mode", Kind::Choice, 0, 2, 0, "", kModes},
    {"Velocity to Filter", "Velocity", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"LFO Sync", "Sync", Kind::Choice, 0, 10, 0, "", kSync},
    {"Mono Lows", "Mono low", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Pitch Bend Range", "Bend", Kind::Linear, 1, 24, 2, "st", nullptr},
    {"Osc 1 Voices", "Voices", Kind::Linear, 1, 16, 7, "", nullptr},
    {"Osc 1 Spread", "Spread", Kind::Choice, 0, 3, 0, "", kSpreads},
    {"Osc 1 Stack", "Stack", Kind::Choice, 0, 8, 0, "", kStacks},
    {"Osc 2 Voices", "Voices", Kind::Linear, 1, 16, 1, "", nullptr},
    {"Osc 2 Detune", "Detune", Kind::Percent, 0, 1, .35f, "%", nullptr},
    {"Osc 2 Mix", "Mix", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 2 Width", "Width", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 2 Spread", "Spread", Kind::Choice, 0, 3, 0, "", kSpreads},
    {"Osc 2 Stack", "Stack", Kind::Choice, 0, 8, 0, "", kStacks},
    {"Unison Phase Lock", "Phase lock", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Unison Drift", "Voice drift", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Unison Bass Focus", "Bass focus", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp Push", "Push", Kind::Linear, -12, 24, 0, "dB", nullptr},
    {"Comp Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp Low Crossover", "Low split", Kind::Log, 40, 800, 120, "Hz", nullptr},
    {"Comp High Crossover", "High split", Kind::Log, 800, 12000, 2500, "Hz", nullptr},
    {"Comp Knee", "Knee", Kind::Linear, 0, 24, 6, "dB", nullptr},
    {"Comp Output", "Output", Kind::Linear, -24, 24, 0, "dB", nullptr},
    {"Comp Low Threshold", "Thresh", Kind::Linear, -60, 0, -18, "dB", nullptr},
    {"Comp Low Ratio", "Ratio", Kind::Log, 1, 20, 4, ":1", nullptr},
    {"Comp Low Attack", "Attack", Kind::Log, .3f, 200, 20, "ms", nullptr},
    {"Comp Low Release", "Release", Kind::Log, 10, 2000, 200, "ms", nullptr},
    {"Comp Low Upward", "Upward", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp Low Gain", "Gain", Kind::Linear, -24, 24, 0, "dB", nullptr},
    {"Comp Mid Threshold", "Thresh", Kind::Linear, -60, 0, -18, "dB", nullptr},
    {"Comp Mid Ratio", "Ratio", Kind::Log, 1, 20, 4, ":1", nullptr},
    {"Comp Mid Attack", "Attack", Kind::Log, .3f, 200, 10, "ms", nullptr},
    {"Comp Mid Release", "Release", Kind::Log, 10, 2000, 120, "ms", nullptr},
    {"Comp Mid Upward", "Upward", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp Mid Gain", "Gain", Kind::Linear, -24, 24, 0, "dB", nullptr},
    {"Comp High Threshold", "Thresh", Kind::Linear, -60, 0, -18, "dB", nullptr},
    {"Comp High Ratio", "Ratio", Kind::Log, 1, 20, 4, ":1", nullptr},
    {"Comp High Attack", "Attack", Kind::Log, .3f, 200, 3, "ms", nullptr},
    {"Comp High Release", "Release", Kind::Log, 10, 2000, 80, "ms", nullptr},
    {"Comp High Upward", "Upward", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp High Gain", "Gain", Kind::Linear, -24, 24, 0, "dB", nullptr},
    {"Osc 3 Wave", "Wave", Kind::Choice, 0, 4, 0, "", kOsc2Waves},
    {"Osc 3 Octave", "Octave", Kind::Choice, 0, 4, 2, "", kOctaves},
    {"Osc 3 Semitones", "Semi", Kind::Linear, -12, 12, 0, "st", nullptr},
    {"Osc 3 Fine", "Fine", Kind::Linear, -50, 50, 0, "ct", nullptr},
    {"Osc 3 Pulse Width", "Pulse W", Kind::Linear, 5, 95, 50, "%", nullptr},
    {"Osc 3 Level", "Level", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 3 Voices", "Voices", Kind::Linear, 1, 16, 1, "", nullptr},
    {"Osc 3 Detune", "Detune", Kind::Percent, 0, 1, .35f, "%", nullptr},
    {"Osc 3 Mix", "Mix", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 3 Width", "Width", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 3 Spread", "Spread", Kind::Choice, 0, 3, 0, "", kSpreads},
    {"Osc 3 Stack", "Stack", Kind::Choice, 0, 8, 0, "", kStacks},
    {"Osc 1 Separation", "Separate", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 2 Separation", "Separate", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 3 Separation", "Separate", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 1 Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 2 Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 3 Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Sequencer Keys", "Keys", Kind::Choice, 0, 5, 0, "", kKeyOrders},
    {"Sequencer Fit Chord", "Fit chord", Kind::Choice, 0, 1, 1, "", kOffOn},
    {"Distortion Tone", "Tone", Kind::Percent, 0, 1, 1, "%", nullptr},
    {"Chorus Type", "Type", Kind::Choice, 0, 8, 0, "", kChorus},
    {"Delay Free Time", "Time", Kind::Log, 1, 4000, 375, "ms", nullptr},
    {"Delay Routing", "Routing", Kind::Choice, 0, 2, 0, "", kRoutes},
    {"Delay Filter", "Filter", Kind::Choice, 0, 6, 0, "", kEchoFilters},
    {"Delay Filter Cutoff", "Cutoff", Kind::Log, 20, 20000, 2000, "Hz", nullptr},
    {"Delay Filter Resonance", "Reso", Kind::Percent, 0, 1, .2f, "%", nullptr},
    {"Reverb Low Shelf", "Low shelf", Kind::Linear, -24, 12, 0, "dB", nullptr},
    {"Reverb Low Shelf Frequency", "Shelf Hz", Kind::Log, 40, 1200, 250, "Hz", nullptr},
};

// Which parameters belong to each oscillator. Oscillator 1 has no semitone, fine or pulse width.
struct OscParams { int wave, oct, semi, fine, pw, level, voices, detune, mix, width, shape, stack, sep, pan; };
inline constexpr int kOscs = 3;
inline constexpr OscParams kOsc[kOscs] = {{O1Wave, O1Oct, -1, -1, -1, O1Level, O1Voices, O1Detune, O1Mix, O1Width, O1Shape, O1Stack, O1Sep, O1Pan},
                                          {O2Wave, O2Oct, O2Semi, O2Fine, O2PW, O2Level, O2Voices, O2Detune, O2Mix, O2Width, O2Shape, O2Stack, O2Sep, O2Pan},
                                          {O3Wave, O3Oct, O3Semi, O3Fine, O3PW, O3Level, O3Voices, O3Detune, O3Mix, O3Width, O3Shape, O3Stack, O3Sep, O3Pan}};
inline bool isCount(int p) { return p == SeqSteps || p == O1Voices || p == O2Voices || p == O3Voices; } // whole numbers: they switch, never glide
inline constexpr float kTimeA = 1.0504f, kTimeB = 10.9529f; // kTimeA * (e^kTimeB - 1) = 60 s, and 250 ms at the half
inline float toReal(int p, float n) {
    const ParamInfo& i = kParams[p];
    n = std::clamp(n, 0.f, 1.f);
    switch (i.kind) {
        case Kind::Log: return i.lo * std::pow(i.hi / i.lo, n);
        case Kind::Square: return i.lo + (i.hi - i.lo) * n * n;
        case Kind::Time: return n >= 1 ? i.hi : kTimeA * std::expm1(kTimeB * n);
        case Kind::Choice: return std::round(n * i.hi);
        default: return i.lo + (i.hi - i.lo) * n;
    }
}
inline float toNorm(int p, float r) {
    const ParamInfo& i = kParams[p];
    r = std::clamp(r, i.lo, i.hi);
    switch (i.kind) {
        case Kind::Log: return std::log(r / i.lo) / std::log(i.hi / i.lo);
        case Kind::Square: return std::sqrt((r - i.lo) / (i.hi - i.lo));
        case Kind::Time: return std::min(1.f, std::log1p(r / kTimeA) / kTimeB);
        case Kind::Choice: return std::round(r) / i.hi;
        default: return (r - i.lo) / (i.hi - i.lo);
    }
}
// Turns a value saved by 1.3 or older into today's. Envelope times ran from 1 or 2 ms to 10 s, there were three distortions and no free delay time.
inline float from13(int p, float n) {
    if (p == DistType || p == DlTime) return toNorm(p, std::round(std::clamp(n, 0.f, 1.f) * (p == DistType ? 2 : 7)));
    if (p < FAtt || p > ARel || kParams[p].kind != Kind::Time) return n;
    const float lo = p == FAtt || p == AAtt ? 1.f : 2.f; return toNorm(p, lo * std::pow(10000 / lo, std::clamp(n, 0.f, 1.f)));
}
inline float defaultNorm(int p) { return toNorm(p, kParams[p].def); }

inline void formatValue(int p, float n, char* out, size_t size) {
    const ParamInfo& i = kParams[p];
    float v = toReal(p, n);
    if (i.kind == Kind::Choice) { std::snprintf(out, size, "%s", i.choices[(int)v]); return; }
    if (i.kind == Kind::Percent || i.kind == Kind::Bipolar) { std::snprintf(out, size, i.kind == Kind::Bipolar ? "%+.0f %%" : "%.0f %%", v * 100); return; }
    if (p == BendRange) { std::snprintf(out, size, "%.0f st", v); return; }
    if (p == SeqSteps) { std::snprintf(out, size, v < 1.5f ? "%.0f step" : "%.0f steps", v); return; }
    if (isCount(p)) { std::snprintf(out, size, v < 1.5f ? "%.0f voice" : "%.0f voices", v); return; }
    if (p == O2Semi || p == O3Semi) { std::snprintf(out, size, "%+.0f st", v); return; }
    const char* unit = i.unit;
    if (unit[0] == ':') { std::snprintf(out, size, "%.1f:1", v); return; }
    if (v >= 1000 && unit[0] == 'H') { v /= 1000; unit = "kHz"; }
    if (v >= 1000 && unit[0] == 'm') { v /= 1000; unit = "s"; }
    const float a = std::fabs(v);
    if (i.kind == Kind::Time && a < .005f) { std::snprintf(out, size, "0 ms"); return; }
    std::snprintf(out, size, a < 10 ? "%.2f %s" : a < 100 ? "%.1f %s" : "%.0f %s", v, unit);
}

// Reads "1.2 kHz", "450", "-3 dB", "Saw". Returns false when it makes no sense.
inline bool parseValue(int p, const char* s, float& norm) {
    const ParamInfo& i = kParams[p];
    auto same = [](const char* a, const char* b) { for (; *a && *b; ++a, ++b) if ((*a | 32) != (*b | 32)) return false; return !*a && !*b; };
    while (*s == ' ') ++s;
    if (i.kind == Kind::Choice) { for (int k = 0; k <= (int)i.hi; ++k) if (same(s, i.choices[k])) { norm = toNorm(p, (float)k); return true; } return false; }
    char t[32]; int n = 0; for (; s[n] && n < 31; ++n) t[n] = s[n] == ',' ? '.' : s[n];
    t[n] = 0; char* end; float x = std::strtof(t, &end);
    if (end == t || !std::isfinite(x)) return false;
    while (*end == ' ') ++end;
    if (i.kind == Kind::Percent || i.kind == Kind::Bipolar) x /= 100;
    if ((*end | 32) == 'k' || (i.unit[0] == 'm' && (*end | 32) == 's')) x *= 1000;
    norm = toNorm(p, x); return true;
}

} // namespace engine
