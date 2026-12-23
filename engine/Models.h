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
#include "ModelSpectra.h"
#include "Params.h"
#include "Simd.h"

namespace engine {

enum Family { FamOff, FamEPiano, FamPiano, FamPluck, FamBrass, FamBowed, FamWind, FamGuitar }; // FamGuitar since 1.12: the guitars of Guitar.h (Nylon and Steel Guitar moved there from FamPluck)
enum ModelId { MOff, MTine, MReed, MFm, MGrand, MUpright, MFelt, MNylon, MSteel, MHarp, MPluckBass, MPizz, MTrumpet, MMuted, MTrombone, MHorn, MBrass, MViolin, MCello, MDouble, MStrings, MFlute, MClarinet, MOboe, MSax,
                 MParlour, MTwelve, MSingleCoil, MHumbucker, MJazzGuitar, MUkulele, MMandolin, MBanjo, // 1.12: more guitars, appended (saved projects count on the order)
                 MBass };                                                                 // 1.16: the electric bass
static_assert(MBass + 1 == kNumInstruments, "every instrument has a model");

// What a knob does, so the Shape knobs under the window can turn the right ones on any instrument.
enum KnobRole : uint8_t { RTone, RBody, RDecay, RNoise, RRelease, RVibrato, RAttack, RPlayers, RShimmer, RBell, RScoop, RTremolo, RResonance, RPosition, RGrowl, RMute, RStrum, RPickup, RLow }; // RMute, RStrum, RPickup: the guitars (1.12); RLow: the bass's low end (1.16)
struct ModelInfo { int family; const char* knob[6]; KnobRole role[6]; float def[6]; };
inline const ModelInfo kModels[kNumInstruments] = {
    {FamOff, {"", "", "", "", "", ""}, {RTone, RTone, RTone, RTone, RTone, RTone}, {.5f, .5f, .5f, .5f, .5f, .5f}},
    {FamEPiano, {"Bark", "Bell", "Decay", "Warmth", "Noise", "Release"}, {RTone, RBell, RDecay, RBody, RNoise, RRelease}, {.55f, .4f, .5f, .35f, .3f, .35f}},
    {FamEPiano, {"Growl", "Bell", "Decay", "Warmth", "Noise", "Release"}, {RTone, RBell, RDecay, RBody, RNoise, RRelease}, {.5f, .35f, .5f, .35f, .3f, .3f}},
    {FamEPiano, {"Bark", "Bell", "Decay", "Warmth", "Shimmer", "Release"}, {RTone, RBell, RDecay, RBody, RShimmer, RRelease}, {.45f, .5f, .5f, .3f, .4f, .35f}},
    {FamPiano, {"Hardness", "Body", "Decay", "Shimmer", "Noise", "Resonance"}, {RTone, RBody, RDecay, RShimmer, RNoise, RResonance}, {.5f, .5f, .5f, .4f, .35f, .4f}},
    {FamPiano, {"Hardness", "Body", "Decay", "Shimmer", "Noise", "Resonance"}, {RTone, RBody, RDecay, RShimmer, RNoise, RResonance}, {.5f, .5f, .5f, .5f, .4f, .4f}},
    {FamPiano, {"Hardness", "Body", "Decay", "Shimmer", "Noise", "Resonance"}, {RTone, RBody, RDecay, RShimmer, RNoise, RResonance}, {.2f, .55f, .45f, .4f, .6f, .45f}},
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.3f, .5f, .3f, .5f, .35f, .3f}},   // Nylon Guitar (1.12: the guitar engine; Decay became Mute, Release Strum)
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.6f, .5f, .3f, .5f, .35f, .3f}},   // Steel Guitar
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
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.6f, .5f, .3f, .5f, .35f, .3f}},   // Parlour Guitar (1.12)
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.6f, .5f, .3f, .5f, .35f, .4f}},   // Twelve-String
    {FamGuitar, {"Pick", "Pickup", "Mute", "Tone", "Human", "Strum"}, {RTone, RPickup, RMute, RTone, RNoise, RStrum}, {.6f, .5f, .3f, .7f, .3f, .3f}},        // Single Coil Guitar
    {FamGuitar, {"Pick", "Pickup", "Mute", "Tone", "Human", "Strum"}, {RTone, RPickup, RMute, RTone, RNoise, RStrum}, {.6f, .4f, .3f, .6f, .3f, .3f}},        // Humbucker Guitar
    {FamGuitar, {"Pick", "Pickup", "Mute", "Tone", "Human", "Strum"}, {RTone, RPickup, RMute, RTone, RNoise, RStrum}, {.45f, .2f, .3f, .4f, .25f, .25f}},     // Jazz Guitar
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.35f, .5f, .3f, .5f, .3f, .4f}},  // Ukulele
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.7f, .5f, .3f, .5f, .35f, .35f}}, // Mandolin
    {FamGuitar, {"Pick", "Position", "Mute", "Body", "Human", "Strum"}, {RTone, RPosition, RMute, RBody, RNoise, RStrum}, {.75f, .5f, .3f, .5f, .4f, .3f}},  // Banjo
    {FamGuitar, {"Pick", "Pickup", "Mute", "Tone", "Human", "Low"}, {RTone, RPickup, RMute, RTone, RNoise, RLow}, {.35f, .5f, .3f, .5f, .35f, .4f}},     // Bass Guitar (1.16): Low in the place of Strum
};
inline int familyOf(int model) { return kModels[std::clamp(model, 0, kNumInstruments - 1)].family; }
inline bool modelBuilt(int model) { return familyOf(model) != FamOff; } // every family is made (the window greyed the ones still to come while 1.11 was built)
inline bool heldModel(int model) { const int f = familyOf(model); return f == FamBrass || f == FamBowed || f == FamWind; } // sounds as long as the key is down: the controllers move it
inline const char* const kFamilies[] = {"", "Electric piano", "Piano", "Plucked", "Brass", "Strings", "Woodwinds", "Guitar"};

