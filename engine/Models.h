// Real instruments (1.11). The Instrument choice puts a model of a played instrument in place of Osc 1. Three engines make them all:
// - Modes: partials that ring and die away after a strike, each with its own pitch, level and decay. The pianos, the tine and reed
//   electric pianos (through their pickups), and the plucked strings (the Karplus-Strong string written out as its partials, so each
//   partial's level and decay can follow measurements).
// - Harmonics: the harmonics of one pitch, rebalanced every control step by how hard the note plays now. Brass, bowed strings, woodwinds.
// - FM: two pairs of sine operators. The FM piano.
// What they share, the expression: how hard a note plays sets its loudness and brightness together; brass, strings and woodwinds keep
// listening to the mod wheel, breath (CC 2) and expression (CC 11) while a note sounds; vibrato fades in after the attack; decay and
// release follow the key; each attack has its own noise; brass, strings and woodwinds can be played by a small section.
// Each model has six knobs named for what they do to the sound. Models know nothing of the plugin: the voice hands them a ModelIn.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "Body.h"
#include "Params.h"
#include "Simd.h"

namespace engine {

enum Family { FamOff, FamEPiano, FamPiano, FamPluck, FamBrass, FamBowed, FamWind };
enum ModelId { MOff, MTine, MReed, MFm, MGrand, MUpright, MFelt, MNylon, MSteel, MHarp, MPluckBass, MPizz, MTrumpet, MMuted, MTrombone, MHorn, MBrass, MViolin, MCello, MDouble, MStrings, MFlute, MClarinet, MOboe, MSax };
static_assert(MSax + 1 == kNumInstruments, "every instrument has a model");

// What a knob does, so the Shape knobs under the window can turn the right ones on any instrument.
enum KnobRole : uint8_t { RTone, RBody, RDecay, RNoise, RRelease, RVibrato, RAttack, RPlayers, RShimmer, RBell, RScoop, RTremolo, RResonance, RPosition, RGrowl };
struct ModelInfo { int family; const char* knob[6]; KnobRole role[6]; float def[6]; };
inline const ModelInfo kModels[kNumInstruments] = {
    {FamOff, {"", "", "", "", "", ""}, {RTone, RTone, RTone, RTone, RTone, RTone}, {.5f, .5f, .5f, .5f, .5f, .5f}},
    {FamEPiano, {"Bark", "Bell", "Decay", "Warmth", "Noise", "Release"}, {RTone, RBell, RDecay, RBody, RNoise, RRelease}, {.55f, .4f, .5f, .35f, .3f, .35f}},
    {FamEPiano, {"Growl", "Bell", "Decay", "Warmth", "Noise", "Release"}, {RTone, RBell, RDecay, RBody, RNoise, RRelease}, {.5f, .35f, .5f, .35f, .3f, .3f}},
    {FamEPiano, {"Bark", "Bell", "Decay", "Warmth", "Shimmer", "Release"}, {RTone, RBell, RDecay, RBody, RShimmer, RRelease}, {.45f, .5f, .5f, .3f, .4f, .35f}},
    {FamPiano, {"Hardness", "Body", "Decay", "Shimmer", "Noise", "Resonance"}, {RTone, RBody, RDecay, RShimmer, RNoise, RResonance}, {.5f, .5f, .5f, .4f, .35f, .4f}},
    {FamPiano, {"Hardness", "Body", "Decay", "Shimmer", "Noise", "Resonance"}, {RTone, RBody, RDecay, RShimmer, RNoise, RResonance}, {.5f, .5f, .5f, .5f, .4f, .4f}},
    {FamPiano, {"Hardness", "Body", "Decay", "Shimmer", "Noise", "Resonance"}, {RTone, RBody, RDecay, RShimmer, RNoise, RResonance}, {.2f, .55f, .45f, .4f, .6f, .45f}},
    {FamPluck, {"Pick", "Position", "Decay", "Body", "Noise", "Release"}, {RTone, RPosition, RDecay, RBody, RNoise, RRelease}, {.35f, .45f, .5f, .5f, .3f, .35f}},
    {FamPluck, {"Pick", "Position", "Decay", "Body", "Noise", "Release"}, {RTone, RPosition, RDecay, RBody, RNoise, RRelease}, {.5f, .45f, .5f, .5f, .3f, .35f}},
    {FamPluck, {"Pick", "Position", "Decay", "Body", "Noise", "Release"}, {RTone, RPosition, RDecay, RBody, RNoise, RRelease}, {.4f, .5f, .55f, .45f, .25f, .6f}},
    {FamPluck, {"Pick", "Position", "Decay", "Body", "Noise", "Release"}, {RTone, RPosition, RDecay, RBody, RNoise, RRelease}, {.35f, .4f, .5f, .55f, .3f, .3f}},
    {FamPluck, {"Pick", "Position", "Decay", "Body", "Noise", "Players"}, {RTone, RPosition, RDecay, RBody, RNoise, RPlayers}, {.4f, .45f, .45f, .55f, .3f, .6f}},
    {FamBrass, {"Blare", "Tongue", "Scoop", "Breath", "Vibrato", "Players"}, {RTone, RAttack, RScoop, RNoise, RVibrato, RPlayers}, {.5f, .5f, .3f, .3f, .3f, 0}},
    {FamBrass, {"Blare", "Tongue", "Scoop", "Breath", "Vibrato", "Players"}, {RTone, RAttack, RScoop, RNoise, RVibrato, RPlayers}, {.5f, .45f, .25f, .35f, .25f, 0}},
    {FamBrass, {"Blare", "Tongue", "Scoop", "Breath", "Vibrato", "Players"}, {RTone, RAttack, RScoop, RNoise, RVibrato, RPlayers}, {.5f, .45f, .3f, .3f, .2f, 0}},
    {FamBrass, {"Blare", "Tongue", "Scoop", "Breath", "Vibrato", "Players"}, {RTone, RAttack, RScoop, RNoise, RVibrato, RPlayers}, {.45f, .4f, .2f, .3f, .15f, 0}},
    {FamBrass, {"Blare", "Tongue", "Scoop", "Breath", "Vibrato", "Players"}, {RTone, RAttack, RScoop, RNoise, RVibrato, RPlayers}, {.55f, .55f, .25f, .3f, .2f, .7f}},
    {FamBowed, {"Bow", "Attack", "Noise", "Vibrato", "Tremolo", "Players"}, {RTone, RAttack, RNoise, RVibrato, RTremolo, RPlayers}, {.5f, .45f, .3f, .5f, 0, 0}},
    {FamBowed, {"Bow", "Attack", "Noise", "Vibrato", "Tremolo", "Players"}, {RTone, RAttack, RNoise, RVibrato, RTremolo, RPlayers}, {.5f, .45f, .3f, .45f, 0, 0}},
    {FamBowed, {"Bow", "Attack", "Noise", "Vibrato", "Tremolo", "Players"}, {RTone, RAttack, RNoise, RVibrato, RTremolo, RPlayers}, {.5f, .4f, .3f, .35f, 0, 0}},
    {FamBowed, {"Bow", "Attack", "Noise", "Vibrato", "Tremolo", "Players"}, {RTone, RAttack, RNoise, RVibrato, RTremolo, RPlayers}, {.5f, .35f, .25f, .4f, 0, .8f}},
    {FamWind, {"Tone", "Tongue", "Breath", "Vibrato", "Flutter", "Players"}, {RTone, RAttack, RNoise, RVibrato, RGrowl, RPlayers}, {.5f, .45f, .4f, .4f, 0, 0}},
    {FamWind, {"Tone", "Tongue", "Breath", "Vibrato", "Growl", "Players"}, {RTone, RAttack, RNoise, RVibrato, RGrowl, RPlayers}, {.5f, .45f, .3f, .1f, 0, 0}},
    {FamWind, {"Tone", "Tongue", "Breath", "Vibrato", "Growl", "Players"}, {RTone, RAttack, RNoise, RVibrato, RGrowl, RPlayers}, {.5f, .45f, .3f, .35f, 0, 0}},
    {FamWind, {"Tone", "Tongue", "Breath", "Vibrato", "Growl", "Players"}, {RTone, RAttack, RNoise, RVibrato, RGrowl, RPlayers}, {.5f, .5f, .35f, .4f, 0, 0}},
};
inline int familyOf(int model) { return kModels[std::clamp(model, 0, kNumInstruments - 1)].family; }
inline bool modelBuilt(int model) { const int f = familyOf(model); return f == FamEPiano || f == FamPluck; } // the families made so far: the window greys the rest
inline bool heldModel(int model) { const int f = familyOf(model); return f == FamBrass || f == FamBowed || f == FamWind; } // sounds as long as the key is down: the controllers move it
inline const char* const kFamilies[] = {"", "Electric piano", "Piano", "Plucked", "Brass", "Strings", "Woodwinds"};

// sin(2 pi t) for t in cycles, four at once. Odd polynomial on a quarter wave: error under 2e-6.
inline F4 sinCycles(F4 t) {
    alignas(16) float a[4]; t.store(a); for (float& x : a) x -= std::floor(x + .5f); // -0.5..0.5
    const F4 u = F4::load(a) * F4(2.f), au = abs4(u), q = withSign(min4(au, F4(1.f) - au), u), z = q * q; // sin(pi u) = sin(pi q)
    return q * (F4(3.14159265f) + z * (F4(-5.16771278f) + z * (F4(2.55016404f) + z * (F4(-.59926453f) + z * F4(.08214589f)))));
}
inline float sinCycles1(float t) { alignas(16) float a[4] = {t, 0, 0, 0}; sinCycles(F4::load(a)).store(a); return a[0]; }

// What the voice tells a model every control step.
struct ModelIn {
    double sr = 44100;
    float hz = 261.6f;    // the note's pitch now: bends, glide and Osc 1's octave included
    float dyn = .6f;      // how hard it plays now, 0..1: the velocity, then for held instruments the controllers
    float vel = .6f;      // the velocity it was struck with, 0..1
    bool up = false;      // the key (and pedal) let go, or the pattern's gate closed
    float k[6] = {.5f, .5f, .5f, .5f, .5f, .5f}; // the knobs, 0..1
    float pedal = 0;      // the sustain pedal, 0 or 1
};

// The note number of a pitch, 69 = A 440 Hz.
inline float noteOf(float hz) { return 69 + 12 * std::log2(std::max(hz, 1.f) / 440); }
// A time that halves every `per` semitones up the keyboard from middle C: low notes ring longer.
inline float byKey(float note, float at60, float per) { return at60 * std::exp2((60 - note) / per); }
// A knob around its middle as a factor: 0 gives 1/span, the middle 1, the top span.
inline float around(float knob, float span) { return std::pow(span, 2 * knob - 1); }

// ---------------------------------------------------------------------------------------------------------------------------------
// Modes: partials struck at the start, each turning and shrinking every sample (a complex number per partial, rotated and scaled).
// Four partials go side by side. Retuned only when the pitch moves; partials that have died away are left out.
struct Modes {
    static constexpr int kMax = 128;
    alignas(16) float re[kMax], im[kMax], cr[kMax], ci[kMax];
    float ratio[kMax], held[kMax], gone[kMax]; // pitch over the note's; decay in nepers a second while held, and after the key is let go
    int wait[kMax / 4] = {}, later = 0; // samples before each group of four starts: a section's players come in one after another
    int n = 0, live = 0; float tunedHz = 0; bool damped = false; double sr = 0;
    void clear() { n = live = later = 0; tunedHz = 0; damped = false; }
    void startLater(int samples) { while (n & 3) add(1, 1e-30f, 0, 0); later = samples; } // the partials added from now on start this much later
    // A partial ratio times the note, `level` loud, starting at the top of a sine. Rates in nepers a second (6.9 / seconds to fade 60 dB).
    void add(float r, float level, float heldRate, float goneRate) {
        if (n >= kMax || !(std::fabs(level) > 0)) return; // a negative level starts the partial upside down
        ratio[n] = r; held[n] = heldRate; gone[n] = std::max(heldRate, goneRate); re[n] = level; im[n] = 0; cr[n] = ci[n] = 0; wait[n / 4] = later; ++n; live = (n + 3) & ~3; tunedHz = 0;
        for (int k = n; k < live; ++k) { re[k] = im[k] = cr[k] = ci[k] = 0; ratio[k] = 1; held[k] = gone[k] = 0; }
    }
    // Strikes again: every partial gets `level` times its new start added to what still rings.
    void tune(float hz, double rate, bool up) {
        if (hz == tunedHz && up == damped && rate == sr) return;
        tunedHz = hz; damped = up; sr = rate; const float per = (float)(1 / rate), top = .46f;
        for (int k = 0; k < live; k += 4) {
            alignas(16) float t[4], d[4];
            for (int j = 0; j < 4; ++j) { const int i = k + j; t[j] = std::min(hz * ratio[i] * per, top); d[j] = std::exp(-(up ? gone[i] : held[i]) * per) * (hz * ratio[i] * per < top ? 1.f : 0.f); }
            const F4 w = F4::load(t), r = F4::load(d); (r * sinCycles(w + F4(.25f))).store(cr + k); (r * sinCycles(w)).store(ci + k);
        }
    }
    // Adds the partials' sum to out, times gain. Every 64 samples the top ones that have died away are dropped.
    void run(float* out, int len, float gain) {
        if (!live) return;
        alignas(16) F4 acc[16] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f)};
        for (int k = 0; k < live; k += 4) {
            int from = 0; if (int& w = wait[k / 4]) { if (w >= len) { w -= len; continue; } from = w; w = 0; }
            F4 a = F4::load(re + k), b = F4::load(im + k); const F4 c = F4::load(cr + k), s = F4::load(ci + k);
            for (int i = from; i < len; ++i) { const F4 a2 = a * c - b * s; b = a * s + b * c; a = a2; acc[i] = acc[i] + b; }
            a.store(re + k); b.store(im + k);
        }
        for (int i = 0; i < len; ++i) { alignas(16) float t[4]; acc[i].store(t); out[i] += gain * (t[0] + t[1] + t[2] + t[3]); }
        while (live > 0) { float e = 0; for (int j = live - 4; j < live; ++j) e = std::max(e, re[j] * re[j] + im[j] * im[j]); if (e > 1e-12f) break; live -= 4; }
    }
    bool quiet() const { return live == 0; }
};

