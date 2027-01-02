// One note: three oscillators, sub, noise, filter, two envelopes.
#pragma once
#include <cstdint>
#include "Body.h"
#include "Models.h"
#include "Params.h"
#include "Simd.h"
#include "Tables.h"
#include "WaveTable.h"
#include "Attack.h"
#include "Vowels.h"

namespace engine {

// The noise of old game chips (1.20): a shift register of fifteen bits, clocked by the note, so it rumbles on low keys and hisses on high ones. Metal repeats a short piece of 93 bits, which has a pitch: the key's.
struct ChipNoise {
    static constexpr int kLoop = 93; uint32_t bits = 1; float now = 0, left = 0; int at = 0;
    static const float* loop() { static const struct T { float v[kLoop]; T() { uint32_t b = 1; float sum = 0; for (float& x : v) { x = b & 1 ? 1.f : 0.f; sum += x; b = b >> 1 | ((b ^ b >> 6) & 1) << 14; } for (float& x : v) x = 1.36f * (x - sum / kLoop); } } t; return t.v; }
    float next(int kind, float step) { // `step`: bits per sample. What passes within one sample is averaged, so high keys don't alias
        float sum = 0, todo = step; while (left < todo) { sum += now * left; todo -= left; left = 1; if (kind == 2) { now = loop()[at]; at = at + 1 < kLoop ? at + 1 : 0; } else { bits = bits >> 1 | ((bits ^ bits >> 1) & 1) << 14; now = bits & 1 ? .58f : -.58f; } }
        left -= todo; sum += now * todo; return sum / std::max(step, 1e-9f);
    }
};

struct VoiceInput {          // per-note values from the host, re-read for every block
    float pitchCents = 6000; // absolute, 100 per semitone, 6900 = A 440 Hz
    float modX = 0;          // -1..1, shifts cutoff by up to 4 octaves
    float modY = 0;          // -1..1, shifts resonance
    float gainL = 0, gainR = 0;
    float velocity = .78f;   // 0..1, read at note start; .78 is FL Studio's default
    float step = -1;         // how much of an accent the arpeggiator's step or the phrase's note is, 0..1; -1 where neither plays
};

// One sequencer step, packed so it can be swapped atomically.
struct Step {
    bool on = true, slide = false; int semi = 0; float vel = .8f;
    bool same = false; // a fill's: the note before goes on through this step (1.17), not part of what is saved
    uint32_t pack() const { return (on ? 1u : 0) | (slide ? 2u : 0) | (uint32_t)(semi + 64) << 8 | (uint32_t)std::lround(std::clamp(vel, 0.f, 1.f) * 255) << 16; }
    static Step unpack(uint32_t u) { Step s; s.on = u & 1; s.slide = u & 2; s.semi = std::clamp((int)(u >> 8 & 255) - 64, -24, 24); s.vel = (u >> 16 & 255) / 255.f; return s; }
};
constexpr int kSeqSteps = 16;

// Fill (1.17): the last two beats of every second, fourth or eighth bar go their own way, so that one held key does not repeat the same bar for ever. A fill
// plays only the pattern's own notes, struck again or an octave away, so it fits every key and chord. Four of them take turns: octaves in threes, a roll,
// two leaps that slide back (they are struck in a pattern without slides), and a breath before the next bar. By how many notes two beats have: O own note, U an octave away (capitals hit hard, s soft), ~ slid into, . rest, = as the pattern has it.
constexpr int kFillBars[] = {0, 2, 4, 8};
constexpr const char* kFillLines[4][4] = {{"o U ", "O O ", "U o~", "O . "}, {"O o U o~", "= = o O ", "O u O u ", "O . U . "}, {"O o u O o u~", "= = = s o O ", "O U o~O U o~", "O . . U o~. "}, {"O o u O o u O u~", "= = = = s o o O ", "O o U o~O o U o~", "O o . . U o~. . "}};
inline Step filled(const Step* seq, int len, long at, long g, int per, int every) { // at: the step counted from the pattern's start, g: the same step counted in bars of four beats, per: steps in a beat
    Step s = seq[at % len]; if (!every || g < 0) return s;
    const int k = (int)(g % (4 * per)) - 2 * per; const long bar = g / (4 * per) + 1; if (k < 0 || bar % every) return s;
    const int unit = per > 4 ? 2 : 1; const char* x = kFillLines[per / unit - 1][(bar / every - 1) % 4] + k / unit * 2; if (*x == '=') return s; // at the fastest rates two steps make one note
    s.same = k % unit; at -= k % unit; // the second of the two is the first one's note, not its own, or it would slide away
    int j = 0; while (j < len && !seq[(at + len - j) % len].on) ++j; if (*x == '.' || j == len) { s.on = s.same = false; return s; }
    s.semi = seq[(at + len - j) % len].semi; if (*x == 'u' || *x == 'U') s.semi += s.semi < 12 ? 12 : -12; // where the pattern rests, a fill plays the note before
    bool slides = false; for (int i = 0; i < len; ++i) slides |= seq[i].on && seq[i].slide; // a fill slides only in a pattern that slides itself, as the owner wants it
    s.on = true; s.vel = *x == 's' ? .5f : *x < 'a' ? 1.f : .8f; s.slide = (slides && x[1] == '~') || s.same; return s;
}

struct Patch {               // real-unit values for the current control step
    float v[NumParams];
    float lfo = 0, lfo2 = 0, lfo3 = 0; // -1..1
    float filterLfo = 0;     // the one the filter listens to
    float modCents = 0, modOsc[3] = {}, modOct = 0, modPw = 0, swell[2][2] = {{1, 1}, {1, 1}}; // from LFO 2 and 3: pitch, cutoff, pulse width, and loudness left and right at the start and end of the step
    float pump = 1;          // the same for the finished sound, after the effects (1.17)
    float roll = 0;          // LFO 2 and 3 on a pattern's steps (1.17): from a quarter up each is struck twice in its time, from half three times, from three quarters four times
    int strokes() const { return 1 + std::clamp((int)(4 * roll + .05f), 0, 3); } // a little early, or an LFO that gets there on the beat would miss that beat's step
    float bendCents = 0, vibratoCents = 0, wheelOct = 0, wheelCents = 0; // wheelOct: the mod wheel opening the filter (since 1.6); wheelCents: its vibrato where the filter is open already (1.17)
    float rotor = 0;          // how far the mod wheel pushes the rotary speaker up to full speed (1.25)
    float wheel = 0, expr = 1, pedal = 0; // the mod wheel, breath times expression (CC 2 and 11), and the sustain pedal, for the real instruments (1.11)
    double sr = 44100;
    FretHand* hand = nullptr; // the synth's guitarist's fret hand (1.12), shared by the control steps' copies of the patch
    double now = 0; float firstKey = 9; // the organ (1.25): a clock for its wheels, in seconds, and how long ago the first key went down after all were up
    WaveRef wave[kOscs];
    const Stack* stack[kOscs] = {};
    float fa = 0, fd = 0, fr = 0, aa = 0, ad = 0, ar = 0, hp = 0; // envelope and low-cut speeds, worked out once for all notes
    float bends[4] = {}, fdHard = 0, charge = 0; // the Acid filter's accents (1.17): how fast an accented note's envelope falls, and what earlier accents have left for a new note
    Step seq[kSeqSteps];
    double bpm = 120, songBeat = -1; // songBeat: where the song is, or -1 while it stands still (1.17)
    const BodyModel* body = nullptr; // what the Morph recording rings with
    float punch = 0;                 // how much louder a note starts, for a few hundredths of a second
    float grit = 0;                  // how much of the distortion is the Grit knob's (1.17)
    bool leaning = false;            // projects from before 1.4: the pitch envelope stayed off the note by the filter's sustain
    bool clean = true;               // the filter's Bite and Fuzz without false tones (1.17), off for projects from before
    uint32_t lists = 0;              // goes up when a wave, an octave, a stack, an instrument or the filter's type is another one (1.17)
    float hiss = 1;                  // the noise at this sample rate: white noise spreads over twice the width at 96 kHz and was 3 dB softer there until 1.16
};

constexpr int kStep = 16;    // control rate, in samples

inline float fastTanh(float x) { // Pade, exact to 0.3 % up to |x| = 3, clamps beyond
    x = std::clamp(x, -3.f, 3.f);
    const float x2 = x * x;
    return x * (27 + x2) / (27 + 9 * x2);
}

struct Adsr {
    double v = 0; int stage = 0; // 0 attack, 1 decay/sustain, 2 release. Double: a minute-long stage moves by less than a float can add
    void start() { v = 0; stage = 0; }
    static float coef(float ms, double sr, float k) { return (float)-std::expm1(-k * 1000. / (ms * sr)); }
    // The attack aims above 1 for the rounded, quick analogue shape.
    // `ba` and `bd` bend the attack and the decay (1.18, bendOf() below); at 0 they are the plain ones. The bend is taken off the level,
    // the plain envelope goes one step on, and the bend is put back: so a note that is let go or struck again on the way never jumps.
    float next(float ca, float cd, float s, float cr, float ba = 0, float bd = 0) {
        if (stage == 0) { if (ba == 0) v += (1.25 - v) * ca; else { const double x = unbend(v, ba); v = bend(x + (1.25 - x) * ca, ba); } if (v >= 1) { v = 1; stage = 1; } }
        else if (stage == 1) { if (bd == 0 || v <= s) v += (s - v) * cd; else { double x = unbend((v - s) / (1. - s), bd); x -= (x + (bd < 0 ? -.0559 * bd : 0)) * cd; v = x > 0 ? s + (1. - s) * bend(x, bd) : s; } }
        else v -= v * cr;
        return (float)v;
    }
    // Both ends stay where they are, so a stage takes as long as before. A knob to the right (-15/16 at its end) lifts the way between them: an attack that is up at once, a decay that holds and then falls.
    // To the left (15) it sinks: an attack that creeps and then leaps, a decay that drops at once and leaves a long tail.
    // The plain decay has 5 % of its way left when its time is up. Lifted, that would be half of it: so such a decay aims a little lower and is there in time.
    static float bendOf(float knob) { return std::fabs(knob) < .004f ? 0 : std::exp2(-4 * knob) - 1; }
    static double bend(double x, double b) { return x >= 1 ? 1 : x / (1 + b * (1 - x)); }
    static double unbend(double y, double b) { return y >= 1 ? 1 : y * (1 + b) / (1 + b * y); }
};

// Twice the sample rate and back without mirror images, for the same two drives: a line between two samples lets them through, and a steep curve bends them into false tones as well.
// Two chains of all-pass stages, one for each half of the samples, take them out by 60 dB. The line's own gentle fall and that of the mean on the way back stay in, so the treble is as it was.
template <class V> struct Twice {
    V s[15] = {V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f), V(0.f)};
    static V chain(V x, V* s, float a, float b) { const V m = s[0] + V(a) * (x - s[1]), y = s[1] + V(b) * (m - s[2]); s[0] = x; s[1] = m; s[2] = y; return y; }
    static V even(V x, V* s) { return chain(x, s, .0999464f, .6079442f); } static V odd(V x, V* s) { return chain(x, s, .338083f, .8655121f); }
    void up(V x, V& p, V& q) { const V a = even(x, s), b = odd(x, s + 3), quarter(.25f), half(.5f); p = quarter * (a + s[6]) + half * s[7]; q = quarter * (b + s[7]) + half * a; s[6] = a; s[7] = b; }
    V down(V p, V q) { const V y = V(.5f) * (even(p + q, s + 8) + odd(p + s[14], s + 11)); s[14] = q; return y; }
};

// Non-linear filters, run at twice the sample rate. Up to four stereo notes go through side by side, for little more than the price of one.
// 0-5 and 12-14 are four one-pole stages in a feedback loop, 6-11 are state-variable filters, 15-18 the Vowel filters:
// five formants side by side, as a bass, tenor, alto or soprano sings them, with Cutoff choosing the vowel. 19 is a TB-303's
// ladder of diodes (1.17): each stage leans on the next one, the first at twice their speed, and the resonance leaves the bass alone.
class Filter {
public:
    enum Type { Poly24, Poly12, PolyBP, PolyHP, Ladder24, Ladder12, GritLP, GritHP, StateLP, StateBP, StateNotch, Howl12, Regal24, Silk24, Thick24, VowelBass, VowelTenor, VowelAlto, VowelSoprano, Acid24, Off };
    enum Drive { Soft, Warm, Bite, Fuzz };
    struct Coef { int type; float G, b, k, fb, drive, makeup, a1, a2, a3; int shape; float dcA, hiA, comp, e1, e2, e3; bool clean; float feed, tame; float va1[kFormants], va2[kFormants], va3[kFormants], vg[kFormants]; };
    void reset() { *this = Filter(); }

