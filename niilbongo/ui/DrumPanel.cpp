// NiilBongo's window: sixteen sticker pads on a rink at the left; the selected pad's sound, its effects, the kit's touch
// or the master section at the right. The look (1.0.13) is a sheet of supporter stickers from a print shop: one designed
// sticker for each family of drum, in green, yellow, black and white, with a white die-cut edge. All of it is drawn here
// as plain shapes and letters; no club's or group's mark is reproduced.
#include "DrumPanel.h"
#include <algorithm>
#include <cwchar>
#include <cwctype>
#include <functional>
#include <map>
#include <string_view>
#ifdef _WIN32
#include <windows.h>
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#else
#include "../../ui/MacGdi.h" // the same drawing calls, on top of AppKit
#endif
#include "../../ui/Fonts.h"   // IBM Plex Sans Condensed, inside the plugin (shared with TapparSAW)
#include "Wordmark.h"
#include "Stickers.h"
#include "../engine/Factory.h"
#include "../engine/KitSwitch.h"
#include "../engine/KitFile.h"

using namespace nb;
using namespace Gdiplus;

static float gScale = 0;
float DrumPanel::scale() { // follows the display until the user picks a size
    if (gScale <= 0) { const int d = platform::displayPercent(); gScale = std::clamp(platform::setting("Scale", d >= 190 ? 200 : d >= 150 ? 150 : d >= 120 ? 125 : 100), 100, 200) / 100.f; }
    return gScale;
}
int DrumPanel::width() { return (int)std::lround(W * scale()); }
int DrumPanel::height() { return (int)std::lround(H * scale()); }

// ---- the three looks (1.0.13). Every colour is named by its job, as in TapparSAW's ui/Skins.h; a page mixes none of its own.
struct Skin {
    const wchar_t* name;
    Color words, quiet, off;            // main words; labels and secondary words; what is unavailable now
    Color accent, onAccent;             // two jobs only: a value you set (an arc, a bar) and what is chosen (filled, with these words on it)
    Color ground, band, edge;           // the page; the header; the one line under the header
    Color bandWords, bandQuiet, bandOff; // words and marks on the header: main, secondary, unavailable
    Color board;                        // the scoreboard in the header
    Color rule;                         // hairlines between groups
    Color well;                         // displays: the pad's name and hit, the foot with the groove
    Color control, controlHot;          // buttons, and the same under the mouse
    Color track, disc, discHot, pointer; // knobs: the empty arc, the disc, its pointer
    Color lamp, warn;                   // a signal (the level, the groove's step, a hit in another bank), and the output at its limit
    Color rink;                         // the rink's markings under the pads, one quiet tone
    Color cut, lift;                    // a sticker's die-cut edge; its hard offset where the ground is light (alpha 0: none)
};
static const Skin kSkins[] = { // in the order of the menu's saved numbers: Classic 0, Light 1, Dark 2
    {L"Classic", {255, 244, 246, 244}, {255, 178, 192, 185}, {255, 128, 142, 135}, {255, 255, 208, 0}, {255, 20, 22, 21},
     {255, 28, 35, 32}, {255, 0, 104, 56}, {255, 250, 250, 246}, {255, 255, 255, 255}, {255, 196, 228, 210}, {255, 150, 200, 170}, {255, 13, 16, 15}, {255, 54, 65, 60}, {255, 13, 16, 15},
     {255, 50, 60, 56}, {255, 66, 79, 73}, {255, 58, 69, 64}, {255, 0, 96, 52}, {255, 0, 118, 64}, {255, 255, 255, 255},
     {255, 72, 220, 128}, {255, 255, 92, 84}, {255, 45, 56, 51}, {255, 250, 250, 246}, {0, 0, 0, 0}},
    {L"Light", {255, 18, 26, 22}, {255, 72, 84, 78}, {255, 110, 119, 114}, {255, 0, 116, 62}, {255, 255, 255, 255},
     {255, 234, 236, 229}, {255, 255, 255, 255}, {255, 0, 104, 56}, {255, 18, 26, 22}, {255, 72, 84, 78}, {255, 140, 148, 144}, {255, 226, 229, 220}, {255, 204, 209, 200}, {255, 255, 255, 255},
     {255, 216, 220, 211}, {255, 200, 206, 195}, {255, 208, 212, 203}, {255, 46, 52, 49}, {255, 66, 74, 70}, {255, 255, 255, 255},
     {255, 0, 128, 64}, {255, 200, 24, 32}, {255, 214, 219, 211}, {255, 255, 255, 255}, {255, 172, 178, 166}},
    {L"Dark", {255, 232, 234, 230}, {255, 180, 186, 182}, {255, 128, 134, 130}, {255, 255, 208, 0}, {255, 20, 22, 21},
     {255, 36, 38, 38}, {255, 26, 28, 28}, {255, 196, 200, 194}, {255, 232, 234, 230}, {255, 180, 186, 182}, {255, 106, 112, 109}, {255, 14, 15, 15}, {255, 58, 62, 60}, {255, 14, 15, 15},
     {255, 54, 58, 56}, {255, 70, 75, 72}, {255, 62, 66, 64}, {255, 88, 95, 91}, {255, 106, 114, 110}, {255, 240, 242, 238},
     {255, 72, 220, 128}, {255, 255, 92, 84}, {255, 52, 56, 54}, {255, 226, 228, 222}, {0, 0, 0, 0}},
};
static constexpr int kNumSkins = 3;
static int gSkin = -1; // shared by every open window
static const Skin& skin() { if (gSkin < 0) gSkin = std::clamp(platform::setting("Skin", 0), 0, kNumSkins - 1); return kSkins[gSkin]; }
static Color fade(Color c, int alpha) { return Color(alpha, c.GetR(), c.GetG(), c.GetB()); }
static Color mixColour(Color a, Color b, float t) { auto m = [t](int x, int y) { return (int)std::lround(x + (y - x) * t); }; return Color(255, m(a.GetR(), b.GetR()), m(a.GetG(), b.GetG()), m(a.GetB(), b.GetB())); }

// The stickers (1.0.13): one designed set. Each family of drum has its own die-cut shape and its own two inks, so a player finds the
// snare by its shape before reading it. Nine toms are one design. A sound of the user's own that names no drum is a plain label.
using namespace stickers;
struct Inks { Color fill, letters; };
static const Color kGreen(255, 0, 100, 54), kYellow(255, 255, 208, 0), kBlack(255, 22, 24, 23), kWhite(255, 250, 250, 246);
static Inks inksOf(int f) {
    switch (f) { case FKick: return {kBlack, kYellow}; case FSnare: return {kWhite, kBlack}; case FHat: return {kYellow, kBlack}; case FTom: return {kGreen, kWhite};
                 case FCymbal: return {kYellow, kGreen}; case FPerc: return {kGreen, kYellow}; case FEffect: return {kBlack, kWhite}; case FHit: return {kBlack, kYellow}; case FTone: return {kWhite, kBlack}; default: return {kWhite, kGreen}; } }

