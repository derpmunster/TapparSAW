// Every sound parameter, in one table. All values are stored 0..1 and mapped here.
// Saved projects refer to parameters by position: only ever ADD to the end.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include "Text.h"
#include "Unison.h"

namespace engine {

constexpr int kDrawn1 = 3, kDrawn2 = 4; // choice index of the user-drawn wave
constexpr int kPunch1 = 4, kPunch2 = 5; // and of the Punch Saw (1.18)
constexpr int kTable1 = 5, kTable2 = 6; // and of the moving wavetables (1.24)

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
    SeqKeys, SeqFit, DistTone, ChType, DlFree, DlRoute, DlFilter, DlCut, DlRes, RvAir, MBody, MStrike, MGrain, PhPan, O1Inv, O2Inv, O3Inv,
    FLfo, L2Wave, L2Sync, L2Rate, L2To, L2Amt, L2To2, L2Amt2, L3Wave, L3Sync, L3Rate, L3To, L3Amt, L3To2, L3Amt2,
    EOn, ELoCut, ELoF, ELoG, E1F, E1G, E1Q, E2F, E2G, E2Q, EHiF, EHiG, EHiCut,
    XTone, XWeight, XAttack, XLength, XWidth, XMotion, XGrit, XSpace, // 1.4
    SeqMode, ArpOrder, ArpOctaves, ArpRepeat, ArpHold, FDriveType, // 1.5
    ModWheel, // 1.6
    InsModel, Ins1, Ins2, Ins3, Ins4, Ins5, Ins6, // 1.11: a real instrument in place of Osc 1, and its six knobs
    Tuning, // 1.13: the six-string guitars' tuning
    LowEnd, LowNote, // 1.16: a clean tone under the note, and its octave
    Variance, // 1.16: how much the player of a guitar part, a piano part or a bass line changes in the phrases and licks of Axechops
    Mics, // 1.16: where the microphones stand around an acoustic piano
    SeqFill, // 1.17: how often the pattern plays its last beat another way
    LFade, // 1.17: how slowly LFO 1 comes in over each note
    FAttC, FDecC, AAttC, ADecC, // 1.18: how the envelopes' attack and decay bend
    NoiseHit, // 1.18: the noise as a short burst on every stroke
    Ring, // 1.19, called Chime in the window: how long an acoustic piano's high overtones ring on after the stroke, 1 as before
    NoiseKind, // 1.20: white, or the noise of an old game chip, which follows the key
    CrossMode, CrossAmt, CrossEnv, // 1.23: Osc 2 in sync, in a ring with Osc 1, or bent by it
    HpReso, // 1.23: the Hi-pass has a resonance of its own
    FFeed, // 1.23: the filter's output, back into its input
    ArpRotate, // 1.23: the oscillators take turns, one for each note of the arpeggio
    O1Table, O1Pos, O1PosEnv, O1Step, O2Table, O2Pos, O2PosEnv, O2Step, O3Table, O3Pos, O3PosEnv, O3Step, // 1.24: moving wavetables: which row, where in it, how far the filter envelope moves that, and smooth or stepped
    Bar1, Bar2, Bar3, Bar4, Bar5, Bar6, Bar7, Bar8, Bar9, // 1.25: the organ's drawbars, from 16' to 1'
    DistFollow, // 1.26: how far Cutoff closes the distortion too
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

inline const char* const kOsc1Waves[] = {"Super Saw", "Super Square", "Super Triangle", "Drawn", "Punch Saw", "Wavetable"}; // the last two since 1.18 and 1.24
inline const char* const kOsc2Waves[] = {"Saw", "Pulse", "Triangle", "Sine", "Drawn", "Punch Saw", "Wavetable"};
inline const char* const kTableNames[] = {"Opening", "Pulses", "Peak", "Tear", "Vowels", "Pipes", "Hollow", "Bells", "Glass", "Folds", "Clang", "Mosaic"}; // 1.24, made in Tables.h
inline const char* const kTableMoves[] = {"Smooth", "Stepped"};
inline const char* const kOctaves[] = {"-2", "-1", "0", "+1", "+2"};
inline const char* const kFilters[] = {"Poly 24 LP", "Poly 12 LP", "Poly BP", "Poly 24 HP", "Ladder 24 LP", "Ladder 12 LP",
                                       "Grit LP", "Grit HP", "State LP", "State BP", "State Notch", "Howl 12 LP", "Regal 24 LP", "Silk 24 LP", "Thick 24 LP",
                                       "Vowel Bass", "Vowel Tenor", "Vowel Alto", "Vowel Soprano", // since 1.10
                                       "Acid 24 LP", // 1.17: a TB-303's
                                       "Off"}; // 1.18: the waves as they are
constexpr int kFilters14 = 11; // 1.4 had the first 11
constexpr int kFilters19 = 15; // 1.5 to 1.9 had the first 15
constexpr int kFilters116 = 19; // 1.10 to 1.16 had the first 19
inline const char* const kDriveTypes[] = {"Soft", "Warm", "Bite", "Fuzz"};
inline const char* const kWheelTargets[] = {"Cutoff", "Vibrato", "Rotor speed"}; // the last one since 1.25: it speeds up the rotary speaker
enum WheelTargets { WheelCutoff, WheelVibrato, WheelRotor }; constexpr int kWheels124 = 2;
inline const char* const kLfoWaves[] = {"Sine", "Triangle", "Saw", "Square", "Random", "Rise"};
constexpr int kWaves116 = 5, kRise = 5; // 1.0 to 1.16 had the first five. Rise goes up once, over the time of its rate, and stays there until all keys are up and a new note comes
// What LFO 2 and 3 can move. `depth` is how far 100 % goes, in knob travel, for those that are plain knobs.
enum Target { TOff, TPitch, TPitch2, TPitch3, TCutoff, TReso, TDrive, THiPass, TPulse, TDetune, TStack, TLevel1, TLevel2, TLevel3, TSub, TNoise, TVolume, TPan, TDist, TPhase, TChorus, TDelay, TReverb, TMorph, TRate1, TOutput, TRoll, TCross, TTable, kNumTargets };
constexpr int kTargets116 = 25; // 1.4 to 1.16 had the first 25
inline const char* const kTargetNames[] = {"Off", "Pitch", "Osc 2 pitch", "Osc 3 pitch", "Cutoff", "Resonance", "Filter drive", "Hi-pass", "Pulse width", "Detune", "Stack mix", "Osc 1 level", "Osc 2 level", "Osc 3 level", "Sub", "Noise", "Volume", "Pan", "Distort drive", "Phaser mix", "Chorus mix", "Delay mix", "Reverb mix", "Morph tone", "LFO 1 rate", "Output", "Step roll", "Cross", "Wave pos"};
struct TargetKnobs { int param[3]; float depth; };
inline constexpr TargetKnobs kTargets[kNumTargets] = {{{-1, -1, -1}, 0}, {{-1, -1, -1}, 0}, {{-1, -1, -1}, 0}, {{-1, -1, -1}, 0}, {{-1, -1, -1}, 0}, {{Reso, -1, -1}, .5f}, {{FDrive, -1, -1}, .5f}, {{HiPass, -1, -1}, .5f}, {{-1, -1, -1}, 0}, {{O1Detune, O2Detune, O3Detune}, .5f}, {{O1Mix, O2Mix, O3Mix}, .5f},
    {{O1Level, -1, -1}, .5f}, {{O2Level, -1, -1}, .5f}, {{O3Level, -1, -1}, .5f}, {{SubLevel, -1, -1}, .5f}, {{NoiseLevel, -1, -1}, .5f}, {{-1, -1, -1}, 0}, {{-1, -1, -1}, 0}, {{DistDrive, -1, -1}, .5f}, {{PhMix, -1, -1}, .5f}, {{ChMix, -1, -1}, .5f}, {{DlMix, -1, -1}, .5f}, {{RvMix, -1, -1}, .5f}, {{MShift, -1, -1}, .5f}, {{LRate, -1, -1}, .5f}, {{-1, -1, -1}, 0}, {{-1, -1, -1}, 0}, {{CrossAmt, -1, -1}, .5f}, {{O1Pos, O2Pos, O3Pos}, .5f}};
inline const char* const kLfoNames[] = {"LFO 1", "LFO 2", "LFO 3"};
inline const char* const kDist[] = {"Warm", "Hard", "Fold", "Tube", "Tape", "Diode", "Overdrive", "Fuzz", "Octave", "Zigzag", "Bitcrush", "Lo-fi", "Console", "Transformer", "Exciter", "Rectify", "Bias", "Squash", "Clean Amp", "Crunch Amp", "Lead Amp", "Bass Amp", "Chainsaw"}; // the last since 1.26
constexpr int kDist14 = 12, kDist112 = 18, kDist125 = 22; // 1.4 had the first 12, 1.12 the first 18: 1.13 added the four amps, 1.26 Chainsaw
inline const char* const kChorus[] = {"Wide", "June I", "June II", "June I+II", "Jove 4", "Solana", "Polyhex", "C-sharp 80", "Space D", "Rotary"}; // after classic synths, loosely. The last one, a speaker that turns, since 1.25
constexpr int kRotary = 9, kChorus124 = 9;
inline const char* const kTimes[] = {"1/16", "1/8 T", "1/8", "1/8 D", "1/4 T", "1/4", "1/4 D", "1/2", "Free"};
constexpr int kFreeTime = 8; // the delay runs on its own time in ms, not on the tempo
inline const char* const kRoutes[] = {"Ping-pong", "Stereo", "Mono"};
inline const char* const kEchoFilters[] = {"Soft", "LP 12", "LP 24", "HP 12", "HP 24", "Band", "Notch"}; // Soft is the Tone knob, the others use Cutoff and Reso

inline const char* const kOffOn[] = {"Off", "On"};
// The real instruments (1.11), in the order of the Instrument choice. Off keeps Osc 1. Saved as a position in this list: only ever add to the end.
inline const char* const kTunings[] = {"Standard", "Drop D", "DADGAD"};
inline const int8_t kTuningOffsets[3][6] = {{0, 0, 0, 0, 0, 0}, {-2, 0, 0, 0, 0, 0}, {-2, 0, 0, 0, -2, -2}}; // each tuning's six strings against standard, low to high, in semitones
inline const char* const kFills[] = {"Off", "2 bars", "4 bars", "8 bars"}; // how often a pattern changes its last beat (1.17)
inline const char* const kMics[] = {"Close", "Player", "Open lid", "Across the room"}; // an acoustic piano's microphones (1.16)
inline const char* const kLowNotes[] = {"Same note", "Octave down", "2 octaves"}; // the low end's tone against the key (1.16)
inline const char* const kInstruments[] = {"Off", "Tine Piano", "Reed Piano", "FM Piano", "Grand Piano", "Upright Piano", "Felt Piano", "Nylon Guitar", "Steel Guitar", "Harp", "Plucked Bass", "Pizzicato",
                                           "Trumpet", "Muted Trumpet", "Trombone", "French Horn", "Brass Section", "Violin", "Cello", "Double Bass", "Strings", "Flute", "Clarinet", "Oboe", "Saxophone",
                                           "Parlor Guitar", "Twelve-String", "Single Coil Guitar", "Humbucker Guitar", "Jazz Guitar", "Ukulele", "Mandolin", "Banjo", // the guitars of 1.12, appended
                                           "Bass Guitar", // 1.16
                                           "FM Bass", "FM Bell", // 1.24
                                           "Organ", "Clav", "Electric Grand", "Electric Sitar"}; // 1.25
constexpr int kNumInstruments = (int)(sizeof kInstruments / sizeof kInstruments[0]), kInstruments111 = 25, kInstruments115 = 33, kInstruments116 = 34; // how many 1.11, 1.12 to 1.15 and 1.16 had: their saved projects count the choice out of so many
inline const char* const kMorph[] = {"Off", "Stab", "Loop"};
inline const char* const kModes[] = {"Poly", "Mono", "Legato"};
// The first ones start over with the first note after silence. The Song ones (1.17) are where the song is: a slow wave goes on through the pauses of a line.
inline const char* const kSync[] = {"Free", "4 bars", "2 bars", "1 bar", "1/2", "1/4 D", "1/4", "1/4 T", "1/8", "1/8 T", "1/16", "Song 8 bars", "Song 4 bars", "Song 2 bars", "Song 1 bar", "8 bars"};
inline const double kSyncBeats[] = {0, 16, 8, 4, 2, 1.5, 1, 2 / 3., .5, 1 / 3., .25, 32, 16, 8, 4, 32};
constexpr int kSyncs116 = 11, kSongSync = 11, kNumSyncs = sizeof kSync / sizeof kSync[0]; // 1.0 to 1.16 had the first eleven
inline bool withTheSong(int sync) { return sync >= kSongSync && sync < kSongSync + 4; }
inline const char* const kKeyOrders[] = {"Up", "Down", "Up + down", "As played", "Random", "Last key"};
inline const char* const kSeqModes[] = {"Sequence", "Arpeggiator"};
inline const char* const kArpOrders[] = {"Up", "Down", "Up + down", "Down + up", "Inward", "Outward", "As played", "Random", "Chord"};
enum ArpOrders { ArpUp, ArpDown, ArpUpDown, ArpDownUp, ArpIn, ArpOut, ArpPlayed, ArpRandom, ArpChord };
constexpr int kLastKey = 5; // only the newest key counts
inline const char* const kRates[] = {"1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32", "1/32 T", "1/64"}; // the last two since 1.20: as fast as an old game machine plays its chords
inline constexpr int kPerBeat[] = {1, 2, 3, 4, 6, 8, 12, 16}, kRates119 = 6;
inline const char* const kNoises[] = {"White", "Chip", "Metal", "Breath", "Bottle", "Pluck", "Bell", "Wood", "Glass"}; // 1.20, the last six 1.24
inline const char* const kCross[] = {"Off", "Sync", "Ring", "Cross mod"}; // 1.23
enum CrossModes { CrossOff, CrossSync, CrossRing, CrossBend };

inline const ParamInfo kParams[NumParams] = {
    {"Osc 1 Wave", "Wave", Kind::Choice, 0, 5, 0, "", kOsc1Waves},
    {"Osc 1 Octave", "Octave", Kind::Choice, 0, 4, 2, "", kOctaves},
    {"Osc 1 Detune", "Detune", Kind::Percent, 0, 1, .35f, "%", nullptr},
    {"Osc 1 Mix", "Mix", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 1 Width", "Width", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 1 Level", "Level", Kind::Percent, 0, 1, .8f, "%", nullptr},
    {"Osc 2 Wave", "Wave", Kind::Choice, 0, 6, 1, "", kOsc2Waves},
    {"Osc 2 Octave", "Octave", Kind::Choice, 0, 4, 2, "", kOctaves},
    {"Osc 2 Semitones", "Semi", Kind::Linear, -12, 12, 0, "st", nullptr},
    {"Osc 2 Fine", "Fine", Kind::Linear, -50, 50, 0, "ct", nullptr},
    {"Osc 2 Pulse Width", "Pulse W", Kind::Linear, 5, 95, 50, "%", nullptr},
    {"Osc 2 Level", "Level", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Sub Level", "Sub", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Noise Level", "Noise", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Drift", "Drift", Kind::Percent, 0, 1, .2f, "%", nullptr},
    {"Glide", "Glide", Kind::Square, 0, 2000, 0, "ms", nullptr},
    {"Filter Type", "Type", Kind::Choice, 0, 20, 0, "", kFilters},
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
    {"LFO Wave", "Wave", Kind::Choice, 0, kRise, 0, "", kLfoWaves},
    {"LFO Rate", "Rate", Kind::Log, .05f, 20, 5, "Hz", nullptr},
    {"LFO to Pitch", "Pitch", Kind::Square, 0, 1200, 0, "ct", nullptr},
    {"LFO to Filter", "Filter", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"LFO to Pulse Width", "PWM", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Distortion Type", "Type", Kind::Choice, 0, 22, 0, "", kDist},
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
    {"Sequencer Rate", "Rate", Kind::Choice, 0, 7, 3, "", kRates},
    {"Sequencer Length", "Length", Kind::Linear, 1, 16, 16, "", nullptr},
    {"Sequencer Gate", "Gate", Kind::Linear, 5, 100, 60, "%", nullptr},
    {"Sequencer Swing", "Swing", Kind::Linear, 0, 60, 0, "%", nullptr},
    {"Envelope to Pitch", "Pitch env", Kind::Linear, -24, 24, 0, "st", nullptr},
    {"Morph Mode", "Mode", Kind::Choice, 0, 2, 0, "", kMorph},
    {"Morph Amount", "Amount", Kind::Percent, 0, 1, .6f, "%", nullptr},
    {"Morph Speed", "Speed", Kind::Log, .1f, 4, 1, "x", nullptr},
    {"Morph Tone Shift", "Tone", Kind::Linear, -12, 12, 0, "st", nullptr},
    {"Morph Smooth", "Smooth", Kind::Log, 1, 400, 12, "ms", nullptr},
    {"Master Volume", "Volume", Kind::Linear, -36, 12, 0, "dB", nullptr},
    {"Voice Mode", "Mode", Kind::Choice, 0, 2, 0, "", kModes},
    {"Velocity to Filter", "Velocity", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"LFO Sync", "Sync", Kind::Choice, 0, kNumSyncs - 1, 0, "", kSync},
    {"Mono Lows", "Mono low", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Pitch Bend Range", "Bend", Kind::Linear, 1, 24, 2, "st", nullptr},
    {"Osc 1 Voices", "Voices", Kind::Linear, 1, 16, 7, "", nullptr},
    {"Osc 1 Spread", "Spread", Kind::Choice, 0, 3, 0, "", kSpreads},
    {"Osc 1 Stack", "Stack", Kind::Choice, 0, 12, 0, "", kStacks},
    {"Osc 2 Voices", "Voices", Kind::Linear, 1, 16, 1, "", nullptr},
    {"Osc 2 Detune", "Detune", Kind::Percent, 0, 1, .35f, "%", nullptr},
    {"Osc 2 Mix", "Mix", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 2 Width", "Width", Kind::Percent, 0, 1, .7f, "%", nullptr},
    {"Osc 2 Spread", "Spread", Kind::Choice, 0, 3, 0, "", kSpreads},
    {"Osc 2 Stack", "Stack", Kind::Choice, 0, 12, 0, "", kStacks},
    {"Unison Phase Lock", "Phase lock", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Unison Drift", "Voice drift", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Unison Bass Focus", "Bass focus", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp Push", "Push", Kind::Linear, -12, 24, 0, "dB", nullptr},
    {"Comp Mix", "Mix", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Comp Low Crossover", "Low split", Kind::Log, 20, 2000, 120, "Hz", nullptr},
    {"Comp High Crossover", "High split", Kind::Log, 200, 18000, 2500, "Hz", nullptr},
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
    {"Osc 3 Wave", "Wave", Kind::Choice, 0, 6, 0, "", kOsc2Waves},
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
    {"Osc 3 Stack", "Stack", Kind::Choice, 0, 12, 0, "", kStacks},
    {"Osc 1 Separation", "Separate", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 2 Separation", "Separate", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 3 Separation", "Separate", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Osc 1 Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 2 Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 3 Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Sequencer Keys", "Keys", Kind::Choice, 0, 5, 0, "", kKeyOrders},
    {"Sequencer Fit Chord", "Fit chord", Kind::Choice, 0, 1, 1, "", kOffOn},
    {"Distortion Tone", "Tone", Kind::Percent, 0, 1, 1, "%", nullptr},
    {"Chorus Type", "Type", Kind::Choice, 0, 9, 0, "", kChorus},
    {"Delay Free Time", "Free time", Kind::Log, 1, 4000, 375, "ms", nullptr},
    {"Delay Routing", "Routing", Kind::Choice, 0, 2, 0, "", kRoutes},
    {"Delay Filter", "Filter", Kind::Choice, 0, 6, 0, "", kEchoFilters},
    {"Delay Filter Cutoff", "Cutoff", Kind::Log, 20, 20000, 2000, "Hz", nullptr},
    {"Delay Filter Resonance", "Reso", Kind::Percent, 0, 1, .2f, "%", nullptr},
    {"Reverb Air", "Air", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Morph Body", "Body", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Morph Strike", "Strike", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Morph Grain", "Grain", Kind::Percent, 0, 1, .3f, "%", nullptr},
    {"Phaser Pan", "Pan", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 1 Invert", "Invert", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Osc 2 Invert", "Invert", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Osc 3 Invert", "Invert", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Filter LFO", "LFO", Kind::Choice, 0, 2, 0, "", kLfoNames},
    {"LFO 2 Wave", "Wave", Kind::Choice, 0, kRise, 0, "", kLfoWaves},
    {"LFO 2 Sync", "Sync", Kind::Choice, 0, kNumSyncs - 1, 0, "", kSync},
    {"LFO 2 Rate", "Rate", Kind::Log, .05f, 20, .5f, "Hz", nullptr},
    {"LFO 2 Target A", "Target", Kind::Choice, 0, kNumTargets - 1, 0, "", kTargetNames},
    {"LFO 2 Amount A", "Amount", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"LFO 2 Target B", "Target", Kind::Choice, 0, kNumTargets - 1, 0, "", kTargetNames},
    {"LFO 2 Amount B", "Amount", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"LFO 3 Wave", "Wave", Kind::Choice, 0, kRise, 0, "", kLfoWaves},
    {"LFO 3 Sync", "Sync", Kind::Choice, 0, kNumSyncs - 1, 0, "", kSync},
    {"LFO 3 Rate", "Rate", Kind::Log, .05f, 20, 3, "Hz", nullptr},
    {"LFO 3 Target A", "Target", Kind::Choice, 0, kNumTargets - 1, 0, "", kTargetNames},
    {"LFO 3 Amount A", "Amount", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"LFO 3 Target B", "Target", Kind::Choice, 0, kNumTargets - 1, 0, "", kTargetNames},
    {"LFO 3 Amount B", "Amount", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"EQ", "EQ", Kind::Choice, 0, 1, 1, "", kOffOn},
    {"EQ Low Cut", "Low cut", Kind::Log, 10, 1000, 10, "Hz", nullptr},
    {"EQ Low Shelf", "Low", Kind::Log, 30, 1000, 150, "Hz", nullptr},
    {"EQ Low Gain", "Gain", Kind::Linear, -18, 18, 0, "dB", nullptr},
    {"EQ Bell 1", "Bell 1", Kind::Log, 30, 18000, 400, "Hz", nullptr},
    {"EQ Bell 1 Gain", "Gain", Kind::Linear, -18, 18, 0, "dB", nullptr},
    {"EQ Bell 1 Width", "Q", Kind::Log, .3f, 12, 1, "", nullptr},
    {"EQ Bell 2", "Bell 2", Kind::Log, 30, 18000, 3000, "Hz", nullptr},
    {"EQ Bell 2 Gain", "Gain", Kind::Linear, -18, 18, 0, "dB", nullptr},
    {"EQ Bell 2 Width", "Q", Kind::Log, .3f, 12, 1, "", nullptr},
    {"EQ High Shelf", "High", Kind::Log, 1000, 18000, 8000, "Hz", nullptr},
    {"EQ High Gain", "Gain", Kind::Linear, -18, 18, 0, "dB", nullptr},
    {"EQ High Cut", "High cut", Kind::Log, 500, 20000, 20000, "Hz", nullptr},
    {"Shape Tone", "Tone", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Weight", "Weight", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Attack", "Attack", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Length", "Length", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Width", "Width", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Motion", "Motion", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Grit", "Grit", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Shape Space", "Space", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Sequencer Mode", "Mode", Kind::Choice, 0, 1, 0, "", kSeqModes},
    {"Arp Order", "Order", Kind::Choice, 0, 8, 0, "", kArpOrders},
    {"Arp Octaves", "Octaves", Kind::Linear, 1, 4, 1, "", nullptr},
    {"Arp Repeat", "Repeat", Kind::Linear, 1, 4, 1, "", nullptr},
    {"Arp Hold", "Hold", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Filter Drive Type", "Drive type", Kind::Choice, 0, 3, 0, "", kDriveTypes},
    {"Mod Wheel Target", "Mod wheel", Kind::Choice, 0, 2, 0, "", kWheelTargets},
    {"Instrument", "Instrument", Kind::Choice, 0, kNumInstruments - 1, 0, "", kInstruments},
    {"Instrument Knob 1", "Knob 1", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Instrument Knob 2", "Knob 2", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Instrument Knob 3", "Knob 3", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Instrument Knob 4", "Knob 4", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Instrument Knob 5", "Knob 5", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Instrument Knob 6", "Knob 6", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Tuning", "Tuning", Kind::Choice, 0, 2, 0, "", kTunings}, // 1.13
    {"Low End", "Low end", Kind::Percent, 0, 1, 0, "%", nullptr}, // 1.16
    {"Low End Note", "Low note", Kind::Choice, 0, 2, 0, "", kLowNotes},
    {"Variance", "Variance", Kind::Percent, 0, 1, .5f, "%", nullptr},
    {"Microphones", "Mics", Kind::Choice, 0, 3, 2, "", kMics},
    {"Sequencer Fill", "Fill", Kind::Choice, 0, 3, 0, "", kFills},
    {"LFO Fade", "Fade", Kind::Time, 0, 60000, 0, "ms", nullptr},
    {"Filter Attack Curve", "Attack curve", Kind::Bipolar, -1, 1, 0, "%", nullptr}, // 1.18
    {"Filter Decay Curve", "Decay curve", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Amp Attack Curve", "Attack curve", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Amp Decay Curve", "Decay curve", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Noise Hit", "Noise hit", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Piano Chime", "Chime", Kind::Percent, 0, 1, 1, "%", nullptr},
    {"Noise Type", "Noise type", Kind::Choice, 0, 8, 0, "", kNoises}, // 1.20
    {"Cross", "Cross", Kind::Choice, 0, 3, 0, "", kCross}, // 1.23
    {"Cross Amount", "Amount", Kind::Percent, 0, 1, .4f, "%", nullptr},
    {"Cross Envelope", "Envelope", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Hi-Pass Resonance", "HP res", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Filter Feedback", "Feedback", Kind::Percent, 0, 1, 0, "%", nullptr},
    {"Arp Rotate", "Rotate", Kind::Choice, 0, 1, 0, "", kOffOn},
    {"Osc 1 Table", "Table", Kind::Choice, 0, 11, 0, "", kTableNames}, // 1.24
    {"Osc 1 Position", "Position", Kind::Percent, 0, 1, .3f, "%", nullptr},
    {"Osc 1 Position Envelope", "Envelope", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 1 Stepped", "Steps", Kind::Choice, 0, 1, 0, "", kTableMoves},
    {"Osc 2 Table", "Table", Kind::Choice, 0, 11, 0, "", kTableNames},
    {"Osc 2 Position", "Position", Kind::Percent, 0, 1, .3f, "%", nullptr},
    {"Osc 2 Position Envelope", "Envelope", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 2 Stepped", "Steps", Kind::Choice, 0, 1, 0, "", kTableMoves},
    {"Osc 3 Table", "Table", Kind::Choice, 0, 11, 0, "", kTableNames},
    {"Osc 3 Position", "Position", Kind::Percent, 0, 1, .3f, "%", nullptr},
    {"Osc 3 Position Envelope", "Envelope", Kind::Bipolar, -1, 1, 0, "%", nullptr},
    {"Osc 3 Stepped", "Steps", Kind::Choice, 0, 1, 0, "", kTableMoves},
    {"Drawbar 16'", "16'", Kind::Linear, 0, 8, 8, "", nullptr}, // 1.25: 0 is all the way in, 8 all the way out, 3 dB a step
    {"Drawbar 5 1/3'", "5 1/3'", Kind::Linear, 0, 8, 8, "", nullptr},
    {"Drawbar 8'", "8'", Kind::Linear, 0, 8, 8, "", nullptr},
    {"Drawbar 4'", "4'", Kind::Linear, 0, 8, 0, "", nullptr},
    {"Drawbar 2 2/3'", "2 2/3'", Kind::Linear, 0, 8, 0, "", nullptr},
    {"Drawbar 2'", "2'", Kind::Linear, 0, 8, 0, "", nullptr},
    {"Drawbar 1 3/5'", "1 3/5'", Kind::Linear, 0, 8, 0, "", nullptr},
    {"Drawbar 1 1/3'", "1 1/3'", Kind::Linear, 0, 8, 0, "", nullptr},
    {"Drawbar 1'", "1'", Kind::Linear, 0, 8, 0, "", nullptr},
    {"Distortion Follow", "Follow", Kind::Percent, 0, 1, 0, "%", nullptr}, // 1.26
};

// Which parameters belong to each oscillator. Oscillator 1 has no semitone, fine or pulse width.
struct OscParams { int wave, oct, semi, fine, pw, level, voices, detune, mix, width, shape, stack, sep, pan, invert, table, pos, posEnv, step; };
inline constexpr int kOscs = 3;
inline constexpr OscParams kOsc[kOscs] = {{O1Wave, O1Oct, -1, -1, -1, O1Level, O1Voices, O1Detune, O1Mix, O1Width, O1Shape, O1Stack, O1Sep, O1Pan, O1Inv, O1Table, O1Pos, O1PosEnv, O1Step},
                                          {O2Wave, O2Oct, O2Semi, O2Fine, O2PW, O2Level, O2Voices, O2Detune, O2Mix, O2Width, O2Shape, O2Stack, O2Sep, O2Pan, O2Inv, O2Table, O2Pos, O2PosEnv, O2Step},
                                          {O3Wave, O3Oct, O3Semi, O3Fine, O3PW, O3Level, O3Voices, O3Detune, O3Mix, O3Width, O3Shape, O3Stack, O3Sep, O3Pan, O3Inv, O3Table, O3Pos, O3PosEnv, O3Step}};
inline bool isTable(int osc, float wave) { return (int)std::lround(wave) == (osc ? kTable2 : kTable1); }
inline bool isCount(int p) { return p == SeqSteps || p == O1Voices || p == O2Voices || p == O3Voices || p == ArpOctaves || p == ArpRepeat; } // whole numbers: they switch, never glide
inline constexpr int kDrawbars = 9; inline bool isBar(int p) { return p >= Bar1 && p <= Bar9; } // the organ's drawbars
inline bool jumps(int p) { return kParams[p].kind == Kind::Choice || isCount(p); } // a new value counts at once, everything else glides to it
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
// Turns a value saved by 1.3 or older into today's. Envelope times ran from 1 or 2 ms to 10 s, and the compressor's splits moved less. Its lists: lastThen() below.
inline float from13(int p, float n) {
    if (p == CLow) return toNorm(p, 40 * std::pow(20.f, std::clamp(n, 0.f, 1.f))); if (p == CHigh) return toNorm(p, 800 * std::pow(15.f, std::clamp(n, 0.f, 1.f)));
    if (p < FAtt || p > ARel || kParams[p].kind != Kind::Time) return n;
    const float lo = p == FAtt || p == AAtt ? 1.f : 2.f; return toNorm(p, lo * std::pow(10000 / lo, std::clamp(n, 0.f, 1.f)));
}
inline float defaultNorm(int p) { return toNorm(p, kParams[p].def); }
// A choice and a whole number are saved as their place between the first and the last one, 0 to 1, so in a list that has grown the same place is another entry. Since 1.17 a project says how long each list was
// (Instrument::save), and lists may grow at their end without another line here: an older project finds its entries in the longer list, and a project or a preset from a later version finds here what this version knows.
inline int lastOf(int p) { return jumps(p) ? (int)std::lround(kParams[p].hi) : 0; }
// The last entry of a list in what an older version saved, by how many parameters it had and by the flags in its state.
inline int lastThen(int p, int count, int flags) {
    int had = 0; if (p >= count) return lastOf(p);
    if (p == FType) had = count <= SeqMode ? kFilters14 : !(flags & 8) ? kFilters19 : !(flags & 256) ? kFilters116 : 0; // 1.5 added types to 1.4's, 1.10 the Vowel filters, 1.17 the Acid filter
    else if (p == DistType) had = count <= SeqKeys ? 3 : count <= SeqMode ? kDist14 : !(flags & 32) ? kDist112 : !(flags & 256) ? kDist125 : 0; // 1.3 had three, 1.13 added the amps, 1.26 Chainsaw
    else if (p == DlTime) had = count <= SeqKeys ? 8 : 0; // no Free time until 1.4
    else if (p == InsModel) had = !(flags & 16) ? kInstruments111 : !(flags & 64) ? kInstruments115 : !(flags & 256) ? kInstruments116 : 0; // 1.12 added the guitars, 1.16 the Bass Guitar, 1.24 FM: 1.24.0 took a project of 1.16.0 for one of its own, and most of its instruments opened as the next one of the list
    else if (!(flags & 256)) had = p == ChType ? kChorus124 : p == ModWheel ? kWheels124 : p == O1Wave ? 4 : p == O2Wave || p == O3Wave ? 5 : p == L2To || p == L2To2 || p == L3To || p == L3To2 ? kTargets116 : p == O1Stack || p == O2Stack || p == O3Stack ? kStacks116 : p == LSync || p == L2Sync || p == L3Sync ? kSyncs116 : p == LWave || p == L2Wave || p == L3Wave ? kWaves116 : p == SeqRate ? kRates119 : 0; // 1.25 added the rotary speaker and Rotor speed; 1.20 added two rates; 1.17 added Output, the chords in the key, the song's bars and Rise
    return had ? had - 1 : lastOf(p);
}
inline bool fromList(int p, float n, int last, float& out) { // false: a later version's, which this one doesn't know
    const int first = (int)std::lround(kParams[p].lo), v = first + (int)std::lround(std::clamp(n, 0.f, 1.f) * (last - first)); if (v <= lastOf(p)) { out = toNorm(p, (float)v); return true; }
    out = isCount(p) ? 1.f : defaultNorm(p); return false;
}
inline bool playersChoice(int p) { return p == ModWheel || p == Variance; } // what the wheel does and how much a performance changes: a preset leaves them as they are
// A value saved by a version that had `count` parameters, as today's. Not for lists: those go by fromList().
inline float upgrade(int count, int p, float n) {
    if (p == ModWheel && count <= ModWheel) return toNorm(p, WheelVibrato); // saved before 1.6: the mod wheel keeps adding vibrato, as it did then
    return count <= SeqKeys ? from13(p, n) : n;
}

// The end of a knob where it is off: no hi-pass, no cut, no sound. It says so since 1.17; Volume read -36.0 dB there and was silent.
inline bool offAt(int p, float v) { return (p == Volume && v <= -35.95f) || ((p == HiPass || p == ELoCut) && v < 10.05f) || (p == EHiCut && v >= 19950); }
inline void formatValue(int p, float n, char* out, size_t size) {
    const ParamInfo& i = kParams[p];
    float v = toReal(p, n == n ? n : 0); // a host may ask for the text of what is no number: a list has no entry there
    if (offAt(p, v)) { std::snprintf(out, size, "Off"); return; }
    if (i.kind == Kind::Choice) { std::snprintf(out, size, "%s", i.choices[(int)v]); return; }
    if (i.kind == Kind::Percent || i.kind == Kind::Bipolar) { v *= 100; std::snprintf(out, size, i.kind == Kind::Bipolar && std::fabs(v) > .5f ? "%+.0f %%" : "%.0f %%", std::fabs(v) > .5f ? v : 0.f); return; } // no sign before a 0 (1.17; it was "+0 %" and "-0 %")
    if (p == BendRange) { std::snprintf(out, size, "%.0f st", v); return; }
    if (p == SeqSteps) { std::snprintf(out, size, v < 1.5f ? "%.0f step" : "%.0f steps", v); return; }
    if (p == ArpOctaves) { std::snprintf(out, size, v < 1.5f ? "%.0f octave" : "%.0f octaves", v); return; }
    if (p == ArpRepeat) { std::snprintf(out, size, v < 1.5f ? "%.0f time" : "%.0f times", v); return; }
    if (isCount(p)) { std::snprintf(out, size, v < 1.5f ? "%.0f voice" : "%.0f voices", v); return; }
    if (isBar(p)) { v = std::round(v * 10) / 10; std::snprintf(out, size, v == std::round(v) ? "%.0f" : "%.1f", v); return; } // "8", "7.5"
    if (p == O2Semi || p == O3Semi) { std::snprintf(out, size, std::fabs(v) > .5f ? "%+.0f st" : "0 st", v); return; }
    const char* unit = i.unit;
    if (unit[0] == ':') { std::snprintf(out, size, "%.1f:1", v); return; }
    if (v >= 999.5f && unit[0] == 'H') { v /= 1000; unit = "kHz"; } // what rounds to 1000 Hz is 1.00 kHz, and the digits below change where the rounded number does
    if (v >= 999.5f && unit[0] == 'm') { v /= 1000; unit = "s"; }
    const float a = std::fabs(v); if (a < .005f) v = 0;
    if (i.kind == Kind::Time && a < .005f) { std::snprintf(out, size, "0 ms"); return; }
    std::snprintf(out, size, a < 9.995f ? "%.2f%s%s" : a < 99.95f ? "%.1f%s%s" : "%.0f%s%s", v, *unit ? " " : "", unit);
}

// Reads "1.2 kHz", "450", "-3 dB", "Saw", with blanks or without. Returns false when it makes no sense.
inline bool parseValue(int p, const char* s, float& norm) {
    const ParamInfo& i = kParams[p];
    auto same = [](const char* a, const char* b) { for (;; ++a, ++b) { while (*a == ' ') ++a; while (*b == ' ') ++b; if (!*a || !*b) return *a == *b; if ((*a | 32) != (*b | 32)) return false; } }; // "1/8t" is 1/8 T
    while (*s == ' ') ++s;
    if (i.kind == Kind::Choice) { for (int k = 0; k <= (int)i.hi; ++k) if (same(s, i.choices[k])) { norm = toNorm(p, (float)k); return true; } return false; }
    if (same(s, "Off") && (offAt(p, i.lo) || offAt(p, i.hi))) { norm = offAt(p, i.lo) ? 0.f : 1.f; return true; }
    double read; const char* end = readNumber(s, read); if (!end || !(std::fabs(read) < 1e30)) return false;
    float x = (float)read;
    while (*end == ' ') ++end;
    if (i.kind == Kind::Percent || i.kind == Kind::Bipolar) x /= 100;
    if ((*end | 32) == 'k' || (i.unit[0] == 'm' && (*end | 32) == 's')) x *= 1000;
    norm = toNorm(p, x); return true;
}

} // namespace engine