    static Coef prepare(int type, float hz, float reso, float drive, double sr, int shape = Soft, float noteHz = 0, bool clean = true) {
        Coef c; c.type = type; c.shape = shape; c.clean = clean && shape >= Bite; c.feed = 0; c.tame = type >= StateLP && type <= StateNotch ? 1 : std::max(.2f, type == Thick24 ? .85f - .9f * drive : type <= GritHP && type >= GritLP ? .8f - 1.1f * drive : 1 - .8f * drive); // the harder the filter clips, the less of it one hears as louder
       
        const float fs = 2 * (float)sr, g = std::tan(3.14159265f * std::clamp(hz, 16.f, std::min(21000.f, .45f * (float)sr * 1.0f)) / fs);
        c.G = g / (1 + g); c.b = 1 - c.G;
        c.drive = 0.5f * std::exp2(drive * 5);
        c.makeup = 2 / std::exp2(drive * 2.6f);
        if (type == Silk24) c.k = 4.12f * reso * std::sqrt(reso);                // resonance comes in gently and only just sings at the top
        else if (type <= Ladder12 || type >= Regal24) c.k = 4.25f * reso * (2 - reso) * (type <= PolyHP || type == Regal24 ? 1.f : .99f); // just self-oscillates at the top
        else if (type <= GritHP) c.k = 2 - 2.04f * std::sqrt(reso);                // negative damping at the top
        else if (type == Howl12) c.k = 2 - 2.3f * std::sqrt(reso);                // further still: it howls from three quarters up, and its clipping holds it
        else c.k = 2 - 1.94f * std::sqrt(reso);                                    // always stable, stays clean
        c.comp = type <= PolyHP ? 1 + .45f * c.k        // OTA polysynths keep their bass as resonance rises
               : type == Regal24 ? 1 + .3f * c.k        // most of it
               : type == Silk24 ? 1 + .18f * c.k        // some
               : type == Howl12 ? .55f + .225f * std::max(c.k, 0.f) // a 12 dB howl loses some
               : type == Thick24 ? 1.5f : 1.f;          // a hotter input stage
        if (type == Thick24) c.makeup *= .6667f;
        static const float lift[4][3] = {{1, 0, 0}, {1.02f, 0, .88f}, {.71f, .26f, 1}, {.28f, .19f, 1.56f}}; const float* m = lift[shape & 3]; c.makeup *= m[0] + drive * (m[1] + drive * m[2]); // the drive types about as loud as each other
        c.dcA = 1 - std::exp(-6.2831853f * 7 / fs); c.hiA = 1 - std::exp(-6.2831853f * 900 / fs);
        c.fb = 1 / (1 + c.k * c.G * c.G * c.G * c.G); c.a1 = 1 / (1 + g * (g + c.k)); c.a2 = g * c.a1; c.a3 = g * c.a2;
        if (type == Acid24) acid(c, hz, reso, fs, drive, shape & 3); else if (type >= VowelBass) vowel(c, std::min(type - VowelBass, 3), hz, reso, sr, noteHz);
        return c;
    }
    // The 303's ladder: y1' = w (x - y1 + y2), y2' = w/2 (y1 - 2 y2 + y3), y3' = w/2 (y2 - 2 y3 + y4), y4' = w/2 (y3 - 2 y4). Fed back 17 times over it sings, at .707 w.
    // Without resonance it is a very gentle, dark filter; it opens a little there, so that Cutoff means about what it does on the others. The feedback goes through a high-pass, so the lows never hear
    // the resonance; what that takes from the resonance and its pitch (x) is given back down to a cutoff of 375 Hz, and under it the resonance fades, as it does in a 303.
    // The drive sits behind the ladder here, where a 303's pedal would: before it, four poles would take away what it adds. So it bites into the resonance, and does so in every voice by itself.
    static void acid(Coef& c, float hz, float reso, float fs, float drive, int shape) {
        const float shut = 1 - reso, x = std::min(kAcidHp / hz, .4f), g = std::tan(3.14159265f * std::clamp(hz * 1.4142f * (1 + kAcidOpen * shut * shut) / (1 + .7f * x), 16.f, .4f * fs) / fs), gh = std::tan(3.14159265f * kAcidHp / fs);
        c.G = g / (1 + g); c.b = 1 - c.G; const float H = .5f * c.G; c.e3 = 1 / (1 - H * H); c.e2 = 1 / (1 - H * H * c.e3); c.e1 = 1 / (1 - c.G * H * c.e2);
        c.a1 = gh / (1 + gh); c.k = 17 * kAcidReso * acidPot(reso) * (1 + x * (1.42f + .35f * x)) * (1 - c.a1); c.fb = 1 / (1 + c.k * c.G * H * H * H * c.e1 * c.e2 * c.e3);
        const float in = std::min(drive, kAcidClean), over = drive - in; const float* m = kAcidLevel[shape];
        c.drive = .5f * std::exp2(5 * in); c.comp = kAcidBite * std::exp2(5 * over); c.makeup = 2 / kAcidBite * std::exp2(m[0] - 2.6f * in + over * (m[1] + over * m[2])) * (1 + kAcidLift * 17 * acidPot(reso));
    }
    static constexpr float kAcidOpen = .8f, kAcidHp = 150, kAcidReso = .99f, kAcidLift = .4f, kAcidClean = .12f, kAcidBite = 8.f;
    static constexpr float kAcidLevel[4][3] = {{0.02f, -5.24f, 2.53f}, {0.04f, -4.93f, 2.53f}, {-0.48f, -4.32f, 2.51f}, {-1.69f, -1.22f, 0.79f}}; // Soft, Warm, Bite and Fuzz about as loud as each other, and all the way up as loud as at its start
    static float acidPot(float reso) { return reso * (2 - reso); } // how far a 303's own Resonance knob would be turned: its squelch lives in the last third, here in the last half
    // Where each vowel lies on the Cutoff: U at 200 Hz, then O, A, E and I an octave apart, so opening the filter brightens the vowel.
    static float vowelAt(float hz) { return std::log2(std::max(hz, 1.f) / 200.f) * .25f; } // 0 = U, 1 = I
    // The vowel's five formants (Vowels.h), as Cutoff and Reso place and widen them.
    static void vowel(Coef& c, int voice, float hz, float reso, double sr, float noteHz) {
        const auto& t = kVowelFormants[voice];
        const float u = vowelAt(hz), at = std::clamp(u, 0.f, 1.f) * 4, w = at - std::min(3.f, std::floor(at)); const int i0 = std::min(3, (int)at);
        const float close = std::clamp(-2 * u, 0.f, 1.f), open = std::clamp(2 * (u - 1), 0.f, 1.f); // below U the mouth closes to a hum by 50 Hz; above I the upper formants come forward by 12.8 kHz
        const float width = 2.2f * std::pow(.25f / 2.2f, reso); // soft and breathy at no resonance, about as sung near a third, ringing at the top
        const float fs = 2 * (float)sr, f0 = noteHz > 0 ? std::clamp(noteHz, 20.f, 4000.f) : 130.81f; float f[kFormants], db[kFormants], bw[kFormants];
        for (int k = 0; k < kFormants; ++k) { const float* a = t[i0][k]; const float* b = t[i0 + 1][k]; f[k] = a[0] * std::pow(b[0] / a[0], w); db[k] = a[1] + (b[1] - a[1]) * w; bw[k] = a[2] * std::pow(b[2] / a[2], w); }
        f[0] *= 1 - .25f * close; for (int k = 1; k < kFormants; ++k) db[k] += (k >= 2 ? 9 * open : 0) - 30 * close;
        float energy = 0, level[kFormants];
        for (int k = 0; k < kFormants; ++k) {
            const float hzk = std::min(f[k], .45f * (float)sr), bk = bw[k] * width, b = std::sqrt(bk * bk + kSpread * kSpread * f0 * f0), g = std::tan(3.14159265f * hzk / fs), kk = std::min(b / hzk, 2.f); // never much narrower than the gap between the note's harmonics, or a vowel's loudness would hang on where they fall
            c.va1[k] = 1 / (1 + g * (g + kk)); c.va2[k] = g * c.va1[k]; c.va3[k] = g * c.va2[k];
            level[k] = std::pow(10.f, db[k] / 20); energy += level[k] * level[k] * b;
            c.vg[k] = level[k] * hzk / f[0] * kk; // the formant's level with the saw's own fall of 6 dB an octave taken out; kk makes the band's peak one
        }
        const float norm = kVowelLevel * f[0] / std::sqrt(energy * f0 / 130.81f) * (1 - .3f * close); // a saw comes out about as loud whatever the vowel, width, voice or key
        for (int k = 0; k < kFormants; ++k) c.vg[k] *= norm;
    }
    static constexpr float kVowelLevel = .06f, kSpread = .7f;
    // Filters n samples of one to four notes in place. All of them use the same filter type.
    // `cut` over 0 takes the lows away behind it (tan of half the corner's angle, the same for all of them).
    struct Note { Filter* f; const Coef* c; float *l, *r; }; // a note's filter, its settings and its samples
    bool other(const Coef& c) const { return was.type != c.type || was.shape != c.shape; } // is this another filter than the last samples went through?
    const Coef& used() const { return was; }
    static void run(const Note* a, int count, int n, float cut = 0) { if (count > 2) typed<F8>(a, count, n, cut); else typed<F4>(a, count, n, cut); }
    float process(const Coef& c, float x) { float r = x; const Note a{this, &c, &x, &r}; run(&a, 1, 1); return x; } // one sample, for tests

private:
    template <class V> static void typed(const Note* a, int count, int n, float cut) {
        switch (a->c->type) {
            case 0: return go<0, V>(a, count, n, cut); case 1: return go<1, V>(a, count, n, cut); case 2: return go<2, V>(a, count, n, cut); case 3: return go<3, V>(a, count, n, cut); case 4: return go<4, V>(a, count, n, cut); case 5: return go<5, V>(a, count, n, cut);
            case 6: return go<6, V>(a, count, n, cut); case 7: return go<7, V>(a, count, n, cut); case 8: return go<8, V>(a, count, n, cut); case 9: return go<9, V>(a, count, n, cut); case 10: return go<10, V>(a, count, n, cut); case 11: return go<11, V>(a, count, n, cut);
            case 12: return go<12, V>(a, count, n, cut); case 13: return go<13, V>(a, count, n, cut); case 15: case 16: case 17: case 18: return goVowel<V>(a, count, n, cut); case 19: return go<19, V>(a, count, n, cut); case Off: return pass<V>(a, count, n, cut); default: return go<14, V>(a, count, n, cut);
        }
    }
    // The notes side by side, each with its left and right: two in an F4, four in an F8. Every sample has to wait for the one before it, so the processor has room for the second two while it does.
    // Where a note is missing the first one stands in, and what comes of it is not written back.
    template <class V> struct Notes {
        static constexpr int kMany = sizeof(V) / sizeof(F4) * 2; Note a[kMany]; const int count;
        Notes(const Note* from, int many) : count(many) { for (int k = 0; k < kMany; ++k) a[k] = from[k < many ? k : 0]; }
        template <class G> F4 four(const G& g, int k) const { return F4::of(g(a[k], 0), g(a[k], 1), g(a[k + 1], 0), g(a[k + 1], 1)); }
        template <class G> V lay(const G& g) const { if constexpr (kMany == 2) return four(g, 0); else return V(four(g, 0), four(g, 2)); } // g(note, side)
        V get(const float* first) const { const size_t at = (const char*)first - (const char*)a[0].f; return lay([&](const Note& q, int side) { return ((const float*)((const char*)q.f + at))[side]; }); } // two numbers of the first note's filter, and the same two of the others'
        void set(V x, float* first) const { const size_t at = (char*)first - (char*)a[0].f; float t[2 * kMany]; x.store(t); for (int k = 0; k < count; ++k) { float* to = (float*)((char*)a[k].f + at); to[0] = t[2 * k]; to[1] = t[2 * k + 1]; } }
        void out(V x, int i) const { float t[2 * kMany]; x.store(t); for (int k = 0; k < count; ++k) { a[k].l[i] = t[2 * k]; a[k].r[i] = t[2 * k + 1]; } }
        struct Ramp { V v{0.f}, add{0.f}; void next() { v = v + add; } }; // a setting on its way from where the last samples left it
        Ramp ramp(float Coef::*m, float mul, float per) const { return {lay([&](const Note& q, int) { const float was = q.f->was.*m * mul; return was + (q.c->*m * mul - was) * per; }), lay([&](const Note& q, int) { return (q.c->*m * mul - q.f->was.*m * mul) * per; })}; }
        Ramp ramp(float (Coef::*m)[kFormants], int i, float per) const { return {lay([&](const Note& q, int) { const float was = (q.f->was.*m)[i]; return was + ((q.c->*m)[i] - was) * per; }), lay([&](const Note& q, int) { return ((q.c->*m)[i] - (q.f->was.*m)[i]) * per; })}; }
        struct LowCut { bool on; V g, a, z0, z1; V operator()(V x) { if (!on) return x; const V v3 = x - z1, v1 = a * (z0 + g * v3), v2 = z1 + g * v1; z0 = V(2.f) * v1 - z0; z1 = V(2.f) * v2 - z1; return x - V(1.4142f) * v1 - v2; } };
        LowCut lowCut(float g) const { return {g > 0, V(g), V(1 / (1 + g * (g + 1.4142f))), get(a[0].f->low[0]), get(a[0].f->low[1])}; }
        void begin() const { for (int k = 0; k < count; ++k) if (a[k].f->was.type != a[k].c->type) a[k].f->was = *a[k].c; }
        void end() const { for (int k = 0; k < count; ++k) a[k].f->was = *a[k].c; }
    };
    template <class V> static V tanh4(V x) { x = min4(max4(x, V(-3.f)), V(3.f)); const V x2 = x * x; return x * (V(27.f) + x2) / (V(27.f) + V(9.f) * x2); }
    // The drive's curve and what follows it. Bite and Fuzz are so steep that twice the sample rate leaves false tones, low ones under a high note above all. Since 1.17 they give the curve's mean
    // between the last sample and this one, from the area under it, instead of its value at one point: what would fold down to the bass then falls into the mean's own gap.
    template <class V> struct Bend {
        int shape; bool clean; V dcA, hiA, z4, x0, a0;
        static V area(V u) { // under tanh4, from 0 to u; off its slope by 6e-5 at most
            const V a = abs4(u), c = min4(a, V(3.f)), w = c * c, s = w / (w + V(6.f)), t = s * s;
            return w * V(.0555556f) + s * (V(2.666752f) + t * (V(.8855447f) + t * (V(.577224f) + t * (V(.1458063f) + t * V(.8036996f))))) + (a - c);
        }
        template <class C> V mean(V x, V a, C curve) { const V d = x - x0, mid = V(.5f) * (x + x0), least = V(.01f) * (V(1.f) + abs4(mid)), size = abs4(d), y = pickPositive(size - least, (a - a0) / withSign(max4(size, least), d), curve(mid)); x0 = x; a0 = a; return y; }
        V operator()(V x) {
            if (shape == Warm) { x = pickPositive(x, V(1.25f) * tanh4(x * V(.8f)), V(.75f) * tanh4(x * V(1.3333f))); z4 = z4 + (x - z4) * dcA; x = x - z4; } // lopsided like a tube: even harmonics
            else if (shape == Bite) { z4 = z4 + (x - z4) * hiA; x = V(1.3f) * x + V(1.4f) * (x - z4); x = (clean ? mean(x, area(x), [](V u) { return tanh4(u); }) : tanh4(x)) * V(.9f); } // the highs clip first: edge
            else if (shape == Fuzz) { x = x * V(3.5f); auto fuzz = [](V u) { return pickPositive(u, V(.95f) * tanh4(u * V(2.f)), V(.6f) * tanh4(u * V(3.f))); }; // nearly square, one side lower
                x = clean ? mean(x, pickPositive(x, V(.475f), V(.2f)) * area(x * pickPositive(x, V(2.f), V(3.f))), fuzz) : fuzz(x); z4 = z4 + (x - z4) * dcA; x = x - z4; }
            return x;
        }
    };
    // Feedback (1.23): the filter's own output goes back into its input, as people did with a cable from the headphones of an old three-oscillator synth. What comes back is held by a soft limit, so it thickens and growls but never runs away.
    // The lowest lows stay out of the loop, or it would lean to one side. At 0 it does nothing.
    // It also makes the bottom louder; how much more goes into the filter than came is measured, note by note, and taken off behind it, so the knob turns the tone and not the volume.
    template <class V> struct Feed {
        bool on; typename Notes<V>::Ramp amount, level; V back{0.f}, slow{0.f}, dry{0.f}, wet{0.f};
        Feed(const Notes<V>& notes, float per) : on(notes.a[0].c->feed > 0 || notes.a[0].f->was.feed > 0) {
            if (!on) return; const auto& f = notes.a[0].f->fed; amount = notes.ramp(&Coef::feed, 1, per); back = notes.get(f[0]); slow = notes.get(f[1]); dry = notes.get(f[2]); wet = notes.get(f[3]);
            level.v = V(1.f) - notes.get(f[4]); level.add = (notes.lay([](const Note& q, int side) { return std::pow((q.f->fed[2][side] + 1e-9f) / (q.f->fed[3][side] + 1e-9f), .5f * q.c->tame); }) - level.v) * V(per); }
        V in(V x) { if (!on) return x; const V y = x + amount.v * (back - slow); dry = dry + (x * x - dry) * V(.0005f); wet = wet + (y * y - wet) * V(.0005f); return y; }
        V out(V y) { if (!on) return y; level.next(); back = tanh4(y * V(2.2f)); slow = slow + (back - slow) * V(.004f); amount.next(); return y * level.v; }
        void end(const Notes<V>& notes) const { if (!on) return; auto& f = notes.a[0].f->fed; notes.set(back, f[0]); notes.set(slow, f[1]); notes.set(dry, f[2]); notes.set(wet, f[3]); notes.set(V(1.f) - level.v, f[4]); }
    };
    template <int T, class V> static void go(const Note* a, int count, int n, float cut) {
        const Notes<V> notes(a, count); const Coef& c = *a->c; Filter& f = *a->f; notes.begin(); const float per = 1.f / n; using Ramp = typename Notes<V>::Ramp;
        // every setting slides to its new value over these samples, so fast sweeps leave no steps behind
        auto ramp = [&](float Coef::*m, float mul) { return notes.ramp(m, mul, per); }; auto get = [&](const float* x) { return notes.get(x); }; auto set = [&](V x, float* to) { notes.set(x, to); }; auto low = notes.lowCut(cut);
        static constexpr bool poles = T <= Ladder12 || T >= Regal24; Ramp rDrive = ramp(&Coef::drive, 1), rComp = ramp(&Coef::comp, 1), rK = ramp(&Coef::k, 1), rMake = ramp(&Coef::makeup, .5f), rA = ramp(poles ? &Coef::G : &Coef::a1, 1), rB = ramp(poles ? &Coef::fb : &Coef::a2, 1), rC = ramp(poles ? &Coef::b : &Coef::a3, 1), e1{V(0.f), V(0.f)}, e2 = e1, e3 = e1; if constexpr (T == Acid24) { e1 = ramp(&Coef::e1, 1); e2 = ramp(&Coef::e2, 1); e3 = ramp(&Coef::e3, 1); }
        const V half(.5f), two(2.f); const int shape = c.shape;
        const V hpA(c.a1); V zh = get(f.vz[0]); // the high-pass in the 303's loop
        V z0 = get(f.z[0]), z1 = get(f.z[1]), z2 = get(f.z[2]), z3 = get(f.z[3]), last = get(f.last);
        Bend<V> bite{shape, c.clean, V(c.dcA), V(c.hiA), get(f.z[4]), get(f.bent[0]), get(f.bent[1])}; Twice<V> twice; if (c.clean) for (int k = 0; k < 15; ++k) twice.s[k] = get(f.halves[k]);
        auto tick = [&](V x) {
            x = x * rDrive.v; const V k = rK.v;
            if constexpr (T != Acid24) x = bite(x) * rComp.v;
            if constexpr (T == Acid24) { const V G = rA.v, H = half * G, b = rC.v; // the loop is solved for this very sample: from the last stage up what each is owed, then from the first one down
                const V s4 = b * z3, s3 = e3.v * (b * z2 + H * s4), s2 = e2.v * (b * z1 + H * s3), s1 = e1.v * (b * z0 + G * s2);
                const V u = V(1.6f) * tanh4((x - k * (s4 + H * (s3 + H * e3.v * (s2 + H * e2.v * s1)) - zh)) * rB.v * V(.625f));
                const V y1 = e1.v * G * u + s1, y2 = e2.v * H * y1 + s2, y3 = e3.v * H * y2 + s3, y4 = H * y3 + s4;
                z0 = two * y1 - z0; z1 = two * y2 - z1; z2 = two * y3 - z2; z3 = two * y4 - z3; zh = zh + two * hpA * (y4 - zh);
                return shape == Soft ? V(1.25f) * tanh4(y4 * rComp.v * V(.8f)) : bite(y4 * rComp.v);
            } else if constexpr (poles) { const V G = rA.v, fb = rB.v, b = rC.v; // four one-pole stages with a saturating feedback loop
                V u = (x - k * (b * (z3 + G * (z2 + G * (z1 + G * z0))))) * fb;
                if constexpr (T <= PolyHP || T == Regal24) u = V(1.6f) * tanh4(u * V(.625f));
                else if constexpr (T == Silk24) u = V(2.6f) * tanh4(u * V(.3846f)); // more headroom: clean, round resonance
                else u = tanh4(u + V(.06f)) - V(.0599f); // the ladders are softer and slightly lopsided
                V s0 = u;
                if constexpr (T == Regal24) s0 = V(1.8f) * tanh4(u * V(.5556f)); else if constexpr (T == Thick24) s0 = V(1.2f) * tanh4(u * V(.8333f)); // every stage bends a little: warmth, then weight
                const V v1 = (s0 - z0) * G, y1 = v1 + z0; z0 = y1 + v1;
                V s1 = y1; if constexpr (T == Regal24) s1 = V(1.8f) * tanh4(y1 * V(.5556f)); else if constexpr (T == Thick24) s1 = V(1.2f) * tanh4(y1 * V(.8333f));
                const V v2 = (s1 - z1) * G, y2 = v2 + z1; z1 = y2 + v2;
                V s2 = y2; if constexpr (T == Thick24) s2 = V(1.2f) * tanh4(y2 * V(.8333f));
                const V v3 = (s2 - z2) * G, y3 = v3 + z2; z2 = y3 + v3;
                V s3 = y3; if constexpr (T == Thick24) s3 = V(1.2f) * tanh4(y3 * V(.8333f));
                const V v4 = (s3 - z3) * G, y4 = v4 + z3; z3 = y4 + v4;
                if constexpr (T == Regal24) return V(.8f) * y4 + V(.2f) * y3; // a softer knee: open and bright
                else if constexpr (T == 0 || T == 4 || T >= Silk24) return y4; else if constexpr (T == 1 || T == 5) return y2;
                else if constexpr (T == 2) return V(4.f) * (y2 - two * y3 + y4); else return u - V(4.f) * y1 + V(6.f) * y2 - V(4.f) * y3 + y4;
            } else { const V a1 = rA.v, a2 = rB.v, a3 = rC.v;
                if constexpr (T <= GritHP) x = tanh4(x * V(1.4f)) * V(.9f);
                const V v3 = x - z1, v1 = a1 * z0 + a2 * v3, v2 = z1 + a2 * z0 + a3 * v3;
                z0 = two * v1 - z0; z1 = two * v2 - z1;
                if constexpr (T <= GritHP) { z0 = pickPositive(z0, tanh4(z0), V(1.35f) * tanh4(z0 * V(.74f))); z1 = V(2.5f) * tanh4(z1 * V(.4f)); } // diode-style clipping inside the loop: the scream
                else if constexpr (T == Howl12) { z0 = V(1.1f) * tanh4(z0 * V(.9091f)); z1 = V(2.2f) * tanh4(z1 * V(.4545f)); } // the resonance clips early and hard: it howls instead of whistling
                else z0 = V(4.f) * tanh4(z0 * V(.25f));
                if constexpr (T == 6 || T == 8 || T == Howl12) return v2; else if constexpr (T == 7) return x - k * v1 - v2;
                else if constexpr (T == 9) return v1 * max4(half, k); else return x - k * v1;
            }
        };
        Feed<V> feed(notes, per);
        for (int i = 0; i < n; ++i) {
            const V x = feed.in(notes.lay([&](const Note& q, int side) { return (side ? q.r : q.l)[i]; })); V x1 = half * (last + x), x2 = x; last = x; if (c.clean) twice.up(x, x1, x2);
            const V p = tick(x1), q = tick(x2); notes.out(low(feed.out((c.clean ? twice.down(p, q) : p + q) * rMake.v)), i); rDrive.next(); rComp.next(); rK.next(); rMake.next(); rA.next(); rB.next(); rC.next(); if constexpr (T == Acid24) { e1.next(); e2.next(); e3.next(); }
        }
        feed.end(notes); notes.end(); if (low.on) { set(low.z0, f.low[0]); set(low.z1, f.low[1]); } if (c.clean) for (int k = 0; k < 15; ++k) set(twice.s[k], f.halves[k]);
        set(z0, f.z[0]); set(z1, f.z[1]); set(z2, f.z[2]); set(z3, f.z[3]); set(bite.z4, f.z[4]); set(bite.x0, f.bent[0]); set(bite.a0, f.bent[1]); set(last, f.last); if constexpr (T == Acid24) set(zh, f.vz[0]);
    }
    // No filter at all (1.18): only Hi-pass is left.
    template <class V> static void pass(const Note* a, int count, int n, float cut) {
        const Notes<V> notes(a, count); Filter& f = *a->f; notes.begin(); auto low = notes.lowCut(cut); auto set = [&](V x, float* to) { notes.set(x, to); };
        if (low.on) { for (int i = 0; i < n; ++i) notes.out(low(notes.lay([&](const Note& q, int side) { return (side ? q.r : q.l)[i]; })), i); set(low.z0, f.low[0]); set(low.z1, f.low[1]); }
        notes.end();
    }
    // The Vowel filters: the same drive as the others, then five band-pass state-variable filters side by side, one per formant.
    template <class V> static void goVowel(const Note* a, int count, int n, float cut) {
        const Notes<V> notes(a, count); const Coef& c = *a->c; Filter& f = *a->f; notes.begin(); const float per = 1.f / n; using Ramp = typename Notes<V>::Ramp;
        auto get = [&](const float* x) { return notes.get(x); }; auto set = [&](V x, float* to) { notes.set(x, to); }; auto low = notes.lowCut(cut);
        Ramp rDrive = notes.ramp(&Coef::drive, 1, per), rMake = notes.ramp(&Coef::makeup, .5f, per), a1[kFormants], a2[kFormants], a3[kFormants], gain[kFormants];
        for (int k = 0; k < kFormants; ++k) { a1[k] = notes.ramp(&Coef::va1, k, per); a2[k] = notes.ramp(&Coef::va2, k, per); a3[k] = notes.ramp(&Coef::va3, k, per); gain[k] = notes.ramp(&Coef::vg, k, per); }
        const V half(.5f), two(2.f); Bend<V> bite{c.shape, c.clean, V(c.dcA), V(c.hiA), get(f.z[4]), get(f.bent[0]), get(f.bent[1])}; Twice<V> twice; if (c.clean) for (int k = 0; k < 15; ++k) twice.s[k] = get(f.halves[k]);
        V last = get(f.last), s0[kFormants] = {V(0.f), V(0.f), V(0.f), V(0.f), V(0.f)}, s1[kFormants] = {V(0.f), V(0.f), V(0.f), V(0.f), V(0.f)};
        for (int k = 0; k < kFormants; ++k) { s0[k] = get(f.vz[2 * k]); s1[k] = get(f.vz[2 * k + 1]); }
        auto tick = [&](V x) {
            x = bite(x * rDrive.v);
            V y(0.f);
            for (int k = 0; k < kFormants; ++k) { const V v3 = x - s1[k], v1 = a1[k].v * s0[k] + a2[k].v * v3, v2 = s1[k] + a2[k].v * s0[k] + a3[k].v * v3; s0[k] = two * v1 - s0[k]; s1[k] = two * v2 - s1[k]; y = y + gain[k].v * v1; }
            return y;
        };
        Feed<V> feed(notes, per);
        for (int i = 0; i < n; ++i) {
            const V x = feed.in(notes.lay([&](const Note& q, int side) { return (side ? q.r : q.l)[i]; })); V x1 = half * (last + x), x2 = x; last = x; if (c.clean) twice.up(x, x1, x2);
            const V p = tick(x1), q = tick(x2); notes.out(low(feed.out((c.clean ? twice.down(p, q) : p + q) * rMake.v)), i); rDrive.next(); rMake.next(); for (int k = 0; k < kFormants; ++k) { a1[k].next(); a2[k].next(); a3[k].next(); gain[k].next(); }
        }
        feed.end(notes); notes.end(); if (low.on) { set(low.z0, f.low[0]); set(low.z1, f.low[1]); } if (c.clean) for (int k = 0; k < 15; ++k) set(twice.s[k], f.halves[k]);
        for (int k = 0; k < kFormants; ++k) { set(s0[k], f.vz[2 * k]); set(s1[k], f.vz[2 * k + 1]); }
        set(bite.z4, f.z[4]); set(bite.x0, f.bent[0]); set(bite.a0, f.bent[1]); set(last, f.last);
    }
    float z[5][2] = {}, bent[2][2] = {}, halves[15][2] = {}, last[2] = {}, vz[2 * kFormants][2] = {}, low[2][2] = {}, fed[5][2] = {}; Coef was{-1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1};
};