// A small noise source: white noise through a state-variable band-pass, for hammers, picks, bows and breath.
struct NoiseBand {
    float s0 = 0, s1 = 0;
    // centre hz, q (higher is narrower). Returns the band's output for one white noise sample.
    float next(float white, float g, float k) { const float v1 = (s0 + g * (white - s1)) / (1 + g * (g + k)), v2 = s1 + g * v1; s0 = 2 * v1 - s0; s1 = 2 * v2 - s1; return v1 * k; }
    static float coefG(float hz, double sr) { return std::tan(3.14159265f * std::min(hz, .45f * (float)sr) / (float)sr); }
};

// ---------------------------------------------------------------------------------------------------------------------------------
// Electric pianos. A tine or a reed rings as a few modes, struck by a hammer; the pickup turns its motion into the sound, and it is
// the pickup that barks or growls when the tine or reed swings far. The FM piano is two pairs of operators instead.
struct EPiano {
    Modes tine, knock; // the tine or reed, through the pickup; the hammer's knock, beside it
    float lp = 0, hp = 0, pickA = .55f, pickZ = 0, pickN = 1, growl = .6f; int kind = MTine;
    double ph[4] = {}; float idx1 = 0, idx2 = 0, lev2 = 0, env = 1, rate = 1, freeRate = 1, keyNote = 60; // FM

