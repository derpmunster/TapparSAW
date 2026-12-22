#include "Panel.h"
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <cstring>
#include <functional>
#ifdef _WIN32
#include <windows.h>
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#else
#include "MacGdi.h" // the same drawing calls, on top of AppKit
#endif
#include <thread>
#include "../engine/Maker.h"
#include "../engine/PresetFile.h"
#include "../engine/Browse.h"
#include "../engine/ChopMidi.h"
#include "Controls.h"
#include "Hints.h"

using namespace engine;
using namespace Gdiplus;

static float gScale = 0;
float Panel::scale() { // follows the display until the user picks a size
    if (gScale <= 0) { const int d = platform::displayPercent(); gScale = std::clamp(platform::setting("Scale", d >= 190 ? 200 : d >= 150 ? 150 : d >= 120 ? 125 : 100), 100, 200) / 100.f; }
    return gScale;
}
static int gKeys[2] = {-1, -1}; // the keyboard under the window, shown or not: [0] in the plugins, [1] in the app (since 1.6)
static bool keysShown(bool app) { int& k = gKeys[app]; if (k < 0) k = platform::setting(app ? "App keyboard" : "Keyboard", app ? 1 : 0) != 0; return k != 0; }
int Panel::width() { return (int)std::lround(W * scale()); }
int Panel::height(bool app) { return (int)std::lround((H + (keysShown(app) ? KB : 0)) * scale()); }

#include "Skins.h"