// Every key held in Mono or Legato while the sequencer runs, lowest first. The pattern takes its notes from all of them.
struct HeldKeys { struct Key { int slot; uint32_t age; float cents; }; int n = 0; Key k[48]; };

class alignas(128) Voice { // own cache lines, so cores rendering neighbouring voices do not slow each other
public:
    bool active = false;
    uint32_t age = 0;
    bool struck = false; // the sequencer started a note in this control step
    int key = 0; uint32_t keyAge = 0; bool switched = false; // the held key this note follows: its own, unless a pattern runs through a chord
    bool orphan = false; // its own key was let go, but the pattern goes on with the others
    float loud = 0, lived = 0; // how loud the note is now, its own fading away included, and for how many seconds it has been there: the synth asks when a new note needs the room of an old one (1.17)
    float filterHz = 20000, lowHz = 0, lowShare = 1, lowAmp = 0; bool lowHit = false; uint32_t lowTake = 0; // for the low end's tone (1.16): its pitch, how much of it plays there and not an octave higher, how loud the note is now, whether it started in this step, and which of this voice's starts it is (1.17)

    void start(const VoiceInput& in, uint32_t seed, float glideFromCents, float lock) {
        rng.s = seed * 2654435761u | 1;
        for (int i = 0; i < 8; ++i) rng.bi();
        for (float& d : drift) d = rng.bi();
        subPhase = 0; cur = in; glide = glideTotal = glideFromCents - in.pitchCents; glideHeard = slideRate = 0;
        amp.start(); env.start(); land = 0; filter.reset();
        hpL = hpR = 0; for (int c = 0; c < 2; ++c) edge[c][0] = edge[c][1] = 0; ring.reset(); strikeDue = true; hitNow = 1; attack.clear(); hitDue = true; active = true; first = true; parked = orphan = switched = false; turning = false; known = 0;
        released = false; seqPos = 0; seqAt = -1; seqCents = seqTarget = 0; seqVel = velNow = 1; accent = 1; seqPlaying = false; sung = 0;
        more.s = seed * 1664525u + 1013904223u | 1; for (int i = 0; i < 8; ++i) more.bi();
        for (auto& o : osc) for (int i = 0; i < kMaxUnison; ++i) { o.place[i] = more.bi(); o.drift[i] = .87f * more.bi(); o.level[i] = 0; }
        scatter(lock); loose = lock <= 0; anew = true; tailL = tailR = tickL = tickR = 0; crossing = 0; sweep = -1; hard = push = 0;
        lowLp = lowPow = loud = lived = 0; leaving = leavingOf = 0; cross = Cross(); for (Scan& s : scan) s = Scan(); peakG = -1; solo = soloWas = -1; ins.stop(); dynNow = -1; strokes = 0; strumWait = chokeWait = 0; strumArmed = false; gString = -1; strumVel = 1; strumSweep = scrapeS = 0; palmOver = glideMs = -1; harm = false; stopMul = 1; handReach = 0; handLoose = 1;
    }
    // Where the envelopes are, so that a key played anew in another sound goes on from there (1.17).
    struct Level { float amp = 0, env = 0; };
    Level level() const { return parked ? Level{} : Level{(float)amp.v, (float)env.v}; }
    void goOn(const Level& l) { amp.v = l.amp; env.v = l.env; }
    // The sound changed under a note of a running phrase (1.17, Synth::Change): it goes on, its filters from nothing, or is struck anew if another instrument plays it now.
    void renew(int model) {
        filter.reset(); ring.reset(); first = true; crossing = 0; hpL = hpR = tailL = tailR = tickL = tickR = 0; for (int c = 0; c < 2; ++c) edge[c][0] = edge[c][1] = 0;
        if (!model || !ins.struck || ins.model != model) { ins.stop(); dynNow = -1; strikeDue = true; amp.stage = env.stage = 0; }
    }
    // Mono and legato: this note continues from where another one is, without a click.
    void takeOver(const Voice& o, const VoiceInput& in, uint32_t newAge, bool restart, float lock) {
        const float from = o.pitchNow(); const bool wasReleased = o.released, dead = o.amp.v < 1e-3f; const float g[2] = {o.cur.gainL, o.cur.gainR};
        *this = o; age = newAge; released = false; parked = orphan = switched = false; active = true; turning = false; known = 0; sung = 0;
        cur = in; cur.gainL = g[0]; cur.gainR = g[1]; glide = glideTotal = from - in.pitchCents; hitNow = 1; hitDue = true; if (dead) first = true;
        if (restart || wasReleased) { strikeDue = true; amp.stage = env.stage = 0; seqPos = 0; seqAt = -1; if (lock > 0) { scatter(lock); anew = true; } }
        strumWait = chokeWait = 0; strumArmed = false; strumVel = 1; strumSweep = scrapeS = 0; palmOver = glideMs = -1; harm = false; stopMul = 1; // a note taken over legato is not strummed
    }
    // A guitar performance (1.12, Axechops) says how a note is played: the palm on the string (-1: the Mute knob alone), a harmonic, and how long a slide takes.
    void playAs(float palm, bool harmonic, float slideMs, float stop = 1) { palmOver = palm; harm = harmonic; glideMs = slideMs; stopMul = stop; }
    void handAt(float reach, float loose) { handReach = reach; handLoose = loose; } // where along the string the picking hand is for this stroke, and how far it strays (1.16)
    void scrapeFor(float seconds) { scrapeS = seconds; } // no note: the edge of the pick goes along the string (1.16)
    // The guitars' strum (1.12): the synth tells the note how long to wait for the hand to reach its string, which string that is, and how hard an up stroke plays.
    void strumAt(int samples, int string, float vel, float sweepMs = 0) { strumWait = samples; gString = (int8_t)string; strumVel = vel; strumSweep = sweepMs; }
    void chokeIn(int samples) { chokeWait = std::max(1, samples); } // the hand strums this voice's string again: the string stops when the pick lands
    int onString() const { return gString; }
    ChipNoise chip; // Noise type (1.20)
    float hitNow = 0; static constexpr float kHitTime = .03f, kHitPeak = 3; // Noise hit: what is left of the burst, a new one with every stroke and every key, also a slurred one
    Attack attack; bool hitDue = false; float hitGain = 0; // the Noise types that are a note's first moment (1.24). It goes through a filter of its own, a copy of the note's, and past the loudness envelope's attack: a slow pad still starts at once
    bool hitting() const { return attack.on() && attack.let > 1e-4f; }
    bool parked = false; // still held by the player, silent because a newer note has taken over
    void wait(uint32_t newAge) { active = parked = true; released = orphan = false; age = newAge; } // held, for the pattern to use
    void release() { released = true; orphan = false; amp.stage = env.stage = 2; }
    bool releasing() const { return released || leavingOf > 0; }
    bool striking() const { return strikeDue; } // its note is about to start
    // What a pattern plays in this voice now (1.22), for the piano roll: false between two notes. `plays` counts the notes it has begun.
    uint32_t plays = 0;
    bool patternNow(float& cents, float& gain, bool& tied) const { cents = cur.pitchCents + seqTarget; gain = seqVel; tied = sliding; return active && !parked && !releasing() && amp.stage != 2; }
    int stepNow(int len) const { return active && !parked && seqPlaying && !releasing() && seqAt >= 0 ? (int)(seqAt % len) : -1; } // the step of the pattern that it plays, or -1
    float filterNow() const { return active && !parked ? cutoffNow : 0; } // where its filter is, in Hz, or 0 while it is silent
    bool young() const { return lived < .05f || (!released && amp.stage == 0); } // still on its way up
    void leave(int samples) { leaving = leavingOf = std::max(1, samples); parked = orphan = false; gString = -1; } // its place is taken: it goes on as it is and fades out, whatever its release says
    float pitchNow() const { return cur.pitchCents + glide; }