// sin(2 pi t) for t in cycles, four at once. Odd polynomial on a quarter wave: error under 2e-6.
inline F4 sinCycles(F4 t) {
    alignas(16) float a[4]; t.store(a); for (float& x : a) x -= std::floor(x + .5f); // -0.5..0.5
    const F4 u = F4::load(a) * F4(2.f), au = abs4(u), q = withSign(min4(au, F4(1.f) - au), u), z = q * q; // sin(pi u) = sin(pi q)
    return q * (F4(3.14159265f) + z * (F4(-5.16771278f) + z * (F4(2.55016404f) + z * (F4(-.59926453f) + z * F4(.08214589f)))));
}
inline float sinCycles1(float t) { alignas(16) float a[4] = {t, 0, 0, 0}; sinCycles(F4::load(a)).store(a); return a[0]; }
// 2^x, within 0.015 %: a cubic for the fraction, the whole part straight into the exponent.
inline float exp2Fast(float x) {
    x = std::clamp(x, -100.f, 100.f); const float fl = std::floor(x), f = x - fl, p = 1 + f * (.69592847f + f * (.22494631f + f * .07912522f));
    int32_t i; std::memcpy(&i, &p, 4); i += (int32_t)fl * (1 << 23); float r; std::memcpy(&r, &i, 4); return r;
}

// The guitarist's fret hand, one per synth and shared by its voices (1.12). `jolt` is how hard the hands have just moved (0 to 1), which sets the strings that are not
// played ringing (GuitarChamber), and `holding` whether any string is held now: between phrases the player keeps a hand on all of them (1.14).
struct FretHand { float jolt = 0; bool holding = false; uint8_t finger = 0; float rest = 9; }; // `finger`: whose turn it is of a bassist's two; `rest`: seconds since the last stroke (1.16)

