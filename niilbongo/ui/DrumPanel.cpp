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
     {255, 244, 246, 244}, {255, 168, 176, 172}, {255, 255, 208, 0}, {255, 16, 18, 17}, {255, 72, 78, 80}, {255, 46, 50, 52}, {255, 250, 250, 246}, 0, {150, 28, 31, 32}},
    {L"Light", {255, 244, 243, 236}, {255, 226, 225, 215}, {255, 255, 255, 255}, {255, 0, 104, 56}, {255, 255, 255, 252}, {255, 196, 198, 188},
     {255, 22, 28, 24}, {255, 96, 106, 100}, {255, 0, 122, 64}, {255, 255, 255, 255}, {255, 208, 210, 200}, {255, 248, 248, 244}, {255, 255, 255, 255}, 0, {255, 200, 203, 192}},
    {L"Dark", {255, 18, 19, 20}, {255, 8, 9, 9}, {255, 24, 27, 26}, {255, 255, 208, 0}, {255, 24, 26, 26}, {255, 58, 64, 62},
     {255, 230, 234, 230}, {255, 132, 142, 137}, {255, 255, 208, 0}, {255, 16, 18, 17}, {255, 54, 60, 58}, {255, 36, 40, 39}, {255, 214, 216, 210}, 46, {150, 24, 26, 26}},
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
    L"How long the noise lasts.", L"Low, band or high noise, or the bursts of a clap.", L"Sharpness of the noise filter.", L"Fade-in time: zero for drums, longer for swells and risers.",
    L"How much louder a harder hit is.", L"How much brighter a harder hit is.", L"Small changes from hit to hit, so repeats do not sound like a machine.", L"Level of this layer.",
    L"This layer plays for hits from this strength (0 to 127)...", L"...up to this strength.", L"", L""};
static const wchar_t* const kCharHints[kNumModels] = {
    L"From a round sine to a triangle with more edge.", L"How much the second oscillator bends the first: clean to clangy.", L"Adds ring modulation between the six oscillators: more clang.", L"From square waves to softer triangles.",
    L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.", L"From skin or wood, which lose their overtones fast, to metal, which keeps them.",
    L"More breath noise and a shorter ring.", L"How fast the string loses its brightness.", L"How much the highs swell in after the stick lands: a ride's ping to the left, a crash's wash to the right."};
static const wchar_t* const kSpreadHints[kNumModels] = {
    L"The curve of the pitch fall: lingering to the left, dropping at once to the right.", L"The pitch of the second oscillator against the first, from half to eight times.", L"Pulls the six oscillators together or apart.", L"The distance between the two oscillators, from unison to an octave.",
    L"Where the mallet strikes: the edge to the left, the middle to the right.", L"Where the mallet strikes: the edge to the left, the middle to the right.", L"Where the mallet strikes: the end to the left, the middle to the right.", L"Where the mallet strikes: the rim to the left, the waist to the right.",
    L"Moves the breath to higher harmonics, like blowing harder.", L"Where the string is plucked: near its end to the left, the middle to the right.", L"Where the stick lands: the bell to the left, the edge to the right."};
static const wchar_t* const kPadHints[PadFx::kCount] = {
    L"The pad's volume.", L"Left or right.", L"Tunes the whole pad, in semitones.", L"Makes the whole pad shorter or longer.", L"The pad's filter: off, low pass, band pass or high pass.", L"Where the filter works.", L"Emphasis at the cutoff.",
    L"Drive warms, Crush lowers the bit depth and sample rate, Fold wraps the wave over itself.", L"How much grit.", L"Transient shaper: more or less of the hit's start.", L"Transient shaper: more or less of its tail.",
    L"Low shelf at 110 Hz.", L"The middle band, at the frequency of the next knob.", L"Centre of the middle band.", L"High shelf at 7 kHz.", L"Send to the reverb bus.", L"Send to the delay bus.", L"",
    L"Pads in the same group cut each other, as a closed hat cuts the open one.", L"The note that plays this pad.", L"", L"", L""};