    // Moves the pattern on by n samples. Call before begin(). `held` is null when only this note's own key counts.
    void advance(int n, const Patch& p, const HeldKeys* held) { struck = false; if (!releasing()) sequence(n, p, held); }
    // The followed key changed: keeps the pitch where it was, so slides and glides start from there.
    void shifted(float cents) { (seqAt == 0 ? glide : seqCents) += cents; glideTotal = glide; switched = false; }
    // The arpeggiator ties into this note: it slides from `cents` away in 22 ms, as a sequencer slide does, whatever the glide time.
    void arrive() { glide = glideTotal = 0; } // no glide into this note
    void slideFrom(float cents) { glide = 0; seqCents = cents; seqTarget = 0; sliding = true; }

    // One control step of at most kStep stereo samples, in three stages so notes can share the filter.
    struct Work { alignas(16) float l[kStep], r[kStep], oldL[kStep], oldR[kStep], hitL[kStep], hitR[kStep]; Filter::Coef c; bool hit; };
    static constexpr int kTogether = 4; // so many notes share it
    static Filter::Note filtered(Voice& v, Work& w) { return {&v.filter, &w.c, w.l, w.r}; }

    // `in` is where the host values should be at the end.
    void begin(Work& w, int n, const VoiceInput& in, const Patch& p) {
        const float* v = p.v;
        const float dt = n / (float)p.sr;
        seam = !first && p.clean && (lists != p.lists || solo != soloWas); lists = p.lists; soloWas = solo; // another wave or filter under a held note (1.17): where the old sound stops and the new one goes on, the step between them slides away instead of clicking
        if (struck) sung = 0; sung += dt; const float swell = v[LFade] > 0 ? std::min(1.f, sung * 1000 / v[LFade]) : 1, fade = swell * swell * (3 - 2 * swell); // LFO 1 comes in over each note, a new one in Legato too

        // pitch
        { const float gl = glideMs > 0 ? glideMs : v[Glide] > .5f ? v[Glide] : 0; const bool gtr = familyOf((int)v[InsModel]) == FamGuitar; // a performance's slide has its own time
          if (gl <= 0) glide = 0; else if (gtr) { const float step = std::fabs(glideTotal) * dt * 1000 / gl; glide = glide > 0 ? std::max(0.f, glide - step) : std::min(0.f, glide + step); } else glide *= std::exp(-3.f * dt / (gl * .001f));
          slideRate = gtr && gl > 0 && std::fabs(glide) > .5f ? std::fabs(glideTotal) / gl * 10 : 0; glideHeard = gtr ? std::round(glide / 100) * 100 : glide; } // a guitarist's finger moves at one speed and the note goes fret by fret; a synth glides
        for (float& d : drift) { d += (rng.bi() * 1.2f - d) * std::min(1.f, dt * 1.5f); }
        bool fresh = false; if (struck) { if (v[UPhase] > 0) { scatter(v[UPhase]); anew = fresh = true; } else if (amp.v < .5) loose = fresh = true; }
        if (struck) { hitNow = 1; hitDue = true; } if (v[SeqOn] > .5f) strikeDue = struck;
        if (env.stage == 0 && p.fa >= 1) { env.v = 1; env.stage = 1; land = 1; } // no attack: the filter is open from the first sample
        seqCents += (seqTarget - seqCents) * (sliding ? std::min(1.f, dt / .022f) : 1.f);
        const float ev = (float)env.v, bent = 100 * v[PEnv] * (p.leaning ? ev : (float)land), base = in.pitchCents + glideHeard + seqCents + bent + p.bendCents + p.modCents + p.lfo * (v[LPitch] * fade + p.vibratoCents) + p.wheelCents;
        noteHz = (float)freq(base); const double f1 = freq(base + p.modOsc[0] + 1200 * (v[O1Oct] - 2) + drift[0] * v[Drift] * 8) / p.sr;
        const double incS = std::min(.45, f1 * .5); if (v[LowEnd] > 0) { const float low = in.pitchCents + seqTarget - 1200 * v[LowNote], up = low < 2280 ? std::ceil((2280 - low) / 1200) : 0; lowHz = (float)freq(base - 1200 * (v[LowNote] - up)); // the low end's tone: never under a low B, where it plays an octave higher
            lowShare = p.clean && up <= 0 && v[LowNote] > .5f && v[InsModel] < .5f ? std::sqrt(std::clamp((low - 2280) / 920, 0.f, 1.f)) : 1; } // From there to a low G sharp the higher tone hands over to it bit by bit. At once, as until 1.16, C and D had 3 dB less than A on speakers that end at 45 Hz, and an 808 had 12
        const float only = solo >= 0 ? soloGain(p) : 1; const float gs = v[SubLevel] * .6f * (solo < 0 ? 1.f : solo == kOscs ? only : 0.f), ga = v[NoiseKind] >= Attack::Breath ? v[NoiseLevel] : 0.f, gn = ga > 0 ? 0.f : v[NoiseLevel] * .35f * p.hiss;

        // unison stacks, rendered four voices at a time into l and r
        if (v[UDrift] > 0) { Osc& o = osc[wander / 16 % kOscs]; float& d = o.drift[wander & 15]; ++wander; d += (more.bi() * 13.7f - d) * (612.f / (float)p.sr); } // one voice per control step keeps this free
        const float focus = v[UFollow] > 0 ? std::exp2(std::clamp((base - 6000) * (1 / 2400.f), -2.f, .4f) * v[UFollow]) : 1.f;
        if (loose) { const bool struckBody = p.body && p.body->modes && v[MMode] > .5f && v[MAmount] * v[MBody] > 0 && v[MStrike] > 0; evenStart(p, base, f1, focus, struckBody ? std::clamp(in.velocity * velNow, .05f, 1.f) : -1); loose = false; anew = true; }
        if (anew) { onEdge(p); anew = false; }
        float *l = w.l, *r = w.r, *outL = l, *outR = r; std::fill(l, l + n, 0.f); std::fill(r, r + n, 0.f); alignas(16) float sharpL[kStep] = {}, sharpR[kStep] = {}; bool sharp = false;
        for (Scan& s : scan) s.done = false;
        for (int o = 0; o < kOscs; ++o) {
            const OscParams& q = kOsc[o]; if (v[q.level] <= 0) continue;
            if (o == 0 && v[InsModel] >= .5f) { playModel(p, base, in, outL, outR, n); continue; } // a real instrument in place of Osc 1 (1.11)
            if (solo >= 0 && solo != o) continue; // Rotate: another oscillator's turn (1.23)
            const int w = (int)v[q.wave]; Form form; float gain, pw = .5f, f = (float)f1;
            if (o == 0) { form = w == 0 ? Saw : w == 1 ? Pulse : w == 2 ? Tri : Table; gain = w == 1 ? .8f : w == 2 ? 1.2f : 1.f; }
            else {
                form = w == 0 ? Saw : w == 1 ? Pulse : w == 2 ? Tri : w == 3 ? Sine : Table; gain = w == 2 ? 1.3f : w == 3 ? 1.2f : 1.f;
                f = (float)(freq(base + p.modOsc[o] + 1200 * (v[q.oct] - 2) + 100 * std::round(v[q.semi]) + v[q.fine] + drift[o - 1 ? 0 : 1] * v[Drift] * (o == 1 ? 12 : -10)) / p.sr);
                pw = (float)std::clamp(v[q.pw] * .01 + .45 * p.lfo * fade * v[LPwm] + p.modPw, .03, .97);
            }
            if (v[q.invert] > .5f) gain = -gain; gain *= only;
            const float det = detuneCurve(v[q.detune]) * focus, wobble = v[UDrift] * .0081f, sep = v[q.sep]; const bool edge = form == Saw || form == Pulse; float *l = edge ? sharpL : outL, *r = edge ? sharpR : outR; sharp |= edge;
            Stack own; const Stack& stack = stackOf(p, o, own); const WaveRef ref = refOf(p, o, w, ev, n);
            if (const int mode = (int)v[CrossMode]; mode && o == 1) { crossed(p, mode, ev, stack, form, gain, pw, f, (float)f1, det, wobble, sep, ref, l, r, n); continue; } // 1.23
            if (sep <= 0) render(osc[o], 0, stack, form, gain, gain, pw, f, det, wobble, ref, l, r, n);
            else { // separate: the left keeps its copy, the right turns towards a second one, a few cents apart
                const float turn = sep * 1.5707963f, apart = .0046f * sep;
                render(osc[o], 0, stack, form, gain, gain * std::cos(turn), pw, f * (1 - apart), det, wobble, ref, l, r, n);
                render(osc[o], 1, stack, form, 0, gain * std::sin(turn), 1 - pw, f * (1 + apart), det, wobble, ref, l, r, n);
            }
            if (o == 0 && w < kDrawn1) { // drawn waves stay as drawn
                const float hpStack = 1 - std::exp(-6.2832f * (float)std::min(.4, f1) * .7f);
                float a = hpL, b = hpR; for (int i = 0; i < n; ++i) { a += (l[i] - a) * hpStack; b += (r[i] - b) * hpStack; l[i] -= a; r[i] -= b; } hpL = a; hpR = b;
            }
        }
        if (sharp || edge[0][0] != 0 || edge[1][0] != 0) for (int i = 0; i < n; ++i) { // smoothing the jumps also dulls the top a little: this gives it back
            l[i] += 1.21f * edge[0][0] - .105f * (sharpL[i] + edge[0][1]); edge[0][1] = edge[0][0]; edge[0][0] = sharpL[i];
            r[i] += 1.21f * edge[1][0] - .105f * (sharpR[i] + edge[1][1]); edge[1][1] = edge[1][0]; edge[1][0] = sharpR[i]; }
        if (fresh || seam) { tickL = tailL - l[0]; tickR = tailR - r[0]; } // a pattern's next note starts its waves anew: what is left of the old one slides away within a millisecond
        if (tickL != 0 || tickR != 0) { const float fade = std::exp(-1 / (.0008f * (float)p.sr)); for (int i = 0; i < n; ++i) { l[i] += tickL; r[i] += tickR; tickL *= fade; tickR *= fade; } if (std::fabs(tickL) + std::fabs(tickR) < 1e-5f) tickL = tickR = 0; }
        tailL = l[n - 1]; tailR = r[n - 1];

        // filter
        const bool acid = (int)v[FType] == Filter::Acid24; // there Velocity is a 303's Accent: notes and steps harder than usual go through its own circuit, softer ones close the filter as on the others
        hard = acid ? std::clamp(in.step >= 0 ? in.step : seqPlaying ? 2.5f * (accent - 1) : 5 * (in.velocity - .8f), 0.f, 1.f) : 0; // where a pattern plays its steps are the accents, not how hard the key was hit
        if (sweep < 0) sweep = p.charge;
        const float oct = v[FEnv] * (acid ? std::min(accent, 1.f) : accent) * ev * 8 + v[FKey] * (base - bent - 6000) / 1200 + 4 * p.filterLfo * (v[FLfo] < .5f ? fade : 1) * v[LFilter] + p.modOct + p.wheelOct + 4 * std::clamp(in.modX, -1.f, 1.f) + 6 * v[VelFilter] * (acid ? std::min(in.velocity - .78f, 0.f) : in.velocity - .78f) + (acid ? kSweepOct * sweepNow(v[VelFilter] * v[VelFilter] * hard * ev, Filter::acidPot(std::clamp(v[Reso], 0.f, 1.f)), 1000 * dt) : 0);
        const float hz = v[Cutoff] * std::exp2(std::clamp(oct, -12.f, 12.f)); filterHz = (int)v[FType] == Filter::Off || (int)v[FType] == Filter::PolyHP || (int)v[FType] == Filter::GritHP ? 20000.f : hz;
        const float res = std::clamp(v[Reso] + std::clamp(in.modY, -1.f, 1.f), 0.f, 1.f);
        if (first) { cutoffNow = hz; first = false; }
        cutoffNow = std::sqrt(cutoffNow * std::clamp(hz, 10.f, 30000.f)); // half-way each step, in octaves
        w.c = Filter::prepare((int)v[FType], cutoffNow, res, v[FDrive], p.sr, (int)v[FDriveType], noteHz, p.clean); if (const float back = v[FFeed]; back > 0) w.c.feed = back * ((int)v[FType] == Filter::Acid24 ? .4f : kFeedMost);
        if (gs <= 0 && gn <= 0 && res > .7f && p.clean && v[O1Level] <= 0 && v[O2Level] <= 0 && v[O3Level] <= 0) { // every source turned down (1.17): a real filter rings by itself at full resonance. Ours gets a push at the note's start, as long as a wave of its own (none for a key in Legato: it rings already), and a breath of hiss for a resonance that is turned up later
            float nudge = .35f * std::exp(-6.2832f * cutoffNow * lived); const float fall = std::exp(-6.2832f * cutoffNow / (float)p.sr); for (int i = 0; i < n; ++i, nudge *= fall) { const float x = nudge + 1e-5f * rng.bi(); l[i] += x; r[i] += x; } }
        if (gs <= 0 && gn <= 0) for (int i = 0; i < n; ++i) step(subPhase, incS);
        else { const int kind = (int)v[NoiseKind]; const float chipStep = (float)std::min(16., f1 * (kind == 1 ? 32 : ChipNoise::kLoop)); const float hits = v[NoiseHit], hitFall = std::exp(-1 / (kHitTime * (float)p.sr)); for (int i = 0; i < n; ++i) { // Noise hit (1.18): the noise falls away after each stroke
            float m = 0;
            if (gs > 0) m += gs * pulse(subPhase, incS, .5);
            step(subPhase, incS);
            if (gn > 0) { m += gn * (hits > 0 ? 1 - hits + hits * kHitPeak * hitNow : 1) * (kind ? chip.next(kind, chipStep) : rng.bi()); hitNow *= hitFall; }
            l[i] += m; r[i] += m;
        } }
        if (hitDue && ga > 0) { if (!attack.on()) { hitFilter.reset(); hitGain = ga; } attack.strike((int)v[NoiseKind], in.velocity * velNow, std::exp2(-2.6f * v[NoiseHit]), f1, (float)p.sr); } hitDue = false;
        if (attack.on()) { attack.render(w.hitL, w.hitR, l, r, n, f1, v[NoiseHit], hitGain, ga, (float)p.sr, [&] { return rng.bi(); }); hitGain = ga; w.hit = true; } else w.hit = false;
        if (p.hp > 0 && v[HpReso] > 0) peak(l, r, n, p.hp, v[HpReso]); else peakG = -1;
    }
    // Another filter under a held note (1.17): the old one goes on beside it and makes room within 6 ms, so nothing clicks or jumps.
    void change(Work& w, int n, const Patch& p) {
        if (w.hit) { if (hitFilter.other(w.c)) hitFilter.reset(); const Filter::Note a{&hitFilter, &w.c, w.hitL, w.hitR}; Filter::run(&a, 1, n, p.hp); }
        if (seam && filter.other(w.c)) { before = filter; crossingOf = crossing = std::max(1, (int)(.006 * p.sr)); }
        if (crossing) { std::copy(w.l, w.l + n, w.oldL); std::copy(w.r, w.r + n, w.oldR); const Filter::Coef c = before.used(); const Filter::Note a{&before, &c, w.oldL, w.oldR}; Filter::run(&a, 1, n, p.hp); }
    }
    // Low cut, loudness, envelopes. The synth goes to L and R, the body it plays in Morph to BL and BR. Returns whether there was one.
    bool finish(Work& w, float* L, float* R, float* BL, float* BR, int n, const VoiceInput& in, const Patch& p) {
        const float* v = p.v;
        const float k = 1.f / n;
        for (int i = 0; crossing > 0 && i < n; ++i) { const float x = (float)--crossing / crossingOf, old = x * x * (3 - 2 * x); w.l[i] += (w.oldL[i] - w.l[i]) * old; w.r[i] += (w.oldR[i] - w.r[i]) * old; }
        float out0 = 1, out1 = 1; if (leavingOf) { auto at = [&](int left) { const float x = (float)left / leavingOf; return x * x * (3 - 2 * x); }; out0 = at(leaving); leaving = std::max(0, leaving - n); out1 = at(leaving); }
        const float g0[2] = {cur.gainL * p.swell[0][0] * out0, cur.gainR * p.swell[1][0] * out0}, g1[2] = {in.gainL * p.swell[0][1] * out1, in.gainR * p.swell[1][1] * out1};
        const float vel0 = velNow; velNow += (seqVel - velNow) * .5f; float last = 0;
        // Morph goes from the synth to the instrument: the synth steps back as the body comes forward, at equal power
        const float morph = v[MMode] > .5f ? v[MAmount] * v[MBody] : 0; const bool hasBody = p.body && p.body->modes && morph > 0; alignas(16) float drive[kStep]; if (strikeDue) snap = 1; const float s0 = snap * p.punch, s1 = (snap *= std::exp(-n / (.028f * (float)p.sr))) * p.punch, keep = hasBody ? std::cos(1.5707963f * morph) : 1;
        const double rose = env.v; const bool rising = env.stage == 0; const float fd = p.fd + (std::max(p.fd, p.fdHard) - p.fd) * hard, push0 = push, push1 = push = v[VelFilter] * (2.4f - .45f * v[VelFilter]) * hard * (float)env.v; // an accent is short and loud (the Acid filter): with what a pattern's accented step gets anyway, 6 dB at its start with the knob in the middle, as on a 303 at three quarters
        alignas(16) float loudness[kStep] = {}, outL[kStep], outR[kStep]; for (int i = 0; i < n; ++i) { env.next(p.fa, fd, v[FSus], p.fr, p.bends[0], p.bends[1]); loudness[i] = amp.next(p.aa, p.ad, v[ASus], p.ar, p.bends[2], p.bends[3]); }
        F4 step = F4::of(1, 2, 3, 4), top(0.f); for (int i = n; i & 3; ++i) w.l[i] = w.r[i] = 0;
        for (int i = 0; i < n; i += 4, step = step + F4(4.f)) { // everything glides from where it was to where it is
            const F4 t = step * F4(k), x = F4::load(w.l + i), y = F4::load(w.r + i), a = F4::load(loudness + i) * (F4(vel0) + F4(velNow - vel0) * t) * (F4(1 + s0) + F4(s1 - s0) * t) * (F4(1 + push0) + F4(push1 - push0) * t), d = F4(.5f) * (x + y) * a;
            a.store(loudness + i); d.store(drive + i); top = max4(top, abs4(d)); (x * a * F4(keep) * (F4(g0[0]) + F4(g1[0] - g0[0]) * t)).store(outL + i); (y * a * F4(keep) * (F4(g0[1]) + F4(g1[1] - g0[1]) * t)).store(outR + i);
        }
        if (w.hit) { const float fall = amp.stage == 2 ? 1 - p.ar : 1.f; for (int i = 0; i < n; ++i) { const float t = (i + 1) * k, a = attack.let * (vel0 + (velNow - vel0) * t) * (1 + s0 + (s1 - s0) * t), x = w.hitL[i] * a, y = w.hitR[i] * a; attack.let *= fall; // the stroke: as loud as the note, whatever its envelope does
            drive[i] += .5f * (x + y); outL[i] += x * keep * (g0[0] + (g1[0] - g0[0]) * t); outR[i] += y * keep * (g0[1] + (g1[1] - g0[1]) * t); top = max4(top, F4(std::fabs(drive[i]))); } }
        for (int i = 0; i < n; ++i) { L[i] += outL[i]; R[i] += outR[i]; }
        last = loudness[n - 1]; alignas(16) float tops[4]; top.store(tops); float most = std::max({tops[0], tops[1], tops[2], tops[3]}) * keep;
        if (v[PEnv] != 0) land = !rising ? land * std::pow(1 - p.fd, n) : env.stage ? 1 : land + (1 - land) * (env.v - rose) / (1 - rose); // the pitch leaves and comes back at the filter envelope's speed, but always lands on the note
        if (hasBody) { // the note plays a body: every attack strikes it, or its own sound drives it
            alignas(16) float bodyL[kStep] = {}, bodyR[kStep] = {}; if (strikeDue) ring.strike(*p.body, std::clamp(in.velocity * velNow, .05f, 1.f), more, p.sr);
            ring.process(*p.body, drive, bodyL, bodyR, n, noteHz, p.sr, std::sin(1.5707963f * morph), v[MStrike], v[MGrain], (float)amp.v * velNow, amp.stage == 2 ? std::max(.04f, v[ARel] * .0011f) : 99.f, v[MShift], more);
            for (int i = 0; i < n; ++i) { const float t = (i + 1) * k; BL[i] += bodyL[i] * (g0[0] + (g1[0] - g0[0]) * t); BR[i] += bodyR[i] * (g0[1] + (g1[1] - g0[1]) * t); most = std::max(most, .5f * std::fabs(bodyL[i] + bodyR[i])); }
        }
        if (v[LowEnd] > 0 || v[DistFollow] > 0) { lowAmp = last * .5f * (g1[0] + g1[1]) * (v[LowEnd] > 0 && v[InsModel] >= .5f && v[O1Level] > 0 ? std::min(1.5f, std::sqrt(2 * lowPow) / kLowRef) : 1.f); lowHit = strikeDue; lowTake += strikeDue; } // what the low end follows: the note's loudness, and a real instrument's own fading (1.16)
        loud = std::max(loud * (1 - 20.f * n / (float)p.sr), most * (g1[0] + g1[1])); lived += n / (float)p.sr;
        strikeDue = false; cur = in; if (leavingOf && !leaving) active = false;
        if (released && (amp.v < 3e-5f || hushed(p, drive, n)) && !(hasBody && ring.ringing()) && !hitting()) active = false;
        return hasBody;
    }