    void strike(int model, const ModelIn& in, bool again) {
        kind = model; const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k; keyNote = note;
        const float decay = around(k[2], 2.5f), rel = .05f * std::exp2(k[5] * 4.2f) * std::exp2((60 - note) / 30); // Release: 50 ms to 900 ms, longer low down
        if (!again) { tine.clear(); knock.clear(); lp = hp = 0; std::memset(ph, 0, sizeof ph); }
        if (model == MFm) { // the bark is the first pair's index, high at the strike and falling; the bell a pair at 14 times the pitch, gone in a tenth of a second
            const float tau = byKey(note, 7.5f, 14) * decay; rate = 6.9f / tau; freeRate = std::max(rate, 6.9f / rel); env = std::pow(.1f + .9f * v, 1.25f);
            idx1 = 1.7f * std::pow(v, 1.5f) * (.35f + 1.3f * k[0]); idx2 = k[1] * (1.2f + 2.6f * v); lev2 = .5f * (.3f + .7f * v);
            return;
        }
        const bool reed = model == MReed; const float tau = byKey(note, reed ? 4.f : 8.f, 14) * decay, r1 = 6.9f / tau, rg = 6.9f / rel;
        const float x0 = std::pow(.1f + .9f * v, 1.25f); // how far the hammer throws the tine
        tine.add(1, x0, r1, rg);
        tine.add(1.00045f, x0 * .22f, r1 * 1.7f, rg); // the tone bar: a slow beat and a first, faster decay
        const float bellRatio = reed ? 6.27f : std::clamp(5.9f - (note - 60) * .025f, 4.2f, 7.f), bell = k[1] * (reed ? .22f : .3f) * x0 * (.4f + .6f * v);
        tine.add(bellRatio, bell, 6.9f / (reed ? .12f : .22f), rg);
        tine.add(2.001f, x0 * (reed ? .05f : .03f), r1 * 2.5f, rg);
        const float thump = k[4] * (.25f + .75f * v) * .05f;
        knock.add(180 / in.hz, thump, 6.9f / .04f, 6.9f / .04f); knock.add(1250 / in.hz, thump * .5f, 6.9f / .012f, 6.9f / .012f);
        // The pickup. A tine swings in front of a magnet, and what it gives follows a bell curve of where the tine is; Bark sets the
        // tine closer to the curve's top, where a far swing bends the wave and adds the second harmonic and up. A reed moves between
        // the plates of a capacitor: the closer it comes, the steeper it gets, so a hard note growls. Both give 1 for a small swing.
        if (reed) growl = .35f + 1.05f * k[0];
        else { pickA = .9f - .7f * k[0]; pickZ = std::exp(-pickA * pickA); pickN = 1 / (2 * pickA * pickZ); }
    }
    void render(float* out, int len, const ModelIn& in, float gain) {
        const float* k = in.k; const float per = (float)(1 / in.sr);
        alignas(16) float x[16] = {}, y[16] = {};
        if (kind == MFm) { // the modulators for the whole block first, then the carriers, four samples at a time
            const double f = in.hz * per, ratio2 = 14 * f < .45 ? 14 : 7 * f < .45 ? 7 : 0, apart = 1 + .006 * k[4], fm1 = f * (1.0007 + .002 * k[4]); // Shimmer: the second pair up to 10 cents sharp
            const float d1 = std::exp(-len * per / byKey(keyNote, .9f, 20)), d2 = std::exp(-len * per / .07f), d3 = std::exp(-len * per / byKey(keyNote, .7f, 18)), r = std::exp(-len * per * (in.up ? freeRate : rate)), step = 1.f / len;
            alignas(16) float t1[16] = {}, t2[16] = {}, t3[16] = {}, t4[16] = {};
            for (int i = 0; i < len; ++i) { t2[i] = (float)(ph[1] + i * fm1 - std::floor(ph[1] + i * fm1)); t4[i] = (float)(ph[3] + i * f * ratio2 - std::floor(ph[3] + i * f * ratio2)); }
            for (int i = 0; i < len; i += 4) { sinCycles(F4::load(t2 + i)).store(t2 + i); sinCycles(F4::load(t4 + i)).store(t4 + i); }
            for (int i = 0; i < len; ++i) {
                const float u = i * step, i1 = .55f + idx1 * (1 + (d1 - 1) * u), i2 = ratio2 > 0 ? idx2 * (1 + (d2 - 1) * u) : 0.f;
                t1[i] = (float)(ph[0] + i * f - std::floor(ph[0] + i * f)) + i1 * t2[i] * .159155f; t3[i] = (float)(ph[2] + i * f * apart - std::floor(ph[2] + i * f * apart)) + i2 * t4[i] * .159155f;
            }
            for (int i = 0; i < len; i += 4) { sinCycles(F4::load(t1 + i)).store(t1 + i); sinCycles(F4::load(t3 + i)).store(t3 + i); }
            for (int i = 0; i < len; ++i) x[i] = env * (1 + (r - 1) * i * step) * (t1[i] + lev2 * (1 + (d3 - 1) * i * step) * t3[i]);
            ph[0] += len * f; ph[1] += len * fm1; ph[2] += len * f * apart; ph[3] += len * f * ratio2; for (double& q : ph) q -= std::floor(q);
            idx1 *= d1; idx2 *= d2; lev2 *= d3; env *= r;
        } else {
            tine.tune(in.hz, in.sr, in.up); knock.tune(in.hz, in.sr, in.up); tine.run(x, len, 1); knock.run(y, len, 1);
            if (kind == MReed) for (int i = 0; i < len; ++i) { const float u = std::clamp(x[i] * growl * (1 / .85f), -3.f, 3.f), s = .85f * u * (27 + u * u) / (27 + 9 * u * u); x[i] = .7f * s / (1 - s) / growl; }
            else for (int i = 0; i < len; ++i) { const float a = x[i] - pickA; x[i] = (std::exp(-a * a) - pickZ) * pickN; }
            for (int i = 0; i < len; ++i) x[i] += y[i];
        }
        const float warm = 1 - std::exp(-6.2832f * std::min(13000 * std::exp2(-3.6f * k[3]), .45f * (float)in.sr) * per), low = 1 - std::exp(-6.2832f * (kind == MReed ? 110 : 40) * per);
        for (int i = 0; i < len; ++i) { lp += (x[i] - lp) * warm; hp += (lp - hp) * low; out[i] += gain * (lp - hp); }
    }
    bool quiet() const { return kind == MFm ? env < 1e-5f : tine.quiet() && knock.quiet(); }
};