static std::wstring wideText(const char* s) { // UTF-8 in; wchar_t is 16 bits on Windows and 32 on a Mac
    std::wstring r; const auto* p = (const unsigned char*)s;
    while (*p) {
        uint32_t c = *p++; int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0; if (more) c &= 0x3F >> more;
        for (; more && (*p & 0xC0) == 0x80; --more) c = c << 6 | (*p++ & 0x3F);
        if (sizeof(wchar_t) == 2 && c > 0xFFFF) { c -= 0x10000; r += (wchar_t)(0xD800 + (c >> 10)); r += (wchar_t)(0xDC00 + (c & 0x3FF)); } else r += (wchar_t)c;
    }
    return r;
}
static std::string ascii(const std::wstring& s) { std::string r; for (wchar_t c : s) r += c < 128 ? (char)c : '?'; return r; }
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
namespace fs = std::filesystem;

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class PanelImpl : public Panel, public PanelEvents {
    enum Type { Knob, Big, Slider, Select, Ruler, Fader, Split, Mini }; // Ruler: pattern length. Fader: the long Morph slider. Split: a border between two compressor bands. Mini: a short bar with its name (1.11)
    enum View { VStrip = -1, VOsc1, VOsc2, VOsc3, VSynth, VSeq, VMorph, VFx, VUnison, VComp, VCtl, VBrowse }; // the strip is always there; Presets (VBrowse, since 1.11), Synth, Seq, Morph and Fx are the tabs; the others open over them
    struct Ctl { int p; Type t; Box b; int view = VSynth; const wchar_t* label = nullptr; };
    struct Section { const char* title; Box b; int fx; int view = VSynth; }; // fx: the effect whose state lights the title, or -1
    enum Btn { BPrev, BName, BNext, BSave, BUndoAll, BRedo, BSynth, BSeq, BMorph, BFx, BSettings, BKind, BNature, BHeld, BNew, BVary, BPolish, // header and strip
               BUni1, BUni2, BUni3, BLfo1, BLfo2, BLfo3, BEdit1, BEdit2, BEdit3, // synth
               BOsc1, BOsc2, BOsc3, BShape, BHarm, BSine, BTri, BSaw, BSquare, BPulse, BSuper, BSmooth, BNorm, BFlip, BWLoad, BWSave, BUndo, BClose, // wave editor
               BRun, BSeqClear, BMOff, BMStab, BMLoop, BLibrary, BLoad, BRecord, BEarlier, BLater, BRole1, BRole6 = BRole1 + 5, BComp, BStyles, BEqReset, BSolo1, BSolo2, BSolo3, BPick, BModeSeq, BModeArp, BMap, BColl, BPlayed, BFavs, BShowAll, BQuick, BKeys, BOctDown, BOctUp, BTap, BCPrev, BCNext, BModeChop, BChopMidi, BChopRoll, BChopGenre, BChopSub, BChopRole, BChopFav, BChopUp, BChopDown, BChopPrev, BChopNext, BFlairOn, BFlairRoll, BChopPlay, BChopPause, BChopStop, BHome, BRecent, BHear, BLikeThis, BCount }; // BQuick (1.5): the arrow beside the preset name. BKeys and on (1.6): the keyboard

public:
    PanelImpl(void* parent, PanelHost& h) : host(h), ins(h.instrument()) {
        hints = platform::setting("Hints", 1) != 0; controls::refresh(host.insideFL()); ins.window = true; kbShown = keysShown(h.standalone()); kbBase = std::clamp(platform::setting("Keyboard octave", 36) / 12 * 12, 0, kTopBase); cs = ins.synth.chops(); chopPage = cs.on != 0; loadChopFavs(); chopRefilter(); layout();
        win = PanelWindow::open(parent, width(), height(), *this); homeOpen(); // the window opens on the Presets page (1.11)
    }
    void* window() const override { return win->native(); }
    void destroy() override { previewStop(); hearStop(); ins.synth.chopDeck(Synth::kDeckStop); ins.window = false; ins.synth.compressor().solo = -1; letGo(); mic.reset(); endTyping(false); back.reset(); heat.reset();
#ifdef _WIN32
        fonts.clear(); for (auto& f : formats) f.reset();
#endif
        family.reset(); win.reset(); delete this; }

    void onTimer() override { if (previewNote >= 0 && (int32_t)(platform::ticks() - previewUntil) >= 0) previewStop(); show(); if (mic && mic->full()) stopRecording(true); }
    void onDown(float x, float y, bool shift, bool ctrl, bool twice) override {
        x /= scale(); y /= scale(); twiceNow = twice; if (ctrl) { typeValue(x, y); return; }
        endTyping(false); if (!twice || !dbl(x, y)) down(x, y, shift);
    }
    void onMove(float x, float y, bool shift) override { move(x / scale(), y / scale(), shift); }
    void onUp() override { up(); }
    void onLeave() override { const bool plain = plainHover(hover) && !overEq; hover = -1; overEq = false; if (plain) show(); else dirty(); }
    void onRight(float x, float y) override { right(x / scale(), y / scale()); }
    void onWheel(float x, float y, float d, bool fine) override { wheel(x / scale(), y / scale(), d, fine); }
    void onDrop(const std::string& f) override { std::string x = fs::u8path(f).extension().u8string(); for (char& c : x) c = (char)std::tolower((unsigned char)c); if (x == ".tapparsaw") addFrom(f); else if (waveOpen()) loadWave(f, editing); else loadFile(f); }
    void onTyped(bool ok) override { endTyping(ok); }
    void onSearchKey(int k) override { searchKey(k); }
    Area onPaint(Graphics& g, bool fresh) override { return paint(g, fresh); }

private:
    // ---------- layout ----------
    void layout() {
        ctls.clear(); secs.clear(); shownOrder = ins.synth.fxOrder(); soft = shownFilter() == 0; laidModel = model();
        auto add = [&](int p, Type t, Box b, int view, const wchar_t* label = nullptr) { ctls.push_back({p, t, b, view, label}); };
        auto fits = [&](int p) { return kParams[p].kind == Kind::Choice ? Select : Knob; };
        header(); strip(add); synthPage(add, fits); fxPage(add, fits);

        const float ey = ed.y + 12; // editors that open over the page
        for (int o = 0; o < kOscs; ++o) btn[BOsc1 + o] = {ed.x + 18 + 68.f * o, ey, 66, 28};
        btn[BShape] = {ed.x + 240, ey, 74, 28}; btn[BHarm] = {ed.x + 316, ey, 94, 28}; btn[BUndo] = {ed.x + 884, ey, 84, 28}; btn[BClose] = {ed.x + 974, ey, 100, 28};
        const float by = ed.y + ed.h - 40; float bx = ed.x + 98;
        for (int b : {BSine, BTri, BSaw, BSuper, BSquare, BPulse}) { const float w = b == BSuper ? 88.f : 74.f; btn[b] = {bx, by, w, 28}; bx += w + 4; }
        bx += 14; for (int b : {BSmooth, BNorm, BFlip}) { const float w = b == BNorm ? 92.f : 74.f; btn[b] = {bx, by, w, 28}; bx += w + 4; }
        bx += 14; for (int b : {BWLoad, BWSave}) { btn[b] = {bx, by, 84, 28}; bx += 88; }
        btn[BPick] = {ed.x + 18, ey, 400, 28}; btn[BMap] = {ed.x + 426, ey, 132, 28}; btn[BCPrev] = {ed.x + ed.w - 18 - 2 * 236 - 8, ed.y + ed.h - 68, 236, 28}; btn[BCNext] = {ed.x + ed.w - 18 - 236, ed.y + ed.h - 68, 236, 28};
        homeLayout(add);

        { const float sy = ed.y + 10; btn[BRun] = {ed.x + 18, sy, 80, 40}; for (int k = 0; k < 3; ++k) btn[kModes[k]] = {ed.x + 106 + 176.f * k, sy, 172, 40}; btn[BSeqClear] = {ed.x + 990, sy + 4, 84, 32}; } // sequencer: the modes as big cards (1.9.3)
        chopLayout(); arpLaid = ins.synth.get(SeqMode) > .5f;
        if (!chopPage) add(SeqSteps, Ruler, {grid.x, grid.y - 20, grid.w, 19}, VSeq);
        float kx = ed.x + 70; if (chopPage) {} else if (arpLaid) { for (int p : {SeqRate, SeqSteps, SeqGate, SeqSwing, ArpOrder, ArpOctaves, ArpRepeat, ArpHold}) { const float w = p == ArpOrder ? 112.f : 78.f; add(p, fits(p), {kx, ed.y + ed.h - 74, w, 68}, VSeq); kx += w + 36; } }
        else { kx = ed.x + 168; for (int p : {SeqRate, SeqSteps, SeqGate, SeqSwing, SeqKeys, SeqFit}) { const float w = p == SeqKeys ? 104.f : 78.f; add(p, fits(p), {kx, ed.y + ed.h - 74, w, 68}, VSeq); kx += w + 44; } }

        btn[BLibrary] = {ed.x + 18, ey, 220, 30}; btn[BLoad] = {ed.x + 244, ey, 84, 30}; btn[BRecord] = {ed.x + 332, ey, 84, 30}; // Morph: choose, slide, or turn it into something
        for (int i = 0; i < 3; ++i) btn[BMOff + i] = {ed.x + 876 + 68.f * i, ey, 64, 30};
        add(MAmount, Fader, {ed.x + 160, 310, 772, 46}, VMorph); for (int i = 0; i < kNumRoles; ++i) btn[BRole1 + i] = {ed.x + 160 + 130.f * i, 372, 122, 32};
        kx = ed.x + 548; for (int p : {MStrike, MGrain, MBody, MSpeed, MShift, MSmooth}) { if (p == MSpeed) kx += 14; add(p, Knob, {kx, ed.y + ed.h - 80, 84, 74}, VMorph); kx += 86; }
        btn[BEarlier] = {ed.x + 18, ed.y + ed.h - 42, 76, 28}; btn[BLater] = {ed.x + 98, ed.y + ed.h - 42, 76, 28};

        for (int o = 0; o < kOscs; ++o) { // unison page: a row per oscillator, then what they share
            const OscParams& q = kOsc[o]; const float y = unisonBox(o).y + 6; float ux = 362; for (int p : {q.voices, q.detune, q.mix, q.width, q.sep, q.pan, q.level}) { add(p, Knob, {ux, y, 62, 68}, VUnison); ux += 64; }
            add(q.shape, Select, {816, y + 4, 136, 59}, VUnison); add(q.stack, Select, {954, y + 4, 144, 59}, VUnison);
        }
        kx = 362; for (int p : {UPhase, UDrift, UFollow}) { add(p, Knob, {kx + 14, ed.y + ed.h - 78, 72, 70}, VUnison); kx += 111; }

        for (int b = 0; b < 3; ++b) { const Box c = compBox(b); for (int i = 0; i < Compressor::kSettings; ++i) add(C1Thr + b * Compressor::kSettings + i, Knob, {c.x + 1 + 57.f * i, c.y + c.h + 1, 57, 70}, VComp); btn[BSolo1 + b] = {c.x + c.w - 62, c.y + 6, 56, 22}; }
        add(CLow, Split, bandBar(VComp), VComp); add(CHigh, Split, bandBar(VComp), VComp); kx = 224; for (int p : {CLow, CHigh, CPush, CKnee, COut, CMix}) { add(p, Knob, {kx, ed.y + ed.h - 72, 72, 68}, VComp); kx += 120; }
        btn[BStyles] = editing == VComp ? Box{ed.x + 18, ey, 90, 28} : Box{fxBox[FxComp].x + 12, fxBox[FxComp].y + 112, 124, 26};
    }
    void header() {
        btn[BPrev] = {290, 20, 24, 32}; btn[BName] = {315, 20, 172, 32}; btn[BQuick] = {488, 20, 25, 32}; btn[BNext] = {514, 20, 24, 32}; btn[BSave] = {544, 20, 50, 32}; btn[BUndoAll] = {600, 20, 34, 32}; btn[BRedo] = {636, 20, 34, 32}; // 1.11: Undo and Redo as arrows, room for the Presets tab
        btn[BHome] = {678, 20, 76, 32}; btn[BSynth] = {756, 20, 66, 32}; btn[BSeq] = {824, 20, 94, 32}; btn[BMorph] = {920, 20, 68, 32}; btn[BFx] = {990, 20, 46, 32}; btn[BSettings] = {1042, 20, 64, 32};
        btn[BKeys] = {W - 112, H - 25, 96, 22}; btn[BOctDown] = {86, H + 42, 37, 28}; btn[BOctUp] = {125, H + 42, 37, 28}; btn[BTap] = {W - 92, H + 64, 76, 26}; // the keyboard: its button on the hint line, the rest under the window
    }
    template <class A> void strip(A&& add) { // under every tab: make a sound, shape it, set its loudness
        const float y = 508, h = 132; secs.push_back({"NEW SOUND", {14, y, 320, h}, -1, VStrip}); secs.push_back({"SHAPE", {341, y, 680, h}, -1, VStrip}); out = {1028, y, 78, h}; secs.push_back({"OUT", out, -1, VStrip});
        btn[BKind] = {24, y + 32, 92, 26}; btn[BNature] = {120, y + 32, 98, 26}; btn[BHeld] = {222, y + 32, 102, 26}; btn[BNew] = {24, y + 68, 144, 36}; btn[BVary] = {174, y + 68, 72, 36}; btn[BPolish] = {252, y + 68, 72, 36};
        for (int i = 0; i < 8; ++i) add(XTone + i, Knob, Box{345 + 84.f * i, y + 26, 84, 100}, VStrip, nullptr);
        add(Volume, Knob, Box{out.x + 6, y + 40, 66, 62}, VStrip, nullptr); add(BassMono, Select, Box{out.x + 7, y + 105, 64, 20}, VStrip, L"Mono low");
    }
    template <class A, class F> void synthPage(A&& add, F&& fits) {
        const float y1 = ed.y, h1 = 176, y2 = y1 + h1 + 8, h2 = ed.y + ed.h - y2;
        for (int o = 0; o < kOscs; ++o) {
            static const char* titles[kOscs] = {"OSC 1", "OSC 2", "OSC 3"}; const OscParams& q = kOsc[o]; const float ox = 14 + 296.f * o; const int m = o ? 0 : model(); // a real instrument plays in Osc 1's place (1.11)
            secs.push_back({m ? "INSTRUMENT" : titles[o], {ox, y1, 286, h1}, -1}); waveBox[o] = {ox + 10, y1 + 34, 88, 98}; btn[BEdit1 + o] = waveBox[o]; btn[BUni1 + o] = m ? Box{0, 0, 0, 0} : Box{ox + 286 - 88, y1 + 6, 72, 22}; add(q.wave, Select, Box{ox + 10, y1 + 138, 88, 24}, VSynth, nullptr);
            if (m && familyOf(m) == FamGuitar && Guitar::kind(m).strings == 6) add(Tuning, Select, Box{ox + 286 - 106, y1 + 6, 96, 22}, VSynth, nullptr); // the six-string guitars' tuning (1.13), where the oscillators keep their unison button
            const int ps[3][8] = {{q.oct, q.detune, q.mix, q.width, q.level, q.voices, q.sep, q.pan}, {q.oct, q.semi, q.fine, q.pw, q.level, q.voices, q.sep, q.pan}, {q.oct, Ins1, Ins2, Ins3, q.level, Ins4, Ins5, Ins6}};
            for (int i = 0; i < 8; ++i) { const int p = ps[m ? 2 : o > 0][i]; add(p, fits(p), Box{ox + 101 + 45.5f * (i % 4), y1 + 32 + 71.f * (i / 4), 45, 66}, VSynth, p >= Ins1 && p <= Ins6 ? insLabel(m, p - Ins1) : nullptr); }
        }
        secs.push_back({"VOICE", {902, y1, 204, h1}, -1}); { int i = 0; for (int p : {SubLevel, NoiseLevel, Drift, VMode, Glide, PEnv}) { add(p, fits(p), Box{908 + 64.f * (i % 3), y1 + 32 + 71.f * (i / 3), 64, 66}, VSynth, nullptr); ++i; } }
        secs.push_back({"FILTER", {14, y2, 410, h2}, -1}); add(FType, Select, Box{28, y2 + 38, 136, 24}, VSynth, nullptr); add(FDriveType, Select, Box{300, y2 + 7, 112, 22}, VSynth, nullptr); add(Cutoff, Big, Box{28, y2 + 72, 136, 146}, VSynth, nullptr);
        { int i = 0; for (int p : {Reso, FDrive, HiPass, FLfo, FEnv, FKey, VelFilter, LFilter}) { add(p, fits(p), Box{172 + 62.f * (i % 4), y2 + 42 + 92.f * (i / 4), 62, 68}, VSynth, p == LFilter ? L"LFO amt" : nullptr); ++i; } }
        auto env = [&](const char* t, float x, int first) { secs.push_back({t, {x, y2, 198, h2}, -1}); for (int i = 0; i < 4; ++i) add(first + i, Slider, Box{x + 13 + 43.f * i, y2 + 34, 43, h2 - 42}, VSynth, nullptr); };
        env("FILTER ENVELOPE", 434, FAtt); env("AMP ENVELOPE", 642, AAtt);
        secs.push_back({"LFO", {850, y2, 256, h2}, -1}); for (int i = 0; i < 3; ++i) btn[BLfo1 + i] = {992 + 35.f * i, y2 + 7, 33, 21};
        auto knob = [&](int p, float cx, float cy) { add(p, Knob, Box{cx - 36, cy, 72, 68}, VSynth, nullptr); };
        if (lfoTab == 0) { add(LWave, Select, Box{868, y2 + 42, 100, 24}, VSynth, nullptr); add(LSync, Select, Box{868, y2 + 78, 100, 24}, VSynth, nullptr); knob(LRate, 1044, y2 + 42); knob(LPitch, 900, y2 + 136); knob(LFilter, 978, y2 + 136); knob(LPwm, 1056, y2 + 136); }
        else { // the second and third choose what they move
            const int at = lfoTab == 1 ? L2Wave : L3Wave; add(at, Select, Box{868, y2 + 42, 100, 24}, VSynth, nullptr); add(at + 1, Select, Box{868, y2 + 78, 100, 24}, VSynth, nullptr); knob(at + 2, 1044, y2 + 42);
            for (int k = 0; k < 2; ++k) { add(at + 3 + 2 * k, Select, Box{861 + 121.f * k, y2 + 122, 113, 24}, VSynth, nullptr); knob(at + 4 + 2 * k, 917.f + 121 * k, y2 + 152); }
        }
    }
    // The effects: their order along the top, then a panel each. Panels stay where they are; only the tiles trade places.
    static constexpr float kCell = 73;
    Box tile(int place) const { return {100 + 144.2f * place, ed.y, 134, 30}; }
    template <class A, class F> void fxPage(A&& add, F&& fits) {
        for (int i = 0; i < kNumFx; ++i) fxTile[shownOrder[i]] = tile(i);
        const float ya = ed.y + 40, hh = 182, yb = ya + hh + 8; auto panel = [&](int f, const char* t, float x, float y, float w) { fxBox[f] = {x, y, w, hh}; secs.push_back({t, fxBox[f], f, VFx}); };
        auto put = [&](int f, int p, int col, int row, int wide = 1) { const Box& b = fxBox[f]; add(p, fits(p), Box{b.x + 6 + kCell * col, b.y + 30 + 74.f * row, kCell * wide, 70}, VFx, nullptr); };
        panel(FxDistort, "DISTORTION", 14, ya, 231); put(FxDistort, DistType, 0, 0, 2); put(FxDistort, DistDrive, 0, 1); put(FxDistort, DistTone, 1, 1); put(FxDistort, DistMix, 2, 1);
        panel(FxPhaser, "PHASER", 252, ya, 231); put(FxPhaser, PhRate, 0, 0); put(FxPhaser, PhDepth, 1, 0); put(FxPhaser, PhFeed, 2, 0); put(FxPhaser, PhPan, 0, 1); put(FxPhaser, PhMix, 2, 1);
        panel(FxChorus, "CHORUS", 490, ya, 231); put(FxChorus, ChType, 0, 0, 2); put(FxChorus, ChRate, 0, 1); put(FxChorus, ChDepth, 1, 1); put(FxChorus, ChMix, 2, 1);
        panel(FxDelay, "DELAY", 728, ya, 378); put(FxDelay, DlTime, 0, 0); put(FxDelay, DlFree, 1, 0); put(FxDelay, DlFeed, 2, 0); put(FxDelay, DlRoute, 3, 0, 2); put(FxDelay, DlFilter, 0, 1, 2); put(FxDelay, soft ? DlTone : DlCut, 2, 1); put(FxDelay, DlRes, 3, 1); put(FxDelay, DlMix, 4, 1);
        panel(FxReverb, "REVERB", 14, yb, 231); put(FxReverb, RvSize, 0, 0); put(FxReverb, RvDecay, 1, 0); put(FxReverb, RvDamp, 2, 0); put(FxReverb, RvAir, 0, 1); put(FxReverb, RvMix, 2, 1);
        panel(FxEq, "EQ", 252, yb, 469); eq = {262, yb + 30, 302, 144}; btn[BEqReset] = {648, yb + 136, 62, 24};
        { const EqPoint& q = kEqPoints[eqPick]; add(q.freq, Knob, Box{568, yb + 30, kCell, 70}, VFx, L"Freq"); if (q.gain >= 0) add(q.gain, Knob, Box{641, yb + 30, kCell, 70}, VFx, L"Gain"); if (q.q >= 0) add(q.q, Knob, Box{568, yb + 104, kCell, 70}, VFx, L"Q"); }
        panel(FxComp, "COMPRESSOR", 728, yb, 378); add(CLow, Split, bandBar(VFx), VFx, nullptr); add(CHigh, Split, bandBar(VFx), VFx, nullptr); btn[BComp] = {740, yb + 144, 124, 26}; put(FxComp, CPush, 2, 1); put(FxComp, COut, 3, 1); put(FxComp, CMix, 4, 1);
    }
    struct EqPoint { int freq, gain, q; const wchar_t* name; };
    static constexpr int kPoints6 = 6;
    inline static const EqPoint kEqPoints[kPoints6] = {{ELoCut, -1, -1, L"Low cut"}, {ELoF, ELoG, -1, L"Low shelf"}, {E1F, E1G, E1Q, L"Bell 1"}, {E2F, E2G, E2Q, L"Bell 2"}, {EHiF, EHiG, -1, L"High shelf"}, {EHiCut, -1, -1, L"High cut"}};
    Box bandBar(int view) const { return view == VComp ? Box{ed.x + 18, ed.y + 50, 1056, 34} : Box{fxBox[FxComp].x + 10, fxBox[FxComp].y + 30, 358, 70}; }
    bool fxLit(int f) const { static const int mixes[kNumFx13] = {DistMix, PhMix, ChMix, DlMix, RvMix, CMix}; if (f != FxEq) return shown[mixes[f]] > 0; float v[NumParams]; for (int p = EOn; p <= EHiCut; ++p) v[p] = toReal(p, shown[p]); return eqActive(v); }

    int px(float v) const { return (int)std::lround(v * scale()); }
    void dirty() { all = true; damage.clear(); if (win) win->redraw(); } // everything again
    // Only what changed is drawn again: a knob that turned, the hint line, the level meter. Anything else that changes draws everything.
    void show() { if (!win) return; if (changed()) { dirty(); return; } for (const Box& d : damage) win->redrawArea(device(d)); }
    void hurt(const Box& b) { if (!all) damage.push_back({b.x - 3, b.y - 3, b.w + 6, b.h + 6}); }
    bool inDamage(const Box& b) const { if (all) return true; for (const Box& d : damage) if (b.x - 4 < d.x + d.w && d.x < b.x + b.w + 4 && b.y - 4 < d.y + d.h && d.y < b.y + b.h + 4) return true; return false; }
    Area device(const Box& b) const { const int x = std::max(0, (int)std::floor(b.x * scale())), y = std::max(0, (int)std::floor(b.y * scale())); return {x, y, std::min(width(), (int)std::ceil((b.x + b.w) * scale())) - x, std::min(height(), (int)std::ceil((b.y + b.h) * scale())) - y}; }
    static uint32_t mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
    static uint32_t bits(float v) { uint32_t u; std::memcpy(&u, &v, 4); return u; }
    uint32_t lookOf(int i) const { // everything a control's picture depends on
        const Ctl& c = ctls[i]; return mix(mix(2166136261u, bits(shown[c.p])), (drag == i) | (hover == i) << 1 | idle(c.p) << 2 | (shown[FLfo] > 0) << 3 | (shown[EOn] < .5f) << 4 | (shown[LSync] > 0) << 5 | (shown[L2Sync] > 0) << 6 | (shown[L3Sync] > 0) << 7);
    }
    uint32_t others() const { // the rest of the Synth page and the top row: wave pictures, lamps on the tabs, Undo and Redo
        uint32_t h = mix(2166136261u, bits(shown[InsModel])); for (auto& q : kOsc) for (int p : {q.wave, q.pw, q.invert, q.voices}) if (p >= 0) h = mix(h, bits(shown[p]));
        h = mix(h, bits(shown[SeqOn])); h = mix(h, bits(shown[MMode])); for (int f = 0; f < kNumFx; ++f) h = mix(h, fxLit(f)); return mix(h, past.empty() | future.empty() << 1);
    }
    uint32_t hintLook() const { return hints || noting() || naming ? (uint32_t)std::hash<std::wstring>()(hintText()) : 0; }
    Box hintBox() const { return {16, H - 23, W - 132, 20}; } // the Keyboard button sits at its end
    Box meterBox() const { return {out.x + 9, out.y + 27, out.w - 18, 10}; }
    bool visible(int b) const {
        if (b <= BPolish || b == BQuick || b == BKeys || b == BHome) return true;
        if (b == BOctDown || b == BOctUp) return kbShown; if (b == BTap) return kbShown && host.standalone();
        switch (editing) {
            case VSynth: return b <= BEdit3; case VSeq: return b == BRun || b == BModeSeq || b == BModeArp || b == BModeChop || (chopPage ? b >= BChopMidi && b <= BChopStop && (b != BChopRoll || host.insideFL()) : b == BSeqClear); case VMorph: return b >= BMOff && b <= BRole6 && ((b != BEarlier && b != BLater) || longSource());
            case VFx: return b == BComp || b == BStyles || b == BEqReset; case VComp: return b == BClose || b == BStyles || (b >= BSolo1 && b <= BSolo3); case VCtl: return b == BClose || b == BPick || b == BMap || b == BCPrev || b == BCNext; case VBrowse: return (b >= BColl && b <= BShowAll) || b == BRecent || b == BHear || b == BLikeThis; case VUnison: return b == BClose; default: return b >= BOsc1 && b <= BClose; }
    }
    bool waveOpen() const { return editing >= VOsc1 && editing <= VOsc3; }
    bool isTab(int v) const { return v >= VSynth && v <= VFx; }
    int buttonAt(float x, float y) const { for (int b = 0; b < BCount; ++b) if (visible(b) && btn[b].has(x, y)) return b; return -1; }
    static float octave10(float hz) { return std::log(std::max(hz, 1.f) / 20) / 6.9077553f; } // 0 at 20 Hz, 1 at 20 kHz
    static float hzAt(float u) { return 20 * std::exp(6.9077553f * u); }
    float splitX(const Ctl& c) const { return c.b.x + c.b.w * std::clamp(octave10(toReal(c.p, shown[c.p])), 0.f, 1.f); }
    int ctlAt(float x, float y) const {
        int near2 = -1; float best = 10; for (size_t i = 0; i < ctls.size(); ++i) { const Ctl& c = ctls[i]; if ((c.view != VStrip && c.view != editing) || !c.b.has(x, y)) continue; if (c.t != Split) return (int)i; const float d = std::fabs(x - splitX(c)); if (d < best) best = d, near2 = (int)i; }
        return near2;
    }

    int shownFilter() const { return (int)toReal(DlFilter, ins.synth.get(DlFilter)); }
    bool moved() const { return ins.synth.fxOrder() != shownOrder || (shownFilter() == 0) != soft || (ins.synth.get(SeqMode) > .5f) != arpLaid || model() != laidModel; } // the layout no longer fits the settings
    void reorder() { if (moved()) relayout(); } // at once, so the next click lands where it looks
    void relayout() { layout(); back.reset(); hover = -1; dirty(); }
    bool changed() {
        bool c = made(); if (drag < 0 && moved()) { relayout(); c = true; }
        for (int d = ins.steps.exchange(0); d; d += d > 0 ? -1 : 1) { if (!stepFound(d > 0 ? 1 : -1)) stepMenu(d > 0 ? 1 : -1); c = true; } // the controller's Next and Previous buttons: the same as the arrows beside the name
        if (editing == VSeq && chopPage) { const std::string q = utf8(win->searchText()); if (q != chopQuery) { chopQuery = q; cs.page = 0; chopRefilter(); c = true; } const float at = ins.synth.chopPosition(); if (at != seenChopAt) { seenChopAt = at; hurt(chopRoll()); } const int dk = ins.synth.chopDeckState(); if (dk != seenDeck) { seenDeck = dk; hurt(btn[BChopPlay]); hurt(btn[BChopPause]); } }
        if (editing == VBrowse) { const std::string q = utf8(win->searchText()); if (q != bf.query) { bf.query = q; refilter(); top = 0; showPick(); c = true; } }
        if (editing == VCtl) { auto& k = controls::state(); if (k.taught >= 0 && k.teach >= 0) { if (k.teach >= controls::TeachPrevious) controls::button(k.teach - controls::TeachPrevious, k.taught); else controls::number(k.teach, k.taught); k.teach = -1; k.taught = -1; c = true; } if (const int u = k.unheard.exchange(-1); u >= 0 && ins.knobs && controls::learn(u)) c = true; if (k.count != heardCount) { heardCount = k.count; heardAt = platform::ticks(); c = true; } if (heardAt && platform::ticks() - heardAt > 700) { heardAt = 0; c = true; } }
        if (editing == VFx && scopeMoved()) hurt(eq); // the live spectrum and the compressor's meters: only their own boxes
        if (editing == VComp || editing == VFx) for (int b = 0; b < 3; ++b) { auto& k = ins.synth.compressor(); const float l = k.level[b], m = k.moved[b]; if (std::fabs(l - seen[b][0]) > .2f || std::fabs(m - seen[b][1]) > .1f) { seen[b][0] = l; seen[b][1] = m; if (editing == VFx) hurt(bandBar(VFx)); else { hurt(bandBar(VComp)); hurt(compBox(b)); } } }
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != shown[i]) { shown[i] = v; if (editing != VSynth && editing != VBrowse) c = true; } } // on the Synth and Presets pages only what shows it is drawn again
        if (ins.revision != rev) { rev = ins.revision; c = true; heat.reset(); if (const ChopSettings now = ins.synth.chops(); now != cs) { cs = now; chopRefilter(); } if (waveOpen()) { wave = ins.synth.waves[editing].get(); spectrumOf(); } }
        if (editing == VMorph && (mic || (shown[MMode] > .25f && ins.synth.morphPosition() != lastPos))) { lastPos = ins.synth.morphPosition(); c = true; }
        if (kbShown != keysShown(host.standalone())) { applyKeys(); c = true; } // another window showed or hid the keyboard
        if (const int v = host.typingVelocity(); v != seenVelocity) { if (seenVelocity > 0 && v > 0) say(L"The computer keyboard plays at velocity " + std::to_wstring(v) + L" now. Up and Down change it"); seenVelocity = v; } // the app's Up and Down (C and V until 1.10.2)
        if (kbShown) {
            if (const uint32_t k = keysLook(); k != seenKeys) { seenKeys = k; hurt(keysArea()); }
            if (const float b = ins.synth.bendNow(); b != seenBend) { seenBend = b; hurt(bendBox()); } if (const float m = ins.synth.wheelNow(); m != seenMod) { seenMod = m; hurt(modBox()); }
            if (host.standalone()) if (const uint32_t t = (uint32_t)std::lround(host.tempo() * 10) | (uint32_t)host.midiClock() << 31; t != seenTempo) { seenTempo = t; hurt(tempoArea()); }
        }
        if (&skin() != look) { look = &skin(); back.reset(); heat.reset(); c = true; } // also when another window changed it
        for (int k = 0; k < 2; ++k) { const float now = std::max(ins.synth.takePeak(k), meter[k] * .86f), v = now < .002f ? 0 : now; if (std::fabs(v - meter[k]) > .004f || (v == 0) != (meter[k] == 0)) hurt(meterBox()); meter[k] = v; }
        if (!c && !all) {
            if (looked.size() != ctls.size() || others() != seenOthers) return true;
            for (size_t i = 0; i < ctls.size(); ++i) if ((ctls[i].view == editing || ctls[i].view == VStrip) && lookOf((int)i) != looked[i]) { looked[i] = lookOf((int)i); hurt(ctls[i].b); }
            if (const uint32_t h = hintLook(); h != seenHint) { seenHint = h; hurt(hintBox()); }
        }
        return c;
    }

    // ---------- mouse ----------
    void setParam(int p, float n) { host.edit(p, std::clamp(n, 0.f, 1.f)); show(); }
    void bare(int p, float n) { host.beginEdit(p); setParam(p, n); host.endEdit(p); }
    void once(int p, float n) { // repeated nudges of one control count as a single step for Undo
        const uint32_t t = platform::ticks(); if (lastOnce != p || t - lastTime > 900) snapshot();
        lastOnce = p; lastTime = t; if (p == DlFree) freeTime(); bare(p, n);
    }
    void freeTime() { if (toReal(DlTime, ins.synth.get(DlTime)) != kFreeTime) bare(DlTime, 1); }

    // ---------- the keyboard under the window (since 1.6): keys for the mouse, the two wheels, and the app's tempo ----------
    static constexpr int kWhites = 29, kKeys = 49, kTopBase = 72; // four octaves and a C; the lowest C goes from MIDI 0 up to 72
    enum { NoDrag, KeysDrag, BendDrag, ModDrag, TempoDrag };
    int height() const { return (int)std::lround((H + (kbShown ? KB : 0)) * scale()); }
    Box bendBox() const { return {18, H + 12.f, 26, 72}; }
    Box modBox() const { return {52, H + 12.f, 26, 72}; }
    Box keysBox() const { return {170, H + 12.f, (host.standalone() ? W - 104.f : W - 16.f) - 170, KB - 24.f}; }
    Box keysArea() const { const Box k = keysBox(); return {k.x, k.y - 8, k.w, k.h + 8}; } // with the bar that shows what the computer keyboard plays
    Box tempoBox() const { return {W - 92.f, H + 28.f, 76, 30}; }
    Box tempoArea() const { return {W - 92.f, H + 8.f, 76, 50}; }
    static bool black(int n) { return (0x54A >> (n % 12)) & 1; } // C#, D#, F#, G# and A#
    Box keyBox(int n) const { // n counts from the lowest C shown
        static const int white[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6};
        const Box k = keysBox(); const float w = k.w / kWhites, x = k.x + w * (7 * (n / 12) + white[n % 12]);
        if (!black(n)) return {x, k.y, w, k.h};
        const float bw = w * .62f; return {x + w - bw / 2, k.y, bw, k.h * .6f};
    }
    int keyAt(float x, float y, float* vel = nullptr) const { // the black keys lie on top
        int at = -1; for (int pass = 0; pass < 2 && at < 0; ++pass) for (int n = 0; n < kKeys; ++n) if (black(n) == (pass == 0) && keyBox(n).has(x, y)) { at = n; break; }
        if (at >= 0 && vel) { const Box b = keyBox(at); *vel = std::clamp(.3f + .7f * (y - b.y) / b.h, .05f, 1.f); } // softer near the back of a key, louder at its front
        return at < 0 ? -1 : kbBase + at;
    }
    bool lit(int note) const { return ins.isLit(note) || note == kbNote; }
    uint32_t keysLook() const { uint32_t h = mix(mix(2166136261u, (uint32_t)kbNote), (uint32_t)host.typingKeys()); for (const auto& l : ins.lit) h = mix(h, l.load()); return h; }
    void stripDown(float x, float y) {
        if (const int b = buttonAt(x, y); b >= 0) { press(b); return; }
        float vel = .8f;
        if (const int n = keyAt(x, y, &vel); n >= 0) { kbDrag = KeysDrag; win->capture(true); playKey(n, vel); return; }
        if (bendBox().has(x, y)) { kbDrag = BendDrag; grabY = y; win->capture(true); return; } // it moves from where it is grabbed, so a click alone bends nothing
        if (modBox().has(x, y)) { kbDrag = ModDrag; grabY = y; grabV = ins.synth.wheelNow(); win->capture(true); return; }
        if (host.standalone() && tempoBox().has(x, y)) { kbDrag = TempoDrag; grabY = y; grabV = (float)host.tempo(); win->capture(true); }
    }
    void stripMove(float x, float y, bool shift) {
        if (kbDrag == KeysDrag) { float vel = .8f; const int n = keyAt(x, y, &vel); if (n >= 0 && n != kbNote) playKey(n, vel); return; } // sliding over the keys plays each one
        if (kbDrag == BendDrag) ins.synth.setBend(std::clamp((grabY - y) / (bendBox().h / 2 - 6), -1.f, 1.f));
        else if (kbDrag == ModDrag) ins.synth.setWheel(std::clamp(grabV + (grabY - y) / (modBox().h - 12), 0.f, 1.f));
        else if (kbDrag == TempoDrag) { const float step = shift ? .1f : 1, t = grabV + (grabY - y) * (shift ? .05f : .5f); host.setTempo(std::clamp(std::round(t / step) * step, 20.f, 300.f)); }
        show();
    }
    void playKey(int note, float vel) { if (kbNote >= 0) host.playNote(kbNote, 0); kbNote = note; host.playNote(note, vel); show(); }
    void letGo() { if (kbNote >= 0) { host.playNote(kbNote, 0); kbNote = -1; } if (kbDrag == BendDrag) ins.synth.setBend(0); kbDrag = NoDrag; } // the pitch wheel springs back
    int stripAt(float x, float y) const { return keyAt(x, y) >= 0 ? 3000 : bendBox().has(x, y) ? 3001 : modBox().has(x, y) ? 3002 : host.standalone() && tempoBox().has(x, y) ? 3003 : -1; }
    static bool plainHover(int h) { return h < 1000 || h >= 3000; } // nothing on the keyboard lights up under the mouse: only the hint line changes
    std::wstring stripHint(int h) const {
        if (h == 3000) return host.typingKeys() >= 0 ? L"Click a key to play it. Or type the letters on the keys: Left and Right move an octave, Up and Down set the velocity (" + std::to_wstring(host.typingVelocity()) + L"), Tab holds the notes"
                                                     : L"Click a key to play it, softer near its back, louder at its front. Slide across the keys to play one after another";
        if (h == 3001) return L"Pitch bend: drag up or down. It springs back when you let go. Settings chooses how far it bends";
        if (h == 3002) return std::wstring(L"Mod wheel: drag up to ") + (shown[ModWheel] < .5f ? L"open the filter" : L"add vibrato") + L". It stays where you leave it, a double-click sets it to zero. Settings chooses what it does";
        return host.midiClock() ? L"A MIDI clock sets the tempo now. Without one, the tempo here is used" : L"Tempo for the sequencer, arpeggiator, delay and synced LFOs. Drag up or down, use the wheel, or double-click to type it";
    }
    void tap() { // the tempo from the last few clicks; a pause of two seconds starts again
        const uint32_t t = platform::ticks(); if (!taps.empty() && t - taps.back() > 2000) taps.clear(); taps.push_back(t); if (taps.size() > 6) taps.erase(taps.begin());
        if (taps.size() >= 2) { const double beat = (taps.back() - taps.front()) / 1000. / (taps.size() - 1); if (beat > 0) host.setTempo(std::clamp(std::round(600 / beat) / 10, 20., 300.)); }
    }
    void applyKeys() { letGo(); kbShown = keysShown(host.standalone()); back.reset(); hover = -1; win->resize(width(), height()); host.resized(width(), height()); }
    void showKeys(bool on) { gKeys[host.standalone()] = on; platform::remember(host.standalone() ? "App keyboard" : "Keyboard", on); applyKeys(); } // other windows follow at their next look
    void wheelDraw(Graphics& g, const Box& b, float v, bool centred) { // a wheel seen from the front: dark at both ends, ridges that turn with it
        if (!inDamage(b)) return;
        LinearGradientBrush top(PointF(0, b.y), PointF(0, b.y + b.h / 2 + 1), skin().well, skin().buttonHot), bottom(PointF(0, b.y + b.h / 2 - 1), PointF(0, b.y + b.h), skin().buttonHot, skin().well);
        g.FillRectangle(&top, b.x, b.y, b.w, b.h / 2); g.FillRectangle(&bottom, b.x, b.y + b.h / 2, b.w, b.h / 2);
        const float span = b.h - 12, y = centred ? b.y + b.h / 2 - v * span / 2 : b.y + b.h - 6 - v * span;
        Pen ridge(Color(70, 0, 0, 0), 1); for (int i = -10; i <= 10; ++i) { const float r = y + 7.f * i; if (r > b.y + 3 && r < b.y + b.h - 3) g.DrawLine(&ridge, b.x + 3, r, b.x + b.w - 3, r); }
        Pen o(skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h); if (centred) { Pen m(skin().soft, 1.4f); g.DrawLine(&m, b.x - 5, b.y + b.h / 2, b.x - 1, b.y + b.h / 2); }
        SolidBrush cap(skin().accent); g.FillRectangle(&cap, b.x + 2, y - 3, b.w - 4, 6.f);
    }
    void keyboard(Graphics& g) {
        const int fl = host.insideFL() ? 0 : -1; auto name = [&](int n) { return L"C" + std::to_wstring(n / 12 + fl); }; // FL Studio calls middle C C5, others C4
        wheelDraw(g, bendBox(), ins.synth.bendNow(), true); wheelDraw(g, modBox(), ins.synth.wheelNow(), false);
        text(g, L"Bend", {8, H + 86.f, 46, 16}, 12, skin().soft); text(g, L"Mod", {42, H + 86.f, 46, 16}, 12, skin().soft);
        text(g, name(kbBase) + L" \x2013 " + name(kbBase + kKeys - 1), {86, H + 14.f, 76, 20}, 13, skin().text);
        button(g, BOctDown, L"\x2212"); button(g, BOctUp, L"+"); text(g, L"Octave", {86, H + 74.f, 76, 16}, 12, skin().soft);
        if (inDamage(keysArea())) {
            const Box k = keysBox(); SolidBrush white(Color(255, 236, 238, 243)), dark(Color(255, 26, 28, 34)), on(skin().accent); Pen edge(Color(255, 30, 32, 40), 1);
            for (int n = 0; n < kKeys; ++n) if (!black(n)) { const Box b = keyBox(n); const bool l = lit(kbBase + n); g.FillRectangle(l ? &on : &white, b.x, b.y, b.w, b.h); g.DrawRectangle(&edge, b.x, b.y, b.w, b.h); if (n % 12 == 0) text(g, name(kbBase + n), {b.x, b.y + b.h - 17, b.w, 15}, 10, l ? skin().onAccent : Color(255, 118, 122, 132)); }
            for (int n = 0; n < kKeys; ++n) if (black(n)) { const Box b = keyBox(n); g.FillRectangle(lit(kbBase + n) ? &on : &dark, b.x, b.y, b.w, b.h); }
            if (const int t = host.typingKeys(); t >= 0) { // the keys the computer keyboard plays: a line over them, and since 1.10.2 the letter that plays each one
                const int lo = std::max(t, kbBase), hi = std::min(t + host.typingSpan() - 1, kbBase + kKeys - 1);
                if (lo <= hi) { const Box a = keyBox(lo - kbBase), b = keyBox(hi - kbBase); g.FillRectangle(&on, a.x, k.y - 6, b.x + b.w - a.x, 3.f); }
                for (int n = lo; n <= hi; ++n) { const std::wstring c = host.typingLetter(n - t); if (c.empty()) continue; const Box b = keyBox(n - kbBase); const bool bl = black(n);
                    text(g, c, {b.x, b.y + b.h - (bl ? 17 : 34), b.w, 15}, 11, lit(n) ? skin().onAccent : bl ? Color(255, 196, 200, 210) : Color(255, 62, 68, 82), StringAlignmentCenter, FontStyleBold); }
            }
        }
        if (host.standalone()) {
            const bool clock = host.midiClock(); text(g, clock ? L"MIDI clock" : L"Tempo", {W - 92.f, H + 8.f, 76, 18}, 12, clock ? skin().accent : skin().soft);
            const Box t = tempoBox(); if (inDamage(t)) { SolidBrush w(skin().well); g.FillRectangle(&w, t.x, t.y, t.w, t.h); Pen o(skin().line, 1); g.DrawRectangle(&o, t.x, t.y, t.w, t.h); }
            wchar_t s[16]; std::swprintf(s, 16, L"%.1f", host.tempo()); text(g, s, t, 16, skin().text, StringAlignmentCenter, FontStyleBold); button(g, BTap, L"Tap");
        }
    }

    void down(float x, float y, bool shift) {
        if (kbShown && y >= H) { stripDown(x, y); return; }
        if (editing == VSeq && !chopPage && grid.has(x, y)) { snapshot(); win->capture(true); drawing = true; stepDown(x, y); return; }
        if ((grab = titleAt(x, y)) >= 0) { byPanel = false; grabbed = false; grabX = x; win->capture(true); dirty(); return; }
        if ((grab = panelAt(x, y)) >= 0) { byPanel = true; grabbed = false; over = grab; startOrder = ins.synth.fxOrder(); win->capture(true); dirty(); return; }
        if (editing == VFx && eq.has(x, y)) { const int k = pointAt(x, y); if (k < 0) return; if (k != eqPick) { eqPick = k; relayout(); } snapshot(); win->capture(true); eqDrag = true; lastX = x; lastY = y; const EqPoint& q = kEqPoints[k]; eqOff[0] = x - pointX(k); eqOff[1] = y - pointY(k); host.beginEdit(q.freq); if (q.gain >= 0) host.beginEdit(q.gain); dirty(); return; }
        if (waveOpen() && plot.has(x, y)) { snapshot(); win->capture(true); drawing = true; lastX = x; lastY = y; anchorX = x; anchorY = y; base = wave; draw(x, y, shift); return; }
        const int b = buttonAt(x, y);
        if (editing == VBrowse) win->searchBlur(); // a click anywhere else on the window: the keys go back to playing and to the host
        if (b >= 0) { press(b); return; }
        if (editing == VBrowse && browserDown(x, y)) return;
        if (editing == VSeq && chopPage && chopDown(x, y)) return;
        if (editing == VCtl && ed.has(x, y)) { auto& k = controls::state(); const int at = hardwareAt(x, y); k.taught = -1; k.teach = at == k.teach ? -1 : at; dirty(); return; }
        const int c = ctlAt(x, y);
        if (c < 0) return;
        if (ctls[c].t == Select) { choose(c); return; }
        drag = c; dragV = ins.synth.get(ctls[c].p); lastX = x; lastY = y;
        snapshot(); win->capture(true); if (ctls[c].t == Fader) morphOn(); host.beginEdit(ctls[c].p); if (ctls[c].t == Ruler) endPattern(x); if (ctls[c].t == Fader) slideTo(ctls[c], x); if (ctls[c].t == Mini) miniTo(ctls[c], x); show();
    }
    void slideTo(const Ctl& c, float x) { setParam(c.p, (x - c.b.x - 14) / (c.b.w - 28)); }
    static Box miniBar(const Ctl& c) { return {c.b.x + 78, c.b.y, c.b.w - 78 - 44, c.b.h}; } // a Mini's bar, between its name and its value
    void miniTo(const Ctl& c, float x) { const Box b = miniBar(c); setParam(c.p, (x - b.x) / b.w); }
    // Effects trade places by their tiles: once the mouse passes the middle of a neighbour, the two swap. A click alone switches the effect on or off.
    int titleAt(float x, float y) const { if (editing == VFx) for (int f = 0; f < kNumFx; ++f) if (fxTile[f].has(x, y)) return f; return -1; }
    // An effect's panel title can be dragged too: dropped on another effect, it takes that effect's place in the signal path. The panels
    // stay where they are and the tiles show the new order while the mouse moves; back over its own panel, nothing changes.
    int panelAt(float x, float y) const { if (editing == VFx) for (int f = 0; f < kNumFx; ++f) if (Box{fxBox[f].x, fxBox[f].y, fxBox[f].w, 26}.has(x, y)) return f; return -1; }
    void dropOn(float x, float y) {
        int t = -1; for (int f = 0; f < kNumFx; ++f) if (fxBox[f].has(x, y)) t = f; if (t < 0 || t == over) return; over = t;
        FxOrder o = startOrder; int from = 0, to = 0; while (o[from] != grab) ++from; while (o[to] != t) ++to; const uint8_t g = o[from];
        for (; from < to; ++from) o[from] = o[from + 1]; for (; from > to; --from) o[from] = o[from - 1]; o[to] = g;
        if (o == ins.synth.fxOrder()) { dirty(); return; } if (!grabbed) { snapshot(); grabbed = true; } ins.synth.setFxOrder(o); relayout();
    }
    void slide(float x) {
        FxOrder o = ins.synth.fxOrder(); int at = 0; while (o[at] != grab) ++at; const int was = at; auto mid = [&](int i) { return tile(i).x + tile(i).w / 2; };
        while (at + 1 < kNumFx && x > mid(at + 1)) { std::swap(o[at], o[at + 1]); ++at; }
        if (at == was) while (at > 0 && x < mid(at - 1)) { std::swap(o[at], o[at - 1]); --at; }
        if (at == was) return;
        if (!grabbed) { snapshot(); grabbed = true; } ins.synth.setFxOrder(o); relayout();
    }
    static int mixOf(int f) { static const int m[kNumFx] = {DistMix, PhMix, ChMix, DlMix, RvMix, CMix, EOn}; return m[f]; }
    void toggle(int f) { static const float first[kNumFx13] = {.35f, .4f, .4f, .25f, .25f, 1}; const int p = mixOf(f); const float v = ins.synth.get(p); if (f == FxEq) { once(p, v > .5f ? 0.f : 1.f); return; } if (v > 0) lastMix[f] = v; once(p, v > 0 ? 0.f : lastMix[f] > 0 ? lastMix[f] : first[f]); }
    // ---------- equalizer: points on a curve ----------
    float pointX(int k) const { return eq.x + std::clamp(octave10(toReal(kEqPoints[k].freq, shown[kEqPoints[k].freq])), .014f, .986f) * eq.w; }
    float dbY(float db) const { return eq.y + eq.h / 2 - std::clamp(db / 18, -1.2f, 1.2f) * (eq.h / 2 - 10); }
    float pointY(int k) const { return kEqPoints[k].gain < 0 ? eq.y + eq.h / 2 : dbY(toReal(kEqPoints[k].gain, shown[kEqPoints[k].gain])); }
    int pointAt(float x, float y) const { int k = -1; float best = 16; for (int i = 0; i < kPoints6; ++i) { const float d = std::hypot(x - pointX(i), y - pointY(i)) - (i == eqPick ? 2 : 0); if (d < best) best = d, k = i; } return k; }
    void pointTo(float x, float y) {
        const EqPoint& q = kEqPoints[eqPick]; const float u = std::clamp((x - eqOff[0] - eq.x) / eq.w, 0.f, 1.f); float hz = hzAt(u); if (q.freq == ELoCut && u < .02f) hz = 10; if (q.freq == EHiCut && u > .98f) hz = 20000; setParam(q.freq, toNorm(q.freq, hz));
        if (q.gain >= 0) { float db = (eq.y + eq.h / 2 - (y - eqOff[1])) / (eq.h / 2 - 10) * 18; if (std::fabs(db) < .4f) db = 0; setParam(q.gain, toNorm(q.gain, db)); }
    }
    void resetPoint(int k) { snapshot(); for (int p : {kEqPoints[k].freq, kEqPoints[k].gain, kEqPoints[k].q}) if (p >= 0) bare(p, defaultNorm(p)); }
    void move(float x, float y, bool shift) {
        if (kbDrag) { stripMove(x, y, shift); return; }
        if (grab >= 0) { if (byPanel) dropOn(x, y); else if (grabbed || std::fabs(x - grabX) > 5) slide(x); return; }
        if (eqDrag) { pointTo(x, y); return; }
        if (drawing) { if (editing == VSeq) stepPaint(x, y); else draw(x, y, shift); return; }
        if (drag >= 0 && ctls[drag].t == Ruler) { endPattern(x); return; }
        if (drag >= 0 && ctls[drag].t == Fader) { slideTo(ctls[drag], x); return; }
        if (drag >= 0 && ctls[drag].t == Mini) { miniTo(ctls[drag], x); return; }
        if (drag >= 0 && ctls[drag].t == Split) { const Ctl& c = ctls[drag]; const float gap = std::log(1.5f) / 6.9077553f, u = (x - c.b.x) / c.b.w, other = octave10(toReal(c.p == CLow ? CHigh : CLow, shown[c.p == CLow ? CHigh : CLow])); setParam(c.p, toNorm(c.p, hzAt(c.p == CLow ? std::min(u, other - gap) : std::max(u, other + gap)))); return; }
        if (drag >= 0) {
            const float range = ctls[drag].t == Slider ? ctls[drag].b.h - 48 : 170.f;
            dragV = std::clamp(dragV + ((lastY - y) + (ctls[drag].t == Slider ? 0 : (x - lastX) * .5f)) / range * (shift ? .12f : 1.f), 0.f, 1.f);
            lastX = x; lastY = y; if (ctls[drag].p == DlFree) freeTime(); setParam(ctls[drag].p, dragV); return;
        }
        const int b = buttonAt(x, y), c = b >= 0 ? -1 : ctlAt(x, y), title = b >= 0 || c >= 0 ? -1 : titleAt(x, y), panel = b >= 0 || c >= 0 || title >= 0 ? -1 : panelAt(x, y), h = b >= 0 ? 1000 + b : title >= 0 ? 2000 + title : panel >= 0 ? 2100 + panel : c >= 0 ? c : kbShown && y >= H ? stripAt(x, y) : editing == VSeq && chopPage && chopAt(x, y) >= 0 ? 4000 + chopAt(x, y) : editing == VBrowse ? homeAt(x, y) : -1;
        const bool inEq = editing == VFx && h < 0 && eq.has(x, y); if (h != hover || inEq != overEq) { const bool plain = plainHover(h) && plainHover(hover) && !inEq && !overEq; if (editing == VBrowse && plain) { hurt(homeBox(hover)); hurt(homeBox(h)); } hover = h; overEq = inEq; if (plain) show(); else dirty(); }
        win->cursor(waveOpen() && plot.has(x, y) ? PanelWindow::Cross : panel >= 0 ? PanelWindow::Move : title >= 0 || (c >= 0 && (ctls[c].t == Ruler || ctls[c].t == Split)) ? PanelWindow::Sides : (editing == VSeq && !chopPage && grid.has(x, y)) || (editing == VSeq && chopPage && chopAt(x, y) >= 0) || (editing == VCtl && b < 0 && hardwareAt(x, y) >= 0) || h >= 1000 || (c >= 0 && (ctls[c].t == Select || ctls[c].t == Mini)) ? PanelWindow::Hand : PanelWindow::Arrow);
    }
    void up() {
        if (kbDrag) { letGo(); show(); }
        if (grab >= 0) { const int f = grab; grab = over = -1; if (byPanel && grabbed && ins.synth.fxOrder() == startOrder) past.pop_back(); else if (grabbed) host.stateChanged(); else if (!byPanel) toggle(f); byPanel = false; dirty(); }
        if (eqDrag) { eqDrag = false; const EqPoint& q = kEqPoints[eqPick]; host.endEdit(q.freq); if (q.gain >= 0) host.endEdit(q.gain); dirty(); }
        if (drag >= 0) { const int p = ctls[drag].p; drag = -1; host.endEdit(p); show(); }
        if (drawing) { drawing = false; host.stateChanged(); dirty(); }
        win->capture(false);
    }
    bool dbl(float x, float y) {
        if (kbShown && y >= H) { if (modBox().has(x, y)) { ins.synth.setWheel(0); show(); return true; } if (host.standalone() && tempoBox().has(x, y)) { askTempo(tempoBox()); return true; } return false; }
        if ((waveOpen() && plot.has(x, y)) || (editing == VSeq && (chopPage || grid.has(x, y))) || buttonAt(x, y) >= 0) return false;
        if (editing == VFx && eq.has(x, y)) { const int k = pointAt(x, y); if (k < 0) return false; resetPoint(k); return true; }
        const int c = ctlAt(x, y); if (c < 0 || ctls[c].t == Select || ctls[c].t == Ruler || ctls[c].t == Fader) return false;
        once(ctls[c].p, defaultNorm(ctls[c].p)); return true;
    }
    // The parameter behind whatever is under the mouse, or -1. Buttons that switch a parameter count too.
    int paramAt(float x, float y) const {
        switch (buttonAt(x, y)) {
            case -1: break;
            case BSeq: case BRun: return SeqOn;
            case BModeSeq: case BModeArp: return SeqMode;
            case BMorph: case BMOff: case BMStab: case BMLoop: return MMode; case BFx: case BSynth: return -1;
            case BSettings: return -1;
            case BEdit1: case BEdit2: case BEdit3: return kOsc[buttonAt(x, y) - BEdit1].wave;
            default: return -1;
        }
        const int c = ctlAt(x, y); if (c >= 0) return ctls[c].p;
        if (editing == VFx) { for (int f = 0; f < kNumFx; ++f) if (fxTile[f].has(x, y) || Box{fxBox[f].x, fxBox[f].y, fxBox[f].w, 26}.has(x, y)) return mixOf(f); // an effect's tile or title: its mix
            if (eq.has(x, y)) { const int k = pointAt(x, y); if (k >= 0) return kEqPoints[k].gain >= 0 ? kEqPoints[k].gain : kEqPoints[k].freq; } }
        return -1;
    }
    void right(float x, float y) {
        if (editing == VBrowse) { win->searchBlur(); if (browserRight(x, y)) return; }
        if (buttonAt(x, y) == BName) { presetMenu(); return; } // the quick menu
        if (editing == VCtl && ed.has(x, y)) { const int at = hardwareAt(x, y); if (at >= 0 && win->popup({{1, L"Back to the factory number"}}, px(x), px(y)) == 1) controls::number(at, -1); dirty(); return; }
        const int param = paramAt(x, y); if (param < 0 || drag >= 0 || grab >= 0 || drawing || eqDrag) return;
        if (host.paramMenu(param, *win, px(x), px(y))) return;
        if (win->popup({{1, L"Reset to default"}}, px(x), px(y)) == 1) once(param, defaultNorm(param));
    }
    void wheel(float x, float y, float d, bool fine) {
        if (drag >= 0 || drawing || eqDrag || kbDrag) return;
        if (kbShown && y >= H) { if (modBox().has(x, y)) ins.synth.setWheel(std::clamp(ins.synth.wheelNow() + d * .05f, 0.f, 1.f)); else if (host.standalone() && tempoBox().has(x, y)) host.setTempo(std::clamp(std::round((host.tempo() + d * (fine ? .1 : 1)) * 10) / 10, 20., 300.)); show(); return; }
        if (editing == VSeq && chopPage) { if (chopList().has(x, y)) { cs.page = std::clamp(cs.page - (int)std::lround(d * 3), 0, std::max(0, (int)chopFound.size() - kChRows)); dirty(); } return; }
        if (editing == VBrowse && listBox().has(x, y)) { top = std::clamp(top - (int)std::lround(d * 3), 0, std::max(0, (int)found.size() - kBrRows)); dirty(); return; }
        if (editing == VFx && eq.has(x, y)) { int k = pointAt(x, y); if (k < 0) k = eqPick; if (kEqPoints[k].q >= 0) { if (k != eqPick) { eqPick = k; relayout(); } once(kEqPoints[k].q, ins.synth.get(kEqPoints[k].q) - d * (fine ? .01f : .05f)); } return; }
        const int c = ctlAt(x, y); if (c < 0) return;
        const int p = ctls[c].p; const ParamInfo& i = kParams[p];
        const float step = i.kind == Kind::Choice ? 1 / i.hi : p == O2Semi || p == O3Semi ? 1 / 24.f : isCount(p) ? 1 / 15.f : fine ? .005f : .03f;
        once(p, ins.synth.get(p) + d * (i.kind == Kind::Choice ? -step : step));
    }
    int menuAt(const Box& b, const std::vector<std::wstring>& items, int current) {
        std::vector<MenuItem> m; for (size_t i = 0; i < items.size(); ++i) m.push_back({(int)i + 1, items[i], (int)i == current});
        return popup(m, b) - 1;
    }
    // ---------- waves ----------
    static std::string waveFolder() { std::error_code e; const fs::path d = fs::u8path(platform::documents()) / "TapparSAW" / "Waves"; fs::create_directories(d, e); return d.u8string(); }
    static const wchar_t* waveName(int osc, int w) { static const wchar_t* a[] = {L"Saw", L"Square", L"Triangle", L"Drawn"}; static const wchar_t* b[] = {L"Saw", L"Pulse", L"Triangle", L"Sine", L"Drawn"}; return osc ? b[w] : a[w]; }
    bool superSaw(int osc) const { const OscParams& q = kOsc[osc]; return toReal(q.wave, ins.synth.get(q.wave)) == 0 && toReal(q.voices, ins.synth.get(q.voices)) > 1.5f; }
    MenuItem ownWaves(std::vector<std::string>& files) {
        files = filesIn(waveFolder(), ".wav"); MenuItem m{0, L"My waves"};
        for (size_t i = 0; i < files.size(); ++i) { MenuItem it{100 + (int)i, wideText(stem(files[i], 200).c_str())}; it.newColumn = i && i % 25 == 0; m.sub.push_back(it); }
        if (files.empty()) { MenuItem none{0, L"Use Save in the wave editor to add one"}; none.grayed = true; m.sub.push_back(none); } return m;
    }
    // The vowel waves (1.10), ids 60 to 69: a sung A, E, I, O and U, for a low voice and a high voice.
    static MenuItem vowelWaves(bool high) { MenuItem m{0, high ? L"Vowels, high voice" : L"Vowels, low voice"}; for (int i = 0; i < 5; ++i) m.sub.push_back({60 + 5 * high + i, kVowelNames[i]}); return m; }
    void waveMenu(int osc, const Box& b) {
        const OscParams& q = kOsc[osc]; const int now = (int)toReal(q.wave, ins.synth.get(q.wave)), drawn = osc ? kDrawn2 : kDrawn1; const bool flipped = ins.synth.get(q.invert) > .5f, playing = osc == 0 && model() > 0;
        std::vector<MenuItem> m{{1, L"Super Saw", !playing && superSaw(osc)}, {2, L"Saw", !playing && now == 0 && !superSaw(osc)}}; for (int i = 1; i <= drawn; ++i) m.push_back({2 + i, waveName(osc, i), !playing && now == i});
        std::vector<std::string> files; m.push_back(MenuItem::line()); m.push_back(ownWaves(files)); m.push_back(vowelWaves(false)); m.push_back(vowelWaves(true));
        if (osc == 0) { m.push_back(MenuItem::line()); for (const auto& f : instrumentMenu()) m.push_back(f); }
        m.push_back(MenuItem::line()); m.push_back({50, L"Invert", flipped});
        const int r = popup(m, b);
        if (r >= 200 && r < 200 + kNumInstruments) { pickModel(r - 200); return; }
        if (r == 1) { snapshot(); auto least = [&](int p, float v) { if (ins.synth.get(p) < .05f) bare(p, v); }; bare(q.wave, 0); bare(q.voices, toNorm(q.voices, 7)); bare(q.shape, 0); bare(q.stack, 0); least(q.detune, .35f); least(q.mix, .7f); least(q.width, .7f); } // seven voices around the note, as on the original
        else if (r == 2) { snapshot(); bare(q.wave, 0); bare(q.voices, 0); }
        else if (r > 2 && r < 50) once(q.wave, toNorm(q.wave, (float)(r - 2)));
        else if (r == 50) once(q.invert, flipped ? 0.f : 1.f);
        else if (r >= 60 && r < 60 + kVowelWaves) useWave(vowelWaveAt(r - 60), osc);
        else if (r >= 100 && (size_t)(r - 100) < files.size()) loadWave(files[r - 100], osc);
        if (playing && r > 0 && r != 50) bare(InsModel, 0.f); // a wave instead of the instrument, in the same step for Undo
    }
    // The real instruments (1.11): one menu of families under Osc 1's waves. Picking one sets its knobs to where it sounds as meant.
    int model() const { return std::clamp((int)std::lround(toReal(InsModel, ins.synth.get(InsModel))), 0, kNumInstruments - 1); }
    static const wchar_t* insLabel(int m, int k) {
        static const auto t = [] { std::vector<std::wstring> a; for (int i = 0; i < kNumInstruments * 6; ++i) a.push_back(wideText(kModels[i / 6].knob[i % 6])); return a; }();
        return t[std::clamp(m, 0, kNumInstruments - 1) * 6 + std::clamp(k, 0, 5)].c_str();
    }
    std::vector<MenuItem> instrumentMenu() const {
        static const struct { const wchar_t* name; std::vector<int> models; } groups[] = {{L"Electric pianos", {MTine, MReed, MFm}}, {L"Pianos", {MGrand, MUpright, MFelt}}, {L"Guitars", {MNylon, MSteel, MParlour, MTwelve, MSingleCoil, MHumbucker, MJazzGuitar, MUkulele, MMandolin, MBanjo}},
            {L"Harp and bass", {MHarp, MPluckBass}}, {L"Strings", {MViolin, MCello, MDouble, MStrings, MPizz}}, {L"Brass", {MTrumpet, MMuted, MTrombone, MHorn, MBrass}}, {L"Woodwinds", {MFlute, MClarinet, MOboe, MSax}}};
        std::vector<MenuItem> out; const int now = model();
        for (const auto& g : groups) { MenuItem f{0, g.name}; for (int m : g.models) { MenuItem it{200 + m, wideText(kInstruments[m]), m == now}; it.grayed = !modelBuilt(m); f.sub.push_back(it); } out.push_back(f); }
        return out;
    }
    void pickModel(int m) { snapshot(); bare(InsModel, toNorm(InsModel, (float)m)); for (int k = 0; k < 6; ++k) bare(Ins1 + k, kModels[m].def[k]); relayout(); }
    void loadWave(const std::string& path, int osc) {
        std::vector<uint8_t> d; std::vector<float> m; double rate = 44100; Wave w;
        if (!readFile(path, d, 64 << 20) || !(wavePoints(d.data(), d.size(), w) || (readAudio(d.data(), d.size(), m, rate) && waveFromAudio(m, rate, w)))) { win->message(L"That file could not be read as a wave. Use a WAV or MP3."); return; }
        useWave(w, osc);
    }
    void useWave(const Wave& w, int osc) { // the oscillator plays it as its drawn wave
        snapshot(); const OscParams& q = kOsc[osc]; ins.synth.waves[osc].set(w); if (toReal(q.wave, ins.synth.get(q.wave)) != (osc ? kDrawn2 : kDrawn1)) bare(q.wave, 1);
        if (editing == osc) { wave = w; spectrumOf(); } host.stateChanged(); dirty();
    }
    void waveFiles() {
        std::vector<std::string> files; std::vector<MenuItem> m{ownWaves(files), vowelWaves(false), vowelWaves(true), MenuItem::line(), {1, L"Open a file..."}, {2, L"Open wave folder"}}; const int r = popup(m, btn[BWLoad]);
        if (r == 1) { const std::string f = win->askOpen({"wav", "mp3"}); if (!f.empty()) loadWave(f, editing); } else if (r == 2) platform::reveal(waveFolder()); else if (r >= 60 && r < 60 + kVowelWaves) useWave(vowelWaveAt(r - 60), editing); else if (r >= 100 && (size_t)(r - 100) < files.size()) loadWave(files[r - 100], editing);
    }
    void saveWave() {
        const std::string f = win->askSave(waveFolder(), "My wave", "wav"); if (f.empty()) return;
        const auto d = waveToWav(wave); std::ofstream o(fs::u8path(f), std::ios::binary); o.write((const char*)d.data(), (std::streamsize)d.size()); o.close(); if (!o) win->message(L"The wave could not be saved there. Try another folder.");
    }

    void choose(int c) {
        for (int o = 0; o < kOscs; ++o) if (ctls[c].p == kOsc[o].wave) { waveMenu(o, selectBox(ctls[c])); return; }
        const int p = ctls[c].p; if (kParams[p].hi == 1) { once(p, ins.synth.get(p) > .5f ? 0.f : 1.f); return; } // on or off needs no menu
        std::vector<std::wstring> v; for (int i = 0; i <= (int)kParams[p].hi; ++i) v.push_back(wideText(kParams[p].choices[i]));
        const int r = menuAt(selectBox(ctls[c]), v, (int)toReal(p, ins.synth.get(p)));
        if (r >= 0) once(p, toNorm(p, (float)r));
    }
    void preset(int i) {
        i = (i + kNumPresets) % kNumPresets; snapshot(); if (i) { kind = kPresets[i].category; heldNotes = !kPresets[i].sequence; remember(std::string("Factory/") + kPresets[i].name); } tagsNow = builtInTags(i);
        ins.loadPresetExtras(i);
        // through the host, so automation recording and undo see it
        applyPreset(i, [&](int p, float v) { if (p != ModWheel && v != ins.synth.get(p)) bare(p, v); }); // what the mod wheel does is the player's choice, not the preset's
        reorder(); host.stateChanged(); follow(); dirty();
    }
    void follow() { if (editing == VBrowse && !trying) { pick = rowNow(); showPick(); } } // the Presets page lights what was loaded some other way
    int presetIndex() const { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(ins.name, kPresets[i].name)) return i; return 0; }
    // The preset menu: the built-in categories, each with your own sounds of that category at the bottom, then My presets and
    // your own categories, then sharing.
    enum { kFileIds = 10000, kShareIds = 8000, kSharePreset = 9001, kCopyText, kPasteText, kAddFile, kOpenFolder };
    // The arrows beside the name walk the drop-down's own order: a category's Sounds, its Sequences, then each subcategory (DNB, DNB Sequences), and on into the next category.
    // From one of the user's own presets they walk that category's files.
    std::vector<int> menuOrder() const { return Instrument::presetOrder(); }
    void stepMenu(int d) {
        const int now = presetIndex();
        if (!now && !ownFile.empty()) for (const auto& sh : library()) { const auto at = std::find(sh.files.begin(), sh.files.end(), ownFile); if (at != sh.files.end()) { const int n = (int)sh.files.size(); openPreset(sh.files[(size_t)(((int)(at - sh.files.begin()) + d + n) % n)]); return; } }
        const std::vector<int> order = menuOrder(); const int n = (int)order.size(); if (!n) return;
        const auto at = std::find(order.begin(), order.end(), now); preset(at == order.end() ? order[d > 0 ? 0 : (size_t)n - 1] : order[(size_t)(((int)(at - order.begin()) + d + n) % n)]);
    }
    void presetMenu() {
        const int now = presetIndex(); const auto shelves = library(); std::vector<std::string> files; std::vector<MenuItem> root{{1, L"Init", now == 0 && !std::strcmp(ins.name, "Init")}, MenuItem::line()};
        auto own = [&](const Shelf& s, MenuItem& into) { for (const auto& f : s.files) { MenuItem it{kFileIds + (int)files.size(), wideText(stem(f, 200).c_str()), !now && f == ownFile}; it.newColumn = !into.sub.empty() && into.sub.size() % 25 == 0; into.checked |= it.checked; into.sub.push_back(it); files.push_back(f); } };
        for (int c = 0; c < kNumCategories; ++c) {
            MenuItem cat{0, wideText(kCategories[c]), now && kPresets[now].category == c};
            std::vector<const char*> subs{nullptr}; for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == c && kPresets[i].sub && std::find_if(subs.begin(), subs.end(), [&](const char* t) { return t && !std::strcmp(t, kPresets[i].sub); }) == subs.end()) subs.push_back(kPresets[i].sub);
            for (const char* sc : subs) for (int seq = 0; seq < 2; ++seq) { // Sounds, Sequences, then each subcategory's, such as DNB and DNB Sequences
                const std::string label = sc ? std::string(sc) + (seq ? " Sequences" : "") : seq ? "Sequences" : "Sounds"; MenuItem sub{0, wideText(label.c_str())};
                for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == c && kPresets[i].sequence == (seq == 1) && (sc ? kPresets[i].sub && !std::strcmp(kPresets[i].sub, sc) : !kPresets[i].sub)) { MenuItem it{i + 1, wideText(kPresets[i].name), i == now}; it.newColumn = !sub.sub.empty() && sub.sub.size() % 20 == 0; sub.checked |= i == now; sub.sub.push_back(it); }
                if (sc && seq == 0 && !cat.sub.empty()) cat.sub.push_back(MenuItem::line());
                if (!sub.sub.empty()) cat.sub.push_back(sub);
            }
            for (const auto& s : shelves) if (builtIn(s.category) == c && !s.files.empty()) { MenuItem mine{0, L"Your own"}; own(s, mine); cat.checked |= mine.checked; cat.sub.push_back(MenuItem::line()); cat.sub.push_back(mine); }
            root.push_back(cat);
        }
        root.push_back(MenuItem::line());
        for (const auto& s : shelves) if (builtIn(s.category) < 0) {
            MenuItem m{0, wideText(s.category.c_str())}; own(s, m);
            if (m.sub.empty()) { MenuItem none{0, s.category == kMine ? L"Use Save to add one" : L"Empty"}; none.grayed = true; m.sub.push_back(none); }
            root.push_back(m);
        }
        root.push_back(MenuItem::line()); root.push_back({kSharePreset, L"Share this preset as a file..."});
        MenuItem share{0, L"Share a category as a file"}; for (size_t k = 0; k < shelves.size(); ++k) if (!shelves[k].files.empty()) share.sub.push_back({kShareIds + (int)k, wideText(shelves[k].category.c_str())});
        if (share.sub.empty()) share.grayed = true; root.push_back(share);
        root.push_back({kCopyText, L"Copy preset as text"}); root.push_back({kPasteText, L"Paste preset from text"});
        root.push_back({kAddFile, L"Add presets from a file..."}); root.push_back({kOpenFolder, L"Open the presets folder"});
        const int r = popup(root, btn[BName]);
        if (r >= kFileIds && (size_t)(r - kFileIds) < files.size()) openPreset(files[r - kFileIds]);
        else if (r >= kShareIds && (size_t)(r - kShareIds) < shelves.size()) shareCategory(shelves[r - kShareIds]);
        else if (r == kSharePreset) sharePreset(); else if (r == kCopyText) copyText(); else if (r == kPasteText) pasteText();
        else if (r == kAddFile) { const std::string f = win->askOpen({"tapparsaw"}); if (!f.empty()) addFrom(f); }
        if (editing == VBrowse && (r == kPasteText || r == kAddFile)) { buildRows(); refilter(); showPick(); dirty(); } // the list shows what came in
        else if (r == kOpenFolder) platform::reveal(presetFolder());
        else if (r > 0 && r <= kNumPresets) preset(r - 1);
    }
    // ---------- the Presets page (since 1.11 the window opens here; before, the browser was a page over the others) ----------
    // Find on the left (chips for role, sounds like, style and character), the list in the middle, the loaded sound on the right, and
    // the Shape strip and the keyboard under it all: find, hear and load, shape, play. Trying a preset loads it. One Undo covers a run
    // of trying, and Esc brings back the sound from before the run; any other change, Enter or another page ends the run.
    struct Row { int preset = 0; std::string file, name; Tags tags; int coll = 1; const Character* ch = nullptr; }; // preset > 0: built in; else an own file. coll: 1 factory, 2 my presets, 3 and up own categories. ch: measured (built-in presets)
    std::vector<Row> rows; std::vector<int> found; std::vector<std::string> colls; // colls: All, Factory, My presets, then own categories
    BrowseFilter bf; int coll = 0, pick = -1, top = 0, nearTo = -1; int counts[4][32] = {}; std::vector<std::string> favs, recents; Tags tagsNow; bool hearAll = false;
    std::vector<uint8_t> before; std::string beforeFile; char beforeName[32] = ""; bool browsed = false, trying = false, noUndo = false, twiceNow = false;
    static constexpr int kBrRows = 15, kChipHover = 5000, kRowHover = 5600; static constexpr float kBrTop = 152, kBrRow = 22, kFindX = 26, kFindW = 296;
    struct Chip { int list, i; Box b; }; std::vector<Chip> chips; float chipHead[4] = {}; // list: ByRole, ByStyle, ByLike or ByTrait
    Box listBox() const { return {352, kBrTop, 428, kBrRow * kBrRows}; }
    Box rowBox(int k) const { return {352, kBrTop + kBrRow * k, 420, kBrRow}; }
    Box searchBox() const { return {352, 118, 318, 26}; }
    static float chipWidth(const char* s) { float w = 18; for (const char* c = s; *c; ++c) w += std::strchr("iljtfrI.,' ", *c) ? 3.8f : std::strchr("mwMW", *c) ? 10.2f : *c >= 'A' && *c <= 'Z' ? 8.f : *c == '&' ? 8.6f : 6.6f; return std::ceil(w); }
    template <class A> void homeLayout(A&& add) {
        secs.push_back({"FIND", {14, 88, 318, 412}, -1, VBrowse}); secs.push_back({"PRESETS", {340, 88, 452, 412}, -1, VBrowse}); secs.push_back({"THIS SOUND", {800, 88, 306, 412}, -1, VBrowse});
        chips.clear(); float y = 116; int g = 0; // the chips flow in their column, a heading over each list
        auto list = [&](int which, int n, const char* const* names) {
            chipHead[g++] = y; y += 17; float x = kFindX;
            for (int i = 0; i < n; ++i) { const float w = std::min(chipWidth(names[i]), kFindW); if (x > kFindX && x + w > kFindX + kFindW) { x = kFindX; y += 23; } chips.push_back({which, i, {x, y, w, 20}}); x += w + 5; }
            y += 23 + 8;
        };
        list(ByRole, kNumCategories, kCategories); list(ByLike, kNumLikes, kLikes); list(ByStyle, kNumStyles, kStyles); list(ByTrait, kNumTraits, kTraits);
        btn[BShowAll] = {228, 91, 72, 22}; btn[BColl] = {470, 91, 130, 22}; btn[BPlayed] = {604, 91, 160, 22}; btn[BFavs] = {674, 118, 30, 26}; btn[BRecent] = {708, 118, 72, 26};
        btn[BHear] = {812, 444, 136, 30}; btn[BLikeThis] = {954, 444, 140, 30};
        add(Cutoff, Big, Box{812, 180, 112, 128}, VBrowse, nullptr);
        const int* slot = homeSlot(); for (int i = 0; i < 6; ++i) add(slot[i], Knob, Box{930 + 55.f * (i % 3), 194 + 62.f * (i / 3), 54, 60}, VBrowse, slot[i] >= Ins1 && slot[i] <= Ins6 ? insLabel(model(), slot[i] - Ins1) : nullptr);
        static const int mixes[5] = {DistMix, PhMix, ChMix, DlMix, RvMix}; static const wchar_t* names[5] = {L"Distortion", L"Phaser", L"Chorus", L"Delay", L"Reverb"};
        for (int k = 0; k < 5; ++k) add(mixes[k], Mini, Box{812, 322 + 22.f * k, 282, 20}, VBrowse, names[k]);
    }
    // The six knobs beside the Cutoff: what makes the sound. For the classic synth sounds that is the first oscillator's stack.
    const int* homeSlot() const { static const int saw[6] = {O1Detune, O1Mix, O1Width, SubLevel, NoiseLevel, Glide}, real[6] = {Ins1, Ins2, Ins3, Ins4, Ins5, Ins6}; return model() ? real : saw; } // a real instrument's own six (1.11)
    std::wstring slotName() const { if (const int m = model()) return wideText(kInstruments[m]); return wideText(kParams[kOsc[0].wave].choices[std::clamp((int)toReal(kOsc[0].wave, ins.synth.get(kOsc[0].wave)), 0, (int)kParams[kOsc[0].wave].hi)]); }
    static std::string favFile() { return (fs::u8path(presetFolder()).parent_path() / "Favourites.txt").u8string(); }
    static std::string recentFile() { return (fs::u8path(presetFolder()).parent_path() / "Recent.txt").u8string(); }
    std::string favKey(const Row& r) const { if (r.preset) return std::string("Factory/") + r.name; return fileKey(r.file); }
    static std::string fileKey(const std::string& f) { std::error_code e; return fs::relative(fs::u8path(f), fs::u8path(presetFolder()), e).generic_u8string(); }
    bool isFav(const Row& r) const { const std::string k = favKey(r); return std::find(favs.begin(), favs.end(), k) != favs.end(); }
    static void readList(const std::string& file, std::vector<std::string>& to) { to.clear(); std::ifstream f(fs::u8path(file)); std::string l; while (std::getline(f, l) && to.size() < 5000) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) to.push_back(l); } }
    static void writeList(const std::string& file, const std::vector<std::string>& v) { std::ofstream f(fs::u8path(file), std::ios::binary); for (const auto& s : v) f << s << "\n"; }
    void loadFavs() { readList(favFile(), favs); readList(recentFile(), recents); }
    void toggleFav(const Row& r) { const std::string k = favKey(r); auto at = std::find(favs.begin(), favs.end(), k); if (at == favs.end()) favs.push_back(k); else favs.erase(at); writeList(favFile(), favs); refilter(); dirty(); }
    void remember(const std::string& key) { // Recent: the presets loaded lately, newest first
        if (recents.empty()) readList(recentFile(), recents); if (!recents.empty() && recents.front() == key) return;
        recents.erase(std::remove(recents.begin(), recents.end(), key), recents.end()); recents.insert(recents.begin(), key); if (recents.size() > 40) recents.resize(40); writeList(recentFile(), recents);
    }
    int recentAt(const Row& r) const { const auto at = std::find(recents.begin(), recents.end(), favKey(r)); return at == recents.end() ? -1 : (int)(at - recents.begin()); }
    void buildRows() {
        rows.clear(); colls = {"All", "Factory", kMine};
        for (int i = 1; i < kNumPresets; ++i) { Row r; r.preset = i; r.name = kPresets[i].name; r.tags = builtInTags(i); r.ch = builtInCharacter(i); rows.push_back(r); }
        for (const auto& s : library()) {
            const int b = builtIn(s.category); int c = 2; if (b < 0 && s.category != kMine) { colls.push_back(s.category); c = (int)colls.size() - 1; }
            for (const auto& f : s.files) { Row r; r.file = f; r.name = stem(f, 200); r.coll = c; std::vector<uint8_t> d; PresetMeta m; if (readFile(f, d, kMostFile)) splitPreset(d.data(), d.size(), m); r.tags = parseTags(m.tags); if (b >= 0 && r.tags.role < 0) r.tags.role = b; rows.push_back(r); }
        }
        if (coll >= (int)colls.size()) coll = 0; nearTo = -1;
    }
    bool inColl(const Row& r) const { return coll == 0 || r.coll == coll; }
    static int ones(uint32_t v) { int n = 0; for (; v; v &= v - 1) ++n; return n; }
    float apart(const Row& a, const Row& b) const { // how far two presets are from each other, for More like this
        float d = (a.tags.role != b.tags.role ? 60.f : 0.f) + (a.tags.like != b.tags.like ? 45.f : 0.f) + (a.tags.sequence != b.tags.sequence ? 30.f : 0.f) - 6.f * ones(a.tags.styles & b.tags.styles);
        if (a.ch && b.ch) { const float x[5] = {(float)a.ch->bright - b.ch->bright, (float)a.ch->wide - b.ch->wide, (float)a.ch->motion - b.ch->motion, (float)a.ch->dirt - b.ch->dirt, (float)a.ch->punch - b.ch->punch}; float s = 0; for (float v : x) s += v * v; d += std::sqrt(s); }
        else d += 40 + 10.f * ones(a.tags.traits ^ b.tags.traits);
        return d;
    }
    void refilter() {
        found.clear(); std::memset(counts, 0, sizeof counts);
        for (int i = 0; i < (int)rows.size(); ++i) {
            const Row& r = rows[i]; if (!inColl(r) || (bf.recent && recentAt(r) < 0)) continue; const bool fav = bf.favourites && isFav(r);
            if (browseMatch(r.name, r.tags, fav, bf)) found.push_back(i);
            if (r.tags.role >= 0 && browseMatch(r.name, r.tags, fav, bf, ByRole)) ++counts[ByRole][r.tags.role];
            if (browseMatch(r.name, r.tags, fav, bf, ByStyle)) for (int s = 0; s < kNumStyles; ++s) counts[ByStyle][s] += r.tags.styles >> s & 1;
            if (r.tags.like >= 0 && browseMatch(r.name, r.tags, fav, bf, ByLike)) ++counts[ByLike][r.tags.like];
            if (browseMatch(r.name, r.tags, fav, bf, ByTrait) && (r.tags.traits & bf.traits) == bf.traits) for (int t = 0; t < kNumTraits; ++t) counts[ByTrait][t] += r.tags.traits >> t & 1; // character words add up
        }
        if (nearTo >= 0 && nearTo < (int)rows.size()) { std::vector<std::pair<float, int>> d; for (int i : found) d.push_back({i == nearTo ? -1e9f : apart(rows[i], rows[nearTo]), i}); std::stable_sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.first < b.first; }); for (size_t k = 0; k < d.size(); ++k) found[k] = d[k].second; }
        else if (bf.recent) std::stable_sort(found.begin(), found.end(), [&](int a, int b) { return recentAt(rows[a]) < recentAt(rows[b]); });
        else std::stable_sort(found.begin(), found.end(), [&](int a, int b) { const Row &p = rows[a], &q = rows[b]; const int x = p.tags.role < 0 ? 99 : p.tags.role, y = q.tags.role < 0 ? 99 : q.tags.role; if (x != y) return x < y; return browse::lower(p.name) < browse::lower(q.name); });
        pick = rowNow(); top = std::clamp(top, 0, std::max(0, (int)found.size() - kBrRows));
    }
    int rowNow() const { // where the sound that plays now is in the list, or -1
        const int n = presetIndex();
        for (int k = 0; k < (int)found.size(); ++k) { const Row& r = rows[found[k]]; if ((r.preset && r.preset == n && ownFile.empty()) || (!r.preset && r.file == ownFile)) return k; }
        return -1;
    }
    int rowOf() const { const int n = presetIndex(); for (int i = 0; i < (int)rows.size(); ++i) if ((rows[i].preset && rows[i].preset == n && ownFile.empty()) || (!rows[i].preset && rows[i].file == ownFile)) return i; return -1; } // the sound that plays now, in all rows
    void showPick() { if (pick < 0) return; if (pick < top) top = pick; if (pick >= top + kBrRows) top = pick - kBrRows + 1; }
    void homeOpen() { loadFavs(); buildRows(); refilter(); showPick(); homeSearch(); } // each time the page shows: own presets may have come or gone
    void homeSearch() { if (!win) return; const Box s = searchBox(); win->searchStart(wideText(bf.query.c_str()), px(s.x), px(s.y), px(s.w), px(s.h), L"Search names and tags", false); } // without the focus: the app's computer keyboard keeps playing
    void endTrying(bool keep) { // Enter keeps what was tried, Esc brings back the sound from before
        if (!keep && browsed) { apply(before); std::memcpy(ins.name, beforeName, sizeof beforeName); ownFile = beforeFile; if (!past.empty()) past.pop_back(); refilter(); showPick(); }
        browsed = false; dirty();
    }
    void tryRow(int k, bool hearIt = false) { // plays the k-th sound of the list; one Undo covers all the trying
        if (k < 0 || k >= (int)found.size()) return; const Row& r = rows[found[k]];
        if (!browsed) { before = ins.save(); beforeFile = ownFile; std::memcpy(beforeName, ins.name, sizeof beforeName); }
        noUndo = browsed; trying = true; if (r.preset) preset(r.preset); else openPreset(r.file); trying = false; noUndo = false;
        browsed = true; pick = k; showPick(); if (hearIt || hearAll) hear(); dirty();
    }
    // ‹ and ›: through the list the browser shows, when something is chosen there
    bool stepFound(int d) {
        if (!bf.any() && coll == 0 && nearTo < 0) return false; if (rows.empty()) { loadFavs(); buildRows(); } refilter(); if (found.empty()) return false;
        const int k = pick < 0 ? (d > 0 ? 0 : (int)found.size() - 1) : (pick + d + (int)found.size()) % (int)found.size();
        if (editing == VBrowse) { tryRow(k); return true; }
        const Row& r = rows[found[k]]; if (r.preset) preset(r.preset); else openPreset(r.file); pick = k; if (hearAll) hear(); return true;
    }
    void searchKey(int k) {
        if (editing == VSeq && chopPage) { chopKey(k); return; }
        if (editing != VBrowse) return;
        if (k == PanelEvents::Enter) { endTrying(true); return; } if (k == PanelEvents::Escape) { endTrying(false); return; }
        const int step = k == PanelEvents::Up ? -1 : k == PanelEvents::Down ? 1 : k == PanelEvents::PageUp ? -kBrRows : kBrRows; if (found.empty()) return;
        tryRow(std::clamp(pick < 0 ? (step > 0 ? 0 : (int)found.size() - 1) : pick + step, 0, (int)found.size() - 1));
    }
    uint32_t& chipBits(int list) { return list == ByRole ? bf.roles : list == ByStyle ? bf.styles : list == ByLike ? bf.likes : bf.traits; }
    bool chipOn(const Chip& c) const { const uint32_t b = c.list == ByRole ? bf.roles : c.list == ByStyle ? bf.styles : c.list == ByLike ? bf.likes : bf.traits; return (b >> c.i & 1) != 0; }
    int homeAt(float x, float y) const { // what the mouse is over on the Presets page, as a hover number
        for (size_t k = 0; k < chips.size(); ++k) if (chips[k].b.has(x, y)) return kChipHover + (int)k;
        for (int k = 0; k < kBrRows; ++k) if (rowBox(k).has(x, y) && top + k < (int)found.size()) return kRowHover + k;
        return -1;
    }
    Box homeBox(int h) const { if (h >= kRowHover && h < kRowHover + kBrRows) return rowBox(h - kRowHover); if (h >= kChipHover && h < kChipHover + (int)chips.size()) return chips[h - kChipHover].b; return {}; }
    bool browserDown(float x, float y) {
        const int h = homeAt(x, y); if (h < 0) return false;
        if (h >= kRowHover) { const int k = h - kRowHover; if (x < rowBox(k).x + 24) toggleFav(rows[found[top + k]]); else tryRow(top + k, twiceNow); return true; }
        const Chip& c = chips[h - kChipHover]; chipBits(c.list) ^= 1u << c.i; refilter(); top = 0; showPick(); dirty(); return true;
    }
    bool browserRight(float x, float y) { const int h = homeAt(x, y); if (h < kRowHover) return h >= 0; tagMenu(found[top + h - kRowHover], x, y); return true; }
    std::wstring homeHint(int h) const {
        if (h >= kRowHover) { const Row& r = rows[found[top + h - kRowHover]]; return wideText(r.name.c_str()) + L": click to load it and play it. Double-click to hear its phrase. The star makes it a favourite, a right-click shows more"; }
        const Chip& c = chips[h - kChipHover]; const int n = counts[c.list][c.i]; const std::wstring many = std::to_wstring(n) + (n == 1 ? L" preset" : L" presets");
        if (c.list == ByTrait) { static const wchar_t* says[kNumTraits] = {L"among the darkest of its role", L"among the brightest of its role", L"a wide stereo image", L"keeps moving while a note is held", L"plainly distorted", L"a hard, quick attack", L"a soft, slow attack"}; return wideText(kTraits[c.i]) + L", measured: " + says[c.i] + L". " + many + L" with the other filters. Lit words add up: each one must hold"; }
        return wideText((c.list == ByRole ? kCategories : c.list == ByStyle ? kStyles : kLikes)[c.i]) + L": " + many + L" with the other filters as they are. Light more in one list to let any of them through";
    }
    // Hear it: a few bars that suit the sound, in the song's or the app's tempo. A bass line for basses, chords for pads, keys and synths,
    // a line for leads and an arpeggio for plucks, from the Axechops phrases of the genre nearest its style. A sound that plays a pattern
    // of its own, or an effect, holds a chord or a note instead.
    void hear() {
        const int r = rowOf(); const Tags t = r >= 0 ? rows[r].tags : tagsNow; const int role = t.role; std::vector<Synth::HearNote> v;
        const bool own = ins.synth.get(SeqOn) > .5f || cs.on, line = role == 0 || role == 2 || role == 5; // Bass, Lead, FX & Risers: one note at a time
        if (own || role == 5 || role == 3) { const int root = role == 0 ? 33 : role == 2 || role == 5 ? 57 : 45; if (line) v.push_back({0, 7.5, root, .8f}); else for (int k : {0, 7, 12, 15}) v.push_back({0, 7.5, root + k, .75f}); }
        else {
            static const int8_t genreOf[kNumStyles] = {0, 0, 2, 2, 2, 1, 1, 0, 1, 1, 1, 3, 3, 3, 1, 2}; int genre = 1; for (int s = 0; s < kNumStyles; ++s) if (t.styles >> s & 1) { genre = genreOf[s]; break; }
            const int want = role == 0 ? 0 : role == 2 ? 2 : role == 4 ? 3 : 1; std::vector<int> fit; for (int i = 0; i < kNumChops; ++i) if (kChops[i].role == want && kChops[i].genre == genre) fit.push_back(i);
            if (fit.empty()) for (int i = 0; i < kNumChops; ++i) if (kChops[i].role == want) fit.push_back(i);
            uint32_t hash = 2166136261u; for (const char* c = ins.name; *c; ++c) hash = (hash ^ (uint8_t)*c) * 16777619u; // the same sound always plays the same phrase
            ChopSettings p; p.chop = fit.empty() ? 0 : fit[hash % fit.size()]; p.key = 9; p.flair = 0;
            for (const ChopEvent& e : chopNotes(p, 9)) if (e.at < 8) v.push_back({e.at, std::min(e.len, 8 - e.at), e.note, e.vel});
        }
        ins.synth.hear(v); hearUntil = platform::ticks() + (uint32_t)(8 * 60000 / std::max(40., ins.synth.tempo())) + 1500;
    }
    void hearStop() { if (ins.synth.hearing()) ins.synth.hear({}); }
    uint32_t hearUntil = 0;
    void tagMenu(int i, float x, float y) { // a favourite, and the tags of own presets
        Row& r = rows[i]; std::vector<MenuItem> m{{1, isFav(r) ? L"Remove from favourites" : L"Add to favourites"}};
        if (!r.preset) {
            MenuItem role{0, L"Role"}, style{0, L"Style"}, like{0, L"Sounds like"};
            for (int c = 0; c < kNumCategories; ++c) role.sub.push_back({100 + c, wideText(kCategories[c]), r.tags.role == c});
            for (int s = 0; s < kNumStyles; ++s) style.sub.push_back({200 + s, wideText(kStyles[s]), (r.tags.styles >> s & 1) != 0});
            for (int l = 0; l < kNumLikes; ++l) like.sub.push_back({300 + l, wideText(kLikes[l]), r.tags.like == l});
            m.push_back(MenuItem::line()); m.push_back(role); m.push_back(style); m.push_back(like); m.push_back({2, L"Plays a sequence", r.tags.sequence}); m.push_back(MenuItem::line()); m.push_back({3, L"Show the file"});
        }
        const int c = win->popup(m, px(x), px(y)); if (c <= 0) return;
        if (c == 1) { toggleFav(r); return; } if (c == 3) { platform::revealFile(r.file); return; }
        Tags t = r.tags; if (c == 2) t.sequence = !t.sequence; else if (c >= 300) t.like = t.like == c - 300 ? -1 : c - 300; else if (c >= 200) t.styles ^= 1u << (c - 200); else if (c >= 100) t.role = c - 100;
        std::vector<uint8_t> d; PresetMeta meta; if (!readFile(r.file, d, kMostFile)) return; d.resize(splitPreset(d.data(), d.size(), meta)); meta.tags = tagsText(t);
        if (!writeFile(r.file, presetFile(d, meta))) { win->message(L"That preset could not be changed. Is its folder read-only?"); return; }
        r.tags = t; if (r.file == ownFile) tagsNow = t; refilter(); dirty();
    }
    // the tags a sound saved now gets: those of the sound it came from, its category and whether it plays a sequence
    Tags tagsFor(const std::string& category) const { Tags t = tagsNow; const int b = builtIn(category); if (b >= 0) t.role = b; t.sequence = ins.synth.get(SeqOn) > .5f; return t; }
    void star(Graphics& g, float cx, float cy, float r, bool filled, Color c) { // drawn: fonts do not all have the star
        PointF v[10]; for (int i = 0; i < 10; ++i) { const float a = -1.5707963f + i * .62831853f, q = i % 2 ? r * .45f : r; v[i] = PointF(cx + q * std::cos(a), cy + q * std::sin(a)); }
        GraphicsPath p; p.AddPolygon(v, 10); if (filled) { SolidBrush b(c); g.FillPath(&b, &p); } else { Pen o(c, 1.1f); g.DrawPath(&o, &p); }
    }
    static std::string kindLine(const Tags& t, bool styles) { // "Lead · Supersaw · Trance, Progressive"
        std::string s = t.role >= 0 ? kCategories[t.role] : ""; auto add = [&](const std::string& w) { if (!w.empty()) s += (s.empty() ? "" : " \xC2\xB7 ") + w; };
        if (t.like >= 0) add(kLikes[t.like]); if (t.sequence) add("Sequence");
        if (styles) { std::string st; for (int i = 0; i < kNumStyles; ++i) if (t.styles >> i & 1) st += (st.empty() ? "" : ", ") + std::string(kStyles[i]); add(st); }
        return s;
    }
    void patternIcon(Graphics& g, float x, float cy) { SolidBrush b(skin().soft); const float h[4] = {8, 4, 6, 3}; for (int i = 0; i < 4; ++i) g.FillRectangle(&b, x + 3.5f * i, cy + 4 - h[i], 2.5f, h[i]); } // plays a pattern of its own: four steps
    static std::string traitLine(uint32_t traits, int most) { std::string s; int n = 0; for (int i = 0; i < kNumTraits && n < most; ++i) if (traits >> i & 1) { s += (s.empty() ? "" : " \xC2\xB7 ") + std::string(kTraits[i]); ++n; } return s; }
    void browserPage(Graphics& g) {
        // find
        static const wchar_t* heads[4] = {L"ROLE", L"SOUNDS LIKE", L"STYLE", L"CHARACTER"}; for (int i = 0; i < 4; ++i) text(g, heads[i], {kFindX, chipHead[i], 200, 15}, 11.5f, skin().soft, StringAlignmentNear, FontStyleBold);
        for (size_t k = 0; k < chips.size(); ++k) {
            const Chip& c = chips[k]; const Box& b = c.b; if (!inDamage(b)) continue; const bool on = chipOn(c), hot = hover == kChipHover + (int)k, none = !on && counts[c.list][c.i] == 0;
            SolidBrush f(on ? skin().accent : hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(on ? skin().accent : skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
            text(g, wideText((c.list == ByRole ? kCategories : c.list == ByStyle ? kStyles : c.list == ByLike ? kLikes : kTraits)[c.i]), b, 12.5f, on ? skin().onAccent : none ? skin().off : skin().text, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
        }
        button(g, BShowAll, L"Show all", false, bf.any() || coll != 0 || nearTo >= 0);
        // the list
        { wchar_t n[48]; std::swprintf(n, 48, L"%d", (int)found.size()); text(g, n, {428, 91, 38, 22}, found.size() > 999 ? 12 : 13, skin().soft, StringAlignmentFar, FontStyleBold); } /* room for 1,000 and more (1.11) */
        drop(g, BColl, wideText(coll == 0 ? "All collections" : colls[coll].c_str()));
        static const wchar_t* played[] = {L"Played and sequences", L"Played only", L"Sequences only"}; drop(g, BPlayed, played[bf.played]);
        button(g, BFavs, L"", bf.favourites); star(g, btn[BFavs].x + 15, btn[BFavs].y + 13.5f, 7.5f, true, bf.favourites ? skin().onAccent : skin().accent); button(g, BRecent, L"Recent", bf.recent);
        { SolidBrush w(skin().well); const Box l = listBox(); if (inDamage(l)) g.FillRectangle(&w, l.x, l.y, l.w, l.h); }
        for (int k = 0; k < kBrRows && top + k < (int)found.size(); ++k) {
            const Box b = rowBox(k); if (!inDamage(b)) continue; const Row& r = rows[found[top + k]]; const bool on = top + k == pick, hot = hover == kRowHover + k;
            if (on || hot) { SolidBrush f(skin().buttonHot); g.FillRectangle(&f, b.x, b.y, b.w, b.h); } if (on) { Pen o(skin().accent, 1.2f); g.DrawRectangle(&o, b.x, b.y, b.w, b.h - 1); }
            const bool fav = isFav(r); star(g, b.x + 12, b.y + b.h / 2 + .5f, 6.5f, fav, fav ? skin().accent : skin().off);
            text(g, wideText(r.name.c_str()), {b.x + 26, b.y, 160, b.h}, 13, skin().text, StringAlignmentNear);
            Tags kind = r.tags; kind.sequence = false; std::string what = kindLine(kind, false); if (r.coll >= 2) what += std::string(what.empty() ? "" : " \xC2\xB7 ") + colls[r.coll];
            text(g, wideText(what.c_str()), {b.x + 188, b.y, 128, b.h}, 11, skin().soft, StringAlignmentNear);
            if (r.tags.sequence) patternIcon(g, b.x + 318, b.y + b.h / 2);
            text(g, wideText(traitLine(r.tags.traits, 2).c_str()), {b.x + 334, b.y, b.w - 338, b.h}, 11, skin().accent, StringAlignmentFar);
        }
        if ((int)found.size() > kBrRows) { const Box l = listBox(); const float h = l.h * kBrRows / found.size(), y = l.y + (l.h - h) * top / std::max(1, (int)found.size() - kBrRows); SolidBrush s(skin().track); g.FillRectangle(&s, l.x + l.w - 6, l.y, 6.f, l.h); SolidBrush t(skin().soft); g.FillRectangle(&t, l.x + l.w - 6, y, 6.f, h); }
        if (found.empty()) text(g, L"Nothing matches. Click a lit chip to let more through, or Show all.", {352, kBrTop + 40, 428, 40}, 13, skin().soft);
        if (nearTo >= 0 && nearTo < (int)rows.size()) text(g, L"Closest to " + wideText(rows[nearTo].name.c_str()) + L" first", {352, kBrTop + kBrRow * kBrRows + 2, 428, 16}, 11, skin().soft, StringAlignmentNear);
        // the loaded sound
        { const int r = rowOf(); const Tags t = r >= 0 ? rows[r].tags : tagsNow; const Box nb{812, 114, 282, 24}; text(g, wideText(ins.name), nb, 17, skin().text, StringAlignmentNear, FontStyleBold);
          text(g, wideText(kindLine(t, true).c_str()), {812, 138, 282, 16}, 12, skin().soft, StringAlignmentNear);
          const std::string tl = traitLine(t.traits, kNumTraits); text(g, tl.empty() ? L"" : wideText(tl.c_str()), {812, 155, 282, 16}, 12, skin().accent, StringAlignmentNear, FontStyleBold); }
        text(g, L"INSTRUMENT", {930, 177, 90, 15}, 11.5f, skin().soft, StringAlignmentNear, FontStyleBold); text(g, slotName(), {1004, 177, 90, 15}, 11.5f, skin().text, StringAlignmentFar);
        button(g, BHear, L"", hearAll); { const Box& b = btn[BHear]; const Color c = hearAll ? skin().onAccent : skin().accent; SolidBrush p(c); PointF v[3] = {PointF(b.x + 16, b.y + 9), PointF(b.x + 16, b.y + 21), PointF(b.x + 26, b.y + 15)}; g.FillPolygon(&p, v, 3);
          text(g, L"Hear it", {b.x + 30, b.y, b.w - 36, b.h}, 14, hearAll ? skin().onAccent : skin().text, StringAlignmentCenter, hearAll ? FontStyleBold : FontStyleRegular); }
        button(g, BLikeThis, L"More like this", nearTo >= 0 && nearTo == rowOf());
        controls2(g);
    }
    int popup(const std::vector<MenuItem>& m, const Box& b) { return win->popup(m, px(b.x), px(b.y + b.h)); }
    void overlay(Graphics& g) { GraphicsPath p; plate(p, ed, 22); SolidBrush f(skin().overlay); g.FillPath(&f, &p); Pen o(skin().edge, 1.6f); g.DrawPath(&o, &p); if (!isTab(editing)) button(g, BClose, L"Done"); controls2(g); }
    void controls2(Graphics& g) { for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == editing) control(g, (int)i); }

    // ---------- Axechops (1.9): a phrase library on the Sequencer tab ----------
    ChopSettings cs; bool chopPage = false, chopFavOnly = false; std::vector<int> chopFound; std::vector<std::string> chopFavs; std::string chopQuery; float seenChopAt = -2; int seenDeck = -1;
    int previewNote = -1; uint32_t previewUntil = 0; ChopSettings drawnFor; std::vector<ChopNote> drawn; bool drawnOk = false;
    static constexpr int kChRows = 13; static constexpr float kChTop = 180, kChRow = 21;
    Box chopList() const { return {32, kChTop, 488, kChRow * kChRows}; }
    Box chopRow(int k) const { return {32, kChTop + kChRow * k, 480, kChRow}; }
    Box chopRoll() const { return {540, 188, 552, 98}; }
    Box chopSet(int i) const { return {540 + 79.f * i, 316, 75, 24}; }
    Box flairBox(int part, int f) const { return {642 + 112.f * f, 400 + 24.f * part, 106, 22}; }
    void chopLayout() {
        const float sy = ed.y + 14; const bool fl = host.insideFL(); // the row under the cards' middle
        for (int k = 0; k < 3; ++k) btn[BChopPlay + k] = {ed.x + 648 + 44.f * k, sy, 40, 32}; // Play, Pause and Stop (1.9.3)
        btn[BChopMidi] = {fl ? ed.x + 818.f : ed.x + 948.f, sy, 130, 32}; btn[BChopRoll] = {ed.x + 954, sy, 124, 32};
        btn[BChopGenre] = {32, 146, 104, 26}; btn[BChopSub] = {140, 146, 166, 26}; btn[BChopRole] = {310, 146, 96, 26}; btn[BChopFav] = {410, 146, 110, 26};
        btn[BChopUp] = {424, 460, 46, 26}; btn[BChopDown] = {474, 460, 46, 26}; btn[BChopPrev] = {1006, 144, 40, 26}; btn[BChopNext] = {1052, 144, 40, 26};
        btn[BFlairOn] = {600, 350, 70, 24}; btn[BFlairRoll] = {676, 350, 104, 24};
    }
    void chopSearch() { if (win) win->searchStart(wideText(chopQuery.c_str()), px(86), px(460), px(190), px(26)); }
    void pushChops() { ins.synth.setChops(cs); host.stateChanged(); dirty(); }
    int chopRootPc() const { return cs.key >= 0 ? cs.key : 9; } // what a file or the piano roll gets while the keys choose: A
    static std::string chopFavFile() { return (fs::u8path(presetFolder()).parent_path() / "Axechops favourites.txt").u8string(); }
    void loadChopFavs() { chopFavs.clear(); std::ifstream f(fs::u8path(chopFavFile())); std::string l; while (std::getline(f, l) && chopFavs.size() < 2000) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty()) chopFavs.push_back(l); } }
    bool chopFav(int i) const { return std::find(chopFavs.begin(), chopFavs.end(), kChops[i].name) != chopFavs.end(); }
    void toggleChopFav(int i) { auto at = std::find(chopFavs.begin(), chopFavs.end(), kChops[i].name); if (at == chopFavs.end()) chopFavs.push_back(kChops[i].name); else chopFavs.erase(at); std::ofstream f(fs::u8path(chopFavFile()), std::ios::binary); for (const auto& n : chopFavs) f << n << "\n"; chopRefilter(); dirty(); }
    void chopRefilter() {
        chopFound.clear(); const std::string q = browse::lower(chopQuery);
        for (int i = 0; i < kNumChops; ++i) {
            const ChopInfo& c = kChops[i]; if ((cs.genre >= 0 && c.genre != cs.genre) || (cs.sub >= 0 && c.sub != cs.sub) || (cs.role >= 0 && c.role != cs.role) || (chopFavOnly && !chopFav(i))) continue;
            if (!q.empty()) { const std::string all = browse::lower(std::string(c.name) + " " + kChopSubNames[c.genre][c.sub] + " " + kChopGenreNames[c.genre]); if (all.find(q) == std::string::npos) continue; }
            chopFound.push_back(i);
        }
        cs.page = std::clamp((int)cs.page, 0, std::max(0, (int)chopFound.size() - kChRows));
    }
    int chopListed() const { for (int k = 0; k < (int)chopFound.size(); ++k) if (chopFound[k] == cs.chop) return k; return -1; }
    void chopShow(int k) { if (k < cs.page) cs.page = k; if (k >= cs.page + kChRows) cs.page = k - kChRows + 1; }
    void chopTry(int i) { cs.chop = i; cs.on = 1; ins.synth.restartChops(); pushChops(); if (ins.synth.chopDeckState() != Synth::kDeckPlay) previewStart(); }
    void deck(int d) { if (d == Synth::kDeckPlay && !cs.on) { cs.on = 1; pushChops(); } ins.synth.chopDeck(d); previewStop(); hurt(btn[BChopPlay]); hurt(btn[BChopPause]); show(); } // Play, Pause and Stop: Play switches Axechops on
    void chopStep(int d) { if (chopFound.empty()) return; const int k = chopListed(), n = (int)chopFound.size(), to = k < 0 ? (d > 0 ? 0 : n - 1) : ((k + d) % n + n) % n; chopShow(to); chopTry(chopFound[to]); }
    void chopKey(int k) {
        if (k == PanelEvents::Up || k == PanelEvents::Down) chopStep(k == PanelEvents::Up ? -1 : 1);
        else if (k == PanelEvents::PageUp || k == PanelEvents::PageDown) { cs.page = std::clamp(cs.page + (k == PanelEvents::PageUp ? -kChRows : kChRows), 0, std::max(0, (int)chopFound.size() - kChRows)); dirty(); }
        else if (k == PanelEvents::Enter) { ins.synth.restartChops(); previewStart(); } else if (k == PanelEvents::Escape) { previewStop(); ins.synth.chopDeck(Synth::kDeckStop); }
    }
    // A click on a phrase plays it once from A (or the chosen key) when no key is held: the keyboard's own note, let go after one pass.
    void previewStop() { if (previewNote >= 0) { host.playNote(previewNote, 0); previewNote = -1; } }
    void previewStart() {
        previewStop(); for (auto& l : ins.lit) if (l.load()) return; // keys are held: they play it already
        previewNote = 48 + chopRootPc(); host.playNote(previewNote, .8f);
        previewUntil = platform::ticks() + (uint32_t)std::min(30000.0, chopPassBeats(cs) * 60000 / std::max(20.0, ins.synth.tempo()));
    }
    void chopFilterMenu(int b) {
        std::vector<MenuItem> m;
        if (b == BChopGenre) { m.push_back({1, L"All genres", cs.genre < 0}); for (int g = 0; g < kChopGenres; ++g) m.push_back({2 + g, wideText(kChopGenreNames[g]), cs.genre == g}); }
        else if (b == BChopSub) { m.push_back({1, L"All styles", cs.sub < 0}); for (int g = 0; g < kChopGenres; ++g) { if (cs.genre >= 0 && g != cs.genre) continue; MenuItem it{0, wideText(kChopGenreNames[g])}; for (int k = 0; k < kChopSubCount[g]; ++k) it.sub.push_back({100 + g * 20 + k, wideText(kChopSubNames[g][k]), cs.genre == g && cs.sub == k}); if (cs.genre >= 0) for (auto& x : it.sub) m.push_back(x); else m.push_back(it); } }
        else { m.push_back({1, L"All roles", cs.role < 0}); for (int r = 0; r < kChopRoles; ++r) m.push_back({2 + r, wideText(kChopRoleNames[r]), cs.role == r}); }
        const int r = popup(m, btn[b]); if (r <= 0) return;
        if (b == BChopGenre) { cs.genre = r - 2; if (r == 1) cs.genre = -1; cs.sub = -1; } else if (b == BChopSub) { if (r == 1) cs.sub = -1; else { cs.genre = (r - 100) / 20; cs.sub = (r - 100) % 20; } } else cs.role = r == 1 ? -1 : r - 2;
        cs.page = 0; chopRefilter(); const int k = chopListed(); if (k >= 0) chopShow(k); pushChops();
    }
    // the boxes: 0..6 the play settings, 10 + part * 4 + field Flair, 100 + k a phrase in the list (200 + k: its star)
    int chopAt(float x, float y) const {
        for (int i = 0; i < 7; ++i) if (chopSet(i).has(x, y)) return i;
        for (int p = 0; p < 4; ++p) for (int f = 0; f < 4; ++f) if (flairBox(p, f).has(x, y)) return 10 + p * 4 + f;
        for (int k = 0; k < kChRows && cs.page + k < (int)chopFound.size(); ++k) if (chopRow(k).has(x, y)) return (x < chopRow(k).x + 24 ? 200 : 100) + k;
        return -1;
    }
    static constexpr int kSwings[7] = {-1, 0, 20, 40, 60, 80, 100}, kEvery[5] = {0, 1, 2, 4, 8}, kLens[4] = {2, 4, 8, 16}, kAmounts[6] = {0, 10, 25, 50, 75, 100};
    std::wstring chopValue(int i) const {
        static const wchar_t* keys[12] = {L"C", L"C#", L"D", L"D#", L"E", L"F", L"F#", L"G", L"G#", L"A", L"A#", L"B"}; wchar_t t[32];
        switch (i) {
            case 0: return cs.key < 0 ? L"Your keys" : keys[cs.key];
            case 1: return cs.scale == 0 ? L"As written" : wideText(kChopScaleNames[cs.scale - 1]);
            case 2: std::swprintf(t, 32, cs.octave ? L"%+d" : L"0", (int)cs.octave); return t;
            case 3: return cs.speed == 0 ? L"Half" : cs.speed == 2 ? L"Double" : L"As written";
            case 4: if (cs.swing < 0) return L"As written"; std::swprintf(t, 32, L"%d %%", (int)cs.swing); return t;
            case 5: return cs.loose ? L"Loose" : L"Tight";
            case 6: return cs.hold ? L"On" : L"Off";
        }
        const ChopSettings::Part& q = cs.part[(i - 10) / 4];
        switch ((i - 10) % 4) {
            case 0: if (q.every == 0) return L"Never"; if (q.every == 1) return L"Every bar"; std::swprintf(t, 32, L"Every %d bars", (int)q.every); return t;
            case 1: return q.len <= 2 ? L"1/8 bar" : q.len <= 4 ? L"1/4 bar" : q.len <= 8 ? L"Half bar" : L"Whole bar";
            case 2: return q.pos == 0 ? L"Start" : q.pos == 1 ? L"Middle" : L"End";
            default: std::swprintf(t, 32, L"%d %%", (int)q.amount); return t;
        }
    }
    void chopChoose(int i) {
        std::vector<MenuItem> m; static const wchar_t* keys[12] = {L"C", L"C#", L"D", L"D#", L"E", L"F", L"F#", L"G", L"G#", L"A", L"A#", L"B"};
        const Box b = i < 10 ? chopSet(i) : flairBox((i - 10) / 4, (i - 10) % 4); ChopSettings::Part* q = i >= 10 ? &cs.part[(i - 10) / 4] : nullptr; const int f = (i - 10) % 4;
        switch (i) {
            case 0: m.push_back({1, L"The keys you hold", cs.key < 0}); m.push_back(MenuItem::line()); for (int k = 0; k < 12; ++k) m.push_back({2 + k, keys[k], cs.key == k}); break;
            case 1: m.push_back({1, L"As written (a held chord picks major or minor)", cs.scale == 0}); m.push_back(MenuItem::line()); for (int k = 0; k < kChopScales; ++k) m.push_back({2 + k, wideText(kChopScaleNames[k]), cs.scale == k + 1}); break;
            case 2: for (int k = -2; k <= 2; ++k) { wchar_t t[8]; std::swprintf(t, 8, k ? L"%+d" : L"0", k); m.push_back({k + 3, t, cs.octave == k}); } break;
            case 3: m.push_back({1, L"Half speed", cs.speed == 0}); m.push_back({2, L"As written", cs.speed == 1}); m.push_back({3, L"Double speed", cs.speed == 2}); break;
            case 4: for (int k = 0; k < 7; ++k) { wchar_t t[24]; if (kSwings[k] < 0) std::swprintf(t, 24, L"As written"); else std::swprintf(t, 24, kSwings[k] ? L"%d %%" : L"Straight", kSwings[k]); m.push_back({k + 1, t, cs.swing == kSwings[k]}); } break;
            case 5: m.push_back({1, L"Tight: exactly as written", !cs.loose}); m.push_back({2, L"Loose: a little human timing and loudness", cs.loose != 0}); break;
            case 6: m.push_back({1, L"Off: letting go stops it", !cs.hold}); m.push_back({2, L"On: it plays on until the next key", cs.hold != 0}); break;
            default:
                if (f == 0) for (int k = 0; k < 5; ++k) { wchar_t t[24]; if (!kEvery[k]) std::swprintf(t, 24, L"Never"); else std::swprintf(t, 24, kEvery[k] == 1 ? L"Every bar" : L"Every %d bars", kEvery[k]); m.push_back({k + 1, t, q->every == kEvery[k]}); }
                if (f == 1) { static const wchar_t* n[4] = {L"An eighth of a bar", L"A quarter of a bar", L"Half a bar", L"A whole bar"}; for (int k = 0; k < 4; ++k) m.push_back({k + 1, n[k], q->len == kLens[k]}); }
                if (f == 2) { static const wchar_t* n[3] = {L"At the start of the bar", L"In the middle", L"At the end of the bar"}; for (int k = 0; k < 3; ++k) m.push_back({k + 1, n[k], q->pos == k}); }
                if (f == 3) for (int k = 0; k < 6; ++k) { wchar_t t[16]; std::swprintf(t, 16, L"%d %%", kAmounts[k]); m.push_back({k + 1, t, q->amount == kAmounts[k]}); }
        }
        const int r = popup(m, b); if (r <= 0) return;
        switch (i) { case 0: cs.key = r - 2; break; case 1: cs.scale = r - 1; break; case 2: cs.octave = r - 3; break; case 3: cs.speed = r - 1; break; case 4: cs.swing = kSwings[r - 1]; break; case 5: cs.loose = r - 1; break; case 6: cs.hold = r - 1; break;
            default: if (f == 0) q->every = kEvery[r - 1]; else if (f == 1) q->len = kLens[r - 1]; else if (f == 2) q->pos = r - 1; else q->amount = kAmounts[r - 1]; if (!cs.flair && q->every && q->amount) cs.flair = 1; }
        pushChops();
    }
    bool chopDown(float x, float y) {
        const int a = chopAt(x, y); if (a < 0) return ed.has(x, y);
        if (a >= 200) { toggleChopFav(chopFound[cs.page + a - 200]); return true; }
        if (a >= 100) { const int i = chopFound[cs.page + a - 100]; if (i == cs.chop && previewNote >= 0 && !twiceNow) { previewStop(); dirty(); } else chopTry(i); return true; }
        chopChoose(a); return true;
    }
    std::wstring chopHint(int a) const {
        static const wchar_t* set[7] = {L"Key: the lowest key you hold sets it, and a held chord picks major or minor. Or choose one key and play it from any key", L"Scale: as the phrase was written, or any of eight scales. The notes keep their places in the scale", L"Octave: moves the whole phrase up or down", L"Speed: half, as written or double, against the song's tempo", L"Swing: as written, or late off-beats from straight to a full triplet feel", L"Feel: tight plays exactly as written, loose adds a little human timing and loudness", L"Hold: keeps the phrase playing after you let go, until the next key"};
        static const wchar_t* part[4] = {L"Fills: a run into the next note, or the chord struck again", L"Variations: the same idea said another way: neighbour notes, octaves, inversions, added sevenths", L"Hits: accents and quick repeats", L"Pauses: some notes rest, or the note before holds on"};
        static const wchar_t* field[4] = {L"how often, in bars", L"how long, in part of a bar", L"where in the bar", L"how far it goes from the phrase"};
        if (a < 7) return set[a];
        if (a >= 10 && a < 26) return std::wstring(part[(a - 10) / 4]) + L". This box sets " + field[(a - 10) % 4];
        if (a >= 200) return L"Click the star to make this phrase a favourite, or to take it away";
        if (a >= 100) { const ChopInfo& c = kChops[chopFound[cs.page + a - 100]]; wchar_t t[160]; std::swprintf(t, 160, L"Click to choose it and hear one pass. %d bars, written at %d BPM. Up and Down in the search box step through the list", (int)c.bars, (int)c.bpm); return t; }
        return L"";
    }
    void saveChopMidi() {
        const ChopInfo& c = kChops[cs.chop]; static const char* keys[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const int sc = cs.scale > 0 ? cs.scale - 1 : c.scale; const std::string name = std::string(c.name) + " (" + keys[chopRootPc()] + " " + browse::lower(kChopScaleNames[sc]) + ")";
        const std::string f = win->askSave(platform::desktop(), name, "mid"); if (f.empty()) return;
        if (!writeFile(f, chopMidiFile(chopNotes(cs, chopRootPc(), -1, cs.flair ? 4 : 1), ins.synth.tempo(), c.name))) { win->message(L"The MIDI file could not be saved there. Try another folder."); return; }
        say(L"Saved as a MIDI file. Drag it into a piano roll. On this channel, switch Axechops off so the notes play as written");
    }
    // The three modes of the Sequencer tab as big cards, each with a small picture of what it does (1.9.3)
    static constexpr int kModes[3] = {BModeSeq, BModeArp, BModeChop};
    void modeCards(Graphics& g, int lit) {
        static const wchar_t* const name[3] = {L"Sequence", L"Arpeggiator", L"Axechops"}, * const what[3] = {L"A pattern from your key", L"Held keys take turns", L"900 written phrases"};
        for (int k = 0; k < 3; ++k) {
            const Box& b = btn[kModes[k]]; if (!inDamage(b)) continue; const bool on = k == lit, hot = hover == 1000 + kModes[k];
            SolidBrush f(on ? skin().accent : hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(on ? skin().accent : skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
            const Color ink = on ? skin().onAccent : skin().text; SolidBrush d(ink); const float x = b.x + 11, y = b.y + 10;
            if (k == 0) { const float h[4] = {9, 17, 6, 13}; for (int i = 0; i < 4; ++i) g.FillRectangle(&d, x + 5.5f * i, y + 20 - h[i], 3.5f, h[i]); } // steps
            else if (k == 1) { Pen l(ink, 1.4f); g.DrawLine(&l, x + 3, y + 17, x + 17, y + 3); for (int i = 0; i < 3; ++i) g.FillEllipse(&d, x + 7.f * i, y + 14 - 7.f * i, 6.f, 6.f); } // notes climbing in turn
            else { const float n[4][3] = {{0, 16, 8}, {10, 9, 5}, {3, 2, 7}, {12, 16, 8}}; for (const auto& q : n) g.FillRectangle(&d, x + q[0], y + q[1], q[2], 3.5f); } // a phrase on a piano roll
            text(g, name[k], {b.x + 40, b.y + 3, b.w - 44, 20}, 15, ink, StringAlignmentNear, FontStyleBold);
            text(g, what[k], {b.x + 40, b.y + 21, b.w - 44, 16}, 11, on ? ink : skin().soft, StringAlignmentNear);
        }
    }
    void deckIcon(Graphics& g, int k, const Box& b, bool on) { // a triangle, two bars, a square
        if (!inDamage(b)) return; SolidBrush d(on ? skin().onAccent : skin().text); const float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
        if (k == 0) { PointF v[3] = {PointF(cx - 5, cy - 7), PointF(cx + 7, cy), PointF(cx - 5, cy + 7)}; g.FillPolygon(&d, v, 3); }
        else if (k == 1) { g.FillRectangle(&d, cx - 6, cy - 7, 4.f, 14.f); g.FillRectangle(&d, cx + 2, cy - 7, 4.f, 14.f); }
        else g.FillRectangle(&d, cx - 6, cy - 6, 12.f, 12.f);
    }
    void chopDraw(Graphics& g) {
        overlay(g); button(g, BRun, cs.on ? L"On" : L"Off", cs.on != 0); modeCards(g, 2);
        const int dk = ins.synth.chopDeckState(); for (int k = 0; k < 3; ++k) { button(g, BChopPlay + k, L"", (k == 0 && dk == Synth::kDeckPlay) || (k == 1 && dk == Synth::kDeckPause)); deckIcon(g, k, btn[BChopPlay + k], (k == 0 && dk == Synth::kDeckPlay) || (k == 1 && dk == Synth::kDeckPause)); }
        button(g, BChopMidi, L"Save as MIDI..."); if (host.insideFL()) button(g, BChopRoll, L"To piano roll");
        drop(g, BChopGenre, cs.genre < 0 ? L"All genres" : wideText(kChopGenreNames[cs.genre])); drop(g, BChopSub, cs.sub < 0 || cs.genre < 0 ? L"All styles" : wideText(kChopSubNames[cs.genre][cs.sub])); drop(g, BChopRole, cs.role < 0 ? L"All roles" : wideText(kChopRoleNames[cs.role]));
        button(g, BChopFav, L"    Favourites", chopFavOnly); star(g, btn[BChopFav].x + 18, btn[BChopFav].y + 13.5f, 6.5f, true, chopFavOnly ? skin().onAccent : skin().accent);
        { SolidBrush w(skin().well); const Box l = chopList(); g.FillRectangle(&w, l.x, l.y, l.w, l.h); }
        for (int k = 0; k < kChRows && cs.page + k < (int)chopFound.size(); ++k) {
            const Box b = chopRow(k); const int i = chopFound[cs.page + k]; const ChopInfo& c = kChops[i]; const bool on = i == cs.chop;
            if (on) { SolidBrush f(skin().buttonHot); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(skin().accent, 1.2f); g.DrawRectangle(&o, b.x, b.y, b.w, b.h - 1); }
            const bool fav = chopFav(i); star(g, b.x + 12, b.y + b.h / 2 + .5f, 6.5f, fav, fav ? skin().accent : skin().off);
            text(g, wideText(c.name), {b.x + 26, b.y, 186, b.h}, 13, skin().text, StringAlignmentNear, on ? FontStyleBold : FontStyleRegular);
            text(g, wideText(kChopSubNames[c.genre][c.sub]), {b.x + 212, b.y, 170, b.h}, 11, skin().soft, StringAlignmentNear);
            wchar_t t[24]; std::swprintf(t, 24, c.bars == 1 ? L"1 bar" : L"%d bars", (int)c.bars); text(g, t, {b.x + 382, b.y, 52, b.h}, 11, skin().soft, StringAlignmentNear);
            std::swprintf(t, 24, L"%d", (int)c.bpm); text(g, t, {b.x + 432, b.y, 44, b.h}, 11, skin().soft, StringAlignmentFar);
        }
        if ((int)chopFound.size() > kChRows) { const Box l = chopList(); const float h = l.h * kChRows / chopFound.size(), y = l.y + (l.h - h) * cs.page / std::max(1, (int)chopFound.size() - kChRows); SolidBrush sb(skin().track); g.FillRectangle(&sb, l.x + l.w - 6, l.y, 6.f, l.h); SolidBrush t2(skin().soft); g.FillRectangle(&t2, l.x + l.w - 6, y, 6.f, h); }
        if (chopFound.empty()) text(g, L"Nothing matches. Choose All in a filter, or clear the search.", {32, kChTop + 40, 488, 40}, 13, skin().soft);
        text(g, L"Search", {32, 460, 52, 26}, 13, skin().soft, StringAlignmentNear); text(g, std::to_wstring(chopFound.size()) + (chopFound.size() == 1 ? L" phrase" : L" phrases"), {282, 460, 138, 26}, 12, skin().soft, StringAlignmentNear);
        button(g, BChopUp, L"\u25B2"); button(g, BChopDown, L"\u25BC"); button(g, BChopPrev, L"\u2039"); button(g, BChopNext, L"\u203A");
        // the chosen phrase
        const ChopInfo& c = kChops[cs.chop]; const int sc = cs.scale > 0 ? cs.scale - 1 : c.scale;
        text(g, wideText(c.name), {540, 142, 456, 24}, 17, skin().text, StringAlignmentNear, FontStyleBold);
        { std::string d = std::string(kChopGenreNames[c.genre]) + " \xC2\xB7 " + kChopSubNames[c.genre][c.sub] + " \xC2\xB7 " + kChopRoleNames[c.role] + " \xC2\xB7 " + std::to_string(c.bars) + (c.bars == 1 ? " bar" : " bars") + " \xC2\xB7 written at " + std::to_string(c.bpm) + " BPM \xC2\xB7 " + kChopScaleNames[sc]; text(g, wideText(d.c_str()), {540, 166, 552, 18}, 12, skin().soft, StringAlignmentNear); }
        chopPicture(g);
        static const wchar_t* heads[7] = {L"KEY", L"SCALE", L"OCTAVE", L"SPEED", L"SWING", L"FEEL", L"HOLD"};
        for (int i = 0; i < 7; ++i) { const Box b = chopSet(i); text(g, heads[i], {b.x, b.y - 18, b.w, 16}, 11, skin().soft, StringAlignmentNear, FontStyleBold); chopBox(g, b, chopValue(i), hover == 4000 + i); }
        text(g, L"FLAIR", {540, 350, 60, 24}, 13, skin().text, StringAlignmentNear, FontStyleBold); button(g, BFlairOn, cs.flair ? L"On" : L"Off", cs.flair != 0); button(g, BFlairRoll, L"Roll again");
        text(g, L"Each pass changes a little, the same way every time", {788, 350, 304, 24}, 11, skin().soft, StringAlignmentNear);
        static const wchar_t* cols[4] = {L"HOW OFTEN", L"HOW LONG", L"WHERE", L"AMOUNT"};
        for (int f = 0; f < 4; ++f) { const Box b = flairBox(0, f); text(g, cols[f], {b.x, b.y - 20, b.w, 16}, 11, skin().soft, StringAlignmentNear, FontStyleBold); }
        for (int p = 0; p < 4; ++p) { const Box b0 = flairBox(p, 0); text(g, wideText(kFlairParts[p]), {540, b0.y, 98, b0.h}, 13, cs.flair ? skin().text : skin().soft, StringAlignmentNear); for (int f = 0; f < 4; ++f) chopBox(g, flairBox(p, f), chopValue(10 + p * 4 + f), hover == 4010 + p * 4 + f, cs.flair != 0); }
    }
    void chopBox(Graphics& g, const Box& b, const std::wstring& t, bool hot, bool lit = true) {
        SolidBrush f(hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, t, {b.x + 4, b.y, b.w - 8, b.h}, std::clamp((b.w - 10) / (.52f * t.size()), 9.f, 13.f), lit ? skin().text : skin().off);
    }
    // the phrase as a small piano roll: one pass as it plays (Flair's first pass included), with the place it plays now
    void chopPicture(Graphics& g) {
        const Box r = chopRoll(); SolidBrush w(skin().well); g.FillRectangle(&w, r.x, r.y, r.w, r.h);
        if (!drawnOk || drawnFor != cs) { drawn.resize(kChopMost); drawn.resize((size_t)buildChopPass(cs, 0, drawn.data(), kChopMost)); drawnFor = cs; drawnOk = true; }
        const ChopInfo& c = kChops[cs.chop]; const double len = chopPassBeats(cs); const int sc = cs.scale > 0 ? cs.scale - 1 : c.scale;
        int lo = 999, hi = -999; for (const auto& n : drawn) { const int p = chopSemis(n.deg, sc, n.alt); lo = std::min(lo, p); hi = std::max(hi, p); } if (drawn.empty()) return;
        lo -= 1; hi += 1; const float rowH = std::min(10.f, (r.h - 8) / (hi - lo + 1)), top = r.y + (r.h - rowH * (hi - lo + 1)) / 2;
        Pen beat(skin().grid, 1), bar(skin().line, 1); for (int b = 1; b < (int)std::lround(len); ++b) { const float x = r.x + r.w * (float)(b / len); g.DrawLine(b % 4 ? &beat : &bar, x, r.y, x, r.y + r.h); }
        for (const auto& n : drawn) { const int p = chopSemis(n.deg, sc, n.alt); const float x = r.x + r.w * (float)(n.at / len), wd = std::max(2.f, r.w * (float)(n.len / len) - 1), y = top + rowH * (hi - p);
            SolidBrush nb(Color((BYTE)(90 + 165 * n.vel), skin().accent.GetR(), skin().accent.GetG(), skin().accent.GetB())); g.FillRectangle(&nb, x, y, wd, std::max(2.f, rowH - 1)); }
        const float at = ins.synth.chopPosition(); if (at >= 0 && cs.on) { const float x = r.x + r.w * std::clamp(at / (float)len, 0.f, 1.f); Pen ph(skin().text, 1.5f); g.DrawLine(&ph, x, r.y, x, r.y + r.h); }
    }

    // ---------- history and own presets ----------
    // Every change starts with a snapshot of the whole sound, so one Undo covers knobs, presets, waves, steps and Morph.
    void snapshot() { if (!trying) browsed = false; if (noUndo) return; past.push_back(ins.save()); if (past.size() > 100) past.erase(past.begin()); future.clear(); lastOnce = -1; }
    void travel(std::vector<std::vector<uint8_t>>& from, std::vector<std::vector<uint8_t>>& to) {
        if (from.empty()) return;
        to.push_back(ins.save()); const auto d = from.back(); from.pop_back(); apply(d); lastOnce = -1;
    }
    bool apply(const std::vector<uint8_t>& d, bool sound = false) { // sound: a preset, which leaves the mod wheel doing what it does
        float was[NumParams]; for (int i = 0; i < NumParams; ++i) was[i] = ins.synth.get(i);
        if (!ins.load(d.data(), d.size())) return false;
        if (sound) ins.synth.set(ModWheel, was[ModWheel]);
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != was[i]) bare(i, v); } // tell the host
        reorder(); host.stateChanged(); dirty(); return true;
    }
    // ---------- own presets: Documents/TapparSAW/Presets, a folder for each category, files at the top are My presets ----------
    static constexpr const char* kMine = "My presets";
    struct Shelf { std::string category; std::vector<std::string> files; };
    static std::string presetFolder() { std::error_code e; const fs::path d = fs::u8path(platform::documents()) / "TapparSAW" / "Presets"; fs::create_directories(d, e); return d.u8string(); }
    static int builtIn(const std::string& c) { for (int i = 0; i < kNumCategories; ++i) { const char* k = kCategories[i]; if (c.size() == std::strlen(k) && std::equal(c.begin(), c.end(), k, [](char a, char b) { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); })) return i; } return -1; }
    static fs::path folderOf(const std::string& category) { return category == kMine ? fs::u8path(presetFolder()) : fs::u8path(presetFolder()) / fs::u8path(category); }
    static std::vector<Shelf> library() { // My presets first, then every category folder
        std::vector<Shelf> v{{kMine, filesIn(presetFolder(), ".tapparsaw")}}; std::vector<std::string> cats; std::error_code e;
        for (fs::directory_iterator i(fs::u8path(presetFolder()), e), end; !e && i != end && cats.size() < 200; i.increment(e)) { std::error_code f; if (i->is_directory(f)) cats.push_back(i->path().filename().u8string()); }
        std::sort(cats.begin(), cats.end(), [](const std::string& a, const std::string& b) { return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); }); });
        for (const auto& c : cats) if (c != kMine) v.push_back({c, filesIn(folderOf(c).u8string(), ".tapparsaw")});
        return v;
    }
    static std::vector<std::string> filesIn(const std::string& folder, const char* extension) {
        std::vector<std::string> v; std::error_code e;
        for (fs::directory_iterator i(fs::u8path(folder), e), end; !e && i != end && v.size() < 1000; i.increment(e)) { std::string x = i->path().extension().u8string(); for (char& ch : x) ch = (char)std::tolower((unsigned char)ch); if (x == extension) v.push_back(i->path().u8string()); }
        std::sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) { return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); }); }); return v;
    }
    static std::string stem(const std::string& path, size_t max) { // file name without extension, cut between characters
        std::string n = fs::u8path(path).stem().u8string(); if (n.size() < max) return n;
        size_t k = max - 1; while (k && ((unsigned char)n[k] & 0xC0) == 0x80) --k;
        return n.substr(0, k);
    }
    static bool readFile(const std::string& path, std::vector<uint8_t>& d, size_t most) {
        std::ifstream f(fs::u8path(path), std::ios::binary); if (!f) return false;
        f.seekg(0, std::ios::end); const auto size = f.tellg(); if (size < 0) return false;
        f.seekg(0); d.resize((size_t)std::min<long long>((long long)size, (long long)most)); f.read((char*)d.data(), (std::streamsize)d.size()); d.resize((size_t)f.gcount()); return true;
    }
    static bool writeFile(const std::string& path, const std::vector<uint8_t>& d) { std::ofstream f(fs::u8path(path), std::ios::binary); f.write((const char*)d.data(), (std::streamsize)d.size()); f.close(); return (bool)f; }
    // The category the sound on screen belongs to: the folder of your own file, or the built-in preset's.
    std::string categoryNow() const {
        if (!ownFile.empty()) { const fs::path dir = fs::u8path(ownFile).parent_path(); if (dir == fs::u8path(presetFolder())) return kMine; if (dir.parent_path() == fs::u8path(presetFolder())) return dir.filename().u8string(); }
        const int n = presetIndex(); return n ? kCategories[kPresets[n].category] : kMine;
    }

    // Save: pick a category, or make one, then type the name over the preset name.
    enum Naming { NotNaming, NameSound, NameCategory, NameTempo }; // NameTempo: the standalone app's tempo, typed over Settings
    void savePreset() {
        const auto shelves = library(); std::vector<std::string> cats{kMine}; for (int c = 0; c < kNumCategories; ++c) cats.push_back(kCategories[c]); for (const auto& s : shelves) if (s.category != kMine && builtIn(s.category) < 0) cats.push_back(s.category);
        const std::string here = categoryNow(); std::vector<MenuItem> m;
        for (size_t k = 0; k < cats.size(); ++k) { m.push_back({100 + (int)k, wideText(cats[k].c_str()), cats[k] == here}); if (k == 0 || k == (size_t)kNumCategories) m.push_back(MenuItem::line()); }
        if (m.back().separator) m.pop_back(); m.push_back(MenuItem::line()); m.push_back({1, L"New category..."}); m.push_back({2, L"Save as a file somewhere else..."});
        const int r = popup(m, btn[BSave]);
        if (r >= 100 && (size_t)(r - 100) < cats.size()) askName(NameSound, cats[r - 100]);
        else if (r == 1) askName(NameCategory, "");
        else if (r == 2) { std::string f = win->askSave(presetFolder(), cleanName(ins.name, 31), "tapparsaw"); if (!f.empty()) writePreset(f, categoryNow()); }
    }
    void askName(int what, const std::string& category) {
        endTyping(false); naming = what; saveTo = category; isTyping = true; const Box& b = btn[BName];
        win->typeStart(what == NameCategory ? L"New category" : wideText(ins.name), px(b.x + 4), px(b.y + 2), px(b.w - 8), px(b.h - 4)); dirty();
    }
    void askTempo() { askTempo(btn[BSettings]); }
    void askTempo(const Box& b) {
        endTyping(false); naming = NameTempo; isTyping = true; wchar_t t[16]; std::swprintf(t, 16, L"%g", std::round(host.tempo() * 10) / 10);
        win->typeStart(t, px(b.x + 4), px(b.y + 2), px(b.w - 8), px(b.h - 4)); dirty();
    }
    void named(const std::wstring& typed) {
        if (naming == NameTempo) { naming = NotNaming; const double t = std::wcstod(typed.c_str(), nullptr); if (t >= 20 && t <= 300) host.setTempo(t); else platform::beep(); return; }
        const int what = naming; naming = NotNaming; const std::string n = cleanName(utf8(typed), what == NameCategory ? 40 : 31);
        if (n.empty()) { platform::beep(); return; }
        if (what == NameCategory) { const int b = builtIn(n); askName(NameSound, b >= 0 ? std::string(kCategories[b]) : n); return; }
        std::error_code e; const fs::path dir = folderOf(saveTo); fs::create_directories(dir, e); writePreset((dir / fs::u8path(n + ".tapparsaw")).u8string(), saveTo);
        if (!ownFile.empty()) say(L"Saved in " + wideText(saveTo.c_str()) + L". Find it on the Presets page and in the preset menu");
    }
    void writePreset(const std::string& file, const std::string& category) {
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str());
        if (!writeFile(file, presetFile(ins.save(), {category, "", "", tagsText(tagsFor(category))}))) { win->message(L"The preset could not be saved there. Try another folder."); return; }
        ownFile = file; host.stateChanged(); if (editing == VBrowse) { buildRows(); refilter(); showPick(); } dirty();
    }
    void openPreset(const std::string& file) {
        std::vector<uint8_t> d; readFile(file, d, kMostFile); PresetMeta m; const size_t n = splitPreset(d.data(), d.size(), m); d.resize(n); snapshot();
        if (!apply(d, true)) { past.pop_back(); win->message(L"That file is not a TapparSAW preset."); return; }
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str()); ownFile = file; tagsNow = parseTags(m.tags); remember(fileKey(file)); follow(); dirty();
    }

    // ---------- sharing ----------
    void sharePreset() {
        const std::string n = cleanName(ins.name, 31); const std::string f = win->askSave(platform::desktop(), n.empty() ? "Preset" : n, "tapparsaw"); if (f.empty()) return;
        if (!writeFile(f, presetFile(ins.save(), {categoryNow(), "", "", tagsText(tagsFor(categoryNow()))}))) { win->message(L"The preset could not be saved there. Try another folder."); return; }
        platform::revealFile(f); say(L"Send that file to anyone with TapparSAW: they drop it on the window and it is in their presets");
    }
    void shareCategory(const Shelf& s) {
        const std::string f = win->askSave(platform::desktop(), cleanName(s.category), "tapparsaw"); if (f.empty()) return;
        std::vector<PackEntry> sounds; for (const auto& file : s.files) { std::vector<uint8_t> d; PresetMeta m; if (!readFile(file, d, kMostFile)) continue; d.resize(splitPreset(d.data(), d.size(), m)); sounds.push_back({presetFile(d, {s.category, m.author, m.note, m.tags})}); }
        if (!writeFile(f, packFile(sounds, {s.category, "", ""}))) { win->message(L"The category could not be saved there. Try another folder."); return; }
        platform::revealFile(f); say(wideText(std::to_string(sounds.size()).c_str()) + L" presets in one file: whoever drops it on TapparSAW gets the whole category");
    }
    // A dropped or opened file: its sounds go into your presets, under their category, and the first one plays.
    void addFrom(const std::string& file) {
        std::vector<uint8_t> d; if (!readFile(file, d, kMostFile)) { win->message(L"That file could not be read."); return; }
        if (isPack(d.data(), d.size())) {
            std::vector<PackEntry> sounds; PresetMeta m; if (!readPack(d.data(), d.size(), sounds, m) || sounds.empty()) { win->message(L"That file is not a TapparSAW preset."); return; }
            const std::string cat = shelfName(m.category); std::string first; int added = 0;
            for (const auto& s : sounds) { const std::string at = install(s.file, cat, ""); if (!at.empty()) { ++added; if (first.empty()) first = at; } }
            if (!first.empty()) openPreset(first);
            say(wideText(std::to_string(added).c_str()) + L" presets added to " + wideText(cat.c_str()) + L". They are in the preset menu"); return;
        }
        PresetMeta m; const size_t n = splitPreset(d.data(), d.size(), m); auto probe = std::make_unique<Instrument>();
        if (!probe->load(d.data(), n)) { win->message(L"That file is not a TapparSAW preset."); return; }
        const fs::path where = fs::u8path(file).parent_path(), lib = fs::u8path(presetFolder()); std::error_code e;
        if (fs::equivalent(where, lib, e) || fs::equivalent(where.parent_path(), lib, e)) { openPreset(file); return; } // already yours
        const std::string cat = shelfName(m.category), at = install(d, cat, stem(file, 200)); if (at.empty()) { openPreset(file); return; }
        openPreset(at); say(L"Added to " + wideText(cat.c_str()) + L". It is in the preset menu");
    }
    static std::string shelfName(const std::string& c) { const std::string n = cleanName(c); const int b = builtIn(n); return n.empty() ? std::string(kMine) : b >= 0 ? std::string(kCategories[b]) : n; }
    // Copies one sound into a category folder, under its file's name or else the name inside it. The same sound twice stays
    // one file; another with the same name gets a number.
    static std::string install(const std::vector<uint8_t>& file, const std::string& category, const std::string& called) {
        if (file.size() < 48) return ""; std::string name = cleanName(called.empty() ? std::string((const char*)file.data() + 16, strnlen((const char*)file.data() + 16, 32)) : called, 31); if (name.empty()) name = "Preset";
        std::error_code e; const fs::path dir = folderOf(category); fs::create_directories(dir, e);
        for (int k = 1; k < 1000; ++k) {
            const fs::path f = dir / fs::u8path((k == 1 ? name : name + " " + std::to_string(k)) + ".tapparsaw"); std::vector<uint8_t> there;
            if (!fs::exists(f, e)) return writeFile(f.u8string(), file) ? f.u8string() : "";
            if (readFile(f.u8string(), there, kMostFile) && there == file) return f.u8string();
        }
        return "";
    }
    void copyText() {
        const std::string t = presetText(ins);
        if (t.empty()) { win->message(L"This sound plays a Morph instrument made from your own recording, which is too big for text. Use Share this preset as a file instead."); return; }
        if (platform::copyText(t)) say(L"Copied. Paste it into a chat or forum: anyone can load it with Paste preset from text"); else platform::beep();
    }
    void pasteText() {
        const std::string c = platform::clipboardText(); std::vector<uint8_t> st;
        if (!fromPresetText(c, st)) { win->message(c.find(kTextMark) == std::string::npos ? L"Copy some preset text first. It starts with TapparSAW:" : L"That preset text is incomplete, or it was made by a newer TapparSAW."); return; }
        snapshot(); if (!apply(st, true)) { past.pop_back(); return; } ownFile.clear(); dirty(); say(L"Pasted. Use Save to keep it in your presets");
    }
    void say(const std::wstring& t) { toast = t; toastUntil = platform::ticks() + 6000; dirty(); }
    bool noting() const { return !toast.empty() && (int32_t)(toastUntil - platform::ticks()) > 0; }

    // ---------- settings, remembered for every window ----------
    void resize(int percent) { gScale = percent / 100.f; platform::remember("Scale", percent); back.reset(); win->resize(width(), height()); host.resized(width(), height()); }
    MenuItem controllerMenu() {
        controls::refresh(host.insideFL()); auto& k = controls::state(); MenuItem m{0, L"MIDI controller"};
        std::wstring a = L"Automatic"; if (k.choice == controls::Automatic) a += L" (" + controls::name(k, wideText) + L")";
        m.sub.push_back({2990, a, k.choice == controls::Automatic}); m.sub.push_back(MenuItem::line());
        for (int i = 0; i < kNumControllers; ++i) { const std::wstring maker = wideText(kControllers[i].maker); if (m.sub.back().text != maker) m.sub.push_back({0, maker}); const bool on = k.choice == controls::idOf(i); m.sub.back().sub.push_back({3000 + i, wideText(kControllers[i].name), on}); m.sub.back().checked |= on; }
        m.sub.push_back(MenuItem::line()); m.sub.push_back({2992, L"Any other: standard MIDI numbers", k.choice == controls::Standard}); m.sub.push_back({2993, L"Show what each knob does..."}); return m;
    }
    void pickController(int r) {
        if (r == 2993) { close(); editing = VCtl; relayout(); } else if (r == 2990 || r == 2992) controls::choose(r - 2990); else if (r >= 3000 && r < 3000 + kNumControllers) controls::choose(controls::idOf(r - 3000));
        controls::state().teach = -1; dirty();
    }
    // Knobs act only in a project where they were mapped, so links made in the host are never overridden
    void mapKnobs(bool on) {
        ins.knobs = on; controls::state().teach = -1; host.stateChanged();
        if (on) { toast.clear(); if (editing != VCtl) { close(); editing = VCtl; relayout(); } } // show what each knob does
        else say(L"Your controller's knobs no longer change TapparSAW in this project.");
        dirty();
    }
    // the controller as a picture: its knobs and faders with what they do, filling in as they move
    Box hardware(const ControllerLayout& l, int i) const { // knobs first, then faders
        const int k = (int)l.knobs.size(), f = (int)l.faders.size(), rows = k ? (k + l.perRow - 1) / l.perRow : 0; const float top = ed.y + 56, tall = rows > 2 ? 58.f : 76.f;
        if (i < k) { const float w = std::min(118.f, (ed.w - 36) / l.perRow); return {ed.x + 18 + w * (i % l.perRow) + ((ed.w - 36) - w * l.perRow) / 2, top + tall * (i / l.perRow), w, tall}; }
        const float w = std::min(118.f, (ed.w - 36) / std::max(f, 1)); return {ed.x + 18 + w * (i - k) + ((ed.w - 36) - w * f) / 2, top + tall * rows + 8, w, 112}; }
    int hardwareAt(float x, float y) const { const ControllerLayout* l = controls::state().layout; if (!l) return -1; for (int i = 0; i < (int)(l->knobs.size() + l->faders.size()); ++i) if (hardware(*l, i).has(x, y)) return i; return -1; }
    void controllerPage(Graphics& g) {
        overlay(g); auto& k = controls::state(); const ControllerLayout* l = k.layout; drop(g, BPick, controls::name(k, wideText)); // long names get smaller letters, never run under the arrow
        button(g, BMap, ins.knobs ? L"Unmap knobs" : L"Map knobs", !ins.knobs);
        text(g, !ins.knobs ? L"Not mapped in this project" : k.choice == controls::Automatic ? (k.profile < 0 ? (controls::waiting(k) ? L"Mapped: turn your knobs to set them" : L"Mapped: any controller") : k.fromFL ? L"Mapped: the controller FL Studio uses" : L"Mapped: the controller that is connected") : L"Mapped: chosen by you", {btn[BMap].x + 144, btn[BMap].y, 400, 28}, 14, ins.knobs ? skin().soft : skin().text, StringAlignmentNear);
        const int cc = k.lastCC; const bool fresh = heardAt != 0; int i = 0;
        int next = -1; if (l && controls::waiting(k)) for (int j = 0; j < (int)l->knobs.size() && next < 0; ++j) if (l->knobs[j].cc[0] < 0) next = j; // the control the next knob takes
        if (l) for (auto* row : {&l->knobs, &l->faders}) for (auto& c : *row) {
            const Box b = hardware(*l, i); const bool live = fresh && (c.cc[0] == cc || c.cc[1] == cc), teach = k.teach == i; const float v = c.param >= 0 ? shown[c.param] : 0; const bool bip = c.param >= 0 && kParams[c.param].kind == Kind::Bipolar;
            if (live || teach) { SolidBrush w(skin().well); g.FillRectangle(&w, b.x + 3, b.y, b.w - 6, b.h - 2); Pen o(skin().accent, 1.4f); g.DrawRectangle(&o, b.x + 3, b.y, b.w - 6, b.h - 2); }
            if (row == &l->knobs) knobDraw(g, b.x + b.w / 2, b.y + 21, 15, v, bip, live);
            else { const float cx = b.x + b.w / 2, top = b.y + 8, len = 58, y = top + len * (1 - v); SolidBrush tr(skin().track), on(skin().accent), cap(live ? skin().rimHot : skin().rimA); g.FillRectangle(&tr, cx - 2.f, top, 4.f, len); g.FillRectangle(&on, cx - 2.f, y, 4.f, top + len - y); g.FillRectangle(&cap, cx - 11, y - 5, 22.f, 10.f); }
            const float ty = row == &l->knobs ? b.y + 38 : b.y + 72; wchar_t t[24]; if (c.cc[0] < 0) swprintf(t, 24, i == next && ins.knobs ? L"Turn a knob" : L"Not set"); else if (c.cc[1] >= 0) swprintf(t, 24, L"CC %d / %d", c.cc[0], c.cc[1]); else swprintf(t, 24, L"CC %d", c.cc[0]);
            text(g, c.param >= 0 ? wideText(kParams[c.param].id) : L"Free", {b.x, ty, b.w, 16}, 12, live || teach ? skin().text : skin().soft); if (b.h > 60 || teach || c.cc[0] < 0) text(g, teach ? L"Move it now" : t, {b.x, ty + 15, b.w, 15}, 11, teach || (i == next && ins.knobs) ? skin().accent : skin().off); ++i;
        }
        for (int which = 0; which < 2; ++which) { // the two preset buttons: they work whether or not the knobs are mapped
            const int at = k.jump[which]; const bool teach = k.teach == controls::TeachPrevious + which; wchar_t t[64];
            if (teach) swprintf(t, 64, L"Press the button now"); else if (at >= 0) swprintf(t, 64, L"%ls preset: CC %d", which ? L"Next" : L"Previous", at); else swprintf(t, 64, L"Teach %ls preset button", which ? L"Next" : L"Previous");
            button(g, which ? BCNext : BCPrev, t, teach);
        }
        std::wstring line = !ins.knobs ? L"Your controller's knobs do nothing in TapparSAW until you press Map knobs. Links you made in the host stay as they are." : next >= 0 ? L"Turn the knobs on your controller one at a time: each takes the next control. Click a control to give it another knob." : L"A knob does something else? Click it here, then move it on the controller. Right-click to undo that."; if (cc >= 0) { wchar_t t[80]; swprintf(t, 80, L"   Last heard: CC %d, value %d", cc, (int)k.lastValue); line += t; }
        text(g, line, {ed.x + 18, ed.y + ed.h - 30, ed.w - 36, 22}, 13, skin().soft, StringAlignmentNear);
    }
    void settings() {
        MenuItem size{0, L"Window size"}, bend{0, L"Pitch bend range"}, wheel{0, L"Mod wheel"};
        wheel.sub.push_back({80, L"Opens the filter", shown[ModWheel] < .5f}); wheel.sub.push_back({81, L"Adds vibrato", shown[ModWheel] >= .5f});
        for (int p : {100, 125, 150, 175, 200}) size.sub.push_back({p, std::to_wstring(p) + L" %", px(100) == p});
        const int now = (int)std::lround(toReal(BendRange, ins.synth.get(BendRange))); for (int s : {1, 2, 3, 4, 5, 7, 12, 24}) bend.sub.push_back({500 + s, std::to_wstring(s) + (s == 1 ? L" semitone" : L" semitones"), s == now});
        MenuItem looks{0, L"Look"}; for (int i = 0; i < kNumSkins; ++i) looks.sub.push_back({10 + i, kSkins[i].name, &skin() == &kSkins[i]});
        std::vector<MenuItem> m;
        if (host.standalone()) { host.appMenu(m); wchar_t t[48]; std::swprintf(t, 48, L"Tempo: %g BPM...", std::round(host.tempo() * 10) / 10); m.push_back({7, t}); m.push_back(MenuItem::line()); }
        for (auto& i : {looks, size, controllerMenu(), MenuItem{6, L"Map controller knobs", ins.knobs}}) m.push_back(i); m.push_back(bend); m.push_back(wheel); // the keyboard's wheels are in every version since 1.6
        m.push_back({1, L"Multicore", ins.synth.isMulticore()}); m.push_back({2, L"Show hints", hints}); m.push_back(MenuItem::line()); { MenuItem o{5, L"Reset effects order"}; o.grayed = ins.synth.fxOrder() == kFxDefault; m.push_back(o); } m.push_back({3, L"Open preset folder"}); m.push_back({4, L"About TapparSAW"});
        const int r = popup(m, btn[BSettings]);
        if (r >= 20000) host.appPick(r); else if (r == 7) askTempo(); else if (r >= 2990) pickController(r); else if (r >= 500) once(BendRange, toNorm(BendRange, (float)(r - 500))); else if (r >= 100) resize(r);
        else if (r == 80 || r == 81) once(ModWheel, toNorm(ModWheel, (float)(r - 80)));
        else if (r >= 10 && r < 10 + kNumSkins) { gSkin = r - 10; platform::remember("Skin", gSkin); }
        else if (r == 1) { host.setMulticore(!ins.synth.isMulticore()); host.stateChanged(); }
        else if (r == 2) { hints = !hints; platform::remember("Hints", hints); }
        else if (r == 5) { snapshot(); ins.synth.setFxOrder(kFxDefault); reorder(); host.stateChanged(); }
        else if (r == 6) mapKnobs(!ins.knobs);
        else if (r == 3) platform::reveal(presetFolder());
        else if (r == 4) win->message(L"TapparSAW 1.12.0\n\nA free synth for FL Studio and VST3: big super saws, modelled pianos, brass and strings, and real instruments in Morph. MIT licence.\nNot affiliated with the Tappara hockey club, Image-Line or Steinberg.\n\nMorph sources: CC0 recordings by Versilian Studios, and TapparSAW's own sounds.");
        changed(); dirty();
    }

    // ---------- typing a value (Ctrl+click, Command+click on a Mac) ----------
    void typeValue(float x, float y) {
        if (kbShown && host.standalone() && tempoBox().has(x, y)) { askTempo(tempoBox()); return; }
        const int c = buttonAt(x, y) >= 0 ? -1 : ctlAt(x, y); if (c < 0 || ctls[c].t == Select) return;
        endTyping(false); typing = ctls[c].p; isTyping = true; char t[64]; formatValue(typing, ins.synth.get(typing), t, sizeof t); const Box& b = ctls[c].b;
        const float mid = ctls[c].t == Ruler ? std::clamp(x, b.x + 36, b.x + b.w - 36) : b.x + b.w / 2;
        win->typeStart(wideText(t), px(mid - 36), px(b.y + b.h - 22), px(72), px(22));
    }
    void endTyping(bool keep) {
        if (!isTyping) return;
        isTyping = false; const std::wstring w = win->typeEnd(); if (naming) { if (keep) named(w); else naming = NotNaming; dirty(); return; }
        const std::string t = ascii(w); float n; if (!keep) return;
        if (parseValue(typing, t.c_str(), n)) once(typing, n); else platform::beep();
    }
    std::wstring hintText() const {
        static const struct { int b; const wchar_t* t; } k[] = {{BPrev, L"Previous preset"}, {BNext, L"Next preset"}, {BCPrev, L"Click, then press the button on your controller that should give the previous preset. Program change down does the same without teaching. A second click while it waits takes the button away"}, {BCNext, L"Click, then press the button on your controller that should give the next preset. Program change up does the same without teaching. A second click while it waits takes the button away"}, {BName, L"The sound you hear now. Click for the Presets page, where it is lit in the list"}, {BHome, L"Find, hear and load a sound, and shape it, on one page. The other tabs hold all of its settings"}, {BRecent, L"Only the presets you loaded lately, newest first"}, {BHear, L"Plays a short phrase that suits the sound: a bass line for basses, chords for keys and pads, a line for leads. While it is lit, every preset you pick plays its phrase"}, {BLikeThis, L"The presets closest to this one: its role and kind light up, and the list starts with the sounds that measure most like it"}, {BQuick, L"Quick menu: every preset by category, your own presets and sharing"}, {BColl, L"All presets, the factory ones, yours, or one of your categories and the ones others shared with you"}, {BPlayed, L"Sounds you play, sequences that play a pattern of their own, or both"}, {BFavs, L"Only your favourites. Click the star in front of a preset to make it one"}, {BShowAll, L"Clear every filter and the search"}, {BSave, L"Save this sound as your own preset, in a category you choose or a new one"}, {BUndoAll, L"Undo the last change of any kind"}, {BRedo, L"Bring back what you undid"}, {BSynth, L"Oscillators, filter, envelopes and LFOs"}, {BSeq, L"The step sequencer and arpeggiator, 1 to 16 steps long"}, {BModeSeq, L"The steps play as a pattern from the key you hold"}, {BModeArp, L"The keys you hold take turns, with the steps as the rhythm"}, {BModeChop, L"Axechops: 900 written bass, chord, lead and arp phrases that play from the key you hold, in time with the song"}, {BChopMidi, L"Save the phrase as a MIDI file, as it plays now: key, scale, swing, speed, and with Flair four passes of it"}, {BChopRoll, L"Put the phrase into this channel's piano roll in FL Studio, as it plays now. Axechops then switches off, so the notes play as written"}, {BChopPlay, L"Play the phrase without holding a key, in the chosen key or A. A key you hold leads while it is down"}, {BChopPause, L"Stop the sound and keep the place: Play goes on from there"}, {BChopStop, L"Stop the phrase and go back to its start"}, {BChopGenre, L"Show one genre's phrases, or all"}, {BChopSub, L"Show one style within the genre"}, {BChopRole, L"Bass, chords, lead or arp"}, {BChopFav, L"Only your favourite phrases. Click the star in front of a phrase to make it one"}, {BChopUp, L"The page before"}, {BChopDown, L"The next page"}, {BChopPrev, L"The phrase before in the list"}, {BChopNext, L"The next phrase in the list"}, {BFlairOn, L"Flair changes each pass a little: fills, variations, hits and pauses, on the bars you choose"}, {BFlairRoll, L"A new seed: Flair makes its changes in new ways. The same seed always plays the same, so a song sounds the same each time"}, {BMorph, L"Blend the synth with any recording, or build a sound around one"}, {BFx, L"Distortion, phaser, chorus, delay, reverb, equalizer and compressor"}, {BKind, L"What kind of sound to make"}, {BNature, L"The character the new sound should have"}, {BHeld, L"Played: for your own notes. Sequence: the new sound brings its own pattern"}, {BNew, L"Makes a new sound of this kind. Undo brings back the one before"}, {BVary, L"Makes a relative of the sound you have now"}, {BPolish, L"Finishes the sound you have now: takes off sharp edges and mud with the EQ and sets its loudness"}, {BEqReset, L"Sets this point back to zero"}, {BRole1, L"Builds a finished bass around the recording"}, {BRole1 + 1, L"Builds a finished keyboard sound around the recording"}, {BRole1 + 2, L"Builds a finished pluck around the recording"}, {BRole1 + 3, L"Builds a finished lead around the recording"}, {BRole1 + 4, L"Builds a finished pad around the recording"}, {BRole6, L"Builds a slowly moving drone around the recording"}, {BMOff, L"Only the synth"}, {BMStab, L"Each note plays the recording's tone once"}, {BMLoop, L"The recording's tone moves back and forth all the time"}, {BComp, L"Every setting of the three bands"}, {BStyles, L"Ready-made compressor settings"}, {BPick, L"Choose your MIDI controller, or let TapparSAW find it"}, {BMap, L"Use your controller's knobs in this project, or stop using them. Links you made in the host are never changed"}, {BSuper, L"Seven saws caught in one wave"}, {BFlip, L"Turns the wave upside down"}, {BWLoad, L"Your saved waves, or one cycle from any WAV or MP3"}, {BWSave, L"Saves this wave as a WAV other synths can open too"}, {BSolo1, L"Hear only the lows"}, {BSolo2, L"Hear only the mids"}, {BSolo3, L"Hear only the highs"}, {BSettings, L"Window size, multicore, hints and more"}, {BLfo1, L"Shows LFO 1: vibrato, filter and pulse width"}, {BLfo2, L"Shows LFO 2, which can move two things of your choice"}, {BLfo3, L"Shows LFO 3, which can move two things of your choice"}, {BUni1, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BUni2, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BUni3, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BEdit3, L"Click to draw your own wave for oscillator 3"}, {BEdit1, L"Click to draw your own wave for oscillator 1"}, {BEdit2, L"Click to draw your own wave for oscillator 2"}, {BSmooth, L"Rounds off corners for a softer tone"}, {BNorm, L"Stretches the wave to full height"}, {BSeqClear, L"Sets every step back to the note you play"}, {BLibrary, L"Choose a built-in recording"}, {BLoad, L"Load a WAV or MP3"}, {BRecord, L"Record up to 12 seconds from your microphone"}, {BEarlier, L"Use an earlier part of the file"}, {BLater, L"Use a later part of the file"},
            {BKeys, L"Shows or hides the keyboard under the window, with the pitch and mod wheels"}, {BOctDown, L"Moves the keyboard down an octave"}, {BOctUp, L"Moves the keyboard up an octave"}, {BTap, L"Click in time with the music, four times or more, to set the tempo"}};
        if (naming == NameTempo) return L"Type the tempo in beats per minute, 20 to 300, and press Enter. Esc cancels. A MIDI clock from your keyboard or another program sets it too";
        if (naming) return naming == NameCategory ? L"Type a name for the new category and press Enter. Esc cancels" : L"Type a name for your preset and press Enter. It goes into " + wideText(saveTo.c_str()) + L". Esc cancels";
        if (noting()) return toast;
        const int h = drag >= 0 ? drag : hover;
        if (eqDrag) { char f[32], v[32] = ""; const EqPoint& q = kEqPoints[eqPick]; formatValue(q.freq, shown[q.freq], f, sizeof f); if (q.gain >= 0) formatValue(q.gain, shown[q.gain], v, sizeof v); return std::wstring(q.name) + L": " + wideText(f) + (q.gain >= 0 ? L", " + wideText(v) : L""); }
        if (grab >= 0 && byPanel) return L"Drop it on another effect to give it that place in the signal path. The tiles along the top show the order";
        if (h >= kChipHover) return homeHint(h);
        if (h >= 4000) return chopHint(h - 4000);
        if (h >= 3000) return stripHint(h);
        if (h >= 2100) return L"Drag this effect onto another one to change the order. Sound runs through the effects as the tiles along the top show";
        if (h >= 2000) return L"Click to switch this effect on or off. Drag sideways to change the order: sound runs from left to right";
        if (h >= 1000) { if (h - 1000 == BEdit1 && model()) return L"Click to choose another instrument, or a wave for oscillator 1"; for (auto& e : k) if (e.b == h - 1000) return e.t; return L""; }
        if (h < 0 && overEq) return L"Drag a point to lift or cut. The wheel makes a bell wider or narrower, and a double-click resets a point";
        if (h >= 0) { char v[64]; const int p = ctls[h].p; formatValue(p, shown[p], v, sizeof v); const bool own = p >= Ins1 && p <= Ins6 && model() > 0; // a real instrument's knob says what it does on this instrument
            return (own ? std::wstring(insLabel(model(), p - Ins1)) : wideText(kParams[p].id)) + L": " + wideText(v) + L".  " + (ctls[h].t == Ruler ? L"Drag the marker or click a number to end the pattern there" : ctls[h].t == Split ? L"Drag to choose where the two bands meet" : own ? insHint(model(), p - Ins1) : kHints[p]); }
        return 
#ifdef __APPLE__
            std::wstring(L"Drag to change. Shift for fine, double-click to reset, Command+click to type a value, right-click to ") + (host.standalone() ? L"reset." : L"automate.");
#else
            std::wstring(L"Drag to change. Shift for fine, double-click to reset, Ctrl+click to type a value, right-click to ") + (host.standalone() ? L"reset." : L"automate.");
#endif
    }

    // ---------- sequencer ----------
    static constexpr float kPitchH = 160, kVelH = 44, kRowH = 22; // 1.9.3: 12 lower for the taller mode row above
    int stepAt(float x) const { return std::clamp((int)((x - grid.x) / grid.w * kSeqSteps), 0, kSeqSteps - 1); }
    void endPattern(float x) { const float n = toNorm(SeqSteps, (float)stepAt(x) + 1); if (n != ins.synth.get(SeqSteps)) setParam(SeqSteps, n); } // the step under the mouse is the last one
    void stepDown(float x, float y) {
        const float r = y - grid.y; row = r < kPitchH ? 0 : r < kPitchH + kVelH ? 1 : r < kPitchH + kVelH + kRowH ? 2 : 3;
        if (ins.synth.get(SeqOn) < .5f) bare(SeqOn, 1); // drawing a pattern is reason enough to hear it
        const Step s = ins.synth.step(stepAt(x)); flag = row == 2 ? !s.on : !s.slide; stepPaint(x, y);
    }
    void stepPaint(float x, float y) {
        const int i = stepAt(x); Step s = ins.synth.step(i); const float r = y - grid.y;
        if (row == 0) { s.semi = std::clamp((int)std::lround(24 - r / kPitchH * 48), -24, 24); s.on = true; }
        else if (row == 1) s.vel = std::clamp(1 - (r - kPitchH - 4) / (kVelH - 8), .05f, 1.f);
        else if (row == 2) s.on = flag; else s.slide = flag;
        ins.synth.setStep(i, s); dirty();
    }
    void sequencer(Graphics& g) {
        if (chopPage) { chopDraw(g); return; }
        overlay(g); const bool run = shown[SeqOn] > .5f, arp = shown[SeqMode] > .5f; button(g, BRun, run ? L"On" : L"Off", run); modeCards(g, arp ? 1 : 0); button(g, BSeqClear, L"Clear");
        const bool chord = shown[VMode] > .25f; const Box& r = btn[BRun]; const float hx = btn[BModeChop].x + btn[BModeChop].w + 18, hw = btn[BSeqClear].x - 10 - hx;
        text(g, arp ? L"Hold a chord: its keys take turns." : chord ? L"Hold a chord: every held key feeds the steps." : L"Hold a note to play the pattern.", {hx, r.y + 2, hw, 18}, 12, skin().soft, StringAlignmentNear);
        text(g, arp ? L"Off steps rest; accents and slides shape the rhythm." : chord ? L"Drag steps for pitch, the marker for the length." : L"Drag steps for pitch, the orange marker for the length.", {hx, r.y + 20, hw, 18}, 12, skin().soft, StringAlignmentNear);
        const int len = (int)std::lround(toReal(SeqSteps, shown[SeqSteps])); const float w = grid.w / kSeqSteps;
        SolidBrush cell(skin().well), cell4(skin().wellAlt), on(skin().accent), off(skin().track), night(skin().well); Pen zero(skin().line, 1), oct(skin().grid, 1);
        for (int i = 0; i < kSeqSteps; ++i) {
            const Step s = ins.synth.step(i); const float x = grid.x + w * i; const bool live = i < len; float y = grid.y;
            g.FillRectangle(i / 4 % 2 ? &cell : &cell4, x + 1, y, w - 2, grid.h);
            for (int k : {-12, 12}) g.DrawLine(&oct, x + 1, y + kPitchH * (24 - k) / 48, x + w - 1, y + kPitchH * (24 - k) / 48);
            g.DrawLine(&zero, x + 1, y + kPitchH / 2, x + w - 1, y + kPitchH / 2);
            if (s.on) { // note block with one ground-off corner
                const float ny = y + std::clamp(kPitchH * (24 - s.semi) / 48 - 9, 1.f, kPitchH - 19); PointF v[4] = {PointF(x + 5, ny), PointF(x + w - 13, ny), PointF(x + w - 5, ny + 18), PointF(x + 5, ny + 18)};
                g.FillPolygon(live ? &on : &off, v, 4); wchar_t t[8]; swprintf(t, 8, s.semi ? L"%+d" : L"0", s.semi); text(g, t, {x + 5, ny, w - 14, 18}, 13, live ? skin().onAccent : skin().soft, StringAlignmentCenter, FontStyleBold);
            }
            y += kPitchH + 4; const float h = (kVelH - 8) * s.vel; g.FillRectangle(live && s.on ? &on : &off, x + 9, y + (kVelH - 8) - h, w - 18, h);
            y = grid.y + kPitchH + kVelH;
            for (int k = 0; k < 2; ++k, y += kRowH) { const bool lit = k ? s.slide : s.on; g.FillRectangle(lit ? (live ? &on : &off) : &night, x + 5, y + 2, w - 10, kRowH - 4); text(g, k ? L"Slide" : s.on ? L"On" : L"Rest", {x, y, w, kRowH}, 12, lit && live ? skin().onAccent : skin().soft); }
        }
        if (len < kSeqSteps) { const Color o = skin().overlay; SolidBrush dim(Color(150, o.GetR(), o.GetG(), o.GetB())); g.FillRectangle(&dim, grid.x + w * len + 1, grid.y, grid.w - w * len - 1, grid.h); }
        ruler(g, len);
        text(g, L"Pitch", {ed.x + 8, grid.y, 48, kPitchH}, 13, skin().soft); text(g, L"Accent", {ed.x + 8, grid.y + kPitchH, 48, kVelH}, 13, skin().soft);
    }

    void ruler(Graphics& g, int len) { // step numbers, and the marker where the pattern starts over
        const float w = grid.w / kSeqSteps, y = grid.y - 20, end = grid.x + w * len; bool hot = false; for (int i : {drag, hover}) hot |= i >= 0 && i < (int)ctls.size() && ctls[i].t == Ruler;
        for (int i = 0; i < kSeqSteps; ++i) text(g, std::to_wstring(i + 1), {grid.x + w * i, y, w, 14}, 12, i < len ? skin().text : skin().off, StringAlignmentCenter, i == len - 1 ? FontStyleBold : FontStyleRegular);
        SolidBrush on(skin().accent), off(skin().track); g.FillRectangle(&off, grid.x + 1, y + 15, grid.w - 2, 3.f); g.FillRectangle(&on, grid.x + 1, y + 15, end - grid.x - 1, 3.f);
        g.FillRectangle(&on, end - 1, y, 2.f, 20 + grid.h); // runs down to the last row
        PointF v[4] = {PointF(end - 17, y), PointF(end + 1, y), PointF(end + 1, y + 17), PointF(end - 8, y + 17)}; g.FillPolygon(&on, v, 4); // a saw tooth to grab
        Pen grip(hot ? skin().text : skin().onAccent, 1.4f); g.DrawLine(&grip, end - 6, y + 4, end - 6, y + 13); g.DrawLine(&grip, end - 3, y + 4, end - 3, y + 13);
        text(g, L"Length", {ed.x + 8, y, 48, 18}, 13, skin().soft);
    }

    // ---------- unison ----------
    Box unisonBox(int o) const { return {88, ed.y + 46 + 88.f * o, 266, 80}; }
    void unison(Graphics& g) {
        overlay(g); text(g, L"Each dot is one voice: pitch runs from bottom to top, stereo from left to right, and bigger dots are louder.", {ed.x + 18, btn[BClose].y, 800, 28}, 14, skin().soft, StringAlignmentNear);
        static const wchar_t* names[kOscs] = {L"OSC 1", L"OSC 2", L"OSC 3"};
        for (int o = 0; o < kOscs; ++o) {
            const Box b = unisonBox(o); const OscParams& q = kOsc[o]; SolidBrush well(skin().well); g.FillRectangle(&well, b.x, b.y, b.w, b.h); text(g, names[o], {ed.x + 8, b.y, 62, b.h}, 15, skin().text, StringAlignmentCenter, FontStyleBold);
            auto real = [&](int p) { return toReal(p, shown[p]); }; const int chord = (int)real(q.stack); const bool silent = shown[q.level] <= 0;
            Stack s; layoutStack(s, (int)std::lround(real(q.voices)), (Spread)(int)real(q.shape), chord, shown[q.mix], shown[q.width], 1, false);
            const ChordNotes& c = kChords[chord]; int low = 0, high = 0; for (int i = 0; i < c.count; ++i) { low = std::min(low, c.semi[i]); high = std::max(high, c.semi[i]); }
            const float per = c.count > 1 ? 48.f / (high - low) : 0, sway = (c.count > 1 ? 8.f : 31.f) * shown[q.detune] / .11f, cx = b.x + b.w / 2, cy = b.y + b.h / 2, mid = (low + high) * .5f; Pen line(skin().grid, 1);
            g.DrawLine(&line, cx, b.y, cx, b.y + b.h); for (int i = 0; i < c.count; ++i) { const float y = cy - (c.semi[i] - mid) * per; g.DrawLine(&line, b.x, y, b.x + b.w, y); }
            float most = 0; for (int i = 0; i < s.n; ++i) most = std::max(most, s.gl[i] * s.gl[i] + s.gr[i] * s.gr[i]);
            SolidBrush dot(silent ? skin().track : skin().accent), twin(silent ? skin().track : skin().level); const float turn = shown[q.sep] * 1.5707963f, pan = real(q.pan);
            for (int copy = shown[q.sep] > 0; copy >= 0; --copy) for (int i = s.n - 1; i >= 0; --i) { // a separated oscillator shows its second copy in blue
                const float gl = copy ? 0 : s.gl[i] * std::min(1.f, 1 - pan), gr = (copy ? std::sin(turn) : std::cos(turn)) * s.gr[i] * std::min(1.f, 1 + pan), l = gl * gl, r = gr * gr; if (l + r <= 1e-6f) continue;
                const float at = (r - l) / (l + r), in = at * .75f + .25f * (r - l) / most, size = 2 + 5 * std::sqrt((l + r) / most), px = cx + (copy || turn > 0 ? in : at) * (b.w / 2 - 14) + (copy ? -1 : turn > 0 ? 1 : 0) * (s.gr[i] - s.gl[i]) / std::sqrt(most) * -18, py = cy - (s.semi[i] - mid) * per - s.spread[i] * sway - (copy ? 2.5f : turn > 0 ? -2.5f : 0);
                const float qx = std::clamp(px, b.x + size, b.x + b.w - size); g.FillEllipse(copy ? &twin : &dot, qx - size, py - size, 2 * size, 2 * size);
            }
            text(g, L"L", {b.x + 4, b.y + b.h - 18, 14, 16}, 12, skin().soft); text(g, L"R", {b.x + b.w - 18, b.y + b.h - 18, 14, 16}, 12, skin().soft);
            if (silent) text(g, L"Silent: raise Level to hear it", {b.x, b.y + 4, b.w, 18}, 13, skin().text);
        }
        text(g, L"All oscillators", {ed.x + 18, ed.y + ed.h - 64, 320, 40}, 14, skin().soft, StringAlignmentFar);
    }

    // ---------- compressor ----------
    Box compBox(int b) const { return {32 + 358.f * b, ed.y + 92, 344, 140}; }
    // Where low, mid and high meet. The two borders can be dragged; each band shows how loud it is and how far it is held back.
    void bands(Graphics& g, const Box& b) {
        const bool off = shown[CMix] <= 0; auto& comp = ins.synth.compressor(); SolidBrush well(skin().well), lv(skin().level), held(skin().accent), tr(skin().track); Pen line(skin().accent, 2), grid(skin().grid, 1); g.FillRectangle(&well, b.x, b.y, b.w, b.h);
        for (float hz : {50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f}) { const float x = b.x + b.w * octave10(hz); g.DrawLine(&grid, x, b.y, x, b.y + b.h); }
        const float at[4] = {b.x, splitX({CLow, Split, b}), splitX({CHigh, Split, b}), b.x + b.w}; static const wchar_t* names[3] = {L"Low", L"Mid", L"High"}; const bool tall = b.h > 50;
        for (int k = 0; k < 3; ++k) {
            const float x = at[k] + 5, w = at[k + 1] - at[k] - 10; if (w < 8) continue; const float level = comp.level[k], moved = comp.moved[k];
            if (!off) { const float y = b.y + b.h - (tall ? 12 : 7), f = std::clamp((level + 60) / 66, 0.f, 1.f); g.FillRectangle(&tr, x, y, w, tall ? 6.f : 4.f); g.FillRectangle(&lv, x, y, w * f, tall ? 6.f : 4.f); if (std::fabs(moved) > .1f) { const float d = w * std::min(1.f, std::fabs(moved) / 24); g.FillRectangle(&held, x + w - d, y, d, tall ? 6.f : 4.f); } }
            text(g, names[k], {x - 4, b.y + (tall ? 10 : 2), w + 8, 20}, tall ? 15.f : 13.f, off ? skin().soft : skin().text, StringAlignmentCenter, FontStyleBold);
            if (tall && !off && w > 44) { wchar_t t[24]; swprintf(t, 24, L"%+.1f dB", std::fabs(moved) < .05f ? 0.f : moved); text(g, t, {x - 4, b.y + 32, w + 8, 18}, 12.5f, skin().soft); }
        }
        for (int k = 1; k < 3; ++k) { const int p = k == 1 ? CLow : CHigh; const bool hot = (drag >= 0 && ctls[drag].t == Split && ctls[drag].p == p) || (hover >= 0 && hover < (int)ctls.size() && ctls[hover].t == Split && ctls[hover].p == p); Pen l(hot ? skin().text : skin().accent, 2); g.DrawLine(&l, at[k], b.y, at[k], b.y + b.h);
            PointF v[4] = {PointF(at[k] - 6, b.y - 1), PointF(at[k] + 6, b.y - 1), PointF(at[k] + 1, b.y + 9), PointF(at[k] - 1, b.y + 9)}; SolidBrush h(hot ? skin().text : skin().accent); g.FillPolygon(&h, v, 4);
            if (hot) { char t[24]; formatValue(p, shown[p], t, sizeof t); const float w = 58, x = std::clamp(at[k] - w / 2, b.x, b.x + b.w - w); SolidBrush bg(skin().button); g.FillRectangle(&bg, x, b.y + b.h / 2 - 9, w, 18.f); text(g, wideText(t), {x, b.y + b.h / 2 - 9, w, 18}, 12.5f, skin().text); } }
    }
    void styles() {
        std::vector<MenuItem> m; int i = 0; for (auto& s : kCompStyles) m.push_back({++i, wideText(s.name)}); m.push_back(MenuItem::line()); m.push_back({100, L"Reset compressor"});
        const int r = popup(m, btn[BStyles]); if (r <= 0) return;
        snapshot(); for (int k = 0; k < 24; ++k) bare(CPush + k, r == 100 ? defaultNorm(CPush + k) : toNorm(CPush + k, kCompStyles[r - 1].v[k]));
        host.stateChanged();
    }
    void compressor(Graphics& g) {
        overlay(g); button(g, BStyles, L"Presets"); const bool off = shown[CMix] <= 0; auto& comp = ins.synth.compressor();
        bands(g, bandBar(VComp)); text(g, off ? L"The compressor is off. Raise Mix or pick a preset." : L"Holds back loud lows, mids and highs separately. Drag the two orange borders to choose where the bands meet.", {ed.x + 124, btn[BStyles].y, 780, 28}, 14, off ? skin().accent : skin().soft, StringAlignmentNear);
        static const wchar_t* names[3] = {L"LOW", L"MID", L"HIGH"}; char lo[24], hi[24]; formatValue(CLow, shown[CLow], lo, sizeof lo); formatValue(CHigh, shown[CHigh], hi, sizeof hi); const std::wstring range[3] = {L"below " + wideText(lo), wideText(lo) + L" to " + wideText(hi), L"above " + wideText(hi)};
        SolidBrush well(skin().well), on(skin().accent), tr(skin().track), lv(skin().level); Pen grid(skin().grid, 1), line(skin().line, 1), curve(off ? skin().track : skin().accent, 2); curve.SetLineJoin(LineJoinRound);
        for (int b = 0; b < 3; ++b) {
            const Box c = compBox(b); g.FillRectangle(&well, c.x, c.y, c.w, c.h); text(g, names[b], {c.x + 10, c.y + 6, 50, 20}, 15, skin().text, StringAlignmentNear, FontStyleBold); text(g, range[b], {c.x + 58, c.y + 6, 200, 20}, 13, skin().soft, StringAlignmentNear); button(g, BSolo1 + b, L"Solo", comp.solo == b);
            auto real = [&](int i) { return toReal(C1Thr + b * Compressor::kSettings + i, shown[C1Thr + b * Compressor::kSettings + i]); }; const float thr = real(0), knee = toReal(CKnee, shown[CKnee]);
            const Box q{c.x + 10, c.y + 30, 104, 102}; auto X = [&](float db) { return q.x + q.w * std::clamp((db + 60) / 72, 0.f, 1.f); }; auto Y = [&](float db) { return q.y + q.h * (1 - std::clamp((db + 60) / 72, 0.f, 1.f)); }; // -60 to +12 dB, in to the right, out upwards
            g.DrawRectangle(&grid, q.x, q.y, q.w, q.h); g.DrawLine(&grid, q.x, q.y + q.h, q.x + q.w, q.y); g.DrawLine(&line, X(thr), q.y, X(thr), q.y + q.h);
            std::vector<PointF> v; for (float db = -60; db <= 12; db += 2) v.push_back(PointF(X(db), Y(db + Compressor::change(db, thr, real(1), knee, real(4)) + real(5)))); g.DrawLines(&curve, v.data(), (int)v.size());
            const float level = comp.level[b], moved = comp.moved[b]; if (!off && level > -60) { SolidBrush dot(skin().text); const float x = X(level), y = Y(level + moved + real(5)); g.FillEllipse(&dot, x - 3.5f, y - 3.5f, 7.f, 7.f); }
            const float mx = c.x + 132, mw = c.w - 146; wchar_t t[32]; text(g, L"Level", {mx, c.y + 40, 100, 18}, 13, skin().soft, StringAlignmentNear); text(g, L"Change", {mx, c.y + 84, 100, 18}, 13, skin().soft, StringAlignmentNear);
            g.FillRectangle(&tr, mx, c.y + 60, mw, 7.f); g.FillRectangle(&tr, mx, c.y + 104, mw, 7.f); const float wide = std::clamp((level + 60) / 72, 0.f, 1.f) * mw, at = mx + mw * (thr + 60) / 72; if (!off) g.FillRectangle(&lv, mx, c.y + 60, wide, 7.f); g.FillRectangle(&on, at - 1, c.y + 56, 2.f, 15.f);
            const float mid = mx + mw / 2, d = off ? 0 : std::clamp(moved / 24, -1.f, 1.f) * mw / 2; g.FillRectangle(&on, d < 0 ? mid + d : mid, c.y + 104, std::fabs(d), 7.f); g.DrawLine(&line, mid, c.y + 100, mid, c.y + 115);
            if (!off && level > -60) { swprintf(t, 32, L"%.0f dB", level); text(g, t, {mx + mw - 80, c.y + 40, 80, 18}, 13, skin().text, StringAlignmentFar); } if (!off) { swprintf(t, 32, L"%+.1f dB", std::fabs(moved) < .05f ? 0.f : moved); text(g, t, {mx + mw - 80, c.y + 84, 80, 18}, 13, skin().text, StringAlignmentFar); }
        }
    }

    // ---------- effects ----------
    void grip(Graphics& g, float x, float y, bool hot) { SolidBrush d(hot ? skin().accent : skin().soft); for (int i = 0; i < 6; ++i) g.FillEllipse(&d, x + 4.f * (i % 2), y + 4.f * (i / 2), 2.4f, 2.4f); } // six dots: this can be dragged
    void effects(Graphics& g) {
        text(g, L"Signal path", {ed.x + 4, ed.y, 80, 30}, 13, skin().soft, StringAlignmentNear); static const wchar_t* names[kNumFx] = {L"Distortion", L"Phaser", L"Chorus", L"Delay", L"Reverb", L"Compressor", L"EQ"};
        for (int i = 0; i < kNumFx; ++i) {
            const int f = shownOrder[i]; const Box& b = fxTile[f]; const bool lit = fxLit(f), hot = hover == 2000 + f || grab == f; SolidBrush plate2(hot ? skin().buttonHot : skin().button), lamp(lit ? skin().accent : skin().off); g.FillRectangle(&plate2, b.x, b.y, b.w, b.h); Pen o(grab == f ? skin().accent : skin().line, grab == f ? 2.f : 1.f); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
            PointF v[3] = {PointF(b.x + 10, b.y + 9), PointF(b.x + 19, b.y + 9), PointF(b.x + 17, b.y + 20)}; g.FillPolygon(&lamp, v, 3); text(g, names[f], {b.x + 26, b.y, b.w - 42, b.h}, 14, lit ? skin().text : skin().soft, StringAlignmentNear, lit ? FontStyleBold : FontStyleRegular); grip(g, b.x + b.w - 14, b.y + 10, hot);
            if (i + 1 < kNumFx) { SolidBrush a(skin().soft); const float x = b.x + b.w + 2.5f, y = b.y + b.h / 2; PointF t[3] = {PointF(x, y - 4), PointF(x + 6, y), PointF(x, y + 4)}; g.FillPolygon(&a, t, 3); }
        }
        if (grab >= 0 && byPanel) { Pen held(skin().accent, 2.f), aim(skin().accent, 1.f); GraphicsPath a; plate(a, fxBox[grab], 16); g.DrawPath(&held, &a); if (over >= 0 && over != grab) { GraphicsPath b; plate(b, fxBox[over], 16); g.DrawPath(&aim, &b); } }
        controls2(g); button(g, BStyles, L"Presets"); button(g, BComp, L"All settings"); button(g, BEqReset, L"Reset");
        { // what the distortion does to a wave
            const Box b{fxBox[FxDistort].x + 158, fxBox[FxDistort].y + 34, 62, 56}; SolidBrush w(skin().well); g.FillRectangle(&w, b.x, b.y, b.w, b.h); Pen ax(skin().grid, 1), l(shown[DistMix] > 0 ? skin().accent : skin().off, 1.8f); l.SetLineJoin(LineJoinRound); g.DrawLine(&ax, b.x, b.y + b.h / 2, b.x + b.w, b.y + b.h / 2); g.DrawLine(&ax, b.x + b.w / 2, b.y, b.x + b.w / 2, b.y + b.h);
            std::vector<PointF> v; for (int i = 0; i <= 60; ++i) { const float x = i / 30.f - 1; v.push_back(PointF(b.x + b.w * i / 60, b.y + b.h * (.5f - .42f * std::clamp(Effects::curveAt((int)toReal(DistType, shown[DistType]), shown[DistDrive], x * .6f), -1.15f, 1.15f)))); } g.DrawLines(&l, v.data(), (int)v.size()); }
        equalizer(g); bands(g, bandBar(VFx));
    }
    bool scopeMoved() { // the live spectrum, about fifteen times a second
        const uint32_t t = platform::ticks(), at = ins.synth.scopeAt(); if (t - scopeTime < 60) return false; scopeTime = t; if (at == scopeSeen && quiet) return false; const bool still = at == scopeSeen; scopeSeen = at;
        constexpr int N = Synth::kScope; std::vector<float> x(N); ins.synth.readScope(x.data()); std::vector<std::complex<double>> f(N); for (int i = 0; i < N; ++i) f[i] = x[i] * (.5 - .5 * std::cos(6.283185307 * i / N)); fft(f, false); const float sr = (float)ins.synth.sampleRate(); bool any = false;
        for (int k = 0; k < kSpecBars; ++k) { const float lo = hzAt((float)k / kSpecBars), hi = hzAt((k + 1.f) / kSpecBars); int a = std::max(1, (int)(lo * N / sr)), b = std::max(a + 1, (int)std::ceil(hi * N / sr)); double m = 0; for (int i = a; i < std::min(b, N / 2); ++i) m = std::max(m, std::norm(f[i])); const float db = still ? -120.f : (float)(10 * std::log10(m * 16 / ((double)N * N) + 1e-12)) + 1.5f * octave10(lo) * 9.97f, v = std::clamp((db + 66) / 66, 0.f, 1.f); spectrum[k] = std::max(v, spectrum[k] - .06f); any |= spectrum[k] > 0; }
        quiet = !any; return true;
    }
    void equalizer(Graphics& g) {
        SolidBrush w(skin().well); g.FillRectangle(&w, eq.x, eq.y, eq.w, eq.h); Pen grid(skin().grid, 1), zero(skin().line, 1); for (float hz : {50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f}) { const float x = eq.x + eq.w * octave10(hz); g.DrawLine(&grid, x, eq.y, x, eq.y + eq.h); } for (float db : {-12.f, 12.f}) g.DrawLine(&grid, eq.x, dbY(db), eq.x + eq.w, dbY(db)); g.DrawLine(&zero, eq.x, dbY(0), eq.x + eq.w, dbY(0));
        if (!quiet) { std::vector<PointF> v; v.push_back(PointF(eq.x, eq.y + eq.h)); for (int k = 0; k < kSpecBars; ++k) v.push_back(PointF(eq.x + eq.w * (k + .5f) / kSpecBars, eq.y + eq.h - spectrum[k] * (eq.h - 4))); v.push_back(PointF(eq.x + eq.w, eq.y + eq.h)); const Color c = skin().level; SolidBrush f(Color(70, c.GetR(), c.GetG(), c.GetB())); g.FillPolygon(&f, v.data(), (int)v.size()); }
        float v[NumParams]; for (int p = EOn; p <= EHiCut; ++p) v[p] = toReal(p, shown[p]); const bool on = v[EOn] > .5f; v[EOn] = 1; const float sr = (float)ins.synth.sampleRate(); EqBand b[kEqBands]; int id[kEqBands]; const int n = eqStages(v, sr, b, id); std::vector<PointF> c;
        for (int i = 0; i <= 150; ++i) { const float hz = hzAt(i / 150.f); float a = 1; for (int k = 0; k < n; ++k) a *= b[k].gainAt(hz, sr); c.push_back(PointF(eq.x + eq.w * i / 150, std::min(eq.y + eq.h - 1, dbY(20 * std::log10(std::max(a, 1e-4f)))))); }
        Pen l(on ? skin().accent : skin().off, 2.2f); l.SetLineJoin(LineJoinRound); g.DrawLines(&l, c.data(), (int)c.size());
        for (int k = 0; k < kPoints6; ++k) { const EqPoint& q = kEqPoints[k]; const bool used = q.gain >= 0 ? std::fabs(v[q.gain]) > .02f : q.freq == ELoCut ? v[ELoCut] > 10.5f : v[EHiCut] < 19900, pick = k == eqPick; const float x = pointX(k), y = pointY(k), r = pick ? 8.f : 6.5f; SolidBrush dot(used && on ? skin().accent : skin().track); g.FillEllipse(&dot, x - r, y - r, 2 * r, 2 * r); if (pick) { Pen ring(skin().text, 1.6f); g.DrawArc(&ring, x - r, y - r, 2 * r, 2 * r, 0, 360); } text(g, std::to_wstring(k + 1), {x - 8, y - 8, 16, 16}, 10.5f, used && on ? skin().onAccent : skin().text, StringAlignmentCenter, FontStyleBold); }
        text(g, kEqPoints[eqPick].name, {641, eq.y + 74, kCell, 24}, 13, skin().text, StringAlignmentCenter, FontStyleBold); if (!on) text(g, L"Off: click EQ in the signal path", {eq.x, eq.y + 6, eq.w, 18}, 13, skin().accent);
    }

    // ---------- making sounds: works in the background, so nothing stops while it listens ----------
    struct Making { std::thread t; std::atomic<bool> done{false}; std::vector<uint8_t> out; ~Making() { if (t.joinable()) t.join(); } };
    template <class F> void make(F job, int from) {
        if (making) return; busy = from; making = std::make_unique<Making>(); Making* m = making.get(); const uint32_t seed = platform::ticks() * 2654435761u + ++made2; const auto state = ins.save(); // plain captures: GCC's Objective-C++ reads [x = ...] as a message
        m->t = std::thread([m, job, seed, state] { auto i = std::make_unique<Instrument>(); i->load(state.data(), state.size()); job(*i, seed); m->out = i->save(); m->done = true; });
    }
    bool made() { // the window's timer brings the result in as one step for Undo
        if (!making || !making->done) return false; making->t.join(); const auto d = std::move(making->out); making.reset(); busy = -1; const bool multi = ins.synth.isMulticore(); snapshot(); apply(d); (void)multi; heat.reset(); return true;
    }
    void drop(Graphics& g, int b, const std::wstring& t) { button(g, b, L""); const Box& q = btn[b]; text(g, t, {q.x + 10, q.y, q.w - 26, q.h}, std::clamp((q.w - 28) / (.52f * t.size()), 10.f, 14.f), skin().text, StringAlignmentNear); PointF v[3] = {PointF(q.x + q.w - 17, q.y + q.h / 2 - 3), PointF(q.x + q.w - 8, q.y + q.h / 2 - 3), PointF(q.x + q.w - 12.5f, q.y + q.h / 2 + 3)}; SolidBrush o(skin().accent); g.FillPolygon(&o, v, 3); }
    void stripDraw(Graphics& g) {
        drop(g, BKind, wideText(kCategories[kind])); drop(g, BNature, wideText(kCharacters[nature])); button(g, BHeld, heldNotes ? L"Played" : L"Sequence", !heldNotes);
        button(g, BNew, busy == BNew ? L"Listening..." : L"New sound", true); button(g, BVary, busy == BVary ? L"..." : L"Vary"); button(g, BPolish, busy == BPolish ? L"..." : L"Polish"); text(g, L"Every sound is levelled and checked first", {24, 616, 302, 18}, 12, skin().soft, StringAlignmentNear);
        for (int i = 0; i < (int)ctls.size(); ++i) if (ctls[i].view == VStrip) control(g, i);
    }

    // ---------- morph ----------
    // Runs something that sets parameters directly, then tells the host what changed.
    template <class F> void told(F&& f) { float was[NumParams]; for (int i = 0; i < NumParams; ++i) was[i] = ins.synth.get(i); f(); for (int i = 0; i < NumParams; ++i) if (const float v = ins.synth.get(i); v != was[i]) bare(i, v); }
    void morphOn() { if (ins.synth.get(MMode) < .25f) told([&] { fitMorph(ins, real(ins, MAmount)); }); } // touching the slider is enough: the rest is set to suit the recording
    void useImprint(const Imprint& i, bool keepSource = false) {
        snapshot(); if (!keepSource) { source.clear(); source.shrink_to_fit(); }
        ins.synth.imprint.set(i); told([&] { const float a = real(ins, MAmount); fitMorph(ins, ins.synth.get(MMode) < .25f || a < .2f ? .7f : a); }); heat.reset(); note.clear(); host.stateChanged(); dirty();
    }
    void imprintMenu() { // by the way they are played
        static const struct { const wchar_t* name; std::vector<const char*> of; } groups[] = {{L"Strings and keys", {"Grand Piano", "Harpsichord", "Concert Harp", "Zither Bend", "Pizzicato", "Upright Bass"}}, {L"Mallets and bells", {"Marimba", "Vibraphone", "Glockenspiel", "Tubular Bell", "Hand Chime", "Wood Bars", "Thumb Piano", "Log Drum", "Temple Gong"}}, {L"Bowed and blown", {"Violins", "Cellos", "Bowed Shiver", "Bowed Vibes", "Wine Glass", "Flute", "Clarinet", "Reed Breath", "French Horn", "Trumpet", "Muted Brass", "Cathedral Pipe"}}, {L"Unusual", {"Deep Drone", "Growl", "Hand Wah", "Falling Brass", "Wobble Metal", "Hand Siren"}}, {L"Textures", {"Tape Warmth", "Vinyl Dust", "Grain Cloud", "Tube Glow", "Soft Air", "Analog Drift"}}, {L"Drum & Bass", {"Reese Tear", "Neuro Grind", "Hoover Rasp", "Talking Bass", "Metal Snarl", "Liquid Round", "Foghorn"}}, {L"Voices", {"Choir Aah", "Choir Ooh", "Angel Eeh", "Solo Aah", "Bass Ooh", "Vowel Walk", "Hum", "Breathy Aah"}}};
        const std::string cur = ins.synth.imprint.get().name; std::vector<MenuItem> m; for (auto& q : groups) { MenuItem sub2{0, q.name}; for (const char* n : q.of) for (int i = 0; i < kNumBuiltIns; ++i) if (!std::strcmp(kBuiltIns[i].name, n)) { const bool on = cur == n; sub2.sub.push_back({i + 1, wideText(n), on}); sub2.checked |= on; } m.push_back(sub2); }
        const int r = popup(m, btn[BLibrary]); if (r > 0) useImprint(builtInImprint(r - 1));
    }
    void browse() {
        const std::string f = win->askOpen({"wav", "mp3"}); if (!f.empty()) loadFile(f);
    }
    void loadFile(const std::string& path) {
        close(); go(VMorph); std::vector<uint8_t> d; std::vector<float> m; double rate;
        if (!readFile(path, d, 200 << 20)) { note = L"That file could not be opened."; return; }
        if (!readAudio(d.data(), d.size(), m, rate)) { note = L"That file could not be read. Use a WAV or MP3."; return; }
        source.swap(m); sourceRate = rate; sourceName = stem(path, 40); sourceAt = 0; section();
    }
    // Files longer than 12 seconds are used one section at a time.
    bool longSource() const { return source.size() > sourceRate * 12.5 && !mic; }
    void section() {
        const size_t from = std::min(source.size(), (size_t)(sourceAt * sourceRate)), n = std::min(source.size() - from, (size_t)(sourceRate * 12)); Imprint im;
        if (analyse(source.data() + from, n, sourceRate, sourceName.c_str(), im)) { const bool keep = longSource(); useImprint(im, keep); }
        else { note = L"That part is silent or too short."; dirty(); }
    }
    void shiftSection(int dir) { const float last = std::max(0.f, (float)(source.size() / sourceRate) - 3); sourceAt = std::clamp(sourceAt + dir * 6.f, 0.f, last); section(); }
    void record() {
        if (mic) { stopRecording(true); return; }
        mic = Microphone::start(); note = mic ? L"" : L"No microphone available. Check that one is connected and that your computer lets this app use it."; dirty();
    }
    void stopRecording(bool keep) {
        if (!mic) return;
        mic->stop(); const size_t n = mic->recorded(); std::vector<float> m(n); for (size_t i = 0; i < n; ++i) m[i] = mic->data()[i] / 32768.f;
        mic.reset(); dirty(); if (!keep) return;
        Imprint im; if (analyse(m.data(), n, 44100, "My recording", im)) useImprint(im); else note = L"Nothing was heard. Check the microphone level and try again.";
    }
    void morph(Graphics& g) {
        overlay(g); const int mode = (int)toReal(MMode, shown[MMode]); static const wchar_t* names[] = {L"Off", L"Stab", L"Loop"}; for (int i = 0; i < 3; ++i) button(g, BMOff + i, names[i], mode == i);
        const Imprint im = ins.synth.imprint.get(); const Nature n = natureOf(im); drop(g, BLibrary, wideText(im.name)); button(g, BLoad, L"Load file"); button(g, BRecord, mic ? L"Stop" : L"Record", mic != nullptr);
        text(g, !n.rings ? L"No clear tone in it: colours the synth" : n.restless ? L"Speech or a growl: its tone keeps moving" : n.held ? L"Blown or bowed: sounds while you hold the key" : L"Struck or plucked: rings and dies away", {btn[BRecord].x + 98, btn[BRecord].y, 420, 30}, 14, skin().soft, StringAlignmentNear);
        SolidBrush bk(skin().well); g.FillRectangle(&bk, map.x, map.y, map.w, map.h);
        if (mic) {
            const size_t at = mic->recorded(), all = 44100 * 12; const float sec = at / 44100.f; SolidBrush on(skin().accent);
            for (int i = 0; i < 264; ++i) { const size_t c = (size_t)(i * all / 264); if (c >= at) break; int pk = 0; for (size_t k = c; k < std::min(at, c + all / 264); k += 8) pk = std::max(pk, std::abs((int)mic->data()[k])); const float h = std::max(2.f, map.h * pk / 32768.f); g.FillRectangle(&on, map.x + map.w * i / 264, map.y + (map.h - h) / 2, map.w / 264 - 1, h); }
            wchar_t t[48]; swprintf(t, 48, L"Recording %.1f s of 12 s", sec); text(g, t, {map.x + 10, map.y + 6, 240, 20}, 14, skin().text, StringAlignmentNear);
        } else if (im.frames > 1) {
            if (!heat) { // time runs right, low tones at the bottom
                const int cols = std::min(im.frames, 528); heat.reset(new Bitmap(cols, kBands, PixelFormat32bppARGB));
                for (int x = 0; x < cols; ++x) for (int b = 0; b < kBands; ++b) {
                    const float v = std::clamp((im.level[(size_t)(x * (im.frames - 1) / std::max(1, cols - 1)) * kBands + b] - 70) / 160.f, 0.f, 1.f); const Color* c = skin().heat; auto mix = [&](BYTE lo, BYTE mid, BYTE hi) { return (BYTE)(v < .55f ? lo + (mid - lo) * v / .55f : mid + (hi - mid) * (v - .55f) / .45f); };
                    heat->SetPixel(x, kBands - 1 - b, Color(255, mix(c[0].GetR(), c[1].GetR(), c[2].GetR()), mix(c[0].GetG(), c[1].GetG(), c[2].GetG()), mix(c[0].GetB(), c[1].GetB(), c[2].GetB())));
                }
            }
            g.SetInterpolationMode(InterpolationModeHighQualityBilinear); ImageAttributes ia; ia.SetWrapMode(WrapModeTileFlipXY);
            g.DrawImage(heat.get(), RectF(map.x, map.y, map.w, map.h), 0, 0, (REAL)heat->GetWidth(), (REAL)heat->GetHeight(), UnitPixel, &ia);
            if (mode) { const float x = map.x + map.w * ins.synth.morphPosition(); SolidBrush w(skin().text); g.FillRectangle(&w, x - 1, map.y, 2.f, map.h); }
            wchar_t t[32]; swprintf(t, 32, L"%.1f s", im.frames / kFrameRate); text(g, t, {map.x + map.w - 70, map.y + 4, 62, 18}, 12, skin().text, StringAlignmentFar);
        }
        text(g, L"High", {map.x - 46, map.y, 40, 18}, 12, skin().soft, StringAlignmentFar); text(g, L"Low", {map.x - 46, map.y + map.h - 18, 40, 18}, 12, skin().soft, StringAlignmentFar);
        text(g, L"Synth", {ed.x + 18, 318, 130, 28}, 17, skin().text, StringAlignmentFar, FontStyleBold); text(g, wideText(im.name), {ed.x + 944, 318, 140, 28}, 17, skin().text, StringAlignmentNear, FontStyleBold);
        text(g, L"Turn it into", {ed.x + 18, btn[BRole1].y, 130, 32}, 14, skin().soft, StringAlignmentFar); for (int i = 0; i < kNumRoles; ++i) button(g, BRole1 + i, busy == BRole1 + i ? L"Listening..." : wideText(kRoles[i]).c_str(), busy == BRole1 + i);
        std::wstring line = note; float tx = ed.x + 18, ty = ed.y + ed.h - 80;
        if (longSource()) { button(g, BEarlier, L"Earlier"); button(g, BLater, L"Later"); const int a = (int)sourceAt, total = (int)(source.size() / sourceRate), b = std::min(total, a + 12); if (line.empty()) { wchar_t t[80]; swprintf(t, 80, L"Using %d:%02d to %d:%02d of %d:%02d", a / 60, a % 60, b / 60, b % 60, total / 60, total % 60); line = t; } }
        if (!line.empty()) text(g, line, {tx, ty, 500, 34}, 14, note.empty() ? skin().soft : skin().accent, StringAlignmentNear);
        else { text(g, L"Slide from the synth towards the recording, or let one click", {tx, ty + 4, 500, 20}, 14, skin().soft, StringAlignmentNear); text(g, L"build a finished sound around it. Any WAV or MP3 will do:", {tx, ty + 24, 500, 20}, 14, skin().soft, StringAlignmentNear); text(g, L"drop one on the window, or record up to 12 seconds.", {tx, ty + 44, 500, 20}, 14, skin().soft, StringAlignmentNear); }
    }
    void fader(Graphics& g, const Ctl& c, bool hot) { // the long Morph slider
        const Box& b = c.b; const float v = shown[c.p], x0 = b.x + 14, w = b.w - 28, cy = b.y + b.h / 2, x = x0 + w * v; const bool on = shown[MMode] > .25f; LinearGradientBrush way(PointF(x0, 0), PointF(x0 + w, 0), skin().level, skin().accent); SolidBrush idle2(skin().track), well(skin().well);
        g.FillRectangle(&well, x0 - 4, cy - 8, w + 8, 16.f); if (on) g.FillRectangle(&way, x0, cy - 4, w, 8.f); else g.FillRectangle(&idle2, x0, cy - 4, w, 8.f); Pen tick(skin().line, 1); for (int k = 0; k <= 10; ++k) g.DrawLine(&tick, x0 + w * k / 10, cy + 12, x0 + w * k / 10, cy + (k % 5 ? 16.f : 20.f));
        PointF q[5] = {PointF(x - 14, cy - 19), PointF(x + 14, cy - 19), PointF(x + 14, cy + 8), PointF(x, cy + 19), PointF(x - 14, cy + 8)}; LinearGradientBrush cap(PointF(0, cy - 20), PointF(0, cy + 20), hot ? skin().rimHot : skin().rimA, skin().rimB); g.FillPolygon(&cap, q, 5);
        wchar_t t[8]; swprintf(t, 8, L"%d", (int)std::lround(v * 100)); text(g, t, {x - 16, cy - 18, 32, 24}, 13, Color(255, 12, 24, 64), StringAlignmentCenter, FontStyleBold);
    }

    void close() { stopRecording(false); ins.synth.compressor().solo = -1; controls::state().teach = -1; if (win) win->searchEnd(); editing = tab; relayout(); if (win && editing == VSeq && chopPage) chopSearch(); else if (editing == VBrowse) homeSearch(); }
    void go(int view) { // to another tab
        if (tab == VBrowse && view != VBrowse) { browsed = false; hearStop(); } close(); tab = editing = view; relayout();
        if (editing == VSeq && chopPage) chopSearch(); else if (editing == VBrowse) homeOpen(); else if (win) win->searchEnd();
    }
    void press(int b) {
        switch (b) {
            case BPrev: if (!stepFound(-1)) stepMenu(-1); break;
            case BNext: if (!stepFound(1)) stepMenu(1); break;
            case BName: case BHome: if (editing == VBrowse) { pick = rowNow(); showPick(); dirty(); } else go(VBrowse); break;
            case BRecent: bf.recent = !bf.recent; nearTo = -1; refilter(); top = 0; showPick(); break;
            case BHear: hearAll = !hearAll; if (hearAll) hear(); else hearStop(); break;
            case BLikeThis: { const int r = rowOf(); if (r < 0) { say(L"Save the sound as a preset first: More like this starts from a preset"); break; } const Tags& t = rows[r].tags; const std::string q = bf.query; bf = BrowseFilter(); coll = 0;
                              if (!q.empty()) homeSearch(); if (t.role >= 0) bf.roles = 1u << t.role; if (t.like >= 0) bf.likes = 1u << t.like; nearTo = r; refilter(); top = 0; showPick(); break; } // its role and kind light up, the closest come first
            case BQuick: presetMenu(); break;
            case BColl: { std::vector<MenuItem> m{{1, L"All collections", coll == 0}, MenuItem::line(), {2, L"Factory", coll == 1}, {3, wideText(kMine), coll == 2}}; if (colls.size() > 3) m.push_back(MenuItem::line()); for (size_t i = 3; i < colls.size(); ++i) m.push_back({(int)i + 1, wideText(colls[i].c_str()), coll == (int)i});
                          const int r = popup(m, btn[BColl]); if (r > 0) { coll = r - 1; refilter(); top = 0; showPick(); } break; }
            case BPlayed: { const int r = menuAt(btn[BPlayed], {L"Played and sequences", L"Played only", L"Sequences only"}, bf.played); if (r >= 0) { bf.played = r; refilter(); top = 0; showPick(); } break; }
            case BFavs: bf.favourites = !bf.favourites; refilter(); top = 0; showPick(); break;
            case BShowAll: { const bool typed = !bf.query.empty(); bf = BrowseFilter(); coll = 0; nearTo = -1; if (typed) homeSearch(); refilter(); top = 0; showPick(); break; }
            case BSave: savePreset(); break;
            case BUndoAll: travel(past, future); break;
            case BRedo: travel(future, past); break;
            case BSettings: settings(); break;
            case BModeSeq: case BModeArp: { const bool was = chopPage; chopPage = false; previewStop(); if (cs.on) { cs.on = 0; pushChops(); } once(SeqMode, b == BModeArp ? 1.f : 0.f); if (was) { win->searchEnd(); relayout(); } else reorder(); break; }
            case BModeChop: chopPage = true; if (!cs.on) { cs.on = 1; pushChops(); } relayout(); chopSearch(); break;
            case BChopGenre: case BChopSub: case BChopRole: chopFilterMenu(b); break;
            case BChopFav: chopFavOnly = !chopFavOnly; cs.page = 0; chopRefilter(); dirty(); break;
            case BChopUp: case BChopDown: cs.page = std::clamp(cs.page + (b == BChopUp ? -kChRows : kChRows), 0, std::max(0, (int)chopFound.size() - kChRows)); dirty(); break;
            case BChopPrev: case BChopNext: chopStep(b == BChopNext ? 1 : -1); break;
            case BFlairOn: cs.flair = !cs.flair; pushChops(); break;
            case BFlairRoll: cs.seed = (int32_t)(platform::ticks() * 2654435761u >> 1) | 1; cs.flair = 1; pushChops(); say(L"Flair rolled again: the passes change in new ways"); break;
            case BChopMidi: saveChopMidi(); break;
            case BChopPlay: deck(Synth::kDeckPlay); break;
            case BChopPause: deck(Synth::kDeckPause); break;
            case BChopStop: deck(Synth::kDeckStop); break;
            case BChopRoll: { const auto ev = chopNotes(cs, chopRootPc(), -1, cs.flair ? 4 : 1); if (host.toPianoRoll(ev)) { cs.on = 0; pushChops(); say(L"The phrase is in the piano roll. Axechops is off, so the notes play as written"); } else say(L"The piano roll did not take the notes"); break; } // left on, every note there would start a phrase of its own
            case BSeqClear: snapshot(); for (int i = 0; i < kSeqSteps; ++i) ins.synth.setStep(i, Step{}); host.stateChanged(); break;
            case BSynth: go(VSynth); break;
            case BSeq: go(VSeq); break;
            case BMorph: go(VMorph); note.clear(); break;
            case BFx: go(VFx); break;
            case BKind: { std::vector<std::wstring> v; for (auto* c : kCategories) v.push_back(wideText(c)); const int r = menuAt(btn[b], v, kind); if (r >= 0) kind = r; break; }
            case BNature: { std::vector<std::wstring> v; for (auto* c : kCharacters) v.push_back(wideText(c)); const int r = menuAt(btn[b], v, nature); if (r >= 0) nature = r; break; }
            case BHeld: heldNotes = !heldNotes; break;
            case BNew: { const int k = kind, n = nature; const bool seq = !heldNotes; make([k, n, seq](Instrument& i, uint32_t seed) { breed(i, k, seq, n, seed); }, b); break; }
            case BVary: make([](Instrument& i, uint32_t seed) { vary(i, guessKind(i), seed); }, b); break;
            case BPolish: make([](Instrument& i, uint32_t) { polish(i, guessKind(i)); }, b); break;
            case BEqReset: resetPoint(eqPick); break;
            case BLfo1: case BLfo2: case BLfo3: lfoTab = b - BLfo1; relayout(); break;
            case BUni1: case BUni2: case BUni3: close(); editing = VUnison; relayout(); break;
            case BComp: close(); editing = VComp; relayout(); break;
            case BStyles: styles(); break;
            case BSolo1: case BSolo2: case BSolo3: { auto& solo = ins.synth.compressor().solo; solo = solo == b - BSolo1 ? -1 : b - BSolo1; break; }
            case BRun: if (editing == VSeq && chopPage) { cs.on = !cs.on; if (!cs.on) previewStop(); pushChops(); } else once(SeqOn, ins.synth.get(SeqOn) > .5f ? 0.f : 1.f); break;
            case BMOff: case BMStab: case BMLoop: once(MMode, (b - BMOff) / 2.f); break;
            case BRole1: case BRole1 + 1: case BRole1 + 2: case BRole1 + 3: case BRole1 + 4: case BRole6: { kind = kRoleKind[b - BRole1]; heldNotes = true; const int r = b - BRole1; make([r](Instrument& i, uint32_t) { turnInto(i, r); }, b); break; }
            case BLibrary: imprintMenu(); break;
            case BLoad: browse(); break;
            case BRecord: record(); break;
            case BEarlier: shiftSection(-1); break;
            case BLater: shiftSection(1); break;
            case BEdit1: case BEdit2: case BEdit3: if (b == BEdit1 && model()) waveMenu(0, btn[BEdit1]); else openEditor(b - BEdit1); break;
            case BOsc1: case BOsc2: case BOsc3: openEditor(b - BOsc1); break;
            case BShape: harm = false; break;
            case BHarm: harm = true; spectrumOf(); break;
            case BClose: close(); break;
            case BUndo: travel(past, future); break;
            case BSmooth: { snapshot(); for (int k = 0; k < 4; ++k) { Wave w = wave; for (int i = 0; i < kPoints; ++i) wave[i] = .25f * w[(i + kPoints - 1) % kPoints] + .5f * w[i] + .25f * w[(i + 1) % kPoints]; } commit(); host.stateChanged(); break; }
            case BNorm: { snapshot(); float lo = 9, hi = -9; for (float v : wave) { lo = std::min(lo, v); hi = std::max(hi, v); } const float mid = (lo + hi) / 2, half = (hi - lo) / 2; if (half > 1e-4f) for (float& v : wave) v = (v - mid) / half; commit(); host.stateChanged(); break; }
            case BPick: pickController(popup(controllerMenu().sub, btn[BPick])); break;
            case BMap: mapKnobs(!ins.knobs); break;
            case BCPrev: case BCNext: { auto& k = controls::state(); const int which = b == BCNext, t = controls::TeachPrevious + which; k.taught = -1; if (k.teach == t) { k.teach = -1; controls::button(which, -1); } else k.teach = t; dirty(); break; } // a second click while it waits takes the button away
            case BFlip: { snapshot(); for (float& v : wave) v = -v; commit(); host.stateChanged(); break; }
            case BWLoad: waveFiles(); break;
            case BWSave: saveWave(); break;
            case BKeys: showKeys(!kbShown); break;
            case BOctDown: case BOctUp: kbBase = std::clamp(kbBase + (b == BOctUp ? 12 : -12), 0, kTopBase); platform::remember("Keyboard octave", kbBase); break;
            case BTap: tap(); break;
            default: if (b >= BSine && b <= BSuper) { snapshot(); wave = makeShape((Shape)(b - BSine)); commit(); host.stateChanged(); }
        }
        dirty();
    }

    // ---------- waveform editor ----------
    static Wave builtIn(const Synth& s, int osc) {
        const OscParams& q = kOsc[osc]; const int w = (int)toReal(q.wave, s.get(q.wave));
        if (w == (osc ? kDrawn2 : kDrawn1)) return s.waves[osc].get();
        if (w == 0) return makeShape(Shape::Saw);
        if (w == 1) return makeShape(Shape::Square, osc ? toReal(q.pw, s.get(q.pw)) / 100 : .5f);
        return makeShape(w == 2 ? Shape::Triangle : Shape::Sine);
    }
    void openEditor(int osc) {
        close(); auto& slot = ins.synth.waves[osc];
        if (!slot.edited || toReal(kOsc[osc].wave, ins.synth.get(kOsc[osc].wave)) != (osc ? kDrawn2 : kDrawn1)) snapshot();
        if (!slot.edited) slot.set(builtIn(ins.synth, osc)); // first visit: start from the sound they hear
        const int p = kOsc[osc].wave;
        if (toReal(p, ins.synth.get(p)) != (osc ? kDrawn2 : kDrawn1)) bare(p, 1);
        editing = osc; relayout(); wave = slot.get(); spectrumOf(); host.stateChanged();
    }
    void commit() { ins.synth.waves[editing].set(wave); spectrumOf(); dirty(); }
    void draw(float x, float y, bool shift) {
        if (harm) {
            const int from = barAt(lastX), to = barAt(x);
            for (int k = std::min(from, to); k <= std::max(from, to); ++k) {
                const float yy = from == to ? y : lastY + (y - lastY) * (k - from) / (float)(to - from);
                float a = std::clamp((plot.y + plot.h - yy) / plot.h, 0.f, 1.f); a = a < .015f ? 0 : a * a * 1.28f;
                auto& c = spec[k + 1]; const double m = std::abs(c);
                c = m > 1e-5 ? c * (a / m) : std::complex<double>(0, -a); // new partials start in sine phase
            }
            std::vector<std::complex<double>> s(kPoints); for (int k = 1; k < kPoints / 2; ++k) { s[k] = spec[k] * (kPoints / 2.); s[kPoints - k] = std::conj(s[k]); }
            fft(s, true); for (int i = 0; i < kPoints; ++i) wave[i] = std::clamp((float)s[i].real(), -1.f, 1.f);
            ins.synth.waves[editing].set(wave); dirty();
        } else {
            float x0 = lastX, y0 = lastY;
            if (shift) { wave = base; x0 = anchorX; y0 = anchorY; }
            auto val = [&](float yy) { return std::clamp(1 - 2 * (yy - plot.y) / plot.h, -1.f, 1.f); };
            auto idx = [&](float xx) { return std::clamp((int)((xx - plot.x) / plot.w * kPoints), 0, kPoints - 1); };
            int a = idx(x0), b = idx(x); float va = val(y0), vb = val(y); if (a > b) { std::swap(a, b); std::swap(va, vb); }
            for (int i = a; i <= b; ++i) wave[i] = a == b ? val(y) : va + (vb - va) * (i - a) / (float)(b - a);
            commit();
        }
        lastX = x; lastY = y;
    }
    int barAt(float x) const { return std::clamp((int)((x - plot.x) / plot.w * kBars), 0, kBars - 1); }
    void spectrumOf() {
        std::vector<std::complex<double>> s(kPoints); for (int i = 0; i < kPoints; ++i) s[i] = wave[i];
        fft(s, false); spec.assign(kPoints / 2, 0); for (int k = 1; k < kPoints / 2; ++k) spec[k] = s[k] * (2. / kPoints);
    }

    // ---------- drawing ----------
    void pickFont() {
        for (int i = 0; platform::kFonts[i]; ++i) { family.reset(new FontFamily(platform::kFonts[i])); if (family->IsAvailable()) return; }
        family.reset(FontFamily::GenericSansSerif()->Clone());
    }
    void text(Graphics& g, const std::wstring& s, const Box& b, float size, Color c, StringAlignment al = StringAlignmentCenter, int style = FontStyleRegular) {
        if (!inDamage(b)) return;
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
    // a plate with one corner swept away by a blade curve
    static void plate(GraphicsPath& p, const Box& b, float cut) {
        p.AddLine(b.x, b.y, b.x + b.w - cut * 1.6f, b.y);
        p.AddBezier(b.x + b.w - cut * 1.6f, b.y, b.x + b.w - cut * .7f, b.y + cut * .1f, b.x + b.w - cut * .1f, b.y + cut * .5f, b.x + b.w, b.y + cut * 1.3f);
        p.AddLine(b.x + b.w, b.y + cut * 1.3f, b.x + b.w, b.y + b.h); p.AddLine(b.x + b.w, b.y + b.h, b.x, b.y + b.h); p.CloseFigure();
    }
    static void teeth(GraphicsPath& p, float x, float y, float w, int n, float h) { // leaning saw teeth along a line
        const float s = w / n; std::vector<PointF> v; v.push_back(PointF(x, y));
        for (int i = 0; i < n; ++i) { v.push_back(PointF(x + s * i + s * .82f, y + h)); v.push_back(PointF(x + s * (i + 1), y)); }
        p.AddPolygon(v.data(), (int)v.size());
    }

    void background(Graphics& g) {
        LinearGradientBrush bg(PointF(0, 0), PointF(0, H), skin().top, skin().bottom); g.FillRectangle(&bg, 0, 0, W, H);
        // two long cutting edges sweeping through the panel
        for (int i = 0; i < 2; ++i) {
            GraphicsPath p; const float o = i * 330.f;
            p.AddBezier(PointF(250 + o, H), PointF(420 + o, 470), PointF(650 + o, 250), PointF(1010 + o, 60));
            p.AddBezier(PointF(1010 + o, 60), PointF(740 + o, 290), PointF(560 + o, 480), PointF(470 + o, H)); p.CloseFigure();
            LinearGradientBrush b(PointF(250 + o, H), PointF(1010 + o, 60), skin().beamA, skin().beamB); g.FillPath(&b, &p);
        }
        // header: steel-edged blade with orange teeth
        GraphicsPath head; head.AddLine(0, 0, W, 0); head.AddLine(W, 0, W, 58);
        head.AddBezier(PointF(W, 58), PointF(840, 82), PointF(330, 84), PointF(0, 72)); head.CloseFigure();
        LinearGradientBrush hb(PointF(0, 0), PointF(0, 80), skin().headA, skin().headB); g.FillPath(&hb, &head);
        Pen edge(skin().edge, 2.4f); g.DrawBezier(&edge, PointF(W, 58), PointF(840, 82), PointF(330, 84), PointF(0, 72));
        Pen glint(Color(120, 245, 126, 32), 1.2f); g.DrawBezier(&glint, PointF(W, 61), PointF(840, 85), PointF(330, 87), PointF(0, 75));
        wordmark(g);
        for (auto& s : secs) {
            if (s.view != VStrip && s.view != tab) continue; GraphicsPath p; plate(p, s.b, 16); SolidBrush f(skin().plate); g.FillPath(&f, &p);
            Pen o(skin().plateLine, 1); g.DrawPath(&o, &p);
        }
        if (tab == VSynth) { SolidBrush w(skin().well); for (auto& b : waveBox) g.FillRectangle(&w, b.x, b.y, b.w, b.h); }
        if (kbShown) { LinearGradientBrush kb(PointF(0, H), PointF(0, H + KB), skin().headB, skin().headA); g.FillRectangle(&kb, 0, H, W, KB); Pen e(skin().edge, 2); g.DrawLine(&e, 0.f, H + 1.f, (float)W, H + 1.f); } // the keyboard's own steel plate
    }
#ifdef _WIN32
    void wordmark(Graphics& g) { // plain heavy lettering; the only ornament is a row of saw teeth under SAW
        GraphicsPath a, b; StringFormat sf(StringFormat::GenericTypographic());
        const int st = family->IsStyleAvailable(FontStyleBold) ? FontStyleBold : FontStyleRegular;
        a.AddString(L"Tappar", -1, family.get(), st, 42, PointF(0, 0), &sf); RectF ra; a.GetBounds(&ra);
        b.AddString(L"SAW", -1, family.get(), st, 42, PointF(0, 0), &sf); RectF rb; b.GetBounds(&rb);
        const float baseY = 14; float capA = rb.Height;
        Matrix ma(1, 0, -.16f, 1, 24 - ra.X + 8, baseY - rb.Y), mb(1, 0, -.16f, 1, 24 + ra.Width + 8 + 5 - rb.X, baseY - rb.Y);
        a.Transform(&ma); b.Transform(&mb); SolidBrush wh(skin().logo), orr(skin().accent); g.FillPath(&wh, &a); g.FillPath(&orr, &b);
        RectF r; b.GetBounds(&r); GraphicsPath t; teeth(t, r.X - 2, baseY + capA + 3, r.Width + 2, 9, 7); g.FillPath(&orr, &t);
    }
#else
    void wordmark(Graphics& g) { // leaning capitals through a sheared drawing state
        NSFont* f = family->make(42, true); if (!f) f = [NSFont boldSystemFontOfSize:42];
        NSString* a = @"Tappar"; NSString* b = @"SAW"; [NSGraphicsContext saveGraphicsState];
        NSDictionary* white = [NSDictionary dictionaryWithObjectsAndKeys:f, NSFontAttributeName, skin().logo.ns(), NSForegroundColorAttributeName, nil]; NSDictionary* orange = [NSDictionary dictionaryWithObjectsAndKeys:f, NSFontAttributeName, skin().accent.ns(), NSForegroundColorAttributeName, nil];
        const float w1 = [a sizeWithAttributes:white].width, w2 = [b sizeWithAttributes:orange].width, cap = [f capHeight] > 0 ? [f capHeight] : 30, top = 14 + cap - [f ascender], fit = std::min(1.f, 232 / (w1 + w2));
        NSAffineTransform* t = [NSAffineTransform transform]; NSAffineTransformStruct m = {fit, 0, -.16, 1, 34, 0}; [t setTransformStruct:m]; [t concat];
        [a drawAtPoint:NSMakePoint(0, top) withAttributes:white]; [b drawAtPoint:NSMakePoint(w1 + 3, top) withAttributes:orange]; [NSGraphicsContext restoreGraphicsState];
        const float x = 34 + (w1 + 3) * fit - .16f * (14 + cap); GraphicsPath p; teeth(p, x, 14 + cap + 3, w2 * fit + 2, 9, 7); SolidBrush o(skin().accent); g.FillPath(&o, &p);
    }
#endif

    void knobDraw(Graphics& g, float cx, float cy, float r, float v, bool bipolar, bool hot) {
        const float a0 = 135, sweep = 270; Pen track(skin().track, r * .17f); g.DrawArc(&track, cx - r, cy - r, 2 * r, 2 * r, a0, sweep);
        const float from = bipolar ? .5f : 0; Pen val(skin().accent, r * .17f);
        if (std::fabs(v - from) > .003f) g.DrawArc(&val, cx - r, cy - r, 2 * r, 2 * r, a0 + sweep * std::min(v, from), sweep * std::fabs(v - from));
        const float q = r * .76f;
        LinearGradientBrush rim(PointF(cx - q, cy - q - 1), PointF(cx + q, cy + q + 1), hot ? skin().rimHot : skin().rimA, skin().rimB); g.FillEllipse(&rim, cx - q, cy - q, 2 * q, 2 * q);
        const float c = q * .84f; LinearGradientBrush cap(PointF(cx, cy - c - 1), PointF(cx, cy + c + 1), skin().capA, skin().capB); g.FillEllipse(&cap, cx - c, cy - c, 2 * c, 2 * c);
        const float an = (a0 + sweep * v) * 3.14159265f / 180, co = std::cos(an), si = std::sin(an); // wedge pointer, sharp end outwards
        PointF w[3] = {PointF(cx + co * q * .97f, cy + si * q * .97f), PointF(cx + co * q * .28f - si * r * .12f, cy + si * q * .28f + co * r * .12f), PointF(cx + co * q * .28f + si * r * .12f, cy + si * q * .28f - co * r * .12f)};
        SolidBrush wb(skin().pointer); g.FillPolygon(&wb, w, 3);
    }
    Box selectBox(const Ctl& c) const { return c.b.h < 30 ? c.b : Box{c.b.x + (c.b.w < 60 ? 1 : 8), c.b.y + (c.b.h > 70 ? 14 : c.b.h < 60 ? 6 : 12), c.b.w - (c.b.w < 60 ? 3 : 16), 24}; }
    void selector(Graphics& g, const Ctl& c, bool hot) {
        char t[40]; formatValue(c.p, shown[c.p], t, sizeof t); const Box b = selectBox(c); const bool narrow = b.w < 70; std::wstring word = wideText(t);
        if (c.p == BassMono) { const bool on = shown[c.p] > .5f; SolidBrush f(on ? skin().accent : hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h); text(g, c.label, b, 11.5f, on ? skin().onAccent : skin().text, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular); return; } // a switch that carries its own name
 for (int o = 0; o < kOscs; ++o) if (c.p == kOsc[o].wave) word = o == 0 && model() ? wideText(kInstruments[model()]) : superSaw(o) ? L"Super Saw" : waveName(o, (int)toReal(c.p, shown[c.p]));
        if (c.p == FDriveType) word += L" drive";
        SolidBrush f(hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, word, narrow ? Box{b.x - 4, b.y, b.w + 8, b.h} : Box{b.x + 9, b.y, b.w - 22, b.h}, std::clamp((narrow ? b.w - 2 : b.w - 29) / (.52f * word.size()), 9.5f, 13.f), skin().text, narrow ? StringAlignmentCenter : StringAlignmentNear);
        if (!narrow) { PointF v[3] = {PointF(b.x + b.w - 15, b.y + 10), PointF(b.x + b.w - 7, b.y + 10), PointF(b.x + b.w - 11, b.y + 15)}; SolidBrush ob(skin().accent); g.FillPolygon(&ob, v, 3); }
    }
    bool idle(int p) const { return p == DlFree ? toReal(DlTime, shown[DlTime]) != kFreeTime : p == DlRes ? shown[DlFilter] <= 0 : p == SeqKeys || p == SeqFit ? shown[VMode] < .25f : p == MBody || p == MStrike || p == MGrain || p == MSpeed || p == MShift || p == MSmooth ? shown[MMode] < .25f : p == L2Amt || p == L2Amt2 || p == L3Amt || p == L3Amt2 ? shown[p - 1] <= 0 : false; }
    void control(Graphics& g, int i) {
        const Ctl& c = ctls[i]; const float v = shown[c.p]; const bool hot = drag == i || hover == i; const Box& b = c.b; if (!inDamage(b)) return;
        char t[40]; formatValue(c.p, v, t, sizeof t);
        if (c.t == Ruler) return; // drawn with the steps
        struct Veil { Graphics& g; const Box& b; bool on; ~Veil() { if (on) { const Color o = skin().overlay; SolidBrush dim(Color(140, o.GetR(), o.GetG(), o.GetB())); g.FillRectangle(&dim, b.x, b.y, b.w, b.h); } } } veil{g, b, (idle(c.p) || (c.p == LFilter && c.b.x > 850 && shown[FLfo] > 0) || (c.view == VFx && c.p >= ELoCut && c.p <= EHiCut && shown[EOn] < .5f)) && !hot}; // no use at the moment
        const bool synced = (c.p == LRate && shown[LSync] > 0) || (c.p == L2Rate && shown[L2Sync] > 0) || (c.p == L3Rate && shown[L3Sync] > 0); const std::wstring label = synced ? L"Synced" : hot && c.t != Select ? wideText(t) : c.label ? c.label : wideText(kParams[c.p].label); const Color lc = hot ? skin().text : skin().soft;
        const bool bip = kParams[c.p].kind == Kind::Bipolar || c.p == O2Semi || c.p == O2Fine || c.p == O3Semi || c.p == O3Fine || c.p == PEnv || c.p == MShift || c.p == ELoG || c.p == E1G || c.p == E2G || c.p == EHiG;
        if (c.t == Split) return; if (c.t == Fader) { fader(g, c, hot); return; }
        if (c.t == Mini) { // name, a bar, the value; an effect at zero says Off
            const Box r = miniBar(c); const float cy = b.y + b.h / 2; text(g, c.label ? c.label : wideText(kParams[c.p].label), {b.x, b.y, 76, b.h}, 13, hot ? skin().text : skin().soft, StringAlignmentNear);
            SolidBrush tr(skin().track), on(skin().accent); g.FillRectangle(&tr, r.x, cy - 3, r.w, 6.f); if (v > 0) g.FillRectangle(&on, r.x, cy - 3, r.w * v, 6.f);
            if (hot || v > 0) { LinearGradientBrush cap(PointF(0, cy - 7), PointF(0, cy + 7), hot ? skin().rimHot : skin().rimA, skin().rimB); g.FillRectangle(&cap, r.x + r.w * v - 3, cy - 7, 6.f, 14.f); }
            text(g, v > 0 ? wideText(t) : std::wstring(L"Off"), {b.x + b.w - 42, b.y, 42, b.h}, 12, v > 0 ? skin().text : skin().off, StringAlignmentFar); return;
        }
        if (c.t == Select) { selector(g, c, hot); if (b.h > 30) text(g, label, {b.x - 7, b.y + b.h - 20, b.w + 14, 18}, c.p == BassMono ? 12.f : 13.f, lc); }
        else if (c.t == Big) { knobDraw(g, b.x + b.w / 2, b.y + 58, 48, v, false, hot); text(g, label, {b.x, b.y + b.h - 22, b.w, 20}, 15, lc); }
        else if (c.t == Knob) { const float r = b.h > 90 ? 28.f : b.w < 60 ? 18.f : b.w >= 73 && b.h >= 70 ? 22.f : 20.f; knobDraw(g, b.x + b.w / 2, b.y + b.h - 22 - r, r, v, bip, hot); { const bool tight = (b.w < 50 && label.size() > 7) || (b.w < 60 && label.size() > 8); text(g, label, {b.x - (tight ? 8 : 4), b.y + b.h - 20, b.w + (tight ? 16 : 8), 18}, tight ? (b.w < 50 ? 11.f : 11.5f) : b.w < 50 ? 12.f : 13.f, lc); } /* long instrument knob names such as Resonance (1.11) */ }
        else {
            const float cx = b.x + b.w / 2, top = b.y + 10, len = b.h - 48; SolidBrush tr(skin().track), on(skin().accent); g.FillRectangle(&tr, cx - 2.5f, top, 5.f, len); const float y = top + len * (1 - v); g.FillRectangle(&on, cx - 2.5f, y, 5.f, top + len - y);
            PointF w[5] = {PointF(cx - 13, y - 7), PointF(cx + 8, y - 7), PointF(cx + 15, y), PointF(cx + 8, y + 7), PointF(cx - 13, y + 7)}; // cap with a ground edge
            LinearGradientBrush cap(PointF(0, y - 8), PointF(0, y + 8), hot ? skin().rimHot : skin().rimA, skin().rimB); g.FillPolygon(&cap, w, 5); Pen l(skin().capB, 1.6f); g.DrawLine(&l, cx - 10, y, cx + 7, y);
            text(g, label, {b.x - 4, b.y + b.h - 20, b.w + 8, 18}, hot ? 12.f : 14.f, lc);
        }
    }
    // A small line picture of the instrument's family where Osc 1's wave is drawn (1.11): keys, strings, a bell or a tube.
    void insPicture(Graphics& g, int fam, const Box& b) {
        Pen p(skin().accent, 2); SolidBrush f(skin().accent); const float x = b.x, y = b.y, w = b.w, h = b.h, cx = x + w / 2;
        if (fam == FamEPiano || fam == FamPiano) {
            const float kx = x + 12, ky = y + 40, kw = (w - 24) / 7, kh = h - 54; for (int i = 0; i < 7; ++i) g.DrawRectangle(&p, kx + kw * i, ky, kw, kh);
            for (int i : {0, 1, 3, 4, 5}) g.FillRectangle(&f, kx + kw * (i + 1) - kw * .3f, ky, kw * .6f, kh * .58f);
            if (fam == FamEPiano) { PointF v[17]; for (int i = 0; i < 17; ++i) v[i] = PointF(kx + (w - 24) * i / 16.f, y + 22 - 8 * std::sin(i * .785398f)); g.DrawLines(&p, v, 17); } // the tine's ring
            else g.DrawBezier(&p, PointF(kx, ky - 6), PointF(kx + 10, y + 10), PointF(kx + w - 34, y + 12), PointF(kx + w - 24, ky - 6)); // the lid
        } else if (fam == FamGuitar) { // a guitar from the front: the body's two bouts, the sound hole, the neck and its strings (1.12)
            const float bx = x + 10, by = y + h / 2; g.DrawEllipse(&p, bx, by - 26, 34.f, 52.f); g.DrawEllipse(&p, bx + 24, by - 20, 28.f, 40.f); g.FillEllipse(&f, bx + 30, by - 7, 14.f, 14.f);
            g.DrawLine(&p, bx + 52, by - 6, x + w - 8, by - 9); g.DrawLine(&p, bx + 52, by + 6, x + w - 8, by + 9); Pen t(skin().accent, 1); for (int i = -2; i <= 2; ++i) g.DrawLine(&t, bx + 6, by + i * 3.f, x + w - 8, by + i * 3.6f);
        } else if (fam == FamPluck || fam == FamBowed) {
            for (int i = 0; i < 4; ++i) { const float sx = x + 22 + (w - 44) * i / 3.f; if (fam == FamPluck && i == 1) g.DrawBezier(&p, PointF(sx, y + 12), PointF(sx + 9, y + 40), PointF(sx + 9, y + 58), PointF(sx, y + h - 12)); else g.DrawLine(&p, sx, y + 12, sx, y + h - 12); }
            if (fam == FamBowed) { Pen bow(skin().text, 2); g.DrawLine(&bow, x + 8, y + 64, x + w - 8, y + 44); g.DrawLine(&bow, x + 8, y + 70, x + w - 8, y + 50); }
            else g.FillEllipse(&f, cx - 7, y + h - 30, 14.f, 14.f);
        } else if (fam == FamBrass) {
            const float cy = y + h / 2; g.DrawLine(&p, x + 10, cy, x + 40, cy); g.DrawRectangle(&p, x + 8, cy - 4, 6.f, 8.f);
            g.DrawBezier(&p, PointF(x + 40, cy - 3), PointF(x + 62, cy - 4), PointF(x + 72, cy - 14), PointF(x + w - 10, cy - 26)); g.DrawBezier(&p, PointF(x + 40, cy + 3), PointF(x + 62, cy + 4), PointF(x + 72, cy + 14), PointF(x + w - 10, cy + 26));
            g.DrawLine(&p, x + w - 10, cy - 26, x + w - 10, cy + 26);
        } else if (fam == FamWind) {
            g.DrawLine(&p, x + 22, y + h - 14, x + w - 26, y + 14); g.DrawLine(&p, x + 30, y + h - 10, x + w - 18, y + 18);
            for (int i = 0; i < 5; ++i) { const float u = .2f + .15f * i; g.FillEllipse(&f, x + 26 + (w - 48) * u - 3, y + h - 12 - (h - 28) * u - 3, 7.f, 7.f); }
        }
    }
    void curve(Graphics& g, const Wave& w, const Box& b, float thick) {
        std::vector<PointF> v; const int step = b.w < 300 ? 4 : 1;
        for (int i = 0; i < kPoints; i += step) v.push_back(PointF(b.x + b.w * (i + .5f) / kPoints, b.y + b.h * (.5f - .5f * w[i] * .94f)));
        std::vector<PointF> f = v; f.push_back(PointF(b.x + b.w, b.y + b.h / 2)); f.push_back(PointF(b.x, b.y + b.h / 2));
        SolidBrush fb(Color(50, 245, 126, 32)); g.FillPolygon(&fb, f.data(), (int)f.size()); Pen p(skin().accent, thick); p.SetLineJoin(LineJoinRound); g.DrawLines(&p, v.data(), (int)v.size());
    }
    void button(Graphics& g, int i, const wchar_t* t, bool on = false, bool enabled = true) {
        const Box& b = btn[i]; const bool hot = hover == 1000 + i && enabled; if (!inDamage(b)) return;
        SolidBrush f(on ? skin().accent : hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(on ? skin().accent : skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, t, b, 14, on ? skin().onAccent : enabled ? skin().text : skin().off, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
    }
    void turnArrow(Graphics& g, int b, bool back, bool enabled) { // Undo and Redo (1.11): an arch with its head where the step goes
        button(g, b, L"", false, enabled); const Box& q = btn[b]; if (!inDamage(q)) return; const float cx = q.x + q.w / 2, cy = q.y + q.h / 2 + 3, r = 7; const Color c = enabled ? skin().text : skin().off;
        Pen p(c, 1.8f); g.DrawArc(&p, cx - r, cy - r, 2 * r, 2 * r, 180.f, 180.f); const float hx = back ? cx - r : cx + r; SolidBrush h(c); PointF v[3] = {PointF(hx - 4.5f, cy - 1), PointF(hx + 4.5f, cy - 1), PointF(hx, cy + 5)}; g.FillPolygon(&h, v, 3);
    }
    void editor(Graphics& g) {
        GraphicsPath p; plate(p, ed, 22); SolidBrush f(skin().overlay); g.FillPath(&f, &p); Pen o(skin().edge, 1.6f); g.DrawPath(&o, &p);
        button(g, BOsc1, L"OSC 1", editing == 0); button(g, BOsc2, L"OSC 2", editing == 1); button(g, BOsc3, L"OSC 3", editing == 2); button(g, BShape, L"Shape", !harm); button(g, BHarm, L"Harmonics", harm);
        button(g, BUndo, L"Undo", false, !past.empty()); button(g, BClose, L"Done");
        text(g, harm ? L"Drag across the bars to set each harmonic" : L"Drag to draw. Hold Shift for a straight line", {btn[BHarm].x + 112, btn[BHarm].y, 360, 28}, 14, skin().soft, StringAlignmentNear);
        text(g, L"Start from", {ed.x + 18, btn[BSine].y, 78, 28}, 14, skin().soft, StringAlignmentNear);
        static const wchar_t* n[] = {L"Sine", L"Triangle", L"Saw", L"Square", L"Pulse", L"Super Saw"}; for (int i = 0; i < 6; ++i) button(g, BSine + i, n[i]);
        button(g, BSmooth, L"Smooth"); button(g, BNorm, L"Normalise"); button(g, BFlip, L"Invert"); button(g, BWLoad, L"Load..."); button(g, BWSave, L"Save");
        SolidBrush w(skin().well); g.FillRectangle(&w, plot.x, plot.y, plot.w, plot.h); Pen grid(skin().grid, 1);
        if (!harm) {
            for (int i = 1; i < 8; ++i) g.DrawLine(&grid, plot.x + plot.w * i / 8, plot.y, plot.x + plot.w * i / 8, plot.y + plot.h);
            for (int i = 1; i < 4; ++i) g.DrawLine(&grid, plot.x, plot.y + plot.h * i / 4, plot.x + plot.w, plot.y + plot.h * i / 4);
            // full height here, so the line sits exactly under the cursor
            std::vector<PointF> v; for (int i = 0; i < kPoints; ++i) v.push_back(PointF(plot.x + plot.w * (i + .5f) / kPoints, plot.y + plot.h * (.5f - .5f * wave[i])));
            auto fl = v; fl.push_back(PointF(plot.x + plot.w, plot.y + plot.h / 2)); fl.push_back(PointF(plot.x, plot.y + plot.h / 2)); SolidBrush fb(Color(46, 245, 126, 32)); g.FillPolygon(&fb, fl.data(), (int)fl.size());
            Pen pn(skin().accent, 2.4f); pn.SetLineJoin(LineJoinRound); g.DrawLines(&pn, v.data(), (int)v.size());
        } else {
            const float bw = plot.w / kBars; SolidBrush br(skin().accent), slot(skin().wellAlt);
            for (int k = 0; k < kBars; ++k) { const float a = std::min(1.f, std::sqrt((float)std::abs(spec[k + 1]) / 1.28f)), h = a * (plot.h - 22); g.FillRectangle(&slot, plot.x + bw * k + 3, plot.y, bw - 6, plot.h); g.FillRectangle(&br, plot.x + bw * k + 3, plot.y + plot.h - h, bw - 6, h); if (k < 9 || k % 4 == 3) text(g, std::to_wstring(k + 1), {plot.x + bw * k, plot.y + 2, bw, 16}, 11, skin().soft); }
        }
    }
    Area paint(Graphics& g, bool fresh) {
        if (!family) pickFont();
        if (changed() || fresh) { all = true; damage.clear(); }
        if (!all && damage.empty()) return {}; // only uncovered: the kept picture is enough
        auto setup = [&](Graphics& t) { t.SetSmoothingMode(SmoothingModeAntiAlias); t.SetPixelOffsetMode(PixelOffsetModeHalf); t.SetTextRenderingHint(TextRenderingHintAntiAlias); t.ScaleTransform(scale(), scale()); };
        {
#ifdef _WIN32 // GDI+ is slow enough that the still parts are worth keeping
            if (!back) { back.reset(new Bitmap(width(), height(), PixelFormat32bppPARGB)); Graphics b(back.get()); setup(b); background(b); }
            const InterpolationMode im = g.GetInterpolationMode(); g.SetCompositingMode(CompositingModeSourceCopy); g.SetInterpolationMode(InterpolationModeNearestNeighbor); // a plain copy
            if (all) g.DrawImage(back.get(), 0, 0, width(), height()); else for (const Box& d : damage) { const Area a = device(d); g.DrawImage(back.get(), Rect(a.x, a.y, a.w, a.h), a.x, a.y, a.w, a.h, UnitPixel); }
            g.SetCompositingMode(CompositingModeSourceOver); g.SetInterpolationMode(im); setup(g);
            if (!all) { const float s = scale(); auto cell = [&](const Box& d) { const Area a = device(d); return RectF(a.x / s, a.y / s, a.w / s, a.h / s); }; Region r(cell(damage[0])); for (size_t i = 1; i < damage.size(); ++i) r.Union(cell(damage[i])); g.SetClip(&r); } // on whole pixels, the same ones the background was copied to
#else
            setup(g); background(g);
#endif
            for (auto& s : secs) { // title with a lamp-coloured tooth in front
                if (s.view != VStrip && s.view != tab) continue;
                const bool lit = s.fx < 0 || fxLit(s.fx); SolidBrush b(lit ? skin().accent : skin().off); PointF v[3] = {PointF(s.b.x + 9, s.b.y + 10), PointF(s.b.x + 18, s.b.y + 10), PointF(s.b.x + 16, s.b.y + 21)}; g.FillPolygon(&b, v, 3);
                text(g, wideText(s.title), {s.b.x + 24, s.b.y + 5, s.b.w - 22, 20}, 15, lit ? skin().text : skin().soft, StringAlignmentNear, FontStyleBold);
                if (s.view == VFx && s.fx >= 0) grip(g, s.b.x + s.b.w - 26, s.b.y + 9, hover == 2100 + s.fx || grab == s.fx);
            }
            if (tab == VSynth && editing == VSynth) {
                for (int o = 0; o < kOscs; ++o) { const Box& b = waveBox[o]; if (o == 0 && model()) insPicture(g, familyOf(model()), b); else { Wave w = superSaw(o) ? makeShape(Shape::SuperSaw) : builtIn(ins.synth, o); if (ins.synth.get(kOsc[o].invert) > .5f) for (float& q : w) q = -q; curve(g, w, {b.x + 6, b.y + 6, b.w - 12, b.h - 12}, 2); } const bool hot = hover == 1000 + BEdit1 + o; Pen p(hot ? skin().accent : skin().line, 1); g.DrawRectangle(&p, b.x, b.y, b.w, b.h); if (o || !model()) text(g, L"Edit", {b.x + b.w - 40, b.y - 25, 40, 18}, 13, hot ? skin().accent : skin().soft, StringAlignmentFar); }
                controls2(g); for (int o = 0; o < kOscs; ++o) if (o || !model()) button(g, BUni1 + o, L"Unison"); { static const wchar_t* n[] = {L"1", L"2", L"3"}; for (int i = 0; i < 3; ++i) button(g, BLfo1 + i, n[i], lfoTab == i); }
            }
            button(g, BPrev, L"\x2039"); button(g, BNext, L"\x203A"); { const int n = presetIndex(); std::wstring t = wideText(ins.name); if (n) t = wideText(kCategories[kPresets[n].category]) + L"  /  " + t; button(g, BName, L""); text(g, t, btn[BName], std::clamp(164 / (.5f * t.size()), 11.f, 14.f), skin().text);
                button(g, BQuick, L""); const Box& q = btn[BQuick]; PointF v[3] = {PointF(q.x + q.w / 2 - 5, q.y + q.h / 2 - 3), PointF(q.x + q.w / 2 + 5, q.y + q.h / 2 - 3), PointF(q.x + q.w / 2, q.y + q.h / 2 + 3)}; SolidBrush o(skin().accent); g.FillPolygon(&o, v, 3); }
            { const wchar_t* n[] = {L"Synth", cs.on ? L"Axechops" : L"Sequencer", L"Morph", L"FX"}; bool fx = false; for (int f = 0; f < kNumFx; ++f) fx |= fxLit(f); const bool on[] = {false, shown[SeqOn] > .5f || cs.on, shown[MMode] > .25f, fx}; // while Axechops is on, its tab says so from every tab
              button(g, BHome, L"Presets", tab == VBrowse);
              for (int i = 0; i < 4; ++i) { button(g, BSynth + i, n[i], tab == VSynth + i); if (on[i]) { const Box& b = btn[BSynth + i]; SolidBrush l(tab == VSynth + i ? skin().onAccent : skin().accent); PointF v[3] = {PointF(b.x + 4, b.y + 4), PointF(b.x + 12, b.y + 4), PointF(b.x + 10, b.y + 13)}; g.FillPolygon(&l, v, 3); } } } // a tooth on the tab: something in there is at work
            button(g, BSave, L"Save"); turnArrow(g, BUndoAll, true, !past.empty()); turnArrow(g, BRedo, false, !future.empty()); button(g, BSettings, L"Settings"); stripDraw(g);
            { button(g, BKeys, L""); const Box& k = btn[BKeys]; text(g, L"Keyboard", {k.x + 6, k.y, k.w - 22, k.h}, 13, skin().text); const float cx = k.x + k.w - 14, cy = k.y + k.h / 2; PointF v[3] = {PointF(cx - 5, cy + (kbShown ? 3 : -3)), PointF(cx + 5, cy + (kbShown ? 3 : -3)), PointF(cx, cy + (kbShown ? -3 : 3))}; SolidBrush o(skin().accent); if (inDamage(k)) g.FillPolygon(&o, v, 3); } // points the way the keyboard goes
            if (kbShown) keyboard(g);
            for (int k = 0; k < 2; ++k) { // level: full width is the limiter's threshold, orange once it works
                const float db = meter[k] > 0 ? 20 * std::log10(meter[k]) : -60, f = std::clamp((db + 48) / 48, 0.f, 1.f); const float x = out.x + 9, y = out.y + 27 + 6.f * k, w = out.w - 18; SolidBrush tr(skin().track), lv(meter[k] >= 1 ? skin().accent : skin().level); g.FillRectangle(&tr, x, y, w, 4.f); g.FillRectangle(&lv, x, y, w * f, 4.f);
            }
            if (hints || noting() || naming) text(g, hintText(), hintBox(), 13, noting() || naming ? skin().text : skin().soft, StringAlignmentNear);
            if (editing == VSeq) sequencer(g); else if (editing == VFx) effects(g); else if (editing == VMorph) morph(g); else if (editing == VUnison) unison(g); else if (editing == VComp) compressor(g); else if (editing == VCtl) controllerPage(g); else if (editing == VBrowse) browserPage(g); else if (waveOpen()) editor(g);
        }
        looked.resize(ctls.size()); for (size_t i = 0; i < ctls.size(); ++i) looked[i] = lookOf((int)i); seenOthers = others(); seenHint = hintLook();
        Area a{0, 0, width(), height()}; if (!all) { Box u = damage[0]; for (const Box& d : damage) { const float x1 = std::max(u.x + u.w, d.x + d.w), y1 = std::max(u.y + u.h, d.y + d.h); u.x = std::min(u.x, d.x); u.y = std::min(u.y, d.y); u.w = x1 - u.x; u.h = y1 - u.y; } a = device(u); }
        all = false; damage.clear(); return a;
    }
    bool all = true; std::vector<Box> damage; std::vector<uint32_t> looked; uint32_t seenOthers = 0, seenHint = 0;

    int lfoTab = 0; bool soft = true; int heardCount = 0; uint32_t heardAt = 0;
    static constexpr int kBars = 32;
    PanelHost& host; Instrument& ins; std::unique_ptr<PanelWindow> win; std::unique_ptr<Microphone> mic;
    std::unique_ptr<FontFamily> family; std::unique_ptr<Bitmap> back;
#ifdef _WIN32
    std::map<int, std::unique_ptr<Font>> fonts; std::unique_ptr<StringFormat> formats[3];
#endif
    std::vector<Ctl> ctls; std::vector<Section> secs; Box btn[BCount] = {}, waveBox[kOscs] = {};
    const Box ed{14, 88, 1092, 412}, plot{32, 140, 1056, 306}, grid{72, 166, 1016, kPitchH + kVelH + 2 * kRowH}, map{76, 140, 1012, 154};
    int tab = VBrowse, kind = KSynth, nature = 0, busy = -1; bool heldNotes = true; uint32_t made2 = 0; std::unique_ptr<Making> making;
    Box eq{}, fxTile[kNumFx] = {}; int eqPick = 2; bool eqDrag = false, overEq = false; float eqOff[2] = {}, grabX = 0, lastMix[kNumFx] = {}; static constexpr int kSpecBars = 75; float spectrum[kSpecBars] = {}; uint32_t scopeSeen = 0, scopeTime = 0; bool quiet = true;
    float shown[NumParams] = {}; int rev = -1, hover = -1, drag = -1, editing = VBrowse; float dragV = 0, lastX = 0, lastY = 0, anchorX = 0, anchorY = 0;
    std::vector<std::vector<uint8_t>> past, future; int lastOnce = -1; uint32_t lastTime = 0;
    Box out{}; float meter[2] = {}; bool hints = true; int typing = 0; bool isTyping = false; int naming = NotNaming; std::string saveTo, ownFile; std::wstring toast; uint32_t toastUntil = 0;
    const Skin* look = &skin();
    bool arpLaid = false; // the Sequencer tab shows the arpeggiator's controls
    int laidModel = 0;    // the instrument the Synth and Presets pages are laid out for (1.11)
    bool kbShown = false; int kbBase = 36, kbNote = -1, kbDrag = NoDrag; float grabY = 0, grabV = 0, seenBend = 0, seenMod = 0; uint32_t seenKeys = 0, seenTempo = 0; int seenVelocity = -1; std::vector<uint32_t> taps; // the keyboard: its lowest C, the note the mouse holds
    FxOrder shownOrder = kFxDefault, startOrder = kFxDefault; Box fxBox[kNumFx] = {}; int grab = -1, over = -1; bool grabbed = false, byPanel = false; float seen[3][2] = {};
    int row = 0; bool flag = false, drawing = false, harm = false;
    std::vector<float> source; double sourceRate = 44100; float sourceAt = 0; std::string sourceName;
    std::unique_ptr<Bitmap> heat; std::wstring note; float lastPos = 0;
    Wave wave{}, base{}; std::vector<std::complex<double>> spec = std::vector<std::complex<double>>(kPoints / 2);
};

Panel* Panel::create(void* parent, PanelHost& host) { return new PanelImpl(parent, host); }