    float charge() const { return std::max(sweep, 0.f); }

private:
    int leaving = 0, leavingOf = 0; // samples until it is gone, of how many
    // A 303's accent (1.17, the Acid filter): the filter envelope goes through a diode, 47 kilo-ohms and the second half of the resonance pot into a capacitor of 1 uF, and the filter follows the pot's wiper.
    // With little resonance a hard note jumps open; with a lot of it the note swells open; and what the capacitor still holds from the last accent adds to the next one.
    float sweepNow(float drive, float reso, float ms) { // in kilo-ohms, which 1 uF makes milliseconds, and in parts of the envelope's 12 volts, of which the diode keeps .6
        const float a = 100 * reso, c = 100 - a, in = std::max(0.f, drive - .05f); const bool on = in > sweep * 100 / (100 + c);
        const float from = on ? (47 + a) * 100 / (147 + a) : 100, to = on ? in * 100 / (147 + a) : 0;
        sweep += (to - sweep) * (1 - std::exp(-ms / (from + c))); return to + (sweep - to) * from / (from + c);
    }
    static constexpr float kSweepOct = 12.1f; // octaves for the envelope's 12 volts through the wiper's 100 k; through Env Mod's 220 k they are 5.5
    // A piano's string is still under its damper within a second, long before the envelope gets there. When nothing else plays in the voice, it is free for the next note (1.16: until then each note let go
    // held its voice 2.6 seconds longer than it sounded, and fast playing ran out of voices).
    bool hushed(const Patch& p, const float* out, int n) const {
        const float* v = p.v; if (familyOf((int)v[InsModel]) != FamPiano || ins.struck || v[O2Level] + v[O3Level] + v[SubLevel] + v[NoiseLevel] > 0) return false;
        float most = 0; for (int i = 0; i < n; ++i) most = std::max(most, std::fabs(out[i])); return most < 1e-6f;
    }
    // The instrument plays Osc 1's part: at its pitch and level, struck when a note or a step starts. Held instruments (brass, strings,
    // woodwinds) follow how hard the note plays now: the velocity, raised by the mod wheel, times breath and expression, plus the note's
    // own Mod X and Y (FL Studio), brightness (VST3 note expression) or key pressure. The others keep the velocity they were struck with.
    void playModel(const Patch& p, float base, const VoiceInput& in, float* l, float* r, int n) {
        const float* v = p.v; const int model = (int)v[InsModel]; const float vel = std::clamp(in.velocity * velNow, .05f, 1.f);
        float want = vel; if (heldModel(model)) want = std::clamp((vel + (1 - vel) * p.wheel) * p.expr + .5f * std::clamp(in.modX + in.modY, -1.f, 1.f), 0.f, 1.f);
        dynNow = dynNow < 0 ? want : dynNow + (want - dynNow) * std::min(1.f, n / (.02f * (float)p.sr)); // 20 ms: the controllers move it smoothly
        ModelIn m; m.sr = p.sr; m.even = p.clean; m.hz = (float)freq(base + p.modOsc[0] + 1200 * (v[O1Oct] - 2)); m.dyn = dynNow; m.vel = vel; m.up = amp.stage == 2; m.bars = v + Bar1; m.now = p.now; m.first = strikeDue && v[SeqOn] >= .5f ? 0 : p.firstKey; /* every step of a pattern is a key of its own */ m.pedal = p.pedal; m.expr = p.expr; m.mics = (int)v[Mics]; m.ring = v[Ring];
        for (int k = 0; k < 6; ++k) m.k[k] = v[Ins1 + k];
        m.low = v[O1Oct] < 1.5f; m.string = gString; m.tuning = (int8_t)std::lround(p.v[Tuning]); m.vel = std::clamp(vel * strumVel, .05f, 1.f); m.hand = p.hand; m.harm = harm; m.slideRate = slideRate; m.sweep = strumSweep; m.scrape = scrapeS; m.stop = stopMul; m.reach = handReach; m.loose = handLoose; if (palmOver >= 0) m.k[2] = std::max(m.k[2], palmOver);
        if (chokeWait > 0) { chokeWait -= n; if (chokeWait <= 0) { ins.choke(); if (!released) release(); } }
        if (strikeDue) { if (strumWait > 0 && amp.stage != 2) strumArmed = true; else { strumArmed = false; ins.strike(model, m, strokeSeed(model)); } } // a strum reaches this string a little later
        else if (strumArmed) { strumWait -= n; if (strumWait <= 0 || amp.stage == 2) { strumArmed = false; ins.strike(model, m, strokeSeed(model)); } }
        ins.render(l, r, n, m, v[O1Level] * (v[O1Inv] > .5f ? -1.f : 1.f));
        if (v[LowEnd] > 0) { const float a = 1 - std::exp(-6.2832f * 200 / (float)p.sr), b = 1 - std::exp(-1 / (.008f * (float)p.sr)); for (int i = 0; i < n; ++i) { lowLp += (.5f * (l[i] + r[i]) - lowLp) * a; lowPow += (lowLp * lowLp - lowPow) * b; } }
    }
    // What makes this stroke differ from the last one. A guitar rolls again for every stroke (1.16): in a pattern all strokes of a voice had the same dice, so the hand's
    // differences were drawn once and repeated for ever, like Morse code. The first stroke of a note is the one it has always been.
    uint32_t strokeSeed(int model) { return (more.s ^ 0x9E3779B9u) + (familyOf(model) == FamGuitar ? 0x6C8E9CF5u * strokes++ : 0u); }
    // The pattern runs inside each held note, starting when the note starts, so chords play it
    // together and slides from the host still work on top.
    void sequence(int n, const Patch& p, const HeldKeys* held) {
        if (p.v[SeqOn] < .5f) {
            if (seqPlaying) { seqPlaying = false; seqTarget = 0; sliding = false; seqVel = accent = 1; if (amp.stage == 2) amp.stage = env.stage = 0; }
            return;
        }
        seqPlaying = true;
        const int len = std::clamp((int)std::lround(p.v[SeqSteps]), 1, kSeqSteps);
        long at = (long)seqPos; double frac = seqPos - at;
        const double late = p.v[SeqSwing] * .01;             // swing holds back every second step
        if ((at & 1) && frac < late) { --at; frac += 1; }
        const double length = (at & 1) ? 1 - late : 1 + late; if (at & 1) frac -= late;
        const int per = kPerBeat[(int)p.v[SeqRate]], every = kFillBars[(int)p.v[SeqFill]];
        if (every && at != seqAt) seqGrid = p.songBeat >= 0 ? std::lround(p.songBeat * per - (seqPos - at)) : at; // bars are the song's own; without a song they count from the key
        const Step s = filled(p.seq, len, at, seqGrid, per, every), next = filled(p.seq, len, at + 1, seqGrid + 1, per, every);
        if (at != seqAt) {
            const bool tied = s.on && s.slide && seqAt >= 0 && amp.stage != 2;
            seqAt = at; seqPart = 0; seqRolls = s.on && !s.same ? p.strokes() : 1;
            if (tied && s.same) {} else if (s.on) {
                seqTarget = held ? pick(*held, p, s, at % len, len) : 100.f * s.semi; sliding = tied; seqVel = .25f + .9375f * s.vel; accent = 1 + (s.vel - .8f) * 2;
                ++plays; if (!tied) { amp.stage = env.stage = 0; struck = true; }
            } else amp.stage = env.stage = 2;
        } else if (held && (at == 0 || (p.clean && !known)) && s.on && (int)p.v[SeqKeys] < 3 && held->n > 1 && newest(*held) > known && seqPos - at < .03 * p.bpm / 60 * kPerBeat[(int)p.v[SeqRate]]) {
            turning = false; sliding = false; seqTarget = pick(*held, p, s, 0, len); // fingers never land together: the chord's first note settles within 30 ms. In Legato a new chord takes a step that has just begun in the same way (1.17), or its first note came twice
        } else if (const int part = std::min(seqRolls - 1, (int)(frac / length * seqRolls)); part > seqPart) { ++plays; seqPart = part; sliding = false; amp.stage = env.stage = 0; struck = true; } // a roll: struck again within its step
        else if (s.on && !(next.on && next.slide && seqPart == seqRolls - 1) && (frac - length * seqPart / seqRolls) * seqRolls > length * p.v[SeqGate] * .01) amp.stage = env.stage = 2;
        seqPos += n * p.bpm / 60 * kPerBeat[(int)p.v[SeqRate]] / p.sr;
    }
    const Stack& stackOf(const Patch& p, int o, Stack& own) const { const int chord = (int)p.v[kOsc[o].stack]; return chord < kKeyStacks ? *p.stack[o] : inKey(*p.stack[o], chord, (int)std::lround(seqTarget / 100), own); } // the step decides which chord the key has there
    static uint32_t newest(const HeldKeys& h) { uint32_t a = 0; for (int i = 0; i < h.n; ++i) a = std::max(a, h.k[i].age); return a; }
    void follow(const HeldKeys::Key& k) { if (key != k.slot || keyAge != k.age) { key = k.slot; keyAge = k.age; switched = true; } }
    // Chooses the held key for step i and returns the distance to play from it, in cents.
    // Steps at 0 or whole octaves take turns through the keys. Steps with a pitch of their own count from the
    // lowest key and land on the chord's nearest note, so the pattern keeps its shape in any harmony.
    float pick(const HeldKeys& h, const Patch& p, const Step& s, int i, int len) {
        const float own = 100.f * s.semi; const uint32_t last = known; known = newest(h);
        if (h.n == 1) { follow(h.k[0]); turning = true; turn = h.k[0]; return own; }
        const bool fit = p.v[SeqFit] > .5f;
        if (fit && s.semi % 12) {
            bool chord = false; for (int j = 1; j < h.n; ++j) { const float d = (h.k[j].cents - h.k[0].cents) / 1200; chord |= (std::fabs(d - std::round(d)) > .025f); }
            known = last; if (!chord) { follow(h.k[0]); return own; } // one note in several octaves: nothing to fit to
            const float want = h.k[0].cents + own; float best = 1e9f, at = 0; int who = 0;
            for (int j = 0; j < h.n; ++j) for (int up = -1; up <= 1; ++up) {
                const float octaves = 1200 * (std::round((want - h.k[j].cents) / 1200) + up), off = h.k[j].cents + octaves - want, size = std::fabs(off);
                if (size < best - 1 || (size < best + 1 && off * own > 0)) { best = size; at = octaves; who = j; } // in a draw, the one further along
            }
            follow(h.k[who]); return at;
        }
        if (i == 0) { // each pass starts with the same key, as long as the pattern has a turn for every key
            int turns = 0; for (int j = 0; j < len; ++j) turns += p.seq[j].on && !(fit && p.seq[j].semi % 12); if (turns >= h.n && p.v[SeqKeys] < 4) turning = false;
        }
        int at = -1, n = h.n, fresh = 0, who = 0; for (int j = 0; j < n; ++j) { if (turning && h.k[j].age == turn.age) at = j; if (h.k[j].age > last) { ++fresh; who = j; } }
        auto above = [&] { if (at >= 0) return at + 1; int j = 0; while (j < n && h.k[j].cents <= turn.cents) ++j; return j; }; // n when there is none
        auto below = [&] { if (at >= 0) return at - 1; int j = n - 1; while (j >= 0 && h.k[j].cents >= turn.cents) --j; return j; }; // -1 when there is none
        int next = 0; const int order = (int)p.v[SeqKeys];
        if (n == 2 && fresh == 1 && last) next = who; // a line played with overlapping keys: the new one takes the next step
        else if (order == 1) { next = turning ? below() : n - 1; if (next < 0) next = n - 1; }
        else if (order == 2) {
            if (!turning) way = 1; else if (way > 0) { next = above(); if (next >= n) { way = -1; next = std::max(0, below()); } } else { next = below(); if (next < 0) { way = 1; next = std::min(n - 1, above()); } }
        } else if (order == 3) {
            int oldest = 0; next = -1; for (int j = 0; j < n; ++j) { if (h.k[j].age < h.k[oldest].age) oldest = j; if (turning && h.k[j].age > turn.age && (next < 0 || h.k[j].age < h.k[next].age)) next = j; }
            if (next < 0) next = oldest;
        } else if (order == 4) { next = std::min(n - 1, (int)((.5f + .5f * more.bi()) * n)); if (turning && next == at) next = (next + 1) % n; }
        else { next = turning ? above() : 0; if (next >= n) next = 0; }
        turning = true; turn = h.k[next]; follow(h.k[next]); return own;
    }
    static double freq(float cents) { return 440.0 * std::exp2((cents - 6900) / 1200.0); }
    static void step(double& p, double inc) { p += inc; if (p >= 1) p -= 1; }
    static float blep(double p, double dt) { // smooths the jump at p = 0
        if (p < dt) { const double t = p / dt; return float(t + t - t * t - 1); }
        if (p > 1 - dt) { const double t = (p - 1) / dt; return float(t * t + t + t + 1); }
        return 0;
    }
    static float pulse(double p, double dt, double w) {
        double q = p - w; if (q < 0) q += 1;
        return (p < w ? 1.f : -1.f) + blep(p, dt) - blep(q, dt) - float(2 * w - 1); // centred, so width changes do not thump
    }