static const wchar_t* const kMasterHints[kNumMaster] = {
    L"Volume of the main output.", L"The size of the room.", L"How long the reverb rings.", L"Darker or brighter reverb.", L"Level of the reverb bus.", L"Delay time, in step with the song's tempo.", L"How many repeats.",
    L"Darker or brighter repeats.", L"Level of the delay bus.", L"Repeats jump between left and right.", L"Compressor on the main output: tighter and denser.", L"Lets more of each hit's start through the compressor.",
    L"Tape saturation: rounds the peaks and thickens the lows.", L"Slow, gentle compression that holds the kit together.", L"Keeps the main output below full scale.", L"How much the playing strength matters, for the whole kit."};

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class DrumPanelImpl : public DrumPanel, public PanelEvents {
    enum Tab { TabSound, TabPad, TabMaster, TabQuick };
    enum Target { OfSound, OfPad, OfMaster, OfEvery, OfAggro }; // OfEvery: a Sound field on every layer of the pad at once (the Quick tab)
    enum Kind { Knob, Switch, Number };
    struct Ctl { Target of; int field; Box b; const wchar_t* label; Kind kind = Knob; Box cell{}; }; // b: where the mouse takes it, cell: everything it draws
    enum Btn { BKit, BPrev, BNext, BMenu, BBank, BSound = BBank + kBanks, BPadTab, BMaster, BLayer, BLayerOn = BLayer + kLayers, BMute, BSolo, BSendAll, BName, BGPlay, BGPrev, BGroove, BGNext, BGSong, BGRoll, BQuick, kNumBtns };
    enum Typing { NoTyping, PadName, KitName, Value };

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

    // ---------- events ----------
    void onTimer() override {
        for (int w = 0; w < 2; ++w) { const uint32_t bits = d.hit[w].exchange(0); for (int b = 0; b < 32; ++b) if (bits >> b & 1) lit[w * 32 + b] = 1; }
        for (int i = 0; i < kPadsPerBank; ++i) { float& l = lit[bank * kPadsPerBank + i]; if (l > 0) { hurt(padBox(i)); l = l < .06f ? 0 : l * .78f; } }
        for (int i = 0; i < kPads; ++i) if (i / kPadsPerBank != bank && lit[i] > 0) { lit[i] = lit[i] < .06f ? 0 : lit[i] * .78f; hurt(btn[BBank + i / kPadsPerBank]); } // a hit in another bank blinks its letter
        const float m = std::max(d.outMeter[0].load(), d.outMeter[1].load()), lim = d.limiting.load(); if (std::fabs(m - seenMeter) > .003f || lim != seenLimit) { seenMeter = m; seenLimit = lim; hurt(meterBox); }
        if (d.revision != seenRevision) { seenRevision = d.revision; waveDirty = true; waveAt = 0; dirty(); }
        if (waveDirty && platform::ticks() - waveAt > 140) drawWave();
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
            select(index); grabPad = index; win->capture(true);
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
        for (int l = 0; l < kLayers; ++l) if (tab == TabSound && btn[BLayer + l].has(x, y)) { layer = l; layerMenu((int)(x * scale()), (int)(y * scale())); return; }
    }
    void onWheel(float x, float y, float steps, bool fine) override {
        const int c = ctlAt(x / scale(), y / scale()); if (c < 0) return;
        const SoundField& f = field(c); const int p = param(c); if (p >= 0) host.beginEdit(p);
        set(c, std::clamp(toNorm(f, *value(c)) + steps * (f.steps ? 1.f / f.steps : fine ? .004f : .02f), 0.f, 1.f)); if (p >= 0) host.endEdit(p);
    }
    void onDrop(const std::string& path) override { Kit k; if (loadKitFile(path, k)) { install(k); useKit(k); } else win->message(L"This file is not a NiilBongo kit."); }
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
        btn[BQuick] = {kPageX, kPageY, 84, 30}; btn[BSound] = {kPageX + 88, kPageY, 84, 30}; btn[BPadTab] = {kPageX + 176, kPageY, 84, 30}; btn[BMaster] = {kPageX + 264, kPageY, 84, 30};
        btn[BName] = {kPageX + 348, kPageY, kPageW - 348, 30};
        for (int l = 0; l < kLayers; ++l) btn[BLayer + l] = {kPageX + 12 + l * 44, kPageY + 42, 40, 28};
        btn[BLayerOn] = {kPageX + 12 + 4 * 44 + 6, kPageY + 42, 70, 28};
        btn[BMute] = {kPageX + 12, kPageY + 42, 70, 28}; btn[BSolo] = {kPageX + 88, kPageY + 42, 70, 28};
        meterBox = {700, 14, W - 62.f - 712, 34}; hintBox = {kPadX, 636, 456, 56}; waveBox = {kPageX, 636, kPageW, 56};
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
                                             {11, L"Low"}, {12, L"Mid"}, {13, L"Mid freq"}, {14, L"High"}, {18, L"Choke"}, {19, L"Note"}});
        else grid(OfMaster, kMasterY, kMasterPitch, {{MRevSize, L"Size"}, {MRevDecay, L"Decay"}, {MRevTone, L"Tone"}, {MRevLevel, L"Level"}, {-1, nullptr}, {-1, nullptr}, {-1, nullptr},
                                                     {MDlyTime, L"Time"}, {MDlyFeed, L"Feedback"}, {MDlyTone, L"Tone"}, {MDlyLevel, L"Level"}, {MDlyPing, L"Ping-pong"}, {-1, nullptr}, {-1, nullptr},
                                                     {MComp, L"Compressor"}, {MCompPunch, L"Punch"}, {MGlue, L"Glue"}, {MTape, L"Tape"}, {MLimit, L"Limiter"}, {MVelocity, L"Velocity"}, {MVolume, L"Volume"}});
        // Vel range is two numbers sharing a cell: where the layer's velocity range starts and ends
        for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].of == OfSound && ctls[i].field == 20) { Ctl& lo = ctls[i]; lo.kind = Number; lo.b = {lo.cell.x + 4, lo.cell.y + 34, 64, 26}; Ctl hi = lo; hi.field = 21; hi.label = nullptr; hi.b.y += 32; ctls.push_back(hi); break; }
    }
    bool shown(int b) const { if (b >= BLayer && b <= BLayerOn) return tab == TabSound; if (b == BMute || b == BSolo) return tab == TabPad || tab == TabQuick; if (b == BGSong) return !host.standalone(); if (b == BGRoll) return host.insideFL(); return true; } // the app has no song to follow
    int ctlAt(float x, float y) const { for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].b.has(x, y)) return (int)i; return -1; }
    int padAt(float x, float y) const { for (int i = 0; i < kPadsPerBank; ++i) if (padBox(i).has(x, y)) return i; return -1; }

    // ---------- values ----------
    Pad& pad() { return d.kit.pad[sel]; }
    Sound& sound() { return pad().layer[layer]; }
    const SoundField& field(int c) const { const Ctl& k = ctls[c]; if (k.of == OfAggro) return kAggroField; return k.of == OfSound || k.of == OfEvery ? kSoundFields[k.field] : k.of == OfPad ? kPadFields[k.field] : kMasterFields[k.field]; }
    int firstLayer() { for (int l = 0; l < kLayers; ++l) if (pad().layer[l].on > .5f) return l; return 0; } // the layer the Quick tab's knobs show
    float* value(int c) { const Ctl& k = ctls[c]; if (k.of == OfAggro) return &d.kit.aggro; return k.of == OfEvery ? &pad().layer[firstLayer()].f()[k.field] : k.of == OfSound ? &sound().f()[k.field] : k.of == OfPad ? &pad().fx.f()[k.field] : &d.kit.master[k.field]; }
    int param(int c) const { // the host parameter behind a control, or -1
        const Ctl& k = ctls[c]; if (k.of == OfAggro) return kAggroParam; if (k.of == OfMaster) return k.field; if (k.of == OfSound || k.of == OfEvery) return -1;
        for (int i = 0; i < kPadParams; ++i) if (kPadParamField[i] == k.field) return kNumMaster + sel * kPadParams + i;
        return -1;
    }
    float defaultOf(int c) const { const Ctl& k = ctls[c]; if (k.of == OfAggro) return .5f; if (k.of == OfSound || k.of == OfEvery) return Sound().f()[k.field]; if (k.of == OfPad) return k.field == 19 ? (float)(kFirstNote + sel) : PadFx().f()[k.field]; return kMasterDefaults[k.field]; }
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
            if (k.field == 18) return n == 0 ? L"Off" : L"Group " + std::to_wstring(n); if (k.field == 19) return noteName(n);
            if (k.field == 1) { formatParam(kNumMaster + PPan, v, t, sizeof t); return toWide(t); }
        }
        if (k.of == OfMaster || k.of == OfAggro) { formatParam(k.of == OfAggro ? kAggroParam : k.field, v, t, sizeof t); return toWide(t); }
        formatField(field(c), v, t, sizeof t); return toWide(t);
    }
    std::wstring labelOf(int c) { const Ctl& k = ctls[c]; if (k.label) return k.label; const int m = std::clamp((int)std::lround(sound().model), 0, kNumModels - 1); return k.field == 10 ? toWide(kCharNames[m]) : k.field == 11 ? toWide(kSpreadNames[m]) : L""; }

    // ---------- actions ----------
    void select(int index) {
        if (index == sel) return; hurt(padBox(sel % kPadsPerBank)); sel = index; layer = 0; hurt(padBox(sel % kPadsPerBank)); hurt({kPageX, kPageY, kPageW, kPageH}); hurt(waveBox); waveDirty = true; waveAt = 0; show();
    }
    void press(int b) {
        if (b >= BBank && b < BBank + kBanks) { bank = b - BBank; sel = bank * kPadsPerBank + sel % kPadsPerBank; layer = 0; waveDirty = true; waveAt = 0; dirty(); }
        else if (b == BSound || b == BPadTab || b == BMaster || b == BQuick) { tab = b == BSound ? TabSound : b == BPadTab ? TabPad : b == BMaster ? TabMaster : TabQuick; layout(); dirty(); }
        else if (b >= BLayer && b < BLayer + kLayers) { layer = b - BLayer; dirty(); }
        else if (b == BLayerOn) { Sound& s = sound(); const bool on = s.on < .5f; if (on && pad().empty()) { s = Sound(); std::snprintf(pad().name, sizeof pad().name, "Pad %d", sel % kPadsPerBank + 1); } s.on = on ? 1.f : 0.f; changed(); }
        else if (b == BMute) { pad().fx.mute = pad().fx.mute > .5f ? 0.f : 1.f; changed(); }
        else if (b == BSolo) { pad().fx.solo = pad().fx.solo > .5f ? 0.f : 1.f; changed(); }
        else if (b == BName) startTyping(PadName, toWide(pad().name), btn[BName]);
        else if (b == BPrev || b == BNext) useKit(factoryKit(stepKit(factoryIndex(), b == BNext ? 1 : -1))); // in the kit menu's order
        else if (b == BKit) kitMenu();
        else if (b == BMenu) mainMenu();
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
    int factoryIndex() const { for (int i = 0; i < kNumFactoryKits; ++i) if (!std::strcmp(kFactoryKits[i].name, d.kit.name) && d.kit.kind == kFactoryKits[i].kind) return i; return -1; }
    void useKit(const Kit& k) { switchKit(d, k); host.kitChanged(); host.stateChanged(); layer = 0; }
    // ---------- grooves ----------
    int ownGroove() const { const int k = factoryIndex(); return kFactoryGrooves[std::max(0, firstGrooveOf(k < 0 ? 0 : k))].number; } // the first groove of the kit in use
    void useGroove(int number) { { std::lock_guard<std::mutex> g(d.edit); d.setGroove(number); } if (number < 0) d.grooveOn = false; host.stateChanged(); hurt(btn[BGroove]); hurt(btn[BGPlay]); hurt(grooveBox); show(); }
    void grooveMenu() { // the kit's own grooves first, each with its family of variations, then every other kit's
        std::vector<MenuItem> m; const int kit = factoryIndex(), now = d.groove.number; m.push_back({1, L"No groove", now < 0}); m.push_back(MenuItem::line());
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
    }
    void dragGroove() { // the groove as a MIDI file with this kit's notes, handed to whatever it is dropped on
        nb::Pattern p; int notes[kPads]; { std::lock_guard<std::mutex> g(d.edit); p = d.groove; for (int i = 0; i < kPads; ++i) notes[i] = (int)d.kit.pad[i].fx.note; } if (!p.count) return;
        const auto data = grooveMidi(p, notes, d.tempo()); std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "NiilBongo"; fs::create_directories(dir, ec);
        const fs::path f = dir / fs::u8path(safeName(p.name) + ".mid"); { std::ofstream o(f, std::ios::binary); o.write((const char*)data.data(), (std::streamsize)data.size()); if (!o.good()) return; }
        win->dragFile(f.u8string());
    }
    std::string folder() const { return platform::documents() + "/NiilBongo/Kits"; }
    std::string install(const Kit& k) { const std::string f = folder() + "/" + safeName(k.name) + ".niilbongo"; return saveKitFile(f, k) ? f : ""; }
    void kitMenu() {
        std::vector<MenuItem> m; MenuItem drum{0, L"Drum kits"}, perc{0, L"Percussion kits"}, mine{0, L"My kits"}; const int now = factoryIndex();
        for (int p = 0; p < kNumFactoryKits; ++p) { const int i = kitAt(p); (kFactoryKits[i].kind == DrumKit ? drum : perc).sub.push_back({100 + i, toWide(kFactoryKits[i].name), i == now}); }
        const auto files = kitFiles(folder());
        for (size_t i = 0; i < files.size() && i < 500; ++i) mine.sub.push_back({1000 + (int)i, toWide(fs::u8path(files[i]).stem().u8string()), now < 0 && fs::u8path(files[i]).stem().u8string() == d.kit.name});
        if (mine.sub.empty()) { mine.sub.push_back({0, L"Save a kit and it appears here"}); mine.sub[0].grayed = true; }
        m = {drum, perc, mine, MenuItem::line(), {1, L"Save kit as..."}, {2, L"Open a kit file..."}, {7, L"Share this kit (shows its file)"}, MenuItem::line(), {4, L"Copy kit as text"}, {5, L"Paste kit from text"}, MenuItem::line(), {3, L"Open the kits folder"}, {6, L"New empty kit"}};
        const Box& b = btn[BKit]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r >= 1000 && r - 1000 < (int)files.size()) { Kit k; if (loadKitFile(files[r - 1000], k)) useKit(k); }
        else if (r >= 100 && r < 100 + kNumFactoryKits) useKit(factoryKit(r - 100));
        else if (r == 1) startTyping(KitName, toWide(d.kit.name), btn[BKit]);
        else if (r == 2) { const std::string f = win->askOpen({"niilbongo", "txt"}); Kit k; if (!f.empty()) { if (loadKitFile(f, k)) useKit(k); else win->message(L"This file is not a NiilBongo kit."); } }
        else if (r == 3) { std::error_code ec; fs::create_directories(fs::u8path(folder()), ec); platform::reveal(folder()); }
        else if (r == 4) platform::copyText(kitToText(d.kit));
        else if (r == 5) { Kit k; if (kitFromText(platform::clipboardText(), k)) useKit(k); else win->message(L"The clipboard does not hold a NiilBongo kit. Copy the whole text that starts with NIILBONGO: and try again."); }
        else if (r == 6) { Kit k; std::snprintf(k.name, sizeof k.name, "New kit"); useKit(k); }
        else if (r == 7) { Kit k = d.kit; if (k.kind != UserKit && factoryIndex() >= 0) k.kind = UserKit; const std::string f = install(k); if (!f.empty()) platform::revealFile(f); }
    }
    void mainMenu() {
        std::vector<MenuItem> m; if (host.standalone()) { host.appMenu(m); m.push_back(MenuItem::line()); }
        MenuItem look{0, L"Look"}, size{0, L"Window size"}; for (int i = 0; i < kNumSkins; ++i) look.sub.push_back({10 + i, kSkins[i].name, &skin() == &kSkins[i]});
        for (int s : {100, 125, 150, 200}) size.sub.push_back({s, std::to_wstring(s) + L" %", (int)std::lround(scale() * 100) == s});
        m.push_back(look); m.push_back(size); m.push_back(MenuItem::line()); MenuItem about{0, L"NiilBongo 1.0.2"}; about.grayed = true; m.push_back(about);
        const Box& b = btn[BMenu]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale()));
        if (r >= 20000) { host.appPick(r); dirty(); }
        else if (r >= 100) { gScale = r / 100.f; platform::remember("Scale", r); win->resize(width(), height()); host.resized(width(), height()); dirty(); }
        else if (r >= 10) { gSkin = r - 10; platform::remember("Skin", gSkin); dirty(); }
    }
    void sendMenu() { // FPC's way: every pad on its own mixer track, with one click
        const bool fl = host.insideFL(); const int outs = host.outputs() - 1;
        std::vector<MenuItem> m = {{1, fl ? L"Each pad of this bank to its own mixer track (+1 to +16)" : L"Each pad of this bank to its own output (1 to 16)"}, {2, fl ? L"Kicks, snares, hats... grouped on 8 tracks" : L"Kicks, snares, hats... grouped on 8 outputs"}, {3, L"Every pad back to the main output"}};
        if (outs <= 0) for (auto& i : m) i.grayed = i.id != 3;
        const Box& b = btn[BSendAll]; const int r = win->popup(m, (int)(b.x * scale()), (int)((b.y + b.h) * scale())); if (!r) return;
        for (int i = 0; i < kPads; ++i) { PadFx& f = d.kit.pad[i].fx;
            if (r == 3) f.output = 0; else if (r == 1) { if (i / kPadsPerBank == bank) f.output = (float)std::min(outs, i % kPadsPerBank + 1); }
            else if (i < 16) { static const int group[16] = {1, 4, 2, 3, 2, 5, 6, 5, 6, 5, 6, 5, 5, 7, 5, 7}; f.output = (float)std::min(outs, group[i]); } else f.output = (float)std::min(outs, 8); }
        changed();
    }
    void padMenu(int x, int y) {
        const bool some = !pad().empty();
        std::vector<MenuItem> m = {{1, L"Rename"}, {2, L"Copy pad"}, {3, L"Paste pad"}, {4, L"Clear pad"}}; m[0].grayed = m[1].grayed = m[3].grayed = !some; m[2].grayed = !haveClip;
        const int r = win->popup(m, x, y);
        if (r == 1) { tab = TabPad; layout(); dirty(); startTyping(PadName, toWide(pad().name), btn[BName]); }
        else if (r == 2) { clip = pad(); haveClip = true; }
        else if (r == 3) { { std::lock_guard<std::mutex> g(d.edit); const float note = pad().fx.note; pad() = clip; pad().fx.note = note; } host.kitChanged(); changed(); }
        else if (r == 4) { { std::lock_guard<std::mutex> g(d.edit); const float note = pad().fx.note; pad() = Pad(); for (auto& l : pad().layer) l.on = 0; pad().fx.note = note; } host.kitChanged(); changed(); }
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
        else if (what == KitName && !t.empty()) { std::snprintf(d.kit.name, sizeof d.kit.name, "%s", t.c_str()); d.kit.kind = UserKit; if (install(d.kit).empty()) win->message(L"The kit could not be saved in Documents/NiilBongo/Kits."); changed(); }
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
            default: put(-1, -.5f); put(-.62f, -.84f); put(.62f, -.84f); put(1, -.5f); put(1, .5f); put(.62f, .84f); put(-.62f, .84f); put(-1, .5f);                       // ticket
        }
    }
    void drawPad(Graphics& g, int i) {
        const Box b = padBox(i); if (!inDamage(b)) return;
        const int index = bank * kPadsPerBank + i; const Pad& p = d.kit.pad[index]; const bool hot = hover == 1000 + i, chosen = index == sel;
        const float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
        plate(g, {b.x + 2, b.y + 2, b.w - 4, b.h - 4}, skin().well, chosen ? skin().accent : index == dropPad ? skin().text : fade(skin().line, 120), 10);
        if (chosen) { GraphicsPath q; rounded(q, {b.x + 2, b.y + 2, b.w - 4, b.h - 4}, 10); Pen pn(skin().accent, 2.5f); g.DrawPath(&pn, &q); }
        text(g, std::wstring(1, L'A' + bank) + std::to_wstring(i + 1), {b.x + 8, b.y + 5, 30, 14}, 11, skin().soft, StringAlignmentNear);
        if (p.empty()) { text(g, L"+", {b.x, b.y, b.w, b.h}, 26, hot ? skin().soft : fade(skin().soft, 90)); return; }
        const uint32_t h = hashOf(p.name); const Sticker& st = kStickers[h % 7]; const int shape = (h >> 8) % 5; const float tilt = ((int)(h >> 16 & 255) - 128) / 128.f * .09f, l = lit[index];
        const float r = 44 * (1 + .05f * l) + (hot ? 1 : 0); std::vector<PointF> v;
        stickerShape(v, shape, cx + 2, cy + 6, r, tilt, 1); { SolidBrush sh(Color(90, 0, 0, 0)); g.FillPolygon(&sh, v.data(), (int)v.size()); }
        stickerShape(v, shape, cx, cy + 3, r, tilt, 1); { SolidBrush rim(shade(skin().rim, skin().dim)); g.FillPolygon(&rim, v.data(), (int)v.size()); }
        stickerShape(v, shape, cx, cy + 3, r, tilt, .9f); { SolidBrush fill(shade(st.fill, skin().dim)); g.FillPolygon(&fill, v.data(), (int)v.size()); }
        const Color ink = shade(st.ink, skin().dim);
        if (shape != 3) { stickerShape(v, shape, cx, cy + 3, r, tilt, .8f); v.push_back(v[0]); Pen in(fade(ink, 110), 1.2f); g.DrawLines(&in, v.data(), (int)v.size()); }
        // the name, in capitals, on one or two lines
        std::wstring name = toWide(p.name); for (auto& ch : name) ch = (wchar_t)std::towupper(ch);
        static const float kRoom[5] = {72, 70, 70, 61, 72}; const float room = kRoom[shape]; // how wide the lettering may be on each shape
        std::wstring a = name, c2; float size = std::min(21.f, room / std::max(capsWidth(name), 1.f));
        if (const size_t sp = name.find(L' '); sp != std::wstring::npos) { // two lines when that lets the letters be clearly bigger
            size_t best = sp; float bestW = 1e9f; for (size_t k = sp; k != std::wstring::npos; k = name.find(L' ', k + 1)) { const float w = std::max(capsWidth(name.substr(0, k)), capsWidth(name.substr(k + 1))); if (w < bestW) { bestW = w; best = k; } }
            const float two = std::min(20.f, (shape == 1 ? room - 6 : room) / std::max(bestW, 1.f)); if (two > size * 1.15f) { size = two; a = name.substr(0, best); c2 = name.substr(best + 1); }
        }
        size = std::max(size, 8.f);
        if (c2.empty()) text(g, a, {b.x, cy - 12, b.w, 30}, size, ink, StringAlignmentCenter, FontStyleBold);
        else { text(g, a, {b.x, cy - 12 - size * .52f, b.w, 30}, size, ink, StringAlignmentCenter, FontStyleBold); text(g, c2, {b.x, cy - 12 + size * .52f, b.w, 30}, size, ink, StringAlignmentCenter, FontStyleBold); }
        if (l > 0) { stickerShape(v, shape, cx, cy + 3, r, tilt, 1); SolidBrush flash(Color((int)(l * 170), 255, 255, 255)); g.FillPolygon(&flash, v.data(), (int)v.size()); }
        std::wstring foot = noteName((int)p.fx.note); const int o = (int)p.fx.output; if (o) foot += (host.insideFL() ? L"  +" : L"  out ") + std::to_wstring(o); if (p.fx.mute > .5f) foot += L"  MUTE"; else if (p.fx.solo > .5f) foot += L"  SOLO";
        text(g, foot, {b.x + 6, b.y + b.h - 19, b.w - 12, 14}, 11, p.fx.mute > .5f ? skin().accent : skin().soft, StringAlignmentFar);
    }
    void knob(Graphics& g, int c) {
        const Ctl& k = ctls[c]; if (!inDamage(k.cell)) return; const SoundField& f = field(c); const float n = toNorm(f, *value(c)); const bool hot = hover == c || grab == c;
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
            Pen track(skin().track, 8), lit(glow, 8); g.DrawArc(&track, cx - r - 9, cy - r - 9, 2 * r + 18, 2 * r + 18, 135, 270); g.DrawArc(&lit, cx - r - 9, cy - r - 9, 2 * r + 18, 2 * r + 18, 135, hotN * 270);
            SolidBrush cap(body); g.FillEllipse(&cap, cx - r, cy - r, 2 * r, 2 * r); Pen edge(amt > .02f ? glow : skin().line, 2); g.DrawArc(&edge, cx - r, cy - r, 2 * r, 2 * r, 0, 360);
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
        if (k.field == 17) return host.insideFL() ? L"The mixer track this pad plays on, counted from the channel's own track." : host.outputs() > 1 ? L"The output this pad plays on." : L"The app has one output: pads play on Main.";
        return kPadHints[k.field];
    }
    std::wstring hintText() {
        if (hover >= 0 && hover < (int)ctls.size()) { const Ctl& k = ctls[hover]; std::wstring l = k.of == OfAggro ? L"Aggro" : k.of == OfMaster ? toWide(kMasterFields[k.field].name) : k.of == OfEvery || tab == TabQuick ? std::wstring(k.label) : k.of == OfSound && k.field >= 20 ? L"Vel range" : labelOf(hover); return l + L": " + valueText(hover) + L"\n" + hintOf(hover); }
        if (hover >= 1000 && hover < 2000) return L"Click a pad to hear and select it: higher up is harder.\nDrag it onto another pad to swap them. Right-click for more.";
        if (hover == 3000) return L"The selected pad's hit.\nDrag it out of the window to get it as a WAV file.";
        if (hover == 3001) return d.groove.count ? L"The groove, one row for each pad it plays.\nDrag it out of the window to get it as a MIDI file with this kit's notes." : L"Grooves are drum patterns for every kit.\nClick to pick one.";
        if (hover == 2000 + BGPlay) return L"Plays the groove on its own, at the song's tempo.\nClick again to stop.";
        if (hover == 2000 + BGroove || hover == 2000 + BGPrev || hover == 2000 + BGNext) return L"Grooves: patterns in the style of each kit, each with variations (Intro, Break, Fill...). This kit's own come first.\nA kit's own groove changes with the kit; one picked from another kit stays.";
        if (hover == 2000 + BGRoll) return L"Puts the groove into the piano roll of this channel, with this kit's notes.\nWith song switches off, so the groove does not play twice.";
        if (hover == 2000 + BGSong) return L"On: the groove starts and stops with the song and keeps to its bars.\nOff: it plays only from its own Play button.";
        if (hover == 2000 + BSendAll) return host.insideFL() ? L"Sends pads to their own mixer tracks,\ncounted from this channel's track." : L"Sends pads to their own outputs.";
        if (hover == 2000 + BKit) return L"Kits: 12 drum kits, 8 percussion kits and your own.\nDrop a .niilbongo file on the window to add one.";
        if (hover == 2000 + BName) return L"The selected pad. Click to rename it.";
        if (hover >= 2000 + BLayer && hover < 2000 + BLayer + kLayers) return L"Up to four layers for each pad, each with its own sound and velocity range.\nRight-click to copy, paste or split the velocity evenly.";
        if (hover >= 2000 + BBank && hover < 2000 + BBank + kBanks) return L"Four banks of 16 pads. Bank A plays notes " + noteName(kFirstNote) + L" to " + noteName(kFirstNote + 15) + L",\nB, C and D the next 16 notes each.";
#ifdef __APPLE__
        return L"Drag a knob up or down. Shift is finer, a double-click resets.\nCommand+click types a value. Bank A plays the notes from " + noteName(kFirstNote) + L" up.";
#else
        return L"Drag a knob up or down. Shift is finer, a double-click resets.\nCtrl+click types a value. Bank A plays the notes from " + noteName(kFirstNote) + L" up.";
#endif
    }
    Area paint(Graphics& g, bool fresh) {
        if (!family) pickFont();
        if (fresh) { all = true; damage.clear(); }
        if (!all && damage.empty()) return {};
        g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(scale(), scale());
#ifdef _WIN32
        if (!all) { const float s = scale(); auto cell = [&](const Box& k) { const Area a = device(k); return RectF(a.x / s, a.y / s, a.w / s, a.h / s); }; Region r(cell(damage[0])); for (size_t i = 1; i < damage.size(); ++i) r.Union(cell(damage[i])); g.SetClip(&r); }
#endif
        const Skin& s = skin();
        { LinearGradientBrush wall(PointF(0, 0), PointF(0, (float)H), s.top, s.bottom); g.FillRectangle(&wall, 0.f, 0.f, (float)W, (float)H); }
        // the band along the top, and the name on a sticker of its own
        if (inDamage({0, 0, (float)W, 62})) {
            SolidBrush head(s.head); g.FillRectangle(&head, 0.f, 0.f, (float)W, 60.f); SolidBrush edge(s.accent); g.FillRectangle(&edge, 0.f, 60.f, (float)W, 3.f);
            std::vector<PointF> v; stickerShape(v, 3, 152, 33, 128, -.035f, 1); for (auto& p : v) p.Y = 33 + (p.Y - 33) * .27f; SolidBrush sh(Color(80, 0, 0, 0)); for (auto& p : v) { p.X += 2; p.Y += 3; } g.FillPolygon(&sh, v.data(), 4); for (auto& p : v) { p.X -= 2; p.Y -= 3; }
            SolidBrush rim(Color(255, 250, 250, 246)); g.FillPolygon(&rim, v.data(), 4);
            stickerShape(v, 3, 152, 33, 122, -.035f, 1); for (auto& p : v) p.Y = 33 + (p.Y - 33) * .24f; SolidBrush fill(Color(255, 255, 208, 0)); g.FillPolygon(&fill, v.data(), 4);
            text(g, L"NIILBONGO", {30, 14, 244, 36}, 30, Color(255, 18, 20, 19), StringAlignmentCenter, FontStyleBold);
        }
        button(g, BPrev, L"\x2039", false, 20); button(g, BNext, L"\x203A", false, 20); button(g, BMenu, L"\x2261", false, 22);
        if (inDamage(btn[BKit])) { button(g, BKit, L""); const int f = factoryIndex(); const std::wstring kind = f >= 0 ? (d.kit.kind == DrumKit ? L"Drum kit" : L"Percussion kit") : L"My kit";
            text(g, toWide(d.kit.name), {btn[BKit].x + 12, btn[BKit].y, btn[BKit].w - 120, btn[BKit].h}, 17, s.text, StringAlignmentNear, FontStyleBold); text(g, kind, {btn[BKit].x + btn[BKit].w - 130, btn[BKit].y, 104, btn[BKit].h}, 12.5f, s.soft, StringAlignmentFar);
            const Box& q = btn[BKit]; PointF t[3] = {PointF(q.x + q.w - 19, q.y + q.h / 2 - 3), PointF(q.x + q.w - 9, q.y + q.h / 2 - 3), PointF(q.x + q.w - 14, q.y + q.h / 2 + 3)}; SolidBrush o(s.accent); g.FillPolygon(&o, t, 3); }
        if (inDamage(meterBox)) { // level: full width is the limiter's ceiling; the right end lights up while the limiter works
            const Box& m = meterBox; const float db = seenMeter > 0 ? 20 * std::log10(seenMeter) : -60, f = std::clamp((db + 48) / 47, 0.f, 1.f); SolidBrush tr(fade(s.track, 255)), lv(s.accent), hot(Color(255, 232, 72, 40));
            g.FillRectangle(&tr, m.x, m.y + 13, m.w, 8.f); g.FillRectangle(&lv, m.x, m.y + 13, m.w * f, 8.f); if (seenLimit < .97f) g.FillRectangle(&hot, m.x + m.w - 10, m.y + 13, 10.f, 8.f);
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
        if (inDamage(btn[BGroove])) { const Box& q = btn[BGroove]; button(g, BGroove, L""); const bool some = d.groove.count > 0; char t[24]; std::snprintf(t, sizeof t, "%d bpm", (int)std::lround(d.groove.bpm));
            text(g, some ? toWide(d.groove.name) : L"No groove", {q.x + 10, q.y, q.w - 84, q.h}, 14.5f, some ? s.text : s.soft, StringAlignmentNear, FontStyleBold); if (some) text(g, toWide(t), {q.x + q.w - 86, q.y, 62, q.h}, 12, s.soft, StringAlignmentFar);
            PointF a[3] = {PointF(q.x + q.w - 18, q.y + q.h / 2 - 3), PointF(q.x + q.w - 8, q.y + q.h / 2 - 3), PointF(q.x + q.w - 13, q.y + q.h / 2 + 3)}; SolidBrush o(s.accent); g.FillPolygon(&o, a, 3); }
        if (inDamage(grooveBox)) { // the pattern: a row for each pad it plays, a column for each sixteenth
            const Box& q = grooveBox; plate(g, q, s.panel, hover == 3001 ? s.accent : s.line, 8); const nb::Pattern& p = d.groove;
            if (!p.count) text(g, L"Grooves: patterns for every kit, played here in time with the song or dragged out as MIDI", q, 12.5f, s.soft);
            else { int rows[kPads], n = 0; bool used[kPads] = {}; for (int i = 0; i < p.count; ++i) used[p.hit[i].pad % kPads] = true; for (int i = 0; i < kPads; ++i) if (used[i]) rows[i] = n++; else rows[i] = -1;
                const float x0 = q.x + 8, w = q.w - 16, cw = w / p.steps, y0 = q.y + 5, rh = (q.h - 10) / std::max(n, 4), at = d.grooveAt.load();
                SolidBrush bar(fade(s.line, 150)); for (int b = 4; b < p.steps; b += 4) g.FillRectangle(&bar, x0 + b * cw - .5f, b % 16 ? q.y + q.h - 8 : q.y + 4, 1.f, b % 16 ? 4.f : q.h - 8);
                for (int i = 0; i < p.count; ++i) { const GrooveHit& h = p.hit[i]; SolidBrush dot(fade(at >= 0 && (int)at == h.step ? s.text : s.accent, (int)(90 + 165 * h.vel))); g.FillRectangle(&dot, x0 + h.at * cw + 1, y0 + (n - 1 - rows[h.pad % kPads]) * rh, std::max(2.f, cw - 2), std::max(1.5f, rh - 1)); }
                if (at >= 0) { SolidBrush head(s.text); g.FillRectangle(&head, x0 + at * cw, q.y + 3, 1.5f, q.h - 6); } }
        }
        // the page
        const Box page{kPageX, kPageY + 34, kPageW, kPageH - 34};
        if (inDamage(page)) plate(g, page, s.panel, s.line, 8);
        button(g, BQuick, L"QUICK", tab == TabQuick); button(g, BSound, L"SOUND", tab == TabSound); button(g, BPadTab, L"PAD", tab == TabPad); button(g, BMaster, L"MASTER", tab == TabMaster);
        if (inDamage(btn[BName])) { button(g, BName, L""); const std::wstring nm = pad().empty() ? L"Empty pad" : toWide(pad().name); text(g, std::wstring(1, L'A' + sel / kPadsPerBank) + std::to_wstring(sel % kPadsPerBank + 1) + L"   " + nm, {btn[BName].x + 10, btn[BName].y, btn[BName].w - 20, btn[BName].h}, 14, s.text, StringAlignmentNear, FontStyleBold); }
        if (tab == TabSound) {
            for (int l = 0; l < kLayers; ++l) { button(g, BLayer + l, std::to_wstring(l + 1), l == layer); if (inDamage(btn[BLayer + l]) && pad().layer[l].on > .5f && l != layer) { SolidBrush dot(s.accent); g.FillEllipse(&dot, btn[BLayer + l].x + btn[BLayer + l].w - 11, btn[BLayer + l].y + 5, 6.f, 6.f); } }
            button(g, BLayerOn, sound().on > .5f ? L"Layer on" : L"Layer off", sound().on > .5f, 12.5f);
            if (inDamage({kPageX + 276, kPageY + 42, 244, 28})) text(g, L"Layers: each plays in its own Vel range", {kPageX + 276, kPageY + 42, 242, 28}, 12, s.soft, StringAlignmentFar);
        } else if (tab == TabQuick) {
            button(g, BMute, L"Mute", pad().fx.mute > .5f, 13); button(g, BSolo, L"Solo", pad().fx.solo > .5f, 13);
            if (inDamage({kPageX + 170, kPageY + 42, 350, 28})) text(g, L"The pad's character. Every detail is on SOUND and PAD", {kPageX + 170, kPageY + 42, 350, 28}, 12, s.soft, StringAlignmentFar);
        } else if (tab == TabPad) {
            button(g, BMute, L"Mute", pad().fx.mute > .5f, 13); button(g, BSolo, L"Solo", pad().fx.solo > .5f, 13);
            if (inDamage({kPageX + 170, kPageY + 42, 350, 28})) text(g, L"The pad's own effects and where it goes", {kPageX + 170, kPageY + 42, 350, 28}, 12, s.soft, StringAlignmentFar);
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
    std::vector<Ctl> ctls; Box btn[kNumBtns] = {}, meterBox{}, hintBox{}, waveBox{}, grooveBox{}; int seenStep = -1; bool grabGroove = false;
    int tab = TabQuick, bank = 0, sel = 0, layer = 0, hover = -1, grab = -1, grabPad = -1, dropPad = -1, typeCtl = -1, seenRevision = -1; Typing typing = NoTyping;
    float grabStart = 0, downX = 0, downY = 0, lit[kPads] = {}, seenMeter = 0, seenLimit = 1, waveSeconds = 0; bool moved = false, grabWave = false, waveDirty = true, haveClip = false, haveLayer = false; uint32_t waveAt = 0;
    std::vector<float> wave; Pad clip; Sound layerClip;
    bool all = true; std::vector<Box> damage;
};

DrumPanel* DrumPanel::create(void* parent, DrumHost& host) { return new DrumPanelImpl(parent, host); }
