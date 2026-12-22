// NiilBongo's window: sixteen sticker pads on the left, the selected pad's sound, its effects, or the master
// section on the right. The look takes after supporter stickers on a lamp post: bold shapes, green, yellow, black
// and white. All of it is drawn here as plain shapes and letters; no club's or group's mark is reproduced.
#include "DrumPanel.h"
#include <cwchar>
#include <cwctype>
#include <map>
#ifdef _WIN32
#include <windows.h>
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#else
#include "../../ui/MacGdi.h" // the same drawing calls, on top of AppKit
#endif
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

// ---- the three looks
struct Sticker { Color fill, ink; };
struct Skin {
    const wchar_t* name;
    Color top, bottom;        // the wall behind everything
    Color head, headText;     // the band along the top
    Color panel, line;        // the right-hand page and outlines
    Color text, soft, accent, onAccent;
    Color track, knob;        // the empty part of a knob, and its cap
    Color rim;                // the die-cut edge around every sticker
    int dim;                  // how much the stickers are darkened, 0..255
    Color well;               // the square a sticker sits on
};
static const Skin kSkins[] = {
    {L"Classic", {255, 62, 66, 69}, {255, 38, 41, 43}, {255, 0, 104, 56}, {255, 255, 255, 255}, {255, 28, 31, 32}, {255, 84, 90, 92},
     {255, 244, 246, 244}, {255, 168, 176, 172}, {255, 255, 208, 0}, {255, 16, 18, 17}, {255, 72, 78, 80}, {255, 46, 50, 52}, {255, 250, 250, 246}, 0, {104, 28, 31, 32}},
    {L"Light", {255, 244, 243, 236}, {255, 226, 225, 215}, {255, 255, 255, 255}, {255, 0, 104, 56}, {255, 255, 255, 252}, {255, 196, 198, 188},
     {255, 22, 28, 24}, {255, 96, 106, 100}, {255, 0, 122, 64}, {255, 255, 255, 255}, {255, 208, 210, 200}, {255, 248, 248, 244}, {255, 255, 255, 255}, 0, {120, 200, 203, 192}},
    {L"Dark", {255, 18, 19, 20}, {255, 8, 9, 9}, {255, 24, 27, 26}, {255, 255, 208, 0}, {255, 24, 26, 26}, {255, 58, 64, 62},
     {255, 230, 234, 230}, {255, 132, 142, 137}, {255, 255, 208, 0}, {255, 16, 18, 17}, {255, 54, 60, 58}, {255, 36, 40, 39}, {255, 214, 216, 210}, 46, {110, 24, 26, 26}},
};
static constexpr int kNumSkins = 3;
static const Sticker kStickers[] = {
    {{255, 0, 122, 64}, {255, 255, 255, 255}}, {{255, 255, 208, 0}, {255, 18, 20, 19}}, {{255, 250, 250, 246}, {255, 0, 104, 56}},
    {{255, 18, 20, 19}, {255, 255, 208, 0}}, {{255, 0, 104, 56}, {255, 255, 208, 0}}, {{255, 255, 208, 0}, {255, 0, 96, 52}}, {{255, 250, 250, 246}, {255, 18, 20, 19}}};
static int gSkin = -1; // shared by every open window
static const Skin& skin() { if (gSkin < 0) gSkin = std::clamp(platform::setting("Skin", 0), 0, kNumSkins - 1); return kSkins[gSkin]; }
static Color shade(Color c, int dim) { return Color(c.GetA(), c.GetR() * (255 - dim) / 255, c.GetG() * (255 - dim) / 255, c.GetB() * (255 - dim) / 255); }
static Color fade(Color c, int alpha) { return Color(alpha, c.GetR(), c.GetG(), c.GetB()); }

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
static uint32_t hashOf(const char* s) { uint32_t h = 2166136261u; for (; *s; ++s) h = (h ^ (uint8_t)*s) * 16777619u; return h; }

// How wide a line of capitals comes out, in ems of the bold face. The drawing calls shared with the Mac cannot
// measure text; a table is enough to keep a name inside its sticker.
static float capsWidth(const std::wstring& s) {
    static const float k[26] = {.72f, .72f, .72f, .75f, .67f, .61f, .78f, .76f, .33f, .56f, .72f, .61f, .95f, .78f, .79f, .67f, .79f, .72f, .67f, .62f, .73f, .69f, .99f, .69f, .67f, .62f};
    float w = 0; for (wchar_t c : s) w += c >= L'A' && c <= L'Z' ? k[c - L'A'] : c == L' ' ? .28f : c >= L'0' && c <= L'9' ? .6f : .72f;
    return w;
}

// What each control does, for the line at the bottom left
static const wchar_t* const kSoundHints[Sound::kCount] = {
    L"How the body is made: analog style, FM, metal, or a modelled skin, plate, bar, bell, tube, string or cymbal.", L"The pitch the body settles on. For a cymbal: its size, smaller to the right.", L"How long the body rings.",
    L"Brightness: more overtones and a harder strike to the right.", L"The click at the very start of the hit.", L"Level of the body, the pitched part.",
    L"Level of the noise: snare wires, hat sizzle, claps, breath.", L"Warm overdrive inside the sound.", L"How far above its tune the hit starts before it falls.", L"How fast the pitch falls.", L"", L"",
    L"How long the noise lasts.", L"Low, band or high noise, the bursts of a clap, a brush on the head (Sweep: a stroke that swells and moves), or a shaker's beads.", L"Sharpness of the noise filter.", L"Fade-in time: zero for drums, longer for swells and risers.",
    L"How much louder a harder hit is.", L"How much brighter a harder hit is.", L"Small changes from hit to hit, so repeats do not sound like a machine.", L"Level of this layer.",
    L"This layer plays for hits from this strength (0 to 127)...", L"...up to this strength.", L"", L""};
static const wchar_t* const kCharHints[kNumModels] = {
    L"From a round sine to a triangle with more edge.", L"How much the second oscillator bends the first: clean to clangy.", L"Adds ring modulation between the six oscillators: more clang.", L"From square waves to softer triangles.",
    L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.",
    L"More breath noise and a shorter ring.", L"How fast the string loses its brightness.", L"How much the highs swell in after the stick lands: a ride's ping to the left, a crash's wash to the right.",
    L"How much the drum's shell rings with the head: none to the left, a lot to the right.", L"From wood (a wood block, a clave) to metal (a cowbell, an agogo)."};
static const wchar_t* const kSpreadHints[kNumModels] = {
    L"The curve of the pitch fall: lingering to the left, dropping at once to the right.", L"The pitch of the second oscillator against the first, from half to eight times.", L"Pulls the six oscillators together or apart.", L"The distance between the two oscillators, from unison to an octave.",
    L"Where the mallet strikes: the edge to the left, the middle to the right.", L"Where the mallet strikes: the edge to the left, the middle to the right.", L"Where the mallet strikes: the end to the left, the middle to the right.", L"Where the mallet strikes: the rim to the left, the waist to the right.",
    L"Moves the breath to higher harmonics, like blowing harder.", L"Where the string is plucked: near its end to the left, the middle to the right.", L"Where the stick lands: the bell to the left, the edge to the right.",
    L"Where the stick lands: the middle of the head to the left (round), towards the edge to the right (more overtones).", L"Where the stick lands: the middle to the left (the note), the edge to the right (more overtones)."};
static const wchar_t* const kPadHints[PadFx::kCount] = {
    L"The pad's volume.", L"Left or right.", L"Tunes the whole pad, in semitones.", L"Makes the whole pad shorter or longer.", L"The pad's filter: off, low pass, band pass or high pass.", L"Where the filter works.", L"Emphasis at the cutoff.",
    L"Drive warms, Crush lowers the bit depth and sample rate, Fold wraps the wave over itself.", L"How much grit.", L"Transient shaper: more or less of the hit's start.", L"Transient shaper: more or less of its tail.",
    L"Low shelf at 110 Hz.", L"The middle band, at the frequency of the next knob.", L"Centre of the middle band.", L"High shelf at 7 kHz.", L"Send to the reverb bus.", L"Send to the delay bus.", L"",
    L"Pads in the same group cut each other, as a closed hat cuts the open one.", L"The note that plays this pad.", L"", L"", L"",
    L"Which tuning knob on the Touch tab moves this pad: Kick, Snare, Hats, Toms or Perc. None keeps it as it is."}; // 1.0.13
static const wchar_t* const kTouchHints[kTouch] = { // 1.0.11
    L"How hard the brush presses into the head: lighter and airier to the left, more head and wires to the right.", L"How fast the brush moves across the head: a slower swell to the left, a quicker, brighter sweep to the right.",
    L"How far a tom falls in pitch after the hit: none at 0, twice as far at 100.", L"How much the toms' shells ring with the head: none at 0, twice as much at 100.",
    L"How far the percussion leans ahead of the beat and drifts (8 ms and 4 ms as written): on the grid at 0.", L"How loud the grooves' ghost strokes are: gone at 0, twice as loud at 100."};
static const wchar_t* const kTuneHints[kTunes] = { // 1.0.13: up to 12 semitones either way, to the cent
    L"Tunes the kicks, 808s and subs, up to 12 semitones either way. 0 is the kit as made.", L"Tunes the snares, claps, rims and side sticks, up to 12 semitones either way. 0 is the kit as made.",
    L"Tunes the closed, pedal and open hats, up to 12 semitones either way. The cymbals keep their tuning.", L"Tunes every tom together, so they keep their intervals, up to 12 semitones either way.",
    L"Tunes the percussion (shakers, hand drums, bells, blocks), up to 12 semitones either way. 0 is the kit as made."};