// What the voice tells a model every control step.
struct ModelIn {
    double sr = 44100;
    float hz = 261.6f;    // the note's pitch now: bends, glide and Osc 1's octave included
    float dyn = .6f;      // how hard it plays now, 0..1: the velocity, then for held instruments the controllers
    float vel = .6f;      // the velocity it was struck with, 0..1
    bool up = false;      // the key (and pedal) let go, or the pattern's gate closed
    float k[6] = {.5f, .5f, .5f, .5f, .5f, .5f}; // the knobs, 0..1
    float pedal = 0;      // the sustain pedal, 0 or 1
    float expr = 1;       // breath and expression (CC 2 and CC 11) together, 0..1: held instruments fade to silence with them
    bool low = false;     // the guitars (1.13): Osc 1 plays an octave down, so this is a bass
    int string = -1;      // the guitars (1.12): which string a strum put the note on, -1 for the guitarist's own choice
    FretHand* hand = nullptr; // the guitars (1.12): the synth's fret hand, or none
    bool harm = false;    // the guitars (1.12): a natural harmonic, the finger just touching the string
    float slideRate = 0;  // the guitars (1.12): a finger sliding along the string, in semitones a second (0: not sliding)
    float stop = 1;       // the guitars (1.14): how much faster than a lifting finger the note is stopped (the pick landing on the string)
    float reach = 0;      // the guitars (1.16): how far the picking hand has moved along the string, in octaves: up towards the neck, down towards the bridge
    float loose = 1;      // the guitars (1.16): how much more or less than usual this stroke may differ from the last one
    float sweep = 0;      // the guitars (1.13): the stroke's sweep across six strings in ms, negative for an up stroke, 0 when the note is not strummed
    float scrape = 0;     // the guitars (1.16): the edge of the pick scrapes along the string for so many seconds
    int8_t tuning = 0;    // the guitars (1.13): 0 standard, 1 drop D, 2 DADGAD (kTuningOffsets); only six-string guitars listen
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
    alignas(16) float re[kMax], im[kMax], cr[kMax], ci[kMax], side[kMax];
    float ratio[kMax], held[kMax], gone[kMax]; // pitch over the note's; decay in nepers a second while held, and after the key is let go
    int wait[kMax / 4] = {}, later = 0; // samples before each group of four starts: a section's players come in one after another
    int n = 0, live = 0; float tunedHz = 0; bool damped = false, fading = false; double sr = 0;
    void clear() { n = live = later = 0; tunedHz = 0; damped = fading = false; std::fill(side, side + kMax, 0.f); }
    // Lets every partial die away within about `seconds` from now, key or no key: a string struck again stops swinging the old way.
    void fadeOut(float seconds) { for (int i = 0; i < live; ++i) gone[i] = std::max(gone[i], 6.9f / seconds); fading = true; tunedHz = 0; }
    void slower(float mul) { for (int i = 0; i < live; ++i) gone[i] = std::max(held[i], gone[i] * mul); tunedHz = 0; } // the fade after the key is let go, scaled: a finger lifting slowly or quickly (1.12 round 3)
    void startLater(int samples) { while (n & 3) add(1, 1e-30f, 0, 0); later = samples; } // the partials added from now on start this much later
    void shiftStart(int samples) { for (int g = 0; g < (n + 3) / 4; ++g) wait[g] += samples; } // the partials added so far start this much later still (1.13: a pair's main string reached after the thin one)
    // A partial ratio times the note, `level` loud, starting at the top of a sine. Rates in nepers a second (6.9 / seconds to fade 60 dB).
    // `pan` (1.11.2, the piano only): -1 left to 1 right, heard through runStereo.
    // `phase` (the piano's bass and middle): where in its swing the partial starts, in turns.
    void add(float r, float level, float heldRate, float goneRate, float pan = 0, float phase = 0) {
        if (n >= kMax || !(std::fabs(level) > 0)) return; // a negative level starts the partial upside down
        side[n] = pan; ratio[n] = r; held[n] = heldRate; gone[n] = std::max(heldRate, goneRate); re[n] = phase != 0 ? level * std::cos(6.2831853f * phase) : level; im[n] = phase != 0 ? level * std::sin(6.2831853f * phase) : 0; cr[n] = ci[n] = 0; wait[n / 4] = later; ++n; live = (n + 3) & ~3; tunedHz = 0;
        for (int k = n; k < live; ++k) { re[k] = im[k] = cr[k] = ci[k] = side[k] = 0; ratio[k] = 1; held[k] = gone[k] = 0; }
    }
    // Strikes again: every partial gets `level` times its new start added to what still rings.
    void tune(float hz, double rate, bool up) {
        up = up || fading;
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
    // As run, with each partial placed by its pan: mid into m, side into sd (left = m + sd, right = m - sd).
    void runStereo(float* m, float* sd, int len, float gain) {
        if (!live) return;
        alignas(16) F4 acc[16] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f)}, accS[16] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f)};
        for (int k = 0; k < live; k += 4) {
            int from = 0; if (int& w = wait[k / 4]) { if (w >= len) { w -= len; continue; } from = w; w = 0; }
            F4 a = F4::load(re + k), b = F4::load(im + k); const F4 c = F4::load(cr + k), s = F4::load(ci + k), p = F4::load(side + k);
            for (int i = from; i < len; ++i) { const F4 a2 = a * c - b * s; b = a * s + b * c; a = a2; acc[i] = acc[i] + b; accS[i] = accS[i] + b * p; }
            a.store(re + k); b.store(im + k);
        }
        for (int i = 0; i < len; ++i) { alignas(16) float t[4], u[4]; acc[i].store(t); accS[i].store(u); m[i] += gain * (t[0] + t[1] + t[2] + t[3]); sd[i] += gain * (u[0] + u[1] + u[2] + u[3]); }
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
// Brass, bowed strings and woodwinds: the harmonics of one pitch, set every control step by how hard the note plays now. Their levels
// come from recordings (engine/ModelSpectra.h, tools/spectra_111.py): a soft and a loud take of a few notes each; a playing note reads
// each harmonic by its frequency in the two measured notes around it, so the instrument's formants stay put, and blends soft and loud
// by how hard it plays. On top: the attack (brass and winds tongue it, a bow starts slower), a scoop up into the note, breath or bow
// noise, vibrato that fades in, tremolo, flutter or growl, and up to four players, each a little apart in time, tune and vibrato.
// Sines by the Chebyshev recurrence sin((k+1)x) = 2 cos x sin kx - sin((k-1)x), four samples side by side.
struct Held {
    static constexpr int kH = kSpecHarmonics, kP = 4;
    struct Kind { float attack, release, vib, vibHz, noiseHz, noiseQ, noise, wobbleHz; bool odd; }; // attack and release in s, vibrato cents
    static const Kind& kind(int model) {
        static const Kind k[13] = {
            {.03f, .07f, 28, 5.4f, 1600, 1.2f, .05f, 0, false}, {.03f, .06f, 24, 5.4f, 2200, 1.5f, .07f, 0, false}, {.035f, .08f, 24, 5.0f, 1100, 1.2f, .05f, 0, false},
            {.045f, .1f, 18, 5.0f, 900, 1.2f, .04f, 0, false}, {.04f, .1f, 24, 5.2f, 1300, 1.f, .05f, 0, false},                              // trumpet, muted, trombone, horn, section
            {.09f, .22f, 36, 5.8f, 3200, .7f, .06f, 0, false}, {.1f, .25f, 32, 5.4f, 2400, .7f, .06f, 0, false}, {.12f, .28f, 26, 5.0f, 1600, .7f, .07f, 0, false},
            {.14f, .3f, 30, 5.6f, 3000, .6f, .05f, 0, false},                                                                                  // violin, cello, double bass, strings
            {.04f, .08f, 26, 5.0f, 2600, .8f, .22f, 23, false}, {.035f, .07f, 14, 5.0f, 1900, 1.f, .06f, 37, true}, {.03f, .07f, 24, 5.2f, 2100, 1.f, .06f, 37, false},
            {.035f, .08f, 26, 5.0f, 1500, 1.f, .08f, 37, false},                                                                               // flute, clarinet, oboe, sax
        };
        return k[std::clamp(model - MTrumpet, 0, 12)];
    }
    struct Player { double ph = 0; float cents = 0, vib = 0, vibHz = 5, wait = 0, gain = 1, trem = 0; };
    Player pl[kP]; int players = 1, idx = 0, fam = FamBrass, model = MTrumpet, nh = 0; Rng rng; NoiseBand nb;
    float amp[kH] = {}, soft[kH] = {}, loud[kH] = {}, specHz = 0, t = 0, att = 0, rel = 1, level = 0, comp = 1; bool on = false, ringing = false;