    struct Osc { alignas(16) uint32_t phase[2][kMaxUnison]; float place[kMaxUnison], drift[kMaxUnison]; uint8_t level[kMaxUnison]; }; // phase: a full cycle is 2^32, so it wraps by itself; the second set is the right side of a separated oscillator
    enum Form { Saw, Pulse, Tri, Sine, Table };

    // Start phases: free at 0, the same on every note at 1.
    void scatter(float lock) { if (lock > 0) subPhase = 0; for (auto& o : osc) for (auto& side : o.phase) for (uint32_t& ph : side) ph = 0x80000000u + (uint32_t)(int32_t)(more.bi() * (1 - lock) * 2147483392.f); }

    // A Punch Saw begins each note with its jump, whatever Phase lock says about its other voices (1.18): the note is there from its first sample. The plain waves come to theirs half a cycle later, on a low A after 9 ms.
    bool anew = true; // the waves have just got new places
    void onEdge(const Patch& p) { for (int o = 0; o < kOscs; ++o) if ((int)p.v[kOsc[o].wave] == (o ? kPunch2 : kPunch1)) for (auto& side : osc[o].phase) { if (p.v[UPhase] >= 1) for (uint32_t& ph : side) ph = 0; else side[0] = 0; } }

    // Free start phases, but not just any. Voices at random phases can cancel each other for a whole note, which makes one note
    // thin and the next one loud. Here the phases follow a curve over the detuned voices, which spreads them out evenly, and of
    // six such spreads the one is taken whose low harmonics start, and stay for a tenth of a second, closest to their normal
    // loudness, all three oscillators together. Notes of the same pitch in different octaves meet at shared harmonics.
    // `hard` is how hard a Morph body is struck with this note, or -1: the synth's fundamental then starts a fifth of a cycle beside
    // the body's, so the two never cancel either.
    void evenStart(const Patch& p, float base, double f1, float focus, float hard) {
        const float* v = p.v; constexpr int kH = 5, kT = 3, kM = 8, kClasses = 5, kTries = 6; static const float when[kT] = {0, .05f, .12f}; static constexpr float tau = 6.2831853f;
        struct Cf { float r = 0, i = 0; }; auto mul = [](Cf a, Cf b) { return Cf{a.r * b.r - a.i * b.i, a.r * b.i + a.i * b.r}; }; auto turn = [](float cycles) { const float a = tau * (cycles - std::floor(cycles)); return Cf{std::cos(a), std::sin(a)}; };
        struct Part { int o, copy, form, n; float left, right, det; double f; float pw; int semi; } part[kOscs * 2]; int parts = 0, low = 999;
        for (int o = 0; o < kOscs; ++o) {
            const OscParams& q = kOsc[o]; for (auto& side : osc[o].phase) for (uint32_t& ph : side) ph = (uint32_t)(int32_t)(more.bi() * 2147483392.f);
            if (v[q.level] <= 0 || (o == 0 && v[InsModel] >= .5f)) continue;
            const int w = (int)v[q.wave]; Part a; a.o = o; a.copy = 0; a.form = o == 0 ? (w == 0 ? Saw : w == 1 ? Pulse : w == 2 ? Tri : Table) : (w == 0 ? Saw : w == 1 ? Pulse : w == 2 ? Tri : w == 3 ? Sine : Table);
            a.n = std::min(p.stack[o]->n, kMaxUnison); a.semi = 12 * ((int)v[q.oct] - 2) + (q.semi >= 0 ? (int)std::lround(v[q.semi]) : 0); a.pw = q.pw >= 0 ? std::clamp(v[q.pw] * .01f, .03f, .97f) : .5f; a.det = detuneCurve(v[q.detune]) * focus;
            a.f = o == 0 ? f1 * p.sr : freq(base + p.modOsc[o] + 100 * a.semi + v[q.fine] + drift[o - 1 ? 0 : 1] * v[Drift] * (o == 1 ? 12 : -10)); const float g = (v[q.invert] > .5f ? -1.f : 1.f) * (o == 0 ? (w == 1 ? .8f : w == 2 ? 1.2f : 1.f) : w == 2 ? 1.3f : w == 3 ? 1.2f : 1.f), sep = v[q.sep];
            a.left = g; a.right = sep > 0 ? g * std::cos(sep * 1.5707963f) : g; low = std::min(low, a.semi); part[parts++] = a;
            if (sep > 0) { a.copy = 1; a.left = 0; a.right = g * std::sin(sep * 1.5707963f); a.pw = 1 - a.pw; a.f *= 1 + .0092 * sep; part[parts++] = a; }
        }
        Cf sum[kClasses][kT][kM + 1][2]; float normal[kClasses][kM + 1] = {}; int tone[kClasses], tones = 0; const double root = 440 * std::exp2((base - 6900) / 1200 + low / 12.);
        float rel[kOscs * 2][kMaxUnison]; const double key = 440 * std::exp2((base - 6900) / 1200);
        for (int k = 0; k < parts; ++k) {
            const Part& a = part[k]; Stack own; const Stack& s = stackOf(p, a.o, own); Osc& o = osc[a.o]; Cf drift_[kT][kMaxUnison], shape[kH + 1]; int cls[kMaxUnison], mult[kMaxUnison]; float gl[kMaxUnison], gr[kMaxUnison];
            for (int h = 1; h <= kH; ++h) { // what each wave's harmonics look like next to a saw's
                Cf c{0, 1.f / h}; if (a.form == Pulse) { const Cf e = turn(-h * a.pw); c = mul(c, {e.r - 1, e.i}); } else if (a.form == Tri) c = h & 1 ? Cf{-1.2732f / (h * h), 0} : Cf{}; else if (a.form == Sine) c = h == 1 ? Cf{0, -1.5708f} : Cf{};
                if (a.o == 0 && a.form != Table) { const float d = h * h + .49f; c = mul(c, {h * h / d, .7f * h / d}); } shape[h] = c; }
            for (int i = 0; i < a.n; ++i) {
                const int semi = a.semi - low + (int)std::lround(s.semi[i]), oct = semi >= 0 ? semi / 12 : 0, note = ((semi % 12) + 12) % 12; int c = 0; while (c < tones && tone[c] != note) ++c; if (c == tones) { if (tones < kClasses) tone[tones++] = note; else c = 0; }
                cls[i] = c; mult[i] = 1 << std::min(oct, 4); gl[i] = s.gl[i] * a.left; gr[i] = s.gr[i] * a.right;
                const double sp = s.random ? (i == 0 && (a.n & 1) ? 0 : o.place[i] * .11) : s.spread[i], hz = a.f * s.ratio[i] * (1 + sp * a.det), want = root * std::exp2(semi / 12.); rel[k][i] = (float)(want / key); for (int t = 0; t < kT; ++t) drift_[t][i] = turn((float)((hz - want) * when[t]));
                for (int h = 1; h <= kH; ++h) if (h * mult[i] <= kM) normal[c][h * mult[i]] += (gl[i] * gl[i] + gr[i] * gr[i]) * (shape[h].r * shape[h].r + shape[h].i * shape[h].i);
            }
            float best = 1e30f; Cf keep[kClasses][kT][kM + 1][2]; uint32_t ph[kMaxUnison], bestPh[kMaxUnison] = {}; const int pairs = a.n / 2, odd = a.n & 1;
            for (int attempt = 0; attempt < kTries; ++attempt) {
                Cf now[kClasses][kT][kM + 1][2]; std::memcpy(now, sum, sizeof now); const float vertex = a.n * (.5f + .5f * more.bi()), way2 = more.bi() < 0 ? -1.f : 1.f, all = .5f * more.bi();
                for (int i = 0; i < a.n; ++i) {
                    const float rank = (float)(odd && !i ? pairs : odd && i <= pairs ? i - 1 : i) + vertex; float at = all + way2 * rank * rank / (2 * a.n) + (a.n > 1 ? .05f * more.bi() : 0); at -= std::floor(at); ph[i] = (uint32_t)(at * 4294967040.); const Cf z = turn(at);
                    for (int t = 0; t < kT; ++t) { const Cf one = mul(z, drift_[t][i]); Cf e = one; for (int h = 1; h <= kH; ++h, e = mul(e, one)) { const int m = h * mult[i]; if (m > kM) break; const Cf y = mul(e, shape[h]); Cf* q = now[cls[i]][t][m]; q[0].r += y.r * gl[i]; q[0].i += y.i * gl[i]; q[1].r += y.r * gr[i]; q[1].i += y.i * gr[i]; } }
                }
                float cost = 0; for (int c = 0; c < tones; ++c) { float all2 = 1e-12f; int first = 0; for (int m = kM; m > 0; --m) if (normal[c][m] > 0) { all2 += normal[c][m]; first = m; } if (!first) continue;
                    for (int t = 0; t < kT; ++t) { float e = 0, f = 0; for (int m = 1; m <= kM; ++m) { const Cf* q = now[c][t][m]; const float x = q[0].r * q[0].r + q[0].i * q[0].i + q[1].r * q[1].r + q[1].i * q[1].i; e += x; if (m == first) f = x; } const float u = std::log(e / all2 + 1e-3f), d = std::log(f / normal[c][first] + 1e-3f); cost += all2 * (u * u + .5f * d * d); } }
                if (cost < best) { best = cost; std::memcpy(keep, now, sizeof keep); std::memcpy(bestPh, ph, sizeof ph); }
                if (a.n == 1 && parts == 1) break;
            }
            std::memcpy(sum, keep, sizeof sum); std::memcpy(o.phase[a.copy], bestPh, a.n * sizeof(uint32_t));
        }
        if (hard >= 0 && low <= 0 && -low / 12 < 4) for (int c = 0; c < tones; ++c) if (tone[c] == -low % 12) {
            const Cf* q = sum[c][0][1 << (-low / 12)]; const float re = q[0].r + q[1].r, im = q[0].i + q[1].i; if (re * re + im * im < 1e-6f) break;
            const double to = .125 - .2 - key * Body::strikeMs(*p.body, hard) * .0005, by = to - std::atan2(im, re) / tau; // in cycles of the key's pitch
            for (int k = 0; k < parts; ++k) for (int i = 0; i < part[k].n; ++i) osc[part[k].o].phase[part[k].copy][i] += (uint32_t)(int64_t)(rel[k][i] * by * 4294967296.); break; }
    }