static const wchar_t* const kMasterHints[kNumMaster] = {
    L"Volume of the main output.", L"The size of the room.", L"How long the reverb rings.", L"Darker or brighter reverb.", L"Level of the reverb bus.", L"Delay time, in step with the song's tempo.", L"How many repeats.",
    L"Darker or brighter repeats.", L"Level of the delay bus.", L"Repeats jump between left and right.", L"Compressor on the main output: tighter and denser.", L"Lets more of each hit's start through the compressor.",
    L"Tape saturation: rounds the peaks and thickens the lows.", L"Slow, gentle compression that holds the kit together.", L"Keeps the main output below full scale.", L"How much the playing strength matters, for the whole kit."};

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class DrumPanelImpl : public DrumPanel, public PanelEvents {
    enum Tab { TabSound, TabPad, TabMaster, TabQuick, TabFlair, TabTouch };
    enum Target { OfSound, OfPad, OfMaster, OfEvery, OfAggro, OfTouch }; // OfEvery: a Sound field on every layer of the pad at once (the Quick tab). OfTouch: a host parameter from kTouchParam on (the Touch knobs, then the tuning knobs)
    enum Kind { Knob, Switch, Number };
    struct Ctl { Target of; int field; Box b; const wchar_t* label; Kind kind = Knob; Box cell{}; }; // b: where the mouse takes it, cell: everything it draws
    enum Btn { BKit, BPrev, BNext, BMenu, BBank, BSound = BBank + kBanks, BPadTab, BMaster, BLayer, BLayerOn = BLayer + kLayers, BMute, BSolo, BSendAll, BName, BGPlay, BGPrev, BGroove, BGNext, BGSong, BGRoll, BQuick, BUndo, BRedo, BFlairTab, BFlairOn, BFlairRoll, BFlairCell, BFlairLast = BFlairCell + 15, BFx, BFxLast = BFx + kFxStates - 1, BTouchTab, kNumBtns }; /* 1.0.5: the Flair page, four parts by four settings */
    enum Typing { NoTyping, PadName, KitName, Value, CategoryName, SoundName };

public:
    DrumPanelImpl(void* parent, DrumHost& h) : host(h), d(h.drums()) { layout(); win = PanelWindow::open(parent, width(), height(), *this); }
    void* window() const override { return win->native(); }
    void destroy() override {
        endTyping(false);
#ifdef _WIN32
        fonts.clear(); for (auto& f : formats) f.reset();
#endif
        family.reset(); win.reset(); delete this;
    }
    int bankShown() const override { return bank; }
    void moveBank(int by) override { press(BBank + ((bank + by) % kBanks + kBanks) % kBanks); }
    void moveKit(int by) override { if (by) press(by > 0 ? BNext : BPrev); }
    void redraw() override { dirty(); }

    // ---------- events ----------
    void onTimer() override {
        for (int w = 0; w < 2; ++w) { const uint32_t bits = d.hit[w].exchange(0); for (int b = 0; b < 32; ++b) if (bits >> b & 1) lit[w * 32 + b] = 1; }
        for (int i = 0; i < kPadsPerBank; ++i) { float& l = lit[bank * kPadsPerBank + i]; if (l > 0) { hurt(padBox(i)); l = l < .06f ? 0 : l * .78f; } }
        for (int i = 0; i < kPads; ++i) if (i / kPadsPerBank != bank && lit[i] > 0) { lit[i] = lit[i] < .06f ? 0 : lit[i] * .78f; hurt(btn[BBank + i / kPadsPerBank]); } // a hit in another bank blinks its letter
        const float m = std::max(d.outMeter[0].load(), d.outMeter[1].load()), lim = d.limiting.load(); if (std::fabs(m - seenMeter) > .003f || lim != seenLimit) { seenMeter = m; seenLimit = lim; hurt(meterBox); }
        if (d.revision != seenRevision) { seenRevision = d.revision; waveDirty = true; waveAt = 0; dirty(); }
        if (waveDirty && platform::ticks() - waveAt > 140) drawWave();
        watchUndo();
        // 1.0.3: a knob the host moves (automation, a controller, another window) follows on the screen
        if (seenValue.size() != ctls.size()) seenValue.assign(ctls.size(), 0.f);
        for (size_t c = 0; c < ctls.size(); ++c) { const float v = *value((int)c); if (v != seenValue[c]) { seenValue[c] = v; if ((int)c != grab) { hurt(ctls[c].cell); if (ctls[c].of != OfAggro && ctls[c].of != OfMaster) waveDirty = true; } } }
        if (const int f = d.kit.fxIndex(); f != seenFx) { seenFx = f; for (int i = 0; i < kFxStates; ++i) hurt(btn[BFx + i]); hurt({kPageX + 360, kPageY + 398, kPageW - 374, 82}); } /* 1.0.8: automation picks another state */
        { const float at = d.grooveAt.load(); const int step = at < 0 ? -1 : (int)(at * 2); if (step != seenStep) { if ((step < 0) != (seenStep < 0)) hurt(btn[BGPlay]); seenStep = step; hurt(grooveBox); } }
        show();
    }
    void onDown(float x, float y, bool shift, bool ctrl, bool twice) override {
        x /= scale(); y /= scale(); (void)shift;
        if (typing != NoTyping) endTyping(true);
        downX = x; downY = y; moved = false;
        if (const int c = ctlAt(x, y); c >= 0) {
            if (ctls[c].kind == Switch) { const int p = param(c); if (p >= 0) host.beginEdit(p); setReal(c, *value(c) > .5f ? 0.f : 1.f); if (p >= 0) host.endEdit(p); return; }
            if (ctrl) { typeValue(c); return; }
            if (twice) { setReal(c, defaultOf(c)); return; }
            grab = c; grabStart = toNorm(field(c), *value(c)); if (const int p = param(c); p >= 0) host.beginEdit(p); win->capture(true); return;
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
    void onMove(float x, float y, bool shift) override {
        x /= scale(); y /= scale();
        if (grab >= 0) { const SoundField& f = field(grab); const float per = f.steps ? 3.2f / std::max(1, f.steps) * 60 : 170; set(grab, std::clamp(grabStart + (downY - y) / (shift ? per * 6 : per), 0.f, 1.f)); return; }
        if (grabPad >= 0) { if (std::fabs(x - downX) + std::fabs(y - downY) > 10) { moved = true; win->cursor(PanelWindow::Move); const int over = padAt(x, y); const int to = over >= 0 ? bank * kPadsPerBank + over : -1; if (to != dropPad) { if (dropPad >= 0) hurt(padBox(dropPad % kPadsPerBank)); dropPad = to; if (to >= 0) hurt(padBox(over)); show(); } } return; }
        if (grabWave) { if (std::fabs(x - downX) + std::fabs(y - downY) > 6) { grabWave = false; win->capture(false); dragOut(); } return; }
        if (grabGroove) { if (std::fabs(x - downX) + std::fabs(y - downY) > 6) { grabGroove = false; win->capture(false); dragGroove(); } return; }
        int h = -1; if (const int c = ctlAt(x, y); c >= 0) h = c; else if (const int p = padAt(x, y); p >= 0) h = 1000 + p; else if (waveBox.has(x, y)) h = 3000; else if (grooveBox.has(x, y)) h = 3001; else for (int i = 0; i < kNumBtns; ++i) if (shown(i) && btn[i].has(x, y)) h = 2000 + i;
        if (h != hover) { hurtHover(); hover = h; hurtHover(); hurt(hintBox); win->cursor(h >= 0 && h < 1000 ? PanelWindow::Hand : h == 3000 || (h == 3001 && d.groove.count) ? PanelWindow::Move : PanelWindow::Arrow); show(); }
    }
    void onUp() override {
        win->capture(false);
        if (grab >= 0) { if (const int p = param(grab); p >= 0) host.endEdit(p); grab = -1; }
        if (grabPad >= 0) { if (moved && dropPad >= 0 && dropPad != grabPad) swapPads(grabPad, dropPad); if (dropPad >= 0) hurt(padBox(dropPad % kPadsPerBank)); grabPad = dropPad = -1; win->cursor(PanelWindow::Arrow); show(); }
        grabWave = grabGroove = false;
    }
    void onLeave() override { if (hover >= 0) { hurtHover(); hover = -1; hurt(hintBox); show(); } }
    void onRight(float x, float y) override {
        x /= scale(); y /= scale();
        if (const int c = ctlAt(x, y); c >= 0) { const int p = param(c); if (p < 0 || !host.paramMenu(p, *win, (int)(x * scale()), (int)(y * scale()))) { std::vector<MenuItem> m = {{1, L"Reset to default"}, {2, L"Type a value"}}; m[1].grayed = ctls[c].kind == Switch || field(c).steps > 0; const int r = win->popup(m, (int)(x * scale()), (int)(y * scale())); if (r == 1) setReal(c, defaultOf(c)); else if (r == 2) { typeValue(c); return; } } dirty(); return; }
        if (const int p = padAt(x, y); p >= 0) { select(bank * kPadsPerBank + p); padMenu((int)(x * scale()), (int)(y * scale())); return; }
        for (int c = 0; c < 16; ++c) if (tab == TabFlair && btn[BFlairCell + c].has(x, y)) { flairStep(c, -1); return; }
        for (int l = 0; l < kLayers; ++l) if (tab == TabSound && btn[BLayer + l].has(x, y)) { layer = l; layerMenu((int)(x * scale()), (int)(y * scale())); return; }
    }
    void onWheel(float x, float y, float steps, bool fine) override {
        const int c = ctlAt(x / scale(), y / scale()); if (c < 0) return;
        const SoundField& f = field(c); const int p = param(c); if (p >= 0) host.beginEdit(p);
        set(c, std::clamp(toNorm(f, *value(c)) + steps * (f.steps ? 1.f / f.steps : fine ? .004f : .02f), 0.f, 1.f)); if (p >= 0) host.endEdit(p);
    }
    void onDrop(const std::string& path) override { openFile(path, true); }
    // A kit, a whole category of kits or a pad's sound, from a file dropped on the window or picked in the menu (1.0.3)
    void openFile(const std::string& path, bool keep) {
        std::string category; std::vector<Kit> pack; Kit k; Pad snd;
        if (loadPackFile(path, category, pack)) { int n = 0; for (const Kit& one : pack) n += !install(one, category).empty(); useKit(pack[0]); win->message((std::to_wstring(n) + L" kits are now under My kits > " + toWide(category) + L".").c_str()); }
        else if (fs::u8path(path).extension() == ".niilpad") { if (loadPadFile(path, snd)) { if (keep) savePadFile(soundsFolder() + "/" + safeName(snd.name) + ".niilpad", snd); useSound(snd); } else win->message(L"This file is not a NiilBongo sound."); }
        else if (loadKitFile(path, k)) { if (keep) install(k); useKit(k); }
        else win->message(L"This file is not a NiilBongo kit, category or sound.");
    }
    void useSound(const Pad& snd) { { std::lock_guard<std::mutex> g(d.edit); putSound(pad(), snd); } host.kitChanged(); changed(); }
    void onTyped(bool accepted) override { endTyping(accepted); }
    Area onPaint(Graphics& g, bool fresh) override { return paint(g, fresh); }

private:
    // ---------- layout ----------
    static constexpr float kPadX = 20, kPadY = 76, kPadSize = 108, kPadGap = 8, kPageX = 492, kPageY = 76, kPageW = 528, kPageH = 496;
    static constexpr float kGrooveY = 584; // the groove strip, between the pads and the foot
    static constexpr float kMasterY = kPageY + 64, kMasterPitch = 150; // the master page has a caption above each of its three rows
    Box padBox(int i) const { return {kPadX + (i % 4) * (kPadSize + kPadGap), kPadY + (3 - i / 4) * (kPadSize + kPadGap), kPadSize, kPadSize}; } // pad 1 bottom left, like a drum machine
    void layout() {
        ctls.clear();
        btn[BKit] = {352, 14, 300, 34}; btn[BPrev] = {316, 14, 32, 34}; btn[BNext] = {656, 14, 32, 34}; btn[BMenu] = {W - 62.f, 14, 42, 34};
        for (int b = 0; b < kBanks; ++b) btn[BBank + b] = {kPadX + b * 46, 540, 40, 32};
        btn[BSendAll] = {kPadX + 4 * 46 + 8, 540, 456 - 4 * 46 - 8, 32};
        { const int order[6] = {BQuick, BSound, BPadTab, BMaster, BTouchTab, BFlairTab}; for (int i = 0; i < 6; ++i) btn[order[i]] = {kPageX + i * 64.f, kPageY, 62, 30}; } /* 1.0.11: Touch joined the tabs */
        btn[BName] = {kPageX + 384, kPageY, kPageW - 384, 30};
        btn[BFlairOn] = {kPageX + 12, kPageY + 46, 96, 30}; btn[BFlairRoll] = {kPageX + 114, kPageY + 46, 104, 30};
        for (int r = 0; r < 4; ++r) for (int c = 0; c < 4; ++c) btn[BFlairCell + r * 4 + c] = {kPageX + 108 + c * 104.f, kPageY + 128 + r * 54.f, 98, 38};
        for (int i = 0; i < kFxStates; ++i) btn[BFx + i] = {kPageX + 12 + (i % 2) * 74.f, kPageY + 398 + (i / 2) * 44.f, 68, 38}; /* 1.0.8: the FX states, left of AGGRO */
        for (int l = 0; l < kLayers; ++l) btn[BLayer + l] = {kPageX + 12 + l * 44, kPageY + 42, 40, 28};
        btn[BLayerOn] = {kPageX + 12 + 4 * 44 + 6, kPageY + 42, 70, 28};
        btn[BMute] = {kPageX + 12, kPageY + 42, 70, 28}; btn[BSolo] = {kPageX + 88, kPageY + 42, 70, 28};
        btn[BUndo] = {W - 62.f - 76, 14, 34, 34}; btn[BRedo] = {W - 62.f - 38, 14, 34, 34}; meterBox = {700, 14, W - 62.f - 712 - 80, 34}; /* 1.0.3: Undo and Redo beside the menu */ hintBox = {kPadX, 636, 456, 56}; waveBox = {kPageX, 636, kPageW, 56};
        btn[BGPlay] = {kPadX, kGrooveY, 44, 36}; btn[BGPrev] = {kPadX + 50, kGrooveY, 28, 36}; btn[BGroove] = {kPadX + 82, kGrooveY, 246, 36}; btn[BGNext] = {kPadX + 332, kGrooveY, 28, 36}; btn[BGSong] = {kPadX + 366, kGrooveY, 90, 36};
        grooveBox = {kPageX, kGrooveY, host.insideFL() ? kPageW - 120 : kPageW, 36}; btn[BGRoll] = {kPageX + kPageW - 114, kGrooveY, 114, 36}; // FL: the groove straight into the piano roll
        auto grid = [&](Target of, float y0, float pitch, std::initializer_list<std::pair<int, const wchar_t*>> items) { // seven to a row; -1 leaves a gap
            int i = 0;
            for (auto& it : items) {
                if (it.first >= 0) { Ctl c{of, it.first, {kPageX + 3 + (i % 7) * 75.f, y0 + (i / 7) * pitch, 72, 128}, it.second}; c.cell = c.b; ctls.push_back(c); if (field((int)ctls.size() - 1).steps == 1) ctls.back().kind = Switch; }
                ++i;
            }
        };
        if (tab == TabQuick) { // 1.0.1 (Eetu: simpler, each sound easy to tweak with knobs that say what they do): the pad's character on a few knobs
            grid(OfPad, kPageY + 82, 136, {{2, L"Pitch"}, {3, L"Length"}, {9, L"Punch"}, {10, L"Tail"}, {15, L"Room"}, {16, L"Echo"}, {0, L"Volume"}});
            Ctl ag{OfAggro, 0, {kPageX + kPageW / 2 - 80, kPageY + 352, 160, 140}, L"AGGRO"}; ag.cell = ag.b; ctls.push_back(ag); // the whole kit, from mellow to max
            grid(OfEvery, kPageY + 218, 136, {{5, L"Body"}, {3, L"Bright"}, {4, L"Snap"}, {6, L"Rattle"}, {7, L"Dirt"}, {15, L"Swell"}, {18, L"Vary"}});
        }
        else if (tab == TabSound) grid(OfSound, kPageY + 82, 136, {{0, L"Model"}, {1, L"Tune"}, {8, L"Pitch"}, {9, L"Pitch time"}, {2, L"Decay"}, {10, nullptr}, {11, nullptr},
                                            {5, L"Body"}, {4, L"Snap"}, {3, L"Tone"}, {7, L"Drive"}, {15, L"Attack"}, {19, L"Level"}, {18, L"Vary"},
                                            {6, L"Noise"}, {12, L"Noise decay"}, {13, L"Noise type"}, {14, L"Noise reso"}, {16, L"Vel level"}, {17, L"Vel tone"}, {20, L"Vel range"}});
        else if (tab == TabPad) grid(OfPad, kPageY + 82, 136, {{0, L"Level"}, {1, L"Pan"}, {2, L"Tune"}, {3, L"Decay"}, {15, L"Reverb"}, {16, L"Delay"}, {17, L"Output"},
                                             {4, L"Filter"}, {5, L"Cutoff"}, {6, L"Reso"}, {7, L"Grit"}, {8, L"Amount"}, {9, L"Punch"}, {10, L"Sustain"},
                                             {11, L"Low"}, {12, L"Mid"}, {13, L"Mid freq"}, {14, L"High"}, {18, L"Choke"}, {19, L"Note"}, {kGroupField, L"Tuning"}});
        else if (tab == TabTouch) grid(OfTouch, kMasterY, kMasterPitch, {{TPressure, L"Pressure"}, {TSweep, L"Sweep speed"}, {TGlide, L"Tom glide"}, {TShell, L"Tom shell"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr},
                                                   {THumanize, L"Humanize"}, {TGhosts, L"Ghost notes"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr}, // 1.0.11 (Eetu's brief): how the kit is played
                                                   {kTouch + TuneKick, L"Kick"}, {kTouch + TuneSnare, L"Snare"}, {kTouch + TuneHats, L"Hats"}, {kTouch + TuneToms, L"Toms"}, {kTouch + TunePerc, L"Perc"}}); // 1.0.13: and its tuning
        else if (tab == TabMaster) grid(OfMaster, kMasterY, kMasterPitch, {{MRevSize, L"Size"}, {MRevDecay, L"Decay"}, {MRevTone, L"Tone"}, {MRevLevel, L"Level"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr},
                                                     {MDlyTime, L"Time"}, {MDlyFeed, L"Feedback"}, {MDlyTone, L"Tone"}, {MDlyLevel, L"Level"}, {MDlyPing, L"Ping-pong"}, {-1, nullptr}, {-1, nullptr},
                                                     {MComp, L"Compressor"}, {MCompPunch, L"Punch"}, {MGlue, L"Glue"}, {MTape, L"Tape"}, {MLimit, L"Limiter"}, {MVelocity, L"Velocity"}, {MVolume, L"Volume"}});
        // Vel range is two numbers sharing a cell: where the layer's velocity range starts and ends
        for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].of == OfSound && ctls[i].field == 20) { Ctl& lo = ctls[i]; lo.kind = Number; lo.b = {lo.cell.x + 4, lo.cell.y + 34, 64, 26}; Ctl hi = lo; hi.field = 21; hi.label = nullptr; hi.b.y += 32; ctls.push_back(hi); break; }
    }
    bool shown(int b) const { if (b >= BFlairOn && b <= BFlairLast) return tab == TabFlair; if (b >= BFx && b <= BFxLast) return tab == TabQuick; if (b >= BLayer && b <= BLayerOn) return tab == TabSound; if (b == BMute || b == BSolo) return tab == TabPad || tab == TabQuick; if (b == BGSong) return !host.standalone(); if (b == BGRoll) return host.insideFL(); return true; } // the app has no song to follow
    int ctlAt(float x, float y) const { for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].b.has(x, y)) return (int)i; return -1; }
    int padAt(float x, float y) const { for (int i = 0; i < kPadsPerBank; ++i) if (padBox(i).has(x, y)) return i; return -1; }

    // ---------- values ----------
    Pad& pad() { return d.kit.pad[sel]; }
    Sound& sound() { return pad().layer[layer]; }
    const SoundField& field(int c) const { const Ctl& k = ctls[c]; if (k.of == OfAggro) return kAggroField; if (k.of == OfTouch) return paramField(kTouchParam + k.field); return k.of == OfSound || k.of == OfEvery ? kSoundFields[k.field] : k.of == OfPad ? kPadFields[k.field] : kMasterFields[k.field]; }
    int firstLayer() { for (int l = 0; l < kLayers; ++l) if (pad().layer[l].on > .5f) return l; return 0; } // the layer the Quick tab's knobs show
    float* value(int c) { const Ctl& k = ctls[c]; if (k.of == OfAggro) return &d.kit.aggro; if (k.of == OfTouch) return paramPtr(d.kit, kTouchParam + k.field); return k.of == OfEvery ? &pad().layer[firstLayer()].f()[k.field] : k.of == OfSound ? &sound().f()[k.field] : k.of == OfPad ? &pad().fx.f()[k.field] : &d.kit.master[k.field]; }
    int param(int c) const { // the host parameter behind a control, or -1
        const Ctl& k = ctls[c]; if (k.of == OfAggro) return kAggroParam; if (k.of == OfTouch) return kTouchParam + k.field; if (k.of == OfMaster) return k.field; if (k.of == OfSound || k.of == OfEvery) return -1;
        for (int i = 0; i < kPadParams; ++i) if (kPadParamField[i] == k.field) return kNumMaster + sel * kPadParams + i;
        return -1;
    }
    float defaultOf(int c) const { const Ctl& k = ctls[c]; if (k.of == OfTouch) return paramDefault(kTouchParam + k.field); if (k.of == OfAggro) return .5f; if (k.of == OfSound || k.of == OfEvery) return Sound().f()[k.field]; if (k.of == OfPad) return k.field == 19 ? (float)(kFirstNote + sel) : PadFx().f()[k.field]; return kMasterDefaults[k.field]; }
    void set(int c, float norm) { setReal(c, fromNorm(field(c), norm)); }
    void setReal(int c, float real) {
        const SoundField& f = field(c); real = std::clamp(real, f.lo, f.hi);
        if (ctls[c].of == OfSound) { if (ctls[c].field == 20) real = std::min(real, sound().velHi); if (ctls[c].field == 21) real = std::max(real, sound().velLo); }
        if (ctls[c].of == OfEvery) { // every layer moves by as much as the first, so the layers keep their balance
            std::lock_guard<std::mutex> g(d.edit); const float by = real - *value(c);
            for (auto& l : pad().layer) if (l.on > .5f) l.f()[ctls[c].field] = std::clamp(l.f()[ctls[c].field] + by, f.lo, f.hi);
            host.stateChanged();
        }
        else if (const int p = param(c); p >= 0) host.edit(p, toNorm(f, real)); else { *value(c) = real; host.stateChanged(); }
        if (ctls[c].of == OfSound && ctls[c].field == 0) hurt({kPageX, kPageY + 76, kPageW, 140}); // another model: Char and Spread change their names
        waveDirty = true; waveAt = platform::ticks(); hurt(ctls[c].cell); hurt(hintBox); show();
    }
    std::wstring noteName(int n) const { static const wchar_t* k[] = {L"C", L"C#", L"D", L"D#", L"E", L"F", L"F#", L"G", L"G#", L"A", L"A#", L"B"}; return std::wstring(k[n % 12]) + std::to_wstring(n / 12 - (host.insideFL() ? 0 : 2)); }
    std::wstring valueText(int c) {
        const Ctl& k = ctls[c]; const float v = *value(c); const int n = (int)std::lround(v); char t[48];
        if (k.of == OfSound) { if (k.field == 0) return toWide(kModelNames[std::clamp(n, 0, kNumModels - 1)]); if (k.field == 13) return toWide(kNoiseModeNames[std::clamp(n, 0, kNumNoiseModes - 1)]); if (k.field == 20 || k.field == 21) return std::to_wstring((int)std::lround(v * 127)); }
        if (k.of == OfPad) {
            if (k.field == 4) return toWide(kFilterNames[std::clamp(n, 0, kNumFilters - 1)]); if (k.field == 7) return toWide(kGritNames[std::clamp(n, 0, kNumGrits - 1)]);
            if (k.field == 17) return n == 0 ? L"Main" : (host.insideFL() ? L"Track +" : L"Out ") + std::to_wstring(n);
            if (k.field == 18) return n == 0 ? L"Off" : L"Group " + std::to_wstring(n); if (k.field == 19) return noteName(n); if (k.field == kGroupField) return toWide(kGroupNames[std::clamp(n, 0, (int)kTunes)]);
            if (k.field == 1) { formatParam(kNumMaster + PPan, v, t, sizeof t); return toWide(t); }
        }
        if (k.of == OfMaster || k.of == OfAggro || k.of == OfTouch) { formatParam(k.of == OfAggro ? kAggroParam : k.of == OfTouch ? kTouchParam + k.field : k.field, v, t, sizeof t); return toWide(t); }
        formatField(field(c), v, t, sizeof t); return toWide(t);
    }
    std::wstring labelOf(int c) { const Ctl& k = ctls[c]; if (k.label) return k.label; const int m = std::clamp((int)std::lround(sound().model), 0, kNumModels - 1); return k.field == 10 ? toWide(kCharNames[m]) : k.field == 11 ? toWide(kSpreadNames[m]) : L""; }

    // ---------- actions ----------
    void select(int index) {
        if (index == sel) return; hurt(padBox(sel % kPadsPerBank)); sel = index; layer = 0; hurt(padBox(sel % kPadsPerBank)); hurt({kPageX, kPageY, kPageW, kPageH}); hurt(waveBox); waveDirty = true; waveAt = 0; show();
    }
    void press(int b) {
        if (b >= BBank && b < BBank + kBanks) { bank = b - BBank; sel = bank * kPadsPerBank + sel % kPadsPerBank; layer = 0; waveDirty = true; waveAt = 0; dirty(); }
        else if (b == BFlairTab || b == BTouchTab) { tab = b == BFlairTab ? TabFlair : TabTouch; layout(); hurt({kPageX, kPageY, kPageW, kPageH}); hurt(hintBox); show(); }
        else if (b == BFlairOn) flairEdit([](Flair& f) { f.on = !f.on; });
        else if (b == BFlairRoll) flairEdit([](Flair& f) { f.seed = f.seed * 1664525u + 1013904223u; f.on = 1; });
        else if (b >= BFlairCell && b <= BFlairLast) flairStep(b - BFlairCell, 1);
        else if (b >= BFx && b <= BFxLast) { const int i = b - BFx; if (i != d.kit.fxIndex()) { host.beginEdit(kFxParam); host.edit(kFxParam, toNorm(kFxField, (float)i)); host.endEdit(kFxParam); host.stateChanged(); } dirty(); } /* 1.0.8: the master's and pads' knobs move with it */
        else if (b == BSound || b == BPadTab || b == BMaster || b == BQuick) { tab = b == BSound ? TabSound : b == BPadTab ? TabPad : b == BMaster ? TabMaster : TabQuick; layout(); hurt({kPageX, kPageY, kPageW, kPageH}); hurt(hintBox); show(); } /* 1.0.6: a tab only redraws its page */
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
        else if (b == BGPlay) { // starts the groove on its own; stops it however it was started
            if (!d.groove.count) useGroove(ownGroove());
            if (d.grooveOn.load()) d.grooveOn = false; else if (d.grooveAt.load() >= 0) { d.follow = false; host.stateChanged(); hurt(btn[BGSong]); } else d.grooveOn = true;
            hurt(btn[BGPlay]); show(); }
        else if (b == BGPrev || b == BGNext) { const int at = grooveIndex(d.groove.number); useGroove(at < 0 ? ownGroove() : kFactoryGrooves[(at + (b == BGNext ? 1 : kNumFactoryGrooves - 1)) % kNumFactoryGrooves].number); }
        else if (b == BGroove) grooveMenu();
        else if (b == BGRoll) { if (!d.groove.count) { grooveMenu(); return; } if (host.toPianoRoll()) { d.follow = false; d.grooveOn = false; host.stateChanged(); hurt(btn[BGSong]); hurt(btn[BGPlay]); show(); } }
        else if (b == BGSong) { d.follow = !d.follow.load(); host.stateChanged(); hurt(btn[BGSong]); show(); }
    }
    void changed() { host.stateChanged(); waveDirty = true; waveAt = 0; dirty(); }
    // ---------- undo (1.0.3) ----------
    // Every change to the kit, whatever made it, becomes one step once the kit has stood still for a moment: a knob's
    // whole drag is one step, so is a kit picked from the menu or a pad pasted. Fifty steps, for this window only.
    static std::vector<uint8_t> image(const Kit& k) { std::vector<uint8_t> v = saveKit(k); const auto* a = (const uint8_t*)&k.aggro; v.insert(v.end(), a, a + sizeof k.aggro); const auto* f = (const uint8_t*)&k.fx; v.insert(v.end(), f, f + sizeof k.fx); putTouch(v, k); return v; } /* 1.0.11: and a Touch knob */ /* 1.0.8: a state change is a step too */
    void watchUndo() {
        if (++undoTick % 6 || grab >= 0 || typing != NoTyping) return;
        std::vector<uint8_t> now; { std::lock_guard<std::mutex> g(d.edit); now = image(d.kit); }
        if (heldImage.empty()) { heldImage = now; held = d.kit; return; }
        if (now == heldImage) { pendingImage.clear(); return; }
        if (now != pendingImage) { pendingImage = now; return; } // still moving: wait until two looks agree
        undo.push_back(held); if (undo.size() > 50) undo.erase(undo.begin()); redo.clear(); heldImage = now; { std::lock_guard<std::mutex> g(d.edit); held = d.kit; } pendingImage.clear(); hurt(btn[BUndo]); hurt(btn[BRedo]);
    }
    void step(std::vector<Kit>& from, std::vector<Kit>& to) {
        if (from.empty()) return; watchFlush();
        { std::lock_guard<std::mutex> g(d.edit); to.push_back(d.kit); d.kit = from.back(); from.pop_back(); held = d.kit; heldImage = image(d.kit); ++d.revision; } pendingImage.clear();
        host.kitChanged(); changed();
    }
    void watchFlush() { std::vector<uint8_t> now; { std::lock_guard<std::mutex> g(d.edit); now = image(d.kit); } if (!heldImage.empty() && now != heldImage) { undo.push_back(held); redo.clear(); heldImage = now; held = d.kit; } } // a change not yet taken as a step
    void setNotes(int first) { { std::lock_guard<std::mutex> g(d.edit); for (int i = 0; i < kPads; ++i) d.kit.pad[i].fx.note = (float)std::min(127, first + i); } host.kitChanged(); changed(); }
    void exportWavs() { // every pad of the kit as a 24-bit WAV, numbered in pad order, in Documents/NiilBongo/Exports/<kit>
        Kit k; { std::lock_guard<std::mutex> g(d.edit); k = d.kit; } const std::string dir = platform::documents() + "/NiilBongo/Exports/" + safeName(k.name); std::error_code ec; fs::create_directories(fs::u8path(dir), ec); int n = 0;
        for (int i = 0; i < kPads; ++i) { if (k.pad[i].layers() == 0) continue; char name[96]; std::snprintf(name, sizeof name, "%c%02d %s.wav", 'A' + i / kPadsPerBank, i % kPadsPerBank + 1, safeName(k.pad[i].name).c_str()); n += writeWav(dir + "/" + name, renderPad(k, i, 1, 48000), 48000); }
        if (n) platform::reveal(dir); else win->message(L"The sounds could not be written to Documents/NiilBongo/Exports.");
    }
    int factoryIndex() const { for (int i = 0; i < kNumFactoryKits; ++i) if (!std::strcmp(kFactoryKits[i].name, d.kit.name) && d.kit.kind == kFactoryKits[i].kind) return i; return -1; }
    void useKit(const Kit& k) { switchKit(d, k); host.kitChanged(); host.stateChanged(); layer = 0; }
    // ---------- grooves ----------
    int ownGroove() const { const int k = factoryIndex(); return kFactoryGrooves[std::max(0, firstGrooveOf(k < 0 ? 0 : k))].number; } // the first groove of the kit in use
    void useGroove(int number) { { std::lock_guard<std::mutex> g(d.edit); d.setGroove(number); } if (number < 0) d.grooveOn = false; host.stateChanged(); hurt(btn[BGroove]); hurt(btn[BGPlay]); hurt(grooveBox); show(); }
    // ---------- flair (1.0.5) ----------
    template <class F> void flairEdit(F change) { // a groove is needed to hear it: the kit's first one if none is chosen
        if (!d.groove.count) useGroove(ownGroove());
        { std::lock_guard<std::mutex> g(d.edit); change(d.flair); d.setGroove(d.groove.number); }
        host.stateChanged(); hurt({kPageX, kPageY, kPageW, kPageH}); hurt(btn[BGroove]); hurt(grooveBox); show(); }
    void flairStep(int cell, int dir) { const int part = cell / 4, what = cell % 4; // a click takes the next choice, a right-click the one before
        flairEdit([&](Flair& f) { FlairPart& q = f.part[part]; auto next = [&](std::initializer_list<int> l, int now) { const int n = (int)l.size(); int at = 0; for (int i = 0; i < n; ++i) if (l.begin()[i] == now) at = i; return l.begin()[(at + dir + n) % n]; };
            if (what == 0) q.every = next({0, 1, 2, 4, 8}, q.every); else if (what == 1) q.len = next({2, 4, 8, 16}, q.len); else if (what == 2) q.pos = next({0, 1, 2}, q.pos); else q.amount = next({25, 50, 75, 100}, (int)std::lround(q.amount * 100)) / 100.f;
            if (what && !q.every) q.every = 4; f.on = 1; }); }
    std::wstring flairLabel(int cell) const { const FlairPart& q = d.flair.part[cell / 4];
        switch (cell % 4) { case 0: return q.every == 0 ? L"Off" : q.every == 1 ? L"Every bar" : L"Every " + std::to_wstring(q.every) + L" bars";
            case 1: return q.len >= 16 ? L"Whole bar" : q.len == 8 ? L"Half a bar" : q.len == 4 ? L"One beat" : L"Half a beat";
            case 2: return q.pos == 0 ? L"Start of bar" : q.pos == 1 ? L"Middle" : L"End of bar";
            default: return std::to_wstring((int)std::lround(q.amount * 100)) + L" %"; } }
    void shapeGroove(int speed, float swing, float feel) { { std::lock_guard<std::mutex> g(d.edit); d.shapeGroove(speed, swing, feel); } host.stateChanged(); hurt(btn[BGroove]); hurt(grooveBox); show(); }
    void grooveMenu() { // the kit's own grooves first, each with its family of variations, then every other kit's
        std::vector<MenuItem> m; const int kit = factoryIndex(), now = d.groove.number; m.push_back({1, L"No groove", now < 0});
        { /* 1.0.4: how any groove is played */ static const float sw[5] = {kAsWritten, 0, .12f, .22f, 1 / 3.f}, fe[4] = {kAsWritten, 0, .6f, 1.3f};
          static const wchar_t* sn[5] = {L"As written", L"Straight", L"Light", L"Medium", L"Heavy (triplets)"}; static const wchar_t* fn[4] = {L"As written", L"Tight (machine)", L"Human", L"Loose"}; static const wchar_t* pn[3] = {L"Half speed", L"Normal", L"Double speed"};
          MenuItem a{0, L"Speed"}, b{0, L"Swing"}, c{0, L"Feel"};
          for (int i = 0; i < 3; ++i) a.sub.push_back({10 + i, pn[i], d.gSpeed == i}); for (int i = 0; i < 5; ++i) b.sub.push_back({20 + i, sn[i], d.gSwing == sw[i]}); for (int i = 0; i < 4; ++i) c.sub.push_back({30 + i, fn[i], d.gFeel == fe[i]});
          m.push_back(MenuItem::line()); m.push_back(a); m.push_back(b); m.push_back(c); }
        m.push_back(MenuItem::line());
        auto kitGrooves = [&](int k) {
            std::vector<MenuItem> items;
            for (int i = 0; i < kNumFactoryGrooves; ++i) { const FactoryGroove& g = kFactoryGrooves[i]; if (g.kit != k) continue;
                if (g.family < 0) { items.push_back({100 + i, toWide(g.name), g.number == now}); continue; }
                if (g.family != g.number) continue; // a variation: listed under its groove
                MenuItem fam{0, toWide(g.name)};
                for (int j = i; j < kNumFactoryGrooves; ++j) if (kFactoryGrooves[j].family == g.number) { fam.sub.push_back({100 + j, toWide(kFactoryGrooves[j].label), kFactoryGrooves[j].number == now}); fam.checked |= kFactoryGrooves[j].number == now; }
                items.push_back(fam); }
            return items; };
        if (kit >= 0) { for (auto& it : kitGrooves(kit)) m.push_back(it); m.push_back(MenuItem::line()); }
        for (int p = 0; p < kNumFactoryKits; ++p) { const int k = kitAt(p); if (p && kFactoryKits[k].kind != kFactoryKits[kitAt(p - 1)].kind) m.push_back(MenuItem::line()); if (k == kit) continue; MenuItem sub{0, toWide(kFactoryKits[k].name)}; sub.sub = kitGrooves(k); for (auto& s : sub.sub) sub.checked |= s.checked; m.push_back(sub); }
        const Box& b = btn[BGroove]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r == 1) useGroove(-1); else if (r >= 100 && r < 100 + kNumFactoryGrooves) useGroove(kFactoryGrooves[r - 100].number);
        else if (r >= 10 && r < 40) { static const float sw[5] = {kAsWritten, 0, .12f, .22f, 1 / 3.f}, fe[4] = {kAsWritten, 0, .6f, 1.3f};
            shapeGroove(r < 13 ? r - 10 : d.gSpeed, r >= 20 && r < 25 ? sw[r - 20] : d.gSwing, r >= 30 && r < 34 ? fe[r - 30] : d.gFeel); }
    }
    void dragGroove() { // the groove as a MIDI file with this kit's notes, handed to whatever it is dropped on
        nb::Pattern p; int notes[kPads]; { std::lock_guard<std::mutex> g(d.edit); p = d.groove; for (int i = 0; i < kPads; ++i) notes[i] = (int)d.kit.pad[i].fx.note; } if (!p.count) return;
        const auto data = grooveMidi(p, notes, d.tempo()); std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "NiilBongo"; fs::create_directories(dir, ec);
        const fs::path f = dir / fs::u8path(safeName(p.name) + ".mid"); { std::ofstream o(f, std::ios::binary); o.write((const char*)data.data(), (std::streamsize)data.size()); if (!o.good()) return; }
        win->dragFile(f.u8string());
    }
    std::string folder() const { return platform::documents() + "/NiilBongo/Kits"; }
    std::string soundsFolder() const { return platform::documents() + "/NiilBongo/Sounds"; }
    std::string install(const Kit& k, const std::string& category = "") { const std::string f = folder() + (category.empty() ? "" : "/" + safeName(category.c_str())) + "/" + safeName(k.name) + ".niilbongo"; return saveKitFile(f, k) ? f : ""; }
    std::string kitCategory; // where the kit in use was saved or opened from, for Share
    void kitMenu() {
        std::vector<MenuItem> m; MenuItem drum{0, L"Drum kits"}, perc{0, L"Percussion kits"}, mine{0, L"My kits"}; const int now = factoryIndex();
        for (int p = 0; p < kNumFactoryKits; ++p) { const int i = kitAt(p); (kFactoryKits[i].kind == DrumKit ? drum : perc).sub.push_back({100 + i, toWide(kFactoryKits[i].name), i == now}); }
        // 1.0.3: My kits has categories (folders in Documents/NiilBongo/Kits); a category is saved to and shared as one file
        const auto files = libraryFiles(folder(), ".niilbongo"); const auto cats = libraryCategories(folder());
        for (size_t c = 0; c <= cats.size(); ++c) { // the loose kits, then each category as a submenu
            MenuItem sub{0, c ? toWide(cats[c - 1]) : L""}; std::vector<MenuItem>& to = c ? sub.sub : mine.sub;
            for (size_t i = 0; i < files.size() && i < 2000; ++i) if (files[i].category == (c ? cats[c - 1] : "")) { const bool on = now < 0 && files[i].name == d.kit.name && files[i].category == kitCategory; to.push_back({1000 + (int)i, toWide(files[i].name), on}); sub.checked |= on; }
            if (c) { if (!sub.sub.empty()) sub.sub.push_back(MenuItem::line()); sub.sub.push_back({5000 + (int)(c - 1) * 2, L"Save this kit here"}); MenuItem share{5001 + (int)(c - 1) * 2, L"Share this category (one file)"}; share.grayed = sub.sub.size() < 3; sub.sub.push_back(share); mine.sub.push_back(sub); }
        }
        if (mine.sub.empty()) { mine.sub.push_back({0, L"Save a kit and it appears here"}); mine.sub[0].grayed = true; }
        mine.sub.push_back(MenuItem::line()); mine.sub.push_back({8, L"New category..."});
        m = {drum, perc, mine, MenuItem::line(), {1, L"Save kit as..."}, {2, L"Open a kit file..."}, {7, L"Share this kit (shows its file)"}, MenuItem::line(), {4, L"Copy kit as text"}, {5, L"Paste kit from text"}, MenuItem::line(), {3, L"Open the kits folder"}, {6, L"New empty kit"}};
        const Box& b = btn[BKit]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r >= 5000 && (r - 5000) / 2 < (int)cats.size()) { const std::string& c = cats[(r - 5000) / 2];
            if ((r - 5000) % 2 == 0) { Kit k = d.kit; k.kind = UserKit; if (install(k, c).empty()) win->message(L"The kit could not be saved there."); else { std::lock_guard<std::mutex> g(d.edit); d.kit.kind = UserKit; kitCategory = c; } changed(); }
            else { std::vector<std::string> in; for (const auto& f : files) if (f.category == c) in.push_back(f.path); const std::string f = platform::documents() + "/NiilBongo/Shared/" + safeName(c.c_str()) + ".niilbongo"; if (savePackFile(f, c, in)) platform::revealFile(f); else win->message(L"The category could not be written to Documents/NiilBongo/Shared."); } }
        else if (r >= 1000 && r - 1000 < (int)files.size()) { Kit k; if (loadKitFile(files[r - 1000].path, k)) { useKit(k); kitCategory = files[r - 1000].category; } }
        else if (r == 8) startTyping(CategoryName, L"New category", btn[BKit]);
        else if (r >= 100 && r < 100 + kNumFactoryKits) useKit(factoryKit(r - 100));
        else if (r == 1) startTyping(KitName, toWide(d.kit.name), btn[BKit]);
        else if (r == 2) { const std::string f = win->askOpen({"niilbongo", "niilpad", "txt"}); if (!f.empty()) openFile(f, false); }
        else if (r == 3) { std::error_code ec; fs::create_directories(fs::u8path(folder()), ec); platform::reveal(folder()); }
        else if (r == 4) platform::copyText(kitToText(d.kit));
        else if (r == 5) { Kit k; if (kitFromText(platform::clipboardText(), k)) useKit(k); else win->message(L"The clipboard does not hold a NiilBongo kit. Copy the whole text that starts with NIILBONGO: and try again."); }
        else if (r == 6) { Kit k; std::snprintf(k.name, sizeof k.name, "New kit"); useKit(k); }
        else if (r == 7) { Kit k = d.kit; if (k.kind != UserKit && factoryIndex() >= 0) k.kind = UserKit; const std::string f = install(k, kitCategory); if (!f.empty()) platform::revealFile(f); }
    }
    void mainMenu() {
        std::vector<MenuItem> m; if (host.standalone()) { host.appMenu(m); m.push_back(MenuItem::line()); }
        MenuItem look{0, L"Look"}, size{0, L"Window size"}; for (int i = 0; i < kNumSkins; ++i) look.sub.push_back({10 + i, kSkins[i].name, &skin() == &kSkins[i]});
        for (int s : {100, 125, 150, 200}) size.sub.push_back({s, std::to_wstring(s) + L" %", (int)std::lround(scale() * 100) == s});
        { MenuItem un{1, L"Undo"}, re{2, L"Redo"}; un.grayed = undo.empty(); re.grayed = redo.empty(); m.push_back(un); m.push_back(re); m.push_back(MenuItem::line()); }
        { const int first = (int)d.kit.pad[0].fx.note; bool row = true; for (int i = 0; i < kPads; ++i) row &= (int)d.kit.pad[i].fx.note == std::min(127, first + i);
          MenuItem notes{0, L"Pad notes"}; notes.sub = {{3, L"From C5, where FL Studio's piano roll starts (MIDI 60)", row && first == kFirstNote}, {4, L"General MIDI drums: kick on C1 (MIDI 36)", row && first == 36}}; m.push_back(notes); }
        m.push_back({5, L"Export every pad as a WAV file"}); m.push_back(MenuItem::line());
        m.push_back(look); m.push_back(size); m.push_back(MenuItem::line()); MenuItem about{0, L"NiilBongo 1.0.12"}; about.grayed = true; m.push_back(about);
        const Box& b = btn[BMenu]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r >= 20000) { host.appPick(r); dirty(); }
        else if (r >= 100) { gScale = r / 100.f; platform::remember("Scale", r); win->resize(width(), height()); host.resized(width(), height()); dirty(); }
        else if (r >= 10) { gSkin = r - 10; platform::remember("Skin", gSkin); dirty(); }
        else if (r == 1) step(undo, redo); else if (r == 2) step(redo, undo); else if (r == 3) setNotes(kFirstNote); else if (r == 4) setNotes(36); else if (r == 5) exportWavs();
    }
    void sendMenu() { // FPC's way: every pad on its own mixer track, with one click
        const bool fl = host.insideFL(); const int outs = host.outputs() - 1;
        std::vector<MenuItem> m = {{1, fl ? L"Each pad of this bank to its own mixer track (+1 to +16)" : L"Each pad of this bank to its own output (1 to 16)"}, {2, fl ? L"Kicks, snares, hats... grouped on 8 tracks" : L"Kicks, snares, hats... grouped on 8 outputs"}, {3, L"Every pad back to the main output"}};
        if (outs <= 0) for (auto& i : m) i.grayed = i.id != 3;
        const Box& b = btn[BSendAll]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale())); if (!r) return;
        for (int i = 0; i < kPads; ++i) { PadFx& f = d.kit.pad[i].fx;
            if (r == 3) f.output = 0; else if (r == 1) { if (i / kPadsPerBank == bank) f.output = (float)std::min(outs, i % kPadsPerBank + 1); }
            else if (i < 16) { static const int group[16] = {1, 4, 2, 3, 2, 5, 6, 5, 6, 5, 6, 5, 5, 7, 5, 7}; f.output = (float)std::min(outs, group[i]); } else f.output = (float)std::min(outs, tomPad(d.kit.pad[i].name) ? 5 : 8); } /* 1.0.12: the floor toms on bank C join the toms */
        changed();
    }
    static bool tomPad(const std::string& n) { // 1.0.12: a pad named with the word Tom (Low Tom 3, Floor Tom, Concert Tom 2), not Tombak
        for (size_t p = n.find("Tom"); p != std::string::npos; p = n.find("Tom", p + 1)) { const char a = p ? n[p - 1] : ' ', b = p + 3 < n.size() ? n[p + 3] : ' '; if (a == ' ' && (b == ' ' || (b >= '0' && b <= '9'))) return true; }
        return false; }
    void padMenu(int x, int y) {
        const bool some = !pad().empty();
        std::vector<MenuItem> m = {{1, L"Rename"}, {2, L"Copy pad"}, {3, L"Paste pad"}, {4, L"Clear pad"}}; m[0].grayed = m[1].grayed = m[3].grayed = !some; m[2].grayed = !haveClip;
        // 1.0.3 (Eetu: file-based presets, an easy library to build and share): a pad's sound is a .niilpad file in Documents/NiilBongo/Sounds
        const auto files = libraryFiles(soundsFolder(), ".niilpad"); MenuItem mine{0, L"My sounds"}, from{0, L"Sound from a kit"}; std::string last;
        for (size_t i = 0; i < files.size() && i < 2000; ++i) { if (files[i].category.empty()) { mine.sub.push_back({1000 + (int)i, toWide(files[i].name)}); continue; }
            if (files[i].category != last) { last = files[i].category; mine.sub.push_back({0, toWide(last)}); } mine.sub.back().sub.push_back({1000 + (int)i, toWide(files[i].name)}); }
        if (mine.sub.empty()) { mine.sub.push_back({0, L"Save a sound and it appears here"}); mine.sub[0].grayed = true; }
        for (int p = 0; p < kNumFactoryKits; ++p) { const int k = kitAt(p); const Kit kit = factoryKit(k); MenuItem sub{0, toWide(kFactoryKits[k].name)}; if (p && kFactoryKits[k].kind != kFactoryKits[kitAt(p - 1)].kind) from.sub.push_back(MenuItem::line());
            for (int i = 0; i < kPads; ++i) if (!kit.pad[i].empty()) { MenuItem it{10000 + k * kPads + i, toWide(kit.pad[i].name)}; it.newColumn = i == kPadsPerBank; sub.sub.push_back(it); } from.sub.push_back(sub); }
        MenuItem save{5, L"Save sound as..."}, share{6, L"Share this sound (shows its file)"}, copy{7, L"Copy sound as text"}; save.grayed = share.grayed = copy.grayed = !some;
        m.push_back(MenuItem::line()); m.push_back(mine); m.push_back(from); m.push_back(save); m.push_back(share); m.push_back(copy); m.push_back({8, L"Paste sound from text"}); m.push_back({9, L"Open the sounds folder"});
        const int r = win->popup(m, x, y);
        if (r == 1) { tab = TabPad; layout(); dirty(); startTyping(PadName, toWide(pad().name), btn[BName]); }
        else if (r == 2) { clip = pad(); haveClip = true; }
        else if (r == 3) { { std::lock_guard<std::mutex> g(d.edit); const float note = pad().fx.note; pad() = clip; pad().fx.note = note; } host.kitChanged(); changed(); }
        else if (r == 4) { { std::lock_guard<std::mutex> g(d.edit); const float note = pad().fx.note; pad() = Pad(); for (auto& l : pad().layer) l.on = 0; pad().fx.note = note; } host.kitChanged(); changed(); }
        else if (r == 5) { tab = TabPad; layout(); dirty(); startTyping(SoundName, toWide(pad().name), btn[BName]); }
        else if (r == 6) { const std::string f = soundsFolder() + "/" + safeName(pad().name) + ".niilpad"; if (savePadFile(f, pad())) platform::revealFile(f); }
        else if (r == 7) platform::copyText(padToText(pad()));
        else if (r == 8) { Pad p; if (padFromText(platform::clipboardText(), p)) useSound(p); else win->message(L"The clipboard does not hold a NiilBongo sound. Copy the whole text that starts with NIILPAD: and try again."); }
        else if (r == 9) { std::error_code ec; fs::create_directories(fs::u8path(soundsFolder()), ec); platform::reveal(soundsFolder()); }
        else if (r >= 10000 && r < 10000 + kNumFactoryKits * kPads) { const Kit kit = factoryKit((r - 10000) / kPads); useSound(kit.pad[(r - 10000) % kPads]); }
        else if (r >= 1000 && r - 1000 < (int)files.size()) { Pad p; if (loadPadFile(files[r - 1000].path, p)) useSound(p); else win->message(L"This file is not a NiilBongo sound."); }
    }
    void layerMenu(int x, int y) {
        std::vector<MenuItem> m = {{1, L"Copy layer"}, {2, L"Paste layer"}, {3, L"Split velocity evenly between the layers"}}; m[1].grayed = !haveLayer;
        const int r = win->popup(m, x, y);
        if (r == 1) { layerClip = sound(); haveLayer = true; }
        else if (r == 2) { sound() = layerClip; sound().on = 1; changed(); }
        else if (r == 3) { int n = 0; for (auto& l : pad().layer) n += l.on > .5f; int k = 0; for (auto& l : pad().layer) if (l.on > .5f) { l.velLo = (float)k / n; l.velHi = (float)(k + 1) / n; ++k; } changed(); }
        else dirty();
    }
    void swapPads(int a, int b) { // the sounds change places; the notes stay with the positions
        { std::lock_guard<std::mutex> g(d.edit); Pad& p = d.kit.pad[a]; Pad& q = d.kit.pad[b]; std::swap(p, q); std::swap(p.fx.note, q.fx.note); }
        sel = b; host.kitChanged(); changed();
    }
    void drawWave() { // the picture of the selected pad's hit
        waveDirty = false; wave.clear(); hurt(waveBox);
        if (pad().empty()) return;
        Kit k; { std::lock_guard<std::mutex> g(d.edit); k = d.kit; }
        const auto a = renderPad(k, sel, 1, 22050, 3); const int cols = 520; const size_t frames = a.size() / 2; if (!frames) return;
        waveSeconds = frames / 22050.f; wave.assign(cols * 2, 0.f);
        for (size_t i = 0; i < frames; ++i) { const int c = (int)(i * cols / frames); const float v = .5f * (a[2 * i] + a[2 * i + 1]); wave[2 * c] = std::min(wave[2 * c], v); wave[2 * c + 1] = std::max(wave[2 * c + 1], v); }
    }
    void dragOut() { // the hit as a WAV file, handed to whatever it is dropped on
        Kit k; { std::lock_guard<std::mutex> g(d.edit); k = d.kit; }
        std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "NiilBongo"; fs::create_directories(dir, ec);
        const std::string f = (dir / fs::u8path(safeName((std::string(k.name) + " - " + k.pad[sel].name).c_str()) + ".wav")).u8string();
        if (writeWav(f, renderPad(k, sel, 1, 48000), 48000)) win->dragFile(f);
    }

    // ---------- typing ----------
    void startTyping(Typing what, const std::wstring& text, const Box& b) { typing = what; win->typeStart(text, (int)((b.x + 4) * scale()), (int)((b.y + 4) * scale()), (int)((b.w - 8) * scale()), (int)((b.h - 8) * scale())); }
    void typeValue(int c) { if (ctls[c].kind == Switch || field(c).steps > 0) return; typeCtl = c; std::wstring t = valueText(c); Box b = ctls[c].b; if (ctls[c].kind != Number) { b.y += 90; b.h = 30; b.x -= 10; b.w += 20; } startTyping(Value, t, b); }
    void endTyping(bool accepted) {
        if (typing == NoTyping) return; const Typing what = typing; typing = NoTyping; const std::wstring w = win->typeEnd(); if (!accepted) { dirty(); return; }
        std::string t = utf8(w); while (!t.empty() && t.back() == ' ') t.pop_back();
        if (what == PadName) { if (pad().empty() && !t.empty()) { pad().layer[0] = Sound(); } std::snprintf(pad().name, sizeof pad().name, "%s", t.c_str()); changed(); }
        else if (what == KitName && !t.empty()) { // "Category/Name" saves into a category
            std::string c, name; splitCategory(t, c, name); if (name.empty()) { dirty(); return; }
            std::snprintf(d.kit.name, sizeof d.kit.name, "%s", name.c_str()); d.kit.kind = UserKit; kitCategory = c; if (install(d.kit, c).empty()) win->message(L"The kit could not be saved in Documents/NiilBongo/Kits."); changed(); }
        else if (what == CategoryName && !t.empty()) { std::string c, name; splitCategory(t + "/x", c, name); Kit k = d.kit; k.kind = UserKit; if (c.empty() || install(k, c).empty()) win->message(L"The category could not be made in Documents/NiilBongo/Kits."); else { d.kit.kind = UserKit; kitCategory = c; } changed(); }
        else if (what == SoundName && !t.empty()) { std::string c, name; splitCategory(t, c, name); if (name.empty()) { dirty(); return; }
            Pad p = pad(); std::snprintf(p.name, sizeof p.name, "%s", name.c_str()); if (!savePadFile(soundsFolder() + (c.empty() ? "" : "/" + safeName(c.c_str())) + "/" + safeName(p.name) + ".niilpad", p)) win->message(L"The sound could not be saved in Documents/NiilBongo/Sounds."); dirty(); }
        else if (what == Value && typeCtl >= 0 && typeCtl < (int)ctls.size()) { // "1.2 kHz", "450", "-3"
            const bool range = ctls[typeCtl].of == OfSound && (ctls[typeCtl].field == 20 || ctls[typeCtl].field == 21); float v; // a velocity range is typed as 0 to 127
            if (range) { char* e; v = std::strtof(t.c_str(), &e) / 127; if (e != t.c_str()) setReal(typeCtl, v); } else if (parseField(field(typeCtl), t.c_str(), v)) setReal(typeCtl, v);
            dirty(); }
    }

    // ---------- what to draw again ----------
    void dirty() { all = true; damage.clear(); if (win) win->redraw(); }
    void hurt(const Box& b) { if (!all) damage.push_back({b.x - 3, b.y - 3, b.w + 6, b.h + 6}); }
    void hurtHover() { if (hover < 0) return; if (hover < 1000) { if (hover < (int)ctls.size()) hurt(ctls[hover].cell); } else if (hover < 2000) hurt(padBox(hover - 1000)); else if (hover < 3000) hurt(btn[hover - 2000]); else hurt(hover == 3001 ? grooveBox : waveBox); }
    bool inDamage(const Box& b) const { if (all) return true; for (const Box& k : damage) if (b.x < k.x + k.w && k.x < b.x + b.w && b.y < k.y + k.h && k.y < b.y + b.h) return true; return false; }
    Area device(const Box& b) const { const int x = std::max(0, (int)std::floor(b.x * scale())), y = std::max(0, (int)std::floor(b.y * scale())); return {x, y, std::min(width(), (int)std::ceil((b.x + b.w) * scale())) - x, std::min(height(), (int)std::ceil((b.y + b.h) * scale())) - y}; }
    void show() { if (!win || all) return; for (const Box& k : damage) win->redrawArea(device(k)); }

    // ---------- drawing ----------
    void pickFont() {
        for (int i = 0; platform::kFonts[i]; ++i) { family.reset(new FontFamily(platform::kFonts[i])); if (family->IsAvailable()) return; }
        family.reset(FontFamily::GenericSansSerif()->Clone());
    }
    void text(Graphics& g, const std::wstring& s, const Box& b, float size, Color c, StringAlignment al = StringAlignmentCenter, int style = FontStyleRegular) {
#ifdef _WIN32 // making a GDI+ font costs more than drawing with it: the window keeps the few sizes it uses
        const int key = (int)std::lround(size * 8) * 8 + style; auto& slot = fonts[key]; if (!slot) slot.reset(new Font(family.get(), size, family->IsStyleAvailable(style) ? style : FontStyleRegular, UnitPixel)); const Font& f = *slot;
        auto& sf = formats[al]; if (!sf) { sf.reset(new StringFormat(StringFormat::GenericTypographic())); sf->SetAlignment(al); sf->SetLineAlignment(StringAlignmentCenter); sf->SetFormatFlags(StringFormatFlagsNoWrap); } SolidBrush br(c);
        g.DrawString(s.c_str(), -1, &f, RectF(b.x, b.y, b.w, b.h), sf.get(), &br);
#else
        Font f(family.get(), size, family->IsStyleAvailable(style) ? style : FontStyleRegular, UnitPixel); SolidBrush br(c);
        StringFormat sf(StringFormat::GenericTypographic()); sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter); sf.SetFormatFlags(StringFormatFlagsNoWrap);
        g.DrawString(s.c_str(), -1, &f, RectF(b.x, b.y, b.w, b.h), &sf, &br);
