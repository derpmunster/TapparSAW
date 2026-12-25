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
#include <string_view>
#include "ChopLibrary.h"
#include "Params.h"

namespace engine {

constexpr int kChopTicks = 12;           // per beat, as written
constexpr int kChopScales = 8;
inline const char* const kChopScaleNames[kChopScales] = {"Minor", "Major", "Dorian", "Phrygian", "Mixolydian", "Lydian", "Harmonic minor", "Melodic minor"};
inline const int8_t kChopSteps[kChopScales][7] = {{0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 11}, {0, 2, 3, 5, 7, 9, 10}, {0, 1, 3, 5, 7, 8, 10}, {0, 2, 4, 5, 7, 9, 10}, {0, 2, 4, 6, 7, 9, 11}, {0, 2, 3, 5, 7, 8, 11}, {0, 2, 3, 5, 7, 9, 11}};
inline bool chopMinor(int scale) { return kChopSteps[std::clamp(scale, 0, kChopScales - 1)][2] == 3; }
// Semitones above the root for a scale degree (0 = root, 7 = the octave, negative below) and a chromatic alteration.
inline int chopSemis(int deg, int scale, int alt) { const int q = deg >= 0 ? deg / 7 : -((6 - deg) / 7), r = deg - 7 * q; return kChopSteps[std::clamp(scale, 0, kChopScales - 1)][r] + 12 * q + alt; }
inline bool chopLine(int role) { return role == 0 || role == 2; } // bass and lead are one note at a time

struct ChopNote { float at, len; int8_t deg, alt; float vel; uint8_t str = 0, how = 0; int8_t push = 0; uint8_t endBy = 0; int16_t key = -1; int8_t reach = 0, quick = 0; }; // in ticks while written, in beats once a pass is built
// A guitar performance's note (1.12, dev/GUITAR.md): `str` 1 to 6 is the string (low E first) and `deg` the fret, `alt` the capo shift
// for the key, `how` = kind | palm << 3 | stagger << 5, `push` ms off the beat as written. Kinds: 0 picked, 1 strum down, 2 strum up,
// 3 a muted hit, 4 hammer-on or pull-off, 5 slide, 6 harmonic, 7 bend (palm bits: quarter, half, full, bend and release; stagger bit 0: fast,
// bit 1: held plain, no vibrato). On a picked note stagger bit 0 asks for vibrato (1.12 round 4: the player decides, the engine shakes nothing on its own).
// `endBy` (1.12 round 3) says what ended the note once the pass is built: 0 as written, 1 the next pluck on the string (the finger
// landing damps it first), 2 the hand lifting for the next chord, 3 a late lift that rings into the next note, 4 a brushed string, 5 an
// open string left to ring.
// `key` (1.16): on a guitar or a bass, the key whose note this is, on the instrument's own strings (ChopNeck); -1 on anything else.
// `reach` (1.16): how far along the string the picking hand is, in 64ths of an octave: up towards the neck, down towards the bridge. `quick`: how much faster this stroke crosses the strings, in 32nds of a doubling.
// A stable sort for the audio thread (1.17): std::stable_sort asks the system for memory, this never does. A phrase's notes are nearly in order already, so it is as quick
template <class Before> void inOrder(ChopNote* a, int n, Before before) { for (int i = 1; i < n; ++i) if (before(a[i], a[i - 1])) { const ChopNote x = a[i]; int j = i; do { a[j] = a[j - 1]; --j; } while (j > 0 && before(x, a[j - 1])); a[j] = x; } }
enum { kPlayPick, kPlayDown, kPlayUp, kPlayChk, kPlayHammer, kPlaySlide, kPlayHarmonic, kPlayBend };
inline int chopKind(const ChopNote& x) { return x.how & 7; }
inline bool chopScrapes(const ChopNote& x) { return (x.how & 31) == (kPlayChk | 2 << 3); } // in a lick: the edge of the pick along a damped string, for as long as the note is
inline bool chopStrummed(const ChopNote& x) { const int k = chopKind(x); return k == kPlayDown || k == kPlayUp || k == kPlayChk; }
// The pitch a performance's note arrives at: its string, fret and capo, a bend's goal, a harmonic's partial. The picture, the piano roll and the MIDI file show it (1.14).
inline int chopPitch(const ChopNote& x, int tuning = 0) {
    static const int kStd[6] = {40, 45, 50, 55, 59, 64}; const int s = std::clamp(x.str - 1, 0, 5), k = chopKind(x), bend = x.how >> 3 & 3;
    if (k == kPlayHarmonic) return kStd[s] + (tuning > 0 && tuning < 3 ? (int)kTuningOffsets[tuning][s] : 0) + (x.deg == 5 ? 24 : x.deg == 7 ? 19 : x.deg == 4 || x.deg == 9 ? 28 : 12) + x.alt;
    return kStd[s] + x.deg + x.alt + (k == kPlayBend ? bend == 3 ? 2 : bend : 0);
}
// The strings a phrase is played on (1.16; Synth::neck makes it). A guitar or a bass plays a phrase where it has notes: a bass line has its root within an octave of the
// lowest string, and nothing goes under that string or over the last fret. Until 1.15 a bass line in A went to 27.5 Hz on a bass guitar, whose lowest string is 41 Hz.
struct ChopNeck {
    int strings = 0, frets = 22, tuning = 0;  // no strings: not a guitar
    int std[6] = {}, open[6] = {};            // every open string as the key that sounds it: in standard tuning, which written frets count from, and as it is tuned
    int shape = 0;                            // a baritone's strings lie five semitones under a guitar's: its player fingers a phrase that much higher
    int six = 0, bass = 0;                    // a guitar's six strings, a fourth and a third apart; a bass: four strings, one note at a time
    int hot = 0;                              // through an amp in overdrive, where a whole chord is mud: its player takes the root and the fifth
    int piano = 0;                            // no strings to pluck, but keys: a piano or an electric piano, and a pianist for its phrases
    int low = 0;                              // its player tunes down for a riff rather than move it up the neck (1.17), see chopLickShift
    int lo() const { int l = 127; for (int s = 0; s < strings; ++s) l = std::min(l, open[s]); return l; }
    int top() const { int t = 0; for (int s = 0; s < strings; ++s) t = std::max(t, open[s]); return t + frets; }
    int inside(int key) const { while (key < lo()) key += 12; while (key > top()) key -= 12; return key; }
    // The string for a note: the lowest fret, among the strings `taken` leaves free (a bit each); -1 if none has it.
    int stringFor(int key, int taken = 0) const { int best = -1, bestFret = 99; for (int s = 0; s < strings; ++s) { const int f = key - open[s]; if (f >= 0 && f <= frets && f < bestFret && !(taken >> s & 1)) { best = s; bestFret = f; } } return best; }
    bool operator==(const ChopNeck& o) const { return !std::memcmp(this, &o, sizeof o); }
};
constexpr int kChopMost = 1024; // notes in one pass, Flair included; the longest phrase has about 300

inline int chopCode(char c) { if (c >= 'A' && c <= 'Z') return c - 'A'; if (c >= 'a' && c <= 'z') return c - 'a' + 26; if (c >= '0' && c <= '9') return c - '0' + 52; return c == '-' ? 62 : 63; }
// A guitar performance as written (ChopInfo::play): the voicings (how many, then six frets + 1 per voicing, 0 for a string not
// played), then events of nine characters: start (2), length (2), the voicing or the fret, the strings as six bits, velocity
// step, kind + 8 x palm, (push + 8) + 16 x stagger. A strum becomes one note per string. Returns the count, 0 without one.
// A solo may be longer than its phrase (1.14), eight bars over the phrase's two bars of chords: its text then starts with 32 + its bars.
// A lick (1.16) is a performance and nothing else: 48 ticks a beat, its pushes in steps of 3 ms, and 32 on the kind marks the one stroke that goes into the echo.
inline bool chopIsLick(int index) { return index >= kNumPhrases; }
inline bool chopByPiano(int index); // written for a pianist's two hands (1.16, ChopPiano.h)
inline int chopBars(const ChopInfo& c, bool guitar) { const int k = guitar && c.play ? chopCode(c.play[0]) : 0; return std::max(1, k > 32 ? k - 32 : (int)c.bars); }
inline int chopMeter(const ChopInfo& c) { return c.genre == kLicks && c.bars == 6 ? 3 : 4; } // beats in a bar: a waltz is eight bars of three, as long as six of four (1.16)
inline int chopBarCount(const ChopInfo& c, bool guitar) { return chopBars(c, guitar) * 4 / chopMeter(c); } // the bars a player counts
inline int decodePlay(int index, ChopNote* out, int most) {
    if (index < 0 || index >= kNumChops || !kChops[index].play) return 0;
    const bool lick = chopIsLick(index); const float fine = lick ? .25f : 1.f; const int lean = lick ? 3 : 1;
    const char* s = kChops[index].play; int n = 0; if (chopCode(*s) > 32) ++s; const int nv = std::min(chopCode(*s++), 16); int8_t fret[16][6];
    for (int v = 0; v < nv; ++v) for (int k = 0; k < 6; ++k) fret[v][k] = (int8_t)(chopCode(*s++) - 1);
    for (; s[0] && s[1] && s[2] && s[3] && s[4] && s[5] && s[6] && s[7] && s[8] && n < most; s += 9) {
        const int at = chopCode(s[0]) << 6 | chopCode(s[1]), len = chopCode(s[2]) << 6 | chopCode(s[3]), c = chopCode(s[4]), mask = chopCode(s[5]); const float vel = (chopCode(s[6]) + 1) / 64.f;
        const int kp = chopCode(s[7]), ps = chopCode(s[8]); const uint8_t how = (uint8_t)((kp & 7) | ((kp >> 3) & 3) << 3 | (ps >> 4 & 3) << 5 | (kp >> 5) << 7); const int8_t push = (int8_t)(((ps & 15) - 8) * lean);
        if ((kp & 7) == kPlayDown || (kp & 7) == kPlayUp || (kp & 7) == kPlayChk) { if (c >= nv) continue; for (int k = 0; k < 6 && n < most; ++k) if ((mask >> k & 1) && fret[c][k] >= 0) out[n++] = {at * fine, len * fine, fret[c][k], 0, vel, (uint8_t)(k + 1), how, push}; }
        else { int k = 0; while (k < 5 && !(mask >> k & 1)) ++k; out[n++] = {at * fine, len * fine, (int8_t)(chopByPiano(index) ? c : std::min(c, 24)), 0, vel, (uint8_t)(k + 1), how, push}; }
    }
    return n;
}
// Lowest note of a phrase's root for each role, by pitch class: bass from A1, chords and arps from A3, leads from E4.
inline int chopRootNote(int role, int pc) { const int r = ((pc % 12) + 12) % 12; return role == 0 ? 33 + (r - 9 + 12) % 12 : role == 2 ? 64 + (r - 4 + 12) % 12 : 57 + (r - 9 + 12) % 12; }
// The strings a lick is written for (ChopInfo::inst), low to high, as the keys that sound them: guitar, banjo (its short fifth string last), mandolin, ukulele, bass (the low B last). And a piano's two hands: what the left and the right count their keys from.
enum { kLickGuitar, kLickBanjo, kLickMandolin, kLickUkulele, kLickBass, kLickKeys, kLickKinds };
inline constexpr int kLickOpen[kLickKinds][6] = {{40, 45, 50, 55, 59, 64}, {50, 55, 59, 62, 67, 67}, {55, 62, 69, 76, 76, 76}, {60, 64, 67, 69, 69, 69}, {40, 45, 50, 55, 35, 35}, {24, 45, 0, 0, 0, 0}}, kLickStrings[kLickKinds] = {6, 5, 4, 4, 5, 0};
inline bool chopByPiano(int index) { return chopIsLick(index) && kChops[index].inst == kLickKeys; }
// The key a lick's note sounds, as written: a harmonic's partial and a bend's goal included.
inline int chopLickKey(const ChopInfo& c, const ChopNote& x, bool goal = false) {
    const int s = std::clamp(x.str - 1, 0, 5), k = chopKind(x), o = kLickOpen[c.inst][s], b = x.how >> 3 & 3;
    return k == kPlayHarmonic ? o + (x.deg == 5 ? 24 : x.deg == 7 ? 19 : x.deg == 4 || x.deg == 9 ? 28 : 12) : o + x.deg + (goal && k == kPlayBend ? b == 3 ? 2 : b : 0);
}
// The phrase as written, in ticks. Returns the count.
inline int decodeChop(int index, ChopNote* out, int most) {
    if (index < 0 || index >= kNumChops) return 0;
    if (chopIsLick(index)) { // a lick on a sound that has no strings: its notes, without the hand's noises
        const ChopInfo& c = kChops[index]; const int root = chopRootNote(c.role, c.root), n = decodePlay(index, out, most); int k = 0;
        for (int i = 0; i < n; ++i) { ChopNote x = out[i]; if ((chopKind(x) == kPlayChk && !chopScrapes(x)) || (c.inst == kLickKeys && x.str > 2)) continue; const int q = chopLickKey(c, x, true) - root, o = q >= 0 ? q / 12 : -((11 - q) / 12), r = q - 12 * o; int d = 6; while (d > 0 && kChopSteps[c.scale][d] > r) --d;
            out[k++] = {x.at, x.len, (int8_t)std::clamp(d + 7 * o, -24, 39), (int8_t)(r - kChopSteps[c.scale][d]), x.vel}; }
        return k;
    }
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
    int32_t lent = 0;      // 1: the lick a preset opened with (1.16). It leaves with the preset; a phrase you chose yourself stays
    int32_t player = 1;    // a bass phrase has a player on a synth sound too (1.16). 0 in a project from before with a phrase on: it plays as it did, until the Variance knob moves or another phrase is picked
    bool operator==(const ChopSettings& o) const { return !std::memcmp(this, &o, sizeof o); }
    bool operator!=(const ChopSettings& o) const { return !(*this == o); }

    static constexpr int kFields = 33;
    void toInts(int32_t* v) const { int k = 0; for (int32_t x : {on, chop, key, scale, octave, speed, swing, loose, hold, flair, seed}) v[k++] = x; for (const Part& p : part) for (int32_t x : {p.every, p.len, p.pos, p.amount}) v[k++] = x; for (int32_t x : {genre, sub, role, page, lent, player}) v[k++] = x; }
    // Anything out of range falls back to its default, so a damaged file plays something sensible.
    void fromInts(const int32_t* v, int count) {
        const ChopSettings d; *this = d; int32_t* f[kFields] = {&on, &chop, &key, &scale, &octave, &speed, &swing, &loose, &hold, &flair, &seed};
        int k = 11; for (Part& p : part) for (int32_t* x : {&p.every, &p.len, &p.pos, &p.amount}) f[k++] = x; for (int32_t* x : {&genre, &sub, &role, &page, &lent, &player}) f[k++] = x;
        static const int lo[kFields] = {0, 0, -1, 0, -2, 0, -1, 0, 0, 0, INT32_MIN, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, -1, -1, -1, 0, 0, 0};
        static const int hi[kFields] = {1, kNumChops - 1, 11, kChopScales, 2, 2, 100, 1, 1, 1, INT32_MAX, 8, 16, 2, 100, 8, 16, 2, 100, 8, 16, 2, 100, 8, 16, 2, 100, kChopGenres - 1, kChopSubsMost - 1, kChopRoles - 1, 1000, 1, 1};
        for (int i = 0; i < kFields && i < count; ++i) if (v[i] >= lo[i] && v[i] <= hi[i]) *f[i] = v[i];
        if (count < kFields) player = !on;
    }
};
inline int lickNamed(const char* name) { for (int i = kNumPhrases; i < kNumChops; ++i) if (!std::strcmp(kChops[i].name, name)) return i; return -1; } // a preset opens with the lick of its own name
inline const char* const kFlairParts[4] = {"Fills", "Variations", "Hits", "Pauses"};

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

#include "ChopHands.h"
#include "ChopPiano.h"
#include "ChopTime.h"
#include "ChopTurns.h"
#include "ChopGuitarist.h"

// One pass of a phrase: the notes in beats from the start of the pass, sorted by start. `pass` counts passes from the start
// of the song (or from the key press), so Flair falls on the same bars every time. Returns the count.
// With `guitar` set, a phrase written as a guitar performance plays that way (its strings, frets, strokes), the capo shift for the
// key of pitch class `rootPc` in each note's `alt`; otherwise, and for any other instrument, its notes.
// `neck` puts the notes on the instrument's strings (1.16): then every note knows its key, for a held chord that is major (0), minor (1) or neither (-1).
// `held` is that chord whole, a bit for each semitone over its root: a lick plays its seventh or its fourth too.
// `vary` (1.16, the Variance knob) is how much a guitarist's playing changes from stroke to stroke and from one time round to the next: 0 not at all, .5 as a session player's, 1 never twice the same.
// The key a phrase of plain notes has its root on, on these strings: a bass within an octave of its lowest string, the rest where the whole phrase fits.
inline int chopHome(const ChopSettings& s, const ChopInfo& info, int rootPc, const ChopNeck& neck) {
    const int lo = neck.lo(), top = neck.top(); int home = chopRootNote(info.role, rootPc); if (info.role == 0) return std::max(lo, lo + ((home - lo) % 12 + 12) % 12 + 12 * s.octave);
    ChopNote w[kChopMost]; const int m = decodeChop(std::clamp((int)s.chop, 0, kNumChops - 1), w, kChopMost); int under = 99, over = -99; for (int i = 0; i < m; ++i) { const int q = chopSemis(w[i].deg, info.scale, w[i].alt); under = std::min(under, q); over = std::max(over, q); }
    home += 12 * s.octave; while (home + over > top && home + under - 12 >= lo) home -= 12; while (home + under < lo && home + over + 12 <= top) home += 12; return home;
}
inline int chopOnNeck(ChopNote* out, int n, const ChopSettings& s, const ChopInfo& info, bool perf, int rootPc, int minor, uint32_t held, const ChopNeck& neck);
// A song changes its chord on a bar line or in the middle of a bar, and what a hand strikes a few milliseconds before that would sound in the old one, for as long as it rings. There no hand is early (1.16): the whole stroke moves onto the line. In beats.
inline void chopOnLine(ChopNote* out, int n, float beats, float step, float soon) {
    bool moved = false; for (float line = step; line < beats - .01f; line += step) { float first = line; for (int i = 0; i < n; ++i) if (out[i].str != kChopFoot && (!out[i].str || chopKind(out[i]) != kPlayChk) && out[i].at > line - soon) first = std::min(first, out[i].at);
        if (first < line) { moved = true; for (int i = 0; i < n; ++i) if (out[i].at >= first && out[i].at < line + soon) out[i].at += line - first; } }
    if (moved) inOrder(out, n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
}
// How loud most of a pass's notes are.
inline float chopUsual(const ChopNote* n, int count) { float v[kChopMost]; int k = 0; for (int i = 0; i < count && k < kChopMost; ++i) if (n[i].str != kChopFoot) v[k++] = n[i].vel; if (!k) return .8f; std::nth_element(v, v + (k - 1) / 2, v + k); return v[(k - 1) / 2]; }
inline int buildChopPass(const ChopSettings& s, long pass, ChopNote* out, int most, bool guitar = false, int rootPc = 9, float human = .35f, bool fingers = true, int tuning = 0, const ChopNeck* neck = nullptr, int minor = -1, uint32_t held = 1, float vary = .5f) {
    const int heldPc = rootPc; if (neck) rootPc += neck->shape; // a baritone's A shape sounds E
    const int index = std::clamp((int)s.chop, 0, kNumChops - 1); const ChopInfo& info = kChops[index]; const long take = vary < .005f ? 0 : pass; // with no variance every time round is the first one again; Flair still counts its bars
    const bool lick = chopIsLick(index), keys = !guitar && chopByPiano(index), pianist = !guitar && chopOnPiano(s, neck && neck->piano, vary), perf = keys || (guitar && info.play && !chopByPiano(index) && (lick || !(neck && neck->bass && info.role == 0))); /* a bass line on a bass goes through a bass player's hands, written performance or not */ const int bars = chopBars(info, perf), end = bars * 4 * kChopTicks, role = info.role; const bool line = chopLine(role) && !perf;
    int n = perf ? decodePlay(index, out, most) : decodeChop(index, out, most); if (!n) return 0;
    int lo = 99, hi = -99; for (int i = 0; i < n; ++i) { lo = std::min(lo, (int)out[i].deg); hi = std::max(hi, (int)out[i].deg); }
    static thread_local ChopNote foot[64]; int feet = 0; // a pianist's pedal: nothing changes it but the hands' own time
    if (keys) { int k = 0; for (int i = 0; i < n; ++i) if (out[i].str != kRightFoot) out[k++] = out[i]; else if (feet < 64) foot[feet++] = out[i]; n = chopPianoTurns(out, k, most - 64, info, take, (uint32_t)s.seed, index, vary); }
    int reach = 5; if (keys) {} else if (perf && lick) { reach = chopReach(out, n);
        if (const float over = std::max(0.f, vary - .5f), often = 5.2f * std::min(vary, .5f) + 7 * over; often > .01f) { ChopTurns t(out, n, most, info, (float)end); t.play(take, (uint32_t)s.seed, index, often, 4 * over, 1 + 4 * over); n = t.n; } // the first time as written, where no bar repeats another, then what a player changes
        const int shift = chopLickShift(info, rootPc, neck && neck->low); for (int i = 0; i < n; ++i) out[i].alt = (int8_t)shift; }
    else if (perf) { int shift = ((rootPc - 9) % 12 + 12) % 12; if (shift > 4) shift -= 12;
        // written in A: the capo moves it to the key, as low on the neck as the phrase allows. In drop D or DADGAD (1.13) a lowered string reaches two frets
        // further down, and a note that would fall under its own nut moves to a lowered string below that has its pitch, so a riff in D lands on the low D
        static const int kStd[6] = {40, 45, 50, 55, 59, 64}; auto off = [&](int s) { return tuning > 0 && tuning < 3 && s >= 0 && s < 6 ? (int)kTuningOffsets[tuning][s] : 0; };
        int low = 99; for (int i = 0; i < n; ++i) low = std::min(low, (int)out[i].deg - off(out[i].str - 1));
        if (low + shift < 0 && tuning > 0) {
            struct Undo { int i; uint8_t str; int8_t deg; } undo[kChopMost]; int undoN = 0; bool ok = true;
            for (int i = 0; i < n && ok; ++i) { const int s = out[i].str - 1; if (s < 0 || s > 5 || (out[i].how & 7) == 6 || out[i].deg + shift - off(s) >= 0) continue;
                const int pitch = kStd[s] + out[i].deg + shift; int to = -1, up = 0;
                auto free = [&](int t) { if ((out[i].how & 7) == 3) return true; for (int j = 0; j < n; ++j) if (j != i && out[j].str - 1 == t && std::fabs(out[j].at - out[i].at) < 1.5f) return false; return true; }; // free unless the same stroke already has it (a muted hit lands anywhere); an earlier note on it ends, as on the guitar
                for (int t = s - 1; t >= 0 && to < 0; --t) { const int f = pitch - kStd[t] - off(t); if (off(t) < 0 && f >= 0 && f <= 12 && free(t)) to = t; } // only a lowered string: what standard tuning could do, it does the same in every tuning
                for (int t = 0; t < 6 && to < 0; ++t) { const int f = pitch + 12 - kStd[t] - off(t); if (off(t) < 0 && f >= 0 && f <= 12 && free(t)) { to = t; up = 12; } } // else the octave above, as a player would rather than move the whole riff up
                if (to < 0) { ok = false; break; }
                undo[undoN++] = {i, out[i].str, out[i].deg}; out[i].str = (uint8_t)(to + 1); out[i].deg = (int8_t)(pitch + up - kStd[to] - shift); }
            if (!ok) { for (int k = 0; k < undoN; ++k) { out[undo[k].i].str = undo[k].str; out[undo[k].i].deg = undo[k].deg; } shift += 12; }
        } else if (low + shift < 0) shift += 12;
        for (int i = 0; i < n; ++i) out[i].alt = (int8_t)shift; } // written in A: the capo moves it to the key, as low on the neck as the phrase allows (a riff on the open E string stays there)
    auto remove = [&](int i) { out[i] = out[--n]; };
    auto add = [&](float at, float len, int deg, int alt, float vel, const ChopNote* like = nullptr) { if (n < most && len > 0 && at < end) { out[n] = {at, std::min(len, end - at), (int8_t)std::clamp(deg, -24, 39), (int8_t)std::clamp(alt, -1, 2), std::clamp(vel, 1 / 16.f, 1.f)}; if (like) { out[n].deg = like->deg; out[n].alt = like->alt; out[n].str = like->str; out[n].how = like->how; out[n].push = like->push; } ++n; } };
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

    // a bass phrase that is only notes, on a bass, on a guitar's low strings, under a pianist's left hand or on a synth sound (1.16): a player makes a line of it
    const float vary0 = !guitar && !keys && !pianist ? chopKeysVary(s, vary) : vary; const bool synth = !guitar && !keys && !pianist && vary0 > 0, low = synth || (pianist && role == 0), bassist = low || (guitar && !perf && role == 0 && neck && neck->strings);
    auto fold = [&] { for (int i = 0; i < n; ++i) { while (out[i].deg > hi + 3) out[i].deg = (int8_t)(out[i].deg - 7); while (out[i].deg < lo - 3) out[i].deg = (int8_t)(out[i].deg + 7); } }; // what Flair moved stays near the phrase
    if (bassist && !lick) { if (low) fold(); const int home = low ? chopRootNote(0, heldPc) + 12 * s.octave : chopHome(s, info, heldPc, *neck), lowest = low ? std::min(home, 28) : neck->lo(), top = low ? home + 28 : neck->top(); // on keys the line goes no lower than a bass guitar's
        n = chopBassLine(out, n, most, bars, take, info, (uint32_t)s.seed, index, home, lowest, top, chopScaleFor(s, info.scale, minor), !(s.flair && s.part[0].every > 0 && s.part[0].amount > 0), vary0, low);
        if (pianist) { int k = 0; for (int i = 0; i < n; ++i) if (chopKind(out[i]) != kPlayChk) out[k++] = out[i]; n = k; } } // no string to deaden
    std::sort(out, out + n, [lick](const ChopNote& a, const ChopNote& b) { return a.at != b.at ? a.at < b.at : lick && a.str != b.str ? a.str < b.str : a.deg < b.deg; });
    if (line) { // one at a time: a note ends where the next begins (a written overlap of a tick is a slide and stays)
        int k = 0; for (int i = 0; i < n; ++i) { if (k && out[k - 1].at == out[i].at) { out[k - 1] = out[i]; continue; } out[k++] = out[i]; } n = k;
        for (int i = 0; i + 1 < n; ++i) if (out[i].at + out[i].len > out[i + 1].at + 1.01f) out[i].len = std::max(.5f, out[i + 1].at - out[i].at);
        if (!bassist) fold();
    } else { // the same note twice at once is one note
        int k = 0; for (int i = 0; i < n; ++i) { bool twice = false; for (int j = k - 1; j >= 0 && out[j].at == out[i].at; --j) twice |= out[j].deg == out[i].deg && out[j].alt == out[i].alt && out[j].str == out[i].str; if (!twice) out[k++] = out[i]; } n = k;
    }
    if (perf && !lick) { // one note at a time on a string: it ends where the next on that string begins; the hand is never dead on the beat
        auto trim = [&]() { for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) if (j != i && out[j].str == out[i].str && out[j].at > out[i].at + .01f && out[i].at + out[i].len > out[j].at + 1.01f) { const int kj = out[j].how & 7; out[i].len = std::max(.5f, out[j].at - out[i].at + (kj == 4 || kj == 5 || kj == 7 ? 1 : 0)); } }; // a hammer, slide or bend takes over the ringing string: it keeps a tick of overlap (1.13: a chord's string too)
        trim();
        const float tick = info.bpm / 5000.f, h = .5f + human, wide = chopWander(vary); // ms to ticks at the written tempo; the Human knob scales every slop below, and Variance what wanders
        { // every note has its own length (1.12 round 3, dev/GUITAR.md): a plucked string rings until the next pluck on it (the finger lands a
          // moment before), until the hand lifts for the next chord (early, the fingers staggered, a finger that stays put or an open string
          // not lifted at all), until a finger brushes it, or it just rings. A written length is the least a note rings.
            const bool tight = info.genre == 4 && info.sub != 2 && role == 1; auto palmed0 = [](const ChopNote& x) { return ((x.how >> 3) & 3) > 0; }; // heavy metal, hard rock and punk rhythm
            ChopDice e{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)take, 31)};
            auto ms = [&](float lo, float hi) { return (lo + (hi - lo) * e.next()) * tick * h; };
            static thread_local int nextOn[kChopMost]; static thread_local float wasEnd[kChopMost];
            for (int i = 0; i < n; ++i) { nextOn[i] = -1; wasEnd[i] = out[i].at + out[i].len; for (int j = 0; j < n; ++j) if (j != i && out[j].str == out[i].str && out[j].at > out[i].at + .01f && (nextOn[i] < 0 || out[j].at < out[nextOn[i]].at)) nextOn[i] = j; }
            for (int i = 0; i < n; ++i) {
                const int k = out[i].how & 7, j = nextOn[i]; const float endI = wasEnd[i]; ChopNote& x = out[i]; x.endBy = 0;
                if (k == 3 || k == 6) continue; // a muted hit and a harmonic are as long as written
                if (tight) { // 1.14: a driven electric's riff: a stab, a chug and a rest are as long as written, give or take the hand; only a string picked again at once is touched by the pick first
                    const float cut = palmed0(x) ? 0 : ms(8, 26); if (j >= 0 && out[j].at - endI <= 1.01f) x.len = std::max(.5f, out[j].at - x.at - cut); else { x.len = std::max(.5f, x.len + ms(-10, 10)); x.endBy = 2; continue; } x.endBy = 1; continue; }
                if (role == 2 && k != 1 && k != 2) { // 1.14: a solo is one line: a note rings until the pick or the finger of the next one stops it, 10 to 50 ms before (another string: that much before, or a little after), and only a rest lets go of it
                    int nx = -1; for (int m = 0; m < n; ++m) if (out[m].at > x.at + .01f && (nx < 0 || out[m].at < out[nx].at)) nx = m;
                    if (j >= 0 && out[j].at - endI <= 1.01f) { const int kj = out[j].how & 7; if (kj == 4 || kj == 5 || kj == 7) continue; const float u = e.next(); x.len = std::max(.5f, out[j].at - x.at - (10 + 42 * u * std::sqrt(u)) * tick * h); x.endBy = 1; }
                    else if (nx >= 0 && std::fabs(out[nx].at - endI) <= 1.01f) { x.len = std::max(.5f, out[nx].at - x.at + ms(-34, 12)); x.endBy = 1; }
                    else { x.len = std::max(.5f, x.len + ms(-20, 20)); x.endBy = x.len > endI - x.at ? 3 : 2; }
                    continue; }
                const bool strum = k == 1 || k == 2, thumb = fingers && x.str <= 3, open = x.deg + x.alt <= 0, palmed = ((x.how >> 3) & 3) > 0;
                if (j >= 0 && (out[j].at - endI <= 1.01f || (strum && out[j].at - endI <= 24.01f))) { // the string is used again where this note ends (a strum rings to the next strum)
                    const int kj = out[j].how & 7; if (kj == 4 || kj == 5 || kj == 7) continue; // the hand changes the note instead: it must still ring into it
                    if (out[j].deg == x.deg || open) { x.len = std::max(.5f, out[j].at - x.at - (palmed ? ms(4, 70) : ms(thumb ? 25 : 12, thumb ? 55 : 35))); x.endBy = 1; } // plucked again in place: the finger (or the pressing finger) lands on the ringing string first; under the palm the pressure differs hit to hit, a chug dies 4 to 70 ms before the next pick (1.13)
                    else { ChopDice g{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)take, 500 + (uint32_t)std::lround(out[j].at * 4))}; const bool late = g.next() < .12f; const float early = (20 + 40 * g.next()) * tick * h; // the hand moves to the next chord: every finger of that change lifts around the same early moment, each its own bit later
                        if (late) { x.len = std::max(.5f, out[j].at - x.at); x.endBy = 3; } else { x.len = std::max(.5f, out[j].at - x.at - early - ms(0, 40)); x.endBy = 2; } }
                    continue;
                }
                int g = 0; for (int m = 0; m < n; ++m) g += std::fabs(wasEnd[m] - endI) < .01f && (out[m].how & 7) != 3; // notes ending together: a chord let go
                if (g >= 2) {
                    if (open) { x.len = std::min(x.len + 48, (j >= 0 ? out[j].at : (float)end) - x.at); x.endBy = 5; } // an open string is under no finger: it rings on
                    else { ChopDice g2{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)take, 900 + (uint32_t)std::lround(endI * 4))}; const bool late = g2.next() < .12f; const float early = (20 + 40 * g2.next()) * tick * h;
                        if (late) { x.len += ms(10, 30); x.endBy = 3; } else { x.len = std::max(.5f, x.len - early - ms(0, 40)); x.endBy = 2; } }
                } else if (!strum) { x.len = std::max(.5f, x.len + (palmed ? ms(-45, 45) : ms(-20, 20))); x.endBy = x.len > wasEnd[i] - x.at ? 3 : 2; } // one note let go: a little early or late, never on the grid; under the palm the pressure sets how long a chug rings, hit by hit (1.13)
            }
            for (int b = 0; b < bars; ++b) if (e.next() < .08f + .2f * human && role != 2) { // a finger brushes a treble string by accident now and then; never in a solo, where it cut the held note short (1.14)
                int pick = -1, seen = 0; for (int i = 0; i < n; ++i) if (out[i].str >= 5 && out[i].at >= b * 48 && out[i].at < (b + 1) * 48 && out[i].len > 6 && (out[i].how & 7) == 0 && e.next() * ++seen < 1) pick = i;
                if (pick >= 0) { out[pick].len = std::min(out[pick].len, ms(80, 120) / h); out[pick].endBy = 4; }
            }
            trim(); // what was let ring ends where its string is used again
        }
        ChopDice d{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)take, 77)};
        float drift[64] = {}; for (int b = 1; b < std::min(64, bars + 1); ++b) drift[b] = std::clamp(drift[b - 1] + (d.next() - .5f) * 6 * tick * h * wide, -6 * tick * h * wide, 6 * tick * h * wide); // one pulse: the player's time wanders a little, bar to bar, and every finger rides it
        float last = -1, move = 0, prevAt = -99; int prevStr = 0;
        for (int i = 0; i < n; ++i) {
            if (out[i].at != last) { last = out[i].at; move = (out[i].push + (d.next() - .5f) * 8 * wide) * tick; } // pushed or pulled as written, and never twice the same
            float finger = 0; const int k = out[i].how & 7;
            if (fingers && (k == 0 || k == 4 || k == 7)) { // the fingers differ because the hand does: the thumb free and early, the index precise, the middle a touch late, the ring late and later still after the middle
                const int st = out[i].str; finger = (st <= 3 ? -3 + 4 * d.next() : st == 4 ? -2 + 4 * d.next() : st == 5 ? 4 * d.next() : 2 + 6 * d.next() + (prevStr == 5 && out[i].at - prevAt < 6.5f ? 3 : 0)) * tick * h;
                prevAt = out[i].at; prevStr = st; }
            if (out[i].at > .5f) out[i].at = std::max(.5f, out[i].at + move + finger + drift[std::min(63, (int)(out[i].at / 48))]);
        }
    }

    ChopInfo part = info; if (pianist) { n = chopPianoPart(out, n, most, foot, feet, part, heldPc, chopRootNote(role, heldPc), chopScaleFor(s, info.scale, minor), (float)end, (uint32_t)s.seed, index, take, vary); n = chopPianoTurns(out, n, most - 64, part, take, (uint32_t)s.seed, index, vary); }

    // swing: every second eighth (or sixteenth, if the phrase has any) comes late; at 100 it is a triplet
    const int sw = s.swing >= 0 ? s.swing : info.swing;
    if (sw > 0) {
        bool six = false; for (int i = 0; i < n; ++i) six |= std::fmod(out[i].at, 6.f) > 2.5f && std::fmod(out[i].at, 6.f) < 3.5f;
        const float grid = six ? 3.f : 6.f, late = sw / 100.f * grid / 3;
        auto shift = [&](float t) { const float q = t / grid, r = std::round(q); return std::fabs(q - r) < .02f && ((long)r & 1) ? t + late : t; };
        for (int i = 0; i < n; ++i) { const float a = shift(out[i].at), e = shift(out[i].at + out[i].len); out[i].at = a; out[i].len = std::max(.5f, e - a); }
    }
    if (synth) chopBassKeys(out, n, bars, take, info, (uint32_t)s.seed, index, vary0); else if (bassist) chopBassFeel(out, n, bars, take, info, (uint32_t)s.seed, index, human, vary);
    if (keys) n = chopPianoFeel(out, n, most, foot, feet, s, info, rootPc, minor, held, take, (uint32_t)s.seed, index, vary); else if (pianist) n = chopPianoFeel(out, n, most, foot, feet, s, part, heldPc, -1, 1, take, (uint32_t)s.seed, index, vary); // its notes have the key and the chord already
    else if (perf && lick) n = chopLickFeel(out, n, bars, take, info, (uint32_t)s.seed, index, human, fingers, vary);
    if (s.loose) { ChopDice d{chopHash((uint32_t)s.seed, (uint32_t)index, (uint32_t)pass, 99)}; for (int i = 0; i < n; ++i) { const float j = (d.next() - .5f) * .5f, v = (d.next() - .5f) * .16f; if (out[i].at > .5f) out[i].at += j; out[i].vel = std::clamp(out[i].vel + v, 1 / 16.f, 1.f); } }
    const float beat = (s.speed == 0 ? 2.f : s.speed == 2 ? .5f : 1.f) / kChopTicks; // ticks to beats
    for (int i = 0; i < n; ++i) { out[i].at = std::max(0.f, out[i].at) * beat; out[i].len *= beat; }
    std::sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
    if (perf && lick && !keys) chopOneHand(out, n, reach, .03f * info.bpm / 60);
    const float soon = 45 * info.bpm / 5000.f * beat, half = chopMeter(info) == 3 ? 3.f : 2.f, all = end * beat;
    if (keys || pianist) chopSway(out, n, all, beat * kChopTicks, take, info, (uint32_t)s.seed, index, .35f, vary); if (keys || pianist || synth) chopOnLine(out, n, all, half, soon);
    if (synth) for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const float gap = (i + 1 < n ? out[i + 1].at : all + out[0].at) - x.at; x.len = x.endBy ? gap + beat : std::max(.01f, std::min(x.len, gap - .002f)); x.endBy = 0; } // a written slide runs into the next note; every other note ends before it, so the next one is struck
    if (!neck || !neck->strings) return n;
    n = chopOnNeck(out, n, s, info, perf, heldPc, minor, held, *neck);
    if (perf && !lick) n = chopPerfHands(out, n, most, (float)bars, beat * kChopTicks, take, info, (uint32_t)s.seed, index, human, *neck, vary); // written stroke by stroke
    else if (!perf && !(neck->bass && role < 2)) n = chopGuitarHands(out, n, most, (float)bars, beat * kChopTicks, take, info, (uint32_t)s.seed, index, human, fingers, chopScaleFor(s, info.scale, minor), *neck, vary);
    chopSway(out, n, all, beat * kChopTicks, take, info, (uint32_t)s.seed, index, human, vary, neck->hot != 0); chopOnLine(out, n, all, half, soon); chopTouch(out, n, beat * kChopTicks, take, info, (uint32_t)s.seed, index, vary); return n;
}
inline int chopOnNeck(ChopNote* out, int n, const ChopSettings& s, const ChopInfo& info, bool perf, int rootPc, int minor, uint32_t held, const ChopNeck& neck) {
    const int lo = neck.lo(), top = neck.top();
    if (perf && chopIsLick(std::clamp((int)s.chop, 0, kNumChops - 1))) n = chopLickOnNeck(out, n, s, info, minor, held, neck);
    else if (!perf) { // notes in scale steps: the phrase as a whole goes to the octave where the instrument has it, and what still lies outside moves by an octave of its own
        const int scale = chopScaleFor(s, info.scale, minor), home = chopHome(s, info, rootPc, neck);
        for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; x.key = (int16_t)neck.inside(home + chopSemis(x.deg, scale, x.alt)); if (info.role == 0 && neck.bass) x.str = (uint8_t)(std::max(neck.stringFor(x.key), 0) + 1); } // a bass player's note has a string
    } else { // a guitar performance: strings and frets as written for six strings in A, the capo in `alt`
        static const int kGuitar[6] = {40, 45, 50, 55, 59, 64}; const bool turn = s.scale == 0 && minor >= 0 && chopMinor(info.scale) != (minor == 1); // a held minor chord under a major phrase, or the reverse, moves the third
        auto written = [&](const ChopNote& x) { const int str = std::clamp(x.str - 1, 0, 5), base = str < neck.strings && (neck.six || neck.bass) ? neck.std[str] : kGuitar[str] + (neck.bass ? neck.std[0] - 40 : 0);
            if (chopKind(x) == kPlayHarmonic) { const int o = str < neck.strings && (neck.six || neck.bass) ? neck.open[str] : base; return o + (x.deg == 5 ? 24 : x.deg == 7 ? 19 : x.deg == 4 || x.deg == 9 ? 28 : 12) + x.alt; } // it rings where the string is; the touched fret says which
            int third = 0; if (turn) { const int semi = ((kGuitar[str] + x.deg - 9) % 12 + 12) % 12; third = minor == 1 && semi == 4 ? -1 : minor == 0 && semi == 3 ? 1 : 0; }
            return base + x.deg + x.alt + third; };
        int out0[7] = {}, best = 0; if (n) for (int i = 0; i < n; ++i) { const int q = written(out[i]) + 12 * s.octave, over = chopKind(out[i]) == kPlayHarmonic ? top + 12 : top; for (int k = -3; k <= 3; ++k) out0[k + 3] += q + 12 * k < lo || q + 12 * k > over; } // whole octaves that leave the fewest notes outside, the nearest first
        for (int d = 0; d <= 3; ++d) for (int k : {-d, d}) if (out0[k + 3] < out0[best + 3]) best = k;
        for (int i = 0; i < n; ++i) { const int q = written(out[i]) + 12 * (s.octave + best); const bool harm = chopKind(out[i]) == kPlayHarmonic; const int key = harm && q <= top + 12 && q >= lo ? q : neck.inside(q); out[i].key = (int16_t)key;
            const int str = out[i].str - 1; if (harm && str < neck.strings) continue; const int f = str < neck.strings ? key - neck.open[str] : -1; if (f >= 0 && f <= neck.frets && (neck.six || neck.bass)) continue; // the string and the fret as written
            int taken = 0; for (int j = 0; j < i; ++j) if (std::fabs(out[j].at - out[i].at) < .02f && out[j].str) taken |= 1 << (out[j].str - 1); // another string, one this stroke leaves free
            int to = neck.stringFor(key, taken); if (to < 0) to = neck.stringFor(key); out[i].str = (uint8_t)(std::max(to, 0) + 1); }
    }
    int k = 0; for (int i = 0; i < n; ++i) { bool twice = false; for (int j = k - 1; j >= 0 && out[i].at - out[j].at < .02f && !twice; --j) twice = out[j].key == out[i].key && (!perf || chopKind(out[i]) != kPlayChk); if (!twice) out[k++] = out[i]; } // two notes of a chord that have come together are one
    return k;
}
inline double chopPassBeats(const ChopSettings& s, bool guitar = false) { const int i = std::clamp((int)s.chop, 0, kNumChops - 1); return chopBars(kChops[i], guitar) * 4.0 * (s.speed == 0 ? 2 : s.speed == 2 ? .5 : 1); }

} // namespace engine
