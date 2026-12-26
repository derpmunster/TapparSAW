// NiilBongo's data: a sound (one velocity layer), a pad (up to four layers plus its own effects and mixer settings),
// and a kit (64 pads in four banks of 16, plus the master section). Nothing here plays: Voice.h and Drums.h do.
// Saved by name and count, never by memory layout, so fields can be added at the end of each list later.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "FactoryKits.h" // 1.0.13: an older kit's pads find their tuning group by the factory pads' names
#include "Text.h"

namespace nb {

constexpr int kBanks = 4, kPadsPerBank = 16, kPads = kBanks * kPadsPerBank, kLayers = 4, kOutputs = 17; // output 0 is the main pair
constexpr int kChokes = 8;
constexpr int kFirstNote = 60; // bank A starts at C5 in FL Studio (MIDI 60), where its piano roll draws notes; 1.0 had 36, the General MIDI drum map, which kits saved by 1.0 keep

// The tonal part of a sound. Analog ones are oscillators, the rest are physical models struck by a mallet.
enum Model { Sine, FM, Metal, Pair, Membrane, Plate, Bar, Bell, Tube, String, Cymbal, Tom, Block, Hand, Bronze, Hit, kNumModels }; // saved by number: add new ones at the end
inline const char* const kModelNames[kNumModels] = {"Analog", "FM", "Metal", "Pair", "Membrane", "Plate", "Bar", "Bell", "Tube", "String", "Cymbal", "Tom", "Block", "Hand", "Bronze", "Hit"}; // 1.0.11: Tom, a drum head with a falling pitch, its shell and the snare beside it; Block, a cowbell or wood block (four partials). 1.0.13: Hand, a drum played with bare hands. 1.0.14: Bronze, a cymbal with all of its modes (Bronze.h). 1.1.0: Hit, a cinematic hit with its players, its sub and its hall (Hits.h)
// What Char and Spread mean for each model, for the window
inline const char* const kCharNames[kNumModels] = {"Shape", "FM depth", "Ring", "Shape", "Material", "Material", "Material", "Material", "Breath", "Damping", "Wash", "Shell", "Material", "Shell", "Swell", "Size"};
inline const char* const kSpreadNames[kNumModels] = {"Bend", "FM ratio", "Spread", "Interval", "Position", "Position", "Position", "Position", "Overblow", "Pick", "Edge", "Position", "Position", "Position", "Width", "Spread"};
enum NoiseMode { NoiseLow, NoiseBand, NoiseHigh, NoiseClap, NoiseBrush, NoiseSweep, NoiseBeads, NoiseStir, NoiseWires, kNumNoiseModes }; // saved by number: add new ones at the end
inline const char* const kNoiseModeNames[kNumNoiseModes] = {"Low", "Band", "High", "Clap", "Brush", "Sweep", "Beads", "Stir", "Wires"}; // 1.0.10: Brush, wires dragged over a head. 1.0.11: Sweep, a brush stroke; Beads, a shaker's beads hitting its wall. 1.0.15: Stir, a brush that stays on the head from note to note; Wires, a brush landing on it
// 1.0.15: how many of each list the window's knobs offer. The last ones are made and play, but they come to the window with their kits and not before.
// A sound that has one shows it, with its own knobs. kNumModels and kNumNoiseModes offer them all
constexpr int kModelsOffered = Hit + 1, kNoisesOffered = kNumNoiseModes;
constexpr int kCymbalsMade = 53, kHitsMade = 120; // how many cymbals (Bronze.h) and hits (FactoryHits.h) there are, for loadKit. Voice.h checks it

// One sound: what plays when a pad is hit within a velocity range. All values in real units.
struct Sound {
    float model = Sine;
    float tune = 55;        // Hz, 20..5000: the pitch of the body (the lowest mode for physical models)
    float decay = .4f;      // s, .01..8: time to fade by 60 dB
    float tone = .5f;       // 0..1: noise filter and how bright the mallet is
    float snap = .3f;       // 0..1: the click at the start, and the mallet's hardness
    float body = 1;         // 0..1: level of the oscillator or model
    float noise = 0;        // 0..1: level of the noise
    float drive = 0;        // 0..1
    float pitch = 24;       // semitones, 0..48: how far above Tune the pitch starts
    float pitchTime = .04f; // s, .002..1: how fast it falls to Tune
    float chr = .5f;        // 0..1: see kCharNames
    float spread = .5f;     // 0..1: see kSpreadNames
    float noiseDecay = .15f;// s, .005..4
    float noiseMode = NoiseBand;
    float noiseRes = .2f;   // 0..1
    float attack = 0;       // s, 0..1: shakers and swells
    float velLevel = .7f;   // 0..1: how much softer a soft hit is
    float velTone = .5f;    // 0..1: how much darker and less bent a soft hit is
    float vary = .2f;       // 0..1: each hit a little different (round robin without samples)
    float level = 1;        // linear, 0..2
    float velLo = 0, velHi = 1; // the velocity range this layer plays in (0..1)
    float pan = 0;          // -1..1, added to the pad's
    float on = 1;           // a layer that is switched off keeps its settings
    float players = 0;      // 1.1.0: 1..16, how many strike a cinematic hit together; 0 is as many as it was made with
    float begins = -1;      // 1.0.15, no knob: s, the Attack it was made with, once its Attack has been turned by hand (turnAttack). -1: it never was
    float attackCurve = 0, decayCurve = 0; // 1.1.0: -1..1, how the way up and the way down bend (Voice::bend1). 0 is as every version before played them
    static constexpr int kCount = 28;
    float* f() { return &model; }
    const float* f() const { return &model; }
};
static_assert(sizeof(Sound) == Sound::kCount * sizeof(float), "Sound is a list of floats");

struct SoundField { const char* name; float lo, hi; bool log; int steps; const char* unit; };
constexpr int kAttackField = 15, kPlayersField = 24, kBeginsField = 25, kAttackCurve = 26, kDecayCurve = 27; // Sound::attack, players, begins and the two curves
inline const SoundField kSoundFields[Sound::kCount] = {
    {"Model", 0, kNumModels - 1, false, kNumModels - 1, ""}, {"Tune", 20, 8000, true, 0, "Hz"}, {"Decay", .01f, 12, true, 0, "s"}, {"Tone", 0, 1, false, 0, "%"},
    {"Snap", 0, 1, false, 0, "%"}, {"Body", 0, 1, false, 0, "%"}, {"Noise", 0, 1, false, 0, "%"}, {"Drive", 0, 1, false, 0, "%"},
    {"Pitch", 0, 48, false, 0, "st"}, {"Pitch time", .002f, 1, true, 0, "s"}, {"Char", 0, 1, false, 0, "%"}, {"Spread", 0, 1, false, 0, "%"},
    {"Noise decay", .005f, 4, true, 0, "s"}, {"Noise type", 0, kNumNoiseModes - 1, false, kNumNoiseModes - 1, ""}, {"Noise reso", 0, 1, false, 0, "%"}, {"Attack", 0, 4, true, 0, "s"},
    {"Vel level", 0, 1, false, 0, "%"}, {"Vel tone", 0, 1, false, 0, "%"}, {"Vary", 0, 1, false, 0, "%"}, {"Level", 0, 2, false, 0, ""},
    {"Vel low", 0, 1, false, 0, ""}, {"Vel high", 0, 1, false, 0, ""}, {"Pan", -1, 1, false, 0, ""}, {"On", 0, 1, false, 1, ""}, {"Players", 0, 16, false, 16, ""}, {"Begins", -1, 4, false, 0, "s"},
    {"Attack curve", -1, 1, false, 0, "%"}, {"Decay curve", -1, 1, false, 0, "%"}};
// Attack, turned by hand (the Sound page's knob, and Swell on the Quick page). Until 1.0.15 it only did something to what holds its level while it begins:
// the analog models, a tube, the old cymbals and plain noise. Everything else rang from its first moment. What is turned now remembers how it was made and
// fades in from there on (Voice::swellUp); what nobody turns, in a kit or in an older project, sounds as it always did.
inline void turnAttack(Sound& s, float to) {
    const int m = (int)std::lround(s.model); if (s.begins < 0) s.begins = s.attack;
    if (s.body > 0 && ((m >= Membrane && m <= Bell) || m == String || m >= Tom)) s.begins = std::min(s.begins, to); // it began at once, whatever its Attack said
    s.attack = to;
}

enum FilterType { FilterOff, FilterLow, FilterBand, FilterHigh, kNumFilters };
inline const char* const kFilterNames[kNumFilters] = {"Off", "Low pass", "Band pass", "High pass"};
enum GritType { GritDrive, GritCrush, GritFold, kNumGrits };
inline const char* const kGritNames[kNumGrits] = {"Drive", "Crush", "Fold"};

// A pad: its layers, its own effects, and where it goes in the mixer.
struct PadFx {
    float level = 0;      // dB, -60..+12 (-60 is off)
    float pan = 0;        // -1..1
    float tune = 0;       // semitones, -24..24, on top of every layer
    float decay = 1;      // times, .25..4, on top of every layer
    float filter = FilterOff, cutoff = 18000, reso = .1f; // Hz 20..20000, 0..1
    float grit = GritDrive, gritAmt = 0;
    float punch = 0, sustain = 0; // transient shaper, -1..1
    float eqLow = 0, eqMid = 0, eqMidHz = 1000, eqHigh = 0; // dB -15..15; Hz 100..10000
    float reverb = 0, delay = 0; // send, 0..1
    float output = 0;     // 0 main, 1..16 its own pair: an FL mixer track, or a VST3 output
    float choke = 0;      // 0 none, 1..8
    float note = 0;       // MIDI note it answers to
    float mute = 0, solo = 0;
    float width = 1;      // 0..1, how wide layers with their own pan spread
    float group = 0;      // 1.0.13: which of the kit's tuning knobs moves the pad: 0 none, then Kick and bass, Snare, Hats, Toms, Percussion
    float character = 0;  // 1.0.14: -1..1, from a clear note to noise in the sound's own shape; 0 is the sound as made (see Voice::setCharacter)
    float rules = 1;      // 1.0.15, no knob: by which version's rules the pad's knobs work. 1: Tune moves its noise and its metal too, as the kit's tuning knobs do. 0: a pad from before, whose Tune moves nothing but its notes, so that it sounds as it did
    static constexpr int kCount = 26;
    float* f() { return &level; }
    const float* f() const { return &level; }
};
static_assert(sizeof(PadFx) == PadFx::kCount * sizeof(float), "PadFx is a list of floats");
inline const SoundField kPadFields[PadFx::kCount] = {
    {"Level", -60, 12, false, 0, "dB"}, {"Pan", -1, 1, false, 0, ""}, {"Tune", -24, 24, false, 0, "st"}, {"Decay", .25f, 4, true, 0, "x"},
    {"Filter", 0, kNumFilters - 1, false, kNumFilters - 1, ""}, {"Cutoff", 20, 20000, true, 0, "Hz"}, {"Reso", 0, 1, false, 0, "%"},
    {"Grit", 0, kNumGrits - 1, false, kNumGrits - 1, ""}, {"Grit amount", 0, 1, false, 0, "%"}, {"Punch", -1, 1, false, 0, ""}, {"Sustain", -1, 1, false, 0, ""},
    {"Low", -15, 15, false, 0, "dB"}, {"Mid", -15, 15, false, 0, "dB"}, {"Mid freq", 100, 10000, true, 0, "Hz"}, {"High", -15, 15, false, 0, "dB"},
    {"Reverb", 0, 1, false, 0, "%"}, {"Delay", 0, 1, false, 0, "%"}, {"Output", 0, kOutputs - 1, false, kOutputs - 1, ""}, {"Choke", 0, kChokes, false, kChokes, ""},
    {"Note", 0, 127, false, 127, ""}, {"Mute", 0, 1, false, 1, ""}, {"Solo", 0, 1, false, 1, ""}, {"Width", 0, 1, false, 0, "%"}, {"Tuning", 0, 9, false, 9, ""}, {"Character", -1, 1, false, 0, ""}, {"Rules", 0, 255, false, 255, ""}};
constexpr int kGroupField = 23, kCharacterField = 24, kRulesField = 25; // PadFx::group, PadFx::character, PadFx::rules

// 1.0.13 (Eetu, the long run: tuning controls for the kick and bass, snares, hats, toms and percussion): five knobs on the
// Touch page, each moving its group of pads up to 12 semitones either way, in cents. 0 is the kit as made. Cymbals, rides,
// risers and effects keep their tuning. A pad's group is on its Pad tab; a factory kit's come from what each pad is.
// 1.1.0: a sixth, Key, in every kit (Eetu: "perfect for tonally tuned percussion", "bring Key to other kits"): as made, or a key from C to B that the
// pads which ring on a note go to, see keyShift in Drums.h. Such a pad has Key for its group, or one of the three groups that turn with their own knob, too.
enum Tuning { TuneKick, TuneSnare, TuneHats, TuneToms, TunePerc, TuneKey, kTunes };
constexpr int kKnobTunes = TuneKey; // the five that turn by the cent
inline const char* const kKeyNames[13] = {"As made", "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
constexpr int kKeyGroup = 1 + TuneKey, kGroups = 10; // PadFx::group: none, the six, and three of them with the key
inline const char* const kGroupNames[kGroups] = {"None", "Kick", "Snare", "Hats", "Toms", "Perc", "Key", "Kick + Key", "Toms + Key", "Perc + Key"};
inline int groupOf(const PadFx& f) { return std::clamp((int)std::lround(f.group), 0, kGroups - 1); }
inline bool followsKey(const PadFx& f) { return groupOf(f) >= kKeyGroup; }
inline int plainGroup(const PadFx& f) { constexpr int own[] = {1 + TuneKick, 1 + TuneToms, 1 + TunePerc}; const int g = groupOf(f); return g > kKeyGroup ? own[g - kKeyGroup - 1] : g; } // without the key
inline int keyedGroup(int plain) { return plain == 1 + TuneKick ? kKeyGroup + 1 : plain == 1 + TuneToms ? kKeyGroup + 2 : plain == 1 + TunePerc ? kKeyGroup + 3 : kKeyGroup; }
inline const SoundField kTuneFields[kTunes] = {{"Kick and bass tune", -12, 12, false, 0, "st"}, {"Snare tune", -12, 12, false, 0, "st"}, {"Hats tune", -12, 12, false, 0, "st"},
                                               {"Toms tune", -12, 12, false, 0, "st"}, {"Percussion tune", -12, 12, false, 0, "st"}, {"Key", 0, 12, false, 12, ""}};
// The group of a factory pad, from its role in kits.py and its name. Snare takes the rims and side sticks, Hats only the hats
// (a shaker or a tambourine plays the hat's part in some kits, and moves with Percussion).
inline int tuneGroupOf(const std::string& role, const char* name) {
    auto starts = [&](const char* w) { return !std::strncmp(name, w, std::strlen(w)); };
    if (role == "kick") return 1 + TuneKick;
    if (role == "snare" || role == "clap" || starts("Side Stick") || starts("Cross Stick") || starts("Rim") || starts("Brush Rim")) return 1 + TuneSnare;
    if (role == "hat" || role == "ohat") return std::strstr(name, "Hat") ? 1 + TuneHats : 1 + TunePerc;
    if (role == "tom") return 1 + TuneToms;
    if (role == "perc") return 1 + TunePerc;
    if (role == "tone") return 1 + TuneKey;
    return 0; // cymbals, rides, risers, effects
}
// A pad saved before 1.0.13 has no group: the factory pad of that name gives it (that kit's first, then any kit's), else a word in the name
inline int guessTuneGroup(const char* kitName, int kind, const char* name) {
    if (!name[0]) return 0;
    const size_t n = std::strlen(name); int found = -1;
    for (int pass = 0; pass < 2 && found < 0; ++pass)
        for (int k = 0; k < kNumFactoryKits && found < 0; ++k) {
            if (pass == 0 && (std::strcmp(kFactoryKits[k].name, kitName) || kFactoryKits[k].kind != kind)) continue;
            for (const char* s : kFactoryKits[k].pads) { if (!s || std::strncmp(s, name, n) || s[n] != '|') continue; const char* r = s + n + 1; const char* e = std::strchr(r, '|'); found = tuneGroupOf(std::string(r, e ? e : r + std::strlen(r)), name); break; }
        }
    if (found >= 0) return found;
    auto has = [&](const char* w) { return std::strstr(name, w) != nullptr; };
    if (has("Kick") || has("808") || has("Sub")) return 1 + TuneKick;
    if (has("Snare") || has("Clap") || has("Rim") || has("Side Stick") || has("Cross Stick")) return 1 + TuneSnare;
    if (has("Hat")) return 1 + TuneHats;
    if (has("Tom")) return 1 + TuneToms;
    return 0;
}

struct Pad {
    char name[24] = "";
    PadFx fx;
    Sound layer[kLayers];
    int layers() const { int n = 0; for (int i = 0; i < kLayers; ++i) if (layer[i].on > .5f) n = i + 1; return n; }
    bool empty() const { return !name[0] && layers() == 0; }
};

// The master section, as host parameters see it (real units)
enum Master { MVolume, MRevSize, MRevDecay, MRevTone, MRevLevel, MDlyTime, MDlyFeed, MDlyTone, MDlyLevel, MDlyPing,
              MComp, MCompPunch, MTape, MGlue, MLimit, MVelocity, kNumMaster };
inline const SoundField kMasterFields[kNumMaster] = {
    {"Volume", -60, 6, false, 0, "dB"}, {"Reverb size", 0, 1, false, 0, "%"}, {"Reverb decay", .2f, 10, true, 0, "s"}, {"Reverb tone", 0, 1, false, 0, "%"}, {"Reverb level", 0, 1, false, 0, "%"},
    {"Delay time", 0, 7, false, 7, ""}, {"Delay feedback", 0, .95f, false, 0, "%"}, {"Delay tone", 0, 1, false, 0, "%"}, {"Delay level", 0, 1, false, 0, "%"}, {"Delay ping-pong", 0, 1, false, 1, ""},
    {"Compressor", 0, 1, false, 0, "%"}, {"Comp punch", 0, 1, false, 0, "%"}, {"Tape", 0, 1, false, 0, "%"}, {"Glue", 0, 1, false, 0, "%"}, {"Limiter", 0, 1, false, 1, ""}, {"Velocity", 0, 1, false, 0, "%"}};
inline const float kMasterDefaults[kNumMaster] = {0, .45f, 1.6f, .5f, 1, 2, .35f, .5f, 1, 1, 0, .5f, 0, 0, 1, 1};
inline const char* const kDelayTimes[8] = {"1/16", "1/8 T", "1/8", "1/8 D", "1/4 T", "1/4", "1/4 D", "1/2"};
inline const double kDelayBeats[8] = {.25, 1 / 3., .5, .75, 2 / 3., 1, 1.5, 2};

// 1.0.8 (Eetu: every kit dry by default, with effect settings to pick from): an FX state is the master's effects (reverb,
// delay, compressor, tape, glue) and every pad's reverb and delay sends, plus a level trim so that switching never jumps the
// volume. A kit carries four: Dry, Room, Mix (the kit as made) and Big.
constexpr int kFxStates = 4, kFxFirst = MRevSize, kFxFields = MGlue - MRevSize + 1; // master fields 1..13
inline const char* const kFxNames[kFxStates] = {"Dry", "Room", "Mix", "Big"};
struct FxState { float master[kFxFields]; float send[kPads][2]; float trim = 0; };

// 1.0.11 (Eetu's brief): six knobs for how the kit is played, on the Touch page. 50 % is the kit as made. Brush pressure and
// Sweep speed move every brush sweep, Tom glide and Tom shell every tom (the Tom model), Humanize how far a groove's percussion
// leans ahead of the beat and drifts, Ghost notes how loud a groove's ghost strokes are.
enum Touch { TPressure, TSweep, TGlide, TShell, THumanize, TGhosts, kTouch };
inline const SoundField kTouchFields[kTouch] = {{"Brush pressure", 0, 1, false, 0, "%"}, {"Sweep speed", 0, 1, false, 0, "%"}, {"Tom glide", 0, 1, false, 0, "%"},
                                                {"Tom shell", 0, 1, false, 0, "%"}, {"Humanize", 0, 1, false, 0, "%"}, {"Ghost notes", 0, 1, false, 0, "%"}};

constexpr int kAggroSteps = 11; // AGGRO at 0, 10 ... 100, where its level is matched
enum KitKind { DrumKit, PercKit, UserKit, CinemaKit }; // CinemaKit: 1.1.0
struct Kit {
    char name[32] = "Empty";
    int kind = UserKit;
    Pad pad[kPads];
    float master[kNumMaster];
    float aggro = .5f; // 1.0.1: the AGGRO knob, 0 mellow, .5 the kit as made, 1 everything pushed. Not in kit files: every kit starts at 50
    FxState fxs[kFxStates]; // 1.0.8
    float fx = 2;           // which of them is in; a kit from before 1.0.8 is its own Mix
    float touch[kTouch] = {.5f, .5f, .5f, .5f, .5f, .5f}; // 1.0.11: the Touch knobs, 50 % the kit as made
    float tuning[kTunes] = {}; // 1.0.13: the tuning knobs, semitones, 0 the kit as made. 1.1.0: and the key
    int lower = -1; // 1.1.0: the pad that the keys under the pads play as a melody (lowerKey), or none
    int room = 1; // 1.0.13: which reverb it plays through: 0 the one up to 1.0.12, 1 the airier one (Reverb.h), 2 since 1.1.0 the cinematic kits' hall (Hall.h). A kit from before keeps the old one, and since 1.0.14 the rest of its master section too (the lows, the limiter, AGGRO's levels), so that its projects play as they did
    bool even = true; // 1.0.15: it sounds at 96 or 192 kHz as it does at 48 (Voice::fit). A kit from before keeps its softer noise and louder toms up there, so that its projects play as they did
    bool multi = false; // 1.1.0: a multitrack kit: its pads play on eight mixer tracks, by what they are (Tracks.h), and so do those of the next kit. Kept in a project, not in kit files
    uint32_t came = 0; // 1.0.15, never saved: which arrival this kit belongs to (Drums::arrived), so that the window knows whether the kit that plays is still the one it opened from a file, or another of the same name
    float aggroTrim[kFxStates][kAggroSteps] = {}; // 1.0.13: dB that keep this kit as loud at every AGGRO setting as at 50, in each FX state (tools/aggrotrim.py). A kit from before has none and plays as it did
    Kit() { std::memcpy(master, kMasterDefaults, sizeof master); for (int i = 0; i < kPads; ++i) { pad[i].fx.note = (float)(kFirstNote + i); for (auto& l : pad[i].layer) l.on = 0; } deriveFx(); }
    int fxIndex() const { return std::clamp((int)std::lround(fx), 0, kFxStates - 1); }
    // the effects as they stand now, into a state
    void captureFx(FxState& s) const { std::memcpy(s.master, master + kFxFirst, sizeof s.master); for (int i = 0; i < kPads; ++i) { s.send[i][0] = pad[i].fx.reverb; s.send[i][1] = pad[i].fx.delay; } }
    // a state in: what was set in the state being left stays with it, so a tweak is still there on the way back
    void applyFx(int to, bool keep = true) {
        to = std::clamp(to, 0, kFxStates - 1); if (keep) captureFx(fxs[fxIndex()]);
        const FxState& s = fxs[to]; std::memcpy(master + kFxFirst, s.master, sizeof s.master);
        for (int i = 0; i < kPads; ++i) { pad[i].fx.reverb = s.send[i][0]; pad[i].fx.delay = s.send[i][1]; } fx = (float)to;
    }
    // For a kit that has no states of its own (made before 1.0.8): its effects as they are become Mix, Dry is them off,
    // and Room and Big are made from Mix. Trims stay 0, so the kit sounds exactly as it did.
    void deriveFx() {
        FxState mix; captureFx(mix); mix.trim = 0; fxs[2] = mix;
        FxState dry = mix; dry.master[MRevLevel - kFxFirst] = dry.master[MDlyLevel - kFxFirst] = 0; dry.master[MComp - kFxFirst] = dry.master[MTape - kFxFirst] = dry.master[MGlue - kFxFirst] = 0;
        for (auto& sd : dry.send) sd[0] = sd[1] = 0; fxs[0] = dry;
        FxState room = mix; float* m = room.master; auto at = [&](int k) -> float& { return m[k - kFxFirst]; }; at(MRevSize) = .3f; at(MRevDecay) = .7f; at(MRevLevel) = 1; at(MDlyLevel) = 0; at(MTape) = 0; at(MGlue) = std::max(at(MGlue), .15f);
        for (int i = 0; i < kPads; ++i) { room.send[i][0] = std::max(mix.send[i][0] * .6f, pad[i].empty() ? 0.f : .12f); room.send[i][1] = 0; } fxs[1] = room;
        FxState big = mix; m = big.master; at(MRevSize) = std::max(at(MRevSize), .8f); at(MRevDecay) = std::max(at(MRevDecay), 2.4f); at(MRevLevel) = 1; at(MDlyLevel) = std::max(at(MDlyLevel), .7f); at(MGlue) = std::min(1.f, at(MGlue) + .15f);
        for (int i = 0; i < kPads; ++i) { big.send[i][0] = std::max(mix.send[i][0], pad[i].empty() ? 0.f : .28f); big.send[i][1] = std::max(mix.send[i][1], pad[i].empty() ? 0.f : .06f); } fxs[3] = big;
        if (even) openSends(); fx = 2;
    }
    // 1.0.15: a state without a reverb or an echo had their level at 0: both in Dry, where every kit opens, the echo in Room. A pad's Room and Echo
    // knobs did nothing there. Now the level is up, Mix's, and no pad is sent: as silent as before, until one of them is. A kit from before keeps its own
    void openSends() {
        for (FxState& s : fxs) {
            const auto open = [&](int first, int level, int last, int bus) { if (s.master[level - kFxFirst] > 0) return;
                std::copy(fxs[2].master + first - kFxFirst, fxs[2].master + last + 1 - kFxFirst, s.master + first - kFxFirst); for (auto& send : s.send) send[bus] = 0; };
            open(MRevSize, MRevLevel, MRevLevel, 0); open(MDlyTime, MDlyLevel, MDlyPing, 1); }
    }
};

// What a host's piano roll calls a key: the name of the first pad on that note that has one, or nothing
constexpr int kLowerFirst = 28, kLowerLast = 59; // 1.1.0: the 32 keys right under the pads, E2 to B4 as FL Studio names them, where Low keys plays one pad as a melody (Drums::lowerKey)
inline std::string keyName(const Kit& k, int note) {
    for (const Pad& p : k.pad) if ((int)p.fx.note == note && p.name[0]) return p.name;
    if (k.lower < 0 || k.lower >= kPads || note < kLowerFirst || note > kLowerLast) return "";
    static const char* const letter[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; // no octave: hosts count them differently
    std::string is = std::string(letter[note % 12]) + " " + k.pad[k.lower].name; if (is.size() > 23) { size_t n = 23; while (n > 0 && ((unsigned char)is[n] & 0xC0) == 0x80) --n; is.resize(n); } return is; // as long as a pad's name may be, and never cut inside a letter
}

// The states in a file or a project, after the kit: "FXS1", which is in, then the four. The current one is taken from the kit as it stands.
inline void putFx(std::vector<uint8_t>& o, const Kit& k) {
    struct { int32_t tag, in; FxState s[kFxStates]; } c; c.tag = 0x31535846; c.in = k.fxIndex(); std::memcpy(c.s, k.fxs, sizeof c.s); k.captureFx(c.s[c.in]);
    const auto* b = (const uint8_t*)&c; o.insert(o.end(), b, b + sizeof c);
}
constexpr size_t kFxChunk = 8 + sizeof(FxState) * kFxStates;
// 1.0.11: the Touch knobs, after the states: "TCH1" and six values
constexpr size_t kTouchChunk = 4 + 4 * kTouch;
inline void putTouch(std::vector<uint8_t>& o, const Kit& k) { const int32_t tag = 0x31484354; const auto* b = (const uint8_t*)&tag; o.insert(o.end(), b, b + 4); b = (const uint8_t*)k.touch; o.insert(o.end(), b, b + sizeof k.touch); }
inline bool getTouch(Kit& k, const uint8_t* d, size_t size) { // false (and the knobs stay at 50 %) if there is no chunk here
    int32_t tag = 0; float t[kTouch]; if (size < kTouchChunk) return false; std::memcpy(&tag, d, 4); if (tag != 0x31484354) return false; std::memcpy(t, d + 4, sizeof t);
    for (int i = 0; i < kTouch; ++i) k.touch[i] = std::isfinite(t[i]) ? std::clamp(t[i], 0.f, 1.f) : .5f; return true;
}
// 1.0.13: the tuning knobs, after the Touch knobs: "TUN1" and five values in semitones
constexpr size_t kTuneChunk = 4 + 4 * kKnobTunes;
inline void putTune(std::vector<uint8_t>& o, const Kit& k) { const int32_t tag = 0x314E5554; const auto* b = (const uint8_t*)&tag; o.insert(o.end(), b, b + 4); b = (const uint8_t*)k.tuning; o.insert(o.end(), b, b + 4 * kKnobTunes); }
inline bool getTune(Kit& k, const uint8_t* d, size_t size) { // false (and the knobs stay at 0) if there is no chunk here
    int32_t tag = 0; float t[kKnobTunes]; if (size < kTuneChunk) return false; std::memcpy(&tag, d, 4); if (tag != 0x314E5554) return false; std::memcpy(t, d + 4, sizeof t);
    for (int i = 0; i < kKnobTunes; ++i) k.tuning[i] = std::isfinite(t[i]) ? std::clamp(t[i], -12.f, 12.f) : 0; return true;
}
// 1.0.13: the kit's AGGRO levels, after the tuning knobs: "AGT1" and eleven values in dB for each FX state
constexpr size_t kAggroChunk = 4 + sizeof(float) * kFxStates * kAggroSteps;
inline void putAggro(std::vector<uint8_t>& o, const Kit& k) { const int32_t tag = 0x31544741; const auto* b = (const uint8_t*)&tag; o.insert(o.end(), b, b + 4); b = (const uint8_t*)k.aggroTrim; o.insert(o.end(), b, b + sizeof k.aggroTrim); }
inline bool getAggro(Kit& k, const uint8_t* d, size_t size) { // false (and the kit has none) if there is no chunk here
    int32_t tag = 0; float t[kFxStates][kAggroSteps]; if (size < kAggroChunk) return false; std::memcpy(&tag, d, 4); if (tag != 0x31544741) return false; std::memcpy(t, d + 4, sizeof t);
    for (int s = 0; s < kFxStates; ++s) for (int i = 0; i < kAggroSteps; ++i) k.aggroTrim[s][i] = std::isfinite(t[s][i]) ? std::clamp(t[s][i], -20.f, 20.f) : 0; return true;
}
inline bool getFx(Kit& k, const uint8_t* d, size_t size) { // false (and the kit derives its own) if there is no chunk here
    int32_t tag = 0, in = 0; if (size < kFxChunk) return false; std::memcpy(&tag, d, 4); std::memcpy(&in, d + 4, 4); if (tag != 0x31535846 || in < 0 || in >= kFxStates) return false;
    FxState s[kFxStates]; std::memcpy(s, d + 8, sizeof s);
    for (auto& f : s) { for (int i = 0; i < kFxFields; ++i) { const SoundField& m = kMasterFields[kFxFirst + i]; if (!std::isfinite(f.master[i])) return false; f.master[i] = std::clamp(f.master[i], m.lo, m.hi); }
                       for (auto& sd : f.send) for (float& v : sd) v = std::isfinite(v) ? std::clamp(v, 0.f, 1.f) : 0; f.trim = std::isfinite(f.trim) ? std::clamp(f.trim, -12.f, 12.f) : 0; }
    std::memcpy(k.fxs, s, sizeof s); k.fx = (float)in; return true;
}
// 1.0.13: which reverb, after the AGGRO levels: "RVB1" and its number, 1.0.15: plus 256 for a kit that is even at every sample rate
constexpr size_t kRoomChunk = 8; constexpr int32_t kEven = 256;
inline void putRoom(std::vector<uint8_t>& o, const Kit& k) { const int32_t c[2] = {0x31425652, k.room | (k.room && k.even ? kEven : 0)}; const auto* b = (const uint8_t*)c; o.insert(o.end(), b, b + sizeof c); }
inline bool getRoom(Kit& k, const uint8_t* d, size_t size) { int32_t c[2]; if (size < kRoomChunk) return false; std::memcpy(c, d, sizeof c); if (c[0] != 0x31425652) return false; k.room = (c[1] & ~kEven) == 2 ? 2 : c[1] != 0; k.even = k.room && c[1] & kEven; return true; } // false (and it keeps the old reverb) if there is no chunk here
// Everything that follows a kit in a file, and the groove's settings in a project. An older one stops somewhere along the way.
constexpr size_t kRestChunks = kFxChunk + kTouchChunk + kTuneChunk + kAggroChunk + kRoomChunk;
constexpr size_t kPlaceChunk = 8, kEndChunk = 8, kKeyChunk = 12, kAfterFlair = kRestChunks + kPlaceChunk + kEndChunk + kKeyChunk; // 1.0.14: "PLC1", 1.0.15: "END1", and 1.1.0: "KEY1", only in a project and after all of those (saveState); and all that follows a project's Flair chunk
inline void putRest(std::vector<uint8_t>& o, const Kit& k) { putFx(o, k); putTouch(o, k); putTune(o, k); putAggro(o, k); putRoom(o, k); }
inline void getRest(Kit& k, const uint8_t* d, size_t size) {
    auto next = [&](bool (*get)(Kit&, const uint8_t*, size_t), size_t n) { if (!get(k, d, size)) return false; d += n; size -= n; return true; };
    next(getFx, kFxChunk) && next(getTouch, kTouchChunk) && next(getTune, kTuneChunk) && next(getAggro, kAggroChunk) && next(getRoom, kRoomChunk);
}

// 1.1.0: the key and the pad on the lower keys, at the very end of a kit's file or a project: "KEY2", 0 as made or 1 to 12 for C to B, and the pad's number or -1. The first draft of 1.1.0 wrote "KEY1", semitones from D
inline void putKey(std::vector<uint8_t>& o, const Kit& k) { const struct { int32_t tag; float key; int32_t lower; } c{0x3259454B, k.tuning[TuneKey], k.lower}; const auto* b = (const uint8_t*)&c; o.insert(o.end(), b, b + sizeof c); }
inline void getKey(Kit& k, const uint8_t* d, size_t size) { // an older one has none
    struct { int32_t tag; float key; int32_t lower; } c; if (size < sizeof c) return; std::memcpy(&c, d, sizeof c); const bool draft = c.tag == 0x3159454B; if (!draft && c.tag != 0x3259454B) return;
    if (std::isfinite(c.key)) { const int key = (int)std::lround(std::clamp(c.key, -12.f, 12.f)); k.tuning[TuneKey] = (float)(draft ? key ? (key + 14) % 12 + 1 : 0 : std::max(key, 0)); } k.lower = c.lower >= 0 && c.lower < kPads ? c.lower : -1;
}

// ---- host parameters: the master section, then six per pad. Saved by position: only ever add at the end.
enum PadParam { PLevel, PPan, PTune, PDecay, PCutoff, PReverb, kPadParams };
constexpr int kAggroParam = kNumMaster + kPads * kPadParams; // 1.0.1, after every pad
constexpr int kFxParam = kAggroParam + 1; // 1.0.8: Dry, Room, Mix, Big
constexpr int kTouchParam = kFxParam + 1; // 1.0.11: the six Touch knobs
constexpr int kTuneParam = kTouchParam + kTouch; // 1.0.13: the five tuning knobs, 1.1.0: and the key
constexpr int kNumParams = kTuneParam + kTunes;
inline const SoundField kAggroField = {"Aggro", 0, 1, false, 0, "%"};
inline const SoundField kFxField = {"FX", 0, kFxStates - 1, false, kFxStates - 1, ""};
inline const int kPadParamField[kPadParams] = {0, 1, 2, 3, 5, 15}; // into PadFx
inline const SoundField& paramField(int p) { return p >= kTuneParam ? kTuneFields[std::min(p - kTuneParam, kTunes - 1)] : p >= kTouchParam ? kTouchFields[std::min(p - kTouchParam, kTouch - 1)] : p == kFxParam ? kFxField : p == kAggroParam ? kAggroField : p < kNumMaster ? kMasterFields[p] : kPadFields[kPadParamField[(p - kNumMaster) % kPadParams]]; }
inline float paramDefault(int p) { return p >= kTuneParam ? 0.f : p >= kTouchParam ? .5f : p == kFxParam ? 0.f : p == kAggroParam ? .5f : p < kNumMaster ? kMasterDefaults[p] : PadFx().f()[kPadParamField[(p - kNumMaster) % kPadParams]]; }
inline float* paramPtr(Kit& k, int p) { if (p >= kTuneParam) return &k.tuning[std::min(p - kTuneParam, kTunes - 1)]; if (p >= kTouchParam) return &k.touch[std::min(p - kTouchParam, kTouch - 1)]; if (p == kFxParam) return &k.fx; if (p == kAggroParam) return &k.aggro; if (p < kNumMaster) return &k.master[p]; const int i = p - kNumMaster; return &k.pad[i / kPadParams].fx.f()[kPadParamField[i % kPadParams]]; }

inline float toNorm(const SoundField& f, float v) {
    v = std::clamp(v, f.lo, f.hi);
    return f.log ? f.lo > 0 ? std::log(v / f.lo) / std::log(f.hi / f.lo) : std::sqrt(v / f.hi) : (v - f.lo) / (f.hi - f.lo); // log from 0 on (Attack, 1.0.15): a square, so the small values have room on the knob
}
inline float fromNorm(const SoundField& f, float n) {
    n = std::clamp(n, 0.f, 1.f);
    float v = f.log ? f.lo > 0 ? f.lo * std::pow(f.hi / f.lo, n) : f.hi * n * n : f.lo + (f.hi - f.lo) * n;
    if (f.steps) v = f.lo + std::round((v - f.lo) * f.steps / (f.hi - f.lo)) * (f.hi - f.lo) / f.steps;
    return v;
}
inline std::string paramName(int p) {
    if (p < kNumMaster) return kMasterFields[p].name;
    if (p == kAggroParam) return "Aggro";
    if (p == kFxParam) return "FX";
    if (p >= kTuneParam) return kTuneFields[std::min(p - kTuneParam, kTunes - 1)].name;
    if (p >= kTouchParam) return kTouchFields[std::min(p - kTouchParam, kTouch - 1)].name;
    const int i = p - kNumMaster; char t[48]; std::snprintf(t, sizeof t, "Pad %c%d %s", 'A' + i / kPadParams / kPadsPerBank, i / kPadParams % kPadsPerBank + 1, kPadFields[kPadParamField[i % kPadParams]].name);
    return t;
}
// 1.0.15: what a knob shows reads back as itself when it is typed: 999.6 Hz is "1.00 kHz", not "1000 Hz", and a 0 has no sign. "Off" is only a level's lowest place: until then a tone knob at -15 dB said it too
inline bool canBeOff(const SoundField& f) { return f.lo <= -60; }
inline void formatField(const SoundField& f, float v, char* out, int size) {
    const std::string u = f.unit;
    if (u == "%") std::snprintf(out, size, "%d %%", (int)std::lround(v * 100));
    else if (u == "Hz") { if (const int hz = (int)std::lround(v); hz < 1000) std::snprintf(out, size, "%d Hz", hz); else std::snprintf(out, size, "%.2f kHz", v / 1000); }
    else if (u == "s") { if (const int ms = (int)std::lround(v * 1000); ms < 1000) std::snprintf(out, size, "%d ms", ms); else std::snprintf(out, size, "%.2f s", v); }
    else if (u == "dB" && canBeOff(f) && v <= f.lo + .05f) std::snprintf(out, size, "Off");
    else if (u == "dB" || u == "st") { if (std::fabs(v) < .05f) std::snprintf(out, size, "0.0 %s", f.unit); else std::snprintf(out, size, "%+.1f %s", v, f.unit); }
    else if (u == "x") std::snprintf(out, size, "x%.2f", v);
    else std::snprintf(out, size, "%.2f", std::fabs(v) <= .005f ? 0.f : v);
}
// A typed value in real units: "1.2 kHz", "450", "-3 dB", "35 %", "80 ms", "x1.5", "Off". False if there is no number in it. A number without a unit
// has the unit that the knob showed (for the value shown), or the other one where only that fits: over "1.20 kHz", "1.5" is 1.5 kHz and "450" is 450 Hz.
inline bool parseField(const SoundField& f, const char* s, float& out, float shown) {
    const std::string unit = f.unit; while (*s == ' ') ++s; if ((*s | 32) == 'x') ++s;
    float v; if (!readNumber(s, v)) { if (unit != "dB" || !says(s, "off")) return false; out = canBeOff(f) ? f.lo : 0; return true; }
    const auto either = [&](float a, float b) { const auto fits = [&](float x) { return x >= f.lo && x <= f.hi; }; return fits(a) || !fits(b) ? a : b; };
    if (says(s, "k")) v *= 1000;
    else if (says(s, "ms")) v /= 1000;
    else if (unit == "Hz" && !says(s, "hz")) v = shown >= 1000 ? either(v * 1000, v) : either(v, v * 1000);
    else if (unit == "s" && !says(s, "s") && (v == 0 || v >= 1)) v = shown < 1 ? either(v / 1000, v) : either(v, v / 1000); // "0.4" is never a part of a millisecond
    else if (unit == "%" || says(s, "%") || (unit == "st" && says(s, "c"))) v /= 100; // "-150 cents"
    out = std::clamp(v, f.lo, f.hi); return true;
}
inline bool parsePan(const char* s, float& v) { // "30% left", "R 30", "-30", "Center"
    const bool left = says(s, "l"), right = says(s, "r"), centre = says(s, "cent"); s += std::strcspn(s, "+-.,0123456789");
    if (!readNumber(s, v)) { v = 0; return centre; }
    v = std::clamp((left ? -std::fabs(v) : right ? std::fabs(v) : v) / 100, -1.f, 1.f); return true;
}
inline bool isPan(int p) { return p >= kNumMaster && p < kAggroParam && (p - kNumMaster) % kPadParams == PPan; }
inline void formatParam(int p, float v, char* out, int size) {
    if (p == MDlyTime) { std::snprintf(out, size, "%s", kDelayTimes[std::clamp((int)std::lround(v), 0, 7)]); return; }
    if (p == MLimit || p == MDlyPing) { std::snprintf(out, size, "%s", v > .5f ? "On" : "Off"); return; }
    if (p == kAggroParam) { std::snprintf(out, size, "%d", (int)std::lround(v * 100)); return; }
    if (p == kFxParam) { std::snprintf(out, size, "%s", kFxNames[std::clamp((int)std::lround(v), 0, kFxStates - 1)]); return; }
    if (p == kTuneParam + TuneKey) { std::snprintf(out, size, "%s", kKeyNames[std::clamp((int)std::lround(v), 0, 12)]); return; }
    if (p >= kTuneParam) { const int c = (int)std::lround(v * 100); if (!c) std::snprintf(out, size, "0 st"); else if (c % 100 == 0) std::snprintf(out, size, "%+d st", c / 100); else std::snprintf(out, size, "%+.2f st", c / 100.f); return; } // 1.0.13: semitones, to the cent
    if (isPan(p)) { if (std::fabs(v) < .005f) std::snprintf(out, size, "Center"); else std::snprintf(out, size, "%d%% %s", (int)std::lround(std::fabs(v) * 100), v < 0 ? "left" : "right"); return; }
    formatField(paramField(p), v, out, size);
}

// The other way: what formatParam writes, and what a person would type. shown: the value that the knob has now
inline bool parseParam(int p, const char* s, float& v, float shown) {
    const SoundField& f = paramField(p); while (*s == ' ') ++s;
    if (f.steps > 0) for (int i = 0; i <= f.steps; ++i) { char t[64]; const float x = f.lo + (f.hi - f.lo) * i / f.steps; formatParam(p, x, t, sizeof t); if (same(t, s)) { v = x; return true; } }
    return isPan(p) ? parsePan(s, v) : parseField(f, s, v, shown);
}

// ---- saving. "NBGO", version, then each list as a count and that many floats, so a newer version can add fields.
inline void putF(std::vector<uint8_t>& o, const float* f, int n) { const int32_t c = n; auto* b = (const uint8_t*)&c; o.insert(o.end(), b, b + 4); b = (const uint8_t*)f; o.insert(o.end(), b, b + n * 4); }
inline std::vector<uint8_t> saveKit(const Kit& k) {
    std::vector<uint8_t> o; auto put = [&](const void* p, size_t n) { auto* b = (const uint8_t*)p; o.insert(o.end(), b, b + n); };
    const int32_t head[4] = {0x4F47424E, 1, kPads, k.kind}; put(head, sizeof head); put(k.name, sizeof k.name);
    putF(o, k.master, kNumMaster);
    for (const Pad& p : k.pad) { put(p.name, sizeof p.name); putF(o, p.fx.f(), PadFx::kCount); const int32_t n = kLayers; put(&n, 4); for (const Sound& s : p.layer) putF(o, s.f(), Sound::kCount); }
    return o;
}
// Returns false and leaves the kit alone if the data is not a kit. newer: how many of its sounds only a newer version has (they are added to the count).
inline bool loadKit(Kit& out, const uint8_t* d, size_t size, size_t* used = nullptr, int* newer = nullptr) {
    size_t at = 0; auto get = [&](void* p, size_t n) { if (size - at < n || at > size) return false; if (n) std::memcpy(p, d + at, n); at += n; return true; };
    int32_t last = 0; // how many fields the list just read had
    auto getF = [&](float* f, int n) { int32_t c; if (!get(&c, 4) || c < 0 || c > 4096) return false; last = c; std::vector<float> t(c); if (!get(t.data(), (size_t)c * 4)) return false; for (int i = 0; i < std::min(c, n); ++i) if (std::isfinite(t[i])) f[i] = t[i]; return true; };
    int32_t head[4]; Kit k; k.room = 0; k.even = false; // as the version that saved it had them, until the chunk after the kit (getRoom) says otherwise
    if (!get(head, sizeof head) || head[0] != 0x4F47424E || head[2] < 0 || head[2] > 1024 || !get(k.name, sizeof k.name)) return false;
    k.name[31] = 0; if (!isText(k.name)) setName(k.name, k.name); k.kind = head[3] >= 0 && head[3] <= CinemaKit ? head[3] : (int)UserKit;
    if (!getF(k.master, kNumMaster)) return false;
    for (int i = 0; i < head[2]; ++i) {
        Pad p; for (auto& l : p.layer) l.on = 0;
        int32_t n = 0; if (!get(p.name, sizeof p.name) || !getF(p.fx.f(), PadFx::kCount) || !get(&n, 4) || n < 0 || n > 64) return false;
        p.name[sizeof p.name - 1] = 0; if (!isText(p.name)) setName(p.name, p.name); if (last <= kGroupField) p.fx.group = (float)guessTuneGroup(k.name, k.kind, p.name); /* 1.0.13: saved before the tuning groups */ if (last <= kRulesField) p.fx.rules = 0; // 1.0.15: a pad from before
        for (int l = 0; l < n; ++l) { Sound s; if (!getF(s.f(), Sound::kCount)) return false; if (l < kLayers) p.layer[l] = s; }
        if (i < kPads) k.pad[i] = p;
    }
    // 1.0.15: a model, a noise, a cymbal or a hit that a newer version has added is silent here. The nearest number that this version knows would be another sound
    for (Pad& p : k.pad) for (Sound& s : p.layer) if (s.on > .5f) {
        const auto past = [](float number, int count) { return number > count - .5f; }; const auto is = [&s](int model) { return std::fabs(s.model - model) < .5f; };
        const bool sound = past(s.model, kNumModels) || (is(Bronze) && past(s.pitch, kCymbalsMade)) || (is(Hit) && past(s.pitch, kHitsMade)), noise = s.noise > 0 && past(s.noiseMode, kNumNoiseModes);
        if (sound) s.on = 0; if (noise) s.noise = 0; if (newer) *newer += sound || noise; }
    // keep every value in range, whatever the file says
    for (int m = 0; m < kNumMaster; ++m) k.master[m] = std::clamp(k.master[m], kMasterFields[m].lo, kMasterFields[m].hi);
    for (Pad& p : k.pad) {
        for (int f = 0; f < PadFx::kCount; ++f) p.fx.f()[f] = std::clamp(p.fx.f()[f], kPadFields[f].lo, kPadFields[f].hi);
        for (Sound& s : p.layer) for (int f = 0; f < Sound::kCount; ++f) s.f()[f] = std::clamp(s.f()[f], kSoundFields[f].lo, f == 8 && ((int)std::lround(s.model) == Bronze || (int)std::lround(s.model) == Hit) ? 255.f : kSoundFields[f].hi); // 1.0.14: a bronze cymbal's Pitch is its number in the list, which goes on past 48. 1.1.0: a hit's too
    }
    k.deriveFx(); /* 1.0.8: the effects as saved are its Mix; a chunk after the kit (getFx) brings its own four */
    out = k; if (used) *used = at;
    return true;
}

} // namespace nb