    // Adds n samples of a stack to l and r, four samples of one copy at a time. Phases become -1..1, jumping at the ends; the jump is rounded.
    static void render(Osc& o, int copy, const Stack& s, Form form, float left, float right, float pw, float f, float det, float wobble, const WaveRef& w, float* l, float* r, int n) {
        const F4 one(1.f), zero(0.f), unit(1 / 2147483648.f); const I4 flip(0x80000000u);
        // Saw at phase x (-1..1) with its jump spread over four samples, h = samples per half cycle. Aliasing under 12 kHz stays below -65 dB up to the highest keys.
        const F4 two(2.f), four(4.f), k12(1 / 12.f), k15(1 / 15.f);
        auto saw = [&](F4 x, F4 h) { const F4 d = (one - abs4(x)) * h, a = max4(zero, two - d), b = max4(zero, one - d), a2 = a * a, b2 = b * b; return x - withSign((a2 * a2 - four * b2 * b2) * k12, x); };
        auto bent = [&](F4 d) { const F4 a = max4(zero, two - d), b = max4(zero, one - d), a2 = a * a, b2 = b * b; return a2 * a2 * a - four * b2 * b2 * b; }; // the same for a corner, d samples away
        auto at = [&](I4 p) { return toFloat(p + flip) * unit; }; // -1 at the start of the cycle, 1 at its end
        const int quads = (n + 3) / 4, rows = std::min(4, s.n); alignas(16) float suml[4][kStep], sumr[4][kStep]; // every fourth copy goes into the same row, so that the sum is the one it always was
        for (int k = 0; k < rows; ++k) for (int j = 0; j < quads; ++j) { zero.store(suml[k] + 4 * j); zero.store(sumr[k] + 4 * j); }
        for (int g = 0; g < s.n; g += 4) {
            F4 spread = F4::load(s.spread + g);
            if (s.random) { spread = F4::load(o.place + g) * F4(.11f); if (g == 0 && (s.n & 1)) { alignas(16) float t[4]; spread.store(t); t[0] = 0; spread = F4::load(t); } }
            F4 bend = one + spread * F4(det); if (wobble > 0) bend = bend + F4::load(o.drift + g) * F4(wobble);
            const F4 incs = min4(F4(f) * F4::load(s.ratio + g) * bend, F4(.45f)); alignas(16) float inc[4], half[4], gl[4], gr[4]; alignas(16) uint32_t add[4];
            incs.store(inc); (F4(.5f) / incs).store(half); (F4::load(s.gl + g) * F4(left)).store(gl); (F4::load(s.gr + g) * F4(right)).store(gr); toInt(incs * F4(4294967296.f)).store(add);
            for (int k = 0; k < 4; ++k) {
                uint32_t& phase = o.phase[copy][g + k]; const uint32_t p0 = phase, by = add[k]; phase += by * (uint32_t)n; const float *a = nullptr, *b = nullptr; int bits = 11;
                if (form == Table) { uint8_t& lv = o.level[g + k]; while (lv + 1 < WaveStack::kLevels && inc[k] > WaveStack::limit(lv)) ++lv; while (lv && inc[k] <= WaveStack::limit(lv - 1)) --lv; if (w.ta) { const int l = Tables::levelOf(lv); a = w.ta + rows::kAt.v[l]; b = w.tb + rows::kAt.v[l]; bits = rows::kBits[l]; } else { a = w.a->t[lv]; b = w.b->t[lv]; } }
                if (gl[k] == 0 && gr[k] == 0) continue;
                const F4 h(half[k]), toL(gl[k]), toR(gr[k]); const I4 step(4 * by);
                auto run = [&](auto&& shape) { I4 p = I4::of(p0, p0 + by, p0 + 2 * by, p0 + 3 * by); for (float *x = suml[k], *y = sumr[k], *end = x + n; x < end; x += 4, y += 4) { const F4 v = shape(p); (F4::load(x) + v * toL).store(x); (F4::load(y) + v * toR).store(y); p = p + step; } };
                switch (form) {
                    case Saw: run([&](I4 p) { return saw(at(p), h); }); break;
                    case Pulse: { const I4 wide((uint32_t)(pw * 4294967040.f)); run([&](I4 p) { return saw(at(p - wide), h) - saw(at(p), h); }); break; } // one saw minus another, centred at any width
                    case Tri: { const F4 turn = F4(inc[k]) * k15; run([&](I4 p) { const F4 a = abs4(at(p)); return one - two * a + (bent((one - a) * h) - bent(a * h)) * turn; }); break; }
                    case Sine: run([&](I4 p) { const F4 x = at(p), a = abs4(x), q = withSign(min4(a, one - a), x), z = q * q; return zero - q * (F4(3.14159265f) + z * (F4(-5.16771278f) + z * (F4(2.55016404f) + z * (F4(-.59926453f) + z * F4(.08214589f))))); }); break;
                    case Table: {
                        if (w.ta) { const int down = 32 - bits; const I4 low((1u << down) - 1); const F4 part(1.f / (float)(1u << down)), ramp = F4::of(1, 2, 3, 4) * F4(1.f / n), da(w.at[0][1] - w.at[0][0]), db(w.at[1][1] - w.at[1][0]), ga = da * F4(4.f / n), gb = db * F4(4.f / n); F4 A = F4(w.at[0][0]) + da * ramp, B = F4(w.at[1][0]) + db * ramp;
                            run([&](I4 p) { alignas(16) uint32_t u[4]; p.store(u); for (uint32_t& i : u) i >>= down; const F4 t = toFloat(p & low) * part;
                                const F4 v = Tables::read4(a, b, u, t, A, B); A = A + ga; B = B + gb; return v; }); break; }
                        const bool fading = w.mix < 1; const F4 mix(w.mix);
                        run([&](I4 p) {
                            alignas(16) uint32_t u[4]; p.store(u); for (uint32_t& i : u) i >>= 21; const F4 t = toFloat(p & I4(0x1FFFFFu)) * F4(1 / 2097152.f);
                            auto look = [&](const float* q) { const F4 x = F4::of(q[u[0]], q[u[1]], q[u[2]], q[u[3]]); return x + (F4::of(q[u[0] + 1], q[u[1] + 1], q[u[2] + 1], q[u[3] + 1]) - x) * t; };
                            const F4 now = look(b); if (!fading) return now; const F4 was = look(a); return was + (now - was) * mix; }); // crossfades while the user is drawing
                    }
                }
            }
        }
        for (int j = 0; j < quads; ++j) for (auto& sum : {suml, sumr}) { F4 all = F4::load(sum[0] + 4 * j); for (int k = 1; k < rows; ++k) all = all + F4::load(sum[k] + 4 * j); all.store(sum[0] + 4 * j); }
        for (int i = 0; i < n; ++i) { l[i] += suml[0][i]; r[i] += sumr[0][i]; }
    }

