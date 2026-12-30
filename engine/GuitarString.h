// The guitar's strings and what plucks them (1.12, see dev/GUITAR.md). A guitar is a kind (its strings, their gauges, how they fade,
// what the pick and the body do), a note goes on the string a guitarist would use, and the pluck puts a comb of energy into the
// string's partials: sin(n pi place) / n for where it is plucked, rounded off by what plucks it (a thumb, a finger, a nail, a pick)
// and how hard. The string is modal: its partials, stretched by the string's stiffness, each fading at its own rate, in two swings
// (the string's two planes of motion, a fraction of a hertz apart) so that a held note swells slowly rather than dying in a line.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#ifdef TAPPARSAW_BENCH
#include <cstdio>
#include <cstdlib>
#include <string>
#include "Params.h"
#endif

namespace engine {

struct GuitarKind {
    struct Kind {
        int strings; float open[6]; float stiff[6]; // open pitches low to high (MIDI), and each open string's inharmonicity
        float tau, per, fd, aft, aftTau;             // the fade at middle C in s (60 dB), halving every per semitones; Hz above which partials fade faster; the slow swing's share and its longer fade
        float pickHz, place, noiseHz, level, hpHz, radHz; // the pick's brightness, where it plucks (from the bridge, of the length), its scrape, the model's level, where the body stops radiating, up to where it radiates better the higher the partial
        float body[6][3];                            // Hz, Q, dB: the body's resonances, or for an electric the pickup's (body[0]) and the hollow body's
        int electric;                                // 0 acoustic, 1 single coil, 2 humbucker, 3 hollow body, 4 the electric bass
        int courses;                                 // 1 single strings, 2 pairs in unison, 3 the twelve-string's octave pairs on the lower four
        float tilt = 0;                              // how much brighter each string is plucked than the one below it, in octaves of pickHz (1.13): heavy wound strings are dark, thin ones bright
        float loss = 0;                              // 1.14, the solid electrics: how much faster a partial fades per Hz, in nepers a second (0: the older fd law)
        float wear[4] = {};                          // 1.16, the acoustics, set against recorded notes (dev/LEDGER-116.md, 3f): how much faster a partial fades, in dB a second per kHz and per kHz squared on the lowest string, what is left of that on each string above it (0: the older fd law), and how fast the body drinks up what lies on its own resonances
        float blow[3] = {1, 1, 0};                   // 1.16: the pick's click and the body's knock, as shares of what 1.13 gave them, and how long the knock rings (its Q; 0: two thirds of the body's own)
    };
    enum { KNylon, KSteel, KParlour, KTwelve, KSingle, KHumbucker, KJazz, KUkulele, KMandolin, KBanjo, KSingleBass, KHumbuckerBass, KBass, KSitar, kKinds };
    static const Kind& kindAt(int i) {
        static const Kind k[kKinds] = {
            {6, {40, 45, 50, 55, 59, 64}, {4e-5f, 3e-5f, 2.5e-5f, 1.5e-5f, 1.2e-5f, 1e-5f}, 5.f, 20, 7100, .14f, 3.72f, 5700, .19f, 2575, .82f, 119, 3000, {{108, 2.6f, 6.9f}, {189, 5.7f, 6.3f}, {235, 5.8f, 7.8f}, {1104, 1, -11.5f}, {2677, 1, -10.7f}, {0, 1, 0}}, 0, 1, 0, 0, {0, 18, .78f, 22}, {.2f, .6f, 24}},      // nylon: a classical guitar; since 1.16 set against 45 recorded scales of one, every string, soft to loud (Iowa)
            {6, {40, 45, 50, 55, 59, 64}, {1.2e-4f, 9e-5f, 7e-5f, 5e-5f, 3e-5f, 2.5e-5f}, 5.45f, 17, 11200, .117f, 3.f, 7200, .175f, 3000, .88f, 82, 3000, {{113, 2, 13.1f}, {202, 2.5f, 14.7f}, {336, 2.8f, 6.3f}, {607, 1, -3}, {1857, 9, 1.9f}, {0, 1, 0}}, 0, 1, 0, 0, {30, 0, .72f, 4.5f}, {.45f, .6f, 24}},   // steel: a big round body; since 1.16 set against 2,239 notes of six players' (GuitarSet)
            {6, {40, 45, 50, 55, 59, 64}, {1.2e-4f, 9e-5f, 7e-5f, 5e-5f, 3e-5f, 2.5e-5f}, 4.6f, 17, 7400, .2f, 3.f, 7800, .165f, 3000, .99f, 100, 3000, {{130, 2.2f, 11}, {238, 2.6f, 12.5f}, {400, 2.8f, 7}, {720, 1, -2}, {2150, 6, 2.5f}, {0, 1, 0}}, 0, 1, 0, 0, {32, 0, .72f, 4.5f}, {.45f, .6f, 24}},       // parlour: the steel's strings on a box a sixth smaller
            {6, {40, 45, 50, 55, 59, 64}, {1.2e-4f, 9e-5f, 7e-5f, 5e-5f, 3e-5f, 2.5e-5f}, 5.f, 17, 7400, .2f, 3.f, 7600, .165f, 3000, 1.13f, 82, 3000, {{110, 2, 12.5f}, {198, 2.5f, 14}, {330, 2.8f, 6.3f}, {607, 1, -3}, {1857, 9, 1.9f}, {0, 1, 0}}, 0, 3, 0, 0, {32, 0, .72f, 4.5f}, {.45f, .6f, 24}},   // twelve-string: the steel body with octave pairs
            {6, {40, 45, 50, 55, 59, 64}, {1e-4f, 7.2e-5f, 4.5e-5f, 1.1e-4f, 4e-5f, 1.4e-5f}, 10.5f, 25, 8450, .05f, 2.73f, 2200, .15f, 3000, 1.f, 15, 1, {{4500, 2, 2}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 1, 1, .65f, 4.2e-4f, {26, 0, .72f}},                    // single coil: bright, glassy; since 1.14 set against real players' raw signals: the plain strings three to ten times stiffer than the sound font's; since 1.16 the pick at a fixed place and fades by string, as on three recorded guitars
            {6, {40, 45, 50, 55, 59, 64}, {1e-4f, 7.2e-5f, 4.5e-5f, 1.1e-4f, 4e-5f, 1.4e-5f}, 10.5f, 25, 5500, .05f, 3.5f, 2300, .15f, 2800, 1.1f, 15, 1, {{2800, 1.1f, 3.5f}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 2, 1, .65f, 4.2e-4f, {26, 0, .72f}},            // humbucker: warm, thick (between the single coil and the jazz box); the single coil's strings
            {6, {40, 45, 50, 55, 59, 64}, {9e-5f, 7e-5f, 5e-5f, 3.5e-5f, 2.5e-5f, 2e-5f}, 6.f, 25, 3380, .14f, 3.f, 3310, .19f, 2200, 1.06f, 42, 455, {{2600, .84f, 6}, {170, 4, 5}, {350, 3, -1.1f}, {600, 3, -1.1f}, {0, 1, 0}, {0, 1, 0}}, 3, 1, 0, 0, {30, 0, .74f}, {.3f, 1, 0}},         // hollow body jazz: fades as on three recorded electrics, picked over the neck (1.16)
            {4, {60, 64, 67, 69, 0, 0}, {2e-5f, 1.5e-5f, 1.2e-5f, 1e-5f, 0, 0}, 3.2f, 22, 4300, .14f, 4.f, 7600, .34f, 2500, 1.38f, 190, 2000, {{278, 3, 10}, {430, 3, 7}, {760, 2, 2}, {2500, 3, 2}, {0, 1, 0}, {0, 1, 0}}, 0, 1, 0, 0, {0, 14, .9f, 14}, {.2f, 1.4f, 20}},                          // ukulele: nylon, a tiny body, strummed where the neck meets it (1.16: until then it was heard as a piano)
            {4, {55, 62, 69, 76, 0, 0}, {2e-4f, 1.5e-4f, 1e-4f, 7e-5f, 0, 0}, 2.8f, 20, 7400, .2f, 3.f, 5200, .2f, 3500, .92f, 190, 2500, {{225, 3, 8}, {440, 3, 11}, {880, 2, 3}, {2200, 3, 2}, {4000, 3, 2}, {0, 1, 0}}, 0, 2, 0, 0, {13, 0, .8f, 6}, {.35f, .8f, 20}},                          // mandolin: steel pairs, short scale
            {5, {50, 55, 59, 62, 67, 0}, {4e-5f, 3e-5f, 2.5e-5f, 2e-5f, 2e-5f, 0}, .75f, 21, 9620, .273f, 2.5f, 5500, .109f, 3500, 1.6f, 49, 877, {{330, 2.5f, 6}, {650, 1.6f, 11}, {1300, 2, -1}, {2600, 2, -1.2f}, {4500, 2, 2}, {0, 1, 0}}, 0, 1, 0, 0, {9, 0, .95f}, {.2f, 1.4f, 30}},             // banjo: a drum head for a body, its ring around 650 Hz is what makes it one (1.16, against 56 recorded notes)
            {6, {28, 33, 38, 43, 47, 52}, {9e-5f, 7e-5f, 5e-5f, 3.5e-5f, 2.5e-5f, 2e-5f}, 3.15f, 29.9f, 8450, .062f, 2.73f, 3000, .155f, 3000, 1.06f, 42, 266, {{4085, 2.18f, 9.2f}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 1, 1, .8f}, // a bass on the single coil and on the humbucker, an octave down: heavy strings of its own, as 1.13 fitted them; since 1.16 they start at a bass's low E, and no longer play every note under E2 as one open string
            {6, {28, 33, 38, 43, 47, 52}, {9e-5f, 7e-5f, 5e-5f, 3.5e-5f, 2.5e-5f, 2e-5f}, 3.8f, 33, 5500, .12f, 3.5f, 3600, .12f, 2800, 1.26f, 45, 380, {{2700, 1.1f, 6.5f}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 2, 1, .8f},
            {5, {28, 33, 38, 43, 23, 0}, {1.2e-4f, .9e-4f, .45e-4f, .3e-4f, 1.5e-4f, 0}, 3, 30, 3000, .15f, 2, 2000, .142f, 2000, 1.f, 12, 1, {{0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 4, 1, 0, 1e-3f}, // the electric bass (1.16): E A D G and, last, a low B for the keys under E; its tone is made in GuitarBass.h
            {6, {40, 45, 50, 55, 59, 64}, {8e-5f, 6e-5f, 4e-5f, 6e-5f, 3e-5f, 1.4e-5f}, 6.5f, 26, 5200, .05f, 3, 2600, .12f, 3000, 1.f, 30, 1, {{5000, 1.4f, 2}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 1, 1, .5f, 4.2e-4f, {26, 0, .72f}}, // the electric sitar (1.25): a solid guitar's strings over a flat bridge; its tone is made in GuitarSitar.h
        };
#ifdef TAPPARSAW_BENCH // dev/bench/guitar_fit.py tries values from GKIND="<kind> name=value ..." without a rebuild
        static Kind b[kKinds]; static bool init = false;
        if (!init) { for (int j = 0; j < kKinds; ++j) b[j] = k[j]; init = true;
            if (const char* e = std::getenv("GKIND")) { int j = 0; char name[16]; float val; int at = 0, n = 0; if (std::sscanf(e, "%d%n", &j, &n) == 1) { at = n; Kind& K = b[std::clamp(j, 0, kKinds - 1)];
                while (std::sscanf(e + at, " %15[a-zA-Z0-9]=%f%n", name, &val, &n) == 2) { at += n; std::string nm = name;
                    float* f = nm == "click" ? &K.blow[0] : nm == "knock" ? &K.blow[1] : nm == "ring" ? &K.blow[2] : nm.size() == 2 && nm[0] == 'w' ? &K.wear[nm[1] - '0'] : nm == "tilt" ? &K.tilt : nm == "loss" ? &K.loss : nm == "tau" ? &K.tau : nm == "per" ? &K.per : nm == "fd" ? &K.fd : nm == "aft" ? &K.aft : nm == "aftTau" ? &K.aftTau : nm == "pickHz" ? &K.pickHz : nm == "place" ? &K.place : nm == "noiseHz" ? &K.noiseHz
                        : nm == "level" ? &K.level : nm == "hpHz" ? &K.hpHz : nm == "radHz" ? &K.radHz : nm.size() == 2 && nm[0] == 'b' ? &K.body[nm[1] - '0'][2] : nm.size() == 2 && nm[0] == 'h' ? &K.body[nm[1] - '0'][0] : nm.size() == 2 && nm[0] == 'q' ? &K.body[nm[1] - '0'][1] : nullptr;
                    if (f) *f = val; } } } }
        return b[std::clamp(i, 0, kKinds - 1)];
#else
        return k[std::clamp(i, 0, kKinds - 1)];
#endif
    }
    static int kindOf(int model) { return model == MBass ? KBass : model == MSitar ? KSitar : model == MNylon ? KNylon : model == MSteel ? KSteel : std::clamp(model - MParlour + (int)KParlour, (int)KParlour, (int)KBanjo); }
    // `low`: played an octave down. The electrics become a bass; a steel-string becomes a baritone, B to B; the others get strings an octave under their own (1.16: until then they kept a guitar's, and all the notes under E2 were the open low E).
    static const Kind& kind(int model, bool low = false) {
        const int k = kindOf(model); if (!low || k == KBass) return kindAt(k); if (k == KSingle || k == KHumbucker) return kindAt(k == KSingle ? KSingleBass : KHumbuckerBass);
        static const struct Low { Kind k[kKinds]; Low() { for (int i = 0; i < kKinds; ++i) { k[i] = kindAt(i); for (int s = 0; s < k[i].strings; ++s) k[i].open[s] -= i == KSteel ? 5 : 12; } } } deep; return deep.k[k];
    }
    static int frets(int model) { switch (model) { case MNylon: case MParlour: case MTwelve: return 19; case MSteel: case MJazzGuitar: case MMandolin: case MBass: return 20; case MUkulele: return 15; case MBanjo: return 17; default: return 22; } } // the banjo's short fifth string is its highest: its 17th fret is the others' 22nd
    // The string a guitarist plays the note on: the one with the lowest fret, among strings `from` and up, leaving `keep` higher
    // strings for the higher notes of a chord. Below the lowest string the lowest plays it anyway.
    static float openOf(const Kind& K, int s, int tuning) { return K.open[s] + (K.strings == 6 && tuning > 0 && tuning < 3 ? kTuningOffsets[tuning][s] : 0); } // the string's open pitch in the tuning (1.13)
    static int stringFor(const Kind& K, float note, int from = 0, int keep = 0, int tuning = 0) {
        int best = -1; float bestFret = 99;
        for (int s = std::max(from, 0); s < K.strings - keep; ++s) { const float fret = note - openOf(K, s, tuning); if (fret < -.5f) continue; if (fret < bestFret) { bestFret = fret; best = s; } }
        return best >= 0 ? best : std::clamp(from, 0, K.strings - 1);
    }
    // 1.14: a single note on a solid electric is played where a lead is played: from E4 up at the ninth fret or above, on the thicker string, whose stretched partials growl through an amp; down to E3 at the fifth or above; the bass notes near the nut.
    static int leadString(const Kind& K, float note, int tuning = 0) {
        const float least = note < 51.5f ? 0.f : note < 63.5f ? 5.f : 9.f;
        for (int s = K.strings - 1; s >= 0 && least > 0; --s) { const float fret = note - openOf(K, s, tuning); if (fret > least - .5f && fret < 20.5f) return s; }
        return stringFor(K, note, 0, 0, tuning);
    }
    static bool wound(const Kind& K, int s) { return K.electric == 4 ? true : K.strings == 6 ? s < 3 : K.strings == 5 ? s == 3 : K.strings == 4 && K.open[0] < 58 ? s < 2 : false; } // the strings with a winding, which squeak under a sliding finger
};

// The hand on the string: where and with what it plucks, and how hard. `pick` runs from a thumb (0) through a finger, a nail and
// a pick (1); the corner of the pluck's low-pass rises with the pick and with velocity, and a soft stroke is duller whatever plucks.
struct GuitarPluck {
    float place = .15f, fc = 2000, soft = 1, fv = 7000, thumbHz = 0; // where (from the bridge, of the length that sounds); the pick's corner and rounding; the stroke's corner; the thumb's pad (0: none)
    static GuitarPluck of(const GuitarKind::Kind& K, float pick, float position, float v, int s, bool open, float palm, float wobble) {
        GuitarPluck p; const float thumb = std::clamp((.25f - pick) / .25f, 0.f, 1.f); // the left quarter of Pick: the flesh of a thumb, wide and pushed towards the neck
        p.place = std::clamp(K.place * std::exp2(-2.2f * (position - .5f)) * (1 + .6f * thumb), .04f, .48f); // of the open string; a thumb plucks further from the bridge
        p.fc = K.pickHz * std::exp2(2.6f * (pick - .5f)) * std::pow(.45f + .9f * v, K.loss > 0 ? 1.2f : 1.4f) * std::exp2(.1f * v * wobble) * (open ? 1.1f : 1.f) * std::exp2(-1.2f * palm);
        p.soft = .85f + .55f * (1 - pick);                 // a finger rounds more than a pick
        p.fv = 7000 * std::exp2((2.6f - (K.electric ? 1.6f : 1.f) * pick) * (v - .7f)); // a soft stroke bends the string over a wider patch: duller; a fingertip's patch grows with force far more than a pick's (1.13: a pick moves 2 to 4 st from soft to hard, as recorded, not 8)
        p.thumbHz = thumb > 0 ? 1200 * std::exp2(1.5f * (1 - thumb)) : 0;
        return p;
    }
    float at(int n, float f) const { // what partial n at f Hz gets from the pluck, before the body or the pickup
        float e = std::sin(n * 3.14159265f * place) / n / std::pow(1 + (f / fc) * (f / fc), soft) / (1 + (f / fv) * (f / fv));
        if (thumbHz > 0) e /= 1 + (f / thumbHz) * (f / thumbHz);
        return e;
    }
};

// One string of a note: its partials in their two swings, added to a Modes bank. Courses (a pair, or the twelve-string's octave
// string) add a second set a moment later.
struct GuitarString {
    static constexpr int kParts = 40;
    float r[kParts], a[kParts], box[kParts]; int parts = 0; float norm = 0, g = 0, top = 0; // the partials' ratios and levels (through the body or the pickup), what the body or the pickup did, their number, and the gains that level them
    // Fills the partials: `shape(f)` is the body's or the pickup's response at f Hz, `comb(n)` the pickup's node comb (1 for an acoustic).
    template <class Shape, class Comb> void partials(float hz, float B, float ny, const GuitarPluck& pl, Shape shape, Comb comb, float dead, float x0) {
        parts = 0; norm = 0;
        for (int n = 1; n <= kParts; ++n) {
            r[parts] = n * std::sqrt((1 + B * n * n) / (1 + B)); const float f = hz * r[parts]; if (f > ny || f > 14000) break;
            box[parts] = shape(f); a[parts] = pl.at(n, f) * box[parts] * comb(n) * (1 - .96f * dead); norm += a[parts] * a[parts]; ++parts;
        }
        g = x0 / std::sqrt(std::max(norm, 1e-12f)); top = std::sqrt(norm) * 1e-4f;
    }
    // 1.14: a solid electric's string, set against a real guitar's raw signal (dev/bench/realguitar.py): the partials start together, as
    // the pick lets them go, so the wave is a train of pulses that the stiffness slowly spreads; each fades with the note's own
    // fade plus a loss that grows with its frequency; and a hand that stops the string needs about a tenth of a second.
    // 1.16: the palm, set against 400 muted notes on three electric guitars. It lies near the bridge, where partial n moves n times as far as the
    // first: it takes n * n times as much of it, up to 1,000 dB a second. So the bright start is the open string's, gone in 20 ms, and the
    // fundamental rings on (13 dB a second on the open A, 130 on a plain string at C4): a chug. The fingers of a dead note lie all along
    // the string and take its partials more alike, 400 dB a second at 250 Hz.
    static float palmLoss(float hz, float n, bool wound, float grip, float dead) {
        const float x = (wound ? 20 * std::pow(hz / 140, 1.7f) : hz * .5f) * n * n, by = grip * (1 - dead) * x / std::sqrt(1 + x * x * 1e-6f) + (dead > 0 ? 400 * dead * dead * std::pow(hz * n / 250, .35f) : 0); return by / 8.686f; }
    static float handLoss(float f) { return 48 * std::pow(std::max(f, 60.f) / 250, .3f); }
    void solid(Modes& md, const GuitarKind::Kind& K, float hz, float tau1, float loss, float grip, float dead, bool wound, float lift, Rng& rng, int most, float flesh = 1) const { // `flesh`: how much of the finger lies on the string, which takes the treble first
        for (int i = 0; i < std::min(parts, most); ++i) { if (std::fabs(a[i]) < top) continue; const float f = hz * r[i], own = std::exp2(.25f * rng.bi()), palm = grip > 0 ? palmLoss(hz, r[i], wound, grip, dead) : 0;
            const float aft = i < 20 ? std::min(K.aft * std::exp2(.8f * rng.bi()), .35f) : 0, beat = (rng.bi() > 0 ? 1 : -1) * (.15f + .5f * std::fabs(rng.bi())) * (1 + .3f * i) / hz; // the string's two planes beat faster the higher the partial: a recorded note's upper partials waver by 0.3 to 0.8 dB
            const float natural = (6.9f / tau1 + loss * f * flesh) * own, held = natural + palm, gone = held + handLoss(f) * lift;
            md.add(r[i], g * a[i] * (1 - aft), held, gone);
            if (aft > 0) md.add(r[i] + beat, g * a[i] * aft, natural / K.aftTau + palm, gone, 0, .5f + .5f * rng.bi()); }
    }
    // One course of the note: each partial in its two swings. `ratio` detunes the whole course (a pair a few cents apart, the
    // octave string), `level` scales it, `stiffMul` is the second string's stiffness against the first's, `most` caps its partials.
    // 1.16: a partial's own fade is the note's plus `lin` nepers a second per Hz and `quad` per Hz squared: the winding of a bass string takes the treble five times as fast as a plain one.
    void course(Modes& md, const GuitarKind::Kind& K, float hz, float B, float note, float tau1, float lin, float quad, float rg, Rng& rng, Rng& stroke, float ratio, float level, float stiffMul, int most, bool swing = true) const { // swing: the slow swell beside each partial (a second mode); the second string of a pair goes without, its partner gives the beat (1.13 cycle 34)
        for (int i = 0; i < std::min(parts, most); ++i) { if (std::fabs(a[i]) < top) continue; const float f = hz * r[i] * ratio;
            const float own = std::exp2(.25f * rng.bi() + .2f * stroke.bi()) * (i == 0 && !K.electric ? std::clamp(.7f + .06f * (note - 52), .7f, 1.f) : 1.f), fade = (6.9f / tau1 + (lin + quad * f) * f + .1151f * K.wear[3] * std::min(box[i] * box[i], 1.2f)) / own; // each partial fades its own way, never quite the same twice; an acoustic's low fundamental goes into the body
            const float rr = i == 0 || stiffMul == 1 ? r[i] * ratio : (i + 1) * std::sqrt((1 + B * stiffMul * (i + 1) * (i + 1)) / (1 + B * stiffMul)) * ratio;
            const float aft = i < 20 && swing ? std::min(.7f * K.aft * std::exp2(.8f * rng.bi()), .35f) : 0, beat = (rng.bi() > 0 ? 1 : -1) * (.06f + .14f * std::fabs(rng.bi())) / hz; // the slow swing: a few tenths of a hertz beside the partial, a swell rather than a chorus
            md.add(rr, g * a[i] * level * (1 - aft), fade, rg, 0, i < 2 ? 0 : .5f + .5f * rng.bi());
            if (aft > 0) md.add(rr + beat, g * a[i] * level * aft, fade / K.aftTau, rg, 0, .5f + .5f * rng.bi()); }
    }
};

} // namespace engine