    void strike(int m, const ModelIn& in, uint32_t seed, bool again) {
        if (m != model) specHz = 0; model = m; idx = std::clamp(m - MTrumpet, 0, 12); fam = familyOf(m); rng.s = seed | 1; const float* k = in.k;
        players = 1 + (int)std::lround(std::clamp(k[5], 0.f, 1.f) * 3);
        if (!again || !ringing) { t = 0; att = 0; nb = {}; level = 0; }
        else t = std::min(t, .05f); // a new note on a voice still sounding: the vibrato starts over, the sound does not
        rel = 1; on = ringing = true; comp = .4685f / (.15f + .65f * in.vel * in.vel); // the host plays soft notes quieter: these instruments set their own loudness
        for (int p = 0; p < kP; ++p) { Player& q = pl[p]; const float spread = k[5];
            q.cents = p ? rng.bi() * (3 + 9 * spread) : 0; q.vib = rng.bi() * 3.1416f; q.vibHz = kind(m).vibHz * (1 + .08f * rng.bi() * (p > 0)); q.trem = rng.bi() * 3.1416f;
            q.wait = p ? (.012f + .014f * p + .008f * rng.bi()) * spread * 1.4f : 0; q.gain = p ? std::exp2(rng.bi() * .25f) : 1; if (!again) q.ph = p ? (rng.bi() * .5f + .5f) : 0; }
    }
    // The level in dB of a harmonic at f for a note of pitch f0, from one layer: in each measured note around f0, read at f along its
    // own harmonics (the clarinet's odd and even ones apart), then blended by pitch.
    static float read(const SpecNote& n, float f, int k, bool odd) {
        const float x = f / n.hz; // where f falls along this note's harmonics, 1 = its fundamental
        if (x <= 1) return (float)n.db[0] + 6 * std::log2(std::max(x, .1f)); // under the fundamental: falling 6 dB an octave
        if (odd) { int a = (int)std::floor(x); if ((a & 1) != (k & 1)) --a; a = std::max(a, 1); const int b = a + 2; const float u = (x - a) / 2;
            const float da = a <= n.n ? n.db[a - 1] : n.db[n.n - 1] - 12 * std::log2((float)a / n.n), db = b <= n.n ? n.db[b - 1] : n.db[n.n - 1] - 12 * std::log2((float)b / n.n); return da + (db - da) * u; }
        const int a = (int)std::floor(x); const float u = x - a;
        if (a >= n.n) return n.db[n.n - 1] - 12 * std::log2(x / n.n); // past the measured ones: 12 dB an octave
        return n.db[a - 1] + (n.db[a] - n.db[a - 1]) * u;
    }
    static void layer(const SpecLayer& L, float f0, float ny, bool odd, float* out) {
        int i = 0; while (i + 1 < L.n && L.note[i + 1].hz <= f0) ++i;
        const int j = std::min(i + 1, L.n - 1); const float w = j == i ? 0.f : std::clamp(std::log(f0 / L.note[i].hz) / std::log(L.note[j].hz / L.note[i].hz), 0.f, 1.f);
        for (int h = 0; h < kH && f0 * (h + 1) <= ny; ++h) { const float f = f0 * (h + 1), a = read(L.note[i], f, h + 1, odd); out[h] = (a + (read(L.note[j], f, h + 1, odd) - a) * w) * (1 / 6.0206f); } // dB to powers of two
    }
    // Both layers for the note's pitch, worked out again only when the pitch moves by more than a few cents.
    void spectrum(float f0, double sr) {
        specHz = f0; const float ny = .45f * (float)sr; nh = std::clamp((int)(ny / f0), 0, kH); const bool odd = kind(model).odd;
        layer(kSpectra[idx][0], f0, ny, odd, soft); layer(kSpectra[idx][1], f0, ny, odd, loud);
        if (fam == FamBowed) for (int h = 0; h < nh; ++h) { const float r = .415f * std::sin(6.2832f * (std::log2(f0 * (h + 1)) * 6.3f) + idx); soft[h] += r; loud[h] += r; } // the body's many resonances, 2.5 dB
    }
    void render(float* out, int len, const ModelIn& in, float gain) {
        const Kind& K = kind(model); const float* k = in.k; const float per = (float)(1 / in.sr), dt = len * per; t += dt;
        // envelopes: the attack (Tongue or Attack), the release, how hard the harmonics play now
        const float attKnob = fam == FamBowed ? std::exp2(3 * (k[1] - .5f)) : std::exp2(-3 * (k[1] - .5f)); // Bow's Attack slows the start, a Tongue speeds it
        if (in.up && on) on = false;
        att += (1 - att) * (1 - std::exp(-dt / (K.attack * attKnob))); if (!on) { rel *= std::exp(-dt / K.release); if (rel < 1e-4f) ringing = false; }
        const float over = fam != FamBowed ? .25f * k[1] * std::exp(-t / .025f) : 0, d = std::clamp(in.dyn * (.6f + .4f * att) + over, 0.f, 1.f);
        const float w = std::pow(d, 1.6f - 1.2f * k[0]); // Blare, Bow or Tone: how soon the loud spectrum comes in
        level += ((.12f + .88f * std::pow(std::clamp(in.dyn, 0.f, 1.f), 1.5f)) * std::clamp(in.expr, 0.f, 1.f) - level) * std::min(1.f, dt / .01f);
        // the harmonics for the note's pitch now
        const float f0 = in.hz; if (!(std::fabs(f0 - specHz) <= .002f * specHz)) spectrum(f0, in.sr);
        int top = nh; float sum = 0; for (int h = 0; h < top; ++h) { amp[h] = exp2Fast(soft[h] + (loud[h] - soft[h]) * w); sum += amp[h] * amp[h]; }
        if (top == 0) return;
        const float norm = level * comp * rel * att * 1.1f / std::sqrt(std::max(sum, 1e-12f)); for (int h = 0; h < top; ++h) amp[h] *= norm;
        while (top > 1 && amp[top - 1] < 3e-5f * norm) --top;
        // players
        const float vibIn = std::clamp((t - .22f) / .6f, 0.f, 1.f);
        alignas(16) float x[16] = {};
        for (int p = 0; p < players; ++p) { Player& q = pl[p];
            if (q.wait > 0) { q.wait -= dt; continue; }
            const float vibKnob = fam == FamBrass ? k[4] : k[3], cents = q.cents + vibIn * vibKnob * K.vib * std::sin(q.vib) + (fam == FamBrass ? -k[2] * 160 * std::exp(-t / .045f) : 0);
            q.vib += 6.2832f * q.vibHz * dt; if (q.vib > 6.2832f) q.vib -= 6.2832f;
            float g = q.gain / std::sqrt((float)players);
            if (fam == FamBowed && k[4] > 0) { q.trem += 6.2832f * (8.5f + .6f * p) * dt; const float s = .5f + .5f * std::sin(q.trem); g *= 1 - .85f * k[4] * s * s; } // Tremolo: fast bowing
            if (fam == FamWind && k[4] > 0) g *= 1 - .45f * k[4] * (.5f + .5f * std::sin(6.2832f * K.wobbleHz * t + q.trem)); // Flutter or Growl
            if (model == MFlute) g *= 1 + .04f * vibIn * k[3] * std::sin(q.vib); // a flute's vibrato is in its breath, so in its loudness too
            const double inc = f0 * std::exp2(cents / 1200) * per; const int n = p ? std::min(top, 16) : top; // the other players carry the lower harmonics
            for (int i = 0; i < len; i += 4) {
                alignas(16) float th[4]; for (int j = 0; j < 4; ++j) th[j] = (float)(q.ph + (i + j) * inc - std::floor(q.ph + (i + j) * inc));
                const F4 ph = F4::load(th), s1 = sinCycles(ph), c2 = sinCycles(ph + F4(.25f)) * F4(2.f); F4 sPrev(0.f), sNow = s1, acc = s1 * F4(amp[0]);
                for (int h = 1; h < n; ++h) { const F4 next = c2 * sNow - sPrev; sPrev = sNow; sNow = next; acc = acc + next * F4(amp[h]); }
                alignas(16) float a4[4]; acc.store(a4); for (int j = 0; j < 4 && i + j < len; ++j) x[i + j] += g * a4[j];
            }
            q.ph += len * inc; q.ph -= std::floor(q.ph);
        }
        // breath or bow noise, louder at the start
        const float nl = K.noise * (fam == FamBrass ? 2 * k[3] : fam == FamBowed ? 2 * k[2] : 2 * k[2]) * level * comp * rel * (att * .7f + .3f + 2.5f * std::exp(-t / .03f)) * (fam == FamWind && k[4] > 0 ? 1 + k[4] : 1.f);
        if (nl > 1e-6f) { const float g2 = NoiseBand::coefG(K.noiseHz, in.sr), q2 = 1 / K.noiseQ; for (int i = 0; i < len; ++i) x[i] += nl * .2f * nb.next(rng.bi(), g2, q2); }
        for (int i = 0; i < len; ++i) out[i] += gain * x[i];
    }
    bool quiet() const { return !ringing; }
};