static std::wstring toWide(const char* s) { // UTF-8 in; wchar_t is 16 bits on Windows and 32 on a Mac
    std::wstring r; const auto* p = (const unsigned char*)s;
    while (*p) {
        uint32_t c = *p++; int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0; if (more) c &= 0x3F >> more;
        for (; more && (*p & 0xC0) == 0x80; --more) c = c << 6 | (*p++ & 0x3F);
        if (sizeof(wchar_t) == 2 && c > 0xFFFF) { c -= 0x10000; r += (wchar_t)(0xD800 + (c >> 10)); r += (wchar_t)(0xDC00 + (c & 0x3FF)); } else r += (wchar_t)c;
    }
    return r;
}
static std::wstring toWide(const std::string& s) { return toWide(s.c_str()); }
static std::string utf8(const std::wstring& s) { // UTF-16 on Windows, UTF-32 on a Mac
    std::string r;
    for (size_t i = 0; i < s.size(); ++i) {
        uint32_t c = (uint32_t)s[i]; if (sizeof(wchar_t) == 2 && c >= 0xD800 && c < 0xDC00 && i + 1 < s.size()) c = 0x10000 + ((c - 0xD800) << 10) + ((uint32_t)s[++i] - 0xDC00);
        if (c < 0x80) r += (char)c; else if (c < 0x800) { r += (char)(0xC0 | c >> 6); r += (char)(0x80 | (c & 63)); }
        else if (c < 0x10000) { r += (char)(0xE0 | c >> 12); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
        else { r += (char)(0xF0 | c >> 18); r += (char)(0x80 | (c >> 12 & 63)); r += (char)(0x80 | (c >> 6 & 63)); r += (char)(0x80 | (c & 63)); }
    }
    return r;
}

// What each control does, for the line at the bottom left
static const wchar_t* const kSoundHints[Sound::kCount] = {
    L"How the body is made: analog style, FM, metal, or a modeled skin, plate, bar, bell, tube, string, cymbal or hand drum.", L"The pitch the body settles on. For a cymbal: its size, smaller to the right.", L"How long the body rings.",
    L"Brightness: more overtones and a harder strike to the right.", L"The click at the very start of the hit.", L"Level of the body, the pitched part.",
    L"Level of the noise: snare wires, hat sizzle, claps, breath.", L"Warm overdrive inside the sound.", L"How far above its tune the hit starts before it falls.", L"How fast the pitch falls.", L"", L"",
    L"How long the noise lasts.", L"Low, band or high noise, a clap's bursts, a shaker's beads, or a brush: a Sweep, a Stir for as long as the note, a tap's Wires.", L"Sharpness of the noise filter.", L"Fade-in time: zero for drums, longer for swells and risers.",
    L"How much louder a harder hit is.", L"How much brighter a harder hit is.", L"Small changes from hit to hit, so repeats do not sound like a machine.", L"Level of this layer.",
    L"This layer plays for hits from this strength (0 to 127)...", L"...up to this strength.", L"", L"", L"How many strike together.", L"",
    L"How the way up bends over the Attack: up at the last moment to the left, almost at once to the right. In the middle it is straight.",
    L"How the way down bends over the Decay: down at once with a long, quiet tail to the left, held and then falling to the right."};
static const wchar_t* const kCharHints[kNumModels] = {
    L"From a round sine to a triangle with more edge.", L"How much the second oscillator bends the first: clean to clangy.", L"Adds ring modulation between the six oscillators: more clang.", L"From square waves to softer triangles.",
    L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.",
    L"More breath noise and a shorter ring.", L"How fast the string loses its brightness.", L"How much the highs swell in after the stick lands: a ride's ping to the left, a crash's wash to the right.",
    L"How much the drum's shell rings with the head: none to the left, a lot to the right.", L"From wood (a wood block, a clave) to metal (a cowbell, an agogo).",
    L"The drum: deep and open with low air to the left, small and closed in the middle, a skin tuned to a note (tabla) to the right.",
    L"How far the highs swell in after the stick: all there at once to the left, a slow bloom to the right.",
    L"The size of what is struck: smaller and quicker to the left, larger and slower to the right. The middle is as made."};
static const wchar_t* const kSpreadHints[kNumModels] = {
    L"The curve of the pitch fall: lingering to the left, dropping at once to the right.", L"The pitch of the second oscillator against the first, from half to eight times.", L"Pulls the six oscillators together or apart.", L"The distance between the two oscillators, from unison to an octave.",
    L"Where the mallet strikes: the edge to the left, the middle to the right.", L"Where the mallet strikes: the edge to the left, the middle to the right.", L"Where the mallet strikes: the end to the left, the middle to the right.", L"Where the mallet strikes: the rim to the left, the waist to the right.",
    L"Moves the breath to higher harmonics, like blowing harder.", L"Where the string is plucked: near its end to the left, the middle to the right.", L"Where the stick lands: the bell to the left, the edge to the right.",
    L"Where the stick lands: the middle of the head to the left (round), toward the edge to the right (more overtones).", L"Where the stick lands: the middle to the left (the note), the edge to the right (more overtones).",
    L"Where the hand lands: the middle of the skin to the left (deep), the rim to the right (it rings).",
    L"How wide the cymbal sounds: the same in both ears to the left, a left and a right of its own to the right.",
    L"How far apart the players stand. The bass stays in the middle, wherever they are."};
// 1.0.14: a bronze cymbal has a splash and a swell where a drum has a body and a noise, so some of its knobs have names and hints of their own. 1.1.0: so has a cinematic hit
struct OwnKnob { int field; const wchar_t *name, *hint; };
static const SoundField kBronzeField = {"Cymbal", 0, kNumBronzes - 1, false, kNumBronzes - 1, ""}, kHitField = {"Hit", 0, kHitCount - 1, false, kHitCount - 1, ""}; // Pitch says which cymbal or hit it is
static const SoundField kModelField = {"Model", 0, kModelsOffered - 1, false, kModelsOffered - 1, ""}, kNoiseField = {"Noise type", 0, kNoisesOffered - 1, false, kNoisesOffered - 1, ""};
static const OwnKnob kBronzeKnobs[] = {
    {1, nullptr, L"The cymbal's size: larger and lower to the left, smaller and higher to the right. 1.00 kHz is as made."}, {2, nullptr, L"How long the air rings. A short note fades sooner than a held one."}, {4, nullptr, L"The stick landing on the metal."},
    {5, L"Splash", L"The short, dense middle right after the stick."}, {6, nullptr, L"How much of the cymbal is white noise and how much ringing metal."}, {8, L"Cymbal", L"Which cymbal it is."}, {9, nullptr, L"Not used by a bronze cymbal."},
    {12, L"Splash time", L"How long the splash lasts."}, {13, nullptr, L"Not used by a bronze cymbal."}, {14, nullptr, L"Not used by a bronze cymbal."}, {15, nullptr, L"How long the highs take to swell in. Further to the right the whole cymbal swells up to its strike."}};
static const OwnKnob kHitOwnKnobs[] = {
    {1, nullptr, L"The hit's pitch. A lower one is a larger thing: slower, darker, longer."}, {2, nullptr, L"How long it rings on. A hit rings out, however short its note."}, {3, nullptr, L"Darker to the left, brighter to the right. The middle is as made."},
    {4, L"Impact", L"The strike itself, on top of the boom. The middle is as made."}, {5, L"Weight", L"The low end: the boom and the sub. The middle is as made."}, {6, L"Tail", L"What follows the strike: short and dry to the left, long and full to the right."},
    {7, nullptr, L"Drives the hit: rounder to the left, denser and rougher to the right. The sub stays clean."}, {8, L"Hit", L"Which hit it is."}, {kPlayersField, L"Players", L"How many strike together, up to sixteen."},
    {12, nullptr, L"Not used by a cinematic hit."}, {13, nullptr, L"Not used by a cinematic hit."}, {14, L"Tightness", L"How closely the players strike together: loose to the left, as one to the right."}, {15, nullptr, L"A slower start: the hit fades in instead of striking. None at zero."},
    {kAttackCurve, nullptr, L"How the hit swells: slowly first to the left, fast first to the right. The middle is as made."},
    {10, nullptr, L"The size of what is struck: smaller and quicker to the left, larger and slower to the right."}, {11, nullptr, L"How far apart the players stand. The bass stays in the middle, wherever they are."}, {18, nullptr, L"Each hit a little different, as a player's are."}};
static const wchar_t* const kHitShort[] = { // a hit's name on a knob 76 px wide
    L"Taiko Sub", L"Taiko Low", L"Taiko Mid", L"Taiko High", L"Slam Sub", L"Slam Low", L"Slam Mid", L"Slam High", L"Tam Sub", L"Tam Low", L"Tam Mid", L"Tam High", L"Drop Sub", L"Drop Low", L"Drop Mid", L"Drop High", L"Bell + Sub",
    L"Giant Sub", L"Giant Low", L"Giant Mid", L"Giant High", L"Bass Sub", L"Bass Low", L"Bass Mid", L"Bass High", L"Toms Sub", L"Toms Low", L"Toms Mid", L"Toms High", L"Timpani", L"Frame Sub", L"Frame Low", L"Frame Mid", L"Frame High",
    L"Sticks Sub", L"Sticks Low", L"Sticks Mid", L"Sticks High", L"Wood Sub", L"Wood Low", L"Wood Mid", L"Wood High", L"Steel Sub", L"Steel Low", L"Steel Mid", L"Steel High", L"Crash Low", L"Crash High", L"Swell Long", L"Swell Short",
    L"Bowed", L"Piano", L"Strings", L"Tube Bell", L"Door Sub", L"Door Low", L"Door Mid", L"Door High",
    // 1.2.0
    L"Sub Boom", L"Dist. Sub", L"Dist. Low", L"Dist. Mid", L"Dist. High", L"Quake Sub", L"Quake Low", L"Quake Mid", L"Quake High", L"Brass Br.", L"Saw Br.", L"FM Br.", L"Broken Br.",
    L"Pulse", L"Power Sub", L"Power Low", L"Power Mid", L"Power High", L"Crush Sub", L"Crush Low", L"Crush Mid", L"Crush High", L"Reactor Sub", L"Reactor Low", L"Reactor Mid", L"Reactor Hi", L"Neon", L"Android", L"Hologram", L"Glitch Br.",
    L"Slam 2 Sub", L"Slam 2 Low", L"Slam 2 Mid", L"Slam 2 Hi", L"Glitch Sub", L"Glitch Low", L"Glitch Mid", L"Glitch High", L"Spark Sub", L"Spark Low", L"Spark Mid", L"Spark High", L"Implo Sub", L"Implo Low", L"Implo Mid", L"Implo High",
    L"Riser 1 bar", L"Riser 2", L"Riser 4", L"Riser 8", L"Down 1/4", L"Down 2/4", L"Down 1 bar", L"Down 2", L"Fly 1/4", L"Fly 2/4", L"Fly 1 bar", L"Fly 2", L"Suck 1/4", L"Suck 2/4", L"Suck 1 bar", L"Suck 2",
    // 1.3.0
    L"Deep Sub", L"Deep Low", L"Deep Mid", L"Deep High", L"Demon Sub", L"Demon Low", L"Demon Mid", L"Demon High", L"Forge Sub", L"Forge Low", L"Forge Mid", L"Forge High", L"Lure Sub", L"Lure Low", L"Lure Mid", L"Lure High",
    L"Wraith Sub", L"Wraith Low", L"Wraith Mid", L"Wraith High", L"Wings Sub", L"Wings Low", L"Wings Mid", L"Wings High", L"Hot Long", L"Hot Short", L"Cold Long", L"Cold Short", L"Ice Walker", L"Watch Horn", L"Organ",
    L"Storm 2 bars", L"Storm 1 bar", L"Storm 2/4", L"Storm 1/4", L"Light", L"Hearts 2 bars", L"Hearts 1 bar", L"Hearts 2/4", L"Hearts 1/4", L"Stone Sub", L"Stone Low", L"Stone Mid", L"Stone High",
    L"Circle Low", L"Circle Mid", L"Circle High", L"Circle Shell", L"Voices"};
static_assert(sizeof kHitShort / sizeof *kHitShort == kHitCount, "every hit has a short name");
static const OwnKnob kBeatsKnob = {2, L"Length", L"How long it takes, in beats of the song. It always ends on the beat."}; // 1.2.0: a riser, a downlifter, a fly-by or a reverse suck
static const OwnKnob kStirKnobs[] = { // 1.1.0: a brush that stays on the head
    {1, nullptr, L"The note of the drum's head under the brush."}, {2, nullptr, L"How long the brush keeps moving when a note has no length. A held note keeps it moving until the note ends."}, {4, L"Shake", L"The shaking wrist of a brush roll. None at zero."},
    {5, nullptr, L"How much of the drum sounds under the wires."}, {6, nullptr, L"Level of the brush: its wires, and the drum they move."}, {11, L"Stroke", L"Straight across the head to the left, round it to the right."}, {12, L"Lift", L"How long the last of the sound takes when the brush leaves the head."},
    {14, L"Grit", L"The wires catching on the head's coating: smooth to the left, rough to the right."}, {15, L"Landing", L"How softly the brush comes down on the head."}};
static const wchar_t* const kFingersHint = L"From the first finger to the last: one finger at zero, two to four up to 15 ms, all five rolled off up to 50 ms. Beyond that the stroke fades in."; // 1.0.13: Attack on a hand drum
static const wchar_t* const kPadHints[PadFx::kCount] = {
    L"The pad's volume.", L"Left or right.", L"Tunes the whole pad, in semitones.", L"Makes the whole pad shorter or longer.", L"The pad's filter: off, low pass, band pass or high pass.", L"Where the filter works.", L"Emphasis at the cutoff.",
    L"Drive warms, Crush lowers the bit depth and sample rate, Fold wraps the wave over itself.", L"How much grit.", L"Transient shaper: more or less of the hit's start.", L"Transient shaper: more or less of its tail.",
    L"Low shelf at 110 Hz.", L"The middle band, at the frequency of the next knob.", L"Center of the middle band.", L"High shelf at 7 kHz.", L"Send to the reverb bus.", L"Send to the delay bus.", L"",
    L"Pads in the same group cut each other, as a closed hat cuts the open one.", L"The note that plays this pad.", L"", L"", L"",
    L"Which tuning knob on the Touch tab moves this pad: Kick, Snare, Hats, Toms, Perc or Key.\nThree of them also come with Key, for a pad that rings on a note. None keeps it as it is.", // 1.0.13
    L"Left: a clear note. Right: the note dissolves into noise. The strike and the loudness stay.", // 1.0.14
    L""};
static const wchar_t* const kTouchHints[kTouch] = { // 1.0.11
    L"How hard the brush presses into the head: lighter and airier to the left, more head and wires to the right.", L"How fast the brush moves across the head: a slower swell to the left, a quicker, brighter sweep to the right.",
    L"How far a tom falls in pitch after the hit: none at 0, twice as far at 100.", L"How much the toms' shells ring with the head: none at 0, twice as much at 100.",
    L"How far the percussion leans ahead of the beat and drifts (8 ms and 4 ms as written): on the grid at 0.", L"How loud the grooves' ghost strokes are: gone at 0, twice as loud at 100."};
static const wchar_t* const kTuneHints[kTunes] = { // 1.0.13: up to 12 semitones either way, to the cent
    L"Tunes the kicks, 808s and subs, up to 12 semitones either way. 0 is the kit as made.", L"Tunes the snares, claps, rims and side sticks, up to 12 semitones either way. 0 is the kit as made.",
    L"Tunes the closed, pedal and open hats, up to 12 semitones either way. The cymbals keep their tuning.", L"Tunes every tom together, so they keep their intervals, up to 12 semitones either way.",
    L"Tunes the percussion (shakers, hand drums, bells, blocks), up to 12 semitones either way. 0 is the kit as made.",
    L"The key of the song. Timpani, bells, mallets and other pads that ring on a note go to its root or its fifth.\nDrum kits stay as made. Tuning on the Pad page sets which pads follow."};
static const wchar_t* const kMasterHints[kNumMaster] = {
    L"Volume of the main output.", L"The size of the room.", L"How long the reverb rings.", L"Darker or brighter reverb.", L"Level of the reverb bus.", L"Delay time, in step with the song's tempo.", L"How many repeats.",
    L"Darker or brighter repeats.", L"Level of the delay bus.", L"Repeats jump between left and right.", L"Compressor on the main output: tighter and denser.", L"Lets more of each hit's start through the compressor.",
    L"Tape saturation: rounds the peaks and thickens the lows.", L"Slow, gentle compression that holds the kit together.", L"Keeps the main output below full scale.", L"How much the playing strength matters, for the whole kit."};

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class DrumPanelImpl : public DrumPanel, public PanelEvents {
    enum Tab { TabSound, TabPad, TabMaster, TabQuick, TabFlair, TabTouch };
    enum Target { OfSound, OfPad, OfMaster, OfEvery, OfAggro, OfTouch }; // OfEvery: a Sound field on every layer of the pad at once (the Quick tab). OfTouch: a host parameter from kTouchParam on (the Touch knobs, then the tuning knobs)
    enum Kind { Knob, Switch, Number, Bar };
    struct Ctl { Target of; int field; Box b; const wchar_t* label; Kind kind = Knob; Box cell{}; }; // b: where the mouse takes it, cell: everything it draws
    enum Btn { BKit, BPrev, BNext, BMenu, BBank, BSound = BBank + kBanks, BPadTab, BMaster, BLayer, BLayerOn = BLayer + kLayers, BMute, BSolo, BSendAll, BName, BGPlay, BGPrev, BGroove, BGNext, BGSong, BGRoll, BQuick, BUndo, BRedo, BFlairTab, BFlairOn, BFlairRoll, BFlairCell, BFlairLast = BFlairCell + 15, BFx, BFxLast = BFx + kFxStates - 1, BTouchTab, BOut, BHall, BLower, kNumBtns }; /* 1.0.5: the Flair page, four parts by four settings */
    enum Typing { NoTyping, PadName, KitName, Value, CategoryName, SoundName };

    // ---------- waiting for the player ----------
    // A menu, a message, a dialog and a file dragged out wait for the player. The host goes on meanwhile, and it can close this window: then nothing here exists any more when the
    // wait is over, and what was going on is dropped, back to the event that began it (1.0.14).
    struct Gone {}; bool* gone = nullptr; bool told = false; // where the innermost wait hears of it; whether a message was shown
    template <typename F> auto wait(F asks) {
        struct Here { DrumPanelImpl* p; bool* outer; bool closed; ~Here() { if (!closed) p->gone = outer; else if (outer) *outer = true; } } here{this, gone, false}; gone = &here.closed;
        const auto r = asks(); if (here.closed) throw Gone(); return r;
    }
    // Everything that the system tells the window comes through here. 1.0.15: any other error ends here as well, so a mistake in the window doesn't end the program it is in. The random
    // runs are compiled without this net (NB_NO_NET), to find such a mistake
    template <typename F> static void event(F f) {
        try { f(); } catch (const Gone&) {}
#ifndef NB_NO_NET
        catch (...) {}
#endif
    }
    int popup(const std::vector<MenuItem>& m, int x, int y) { return wait([&] { return win->popup(m, x, y); }); }
    void message(const wchar_t* t) { wait([&] { win->message(t); return 0; }); told = true; }
    void dragFile(const std::string& f) { handedOut() = f; wait([&] { win->dragFile(f); return 0; }); }
    static std::string& handedOut() { static std::string f; return f; } // the file that was dragged out of one of our windows last
    std::string askOpen(const std::vector<std::string>& kinds) { return wait([&] { return win->askOpen(kinds); }); }

public:
    DrumPanelImpl(void* parent, DrumHost& h) : host(h), d(h.drums()) { comeBack(); layout(); win = PanelWindow::open(parent, width(), height(), *this); }
    void* window() const override { return win->native(); }
    void destroy() override {
        if (gone) *gone = true; endTyping(false); leave();
#ifdef _WIN32
        fonts.clear(); for (auto& f : formats) f.reset();
#endif
        face.reset(); win.reset(); delete this;
    }
    int bankShown() const override { return bank; }
    void moveBank(int by) override { press(BBank + ((bank + by) % kBanks + kBanks) % kBanks); }
    void moveKit(int by) override { if (by) press(by > 0 ? BNext : BPrev); }
    void redraw() override { dirty(); }

    // Every open window of NiilBongo has the same size and look: what is picked in one of them reaches the others with their next tick (1.0.15; until then they drew a part of
    // themselves in the new one, in a window that still had the old). The host hears of a new size last of all, because it may do anything then.
    float atScale = scale(); const Skin* atLook = &skin();
    bool follow() {
        if (atLook != &skin()) { atLook = &skin(); dirty(); }
        if (atScale == scale()) return false;
        atScale = scale(); endTyping(false); win->resize(width(), height()); dirty(); host.resized(width(), height()); return true;
    }

    // ---------- events ----------
    void onTimer() override { event([&] { tick(); }); }
    void onUp(bool lost) override { event([&] { up(lost); }); }
    bool onReset(float x, float y) override { bool had = true; event([&] { had = reset(x / scale(), y / scale()); }); return had; } // had stays true when the window is closed in here: nobody may touch it then
    void onLeave() override { event([&] { if (hover >= 0) { hurtHover(); hover = -1; hurt(hintBox); show(); } }); }
    void onWheel(float x, float y, float steps, bool fine) override { event([&] { wheel(x / scale(), y / scale(), steps, fine); }); }
    std::vector<Area> onPaint(Graphics& g, bool fresh) override { std::vector<Area> a; event([&] { a = paint(g, fresh); }); return a; }
    void onPaintPart(Graphics& g, const Area& part) override { event([&] { paintPart(g, part); }); }
    void tick() {
        if (follow()) return;
        for (int w = 0; w < 2; ++w) { const uint32_t bits = d.hit[w].exchange(0); for (int b = 0; b < 32; ++b) if (bits >> b & 1) lit[w * 32 + b] = 1; }
        for (int i = 0; i < kPadsPerBank; ++i) { float& l = lit[bank * kPadsPerBank + i]; if (l > 0) { hurt(padBox(i)); l = l < .06f ? 0 : l * .78f; } }
        for (int i = 0; i < kPads; ++i) if (i / kPadsPerBank != bank && lit[i] > 0) { lit[i] = lit[i] < .06f ? 0 : lit[i] * .78f; hurt(btn[BBank + i / kPadsPerBank]); } // a hit in another bank blinks its letter
        const float m = std::max(d.outMeter[0].load(), d.outMeter[1].load()), lim = d.limiting.load(); if (std::fabs(m - seenMeter) > .003f || lim != seenLimit) { seenMeter = m; seenLimit = lim; hurt(meterBox); }
        if (d.revision != seenRevision) { seenRevision = d.revision; d.makeReady(); waveDirty = true; waveAt = 0; dirty(); } // another kit, or another FX state (1.0.8: automation picks one, too)
        if (tab == TabQuick && grab < 0 && isHit() != hitPage) { layout(); hurt(kPage); } // 1.1.0: a hit came to the pad, or went
        for (int i = 0; i < kPadsPerBank; ++i) { const Pad& p = d.kit.pad[bank * kPadsPerBank + i]; const int n = showsNote(p) ? (int)std::lround(noteOfPad(d.kit, p)) : -1; if (n != seenNote[i]) { seenNote[i] = n; hurt(padBox(i)); } } // and the notes on the stickers follow Key
        if (waveDirty && platform::ticks() - waveAt > 140) drawWave();
        watchUndo();
        noteKnobs(); // 1.0.3: a knob the host moves (automation, a controller, another window) follows on the screen
        if (const int t = (int)std::lround(d.tempo()); t != seenTempo) { seenTempo = t; hurt(btn[BKit]); if (pad().fx.delay > 0 && d.kit.master[MDlyLevel] > 0) { waveDirty = true; waveAt = platform::ticks(); } } // 1.0.13: the scoreboard shows the tempo. 1.0.15: and the pad's picture its repeats
        if (const int s = stepOf(d.grooveAt), w = d.written; s != seenStep || w != seenGroove) { seenStep = s; seenGroove = w; hurt(grooveBox); }
        if (const int go = going(); go != seenGoing) { seenGoing = go; hurt(btn[BGPlay]); }
        show();
    }
    // 1.0.15: what the window shows of things that move by themselves is noted here, before it is asked for, and never while it is drawn: of a knob maybe only an edge is drawn then, because of its neighbour. And where something else is
    // drawn than what was noted (it moved between two ticks, and may be back at the next), the note becomes kUnknown, so the next tick asks again. Until then a knob, the pattern or the Play button could keep an old look.
    static constexpr int kUnknown = -9; int seenNote[kPadsPerBank] = {};
    void noteKnobs() { for (size_t c = 0; c < std::min(seenValue.size(), ctls.size()); ++c) if (const float v = *value((int)c); v != seenValue[c]) {
        seenValue[c] = v; if ((int)c == hover) hurt(hintBox); if ((int)c != grab) { hurt(ctls[c].cell); if (ctls[c].of != OfAggro && ctls[c].of != OfMaster) waveDirty = true; } } }
    void shows(int c) { if ((size_t)c < seenValue.size() && seenValue[c] != *value(c)) seenValue[c] = (float)kUnknown * 1e6f; } // whoever draws a knob's value: the knob itself, or the line at the bottom
    void onDown(float x, float y, bool, bool ctrl, bool twice) override { event([&] { down(x / scale(), y / scale(), ctrl, twice); }); }
    void onMove(float x, float y, bool fine) override { event([&] { move(x / scale(), y / scale(), fine); }); }
    void onRight(float x, float y) override { event([&] { right(x / scale(), y / scale()); }); }
    void onDrop(const std::string& path) override { event([&] {
        std::error_code ec; if (!handedOut().empty() && fs::equivalent(fs::u8path(path), fs::u8path(handedOut()), ec)) return; // 1.0.14: a drag that was let go before it left the window. Until then a message came, that this is no kit
        endTyping(false); openFile(path, true); }); }
    void onTyped(bool accepted) override { event([&] { endTyping(accepted); }); }
    bool busy() const { return grab >= 0 || waits >= 0 || grabPad >= 0 || grabWave || grabGroove; } // the mouse holds something
    void down(float x, float y, bool ctrl, bool twice) {
        if (busy()) up(true); /* 1.0.15: the end of a drag gets lost when something else takes the mouse */ told = false; if (typing != NoTyping) { endTyping(true); if (told) return; } // a message has been shown: this click is long over
        downX = x; downY = y; moved = false;
        if (const int c = ctlAt(x, y); c >= 0) {
            if (ctls[c].kind == Switch) { setReal(c, *value(c) > .5f ? 0.f : 1.f); return; }
            if (ctrl) { waits = c; win->capture(true); return; } // 1.0.15: a click types a value, a drag turns in fine steps, as FL Studio's own knobs do. Until then the box opened at once
            if (twice) { setReal(c, defaultOf(c)); return; }
            take(c); win->capture(true); return;
        }
        if (const int p = padAt(x, y); p >= 0) {
            const Box b = padBox(p); const int index = bank * kPadsPerBank + p;
            if (!d.kit.pad[index].empty()) { lit[index] = 1; hurt(b); } /* 1.0.6: the pad lights the moment it is clicked, not a frame later */
            select(index); show(); grabPad = index; win->capture(true);
            if (!d.kit.pad[index].empty()) d.tap(index, std::clamp(1.15f - (y - b.y) / b.h, .25f, 1.f)); // higher on the pad is harder, as on FPC
            return;
        }
        if (waveBox.has(x, y) && !d.kit.pad[sel].empty()) { grabWave = true; win->capture(true); return; }
        if (grooveBox.has(x, y)) { if (d.groove.count) { grabGroove = true; win->capture(true); } else grooveMenu(); return; }
        for (int i = 0; i < kNumBtns; ++i) if (shown(i) && btn[i].has(x, y)) { press(i); return; }
    }
    void take(int c) { grab = c; grabAt = toNorm(field(c), *value(c)); lastY = downY; lastX = downX; if (const int p = param(c); p >= 0) host.beginEdit(p); } // whoever calls it holds the mouse, once: Windows tells a window that takes it a second time that it has lost it
    void move(float x, float y, bool fine) {
        if (waits >= 0) { if (std::hypot(x - downX, y - downY) < 3) return; const int c = waits; waits = -1; take(c); }
        if (grab >= 0) { const SoundField& f = field(grab); const float per = f.steps ? f.steps * std::clamp(300.f / f.steps, 3.f, 24.f) : 170; /* 1.0.15: 24 pixels a step where there are few, never under 3 (the more steps a knob had, the fewer pixels the whole of it took) */ const bool bar = ctls[grab].kind == Bar; const float by = bar ? (x - lastX) / (kBarW - 6) : (lastY - y) / per; grabAt = std::clamp(grabAt + (fine ? by / 6 : by), 0.f, 1.f); lastY = y; lastX = x; /* bit by bit: until 1.0.15 the whole way so far counted anew when Shift was pressed or let go in the middle of a drag, and the knob jumped */ set(grab, grabAt); return; }
        if (grabPad >= 0) { if (std::fabs(x - downX) + std::fabs(y - downY) > 10) { moved = true; win->cursor(PanelWindow::Move); const int over = padAt(x, y); const int to = over >= 0 ? bank * kPadsPerBank + over : -1; if (to != dropPad) { if (dropPad >= 0) hurt(padBox(dropPad % kPadsPerBank)); dropPad = to; if (to >= 0) hurt(padBox(over)); show(); } } return; }
        if (grabWave) { if (std::fabs(x - downX) + std::fabs(y - downY) > 6) { grabWave = false; win->capture(false); dragOut(); } return; }
        if (grabGroove) { if (std::fabs(x - downX) + std::fabs(y - downY) > 6) { grabGroove = false; win->capture(false); dragGroove(); } return; }
        int h = -1; if (const int c = ctlAt(x, y); c >= 0) h = c; else if (const int p = padAt(x, y); p >= 0) h = 1000 + p; else if (waveBox.has(x, y)) h = 3000; else if (grooveBox.has(x, y)) h = 3001; else for (int i = 0; i < kNumBtns; ++i) if (shown(i) && btn[i].has(x, y)) h = 2000 + i;
        if (h != hover) { hurtHover(); hover = h; hurtHover(); hurt(hintBox); win->cursor(h >= 0 && h < 1000 ? PanelWindow::Hand : h == 3000 || (h == 3001 && d.groove.count) ? PanelWindow::Move : PanelWindow::Arrow); show(); }
    }
    void up(bool lost) { // lost: something else has taken the mouse, the button may still be down
        const int c = waits; waits = -1; win->capture(false);
        if (grab >= 0) { if (const int p = param(grab); p >= 0) host.endEdit(p); hurt(ctls[grab].cell); grab = -1; show(); }
        if (grabPad >= 0) { if (moved && dropPad >= 0 && dropPad != grabPad) swapPads(grabPad, dropPad); if (dropPad >= 0) hurt(padBox(dropPad % kPadsPerBank)); grabPad = dropPad = -1; win->cursor(PanelWindow::Arrow); show(); }
        grabWave = grabGroove = false; if (c >= 0 && !lost) typeValue(c);
    }
    // Alt and a click or the middle button (1.0.15). False: nothing here has a value, and Alt means nothing
    bool reset(float x, float y) {
        if (busy()) return true; told = false; if (typing != NoTyping) { endTyping(true); if (told) return true; }
        const int c = ctlAt(x, y); if (c < 0) return false; setReal(c, defaultOf(c)); return true;
    }
    void right(float x, float y) {
        if (busy()) return; told = false; if (typing != NoTyping) { endTyping(true); if (told) return; } // 1.0.15: as a click does. Until then the box stayed open, and a name typed for one pad went to the next that was right-clicked
        if (const int c = ctlAt(x, y); c >= 0) { const int p = param(c); if (p < 0 || !wait([&] { return host.paramMenu(p, *win, (int)(x * scale()), (int)(y * scale())); })) { std::vector<MenuItem> m = {{1, L"Reset to default"}, {2, L"Type a value"}}; m[1].grayed = ctls[c].kind == Switch || field(c).steps > 0; const int r = popup(m, (int)(x * scale()), (int)(y * scale())); if (r == 1) setReal(c, defaultOf(c)); else if (r == 2) { typeValue(c); return; } } dirty(); return; }
        if (const int p = padAt(x, y); p >= 0) { select(bank * kPadsPerBank + p); padMenu((int)(x * scale()), (int)(y * scale())); return; }
        for (int c = 0; c < 16; ++c) if (tab == TabFlair && btn[BFlairCell + c].has(x, y)) { flairStep(c, -1); return; }
        for (int l = 0; l < kLayers; ++l) if (tab == TabSound && btn[BLayer + l].has(x, y)) { layer = l; layerMenu((int)(x * scale()), (int)(y * scale())); return; }
    }
    void wheel(float x, float y, float steps, bool fine) {
        const int c = ctlAt(x, y); if (c < 0 || busy()) return; const SoundField& f = field(c);
        if (f.steps) { // 1.0.15: a touchpad sends parts of a step. They add up; one by one they were rounded away, and the knob stood still
            const uint32_t now = platform::ticks(); if (c != wheelOn || now - wheelAt > 700 || steps * wheelRest < 0) wheelRest = 0; wheelOn = c; wheelAt = now;
            wheelRest += steps; steps = std::trunc(wheelRest + (wheelRest < 0 ? -.01f : .01f)); wheelRest -= steps; if (!steps) return; }
        set(c, std::clamp(toNorm(f, *value(c)) + steps * (f.steps ? 1.f / f.steps : fine ? .004f : .02f), 0.f, 1.f));
    }
    // A kit, a whole category of kits or a pad's sound, from a file dropped on the window or picked in the menu (1.0.3). What is kept goes beside your own (1.0.15)
    void openFile(const std::string& path, bool keep) {
        std::string category; std::vector<Kit> pack; Kit k; Pad snd; int newer = 0;
        if (loadPackFile(path, category, pack, &newer)) {
            int n = 0, second = 0; std::string first; for (Kit& one : pack) { const std::string was = one.name, f = settleKit(one, category, false, false) ? install(one, category) : ""; n += !f.empty(); second += !f.empty() && was != one.name; if (&one == &pack[0]) first = f; }
            useKit(pack[0]); kitIsIn(first);
            std::wstring say = std::to_wstring(n) + (n == 1 ? L" kit is" : L" kits are") + L" now under My kits > " + toWide(category) + L"."; if (second) say += L" " + std::to_wstring(second) + L" of them got a number behind the name, because you have another kit of that name.";
            if (const int left = (int)pack.size() - n) say += L" " + std::to_wstring(left) + L" could not be saved. Is the disk full?"; message(say.c_str()); tellNewer(newer);
        }
        else if (fs::u8path(path).extension() == ".niilpad") { if (loadPadFile(path, snd, &newer)) { if (keep && !under(soundsFolder(), path, category)) saveSound(snd, "", false); useSound(snd); tellNewer(newer); } else message(newer ? kNeedsNewer : L"This file is not a NiilBongo sound."); }
        else if (loadKitFile(path, k, &newer)) { std::string mine = under(folder(), path, category) ? path : ""; const bool out = keep && mine.empty(); if (out && settleKit(k, "", false, false)) mine = install(k); useKit(k); kitIsIn(mine); if (out && mine.empty()) message(L"The kit could not be saved in Documents/NiilBongo/Kits."); tellNewer(newer); }
        else message(L"This file is not a NiilBongo kit, category or sound.");
    }
    // 1.0.15: a kit or a sound that somebody made with a newer version
    static constexpr const wchar_t* kNeedsNewer = L"This sound was made with a newer NiilBongo, and this version cannot play it.";
    void tellNewer(int sounds) { if (sounds) message(L"This was made with a newer NiilBongo. The sounds that this version does not have stay silent."); }
    void useSound(const Pad& snd) { { std::lock_guard<std::mutex> g(d.edit); putSound(pad(), snd); } host.kitChanged(); changed(); }

private:
    // ---------- layout (1.0.13) ----------
    // A 4 px step and 16 px margins. The header (0-64) and its edge on top; the pads on the rink at the left; at the right the
    // selected pad's display hangs from the edge (66-148) and the page's controls stand on the ground below it; the foot (592-708)
    // carries the groove and the hint under every page.
    static constexpr float kHead = 64, kPadX = 16, kPadY = 80, kPadSize = 108, kPadGap = 8, kBankY = 552;
    static constexpr float kPageX = 492, kPageW = 532, kPageY = 160, kRow = 120, kCol = 76, kCurveW = 172, kBarW = 64; // seven columns of knobs, a row every 120 px
    static constexpr float kFootY = 592, kGrooveY = 604;
    static constexpr Box kBand{484, 66, 556, 82}, kBandRow{484, 66, 556, 34}, kPage{484, 152, 556, 436}, kTabs{488, 12, 380, 40}; // kBandRow: the band's buttons without the wave, which no tab changes
    Box padBox(int i) const { return {kPadX + (i % 4) * (kPadSize + kPadGap), kPadY + (3 - i / 4) * (kPadSize + kPadGap), kPadSize, kPadSize}; } // pad 1 bottom left, like a drum machine
    Box fxSay() const { return {kPageX, kPageY + 2 * kRow + 104, 280, 40}; } // what the chosen FX state does, under its buttons
    void layout() {
        noteKnobs(); ctls.clear();
        btn[BPrev] = {200, 10, 24, 44}; btn[BKit] = {224, 10, 224, 44}; btn[BNext] = {448, 10, 24, 44}; meterBox = {btn[BKit].x + 84, 42, 96, 5}; // the scoreboard
        { const int order[6] = {BQuick, BSound, BPadTab, BMaster, BTouchTab, BFlairTab}; for (int i = 0; i < 6; ++i) btn[order[i]] = {kPageX + i * 62.f, 18, 58, 28}; } /* 1.0.11: Touch joined the tabs */
        btn[BUndo] = {912, 16, 32, 32}; btn[BRedo] = {948, 16, 32, 32}; btn[BMenu] = {988, 16, 36, 32}; /* 1.0.3: Undo and Redo beside the menu */
        for (int b = 0; b < kBanks; ++b) btn[BBank + b] = {kPadX + b * 44, kBankY, 40, 28};
        btn[BSendAll] = {kPadX + 4 * 44 + 4, kBankY, 456 - 4 * 44 - 4, 28};
        // the band: the selected pad's name, its switches for this page, and its hit
        // 1.0.14 (Eetu: a pad's mixer channel must be easier to reach): where the pad plays has the corner on every page; the app has one output and no button for it
        btn[BOut] = {kPageX + kPageW - 96, 72, 96, 28}; const float edge = shown(BOut) ? btn[BOut].x - 4 : kPageX + kPageW;
        btn[BMute] = {edge - 124, 72, 60, 28}; btn[BSolo] = {edge - 60, 72, 60, 28};
        btn[BLayerOn] = {edge - 76, 72, 76, 28}; for (int l = 0; l < kLayers; ++l) btn[BLayer + l] = {edge - 80 - (kLayers - l) * 32.f, 72, 28, 28};
        btn[BHall] = {kPageX + 4 * kCol + 12, kPageY + 74, 132, 28}; btn[BLower] = {kPageX + 6 * kCol + 6, kPageY + 2 * kRow + 38, 64, 28}; // 1.1.0: on Master and on Touch
        btn[BName] = {kPageX, 72, (tab == TabSound ? btn[BLayer].x : btn[BMute].x) - 4 - kPageX, 28}; waveBox = {kPageX, 104, kPageW, 40};
        // the page
        for (int i = 0; i < kFxStates; ++i) btn[BFx + i] = {kPageX + (i % 2) * 80.f, kPageY + 2 * kRow + 24 + (i / 2) * 36.f, 76, 32}; /* 1.0.8: the FX states, left of AGGRO */
        btn[BFlairOn] = {kPageX, kPageY, 96, 28}; btn[BFlairRoll] = {kPageX + 104, kPageY, 104, 28};
        for (int r = 0; r < 4; ++r) for (int c = 0; c < 4; ++c) btn[BFlairCell + r * 4 + c] = {kPageX + 112 + c * 106.f, kPageY + 72 + r * 44.f, 102, 36};
        // the foot
        btn[BGPlay] = {kPadX, kGrooveY, 40, 32}; btn[BGPrev] = {kPadX + 44, kGrooveY, 24, 32}; btn[BGroove] = {kPadX + 72, kGrooveY, 276, 32}; btn[BGNext] = {kPadX + 352, kGrooveY, 24, 32}; btn[BGSong] = {kPadX + 380, kGrooveY, 76, 32};
        grooveBox = {kPageX, kGrooveY, host.insideFL() ? kPageW - 120 : kPageW, 32}; btn[BGRoll] = {kPageX + kPageW - 112, kGrooveY, 112, 32}; // FL: the groove straight into the piano roll
        hintBox = {kPadX, 648, 1008, 48};
        auto grid = [&](Target of, std::initializer_list<std::pair<int, const wchar_t*>> items) { // seven to a row; -1 leaves a gap
            int i = 0;
            for (auto& it : items) {
                if (it.first >= 0) { Ctl c{of, it.first, {kPageX + (i % 7) * kCol, kPageY + 24 + (i / 7) * kRow, kCol, 88}, it.second}; c.cell = c.b; ctls.push_back(c); if (field((int)ctls.size() - 1).steps == 1 && !(of == OfSound && it.first == 8)) ctls.back().kind = Switch; }
                ++i;
            }
        };
        if (tab == TabQuick) { // 1.0.1 (Eetu: simpler, each sound easy to tweak with knobs that say what they do): the pad's character on a few knobs
            hitPage = isHit(); if (hitPage) { // 1.1.0: a cinematic hit's own fourteen
                grid(OfPad, {{2, L"Pitch"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {15, L"Space"}});
                grid(OfEvery, {{-1, nullptr}, {10, L"Size"}, {5, L"Weight"}, {4, L"Impact"}, {6, L"Tail"}, {7, L"Drive"}, {-1, nullptr}, {kPlayersField, L"Players"}, {14, L"Tightness"}, {11, L"Spread"}, {15, L"Swell"}, {-1, nullptr}, {18, L"Vary"}});
                grid(OfPad, {{-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {16, L"Echo"}, {-1, nullptr}, {0, L"Volume"}});
            } else grid(OfPad, {{2, L"Pitch"}, {3, L"Length"}, {9, L"Punch"}, {10, L"Tail"}, {15, L"Room"}, {16, L"Echo"}, {0, L"Volume"}});
            Ctl ag{OfAggro, 0, {kPageX + kPageW - 224, kPageY + 2 * kRow - 4, 224, 184}, L"AGGRO"}; ag.cell = ag.b; ctls.push_back(ag); // the whole kit, from mellow to max
            if (!hitPage) grid(OfEvery, {{-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {5, L"Body"}, {3, L"Bright"}, {4, L"Snap"}, {-1, nullptr}, {7, L"Dirt"}, {15, L"Swell"}, {18, L"Vary"}}); // the second row
            if (!hitPage) grid(OfPad, {{-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {kCharacterField, L"Note/Noise"}}); // 1.0.14, in the gap: from a clear note to noise
        }
        else if (tab == TabSound) grid(OfSound, {{0, L"Model"}, {1, L"Tune"}, {8, L"Pitch"}, {9, L"Pitch time"}, {2, L"Decay"}, {10, nullptr}, {11, nullptr},
                                            {5, L"Body"}, {4, L"Snap"}, {3, L"Tone"}, {7, L"Drive"}, {15, L"Attack"}, {19, L"Level"}, {18, L"Vary"},
                                            {6, L"Noise"}, {12, L"Noise decay"}, {13, L"Noise type"}, {14, L"Noise reso"}, {16, L"Vel level"}, {17, L"Vel tone"}, {20, L"Vel range"}});
        else if (tab == TabPad) grid(OfPad, {{0, L"Level"}, {1, L"Pan"}, {2, L"Tune"}, {3, L"Decay"}, {15, L"Reverb"}, {16, L"Delay"}, {17, L"Output"},
                                             {4, L"Filter"}, {5, L"Cutoff"}, {6, L"Reso"}, {7, L"Grit"}, {8, L"Amount"}, {9, L"Punch"}, {10, L"Sustain"},
                                             {11, L"Low"}, {12, L"Mid"}, {13, L"Mid freq"}, {14, L"High"}, {18, L"Choke"}, {19, L"Note"}, {kGroupField, L"Tuning"}});
        else if (tab == TabTouch) grid(OfTouch, {{TPressure, L"Pressure"}, {TSweep, L"Sweep speed"}, {TGlide, L"Tom glide"}, {TShell, L"Tom shell"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr},
                                                   {THumanize, L"Humanize"}, {TGhosts, L"Ghost notes"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, // 1.0.11 (Eetu's brief): how the kit is played
                                                   {kTouch + TuneKick, L"Kick"}, {kTouch + TuneSnare, L"Snare"}, {kTouch + TuneHats, L"Hats"}, {kTouch + TuneToms, L"Toms"}, {kTouch + TunePerc, L"Perc"}, {kTouch + TuneKey, L"Key"}}); // 1.0.13: and its tuning. 1.1.0: and its key
        else if (tab == TabMaster) grid(OfMaster, {{MRevSize, L"Size"}, {MRevDecay, L"Decay"}, {MRevTone, L"Tone"}, {MRevLevel, L"Level"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr},
                                                     {MDlyTime, L"Time"}, {MDlyFeed, L"Feedback"}, {MDlyTone, L"Tone"}, {MDlyLevel, L"Level"}, {MDlyPing, L"Ping-pong"}, {-1, nullptr}, {-1, nullptr},
                                                     {MComp, L"Compressor"}, {MCompPunch, L"Punch"}, {MGlue, L"Glue"}, {MTape, L"Tape"}, {MLimit, L"Limiter"}, {MVelocity, L"Velocity"}, {MVolume, L"Volume"}});
        // Vel range is two numbers sharing a cell: where the layer's velocity range starts and ends
        for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].of == OfSound && ctls[i].field == 20) { Ctl& lo = ctls[i]; lo.kind = Number; lo.b = {lo.cell.x + 6, lo.cell.y + 2, kCol - 12, 22}; Ctl hi = lo; hi.field = 21; hi.label = nullptr; hi.b.y += 26; ctls.push_back(hi); break; }
        // 1.1.0 (Eetu): how Attack and Decay bend, two short bars on the line over the row that has Attack
        if (tab == TabSound) for (int i = 0; i < 2; ++i) { Ctl c{OfSound, kAttackCurve + i, {kPageX + kPageW - (2 - i) * kCurveW + 16, kPageY + kRow, kCurveW - 16, 20}, i ? L"Decay curve" : L"Attack curve"}; c.cell = c.b; c.kind = Bar; ctls.push_back(c); }
        seenValue.clear(); for (size_t c = 0; c < ctls.size(); ++c) seenValue.push_back(*value((int)c)); // whoever comes here draws the page
    }
    bool hitPage = false; // the Quick page shows a cinematic hit's knobs
    bool isHit() { const Sound& s = pad().layer[firstLayer()]; return s.on > .5f && (int)std::lround(s.model) == Hit; }
    bool shown(int b) const { if (b == BHall) return tab == TabMaster; if (b == BLower) return tab == TabTouch; if (b >= BFlairOn && b <= BFlairLast) return tab == TabFlair; if (b >= BFx && b <= BFxLast) return tab == TabQuick; if (b >= BLayer && b <= BLayerOn) return tab == TabSound; if (b == BMute || b == BSolo) return tab == TabPad || tab == TabQuick; if (b == BGSong) return !host.standalone(); if (b == BGRoll) return host.insideFL(); if (b == BOut) return host.outputs() > 1; return true; } // the app has no song to follow
    int ctlAt(float x, float y) const { for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].b.has(x, y)) return (int)i; return -1; }
    int padAt(float x, float y) const { for (int i = 0; i < kPadsPerBank; ++i) if (padBox(i).has(x, y)) return i; return -1; }

    // ---------- values ----------
    Pad& pad() { return d.kit.pad[sel]; }
    Sound& sound() { return pad().layer[layer]; }
    bool plays(int model) { return (int)std::lround(sound().model) == model; }
    int at(const Ctl& k) { return k.of == OfSound && k.field == 9 && plays(Hit) ? kPlayersField : k.field; } // 1.1.0: a hit has no pitch time, its players stand there
    const OwnKnob* ownKnob(int c) { // the name and the hint a knob has for a cymbal or a hit, if they are its own
        const Ctl& k = ctls[c]; if (k.of != OfSound && k.of != OfEvery) return nullptr; const int m = (int)std::lround((k.of == OfSound ? sound() : pad().layer[firstLayer()]).model);
        if (m == Bronze) for (const auto& b : kBronzeKnobs) if (b.field == k.field) return &b;
        if (k.field == 2 && beatsOf(k.of == OfSound ? sound() : pad().layer[firstLayer()]) > 0) return &kBeatsKnob;
        if (m == Hit) for (const auto& b : kHitOwnKnobs) if (b.field == at(k)) return &b;
        if (m < Bronze && k.of == OfSound && (int)std::lround(sound().noiseMode) == NoiseStir) for (const auto& b : kStirKnobs) if (b.field == k.field) return &b;
        return nullptr; }
    const SoundField& field(int c) { const Ctl& k = ctls[c]; if (k.of == OfSound && k.field == 0 && sound().model < kModelsOffered) return kModelField; if (k.of == OfSound && k.field == 13 && sound().noiseMode < kNoisesOffered) return kNoiseField;
                                     if (k.of == OfSound && k.field == 8 && plays(Bronze)) return kBronzeField; if (k.of == OfSound && k.field == 8 && plays(Hit)) return kHitField; if (k.of == OfAggro) return kAggroField; if (k.of == OfTouch) return paramField(kTouchParam + k.field); return k.of == OfSound || k.of == OfEvery ? kSoundFields[at(k)] : k.of == OfPad ? kPadFields[k.field] : kMasterFields[k.field]; }
    int firstLayer() { for (int l = 0; l < kLayers; ++l) if (pad().layer[l].on > .5f) return l; return 0; } // the layer the Quick tab's knobs show
    float* value(int c) { const Ctl& k = ctls[c]; if (k.of == OfAggro) return &d.kit.aggro; if (k.of == OfTouch) return paramPtr(d.kit, kTouchParam + k.field); return k.of == OfEvery ? &pad().layer[firstLayer()].f()[k.field] : k.of == OfSound ? &sound().f()[at(k)] : k.of == OfPad ? &pad().fx.f()[k.field] : &d.kit.master[k.field]; }
    int param(int c) const { // the host parameter behind a control, or -1
        const Ctl& k = ctls[c]; if (k.of == OfAggro) return kAggroParam; if (k.of == OfTouch) return kTouchParam + k.field; if (k.of == OfMaster) return k.field; if (k.of == OfSound || k.of == OfEvery) return -1;
        for (int i = 0; i < kPadParams; ++i) if (kPadParamField[i] == k.field) return kNumMaster + sel * kPadParams + i;
        return -1;
    }
    float defaultOf(int c) { const Ctl& k = ctls[c]; if (k.of == OfEvery && isHit()) return hitSound((int)std::lround(pad().layer[firstLayer()].pitch)).f()[k.field]; if (k.of == OfSound && plays(Hit)) return k.field == 0 || k.field == 8 ? *value(c) : hitSound((int)std::lround(sound().pitch)).f()[at(k)]; if (k.of == OfTouch) return paramDefault(kTouchParam + k.field); if (k.of == OfAggro) return .5f; if (k.of == OfSound || k.of == OfEvery) return Sound().f()[k.field]; if (k.of == OfPad) return k.field == 19 ? (float)(kFirstNote + sel) : PadFx().f()[k.field]; return kMasterDefaults[k.field]; }
    void set(int c, float norm) { setReal(c, fromNorm(field(c), norm)); }
    void setReal(int c, float real) {
        const SoundField& f = field(c); if (std::isnan(real)) return; real = std::clamp(real, f.lo, f.hi); handAt = platform::ticks(); if (const int p = param(c); p >= 0) turnedAt[p] = handAt;
        if (ctls[c].of == OfSound) { if (ctls[c].field == 20) real = std::min(real, sound().velHi); if (ctls[c].field == 21) real = std::max(real, sound().velLo); }
        if (ctls[c].of == OfPad) { const int f = ctls[c].field; if (f == 2 && real != 0) wholePad(); if ((f == 15 || f == 16) && real > 0) openBus(f); }
        if (ctls[c].of == OfEvery) { // every layer moves by as much as the first, so the layers keep their balance
            { std::lock_guard<std::mutex> g(d.edit); const int which = ctls[c].field; const float by = real - *value(c);
              for (auto& l : pad().layer) if (l.on > .5f) { const float to = std::clamp(l.f()[which] + by, f.lo, f.hi); if (which == kAttackField) turnAttack(l, to); else l.f()[which] = to; } }
            host.stateChanged(); // 1.0.15: after the lock is given back. A host may save the project at once, and that needs the lock too
        }
        else if (const int p = param(c); p >= 0) { const bool whole = grab != c; if (whole) host.beginEdit(p); host.edit(p, toNorm(f, real)); if (whole) host.endEdit(p); } /* 1.0.14: a typed value, a double click and Reset are whole edits too, with a beginning and an end; while a knob is dragged, the drag is the edit */ else { const Sound was = sound(); if (ctls[c].of == OfSound && ctls[c].field == kAttackField) { std::lock_guard<std::mutex> g(d.edit); turnAttack(sound(), real); } else *value(c) = real; if (ctls[c].of == OfSound && plays(Hit)) becomeHit(was); else if (ctls[c].of == OfSound && ctls[c].field == 0 && (int)std::lround(was.model) == Hit) { std::lock_guard<std::mutex> g(d.edit); Sound& s = sound(); const float to = s.model; const bool same = beforeHit.pad == sel && beforeHit.layer == layer; const Sound now = s; s = same ? beforeHit.was : Sound(); s.model = to; s.level = now.level; s.velLo = now.velLo; s.velHi = now.velHi; s.on = now.on; beforeHit.pad = -1; if (to < Bronze) s.pitch = std::min(s.pitch, kSoundFields[8].hi); } else if (ctls[c].of == OfSound && !plays(Bronze)) sound().pitch = std::min(sound().pitch, kSoundFields[8].hi); /* 1.0.15: a cymbal's number goes on past the 48 semitones of the others, and only a project opened again had the Pitch in its range */ host.stateChanged(); }
        if (ctls[c].of == OfSound && (ctls[c].field == 0 || ctls[c].field == 8)) hurt(kPage); // another model: some knobs change their names
        if (ctls[c].of == OfPad && (ctls[c].field == 17 || ctls[c].field == 19)) { hurt(btn[BOut]); hurt(padBox(sel % kPadsPerBank)); } // the output or the note: the button and the pad's line say it too
        if (ctls[c].of != OfMaster && ctls[c].of != OfTouch && ctls[c].of != OfAggro) keepUp();
        noteKnobs(); waveDirty = true; waveAt = platform::ticks(); hurt(ctls[c].cell); hurt(hintBox); show();
    }
    // 1.0.15: two knobs that do more than they did. A kit from before keeps its old ways, so that it sounds as it did, until a hand takes the knob itself
    void wholePad() { // its Tune moved the notes alone, and a pad of noise not at all. From 0 on, where both ways sound the same, it moves the whole pad
        PadFx& x = pad().fx; if (x.rules > .5f || x.tune != 0 || d.songMoves(kNumMaster + sel * kPadParams + PTune)) return; std::lock_guard<std::mutex> g(d.edit); x.rules = 1; }
    void openBus(int f) { // an FX state without a reverb or an echo had its level at 0, and a pad's Room and Echo did nothing there. The level comes in as Mix has it, where no other pad would be heard by that
        const int p = f == 15 ? MRevLevel : MDlyLevel; if (d.kit.master[p] > 0 || d.songMoves(p)) return; for (int i = 0; i < kPads; ++i) if (i != sel && !d.kit.pad[i].empty() && d.kit.pad[i].fx.f()[f] > 0) return;
        const float mix = d.kit.fxs[2].master[p - kFxFirst]; turnedAt[p] = handAt; host.beginEdit(p); host.edit(p, toNorm(kMasterFields[p], mix > 0 ? mix : kMasterDefaults[p])); host.endEdit(p); }
    struct { Sound was; int pad = -1, layer = -1; } beforeHit; // 1.1.0: the layer that a hit took the place of, given back when the Model knob leaves Hit again
    void becomeHit(const Sound& was) { // 1.1.0: a layer that becomes a cinematic hit starts as that was made; another hit keeps the knobs where they are, with its own pitch and length
        Sound& s = sound(); const int now = (int)std::lround(s.pitch), before = (int)std::lround(was.pitch); if ((int)std::lround(was.model) == Hit && now == before) return;
        { std::lock_guard<std::mutex> g(d.edit); const HitKind &a = kHits[std::clamp(before, 0, kHitCount - 1)], &b = kHits[std::clamp(now, 0, kHitCount - 1)];
          if ((int)std::lround(was.model) == Hit) { const SoundField &hz = kSoundFields[1], &sec = kSoundFields[2]; s.tune = std::clamp(s.tune * b.body.hz / a.body.hz, hz.lo, hz.hi); s.decay = std::clamp(s.decay * b.length() / a.length(), sec.lo, sec.hi); } else { beforeHit.was = was; beforeHit.pad = sel; beforeHit.layer = layer; s = hitSound(0); s.level = was.level; s.velLo = was.velLo; s.velHi = was.velHi; s.on = was.on; } }
        d.makeReady();
    }
    std::wstring noteName(int n) const { static const wchar_t* k[] = {L"C", L"C#", L"D", L"D#", L"E", L"F", L"F#", L"G", L"G#", L"A", L"A#", L"B"}; return std::wstring(k[n % 12]) + std::to_wstring(n / 12 - (host.insideFL() ? 0 : 2)); }
    std::wstring padNote() { // 1.0.14: the note the pad sounds at, to tune it to a song; empty for a sound without one
        if (ring < 0) return L""; const float at = layerNote(d.kit, pad(), pad().layer[ring]); const int n = (int)std::lround(at), cents = (int)std::lround((at - n) * 100); if (at < 0 || n > 127) return L"";
        return noteName(n) + (cents == 0 ? L"" : (cents > 0 ? L" +" : L" ") + std::to_wstring(cents) + L" cents");
    }
    std::wstring outName(int n) const { return n == 0 ? L"Main" : (host.insideFL() ? L"Track +" : L"Out ") + std::to_wstring(n); } // where a pad plays
    std::wstring valueText(int c) {
        const Ctl& k = ctls[c]; const float v = *value(c); const int n = (int)std::lround(v); char t[48];
        if (k.of == OfSound) { if (k.field == 0) return toWide(kModelNames[std::clamp(n, 0, kNumModels - 1)]); if (k.field == 13) return toWide(kNoiseModeNames[std::clamp(n, 0, kNumNoiseModes - 1)]); if (k.field == 8 && plays(Bronze)) return toWide(kBronzes[std::clamp(n, 0, kNumBronzes - 1)].name); if (k.field == 8 && plays(Hit)) return kHitShort[std::clamp(n, 0, kHitCount - 1)]; if (at(k) == kPlayersField) return n ? std::to_wstring(n) : L"As made"; if (k.field == 20 || k.field == 21) return std::to_wstring((int)std::lround(v * 127)); }
        if (k.field == 2 && (k.of == OfSound || k.of == OfEvery)) if (const float beats = beatsLong(k.of == OfSound ? sound() : pad().layer[firstLayer()]); beats > 0) { if (beats >= 4 && beats == 4 * std::floor(beats / 4)) std::snprintf(t, sizeof t, beats > 4 ? "%g bars" : "%g bar", beats / 4); else std::snprintf(t, sizeof t, beats > 1 ? "%g beats" : "%g beat", beats); return toWide(t); }
        if (k.of == OfEvery && k.field == kPlayersField) return n ? std::to_wstring(n) : L"As made";
        if (k.of == OfPad) {
            if (k.field == 4) return toWide(kFilterNames[std::clamp(n, 0, kNumFilters - 1)]); if (k.field == 7) return toWide(kGritNames[std::clamp(n, 0, kNumGrits - 1)]);
            if (k.field == 17) return outName(n);
            if (k.field == 18) return n == 0 ? L"Off" : L"Group " + std::to_wstring(n); if (k.field == 19) return noteName(n); if (k.field == kGroupField) return toWide(kGroupNames[std::clamp(n, 0, kGroups - 1)]);
            if (k.field == 1) { formatParam(kNumMaster + PPan, v, t, sizeof t); return toWide(t); }
            if (k.field == kCharacterField) { const int much = (int)std::lround(std::fabs(v) * 100); return much == 0 ? L"0" : (v < 0 ? L"Note " : L"Noise ") + std::to_wstring(much) + L" %"; }
        }
        if (k.of == OfMaster || k.of == OfAggro || k.of == OfTouch) { formatParam(k.of == OfAggro ? kAggroParam : k.of == OfTouch ? kTouchParam + k.field : k.field, v, t, sizeof t); return toWide(t); }
        formatField(field(c), v, t, sizeof t); return toWide(t);
    }
    std::wstring labelOf(int c) { const Ctl& k = ctls[c]; if (const auto* b = ownKnob(c); b && b->name && (k.of == OfSound || k.field == 5)) return b->name; if (k.label) return k.label; const int m = std::clamp((int)std::lround(sound().model), 0, kNumModels - 1); return k.field == 10 ? toWide(kCharNames[m]) : k.field == 11 ? toWide(kSpreadNames[m]) : L""; }

    // ---------- actions ----------
    void select(int index) {
        if (index == sel) return; hurt(padBox(sel % kPadsPerBank)); sel = index; layer = 0; if (tab == TabQuick && isHit() != hitPage) layout(); hurt(padBox(sel % kPadsPerBank)); hurt(kPage); hurt(kBand); hurt(hintBox); noteKnobs(); waveDirty = true; waveAt = 0; show();
    }
    int roomBefore = 1; // the reverb that the hall took the place of
    void playLower(int index) { { std::lock_guard<std::mutex> g(d.edit); d.kit.lower = index; } changed(); } // 1.1.0: which pad the keys under the pads play as a melody
    void press(int b) {
        if (b >= BBank && b < BBank + kBanks) { bank = b - BBank; sel = bank * kPadsPerBank + sel % kPadsPerBank; layer = 0; if (tab == TabQuick && isHit() != hitPage) layout(); waveDirty = true; waveAt = 0; dirty(); }
        else if (b == BHall) { { std::lock_guard<std::mutex> g(d.edit); if (d.kit.room == 2) d.kit.room = roomBefore; else { roomBefore = d.kit.room; d.kit.room = 2; } } d.makeReady(); changed(); }
        else if (b == BLower) playLower(d.kit.lower == sel ? -1 : sel);
        else if (b == BFlairTab || b == BTouchTab) { tab = b == BFlairTab ? TabFlair : TabTouch; layout(); hurt(kPage); hurt(kTabs); hurt(kBandRow); hurt(hintBox); show(); }
        else if (b == BFlairOn) flairEdit([this](Flair& f) { f.on = f.on ? 0 : d.dealt; });
        else if (b == BFlairRoll) flairEdit([this](Flair& f) { f.seed = f.seed * 1664525u + 1013904223u; f.on = d.dealt = kFlairNow; });
        else if (b >= BFlairCell && b <= BFlairLast) flairStep(b - BFlairCell, 1);
        else if (b >= BFx && b <= BFxLast) { const int i = b - BFx; if (i != d.kit.fxIndex()) { turnedAt[kFxParam] = handAt = platform::ticks(); host.beginEdit(kFxParam); host.edit(kFxParam, toNorm(kFxField, (float)i)); host.endEdit(kFxParam); host.stateChanged(); } dirty(); } /* 1.0.8: the master's and pads' knobs move with it */
        else if (b == BSound || b == BPadTab || b == BMaster || b == BQuick) { tab = b == BSound ? TabSound : b == BPadTab ? TabPad : b == BMaster ? TabMaster : TabQuick; layout(); hurt(kPage); hurt(kTabs); hurt(kBandRow); hurt(hintBox); show(); } /* 1.0.6: a tab only redraws its page */
        else if (b >= BLayer && b < BLayer + kLayers) { layer = b - BLayer; dirty(); }
        else if (b == BLayerOn) { Sound& s = sound(); const bool on = s.on < .5f; if (on && pad().empty()) { s = Sound(); std::snprintf(pad().name, sizeof pad().name, "Pad %d", sel % kPadsPerBank + 1); } s.on = on ? 1.f : 0.f; changed(); }
        else if (b == BMute) { pad().fx.mute = pad().fx.mute > .5f ? 0.f : 1.f; changed(); }
        else if (b == BSolo) { pad().fx.solo = pad().fx.solo > .5f ? 0.f : 1.f; changed(); }
        else if (b == BName) startTyping(PadName, toWide(pad().name), btn[BName]);
        else if (b == BPrev || b == BNext) useKit(factoryKit(stepKit(factoryIndex(), b == BNext ? 1 : -1))); // in the kit menu's order
        else if (b == BKit) kitMenu();
        else if (b == BMenu) mainMenu();
        else if (b == BUndo) step(undo, redo);
        else if (b == BRedo) step(redo, undo);
        else if (b == BSendAll) sendMenu();
        else if (b == BOut) { const Box& q = btn[BOut]; if (const int r = popup(outMenu(1), (int)(q.x * scale()), (int)((q.y + q.h) * scale()))) sendPad(r - 1); }
        else if (b == BGPlay) { // starts the groove on its own; stops it however it was started. 1.0.15: with one click also when both Play and the song lead it. It went on with the song until a second one
            if (!d.groove.count) useGroove(ownGroove());
            if (!going()) d.grooveOn = true; else { const bool led = d.ledBySong() || !d.grooveOn.load(); d.grooveOn = false; if (led) { d.follow = false; host.stateChanged(); hurt(btn[BGSong]); } }
            hurt(btn[BGPlay]); show(); }
        else if (b == BGPrev || b == BGNext) { const int at = grooveIndex(d.groove.number); useGroove(at < 0 ? ownGroove() : kFactoryGrooves[stepGroove(at, b == BGNext ? 1 : -1)].number); }
        else if (b == BGroove) grooveMenu();
        else if (b == BGRoll) { if (!d.groove.count) { grooveMenu(); return; } if (host.toPianoRoll()) { d.follow = false; d.grooveOn = false; host.stateChanged(); hurt(btn[BGSong]); hurt(btn[BGPlay]); show(); } }
        else if (b == BGSong) { d.follow = !d.follow.load(); host.stateChanged(); hurt(btn[BGSong]); show(); }
    }
    void keepUp() { std::lock_guard<std::mutex> g(d.edit); if (d.stale()) d.regroove(); } // 1.0.15: a pad came, went or changed its part: the groove that plays is what the project keeps
    void changed() { keepUp(); d.makeReady(); /* 1.1.0: a pad that was pasted or dropped may hold a cinematic hit */ handAt = platform::ticks(); host.stateChanged(); waveDirty = true; waveAt = 0; dirty(); }
    // ---------- undo (1.0.3) ----------
    // Every change to the kit, whatever made it, becomes one step once the kit has stood still for a moment: a knob's
    // whole drag is one step, so is a kit picked from the menu or a pad pasted. Fifty steps.
    static std::vector<uint8_t> image(const Kit& k) { std::vector<uint8_t> v = saveKit(k); const auto* a = (const uint8_t*)&k.aggro; v.insert(v.end(), a, a + sizeof k.aggro); putRest(v, k); putKey(v, k); return v; } // all that a project keeps of a kit. 1.0.15: with the tuning knobs, which were no step of their own
    void watchUndo() {
        if (++undoTick % 6 || grab >= 0 || typing != NoTyping) return;
        look(); const std::vector<uint8_t> now = image(seen);
        if (heldImage.empty()) { heldImage = now; held = seen; return; }
        if (now == heldImage) { pendingImage.clear(); return; }
        if (now != pendingImage) { pendingImage = now; return; } // still moving: wait until two looks agree
        newStep(); heldImage = now; held = seen; pendingImage.clear(); hurt(btn[BUndo]); hurt(btn[BRedo]);
    }
    void step(std::vector<Kit>& from, std::vector<Kit>& to) {
        watchFlush(); if (from.empty()) return; // in this order: a change made a moment ago leaves nothing to redo (asked the other way round, Redo took a kit from an empty list and could crash the host)
        look(); { const std::vector<uint8_t> now = image(seen); while (!from.empty() && image(from.back()) == now) from.pop_back(); } if (from.empty()) { dirty(); return; } /* 1.0.15: a knob turned here that the song has moved since: nothing is left of that step */
        to.push_back(seen); held = from.back(); from.pop_back(); { std::lock_guard<std::mutex> g(d.edit); if (std::strcmp(d.kit.name, held.name)) d.bringIn(held); else d.kit = held; ++d.revision; } heldImage = image(held); pendingImage.clear();
        host.kitChanged(); changed();
    }
    // Where a kit was saved or opened from under My kits, and its name there. 1.0.15: and which kit that was (Kit::came), for a project that the host opens may bring another one with the same name, and so may Undo;
    // and what the file held, for another NiilBongo may have saved its own there since. Only while all of it holds, the kit that plays may take the place of the file without a question.
    struct Home { std::string category, file; uint32_t came = 0; size_t held = 0; } home;
    // 1.0.15: a host closes the window whenever another plugin is looked at. What it knows stays with the drums, and the next one goes on from there: the pad and the page, the
    // steps of Undo and Redo, and the file that the kit came from. Until then all of it was gone. What the host changed meanwhile is a step like any other (watchUndo).
    struct Left { int tab, bank, sel, layer; std::vector<Kit> undo, redo; Kit held; std::vector<uint8_t> heldImage; std::vector<uint32_t> turnedAt; uint32_t handAt; Home home; };
    void leave() {
        if (grab >= 0) { if (const int p = param(grab); p >= 0) host.endEdit(p); grab = -1; } // closed in the middle of a turn: the host hears that the knob was let go
        watchFlush(); d.left = std::make_shared<Left>(Left{tab, bank, sel, layer, std::move(undo), std::move(redo), held, std::move(heldImage), {std::begin(turnedAt), std::end(turnedAt)}, handAt, home});
    }
    void comeBack() {
        const auto l = std::static_pointer_cast<Left>(d.left); d.left.reset(); if (!l) return;
        tab = l->tab; bank = l->bank; sel = l->sel; layer = l->layer; undo = std::move(l->undo); redo = std::move(l->redo); held = l->held; heldImage = std::move(l->heldImage); std::copy(l->turnedAt.begin(), l->turnedAt.end(), turnedAt); handAt = l->handAt; home = l->home;
        if (std::strcmp(d.kit.name, held.name)) layer = 0; // another kit came in
    }
    void newStep() { undo.push_back(held); if (undo.size() > 50) undo.erase(undo.begin()); redo.clear(); }
    void watchFlush() { look(); const std::vector<uint8_t> now = image(seen); if (!heldImage.empty() && now != heldImage) { newStep(); heldImage = now; held = seen; } } // a change not yet taken as a step
    static float* kept(Kit& k, int p, int state) { // where a kit keeps knob p for an FX state; null for a knob that is the same in all of them
        const int pad = p - kNumMaster; if (p >= kFxFirst && p < kFxFirst + kFxFields) return &k.fxs[state].master[p - kFxFirst]; return pad >= 0 && pad < kPads * kPadParams && pad % kPadParams == PReverb ? &k.fxs[state].send[pad / kPadParams][0] : nullptr; }
    // The kit as it is now. 1.0.15: what the host moved while the song played (automation) is no step. It goes into every step there is, so Undo and Redo
    // bring back what was done here and leave those knobs where the song has them. Until then a song with automation filled the fifty steps by itself.
    void look() {
        uint32_t bits[Drums::kKnobWords], any = 0; for (int w = 0; w < Drums::kKnobWords; ++w) any |= bits[w] = d.automated[w].exchange(0); // first the names, then the values: one that moves in between is told of at the next look
        { std::lock_guard<std::mutex> g(d.edit); seen = d.kit; } // 1.0.14: a copy and nothing more while the sound waits (its picture was made meanwhile, five times a second)
        if (!any || heldImage.empty()) return;
        const uint32_t t = platform::ticks(); auto song = [&](int p) { return (bits[p / 32] >> p % 32 & 1) && t - turnedAt[p] > 3000; }; // a knob turned here comes back from a VST3 host a moment later: still the hand's
        // The FX state moved, too: then an effect may have been moved in any of the states that the song has been through since the last look, and it is taken over for just that state. The others stay each kit's own
        const bool states = song(kFxParam) && !std::strcmp(seen.name, held.name); if (states) for (Kit* k : {&seen, &held}) k->captureFx(k->fxs[k->fxIndex()]); // another kit that came in a moment ago tells nothing about what moved
        auto take = [&](Kit& k) {
            if (states) k.captureFx(k.fxs[k.fxIndex()]); else if (song(kFxParam)) k.applyFx(seen.fxIndex());
            for (int p = 0; p < kNumParams; ++p) { if (p == kFxParam || !song(p)) continue; if (!states || !kept(k, p, 0)) { *paramPtr(k, p) = *paramPtr(seen, p); continue; }
                for (int s = 0; s < kFxStates; ++s) if (*kept(seen, p, s) != *kept(held, p, s)) *kept(k, p, s) = *kept(seen, p, s); }
            if (states) k.applyFx(seen.fxIndex(), false); };
        for (Kit& k : undo) take(k); for (Kit& k : redo) take(k); take(held); // last, since the others are held against it
        heldImage = image(held);
    }
    void setNotes(int first) { { std::lock_guard<std::mutex> g(d.edit); for (int i = 0; i < kPads; ++i) d.kit.pad[i].fx.note = (float)std::min(127, first + i); } host.kitChanged(); changed(); }
    void exportWavs() { // every pad of the kit as a 24-bit WAV, numbered in pad order, in Documents/NiilBongo/Exports/<kit>. 1.0.14: a kit that has changed since goes into <kit> (2), so that a song keeps the sounds it has
        Kit k; { std::lock_guard<std::mutex> g(d.edit); k = d.kit; } std::vector<SoundFile> all;
        for (int i = 0; i < kPads; ++i) { if (k.pad[i].layers() == 0) continue; char name[96]; std::snprintf(name, sizeof name, "%c%02d %s.wav", 'A' + i / kPadsPerBank, i % kPadsPerBank + 1, safeName(k.pad[i].name).c_str()); all.push_back({name, wavOf(renderPad(k, i, 1, 48000, std::clamp(beatsLong(k.pad[i].layer[0]) * 60.f / (float)d.tempo() + 2, 12.f, 40.f), d.tempo()), 48000)}); }
        int missed = 0; const std::string dir = keepSounds(fs::u8path(platform::documents()) / "NiilBongo" / "Exports", safeName(k.name), all, &missed);
        if (missed) message((std::to_wstring(missed) + L" of " + std::to_wstring(all.size()) + L" sounds could not be written to Documents/NiilBongo/Exports. Is the disk full?").c_str());
        if (!dir.empty()) platform::reveal(dir);
    }
    int factoryIndex() const { for (int i = 0; i < kNumFactoryKits; ++i) if (!std::strcmp(kFactoryKits[i].name, d.kit.name) && d.kit.kind == kFactoryKits[i].kind) return i; return -1; }
    void useKit(const Kit& k, int multi = -1) { look(); if (!std::strcmp(seen.name, held.name)) watchFlush(); /* 1.0.15: a knob turned a moment ago, here or by the song, belongs to the kit that goes */ handAt = platform::ticks(); switchKit(d, k, multi); host.kitChanged(); host.stateChanged(); layer = 0; }
    // ---------- grooves ----------
    int ownGroove() const { const int k = factoryIndex(); return kFactoryGrooves[std::max(0, firstGrooveOf(k < 0 ? 0 : k))].number; } // the first groove of the kit in use
    void useGroove(int number) { { std::lock_guard<std::mutex> g(d.edit); d.places = d.leans = true; d.setGroove(number); } if (number < 0) d.grooveOn = false; host.stateChanged(); hurt(btn[BGroove]); hurt(btn[BGPlay]); hurt(grooveBox); hurt(hintBox); show(); } // the hint names the groove
    // ---------- flair (1.0.5) ----------
    template <typename F> void flairEdit(F change) { // a groove is needed to hear it: the kit's first one if none is chosen
        if (!d.groove.count) useGroove(ownGroove());
        { std::lock_guard<std::mutex> g(d.edit); change(d.flair); d.setGroove(d.groove.number); }
        host.stateChanged(); hurt(kPage); hurt(btn[BFlairTab]); hurt(btn[BGroove]); hurt(grooveBox); show(); }
    void flairStep(int cell, int dir) { const int part = cell / 4, what = cell % 4; // a click takes the next choice, a right-click the one before
        flairEdit([&](Flair& f) { FlairPart& q = f.part[part]; auto next = [&](std::initializer_list<int> l, int now) { const int n = (int)l.size(); int at = 0; for (int i = 0; i < n; ++i) if (l.begin()[i] == now) at = i; return l.begin()[(at + dir + n) % n]; };
            if (what == 0) q.every = next({0, 1, 2, 4, 8}, q.every); else if (what == 1) q.len = next({2, 4, 8, 16}, q.len); else if (what == 2) q.pos = next({0, 1, 2}, q.pos); else q.amount = next({25, 50, 75, 100}, (int)std::lround(q.amount * 100)) / 100.f;
            if (what && !q.every) q.every = 4; if (part == FPause) d.dealt = kFlairNow; /* 1.0.15: its 25, 50 and 75 % were one and the same on a drum kit */ f.on = d.dealt; }); }
    std::wstring flairLabel(int cell) const { const FlairPart& q = d.flair.part[cell / 4];
        switch (cell % 4) { case 0: return q.every == 0 ? L"Off" : q.every == 1 ? L"Every bar" : L"Every " + std::to_wstring(q.every) + L" bars";
            case 1: return q.len >= 16 ? L"Whole bar" : q.len == 8 ? L"Half a bar" : q.len == 4 ? L"One beat" : L"Half a beat";
            case 2: return q.pos == 0 ? L"Start of bar" : q.pos == 1 ? L"Middle" : L"End of bar";
            default: return std::to_wstring((int)std::lround(q.amount * 100)) + L" %"; } }
    void shapeGroove(int speed, float swing, float feel) { { std::lock_guard<std::mutex> g(d.edit); d.shapeGroove(speed, swing, feel); } host.stateChanged(); hurt(btn[BGroove]); hurt(grooveBox); hurt(hintBox); show(); }
    void grooveMenu() { // the kit's own grooves first, each with its family of variations, then every other kit's
        std::vector<MenuItem> m; const int kit = groovesOf(factoryIndex()), now = d.groove.number; m.push_back({1, L"No groove", now < 0});
        { /* 1.0.4: how any groove is played */ static const float sw[5] = {kAsWritten, 0, .12f, .22f, 1 / 3.f}, fe[4] = {kAsWritten, 0, .6f, 1.3f};
          static const wchar_t* sn[5] = {L"As written", L"Straight", L"Light", L"Medium", L"Heavy (triplets)"}; static const wchar_t* fn[4] = {L"As written", L"Tight (machine)", L"Human", L"Loose"}; static const wchar_t* pn[3] = {L"Half speed", L"Normal", L"Double speed"};
          MenuItem a{0, L"Speed"}, b{0, L"Swing"}, c{0, L"Feel"};
          for (int i = 0; i < 3; ++i) a.sub.push_back({10 + i, pn[i], d.gSpeed == i}); for (int i = 0; i < 5; ++i) b.sub.push_back({20 + i, sn[i], d.gSwing == sw[i]}); for (int i = 0; i < 4; ++i) c.sub.push_back({30 + i, fn[i], d.gFeel == fe[i]});
          m.push_back(MenuItem::line()); m.push_back(a); m.push_back(b); m.push_back(c); }
        m.push_back(MenuItem::line());
        auto kitGrooves = [&](int k) {
            std::vector<MenuItem> items;
            for (int i = 0; i < kNumFactoryGrooves; ++i) { const FactoryGroove& g = kFactoryGrooves[i]; if (g.kit != k || g.hidden) continue;
                if (g.family < 0) { items.push_back({100 + i, toWide(g.name), g.number == now}); continue; }
                if (g.family != g.number) continue; // a variation: listed under its groove
                MenuItem fam{0, toWide(g.name)};
                for (int j = i; j < kNumFactoryGrooves; ++j) if (kFactoryGrooves[j].family == g.number) { fam.sub.push_back({100 + j, toWide(kFactoryGrooves[j].label), kFactoryGrooves[j].number == now}); fam.checked |= kFactoryGrooves[j].number == now; }
                items.push_back(fam); }
            return items; };
        if (kit >= 0) { for (auto& it : kitGrooves(kit)) m.push_back(it); m.push_back(MenuItem::line()); }
        for (int p = 0; p < kNumFactoryKits; ++p) { const int k = kitAt(p); if (p && kFactoryKits[k].kind != kFactoryKits[kitAt(p - 1)].kind) m.push_back(MenuItem::line()); if (k == kit || groovesOf(k) != k) continue; MenuItem sub{0, toWide(kFactoryKits[k].name)}; sub.sub = kitGrooves(k); for (auto& s : sub.sub) sub.checked |= s.checked; m.push_back(sub); }
        const Box& b = btn[BGroove]; const int r = popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r == 1) useGroove(-1); else if (r >= 100 && r < 100 + kNumFactoryGrooves) useGroove(kFactoryGrooves[r - 100].number);
        else if (r >= 10 && r < 40) { static const float sw[5] = {kAsWritten, 0, .12f, .22f, 1 / 3.f}, fe[4] = {kAsWritten, 0, .6f, 1.3f};
            shapeGroove(r < 13 ? r - 10 : d.gSpeed, r >= 20 && r < 25 ? sw[r - 20] : d.gSwing, r >= 30 && r < 34 ? fe[r - 30] : d.gFeel); }
    }
    void dragGroove() { // the groove as a MIDI file with this kit's notes, handed to whatever it is dropped on
        nb::Pattern p; int notes[kPads]; { std::lock_guard<std::mutex> g(d.edit); p = d.groove; for (int i = 0; i < kPads; ++i) notes[i] = (int)d.kit.pad[i].fx.note; } if (!p.count) return; nb::wholeBars(p);
        const auto data = grooveMidi(p, notes, d.tempo()); std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "NiilBongo"; fs::create_directories(dir, ec);
        const fs::path f = dir / fs::u8path(safeName(p.name) + ".mid"); if (!writeFile(f, data)) { message(L"The file to drag could not be written. Is the disk full?"); return; }
        if (const std::string at = textOf(f); !at.empty()) dragFile(at);
    }
    std::string folder() const { return platform::documents() + "/NiilBongo/Kits"; }
    std::string soundsFolder() const { return platform::documents() + "/NiilBongo/Sounds"; }
    std::string kitPath(const std::string& name, const std::string& category) const { return folder() + (category.empty() ? "" : "/" + safeName(category.c_str())) + "/" + safeName(name.c_str()) + ".niilbongo"; }
    std::string install(const Kit& k, const std::string& category = "") { const std::string f = kitPath(k.name, category); return saveKitFile(f, k) ? f : ""; }
    static size_t heldBy(const std::string& path) { const auto v = readFile(path, 1u << 23); return std::hash<std::string_view>()(std::string_view((const char*)v.data(), v.size())); }
    void kitIsIn(const std::string& path) { home = Home(); if (!path.empty()) { under(folder(), path, home.category); home.file = textOf(fs::u8path(path).stem()); home.came = d.kit.came; home.held = heldBy(path); } } // empty: nowhere
    bool atHome() const { return !home.file.empty() && home.came == d.kit.came; }
    std::string category() const { return atHome() ? home.category : ""; } // the kit's own under My kits, empty for a kit from elsewhere
    bool plays(const LibraryFile& f) const { return f.name == (atHome() ? home.file : safeName(d.kit.name)) && f.category == category(); } // the tick in the menu. A project that has just been opened only knows its kit's name
    static bool under(const std::string& library, const std::string& path, std::string& category) { // is this file one of the library already, loose or in a category?
        std::error_code ec; const fs::path in = fs::u8path(path).parent_path(), all = fs::u8path(library); category.clear(); if (fs::equivalent(in, all, ec)) return true; if (!fs::equivalent(in.parent_path(), all, ec)) return false; category = textOf(in.filename()); return true; }
    // 1.0.15: a file of yours is only replaced when you say so. Looks whether another kit or sound has this name. If so, `ask` lets you choose at `at`; without it the new one gets a number behind its name.
    // False: you changed your mind, and nothing is saved.
    template <typename Taken> bool settle(std::string& name, size_t most, Taken taken, bool ask, const wchar_t* what, const Box& at) {
        if (!taken(name)) return true; const std::string free = freeName(name, most, taken); int r = 2;
        if (ask) { MenuItem say{0, std::wstring(L"You have another ") + what + L" called " + toWide(name)}, both{2, L"Keep both, and save this one as " + toWide(free)}; say.grayed = true; both.grayed = free.empty();
                   r = popup({say, MenuItem::line(), {1, L"Replace it"}, both}, (int)(at.x * scale()), (int)((at.y + at.h) * scale())); told = true; }
        if (r == 2) name = free; return r && !name.empty();
    }
    bool settleKit(Kit& k, const std::string& category, bool inUse, bool ask) { // inUse: the kit that plays, which may take the place of the file it came from
        std::string name = k.name; const std::string in = category.empty() ? "" : safeName(category.c_str());
        const bool own = inUse && atHome() && home.file == safeName(d.kit.name) && home.category == in && home.held == heldBy(kitPath(home.file, in));
        auto other = [&](const std::string& n) { setName(k.name, n); return !(own && safeName(n.c_str()) == home.file) && taken(kitPath(n, category), k); };
        if (!settle(name, sizeof k.name - 1, other, ask, L"kit", btn[BKit])) return false; setName(k.name, name); return true;
    }
    bool saveKitAs(const std::string& name, const std::string& category, const wchar_t* sorry) { // the kit that plays, under My kits; it is called so from then on
        Kit k = d.kit; setName(k.name, name); k.kind = UserKit; if (!settleKit(k, category, true, true)) { dirty(); return false; }
        const std::string f = install(k, category); const bool still = d.kit.came == k.came; if (still) { std::lock_guard<std::mutex> g(d.edit); setName(d.kit.name, k.name); d.kit.kind = UserKit; } // 1.0.15: or the host has opened a project while the question stood there: the kit is saved, and the new one keeps its name
        if (f.empty()) message(sorry); else if (still) kitIsIn(f); changed(); return !f.empty();
    }
    bool saveSound(const Pad& p, const std::string& category, bool ask, std::string* where = nullptr) { // the pad's own name stays, only the file may get a number
        const std::string dir = soundsFolder() + (category.empty() ? "" : "/" + safeName(category.c_str())) + "/"; std::string name = p.name; const Kit k = padAsKit(p); auto path = [&](const std::string& n) { return dir + safeName(n.c_str()) + ".niilpad"; };
        if (!settle(name, 40, [&](const std::string& n) { return taken(path(n), k); }, ask, L"sound", btn[BName])) return false;
        if (!savePadFile(path(name), p)) { message(L"The sound could not be saved in Documents/NiilBongo/Sounds."); return false; }
        if (where) *where = path(name); return true;
    }
    void toClipboard(const std::string& text) { if (!platform::copyText(text)) message(L"The clipboard is in use by another program. Try again in a moment."); }
    void kitMenu() {
        std::vector<MenuItem> m; MenuItem drum{0, L"Drum kits"}, perc{0, L"Percussion kits"}, cinema{0, L"Cinematic kits"}, mine{0, L"My kits"}, multi{0, L"Multitrack kits"}; const int now = factoryIndex();
        for (int p = 0; p < kNumFactoryKits; ++p) { const int i = kitAt(p); (kFactoryKits[i].kind == DrumKit ? drum : kFactoryKits[i].kind == PercKit ? perc : cinema).sub.push_back({100 + i, toWide(kFactoryKits[i].name), i == now && !d.kit.multi}); }
        // 1.1.0: every factory kit a second time, spread out on eight mixer tracks
        multi.sub = {drum, perc, cinema}; for (MenuItem& kind : multi.sub) for (MenuItem& i : kind.sub) { i.id += 200; i.checked = i.id - 300 == now && d.kit.multi; }
        // 1.0.3: My kits has categories (folders in Documents/NiilBongo/Kits); a category is saved to and shared as one file
        const auto files = libraryFiles(folder(), ".niilbongo"); const auto cats = libraryCategories(folder());
        for (size_t c = 0; c <= cats.size(); ++c) { // the loose kits, then each category as a submenu
            MenuItem sub{0, c ? toWide(cats[c - 1]) : L""}; std::vector<MenuItem>& to = c ? sub.sub : mine.sub;
            for (size_t i = 0; i < files.size() && i < 2000; ++i) if (files[i].category == (c ? cats[c - 1] : "")) { const bool on = now < 0 && plays(files[i]); to.push_back({1000 + (int)i, toWide(files[i].name), on}); sub.checked |= on; }
            if (c) { if (!sub.sub.empty()) sub.sub.push_back(MenuItem::line()); sub.sub.push_back({5000 + (int)(c - 1) * 2, L"Save this kit here"}); MenuItem share{5001 + (int)(c - 1) * 2, L"Share this category (one file)"}; share.grayed = sub.sub.size() < 3; sub.sub.push_back(share); mine.sub.push_back(sub); }
        }
        if (mine.sub.empty()) { mine.sub.push_back({0, L"Save a kit and it appears here"}); mine.sub[0].grayed = true; }
        mine.sub.push_back(MenuItem::line()); mine.sub.push_back({8, L"New category..."});
        m = {drum, perc, cinema, multi, mine, MenuItem::line(), {1, L"Save kit as..."}, {2, L"Open a kit file..."}, {7, L"Share this kit (shows its file)"}, MenuItem::line(), {4, L"Copy kit as text"}, {5, L"Paste kit from text"}, MenuItem::line(), {3, L"Open the kits folder"}, {6, L"New empty kit"}}; if (host.outputs() < 2) m.erase(m.begin() + 3);
        const Box& b = btn[BKit]; const int r = popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r >= 5000 && (r - 5000) / 2 < (int)cats.size()) { const std::string& c = cats[(r - 5000) / 2];
            if ((r - 5000) % 2 == 0) saveKitAs(d.kit.name, c, L"The kit could not be saved there.");
            else { std::vector<std::string> in; for (const auto& f : files) if (f.category == c) in.push_back(f.path); const std::string f = platform::documents() + "/NiilBongo/Shared/" + safeName(c.c_str()) + ".niilbongo"; if (savePackFile(f, c, in)) platform::revealFile(f); else message(L"The category could not be written to Documents/NiilBongo/Shared."); } }
        else if (r >= 1000 && r - 1000 < (int)files.size()) { Kit k; int newer = 0; if (loadKitFile(files[r - 1000].path, k, &newer)) { useKit(k); kitIsIn(files[r - 1000].path); tellNewer(newer); } else message(L"This file is not a NiilBongo kit, category or sound."); }
        else if (r == 8) startTyping(CategoryName, L"New category", btn[BKit]);
        else if (r >= 100 && r < 100 + kNumFactoryKits) useKit(factoryKit(r - 100), 0);
        else if (r >= 300 && r < 300 + kNumFactoryKits) useKit(factoryKit(r - 300), 1);
        else if (r == 1) startTyping(KitName, toWide(d.kit.name), btn[BKit]);
        else if (r == 2) { const std::string f = askOpen({"niilbongo", "niilpad", "txt"}); if (!f.empty()) openFile(f, false); }
        else if (r == 3) { std::error_code ec; fs::create_directories(fs::u8path(folder()), ec); platform::reveal(folder()); }
        else if (r == 4) toClipboard(kitToText(d.kit));
        else if (r == 5) { Kit k; int newer = 0; if (kitFromText(platform::clipboardText(), k, &newer)) { useKit(k); tellNewer(newer); } else message(L"The clipboard does not hold a NiilBongo kit. Copy the whole text that starts with NIILBONGO: and try again."); }
        else if (r == 6) { Kit k; std::snprintf(k.name, sizeof k.name, "New kit"); useKit(k); }
        else if (r == 7) { Kit k = d.kit; if (k.kind != UserKit && factoryIndex() >= 0) k.kind = UserKit; const std::string in = category(), f = settleKit(k, in, true, false) ? install(k, in) : ""; if (!f.empty() && !std::strcmp(k.name, d.kit.name)) kitIsIn(f); if (f.empty()) message(L"The kit could not be saved in Documents/NiilBongo/Kits."); else platform::revealFile(f); }
    }
    void mainMenu() {
        std::vector<MenuItem> m; if (host.standalone()) { host.appMenu(m); m.push_back(MenuItem::line()); }
        MenuItem look{0, L"Look"}, size{0, L"Window size"}; for (int i = 0; i < kNumSkins; ++i) look.sub.push_back({10 + i, kSkins[i].name, &skin() == &kSkins[i]});
        for (int s : {100, 125, 150, 200}) size.sub.push_back({s, std::to_wstring(s) + L" %", (int)std::lround(scale() * 100) == s});
        { MenuItem un{1, L"Undo"}, re{2, L"Redo"}; un.grayed = undo.empty(); re.grayed = redo.empty(); m.push_back(un); m.push_back(re); m.push_back(MenuItem::line()); }
        { const int first = (int)d.kit.pad[0].fx.note; bool row = true; for (int i = 0; i < kPads; ++i) row &= (int)d.kit.pad[i].fx.note == std::min(127, first + i);
          MenuItem notes{0, L"Pad notes"}; notes.sub = {{3, L"From C5, where FL Studio's piano roll starts (MIDI 60)", row && first == kFirstNote}, {4, L"General MIDI drums: kick on " + noteName(36) + L" (MIDI 36)", row && first == 36}}; m.push_back(notes); }
        m.push_back({5, L"Export every pad as a WAV file"}); m.push_back(MenuItem::line());
        m.push_back(look); m.push_back(size); m.push_back(MenuItem::line()); MenuItem about{0, L"NiilBongo 1.1.0"}; about.grayed = true; m.push_back(about);
        const Box& b = btn[BMenu]; const int r = popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r >= 20000) { host.appPick(r); dirty(); }
        else if (r >= 100) { gScale = r / 100.f; platform::remember("Scale", r); follow(); }
        else if (r >= 10) { gSkin = r - 10; platform::remember("Skin", gSkin); follow(); }
        else if (r == 1) step(undo, redo); else if (r == 2) step(redo, undo); else if (r == 3) setNotes(kFirstNote); else if (r == 4) setNotes(36); else if (r == 5) exportWavs();
    }
    void sendMenu() { // FPC's way: every pad on its own mixer track, with one click
        const bool fl = host.insideFL(); const int outs = host.outputs() - 1;
        std::vector<MenuItem> m = {{1, fl ? L"Each pad of this bank to its own mixer track (+1 to +16)" : L"Each pad of this bank to its own output (1 to 16)"}, {2, fl ? L"Kicks, snares, hats... grouped on 8 tracks" : L"Kicks, snares, hats... grouped on 8 outputs"}, {3, L"Every pad back to the main output"}}; m[1].checked = d.kit.multi;
        if (outs <= 0) for (auto& i : m) i.grayed = i.id != 3;
        else { m.push_back(MenuItem::line()); for (int t = 1; t <= kTracks; ++t) { m.push_back({0, outName(t) + L"  " + toWide(trackName(d.kit, t))}); m.back().grayed = true; } } // 1.1.0: what the eight tracks are, to name them by
        const Box& b = btn[BSendAll]; const int r = popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale())); if (!r) return;
        { std::lock_guard<std::mutex> g(d.edit); if (r == 2) spread(d.kit); else { d.kit.multi = false; for (int i = 0; i < kPads; ++i) if (r == 3 || i / kPadsPerBank == bank) d.kit.pad[i].fx.output = r == 3 ? 0.f : (float)std::min(outs, i % kPadsPerBank + 1); } } // 1.1.0: by what each pad is, on every bank
        changed();
    }
    // One pad to its own mixer track or output, from the button on its display and from its right-click menu. Each line names the pads that play there already.
    std::vector<MenuItem> outMenu(int firstId) {
        const int now = (int)std::lround(pad().fx.output); std::vector<MenuItem> m;
        for (int n = 0; n < host.outputs(); ++n) {
            std::wstring who; int more = 0; for (const Pad& p : d.kit.pad) if (n && !p.empty() && (int)std::lround(p.fx.output) == n) { if (who.size() < 48) who += (who.empty() ? L"" : L", ") + toWide(p.name); else ++more; }
            if (more) who += L" and " + std::to_wstring(more) + L" more";
            m.push_back({firstId + n, n == 0 && host.insideFL() ? L"Main (the channel's own track)" : outName(n) + (d.kit.multi && n && n <= kTracks ? L"  " + toWide(trackName(d.kit, n)) : L"") + (who.empty() ? L"" : L"  (" + who + L")"), n == now}); if (n == 0) m.push_back(MenuItem::line());
        }
        return m;
    }
    void sendPad(int out) { const float to = (float)std::clamp(out, 0, host.outputs() - 1); if (pad().fx.output != to) { pad().fx.output = to; changed(); } }
    void padMenu(int x, int y) {
        const bool some = !pad().empty();
        std::vector<MenuItem> m = {{1, L"Rename"}, {2, L"Copy pad"}, {3, L"Paste pad"}, {4, L"Clear pad"}}; m[0].grayed = m[1].grayed = m[3].grayed = !some; m[2].grayed = !haveClip;
        { MenuItem low{10, L"Play it on the keys " + noteName(kLowerFirst) + L" to " + noteName(kLowerLast), d.kit.lower == sel}; low.grayed = !some; m.push_back(low); }
        if (shown(BOut)) { MenuItem out{0, host.insideFL() ? L"Mixer track" : L"Output"}; out.sub = outMenu(100); m.push_back(MenuItem::line()); m.push_back(out); }
        // 1.0.3 (Eetu: file-based presets, an easy library to build and share): a pad's sound is a .niilpad file in Documents/NiilBongo/Sounds
        const auto files = libraryFiles(soundsFolder(), ".niilpad"); MenuItem mine{0, L"My sounds"}, from{0, L"Sound from a kit"}; std::string last;
        for (size_t i = 0; i < files.size() && i < 2000; ++i) { if (files[i].category.empty()) { mine.sub.push_back({1000 + (int)i, toWide(files[i].name)}); continue; }
            if (files[i].category != last) { last = files[i].category; mine.sub.push_back({0, toWide(last)}); } mine.sub.back().sub.push_back({1000 + (int)i, toWide(files[i].name)}); }
        if (mine.sub.empty()) { mine.sub.push_back({0, L"Save a sound and it appears here"}); mine.sub[0].grayed = true; }
        for (int p = 0; p < kNumFactoryKits; ++p) { const int k = kitAt(p); const Kit kit = factoryKit(k); MenuItem sub{0, toWide(kFactoryKits[k].name)}; if (p && kFactoryKits[k].kind != kFactoryKits[kitAt(p - 1)].kind) from.sub.push_back(MenuItem::line());
            for (int i = 0; i < kPads; ++i) if (!kit.pad[i].empty()) { MenuItem it{10000 + k * kPads + i, toWide(kit.pad[i].name)}; it.newColumn = i == kPadsPerBank; sub.sub.push_back(it); } from.sub.push_back(sub); }
        MenuItem save{5, L"Save sound as..."}, share{6, L"Share this sound (shows its file)"}, copy{7, L"Copy sound as text"}; save.grayed = share.grayed = copy.grayed = !some;
        m.push_back(MenuItem::line()); m.push_back(mine); m.push_back(from); m.push_back(save); m.push_back(share); m.push_back(copy); m.push_back({8, L"Paste sound from text"}); m.push_back({9, L"Open the sounds folder"});
        const int r = popup(m, x, y);
        if (r == 1) { tab = TabPad; layout(); dirty(); startTyping(PadName, toWide(pad().name), btn[BName]); }
        else if (r == 2) { clip = pad(); haveClip = true; }
        else if (r == 10) playLower(d.kit.lower == sel ? -1 : sel);
        else if (r == 3) { { std::lock_guard<std::mutex> g(d.edit); const float note = pad().fx.note; pad() = clip; pad().fx.note = note; } host.kitChanged(); changed(); }
        else if (r == 4) { { std::lock_guard<std::mutex> g(d.edit); const float note = pad().fx.note; pad() = Pad(); for (auto& l : pad().layer) l.on = 0; pad().fx.note = note; } host.kitChanged(); changed(); }
        else if (r == 5) { tab = TabPad; layout(); dirty(); startTyping(SoundName, toWide(pad().name), btn[BName]); }
        else if (r == 6) { std::string f; if (saveSound(pad(), "", false, &f)) platform::revealFile(f); }
        else if (r == 7) toClipboard(padToText(pad()));
        else if (r == 8) { Pad p; int newer = 0; if (padFromText(platform::clipboardText(), p, &newer)) { useSound(p); tellNewer(newer); } else message(newer ? kNeedsNewer : L"The clipboard does not hold a NiilBongo sound. Copy the whole text that starts with NIILPAD: and try again."); }
        else if (r >= 100 && r < 100 + host.outputs()) sendPad(r - 100);
        else if (r == 9) { std::error_code ec; fs::create_directories(fs::u8path(soundsFolder()), ec); platform::reveal(soundsFolder()); }
        else if (r >= 10000 && r < 10000 + kNumFactoryKits * kPads) { const Kit kit = factoryKit((r - 10000) / kPads); useSound(kit.pad[(r - 10000) % kPads]); }
        else if (r >= 1000 && r - 1000 < (int)files.size()) { Pad p; int newer = 0; if (loadPadFile(files[r - 1000].path, p, &newer)) { useSound(p); tellNewer(newer); } else message(newer ? kNeedsNewer : L"This file is not a NiilBongo sound."); }
    }
    void layerMenu(int x, int y) {
        std::vector<MenuItem> m = {{1, L"Copy layer"}, {2, L"Paste layer"}, {3, L"Split velocity evenly between the layers"}}; m[1].grayed = !haveLayer;
        const int r = popup(m, x, y);
        if (r == 1) { layerClip = sound(); haveLayer = true; }
        else if (r == 2) { { std::lock_guard<std::mutex> g(d.edit); sound() = layerClip; sound().on = 1; } changed(); }
        else if (r == 3) { int n = 0; for (auto& l : pad().layer) n += l.on > .5f; int k = 0; for (auto& l : pad().layer) if (l.on > .5f) { l.velLo = (float)k / n; l.velHi = (float)(k + 1) / n; ++k; } changed(); }
        else dirty();
    }
    void swapPads(int a, int b) { // the sounds change places; the notes stay with the positions
        { std::lock_guard<std::mutex> g(d.edit); Pad& p = d.kit.pad[a]; Pad& q = d.kit.pad[b]; std::swap(p, q); std::swap(p.fx.note, q.fx.note); }
        sel = b; host.kitChanged(); changed();
    }
    void drawWave() { // the picture of the selected pad's hit
        waveDirty = false; wave.clear(); hurt(waveBox); const int rang = ring; ring = -1;
        if (pad().empty()) return;
        Kit k; { std::lock_guard<std::mutex> g(d.edit); k = d.kit; }
        const float beats = beatsLong(k.pad[sel].layer[0]); // 1.2.0: a riser or a fall is shown whole, at the song's tempo; everything else for its first three seconds
        auto a = renderPad(k, sel, 1, 22050, std::clamp(beats * 60.f / (float)d.tempo() + 1, 3.f, 20.f), d.tempo()); const int cols = 520; const size_t frames = a.size() / 2; if (!frames) return;
        waveSeconds = frames / 22050.f; wave.assign(cols * 2, 0.f);
        for (size_t i = 0; i < frames; ++i) { const int c = (int)(i * cols / frames); const float v = .5f * (a[2 * i] + a[2 * i + 1]); wave[2 * c] = std::min(wave[2 * c], v); wave[2 * c + 1] = std::max(wave[2 * c + 1], v); }
        if (beats) a.resize(std::min(a.size(), (size_t)2 * 3 * 22050)); ring = noteLayer(k, sel, a, 22050); if (ring != rang) hurt(hintBox); // the note in the line under Pitch
    }
    void dragOut() { // the hit as a WAV file, handed to whatever it is dropped on
        Kit k; { std::lock_guard<std::mutex> g(d.edit); k = d.kit; }
        // 1.0.14: into a folder of the player's own, where no sound takes the place of an earlier one. Until then it was the system's folder for temporary files, which is emptied now and then,
        // and a pad dragged once more changed the sound that a song had from it already: FL Studio and others only note where a dropped file lies
        const std::string name = safeName((std::string(k.name) + " - " + k.pad[sel].name).c_str()); const auto sound = wavOf(renderPad(k, sel, 1, 48000, 0, d.tempo()), 48000); std::error_code ec;
        std::string f = keepSound(fs::u8path(platform::documents()) / "NiilBongo" / "Dragged out", name, sound); if (f.empty()) f = keepSound(fs::temp_directory_path(ec) / "NiilBongo", name, sound);
        if (!f.empty()) dragFile(f); else message(L"The file to drag could not be written. Is the disk full?");
    }

    // ---------- typing ----------
    void startTyping(Typing what, const std::wstring& text, const Box& b) { typing = what; win->typeStart(text, (int)((b.x + 4) * scale()), (int)((b.y + 4) * scale()), (int)((b.w - 8) * scale()), (int)((b.h - 8) * scale())); }
    bool readTyped(int c, const char* s, float& v) { // the other way of valueText, and what a person would type
        const Ctl& k = ctls[c]; while (*s == ' ') ++s;
        if (k.of == OfSound && (k.field == 20 || k.field == 21)) { if (!readNumber(s, v)) return false; v /= 127; return true; } // a velocity range is typed as 0 to 127
        if (k.of == OfPad && k.field == 1) return parsePan(s, v);
        if (k.of == OfPad && k.field == kCharacterField) { const bool note = says(s, "note"); s += std::strcspn(s, "+-.,0123456789"); if (!readNumber(s, v)) return false; v = (note ? -std::fabs(v) : v) / 100; return true; } // "Note 30 %", "Noise 50", "-30"
        return parseField(field(c), s, v, *value(c));
    }
    void typeValue(int c) { if (ctls[c].kind == Switch || field(c).steps > 0) return; typeCtl = c; const std::wstring t = typeWas = valueText(c); Box b = ctls[c].b; if (ctls[c].kind == Bar) b = {b.x + b.w - kBarW - 8, b.y - 5, kBarW + 8, 30}; else if (ctls[c].kind != Number) b = {b.x - 4, b.y + 60, b.w + 8, 30}; else { b.x -= 4; b.w += 8; b.y -= 4; b.h += 8; } startTyping(Value, t, b); }
    void endTyping(bool accepted) {
        if (typing == NoTyping) return; const Typing what = typing; typing = NoTyping; const std::wstring w = win->typeEnd(); if (!accepted) { dirty(); return; }
        std::string t = utf8(w); while (!t.empty() && t.back() == ' ') t.pop_back();
        if (what == PadName) { { std::lock_guard<std::mutex> g(d.edit); if (pad().empty() && !t.empty()) pad().layer[0] = Sound(); setName(pad().name, t); } changed(); }
        else if (what == KitName && !t.empty()) { // "Category/Name" saves into a category
            std::string c, name; splitCategory(t, c, name); if (name.empty()) { dirty(); return; }
            saveKitAs(name, c, L"The kit could not be saved in Documents/NiilBongo/Kits."); }
        else if (what == CategoryName && !t.empty()) { std::string c, name; splitCategory(t + "/x", c, name); if (c.empty()) message(L"The category could not be made in Documents/NiilBongo/Kits."); else saveKitAs(d.kit.name, c, L"The category could not be made in Documents/NiilBongo/Kits."); }
        else if (what == SoundName && !t.empty()) { std::string c, name; splitCategory(t, c, name); if (name.empty()) { dirty(); return; }
            Pad p = pad(); setName(p.name, name); saveSound(p, c, true); dirty(); }
        else if (what == Value && typeCtl >= 0 && typeCtl < (int)ctls.size()) { // "1.2 kHz", "450", "-3"; a box that is left as it opened changes nothing
            float v; if (w != typeWas) { if (readTyped(typeCtl, t.c_str(), v)) setReal(typeCtl, v); else platform::beep(); }
            dirty(); }
    }

    // ---------- what to draw again ----------
    void dirty() { all = true; damage.clear(); asked = 0; noteKnobs(); if (win) win->redraw(); }
    void hurt(const Box& b) { // once, however often it changes before somebody looks. 1.0.14: a window that nobody sees is never drawn, and until then its list grew for as long as something sounded, gone through thirty times a second
        if (all) return; const Box k{b.x - 3, b.y - 3, b.w + 6, b.h + 6}; for (const Box& o : damage) if (o.x <= k.x && o.y <= k.y && o.x + o.w >= k.x + k.w && o.y + o.h >= k.y + k.h) return;
        damage.push_back(k); if (damage.size() > 64) dirty(); }
    void hurtHover() { if (hover < 0) return; if (hover < 1000) { if (hover < (int)ctls.size()) hurt(ctls[hover].cell); } else if (hover < 2000) hurt(padBox(hover - 1000)); else if (hover < 3000) hurt(btn[hover - 2000]); else hurt(hover == 3001 ? grooveBox : waveBox); }
    bool inDamage(const Box& b) const { if (all) return true; for (const Box& k : damage) if (b.x < k.x + k.w && k.x < b.x + b.w && b.y < k.y + k.h && k.y < b.y + b.h) return true; return false; }
    Area device(const Box& b) const { const int x = std::max(0, (int)std::floor(b.x * scale())), y = std::max(0, (int)std::floor(b.y * scale())); return {x, y, std::min(width(), (int)std::ceil((b.x + b.w) * scale())) - x, std::min(height(), (int)std::ceil((b.y + b.h) * scale())) - y}; }
    void show() { if (!win || all) return; for (const Box& k : damage) win->redrawArea(device(k)); asked = damage.size(); }

    // ---------- drawing (1.0.13, the design pass) ----------
    // One system for every page: colours by job (Skin), five type sizes (type), a 4 px step, and the pieces below that every page
    // draws with. Flat everywhere: no gradients, glows or soft shadows. A sticker's white die-cut edge does the work of a shadow.
    void text(Graphics& g, const std::wstring& s, const Box& b, float size, Color c, StringAlignment al = StringAlignmentCenter, int style = FontStyleRegular) {
#ifdef _WIN32 // making a GDI+ font costs more than drawing with it: the window keeps the few sizes it uses
        const bool title = style & FontStyleBold; const int key = (int)std::lround(size * 8) * 8 + title; auto& slot = fonts[key]; if (!slot) slot.reset(new Font(face.family(title), size, face.style(title), UnitPixel)); const Font& f = *slot;
        auto& sf = formats[al]; if (!sf) { sf.reset(new StringFormat(StringFormat::GenericTypographic())); sf->SetAlignment(al); sf->SetLineAlignment(StringAlignmentCenter); sf->SetFormatFlags(StringFormatFlagsNoWrap); } SolidBrush br(c);
        g.DrawString(s.c_str(), -1, &f, RectF(b.x, b.y, b.w, b.h), sf.get(), &br);
#else
        const bool title = style & FontStyleBold; Font f(face.family(title), size, face.style(title), UnitPixel); SolidBrush br(c);
        StringFormat sf(StringFormat::GenericTypographic()); sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter); sf.SetFormatFlags(StringFormatFlagsNoWrap);
        g.DrawString(s.c_str(), -1, &f, RectF(b.x, b.y, b.w, b.h), &sf, &br);
