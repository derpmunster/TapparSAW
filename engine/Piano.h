#pragma once
// The acoustic pianos: the strings of a key on their bridge (Bridge), a struck key (Piano), and the case it stands in (PianoCase). Part of Models.h, which includes it.
#include <complex>
#ifdef TAPPARSAW_BENCH
#include <cstdlib>
#endif

namespace engine {

// The strings of one key on their bridge (1.16; G. Weinreich, "Coupled piano strings", 1977). Each string has one tuning, which all its overtones share, as a tuner leaves it. The bridge gives way a little under
// them, so they pull on each other: swinging together they drive the soundboard and fade fast, against each other they hardly move it and sing on. Strings close in tune take one pitch and only the fade
// changes, a quick start and a long tail; further apart they beat, a high overtone faster than a low one. Until 1.15 every overtone of every string had a tuning of its own, drawn by lot: that is a chorus.
struct Bridge {
    float fade[3] = {}, turn[3] = {}, level[3] = {}, phase[3] = {}; int ways = 0; // for each way the strings can swing: nepers a second, Hz against the key's own pitch, how much of the sound it is, and where it starts, in turns
    // `apart`: each string's pitch at this overtone against the key's, in Hz. `hit`: how the hammer meets each string (together 1). `fast`, `slow`: the fade of strings swinging together, and against each other. `spring`: how
    // springy the bridge is against how much it takes: it moves the pitch of what swings together a little.
    void solve(int strings, const float* apart, const float* hit, float fast, float slow, float spring) {
        using C = std::complex<double>; const C i1(0, 1); ways = strings; fast = std::max(fast, slow * 1.02f); if (strings < 2) { fade[0] = fast; turn[0] = 0; level[0] = 1; phase[0] = 0; return; }
        double d[3], mean = 0; for (int j = 0; j < strings; ++j) mean += d[j] = 6.283185307 * apart[j] + 1e-3 * j * (j + 1); /* never two exactly alike: that has no answer of its own */ mean /= strings; for (int j = 0; j < strings; ++j) d[j] -= mean; const C g = C(fast - slow, (fast - slow) * spring) / (double)strings; C x[3];
        if (strings == 2) { const C r = std::sqrt(g * g - .25 * (d[0] - d[1]) * (d[0] - d[1])); x[0] = -g - r; x[1] = -g + r; }
        else { const double e2 = d[0] * d[1] + d[0] * d[2] + d[1] * d[2]; const C a = 3. * g, b = -e2, c = i1 * (d[0] * d[1] * d[2]) - g * e2; const double size = std::abs(a) + std::sqrt(std::fabs(e2)) + 1e-9; // the cubic's three roots together (Durand and Kerner)
            for (int k = 0; k < 3; ++k) x[k] = size * std::polar(1., .4 + 2.0943951 * k); for (int step = 0; step < 24; ++step) { double moved = 0; for (int k = 0; k < 3; ++k) { const C p = ((x[k] + a) * x[k] + b) * x[k] + c, q = (x[k] - x[(k + 1) % 3]) * (x[k] - x[(k + 2) % 3]); if (std::norm(q) < 1e-60) continue; const C by = p / q; x[k] -= by; moved = std::max(moved, std::norm(by)); } if (moved < 1e-14 * size * size) break; } }
        double sum = 0, at = 0; for (int k = 0; k < strings; ++k) { C all = 0, struck = 0, own = 0; for (int j = 0; j < strings; ++j) { C w = x[k] - i1 * d[j]; if (std::abs(w) < 1e-7) w = 1e-7; const C v = 1. / w; all += v; struck += v * (double)hit[j]; own += v * v; } const C amp = std::abs(own) > 1e-30 ? all * struck / own : C(0);
            fade[k] = slow - (float)x[k].real(); turn[k] = (float)(x[k].imag() / 6.283185307); level[k] = (float)std::abs(amp); phase[k] = (float)(std::arg(amp) / 6.283185307); sum += level[k] * level[k]; at += level[k] * level[k] * turn[k]; }
        for (int k = 0; k < strings; ++k) turn[k] -= (float)(at / std::max(sum, 1e-30)); // the key stays where its tuner put it
    }
};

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
// Where the soundboard sends a pitch: the same smooth pattern for every key, -1 left to 1 right.
inline float boardSide(float hz, int model) { const float o = std::log2(std::max(hz, 20.f) / 27.5f) + .37f * (model - MGrand); return .45f * std::sin(6.2832f * (1.3f * o + .11f)) + .4f * std::sin(6.2832f * (2.9f * o + .43f)) + .35f * std::sin(6.2832f * (5.3f * o + .77f)); }
// How the soundboard answers from pitch to pitch, dB (1.16): it has hundreds of small resonances, so one overtone lands on a peak and the same overtone of the next key in a dip. The same for all keys of one piano.
inline float boardFine(float hz, int model) { const float o = std::log2(std::max(hz, 20.f) / 27.5f) + .37f * (model - MGrand); return 2.4f * std::sin(6.2832f * (5.3f * o + .2f)) + 2.2f * std::sin(6.2832f * (8.7f * o + .64f)) + 1.6f * std::sin(6.2832f * (17.3f * o + .35f)); }
// Where the microphones stand (1.16): Close over the strings, at the Player's ears, by the Open lid, Across the room. First what each place hears of the hands and the mechanism, dB against Close: the fingertips on the keys,
// the keys on their bed, hammers and action, keys and dampers going back, the pedal; and the hammers' felt, dB under the note. Then how it sees the piano: low notes on the left as a player does (-1) or on the right as
// from the open lid (1), how far the two ends of the keyboard lie apart, how wide the board spreads each pitch, how bright the air leaves it (dB at 8 kHz), and how much of the case is heard.
struct MicPlace { float finger, bed, action, up, pedal, felt, side, lean, wide, air, box; };
inline constexpr int kMicPlaces = 4;
inline const MicPlace& micPlace(int mics) {
    static const MicPlace k[kMicPlaces] = {{0, 0, 0, 0, 0, -34, -1, .25f, .8f, 1.5f, .8f}, {-6, -6, -12, -6, -6, -40, -1, .2f, .7f, 0, .9f}, {-14, -18, -26, -12, -12, -46, 1, .3f, .8f, 0, 1}, {-28, -32, -40, -20, -20, -56, 1, .12f, .4f, -3, 1.4f}};
    return k[std::clamp(mics, 0, kMicPlaces - 1)];
}
// The walls of a piano's case (see PianoCase): four delays, ms, how long the case rings, s, and what its wood swallows, Hz; for the grand, the upright and the felt piano.
struct CaseWalls {
    float ms[4], ring, damp, box; // box: the upright's is fuller below 500 Hz
    static const CaseWalls& of(int model) { static const CaseWalls k[3] = {{{7.3f, 11.9f, 17.3f, 23.9f}, .6f, 6500, 0}, {{3.9f, 6.1f, 8.7f, 11.3f}, .38f, 4200, .35f}, {{3.9f, 6.1f, 8.7f, 11.3f}, .32f, 2400, .35f}}; return k[std::clamp(model - MGrand, 0, 2)]; }
    static float wet(float body, int mics) { return (.1f + .4f * body) * micPlace(mics).box; }
    // How loud a long note of this pitch is in the case, as power, both sides together (1: in the middle and no case): the case rings with some pitches and swallows others. `at`: where the note lies, -1 left to 1 right.
    static float lift(float hz, float at, int model, float body, int mics, double sr) {
        using C = std::complex<float>; const CaseWalls& w = of(model); const float turn = 6.2832f * hz / (float)sr, a = 1 - std::exp(-6.2832f * w.damp / (float)sr), am = 1 - std::exp(-6.2832f * 500 / (float)sr); const C z(std::cos(turn), -std::sin(turn)), lp = a / (1.f - (1 - a) * z); C p[4], all = 0;
        for (int j = 0; j < 4; ++j) { const int d = (int)(w.ms[j] * .001 * sr); const C q = lp * std::pow(10.f, -3 * d / (float)sr / w.ring) * C(std::cos(turn * d), -std::sin(turn * d)); all += p[j] = q / (1.f - q); }
        const float x[2] = {1 + at, 1 - at}; const C h = .5f * (x[0] * (p[0] + p[2]) + x[1] * (p[1] + p[3])) / (1.f + .5f * all), full = wet(body, mics) * .5f * (1.f + w.box * am / (1.f - (1 - am) * z));
        return .5f * (std::norm(x[0] + full * (p[0] * (x[0] - h) - p[3] * (x[1] - h))) + std::norm(x[1] + full * (p[1] * (x[1] - h) - p[2] * (x[0] - h))));
    }
};
// A short breath of noise, coming up in `rise` and dying away in `fall` seconds, `wait` seconds from now: felt, skin and cloth.
struct Puff {
    int wait = 0; float level = 0, now = 0, up = 1, down = 0, g = 0, k = 1; NoiseBand nb;
    void start(float lv, float hz, float q, float rise, float fall, float later, double sr) { level = lv * std::sqrt((float)sr / 48000); now = 0; up = 1 - std::exp(-1 / (rise * (float)sr)); down = std::exp(-1 / (fall * (float)sr)); g = NoiseBand::coefG(hz, sr); k = 1 / q; wait = (int)(later * sr); nb = {}; }
    void add(float* x, float* y, int len, float side, Rng& r) { if (level < 1e-6f) return; if (wait >= len) { wait -= len; return; } for (int i = wait; i < len; ++i) { now += (level - now) * up; level *= down; const float z = now * nb.next(r.bi(), g, k); x[i] += z; y[i] += side * z; } wait = 0; }
    bool quiet() const { return level < 1e-6f; }
};
struct Piano {
#ifdef TAPPARSAW_BENCH
    static float benchOf(const char* n, float d) { const char* e = std::getenv(n); return e ? (float)std::atof(e) : d; }
    float kApart = benchOf("PAPART", 1.2f), kSide2 = benchOf("PSIDE2", .8f), kSpring = benchOf("PSPRING", .5f), kLow = benchOf("PLOW", .7f), kSwell = benchOf("PSWELL", 2), kTop = benchOf("PTOP", 40), kFast = benchOf("PFAST", 1), kHigh = benchOf("PHIGH", .6f), kKnock = benchOf("KL", -21), kKnockHz = benchOf("KHZ", 300), kKnockWide = benchOf("KW", 1.7f), kKnockT = benchOf("KT", .42f), kLong = benchOf("KLONG", -30), kHiss = benchOf("KHISS", .12f), kRise = benchOf("KRISE", 2.2f), kFrom = benchOf("KFROM", .45f), kRiseF = benchOf("KRF", .5f), kBrush = benchOf("KBRUSH", 6), kTip = benchOf("KTIP", -24), kBed = benchOf("KBED", -34), kTick = benchOf("KTICK", -34), kUp = benchOf("KUP", -35), kDamp = benchOf("KDAMP", .5f), kFine = benchOf("CFINE", .6f), kVoiced = benchOf("CVOICED", .35f), kPlaced = benchOf("CPLACED", .03f), kTuned = benchOf("CTUNED", 1.7f), kGiven = benchOf("CGIVEN", 1.7f), kFades = benchOf("CFADES", 1), kEven = benchOf("CEVEN", .9f), kSeam = benchOf("CSEAM", 1), kWander = benchOf("CWANDER", .004f), kStroke = benchOf("CSTROKE", .8f); uint32_t kSeed = (uint32_t)(int)benchOf("CSEED", 0);
#else
    static constexpr float kApart = 1.2f, kSide2 = .8f, kSpring = .5f, kLow = .7f, kSwell = 2, kTop = 40, kFast = 1, kHigh = .6f, kKnock = -21, kKnockHz = 300, kKnockWide = 1.7f, kKnockT = .42f, kLong = -30, kHiss = .12f, kRise = 2.2f, kFrom = .45f, kRiseF = .5f, kBrush = 6, kTip = -24, kBed = -34, kTick = -34, kUp = -35, kDamp = .5f, kFine = .6f, kVoiced = .35f, kPlaced = .03f, kTuned = 1.7f, kGiven = 1.7f, kFades = 1, kEven = .9f, kSeam = 1, kWander = .004f, kStroke = .8f; static constexpr uint32_t kSeed = 0;
#endif
    struct Kind { float hammer, stretch, tau, after, afterTau, damp, hpHz, knock, boardUp, noiseHz, noise, give; uint32_t keys; float body[4][3]; }; // knock: how much louder than the grand's, dB; boardUp: how much higher the board is tuned; noise: the Noise knob's own middle; give: as loud on the whole as until 1.15, dB; keys: which 88 keys it has (see `own88`), chosen of 60,000 draws so that none stands out from its neighbours; body: Hz, Q, lift
    static const Kind& kind(int model) {
        static const Kind k[3] = {
            {400, 1.f, 2.7f, .1f, 10, .25f, 55, 0, 1.f, 1500, .35f, .9f, 37897, {{95, 2, 1.2f}, {240, 2.5f, 1.f}, {620, 2, .6f}, {2600, 1.5f, .5f}}},    // grand
            {380, 1.4f, 2.6f, .12f, 9, .2f, 95, -1.5f, 1.26f, 1300, .4f, .4f, 34600, {{125, 2.5f, .8f}, {330, 3, 1.4f}, {850, 2.5f, .8f}, {3000, 1.5f, .3f}}}, // upright: boxier, less deep bass
            {110, 1.4f, 2.2f, .1f, 10, .16f, 95, -5, 1.1f, 800, .6f, 1.9f, 23328, {{125, 2.5f, .8f}, {330, 3, 1.2f}, {850, 2.5f, .5f}, {3000, 1.5f, .1f}}},   // felt: a strip of felt before the strings
        };
        return k[std::clamp(model - MGrand, 0, 2)];
    }
    static float stretchB(float note) { return note < 48 ? 1.1e-4f : 3.5e-4f * std::exp2(1.75f * (note - 60) / 12); }
    Modes str[2], knock; int cur = 0; Rng rng, air; float hp = 0, hpS = 0, lowCut = 0, x0 = 0, note = 60, struckHz = 440, handSide = 0, handLevel = 0, ownFelt = 0; Puff felt, finger, tick, damper;
    struct Later { int in = 0; float level = 0, hz = 0, low = 0, high = 0; } later[4]; int waiting = 0, sincePedal = 1 << 28; // blows on the wood still to come
    int others = 0; bool foot = false; static constexpr float kOthers = .24f, kShut = .12f; // where in the bank the other strings begin that ring along, and where the pedal was; how much they take up of a note, and how much of that with the pedal up
    bool rings = false, wasUp = false, dampers = true, black = false; int onset = 0, onsetLen = 0;
    // Ring (1.19; Chime in the window, the word for what is heard: a bell-like, electric piano shine): where the board is strongest over 1.8 kHz an overtone can still stand as loud as the note a second after the stroke, at the same pitch for every key: a high drone over the melody. Here an overtone that would
    // stand out by then fades sooner, by just as much as it stands out. The stroke, and every overtone that does not, stay as they are. At .5 it may stand 14 dB under the loudest lower one.
    static void evenRing(Modes& m, const ModelIn& in, const float* r, int parts) {
        constexpr float kFrom = 1800; float left[57] = {}, most = 0; int of[Modes::kMax]; const float room = 56 * (1 - in.ring) - 14;
        for (int i = 0; i < m.n; ++i) {
            const float e = (m.re[i] * m.re[i] + m.im[i] * m.im[i]) * std::exp(-2 * m.held[i]); int own = 0; float d = 1;
            for (int q = 0; q < parts; ++q) if (const float x = std::fabs(m.ratio[i] / r[q] - 1); x < d) d = x, own = q;
            of[i] = own; left[own] += e;
        }
        for (int q = 0; q < parts; ++q) if (!q || in.hz * r[q] < kFrom) most = std::max(most, left[q]);
        for (int i = 0; i < m.n; ++i) { const float hz = in.hz * r[of[i]]; if (!of[i] || hz <= kFrom) continue;
            const float over = 10 * std::log10(std::max(left[of[i]], 1e-30f) / std::max(most, 1e-30f)) + room * std::min(1.f, 3 * std::log2(hz / kFrom));
            if (over > 0) m.held[i] += over / 8.686f, m.gone[i] = std::max(m.gone[i], m.held[i]); }
    }
    // The wood answers again: a blow of the key on its bed or coming up, strongest at `hz`, `low` and `high` dB softer an octave under and over it. Never the same twice.
    void thud(float level, float hz, float low, float high) {
        knock.wake(); for (int j = 0; j < 16; ++j) { const float o = std::log2(std::max(knock.ratio[j] * struckHz, 10.f) / hz), dB = (o < 0 ? low * o : -high * o) + 4 * air.bi(); knock.re[j] += (air.bi() < 0 ? -1 : 1) * level * std::pow(10.f, dB / 20); }
    }
    void blowLater(float seconds, double sr, float level, float hz, float low, float high) { if (level < 1e-6f || waiting >= 4) return; later[waiting++] = {(int)(seconds * sr), level, hz, low, high}; }
    // How much one overtone gives over the first .4 s of a note, with its ways to swing beating against each other.
    struct Way { float level, fade, turn, phase; }; static constexpr float kHeard = .4f;
    static float heard(const Way* w, int n) {
        float e = 0; for (int p = 0; p < n; ++p) for (int q = p; q < n; ++q) { const float s = w[p].fade + w[q].fade + 1e-3f, left_ = std::exp(-s * kHeard), a = w[p].level * w[q].level; if (p == q) { e += a * (1 - left_) / s; continue; }
            const float o = 6.2832f * (w[p].turn - w[q].turn), x = 1 - left_ * std::cos(o * kHeard), y = left_ * std::sin(o * kHeard), th = 6.2832f * (w[p].phase - w[q].phase); e += 2 * a * ((x * s + y * o) * std::cos(th) - (x * o - y * s) * std::sin(th)) / (s * s + o * o); }
        return e;
    }
    void strike(int model, const ModelIn& in, uint32_t seed, bool again) {
        const Kind& K = kind(model); const float v = std::clamp(in.vel, 0.f, 1.f), *k = in.k; note = noteOf(in.hz);
        // a key's strings are the same every time it is played (their beats, how each partial fades, where the board sends it), so they
        // come from the key; only the stroke itself differs a little each time, the more the harder it is (stroke)
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * model) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; Rng phases; phases.s = rng.s * 69069u + 7u | 1;
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.04f); cur ^= 1; } // the hammer meets a string still swinging: the old swing gives way
        Modes& m = str[cur]; m.clear(); knock.clear(); hp = hpS = 0; wasUp = false; dampers = note <= 88.5f; waiting = 0; air.s = stroke.s * 747796405u + 2891336453u | 1; const MicPlace& mics = micPlace(in.mics);
        foot = in.pedal > .5f; onset = 0; onsetLen = (int)((note < 60 ? .0006f + .0024f * (1 - v) : .0004f + .0016f * (1 - v)) * in.sr);
        x0 = std::pow(.1f + .9f * v, 1.25f) * (1 + .04f * v * stroke.bi());
        // What the technician left on this key (1.16): how the hammer is voiced, where it strikes, how the key is tuned and how much it gives. Drawn apart from the strings above, and the same every time in every project.
        const int key = (int)std::lround(note); Rng own88; own88.s = ((uint32_t)key * 2246822519u ^ (K.keys + kSeed)) * 3266489917u | 1; own88.bi(); const float voiced = own88.bi(), placed = own88.bi(), tunedTo = own88.bi(), given = own88.bi(), fine = kFine * (1 - .6f * std::clamp((note - 60) / 12, 0.f, 1.f));
        // Where two strings become three and the wound ones end. A concert grand hides it. An upright's first plain strings are too short for their pitch: stiffer, so their overtones lie wider, and duller, and the last wound pair stands out a little.
        const int over = key - (model == MGrand ? 41 : 48); float seamB = 1, seamHz = 1; if (model == MGrand) { if (over == 0 || over == 1) seamB = 1.25f, seamHz = .93f; } else if (over >= 0 && over < 3) seamB = 2.5f - .5f * over, seamHz = over ? .7f + .1f * over : .75f; else if (over == -1) seamHz = 1.15f;
        const float B = stretchB(note) * K.stretch * std::pow(seamB, kSeam), place = (1 + kPlaced * placed) * (1 + kWander * v * stroke.bi()) / (8 + std::clamp((note - 21) / 22, 0.f, 3.f) * std::clamp((note - 36) / 24, 0.f, 1.f)), // the bass is struck at an eighth: no 8th partial; nearer the end higher up. The hammer finds the same place again within a hair: until 1.15 it wandered by up to 3 %, and overtones next to a standstill of the string, such as a low key's 8th and 17th, came out up to 11 dB louder or softer
            packed = std::pow(v, 3 * std::exp2(1.2f * (.5f - k[0]))), low = 1.2f * std::clamp((44 - note) / 16, 0.f, 1.f), // how far the blow has packed the felt together: a soft hammer gives for longer, a hard one is hard soon (1.16); the heavy bass hammers never sound quite as dull
            fc = K.hammer * (1 + low + (9 - low) * packed) * std::exp2((note - 60) / (note < 60 ? 36.f : 160.f)) * std::exp2(2.5f * (k[0] - .5f) + .12f * v * stroke.bi() + kVoiced * voiced) * std::pow(seamHz, kSeam), decay = around(k[2], 2.5f),
            tauP = std::max(byKey(note, K.tau, note < 60 ? 18.f : 60.f) * decay, .12f), tauA = std::max(byKey(note, K.afterTau, note < 60 ? 30.f : kTop) * decay, tauP),
            rg = dampers ? 6.9f / (K.damp * std::exp2((60 - note) / 24)) : 0, bodyAmt = 2 * k[1],
            ny = .46f * (float)in.sr, after = K.after * std::exp2(-std::max(note - 60, 0.f) / 10), res = k[5] * (in.pedal > .5f ? 1.f : kShut); // the aftersound stands out more high up
        // The soundboard and the case filter what the strings give them: besides the broad body above, many small resonances. Their
        // outline is measured from the Steinway takes the bench compares with (1/6 octave from 90 Hz, dev/bench/board.py); an upright's
        // smaller board rings a third higher. Only the lower half of the keyboard gets them (the owner liked the top as it is).
        const float boardAmt = std::clamp((62 - note) / 14, 0.f, 1.f), boardAt = model == MGrand ? 1.f : 1.26f;
        auto body = [&](float f) { float g = 1; for (const auto& b : K.body) { const float r = f / b[0] - b[0] / f; g += bodyAmt * .5f * b[2] / (1 + b[1] * b[1] * r * r); }
            const float h = (f / K.hpHz) * (f / K.hpHz); return g * h / (1 + h) * (boardAmt > 0 ? std::exp2(boardAmt * boardDb(f / boardAt) / 6.02f) : 1.f); };
        float norm = 0, a[56], r[56], dB[56]; int parts = 0; const float inTune = std::exp2(kTuned * tunedTo / 1200);
        const float slope = note < 60 ? std::max(.5f + .8f * (note - 36) / 24, .5f) : std::min(1.3f + 1.2f * (note - 60) / 24, 3.f); // how fast the partials fall by key: flat in the bass, nearly a sine at the top (1.11.2, from the recordings)
        for (int n = 1; n <= 56; ++n) {
            r[parts] = n * std::sqrt((1 + B * n * n) / (1 + B)); const float f = in.hz * r[parts]; if (f > ny || f > 12000) break;
            const float q = (f / fc) * (f / fc); dB[parts] = fine * boardFine(f, model); r[parts] *= inTune; a[parts] = std::exp2((dB[parts] + kStroke * v * stroke.bi()) / 6.02f) * /* no two strokes alike: the harder, the more they differ, every overtone by a little, as on a recorded piano */ std::sin(n * 3.14159265f * place) / std::pow((float)n, slope) / std::sqrt(1 + q * q) * body(f) * (mics.air != 0 ? std::exp2(mics.air / 6.02f * std::min(f / 8000, 1.f)) : 1.f); norm += a[parts] * a[parts]; ++parts;
        }
        const float g = x0 * 1.f / std::sqrt(std::max(norm, 1e-12f)), top = std::sqrt(norm) * 1e-4f;
        // 1.11.1: a piano note is not one sound fading but many. Each partial meets the bridge its own way, so each falls at its own
        // rate, and the fundamental, which the soundboard takes best, goes first: the note gets thinner and brighter as it rings,
        // where an electric piano turns into a sine. The strings of a key beat against each other on every partial, some deeply.
        const float fundFast = note < 48 ? 1.f : note < 60 ? 1 - .5f * (note - 48) / 12 : note < 72 ? .5f : .9f; // from the bass into the middle the fundamental goes first, more and more
        // The piano is wide (1.11.2). Where the microphones stand decides which side the low strings are on (1.16, `MicPlace::side`): the left from the player's seat, the right from the open lid, as an audience hears them.
        // The soundboard sends each pitch out its own way. A key has one place, and the board's pattern is a matter of pitch, the same for all keys: until 1.15 each overtone of each string had a place drawn by lot, and their beats wandered from side to side.
        const float where = mics.lean * std::clamp((note - 64) / 24, -1.f, 1.f), spread = mics.wide * std::clamp((note - 24) / 36, .3f, 1.f) * (1 - .6f * std::clamp((note - 70) / 18, 0.f, 1.f)); auto spot = [&](float f) { return mics.side * std::clamp(where + spread * boardSide(f, model), -.85f, .85f); };
        handSide = mics.side * where;
        // The key's strings: one in the deep bass, then two, then three. Shimmer: how far apart the tuner left them, from pure over well tuned (one cent, the middle) to a honky-tonk's quarter of a semitone's tenth.
        const int strings = note < (model == MGrand ? 28.5f : 30.5f) ? 1 : note < (model == MGrand ? 40.5f : 47.5f) ? 2 : 3; const float wide = kApart * (1 + kLow * std::clamp((60 - note) / 24, 0.f, 1.5f)) * (1 - kHigh * std::clamp((note - 78) / 24, 0.f, 1.f)) * (.15f + .9f * k[3] + 14 * k[3] * k[3] * k[3] * k[3] * k[3]) * (1 + .4f * rng.bi()), usual = 1 + where * where + .24f * spread * spread; double loud = 0, plain = 0;
        float tuned[3] = {-.5f * wide, .5f * wide, .4f * wide * rng.bi()}, hit[3], met = 0; for (int j = 0; j < strings; ++j) met += hit[j] = 1 + .15f * rng.bi(); if (model == MGrand && strings == 3) { const float third = std::clamp((k[0] - .24f) / .14f, .05f, 1.f); met -= hit[2] * (1 - third); hit[2] *= third; } /* a soft grand is played with the left pedal down: the hammer meets two strings and the third sings along */ for (int j = 0; j < strings; ++j) hit[j] /= met;
        const float upTime = kRise * .001f * std::exp2((60 - std::max(note, 36.f)) / (note < 60 ? 48 : 30)) * (1.25f - .5f * v); m.risen = kFrom; // the bridge and the board take a few milliseconds to answer: the note speaks at once and has its full tone a moment later
        for (int i = 0; i < parts; ++i) { if (std::fabs(a[i]) < top) continue; const float f = in.hz * r[i], hiP = 1 + (f / 6000) * (f / 6000), hiA = 1 + (f / 3000) * (f / 3000);
            const float nominal = i == 0 ? fundFast : 1.25f, own = std::exp2(kFades * rng.bi() - .03f * dB[i]) * nominal, /* what the board takes readily is loud and soon gone */ aft = kSide2 * std::min(after * std::exp2(1.2f * rng.bi()), .45f), at = spot(f);
            // The hammer's push takes a moment and the board passes each partial on in its own time, so the partials do not all
            // set off together: without that every note starts with one sharp spike, which hard notes drive into the ceiling.
            const float ph = i < 2 ? 0.f : (.5f + .5f * phases.bi()) * std::min(1.f, (i - 1) / 4.f), fast = 6.9f * hiP / (tauP * own) * (1 + (kFast - 1) * std::clamp((note - 60) / 18, 0.f, 1.f)), slow = 6.9f * hiA / tauA, one = g * a[i], up = 1 / in.hz;
            float apart[3]; for (int j = 0; j < 3; ++j) apart[j] = f * 5.7762e-4f * tuned[j];
            m.rising = 1 - std::exp(-1 / (upTime * std::clamp(std::pow(f / 500, -kRiseF), .2f, 1.6f) * (float)in.sr)); Bridge b; b.solve(strings, apart, hit, fast, std::min(slow, .8f * fast), kSpring * rng.bi()); // up and down on the bridge: they pull on each other
            const float swell = (rng.bi() > 0 ? 1 : -1) * kSwell * (.04f + .1f * std::fabs(rng.bi())); // along the bridge: hardly any of it reaches the board, so it fades slowest; a hair apart in pitch
            const int most = i < 20 ? 3 : i < 36 ? 2 : 1; int done = 0; Way way[4]; int ways = 0; if (i < 36) { m.add(r[i] + swell * up, one * aft, slow, rg, at, ph); way[ways++] = {one * aft, slow, swell, ph}; if (aft > .01f) ++done; }
            for (int n = 0; n < b.ways && done < most; ++n) { int w = 0; for (int q = 1; q < b.ways; ++q) if (b.level[q] > b.level[w]) w = q; if (b.level[w] < .006f) break; m.add(r[i] + b.turn[w] * up, one * (1 - aft) * b.level[w], b.fade[w], rg, at, ph + b.phase[w]); way[ways++] = {one * (1 - aft) * b.level[w], b.fade[w], b.turn[w], ph + b.phase[w]}; b.level[w] = 0; ++done; }
            if (a[i] * a[i] > .004f * norm) { loud += heard(way, ways) * CaseWalls::lift(f, at, model, k[1], in.mics, in.sr); const float even = fast * own / nominal; plain += one * one * (1 - std::exp(-2 * kHeard * even)) / (2 * even) * usual; } }
        others = m.n; if (k[5] > .01f) { m.startLater((int)(.025f * in.sr)); // other strings, free with the pedal down, take up the note's partials a moment later
            others = m.n; for (int i = 0; i < std::min(parts, 12); ++i) m.add(r[i] * std::exp2((rng.bi() > 0 ? 1 : -1) * (.6f + 1.4f * std::fabs(rng.bi())) / 1200), g * a[i] * kOthers * res, 6.9f * .7f / tauA, rg, spot(in.hz * r[i])); }
        // Strings that pull on each other give one key more than the next. A technician evens that out and leaves a little: a scale played evenly sounds even, with a shade of its own on every key.
        const float evened = std::clamp(std::pow((float)(plain / std::max(loud, 1e-30)), .5f * kEven), .4f, 2.5f) * std::pow(10.f, (kGiven * given + K.give) / 20); for (int i = 0; i < m.n; ++i) m.re[i] *= evened, m.im[i] *= evened;
        if (in.ring < .999f) evenRing(m, in, r, parts);
        // The blow goes through the bridge into the soundboard and the case (1.16, measured under the notes of three grands and an upright): sixteen broad resonances, the same ones for every key, which ring for half a
        // second, the low ones coming up over some hundredths. A low key sets the deep ones going, a high key the upper ones. Each key finds its own mix of them, and no two strokes find quite the same. Until 1.15 the
        // knock was fifteen decibels louder and gone in a hundredth: a thump, not a piano.
        static const float boardHz[16] = {54, 67, 81, 97, 118, 143, 176, 214, 262, 325, 402, 497, 640, 860, 1180, 1650};
        const float ownDb = 3.2f * rng.bi(), newDb = (1.4f + 1.6f * v) * stroke.bi(), /* how much of it this key gives, and this stroke */ blow = x0 * k[4] / K.noise * std::pow(10.f, (kKnock + K.knock + 3 * std::clamp((46 - note) / 12, 0.f, 1.5f) + ownDb + newDb) / 20), at60 = std::log2(kKnockHz * K.boardUp) + (note - 60) / 19; // where on the board the blow lands, by key
        for (int j = 0; j < 16; ++j) { const float hz = boardHz[j] * K.boardUp * (1 + .02f * rng.bi()), off = std::log2(hz) - at60, dB = -kKnockWide * off * off + 4.5f * rng.bi() + (1.4f + 1.6f * v) * stroke.bi() - (hz > 700 ? 9 * (1 - v) * std::log2(hz / 700) : 0) - (model == MFelt && hz > 300 ? 5 * std::log2(hz / 300) : 0), fall = 6.9f / (kKnockT * (hz > 500 ? std::pow(500 / hz, .8f) : 1.f));
            if (!(j & 3)) knock.rising = 1 - std::exp(-1 / ((j < 4 ? .011f : j < 8 ? .005f : j < 12 ? .002f : .0007f) * (float)in.sr));
            if (hz < ny) knock.add(hz / in.hz, blow * (rng.bi() < 0 ? -1 : 1) * std::pow(10.f, dB / 20), fall, fall, .6f * rng.bi()); }
        // The long bass strings also ring lengthwise, a little metal over the low notes, more of it the harder they are struck.
        if (note < 54) { knock.rising = 0; const float hz = 1350 * std::exp2((note - 22) / 28) * (1 + .05f * rng.bi()), g2 = x0 * std::pow(10.f, (kLong + 8 * std::clamp((36 - note) / 12, 0.f, 1.f)) / 20) * (.25f + 1.5f * v * v) * std::clamp((54 - note) / 12, 0.f, 1.f) * std::min(K.hammer / 400, 1.f); for (int j = 0; j < 3; ++j) knock.add((hz + (j - 1) * 1.55f * in.hz) / in.hz, g2 * (j == 1 ? 1.f : .6f) * std::exp2(.7f * rng.bi()), 6.9f / .8f, 6.9f / .15f, .4f * rng.bi()); }
        struckHz = in.hz;
        // The felt itself: a short hiss as the hammer meets the strings, brighter the harder, and a soft brush as it wipes over them, lower and higher from key to key as every hammer is worn and voiced its own way. The felt piano's
        // hammers land on a strip of cloth: a soft pat, and the cloth moving a little.
        const bool strip = model == MFelt; const float fresh = std::pow(10.f, (ownDb + newDb) / 20), byNote = std::exp2(std::clamp((note - 60) / 24, -1.f, 1.f)), brush = x0 * std::pow(10.f, (mics.felt + kBrush + 4 * rng.bi() + 2 * stroke.bi()) / 20) * k[4] / K.noise; ownFelt = rng.bi();
        felt.start(x0 * kHiss * .35f * k[4] / K.noise * fresh * std::pow(.25f + .9f * v, 1.6f) * byNote * std::pow(10.f, (mics.felt + 46) / 50) * (strip ? 1.5f : 1.f), K.noiseHz * (.5f + .6f * v), 1.25f, strip ? .0015f : .0002f, strip ? .022f : .012f, 0, in.sr);
        damper.start(brush * (strip ? 1.6f : 1.f), (strip ? 1100 : 1700) * std::exp2(.6f * ownFelt + .15f * stroke.bi()), 1, .004f, strip ? .07f : .035f, 0, in.sr);
        // The hands: a fingertip falling on the key (nothing when the key is pressed slowly), the key reaching its bed a little after a soft note and together with a normal one, the hammer falling back.
        const int pc = ((int)std::lround(note) % 12 + 12) % 12; black = 0x54A >> pc & 1; handLevel = .655f * k[4] / K.noise; const float fall = std::clamp((v - .3f) / .7f, 0.f, 1.f), tip = handLevel * std::pow(10.f, (kTip + mics.finger + 2.5f * stroke.bi()) / 20) * fall * fall, deep = std::exp2((note - 60) / 72), dry = black ? 1.35f : 1.f;
        finger.start(tip, 1500 * dry * std::exp2(.35f * stroke.bi()), 1, .0004f, .006f / dry, 0, in.sr); if (tip > 1e-6f) thud(.7f * tip, 380 * dry * deep, 5, 6);
        blowLater(std::max(0.f, .02f * (.75f - v) / .75f) * (1 + .3f * stroke.bi()), in.sr, handLevel * std::pow(10.f, (kBed + mics.bed + 3 * stroke.bi()) / 20) * x0 / .655f, 115 * deep, 6, 5);
        const float back = .045f + .03f * (1 - v) + .012f * stroke.bi(), light = handLevel * std::pow(10.f, (kTick + mics.action + 3 * stroke.bi()) / 20) * x0 / .655f; tick.start(light, 2400 * std::exp2(.3f * stroke.bi()), 2.5f, .0003f, .004f, back, in.sr); blowLater(back, in.sr, .5f * light, 420, 5, 6);
                lowCut = 1 - std::exp(-6.2832f * 25 / (float)in.sr); rings = true;
    }
    void render(float* out, float* outS, int len, const ModelIn& in, float gain) { // out: the middle, outS: the side (1.11.2)
        alignas(16) float x[16] = {}, y[16] = {};
        if (foot != (in.pedal > .5f)) { foot = !foot; if (!in.up) freed(foot, in); }
        for (int b = 0; b < 2; ++b) { str[b].tune(in.hz, in.sr, in.up, in.even); str[b].runStereo(x, y, len, 1); }
        knock.tune(struckHz, in.sr, in.up, in.even); knock.runStereo(x, y, len, 1); // the board doesn't bend with the wheel
        if (in.pedal > .5f) sincePedal = 0; else if (sincePedal < 1 << 28) sincePedal += len;
        if (in.up && !wasUp) letGo(in); wasUp = in.up;
        for (int j = 0; j < waiting;) if ((later[j].in -= len) <= 0) { const Later b = later[j]; later[j] = later[--waiting]; thud(b.level, b.hz, b.low, b.high); } else ++j;
        for (Puff* q : {&felt, &finger, &tick, &damper}) q->add(x, y, len, handSide, air);
        for (int i = 0; i < len && onset < onsetLen; ++i, ++onset) { const float w = .5f - .5f * std::cos(3.14159265f * onset / onsetLen); x[i] *= w; y[i] *= w; } // the hammer's contact, strings, knock and all: soft ones longer
        for (int i = 0; i < len; ++i) { hp += (x[i] - hp) * lowCut; hpS += (y[i] - hpS) * lowCut; out[i] += gain * (x[i] - hp); outS[i] += gain * (y[i] - hpS); }
        rings = !in.up || waiting || !(str[0].quiet() && str[1].quiet() && knock.quiet() && felt.quiet() && finger.quiet() && tick.quiet() && damper.quiet()); // a held key still has to come up
    }
    // The pedal moves while the key is down (1.16), as a pianist's foot does after nearly every chord. Down: the other strings are free and take up what this note still sounds, over a few tenths of a second. Up: the dampers land on them, but for the few
    // that have none, and this note rings on. Until 1.15 the pedal had to be down before the key.
    void freed(bool down, const ModelIn& in) {
        Modes& m = str[cur]; float now[13] = {}; if (down) for (int i = 0; i < others; ++i) if (const int h = (int)std::lround(m.ratio[i]); h < 13) now[h] += m.re[i] * m.re[i] + m.im[i] * m.im[i];
        for (int q = others; q < m.n; q += 4) { const int to = std::min(q + 4, m.n); float &up = m.up[q / 4], is = 0, be = 0, want[4]; for (int i = q; i < to; ++i) is += (m.re[i] * m.re[i] + m.im[i] * m.im[i]) * up * up;
            if (!down) { for (int i = q; i < to; ++i) m.re[i] *= up * kShut, m.im[i] *= up * kShut; up = 1 / kShut; m.upBy[q / 4] = 1 - std::exp(-m.gone[q] / (float)in.sr); continue; }
            for (int i = q; i < to; ++i) be += want[i - q] = now[std::min((int)std::lround(m.ratio[i]), 12)] * kOthers * in.k[5] * kOthers * in.k[5]; if (be <= is) continue;
            if (is > 1e-3f * be) { const float by = std::sqrt(be / is); for (int i = q; i < to; ++i) m.re[i] *= up * by, m.im[i] *= up * by; up = 1 / by; } // they ring a little already and swell from there
            else { for (int i = q; i < to; ++i) { const float turn = 3.1416f * air.bi(), lv = std::sqrt(want[i - q]); m.re[i] = lv * std::cos(turn); m.im[i] = lv * std::sin(turn); } up = 0; }
            m.upBy[q / 4] = 1 - std::exp(-1 / (.15f * (float)in.sr)); m.wait[q / 4] = 0; }
        m.wake();
    }
    // The key comes up and the damper lands on its strings: a wooden thud, most of it under 250 Hz (measured on a recorded grand's: 28 to 36 dB under a note in the middle), and a breath of felt. When the pedal let go of it, the
    // key has been up for long and only the damper is heard.
    void letGo(const ModelIn& in) {
        const MicPlace& mics = micPlace(in.mics); const bool pedal = sincePedal < (int)(.05f * in.sr); const float late = .016f + .004f * air.bi(), level = handLevel * std::pow(10.f, (kUp + mics.up + 2.5f * air.bi() - (pedal ? 12 : 0)) / 20) * (.55f + .45f * x0);
        blowLater(late, in.sr, level, 120 * std::exp2((note - 60) / 72) * (black ? 1.15f : 1.f), 5, 5.5f);
        if (dampers) damper.start(level * kDamp, 900 * std::exp2(.5f * ownFelt + .2f * air.bi()), .8f, .006f, .03f * std::exp2((60 - note) / 36), .5f * late, in.sr);
    }
    bool quiet() const { return !rings; }
};