// ---------------------------------------------------------------------------------------------------------------------------------
// One note of a model, kept in the voice.
// ---------------------------------------------------------------------------------------------------------------------------------
// Piano: Grand, Upright and Felt. A struck string written out as its partials (up to 56), each twice: the two or three strings of a
// key swinging together (the prompt sound, which the bridge takes quickly) and against each other (the aftersound, about 20 dB
// under, falling slowly), a little apart in tune (Shimmer: the unison's beat). Partials are stretched (n sqrt(1 + B n^2), B from
// the recordings: about 1.1e-4 in the bass, 3.5e-4 at middle C, rising 1.75 octaves an octave above that), struck at an eighth of
// the string (sin(n pi x0) / n), softened by the felt (fc rising with velocity and Hardness), lifted by the soundboard (four
// resonances) and thinned under it (a high-pass: the board hardly radiates the lowest fundamentals). Dampers stop a let-go key
// except on the top 1.5 octaves, which have none; with the pedal down, other strings ring along with the note's partials
// (Resonance). Hammer and soundboard knock, and the dampers' felt on the way back (Noise).
// Measured with tools/piano_111.py on CC0 recordings (VCSL Steinway B and Yamaha upright): falling 20 dB in 0.9 s at middle C,
// 3 s at C2, 0.15 s at C7, and 40 dB in 4 to 5.6 s at middle C; from pianissimo to fortissimo the sixth partial comes up about 20 dB.
// The grand's board and case, in dB against a smooth outline, every 1/6 octave from 90 Hz (dev/bench/board.py on the VCSL Steinway B takes).
inline float boardDb(float hz) {
    static const float t[] = {0.0f, 0.7f, 1.4f, 1.3f, 1.9f, 2.0f, 1.5f, 2.2f, 1.8f, 1.1f, 2.3f, 2.7f, 2.1f, 0.8f, -0.9f, -3.2f, -5.5f, -4.6f, -1.2f, 1.4f, 2.7f, 1.1f, -0.4f, 0.7f, -0.3f, -0.7f, 1.1f, 0.2f, -0.3f, 0.8f, -1.8f, -3.5f, -1.0f, -0.6f, -0.3f, 1.9f, 1.5f, -2.5f};
    const float x = std::clamp(6 * std::log2(std::max(hz, 1.f) / 90) - .5f, 0.f, 36.999f); const int i = (int)x; return t[i] + (t[i + 1] - t[i]) * (x - i);
}
struct Piano {
    struct Kind { float hammer, stretch, tau, after, afterTau, damp, hpHz, knockHz, noiseHz; float body[4][3]; }; // body: Hz, Q, lift
    static const Kind& kind(int model) {
        static const Kind k[3] = {
            {400, 1.f, 2.7f, .1f, 10, .25f, 55, 110, 1500, {{95, 2, 1.2f}, {240, 2.5f, 1.f}, {620, 2, .6f}, {2600, 1.5f, .5f}}},    // grand
            {380, 1.4f, 2.6f, .12f, 9, .2f, 95, 140, 1300, {{125, 2.5f, .8f}, {330, 3, 1.4f}, {850, 2.5f, .8f}, {3000, 1.5f, .3f}}}, // upright: boxier, less deep bass
            {110, 1.4f, 2.2f, .1f, 10, .16f, 95, 140, 800, {{125, 2.5f, .8f}, {330, 3, 1.2f}, {850, 2.5f, .5f}, {3000, 1.5f, .1f}}},   // felt: a strip of felt before the strings
        };
        return k[std::clamp(model - MGrand, 0, 2)];
    }
    static float stretchB(float note) { return note < 48 ? 1.1e-4f : 3.5e-4f * std::exp2(1.75f * (note - 60) / 12); }
    Modes str[2], knock; int cur = 0; NoiseBand nb; Rng rng; float noise = 0, noiseFall = 0, ng = 0, hp = 0, hpS = 0, lowCut = 0, damp = 0, dampFall = 0, lp = 0, x0 = 0, noiseAmt = 0, note = 60;
    bool rings = false, wasUp = false, dampers = true; int onset = 0, onsetLen = 0;
    void strike(int model, const ModelIn& in, uint32_t seed, bool again) {
        const Kind& K = kind(model); const float v = std::clamp(in.vel, 0.f, 1.f), *k = in.k; note = noteOf(in.hz);
        // a key's strings are the same every time it is played (their beats, how each partial fades, where the board sends it), so they
        // come from the key; only the stroke itself differs a little each time, the more the harder it is (stroke)
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * model) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; Rng phases; phases.s = rng.s * 69069u + 7u | 1;
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.04f); cur ^= 1; } // the hammer meets a string still swinging: the old swing gives way
        Modes& m = str[cur]; m.clear(); knock.clear(); hp = hpS = 0; wasUp = false; dampers = note <= 88.5f;
        onset = 0; onsetLen = (int)((note < 60 ? .0006f + .0024f * (1 - v) : .0004f + .0016f * (1 - v)) * in.sr);
        x0 = std::pow(.1f + .9f * v, 1.25f) * (1 + .04f * v * stroke.bi());
        const float B = stretchB(note) * K.stretch, place = (1 + .03f * v * stroke.bi()) / (8 + std::clamp((note - 21) / 22, 0.f, 3.f) * std::clamp((note - 36) / 24, 0.f, 1.f)), // the bass is struck at an eighth: no 8th partial /* no two strokes alike: the harder, the more they differ */ // struck at an eighth of the string, nearer the end higher up
            fc = K.hammer * (1 + 9 * v * v * v) * std::exp2((note - 60) / (note < 60 ? 36.f : 160.f)) * std::exp2(2.5f * (k[0] - .5f) + .12f * v * stroke.bi()), decay = around(k[2], 2.5f),
            tauP = std::max(byKey(note, K.tau, note < 60 ? 18.f : 60.f) * decay, .12f), tauA = std::max(byKey(note, K.afterTau, note < 60 ? 30.f : -18.f) * decay, tauP),
            rg = dampers ? 6.9f / (K.damp * std::exp2((60 - note) / 24)) : 0, bodyAmt = 2 * k[1], apart = std::exp2((.3f + 3 * k[3] + 12 * k[3] * k[3] * k[3] * k[3]) / 1200), // Shimmer: 0.3 to 15 cents, a honky-tonk at the top
            ny = .46f * (float)in.sr, after = K.after * std::exp2(-std::max(note - 60, 0.f) / 10), res = k[5] * (in.pedal > .5f ? 1.f : .12f); // the aftersound stands out more high up
        // The soundboard and the case filter what the strings give them: besides the broad body above, many small resonances. Their
        // outline is measured from the Steinway takes the bench compares with (1/6 octave from 90 Hz, dev/bench/board.py); an upright's
        // smaller board rings a third higher. Only the lower half of the keyboard gets them (the owner liked the top as it is).
        const float boardAmt = std::clamp((62 - note) / 14, 0.f, 1.f), boardAt = model == MGrand ? 1.f : 1.26f;
        auto body = [&](float f) { float g = 1; for (const auto& b : K.body) { const float r = f / b[0] - b[0] / f; g += bodyAmt * .5f * b[2] / (1 + b[1] * b[1] * r * r); }
            const float h = (f / K.hpHz) * (f / K.hpHz); return g * h / (1 + h) * (boardAmt > 0 ? std::exp2(boardAmt * boardDb(f / boardAt) / 6.02f) : 1.f); };
        float norm = 0, a[56], r[56]; int parts = 0;
        const float slope = note < 60 ? std::max(.5f + .8f * (note - 36) / 24, .5f) : std::min(1.3f + 1.2f * (note - 60) / 24, 3.f); // how fast the partials fall by key: flat in the bass, nearly a sine at the top (1.11.2, from the recordings)
        for (int n = 1; n <= 56; ++n) {
            r[parts] = n * std::sqrt((1 + B * n * n) / (1 + B)); const float f = in.hz * r[parts]; if (f > ny || f > 12000) break;
            const float q = (f / fc) * (f / fc); a[parts] = std::sin(n * 3.14159265f * place) / std::pow((float)n, slope) / std::sqrt(1 + q * q) * body(f); norm += a[parts] * a[parts]; ++parts;
        }
        const float g = x0 * 1.f / std::sqrt(std::max(norm, 1e-12f)), top = std::sqrt(norm) * 1e-4f, cents = std::log2(apart);
        // 1.11.1: a piano note is not one sound fading but many. Each partial meets the bridge its own way, so each falls at its own
        // rate, and the fundamental, which the soundboard takes best, goes first: the note gets thinner and brighter as it rings,
        // where an electric piano turns into a sine. The strings of a key beat against each other on every partial, some deeply.
        const float fundFast = note < 48 ? 1.f : note < 60 ? 1 - .5f * (note - 48) / 12 : note < 72 ? .5f : .9f; // from the bass into the middle the fundamental goes first, more and more
        // 1.11.2: the piano is wide. Low strings sit to the left and high ones to the right, as a player hears them, and the
        // soundboard sends each partial out its own way, so every partial gets a place of its own around the key's.
        // Low down the board is narrower to the ear and a partial's strings sit together: spread, and the strings' apart, shrink.
        const float where = std::clamp((note - 64) / 40, -.6f, .6f), spread = .8f * std::clamp((note - 24) / 36, .3f, 1.f); auto spot = [&] { return std::clamp(where + spread * rng.bi(), -1.f, 1.f); };
        const float low = std::clamp((note - 24) / 72, model == MGrand ? .25f : .6f, 1.f); // the strings' tuning apart in the bass: a bass key has one or two strings, set close
        for (int i = 0; i < parts; ++i) { if (std::fabs(a[i]) < top) continue; const float f = in.hz * r[i], hiP = 1 + (f / 6000) * (f / 6000), hiA = 1 + (f / 3000) * (f / 3000);
            const float d = 1 + .5f * rng.bi(), own = std::exp2(.7f * rng.bi()) * (i == 0 ? fundFast : 1.25f), aft = std::min(after * std::exp2(1.2f * rng.bi()), .45f);
            const float pr = g * a[i] * (1 - aft), split = i < 20 && note >= 34 ? (.25f + .2f * (.5f + .5f * rng.bi())) * (note < 60 ? .6f : 1.f) : 0; // a second string of the prompt sound, a little apart: the beat (the lowest keys have one string)
            // The hammer's push takes a moment and the board passes each partial on in its own time, so the partials do not all
            // set off together: without that every note starts with one sharp spike, which hard notes drive into the ceiling.
            const float ph = i < 2 ? 0.f : (.5f + .5f * phases.bi()) * std::min(1.f, (i - 1) / 4.f);
            if (note >= 60) { // the middle and the top, as the owner liked them in 1.11.2: each string of a partial has a place of its own
                m.add(r[i] * std::exp2(cents * d), pr * (1 - split), 6.9f * hiP / (tauP * own), rg, spot(), ph);
                if (split > 0) m.add(r[i] * std::exp2(-cents * d * (.5f + (.5f + .5f * rng.bi()))), pr * split, 6.9f * hiP / (tauP * own * .9f), rg, spot(), ph);
                if (i < 36) m.add(r[i] / std::exp2(cents * d), g * a[i] * aft, 6.9f * hiA / tauA, rg, spot(), ph);
            } else { // the bass: one place for all of a partial's strings, set close, the aftersound a fraction of a hertz apart (a slow swell, as the two ways a string swings drift); spread apart
                const float c = cents * d * low, at = spot(), other = .5f + (.5f + .5f * rng.bi()); // like that, the strings beat slowly instead of sounding like an ensemble
                m.add(r[i] * std::exp2(c), pr * (1 - split), 6.9f * hiP / (tauP * own), rg, at, ph);
                if (split > 0) m.add(r[i] * std::exp2(-c * other), pr * split, 6.9f * hiP / (tauP * own * .9f), rg, at, ph);
                if (i < 36) m.add(r[i] + (rng.bi() > 0 ? 1 : -1) * (.15f + .3f * std::fabs(rng.bi())) / in.hz, g * a[i] * aft, 6.9f * hiA / tauA, rg, at, ph); } }
        if (res > .01f) { m.startLater((int)(.025f * in.sr)); // other strings, free with the pedal down, take up the note's partials a moment later
            for (int i = 0; i < std::min(parts, 12); ++i) m.add(r[i] * std::exp2((rng.bi() > 0 ? 1 : -1) * (3 + 3 * std::fabs(rng.bi())) / 1200), g * a[i] * .24f * res, 6.9f * .7f / tauA, rg, spot()); }
        const float thump = x0 * (.45f + .35f * v) * std::exp2(.4f * v * stroke.bi()) * k[4] * 3.6f * std::exp2(std::clamp((note - 60) / 24, -1.f, .5f)) * (1 + 3 * std::clamp((52 - note) / 24, 0.f, 1.25f)) * std::min(K.hammer / 400, 1.f); /* the felt strip muffles it */ // 1.11.1: the hammer and the board are heard, not only the strings
        knock.add(K.knockHz / in.hz, thump, 6.9f / .05f, 6.9f / .05f); for (const auto& b : K.body) knock.add(b[0] / in.hz, thump * .3f * b[2] * bodyAmt, 3.14159265f * b[0] / b[1], 3.14159265f * b[0] / b[1]);
        for (int j = 0; j < 10; ++j) { const float hz = 150 * std::exp2(4.6f * (j + .5f + .4f * rng.bi()) / 10); // the soundboard's own ring, many small modes
            if (hz < ny) knock.add(hz / in.hz, thump * .35f * (rng.bi() < 0 ? -1 : 1) * (.5f + .5f * v), 6.9f / (.03f + .06f * (.5f + .5f * rng.bi())), 6.9f / .03f, rng.bi()); }
        noiseAmt = k[4]; noise = x0 * .36f * k[4] * (.6f + .7f * v) * std::exp2(std::clamp((note - 60) / 24, -1.f, 1.f)); noiseFall = std::exp(-1 / (.012f * (float)in.sr)); ng = NoiseBand::coefG(K.noiseHz * (.6f + .8f * v), in.sr); nb = {};
        damp = 0; dampFall = std::exp(-1 / (.04f * (float)in.sr)); lowCut = 1 - std::exp(-6.2832f * 25 / (float)in.sr); rings = true;
    }
    void render(float* out, float* outS, int len, const ModelIn& in, float gain) { // out: the middle, outS: the side (1.11.2)
        alignas(16) float x[16] = {}, y[16] = {};
        for (int b = 0; b < 2; ++b) { str[b].tune(in.hz, in.sr, in.up); str[b].runStereo(x, y, len, 1); }
        knock.tune(in.hz, in.sr, in.up); knock.runStereo(x, y, len, 1);
        if (in.up && !wasUp && dampers) damp = x0 * .02f * noiseAmt; wasUp = in.up; // the dampers' felt comes back onto the strings
        if (noise > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += noise * nb.next(rng.bi(), ng, .8f); noise *= noiseFall; }
        if (damp > 1e-5f) for (int i = 0; i < len; ++i) { lp += (rng.bi() - lp) * .06f; x[i] += damp * lp; damp *= dampFall; }
        for (int i = 0; i < len && onset < onsetLen; ++i, ++onset) { const float w = .5f - .5f * std::cos(3.14159265f * onset / onsetLen); x[i] *= w; y[i] *= w; } // the hammer's contact, strings, knock and all: soft ones longer
        for (int i = 0; i < len; ++i) { hp += (x[i] - hp) * lowCut; hpS += (y[i] - hpS) * lowCut; out[i] += gain * (x[i] - hp); outS[i] += gain * (y[i] - hpS); }
        rings = !(str[0].quiet() && str[1].quiet() && knock.quiet() && noise <= 1e-5f && damp <= 1e-5f);
    }
    bool quiet() const { return !rings; }
};

} // namespace engine
#include "Guitar.h" // the guitars (1.12): after Modes, NoiseBand and the pianos, before the voice that holds them
namespace engine {

struct ModelVoice {
    int model = MOff; bool struck = false;
    EPiano ep; Pluck pl; Held held; Piano pn; Guitar gt;
    void strike(int m, const ModelIn& in, uint32_t seed) {
        const bool again = struck && m == model; model = m; struck = m != MOff;
        switch (familyOf(m)) { case FamEPiano: ep.strike(m, in, again); break; case FamPiano: pn.strike(m, in, seed, again); break; case FamPluck: pl.strike(m, in, seed); break; case FamGuitar: gt.strike(m, in, seed, again); break; case FamBrass: case FamBowed: case FamWind: held.strike(m, in, seed, again); break; default: break; }
    }
    void stop() { struck = false; }
    void choke() { if (struck && familyOf(model) == FamGuitar) gt.choke(); } // a strum reaching this string again (1.12)
    // Adds n samples into l and r (the same, the models being mono, except the piano since 1.11.2; the effects and Width spread them). Returns false once it is silent.
    bool render(float* l, float* r, int n, const ModelIn& in, float gain) {
        if (!struck) return false;
        alignas(16) float m[16] = {}, sd[16] = {}; // the middle and, for the piano, the side
        if (familyOf(model) == FamPiano) { pn.render(m, sd, n, in, gain * 1.26f); /* +2 dB: the case and stereo spread took level off the left side */ if (pn.quiet()) struck = false; for (int i = 0; i < n; ++i) { l[i] += m[i] + sd[i]; r[i] += m[i] - sd[i]; } return true; }
        switch (familyOf(model)) { case FamEPiano: ep.render(m, n, in, gain); if (ep.quiet()) struck = false; break; case FamPiano: break; /* above */ case FamPluck: pl.render(m, n, in, gain); if (pl.quiet()) struck = false; break; case FamGuitar: gt.render(m, n, in, gain); if (gt.quiet()) struck = false; break;
            case FamBrass: case FamBowed: case FamWind: held.render(m, n, in, gain); if (held.quiet()) struck = false; break; default: return false; }
        for (int i = 0; i < n; ++i) { l[i] += m[i]; r[i] += m[i]; }
        return true;
    }
};

// The piano's case (1.11.2): one for the whole instrument, as a real piano has, so it sits after the voices. A small reverb of four
// delays as long as the case's walls are apart: a grand's long open case rings bigger and longer, an upright's box is shorter,
// closer and fuller in the middle, the felt one also duller. Body sets how much of it is heard. The case also holds the top strings
// of a grand, which have no dampers: they ring along with any note that shares their pitches, the grand's halo (Resonance sets how
// much; the upright has its dampers all the way up). It costs nothing without a piano.
struct PianoCase {
    static constexpr int kLen = 2048; std::vector<float> line = std::vector<float>(4 * kLen, 0.f); int pos = 0; float lp[4] = {}, mid[2] = {}, quiet = 0;
    static constexpr int kFree = 16; float zr[kFree] = {}, zi[kFree] = {}; // the undamped strings, MIDI 93 to 108
    void process(float* L, float* R, int n, int model, float body, double sr, float resonance = 0) {
        if (familyOf(model) != FamPiano) { if (quiet > 0) { std::fill(line.begin(), line.end(), 0.f); std::fill(zr, zr + kFree, 0.f); std::fill(zi, zi + kFree, 0.f); quiet = 0; } return; }
        static const float ms[3][4] = {{7.3f, 11.9f, 17.3f, 23.9f}, {3.9f, 6.1f, 8.7f, 11.3f}, {3.9f, 6.1f, 8.7f, 11.3f}}, rt[3] = {.6f, .38f, .32f}, damp[3] = {6500, 4200, 2400};
        const int k = std::clamp(model - MGrand, 0, 2); int d[4]; float g[4];
        for (int j = 0; j < 4; ++j) { d[j] = std::clamp((int)(ms[k][j] * .001 * sr), 8, kLen - 1); g[j] = std::pow(10.f, -3 * d[j] / (float)sr / rt[k]); }
        const float a = 1 - std::exp(-6.2832f * damp[k] / (float)sr), wet = .1f + .4f * body, box = k ? .35f : 0, bm = 1 - std::exp(-6.2832f * 500 / (float)sr);
        float cr[kFree], ci[kFree], gi = 0; const bool free = k == 0 && resonance > .01f;
        if (free) { const float tau = .45f; const float rr = std::exp(-6.9f / tau / (float)sr); gi = (1 - rr) * .25f * resonance;
            for (int j = 0; j < kFree; ++j) { const float w = 6.2832f * 440 * std::exp2((93 + j - 69) / 12.f) * std::sqrt(1 + 4.4e-3f) / (float)sr; cr[j] = rr * std::cos(w); ci[j] = rr * std::sin(w); } }
        for (int i = 0; i < n; ++i) {
            if (free) { const float x = gi * (L[i] + R[i]); float o = 0, p = 0;
                for (int j = 0; j < kFree; ++j) { const float a2 = zr[j] * cr[j] - zi[j] * ci[j] + x; zi[j] = zr[j] * ci[j] + zi[j] * cr[j]; zr[j] = a2; (j & 1 ? o : p) += zi[j]; }
                L[i] += .7f * p + .3f * o; R[i] += .3f * p + .7f * o; }
            float y[4]; for (int j = 0; j < 4; ++j) { y[j] = line[j * kLen + ((pos - d[j]) & (kLen - 1))]; lp[j] += (y[j] - lp[j]) * a; y[j] = lp[j] * g[j]; }
            const float h = .5f * (y[0] + y[1] + y[2] + y[3]);
            line[0 * kLen + pos] = y[0] - h + L[i]; line[1 * kLen + pos] = y[1] - h + R[i]; line[2 * kLen + pos] = y[2] - h + L[i]; line[3 * kLen + pos] = y[3] - h + R[i];
            float oL = .5f * (y[0] - y[3]), oR = .5f * (y[1] - y[2]);
            mid[0] += (oL - mid[0]) * bm; mid[1] += (oR - mid[1]) * bm; oL += box * mid[0]; oR += box * mid[1]; // the upright's box: fuller below 500 Hz
            L[i] += wet * oL; R[i] += wet * oR; pos = (pos + 1) & (kLen - 1); quiet = 1;
        }
    }
};

} // namespace engine