    // ---- Moving wavetables (1.24): where each oscillator is in its row. Smooth walks there, at most from one wave to its neighbor in a step (a third of a millisecond); Stepped, and another row, fade over in two milliseconds, so nothing clicks.
    struct Scan { float at = -1, fade = 0; int table = -1, to = -1, toTable = -1; bool done = false; WaveRef ref; } scan[kOscs];
    WaveRef refOf(const Patch& p, int o, int w, float ev, int n) {
        if (w == (o ? kPunch2 : kPunch1)) return {&WaveStack::punch(), &WaveStack::punch(), 1}; if (w != (o ? kTable2 : kTable1)) return p.wave[o];
        Scan& s = scan[o]; if (s.done) return s.ref; s.done = true; const OscParams& q = kOsc[o]; const int table = (int)p.v[q.table], last = Tables::frames(table) - 1; const bool steps = p.v[q.step] > .5f; const float want = std::clamp(p.v[q.pos] + p.v[q.posEnv] * ev, 0.f, 1.f) * last; WaveRef& r = s.ref; r = WaveRef();
        auto both = [&](int t0, int f0, int t1, int f1, float m0, float m1) { r.ta = Tables::wave(t0, f0); r.tb = Tables::wave(t1, f1); const float like = Tables::alike(r.ta, r.tb); int k = 0; for (float m : {m0, m1}) { const float g = Tables::gain(m, like); r.at[0][k] = g * (1 - m); r.at[1][k++] = g * m; } };
        if (s.at < 0) { s.table = table; s.at = steps ? std::round(want) : want; }
        if (s.to < 0 && (table != s.table || (steps && std::fabs(want - s.at) > .6f))) { if (std::round(s.at) == s.at) { s.to = (int)std::lround(want); s.toTable = table; s.fade = 0; } } // it leaves from a whole wave
        if (s.to >= 0) { const float was = s.fade; s.fade = std::min(1.f, was + n / (.002f * (float)p.sr)); both(s.table, (int)s.at, s.toTable, s.to, was, s.fade); if (s.fade >= 1) { s.table = s.toTable; s.at = (float)s.to; s.to = -1; } return r; }
        const float goal = table != s.table || steps ? std::round(s.at) : want; const int all = Tables::frames(s.table) - 1, i = std::clamp(goal >= s.at ? (int)s.at : (int)std::ceil(s.at) - 1, 0, all - 1); const float now = std::clamp(goal, (float)i, i + 1.f); both(s.table, i, s.table, i + 1, s.at - i, now - i); s.at = now; return r;
    }
    // ---- Cross (1.23): Osc 2 in sync, in a ring with Osc 1, or its pitch bent by Osc 1. A path of its own, so that an Osc 2 without it is as it was, to the sample.
    struct Cross { uint32_t lead[2][kMaxUnison] = {}; float amount = -1, hp[2] = {}, top[3][2] = {}; uint8_t level = 0; Twice<F4> twice; } cross;
    static float octavesUp(float amount) { return std::exp2(4 * amount); } // Sync: how far above the note Osc 2 runs
    void crossed(const Patch& p, int mode, float ev, const Stack& stack, Form form, float gain, float pw, float f, float f1, float det, float wobble, float sep, const WaveRef& ref, float* l, float* r, int n) {
        const float want = std::clamp(p.v[CrossAmt] + p.v[CrossEnv] * ev, 0.f, 1.f), was = cross.amount < 0 ? want : cross.amount; cross.amount = want; alignas(16) float a[kStep] = {}, b[kStep] = {};
        const float turn = sep * 1.5707963f, apart = .0046f * sep; const int copies = sep > 0 ? 2 : 1;
        for (int c = 0; c < copies; ++c) {
            const float gl = c ? 0 : gain, gr = copies == 1 ? gain : gain * (c ? std::sin(turn) : std::cos(turn)), fc = f * (1 + (c ? apart : -apart)), wide = c ? 1 - pw : pw;
            if (mode == CrossSync) synced(osc[1], c, stack, form, gl, gr, wide, fc, det, wobble, ref, octavesUp(was), octavesUp(want), a, b, n);
            else if (mode == CrossBend) bent(osc[1], c, stack, form, gl, gr, wide, fc, f1, cross.lead[c], det, wobble, ref, was * was, want * want, a, b, n);
            else render(osc[1], c, stack, form, gl, gr, wide, fc, det, wobble, ref, a, b, n);
        }
        if (mode == CrossRing) { // one Osc 1, whatever its level, multiplies all of Osc 2, at twice the sample rate: the two waves' sums reach twice as high as they do
            static const Stack one = [] { Stack s{}; s.n = 1; for (float& x : s.ratio) x = 1; s.gl[0] = s.gr[0] = 1; return s; }();
            const int w = (int)p.v[O1Wave]; const Form of = w == 0 ? Saw : w == 1 ? Pulse : w == 2 ? Tri : Table; const float size = w == 1 ? 1.f : 1.732f; Osc o{}; /* render() works on four copies at a time, so all of it has to hold something */ o.phase[0][0] = cross.lead[0][0]; o.level[0] = cross.level; alignas(16) float m[kStep] = {}, unused[kStep] = {};
            render(o, 0, one, of, size, 0, .5f, f1, 0, 0, refOf(p, 0, w, ev, n), m, unused, n); cross.lead[0][0] = o.phase[0][0]; cross.level = o.level[0];
            auto sharpen = [&](float* x, float* t) { for (int i = 0; i < n; ++i) { const float y = 1.21f * t[0] - .105f * (x[i] + t[1]); t[1] = t[0]; t[0] = x[i]; x[i] = y; } }; // see begin()
            if (form == Saw || form == Pulse) { sharpen(a, cross.top[0]); sharpen(b, cross.top[1]); } if (of == Saw || of == Pulse) sharpen(m, cross.top[2]);
            for (int i = 0; i < n; ++i) {
                const float mix = was + (want - was) * (i + 1) / n, dry = std::sqrt(1 - mix), wet = std::sqrt(mix); F4 x, y; cross.twice.up(F4::of(a[i], b[i], m[i], m[i]), x, y); float s[4], t[4]; x.store(s); y.store(t);
                cross.twice.down(F4::of(s[0] * s[2], s[1] * s[3], 0, 0), F4::of(t[0] * t[2], t[1] * t[3], 0, 0)).store(s); a[i] = dry * a[i] + .5f * wet * s[0]; b[i] = dry * b[i] + .5f * wet * s[1]; }
        }
        const float low = 1 - std::exp(-6.2832f * .25f * std::min({f, mode == CrossSync ? f : f1, .4f})); for (int i = 0; i < n; ++i) { cross.hp[0] += (a[i] - cross.hp[0]) * low; cross.hp[1] += (b[i] - cross.hp[1]) * low; l[i] += a[i] - cross.hp[0]; r[i] += b[i] - cross.hp[1]; } // a wave cut short leans to one side
    }
    // What is the same in the two loops below: every copy's own pitch and loudness, four samples at a time.
    template <class Shape> static void copies(Osc& o, int copy, const Stack& s, float left, float right, float f, float det, float wobble, float* l, float* r, int n, const Shape& shape) {
        const F4 unit(1 / 4294967296.f), half(.5f); const I4 flip(0x80000000u); const int quads = (n + 3) / 4; F4 suml[kStep / 4], sumr[kStep / 4]; for (int j = 0; j < quads; ++j) suml[j] = sumr[j] = F4(0.f);
        for (int k = 0; k < s.n; ++k) {
            const float spread = !s.random ? s.spread[k] : k == 0 && (s.n & 1) ? 0.f : o.place[k] * .11f, inc = std::min(f * s.ratio[k] * (1 + spread * det + o.drift[k] * wobble), .45f);
            const uint32_t p0 = o.phase[copy][k], by = (uint32_t)(inc * 4294967296.f); o.phase[copy][k] += by * (uint32_t)n; const F4 toL(s.gl[k] * left), toR(s.gr[k] * right);
            auto one = shape(k, inc); I4 p = I4::of(p0, p0 + by, p0 + 2 * by, p0 + 3 * by); const I4 step(4 * by); F4 at = F4::of(1, 2, 3, 4) * F4(1.f / n);
            for (int j = 0; j < quads; ++j) { const F4 v = one(toFloat(p + flip) * unit + half, p, at); suml[j] = suml[j] + v * toL; sumr[j] = sumr[j] + v * toR; p = p + step; at = at + F4(4.f / n); }
        }
        alignas(16) float t[kStep]; for (int j = 0; j < quads; ++j) suml[j].store(t + 4 * j); for (int i = 0; i < n; ++i) l[i] += t[i]; for (int j = 0; j < quads; ++j) sumr[j].store(t + 4 * j); for (int i = 0; i < n; ++i) r[i] += t[i];
    }
    static F4 jump(F4 d) { const F4 zero(0.f), a = max4(zero, F4(2.f) - d), b = max4(zero, F4(1.f) - d), a2 = a * a, b2 = b * b; return (a2 * a2 - F4(4.f) * b2 * b2) * F4(1 / 24.f); } // a step of one, spread over four samples: what is missing d samples away from it
    static F4 corner(F4 d) { const F4 zero(0.f), a = max4(zero, F4(2.f) - d), b = max4(zero, F4(1.f) - d), a2 = a * a, b2 = b * b; return (a2 * a2 * a - F4(4.f) * b2 * b2 * b) * F4(1 / 120.f); } // the same for a slope that changes by one a sample
    static F4 sine(F4 x) { const F4 one(1.f), a = abs4(x), q = withSign(min4(a, one - a), x), z = q * q; return F4(0.f) - q * (F4(3.14159265f) + z * (F4(-5.16771278f) + z * (F4(2.55016404f) + z * (F4(-.59926453f) + z * F4(.08214589f))))); } // -sin(pi x), x from -1 to 1
    // Hard sync. The note is the leader and keeps its pitch, copy by copy; the wave one hears runs `up` times as fast and starts over with each of the leader's cycles. Where it is follows from the leader's phase alone,
    // and so does every jump near a sample: its own ones, the cut at the end of a cycle, and those just across that cut. Each is rounded by its true height, so there is no aliasing to hear and the ratio may slide freely.
    static void synced(Osc& o, int copy, const Stack& s, Form form, float left, float right, float pw, float f, float det, float wobble, const WaveRef& w, float up0, float up1, float* l, float* r, int n) {
        const F4 one(1.f), two(2.f), zero(0.f), none(9.f); auto when = [&](F4 is, F4 d) { return pickPositive(is, d, none); };
        copies(o, copy, s, left, right, f, det, wobble, l, r, n, [&](int k, float inc) {
            const float top = std::max(1.f, kSyncRoom / inc), r0 = std::min(up0, top), r1 = std::min(up1, top); const F4 R0(r0), dR(r1 - r0), reach(1 / inc);
            // from: where in its cycle the wave starts
            auto saw = [=](F4 x, F4 R, F4 from) {
                const F4 u = x * R + from, k = floor4(u), at = u - k, end = R + from, last = F4(0.f) - floor4(F4(0.f) - end) - one, cut = end - last, away = reach / R; // cut: how reach the last cycle got, over 0 and up to 1
                const F4 own = jump(when(k - F4(.5f), at * away)) - jump(when(end - k - one, (one - at) * away)); // the wave's own jumps before and after this sample
                const F4 height = two * (from - cut), lastAt = (last - from) / R, firstAt = (one - from) / R; // the leader's cut, down or up
                const F4 reach0 = x * reach, reach1 = (one - x) * reach;
                return two * at - one + two * own + height * (jump(reach1) - jump(reach0)) + two * (jump(when(last - F4(.5f), reach0 + (one - lastAt) * reach)) - jump(when(one - firstAt, reach1 + firstAt * reach)));
            };
            const float *ta = nullptr, *tb = nullptr; int lv = 0, points = 2048; const bool row = w.ta; float h0 = 0, h1 = 0, d0 = 0, d1 = 0;
            const float mix = w.mix; auto read = [&](float u, int end) { u -= std::floor(u); const int i = std::min(points - 1, (int)(u * points)); const float t = u * points - i, *a = ta, *b = tb, x = a[i] + (a[i + 1] - a[i]) * t, y = b[i] + (b[i + 1] - b[i]) * t; return row ? Tables::read(ta, i, t) * w.at[0][end] + Tables::read(tb, i, t) * w.at[1][end] : x + (y - x) * mix; };
            if (form == Table) { const float most = inc * std::max(r0, r1); while (lv + 1 < WaveStack::kLevels && most > WaveStack::limit(lv)) ++lv; if (row) { const int l = Tables::levelOf(lv); points = 1 << rows::kBits[l]; ta = w.ta + rows::kAt.v[l]; tb = w.tb + rows::kAt.v[l]; } else { ta = w.a->t[lv]; tb = w.b->t[lv]; } }
            auto value = [&](float u, int end) { u -= std::floor(u); return form == Tri ? 1 - 2 * std::fabs(2 * u - 1) : form == Sine ? std::sin(6.2831853f * u) : read(u, end); };
            if (form >= Tri) { auto cut = [&](float R, float& h, float& d, int end) { const float e = .25f * inc * R; h = value(0, end) - value(R, end); d = (value(e, end) - value(0, end) - value(R, end) + value(R - e, end)) * 4; if (form == Sine) d = 6.2831853f * inc * R * (1 - std::cos(6.2831853f * R)); }; cut(r0, h0, d0, 0); cut(r1, h1, d1, 1); }
            const F4 many((float)points), most(points - .01f), a0(w.at[0][0]), da(w.at[0][1] - w.at[0][0]), b0(w.at[1][0]), db(w.at[1][1] - w.at[1][0]); const F4 H0(h0), dH(h1 - h0), D0(d0), dD(d1 - d0), from(1 - pw), blend(mix);
            return [=](F4 x, I4, F4 at) {
                const F4 R = R0 + dR * at;
                if (form == Saw) return saw(x, R, zero); if (form == Pulse) return saw(x, R, from) - saw(x, R, zero);
                const F4 u = x * R, place = u - floor4(u); F4 v(0.f);
                if (form == Tri) { // its corners, one every half turn: the tops are the odd ones. As with the saw's jumps, only those that the cut leaves there
                    const F4 a = abs4(two * place - one), half(.5f), steep = F4(8.f) * R / reach, away = half * reach / R, u2 = u + u, k2 = floor4(u2), at2 = u2 - k2, end = R + R, last = F4(0.f) - floor4(F4(0.f) - end) - one; auto sign = [&](F4 i) { const F4 z = i * half; return one - F4(4.f) * (z - floor4(z)); }; // 1 at the bottoms, -1 at the tops
                    const F4 side = sign(k2), own = side * (corner(when(k2 - half, at2 * away)) - corner(when(end - k2 - one, (one - at2) * away)));
                    v = one - two * a + steep * (own + sign(last) * corner(when(last - half, x * reach + (end - last) * away)) - corner(when(end - one, (one - x) * reach + away))); }
                else if (form == Sine) v = sine(two * place - one);
                else { alignas(16) uint32_t i[4]; const F4 t = min4(place * many, most); const I4 whole = toInt(t); whole.store(i); const F4 part = t - toFloat(whole); auto look = [&](const float* q) { const F4 y = F4::of(q[i[0]], q[i[1]], q[i[2]], q[i[3]]); return y + (F4::of(q[i[0] + 1], q[i[1] + 1], q[i[2] + 1], q[i[3] + 1]) - y) * part; }; if (row) v = Tables::read4(ta, tb, i, part, a0 + da * at, b0 + db * at); else { const F4 y = look(ta); v = mix <= 0 ? y : y + (look(tb) - y) * blend; } }
                const F4 before = (one - x) * reach, after = x * reach; return v + (H0 + dH * at) * (jump(before) - jump(after)) + (D0 + dD * at) * (corner(before) + corner(after));
            };
        });
    }
    // Cross mod. Osc 1, as a pure tone of its pitch, pushes Osc 2's place in its wave to and fro: the pitch bends as fast as Osc 1 swings and comes out in tune on average. How far is held back on high notes, where the overtones would have no room.
    static void bent(Osc& o, int copy, const Stack& s, Form form, float left, float right, float pw, float f, float f1, uint32_t* lead, float det, float wobble, const WaveRef& w, float deep0, float deep1, float* l, float* r, int n) {
        const F4 one(1.f), two(2.f), zero(0.f), whole(4294967296.f), unit(1 / 2147483648.f); const I4 flip(0x80000000u);
        copies(o, copy, s, left, right, f, det, wobble, l, r, n, [&](int k, float inc) {
            const float by = std::min(f1 * inc / f, .45f), most = std::max(0.f, (form <= Pulse ? .4f : 1.f) * kBendRoom - inc) / (6.2831853f * by), b0 = std::min(deep0 * kBendDeep, most), b1 = std::min(deep1 * kBendDeep, most);
            const uint32_t q0 = lead[k], qb = (uint32_t)(by * 4294967296.f); lead[k] += qb * (uint32_t)n; I4 q = I4::of(q0, q0 + qb, q0 + 2 * qb, q0 + 3 * qb); const I4 step(4 * qb), wide((uint32_t)(pw * 4294967040.f)), quarter(0x40000000u);
            const float *ta = nullptr, *tb = nullptr; const bool row = w.ta; int down = 21; if (form == Table) { int lv = 0; const float fast = inc + 6.2831853f * by * std::max(b0, b1); while (lv + 1 < WaveStack::kLevels && fast > WaveStack::limit(lv)) ++lv; if (row) { const int l = Tables::levelOf(lv); down = 32 - rows::kBits[l]; ta = w.ta + rows::kAt.v[l]; tb = w.tb + rows::kAt.v[l]; } else { ta = w.a->t[lv]; tb = w.b->t[lv]; } }
            const I4 low((1u << down) - 1); const F4 share(1.f / (float)(1u << down)), a0(w.at[0][0]), da(w.at[0][1] - w.at[0][0]), c0(w.at[1][0]), dc(w.at[1][1] - w.at[1][0]); const F4 B0(b0), dB(b1 - b0), I(inc), swing(6.2831853f * by), blend(w.mix); const bool fading = w.mix < 1;
            return [=](F4, I4 p, F4 at) mutable {
                const F4 deep = B0 + dB * at, y = deep * sine(toFloat(q + flip) * unit), off = y - floor4(y + F4(.5f)), v = max4(abs4(I + deep * swing * sine(toFloat(q + quarter + flip) * unit)), F4(1e-5f)); q = q + step; p = p + toInt(off * whole);
                const F4 h = F4(.5f) / v; auto at1 = [&](I4 z) { return toFloat(z + flip) * unit; }; auto saw = [&](F4 x) { return x - two * withSign(jump((one - abs4(x)) * h), x); };
                switch (form) {
                    case Saw: return saw(at1(p)); case Pulse: return saw(at1(p - wide)) - saw(at1(p));
                    case Tri: { const F4 a = abs4(at1(p)); return one - two * a + (corner((one - a) * h) - corner(a * h)) * v * F4(8.f); }
                    case Sine: return sine(at1(p));
                    default: { alignas(16) uint32_t u[4]; p.store(u); for (uint32_t& i : u) i >>= down; const F4 t = toFloat(p & low) * share; auto look = [&](const float* z) { const F4 a = F4::of(z[u[0]], z[u[1]], z[u[2]], z[u[3]]); return a + (F4::of(z[u[0] + 1], z[u[1] + 1], z[u[2] + 1], z[u[3] + 1]) - a) * t; }; if (row) return Tables::read4(ta, tb, u, t, a0 + da * at, c0 + dc * at); const F4 now = look(tb); if (!fading) return now; const F4 old = look(ta); return old + (now - old) * blend; }
                }
            };
        });
    }
    static constexpr float kBendDeep = 1.f, kBendRoom = .25f, kSyncRoom = .2f; // cycles at 100 %, and the fastest the wave may run, in cycles a sample

    // The Hi-pass's own resonance (1.23), before the filter as on a synth with two of them. The plain Hi-pass stays where it is, behind; this adds the peak that it lacks, so at 0 nothing is there and the way up is smooth.
    // Its swing is clipped inside the loop: turned right up it sings by itself, and holds its size.
    float peakG = -1, peakK = 0, peakZ[2][2] = {};
    void peak(float* l, float* r, int n, float g1, float reso) {
        const float k1 = 1.4142f - 1.45f * std::pow(reso, .6f); if (peakG < 0) { peakG = g1; peakK = 1.4142f; peakZ[0][0] = peakZ[0][1] = peakZ[1][0] = peakZ[1][1] = 0; }
        const float dg = (g1 - peakG) / n, dk = (k1 - peakK) / n; float g = peakG, k = peakK; F4 z0 = pair4(peakZ[0][0], peakZ[0][1]), z1 = pair4(peakZ[1][0], peakZ[1][1]); const F4 two(2.f), size(kPeakSize), less(1 / kPeakSize);
        for (int i = 0; i < n; ++i) { g += dg; k += dk; const F4 x = pair4(l[i], r[i]), G(g), v1 = F4(1 / (1 + g * (g + k))) * (z0 + G * (x - z1)), v2 = z1 + G * v1; z0 = size * clip4((two * v1 - z0) * less); z1 = two * v2 - z1; unpair4(x + F4(1.4142f - k) * v1, l[i], r[i]); }
        peakG = g1; peakK = k1; unpair4(z0, peakZ[0][0], peakZ[0][1]); unpair4(z1, peakZ[1][0], peakZ[1][1]);
    }
    static constexpr float kPeakSize = .6f, kFeedMost = 1.f;
    static F4 clip4(F4 x) { x = min4(max4(x, F4(-3.f)), F4(3.f)); const F4 x2 = x * x; return x * (F4(27.f) + x2) / (F4(27.f) + F4(9.f) * x2); }

public: // Rotate (1.23): the arpeggiator gives each note one oscillator, 0 to 2, or the sub, 3; -1 is all of them. It comes out as loud as all of them together
    int8_t solo = -1, soloWas = -1;
private:
    float soloGain(const Patch& p) const {
        const float* v = p.v; float all = 0, mine = 0; for (int o = 0; o <= kOscs; ++o) { float e = 0;
            if (o == kOscs) e = .36f * v[SubLevel] * v[SubLevel]; else if (v[kOsc[o].level] > 0 && !(o == 0 && v[InsModel] >= .5f)) { const Stack& s = *p.stack[o]; const int w = (int)v[kOsc[o].wave]; for (int i = 0; i < s.n; ++i) e += .5f * (s.gl[i] * s.gl[i] + s.gr[i] * s.gr[i]); e *= w == 1 ? o ? 1.f : .64f : w == 2 ? .52f : w == 3 && o ? .72f : .333f; }
            all += e; if (o == solo) mine = e; }
        return mine > 1e-9f ? std::min(8.f, std::sqrt(all / mine)) : 0;
    }

    Osc osc[kOscs]; double subPhase = 0; uint32_t wander = 0;
    float drift[2] = {}, glide = 0, glideTotal = 0, glideHeard = 0, slideRate = 0, cutoffNow = 1000;
    float hpL = 0, hpR = 0, edge[2][2] = {};
    bool first = true, released = false, sliding = false, seqPlaying = false; float sung = 0; // how long this note has sounded, s, for LFO 1's fade (1.17)
    float sweep = -1, hard = 0, push = 0; // the Acid filter's accents (1.17): the capacitor's charge (-1: not asked for yet), how hard this note is, how much louder that makes it now
    double seqPos = 0; long seqAt = -1, seqGrid = 0; int seqRolls = 1, seqPart = 0; float seqCents = 0, seqTarget = 0, seqVel = 1, velNow = 1, accent = 1;
    HeldKeys::Key turn{}; bool turning = false; int way = 1; uint32_t known = 0; // whose turn it was last, and the newest key the pattern has met
    uint32_t strokes = 0; float snap = 0; Body ring; float noteHz = 261; bool strikeDue = false, loose = false; float tailL = 0, tailR = 0, tickL = 0, tickR = 0; uint32_t lists = 0; bool seam = false; Filter before, hitFilter; int crossing = 0, crossingOf = 1; // the filter that was there until now, and for how many samples it is still heard
    Adsr amp, env; double land = 0; // and where the pitch envelope is
    Filter filter;
    ModelVoice ins; float dynNow = -1; // the real instrument in place of Osc 1, and how hard it plays now (1.11)
    int strumWait = 0, chokeWait = 0; bool strumArmed = false; int8_t gString = -1; float strumVel = 1, strumSweep = 0; // the guitars' strum (1.12; 1.13 the stroke's sweep in ms, for the pick scrape)
    float palmOver = -1, glideMs = -1, stopMul = 1, scrapeS = 0, handReach = 0, handLoose = 1; bool harm = false; // a performance's say (1.12)
    static constexpr float kLowRef = .3f; float lowLp = 0, lowPow = 0; // how loud a real instrument's string or air column still is, for the low end's tone (1.16)
    VoiceInput cur;
    Rng rng, more; // `more` feeds what came after 1.1, so older sounds keep their noise
};

} // namespace engine