// The piano's case (1.11.2): one for the whole instrument, as a real piano has, so it sits after the voices. A small reverb of four
// delays as long as the case's walls are apart: a grand's long open case rings bigger and longer, an upright's box is shorter,
// closer and fuller in the middle, the felt one also duller. Body sets how much of it is heard. The case also holds the top strings
// of a grand, which have no dampers: they ring along with any note that shares their pitches, the grand's halo (Resonance sets how
// much; the upright has its dampers all the way up). It costs nothing without a piano.
// 1.16: the pedal is heard here too, once for the whole piano: a breath as all the dampers leave their strings, which go on murmuring deep down, and a soft thud as they land (levels and spectrum from a recorded grand's).
struct PianoCase {
    int len = 2048; std::vector<float> line = std::vector<float>(4 * 2048, 0.f); int pos = 0; float lp[4] = {}, mid[2] = {}, quiet = 0;
    static constexpr int kFree = 16; float zr[kFree] = {}, zi[kFree] = {}; // the undamped strings, MIDI 93 to 108
    Modes murmur, wood; Puff breath; Rng rng; bool pedalWas = false; // the pedal
    void prepare(double sr) { int n = 2048; while (n < .0242 * sr) n *= 2; if (n != len) { len = n; line.assign(4 * n, 0.f); pos = 0; } } // the longest path is 24 ms: until 1.16 it was cut at 2048 samples, too short from 88.2 kHz on
    void clear() { std::fill(line.begin(), line.end(), 0.f); std::fill(lp, lp + 4, 0.f); mid[0] = mid[1] = quiet = 0; std::fill(zr, zr + kFree, 0.f); std::fill(zi, zi + kFree, 0.f); murmur.clear(); wood.clear(); breath = Puff(); }
    void pedal(bool down, float level, int model, double sr) {
        if (down) { murmur.clear(); for (int j = 0; j < 8; ++j) { const float hz = 33 * std::exp2(.4f * j + .15f * rng.bi()), o = std::log2(hz / 62); murmur.rising = 1 - std::exp(-1 / (.03f * (float)sr)); murmur.add(hz / 440, level * kDown * std::pow(10.f, -(o < 0 ? 9 : 6) * std::fabs(o) / 20) * std::exp2(.8f * rng.bi()), 6.9f / 4, 6.9f / .3f, .5f * rng.bi(), .5f * rng.bi()); }
            breath.start(level * kBreath, 420 * std::exp2(.2f * rng.bi()), .7f, .025f, .09f, 0, sr); }
        else { static const float hz[8] = {68, 92, 128, 170, 240, 350, 560, 950}, dB[8] = {-9, -5, -3, -7, -12, -12, -13, -15}; const float up = model == MGrand ? 1.f : 1.2f; wood.clear(); for (int j = 0; j < 8; ++j) wood.add(hz[j] * up / 440, level * kLand * std::pow(10.f, (dB[j] + 3 * rng.bi()) / 20) * (rng.bi() < 0 ? -1 : 1), 6.9f / .4f, 6.9f / .4f, .5f * rng.bi()); wood.shiftStart((int)(.03f * sr));
            breath.start(level * kLand * .8f, 800 * std::exp2(.2f * rng.bi()), .7f, .012f, .05f, .015f, sr); }
    }
#ifdef TAPPARSAW_BENCH
    float kDown = Piano::benchOf("KDOWN", .004f), kBreath = Piano::benchOf("KBREATH", .006f), kLand = Piano::benchOf("KLAND", .003f);
#else
    static constexpr float kDown = .004f, kBreath = .006f, kLand = .003f;
#endif
    // `noise`: the Noise knob against its middle, times the instrument's level; `down`: the sustain pedal
    void process(float* L, float* R, int n, int model, float body, double sr, float resonance = 0, int mics = 2, float noise = 0, bool down = false, bool even = true) {
        if (down != pedalWas) { pedalWas = down; if (familyOf(model) == FamPiano && noise > 0) pedal(down, noise * std::pow(10.f, micPlace(mics).pedal / 20), model, sr); }
        if (!murmur.quiet() || !wood.quiet() || !breath.quiet()) { murmur.tune(440, sr, !down, even); wood.tune(440, sr, false, even); for (int at = 0; at < n; at += 16) { alignas(16) float x[16] = {}, y[16] = {}; const int now = std::min(16, n - at); murmur.runStereo(x, y, now, 1); wood.runStereo(x, y, now, 1); breath.add(x, y, now, 0, rng); for (int i = 0; i < now; ++i) { L[at + i] += x[i] + y[i]; R[at + i] += x[i] - y[i]; } } }
        if (familyOf(model) != FamPiano) { if (quiet > 0) { std::fill(line.begin(), line.end(), 0.f); std::fill(zr, zr + kFree, 0.f); std::fill(zi, zi + kFree, 0.f); quiet = 0; } return; }
        const CaseWalls& walls = CaseWalls::of(model); int d[4]; float g[4];
        for (int j = 0; j < 4; ++j) { d[j] = std::clamp((int)(walls.ms[j] * .001 * sr), 8, (even ? len : 2048) - 1); g[j] = std::pow(10.f, -3 * d[j] / (float)sr / walls.ring); }
        const float a = 1 - std::exp(-6.2832f * walls.damp / (float)sr), wet = CaseWalls::wet(body, mics), box = walls.box, bm = 1 - std::exp(-6.2832f * 500 / (float)sr);
        float cr[kFree], ci[kFree], gi = 0; const bool free = model == MGrand && resonance > .01f;
        if (free) { const float tau = .45f; const float rr = std::exp(-6.9f / tau / (float)sr); gi = (1 - rr) * .25f * resonance;
            for (int j = 0; j < kFree; ++j) { const float w = 6.2832f * 440 * std::exp2((93 + j - 69) / 12.f) * std::sqrt(1 + 4.4e-3f) / (float)sr; cr[j] = rr * std::cos(w); ci[j] = rr * std::sin(w); } }
        for (int i = 0; i < n; ++i) {
            if (free) { const float x = gi * (L[i] + R[i]); float o = 0, p = 0;
                for (int j = 0; j < kFree; ++j) { const float a2 = zr[j] * cr[j] - zi[j] * ci[j] + x; zi[j] = zr[j] * ci[j] + zi[j] * cr[j]; zr[j] = a2; (j & 1 ? o : p) += zi[j]; }
                L[i] += .7f * p + .3f * o; R[i] += .3f * p + .7f * o; }
            float y[4]; for (int j = 0; j < 4; ++j) { y[j] = line[j * len + ((pos - d[j]) & (len - 1))]; lp[j] += (y[j] - lp[j]) * a; y[j] = lp[j] * g[j]; }
            const float h = .5f * (y[0] + y[1] + y[2] + y[3]);
            line[0 * len + pos] = y[0] - h + L[i]; line[1 * len + pos] = y[1] - h + R[i]; line[2 * len + pos] = y[2] - h + L[i]; line[3 * len + pos] = y[3] - h + R[i];
            float oL = .5f * (y[0] - y[3]), oR = .5f * (y[1] - y[2]);
            mid[0] += (oL - mid[0]) * bm; mid[1] += (oR - mid[1]) * bm; oL += box * mid[0]; oR += box * mid[1]; // the upright's box: fuller below 500 Hz
            L[i] += wet * oL; R[i] += wet * oR; pos = (pos + 1) & (len - 1); quiet = 1;
        }
    }
};

} // namespace engine