#endif
    }
    void left(Graphics& g, const std::wstring& s, const Box& b, Color c, float size = type::Body, int style = FontStyleRegular) { text(g, fit(s, size, b.w, style != FontStyleRegular), b, size, c, StringAlignmentNear, style); }
    void fill(Graphics& g, const Box& b, Color c) { SolidBrush f(c); g.FillRectangle(&f, b.x, b.y, b.w, b.h); }
    void frame(Graphics& g, const Box& b, Color c, float w = 1) { Pen o(c, w); g.DrawRectangle(&o, b.x + w / 2, b.y + w / 2, b.w - w, b.h - w); } // inside its box
    void chevron(Graphics& g, float cx, float cy, Color c) { SolidBrush f(c); PointF v[3] = {PointF(cx - 4, cy - 2), PointF(cx + 4, cy - 2), PointF(cx, cy + 3)}; g.FillPolygon(&f, v, 3); } // opens a menu
    static void rounded(GraphicsPath& p, const Box& b, float r) {
        const float k = r * .448f, x0 = b.x, y0 = b.y, x1 = b.x + b.w, y1 = b.y + b.h;
        p.AddLine(x0 + r, y0, x1 - r, y0); p.AddBezier(x1 - r, y0, x1 - k, y0, x1, y0 + k, x1, y0 + r); p.AddLine(x1, y0 + r, x1, y1 - r); p.AddBezier(x1, y1 - r, x1, y1 - k, x1 - k, y1, x1 - r, y1);
        p.AddLine(x1 - r, y1, x0 + r, y1); p.AddBezier(x0 + r, y1, x0 + k, y1, x0, y1 - k, x0, y1 - r); p.AddLine(x0, y1 - r, x0, y0 + r); p.AddBezier(x0, y0 + r, x0, y0 + k, x0 + k, y0, x0 + r, y0); p.CloseFigure();
    }
    // A group: its name, and a hairline to the end of the page. `note` says in quiet words what the group is for.
    void title(Graphics& g, const std::wstring& t, float x, float y, float w, const std::wstring& note = L"", bool loud = false) { // loud: the note is news, in the words' colour
        const Box b{x, y, w, 20}; if (!inDamage(b)) return; const Skin& s = skin(); const float tw = type::width(t, type::Title, true) + 10;
        text(g, t, {x, y, tw + 4, 20}, type::Title, s.words, StringAlignmentNear, FontStyleBold);
        const float nw = note.empty() ? 0 : std::min(w - tw - 24, type::width(note, type::Body) * type::kSpare + 4); if (nw > 0) text(g, fit(note, type::Body, nw), {x + w - nw, y, nw, 20}, type::Body, loud ? s.words : s.quiet, StringAlignmentFar);
        fill(g, {x + tw, y + 11, w - tw - (nw > 0 ? nw + 12 : 0), 1}, s.rule);
    }
    void button(Graphics& g, int i, const std::wstring& label, bool on = false, bool enabled = true) { // flat; what is chosen is filled with the accent
        const Box& b = btn[i]; if (!inDamage(b)) return; const Skin& s = skin(); const bool hot = hover == 2000 + i && enabled;
        fill(g, b, on ? s.accent : hot ? s.controlHot : s.control); text(g, fit(label, type::Body, b.w - 6, on), b, type::Body, on ? s.onAccent : enabled ? s.words : s.off, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
    }
    void tabWord(Graphics& g, int i, const wchar_t* t, bool on, bool lamp = false) { // a tab on the band: only the chosen one is filled. `lamp`: something is at work on it
        const Box& b = btn[i]; if (!inDamage(b)) return; const Skin& s = skin(); const bool hot = hover == 2000 + i; if (on) fill(g, b, s.accent); else if (hot) fill(g, b, fade(s.bandWords, 36));
        text(g, t, b, type::Body, on ? s.onAccent : hot ? s.bandWords : s.bandQuiet, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
        if (lamp) { SolidBrush f(on ? s.onAccent : s.bandWords); g.FillEllipse(&f, b.x + b.w - 9, b.y + 5, 5.f, 5.f); }
    }
    // A knob, flat: an arc for the value, a disc, a pointer. Two-way knobs fill from the middle and mark it. The same drawing as TapparSAW's.
    void knobDraw(Graphics& g, float cx, float cy, float r, float v, bool bipolar, bool hot, bool dim = false) {
        const Skin& s = skin(); const float a0 = 135, sweep = 270, w = r > 40 ? 8.f : 4.f; Pen track(s.track, w), val(dim ? s.off : s.accent, w);
        g.DrawArc(&track, cx - r, cy - r, 2 * r, 2 * r, a0, sweep);
        const float from = bipolar ? .5f : 0; if (std::fabs(v - from) > .003f) g.DrawArc(&val, cx - r, cy - r, 2 * r, 2 * r, a0 + sweep * std::min(v, from), sweep * std::fabs(v - from));
        if (bipolar) fill(g, {cx - 1, cy - r - w / 2, 2, w}, dim ? s.off : s.words);
        const float q = r - w / 2 - 3; SolidBrush disc(dim ? s.control : hot ? s.discHot : s.disc); g.FillEllipse(&disc, cx - q, cy - q, 2 * q, 2 * q);
        const float an = (a0 + sweep * v) * 3.14159265f / 180, co = std::cos(an), si = std::sin(an); Pen hand(dim ? s.off : s.pointer, 2.4f); g.DrawLine(&hand, cx + co * q * .35f, cy + si * q * .35f, cx + co * q, cy + si * q);
    }
    bool layerOff() { return tab == TabSound && sound().on < .5f; } // nothing on the Sound page sounds: its knobs are drawn as unavailable
    // A control's cell: the knob, its name under it and its value under that, both always readable; the name brightens under the mouse.
    void knob(Graphics& g, int c) {
        const Ctl& k = ctls[c]; if (!inDamage(k.cell)) return; const SoundField& f = field(c); shows(c);
        const float n = toNorm(f, *value(c)); const bool hot = hover == c || grab == c, dim = layerOff(); const Skin& s = skin(); const Box& b = k.cell;
        if (k.of == OfAggro) { aggro(g, c, n, hot); return; }
        if (k.kind == Number) { // a number to drag: where the layer's velocity range starts, or ends
            fill(g, k.b, hot ? s.controlHot : s.control); text(g, k.field == 20 ? L"from" : L"to", {k.b.x + 6, k.b.y, 30, k.b.h}, type::Small, dim ? s.off : s.quiet, StringAlignmentNear);
            text(g, valueText(c), {k.b.x, k.b.y, k.b.w - 6, k.b.h}, type::Body, dim ? s.off : s.words, StringAlignmentFar);
            if (k.label) text(g, k.label, {b.x, b.y + 52, b.w, 16}, type::Body, dim ? s.off : hot ? s.words : s.quiet);
            return;
        }
        if (k.kind == Bar) { // from its middle out
            const float x = b.x + b.w - kBarW, y = b.y + 9, mid = x + kBarW / 2, to = x + 3 + n * (kBarW - 6); const Color lit = dim ? s.off : s.accent;
            text(g, k.label, {b.x, b.y, b.w - kBarW - 8, b.h}, type::Body, dim ? s.off : hot ? s.words : s.quiet, StringAlignmentFar);
            fill(g, {x, y, kBarW, 4}, s.track); if (std::fabs(to - mid) > .5f) fill(g, {std::min(mid, to), y, std::fabs(to - mid), 4}, lit); fill(g, {mid - 1, y - 3, 2, 10}, dim ? s.off : s.words);
            fill(g, {to - 3, y - 5, 6, 14}, dim ? s.off : s.pointer); return;
        }
        const float cx = b.x + b.w / 2, cy = b.y + 24;
        if (k.kind == Switch) { const bool on = n > .5f; const Box t{cx - 26, cy - 12, 52, 24}; fill(g, t, on ? s.accent : hot ? s.controlHot : s.control); text(g, on ? L"On" : L"Off", t, type::Body, on ? s.onAccent : dim ? s.off : s.words, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular); }
        else knobDraw(g, cx, cy, 22, n, f.lo < 0 && !f.log, hot, dim);
        text(g, fit(labelOf(c), type::Body, b.w), {b.x, b.y + 52, b.w, 16}, type::Body, dim ? s.off : hot ? s.words : s.quiet);
        if (k.kind != Switch) text(g, fit(valueText(c), type::Body, b.w), {b.x, b.y + 68, b.w, 16}, type::Body, dim ? s.off : s.words);
    }
    // AGGRO is the puck on its face-off spot: one idea, drawn flat. It goes cold towards mellow and red towards max (Eetu, 1.0.2).
    void aggro(Graphics& g, int c, float n, bool hot) {
        const Skin& s = skin(); const Box& b = ctls[c].cell; const float cx = b.x + b.w / 2, cy = b.y + 100, r = 52;
        const float amt = std::min(1.f, std::fabs(n - .5f) * 2); const Color mood = n >= .5f ? Color(255, 222, 34, 40) : Color(255, 92, 176, 236);
        text(g, L"AGGRO", {b.x, b.y, b.w, 22}, type::Lead, s.words, StringAlignmentCenter, FontStyleBold);
        { Pen spot(s.rink, 2); const float R = r + 14; g.DrawArc(&spot, cx - R, cy - R, 2 * R, 2 * R, 0, 360); // the face-off circle and its hash marks, in the rink's one tone
          for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) { const float hx = cx + sx * R, hy = cy + sy * 9; g.DrawLine(&spot, hx, hy, hx + sx * 12, hy); } }
        Pen track(s.track, 8), lit(mixColour(s.accent, mood, amt), 8); g.DrawArc(&track, cx - r, cy - r, 2 * r, 2 * r, 135, 270); if (n > .003f) g.DrawArc(&lit, cx - r, cy - r, 2 * r, 2 * r, 135, n * 270);
        const float q = r - 11; const Color puck = mixColour(kBlack, mood, amt * amt * .85f), white(255, 255, 255, 255);
        { SolidBrush side(mixColour(puck, Color(255, 0, 0, 0), .45f)); g.FillEllipse(&side, cx - q, cy - q + 4, 2 * q, 2 * q); } // the puck's side, so it reads as a puck and not a button
        { SolidBrush top(hot ? mixColour(puck, white, .1f) : puck); g.FillEllipse(&top, cx - q, cy - q, 2 * q, 2 * q); }
        const float an = (135 + n * 270) * 3.14159265f / 180; Pen hand(white, 3.5f); g.DrawLine(&hand, cx + std::cos(an) * q * .62f, cy + std::sin(an) * q * .62f, cx + std::cos(an) * q * .94f, cy + std::sin(an) * q * .94f);
        text(g, valueText(c), {cx - 30, cy - 14, 60, 28}, type::Figure, white, StringAlignmentCenter, FontStyleBold);
        text(g, L"mellow", {cx - r - 44, cy + r - 4, 56, 16}, type::Small, s.quiet, StringAlignmentFar); text(g, L"max", {cx + r - 12, cy + r - 4, 56, 16}, type::Small, s.quiet, StringAlignmentNear);
    }

    // ---------- the stickers (1.0.13) ----------
    int familyOf(const Pad& p) const { // what the pad is: its part in a factory kit (this kit's first, then any kit's), else a word in its name, else its sound
        const char* name = p.name; if (!name[0]) return FOwn; const size_t n = std::strlen(name);
        for (int pass = 0; pass < 2; ++pass) for (int k = 0; k < kNumFactoryKits; ++k) {
            if (pass == 0 && (std::strcmp(kFactoryKits[k].name, d.kit.name) || kFactoryKits[k].kind != d.kit.kind)) continue;
            for (const char* s : kFactoryKits[k].pads) { if (!s || std::strncmp(s, name, n) || s[n] != '|') continue; const char* r = s + n + 1; const char* e = std::strchr(r, '|'); const int f = familyOfRole(std::string(r, e ? e : r + std::strlen(r)), name); if (f >= 0) return f; }
        }
        const int m = (int)std::lround(p.layer[0].model); if (m == Hit) return followsKey(p.fx) ? FTone : FHit; return familyOfName(name, m == Cymbal || m == Bronze, m == Tom);
    }
    bool showsNote(const Pad& p) const { return followsKey(p.fx) && ((int)std::lround(p.layer[0].model) == Hit || d.kit.tuning[TuneKey] > .5f); } // a cinematic kit's tones always, the tuned pads of the others once a key is picked
    std::wstring soundsAt(const Pad& p) const { const float at = noteOfPad(d.kit, p); const int n = (int)std::lround(at); return at < 0 || n > 127 ? L"" : noteName(n); } // the nearest note
    void sticker(Graphics& g, const Pad& p, int fam, float cx, float cy, float r, float lit, bool hot, bool muted) {
        const Skin& s = skin(); Inks k = inksOf(fam);
        if (lit > .3f) std::swap(k.fill, k.letters); // a hit prints it in reverse for a moment: at once, and never half way
        Color cut = s.cut; if (muted) { k.fill = mixColour(k.fill, s.ground, .6f); k.letters = mixColour(k.letters, s.ground, .6f); cut = mixColour(cut, s.ground, .6f); }
        std::vector<Pt> o; stickers::outline(o, fam, cx, cy, r); std::vector<PointF> v; v.reserve(o.size()); for (const Pt& q : o) v.push_back(PointF(q.x, q.y)); // stickers:: in full: macOS has an "outline" of its own (MacTypes.h)
        if (s.lift.GetA()) { std::vector<PointF> u = v; for (auto& q : u) { q.X += 2; q.Y += 3; } Pen pl(s.lift, 8); pl.SetLineJoin(LineJoinRound); SolidBrush bl(s.lift); g.DrawPolygon(&pl, u.data(), (int)u.size()); g.FillPolygon(&bl, u.data(), (int)u.size()); } // one hard offset where the ground is light
        { Pen edge(cut, hot ? 10.f : 8.f); edge.SetLineJoin(LineJoinRound); g.DrawPolygon(&edge, v.data(), (int)v.size()); SolidBrush ink(k.fill); g.FillPolygon(&ink, v.data(), (int)v.size()); }
        const Lettering L = lettering(upper(showsNote(p) ? withNote(toWide(p.name), soundsAt(p)) : toWide(p.name)), fam, r); const float lh = lineHeight(L), top = rise(fam) * r - lh * L.lines / 2;
        for (int i = 0; i < L.lines; ++i) text(g, L.line[i], {cx - r * 1.3f, cy + top + i * lh, r * 2.6f, lh}, L.size, k.letters, StringAlignmentCenter, FontStyleBold);
    }
    // A pad: its sticker, and under it a line no sticker covers: the pad, its note, where it plays, Mute or Solo. The chosen pad's line is filled.
    void drawPad(Graphics& g, int i) {
        const Box b = padBox(i); if (!inDamage(b)) return; const Skin& s = skin();
        const int index = bank * kPadsPerBank + i; const Pad& p = d.kit.pad[index]; const bool hot = hover == 1000 + i, chosen = index == sel, drop = index == dropPad && dropPad != grabPad;
        const float cx = b.x + b.w / 2, cy = b.y + 45, r = 38;
        if (p.empty()) { std::vector<Pt> o; stickers::outline(o, FOwn, cx, cy, r); std::vector<PointF> v; for (const Pt& q : o) v.push_back(PointF(q.x, q.y)); v.push_back(v[0]); Pen pn(hot ? s.quiet : s.rule, 1.5f); g.DrawLines(&pn, v.data(), (int)v.size()); text(g, L"+", {b.x, cy - 14, b.w, 28}, type::Lead, hot ? s.words : s.quiet); }
        else sticker(g, p, familyOf(p), cx, cy, r, lit[index], hot, p.fx.mute > .5f);
        const Box foot{b.x, b.y + 92, b.w, 16}; if (chosen) fill(g, foot, s.accent);
        const std::wstring key = host.padKey(i); const float keyW = key.empty() ? 0 : 18;
        const std::wstring left = std::wstring(1, L'A' + bank) + std::to_wstring(i + 1) + L"  " + noteName((int)p.fx.note); const float leftW = std::ceil(type::width(left, type::Small, chosen) * type::kSpare), room = foot.w - keyW - leftW - 14;
        text(g, left, {foot.x + 4, foot.y, leftW, foot.h}, type::Small, chosen ? s.onAccent : s.quiet, StringAlignmentNear, chosen ? FontStyleBold : FontStyleRegular);
        std::wstring right; if (const int o = (int)p.fx.output; o && host.outputs() > 1) right = (host.insideFL() ? L"+" : L"Out ") + std::to_wstring(o);
        else if ((int)std::lround(p.layer[0].model) != Hit && showsNote(p)) { static const wchar_t* const in[] = {L"in C", L"in C#", L"in D", L"in D#", L"in E", L"in F", L"in F#", L"in G", L"in G#", L"in A", L"in A#", L"in B"}; if (const float at = noteOfPad(d.kit, p); at >= 0) right = in[(int)std::lround(at) % 12]; } // 1.1.0: where Key has moved it to
        if (p.fx.mute > .5f || p.fx.solo > .5f) { const std::wstring way = p.fx.mute > .5f ? L"Mute" : L"Solo", both = right.empty() ? way : right + L"  " + way; right = type::width(both, type::Small, true) * type::kSpare <= room ? both : way; } // 1.0.15: "Out 3  Mute" had less room than it needs, and was cut off in a letter
        if (!right.empty()) text(g, right, {foot.x + foot.w - 4 - keyW - room, foot.y, room, foot.h}, type::Small, chosen ? s.onAccent : s.words, StringAlignmentFar, FontStyleBold);
        if (!key.empty()) { const Box kb{b.x + b.w - 17, foot.y + 1, 14, 14}; fill(g, kb, chosen ? s.onAccent : s.control); text(g, key, kb, type::Small, chosen ? s.accent : s.words, StringAlignmentCenter, FontStyleBold); } /* 1.0.10: the computer key that plays it, in the standalone */
        if (drop) frame(g, b, s.words, 2);
    }

    // ---------- the window's parts (1.0.13) ----------
    // The rink under the pads, in one quiet tone, its lines in the gaps between the stickers: the boards, the centre line, the two blue lines, the spots.
    void rink(Graphics& g) {
        const Skin& s = skin(); const Box r{8, 72, 472, 472}; if (!inDamage(r)) return;
        { GraphicsPath p; rounded(p, {r.x + 1, r.y + 1, r.w - 2, r.h - 2}, 28); Pen boards(s.rink, 2); g.DrawPath(&boards, &p); }
        const float gx[3] = {kPadX + kPadSize + kPadGap / 2, kPadX + 2 * kPadSize + 1.5f * kPadGap, kPadX + 3 * kPadSize + 2.5f * kPadGap}, gy[3] = {kPadY + kPadSize + kPadGap / 2, kPadY + 2 * kPadSize + 1.5f * kPadGap, kPadY + 3 * kPadSize + 2.5f * kPadGap};
        SolidBrush line(s.rink); g.FillRectangle(&line, gx[1] - 2, r.y + 2, 4.f, r.h - 4); for (int i : {0, 2}) g.FillRectangle(&line, gx[i] - 1.5f, r.y + 2, 3.f, r.h - 4);
        g.FillEllipse(&line, gx[1] - 5, gy[1] - 5, 10.f, 10.f); for (int i : {0, 2}) for (int j : {0, 2}) g.FillEllipse(&line, gx[i] - 5, gy[j] - 5, 10.f, 10.f); // the spots
    }
    // The name on a sticker of its own, yellow with black letters, as the stickers on the sheet are made. The letters are outlines, not a font.
    void nameSticker(Graphics& g) {
        const Skin& s = skin(); const float cap = 20, x = 30, y = 42; const Box b{x - 12, y - cap - 8, nbmark::kWidth * cap + 24, cap + 16}; if (!inDamage({b.x - 4, b.y - 4, b.w + 11, b.h + 12})) return;
        if (s.lift.GetA()) { GraphicsPath o; rounded(o, {b.x + 2, b.y + 3, b.w, b.h}, 5); Pen pl(s.lift, 6); pl.SetLineJoin(LineJoinRound); SolidBrush bl(s.lift); g.DrawPath(&pl, &o); g.FillPath(&bl, &o); }
        GraphicsPath p; rounded(p, b, 5); Pen edge(s.cut, 6); edge.SetLineJoin(LineJoinRound); g.DrawPath(&edge, &p); SolidBrush f(kYellow); g.FillPath(&f, &p);
        GraphicsPath m; nbmark::add(m, x, y, cap); SolidBrush ink(kBlack); g.FillPath(&ink, &m);
    }
    // 1.0.6: what never changes is drawn once and kept; a redraw copies it back under whatever changed.
    void backdrop(Graphics& g, const Skin& s) {
        fill(g, {0, 0, (float)W, (float)H}, s.ground);
        fill(g, {0, 0, (float)W, kHead}, s.band); fill(g, {0, kHead, (float)W, 2}, s.edge); // the header, and the one line under it
        fill(g, {btn[BPrev].x, btn[BPrev].y, btn[BNext].x + btn[BNext].w - btn[BPrev].x, btn[BKit].h}, s.board); // the scoreboard
        fill(g, kBand, s.well);                                   // the pad's own display hangs from the line
        fill(g, {0, kFootY, (float)W, H - kFootY}, s.well);       // the foot: the groove, and the line that says what is under the mouse
        rink(g); nameSticker(g);
    }
    // The scoreboard: the kit's name and its tempo, the kind of kit and the level in lamps under them. Click the name for the kits.
    void scoreboard(Graphics& g) {
        const Skin& s = skin();
        for (int i : {BPrev, BNext}) { const Box& b = btn[i]; if (!inDamage(b)) continue; const bool hot = hover == 2000 + i; if (hot) fill(g, b, s.controlHot); text(g, i == BPrev ? L"\x2039" : L"\x203A", b, type::Lead, hot ? s.words : s.quiet); }
        const Box& k = btn[BKit]; if (!inDamage(k)) return; const bool hot = hover == 2000 + BKit; if (hot) fill(g, k, s.controlHot);
        const Box nameBox{k.x + 8, k.y + 2, k.w - 60, 22}, kindBox{k.x + 8, k.y + 26, 72, 16}, tempoBox{k.x + k.w - 52, k.y + 2, 44, 22}, bpmBox{k.x + k.w - 52, k.y + 26, 44, 16};
        if (inDamage(nameBox)) { const std::wstring whole = upper(toWide(d.kit.name)); float size = type::Lead; for (float z : {type::Title, type::Body}) if (type::width(whole, size, true) * type::kSpare > nameBox.w - 16) size = z; // 1.1.0: a long name gets smaller letters before it is cut
            const std::wstring name = fit(whole, size, nameBox.w - 16, true); const float nw = type::width(name, size, true);
            text(g, name, {nameBox.x, nameBox.y, nw + 4, nameBox.h}, size, s.words, StringAlignmentNear, FontStyleBold); chevron(g, nameBox.x + nw + 10, nameBox.y + 12, hot ? s.words : s.quiet); }
        if (inDamage(tempoBox)) { const int t = (int)std::lround(d.tempo()); if (t != seenTempo) seenTempo = kUnknown; text(g, std::to_wstring(t), tempoBox, type::Lead, s.words, StringAlignmentFar, FontStyleBold); }
        if (inDamage(kindBox)) text(g, d.kit.multi ? L"Multitrack" : factoryIndex() < 0 ? L"My kit" : d.kit.kind == DrumKit ? L"Drum kit" : d.kit.kind == CinemaKit ? L"Cinematic kit" : L"Percussion kit", kindBox, type::Small, s.quiet, StringAlignmentNear);
        if (inDamage(bpmBox)) text(g, L"bpm", bpmBox, type::Small, s.quiet, StringAlignmentFar);
        if (inDamage(meterBox)) { // level in lamps: all of them is the limiter's ceiling; the last one lights red while the limiter works
            const Box& m = meterBox; const float db = seenMeter > 0 ? 20 * std::log10(seenMeter) : -60, f = std::clamp((db + 48) / 47, 0.f, 1.f); const int n = 16; const float pitch = m.w / n;
            SolidBrush on(s.lamp), dark(mixColour(s.board, s.track, .6f)), warn(s.warn); for (int i = 0; i < n; ++i) g.FillRectangle(i == n - 1 ? (seenLimit < .97f ? &warn : &dark) : (i + .5f) / n <= f ? &on : &dark, m.x + i * pitch, m.y, pitch - 2, m.h); }
    }
    void tools(Graphics& g) { // undo and redo as arrows, the menu as three lines: drawn, so that no font is needed
        const Skin& s = skin();
        for (int u = 0; u < 2; ++u) { const int id = u ? BRedo : BUndo; const Box& q = btn[id]; if (!inDamage(q)) continue; const bool can = !(u ? redo : undo).empty(), hot = hover == 2000 + id && can;
            if (hot) fill(g, q, fade(s.bandWords, 40)); const Color c = can ? s.bandWords : s.bandOff;
            const float cx = q.x + q.w / 2, cy = q.y + q.h / 2 + 2, dir = u ? 1.f : -1.f; Pen arc(c, 2.2f); g.DrawArc(&arc, cx - 8, cy - 8, 16.f, 16.f, u ? 180.f : 250.f, 110.f);
            PointF t[3] = {PointF(cx + dir * 12, cy - 1), PointF(cx + dir * 4, cy - 3), PointF(cx + dir * 9, cy - 9)}; SolidBrush tip(c); g.FillPolygon(&tip, t, 3); }
        if (const Box& q = btn[BMenu]; inDamage(q)) { if (hover == 2000 + BMenu) fill(g, q, fade(s.bandWords, 40)); SolidBrush f(s.bandWords); for (int i = 0; i < 3; ++i) g.FillRectangle(&f, q.x + q.w / 2 - 8, q.y + 10 + i * 5.5f, 16.f, 2.f); }
    }
    void arrow(Graphics& g, int i, const wchar_t* glyph) { const Box& b = btn[i]; if (!inDamage(b)) return; const Skin& s = skin(); fill(g, b, hover == 2000 + i ? s.controlHot : s.control); text(g, glyph, b, type::Lead, s.words); }
    void banks(Graphics& g) {
        const Skin& s = skin();
        for (int b = 0; b < kBanks; ++b) { const Box& q = btn[BBank + b]; if (!inDamage(q)) continue; bool some = false, hit = false; for (int i = 0; i < kPadsPerBank; ++i) { some |= !d.kit.pad[b * kPadsPerBank + i].empty(); hit |= lit[b * kPadsPerBank + i] > 0; }
            button(g, BBank + b, std::wstring(1, L'A' + b), b == bank); if (some && b != bank) { SolidBrush dot(hit ? s.lamp : s.quiet); const float z = hit ? 7.f : 5.f; g.FillEllipse(&dot, q.x + q.w - 5 - z, q.y + 4, z, z); } } // a bank with sounds has a dot; it lights for a hit there
        button(g, BSendAll, host.insideFL() ? L"Pads to mixer tracks" : L"Pads to outputs");
    }
    // The pad's display: its name, the switches this page has for it, and the picture of its hit.
    void padBand(Graphics& g) {
        const Skin& s = skin();
        if (const Box& b = btn[BName]; inDamage(b)) { if (hover == 2000 + BName) fill(g, b, s.controlHot); const bool none = pad().empty();
            text(g, std::wstring(1, L'A' + sel / kPadsPerBank) + std::to_wstring(sel % kPadsPerBank + 1), {b.x + 6, b.y, 30, b.h}, type::Body, s.quiet, StringAlignmentNear);
            left(g, none ? L"Empty pad" : toWide(pad().name), {b.x + 36, b.y, b.w - 42, b.h}, none ? s.quiet : s.words, type::Lead, none ? FontStyleRegular : FontStyleBold); }
        if (const Box& b = btn[BOut]; shown(BOut) && inDamage(b)) { const int n = (int)std::lround(pad().fx.output); fill(g, b, hover == 2000 + BOut ? s.controlHot : s.control);
            left(g, n ? outName(n) : host.insideFL() ? L"Track: Main" : L"Out: Main", {b.x + 8, b.y, b.w - 26, b.h}, s.words); chevron(g, b.x + b.w - 11, b.y + b.h / 2, s.quiet); }
        if (tab == TabSound) { for (int l = 0; l < kLayers; ++l) { button(g, BLayer + l, std::to_wstring(l + 1), l == layer); const Box& q = btn[BLayer + l]; if (inDamage(q) && pad().layer[l].on > .5f && l != layer) { SolidBrush dot(s.lamp); g.FillEllipse(&dot, q.x + q.w - 9, q.y + 4, 5.f, 5.f); } }
                               button(g, BLayerOn, sound().on > .5f ? L"Layer on" : L"Layer off", sound().on > .5f); }
        else if (tab == TabQuick || tab == TabPad) { button(g, BMute, L"Mute", pad().fx.mute > .5f); button(g, BSolo, L"Solo", pad().fx.solo > .5f); }
        if (const Box& w = waveBox; inDamage(w)) { const bool hot = hover == 3000; if (hot) fill(g, w, s.controlHot); const float mid = w.y + w.h / 2, half = w.h / 2 - 5, x0 = w.x + 6, x1 = w.x + w.w - 112;
            if (wave.empty()) { if (!pad().empty()) text(g, L"\x2026", {x0, w.y, x1 - x0, w.h}, type::Body, s.quiet); }
            else { const int cols = (int)wave.size() / 2; float top = .05f; for (float x : wave) top = std::max(top, std::fabs(x));
#ifdef _WIN32
                GraphicsPath bars(FillModeWinding); // where two columns overlap they are one shape (a Mac path fills this way already)
#else
                GraphicsPath bars;
#endif
                for (int i = 0; i < cols; ++i) { const float x = x0 + (x1 - x0) * i / cols, t = mid - wave[2 * i + 1] / top * half - .5f, b = mid - wave[2 * i] / top * half + .5f; const PointF q[4] = {PointF(x - .5f, t), PointF(x + .5f, t), PointF(x + .5f, b), PointF(x - .5f, b)}; bars.AddPolygon(q, 4); }
                SolidBrush ink(hot ? s.words : s.quiet); g.FillPath(&ink, &bars); /* 1.0.13: each column a bar one pixel wide, as the line it was, all filled at once: much cheaper than a line per column */
                char t[24]; std::snprintf(t, sizeof t, "%.2f s", waveSeconds); text(g, toWide(t), {x1, w.y + 3, w.x + w.w - 8 - x1, 18}, type::Body, s.words, StringAlignmentFar);
                text(g, L"drag out as WAV", {x1, w.y + 20, w.x + w.w - 8 - x1, 16}, type::Small, s.quiet, StringAlignmentFar); } }
    }
    // A few lines of quiet words in a row's free space, broken at spaces to fit.
    void para(Graphics& g, const std::wstring& t, const Box& b) {
        if (!inDamage(b)) return; const Skin& s = skin(); std::wstring line; float y = b.y;
        auto flush = [&] { text(g, line, {b.x, y, b.w, 18}, type::Body, s.quiet, StringAlignmentNear); y += 18; line.clear(); };
        for (size_t i = 0; i < t.size();) { size_t j = t.find(L' ', i); if (j == std::wstring::npos) j = t.size(); const std::wstring w = t.substr(i, j - i);
            if (!line.empty() && type::width(line + L" " + w, type::Body) * type::kSpare > b.w) flush(); line += (line.empty() ? L"" : L" ") + w; i = j + 1; }
        if (!line.empty()) flush();
    }
    Box freeSpace(int row, int knobs) const { return {kPageX + knobs * kCol + 12, kPageY + 24 + row * kRow + 6, kPageW - knobs * kCol - 12, 76}; } // right of a row's knobs
    void page(Graphics& g) {
        const Skin& s = skin(); const float x = kPageX, w = kPageW, y0 = kPageY, y1 = kPageY + kRow, y2 = kPageY + 2 * kRow;
        if (tab == TabQuick) {
            title(g, L"Pad", x, y0, w, L"Every detail is on Sound and Pad"); title(g, L"Character", x, y1, w, hitPage ? L"How the hit is played" : L"On every layer of the pad"); title(g, L"FX", x, y2, 280, L"The whole kit");
            const int fx = d.kit.fxIndex(); for (int i = 0; i < kFxStates; ++i) button(g, BFx + i, i == 3 && d.kit.room == 2 ? L"Huge" : toWide(kFxNames[i]), fx == i);
            if (const Box say = fxSay(); inDamage(say)) { static const wchar_t* const what[kFxStates][2] = {{L"Dry: no reverb or echo,", L"ready for your own effects"}, {L"Room: a short natural", L"room with light glue"}, {L"Mix: a finished, dry mix,", L"with light glue and tape"}, {L"Big: a large space,", L"longer echo, more glue"}};
                static const wchar_t* const huge[2] = {L"Huge: a great hall that", L"opens up after each hit"}; // 1.1.0
                const int i = d.kit.fxIndex(); const wchar_t* const* say2 = i == 3 && d.kit.room == 2 ? huge : what[i]; text(g, say2[0], {say.x, say.y, say.w, 18}, type::Body, s.quiet, StringAlignmentNear); text(g, say2[1], {say.x, say.y + 18, say.w, 18}, type::Body, s.quiet, StringAlignmentNear); }
        } else if (tab == TabSound) {
            const bool off = sound().on < .5f; title(g, L"Model and pitch", x, y0, w, off ? (pad().empty() ? L"An empty pad: switch Layer on, or paste a pad" : L"This layer is off") : L"Each layer plays in its own Vel range", off);
            title(g, L"Strike and level", x, y1, w - 2 * kCurveW); title(g, L"Noise and velocity", x, y2, w);
        } else if (tab == TabPad) {
            title(g, L"Level and sends", x, y0, w, L"The pad's own effects and where it goes"); title(g, L"Filter and shape", x, y1, w); title(g, L"EQ, choke and note", x, y2, w);
        } else if (tab == TabMaster) {
            title(g, L"Reverb bus", x, y0, w); title(g, L"Delay bus", x, y1, w); title(g, L"Main output", x, y2, w);
            para(g, L"Pads send here with the Reverb knob on their Pad tab.", {btn[BHall].x, kPageY + 26, kPageW - 4 * kCol - 12, 40}); button(g, BHall, L"The great hall", d.kit.room == 2); para(g, L"Pads send here with the Delay knob on their Pad tab.", freeSpace(1, 5));
        } else if (tab == TabTouch) { // 1.0.11 (Eetu's brief): the whole kit's touch, 50 % as made
            title(g, L"Brushes and toms", x, y0, w); title(g, L"Grooves", x, y1, w); title(g, L"Tuning", x, y2, w, L"Each group of pads is set on the Pad tab. Cymbals stay as made");
            if (const Box& q = btn[BLower]; inDamage({q.x - 6, q.y, kCol, 60})) { const int low = d.kit.lower; button(g, BLower, low < 0 ? L"Off" : std::wstring(1, L'A' + low / kPadsPerBank) + std::to_wstring(low % kPadsPerBank + 1), low >= 0); text(g, L"Low keys", {q.x - 6, q.y + 34, kCol, 18}, type::Body, s.quiet); }
            para(g, L"Every brush sweep and every tom in the kit. 50 % is the kit as made.", freeSpace(0, 4));
            para(g, L"How far the playing drifts, in time and from side to side, and how loud the ghost strokes are. The piano roll gets it too.", freeSpace(1, 2));
        } else if (tab == TabFlair) { // 1.0.5 (Eetu): fills, variations, hits and pauses for the groove, each with how often, how long, where and how much
            button(g, BFlairOn, d.flair.on ? L"Flair on" : L"Flair off", d.flair.on != 0); button(g, BFlairRoll, L"Roll again");
            if (const Box b{btn[BFlairRoll].x + btn[BFlairRoll].w + 12, y0, x + w - btn[BFlairRoll].x - btn[BFlairRoll].w - 12, 28}; inDamage(b)) text(g, L"Makes the groove an eight-bar part of its own", b, type::Body, s.quiet, StringAlignmentFar);
            static const wchar_t* const head[4] = {L"How often", L"How long", L"Where", L"Amount"}; static const wchar_t* const row[4] = {L"Fills", L"Variations", L"Hits", L"Pauses"};
            for (int c = 0; c < 4; ++c) { const Box& q = btn[BFlairCell + c]; const Box h{q.x, q.y - 24, q.w, 18}; if (inDamage(h)) text(g, head[c], h, type::Body, s.quiet); }
            for (int r = 0; r < 4; ++r) { const Box l{x, btn[BFlairCell + r * 4].y, 104, 36}; const bool on = d.flair.on && d.flair.part[r].every; if (inDamage(l)) text(g, row[r], l, type::Title, on ? s.words : s.quiet, StringAlignmentNear, FontStyleBold);
                for (int c = 0; c < 4; ++c) button(g, BFlairCell + r * 4 + c, flairLabel(r * 4 + c), c == 0 && on); }
            static const wchar_t* const line[4] = {L"Fills: a run on the snare and toms. From 50 % a crash follows on the next bar.", L"Variations: hits moved, dropped or accented. Hits: quiet extra notes.", L"Pauses: the groove drops out. At 100 % everything, below that a few hits stay.", L"Click a box for the next choice, right-click for the one before. Roll again deals a new version."};
            const float ny = btn[BFlairLast].y + btn[BFlairLast].h + 20; for (int i = 0; i < 4; ++i) { const Box b{x, ny + i * 20.f, w, 18}; if (inDamage(b)) text(g, line[i], b, type::Body, s.quiet, StringAlignmentNear); }
        }
    }
    // The foot: play, the groove and its pattern, and the line that says what is under the mouse.
    bool going() const { return d.grooveAt >= 0 || d.grooveOn; }
    static int stepOf(float at) { return at < 0 ? -1 : (int)(at * 2); } // where the line in the pattern stands: it moves by halves of a sixteenth
    void foot(Graphics& g) {
        const Skin& s = skin(); const bool going = this->going();
        if (const Box& q = btn[BGPlay]; inDamage(q)) { if ((int)going != seenGoing) seenGoing = kUnknown; button(g, BGPlay, L"", going); SolidBrush ink(going ? s.onAccent : s.words); const float cx = q.x + q.w / 2, cy = q.y + q.h / 2;
            if (going) g.FillRectangle(&ink, cx - 5, cy - 5, 10.f, 10.f); else { PointF t[3] = {PointF(cx - 4, cy - 7), PointF(cx + 7, cy), PointF(cx - 4, cy + 7)}; g.FillPolygon(&ink, t, 3); } }
        arrow(g, BGPrev, L"\x2039"); arrow(g, BGNext, L"\x203A");
        if (shown(BGRoll)) button(g, BGRoll, L"To piano roll");
        if (shown(BGSong)) button(g, BGSong, L"With song", d.follow.load()); else if (inDamage(btn[BGSong])) text(g, L"Space plays", btn[BGSong], type::Small, s.quiet);
        if (const Box& q = btn[BGroove]; inDamage(q)) { fill(g, q, hover == 2000 + BGroove ? s.controlHot : s.control); const bool some = d.groove.count > 0;
            const std::wstring name = some ? toWide(d.groove.name) : L"No groove", bpm = grooveTempo(); float tw = some ? type::width(bpm, type::Small) + 8 : 0;
            if (type::width(name, type::Body) * type::kSpare > q.w - 28 - tw) tw = 0; // a long name has the room, and its tempo is on the hint line
            left(g, name, {q.x + 8, q.y, q.w - 28 - tw, q.h}, some ? s.words : s.quiet);
            if (tw > 0) text(g, bpm, {q.x + q.w - 22 - tw, q.y, tw, q.h}, type::Small, s.quiet, StringAlignmentFar);
            chevron(g, q.x + q.w - 12, q.y + q.h / 2, s.quiet); }
        if (const Box& q = grooveBox; inDamage(q)) { // the pattern: a row for each pad it plays, a column for each sixteenth
            const float at = d.grooveAt; if (stepOf(at) != seenStep || d.written != seenGroove) seenStep = kUnknown;
            fill(g, q, hover == 3001 ? s.controlHot : s.control); const nb::Pattern& p = d.groove; // a field like the groove's name beside it: it can be dragged out
            if (!p.count) text(g, L"Grooves: drum patterns for every kit. Click to pick one.", q, type::Body, s.quiet);
            else { int rows[kPads], n = 0; bool used[kPads] = {}; for (int i = 0; i < p.count; ++i) used[p.hit[i].pad % kPads] = true; for (int i = 0; i < kPads; ++i) rows[i] = used[i] ? n++ : -1;
                const float x0 = q.x + 6, w = q.w - 12, cw = w / p.steps, y0 = q.y + 4, rh = (q.h - 8) / std::max(n, 4);
                SolidBrush bar(s.rule); for (int b = 4; b < p.steps; b += 4) g.FillRectangle(&bar, x0 + b * cw - .5f, b % 16 ? q.y + q.h - 7 : q.y + 3, 1.f, b % 16 ? 4.f : q.h - 6);
                for (int i = 0; i < p.count; ++i) { const GrooveHit& h = p.hit[i]; SolidBrush dot(at >= 0 && (int)at == h.step ? s.lamp : mixColour(s.control, s.words, .35f + .65f * std::clamp(h.vel, 0.f, 1.f))); /* soft hits faint, accents bright */ const float x = std::min(x0 + h.at * cw + 1, q.x + q.w - 3); g.FillRectangle(&dot, x, y0 + (n - 1 - rows[h.pad % kPads]) * rh, std::min(std::max(2.f, cw - 2), q.x + q.w - 1 - x), std::max(1.5f, rh - 1)); /* 1.0.15: a late last hit ends with the field; it stood out of it, and stayed there when another groove came */ }
                if (at >= 0) { SolidBrush head(s.lamp); g.FillRectangle(&head, x0 + at * cw, q.y + 2, 1.5f, q.h - 4); } }
        }
        if (inDamage(hintBox)) { if (hover >= 0 && hover < (int)ctls.size()) shows(hover); const std::wstring t = hintText(); const size_t nl = t.find(L'\n'); left(g, t.substr(0, nl), {hintBox.x, hintBox.y + 4, hintBox.w, 20}, s.words);
            if (nl != std::wstring::npos) left(g, t.substr(nl + 1), {hintBox.x, hintBox.y + 24, hintBox.w, 20}, s.quiet); }
    }
    std::wstring grooveTempo() const { char t[24]; std::snprintf(t, sizeof t, "%d bpm%s", (int)std::lround(d.groove.bpm), d.gSpeed == 0 ? " /2" : d.gSpeed == 2 ? " x2" : ""); return toWide(t); }
    std::wstring hintOf(int c) { // one line on what the control under the mouse does
        const Ctl& k = ctls[c]; const int m = std::clamp((int)std::lround(sound().model), 0, kNumModels - 1);
        if (k.of == OfAggro) return L"The whole kit: 50 as made, down mellow, up driven and clipped.";
        if (const auto* b = ownKnob(c)) return b->hint;
        if (k.of == OfEvery) switch (k.field) {
            case 5: return L"The drum's own tone: the boom of a kick, the ring of a tom.";
            case 3: return L"Darker and softer to the left, brighter and harder to the right.";
            case 4: return L"The stick or beater: more click at the start of each hit.";
            case 7: return L"Drives the sound into saturation, from warm to broken.";
            case 15: return m == Hand ? kFingersHint : L"A slower start: the hit fades in instead of striking.";
            case 18: return L"Each hit a little different, as a player's are.";
        }
        if (k.of == OfSound) return k.field == 10 ? kCharHints[m] : k.field == 11 ? kSpreadHints[m] : k.field == 15 && m == Hand ? kFingersHint : k.kind == Bar ? labelOf(c) + L", " + valueText(c) + L". " + kSoundHints[k.field] : kSoundHints[k.field];
        if (k.of == OfMaster) return kMasterHints[k.field];
        if (k.of == OfTouch) return k.field < kTouch ? kTouchHints[k.field] : kTuneHints[std::min(k.field - kTouch, kTunes - 1)];
        if (k.field == 17) return host.insideFL() ? L"The mixer track this pad plays on, counted from the channel's own track." : host.outputs() > 1 ? L"The output this pad plays on." : L"The app has one output: pads play on Main.";
        if (k.field == kCharacterField && (int)std::lround(pad().layer[firstLayer()].model) == Bronze) return L"Left: more ringing metal. Right: more white noise. The splash, the length and the loudness stay.";
        if (k.field == 2) { const std::wstring note = padNote(); return kPadHints[2] + (note.empty() ? std::wstring() : L" Its note is " + note + L"."); }
        if ((k.field == 15 && d.kit.master[MRevLevel] <= 0) || (k.field == 16 && d.kit.master[MDlyLevel] <= 0)) return k.field == 15 ? L"Send to the reverb bus, whose level on the Master page is at zero." : L"Send to the delay bus, whose level on the Master page is at zero.";
        return kPadHints[k.field];
    }
    std::wstring hintText() {
        if (hover >= 0 && hover < (int)ctls.size()) { const Ctl& k = ctls[hover]; std::wstring l = k.of == OfAggro ? L"Aggro" : k.of == OfTouch ? toWide(paramName(kTouchParam + k.field)) : k.of == OfMaster ? toWide(kMasterFields[k.field].name) : (k.of == OfEvery || tab == TabQuick) && !ownKnob(hover) ? std::wstring(k.label) : k.of == OfSound && k.field >= 20 ? L"Vel range" : labelOf(hover); return l + L": " + valueText(hover) + L"\n" + hintOf(hover); }
        if (hover >= 1000 && hover < 2000) { const int i = hover - 1000; const Pad& p = d.kit.pad[bank * kPadsPerBank + i]; std::wstring id = std::wstring(1, L'A' + bank) + std::to_wstring(i + 1); // 1.0.13: the name in full, whatever the sticker could hold
            return id + (p.empty() ? std::wstring(L": an empty pad.") : L" " + toWide(p.name) + L".") + L" Click a pad to hear and select it: higher up is harder.\nDrag it onto another pad to swap them. Right-click for more."; }
        if (hover == 3000) return L"The selected pad's hit.\nDrag it out of the window to get it as a WAV file.";
        if (hover == 3001) return d.groove.count ? L"The groove, one row for each pad it plays.\nDrag it out of the window to get it as a MIDI file with this kit's notes." : L"Grooves are drum patterns for every kit.\nClick to pick one.";
        if (hover == 2000 + BGPlay) return L"Plays the groove on its own, at the song's tempo.\nClick again to stop.";
        if (hover == 2000 + BGroove || hover == 2000 + BGPrev || hover == 2000 + BGNext) return (d.groove.count ? toWide(d.groove.name) + L", " + grooveTempo() + L". Grooves in the style of each kit, with variations (Intro, Break, Fill...). This kit's own come first." // 1.0.13: the whole name, also when the field has to cut it
                                                                                                                  : std::wstring(L"Grooves: patterns in the style of each kit, each with variations (Intro, Break, Fill...). This kit's own come first.")) + L"\nSpeed, Swing and Feel at the top of the menu change how any groove is played, also in its MIDI.";
        if (hover == 2000 + BGRoll) return L"Puts the groove into the piano roll of this channel, with this kit's notes.\nWith song switches off, so the groove does not play twice.";
        if (hover == 2000 + BGSong) return L"On: the groove starts and stops with the song and keeps to its bars.\nOff: it plays only from its own Play button.";
        if (hover == 2000 + BOut) return (host.insideFL() ? L"The mixer track this pad plays on, counted from this channel's own track. Click to pick another." : L"The output this pad plays on. Click to pick another.")
                                       + std::wstring(!host.hasTrack((int)std::lround(pad().fx.output)) ? L"\nFL has no track that far after it, so the pad plays on the channel's own." : host.insideFL() ? L"\nPads to mixer tracks, under the pads, sends a whole bank at once." : L"\nPads to outputs, under the pads, sends a whole bank at once.");
        if (hover == 2000 + BSendAll) return host.insideFL() ? L"Sends pads to their own mixer tracks,\ncounted from this channel's track." : L"Sends pads to their own outputs.";
        if (hover == 2000 + BTouchTab) return L"Touch: how the kit is played. Brush pressure and sweep speed, the toms' glide and shell,\nand how the grooves' percussion leans and how loud their ghost strokes are.";
        if (hover == 2000 + BFlairTab) return L"Flair: adds fills, variations, extra hits and pauses to the groove,\nso it becomes an eight-bar part of its own. A dot shows when it is on.";
        if (hover >= 2000 + BFx && hover <= 2000 + BFxLast) return d.kit.room == 2 ? L"FX states: Dry has no reverb, echo or bus compression. Room and Mix stay close, Huge is a great hall.\nAGGRO works in all four. Knobs you turn on Master and Pad are kept in the state you are in." : L"FX states: Dry has no reverb, echo or bus compression. Mix is a finished, dry mix. Room and Big add space.\nAGGRO works in all four. Knobs you turn on Master and Pad are kept in the state you are in.";
        if (hover == 2000 + BHall) return L"The kit's reverb becomes the hall of the cinematic kits, which opens up behind a hit.\nSize, Decay, Tone and Level work in both.";
        if (hover == 2000 + BLower) return (d.kit.lower == sel ? L"The keys " : L"Click to play the selected pad on the keys ") + noteName(kLowerFirst) + L" to " + noteName(kLowerLast) + (d.kit.lower == sel ? L" play this pad as a melody. Click to switch it off.\n" : L", as a melody.\n") + L"Each key sounds the note it is named after. A pad set to one of these keys comes first.";
        if (hover == 2000 + BFlairOn) return L"Switches Flair on and off. Off, the groove plays as it was written.";
        if (hover == 2000 + BFlairRoll) return L"Deals a new version with the same settings.\nThe version you have is saved with the project and goes into the piano roll and MIDI as you hear it.";
        if (hover >= 2000 + BFlairCell && hover <= 2000 + BFlairLast) { static const wchar_t* const h[4] = {L"How often it comes: never, or in the last bar of every 1, 2, 4 or 8 bars.", L"How long it lasts: half a beat, a beat, half a bar or the whole bar.", L"Where in the bar it sits: at the start, in the middle or at the end.", L"How much it changes the groove."}; return std::wstring(h[(hover - 2000 - BFlairCell) % 4]) + L"\nClick for the next choice, right-click for the one before."; }
        if (hover == 2000 + BUndo) return L"Undo: takes back the last change to the kit, fifty steps deep.";
        if (hover == 2000 + BRedo) return L"Redo: brings back what Undo took away.";
        if (hover == 2000 + BKit) return L"Kits: 15 drum kits, 8 percussion kits, 2 cinematic ones and your own, in categories.\nMultitrack kits are the same kits, spread out on eight " + std::wstring(host.insideFL() ? L"mixer tracks" : L"outputs") + L". Drop a kit, category or sound file on the window to add it.";
        if (hover == 2000 + BName) return L"The selected pad. Click to rename it.";
        if (hover == 2000 + BPrev || hover == 2000 + BNext) return std::wstring(hover == 2000 + BPrev ? L"The kit before this one." : L"The next kit.") + L"\nUndo brings back the one you had, with everything you changed in it."; // 1.0.15: every button has a line of its own
        if (hover == 2000 + BMenu) return std::wstring(L"The menu: ") + (host.standalone() ? L"the sound output and the MIDI keyboard, " : L"") + L"Undo, the notes the pads answer to,\nevery pad as a WAV file, the look and the size of the window.";
        if (hover == 2000 + BQuick) return L"Quick: what you most often change about a pad, on knobs named for what they do.\nAGGRO and the FX states beside them are for the whole kit.";
        if (hover == 2000 + BSound) return L"Sound: how the selected pad makes its sound, layer by layer.\nEvery pad has up to four layers.";
        if (hover == 2000 + BPadTab) return L"Pad: what counts for the whole pad, all its layers together:\nlevel, pan, tuning, filter, punch, tone, its reverb and echo, its output and its note.";
        if (hover == 2000 + BMaster) return L"Master: the kit's reverb, echo, compressor, tape and volume.\nThe effects are kept in the FX state you are in.";
        if (hover == 2000 + BMute) return L"Mute: the selected pad stays silent until you click here again.";
        if (hover == 2000 + BSolo) return L"Solo: only pads with Solo on are heard.\nClick again to hear the others.";
        if (hover == 2000 + BLayerOn) return L"Switches this layer of the pad on or off.\nPick a layer with 1, 2, 3 and 4 beside it.";
        if (hover >= 2000 + BLayer && hover < 2000 + BLayer + kLayers) return L"Up to four layers for each pad, each with its own sound and velocity range.\nRight-click to copy, paste or split the velocity evenly.";
        if (hover >= 2000 + BBank && hover < 2000 + BBank + kBanks) return L"Four banks of 16 pads. Bank A plays notes " + noteName(kFirstNote) + L" to " + noteName(kFirstNote + 15) + L",\nB, C and D the next 16 notes each.";
#ifdef __APPLE__
        return L"Drag a knob up or down. Shift or Command is finer, a double-click or Option+click sets it back.\nCommand+click types a value. Bank A plays the notes from " + noteName(kFirstNote) + L" up.";
#else
        return L"Drag a knob up or down. Shift or Ctrl is finer, a double-click or Alt+click sets it back.\nCtrl+click types a value. Bank A plays the notes from " + noteName(kFirstNote) + L" up.";
#endif
    }
    void tidyDamage() { // many small changes at once cost more than one larger one
        if (all || damage.size() < 2) return;
        Box u = damage[0]; float sum = 0; for (const Box& k : damage) { const float x1 = std::max(u.x + u.w, k.x + k.w), y1 = std::max(u.y + u.h, k.y + k.h); u.x = std::min(u.x, k.x); u.y = std::min(u.y, k.y); u.w = x1 - u.x; u.h = y1 - u.y; sum += k.w * k.h; }
        const float ua = u.w * u.h, whole = (float)W * H;
        if (ua < 1.5f * sum || damage.size() > 6) { if (ua > (damage.size() > 6 ? .6f : .85f) * whole) { all = true; damage.clear(); } else damage = {u}; return; }
        // 1.0.13: the pieces are drawn one by one, each clipped to a plain rectangle (much cheaper than one clip of many), so pieces that overlap or touch become one: no place is drawn twice
        auto touching = [](const Box& a, const Box& b) { return a.x < b.x + b.w + 2 && b.x < a.x + a.w + 2 && a.y < b.y + b.h + 2 && b.y < a.y + a.h + 2; };
        for (bool merged = true; merged;) { merged = false;
            for (size_t i = 0; i < damage.size() && !merged; ++i) for (size_t j = i + 1; j < damage.size(); ++j) if (touching(damage[i], damage[j])) {
                Box& a = damage[i]; const Box& b = damage[j]; const float x1 = std::max(a.x + a.w, b.x + b.w), y1 = std::max(a.y + a.h, b.y + b.h); a.x = std::min(a.x, b.x); a.y = std::min(a.y, b.y); a.w = x1 - a.x; a.h = y1 - a.y;
                damage.erase(damage.begin() + j); merged = true; break; } }
    }
    std::vector<Area> paint(Graphics& g, bool fresh) { // what has changed, into a picture that is kept
        if (fresh) { all = true; damage.clear(); }
        if (!all && damage.empty()) return {};
        tidyDamage(); std::vector<Area> drawn; if (all) drawn.push_back({0, 0, width(), height()}); else for (const Box& k : damage) drawn.push_back(device(k));
        draw(g); all = false; damage.clear(); asked = 0; return drawn;
    }
    // 1.0.15: a Mac keeps the picture itself, remembers all that it was asked for, and lets nothing through beside it. So everything in the part that it wants now is drawn, and only what it was not asked for yet stays on
    // the list. Until then all of the window was drawn there for every move of the level meter.
    void paintPart(Graphics& g, const Area& a) {
        const float s = scale(); std::vector<Box> later(damage.begin() + (std::ptrdiff_t)asked, damage.end());
        all = false; damage.assign(1, {a.x / s, a.y / s, a.w / s, a.h / s}); draw(g); damage.swap(later); asked = 0;
    }
    void draw(Graphics& g) { // what is in `damage`, or everything
        if (!face) face.open();
        const Skin& s = skin();
#ifdef _WIN32
        { const int bw = width(), bh = height();
          if (!back || backSkin != gSkin || backW != bw || backH != bh) { back = std::make_unique<Bitmap>(bw, bh, PixelFormat32bppPARGB); backSkin = gSkin; backW = bw; backH = bh; Graphics bg(back.get());
              bg.SetSmoothingMode(SmoothingModeAntiAlias); bg.SetPixelOffsetMode(PixelOffsetModeHalf); bg.SetTextRenderingHint(TextRenderingHintAntiAlias); bg.ScaleTransform(scale(), scale());
              const bool was = all; all = true; backdrop(bg, s); all = was; }
          g.SetCompositingMode(CompositingModeSourceCopy); g.SetInterpolationMode(InterpolationModeNearestNeighbor); g.SetPixelOffsetMode(PixelOffsetModeNone);
          if (all) g.DrawImage(back.get(), Rect(0, 0, bw, bh), 0, 0, bw, bh, UnitPixel); else for (const Box& k : damage) { const Area a = device(k); if (a.w > 0 && a.h > 0) g.DrawImage(back.get(), Rect(a.x, a.y, a.w, a.h), a.x, a.y, a.w, a.h, UnitPixel); }
          g.SetCompositingMode(CompositingModeSourceOver); }
#endif
        g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(scale(), scale());
#ifdef _WIN32
        if (!all) { const float sc = scale(); const std::vector<Box> pieces = damage; for (const Box& k : pieces) { const Area c = device(k); g.SetClip(RectF(c.x / sc, c.y / sc, c.w / sc, c.h / sc)); damage = {k}; parts(g); } g.ResetClip(); } else parts(g);
#else
        backdrop(g, s); parts(g);
#endif
    }
    void parts(Graphics& g) { // everything over the backdrop; each part draws only where it meets the damage
        scoreboard(g); tools(g);
        tabWord(g, BQuick, L"Quick", tab == TabQuick); tabWord(g, BSound, L"Sound", tab == TabSound); tabWord(g, BPadTab, L"Pad", tab == TabPad);
        tabWord(g, BMaster, L"Master", tab == TabMaster); tabWord(g, BTouchTab, L"Touch", tab == TabTouch); tabWord(g, BFlairTab, L"Flair", tab == TabFlair, d.flair.on && tab != TabFlair);
        for (int i = 0; i < kPadsPerBank; ++i) drawPad(g, i);
        banks(g); padBand(g); page(g);
        for (size_t c = 0; c < ctls.size(); ++c) knob(g, (int)c);
        foot(g);
    }

    DrumHost& host; Drums& d; std::unique_ptr<PanelWindow> win; Typeface face;
#ifdef _WIN32
    std::map<int, std::unique_ptr<Font>> fonts; std::unique_ptr<StringFormat> formats[3];
#endif
    std::vector<Ctl> ctls; Box btn[kNumBtns] = {}, meterBox{}, hintBox{}, waveBox{}, grooveBox{}; int seenStep = kUnknown, seenGroove = -1, seenTempo = kUnknown, seenGoing = kUnknown; bool grabGroove = false;
    int tab = TabQuick, bank = 0, sel = 0, layer = 0, hover = -1, grab = -1, waits = -1, grabPad = -1, dropPad = -1, typeCtl = -1, seenRevision = -1; Typing typing = NoTyping; std::wstring typeWas;
    std::vector<float> seenValue; std::vector<Kit> undo, redo; Kit held, seen; std::vector<uint8_t> heldImage, pendingImage; int undoTick = 0; uint32_t turnedAt[kNumParams] = {}, handAt = 0; /* when a knob that the host knows, and anything at all, was last changed here */
    float grabAt = 0, lastY = 0, lastX = 0, downX = 0, downY = 0, lit[kPads] = {}, seenMeter = 0, seenLimit = 1, waveSeconds = 0, wheelRest = 0; int wheelOn = -1; uint32_t wheelAt = 0; bool moved = false, grabWave = false, waveDirty = true; uint32_t waveAt = 0;
    std::vector<float> wave; int ring = -1; /* the layer whose note the pad sounds at */ static inline Pad clip; static inline Sound layerClip; static inline bool haveClip = false, haveLayer = false; // 1.0.15: one clipboard for every window, so a pad copied in one NiilBongo can be pasted into another
    bool all = true; std::vector<Box> damage; size_t asked = 0; // how many of them the system knows of
#ifdef _WIN32
    std::unique_ptr<Bitmap> back; int backSkin = -1, backW = 0, backH = 0;
#endif
};

DrumPanel* DrumPanel::create(void* parent, DrumHost& host) { return new DrumPanelImpl(parent, host); }