// ---------------------------------------------------------------------------------------------------------------------------------
// Plucked strings: the string's partials, as a Karplus-Strong string makes them but written out one by one, so each can follow what
// recordings show: a pluck at a point along the string (sin(n pi place) / n at the bridge, softened by the finger or pick), partials that run a
// little sharp as they go up (stiffness), high ones that die first, a body that lifts some frequencies and knocks once, and the
// finger or pick's own noise. A section plays the same note a few times, each player a little apart in time, tune and place.
struct Pluck {
    struct Kind { float place, fc, tau, per, minTau, fd, stiff, noiseHz; float body[4][3]; }; // body: Hz, Q, lift
    static const Kind& kind(int model) {
        static const Kind k[5] = {
            {.17f, 1300, 4.5f, 14, .5f, 1600, 1.5e-5f, 1100, {{98, 11, 2.5f}, {195, 14, 2}, {390, 6, 1.2f}, {2600, 1.5f, .4f}}},   // nylon
            {.15f, 3200, 7.f, 14, .6f, 3200, 4e-5f, 2600, {{105, 11, 2.2f}, {210, 14, 1.8f}, {420, 6, 1.f}, {3000, 1.5f, .6f}}},  // steel
            {.3f, 1000, 4.f, 9, .9f, 1300, 2e-5f, 900, {{180, 3, 1.f}, {360, 4, .8f}, {900, 3, .4f}, {2400, 2, .2f}}},          // harp
            {.2f, 900, 1.6f, 16, .4f, 800, 1.5e-4f, 700, {{70, 8, 1.6f}, {140, 9, 1.2f}, {280, 5, .6f}, {1400, 2, .2f}}},        // plucked bass
            {.21f, 420, 1.1f, 12, .25f, 1500, 1e-5f, 1400, {{280, 9, 1.5f}, {460, 10, 1.3f}, {540, 10, 1.f}, {2500, 2, .6f}}},  // pizzicato
        };
        return k[std::clamp(model - MNylon, 0, 4)];
    }
    Modes str, knock; NoiseBand nb; Rng rng; float noise = 0, noiseFall = 0, ng = 0, nk = 1, hp = 0, lowCut = 0; bool rings = false;
    void strike(int model, const ModelIn& in, uint32_t seed) {
        const Kind& K = kind(model); const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k; rng.s = seed | 1;
        const float x0 = std::pow(.1f + .9f * v, 1.25f), place0 = std::clamp(.5f * std::pow(.16f, k[1]) * (K.place / .17f) * (model == MHarp ? 1 + .5f * std::clamp((note - 60) / 24, -1.f, 1.f) : 1.f), .03f, .5f), // Position: from the middle to near the bridge (a harpist reaches further along the long strings)
            fc = K.fc * std::exp2(3 * (k[0] - .5f)) * (.3f + 1.1f * v), tau1 = std::clamp(byKey(note, K.tau, K.per), K.minTau, 25.f) * around(k[2], 2.5f),
            rel = .04f * std::exp2(k[5] * 7), bodyAmt = 2 * k[3];
        const int players = model == MPizz ? 1 + (int)std::lround(k[5] * 3) : 1; // Pizzicato's last knob is the section, not Release
        const float rg = model == MPizz ? 6.9f / .12f : 6.9f / rel, ny = .46f * (float)in.sr;
        str.clear(); knock.clear(); hp = 0;
        auto body = [&](float f) { float g = 1; for (const auto& b : K.body) { const float r = f / b[0] - b[0] / f; g += bodyAmt * .5f * b[2] / (1 + b[1] * b[1] * r * r); } return g; };
        float norm = 0; const int most = std::max(4, std::min(Modes::kMax / players - 4, 64));
        for (int pl = 0; pl < players; ++pl) {
            const float apart = pl ? (rng.bi() * (2 + 6 * k[5])) : 0, place = std::clamp(place0 * (1 + .15f * rng.bi() * (pl > 0)), .03f, .5f), mul = std::exp2(apart / 1200);
            if (pl) str.startLater((int)((.008f + .011f * pl + .006f * rng.bi()) * in.sr * k[5] * 1.6f)); // each player a little later
            for (int n = 1; n <= most; ++n) {
                const float r = n * std::sqrt(1 + K.stiff * n * n) * mul, f = in.hz * r; if (f > ny) break;
                const float q = (f / fc) * (f / fc), a = std::sin(n * 3.14159265f * place) / n / (1 + q * q) * body(f); // the force on the bridge: 1/n, softened by the finger
                const float tau = tau1 / (1 + (f / K.fd) * (f / K.fd)); str.add(r, a, 6.9f / tau, rg); norm += a * a;
            }
        }
        const float g = x0 * (model == MPizz ? 2.3f : model == MPluckBass ? 1.f : .8f) / std::sqrt(std::max(norm / players, 1e-12f)) / std::sqrt((float)players); for (int i = 0; i < str.n; ++i) str.re[i] *= g;
        for (const auto& b : K.body) knock.add(b[0] / in.hz, x0 * .02f * bodyAmt * b[2], 3.14159265f * b[0] / b[1], 3.14159265f * b[0] / b[1]); // the body's own knock
        noise = x0 * .12f * k[4] * (.5f + v); noiseFall = std::exp(-1 / (.012f * (float)in.sr)); ng = NoiseBand::coefG(K.noiseHz * (.7f + .6f * v), in.sr); nk = 1.2f; nb = {};
        lowCut = 1 - std::exp(-6.2832f * 30 / (float)in.sr); rings = true;
    }
    void render(float* out, int len, const ModelIn& in, float gain) {
        alignas(16) float x[16] = {}; str.tune(in.hz, in.sr, in.up); knock.tune(in.hz, in.sr, in.up); str.run(x, len, 1); knock.run(x, len, 1);
        if (noise > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += noise * nb.next(rng.bi(), ng, nk); noise *= noiseFall; }
        for (int i = 0; i < len; ++i) { hp += (x[i] - hp) * lowCut; out[i] += gain * (x[i] - hp); }
        rings = !(str.quiet() && knock.quiet() && noise <= 1e-5f);
    }
    bool quiet() const { return !rings; }
};

// ---------------------------------------------------------------------------------------------------------------------------------
// One note of a model, kept in the voice.
struct ModelVoice {
    int model = MOff; bool struck = false;
    EPiano ep; Pluck pl;
    void strike(int m, const ModelIn& in, uint32_t seed) {
        const bool again = struck && m == model; model = m; struck = m != MOff;
        switch (familyOf(m)) { case FamEPiano: ep.strike(m, in, again); break; case FamPluck: pl.strike(m, in, seed); break; default: break; }
    }
    void stop() { struck = false; }
    // Adds n samples into l and r (the same: the models are mono; the effects and Width spread them). Returns false once it is silent.
    bool render(float* l, float* r, int n, const ModelIn& in, float gain) {
        if (!struck) return false;
        alignas(16) float m[16] = {};
        switch (familyOf(model)) { case FamEPiano: ep.render(m, n, in, gain); if (ep.quiet()) struck = false; break; case FamPluck: pl.render(m, n, in, gain); if (pl.quiet()) struck = false; break; default: return false; }
        for (int i = 0; i < n; ++i) { l[i] += m[i]; r[i] += m[i]; }
        return true;
    }
};

} // namespace engine