#endif
    }
    static void rounded(GraphicsPath& p, const Box& b, float r) {
        const float k = r * .448f, x0 = b.x, y0 = b.y, x1 = b.x + b.w, y1 = b.y + b.h;
        p.AddLine(x0 + r, y0, x1 - r, y0); p.AddBezier(x1 - r, y0, x1 - k, y0, x1, y0 + k, x1, y0 + r); p.AddLine(x1, y0 + r, x1, y1 - r); p.AddBezier(x1, y1 - r, x1, y1 - k, x1 - k, y1, x1 - r, y1);
        p.AddLine(x1 - r, y1, x0 + r, y1); p.AddBezier(x0 + r, y1, x0 + k, y1, x0, y1 - k, x0, y1 - r); p.AddLine(x0, y1 - r, x0, y0 + r); p.AddBezier(x0, y0 + r, x0, y0 + k, x0 + k, y0, x0 + r, y0); p.CloseFigure();
    }
    // 1.0.3 (Eetu: more hockey): the pads lie on a sheet of ice seen from above: skate marks, the red centre line through
    // its circle, a blue line either side with the face-off dots. Plain rink markings, nobody's logo. Drawn under everything.
    void rink(Graphics& g) {
        const bool light = gSkin == 1; const int a = light ? 150 : 96; const Color red(a, 214, 44, 48), blue(a, 46, 118, 214), ice(light ? 110 : 16, 255, 255, 255);
        const float x0 = kPadX - 7, x1 = kPadX + 4 * (kPadSize + kPadGap) - 1, y0 = kPadY - 6, y1 = kPadY + 4 * (kPadSize + kPadGap) - 2, cx = (x0 + x1) / 2, cy = (y0 + y1) / 2;
        if (!inDamage({x0, y0, x1 - x0, y1 - y0})) return;
        { GraphicsPath sheet; rounded(sheet, {x0, y0, x1 - x0, y1 - y0}, 30); SolidBrush water(gSkin == 1 ? Color(255, 238, 246, 250) : Color(gSkin == 2 ? 30 : 44, 190, 220, 240)); g.FillPath(&water, &sheet); Pen boards(Color(gSkin == 1 ? 255 : 120, 250, 250, 246), 2.5f); g.DrawPath(&boards, &sheet); } // the sheet of ice inside its boards
        { Pen cut(ice, 1); uint32_t r = 0x1F2E3D4Cu; auto rnd = [&] { r = r * 1664525u + 1013904223u; return (r >> 8 & 0xFFFF) / 65535.f; }; // skate marks: long shallow curves, the same every time
          for (int i = 0; i < 16; ++i) { const float ax = x0 + rnd() * (x1 - x0), ay = y0 + rnd() * (y1 - y0), len = 90 + rnd() * 190, dir = rnd() * kTau, bend = (rnd() - .5f) * 70;
              const float bx = std::clamp(ax + std::cos(dir) * len, x0, x1), by = std::clamp(ay + std::sin(dir) * len, y0, y1), mx = (ax + bx) / 2 - std::sin(dir) * bend, my = (ay + by) / 2 + std::cos(dir) * bend;
              g.DrawBezier(&cut, PointF(ax, ay), PointF(mx, my), PointF(mx, my), PointF(bx, by)); } }
        Pen centre(red, 5), line(blue, 5), ring(blue, 2.5f), spot(red, 2); SolidBrush dot(red), mid(blue);
        g.DrawLine(&centre, cx, y0, cx, y1); g.DrawArc(&ring, cx - 54, cy - 54, 108.f, 108.f, 0.f, 360.f); g.FillEllipse(&mid, cx - 5, cy - 5, 10.f, 10.f);
        for (int side = -1; side <= 1; side += 2) { const float bx = cx + side * (kPadSize + kPadGap); g.DrawLine(&line, bx, y0, bx, y1);
            for (int v = -1; v <= 1; v += 2) { const float fx = cx + side * 1.5f * (kPadSize + kPadGap), fy = cy + v * (kPadSize + kPadGap); g.DrawArc(&spot, fx - 30, fy - 30, 60.f, 60.f, 0.f, 360.f); g.FillEllipse(&dot, fx - 5, fy - 5, 10.f, 10.f); } }
    }
    void plate(Graphics& g, const Box& b, Color fill, Color edge, float r = 6) { GraphicsPath p; rounded(p, b, r); SolidBrush br(fill); g.FillPath(&br, &p); if (edge.GetA()) { Pen pn(edge, 1); g.DrawPath(&pn, &p); } }
    void button(Graphics& g, int i, const std::wstring& label, bool on = false, float size = 14) {
        const Box& b = btn[i]; if (!inDamage(b)) return; const bool hot = hover == 2000 + i;
        plate(g, b, on ? skin().accent : hot ? skin().track : skin().knob, on ? skin().accent : skin().line); text(g, label, b, size, on ? skin().onAccent : skin().text, StringAlignmentCenter, FontStyleBold);
    }
    // A sticker's outline: one of five die-cut shapes, a little askew. `grow` scales it around its centre.
    static void stickerShape(std::vector<PointF>& v, int shape, float cx, float cy, float r, float tilt, float grow) {
        v.clear(); const float c = std::cos(tilt), s = std::sin(tilt); auto put = [&](float x, float y) { x *= r * grow; y *= r * grow; v.push_back(PointF(cx + x * c - y * s, cy + x * s + y * c)); };
        switch (shape) {
            case 0: for (int i = 0; i < 32; ++i) { const float a = kTau * i / 32, ca = std::cos(a), sa = std::sin(a); put((ca < 0 ? -1 : 1) * std::pow(std::fabs(ca), .36f), (sa < 0 ? -1 : 1) * std::pow(std::fabs(sa), .36f) * .86f); } break; // rounded rectangle
            case 1: for (int i = 0; i < 32; ++i) { const float a = kTau * i / 32; put(std::cos(a) * .98f, std::sin(a) * .98f); } break;                               // round
            case 2: for (int i = 0; i < 8; ++i) { const float a = kTau * (i + .5f) / 8; put(std::cos(a) * 1.06f, std::sin(a) * 1.06f); } break;                            // octagon
            case 3: put(-.82f, -.78f); put(1, -.78f); put(.82f, .78f); put(-1, .78f); break;                                                                             // slanted tag
            case 4: put(-1, -.5f); put(-.62f, -.84f); put(.62f, -.84f); put(1, -.5f); put(1, .5f); put(.62f, .84f); put(-.62f, .84f); put(-1, .5f); break;                // ticket
            case 5: for (int i = 0; i < 40; ++i) { const float a = kTau * i / 40; put(std::cos(a), std::sin(a) * .96f); } break;                                         // puck (1.0.3)
            default: put(-.94f, -.84f); put(.94f, -.84f); put(.94f, .1f); put(.6f, .66f); put(0, .98f); put(-.6f, .66f); put(-.94f, .1f);                                // crest patch (1.0.3): a plain shield, nobody's badge
        }
    }
    void drawPad(Graphics& g, int i) {
        const Box b = padBox(i); if (!inDamage(b)) return;
        const int index = bank * kPadsPerBank + i; const Pad& p = d.kit.pad[index]; const bool hot = hover == 1000 + i, chosen = index == sel;
        const float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
        plate(g, {b.x + 2, b.y + 2, b.w - 4, b.h - 4}, skin().well, chosen ? skin().accent : index == dropPad ? skin().text : fade(skin().line, 120), 10);
        if (chosen) { GraphicsPath q; rounded(q, {b.x + 2, b.y + 2, b.w - 4, b.h - 4}, 10); Pen pn(skin().accent, 2.5f); g.DrawPath(&pn, &q); }
        text(g, std::wstring(1, L'A' + bank) + std::to_wstring(i + 1), {b.x + 8, b.y + 5, 30, 14}, 11, skin().soft, StringAlignmentNear);
        if (const std::wstring k = host.padKey(i); !k.empty()) { const Box kb{b.x + b.w - 27, b.y + 6, 19, 16}; plate(g, kb, skin().well, fade(skin().soft, 110), 4); text(g, k, kb, 10.5f, skin().soft, StringAlignmentCenter, FontStyleBold); } /* 1.0.10: the computer key that plays it, in the standalone */
        if (p.empty()) { text(g, L"+", {b.x, b.y, b.w, b.h}, 26, hot ? skin().soft : fade(skin().soft, 90)); return; }
        const uint32_t h = hashOf(p.name); const int shape = (h >> 8) % 7; const bool puck = shape == 5; static const Sticker kPuck[2] = {{{255, 26, 28, 30}, {255, 255, 208, 0}}, {{255, 26, 28, 30}, {255, 250, 250, 246}}};
        const Sticker& st = puck ? kPuck[h & 1] : kStickers[h % 7]; const float tilt = ((int)(h >> 16 & 255) - 128) / 128.f * .09f, l = lit[index];
        const float r = 44 * (1 + .05f * l) + (hot ? 1 : 0); std::vector<PointF> v;
        stickerShape(v, shape, cx + 2, cy + 6, r, tilt, 1); { SolidBrush sh(Color(90, 0, 0, 0)); g.FillPolygon(&sh, v.data(), (int)v.size()); }
        stickerShape(v, shape, cx, cy + 3, r, tilt, 1); { SolidBrush rim(shade(skin().rim, skin().dim)); g.FillPolygon(&rim, v.data(), (int)v.size()); }
        stickerShape(v, shape, cx, cy + 3, r, tilt, .9f); { SolidBrush fill(shade(st.fill, skin().dim)); g.FillPolygon(&fill, v.data(), (int)v.size()); }
        const Color ink = shade(st.ink, skin().dim);
        if (puck) { Pen grip(fade(ink, 120), 1.4f); for (int k = 0; k < 36; ++k) { const float a = kTau * k / 36 + tilt, ca = std::cos(a), sa = std::sin(a) * .96f; g.DrawLine(&grip, cx + ca * r * .79f, cy + 3 + sa * r * .79f, cx + ca * r * .87f, cy + 3 + sa * r * .87f); } } // the grip around a puck's edge
        else if (shape != 3) { stickerShape(v, shape, cx, cy + 3, r, tilt, .8f); v.push_back(v[0]); Pen in(fade(ink, 110), 1.2f); g.DrawLines(&in, v.data(), (int)v.size()); }
        // the name, in capitals, on one or two lines
        std::wstring name = toWide(p.name); for (auto& ch : name) ch = (wchar_t)std::towupper(ch);
        static const float kRoom[7] = {72, 70, 70, 61, 72, 62, 66}; const float room = kRoom[shape]; // how wide the lettering may be on each shape
        std::wstring a = name, c2; float size = std::min(21.f, room / std::max(capsWidth(name), 1.f));
        if (const size_t sp = name.find(L' '); sp != std::wstring::npos) { // two lines when that lets the letters be clearly bigger
            size_t best = sp; float bestW = 1e9f; for (size_t k = sp; k != std::wstring::npos; k = name.find(L' ', k + 1)) { const float w = std::max(capsWidth(name.substr(0, k)), capsWidth(name.substr(k + 1))); if (w < bestW) { bestW = w; best = k; } }
            const float two = std::min(20.f, (shape == 1 || shape == 5 ? room - 6 : room) / std::max(bestW, 1.f)); if (two > size * 1.15f) { size = two; a = name.substr(0, best); c2 = name.substr(best + 1); }
        }
        size = std::max(size, 8.f);
        if (c2.empty()) text(g, a, {b.x, cy - 12, b.w, 30}, size, ink, StringAlignmentCenter, FontStyleBold);
        else { text(g, a, {b.x, cy - 12 - size * .52f, b.w, 30}, size, ink, StringAlignmentCenter, FontStyleBold); text(g, c2, {b.x, cy - 12 + size * .52f, b.w, 30}, size, ink, StringAlignmentCenter, FontStyleBold); }
        if (l > 0) { stickerShape(v, shape, cx, cy + 3, r, tilt, 1); SolidBrush flash(Color((int)(l * 170), 255, 255, 255)); g.FillPolygon(&flash, v.data(), (int)v.size()); }
        std::wstring foot = noteName((int)p.fx.note); const int o = (int)p.fx.output; if (o) foot += (host.insideFL() ? L"  +" : L"  out ") + std::to_wstring(o); if (p.fx.mute > .5f) foot += L"  MUTE"; else if (p.fx.solo > .5f) foot += L"  SOLO";
        text(g, foot, {b.x + 6, b.y + b.h - 19, b.w - 12, 14}, 11, p.fx.mute > .5f ? skin().accent : skin().soft, StringAlignmentFar);
    }
    void knob(Graphics& g, int c) {
        const Ctl& k = ctls[c]; if (!inDamage(k.cell)) return; const SoundField& f = field(c); if ((size_t)c < seenValue.size()) seenValue[c] = *value(c); /* 1.0.6: drawn now, so the timer need not draw it again */ const float n = toNorm(f, *value(c)); const bool hot = hover == c || grab == c;
        const std::wstring label = labelOf(c); if (k.of == OfAggro) text(g, label, {k.cell.x - 6, k.cell.y, k.cell.w + 12, 22}, 17, skin().accent, StringAlignmentCenter, FontStyleBold); else if (!label.empty()) text(g, label, {k.cell.x - 6, k.cell.y + 6, k.cell.w + 12, 18}, 12.5f, hot && k.kind != Number ? skin().text : skin().soft);
        if (k.kind == Number) { // a number to drag
            plate(g, k.b, hot ? skin().track : skin().knob, hot ? skin().accent : skin().line, 5);
            text(g, k.field == 20 ? L"from" : L"to", {k.b.x + 7, k.b.y, 30, k.b.h}, 11, skin().soft, StringAlignmentNear); text(g, valueText(c), {k.b.x, k.b.y, k.b.w - 8, k.b.h}, 13, skin().text, StringAlignmentFar, FontStyleBold);
            return;
        }
        if (k.of == OfAggro) { // the big one; 1.0.2 (Eetu): it turns red towards full and a cool light blue towards mellow
            const float cx = k.b.x + k.b.w / 2, cy = k.b.y + 68, r = 40; const float hotN = n, amt = std::min(1.f, std::fabs(hotN - .5f) * 2);
            auto mix = [](Color a, Color b, float t) { return Color(255, (BYTE)(a.GetR() + (b.GetR() - a.GetR()) * t), (BYTE)(a.GetG() + (b.GetG() - a.GetG()) * t), (BYTE)(a.GetB() + (b.GetB() - a.GetB()) * t)); };
            const Color mood = hotN >= .5f ? Color(255, 226, 28, 36) : Color(255, 120, 205, 255), glow = mix(skin().accent, mood, amt), body = mix(hot ? skin().track : skin().knob, mood, amt * amt);
            { const Color paint(gSkin == 1 ? 150 : 110, 214, 44, 48); Pen circle(paint, 2); const float R = 66; // the knob is the puck on a face-off spot: the circle around it, open where the lettering is, and its hash marks
              g.DrawArc(&circle, cx - R, cy - R, 2 * R, 2 * R, -52.f, 104.f); g.DrawArc(&circle, cx - R, cy - R, 2 * R, 2 * R, 128.f, 104.f);
              for (int sx = -1; sx <= 1; sx += 2) for (int sy = -1; sy <= 1; sy += 2) { const float hx = cx + sx * (R + 3), hy = cy + sy * 9; g.DrawLine(&circle, hx, hy, hx + sx * 11, hy); } }
            if (hotN > .9f) { for (int k = 3; k >= 1; --k) { SolidBrush halo(Color((int)((hotN - .9f) * 10 * 34), 255, 40, 40)); const float R = r + 9 + k * 6; g.FillEllipse(&halo, cx - R, cy - R, 2 * R, 2 * R); } } // the goal light comes on at the top
            Pen track(skin().track, 8), lit(glow, 8); g.DrawArc(&track, cx - r - 9, cy - r - 9, 2 * r + 18, 2 * r + 18, 135, 270); g.DrawArc(&lit, cx - r - 9, cy - r - 9, 2 * r + 18, 2 * r + 18, 135, hotN * 270);
            SolidBrush cap(body); g.FillEllipse(&cap, cx - r, cy - r, 2 * r, 2 * r); Pen edge(amt > .02f ? glow : skin().line, 2); g.DrawArc(&edge, cx - r, cy - r, 2 * r, 2 * r, 0, 360);
            { Pen grip(Color(70, 0, 0, 0), 1.5f), shine(Color(40, 255, 255, 255), 1.5f); for (int k = 0; k < 40; ++k) { const float t = kTau * k / 40, ct = std::cos(t), st = std::sin(t); g.DrawLine(k & 1 ? &grip : &shine, cx + ct * r * .86f, cy + st * r * .86f, cx + ct * r * .97f, cy + st * r * .97f); } } // a puck's grip
            const Color ink = amt > .6f ? (hotN >= .5f ? Color(255, 255, 255, 255) : Color(255, 16, 40, 64)) : skin().text;
            const float a = (135 + hotN * 270) * 3.14159265f / 180; Pen hand(ink, 3.5f); g.DrawLine(&hand, cx + std::cos(a) * r * .3f, cy + std::sin(a) * r * .3f, cx + std::cos(a) * r * .9f, cy + std::sin(a) * r * .9f);
            text(g, valueText(c), {cx - 30, cy - 9, 60, 18}, 13, amt > .6f ? ink : skin().soft);
            text(g, L"mellow", {k.b.x - 34, cy + r - 2, 60, 16}, 11, skin().soft); text(g, L"max", {k.b.x + k.b.w - 26, cy + r - 2, 60, 16}, 11, skin().soft);
            return;
        }
        const float cx = k.b.x + k.b.w / 2, cy = k.b.y + 58, r = 21;
        if (k.kind == Switch) {
            const bool on = n > .5f; const Box t{cx - 23, cy - 12, 46, 24};
            plate(g, t, on ? skin().accent : skin().track, hot ? skin().text : on ? skin().accent : skin().line, 12);
            SolidBrush cap(on ? skin().onAccent : skin().knob); g.FillEllipse(&cap, on ? t.x + t.w - 21 : t.x + 3, t.y + 3, 18.f, 18.f);
        } else {
            Pen track(skin().track, 4), lit(skin().accent, 4); g.DrawArc(&track, cx - r - 5, cy - r - 5, 2 * r + 10, 2 * r + 10, 135, 270);
            const bool centred = f.lo < 0 && !f.log; if (centred) { const float from = 270, sweep = (n - .5f) * 270; if (sweep >= 0) g.DrawArc(&lit, cx - r - 5, cy - r - 5, 2 * r + 10, 2 * r + 10, from, sweep); else g.DrawArc(&lit, cx - r - 5, cy - r - 5, 2 * r + 10, 2 * r + 10, from + sweep, -sweep); }
            else g.DrawArc(&lit, cx - r - 5, cy - r - 5, 2 * r + 10, 2 * r + 10, 135, n * 270);
            SolidBrush cap(hot ? skin().track : skin().knob); g.FillEllipse(&cap, cx - r, cy - r, 2 * r, 2 * r); Pen edge(skin().line, 1); g.DrawArc(&edge, cx - r, cy - r, 2 * r, 2 * r, 0, 360);
            const float a = (135 + n * 270) * 3.14159265f / 180; Pen hand(skin().text, 2.2f); g.DrawLine(&hand, cx + std::cos(a) * r * .35f, cy + std::sin(a) * r * .35f, cx + std::cos(a) * r * .9f, cy + std::sin(a) * r * .9f);
        }
        text(g, valueText(c), {k.b.x - 8, k.b.y + 94, k.b.w + 16, 18}, 13, skin().text);
    }
    std::wstring hintOf(int c) { // one line on what the control under the mouse does
        const Ctl& k = ctls[c]; const int m = std::clamp((int)std::lround(sound().model), 0, kNumModels - 1);
        if (k.of == OfAggro) return L"The whole kit: 50 as made, down mellow, up driven and clipped.";
        if (k.of == OfEvery) switch (k.field) {
            case 5: return L"The drum's own tone: the boom of a kick, the ring of a tom.";
            case 3: return L"Darker and softer to the left, brighter and harder to the right.";
            case 4: return L"The stick or beater: more click at the start of each hit.";
            case 6: return L"The noise in it: snare wires, a cymbal's wash, a clap's air.";
            case 7: return L"Drives the sound into saturation, from warm to broken.";
            case 15: return L"A slower start: the hit fades in instead of striking.";
            case 18: return L"Each hit a little different, as a player's are.";
        }
        if (k.of == OfSound) return k.field == 10 ? kCharHints[m] : k.field == 11 ? kSpreadHints[m] : kSoundHints[k.field];
        if (k.of == OfMaster) return kMasterHints[k.field];
        if (k.of == OfTouch) return k.field < kTouch ? kTouchHints[k.field] : kTuneHints[std::min(k.field - kTouch, kTunes - 1)];
        if (k.field == 17) return host.insideFL() ? L"The mixer track this pad plays on, counted from the channel's own track." : host.outputs() > 1 ? L"The output this pad plays on." : L"The app has one output: pads play on Main.";
        return kPadHints[k.field];
    }
    std::wstring hintText() {
        if (hover >= 0 && hover < (int)ctls.size()) { const Ctl& k = ctls[hover]; std::wstring l = k.of == OfAggro ? L"Aggro" : k.of == OfTouch ? toWide(paramName(kTouchParam + k.field)) : k.of == OfMaster ? toWide(kMasterFields[k.field].name) : k.of == OfEvery || tab == TabQuick ? std::wstring(k.label) : k.of == OfSound && k.field >= 20 ? L"Vel range" : labelOf(hover); return l + L": " + valueText(hover) + L"\n" + hintOf(hover); }
        if (hover >= 1000 && hover < 2000) return L"Click a pad to hear and select it: higher up is harder.\nDrag it onto another pad to swap them. Right-click for more.";
        if (hover == 3000) return L"The selected pad's hit.\nDrag it out of the window to get it as a WAV file.";
        if (hover == 3001) return d.groove.count ? L"The groove, one row for each pad it plays.\nDrag it out of the window to get it as a MIDI file with this kit's notes." : L"Grooves are drum patterns for every kit.\nClick to pick one.";
        if (hover == 2000 + BGPlay) return L"Plays the groove on its own, at the song's tempo.\nClick again to stop.";
        if (hover == 2000 + BGroove || hover == 2000 + BGPrev || hover == 2000 + BGNext) return L"Grooves: patterns in the style of each kit, each with variations (Intro, Break, Fill...). This kit's own come first.\nSpeed, Swing and Feel at the top of the menu change how any groove is played, also in its MIDI.";
        if (hover == 2000 + BGRoll) return L"Puts the groove into the piano roll of this channel, with this kit's notes.\nWith song switches off, so the groove does not play twice.";
        if (hover == 2000 + BGSong) return L"On: the groove starts and stops with the song and keeps to its bars.\nOff: it plays only from its own Play button.";
        if (hover == 2000 + BSendAll) return host.insideFL() ? L"Sends pads to their own mixer tracks,\ncounted from this channel's track." : L"Sends pads to their own outputs.";
        if (hover == 2000 + BTouchTab) return L"Touch: how the kit is played. Brush pressure and sweep speed, the toms' glide and shell,\nand how the grooves' percussion leans and how loud their ghost strokes are.";
        if (hover == 2000 + BFlairTab) return L"Flair: adds fills, variations, extra hits and pauses to the groove,\nso it becomes an eight-bar part of its own. A dot shows when it is on.";
        if (hover >= 2000 + BFx && hover <= 2000 + BFxLast) return L"FX states: Dry has no reverb, echo or bus compression. Room, Mix and Big add more space and glue.\nAGGRO works in all four. Knobs you turn on MASTER and PAD are kept in the state you are in.";
        if (hover == 2000 + BFlairOn) return L"Switches Flair on and off. Off, the groove plays as it was written.";
        if (hover == 2000 + BFlairRoll) return L"Deals a new version with the same settings.\nThe version you have is saved with the project and goes into the piano roll and MIDI as you hear it.";
        if (hover >= 2000 + BFlairCell && hover <= 2000 + BFlairLast) { static const wchar_t* const h[4] = {L"How often it comes: never, or in the last bar of every 1, 2, 4 or 8 bars.", L"How long it lasts: half a beat, a beat, half a bar or the whole bar.", L"Where in the bar it sits: at the start, in the middle or at the end.", L"How much it changes the groove."}; return std::wstring(h[(hover - 2000 - BFlairCell) % 4]) + L"\nClick for the next choice, right-click for the one before."; }
        if (hover == 2000 + BUndo) return L"Undo: takes back the last change to the kit, fifty steps deep.";
        if (hover == 2000 + BRedo) return L"Redo: brings back what Undo took away.";
        if (hover == 2000 + BKit) return L"Kits: 15 drum kits, 8 percussion kits and your own, in categories.\nDrop a kit, category or sound file on the window to add it.";
        if (hover == 2000 + BName) return L"The selected pad. Click to rename it.";
        if (hover >= 2000 + BLayer && hover < 2000 + BLayer + kLayers) return L"Up to four layers for each pad, each with its own sound and velocity range.\nRight-click to copy, paste or split the velocity evenly.";
        if (hover >= 2000 + BBank && hover < 2000 + BBank + kBanks) return L"Four banks of 16 pads. Bank A plays notes " + noteName(kFirstNote) + L" to " + noteName(kFirstNote + 15) + L",\nB, C and D the next 16 notes each.";
#ifdef __APPLE__
        return L"Drag a knob up or down. Shift is finer, a double-click resets.\nCommand+click types a value. Bank A plays the notes from " + noteName(kFirstNote) + L" up.";
#else
        return L"Drag a knob up or down. Shift is finer, a double-click resets.\nCtrl+click types a value. Bank A plays the notes from " + noteName(kFirstNote) + L" up.";
#endif
    }
    // 1.0.6: what never changes (the wall, the ice, the band with the name) is drawn once and kept; a redraw copies it back
    // under whatever changed, instead of drawing the whole rink again for one glowing pad.
    void backdrop(Graphics& g, const Skin& s) {
        { LinearGradientBrush wall(PointF(0, 0), PointF(0, (float)H), s.top, s.bottom); g.FillRectangle(&wall, 0.f, 0.f, (float)W, (float)H); }
        rink(g);
        // the band along the top, and the name on a sticker of its own
        if (inDamage({0, 0, (float)W, 62})) {
            SolidBrush head(s.head); g.FillRectangle(&head, 0.f, 0.f, (float)W, 60.f); SolidBrush edge(s.accent); g.FillRectangle(&edge, 0.f, 60.f, (float)W, 3.f);
            std::vector<PointF> v; stickerShape(v, 3, 152, 33, 128, -.035f, 1); for (auto& p : v) p.Y = 33 + (p.Y - 33) * .27f; SolidBrush sh(Color(80, 0, 0, 0)); for (auto& p : v) { p.X += 2; p.Y += 3; } g.FillPolygon(&sh, v.data(), 4); for (auto& p : v) { p.X -= 2; p.Y -= 3; }
            SolidBrush rim(Color(255, 250, 250, 246)); g.FillPolygon(&rim, v.data(), 4);
            stickerShape(v, 3, 152, 33, 122, -.035f, 1); for (auto& p : v) p.Y = 33 + (p.Y - 33) * .24f; SolidBrush fill(Color(255, 255, 208, 0)); g.FillPolygon(&fill, v.data(), 4);
            text(g, L"NIILBONGO", {30, 14, 244, 36}, 30, Color(255, 18, 20, 19), StringAlignmentCenter, FontStyleBold);
            // 1.0.3: the band is the boards of a rink: seams between its panels, and two crossed sticks over a puck beside the name
            { Pen seam(Color(34, 0, 0, 0), 1); for (float x = 430; x < W; x += 152) g.DrawLine(&seam, x, 0.f, x, 60.f); }
            { const float cx = 294, cy = 30; const Color wood = s.headText; Pen shaft(wood, 3.2f), dark(Color(90, 0, 0, 0), 3.2f);
              for (int side = -1; side <= 1; side += 2) { const float x0 = cx + side * 13, y0 = cy - 19, x1 = cx - side * 9, y1 = cy + 12, x2 = cx - side * 19, y2 = cy + 15; // handle top, heel, toe of the blade
                  g.DrawLine(&dark, x0 + 1, y0 + 2, x1 + 1, y1 + 2); g.DrawLine(&shaft, x0, y0, x1, y1); g.DrawLine(&shaft, x1, y1, x2, y2); }
              SolidBrush rubber(Color(255, 18, 20, 19)), top(Color(255, 58, 62, 64)); g.FillEllipse(&rubber, cx - 8, cy + 11, 16.f, 8.f); g.FillEllipse(&top, cx - 8, cy + 9, 16.f, 7.f); }
        }
    }
    void tidyDamage() { // many small changes at once cost more than one larger one
        if (all || damage.size() < 2) return;
        Box u = damage[0]; float sum = 0; for (const Box& k : damage) { const float x1 = std::max(u.x + u.w, k.x + k.w), y1 = std::max(u.y + u.h, k.y + k.h); u.x = std::min(u.x, k.x); u.y = std::min(u.y, k.y); u.w = x1 - u.x; u.h = y1 - u.y; sum += k.w * k.h; }
        const float ua = u.w * u.h, whole = (float)W * H;
        if (ua < 1.5f * sum || damage.size() > 6) { if (ua > (damage.size() > 6 ? .6f : .85f) * whole) { all = true; damage.clear(); } else damage = {u}; }
    }
    Area paint(Graphics& g, bool fresh) {
        if (!family) pickFont();
        if (fresh) { all = true; damage.clear(); }
        if (!all && damage.empty()) return {};
        tidyDamage(); const Skin& s = skin();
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
        if (!all) { const float sc = scale(); auto cell = [&](const Box& k) { const Area a = device(k); return RectF(a.x / sc, a.y / sc, a.w / sc, a.h / sc); }; Region r(cell(damage[0])); for (size_t i = 1; i < damage.size(); ++i) r.Union(cell(damage[i])); g.SetClip(&r); }
#else
        backdrop(g, s);
#endif
        button(g, BPrev, L"\x2039", false, 20); button(g, BNext, L"\x203A", false, 20); button(g, BMenu, L"\x2261", false, 22);
        for (int u = 0; u < 2; ++u) { const int id = u ? BRedo : BUndo; const Box& q = btn[id]; if (!inDamage(q)) continue; const bool can = !(u ? redo : undo).empty(); button(g, id, L""); // a curved arrow each, drawn so that no font is needed
            const float cx = q.x + q.w / 2, cy = q.y + q.h / 2 + 2, dir = u ? 1.f : -1.f; Pen arc(can ? s.text : fade(s.soft, 110), 2.2f); g.DrawArc(&arc, cx - 8, cy - 8, 16.f, 16.f, u ? 180.f : 250.f, 110.f);
            PointF t[3] = {PointF(cx + dir * 12, cy - 1), PointF(cx + dir * 4, cy - 3), PointF(cx + dir * 9, cy - 9)}; SolidBrush tip(can ? s.text : fade(s.soft, 110)); g.FillPolygon(&tip, t, 3); }
        if (inDamage(btn[BKit])) { button(g, BKit, L""); const int f = factoryIndex(); const std::wstring kind = f >= 0 ? (d.kit.kind == DrumKit ? L"Drum kit" : L"Percussion kit") : L"My kit";
            text(g, toWide(d.kit.name), {btn[BKit].x + 12, btn[BKit].y, btn[BKit].w - 120, btn[BKit].h}, 17, s.text, StringAlignmentNear, FontStyleBold); text(g, kind, {btn[BKit].x + btn[BKit].w - 130, btn[BKit].y, 104, btn[BKit].h}, 12.5f, s.soft, StringAlignmentFar);
            const Box& q = btn[BKit]; PointF t[3] = {PointF(q.x + q.w - 19, q.y + q.h / 2 - 3), PointF(q.x + q.w - 9, q.y + q.h / 2 - 3), PointF(q.x + q.w - 14, q.y + q.h / 2 + 3)}; SolidBrush o(s.accent); g.FillPolygon(&o, t, 3); }
        if (inDamage(meterBox)) { // level: full width is the limiter's ceiling; the right end lights up while the limiter works
            const Box& m = meterBox; const float db = seenMeter > 0 ? 20 * std::log10(seenMeter) : -60, f = std::clamp((db + 48) / 47, 0.f, 1.f); SolidBrush tr(fade(s.track, 255)), lv(s.accent), hot(Color(255, 232, 72, 40));
            const int segs = 32; const float sw = m.w / segs; // 1.0.3: lamps in a row, as on a scoreboard; the last ones red, the very last the limiter's
            for (int i = 0; i < segs; ++i) { const bool on = (i + .5f) / segs <= f, last = i == segs - 1; g.FillRectangle(last ? (seenLimit < .97f ? &hot : &tr) : on ? (i >= segs - 4 ? &hot : &lv) : &tr, m.x + i * sw, m.y + 12, sw - 2, 10.f); }
        }
        for (int i = 0; i < kPadsPerBank; ++i) drawPad(g, i);
        for (int b = 0; b < kBanks; ++b) { bool some = false, hit = false; for (int i = 0; i < kPadsPerBank; ++i) { some |= !d.kit.pad[b * kPadsPerBank + i].empty(); hit |= lit[b * kPadsPerBank + i] > 0; }
            button(g, BBank + b, std::wstring(1, L'A' + b), b == bank, 16); if (inDamage(btn[BBank + b]) && some && b != bank) { SolidBrush dot(hit ? s.text : s.accent); g.FillEllipse(&dot, btn[BBank + b].x + btn[BBank + b].w - 11, btn[BBank + b].y + 5, 6.f, 6.f); } }
        button(g, BSendAll, host.insideFL() ? L"Pads to mixer tracks" : L"Pads to outputs");
        // the groove strip
        { const bool going = d.grooveAt.load() >= 0 || d.grooveOn.load(); const Box& q = btn[BGPlay];
          if (inDamage(q)) { button(g, BGPlay, L"", going); SolidBrush ink(going ? s.onAccent : s.text); const float cx = q.x + q.w / 2, cy = q.y + q.h / 2;
              if (going) g.FillRectangle(&ink, cx - 6, cy - 6, 12.f, 12.f); else { PointF t[3] = {PointF(cx - 5, cy - 8), PointF(cx + 8, cy), PointF(cx - 5, cy + 8)}; g.FillPolygon(&ink, t, 3); } } }
        button(g, BGPrev, L"\x2039", false, 18); button(g, BGNext, L"\x203A", false, 18); if (shown(BGRoll)) button(g, BGRoll, L"To piano roll", false, 12.5f); if (shown(BGSong)) button(g, BGSong, L"With song", d.follow.load(), 12.5f); else if (inDamage(btn[BGSong])) text(g, L"Space plays", btn[BGSong], 12, s.soft);
        if (inDamage(btn[BGroove])) { const Box& q = btn[BGroove]; button(g, BGroove, L""); const bool some = d.groove.count > 0; char t[24]; std::snprintf(t, sizeof t, "%d bpm%s", (int)std::lround(d.groove.bpm), d.gSpeed == 0 ? " /2" : d.gSpeed == 2 ? " x2" : "");
            text(g, some ? toWide(d.groove.name) : L"No groove", {q.x + 10, q.y, q.w - 98, q.h}, 14.5f, some ? s.text : s.soft, StringAlignmentNear, FontStyleBold); if (some) text(g, toWide(t), {q.x + q.w - 100, q.y, 76, q.h}, 12, s.soft, StringAlignmentFar);
            PointF a[3] = {PointF(q.x + q.w - 18, q.y + q.h / 2 - 3), PointF(q.x + q.w - 8, q.y + q.h / 2 - 3), PointF(q.x + q.w - 13, q.y + q.h / 2 + 3)}; SolidBrush o(s.accent); g.FillPolygon(&o, a, 3); }
        if (inDamage(grooveBox)) { // the pattern: a row for each pad it plays, a column for each sixteenth
            const Box& q = grooveBox; plate(g, q, s.panel, hover == 3001 ? s.accent : s.line, 8); const nb::Pattern& p = d.groove;
            if (!p.count) text(g, L"Grooves: drum patterns for every kit. Click to pick one.", q, 12.5f, s.soft);
            else { int rows[kPads], n = 0; bool used[kPads] = {}; for (int i = 0; i < p.count; ++i) used[p.hit[i].pad % kPads] = true; for (int i = 0; i < kPads; ++i) if (used[i]) rows[i] = n++; else rows[i] = -1;
                const float x0 = q.x + 8, w = q.w - 16, cw = w / p.steps, y0 = q.y + 5, rh = (q.h - 10) / std::max(n, 4), at = d.grooveAt.load();
                SolidBrush bar(fade(s.line, 150)); for (int b = 4; b < p.steps; b += 4) g.FillRectangle(&bar, x0 + b * cw - .5f, b % 16 ? q.y + q.h - 8 : q.y + 4, 1.f, b % 16 ? 4.f : q.h - 8);
                for (int i = 0; i < p.count; ++i) { const GrooveHit& h = p.hit[i]; SolidBrush dot(fade(at >= 0 && (int)at == h.step ? s.text : s.accent, (int)(90 + 165 * h.vel))); g.FillRectangle(&dot, x0 + h.at * cw + 1, y0 + (n - 1 - rows[h.pad % kPads]) * rh, std::max(2.f, cw - 2), std::max(1.5f, rh - 1)); }
                if (at >= 0) { SolidBrush head(s.text); g.FillRectangle(&head, x0 + at * cw, q.y + 3, 1.5f, q.h - 6); } }
        }
        // the page
        const Box page{kPageX, kPageY + 34, kPageW, kPageH - 34};
        if (all) plate(g, page, s.panel, s.line, 8);
        else { bool edge = false; SolidBrush flat(s.panel); /* 1.0.6: a change well inside the page only needs its own patch of the page's colour */
            for (const Box& k : damage) { if (!(page.x < k.x + k.w && k.x < page.x + page.w && page.y < k.y + k.h && k.y < page.y + page.h)) continue;
                if (s.panel.GetA() == 255 && k.x > page.x + 12 && k.y > page.y + 12 && k.x + k.w < page.x + page.w - 12 && k.y + k.h < page.y + page.h - 12) g.FillRectangle(&flat, k.x - 2, k.y - 2, k.w + 4, k.h + 4); else edge = true; }
            if (edge) plate(g, page, s.panel, s.line, 8); }
        button(g, BQuick, L"QUICK", tab == TabQuick, 13); button(g, BSound, L"SOUND", tab == TabSound, 13); button(g, BPadTab, L"PAD", tab == TabPad, 13); button(g, BMaster, L"MASTER", tab == TabMaster, 13); button(g, BTouchTab, L"TOUCH", tab == TabTouch, 13); button(g, BFlairTab, L"FLAIR", tab == TabFlair, 13);
        if (inDamage(btn[BFlairTab]) && d.flair.on && tab != TabFlair) { SolidBrush dot(s.accent); g.FillEllipse(&dot, btn[BFlairTab].x + btn[BFlairTab].w - 10, btn[BFlairTab].y + 4, 6.f, 6.f); }
        if (inDamage(btn[BName])) { button(g, BName, L""); const std::wstring nm = pad().empty() ? L"Empty pad" : toWide(pad().name); text(g, std::wstring(1, L'A' + sel / kPadsPerBank) + std::to_wstring(sel % kPadsPerBank + 1) + L"   " + nm, {btn[BName].x + 10, btn[BName].y, btn[BName].w - 20, btn[BName].h}, 14, s.text, StringAlignmentNear, FontStyleBold); }
        if (tab == TabSound) {
            for (int l = 0; l < kLayers; ++l) { button(g, BLayer + l, std::to_wstring(l + 1), l == layer); if (inDamage(btn[BLayer + l]) && pad().layer[l].on > .5f && l != layer) { SolidBrush dot(s.accent); g.FillEllipse(&dot, btn[BLayer + l].x + btn[BLayer + l].w - 11, btn[BLayer + l].y + 5, 6.f, 6.f); } }
            button(g, BLayerOn, sound().on > .5f ? L"Layer on" : L"Layer off", sound().on > .5f, 12.5f);
            if (inDamage({kPageX + 276, kPageY + 42, 244, 28})) text(g, L"Layers: each plays in its own Vel range", {kPageX + 276, kPageY + 42, 242, 28}, 12, s.soft, StringAlignmentFar);
        } else if (tab == TabQuick) {
            button(g, BMute, L"Mute", pad().fx.mute > .5f, 13); button(g, BSolo, L"Solo", pad().fx.solo > .5f, 13);
            if (inDamage({kPageX + 170, kPageY + 42, 350, 28})) text(g, L"The pad's character. Every detail is on SOUND and PAD", {kPageX + 170, kPageY + 42, 350, 28}, 12, s.soft, StringAlignmentFar);
            { const Box cap{kPageX + 12, kPageY + 368, 142, 22}; if (inDamage(cap)) text(g, L"FX", cap, 17, s.accent, StringAlignmentCenter, FontStyleBold); } /* 1.0.8: the whole kit's effects in one click */
            for (int i = 0; i < kFxStates; ++i) button(g, BFx + i, toWide(kFxNames[i]), d.kit.fxIndex() == i, 13.5f);
            { const Box say{kPageX + 360, kPageY + 398, kPageW - 374, 82}; if (inDamage(say)) { static const wchar_t* const what[kFxStates][2] = {{L"Dry: no reverb or echo,", L"ready for your own effects"}, {L"Room: a short natural", L"room with light glue"}, {L"Mix: the kit as produced,", L"reverb, echo and glue"}, {L"Big: a large space,", L"longer echo, more glue"}}; const int i = d.kit.fxIndex(); text(g, what[i][0], {say.x, say.y + 8, say.w, 20}, 12, s.soft, StringAlignmentNear); text(g, what[i][1], {say.x, say.y + 28, say.w, 20}, 12, s.soft, StringAlignmentNear); } }
        } else if (tab == TabPad) {
            button(g, BMute, L"Mute", pad().fx.mute > .5f, 13); button(g, BSolo, L"Solo", pad().fx.solo > .5f, 13);
            if (inDamage({kPageX + 170, kPageY + 42, 350, 28})) text(g, L"The pad's own effects and where it goes", {kPageX + 170, kPageY + 42, 350, 28}, 12, s.soft, StringAlignmentFar);
        } else if (tab == TabTouch) { // 1.0.11 (Eetu's brief): the whole kit's touch, 50 % as made
            static const wchar_t* const caption[3] = {L"BRUSHES AND TOMS", L"GROOVES", L"TUNING"}; static const float rule[3] = {136, 70, 62}; // 1.0.13: the tuning row
            for (int r = 0; r < 3; ++r) { const Box c{kPageX + 14, kMasterY - 21 + r * kMasterPitch, kPageW - 28, 18}; if (!inDamage(c)) continue; text(g, caption[r], c, 11.5f, s.soft, StringAlignmentNear, FontStyleBold); Pen pn(s.line, 1); g.DrawLine(&pn, c.x + rule[r], c.y + 9.5f, c.x + c.w, c.y + 9.5f); }
            const Box note1{kPageX + 3 + 4 * 75 + 16, kMasterY + 31, 200, 58}, note2{kPageX + 3 + 2 * 75 + 16, kMasterY + kMasterPitch + 31, 340, 58}, note3{kPageX + 3 + 5 * 75 + 16, kMasterY + 2 * kMasterPitch + 31, 126, 58};
            if (inDamage(note3)) { text(g, L"Each group of pads,", {note3.x, note3.y, note3.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"set on the Pad tab.", {note3.x, note3.y + 18, note3.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"Cymbals stay as made.", {note3.x, note3.y + 36, note3.w, 18}, 12, s.soft, StringAlignmentNear); }
            if (inDamage(note1)) { text(g, L"Every brush sweep and every tom", {note1.x, note1.y, note1.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"in the kit. 50 % is the kit as", {note1.x, note1.y + 18, note1.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"made.", {note1.x, note1.y + 36, note1.w, 18}, 12, s.soft, StringAlignmentNear); }
            if (inDamage(note2)) { text(g, L"How far the percussion leans ahead of the beat and", {note2.x, note2.y, note2.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"drifts, and how loud the ghost strokes are. In the", {note2.x, note2.y + 18, note2.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"piano roll and MIDI too.", {note2.x, note2.y + 36, note2.w, 18}, 12, s.soft, StringAlignmentNear); }
        } else if (tab == TabFlair) { // 1.0.5 (Eetu): fills, variations, hits and pauses for the groove, each with how often, how long, where and how much
            button(g, BFlairOn, d.flair.on ? L"Flair on" : L"Flair off", d.flair.on != 0, 13); button(g, BFlairRoll, L"Roll again", false, 13);
            if (inDamage({kPageX + 226, kPageY + 46, 290, 30})) text(g, L"Makes the groove an eight-bar part of its own", {kPageX + 226, kPageY + 46, 290, 30}, 12, s.soft, StringAlignmentFar);
            static const wchar_t* const head[4] = {L"HOW OFTEN", L"HOW LONG", L"WHERE", L"AMOUNT"}; static const wchar_t* const row[4] = {L"Fills", L"Variations", L"Hits", L"Pauses"};
            for (int c = 0; c < 4; ++c) { const Box h{btn[BFlairCell + c].x, kPageY + 100, 98, 20}; if (inDamage(h)) text(g, head[c], h, 11.5f, s.soft, StringAlignmentCenter, FontStyleBold); }
            for (int r = 0; r < 4; ++r) { const Box l{kPageX + 14, btn[BFlairCell + r * 4].y, 90, 38}; if (inDamage(l)) text(g, row[r], l, 14, d.flair.on && d.flair.part[r].every ? s.text : s.soft, StringAlignmentNear, FontStyleBold);
                for (int c = 0; c < 4; ++c) button(g, BFlairCell + r * 4 + c, flairLabel(r * 4 + c), c == 0 && d.flair.on && d.flair.part[r].every, 12.5f); }
            const Box note{kPageX + 14, kPageY + 352, kPageW - 28, 120};
            if (inDamage(note)) { static const wchar_t* const line[4] = {L"Fills: a run on the snare and toms. From 50 % a crash follows on the next bar.", L"Variations: hits moved, dropped or accented.   Hits: quiet extra notes.", L"Pauses: the groove drops out. At 100 % everything, below that a few hits stay.", L"Click a box for the next choice, right-click for the one before. Roll again deals a new version."};
                for (int i = 0; i < 4; ++i) text(g, line[i], {note.x, note.y + i * 22.f + (i == 3 ? 12 : 0), note.w, 20}, 12, s.soft, StringAlignmentNear); }
        } else {
            static const wchar_t* const caption[3] = {L"REVERB BUS", L"DELAY BUS", L"MAIN OUTPUT"};
            for (int r = 0; r < 3; ++r) { const Box c{kPageX + 14, kMasterY - 21 + r * kMasterPitch, kPageW - 28, 18}; if (!inDamage(c)) continue; text(g, caption[r], c, 11.5f, s.soft, StringAlignmentNear, FontStyleBold); Pen pn(s.line, 1); g.DrawLine(&pn, c.x + 96, c.y + 9.5f, c.x + c.w, c.y + 9.5f); }
            const Box note1{kPageX + 3 + 4 * 75 + 16, kMasterY + 40, 200, 40}, note2{kPageX + 3 + 5 * 75 + 16, kMasterY + kMasterPitch + 31, 126, 58};
            if (inDamage(note1)) { text(g, L"Pads send here with the Reverb", {note1.x, note1.y, note1.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"knob on their Pad tab.", {note1.x, note1.y + 18, note1.w, 18}, 12, s.soft, StringAlignmentNear); }
            if (inDamage(note2)) { text(g, L"Pads send here with", {note2.x, note2.y, note2.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"the Delay knob on", {note2.x, note2.y + 18, note2.w, 18}, 12, s.soft, StringAlignmentNear); text(g, L"their Pad tab.", {note2.x, note2.y + 36, note2.w, 18}, 12, s.soft, StringAlignmentNear); }
        }
        const bool off = tab == TabSound && sound().on < .5f;
        for (size_t c = 0; c < ctls.size(); ++c) knob(g, (int)c);
        if (off && inDamage(page)) { SolidBrush veil(fade(s.panel, 170)); g.FillRectangle(&veil, kPageX + 2, kPageY + 78, kPageW - 4, kPageH - 82); text(g, pad().empty() ? L"An empty pad. Switch the layer on to start a sound, or paste a pad here." : L"This layer is off.", {kPageX, kPageY + 240, kPageW, 30}, 15, s.text); }
        // the foot: hints on the left, the hit's picture on the right
        if (inDamage(hintBox)) { const std::wstring t = hintText(); const size_t nl = t.find(L'\n'); text(g, t.substr(0, nl), {hintBox.x + 2, hintBox.y + 6, hintBox.w, 20}, 13.5f, s.text, StringAlignmentNear); if (nl != std::wstring::npos) text(g, t.substr(nl + 1), {hintBox.x + 2, hintBox.y + 28, hintBox.w, 20}, 12.5f, s.soft, StringAlignmentNear); }
        if (inDamage(waveBox)) {
            plate(g, waveBox, s.panel, hover == 3000 ? s.accent : s.line, 8); const float mid = waveBox.y + waveBox.h / 2, half = waveBox.h / 2 - 6;
            if (wave.empty()) text(g, pad().empty() ? L"" : L"...", waveBox, 13, s.soft);
            else { Pen pn(s.accent, 1); const int cols = (int)wave.size() / 2; float top = .05f; for (float x : wave) top = std::max(top, std::fabs(x));
                for (int i = 0; i < cols; ++i) { const float x = waveBox.x + 8 + (waveBox.w - 16) * i / cols, lo = wave[2 * i] / top, hi = wave[2 * i + 1] / top; g.DrawLine(&pn, x, mid - hi * half - .5f, x, mid - lo * half + .5f); }
                char t[40]; std::snprintf(t, sizeof t, "%.2f s   drag out as WAV", waveSeconds); text(g, toWide(t), {waveBox.x, waveBox.y + 2, waveBox.w - 10, 16}, 11.5f, s.soft, StringAlignmentFar); }
        }
        Area a{0, 0, width(), height()}; if (!all) { Box u = damage[0]; for (const Box& k : damage) { const float x1 = std::max(u.x + u.w, k.x + k.w), y1 = std::max(u.y + u.h, k.y + k.h); u.x = std::min(u.x, k.x); u.y = std::min(u.y, k.y); u.w = x1 - u.x; u.h = y1 - u.y; } a = device(u); }
        all = false; damage.clear(); return a;
    }

    DrumHost& host; Drums& d; std::unique_ptr<PanelWindow> win; std::unique_ptr<FontFamily> family;
#ifdef _WIN32
    std::map<int, std::unique_ptr<Font>> fonts; std::unique_ptr<StringFormat> formats[3];
#endif
    std::vector<Ctl> ctls; Box btn[kNumBtns] = {}, meterBox{}, hintBox{}, waveBox{}, grooveBox{}; int seenStep = -1, seenFx = -1; bool grabGroove = false;
    int tab = TabQuick, bank = 0, sel = 0, layer = 0, hover = -1, grab = -1, grabPad = -1, dropPad = -1, typeCtl = -1, seenRevision = -1; Typing typing = NoTyping;
    std::vector<float> seenValue; std::vector<Kit> undo, redo; Kit held; std::vector<uint8_t> heldImage, pendingImage; int undoTick = 0;
    float grabStart = 0, downX = 0, downY = 0, lit[kPads] = {}, seenMeter = 0, seenLimit = 1, waveSeconds = 0; bool moved = false, grabWave = false, waveDirty = true, haveClip = false, haveLayer = false; uint32_t waveAt = 0;
    std::vector<float> wave; Pad clip; Sound layerClip;
    bool all = true; std::vector<Box> damage;
#ifdef _WIN32
    std::unique_ptr<Bitmap> back; int backSkin = -1, backW = 0, backH = 0;
#endif
};

DrumPanel* DrumPanel::create(void* parent, DrumHost& host) { return new DrumPanelImpl(parent, host); }
