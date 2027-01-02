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
#include "../engine/Note.h"
#include "../engine/ChopMidi.h"
#include "../engine/PatternNotes.h"
#include "../engine/Files.h"
#include "../engine/Cycle.h"
#include "Fonts.h"
#include "Controls.h"
#include "Hints.h"

using namespace engine;
using namespace Gdiplus;

static float gScale = 0; static constexpr int kLargest = 300; // percent (200 until 1.16)
int Panel::firstPercent(int display, int height) { // Windows' own scaling, and on a 4K screen a quarter more (1.19), as far as the taller window and its keyboard still fit
    const int plain = display >= 190 ? 200 : display >= 150 ? 150 : display >= 120 ? 125 : 100; if (height < 2160) return plain;
    return std::max(plain, std::min(plain * 5 / 4, (height - 110) * 100 / (H + LIST + KB)));
}
float Panel::scale() { // follows the display until the user picks a size
    if (gScale <= 0) gScale = std::clamp(platform::setting("Scale", firstPercent(platform::displayPercent(), platform::displayHeight())), 100, kLargest) / 100.f;
    return gScale;
}
static int gKeys[2] = {-1, -1}; // the keyboard under the window, shown or not: [0] in the plugins, [1] in the app (since 1.6)
static bool keysShown(bool app) { int& k = gKeys[app]; if (k < 0) k = platform::setting(app ? "App keyboard" : "Keyboard", app ? 1 : 0) != 0; return k != 0; }
int Panel::width() { return (int)std::lround(W * scale()); }
static int gList = -1; // the taller window: more presets on the Presets page, and the list under every other page (1.17)
static bool listShown() { if (gList < 0) gList = platform::setting("Preset list", (Panel::H + Panel::LIST) * Panel::scale() + 110 <= (float)platform::displayHeight()) != 0; return gList != 0; } // at first only where the display has the room, the host's own bars too
int Panel::height(bool app) { return (int)std::lround((H + (listShown() ? LIST : 0) + (keysShown(app) ? KB : 0)) * scale()); }

#include "Skins.h"
#include "Wordmark.h"

static std::wstring counted(size_t n) { std::wstring s = std::to_wstring(n); if (s.size() > 3) s.insert(s.size() - 3, L","); return s; } // 1263 as 1,263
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
    enum Type { Knob, Big, Slider, Select, Ruler, Fader, Split, Mini, Bend, Drawbar }; // Ruler: pattern length. Fader: the long Morph slider. Split: a border between two compressor bands. Mini: a short bar with its name (1.11). Bend: the same from the middle out (1.18). Drawbar: an organ's, pulled down for more (1.25)
    enum View { VStrip = -1, VOsc1, VOsc2, VOsc3, VSynth, VSeq, VMorph, VFx, VUnison, VComp, VCtl, VBrowse }; // the strip is always there; Presets (VBrowse, since 1.11), Synth, Seq, Morph and Fx are the tabs; the others open over them
    struct Ctl { int p; Type t; Box b; int view = VSynth; const wchar_t* label = nullptr; };
    struct Section { const char* title; Box b; int fx; int view = VSynth; bool rule = true; int osc = -1, lfo = -1; }; // fx: the effect whose state lights the title, or -1
    enum Btn { BPrev, BName, BNext, BSave, BUndoAll, BRedo, BSynth, BSeq, BMorph, BFx, BSettings, BKind, BNature, BHeld, BNew, BVary, BPolish, // header and strip
               BUni1, BUni2, BUni3, BLfo1, BLfo2, BLfo3, BEdit1, BEdit2, BEdit3, // synth
               BOsc1, BOsc2, BOsc3, BShape, BHarm, BSine, BTri, BSaw, BSquare, BPulse, BSuper, BSmooth, BNorm, BFlip, BWLoad, BWSave, BUndo, BClose, // wave editor
               BRun, BSeqClear, BMOff, BMStab, BMLoop, BLibrary, BLoad, BRecord, BEarlier, BLater, BRole1, BRole6 = BRole1 + 5, BComp, BStyles, BEqReset, BSolo1, BSolo2, BSolo3, BPick, BModeSeq, BModeArp, BMap, BColl, BPlayed, BFavs, BShowAll, BQuick, BKeys, BList, BTry, BOctDown, BOctUp, BTap, BCPrev, BCNext, BModeChop, BChopMidi, BChopRoll, BChopGenre, BChopSub, BChopRole, BChopFav, BChopUp, BChopDown, BChopPrev, BChopNext, BFlairOn, BFlairRoll, BChopPlay, BChopPause, BChopStop, BInit, BHome, BRecent, BHear, BLikeThis, BSeqLine, BSeqRoll, BCount }; // BQuick (1.5): the arrow beside the preset name. BKeys and on (1.6): the keyboard

public:
    PanelImpl(void* parent, PanelHost& h) : host(h), ins(h.instrument()) {
        hints = platform::setting("Hints", 1) != 0; controls::refresh(host.insideFL()); ins.window = true; kbShown = keysShown(h.standalone()); tall = listShown(); sized = scale(); kbBase = std::clamp(platform::setting("Keyboard octave", 36) / 12 * 12, 0, kTopBase); cs = ins.synth.chops(); chopPage = cs.on != 0; loadChopFavs(); chopRefilter(); layout(); resume(); for (int k = 0; k < 2; ++k) ins.synth.takePeak(k); // the level meter begins with now, not with the loudest moment since the window was last open (1.17)
        win = PanelWindow::open(parent, width(), height(), *this); if (tab == VBrowse) homeOpen(); else { loadFavs(); buildRows(); refilter(); if (editing == VSeq && chopPage) chopSearch(); } // a sound's first window opens on the Browser (1.11), a later one where the last was closed (1.22)
    }
    void* window() const override { return win->native(); }
    void destroy() override { *alive = false; previewStop(); hearStop(); ins.synth.chopDeck(Synth::kDeckStop); ins.window = false; ins.synth.compressor().solo = -1; letGo(); mic.reset(); endTyping(false); keep(); back.reset(); heat.reset();
#ifdef _WIN32
        fonts.clear(); for (auto& f : formats) f.reset();
#endif
        face.reset(); win.reset(); delete this; }

    void onTimer() override { if (ins.newer.exchange(false)) say(L"Made with a later TapparSAW. What this version doesn't know is left out, so it may sound different here"); if (previewNote >= 0 && (int32_t)(platform::ticks() - previewUntil) >= 0) previewStop(); if (const uint32_t stops = ins.synth.hostStopCount(); stops != hostStops) { hostStops = stops; if (previewNote >= 0) { ins.synth.dropHold(); previewStop(); } } /* Stop in the host */ show(); if (mic && mic->full()) stopRecording(true); }
    void onDown(float x, float y, bool shift, bool ctrl, bool twice) override { added = ctrl; // a click beside the search box: the keys go back to playing and to the host, on every page (1.17; until then only on Presets)
        if (atCorner(x / scale(), y / scale())) { win->searchBlur(); if (handBusy()) up(); waits = false; endTyping(false); sizing = true; cornerX = (float)width() - x; cornerY = (float)height() - y; win->capture(true); return; }
        win->searchBlur(); x /= scale(); y /= scale(); waits = false; if (twice && downOn >= 0 && editing != downOn) return; downOn = editing; // the second click of two belongs to what the first one hit, not to the page it opened (1.17)
        twiceNow = twice; if (handBusy()) up(); endTyping(false); // the end of the last drag can get lost, when something else takes the mouse
        if (ctrl && takesNumber(x, y)) { waits = true; waitX = x; waitY = y; win->capture(true); return; } // a click types a value, a drag turns in fine steps, as FL Studio's own knobs do (1.17). Anywhere else Ctrl changes nothing
        if (!twice || !dbl(x, y)) down(x, y, shift); settled();
    }
    void onMove(float x, float y, bool fine) override {
        if (sizing) { sizeTo(x + cornerX, y + cornerY); return; }
        x /= scale(); y /= scale(); if (waits) { if (std::hypot(x - waitX, y - waitY) < 3) return; waits = false; win->capture(false); down(waitX, waitY, false); }
        move(x, y, fine);
    }
    void onUp(bool lost) override { if (lost && fitting) { slipped = true; return; } const bool click = waits && !lost; waits = false; up(); if (click) typeValue(waitX, waitY); settled(); }
    bool onReset(float x, float y) override { if (waits || handBusy()) return true; win->searchBlur(); endTyping(false); const bool had = reset(x / scale(), y / scale(), true); settled(); return had; }
    void onLeave() override { under(-1, false); }
    void onRight(float x, float y) override { win->searchBlur(); if (!waits && !handBusy()) right(x / scale(), y / scale()); settled(); }
    void onWheel(float x, float y, float d, bool fine) override { wheel(x / scale(), y / scale(), d, fine); settled(); }
    bool onScroll(float x, float y, float way) override { // row for row under the fingers (1.17): until 1.16 a list ran six times as far
        x /= scale(); y /= scale(); const int l = listAt(x, y); if (l < 0 || handBusy()) return false; scrollList(l, way / scale() / (l ? kBrRow : kChRow)); return true;
    }
    void onDrop(const std::string& f) override { if (handBusy()) up(); std::string x = fs::u8path(f).extension().u8string(); for (char& c : x) c = (char)std::tolower((unsigned char)c); if (x == ".tapparsaw") addFrom(f); else if (waveOpen()) loadWave(f, editing); else loadFile(f); settled(); }
    void onTyped(bool ok) override { endTyping(ok); settled(); }
    bool onKey(int k) override { const bool mine = k && key(k); settled(); return mine || host.standalone(); } // the app has no host to hand a key on to
    std::vector<Area> onPaint(Graphics& g, bool fresh) override { return paint(g, fresh); }
    void onPaintPart(Graphics& g, const Area& part) override { paintPart(g, part); }

private:
    bool handBusy() const { return drag >= 0 || envGrab >= 0 || rolling || grab >= 0 || eqDrag || drawing || kbDrag != NoDrag || sizing; } // something is being dragged
    // ---------- layout ----------
    // Every page is built the same way (1.13). Its real display hangs from the header's edge in a dark band (background() draws the bands), what works on it
    // sits in that band's top row, and the controls follow below on the page's own ground, in groups under a hairline. The margins are 16, the step is 4.
    static constexpr float kHead = 72, kPage = 504, kTop = kHead + 2, kRow1 = kTop + 8, kLeft = 16, kRight = W - 16, kCol = 368, kColW = 352; // three columns of 352 with 16 between them
    bool tall = false; float more() const { return tall ? (float)LIST : 0.f; } float foot() const { return kPage + more(); } float low() const { return H + more(); } // where the strip under the pages begins, and the window's end without the keyboard
    void layout() {
        const float e = more(); kPitchH = 160 + e * .8f; kVelH = 44 + e * .2f; page = {0, kTop, W, foot() - kTop}; plot = {kLeft, 120, kRight - kLeft, 320 + e}; grid = {72, 166, 1032, kPitchH + kVelH + 2 * kRowH}; map = {56, 120, kRight - 56, 176 + e}; kChRows = 13 + (int)(e / kChRow);
        ctls.clear(); secs.clear(); shownOrder = ins.synth.fxOrder(); soft = shownFilter() == 0; laidModel = model(); laidAcid = acid(); laidCross = crossed(); for (int o = 0; o < kOscs; ++o) { laidPulse[o] = o && pulsed(o); laidTable[o] = tabled(o); }
        auto add = [&](int p, Type t, Box b, int view, const wchar_t* label = nullptr) { ctls.push_back({p, t, b, view, label}); };
        auto fits = [&](int p) { return kParams[p].kind == Kind::Choice ? Select : Knob; };
        header(); strip(add); synthPage(add, fits); fxPage(add, fits); homeLayout(add);

        // the wave editor: the drawing in the band, its tools over it, the starting waves below
        for (int o = 0; o < kOscs; ++o) btn[BOsc1 + o] = {kLeft + 64.f * o, kRow1, 60, 28};
        btn[BShape] = {224, kRow1, 72, 28}; btn[BHarm] = {300, kRow1, 88, 28}; btn[BUndo] = {kRight - 152, kRow1, 72, 28}; btn[BClose] = {kRight - 72, kRow1, 72, 28};
        float bx = 96; for (int b : {BSine, BTri, BSaw, BSuper, BSquare, BPulse}) { const float w = b == BSuper ? 88.f : 72.f; btn[b] = {bx, 456 + e, w, 28}; bx += w + 4; }
        bx += 20; for (int b : {BSmooth, BNorm, BFlip}) { const float w = b == BNorm ? 84.f : 72.f; btn[b] = {bx, 456 + e, w, 28}; bx += w + 4; }
        bx = kRight - 156; for (int b : {BWLoad, BWSave}) { btn[b] = {bx, 456 + e, 76, 28}; bx += 80; }
        // the controller page
        btn[BPick] = {kLeft, kRow1, 400, 28}; btn[BMap] = {424, kRow1, 120, 28}; btn[BCPrev] = {kRight - 2 * 236 - 8, 432, 236, 28}; btn[BCNext] = {kRight - 236, 432, 236, 28};

        // the Sequencer: the modes in the band's top row, big since 1.9.3
        btn[BRun] = {kLeft, 86, 48, 44}; for (int k = 0; k < 3; ++k) btn[kModes[k]] = {72 + 172.f * k, 86, 168, 44}; btn[BSeqClear] = {kRight - 72, 92, 72, 32}; btn[BSeqLine] = {kRight - 72 - 8 - 88, 92, 88, 32}; btn[BSeqRoll] = {kRight - 72 - 8 - 88 - 8 - 120, 92, 120, 32};
        chopLayout(); arpLaid = ins.synth.get(SeqMode) > .5f;
        if (chopPage) add(Variance, Knob, {kRight - 84, 392 + e, 84, 104}, VSeq); // 1.16
        else {
            add(SeqSteps, Ruler, {grid.x, grid.y - 20, grid.w, 19}, VSeq); float x = grid.x; auto put = [&](int p, float w) { add(p, fits(p), {x, 428 + e, w, 68}, VSeq, p == SeqSteps ? L"Steps" : nullptr); x += w + (arpLaid ? 24 : 36); }; // Length is Shape's, for the notes (1.22)
            if (arpLaid) for (int p : {SeqRate, SeqSteps, SeqGate, SeqSwing, ArpOrder, ArpOctaves, ArpRepeat, ArpRotate, ArpHold, SeqFill}) put(p, p == ArpOrder ? 112.f : 78.f);
            else for (int p : {SeqRate, SeqSteps, SeqGate, SeqSwing, SeqKeys, SeqFit, SeqFill}) put(p, p == SeqKeys ? 112.f : 78.f);
        }

        // Morph: choose, slide, or turn it into something
        btn[BLibrary] = {kLeft, kRow1, 220, 28}; btn[BLoad] = {240, kRow1, 80, 28}; btn[BRecord] = {324, kRow1, 80, 28}; for (int i = 0; i < 3; ++i) btn[BMOff + i] = {kRight - 200 + 68.f * i, kRow1, 64, 28};
        add(MAmount, Fader, {146, 312 + e, 828, 48}, VMorph); for (int i = 0; i < kNumRoles; ++i) btn[BRole1 + i] = {160 + 134.f * i, 372 + e, 130, 32};
        float kx = 564; for (int p : {MStrike, MGrain, MBody, MSpeed, MShift, MSmooth}) { if (p == MSpeed) kx += 24; add(p, Knob, {kx, 424 + e, 84, 72}, VMorph); kx += 86; }
        btn[BEarlier] = {kLeft, 464 + e, 76, 28}; btn[BLater] = {96, 464 + e, 76, 28};

        // Unison: a column per oscillator, as on the Synth page, then what they share
        for (int o = 0; o < kOscs; ++o) {
            const OscParams& q = kOsc[o]; const float x = kLeft + kCol * o; int i = 0; for (int p : {q.voices, q.detune, q.mix, q.width, q.sep, q.pan, q.level}) add(p, Knob, {x + 50.f * i++, 252, 50, 64}, VUnison);
            add(q.shape, Select, {x, 318, 180, 58}, VUnison); add(q.stack, Select, {x + 180, 318, 180, 58}, VUnison);
        }
        kx = kLeft; for (int p : {UPhase, UDrift, UFollow}) { add(p, Knob, {kx, 424, 88, 72}, VUnison); kx += 96; }

        // the compressor: where the bands meet, then a column per band
        for (int b = 0; b < 3; ++b) { const Box c = compBox(b); for (int i = 0; i < Compressor::kSettings; ++i) add(C1Thr + b * Compressor::kSettings + i, Knob, {c.x + 58.f * i, c.y + 148, 58, 64}, VComp); btn[BSolo1 + b] = {c.x + c.w - 56, c.y + 6, 56, 22}; }
        add(CLow, Split, bandBar(VComp), VComp); add(CHigh, Split, bandBar(VComp), VComp); kx = kLeft; for (int p : {CLow, CHigh, CPush, CKnee, COut, CMix}) { add(p, Knob, {kx, 428, 88, 72}, VComp); kx += 96; }
        btn[BStyles] = editing == VComp ? Box{kLeft, kRow1, 88, 28} : Box{fxBox[FxComp].x, fxBox[FxComp].y + 112, 124, 26};
    }
    void header() {
        btn[BPrev] = {290, 20, 24, 32}; btn[BName] = {315, 20, 172, 32}; btn[BQuick] = {488, 20, 25, 32}; btn[BNext] = {514, 20, 24, 32}; btn[BSave] = {544, 20, 50, 32}; btn[BUndoAll] = {600, 20, 34, 32}; btn[BRedo] = {636, 20, 34, 32}; // 1.11: Undo and Redo as arrows, room for the Presets tab
        btn[BHome] = {678, 20, 76, 32}; btn[BSynth] = {756, 20, 66, 32}; btn[BSeq] = {824, 20, 94, 32}; btn[BMorph] = {920, 20, 68, 32}; btn[BFx] = {990, 20, 46, 32}; btn[BSettings] = {1042, 20, 64, 32};
        btn[BKeys] = {W - 112, low() - 25, 96, 22}; btn[BList] = {W - 222, low() - 25, 104, 22}; btn[BOctDown] = {86, low() + 42, 37, 28}; btn[BOctUp] = {125, low() + 42, 37, 28}; btn[BTap] = {W - 92, low() + 64, 76, 26}; // the keyboard: its button on the hint line, the rest under the window
    }
    template <class A> void strip(A&& add) { // the foot under every tab: make a sound, shape it, set its loudness
        const float y = foot() + 4; secs.push_back({"New sound", {16, y, 320, 132}, -1, VStrip, false}); secs.push_back({"Shape", {357, y, 548, 132}, -1, VStrip, false}); secs.push_back({"Low end", {914, y, 104, 132}, -1, VStrip, false}); out = {1026, y, 78, 132}; secs.push_back({"Out", {1036, y, 68, 132}, -1, VStrip, false});
        btn[BKind] = {16, y + 36, 96, 28}; btn[BNature] = {116, y + 36, 96, 28}; btn[BHeld] = {216, y + 36, 96, 28}; btn[BNew] = {16, y + 72, 100, 36}; btn[BInit] = {120, y + 72, 52, 36}; btn[BVary] = {176, y + 72, 66, 36}; btn[BPolish] = {246, y + 72, 66, 36};
        for (int i = 0; i < 8; ++i) add(XTone + i, Knob, Box{345 + 70.f * i, y + 40, 70, 72}, VStrip, nullptr);
        add(LowEnd, Knob, Box{930, y + 40, 72, 72}, VStrip, L"Amount"); add(LowNote, Select, Box{914, y + 114, 104, 20}, VStrip, nullptr); // 1.16
        add(Volume, Knob, Box{out.x + 6, y + 40, 66, 72}, VStrip, nullptr); add(BassMono, Select, Box{out.x + 5, y + 114, 68, 20}, VStrip, L"Mono low");
    }
    static constexpr int kLfo[3] = {LWave, L2Wave, L3Wave}; static float lfoX(int k) { return 396 + 248.f * k; } // the first setting of each, and where it stands in a tall window
    template <class A, class F> void synthPage(A&& add, F&& fits) { // the waves hang from the header's edge as one band; under them the filter leads
        const float y1 = 74, y2 = 282, row1 = 330, row2 = 416;
        for (int o = 0; o < kOscs; ++o) {
            static const char* titles[kOscs] = {"Osc 1", "Osc 2", "Osc 3"}; const OscParams& q = kOsc[o]; const float ox = 16 + 368.f * o; const int m = o ? 0 : model();
            secs.push_back({m ? "Instrument" : titles[o], {ox, y1, 352, 198}, -1, VSynth, false, o}); const bool piano = m && familyOf(m) == FamPiano; const int rowsOf = piano ? 1 : (o == 1 && laidCross) + laidTable[o]; waveBox[o] = {ox, y1 + 34, laidTable[o] ? 268.f : 352.f, 86.f - 26 * rowsOf}; btn[BEdit1 + o] = m && familyOf(m) == FamOrgan ? Box{0, 0, 0, 0} : waveBox[o]; btn[BUni1 + o] = m ? Box{0, 0, 0, 0} : Box{ox + 288, y1 + 6, 64, 22}; add(q.wave, Select, Box{ox + (m ? 88.f : 56.f), y1 + 6, 128, 22}, VSynth, nullptr);
            if (m && familyOf(m) == FamGuitar && Guitar::kind(m).strings == 6) add(Tuning, Select, Box{ox + 256, y1 + 6, 96, 22}, VSynth, nullptr);
            if (piano) { add(Mics, Select, Box{ox + 228, y1 + 6, 124, 22}, VSynth, nullptr); add(Ring, Mini, Box{ox, y1 + 98, 352, 22}, VSynth, nullptr); } // 1.16, 1.19
            if (m && familyOf(m) == FamOrgan) for (int i = 0; i < kDrawbars; ++i) add(Bar1 + i, Drawbar, Box{ox + std::round(39.2f * i), y1 + 32, 38, 90}, VSynth, nullptr); // where a wave is drawn (1.25)
            if (o == 1) { add(CrossMode, Select, Box{ox + 188, y1 + 6, 96, 22}, VSynth, nullptr); if (laidCross) { add(CrossAmt, Mini, Box{ox, y1 + 98, 172, 22}, VSynth, nullptr); add(CrossEnv, Bend, Box{ox + 180, y1 + 98, 172, 22}, VSynth, nullptr); } } // 1.23
            if (laidTable[o]) { const float ty = y1 + 124 - 26 * rowsOf; add(q.pos, Mini, Box{ox, ty, 172, 22}, VSynth, nullptr); add(q.posEnv, Bend, Box{ox + 180, ty, 172, 22}, VSynth, nullptr); add(q.step, Select, Box{ox + 276, y1 + 34, 76, 22}, VSynth, nullptr); } // 1.24
            const int ps[3][8] = {{q.oct, q.detune, q.mix, q.width, q.level, q.voices, q.pan, q.sep}, {q.oct, q.semi, q.fine, o && laidPulse[o] ? q.pw : q.detune, q.level, q.voices, q.pan, q.sep}, {q.oct, Ins1, Ins2, Ins3, q.level, Ins4, Ins5, Ins6}};
            float at[9], sum = 0; for (int i = 0; i < 8; ++i) { const int p = ps[m ? 2 : o > 0][i]; at[i] = !m ? 44.f : std::max(38.f, type::width(p >= Ins1 && p <= Ins6 ? insLabel(m, p - Ins1) : piano && p == q.oct ? L"Oct" : wideText(kParams[p].label), type::Body) + 4); sum += at[i]; } // an instrument's knobs have longer names: each gets the room its name needs
            float x = ox; for (int i = 0; i < 8; ++i) { const int p = ps[m ? 2 : o > 0][i]; const float w = at[i] + std::max(0.f, kColW - sum) / 8; add(p, fits(p), Box{x, 206, w, 64}, VSynth, p >= Ins1 && p <= Ins6 ? insLabel(m, p - Ins1) : piano && p == q.oct ? L"Oct" : nullptr); x += w; } // a piano's names are long: "Octave Hardness" read as one (1.22)
        }
        secs.push_back({"Filter", {16, y2, 356, 218}, -1}); add(FType, Select, Box{16, 316, 136, 24}, VSynth, nullptr); add(FDriveType, Select, Box{260, y2 + 6, 112, 22}, VSynth, nullptr); add(Cutoff, Big, Box{16, 344, 136, 140}, VSynth, nullptr);
        { int i = 0; for (int p : {Reso, FFeed, FDrive, HiPass, HpReso, FEnv, VelFilter, FKey, LFilter, FLfo}) { add(p, fits(p), Box{152 + 44.f * (i % 5), i < 5 ? row1 : row2, 44, 68}, VSynth, p == LFilter ? L"LFO amt" : p == VelFilter && acid() ? L"Accent" : nullptr); ++i; } }
        auto group = [&](const char* t, float x, float y, float w) { secs.push_back({t, {x, y, w, 218}, -1, VSynth, y == y2}); };
        auto env = [&](const char* t, float x, float y, float h, int first) {
            group(t, x, y, 144); for (int i = 0; i < 4; ++i) add(first + i, Slider, Box{x + 36.f * i, y + 34, 36, h}, VSynth, nullptr); for (int i = 0; i < 2; ++i) add((first == FAtt ? FAttC : AAttC) + i, Bend, Box{x, y + h + 42 + 24.f * i, 144, 22}, VSynth, nullptr); };
        auto lfo = [&](int k, float x) { // on 2 and 3 the targets start higher up, under the knob's name
            const int at = kLfo[k]; add(at, Select, Box{x, 316, 96, 24}, VSynth, nullptr); add(k ? at + 1 : LSync, Select, Box{x, 344, 96, 24}, VSynth, nullptr);
            if (k) { add(at + 2, Knob, Box{x + 125, tall ? 306.f : 312.f, 50, 68}, VSynth, nullptr); for (int j = 0; j < 2; ++j) { add(at + 3 + 2 * j, Select, Box{x + 102.f * j, 384, 96, 24}, VSynth, nullptr); add(at + 4 + 2 * j, Knob, Box{x + 16 + 102.f * j, row2, 64, 68}, VSynth, nullptr); } return; }
            add(LRate, Knob, Box{x + 97, row1, 50, 68}, VSynth, nullptr); add(LFade, Knob, Box{x + 147, row1, 50, 68}, VSynth, nullptr); int i = 0; for (int p : {LPitch, LFilter, LPwm}) add(p, Knob, Box{x + 64.f * i++, row2, 58, 68}, VSynth, nullptr); };
        auto voice = [&](float x, float y, float w) { // the noise's type between Noise and Noise hit (1.22)
            const float col = w / 3; group("Voice", x, y, w); add(VMode, Select, Box{x + w - 76, y + 6, 76, 22}, VSynth, nullptr); add(NoiseKind, Select, Box{x + col, y + (tall ? 114 : 104), w - col, 22}, VSynth, nullptr);
            int i = 0; for (int p : {SubLevel, NoiseLevel, Drift, PEnv, Glide, NoiseHit}) { add(p, Knob, Box{x + col * (i % 3), y + (i < 3 ? tall ? 38.f : 30.f : tall ? 146.f : 134.f), col, 68}, VSynth, nullptr); ++i; } };
        for (int i = 0; i < 3; ++i) btn[BLfo1 + i] = tall ? Box{0, 0, 0, 0} : Box{852 + 24.f * i, y2 + 6, 24, 22};
        if (tall) { // room for all three LFOs, and for each envelope beside its curve (1.22)
            static const char* names[] = {"LFO 1", "LFO 2", "LFO 3"}; for (int k = 0; k < 3; ++k) { group(names[k], lfoX(k), y2, 212); secs.back().lfo = k; lfo(k, lfoX(k)); }
            const float y3 = kPage + 4; env("Filter envelope", kLeft, y3, 132, FAtt); env("Amp envelope", kLeft + kCol, y3, 132, AAtt); voice(kLeft + 2 * kCol, y3, kColW);
        } else { env("Filter envelope", 396, y2, 122, FAtt); env("Amp envelope", 564, y2, 122, AAtt); group("LFO", 732, y2, 192); lfo(lfoTab, 732); voice(948, y2, 156); }
    }
    // The effects: their order along the top, then a panel each. Panels stay where they are; only the tiles trade places.
    static constexpr float kCell = 74;
    Box tile(int place) const { return {104 + 144.f * place, 84, 136, 32}; } // the signal path leads the page: a row in the band under the header's edge
    template <class A, class F> void fxPage(A&& add, F&& fits) {
        for (int i = 0; i < kNumFx; ++i) fxTile[shownOrder[i]] = tile(i);
        const float ya = 132, hh = 180, yb = ya + hh + 8; auto panel = [&](int f, const char* t, float x, float y, float w) { fxBox[f] = {x, y, w, hh}; secs.push_back({t, fxBox[f], f, VFx}); };
        auto put = [&](int f, int p, int col, int row, int wide = 1) { const Box& b = fxBox[f]; add(p, fits(p), Box{b.x + kCell * col, b.y + 34 + 74.f * row, kCell * wide, 68}, VFx, nullptr); };
        panel(FxDistort, "Distortion", 16, ya, 222); put(FxDistort, DistType, 0, 0, 2); { int at = 0; for (int p : {DistDrive, DistTone, DistFollow, DistMix}) add(p, fits(p), Box{fxBox[FxDistort].x + 1 + 55.f * at++, fxBox[FxDistort].y + 108, 55, 68}, VFx, nullptr); }
        panel(FxPhaser, "Phaser", 254, ya, 222); put(FxPhaser, PhRate, 0, 0); put(FxPhaser, PhDepth, 1, 0); put(FxPhaser, PhFeed, 2, 0); put(FxPhaser, PhPan, 0, 1); put(FxPhaser, PhMix, 2, 1);
        panel(FxChorus, "Chorus", 492, ya, 222); put(FxChorus, ChType, 0, 0, 2); put(FxChorus, ChRate, 0, 1); put(FxChorus, ChDepth, 1, 1); put(FxChorus, ChMix, 2, 1);
        panel(FxDelay, "Delay", 730, ya, 374); put(FxDelay, DlTime, 0, 0); put(FxDelay, DlFree, 1, 0); put(FxDelay, DlFeed, 2, 0); put(FxDelay, DlRoute, 3, 0, 2); put(FxDelay, DlFilter, 0, 1, 2); put(FxDelay, soft ? DlTone : DlCut, 2, 1); put(FxDelay, DlRes, 3, 1); put(FxDelay, DlMix, 4, 1);
        panel(FxReverb, "Reverb", 16, yb, 222); put(FxReverb, RvSize, 0, 0); put(FxReverb, RvDecay, 1, 0); put(FxReverb, RvDamp, 2, 0); put(FxReverb, RvAir, 0, 1); put(FxReverb, RvMix, 2, 1);
        const float qy = tall ? yb + hh + 8 : yb, qx = tall ? 956.f : 568.f; panel(FxEq, "EQ", tall ? 16 : 254, qy, tall ? 1088 : 460); if (tall) { fxBox[FxEq].h = foot() - qy; secs.back().b.h = fxBox[FxEq].h; } eq = tall ? Box{16, qy + 34, 924, foot() - qy - 46} : Box{254, yb + 34, 304, 142}; btn[BEqReset] = {qx + 80, qy + 140, 62, 24};
        { const EqPoint& q = kEqPoints[eqPick]; add(q.freq, Knob, Box{qx, qy + 34, kCell, 68}, VFx, L"Freq"); if (q.gain >= 0) add(q.gain, Knob, Box{qx + 73, qy + 34, kCell, 68}, VFx, L"Gain"); if (q.q >= 0) add(q.q, Knob, Box{qx, qy + 108, kCell, 68}, VFx, L"Q"); }
        const float cx = tall ? 254.f : 730.f; panel(FxComp, "Compressor", cx, yb, kRight - cx); add(CLow, Split, bandBar(VFx), VFx, nullptr); add(CHigh, Split, bandBar(VFx), VFx, nullptr); btn[BComp] = {cx, yb + 144, 124, 26}; put(FxComp, CPush, 2, 1); put(FxComp, COut, 3, 1); put(FxComp, CMix, 4, 1);
    }
    struct EqPoint { int freq, gain, q; const wchar_t* name; };
    static constexpr int kPoints6 = 6;
    inline static const EqPoint kEqPoints[kPoints6] = {{ELoCut, -1, -1, L"Low cut"}, {ELoF, ELoG, -1, L"Low shelf"}, {E1F, E1G, E1Q, L"Bell 1"}, {E2F, E2G, E2Q, L"Bell 2"}, {EHiF, EHiG, -1, L"High shelf"}, {EHiCut, -1, -1, L"High cut"}};
    Box bandBar(int view) const { return view == VComp ? Box{kLeft, 120, kRight - kLeft, 44} : Box{fxBox[FxComp].x, fxBox[FxComp].y + 34, fxBox[FxComp].w, 70}; }
    bool fxLit(int f) const { static const int mixes[kNumFx13] = {DistMix, PhMix, ChMix, DlMix, RvMix, CMix}; static const int moved2[kNumFx13] = {TOff, TPhase, TChorus, TDelay, TReverb, TOff}; if (f != FxEq) return shown[mixes[f]] > 0 || (moved2[f] && aims(moved2[f])); float v[NumParams]; for (int p = EOn; p <= EHiCut; ++p) v[p] = toReal(p, shown[p]); return eqActive(v); }

    int px(float v) const { return (int)std::lround(v * scale()); }
    void dirty() { all = true; damage.clear(); if (win) win->redraw(); } // everything again
    // Only what changed is drawn again: a knob that turned, the hint line, the level meter. Anything else that changes draws everything.
    void show() { if (!win) return; if (changed() || rest) { rest = false; dirty(); return; } for (const Box& d : damage) win->redrawArea(device(d)); }
    void hurt(const Box& b) { // once, however often it changes before somebody looks: a window that nobody sees is never drawn, and until 1.16 its list grew for as long as something sounded (1.17)
        if (all || b.w <= 0) return; const Box d{b.x - 3, b.y - 3, b.w + 6, b.h + 6}; for (const Box& o : damage) if (o.x == d.x && o.y == d.y && o.w == d.w && o.h == d.h) return;
        if (damage.size() < 64) damage.push_back(d); else rest = true; // too many: everything with the next tick
    }
    bool inDamage(const Box& b) const { if (all) return true; for (const Box& d : damage) if (b.x - 4 < d.x + d.w && d.x < b.x + b.w + 4 && b.y - 4 < d.y + d.h && d.y < b.y + b.h + 4) return true; return false; }
    Area device(const Box& b) const { const int x = std::max(0, (int)std::floor(b.x * scale())), y = std::max(0, (int)std::floor(b.y * scale())); return {x, y, std::min(width(), (int)std::ceil((b.x + b.w) * scale())) - x, std::min(height(), (int)std::ceil((b.y + b.h) * scale())) - y}; }
    static uint32_t mix(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
    static uint32_t bits(float v) { uint32_t u; std::memcpy(&u, &v, 4); return u; }
    static Box reach(const Ctl& c) { const float d = c.t == Mini || c.t == Bend || c.t == Drawbar ? 0.f : c.t == Fader || c.t == Split || c.t == Ruler ? 6.f : 12.f; return {c.b.x - d, c.b.y, c.b.w + 2 * d, c.b.h + (c.t == Ruler ? 6 : 0)}; } // all that a control may draw on: a name can be wider than its knob, and what is held at the end of a line stands half over it (1.17: such an edge was left behind)
    uint32_t lookOf(int i) const { // everything a control's picture depends on
        const Ctl& c = ctls[i]; return mix(mix(2166136261u, bits(shown[c.p])), (drag == i) | (hover == i) << 1 | idle(c.p) << 2 | (shown[FLfo] > 0) << 3 | (shown[EOn] < .5f) << 4 | (shown[LSync] > 0) << 5 | (shown[L2Sync] > 0) << 6 | (shown[L3Sync] > 0) << 7);
    }
    uint32_t others() const { // the rest of the Synth page and the top row: wave pictures, lamps on the tabs, Undo and Redo
        uint32_t h = mix(2166136261u, bits(shown[InsModel])); for (auto& q : kOsc) for (int p : {q.wave, q.pw, q.invert, q.voices, q.table, q.pos}) if (p >= 0) h = mix(h, bits(shown[p]));
        for (int k = 0; k < 3; ++k) h = mix(h, silent(k) | lfoWorks(k) << 1); h = mix(h, bits(shown[SeqOn])); h = mix(h, bits(shown[MMode])); for (int f = 0; f < kNumFx; ++f) h = mix(h, fxLit(f)); return mix(h, (int)past.empty() | (int)future.empty() << 1);
    }
    uint32_t noteLook() const { return editing == VBrowse && tall ? (uint32_t)std::hash<std::wstring>()(noteNow()) : 0; }
    Box noteBox() const { return {kHereX, 502, 296, 4 * 17}; } // the sound in words, at the right of the Browser page
    uint32_t hintLook() const { return hints || noting() || naming ? (uint32_t)std::hash<std::wstring>()(hintText()) : 0; }
    Box hintBox() const { return {16, low() - 23, W - 244, 20}; } // the buttons for the list and the keyboard sit at its end. It is drawn 14 wider: at 150 % words come out a little wider than counted
    float meterLength(int k) const { return std::clamp(((meter[k] > 0 ? 20 * std::log10(meter[k]) : -60) + 48) / 48, 0.f, 1.f) * meterBox().w; }
    Box meterBox() const { return {out.x + 40, out.y + 12, 38, 10}; } // beside the word Out
    bool visible(int b) const {
        if (b <= BPolish || b == BInit || b == BQuick || b == BKeys || b == BList || b == BHome) return true;
        if (b == BOctDown || b == BOctUp) return kbShown; if (b == BTap) return kbShown && host.standalone();
        switch (editing) {
            case VSynth: return b <= BEdit3; case VSeq: return b == BRun || b == BModeSeq || b == BModeArp || b == BModeChop || (chopPage ? b >= BChopMidi && b <= BChopStop && (b != BChopRoll || host.insideFL()) : b == BSeqClear || b == BSeqLine || b == BSeqRoll); case VMorph: return b >= BMOff && b <= BRole6 && ((b != BEarlier && b != BLater) || longSource());
            case VFx: return b == BComp || b == BStyles || b == BEqReset; case VComp: return b == BClose || b == BStyles || (b >= BSolo1 && b <= BSolo3); case VCtl: return b == BClose || b == BPick || b == BMap || b == BCPrev || b == BCNext; case VBrowse: return (b >= BColl && b <= BShowAll) || b == BTry || b == BHear || b == BLikeThis; case VUnison: return b == BClose; default: return b >= BOsc1 && b <= BClose; }
    }
    bool waveOpen() const { return editing >= VOsc1 && editing <= VOsc3; }
    bool isTab(int v) const { return v >= VSynth && v <= VFx; }
    Box editWord(int o) const { const Box& b = waveBox[o]; return {b.x + 248, b.y - 28, 36, 22}; } // the word beside Unison opens the wave as well
    int buttonAt(float x, float y) const { if (editing == VSynth) for (int o = 0; o < kOscs; ++o) if ((o || !model()) && editWord(o).has(x, y)) return BEdit1 + o; for (int b = 0; b < BCount; ++b) if (visible(b) && btn[b].has(x, y)) return b; return -1; }
    static float octave10(float hz) { return std::log(std::max(hz, 1.f) / 20) / 6.9077553f; } // 0 at 20 Hz, 1 at 20 kHz
    static float hzAt(float u) { return 20 * std::exp(6.9077553f * u); }
    float splitX(const Ctl& c) const { return c.b.x + c.b.w * std::clamp(octave10(toReal(c.p, shown[c.p])), 0.f, 1.f); }
    int ctlAt(float x, float y) const {
        int near2 = -1; float best = 10; for (size_t i = 0; i < ctls.size(); ++i) { const Ctl& c = ctls[i]; if ((c.view != VStrip && c.view != editing) || !c.b.has(x, y)) continue; if (c.t != Split) return (int)i; const float d = std::fabs(x - splitX(c)); if (d < best) best = d, near2 = (int)i; }
        return near2;
    }

    int shownFilter() const { return (int)toReal(DlFilter, ins.synth.get(DlFilter)); }
    bool moved() const { return ins.synth.fxOrder() != shownOrder || (shownFilter() == 0) != soft || (ins.synth.get(SeqMode) > .5f) != arpLaid || model() != laidModel || acid() != laidAcid || crossed() != laidCross || pulsed(1) != laidPulse[1] || pulsed(2) != laidPulse[2] || tabled(0) != laidTable[0] || tabled(1) != laidTable[1] || tabled(2) != laidTable[2]; } // the layout no longer fits the settings
    bool acid() const { return (int)toReal(FType, ins.synth.get(FType)) == Filter::Acid24; } // there the Velocity knob is a 303's Accent (1.17)
    void reorder() { if (moved()) relayout(); } // at once, so the next click lands where it looks
    void relayout() {
        const Ctl was = drag >= 0 ? ctls[drag] : Ctl{-1, Knob, {}}; layout();
        if (was.p >= 0) { drag = -1; for (int i = 0; i < (int)ctls.size(); ++i) if (ctls[i].p == was.p && ctls[i].t == was.t && ctls[i].view == was.view) drag = i; if (drag < 0) host.endEdit(was.p); } // the knob in the hand stays there, if the new page still has it
        back.reset(); hover = -1; dirty();
    }
    bool words() { // what was typed into the search box since the last look
        if (editing == VSeq && chopPage) { const std::string q = utf8(win->searchText()); if (q == chopQuery) return false; chopQuery = q; cs.page = 0; chopRefilter(); return true; }
        if (editing == VBrowse) { const std::string q = utf8(win->searchText()); if (q == bf.query) return false; bf.query = q; refilter(); top = 0; showPick(); return true; }
        return false;
    }
    bool changed() {
        bool c = made(); if (drag < 0 && moved()) { relayout(); c = true; }
        for (int d = ins.steps.exchange(0); d; d += d > 0 ? -1 : 1) { if (!stepFound(d > 0 ? 1 : -1)) stepMenu(d > 0 ? 1 : -1); c = true; } // the controller's Next and Previous buttons: the same as the arrows beside the name
        c |= words(); if (editing == VSeq && chopPage) { const float at = ins.synth.chopPosition(); if (at != seenChopAt) { const long round = pictureRound(at); if (at < 0 || seenChopAt < 0 || round != seenRound || pictureKey() != drawnPc) hurt(chopRoll()); else { hurt(playLine(seenChopAt)); hurt(playLine(at)); } seenChopAt = at; seenRound = round; } const int dk = ins.synth.chopDeckState(); if (dk != seenDeck) { seenDeck = dk; hurt(btn[BChopPlay]); hurt(btn[BChopPause]); } }
        if (editing == VSeq && !chopPage) if (const int s = ins.synth.stepNow(); s != seenStep) { for (const int k : {seenStep, s}) if (k >= 0) hurt(rulerStep(k)); seenStep = s; }
        if (editing == VSynth || editing == VBrowse) if (const int f = filterPlace(); f != seenFilter) { for (const int k : {seenFilter, f}) if (k >= 0) hurt(ringLight(k)); seenFilter = f; }
        if (editing == VCtl) { auto& k = controls::state(); if (k.taught >= 0 && k.teach >= 0) { if (k.teach >= controls::TeachPrevious) controls::button(k.teach - controls::TeachPrevious, k.taught); else controls::number(k.teach, k.taught); k.teach = -1; k.taught = -1; c = true; } if (const int u = k.unheard.exchange(-1); u >= 0 && ins.knobs && controls::learn(u)) c = true; if (k.count != heardCount) { heardCount = k.count; heardAt = platform::ticks(); c = true; } if (heardAt && platform::ticks() - heardAt > 700) { heardAt = 0; c = true; } }
        if (editing == VFx && scopeMoved()) hurt(eq); // the live spectrum and the compressor's meters: only their own boxes
        if (editing == VComp || editing == VFx) for (int b = 0; b < 3; ++b) { // the compressor's meters: every step one can see, and the exact place once they rest
            auto& k = ins.synth.compressor(); const float l = k.level[b], m = k.moved[b]; const bool rests = l == last[b][0] && m == last[b][1]; last[b][0] = l; last[b][1] = m;
            if (rests ? l == seen[b][0] && m == seen[b][1] : std::fabs(l - seen[b][0]) <= .2f && std::fabs(m - seen[b][1]) <= .1f) continue;
            seen[b][0] = l; seen[b][1] = m; hurt(bandBar(editing)); if (editing == VComp) { const Box c = compBox(b); hurt({c.x, c.y + 34, 108, 106}); hurt({c.x + 128, c.y + 40, c.w - 128, 82}); }
        }
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != shown[i]) { shown[i] = v; if (i == InsModel || i == O1Oct) chopRefilter(); /* another instrument, other licks */ if (editing != VSynth && editing != VBrowse) c = true; else if (tall && editing == VSynth) { if ((i >= FAtt && i <= ARel) || (i >= FAttC && i <= ADecC)) hurt({kLeft + kCol * (i >= FAttC ? i >= AAttC : i >= AAtt) - 8, kPage, kColW + 16, more()}); if (i == LWave || i == LRate || i == LSync || i == LPitch || i == LFilter || i == LPwm || i == ModWheel || (i >= FLfo && i <= L3Amt2)) for (int k = 0; k < 3; ++k) hurt({lfoX(k) + 90, 284, 126, 28}); } } } // on the Synth and Presets pages only what shows it is drawn again
        if (!aimed) { aimed = true; int k = 0; while (k < 3 && !lfoWorks(k)) ++k; if (k > 2) k = 0; if (k != lfoTab) { lfoTab = k; relayout(); c = true; } } // a preset shows the first LFO that moves something (1.22): in 328 of 1,486 that is not LFO 1
        if (ins.revision != rev) { rev = ins.revision; c = true; cold(); chopsCame(); if (!ownFile.empty() && stem(ownFile, sizeof ins.name) != ins.name) ownFile.clear(); /* another sound came from the host */ if (waveOpen()) { wave = ins.synth.waves[editing].get(); spectrumOf(); } }
        if (editing == VMorph && (mic || (shown[MMode] > .25f && ins.synth.morphPosition() != lastPos))) { if (mic) hurt(map); hurt(morphLine(lastPos)); lastPos = ins.synth.morphPosition(); hurt(morphLine(lastPos)); } // the line that shows the place, or the recording as it grows
        if (kbShown != keysShown(host.standalone()) || tall != listShown() || sized != scale()) { refit(); c = true; } // another window showed or hid the keyboard, or was given another size
        if (const int v = host.typingVelocity(); v != seenVelocity) { if (seenVelocity > 0 && v > 0) say(L"The computer keyboard plays at velocity " + std::to_wstring(v) + L" now. Up and Down change it"); seenVelocity = v; } // the app's Up and Down (C and V until 1.10.2)
        if (kbShown) {
            if (const uint32_t k = keysLook(); k != seenKeys) { seenKeys = k; hurt(keysArea()); }
            if (const float b = ins.synth.bendNow(); b != seenBend) { seenBend = b; hurt(bendBox()); } if (const float m = ins.synth.wheelNow(); m != seenMod) { seenMod = m; hurt(modBox()); }
            if (host.standalone()) if (const uint32_t t = (uint32_t)std::lround(host.tempo() * 10) | (uint32_t)host.midiClock() << 31; t != seenTempo) { seenTempo = t; hurt(tempoArea()); }
        }
        if (&skin() != look) { look = &skin(); back.reset(); heat.reset(); c = true; placeSearch(); } // also when another window changed it
        for (int k = 0; k < 2; ++k) { const float now = std::max(ins.synth.takePeak(k), meter[k] * .86f); meter[k] = now < .002f ? 0 : now; if (const int look = (int)std::ceil(meterLength(k) * scale() * 4) * 2 + (meter[k] >= 1); look != seenMeter[k]) { seenMeter[k] = look; hurt(meterBox()); } } // whenever its length has changed. Until 1.16 it stood still while a quiet sound faded slowly
        if (!c && !all) {
            if (looked.size() != ctls.size() || others() != seenOthers) return true;
            for (size_t i = 0; i < ctls.size(); ++i) if ((ctls[i].view == editing || ctls[i].view == VStrip) && lookOf((int)i) != looked[i]) { looked[i] = lookOf((int)i); hurt(reach(ctls[i])); }
            if (const uint32_t h = hintLook(); h != seenHint) { seenHint = h; Box b = hintBox(); b.w += 16; hurt(b); }
            if (const uint32_t n = noteLook(); n != seenNote) { seenNote = n; hurt(noteBox()); } // until 1.18 the note stood still while automation or a controller changed the effects it names
        }
        return c;
    }

    // ---------- mouse ----------
    void setParam(int p, float n) { if (p == Variance && !cs.player) { cs.player = 1; pushChops(); } /* a bass phrase from before 1.16 gets its player */ host.edit(p, std::clamp(n, 0.f, 1.f)); show(); }
    void bare(int p, float n) { host.beginEdit(p); setParam(p, n); host.endEdit(p); }
    void once(int p, float n) { // repeated nudges of one control count as a single step for Undo
        const uint32_t t = platform::ticks(); if (lastOnce != p || t - lastTime > 900) snapshot();
        lastOnce = p; lastTime = t; if (p == DlFree) freeTime(); bare(p, n);
    }
    void freeTime() { if (toReal(DlTime, ins.synth.get(DlTime)) != kFreeTime) bare(DlTime, 1); }

    // ---------- the keyboard under the window (since 1.6): keys for the mouse, the two wheels, and the app's tempo ----------
    static constexpr int kWhites = 29, kKeys = 49, kTopBase = 72; // four octaves and a C; the lowest C goes from MIDI 0 up to 72
    enum { NoDrag, KeysDrag, BendDrag, ModDrag, TempoDrag };
    int height() const { return (int)std::lround((low() + (kbShown ? KB : 0)) * scale()); }
    Box bendBox() const { return {18, low() + 12.f, 26, 72}; }
    Box modBox() const { return {52, low() + 12.f, 26, 72}; }
    Box keysBox() const { return {170, low() + 12.f, (host.standalone() ? W - 104.f : W - 16.f) - 170, KB - 24.f}; }
    Box keysArea() const { const Box k = keysBox(); return {k.x, k.y - 8, k.w, k.h + 8}; } // with the bar that shows what the computer keyboard plays
    Box tempoBox() const { return {W - 92.f, low() + 28.f, 76, 30}; }
    Box tempoArea() const { return {W - 92.f, low() + 8.f, 76, 50}; }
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
    Box hoverBox(int h) const { return editing == VSynth && h >= kEnvHover && h < kEnvHover + 2 * kEnvPoints ? Box{envPoint((h - kEnvHover) / kEnvPoints, (h - kEnvHover) % kEnvPoints).X - 8, envPoint((h - kEnvHover) / kEnvPoints, (h - kEnvHover) % kEnvPoints).Y - 8, 16, 16} : editing == VBrowse ? homeBox(h) : editing == VSeq && chopPage && h >= 4000 && h < 4026 ? h < 4010 ? chopSet(h - 4000) : flairBox((h - 4010) / 4, (h - 4010) % 4) : Box{}; } // what lights up under the mouse by itself (1.17: on Axechops it did so only when something else was drawn, and on Presets a row stayed lit when the mouse left the window)
    void under(int h, bool inEq) { // the mouse is over something else now, or over nothing
        if (h == hover && inEq == overEq) return; const bool plain = plainHover(h) && plainHover(hover) && !inEq && !overEq; if (plain) { hurt(hoverBox(hover)); hurt(hoverBox(h)); } hover = h; overEq = inEq; if (plain) show(); else dirty();
    }
    std::wstring stripHint(int h) const {
        if (h == 3000) return host.typingKeys() >= 0 ? L"Click a key to play it. Or type the letters on the keys: Left and Right move an octave, Up and Down set the velocity (" + std::to_wstring(host.typingVelocity()) + L"), Tab holds the notes"
                                                     : L"Click a key to play it, softer near its back, louder at its front. Slide across the keys to play one after another";
        if (h == 3001) return L"Pitch bend: drag up or down. It springs back when you let go. Settings chooses how far it bends";
        if (h == 3002) return std::wstring(L"Mod wheel: drag up to ") + (wheelDoes() == WheelRotor ? L"speed up the rotary speaker" : wheelDoes() == WheelCutoff ? L"open the filter" : L"add vibrato") + L". It stays where you leave it, a double-click sets it to zero. Settings chooses what it does";
        return host.midiClock() ? L"A MIDI clock sets the tempo now. Without one, the tempo here is used" : L"Tempo for the sequencer, arpeggiator, delay and synced LFOs. Drag up or down, use the wheel, or double-click to type it";
    }
    void tap() { // the tempo from the last few clicks; a pause of two seconds starts again
        const uint32_t t = platform::ticks(); if (!taps.empty() && t - taps.back() > 2000) taps.clear(); taps.push_back(t); if (taps.size() > 6) taps.erase(taps.begin());
        if (taps.size() >= 2) { const double beat = (taps.back() - taps.front()) / 1000. / (taps.size() - 1); if (beat > 0) host.setTempo(std::clamp(std::round(600 / beat) / 10, 20., 300.)); }
    }
    void refit() { // size and keyboard belong to every open window; the boxes for typing go along with what they stand on
        letGo(); endTyping(false); kbShown = keysShown(host.standalone()); tall = listShown(); sized = scale(); layout(); top = std::clamp(rowStart(top), 0, lastTop()); showPick(); back.reset(); hover = -1; win->resize(width(), height()); host.resized(width(), height()); placeSearch();
    }
    // The corner at the bottom right sizes the window under the mouse (1.17); until then only Settings did.
    static constexpr int kCornerHover = 2999; bool sizing = false, fitting = false, slipped = false; /* a host may take the mouse while it fits its own window to ours: that is not the end of the drag */ float cornerX = 0, cornerY = 0; // from the mouse to the corner itself, in window pixels
    Box cornerBox() const { return {W - 16.f, low() + (kbShown ? KB : 0) - 16.f, 16, 16}; }
    bool atCorner(float x, float y) const { return cornerBox().has(x, y); }
    void sizeTo(float x, float y) { // window pixels. The window keeps its shape, so the mouse's place on the diagonal counts
        const float w = W, h = low() + (kbShown ? KB : 0);
#ifdef __APPLE__ // a Mac counts from the window's bottom, which moves while it grows: an event from a moment ago would push it on by itself
        const float to = x / w; (void)y; (void)h;
#else
        const float to = (x * w + y * h) / (w * w + h * h);
#endif
        const float next = std::clamp((int)std::lround(to * 100), 100, kLargest) / 100.f; if (next == gScale) return; gScale = next; fitting = true; refit(); fitting = false; if (slipped) { slipped = false; win->capture(true); }
    }
    void corner(Graphics& g) {
        const Box b = cornerBox(); if (!inDamage(b)) return; const Color c = hover == kCornerHover || sizing ? skin().words : skin().quiet; Pen p(c, 1.2f);
        for (const float d : {4.f, 8.f, 12.f}) g.DrawLine(&p, b.x + b.w - 2 - d, b.y + b.h - 2, b.x + b.w - 2, b.y + b.h - 2 - d);
    }
    void placeSearch() { if (editing == VBrowse) homeSearch(); else if (editing == VSeq && chopPage) chopSearch(); }
    void showList(bool on) { gList = on; platform::remember("Preset list", on); refit(); }
    void showKeys(bool on) { gKeys[host.standalone()] = on; platform::remember(host.standalone() ? "App keyboard" : "Keyboard", on); refit(); } // other windows follow at their next look
    void wheelDraw(Graphics& g, const Box& b, float v, bool centred) { // a wheel as a wide slider: a slot, the value, the cap
        if (!inDamage(b)) return; const float span = b.h - 12, y = centred ? b.y + b.h / 2 - v * span / 2 : b.y + b.h - 6 - v * span, from = centred ? b.y + b.h / 2 : b.y + b.h;
        fill(g, b, skin().field); fill(g, {b.x, std::min(y, from), b.w, std::fabs(from - y)}, skin().accent); if (centred) fill(g, {b.x - 5, b.y + b.h / 2 - 1, 4, 2}, skin().quiet); cap(g, b.x + b.w / 2, y, b.w, false);
    }
    void keyboard(Graphics& g) {
        const int fl = host.insideFL() ? 0 : -1; auto name = [&](int n) { return L"C" + std::to_wstring(n / 12 + fl); }; // FL Studio calls middle C C5, others C4
        wheelDraw(g, bendBox(), ins.synth.bendNow(), true); wheelDraw(g, modBox(), ins.synth.wheelNow(), false);
        text(g, L"Bend", {8, low() + 86.f, 46, 16}, type::Body, skin().quiet); text(g, L"Mod", {42, low() + 86.f, 46, 16}, type::Body, skin().quiet);
        text(g, name(kbBase) + L" \x2013 " + name(kbBase + kKeys - 1), {86, low() + 14.f, 76, 20}, type::Body, skin().words);
        button(g, BOctDown, L"\x2212"); button(g, BOctUp, L"+"); text(g, L"Octave", {86, low() + 74.f, 76, 16}, type::Body, skin().quiet);
        if (inDamage(keysArea())) {
            const Box k = keysBox(); fill(g, k, skin().blackKey); // the gaps between the white keys show it
            for (int n = 0; n < kKeys; ++n) if (!black(n)) { const Box b = keyBox(n); const bool l = lit(kbBase + n); fill(g, {b.x + .5f, b.y, b.w - 1, b.h}, l ? skin().accent : skin().key); if (n % 12 == 0) text(g, name(kbBase + n), {b.x, b.y + b.h - 17, b.w, 15}, type::Small, l ? skin().onAccent : skin().keyWord); }
            for (int n = 0; n < kKeys; ++n) if (black(n)) { const Box b = keyBox(n); fill(g, b, lit(kbBase + n) ? skin().accent : skin().blackKey); }
            if (const int t = host.typingKeys(); t >= 0) { // the keys the computer keyboard plays: a line over them, and since 1.10.2 the letter that plays each one
                const int lo = std::max(t, kbBase), hi = std::min(t + host.typingSpan() - 1, kbBase + kKeys - 1);
                if (lo <= hi) { const Box a = keyBox(lo - kbBase), b = keyBox(hi - kbBase); fill(g, {a.x, k.y - 6, b.x + b.w - a.x, 3}, skin().quiet); }
                for (int n = lo; n <= hi; ++n) { const std::wstring c = host.typingLetter(n - t); if (c.empty()) continue; const Box b = keyBox(n - kbBase); const bool bl = black(n);
                    text(g, c, {b.x, b.y + b.h - (bl ? 17 : 34), b.w, 15}, type::Small, lit(n) ? skin().onAccent : bl ? skin().key : skin().blackKey, StringAlignmentCenter, FontStyleBold); }
            }
        }
        if (host.standalone()) {
            text(g, host.midiClock() ? L"MIDI clock" : L"Tempo", {W - 92.f, low() + 8.f, 76, 18}, type::Body, host.midiClock() ? skin().words : skin().quiet);
            const Box t = tempoBox(); if (inDamage(t)) fill(g, t, skin().field); wchar_t s[16]; std::swprintf(s, 16, L"%.1f", host.tempo()); text(g, s, t, type::Title, skin().words, StringAlignmentCenter, FontStyleBold); button(g, BTap, L"Tap");
        }
    }

    void down(float x, float y, bool shift) {
        if (kbShown && y >= low()) { stripDown(x, y); return; }
        if (editing == VSeq && !chopPage && grid.has(x, y)) { snapshot(); win->capture(true); drawing = true; stepDown(x, y); return; }
        if ((grab = titleAt(x, y)) >= 0) { byPanel = false; grabbed = false; grabX = x; win->capture(true); dirty(); return; }
        if ((grab = panelAt(x, y)) >= 0) { byPanel = true; grabbed = false; strayed = false; grabX = x; lastY = y; over = grab; startOrder = ins.synth.fxOrder(); win->capture(true); dirty(); return; }
        if (editing == VFx && eq.has(x, y)) { const int k = pointAt(x, y); if (k < 0) return; if (k != eqPick) { eqPick = k; relayout(); } snapshot(); win->capture(true); eqDrag = true; lastX = x; lastY = y; const EqPoint& q = kEqPoints[k]; eqOff[0] = x - pointX(k); eqOff[1] = y - pointY(k); host.beginEdit(q.freq); if (q.gain >= 0) host.beginEdit(q.gain); dirty(); return; }
        if (waveOpen() && plot.has(x, y)) { snapshot(); win->capture(true); drawing = true; lastX = x; lastY = y; anchorX = x; anchorY = y; base = wave; draw(x, y, shift); return; }
        if (const int k = envAt(x, y); k >= 0) { snapshot(); win->capture(true); envGrab = k; envHold(k, true); dirty(); return; }
        const int b = buttonAt(x, y);
        if (b >= 0) { press(b); return; }
        if (editing == VBrowse && browserDown(x, y)) return;
        if (editing == VSeq && chopPage && chopDown(x, y)) return;
        if (editing == VCtl && page.has(x, y)) { auto& k = controls::state(); const int at = hardwareAt(x, y); k.taught = -1; k.teach = at == k.teach ? -1 : at; dirty(); return; }
        const int c = ctlAt(x, y);
        if (c < 0) return;
        if (ctls[c].t == Select) { choose(c); return; }
        if ((ctls[c].t == Mini || ctls[c].t == Bend) && !beside(miniBar(ctls[c]), x)) return; // its name and its number are no part of the bar: until 1.21 a click there threw it to 0 or 100 %
        drag = c; dragV = ins.synth.get(ctls[c].p); lastX = x; lastY = y;
        snapshot(); win->capture(true); if (ctls[c].t == Fader) morphOn(); host.beginEdit(ctls[c].p); if (ctls[c].t == Ruler) endPattern(x); if (ctls[c].t == Fader) slideTo(ctls[c], x); if (ctls[c].t == Mini || ctls[c].t == Bend) miniTo(ctls[c], x); show();
    }
    void slideTo(const Ctl& c, float x) { setParam(c.p, (x - c.b.x - 14) / (c.b.w - 28)); }
    static Box miniBar(const Ctl& c) { if (c.t == Bend) return {c.b.x + 78, c.b.y, c.b.w - 84, c.b.h}; return {c.b.x + 78, c.b.y, c.b.w - 78 - 44, c.b.h}; } // a Mini's bar, between its name and its value
    static bool beside(const Box& b, float x) { return x >= b.x - 8 && x < b.x + b.w + 8; } // the handle stands half over the bar's ends
    void miniTo(const Ctl& c, float x) { const Box b = miniBar(c); float v = (x - b.x) / b.w; if (c.t == Bend && std::fabs(v - .5f) < .03f) v = .5f; setParam(c.p, v); } // the middle is easy to hit
    // Effects trade places by their tiles: once the mouse passes the middle of a neighbour, the two swap. A click alone switches the effect on or off.
    int titleAt(float x, float y) const { if (editing == VFx) for (int f = 0; f < kNumFx; ++f) if (fxTile[f].has(x, y)) return f; return -1; }
    // An effect's panel title can be dragged too: dropped on another effect, it takes that effect's place in the signal path. The panels
    // stay where they are and the tiles show the new order while the mouse moves; back over its own panel, nothing changes.
    bool strayed = false; /* it was dragged, if only a little */ bool onName(int f, float x, float y) const { const Box& b = fxBox[f]; for (const auto& s : secs) if (s.fx == f) return Box{b.x - 4, b.y, type::width(wideText(s.title), type::Title) + 16, 28}.has(x, y) || Box{b.x + b.w - 34, b.y, 18, 28}.has(x, y); return false; } // the name and the lamp of an effect switch it, as its tile does (1.22)
    int panelAt(float x, float y) const { if (editing == VFx) for (int f = 0; f < kNumFx; ++f) if (Box{fxBox[f].x, fxBox[f].y, fxBox[f].w, 28}.has(x, y)) return f; return -1; }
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
        if (kbDrag) { stripMove(x, y, shift); return; } if (rolling) { if (rolling == 1) rollTo(y); else letterTo(y); return; }
        if (grab >= 0) { if (byPanel) { strayed |= std::fabs(x - grabX) > 5 || std::fabs(y - lastY) > 5; dropOn(x, y); } else if (grabbed || std::fabs(x - grabX) > 5) slide(x); return; }
        if (eqDrag) { pointTo(x, y); return; } if (envGrab >= 0) { envTo(x, y); return; }
        if (drawing) { if (editing == VSeq) stepPaint(x, y); else draw(x, y, shift); return; }
        if (drag >= 0 && ctls[drag].t == Ruler) { endPattern(x); return; }
        if (drag >= 0 && ctls[drag].t == Fader) { slideTo(ctls[drag], x); return; }
        if (drag >= 0 && (ctls[drag].t == Mini || ctls[drag].t == Bend)) { miniTo(ctls[drag], x); return; }
        if (drag >= 0 && ctls[drag].t == Split) { const Ctl& c = ctls[drag]; const float gap = std::log(1.5f) / 6.9077553f, u = (x - c.b.x) / c.b.w, other = octave10(toReal(c.p == CLow ? CHigh : CLow, shown[c.p == CLow ? CHigh : CLow])); setParam(c.p, toNorm(c.p, hzAt(c.p == CLow ? std::min(u, other - gap) : std::max(u, other + gap)))); return; }
        if (drag >= 0) {
            const Type t = ctls[drag].t; const float range = t == Slider ? ctls[drag].b.h - 48 : t == Drawbar ? kBarWay : 170.f, way = t == Drawbar ? y - lastY : (lastY - y) + (t == Slider ? 0 : (x - lastX) * .5f); // a drawbar is pulled down for more
            dragV = std::clamp(dragV + way / range * (shift ? .12f : 1.f), 0.f, 1.f);
            lastX = x; lastY = y; if (ctls[drag].p == DlFree) freeTime(); setParam(ctls[drag].p, t == Drawbar && !shift ? std::round(dragV * 8) / 8 : dragV); return;
        }
        if (atCorner(x, y)) { under(kCornerHover, false); win->cursor(PanelWindow::Corner); return; }
        const int b = buttonAt(x, y), c = b >= 0 ? -1 : ctlAt(x, y), title = b >= 0 || c >= 0 ? -1 : titleAt(x, y), panel = b >= 0 || c >= 0 || title >= 0 ? -1 : panelAt(x, y), h = b >= 0 ? 1000 + b : title >= 0 ? 2000 + title : panel >= 0 ? 2100 + panel : c >= 0 ? c : kbShown && y >= low() ? stripAt(x, y) : editing == VSeq && chopPage && chopAt(x, y) >= 0 ? 4000 + chopAt(x, y) : editing == VBrowse ? besideAt(x, y) ? kBesideHover : homeAt(x, y) : envAt(x, y) >= 0 ? kEnvHover + envAt(x, y) : workAt(x, y);
        const bool inEq = editing == VFx && h < 0 && eq.has(x, y); under(h, inEq);
        win->cursor(waveOpen() && plot.has(x, y) ? PanelWindow::Cross : panel >= 0 ? onName(panel, x, y) ? PanelWindow::Hand : PanelWindow::Move : title >= 0 || (c >= 0 && (ctls[c].t == Ruler || ctls[c].t == Split)) ? PanelWindow::Sides : (editing == VSeq && !chopPage && grid.has(x, y)) || (editing == VSeq && chopPage && chopAt(x, y) >= 0) || (editing == VCtl && b < 0 && hardwareAt(x, y) >= 0) || h >= 1000 || (c >= 0 && (ctls[c].t == Select || ctls[c].t == Mini || ctls[c].t == Bend)) ? PanelWindow::Hand : PanelWindow::Arrow);
    }
    void up() {
        if (sizing) { sizing = false; platform::remember("Scale", (int)std::lround(gScale * 100)); hurt(cornerBox()); }
        if (kbDrag) { letGo(); show(); } rolling = 0;
        if (grab >= 0) { const int f = grab; grab = over = -1; if (grabbed) host.stateChanged(); else if (!byPanel || (!strayed && onName(f, grabX, lastY))) toggle(f); byPanel = false; dirty(); }
        if (eqDrag) { eqDrag = false; const EqPoint& q = kEqPoints[eqPick]; host.endEdit(q.freq); if (q.gain >= 0) host.endEdit(q.gain); dirty(); }
        if (drag >= 0) { const int p = ctls[drag].p; drag = -1; host.endEdit(p); show(); }
        if (envGrab >= 0) { const int k = envGrab; envGrab = -1; envHold(k, false); dirty(); }
        if (drawing) { drawing = false; host.stateChanged(); dirty(); }
        win->capture(false);
    }
    bool dbl(float x, float y) { if (typesTempo(x, y)) { askTempo(tempoBox()); return true; } return reset(x, y, false); }
    // Sets back what is under the mouse. Not `all`: only where a second click is no part of the work, as it is on a slider that goes to the mouse, a marker or a list.
    bool reset(float x, float y, bool all) {
        if (kbShown && y >= low()) { if (!modBox().has(x, y)) return false; ins.synth.setWheel(0); show(); return true; }
        if ((waveOpen() && plot.has(x, y)) || (editing == VSeq && !chopPage && grid.has(x, y)) || buttonAt(x, y) >= 0) return false;
        if (editing == VFx && eq.has(x, y)) { const int k = pointAt(x, y); if (k < 0) return false; resetPoint(k); return true; }
        const int c = ctlAt(x, y); if (c < 0 || (!all && (ctls[c].t == Select || ctls[c].t == Ruler || ctls[c].t == Fader))) return false;
        once(ctls[c].p, defaultNorm(ctls[c].p)); return true;
    }
    // The parameter behind whatever is under the mouse, or -1. Buttons that switch a parameter count too.
    int paramAt(float x, float y) const {
        switch (buttonAt(x, y)) {
            case -1: break;
            case BSeq: if (cs.on) return -1; return SeqOn;
            case BRun: return chopPage ? -1 : SeqOn; // on the page of Axechops it is the phrase's switch, which is no parameter (1.22)
            case BModeSeq: case BModeArp: return SeqMode;
            case BMorph: case BMOff: case BMStab: case BMLoop: return MMode; case BFx: case BSynth: return -1;
            case BSettings: return -1;
            case BEdit1: case BEdit2: case BEdit3: return kOsc[buttonAt(x, y) - BEdit1].wave;
            default: return -1;
        }
        const int c = ctlAt(x, y); if (c >= 0) return ctls[c].p;
        if (editing == VFx) { for (int f = 0; f < kNumFx; ++f) if (fxTile[f].has(x, y) || Box{fxBox[f].x, fxBox[f].y, fxBox[f].w, 28}.has(x, y)) return mixOf(f); // an effect's tile or title: its mix
            if (eq.has(x, y)) { const int k = pointAt(x, y); if (k >= 0) return kEqPoints[k].gain >= 0 ? kEqPoints[k].gain : kEqPoints[k].freq; } }
        return -1;
    }
    void right(float x, float y) {
        if (editing == VBrowse && browserRight(x, y)) return;
        if (buttonAt(x, y) == BName) { presetMenu(); return; } // the quick menu
        if (editing == VCtl && page.has(x, y)) { const int at = hardwareAt(x, y); if (at >= 0 && win->popup({{1, L"Back to the factory number"}}, px(x), px(y)) == 1) controls::number(at, -1); dirty(); return; }
        const int param = paramAt(x, y); if (param < 0 || drag >= 0 || grab >= 0 || drawing || eqDrag) return;
        const auto here = alive; if (host.paramMenu(param, *win, px(x), px(y)) || !*here) return; // the host's own menu: it may close the window under it
        if (win->popup({{1, L"Reset to default"}}, px(x), px(y)) == 1) once(param, defaultNorm(param));
    }
    // Whole steps out of what the wheel turned. A touchpad and a freely spinning wheel send many small parts of one: rounded one by one they moved nothing (until 1.16).
    float rolled = 0; int rolledOn = -1;
    int notches(int on, float d) { if (on != rolledOn || rolled * d < 0) rolled = 0; rolledOn = on; rolled += d; const int n = (int)(rolled + (rolled < 0 ? -.001f : .001f)); rolled -= (float)n; return n; }
    int listAt(float x, float y) const { return kbShown && y >= low() ? -1 : editing == VSeq && chopPage && chopList().has(x, y) ? 0 : listBox().has(x, y) ? 1 : -1; } // the phrases, the presets, or no list
    void scrollList(int l, float rows) { const int n = notches(NumParams + l, rows); int& at = l ? top : cs.page; const int was = at; at = std::clamp(at - n * (l ? std::max(1, across()) : 1), 0, std::max(0, l ? lastTop() : (int)chopFound.size() - kChRows)); if (at != was) dirty(); }
    void wheel(float x, float y, float d, bool fine) {
        if (drag >= 0 || drawing || eqDrag || kbDrag) return;
        if (kbShown && y >= low()) { if (modBox().has(x, y)) ins.synth.setWheel(std::clamp(ins.synth.wheelNow() + d * .05f, 0.f, 1.f)); else if (host.standalone() && tempoBox().has(x, y)) host.setTempo(std::clamp(std::round((host.tempo() + d * (fine ? .1 : 1)) * 10) / 10, 20., 300.)); show(); return; }
        if (editing == VBrowse && Box{12 + kSideW, kSideY, kSideW, foot() - kSideY}.has(x, y)) { const int n = notches(NumParams + 2, d * 3), was = sideTop; sideTop -= n; sideLayout(); if (sideTop != was) dirty(); return; }
        if (const int l = listAt(x, y); l >= 0) { scrollList(l, d * 3); return; }
        if (editing == VFx && eq.has(x, y)) { int k = pointAt(x, y); if (k < 0) k = eqPick; if (kEqPoints[k].q >= 0) { if (k != eqPick) { eqPick = k; relayout(); } once(kEqPoints[k].q, ins.synth.get(kEqPoints[k].q) - d * (fine ? .01f : .05f)); } return; }
        const int c = ctlAt(x, y); if (c < 0) return;
        const int p = ctls[c].p; const ParamInfo& i = kParams[p];
        if (isSync(p) || isTarget(p)) { const int n = notches(p, d), most = (int)i.hi; if (!n) return; int k = 0; while (k < most && shownAt(p, k) != (int)toReal(p, ins.synth.get(p))) ++k; once(p, toNorm(p, (float)shownAt(p, std::clamp(k - n, 0, most)))); return; }
        const float step = i.kind == Kind::Choice ? 1 / i.hi : p == O2Semi || p == O3Semi ? 1 / 24.f : isBar(p) ? fine ? .025f : .125f : isCount(p) ? 1 / 15.f : fine ? .005f : .03f;
        once(p, ins.synth.get(p) + d * (i.kind == Kind::Choice ? -step : step));
    }
    int menuAt(const Box& b, const std::vector<std::wstring>& items, int current) {
        std::vector<MenuItem> m; for (size_t i = 0; i < items.size(); ++i) m.push_back({(int)i + 1, items[i], (int)i == current});
        return popup(m, b) - 1;
    }
    // ---------- waves ----------
    static std::string waveFolder() { std::error_code e; const fs::path d = fs::u8path(platform::documents()) / "TapparSAW" / "Waves"; fs::create_directories(d, e); return d.u8string(); }
    static const wchar_t* waveName(int osc, int w) { static const wchar_t* a[] = {L"Saw", L"Square", L"Triangle", L"Drawn", L"Punch Saw", L"Wavetable"}; static const wchar_t* b[] = {L"Saw", L"Pulse", L"Triangle", L"Sine", L"Drawn", L"Punch Saw", L"Wavetable"}; return osc ? b[w] : a[w]; }
    bool superSaw(int osc) const { const OscParams& q = kOsc[osc]; return toReal(q.wave, ins.synth.get(q.wave)) == 0 && toReal(q.voices, ins.synth.get(q.voices)) > 1.5f; }
    MenuItem ownWaves(std::vector<std::string>& files) {
        files = filesIn(waveFolder(), ".wav"); MenuItem m{0, L"My waves"};
        for (size_t i = 0; i < files.size(); ++i) { MenuItem it{100 + (int)i, wideText(stem(files[i], 200).c_str())}; it.newColumn = i && i % 25 == 0; m.sub.push_back(it); }
        if (files.empty()) { MenuItem none{0, L"Use Save in the wave editor to add one"}; none.grayed = true; m.sub.push_back(none); } return m;
    }
    // The vowel waves (1.10), ids 60 to 69: a sung A, E, I, O and U, for a low voice and a high voice.
    static MenuItem vowelWaves(bool high) { MenuItem m{0, high ? L"Vowels, high voice" : L"Vowels, low voice"}; for (int i = 0; i < 5; ++i) m.sub.push_back({60 + 5 * high + i, kVowelNames[i]}); return m; }
    static MenuItem chipWaves() { MenuItem m{0, L"Game chips"}; for (int i = 0; i < kChipWaves; ++i) m.sub.push_back({70 + i, kChipNames[i]}); return m; } // 1.20, ids 70 to 79
    MenuItem tableWaves(int osc) const { MenuItem m{0, L"Moving wavetables"}; const bool on = tabled(osc); const int now = (int)toReal(kOsc[osc].table, ins.synth.get(kOsc[osc].table)); m.checked = on; for (int i = 0; i < rows::kCount; ++i) m.sub.push_back({300 + i, wideText(kTableNames[i]), on && now == i}); return m; } // 1.24
    void waveMenu(int osc, const Box& b) {
        const OscParams& q = kOsc[osc]; const int now = (int)toReal(q.wave, ins.synth.get(q.wave)), drawn = osc ? kDrawn2 : kDrawn1; const bool flipped = ins.synth.get(q.invert) > .5f, playing = osc == 0 && model() > 0;
        std::vector<MenuItem> m{{1, L"Super Saw", !playing && superSaw(osc)}, {2, L"Saw", !playing && now == 0 && !superSaw(osc)}, {2 + drawn + 1, waveName(osc, drawn + 1), !playing && now == drawn + 1}}; for (int i = 1; i <= drawn; ++i) m.push_back({2 + i, waveName(osc, i), !playing && now == i});
        std::vector<std::string> files; m.push_back(MenuItem::line()); m.push_back(tableWaves(osc)); m.push_back(ownWaves(files)); m.push_back(vowelWaves(false)); m.push_back(vowelWaves(true)); m.push_back(chipWaves());
        if (osc == 0) { m.push_back(MenuItem::line()); for (const auto& f : instrumentMenu()) m.push_back(f); }
        m.push_back(MenuItem::line()); m.push_back({50, L"Invert", flipped});
        const int r = popup(m, b);
        if (r >= 200 && r < 200 + kNumInstruments) { pickModel(r - 200); return; }
        if (r == 1) { snapshot(); auto least = [&](int p, float v) { if (ins.synth.get(p) < .05f) bare(p, v); }; bare(q.wave, 0); bare(q.voices, toNorm(q.voices, 7)); bare(q.shape, 0); bare(q.stack, 0); least(q.detune, .35f); least(q.mix, .7f); least(q.width, .7f); } // seven voices around the note, as on the original
        else if (r == 2) { snapshot(); bare(q.wave, 0); bare(q.voices, 0); }
        else if (r >= 300 && r < 300 + rows::kCount) { snapshot(); bare(q.wave, toNorm(q.wave, (float)(osc ? kTable2 : kTable1))); bare(q.table, toNorm(q.table, (float)(r - 300))); }
        else if (r > 2 && r < 50) once(q.wave, toNorm(q.wave, (float)(r - 2)));
        else if (r == 50) once(q.invert, flipped ? 0.f : 1.f);
        else if (r >= 60 && r < 60 + kVowelWaves) useWave(vowelWaveAt(r - 60), osc);
        else if (r >= 70 && r < 70 + kChipWaves) useWave(chipWave(r - 70), osc);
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
        static const struct { const wchar_t* name; std::vector<int> models; } groups[] = {{L"Electric pianos", {MTine, MReed, MFm, MStage, MClav}}, {L"Pianos", {MGrand, MUpright, MFelt}}, {L"Guitars", {MNylon, MSteel, MParlour, MTwelve, MSingleCoil, MHumbucker, MJazzGuitar, MUkulele, MMandolin, MBanjo, MSitar}},
            {L"Basses, harp and pizzicato", {MBass, MPluckBass, MHarp, MPizz}}, {L"FM bass and bell", {MFmBass, MFmBell}}, {L"Organ", {MOrgan}}};
        std::vector<MenuItem> out; const int now = model();
        if (heldModel(now)) { out.push_back({200 + now, wideText(kInstruments[now]), true}); out.push_back(MenuItem::line()); } // brass, bowed strings and woodwinds: until 1.16. A project that plays one keeps it, but there is no picking one anew
        for (const auto& g : groups) { if (g.models.size() == 1) { out.push_back({200 + g.models[0], g.name, g.models[0] == now}); continue; } MenuItem f{0, g.name}; for (int m : g.models) { MenuItem it{200 + m, wideText(kInstruments[m]), m == now}; it.grayed = !modelBuilt(m); f.sub.push_back(it); } out.push_back(f); }
        return out;
    }
    void pickModel(int m) { snapshot(); bare(InsModel, toNorm(InsModel, (float)m)); for (int k = 0; k < 6; ++k) bare(Ins1 + k, kModels[m].def[k]); relayout(); }
    void loadWave(const std::string& path, int osc) {
        std::vector<uint8_t> d; std::vector<float> m; double rate = 44100; Wave w;
        if (!readFile(path, d, 64 << 20) || !(wavePoints(d.data(), d.size(), w) || (readAudio(d.data(), d.size(), m, rate) && waveFromAudio(m, rate, w)))) { win->message(L"That file could not be read as a wave. Use a WAV or MP3."); return; }
        useWave(w, osc);
    }
    void useWave(const Wave& w, int osc) { // the oscillator plays it as its drawn wave
        snapshot(); const OscParams& q = kOsc[osc]; ins.synth.waves[osc].set(w); if (toReal(q.wave, ins.synth.get(q.wave)) != (osc ? kDrawn2 : kDrawn1)) bare(q.wave, toNorm(q.wave, (float)(osc ? kDrawn2 : kDrawn1)));
        if (editing == osc) { wave = w; spectrumOf(); } host.stateChanged(); dirty();
    }
    void waveFiles() {
        std::vector<std::string> files; std::vector<MenuItem> m{ownWaves(files), vowelWaves(false), vowelWaves(true), chipWaves(), MenuItem::line(), {1, L"Open a file..."}, {2, L"Open wave folder"}}; const int r = popup(m, btn[BWLoad]);
        if (r == 1) { const std::string f = win->askOpen({"wav", "mp3"}); if (!f.empty()) loadWave(f, editing); } else if (r == 2) platform::reveal(waveFolder()); else if (r >= 60 && r < 60 + kVowelWaves) useWave(vowelWaveAt(r - 60), editing); else if (r >= 70 && r < 70 + kChipWaves) useWave(chipWave(r - 70), editing); else if (r >= 100 && (size_t)(r - 100) < files.size()) loadWave(files[r - 100], editing);
    }
    void saveWave() {
        const std::string f = win->askSave(waveFolder(), "My wave", "wav"); if (f.empty()) return;
        if (!writeFile(f, waveToWav(wave))) win->message(L"The wave could not be saved there. Try another folder.");
    }

    void choose(int c) {
        for (int o = 0; o < kOscs; ++o) if (ctls[c].p == kOsc[o].wave) { waveMenu(o, selectBox(ctls[c])); return; }
        const int p = ctls[c].p; if (kParams[p].hi == 1) { once(p, ins.synth.get(p) > .5f ? 0.f : 1.f); return; } // on or off needs no menu
        std::vector<MenuItem> m; const int now = (int)toReal(p, ins.synth.get(p));
        for (int k = 0; k <= (int)kParams[p].hi; ++k) { const int i = shownAt(p, k); if ((isSync(p) && i == kSongSync) || (isTarget(p) && k && groupOf(k) != groupOf(k - 1))) m.push_back(MenuItem::line()); m.push_back({i + 1, isTarget(p) && i == TOutput ? std::wstring(L"Output (pumping)") : wideText(kParams[p].choices[i]), i == now}); }
        const int r = popup(m, selectBox(ctls[c])) - 1;
        if (r >= 0) once(p, toNorm(p, (float)r));
    }
    // An LFO's tempos: 8 bars came last (1.17), so it is saved as the last one, and stands where it belongs, after Free.
    static bool isSync(int p) { return p == LSync || p == L2Sync || p == L3Sync; }
    static int shownAt(int p, int place) { return isTarget(p) ? kTargetOrder[place].target : !isSync(p) || !place ? place : place == 1 ? kNumSyncs - 1 : place - 1; }
    // What LFO 2 and 3 can move, by kind (1.22): pitch, filter, loudness and place, oscillators, effects, movement. It is saved in the order of `Target`.
    struct Place { int target, group; }; static bool isTarget(int p) { return p == L2To || p == L2To2 || p == L3To || p == L3To2; } static int groupOf(int place) { return kTargetOrder[place].group; }
    static constexpr Place kTargetOrder[kNumTargets] = {{TOff, 0}, {TCutoff, 1}, {TReso, 1}, {TDrive, 1}, {THiPass, 1}, {TOutput, 2}, {TVolume, 2}, {TPan, 2}, {TPitch, 3}, {TPitch2, 3}, {TPitch3, 3}, {TPulse, 4}, {TDetune, 4}, {TStack, 4}, {TLevel1, 4}, {TLevel2, 4}, {TLevel3, 4}, {TSub, 4}, {TNoise, 4}, {TTable, 4}, {TCross, 4}, {TMorph, 4},
        {TDist, 5}, {TPhase, 5}, {TChorus, 5}, {TDelay, 5}, {TReverb, 5}, {TRate1, 6}, {TRoll, 6}};
    void preset(int i) {
        i = (i + kNumPresets) % kNumPresets; snapshot(); ownFile.clear(); if (i) { kind = kPresets[i].category; heldNotes = !kPresets[i].sequence; remember(std::string("Factory/") + kPresets[i].name); } tagsNow = builtInTags(i);
        { const Synth::Change all(ins.synth); ins.loadPresetExtras(i);
          // through the host, so automation recording and undo see it
          applyPreset(i, [&](int p, float v) { if (!playersChoice(p) && v != ins.synth.get(p)) bare(p, v); }); }
        aimed = false; reorder(); host.stateChanged(); host.loaded(); follow(); dirty();
    }
    void follow() { if (editing == VBrowse && !trying) { pick = rowNow(); showPick(); } } // the Presets page lights what was loaded some other way
    int presetIndex() const { return presetNamed(ins.name); }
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
    BrowseFilter bf; int coll = 0, pick = -1, top = 0, nearTo = -1; int counts[4][32] = {}; std::vector<std::string> favs, recents; Tags tagsNow; bool hearAll = false, trySound = platform::setting("Play on click", 1) != 0;
    bool browsed = false, /* presets are being tried: the newest step for Undo is the sound from before */ trying = false, noUndo = false, twiceNow = false, waits = false; float waitX = 0, waitY = 0; // waits: Ctrl and a press on a control, not yet a click or a drag
   
    static constexpr int kChipHover = 5000, kRowHover = 5600, kEnvHover = 4900, kBesideHover = 4890; static constexpr float kBrTop = 144, kBrRow = 23, kFindX = kLeft, kFindW = 300, kListX = 332, kListW = 460, kHereX = 812;
    // Two lists lead to the presets (1.18; 35 chips in four groups before): the kind of sound, then what there is of that kind. One click chooses, a second one on it lets go, Ctrl adds.
    enum { ByKind = 4 }; struct Chip { int list, i; Box b; int n; }; std::vector<Chip> chips; float chipHead[2] = {}; int kindCount[16] = {}, sideTop = 0, sideAll = 0; // list: ByKind, ByStyle or ByLike. n: how many presets
    enum Kinds { KAll, KBass, KLead, KSynth, KPad, KPluck, KKeys, KGuitar, KVoice, KFx, KFav, KRecent, KMine }; inline static const wchar_t* const kKinds[] = {L"All sounds", L"Bass", L"Lead", L"Synth", L"Pad", L"Plucks", L"Keys", L"Guitars", L"Voices", L"FX & Risers", L"Favorites", L"Recent", L"My presets"};
    static int roleOf(int kind) { static const int8_t role[] = {-1, 0, 2, 1, 3, 4, 7, -1, 6, 5, -1, -1, -1}; return kind <= KMine ? role[kind] : -1; } bool guitars = false;
    int kindNow() const { if (guitars) return KGuitar; if (bf.favourites) return KFav; if (bf.recent) return KRecent; if (coll >= 2) return KMine + coll - 2; for (int k = KBass; k <= KFx; ++k) if (roleOf(k) >= 0 && bf.roles == 1u << roleOf(k)) return k; return bf.roles ? -1 : KAll; }
    void chooseKind(int k) { if (k == kindNow()) k = KAll; const std::string q = bf.query; const int played = bf.played; const uint32_t traits = bf.traits; bf = BrowseFilter(); bf.query = q; bf.played = played; bf.traits = traits; coll = k >= KMine ? 2 + k - KMine : 0; nearTo = -1; guitars = k == KGuitar; bf.favourites = k == KFav; bf.recent = k == KRecent; if (roleOf(k) >= 0) bf.roles = 1u << roleOf(k); sideTop = 0; }
    static constexpr float kSideRow = 22, kSideY = 108, kSideW = 152; // the two lists, 4 apart
    bool isGuitar(const Row& r) const { return r.tags.like >= 0 && !std::strcmp(kLikes[r.tags.like], "Guitar"); }
    void sideLayout() { // after every search: only what there is
        chips.clear(); float y = kSideY; const int own = std::max(1, (int)colls.size() - 2);
        for (int k = KAll; k < KMine + own; ++k) { if (k == KBass || k == KFav) y += 8; if (y + kSideRow > foot() - 4) break; chips.push_back({ByKind, k, {8, y, kSideW, kSideRow}, k <= KMine + own && k < 16 ? kindCount[k] : 0}); y += kSideRow; }
        std::vector<Chip> all; auto from = [&](int list, int n) { std::vector<int> v; for (int i = 0; i < n; ++i) if (counts[list][i] > 0 || (list == ByLike ? bf.likes : bf.styles) >> i & 1) v.push_back(i); std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return counts[list][a] > counts[list][b]; }); for (int i : v) all.push_back({list, i, {}, counts[list][i]}); };
        if (!guitars) from(ByLike, kNumLikes); const size_t firstStyle = all.size(); from(ByStyle, kNumStyles);
        sideAll = (int)all.size() + 2; const int fit = (int)((foot() - 4 - kSideY) / kSideRow); sideTop = std::clamp(sideTop, 0, std::max(0, sideAll - fit)); chipHead[0] = chipHead[1] = -100;
        for (int k = 0, at = -sideTop; k <= (int)all.size(); ++k) { // a heading over each list, in the row before it
            if (k == 0 && firstStyle) { if (at >= 0 && at < fit) chipHead[0] = kSideY + kSideRow * at; ++at; } if (k == (int)firstStyle) { if (at >= 0 && at < fit) chipHead[1] = kSideY + kSideRow * at; ++at; }
            if (k < (int)all.size()) { if (at >= 0 && at < fit) { all[k].b = {12 + kSideW, kSideY + kSideRow * at, kSideW, kSideRow}; chips.push_back(all[k]); } ++at; }
        }
    }
    // Names from left to right, row by row: two in a row (1.18; one column of 15 before). Whole rows scroll, so a name stays in its column: `top` is always the first of a row
    int across() const { return editing == VBrowse ? 2 : 0; } int deep() const { return tall ? 25 : 15; } int inView() const { return across() * deep(); } int lastTop() const { const int n = std::max(1, across()); return std::max(0, ((int)found.size() - inView() + n - 1) / n * n); } int rowStart(int k) const { const int n = std::max(1, across()); return k / n * n; }
    // The letters beside the list (1.18): a click or a drag along them goes to the first preset with that one. '#' stands for numbers. Not where the order is another one
    static constexpr int kLetters = 27; bool letters() const { return editing == VBrowse && nearTo < 0 && !bf.recent && bf.query.empty() && lastTop() > 0; }
    Box letterBox(int k) const { const Box l = listBox(); const float h = l.h / kLetters; return {l.x + l.w - 25, l.y + h * k, 16, h}; }
    int letterOf(int row) const { const char c = rows[found[row]].name.empty() ? '0' : browse::lower(rows[found[row]].name.substr(0, 1))[0]; return c >= 'a' && c <= 'z' ? c - 'a' + 1 : (unsigned char)c > 127 ? kLetters - 1 : 0; }
    void letterTo(float y) { const int want = std::clamp((int)((y - listBox().y) / letterBox(0).h), 0, kLetters - 1); int at = 0; while (at < (int)found.size() && letterOf(at) < want) ++at; at = std::clamp(rowStart(at), 0, lastTop()); if (at != top) { top = at; dirty(); } }
    Box listBox() const { return editing == VBrowse ? Box{kListX, kBrTop, kListW, kBrRow * deep()} : Box{}; }
    Box rowBox(int k) const { const Box l = listBox(); const float w = (l.w - (letters() ? 26 : 10)) / std::max(1, across()); const int n = std::max(1, across()); return {l.x + w * (k % n), l.y + kBrRow * (k / n), w, kBrRow}; }
    Box searchBox() const { return {kListX + 12, 110, 300, 26}; }
    static float chipWidth(const char* s) { return std::ceil(type::width(wideText(s), type::Body)) + 16; }
    template <class A> void homeLayout(A&& add) { // the list hangs from the edge between what finds a sound and what the chosen one is
        secs.push_back({"Find", {kLeft, kTop + 2, 220, 24}, -1, VBrowse, false}); secs.push_back({"Presets", {kListX + 12, kTop + 2, 70, 24}, -1, VBrowse, false}); secs.push_back({"This sound", {kHereX, kTop + 2, 200, 24}, -1, VBrowse, false});
        sideLayout();
        btn[BShowAll] = {244, kRow1, 72, 22}; btn[BColl] = {476, kRow1, 144, 22}; btn[BPlayed] = {624, kRow1, 156, 22}; btn[BTry] = {656, 110, 124, 26};
        btn[BHear] = {kHereX, 460, 144, 32}; btn[BLikeThis] = {kHereX + 148, 460, 144, 32};
        add(Cutoff, Big, Box{kHereX - 8, 172, 128, 140}, VBrowse, nullptr);
        const int* slot = homeSlot(); for (int i = 0; i < 6; ++i) add(slot[i], Knob, Box{936 + 56.f * (i % 3), 196 + 64.f * (i / 3), 56, 60}, VBrowse, slot[i] >= Ins1 && slot[i] <= Ins6 ? insLabel(model(), slot[i] - Ins1) : nullptr);
        static const int mixes[5] = {DistMix, PhMix, ChMix, DlMix, RvMix}; static const wchar_t* names[5] = {L"Distortion", L"Phaser", L"Chorus", L"Delay", L"Reverb"};
        for (int k = 0; k < 5; ++k) add(mixes[k], Mini, Box{kHereX, 328 + 24.f * k, 292, 24}, VBrowse, names[k]);
        if (tall) for (int i = 0; i < 4; ++i) { add(FAtt + i, Slider, Box{kHereX + 36.f * i, 604, 36, 122}, VBrowse, nullptr); add(AAtt + i, Slider, Box{kHereX + 148 + 36.f * i, 604, 36, 122}, VBrowse, nullptr); }
    }
    // The six knobs beside the Cutoff: what makes the sound. For the classic synth sounds that is the first oscillator's stack.
    const int* homeSlot() const { static const int saw[6] = {O1Detune, O1Mix, O1Width, SubLevel, NoiseLevel, Glide}, real[6] = {Ins1, Ins2, Ins3, Ins4, Ins5, Ins6}; return model() ? real : saw; } // a real instrument's own six (1.11)
    std::wstring slotName() const { if (const int m = model()) return wideText(kInstruments[m]); return wideText(kParams[kOsc[0].wave].choices[std::clamp((int)toReal(kOsc[0].wave, ins.synth.get(kOsc[0].wave)), 0, (int)kParams[kOsc[0].wave].hi)]); }
    static std::string favFile() { return (fs::u8path(presetFolder()).parent_path() / "Favourites.txt").u8string(); }
    static std::string recentFile() { return (fs::u8path(presetFolder()).parent_path() / "Recent.txt").u8string(); }
    std::string favKey(const Row& r) const { if (r.preset) return std::string("Factory/") + r.name; return fileKey(r.file); }
    static std::string fileKey(const std::string& f) { std::error_code e; return fs::relative(fs::u8path(f), fs::u8path(presetFolder()), e).generic_u8string(); }
    bool isFav(const Row& r) const { const std::string k = favKey(r); return std::find(favs.begin(), favs.end(), k) != favs.end(); }
    // The lists are shared by every TapparSAW that is open, so one that is about to change is read again first, or it would lose what another window put there (1.17)
    static void readList(const std::string& file, std::vector<std::string>& to) { std::ifstream f(fs::u8path(file)); if (!f) return; to.clear(); std::string l; while (std::getline(f, l) && to.size() < 5000) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.compare(0, 8, "Factory/")) l = std::string("Factory/") + nameNow(l.c_str() + 8); if (!l.empty()) to.push_back(l); } }
    static void writeList(const std::string& file, const std::vector<std::string>& v) { std::vector<uint8_t> d; for (const auto& s : v) { d.insert(d.end(), s.begin(), s.end()); d.push_back('\n'); } writeFile(file, d); }
    static void toggle(const std::string& file, std::vector<std::string>& list, const std::string& key) { // as the window showed it when it was clicked
        const bool was = std::find(list.begin(), list.end(), key) != list.end(); readList(file, list); list.erase(std::remove(list.begin(), list.end(), key), list.end()); if (!was) list.push_back(key); writeList(file, list);
    }
    void loadFavs() { readList(favFile(), favs); readList(recentFile(), recents); }
    void toggleFav(const Row& r) { toggle(favFile(), favs, favKey(r)); refilter(); dirty(); }
    void remember(const std::string& key) { // Recent: the presets loaded lately, newest first
        if (!recents.empty() && recents.front() == key) return; readList(recentFile(), recents);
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
        found.clear(); std::memset(counts, 0, sizeof counts); std::memset(kindCount, 0, sizeof kindCount); BrowseFilter open; open.played = bf.played; open.traits = bf.traits; const browse::Typed typed = typedWords(bf.query); std::vector<char> named(rows.size()); BrowseFilter rest = bf; rest.query.clear(); // the words are looked for once in each preset
        for (int i = 0; i < (int)rows.size(); ++i) {
            const Row& r = rows[i]; if (!typed.in(searchedIn(r.name, r.tags, builtInWords(r.preset)))) continue;
            if (browseMatch(r.name, r.tags, false, open)) { // how many each kind has, whichever is chosen
                ++kindCount[KAll]; for (int k = KBass; k <= KFx; ++k) if (roleOf(k) >= 0 && r.tags.role == roleOf(k)) ++kindCount[k]; if (isGuitar(r)) ++kindCount[KGuitar]; if (isFav(r)) ++kindCount[KFav]; if (recentAt(r) >= 0) ++kindCount[KRecent]; if (r.coll >= 2 && KMine + r.coll - 2 < 16) ++kindCount[KMine + r.coll - 2]; }
            if (!inColl(r) || (bf.recent && recentAt(r) < 0) || (guitars && !isGuitar(r))) continue; const bool fav = bf.favourites && isFav(r); named[i] = typed.in(browse::plain(r.name));
            if (browseMatch(r.name, r.tags, fav, rest)) found.push_back(i);
            if (r.tags.role >= 0 && browseMatch(r.name, r.tags, fav, rest, ByRole)) ++counts[ByRole][r.tags.role];
            if (browseMatch(r.name, r.tags, fav, rest, ByStyle)) for (int s = 0; s < kNumStyles; ++s) counts[ByStyle][s] += r.tags.styles >> s & 1;
            if (r.tags.like >= 0 && browseMatch(r.name, r.tags, fav, rest, ByLike)) ++counts[ByLike][r.tags.like];
            if (browseMatch(r.name, r.tags, fav, rest, ByTrait) && (r.tags.traits & bf.traits) == bf.traits) for (int t = 0; t < kNumTraits; ++t) counts[ByTrait][t] += r.tags.traits >> t & 1; // character words add up
        }
        if (nearTo >= 0 && nearTo < (int)rows.size()) { std::vector<std::pair<float, int>> d; for (int i : found) d.push_back({i == nearTo ? -1e9f : apart(rows[i], rows[nearTo]), i}); std::stable_sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.first < b.first; }); for (size_t k = 0; k < d.size(); ++k) found[k] = d[k].second; }
        else if (bf.recent) std::stable_sort(found.begin(), found.end(), [&](int a, int b) { return recentAt(rows[a]) < recentAt(rows[b]); });
        else std::stable_sort(found.begin(), found.end(), [&](int a, int b) { const Row &p = rows[a], &q = rows[b]; if (named[a] != named[b]) return named[a] > named[b]; /* first those that are called so (1.17) */ return browse::lower(p.name) < browse::lower(q.name); });
        pick = rowNow(); top = std::clamp(rowStart(top), 0, lastTop()); sideLayout();
    }
    int rowNow() const { // where the sound that plays now is in the list, or -1
        const int n = presetIndex();
        for (int k = 0; k < (int)found.size(); ++k) { const Row& r = rows[found[k]]; if ((r.preset && r.preset == n && ownFile.empty()) || (!r.preset && r.file == ownFile)) return k; }
        return -1;
    }
    int rowOf() const { const int n = presetIndex(); for (int i = 0; i < (int)rows.size(); ++i) if ((rows[i].preset && rows[i].preset == n && ownFile.empty()) || (!rows[i].preset && rows[i].file == ownFile)) return i; return -1; } // the sound that plays now, in all rows
    void showPick() { if (pick < 0) return; if (pick < top) top = rowStart(pick); if (inView() && pick >= top + inView()) top = rowStart(pick) - inView() + across(); }
    void homeOpen() { loadFavs(); buildRows(); refilter(); showPick(); homeSearch(); } // each time the page shows: own presets may have come or gone
    void homeSearch() { if (!win) return; inkFields(); openSearch(searchBox(), bf.query, L"Search names and tags"); }
    void endTrying(bool keep) { // Enter keeps what was tried, Esc brings back the sound from before
        if (!keep && browsed && !past.empty()) { const Was w = std::move(past.back()); past.pop_back(); comeBack(w); refilter(); showPick(); }
        browsed = false; dirty();
    }
    void tryRow(int k, bool hearIt = false) { // plays the k-th sound of the list; one Undo covers all the trying
        if (k < 0 || k >= (int)found.size()) return; const Row& r = rows[found[k]];
        noUndo = browsed; trying = true; if (r.preset) preset(r.preset); else openPreset(r.file); trying = false; noUndo = false;
        browsed |= fresh; pick = k; showPick(); if (hearIt || hearAll || (trySound && !ins.synth.songPlaying() && !ins.synth.played())) hear(hearIt || hearAll); dirty();
    }
    // ‹ and ›: through the list the browser shows, when something is chosen there
    bool stepFound(int d) {
        if (!bf.any() && !guitars && coll == 0 && nearTo < 0 && editing != VBrowse) return false; /* the list in view is the one to step through (1.18) */ if (rows.empty()) { loadFavs(); buildRows(); } if (!bf.recent || found.empty()) refilter(); /* Recent keeps its order meanwhile: each sound tried becomes the newest */ if (found.empty()) return false;
        const int k = pick < 0 ? (d > 0 ? 0 : (int)found.size() - 1) : (pick + d + (int)found.size()) % (int)found.size();
        if (editing == VBrowse) { tryRow(k); return true; }
        const Row& r = rows[found[k]]; if (r.preset) preset(r.preset); else openPreset(r.file); pick = k; if (hearAll) hear(); return true;
    }
    bool key(int k) { // one of PanelEvents::SearchKey. False: it has no use here
        if (words()) dirty(); // an arrow right after the last letter goes by all of them
        if (editing == VSeq && chopPage) { chopKey(k); return true; }
        if (editing != VBrowse) return false;
        if (k == PanelEvents::Enter || k == PanelEvents::Escape) { const bool had = browsed; endTrying(k == PanelEvents::Enter); win->searchBlur(); return had; } // done with looking: the keys play again
        const int step = k == PanelEvents::Up ? -1 : k == PanelEvents::Down ? 1 : k == PanelEvents::PageUp ? -inView() : inView(); if (found.empty()) return true;
        tryRow(std::clamp(pick < 0 ? (step > 0 ? 0 : (int)found.size() - 1) : pick + step, 0, (int)found.size() - 1)); return true;
    }
    uint32_t& chipBits(int list) { return list == ByRole ? bf.roles : list == ByStyle ? bf.styles : list == ByLike ? bf.likes : bf.traits; }
    bool added = false; /* Ctrl was down */ bool chipOn(const Chip& c) const { if (c.list == ByKind) return c.i == kindNow(); const uint32_t b = c.list == ByRole ? bf.roles : c.list == ByStyle ? bf.styles : c.list == ByLike ? bf.likes : bf.traits; return (b >> c.i & 1) != 0; }
    int homeAt(float x, float y) const { // what the mouse is over on the Presets page, as a hover number
        if (editing == VBrowse) for (size_t k = 0; k < chips.size(); ++k) if (chips[k].b.has(x, y)) return kChipHover + (int)k;
        for (int k = 0; k < inView(); ++k) if (rowBox(k).has(x, y) && top + k < (int)found.size()) return kRowHover + k;
        return -1;
    }
    Box homeBox(int h) const { if (h >= kRowHover && h < kRowHover + inView()) return rowBox(h - kRowHover); if (h >= kChipHover && h < kChipHover + (int)chips.size()) return chips[h - kChipHover].b; return {}; }
    int rolling = 0; // 1: the bar beside the presets is in the hand (1.18: until then it only showed the place), 2: the letters
    void rollTo(float y) { const Box l = listBox(); const float h = std::max(16.f, l.h * inView() / std::max<size_t>(1, found.size())); const int at = std::clamp(rowStart((int)std::lround((y - l.y - h / 2) / std::max(1.f, l.h - h) * lastTop())), 0, lastTop()); if (at != top) { top = at; dirty(); } }
    bool besideAt(float x, float y) const { return listBox().has(x, y) && lastTop() > 0 && x >= (letters() ? letterBox(0).x : listBox().x + listBox().w - 10); } // the letters and the bar at the list's right edge
    bool browserDown(float x, float y) {
        if (const Box l = listBox(); l.has(x, y) && x >= l.x + l.w - 10) { if (lastTop() > 0) { rolling = 1; win->capture(true); rollTo(y); } return true; }
        if (letters() && x >= letterBox(0).x && listBox().has(x, y)) { rolling = 2; win->capture(true); letterTo(y); return true; }
        const int h = homeAt(x, y); if (h < 0) return false;
        if (h >= kRowHover) { const int k = h - kRowHover; if (x < rowBox(k).x + 24) toggleFav(rows[found[top + k]]); else tryRow(top + k, twiceNow); return true; }
        const Chip c = chips[h - kChipHover]; if (c.list == ByKind) chooseKind(c.i); else { uint32_t& v = chipBits(c.list); const uint32_t bit = 1u << c.i; v = v & bit ? v & ~bit : added ? v | bit : bit; nearTo = -1; } refilter(); top = 0; showPick(); dirty(); return true;
    }
    bool browserRight(float x, float y) { const int h = homeAt(x, y); if (h < kRowHover) return h >= 0; tagMenu(found[top + h - kRowHover], x, y); return true; }
    std::wstring homeHint(int h) const {
        if (h >= kRowHover) { const Row& r = rows[found[top + h - kRowHover]]; std::wstring n = noteOf(r); // whole sentences only, as many as the line has room for
            for (size_t end; type::width(wideText(r.name.c_str()) + L": " + n, type::Body) > hintBox().w && n.size() > 1 && (end = n.rfind(L". ", n.size() - 2)) != std::wstring::npos;) n.erase(end);
            return wideText(r.name.c_str()) + (n.empty() ? L": click to load it and play it. Double-click to hear its phrase. The star makes it a favorite, a right-click shows more" : L": " + n); }
        const Chip& c = chips[h - kChipHover]; const std::wstring many = counted((size_t)c.n) + (c.n == 1 ? L" preset" : L" presets");
        if (c.list == ByKind) return (c.i >= KMine && c.i - KMine + 2 < (int)colls.size() ? wideText(colls[c.i - KMine + 2].c_str()) : std::wstring(kKinds[std::min(c.i, (int)KMine)])) + L": " + many;
        return wideText((c.list == ByStyle ? kStyles : kLikes)[c.i]) + L": " + many + L" of what is chosen on the left. Click again to let go, Ctrl+click for more than one";
    }
    // Hear it: a few bars that suit the sound, in the song's or the app's tempo. A bass line for basses, chords for pads, keys and synths,
    // a line for leads and an arpeggio for plucks, from the Axechops phrases of the genre nearest its style. A sound that plays a pattern
    // of its own, or an effect, holds a chord or a note instead.
    // A click on a preset plays one note, long enough to know the sound by (since 1.19): C5 as FL Studio counts, C3 for a bass.
    void hear(bool phrase = true) { ins.synth.hear(heard(phrase)); }
    std::vector<Synth::HearNote> heard(bool phrase) {
        const int r = rowOf(); const Tags t = r >= 0 ? rows[r].tags : tagsNow; const int role = t.role; std::vector<Synth::HearNote> v;
        const ChopSettings now = ins.synth.chops(); const bool own = ins.synth.get(SeqOn) > .5f || now.on, line = role == 0 || role == 2 || role == 5; // Bass, Lead, FX & Risers: one note at a time
        if (now.on && now.lent) { v.push_back({0, 15.5, 48 + (now.key >= 0 ? now.key : (int)kChops[now.chop].root), .8f}); } // half of its own lick, in the key it was written in (1.16)
        else if (!own && !phrase) v.push_back({0, role == 3 || role == 5 ? 7.5 : 3., role == 0 ? 36 : 60, .8f});
        else if (own || role == 5 || role == 3) { const int root = role == 0 ? 33 : role == 2 || role == 5 ? 57 : 45; if (line) v.push_back({0, 7.5, root, .8f}); else for (int k : {0, 7, 12, 15}) v.push_back({0, 7.5, root + k, .75f}); }
        else {
            static const int8_t genreOf[kNumStyles] = {0, 0, 2, 2, 2, 1, 1, 0, 1, 1, 1, 3, 3, 3, 1, 2, 4, 4, 1}; int genre = 1; for (int s = 0; s < kNumStyles; ++s) if (t.styles >> s & 1) { genre = genreOf[s]; break; }
            const int want = role == 0 ? 0 : role == 2 ? 2 : role == 4 ? 3 : 1; std::vector<int> fit; for (int i = 0; i < kNumPhrases; ++i) if (kChops[i].role == want && kChops[i].genre == genre && !(genre == 4 && kChops[i].sub == 2)) fit.push_back(i); // rock without its country phrases
            if (fit.empty()) for (int i = 0; i < kNumPhrases; ++i) if (kChops[i].role == want) fit.push_back(i);
            uint32_t hash = 2166136261u; for (const char* c = ins.name; *c; ++c) hash = (hash ^ (uint8_t)*c) * 16777619u; // the same sound always plays the same phrase
            ChopSettings p; p.chop = fit.empty() ? 0 : fit[hash % fit.size()]; p.key = 9; p.flair = 0;
            for (const ChopEvent& e : chopNotes(p, 9)) if (e.at < 8) v.push_back({e.at, std::min(e.len, 8 - e.at), e.note, e.vel});
        }
        return v;
    }
    void hearStop() { if (ins.synth.hearing()) ins.synth.hear({}); }
    void tagMenu(int i, float x, float y) { // a favourite, and the tags of own presets
        Row& r = rows[i]; std::vector<MenuItem> m{{1, isFav(r) ? L"Remove from favorites" : L"Add to favorites"}};
        if (!r.preset) {
            MenuItem role{0, L"Role"}, style{0, L"Style"}, like{0, L"Sounds like"};
            for (int c = 0; c < kNumCategories; ++c) role.sub.push_back({100 + c, wideText(kCategories[c]), r.tags.role == c});
            for (int s = 0; s < kNumStyles; ++s) style.sub.push_back({200 + s, wideText(kStyles[s]), (r.tags.styles >> s & 1) != 0});
            for (int l = 0; l < kNumLikes; ++l) like.sub.push_back({300 + l, wideText(kLikes[l]), r.tags.like == l});
            m.push_back(MenuItem::line()); m.push_back(role); m.push_back(style); m.push_back(like); m.push_back({2, L"Plays by itself", r.tags.sequence}); m.push_back(MenuItem::line()); m.push_back({3, L"Show the file"});
        }
        const int c = win->popup(m, px(x), px(y)); if (c <= 0) return;
        if (c == 1) { toggleFav(r); return; } if (c == 3) { platform::revealFile(r.file); return; }
        Tags t = r.tags; if (c == 2) t.sequence = !t.sequence; else if (c >= 300) t.like = t.like == c - 300 ? -1 : c - 300; else if (c >= 200) t.styles ^= 1u << (c - 200); else if (c >= 100) t.role = c - 100;
        std::vector<uint8_t> d; PresetMeta meta; if (!readFile(r.file, d, kMostFile)) return; d.resize(splitPreset(d.data(), d.size(), meta)); meta.tags = tagsText(t);
        if (!writeFile(r.file, presetFile(d, meta))) { win->message(L"That preset could not be changed. Is its folder read-only?"); return; }
        r.tags = t; if (r.file == ownFile) tagsNow = t; refilter(); dirty();
    }
    // the tags a sound saved now gets: those of the sound it came from, its category and whether it plays a sequence
    Tags tagsFor(const std::string& category) const { Tags t = tagsNow; const int b = builtIn(category); if (b >= 0) t.role = b; const bool steps = ins.synth.get(SeqOn) > .5f; t.sequence = steps || (cs.on && cs.lent); t.plays = cs.on && cs.lent ? PlaysPhrase : steps && ins.synth.get(SeqMode) > .5f ? PlaysArp : PlaysSteps; return t; }
    void star(Graphics& g, float cx, float cy, float r, bool filled, Color c) { // drawn: fonts do not all have the star
        if (!inDamage({cx - r, cy - r, 2 * r, 2 * r})) return; PointF v[10]; for (int i = 0; i < 10; ++i) { const float a = -1.5707963f + i * .62831853f, q = i % 2 ? r * .45f : r; v[i] = PointF(cx + q * std::cos(a), cy + q * std::sin(a)); }
        GraphicsPath p; p.AddPolygon(v, 10); if (filled) { SolidBrush b(c); g.FillPath(&b, &p); } else { Pen o(c, 1.1f); g.DrawPath(&o, &p); }
    }
    static std::string kindLine(const Tags& t, bool styles) { // "Lead · Supersaw · Trance, Progressive"
        std::string s = t.role >= 0 ? kCategories[t.role] : ""; auto add = [&](const std::string& w) { if (!w.empty()) s += (s.empty() ? "" : " \xC2\xB7 ") + w; };
        if (t.like >= 0) add(kLikes[t.like]); if (t.sequence) add(kPlays[t.plays]);
        if (styles) { std::string st; for (int i = 0; i < kNumStyles; ++i) if (t.styles >> i & 1) st += (st.empty() ? "" : ", ") + std::string(kStyles[i]); add(st); }
        return s;
    }
    static constexpr const wchar_t* kPlayed[] = {L"All ways to play", L"Played only", L"Sequences only", L"Arpeggios only", L"Axechops only"};
    void patternIcon(Graphics& g, float x, float cy, int plays, Color c) { // plays by itself: four steps of a pattern, an arpeggio that climbs, or two notes of a phrase
        SolidBrush b(c); if (plays == PlaysPhrase) { g.FillEllipse(&b, x, cy + 2, 5.f, 4.f); g.FillEllipse(&b, x + 9, cy + 1, 5.f, 4.f); g.FillRectangle(&b, x + 3.5f, cy - 5, 1.5f, 9.f); g.FillRectangle(&b, x + 12.5f, cy - 6, 1.5f, 9.f); const PointF beam[4] = {PointF(x + 3.5f, cy - 5), PointF(x + 14, cy - 6), PointF(x + 14, cy - 3), PointF(x + 3.5f, cy - 2)}; g.FillPolygon(&b, beam, 4); return; }
        const float h[4] = {12, 6, 9, 4}; for (int i = 0; i < 4; ++i) if (plays == PlaysArp) g.FillRectangle(&b, x + 4.f * i, cy + 2 - 3.f * i, 3.f, 4.f); else g.FillRectangle(&b, x + 4.f * i, cy + 6 - h[i], 3.f, h[i]);
    }
    float traitWords(Graphics& g, uint32_t traits, int most, float x, const Box& b, float size, const Color* one) { // the character words from x on, each in the color of its family, or all in one; returns where they end
        int n = 0; for (int i : kTelling) if (n < most && traits >> i & 1) { if (n++) { const std::wstring dot = L" \u00B7 "; text(g, dot, {x, b.y, type::width(dot, size) + 2, b.h}, size, one ? *one : skin().quiet, StringAlignmentNear); x += type::width(dot, size) + 3; }
            const std::wstring w = wideText(kTraits[i]); text(g, w, {x, b.y, type::width(w, size) + 3, b.h}, size, one ? *one : skin().family[kFamily[i]], StringAlignmentNear); x += type::width(w, size); }
        return x;
    }
    static std::string traitLine(uint32_t traits, int most) { std::string s; int n = 0; for (int i : kTelling) if (n < most && traits >> i & 1) { s += (s.empty() ? "" : " \xC2\xB7 ") + std::string(kTraits[i]); ++n; } return s; }
    std::wstring noteNow() const { return wideText(soundNote([&](int p) { return toReal(p, shown[p]); }).c_str()); } // the sound as it is now, with what was turned
    std::wstring noteOf(const Row& r) const { if (!r.preset) return {}; const std::wstring own = r.tags.sequence && r.tags.plays == PlaysPhrase ? L"Holds a phrase of its own: one key plays all of it. " : L""; float v[NumParams]; applyPreset(r.preset, [&](int p, float x) { v[p] = toReal(p, x); }); return own + wideText(soundNote([&](int p) { return v[p]; }).c_str()); }
    static std::vector<std::wstring> wrapped(const std::wstring& s, float size, float w, size_t most) { // in lines of at most w; the last one ends in dots if there is more
        std::vector<std::wstring> v; std::wstring l; size_t at = 0;
        while (at < s.size()) { size_t e = s.find(L' ', at); if (e == std::wstring::npos) e = s.size(); const std::wstring word = s.substr(at, e - at), next = l.empty() ? word : l + L" " + word;
            if (!l.empty() && type::width(next, size) > w) { if (v.size() + 1 == most) { v.push_back(l + L" " + s.substr(at)); return v; } v.push_back(l); l = word; } else l = next; at = e + 1; }
        if (!l.empty()) v.push_back(l); return v;
    }
    void listDraw(Graphics& g) {
        for (int k = 0; k < inView() && top + k < (int)found.size(); ++k) {
            const Box b = rowBox(k); if (!inDamage(b)) continue; const Row& r = rows[found[top + k]]; const bool on = top + k == pick, fav = isFav(r); listRow(g, b, on, hover == kRowHover + k);
            const Color main = on ? skin().onAccent : skin().words, side = on ? skin().onAccent : skin().quiet; star(g, b.x + 18, b.y + b.h / 2 + .5f, 6.f, fav, fav ? main : on ? skin().onAccent : skin().off);
            const std::wstring name = fit(wideText(r.name.c_str()), type::Body, b.w - 38); left(g, name, {b.x + 31, b.y, b.w - 34, b.h}, main); const float at = b.x + 31 + type::width(name, type::Body);
            if (r.tags.sequence) patternIcon(g, b.x + b.w - 21, b.y + b.h / 2, r.tags.plays, on ? skin().onAccent : skin().pattern);
            const bool lead = r.coll >= 2 || (!bf.roles && !guitars && r.tags.role >= 0); const std::string first = r.coll >= 2 ? colls[r.coll] : !lead ? std::string() : r.tags.role == 5 ? std::string("FX") : std::string(kCategories[r.tags.role]); // its role while all are shown, and its character, where the name leaves room for them
            const int most = lead ? 1 : 2; const uint32_t traits = r.coll >= 2 ? 0 : r.tags.traits; const std::wstring role = wideText((first + (lead && traits ? " \xC2\xB7 " : "")).c_str()), all = role + wideText(traitLine(traits, most).c_str()); const float end = b.x + b.w - (r.tags.sequence ? 27 : 7), gap = lead && traits ? 3.f : 0.f, w = type::width(all, type::Small) + gap; // gap: the blank behind the dot, which the ruler makes too narrow
            if (!all.empty() && at + 10 + w <= end) { if (lead) text(g, role, {end - w, b.y, type::width(role, type::Small) + 3, b.h}, type::Small, side, StringAlignmentNear); traitWords(g, traits, most, end - w + type::width(role, type::Small) + gap, b, type::Small, on ? &side : nullptr); }
        }
        if (letters()) { bool has[kLetters] = {}; for (int i = 0; i < (int)found.size(); ++i) has[letterOf(i)] = true; const int from = letterOf(top), to = letterOf(std::min((int)found.size(), top + inView()) - 1);
            for (int k = 0; k < kLetters; ++k) text(g, k ? std::wstring(1, (wchar_t)(L'A' + k - 1)) : L"#", letterBox(k), type::Small, !has[k] ? skin().off : k >= from && k <= to ? skin().words : skin().quiet, StringAlignmentCenter, k >= from && k <= to ? FontStyleBold : FontStyleRegular); }
        scroll(g, listBox(), inView(), (int)found.size(), top);
    }
    // ---------- the envelopes as pictures, beside their sliders in a tall window (1.18, 1.22) ----------
    // Each time has a third of the width to itself, as far along as its slider is, so that a stab and a pad both show. The points are dragged: attack sideways, decay sideways and sustain up, release sideways.
    static constexpr float kStage = 58; static constexpr int kEnvPoints = 5; int envGrab = -1; // which envelope and point is in the hand: 5 a curve
    Box curveBox(int k) const { return {kLeft + kCol * k + 160, kPage + 38, 192, 144}; }
    static int envParam(int curve, int stage) { return (curve ? AAtt : FAtt) + stage; } // attack, decay, sustain, release
    double envBend(int curve, int stage) const { return Adsr::bendOf(2 * shown[(curve ? AAttC : FAttC) + stage] - 1); }
    static double risen(double t) { return 1.25 * (1 - std::exp(-1.6094 * t)); } // the plain attack and the plain decay, as the engine makes them, the decay brought to its end
    static double fallen(double t) { return 1 - (1 - std::exp(-3 * t)) / (1 - std::exp(-3.)); }
    PointF envPoint(int curve, int point) const { // 0 the top, 1 where sustain begins, 2 the end, 3 and 4 half way up and half way down: these bend the line
        const Box b = curveBox(curve); auto v = [&](int stage) { return shown[envParam(curve, stage)]; }; const float a = b.x + 4 + kStage * v(0), d = a + kStage * v(1), low = b.y + b.h - 4, high = low - (b.h - 10) * v(2);
        if (point == 3) return PointF((b.x + 4 + a) / 2, low - (low - b.y - 6) * (float)Adsr::bend(risen(.5), envBend(curve, 0))); if (point == 4) return PointF((a + d) / 2, high - (high - b.y - 6) * (float)Adsr::bend(fallen(.5), envBend(curve, 1)));
        return point == 0 ? PointF(a, b.y + 6) : point == 1 ? PointF(d, high) : PointF(std::max(d, b.x + 4 + 2 * kStage) + 6 + (kStage - 10) * v(3), low);
    }
    int envAt(float x, float y) const { if (!tall || editing != VSynth) return -1; for (int c = 0; c < 2; ++c) for (int k : {2, 1, 0, 3, 4}) { const PointF p = envPoint(c, k); if (bends(c, k) && std::hypot(x - p.X, y - p.Y) < 11) return c * kEnvPoints + k; } return -1; }
    bool bends(int c, int k) const { return k < 3 || (shown[envParam(c, k - 3)] > .12f && (k == 3 || shown[envParam(c, 2)] < .9f)); } // a stage with no room for it has no such point
    void envHold(int at, bool on) { const int c = at / kEnvPoints, k = at % kEnvPoints; if (k > 2) { const int p = (c ? AAttC : FAttC) + k - 3; if (on) host.beginEdit(p); else host.endEdit(p); return; } auto one = [&](int stage) { if (on) host.beginEdit(envParam(c, stage)); else host.endEdit(envParam(c, stage)); }; one(k == 0 ? 0 : k == 1 ? 1 : 3); if (k == 1) one(2); }
    void envTo(float x, float y) {
        const int c = envGrab / kEnvPoints, k = envGrab % kEnvPoints; const Box b = curveBox(c); const float a = b.x + 4 + kStage * shown[envParam(c, 0)];
        if (k > 2) { // the line goes through the mouse
            const double plain = k == 3 ? risen(.5) : fallen(.5), low = k == 3 ? b.y + b.h - 4 : envPoint(c, 1).Y, at = std::clamp((low - y) / (low - b.y - 6), .01, .99), knob = -std::log2(1 + (plain / at - 1) / (1 - plain) < .0625 ? .0625 : 1 + (plain / at - 1) / (1 - plain)) / 4;
            setParam((c ? AAttC : FAttC) + k - 3, std::fabs(knob) < .04 ? .5f : (float)std::clamp(.5 + knob / 2, 0., 1.)); return;
        }
        if (k == 0) setParam(envParam(c, 0), (x - b.x - 4) / kStage); else if (k == 1) { setParam(envParam(c, 1), (x - a) / kStage); setParam(envParam(c, 2), (b.y + b.h - 4 - y) / (b.h - 10)); }
        else { const float d = a + kStage * shown[envParam(c, 1)]; setParam(envParam(c, 3), (x - std::max(d, b.x + 4 + 2 * kStage) - 6) / (kStage - 10)); }
    }
    void curves(Graphics& g) {
        for (int c = 0; c < 2; ++c) {
            const Box b = curveBox(c); if (!inDamage({b.x - 8, kPage, b.w + 16, more()})) continue; fill(g, {b.x, b.y + b.h - 4, b.w, 1}, skin().rule);
            const PointF p[3] = {envPoint(c, 0), envPoint(c, 1), envPoint(c, 2)}; const float low = b.y + b.h - 4, hold = std::max(p[1].X, b.x + 4 + 2 * kStage) + 6; std::vector<PointF> v{PointF(b.x + 4, low)};
            for (int i = 1; i <= 32; ++i) { const float t = i / 32.f; v.push_back(PointF(b.x + 4 + (p[0].X - b.x - 4) * t, low - (low - p[0].Y) * std::min(1.f, (float)Adsr::bend(risen(t), envBend(c, 0))))); } auto fall = [&](PointF from, PointF to, double bend) { for (int i = 1; i <= 32; ++i) { const float t = i / 32.f, s = 1 - (float)Adsr::bend(fallen(t), bend); v.push_back(PointF(from.X + (to.X - from.X) * t, from.Y + (to.Y - from.Y) * s)); } };
            fall(p[0], p[1], envBend(c, 1)); v.push_back(PointF(hold, p[1].Y)); fall(PointF(hold, p[1].Y), p[2], 0);
            { std::vector<PointF> area = v; SolidBrush under(skin().control); GraphicsPath q; q.AddPolygon(area.data(), (int)area.size()); g.FillPath(&under, &q); } Pen line(skin().accent, 2); line.SetLineJoin(LineJoinRound); g.DrawLines(&line, v.data(), (int)v.size());
            for (int k = 0; k < kEnvPoints; ++k) { if (!bends(c, k)) continue; const PointF at = envPoint(c, k); const bool hot = hover == kEnvHover + c * kEnvPoints + k || envGrab == c * kEnvPoints + k; const float r = (hot ? 6.f : 4.5f) - (k > 2 ? 1.f : 0.f); SolidBrush dot(k > 2 ? skin().accent : skin().words); g.FillEllipse(&dot, at.X - r, at.Y - r, 2 * r, 2 * r); }
            static const wchar_t* stage[4] = {L"Attack", L"Decay", L"Sustain", L"Release"};
            for (int i = 0; i < 4; ++i) { char t[40]; formatValue(envParam(c, i), shown[envParam(c, i)], t, sizeof t); left(g, std::wstring(stage[i]) + L" " + wideText(t), {b.x + 100.f * (i % 2), b.y + b.h + 6 + 18.f * (i / 2), 100, 18}, skin().quiet, type::Small); }
        }
    }
    void lfoHeads(Graphics& g) { // which of them is at work (1.22): in a tall window its wave beside its name, else a mark on its number
        for (int k = 0; k < 3; ++k) {
            const bool on = lfoWorks(k); const float x = tall ? lfoX(k) : 732;
            if (!tall) { const Box& b = btn[BLfo1 + k]; button(g, BLfo1 + k, std::to_wstring(k + 1).c_str(), lfoTab == k); if (on) tooth(g, b.x + b.w - 9, b.y + 1, lfoTab == k ? skin().onAccent : skin().lamp); }
            else if (inDamage({x + 90, 284, 126, 28})) { lfoWave(g, (int)std::lround(toReal(kLfo[k], shown[kLfo[k]])), {x + 96, 292, 92, 16}, on ? skin().accent : skin().off); if (on) tooth(g, x + 204, 290, skin().lamp); }
            if (k && (tall || lfoTab == k)) { left(g, L"Moves", {x, 368, 96, 16}, skin().quiet, type::Small); left(g, L"and", {x + 102, 368, 60, 16}, skin().quiet, type::Small); }
        }
    }
    void lfoWave(Graphics& g, int kind, const Box& b, Color c) { // two turns of it
        const float mid = b.y + b.h / 2, high = b.h / 2 - 1; std::vector<PointF> v; const int n = (int)b.w;
        for (int i = 0; i <= n; ++i) { const float turn = 2.f * i / n, t = turn - std::floor(turn), steps[8] = {.4f, -.7f, .9f, -.2f, .1f, -.9f, .6f, -.4f}; const float y = kind == 0 ? std::sin(6.2831853f * t) : kind == 1 ? (t < .25f ? 4 * t : t < .75f ? 2 - 4 * t : 4 * t - 4) : kind == 2 ? 1 - 2 * t : kind == 3 ? (t < .5f ? 1.f : -1.f) : kind == 4 ? steps[std::min(7, (int)(turn * 4))] : std::min(1.f, turn); v.push_back(PointF(b.x + b.w * i / n, mid - high * y)); }
        Pen line(c, 2); line.SetLineJoin(LineJoinRound); g.DrawLines(&line, v.data(), (int)v.size());
    }
    void browserPage(Graphics& g) {
        // find
        static const wchar_t* heads[2] = {L"Sounds like", L"Style"}; for (int i = 0; i < 2; ++i) if (chipHead[i] > 0) left(g, heads[i], {20 + kSideW, chipHead[i], kSideW - 16, kSideRow}, skin().quiet, type::Small);
        for (size_t k = 0; k < chips.size(); ++k) {
            const Chip& c = chips[k]; if (!inDamage(c.b)) continue; const bool on = chipOn(c), hot = hover == kChipHover + (int)k; if (on || hot) fill(g, c.b, on ? skin().accent : skin().control); const Color ink = on ? skin().onAccent : c.n ? skin().words : skin().off;
            const std::wstring name = c.list == ByKind ? c.i >= KMine && c.i - KMine + 2 < (int)colls.size() ? wideText(colls[c.i - KMine + 2].c_str()) : std::wstring(kKinds[std::min(c.i, (int)KMine)]) : wideText((c.list == ByStyle ? kStyles : kLikes)[c.i]);
            left(g, name, {c.b.x + 8, c.b.y, c.b.w - 48, c.b.h}, ink); text(g, counted((size_t)c.n), {c.b.x + c.b.w - 44, c.b.y, 38, c.b.h}, type::Small, on ? skin().onAccent : skin().quiet, StringAlignmentFar);
        }
        button(g, BShowAll, L"Show all", false, bf.any() || guitars || coll != 0 || nearTo >= 0);
        // the list
        left(g, counted(found.size()), {kListX + 72, kTop + 8, 48, 20}, skin().quiet);
        drop(g, BColl, !bf.traits ? L"Any character" : ones(bf.traits) == 1 ? wideText(traitLine(bf.traits, 1).c_str()) : std::to_wstring(ones(bf.traits)) + L" characters");
        drop(g, BPlayed, kPlayed[bf.played]);
        searchField(g, searchBox());
        button(g, BTry, L"Play on click", trySound);
        listDraw(g);
        if (found.empty()) text(g, L"Nothing matches. Click a lit chip to let more through, or Show all.", {kListX, kBrTop + 40, kListW, 40}, type::Body, skin().words);
        if (nearTo >= 0 && nearTo < (int)rows.size()) left(g, L"Closest to " + wideText(rows[nearTo].name.c_str()) + L" first", {kListX + 12, kBrTop + kBrRow * deep(), 428, 14}, skin().quiet, type::Small);
        // the loaded sound
        { const int r = rowOf(); const Tags t = r >= 0 ? rows[r].tags : tagsNow; const std::string kl = kindLine(t, true), tl = traitLine(t.traits, kNumTraits); const std::wstring name = wideText(ins.name);
          text(g, fit(name, type::Lead, 292), {kHereX, 104, 292, 24}, type::Lead, skin().words, StringAlignmentNear, FontStyleBold); left(g, kl.empty() ? std::wstring(L"No tags") : wideText(kl.c_str()), {kHereX, 130, 292, 18}, skin().quiet); if (const std::wstring all = wideText(tl.c_str()); !all.empty() && inDamage({kHereX, 148, 292, 18})) { if (type::width(all, type::Body) + 3 * kNumTraits <= 292) traitWords(g, t.traits, kNumTraits, kHereX, {kHereX, 148, 292, 18}, type::Body, nullptr); else left(g, all, {kHereX, 148, 292, 18}, skin().quiet); } }
        left(g, L"Instrument", {940, 176, 70, 18}, skin().quiet); { const std::wstring n = slotName(); text(g, fit(n, type::Body, 90), {1010, 176, 94, 18}, type::Body, skin().words, StringAlignmentFar); }
        button(g, BHear, L"Hear it", hearAll); { const Box& b = btn[BHear]; SolidBrush p(hearAll ? skin().onAccent : skin().words); PointF v[3] = {PointF(b.x + 34, b.y + 11), PointF(b.x + 34, b.y + 21), PointF(b.x + 42, b.y + 16)}; g.FillPolygon(&p, v, 3); }
        if (tall) { // what the sound is and does, in words, and the envelopes
            float y = 502; for (const std::wstring& l : wrapped(noteNow(), type::Body, 280, 4)) { left(g, l, {kHereX, y, 296, 17}, skin().words); y += 17; }
            left(g, L"Filter envelope", {kHereX, 584, 144, 18}, skin().quiet); left(g, L"Amp envelope", {kHereX + 148, 584, 144, 18}, skin().quiet);
        }
        button(g, BLikeThis, L"More like this", nearTo >= 0 && nearTo == rowOf());
        controls2(g);
    }
    static uint32_t rgb(Color c) { return (uint32_t)c.GetR() << 16 | (uint32_t)c.GetG() << 8 | c.GetB(); }
    void inkFields() { if (win) win->fieldColours(rgb(skin().words), rgb(skin().field)); } // the boxes one types in
    int popup(const std::vector<MenuItem>& m, const Box& b) { return win->popup(m, px(b.x), px(b.y + b.h)); }
    void overlay(Graphics& g) { if (!isTab(editing)) button(g, BClose, L"Done"); controls2(g); } // what every page but Presets and Synth starts with
    void controls2(Graphics& g) { for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == editing) control(g, (int)i); }

    // ---------- Axechops (1.9): a phrase library on the Sequencer tab ----------
    ChopSettings cs; bool chopPage = false, chopFavOnly = false; std::vector<int> chopFound; std::vector<std::string> chopFavs; std::string chopQuery; float seenChopAt = -2, drawnVary = -1; int seenStep = -1; int seenDeck = -1; long drawnRound = 0, seenRound = 0;
    int previewNote = -1; uint32_t previewUntil = 0, hostStops = 0; ChopSettings drawnFor; std::vector<ChopNote> drawn; bool drawnOk = false; ChopNeck drawnNeck; int drawnPc = -1;
    int kChRows = 13; static constexpr float kChTop = 180, kChRow = 21, kChX = 552;
    Box chopList() const { return {0, kChTop, 536, kChRow * kChRows}; }
    Box chopRow(int k) const { return {0, kChTop + kChRow * k, 526, kChRow}; }
    Box chopRoll() const { return {kChX, 188, 552, 98 + more()}; }
    Box chopSet(int i) const { return {kChX + 79.f * i, 316 + more(), 75, 24}; }
    Box flairBox(int part, int f) const { return {kChX + 84 + 92.f * f, 404 + more() + 24.f * part, 88, 20}; }
    bool keyboard() const { const int f = familyOf(model()); return f == FamPiano || f == FamEPiano; } // a piano or an electric piano: its licks are the piano parts (1.16)
    bool pianist() const { return chopByPiano(cs.chop) && !ins.synth.guitar(); } // a piano part, on whatever has no strings: two hands and the pedal play it (1.16)
    bool played() const { return ins.synth.guitar() || pianist() || keyboard() || kChops[cs.chop].role == 0; } // somebody plays it, on a synth sound a bass phrase: Variance says how much changes (1.16)
    bool chopByHand() const { return pianist() || (ins.synth.guitar() && kChops[cs.chop].play && !chopByPiano(cs.chop) && (chopIsLick(cs.chop) || !(ins.synth.neck().bass && kChops[cs.chop].role == 0))); } // written stroke by stroke for these hands: Flair's Fills and Variations leave it alone, Variance is its player's
    void chopLayout() {
        const bool fl = host.insideFL(); const float sy = 92; // the row beside the mode cards
        for (int k = 0; k < 3; ++k) btn[BChopPlay + k] = {620 + 44.f * k, sy, 40, 32}; // Play, Pause and Stop (1.9.3)
        btn[BChopMidi] = {fl ? kRight - 236 : kRight - 120, sy, 120, 32}; btn[BChopRoll] = {kRight - 112, sy, 112, 32};
        btn[BChopGenre] = {kLeft, 146, 104, 26}; btn[BChopSub] = {124, 146, 176, 26}; btn[BChopRole] = {304, 146, 100, 26}; btn[BChopFav] = {408, 146, 112, 26};
        btn[BChopUp] = {424, 464 + more(), 46, 26}; btn[BChopDown] = {474, 464 + more(), 46, 26}; btn[BChopPrev] = {kRight - 84, 146, 40, 26}; btn[BChopNext] = {kRight - 40, 146, 40, 26};
        btn[BFlairOn] = {kChX + 52, 352 + more(), 56, 24}; btn[BFlairRoll] = {kChX + 112, 352 + more(), 96, 24};
    }
    Box chopFind() const { return {72, 464 + more(), 200, 26}; }
    void chopSearch() { if (!win) return; inkFields(); openSearch(chopFind(), chopQuery); } // like the one of Presets it leaves the keys alone until it is clicked: a phrase needs a key to play from (1.17)
    void openSearch(const Box& s, const std::string& q, const wchar_t* cue = L"") { win->searchStart(wideText(q.c_str()), px(s.x + 6), px(s.y + 2), px(s.w - 12), px(s.h - 4), cue); } // inside the field that searchField() draws
    void pushChops() { ins.synth.setChops(cs); host.stateChanged(); dirty(); }
    int chopRootPc() const { return cs.key >= 0 ? cs.key : chopIsLick(cs.chop) ? kChops[cs.chop].root : 9; } // what a file or the piano roll gets while the keys choose: A, and a lick the key it was written in
    int chopHeldPc() const { if (cs.key < 0) if (const auto k = ins.lastKeys(); !k.empty()) return k[0] % 12; return chopRootPc(); } // in the key that was played last, as a pattern goes there (1.22)
    // A preset brought its own lick, or took it away with it (1.16): the page follows.
    void chopsCame() {
        const ChopSettings now = ins.synth.chops(); if (now == cs) return;
        const bool turned = (now.on != 0) != (cs.on != 0) && (now.lent || cs.lent); cs = now; chopRefilter(); if (const int k = chopListed(); k >= 0) chopShow(k);
        if (!turned || chopPage == (cs.on != 0)) return;
        chopPage = cs.on != 0; if (editing != VSeq) return; if (!chopPage) win->searchEnd(); relayout(); if (chopPage) chopSearch();
    }
    static std::string chopFavFile() { return (fs::u8path(presetFolder()).parent_path() / "Axechops favourites.txt").u8string(); }
    void loadChopFavs() { readList(chopFavFile(), chopFavs); }
    bool chopFav(int i) const { return std::find(chopFavs.begin(), chopFavs.end(), kChops[i].name) != chopFavs.end(); }
    void toggleChopFav(int i) { toggle(chopFavFile(), chopFavs, kChops[i].name); chopRefilter(); dirty(); }
    void chopRefilter() {
        chopFound.clear(); const ChopNeck neck = ins.synth.neck(); const bool keys = keyboard();
        const browse::Typed typed(chopQuery, [](const std::string& w) { for (const char* r : kChopRoleNames) if (browse::lower(r) == w) return true; return false; });
        for (int i = 0; i < kNumChops; ++i) {
            if (chopIsLick(i) && !(neck.strings ? chopLickOwn(kChops[i], neck) : keys ? chopByPiano(i) : cs.genre == kLicks)) continue; // a guitar, a banjo, a bass, a piano: each its own; other sounds all of them, when they ask (1.16)
            const ChopInfo& c = kChops[i]; if ((cs.genre >= 0 && c.genre != cs.genre) || (cs.sub >= 0 && c.sub != cs.sub) || (cs.role >= 0 && c.role != cs.role) || (chopFavOnly && !chopFav(i))) continue;
            if (!chopQuery.empty() && !typed.in(browse::plain(std::string(c.name) + ", " + kChopSubNames[c.genre][c.sub] + ", " + kChopGenreNames[c.genre] + ", " + kChopRoleNames[c.role]))) continue; // every word, in any order (1.17)
            chopFound.push_back(i);
        }
        std::stable_sort(chopFound.begin(), chopFound.end(), [](int a, int b) { auto place = [](int i) { return chopIsLick(i) ? 1 + kChops[i].sub : 0; }; return place(a) < place(b); }); // the licks by style; in the library a new one goes to the end, because a project remembers its number
        cs.page = std::clamp((int)cs.page, 0, std::max(0, (int)chopFound.size() - kChRows));
    }
    int chopListed() const { for (int k = 0; k < (int)chopFound.size(); ++k) if (chopFound[k] == cs.chop) return k; return -1; }
    void chopShow(int k) { if (k < cs.page) cs.page = k; if (k >= cs.page + kChRows) cs.page = k - kChRows + 1; }
    void chopTry(int i) { cs.chop = i; cs.on = 1; cs.lent = 0; /* his own choice now: it stays when the preset changes */ cs.player = 1; ins.synth.restartChops(); pushChops(); if (ins.synth.chopDeckState() != Synth::kDeckPlay) previewStart(); }
    void deck(int d) { if (d == Synth::kDeckPlay && !cs.on) { cs.on = 1; pushChops(); } ins.synth.chopDeck(d); previewStop(); hurt(btn[BChopPlay]); hurt(btn[BChopPause]); show(); } // Play, Pause and Stop: Play switches Axechops on
    void chopStep(int d) { if (chopFound.empty()) return; const int k = chopListed(), n = (int)chopFound.size(), to = k < 0 ? (d > 0 ? 0 : n - 1) : ((k + d) % n + n) % n; chopShow(to); chopTry(chopFound[to]); }
    void chopKey(int k) {
        if (k == PanelEvents::Up || k == PanelEvents::Down) chopStep(k == PanelEvents::Up ? -1 : 1);
        else if (k == PanelEvents::PageUp || k == PanelEvents::PageDown) { cs.page = std::clamp(cs.page + (k == PanelEvents::PageUp ? -kChRows : kChRows), 0, std::max(0, (int)chopFound.size() - kChRows)); dirty(); }
        else if (k == PanelEvents::Enter) { ins.synth.restartChops(); previewStart(); } else if (k == PanelEvents::Escape) { previewStop(); ins.synth.chopDeck(Synth::kDeckStop); win->searchBlur(); }
    }
    // A click on a phrase plays it once from A (or the chosen key) when no key is held: the keyboard's own note, let go after one pass.
    void previewStop() { if (previewNote >= 0) { host.playNote(previewNote, 0); previewNote = -1; } }
    void previewStart() {
        previewStop(); for (auto& l : ins.lit) if (l.load()) return; // keys are held: they play it already
        previewNote = 48 + chopRootPc(); host.playNote(previewNote, .8f);
        previewUntil = platform::ticks() + (uint32_t)std::min(30000.0, chopPassBeats(cs, ins.synth.guitar()) * 60000 / std::max(20.0, ins.synth.tempo()));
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
            case 6: m.push_back({1, L"Off: letting go stops it", !cs.hold}); m.push_back({2, L"On: it plays on until the next key, or until the song stops", cs.hold != 0}); break;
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
        const int a = chopAt(x, y); if (a < 0) return page.has(x, y) && ctlAt(x, y) < 0; // Variance is a knob like all others: in 1.16.0 a press on it ended here, and neither the mouse nor its wheel could turn it
        if (a >= 200) { toggleChopFav(chopFound[cs.page + a - 200]); return true; }
        if (a >= 100) { const int i = chopFound[cs.page + a - 100]; if (i == cs.chop && previewNote >= 0 && !twiceNow) { previewStop(); dirty(); } else chopTry(i); return true; }
        chopChoose(a); return true;
    }
    std::wstring chopHint(int a) const {
        static const wchar_t* set[7] = {L"Key: the lowest key you hold sets it, and a held chord picks major or minor. Or choose one key and play it from any key", L"Scale: as the phrase was written, or any of eight scales. The notes keep their places in the scale", L"Octave: moves the whole phrase up or down", L"Speed: half, as written or double, against the song's tempo", L"Swing: as written, or late off-beats from straight to a full triplet feel", L"Feel: tight plays exactly as written, loose adds a little human timing and loudness", L"Hold: keeps the phrase playing after you let go, until the next key or until the song stops"};
        static const wchar_t* part[4] = {L"Fills: a run into the next note, or the chord struck again", L"Variations: the same idea said another way: neighbor notes, octaves, inversions, added sevenths", L"Hits: accents and quick repeats", L"Pauses: some notes rest, or the note before holds on"};
        static const wchar_t* field[4] = {L"how often, in bars", L"how long, in part of a bar", L"where in the bar", L"how far it goes from the phrase"};
        if (a < 7) return set[a];
        if (a >= 10 && a < 18 && chopByHand()) return std::wstring(a < 14 ? L"Fills: a " : L"Variations: a ") + (pianist() ? L"pianist" : L"guitarist") + L" plays their own. Variance says how many";
        if (a >= 10 && a < 26) return std::wstring(part[(a - 10) / 4]) + L". This box sets " + field[(a - 10) % 4];
        if (a >= 200) return L"Click the star to make this phrase a favorite, or to take it away";
        if (a >= 100) { const ChopInfo& c = kChops[chopFound[cs.page + a - 100]]; wchar_t t[240]; if (c.genre == kLicks) { std::swprintf(t, 240, L"Click to choose this %ls and hear it. %d bars, written at %d BPM. It starts when you press a key, and it follows the chord you hold", c.inst == kLickKeys ? L"piano part" : L"lick", chopBarCount(c, true), (int)c.bpm); return t; } std::swprintf(t, 160, L"Click to choose it and hear one pass. %d bars, written at %d BPM. Up and Down in the search box step through the list", chopBars(c, ins.synth.guitar()), (int)c.bpm); return t; }
        return L"";
    }
    int chopPasses() const { const ChopNeck k = ins.synth.neck(); const float vary = ins.synth.get(Variance); return cs.flair ? 4 : (k.strings || k.piano || pianist() || chopOnKeys(cs, vary)) && vary > 0 ? chopBars(kChops[cs.chop], true) > 4 ? 2 : 4 : 1; }
    std::vector<ChopEvent> chopEvents() const { const ChopNeck k = ins.synth.neck(); const float vary = ins.synth.get(Variance); return chopNotes(cs, chopHeldPc(), -1, chopPasses(), ins.synth.guitar(), ins.synth.tuning(), &k, vary); } // the notes as this sound plays them: a guitar's or a bass's stay on its strings (1.16)
    // A sequence or an arpeggio as notes (1.22): into FL's piano roll, or as a MIDI file in the other versions
    void patternOut() {
        std::vector<int> keys = ins.lastKeys(); if (keys.empty()) { bool bass = false; for (const Preset& q : kPresets) bass |= !std::strcmp(q.name, ins.name) && q.category == 0; keys = {bass ? 33 : 57}; } // nothing played yet: an A
        const PatternNotes got = patternNotes(ins.save(), keys, ins.synth.tempo()); if (got.notes.empty()) { say(L"The pattern has no notes"); return; }
        if (host.insideFL()) {
            if (!host.toPianoRoll(got.notes)) { say(L"The piano roll did not take the notes"); return; }
            snapshot(); if (got.chords) for (int p : {O1Stack, O2Stack, O3Stack}) if ((int)toReal(p, ins.synth.get(p)) >= kKeyStacks) bare(p, 0); // its chords are in the notes now
            bare(SeqOn, 0); host.stateChanged(); say(L"The pattern is in the piano roll. The Sequencer is off, so the notes play as written"); return;
        }
        const std::string name = ins.name[0] ? ins.name : "Pattern", f = win->askSave(platform::desktop(), name, "mid"); if (f.empty()) return;
        if (!writeFile(f, chopMidiFile(got.notes, ins.synth.tempo(), name, got.beats))) { win->message(L"The MIDI file could not be saved there. Try another folder."); return; }
        say(L"Saved as a MIDI file. Drag it into a piano roll. On this channel, switch the Sequencer off so the notes play as written");
    }
    void saveChopMidi() {
        const ChopInfo& c = kChops[cs.chop]; static const char* keys[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        const int sc = cs.scale > 0 ? cs.scale - 1 : c.scale; const std::string name = std::string(c.name) + " (" + keys[chopHeldPc()] + " " + browse::lower(kChopScaleNames[sc]) + ")";
        const std::string f = win->askSave(platform::desktop(), name, "mid"); if (f.empty()) return;
        if (!writeFile(f, chopMidiFile(chopEvents(), ins.synth.tempo(), c.name, chopBeats(cs, ins.synth.guitar(), chopPasses())))) { win->message(L"The MIDI file could not be saved there. Try another folder."); return; }
        say(L"Saved as a MIDI file. Drag it into a piano roll. On this channel, switch Axechops off so the notes play as written");
    }
    // The three modes of the Sequencer tab, big since 1.9.3
    static constexpr int kModes[3] = {BModeSeq, BModeArp, BModeChop};
    void modeCards(Graphics& g, int lit) {
        static const wchar_t* const name[3] = {L"Sequence", L"Arpeggiator", L"Axechops"}, * const what[3] = {L"A pattern from your key", L"Held keys take turns", L"Phrases, licks, piano parts"};
        for (int k = 0; k < 3; ++k) {
            const Box& b = btn[kModes[k]]; if (!inDamage(b)) continue; const bool on = k == lit; fill(g, b, on ? skin().accent : hover == 1000 + kModes[k] ? skin().controlHot : skin().control);
            text(g, name[k], {b.x + 12, b.y + 4, b.w - 16, 20}, type::Title, on ? skin().onAccent : skin().words, StringAlignmentNear, FontStyleBold); text(g, what[k], {b.x + 12, b.y + 23, b.w - 16, 16}, type::Body, on ? skin().onAccent : skin().quiet, StringAlignmentNear);
        }
    }
    void deckIcon(Graphics& g, int k, const Box& b, bool on) { // a triangle, two bars, a square
        if (!inDamage(b)) return; SolidBrush d(on ? skin().onAccent : skin().words); const float cx = b.x + b.w / 2, cy = b.y + b.h / 2;
        if (k == 0) { PointF v[3] = {PointF(cx - 5, cy - 7), PointF(cx + 7, cy), PointF(cx - 5, cy + 7)}; g.FillPolygon(&d, v, 3); }
        else if (k == 1) { g.FillRectangle(&d, cx - 6, cy - 7, 4.f, 14.f); g.FillRectangle(&d, cx + 2, cy - 7, 4.f, 14.f); }
        else g.FillRectangle(&d, cx - 6, cy - 6, 12.f, 12.f);
    }
    void chopDraw(Graphics& g) {
        overlay(g); button(g, BRun, cs.on ? L"On" : L"Off", cs.on != 0); modeCards(g, 2);
        const int dk = ins.synth.chopDeckState(); for (int k = 0; k < 3; ++k) { const bool on = (k == 0 && dk == Synth::kDeckPlay) || (k == 1 && dk == Synth::kDeckPause); button(g, BChopPlay + k, L"", on); deckIcon(g, k, btn[BChopPlay + k], on); }
        button(g, BChopMidi, L"Save as MIDI..."); if (host.insideFL()) button(g, BChopRoll, L"To piano roll");
        drop(g, BChopGenre, cs.genre < 0 ? L"All genres" : wideText(kChopGenreNames[cs.genre])); drop(g, BChopSub, cs.sub < 0 || cs.genre < 0 ? L"All styles" : wideText(kChopSubNames[cs.genre][cs.sub])); drop(g, BChopRole, cs.role < 0 ? L"All roles" : wideText(kChopRoleNames[cs.role]));
        button(g, BChopFav, L"    Favorites", chopFavOnly); star(g, btn[BChopFav].x + 20, btn[BChopFav].y + 13.5f, 6.5f, true, chopFavOnly ? skin().onAccent : skin().words);
        for (int k = 0; k < kChRows && cs.page + k < (int)chopFound.size(); ++k) {
            const Box b = chopRow(k); const int i = chopFound[cs.page + k]; const ChopInfo& c = kChops[i]; const bool on = i == cs.chop, fav = chopFav(i); listRow(g, b, on, false);
            const Color main = on ? skin().onAccent : skin().words, side = on ? skin().onAccent : skin().quiet; star(g, b.x + 25, b.y + b.h / 2 + .5f, 6.5f, fav, fav ? main : on ? skin().onAccent : skin().off);
            left(g, wideText(c.name), {b.x + 42, b.y, 196, b.h}, main); left(g, wideText(kChopSubNames[c.genre][c.sub]), {b.x + 244, b.y, 160, b.h}, side, type::Small);
            wchar_t t[24]; const int bars = chopBarCount(c, ins.synth.guitar()); std::swprintf(t, 24, bars == 1 ? L"1 bar" : L"%d bars", bars); left(g, t, {b.x + 412, b.y, 52, b.h}, side, type::Small); std::swprintf(t, 24, L"%d", (int)c.bpm); text(g, t, {b.x + 470, b.y, 44, b.h}, type::Small, side, StringAlignmentFar);
        }
        scroll(g, chopList(), kChRows, (int)chopFound.size(), cs.page); searchField(g, chopFind());
        if (chopFound.empty()) text(g, L"Nothing matches. Choose All in a filter, or clear the search.", {kLeft, kChTop + 40, 504, 40}, type::Body, skin().words);
        left(g, L"Search", {kLeft, chopFind().y, 52, 26}, skin().quiet); left(g, counted(chopFound.size()) + (cs.genre == kLicks ? keyboard() ? chopFound.size() == 1 ? L" piano part" : L" piano parts" : chopFound.size() == 1 ? L" lick" : L" licks" : chopFound.size() == 1 ? L" phrase" : L" phrases"), {288, chopFind().y, 130, 26}, skin().quiet);
        for (int b : {BChopUp, BChopDown}) { button(g, b, L""); chevron(g, btn[b].x + btn[b].w / 2, btn[b].y + btn[b].h / 2, b == BChopUp, skin().words); } button(g, BChopPrev, L"\u2039"); button(g, BChopNext, L"\u203A");
        // the chosen phrase
        const ChopInfo& c = kChops[cs.chop]; const int sc = cs.scale > 0 ? cs.scale - 1 : c.scale; const float x = kChX, w = kRight - kChX;
        text(g, fit(wideText(c.name), type::Lead, w - 96), {x, 142, w - 96, 24}, type::Lead, skin().words, StringAlignmentNear, FontStyleBold);
        { std::string d = std::string(kChopGenreNames[c.genre]) + " \xC2\xB7 " + kChopSubNames[c.genre][c.sub] + " \xC2\xB7 " + kChopRoleNames[c.role] + " \xC2\xB7 " + std::to_string(chopBarCount(c, ins.synth.guitar())) + (chopBarCount(c, ins.synth.guitar()) == 1 ? " bar" : chopMeter(c) == 3 ? " bars of three" : " bars") + " \xC2\xB7 written at " + std::to_string(c.bpm) + " BPM \xC2\xB7 " + kChopScaleNames[sc]; left(g, wideText(d.c_str()), {x, 166, w - 96, 18}, skin().quiet); }
        chopPicture(g);
        static const wchar_t* heads[7] = {L"Key", L"Scale", L"Octave", L"Speed", L"Swing", L"Feel", L"Hold"}; for (int i = 0; i < 7; ++i) { const Box b = chopSet(i); left(g, heads[i], {b.x, b.y - 20, b.w, 18}, skin().quiet); value(g, b, chopValue(i), hover == 4000 + i); }
        const float e = more(); fill(g, {x, 346 + e, w, 1}, skin().rule); title(g, L"Flair", x, 354 + e); button(g, BFlairOn, cs.flair ? L"On" : L"Off", cs.flair != 0); button(g, BFlairRoll, L"Roll again"); left(g, L"Every pass a little different", {btn[BFlairRoll].x + 108, 352 + e, 220, 24}, skin().quiet); title(g, L"Variance", kRight - 84, 354 + e);
        static const wchar_t* cols[4] = {L"How often", L"How long", L"Where", L"Amount"}; for (int f = 0; f < 4; ++f) { const Box b = flairBox(0, f); left(g, cols[f], {b.x, b.y - 20, b.w, 18}, skin().quiet); }
        for (int p = 0; p < 4; ++p) { const Box b0 = flairBox(p, 0); const bool lit = cs.flair && !(p < 2 && chopByHand()); left(g, wideText(kFlairParts[p]), {x, b0.y, 80, b0.h}, lit ? skin().words : skin().quiet); for (int f = 0; f < 4; ++f) value(g, flairBox(p, f), chopValue(10 + p * 4 + f), hover == 4010 + p * 4 + f, lit); }
    }
    // the phrase as a small piano roll: one pass as it plays, with the place it plays now
    int pictureKey() const { return played() ? chopRootPc() : 9; } // where the phrase lies on the neck, or on the keys, depends on the key (1.16)
    long pictureRound(float at) const { return played() && at >= 0 && cs.on ? ins.synth.chopRoundNow() : 0; } // no two times round alike: the one that plays now (1.16)
    Box playLine(float at) const { const Box q = chopRoll(); return {q.x + q.w * std::clamp(at / (float)chopPassBeats(cs, ins.synth.guitar()), 0.f, 1.f) - 1, q.y, 2, q.h}; }
    void chopPicture(Graphics& g) {
        const Box q = chopRoll(); if (!inDamage(q)) return; fill(g, q, skin().well);
        const bool guitar = ins.synth.guitar(); const ChopNeck neck = ins.synth.neck(); const int pc = pictureKey(); // a guitar plays the phrase its own way, and a solo runs longer than its phrase (1.14)
        const float at = seenChopAt, vary = shown[Variance]; const long round = seenRound; // as changed() saw them: only that part of the picture is asked for
        if (!drawnOk || drawnFor != cs || !(drawnNeck == neck) || drawnPc != pc || drawnRound != round || drawnVary != vary) { drawn.resize(kChopMost); drawn.resize((size_t)buildChopPass(cs, round, drawn.data(), kChopMost, guitar, pc, .35f, true, neck.tuning, &neck, -1, 1, vary)); drawn.erase(std::remove_if(drawn.begin(), drawn.end(), [](const ChopNote& n) { return n.str == kChopFoot; }), drawn.end()); drawnRound = round; drawnVary = vary; drawnFor = cs; drawnNeck = neck; drawnPc = pc; drawnOk = true; }
        const ChopInfo& c = kChops[cs.chop]; const double len = chopPassBeats(cs, guitar); const int sc = cs.scale > 0 ? cs.scale - 1 : c.scale;
        auto height = [&](const ChopNote& n) { return n.key >= 0 ? (int)n.key : n.str ? chopPitch(n) : chopSemis(n.deg, sc, n.alt); };
        int lo = 999, hi = -999; for (const auto& n : drawn) { const int p = height(n); lo = std::min(lo, p); hi = std::max(hi, p); } if (drawn.empty()) return;
        lo -= 1; hi += 1; const float rowH = std::min(10.f, (q.h - 8) / (hi - lo + 1)), top2 = q.y + (q.h - rowH * (hi - lo + 1)) / 2;
        for (int b = 1; b < (int)std::lround(len); ++b) fill(g, {q.x + q.w * (float)(b / len), q.y, 1, q.h}, b % chopMeter(c) ? skin().grid : skin().rule);
        const Color a = skin().grid, z = skin().words; auto loud = [&](float v) { auto m = [&](BYTE p, BYTE q2) { return (BYTE)(p + (q2 - p) * (.35f + .65f * v)); }; return Color(255, m(a.GetR(), z.GetR()), m(a.GetG(), z.GetG()), m(a.GetB(), z.GetB())); }; // louder notes stand out more
        for (const auto& n : drawn) fill(g, {q.x + q.w * (float)(n.at / len), top2 + rowH * (hi - height(n)), std::max(2.f, q.w * (float)(n.len / len) - 1), std::max(2.f, rowH - 1)}, loud(n.vel));
        if (at >= 0 && cs.on) fill(g, playLine(at), skin().lamp);
    }

    // ---------- history and own presets ----------
    // Every change starts with a snapshot of the whole sound, so one Undo covers knobs, presets, waves, steps and Morph.
    struct Was { std::vector<uint8_t> state; std::string file; Tags tags; uint32_t song = 0; }; // a sound as it was: also which of your own presets it came from, and how far the song's automation was
    Was asNow() const { const uint32_t song = ins.songMoves; return {ins.save(), ownFile, tagsNow, song}; }
    long hands = 0; // goes up with every change by hand
    void snapshot() { ++hands; if (!trying) browsed = false; if (noUndo) return; past.push_back(asNow()); if (past.size() > 100) past.erase(past.begin()); lost.swap(future); future.clear(); fresh = true; lastOnce = -1; }
    void unstep() { if (!fresh) return; --hands; past.pop_back(); future.swap(lost); lost.clear(); fresh = false; lastOnce = -1; } // the newest step came to nothing, and Redo keeps what it had
    void settled() { // the hand has let go: a knob that was only touched, or a sound that is the same again, is no step (1.17)
        if (!(fresh || browsed) || past.empty() || handBusy()) return; if (ins.withSong(past.back().state, past.back().song) == ins.save()) { if (fresh) unstep(); else past.pop_back(); browsed = false; } fresh = false; lost.clear();
    }
    void comeBack(const Was& w) { apply(ins.withSong(w.state, w.song)); ownFile = w.file; tagsNow = w.tags; lastOnce = -1; }
    void travel(std::vector<Was>& from, std::vector<Was>& to) {
        if (from.empty()) return;
        ++hands; to.push_back(asNow()); const Was w = std::move(from.back()); from.pop_back(); comeBack(w); browsed = false; follow(); // trying presets ends here: the next one is a step of its own (1.17)
    }
    // Undo and Redo outlive the window (1.17): a host closes it whenever another plugin is looked at, and until 1.16 every step was gone then.
    struct Kept { std::vector<Was> past, future; Was last; int tab, lfo; bool chops; }; // and since 1.22 the page it was on
    void keep() {
        grab = over = -1; if (handBusy()) up(); // closed in the middle of a drag: the host hears that the knob was let go
        settled(); auto k = std::make_shared<Kept>(); k->last = asNow(); k->past.swap(past); k->future.swap(future); k->tab = tab; k->lfo = lfoTab; k->chops = chopPage; ins.history = std::move(k);
    }
    void resume() {
        const auto k = std::static_pointer_cast<Kept>(std::move(ins.history)); ins.history.reset(); if (!k) return;
        past.swap(k->past); future.swap(k->future); tab = editing = k->tab; lfoTab = k->lfo; aimed = true; chopPage = cs.on || k->chops; layout(); ownFile = k->last.file; tagsNow = k->last.tags; if (ins.withSong(k->last.state, k->last.song) == ins.save()) return;
        past.push_back(std::move(k->last)); if (past.size() > 100) past.erase(past.begin()); future.clear(); if (stem(ownFile, sizeof ins.name) != ins.name) ownFile.clear(); // the host or a controller's buttons brought another sound meanwhile: a step like any other
    }
    bool apply(const std::vector<uint8_t>& d, bool sound = false) { // sound: a preset, which leaves the player's own choices alone
        float was[NumParams]; for (int i = 0; i < NumParams; ++i) was[i] = ins.synth.get(i);
        std::optional<Synth::Change> all; if (sound) all.emplace(ins.synth); if (!ins.load(d.data(), d.size())) return false;
        if (sound) for (int i = 0; i < NumParams; ++i) if (playersChoice(i)) ins.synth.set(i, was[i]);
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != was[i]) bare(i, v); } // tell the host
        reorder(); host.stateChanged(); dirty(); return true;
    }
    // ---------- own presets: Documents/TapparSAW/Presets, a folder for each category, files at the top are My presets ----------
    static constexpr const char* kMine = "My presets";
    struct Shelf { std::string category; std::vector<std::string> files; };
    static std::string presetFolder() { std::error_code e; const fs::path d = fs::u8path(platform::documents()) / "TapparSAW" / "Presets"; fs::create_directories(d, e); return d.u8string(); }
    static int builtIn(const std::string& c) { for (int i = 0; i < kNumCategories; ++i) { const char* k = kCategories[i]; if (c.size() == std::strlen(k) && std::equal(c.begin(), c.end(), k, [](char a, char b) { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); })) return i; } return -1; }
    static fs::path folderOf(const std::string& category) { return category == kMine ? fs::u8path(presetFolder()) : fs::u8path(presetFolder()) / fs::u8path(category); }
    static std::string textOf(const fs::path& p) { try { return p.u8string(); } catch (const std::exception&) { return ""; } } // Windows allows a file name with half a letter in it, which no text can hold: passed over
    static std::vector<Shelf> library() { // My presets first, then every category folder
        std::vector<Shelf> v{{kMine, filesIn(presetFolder(), ".tapparsaw")}}; std::vector<std::string> cats; std::error_code e;
        for (fs::directory_iterator i(fs::u8path(presetFolder()), e), end; !e && i != end && cats.size() < 200; i.increment(e)) { std::error_code f; const std::string name = textOf(i->path().filename()); if (!name.empty() && i->is_directory(f)) cats.push_back(name); }
        std::sort(cats.begin(), cats.end(), [](const std::string& a, const std::string& b) { return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); }); });
        for (const auto& c : cats) if (c != kMine) v.push_back({c, filesIn(folderOf(c).u8string(), ".tapparsaw")});
        return v;
    }
    static std::vector<std::string> filesIn(const std::string& folder, const char* extension) {
        std::vector<std::string> v; std::error_code e;
        for (fs::directory_iterator i(fs::u8path(folder), e), end; !e && i != end && v.size() < 1000; i.increment(e)) { const std::string f = textOf(i->path()); std::string x = textOf(i->path().extension()); for (char& ch : x) ch = (char)std::tolower((unsigned char)ch); if (x == extension && !f.empty()) v.push_back(f); }
        std::sort(v.begin(), v.end(), [](const std::string& a, const std::string& b) { return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [](unsigned char x, unsigned char y) { return std::tolower(x) < std::tolower(y); }); }); return v;
    }
    static std::string numbered(const std::string& name, int k) { return k == 1 ? name : name + " " + std::to_string(k); } // the second one of a name, the third and so on
    static std::string stem(const std::string& path, size_t max) { // file name without extension, cut between characters
        std::string n = platform::composed(fs::u8path(path).stem().u8string()); if (n.size() < max) return n;
        size_t k = max - 1; while (k && ((unsigned char)n[k] & 0xC0) == 0x80) --k;
        return n.substr(0, k);
    }
    static bool readFile(const std::string& path, std::vector<uint8_t>& d, size_t most) {
        std::ifstream f(fs::u8path(path), std::ios::binary); if (!f) return false;
        f.seekg(0, std::ios::end); const auto size = f.tellg(); if (size < 0) return false;
        f.seekg(0); d.resize((size_t)std::min<long long>((long long)size, (long long)most)); f.read((char*)d.data(), (std::streamsize)d.size()); d.resize((size_t)f.gcount()); return true;
    }
    static bool writeFile(const std::string& path, const std::vector<uint8_t>& d) { return engine::writeFile(fs::u8path(path), d.data(), d.size()); }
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
        endTyping(false); naming = what; saveTo = category; typeAt(within(btn[BName]), what == NameCategory ? L"New category" : wideText(ins.name)); dirty();
    }
    void askTempo() { askTempo(btn[BSettings]); }
    void askTempo(const Box& b) {
        endTyping(false); naming = NameTempo; wchar_t t[16]; std::swprintf(t, 16, L"%g", std::round(host.tempo() * 10) / 10); typeAt(within(b), t); dirty();
    }
    void named(const std::wstring& typed) {
        if (naming == NameTempo) { naming = NotNaming; double t = 0; readNumber(ascii(typed).c_str(), t); if (t >= 20 && t <= 300) host.setTempo(t); else platform::beep(); return; }
        const int what = naming; naming = NotNaming; const std::string n = cleanName(utf8(typed), what == NameCategory ? 40 : 31);
        if (n.empty()) { platform::beep(); return; }
        if (what == NameCategory) { const int b = builtIn(n); askName(NameSound, b >= 0 ? std::string(kCategories[b]) : n); return; }
        std::error_code e; const fs::path dir = folderOf(saveTo); fs::create_directories(dir, e); auto at = [&](int k) { return dir / fs::u8path(numbered(n, k) + ".tapparsaw"); }; int k = 1;
        if (fs::exists(at(1), e) && (ownFile.empty() || !fs::equivalent(at(1), fs::u8path(ownFile), e))) { // another preset has that name: ask, and never just write over it (1.17)
            int spare = 2; while (spare < 1000 && fs::exists(at(spare), e)) ++spare;
            MenuItem head{0, L"\u201C" + wideText(n.c_str()) + L"\u201D is in " + wideText(saveTo.c_str()) + L" already"}; head.grayed = true;
            k = popup({head, MenuItem::line(), {1, L"Replace it"}, {spare, L"Save as \u201C" + wideText(numbered(n, spare).c_str()) + L"\u201D"}}, btn[BSave]); if (!k) return;
        }
        writePreset(at(k).u8string(), saveTo);
        if (!ownFile.empty()) say(L"Saved in " + wideText(saveTo.c_str()) + L". Find it in the Browser and in the preset menu");
    }
    void writePreset(const std::string& file, const std::string& category) {
        char was[sizeof ins.name]; std::memcpy(was, ins.name, sizeof was); std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str());
        if (!writeFile(file, presetFile(ins.save(), {category, "", "", tagsText(tagsFor(category))}))) { std::memcpy(ins.name, was, sizeof was); win->message(L"The preset could not be saved there. Try another folder."); return; }
        ownFile = file; host.stateChanged(); if (editing == VBrowse) { buildRows(); refilter(); showPick(); } dirty();
    }
    void openPreset(const std::string& file) {
        std::vector<uint8_t> d; readFile(file, d, kMostFile); PresetMeta m; const size_t n = splitPreset(d.data(), d.size(), m); d.resize(n); snapshot();
        if (!apply(d, true)) { unstep(); win->message(L"That file is not a TapparSAW preset."); return; }
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str()); ownFile = file; tagsNow = parseTags(m.tags); remember(fileKey(file)); aimed = false; host.loaded(); follow(); dirty();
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
            const fs::path f = dir / fs::u8path(numbered(name, k) + ".tapparsaw"); std::vector<uint8_t> there;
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
        snapshot(); if (!apply(st, true)) { unstep(); return; } ownFile.clear(); aimed = false; dirty(); say(L"Pasted. Use Save to keep it in your presets");
    }
    void say(const std::wstring& t) { toast = t; toastUntil = platform::ticks() + 6000; dirty(); }
    bool noting() const { return !toast.empty() && (int32_t)(toastUntil - platform::ticks()) > 0; }

    // ---------- settings, remembered for every window ----------
    void resize(int percent) { gScale = percent / 100.f; platform::remember("Scale", percent); refit(); } // other windows follow at their next look
    MenuItem controllerMenu() {
        controls::refresh(host.insideFL()); auto& k = controls::state(); MenuItem m{0, L"MIDI controller"};
        std::wstring a = L"Automatic"; if (k.choice == controls::Automatic) a += L" (" + controls::name(k, wideText) + L")";
        m.sub.push_back({2990, a, k.choice == controls::Automatic}); m.sub.push_back(MenuItem::line());
        for (int i = 0; i < kNumControllers; ++i) { const std::wstring maker = wideText(kControllers[i].maker); if (m.sub.back().text != maker) m.sub.push_back({0, maker}); const bool on = k.choice == controls::idOf(i); m.sub.back().sub.push_back({3000 + i, wideText(kControllers[i].name), on}); m.sub.back().checked |= on; }
        m.sub.push_back(MenuItem::line()); m.sub.push_back({2992, L"Any other: standard MIDI numbers", k.choice == controls::Standard}); m.sub.push_back({2993, L"Show what each knob does..."}); return m;
    }
    void pickController(int r) {
        if (r == 2993) openController(); else if (r == 2990 || r == 2992) controls::choose(r - 2990); else if (r >= 3000 && r < 3000 + kNumControllers) controls::choose(controls::idOf(r - 3000));
        controls::state().teach = -1; dirty();
    }
    // Knobs act only in a project where they were mapped, so links made in the host are never overridden
    void mapKnobs(bool on) {
        ins.knobs = on; controls::state().teach = -1; host.stateChanged();
        if (on) { toast.clear(); if (editing != VCtl) openController(); } // show what each knob does
        else say(L"Your controller's knobs no longer change TapparSAW in this project.");
        dirty();
    }
    // the controller as a picture: its knobs and faders with what they do, filling in as they move
    Box hardware(const ControllerLayout& l, int i) const { // knobs first, then faders
        const int k = (int)l.knobs.size(), f = (int)l.faders.size(), rows = k ? (k + l.perRow - 1) / l.perRow : 0; const float top2 = 132, wide = kRight - kLeft, tall = rows > 2 ? 60.f : 80.f;
        if (i < k) { const float w = std::min(120.f, wide / l.perRow); return {kLeft + w * (i % l.perRow) + (wide - w * l.perRow) / 2, top2 + tall * (i / l.perRow), w, tall}; }
        const float w = std::min(120.f, wide / std::max(f, 1)); return {kLeft + w * (i - k) + (wide - w * f) / 2, top2 + tall * rows + 8, w, 112}; }
    int hardwareAt(float x, float y) const { const ControllerLayout* l = controls::state().layout; if (!l) return -1; for (int i = 0; i < (int)(l->knobs.size() + l->faders.size()); ++i) if (hardware(*l, i).has(x, y)) return i; return -1; }
    void controllerPage(Graphics& g) {
        overlay(g); auto& k = controls::state(); const ControllerLayout* l = k.layout; drop(g, BPick, controls::name(k, wideText)); button(g, BMap, ins.knobs ? L"Unmap knobs" : L"Map knobs", !ins.knobs);
        left(g, !ins.knobs ? L"Not mapped in this project" : k.choice == controls::Automatic ? (k.profile < 0 ? (controls::waiting(k) ? L"Mapped: turn your knobs to set them" : L"Mapped: any controller") : k.fromFL ? L"Mapped: the controller FL Studio uses" : L"Mapped: the controller that is connected") : L"Mapped: chosen by you", {btn[BMap].x + 136, btn[BMap].y, 400, 28}, ins.knobs ? skin().quiet : skin().words);
        const int cc = k.lastCC; const bool fresh = heardAt != 0; int i = 0;
        int next = -1; if (l && controls::waiting(k)) for (int j = 0; j < (int)l->knobs.size() && next < 0; ++j) if (l->knobs[j].cc[0] < 0) next = j; // the control the next knob takes
        if (l) for (auto* part : {&l->knobs, &l->faders}) for (auto& c : *part) {
            const Box b = hardware(*l, i); const bool live = fresh && (c.cc[0] == cc || c.cc[1] == cc), teach = k.teach == i, asked = teach || (i == next && ins.knobs); const float v = c.param >= 0 ? shown[c.param] : 0; const bool bip = c.param >= 0 && kParams[c.param].kind == Kind::Bipolar;
            if (live || teach) fill(g, {b.x + 2, b.y, b.w - 4, b.h - 2}, skin().control); if (teach) frame(g, {b.x + 2, b.y, b.w - 4, b.h - 2}, skin().words);
            if (part == &l->knobs) knobDraw(g, b.x + b.w / 2, b.y + 23, 17, v, bip, live);
            else { const float cx = b.x + b.w / 2, top2 = b.y + 8, len = 58, y = top2 + len * (1 - v); fill(g, {cx - 2, top2, 4, len}, skin().track); fill(g, {cx - 2, y, 4, top2 + len - y}, skin().accent); cap(g, cx, y, 22, live); }
            const float ty = part == &l->knobs ? b.y + 42 : b.y + 74; wchar_t t[24]; if (c.cc[0] < 0) swprintf(t, 24, i == next && ins.knobs ? L"Turn a knob" : L"Not set"); else if (c.cc[1] >= 0) swprintf(t, 24, L"CC %d / %d", c.cc[0], c.cc[1]); else swprintf(t, 24, L"CC %d", c.cc[0]);
            const std::wstring n = c.param >= 0 ? wideText(kParams[c.param].id) : L"Free"; text(g, fit(n, type::Body, b.w - 6), {b.x, ty, b.w, 16}, type::Body, live || teach ? skin().words : skin().quiet); if (b.h > 60 || teach || c.cc[0] < 0) text(g, teach ? L"Move it now" : t, {b.x, ty + 16, b.w, 15}, type::Small, asked ? skin().words : skin().quiet); ++i;
        }
        for (int which = 0; which < 2; ++which) { // the two preset buttons: they work whether or not the knobs are mapped
            const int at = k.jump[which]; const bool teach = k.teach == controls::TeachPrevious + which; wchar_t t[64];
            if (teach) swprintf(t, 64, L"Press the button now"); else if (at >= 0) swprintf(t, 64, L"%ls preset: CC %d", which ? L"Next" : L"Previous", at); else swprintf(t, 64, L"Teach %ls preset button", which ? L"Next" : L"Previous");
            button(g, which ? BCNext : BCPrev, t, teach);
        }
        std::wstring line = !ins.knobs ? L"Your controller's knobs do nothing in TapparSAW until you press Map knobs. Links you made in the host stay as they are." : next >= 0 ? L"Turn the knobs on your controller one at a time: each takes the next control. Click a control to give it another knob." : L"A knob does something else? Click it here, then move it on the controller. Right-click to undo that."; if (cc >= 0) { wchar_t t[80]; swprintf(t, 80, L"   Last heard: CC %d, value %d", cc, (int)k.lastValue); line += t; }
        left(g, line, {kLeft, 474, kRight - kLeft, 22}, skin().quiet);
    }
    void settings() {
        MenuItem size{0, L"Window size"}, bend{0, L"Pitch bend range"}, wheel{0, L"Mod wheel"};
        wheel.sub.push_back({80, L"Opens the filter", wheelDoes() == WheelCutoff}); wheel.sub.push_back({81, L"Adds vibrato", wheelDoes() == WheelVibrato}); wheel.sub.push_back({82, L"Speeds up the rotary speaker", wheelDoes() == WheelRotor});
        { const int now = px(100); std::vector<int> all{100, 125, 150, 175, 200, 250, 300}; if (std::find(all.begin(), all.end(), now) == all.end()) all.insert(std::lower_bound(all.begin(), all.end(), now), now); /* one that the corner was dragged to */ for (int p : all) size.sub.push_back({p, std::to_wstring(p) + L" %", now == p}); }
        const int now = (int)std::lround(toReal(BendRange, ins.synth.get(BendRange))); for (int s : {1, 2, 3, 4, 5, 7, 12, 24}) bend.sub.push_back({500 + s, std::to_wstring(s) + (s == 1 ? L" semitone" : L" semitones"), s == now});
        MenuItem looks{0, L"Look"}; for (int i = 0; i < kNumSkins; ++i) looks.sub.push_back({10 + i, kSkins[i].name, &skin() == &kSkins[i]});
        std::vector<MenuItem> m;
        if (host.standalone()) { host.appMenu(m); wchar_t t[48]; std::swprintf(t, 48, L"Tempo: %g BPM...", std::round(host.tempo() * 10) / 10); m.push_back({7, t}); m.push_back(MenuItem::line()); }
        for (auto& i : {looks, size, controllerMenu(), MenuItem{6, L"Map controller knobs", ins.knobs}}) m.push_back(i); m.push_back(bend); m.push_back(wheel); // the keyboard's wheels are in every version since 1.6
        if (host.usesPitchWheel()) m.push_back({8, L"MPE controller", ins.mpe}); // FL Studio gives each note its own bend by itself
        m.push_back({1, L"Multicore", ins.synth.isMulticore()}); m.push_back({2, L"Show hints", hints}); m.push_back(MenuItem::line()); { MenuItem o{5, L"Reset effects order"}; o.grayed = ins.synth.fxOrder() == kFxDefault; m.push_back(o); } m.push_back({3, L"Open preset folder"}); m.push_back({4, L"About TapparSAW"});
        const int r = popup(m, btn[BSettings]);
        if (r >= 20000) host.appPick(r); else if (r == 7) askTempo(); else if (r >= 2990) pickController(r); else if (r >= 500) once(BendRange, toNorm(BendRange, (float)(r - 500))); else if (r >= 100) resize(r);
        else if (r >= 80 && r <= 82) once(ModWheel, toNorm(ModWheel, (float)(r - 80)));
        else if (r >= 10 && r < 10 + kNumSkins) { gSkin = r - 10; platform::remember("Skin", gSkin); }
        else if (r == 1) { host.setMulticore(!ins.synth.isMulticore()); host.stateChanged(); }
        else if (r == 2) { hints = !hints; platform::remember("Hints", hints); }
        else if (r == 5) { snapshot(); ins.synth.setFxOrder(kFxDefault); reorder(); host.stateChanged(); }
        else if (r == 6) mapKnobs(!ins.knobs);
        else if (r == 8) { ins.mpe = !ins.mpe; host.stateChanged(); }
        else if (r == 3) platform::reveal(presetFolder());
        else if (r == 4) win->message(L"TapparSAW 1.25.0\n\nA free synth for FL Studio and VST3: big super saws, acid and gritty synths, modeled pianos and guitars, and real instruments in Morph. MIT license.\nNot affiliated with the Tappara hockey club, Image-Line or Steinberg.\n\nMorph sources: CC0 recordings by Versilian Studios, and TapparSAW's own sounds.\nTypeface: IBM Plex Sans Condensed, SIL Open Font License.");
        changed(); dirty();
    }

    // ---------- typing a value (Ctrl+click, Command+click on a Mac) ----------
    bool typesTempo(float x, float y) const { return kbShown && host.standalone() && tempoBox().has(x, y); }
    bool takesNumber(float x, float y) const { const int c = buttonAt(x, y) >= 0 ? -1 : ctlAt(x, y); return typesTempo(x, y) || (c >= 0 && ctls[c].t != Select); }
    void typeValue(float x, float y) {
        if (typesTempo(x, y)) { askTempo(tempoBox()); return; }
        const int c = buttonAt(x, y) >= 0 ? -1 : ctlAt(x, y); if (c < 0 || ctls[c].t == Select) return;
        endTyping(false); typing = ctls[c].p; char t[64]; formatValue(typing, ins.synth.get(typing), t, sizeof t); const Box& b = ctls[c].b;
        const float mid = ctls[c].t == Ruler ? std::clamp(x, b.x + 36, b.x + b.w - 36) : b.x + b.w / 2;
        typeAt({mid - 36, b.y + b.h - 22, 72, 22}, wideText(t));
    }
    static Box within(const Box& b) { return {b.x + 4, b.y + 2, b.w - 8, b.h - 4}; }
    void typeAt(const Box& b, const std::wstring& t) { isTyping = true; typeBox = b; hurt(b); inkFields(); win->typeStart(t, px(b.x), px(b.y), px(b.w), px(b.h)); } // the system's box is one line high, in the middle of ours, which draw() fills (1.17: what one typed stood at its top)
    void endTyping(bool keep) {
        if (!isTyping) return;
        isTyping = false; hurt(typeBox); const std::wstring w = win->typeEnd(); if (naming) { if (keep) named(w); else naming = NotNaming; dirty(); return; }
        const std::string t = ascii(w); float n; if (!keep) return;
        if (parseValue(typing, t.c_str(), n)) once(typing, n); else platform::beep();
    }
    std::wstring hintText() const {
        static const struct { int b; const wchar_t* t; } k[] = {{BPrev, L"Previous preset"}, {BNext, L"Next preset"}, {BCPrev, L"Click, then press the button on your controller for the previous preset. Program change down works without it. A second click takes the button away"}, {BCNext, L"Click, then press the button on your controller for the next preset. Program change up works without it. A second click takes the button away"}, {BHome, L"Find, hear and load a sound, and shape it, on one page. The other tabs hold all of its settings"}, {BHear, L"Plays a short phrase that suits the sound: a bass line for basses, chords for keys and pads, a line for leads. While it is lit, every preset you pick plays its phrase"}, {BLikeThis, L"The presets closest to this one: its role and kind light up, and the list starts with the sounds that measure most like it"}, {BQuick, L"Quick menu: every preset by category, your own presets and sharing"}, {BColl, L"Only sounds with this character, as measured. Choose more than one and each must hold"}, {BPlayed, L"Everything, only sounds you play yourself, or only those that play by themselves: a sequence, an arpeggio, or a phrase of Axechops"}, {BShowAll, L"Clear every filter and the search"}, {BSave, L"Save this sound as your own preset, in a category you choose or a new one"}, {BUndoAll, L"Undo the last change of any kind"}, {BRedo, L"Bring back what you undid"}, {BSynth, L"Oscillators, filter, envelopes and LFOs"}, {BSeq, L"What a held key plays: your own steps, an arpeggio, or one of the 1,800 phrases of Axechops"}, {BModeSeq, L"The steps play as a pattern from the key you hold"}, {BModeArp, L"The keys you hold take turns, with the steps as the rhythm"}, {BModeChop, L"Axechops: 1,800 written phrases, 96 licks and 8 piano parts that play from the key you hold, in time with the song"}, {BChopMidi, L"Save the phrase as a MIDI file, as it plays now: key, scale, swing, speed, and up to four times round where Flair or the player changes it"}, {BChopRoll, L"Put the phrase into this channel's piano roll in FL Studio, as it plays now. Axechops then switches off, so the notes play as written"}, {BChopPlay, L"Play the phrase without holding a key, in the chosen key or A. A key you hold leads while it is down"}, {BChopPause, L"Stop the sound and keep the place: Play goes on from there"}, {BChopStop, L"Stop the phrase and go back to its start"}, {BChopGenre, L"Show one genre's phrases, or all"}, {BChopSub, L"Show one style within the genre"}, {BChopRole, L"Bass, chords, lead or arp"}, {BChopFav, L"Only your favorite phrases. Click the star in front of a phrase to make it one"}, {BChopUp, L"The page before"}, {BChopDown, L"The next page"}, {BChopPrev, L"The phrase before in the list"}, {BChopNext, L"The next phrase in the list"}, {BFlairOn, L"Flair changes each pass a little: fills, variations, hits and pauses, on the bars you choose"}, {BFlairRoll, L"A new seed: Flair makes its changes in new ways. The same seed always plays the same, so a song sounds the same each time"}, {BMorph, L"Blend the synth with any recording, or build a sound around one"}, {BFx, L"Distortion, phaser, chorus, delay, reverb, equalizer and compressor"}, {BKind, L"What kind of sound to make"}, {BNature, L"The character the new sound should have"}, {BHeld, L"What New sound makes. Played: for your own notes. Sequence: it brings its own pattern"}, {BInit, L"Starts from nothing: a plain super saw. Undo brings back the sound before"}, {BNew, L"Makes a new sound of this kind. Undo brings back the one before"}, {BVary, L"Makes a relative of the sound you have now"}, {BPolish, L"Finishes the sound you have now: takes off sharp edges and mud with the EQ and sets its loudness"}, {BEqReset, L"Sets this point back to zero"}, {BRole1, L"Builds a finished bass around the recording"}, {BRole1 + 1, L"Builds a finished keyboard sound around the recording"}, {BRole1 + 2, L"Builds a finished pluck around the recording"}, {BRole1 + 3, L"Builds a finished lead around the recording"}, {BRole1 + 4, L"Builds a finished pad around the recording"}, {BRole6, L"Builds a slowly moving drone around the recording"}, {BMOff, L"Only the synth"}, {BMStab, L"Each note plays the recording's tone once"}, {BMLoop, L"The recording's tone moves back and forth all the time"}, {BComp, L"Every setting of the three bands"}, {BStyles, L"Ready-made compressor settings"}, {BPick, L"Choose your MIDI controller, or let TapparSAW find it"}, {BMap, L"Use your controller's knobs in this project, or stop using them. Links you made in the host are never changed"}, {BSuper, L"Seven saws caught in one wave"}, {BFlip, L"Turns the wave upside down"}, {BWLoad, L"Your saved waves, or one cycle from any WAV or MP3"}, {BWSave, L"Saves this wave as a WAV other synths can open too"}, {BSolo1, L"Hear only the lows"}, {BSolo2, L"Hear only the mids"}, {BSolo3, L"Hear only the highs"}, {BSettings, L"Window size, multicore, hints and more"}, {BLfo1, L"Shows LFO 1: vibrato, filter and pulse width"}, {BLfo2, L"Shows LFO 2, which can move two things of your choice"}, {BLfo3, L"Shows LFO 3, which can move two things of your choice"}, {BUni1, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BUni2, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BUni3, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BEdit3, L"Click to draw your own wave for oscillator 3"}, {BEdit1, L"Click to draw your own wave for oscillator 1"}, {BEdit2, L"Click to draw your own wave for oscillator 2"}, {BSmooth, L"Rounds off corners for a softer tone"}, {BNorm, L"Stretches the wave to full height"}, {BSeqClear, L"Sets every step back to the note you play"}, {BSeqRoll, host.insideFL() ? L"Puts the pattern into this channel's piano roll in FL Studio, from the keys you hold or played last. The Sequencer then switches off, so the notes play as written" : L"Saves the pattern as a MIDI file, from the keys you hold or played last"}, {BSeqLine, L"Writes a new line into the 16 steps from the key you hold: octaves, accents, rests, and slides in Mono and Legato. Each click writes another one"}, {BLibrary, L"Choose a built-in recording"}, {BLoad, L"Load a WAV or MP3"}, {BRecord, L"Record up to 12 seconds from your microphone"}, {BEarlier, L"Use an earlier part of the file"}, {BLater, L"Use a later part of the file"},
            {BRun, L"On: a key you hold plays the pattern, the arpeggio or the phrase. Off: it plays as a plain note"}, {BClose, L"Back to where you came from. What you have changed here is in the sound already"},
            {BOsc1, L"The wave of oscillator 1. Each oscillator has a drawn wave of its own"}, {BOsc2, L"The wave of oscillator 2. Each oscillator has a drawn wave of its own"}, {BOsc3, L"The wave of oscillator 3. Each oscillator has a drawn wave of its own"}, {BShape, L"One cycle of the wave, to draw with the mouse"}, {BHarm, L"The same wave as 32 bars, from the fundamental on the left to the 32nd harmonic on the right"},
            {BSine, L"Start from a sine: the fundamental alone, soft and round"}, {BTri, L"Start from a triangle: soft, with a little air above"}, {BSaw, L"Start from a saw: bright, with every harmonic"}, {BSquare, L"Start from a square: hollow, with every other harmonic"}, {BPulse, L"Start from a narrow pulse: thin and nasal"}, {BUndo, L"Undo the last change of any kind"},
            {BTry, L"A click on a preset plays a few bars that suit it, unless the song is running or you hold a key"}, {BList, L"A taller window: more presets in view, and all three LFOs and the envelopes' curves on the Synth page"}, {BKeys, L"Shows or hides the keyboard under the window, with the pitch and mod wheels"}, {BOctDown, L"Moves the keyboard down an octave"}, {BOctUp, L"Moves the keyboard up an octave"}, {BTap, L"Click in time with the music, four times or more, to set the tempo"}};
        if (naming == NameTempo) return L"Type the tempo in beats per minute, 20 to 300, and press Enter. Esc cancels. A MIDI clock from your keyboard or another program sets it too";
        if (naming) return naming == NameCategory ? L"Type a name for the new category and press Enter. Esc cancels" : L"Type a name for your preset and press Enter. It goes into " + wideText(saveTo.c_str()) + L". Esc cancels";
        if (noting()) return toast;
        const int h = drag >= 0 ? drag : hover;
        if (eqDrag) { char f[32], v[32] = ""; const EqPoint& q = kEqPoints[eqPick]; formatValue(q.freq, shown[q.freq], f, sizeof f); if (q.gain >= 0) formatValue(q.gain, shown[q.gain], v, sizeof v); return std::wstring(q.name) + L": " + wideText(f) + (q.gain >= 0 ? L", " + wideText(v) : L""); }
        if (grab >= 0 && byPanel) return L"Drop it on another effect to give it that place in the signal path. The tiles along the top show the order";
        if (h == kCornerHover || sizing) return L"Drag this corner to size the window, from 100 to 300 %. It is " + std::to_wstring(px(100)) + L" % now. Every TapparSAW window goes along, and keeps it";
        if (h >= kEnvHover && h < kEnvHover + 2 * kEnvPoints) { static const wchar_t* says[kEnvPoints] = {L"Attack: drag sideways", L"Decay sideways, sustain up and down", L"Release: drag sideways", L"Attack curve: drag up or down to bend the way up", L"Decay curve: drag up or down to bend the way down"}; return says[(h - kEnvHover) % kEnvPoints]; }
        if (h >= kChipHover) return homeHint(h);
        if (h == kBesideHover) return letters() ? L"Click a letter, or drag along them, to go to the presets that begin with it. The bar at the edge moves the list too" : L"Drag the bar to move the list. The wheel does it too";
        if (h >= 4000) return chopHint(h - 4000);
        if (h >= kStepHover) return workHint(h);
        if (h >= 3000) return stripHint(h);
        if (h >= 2100) return L"Click the name to switch this effect on or off. Drag it onto another one to change the order: sound runs as the tiles along the top show";
        if (h >= 2000) return L"Click to switch this effect on or off. Drag sideways to change the order: sound runs from left to right";
        if (h == 1000 + BName) return wideText(ins.name) + L": the sound you hear now. Click for the Browser, where it is lit in the list"; // a long name is whole here
        if (h >= 1000) { if (h - 1000 == BEdit1 && model()) return L"Click to choose another instrument, or a wave for oscillator 1"; for (auto& e : k) if (e.b == h - 1000) return e.t; return L""; }
        if (h < 0 && overEq) return L"Drag a point to lift or cut. The wheel makes a bell wider or narrower, and a double-click resets a point";
        if (h >= 0) { char v[64]; const int p = ctls[h].p; formatValue(p, shown[p], v, sizeof v); const bool own = p >= Ins1 && p <= Ins6 && model() > 0; // a real instrument's knob says what it does on this instrument
            if (p == VelFilter && acid()) return L"Accent: " + wideText(v) + L".  Hard notes and accented steps start louder and push the filter open. A 303 goes to about 70 %. Accents in a row add up";
            if (p == Glide && acid()) return L"Glide: " + wideText(v) + L".  With Acid 24 in Mono or Legato only notes that overlap slide, as on a 303. Its speed is about 66 ms";
            return (own ? std::wstring(insLabel(model(), p - Ins1)) : wideText(kParams[p].id)) + L": " + valued(p, shown[p]) + L".  " + (ctls[h].t == Ruler ? L"Drag the marker or click a number to end the pattern there" : ctls[h].t == Split ? L"Drag to choose where the two bands meet" : own ? insHint(model(), p - Ins1) : kHints[p]); }
        return 
#ifdef __APPLE__
            std::wstring(L"Drag to change. Shift for fine, double-click to reset, Command+click to type a value, right-click to ") + (host.standalone() ? L"reset." : L"automate.");
#else
            std::wstring(L"Drag to change. Shift for fine, double-click to reset, Ctrl+click to type a value, right-click to ") + (host.standalone() ? L"reset." : L"automate.");
#endif
    }

    // What the line says where there is neither a knob nor a button: over the steps, the drawn wave and the picture of a controller. Until 1.16 it told about knobs there.
    static constexpr int kStepHover = 3100, kWaveHover = 3200, kBarHover = 3210, kWareHover = 3300;
    int workAt(float x, float y) const {
        if (waveOpen() && plot.has(x, y)) return harm ? kBarHover + barAt(x) : kWaveHover;
        if (editing == VSeq && !chopPage && grid.has(x, y)) return kStepHover + rowAt(y) * kSeqSteps + stepAt(x);
        return editing == VCtl && hardwareAt(x, y) >= 0 ? kWareHover : -1;
    }
    std::wstring workHint(int h) const {
        if (h >= kWareHover) return L"Click it, then move the knob on your controller that should turn this. A right-click brings back the factory number";
        if (h >= kBarHover) return L"Harmonic " + std::to_wstring(h - kBarHover + 1) + L": " + std::to_wstring((int)std::lround(100 * barHeight(h - kBarHover))) + L" %.  Drag it up or down, or across the bars to set several";
        if (h == kWaveHover) return L"Drag to draw the wave. With Shift held the line is straight";
        const int i = (h - kStepHover) % kSeqSteps, r = (h - kStepHover) / kSeqSteps; const Step s = ins.synth.step(i); const bool arp = shown[SeqMode] > .5f; const std::wstring n = L"Step " + std::to_wstring(i + 1) + L": ", key = arp ? L"the key whose turn it is" : L"the key";
        if (r == 0) return n + (!s.on ? L"a rest" : s.semi ? std::to_wstring(std::abs(s.semi)) + (std::abs(s.semi) == 1 ? L" semitone" : L" semitones") + (s.semi > 0 ? L" above " : L" below ") + key : key + (arp ? L"" : L" itself")) + L".  Drag it up or down, or across the steps to draw a line";
        if (r == 1) return n + L"accent " + std::to_wstring((int)std::lround(100 * s.vel)) + L" %.  How hard it is played. Drag it up or down, or across the steps";
        if (r == 2) return n + (s.on ? L"plays.  Click for a rest" : L"a rest.  Click to let it play") + L", or drag across the steps";
        return n + (s.slide ? L"slides over from the step before.  Click to strike it anew" : L"is struck anew.  Click to let it slide over from the step before") + L", or drag across the steps";
    }

    // ---------- sequencer ----------
    float kPitchH = 160, kVelH = 44; static constexpr float kRowH = 22; // 1.9.3: 12 lower for the taller mode row above
    int stepAt(float x) const { return std::clamp((int)((x - grid.x) / grid.w * kSeqSteps), 0, kSeqSteps - 1); }
    void endPattern(float x) { const float n = toNorm(SeqSteps, (float)stepAt(x) + 1); if (n != ins.synth.get(SeqSteps)) setParam(SeqSteps, n); } // the step under the mouse is the last one
    int rowAt(float y) const { const float r = y - grid.y; return r < kPitchH ? 0 : r < kPitchH + kVelH ? 1 : r < kPitchH + kVelH + kRowH ? 2 : 3; } // pitch, accent, on or rest, slide
    void stepDown(float x, float y) {
        row = rowAt(y);
        if (ins.synth.get(SeqOn) < .5f) bare(SeqOn, 1); // drawing a pattern is reason enough to hear it
        const Step s = ins.synth.step(stepAt(x)); flag = row == 2 ? !s.on : !s.slide; stepPaint(x, y);
    }
    void stepPaint(float x, float y) {
        const int i = stepAt(x); Step s = ins.synth.step(i); const float r = y - grid.y;
        if (row == 0) { s.semi = std::clamp((int)std::lround(24 - r / kPitchH * 48), -24, 24); s.on = true; }
        else if (row == 1) s.vel = std::clamp(1 - (r - kPitchH - 4) / (kVelH - 8), .05f, 1.f);
        else if (row == 2) s.on = flag; else s.slide = flag;
        ins.synth.setStep(i, s); hover = kStepHover + row * kSeqSteps + i; dirty(); // the line follows the hand
    }
    void sequencer(Graphics& g) {
        if (chopPage) { chopDraw(g); return; }
        overlay(g); const bool run = shown[SeqOn] > .5f, arp = shown[SeqMode] > .5f; button(g, BRun, run ? L"On" : L"Off", run); modeCards(g, arp ? 1 : 0); button(g, BSeqRoll, host.insideFL() ? L"To piano roll" : L"Save as MIDI..."); button(g, BSeqLine, L"New line"); button(g, BSeqClear, L"Clear");
        const bool chord = shown[VMode] > .25f; const Box& q = btn[BRun]; const float hx = btn[BModeChop].x + btn[BModeChop].w + 20, hw = btn[BSeqRoll].x - 10 - hx;
        left(g, arp || chord ? L"Hold a chord: keys take turns." : L"Hold a note to play it.", {hx, q.y + 4, hw, 18}, skin().quiet);
        left(g, arp ? L"Steps that are off are rests." : L"Drag the steps for pitch.", {hx, q.y + 23, hw, 16}, skin().quiet);
        const int len = (int)std::lround(toReal(SeqSteps, shown[SeqSteps])); const float w = grid.w / kSeqSteps;
        for (int i = 0; i < kSeqSteps; ++i) { // what you set is in the accent: the pitch and the accent of each step. On and Slide are switches and only fill
            const Step s = ins.synth.step(i); const float x = grid.x + w * i; const bool live = i < len, plays = live && s.on; float y = grid.y;
            if (i / 4 % 2 == 0) fill(g, {x, y, w, grid.h}, skin().wellAlt); fill(g, {x, y, 1, grid.h}, skin().grid);
            for (int k : {-12, 12}) fill(g, {x + 1, y + kPitchH * (24 - k) / 48, w - 1, 1}, skin().grid); fill(g, {x + 1, y + kPitchH / 2, w - 1, 1}, skin().rule);
            if (s.on) { const Box n{x + 5, y + std::clamp(kPitchH * (24 - s.semi) / 48 - 9, 1.f, kPitchH - 19), w - 9, 18}; fill(g, n, live ? skin().accent : skin().track); wchar_t t[8]; swprintf(t, 8, s.semi ? L"%+d" : L"0", s.semi); text(g, t, n, type::Body, live ? skin().onAccent : skin().quiet, StringAlignmentCenter, FontStyleBold); }
            y += kPitchH + 4; const float h = (kVelH - 8) * s.vel, cx = x + w / 2; fill(g, {cx - 2, y, 4, kVelH - 8}, skin().track); fill(g, {cx - 2, y + (kVelH - 8) - h, 4, h}, plays ? skin().accent : skin().off); if (plays) cap(g, cx, y + (kVelH - 8) - h, 22, false);
            y = grid.y + kPitchH + kVelH;
            for (int k = 0; k < 2; ++k, y += kRowH) { const bool lit = k ? s.slide : s.on; if (lit) fill(g, {x + 5, y + 2, w - 9, kRowH - 4}, live ? skin().controlHot : skin().control); text(g, k ? L"Slide" : s.on ? L"On" : L"Rest", {x, y, w, kRowH}, type::Body, lit && live ? skin().words : skin().off); }
        }
        fill(g, {grid.x + grid.w, grid.y, 1, grid.h}, skin().grid); ruler(g, len);
        left(g, L"Pitch", {kLeft, grid.y + kPitchH / 2 - 9, 52, 18}, skin().quiet); left(g, L"Accent", {kLeft, grid.y + kPitchH + kVelH / 2 - 9, 52, 18}, skin().quiet);
    }

    Box rulerStep(int i) const { return {grid.x + grid.w / kSeqSteps * i, grid.y - 21, grid.w / kSeqSteps, 20}; }
    void ruler(Graphics& g, int len) { // step numbers, the one that plays lit (1.17), and the marker where the pattern starts over
        const float w = grid.w / kSeqSteps, y = grid.y - 20, end = grid.x + w * len; bool hot = false; for (int i : {drag, hover}) hot |= i >= 0 && i < (int)ctls.size() && ctls[i].t == Ruler;
        for (int i = 0; i < kSeqSteps; ++i) text(g, std::to_wstring(i + 1), {grid.x + w * i, y - 1, w, 14}, type::Body, i >= len ? skin().off : i == seenStep ? skin().lamp : skin().words, StringAlignmentCenter, i == len - 1 || i == seenStep ? FontStyleBold : FontStyleRegular);
        meterBar(g, {grid.x, y + 15, grid.w, 4}, 0, (float)len / kSeqSteps, skin().accent); if (seenStep >= 0 && seenStep < len) fill(g, {grid.x + w * seenStep, y + 15, w, 4}, skin().lamp); fill(g, {end - 1, y + 15, 2, 5 + grid.h}, skin().accent); // runs down to the last row
        fill(g, {end - 5, y + 6, 10, 18}, hot ? skin().discHot : skin().disc); fill(g, {end - 1, y + 9, 2, 12}, skin().pointer); left(g, L"Steps", {kLeft, y, 52, 18}, skin().quiet);
    }

    // ---------- unison ----------
    Box unisonBox(int o) const { return {kLeft + kCol * o, 112, kColW, 120}; }
    void unison(Graphics& g) {
        overlay(g); const float side = kLeft + 320; left(g, L"Each dot is one voice: pitch runs from bottom to top, stereo from left to right, and bigger dots are louder.", {side, 448, kRight - side, 20}, skin().quiet);
        static const wchar_t* names[kOscs] = {L"Osc 1", L"Osc 2", L"Osc 3"};
        for (int o = 0; o < kOscs; ++o) {
            const Box b = unisonBox(o); const OscParams& q = kOsc[o]; title(g, names[o], b.x, kTop + 8);
            auto real = [&](int p) { return toReal(p, shown[p]); }; const int chord = (int)real(q.stack); const bool silent = shown[q.level] <= 0;
            Stack s; layoutStack(s, (int)std::lround(real(q.voices)), (Spread)(int)real(q.shape), chord, shown[q.mix], shown[q.width], 1, false);
            const ChordNotes& c = kChords[chord]; int low = 0, high = 0; for (int i = 0; i < c.count; ++i) { low = std::min(low, c.semi[i]); high = std::max(high, c.semi[i]); }
            const float per = c.count > 1 ? 72.f / (high - low) : 0, sway = (c.count > 1 ? 12.f : 46.f) * shown[q.detune] / .11f, cx = b.x + b.w / 2, cy = b.y + b.h / 2, mid = (low + high) * .5f; Pen line(skin().grid, 1);
            g.DrawLine(&line, cx, b.y, cx, b.y + b.h); for (int i = 0; i < c.count; ++i) { const float y = cy - (c.semi[i] - mid) * per; g.DrawLine(&line, b.x, y, b.x + b.w, y); }
            float most = 0; for (int i = 0; i < s.n; ++i) most = std::max(most, s.gl[i] * s.gl[i] + s.gr[i] * s.gr[i]);
            SolidBrush dot(silent ? skin().track : skin().words), twin(silent ? skin().track : skin().lamp); const float turn = shown[q.sep] * 1.5707963f, pan = real(q.pan);
            for (int copy = shown[q.sep] > 0; copy >= 0; --copy) for (int i = s.n - 1; i >= 0; --i) { // a separated oscillator shows its second copy in the lamp's colour
                const float gl = copy ? 0 : s.gl[i] * std::min(1.f, 1 - pan), gr = (copy ? std::sin(turn) : std::cos(turn)) * s.gr[i] * std::min(1.f, 1 + pan), l = gl * gl, r = gr * gr; if (l + r <= 1e-6f) continue;
                const float at = (r - l) / (l + r), in = at * .75f + .25f * (r - l) / most, size = 2 + 5 * std::sqrt((l + r) / most), px = cx + (copy || turn > 0 ? in : at) * (b.w / 2 - 14) + (copy ? -1 : turn > 0 ? 1 : 0) * (s.gr[i] - s.gl[i]) / std::sqrt(most) * -18, py = cy - (s.semi[i] - mid) * per - s.spread[i] * sway - (copy ? 2.5f : turn > 0 ? -2.5f : 0);
                const float qx = std::clamp(px, b.x + size, b.x + b.w - size); g.FillEllipse(copy ? &twin : &dot, qx - size, py - size, 2 * size, 2 * size);
            }
            left(g, L"L", {b.x, b.y + b.h - 18, 14, 16}, skin().quiet); text(g, L"R", {b.x + b.w - 14, b.y + b.h - 18, 14, 16}, type::Body, skin().quiet, StringAlignmentFar); if (silent) text(g, L"Silent: raise Level to hear it", {b.x + 60, kTop + 8, 200, 20}, type::Body, skin().words, StringAlignmentNear);
        }
        fill(g, {kLeft, 388, kRight - kLeft, 1}, skin().rule); title(g, L"All oscillators", kLeft, 396);
    }

    // ---------- compressor ----------
    Box compBox(int b) const { return {kLeft + kCol * b, 184, kColW, 144}; }
    // Where low, mid and high meet. The two borders can be dragged; each band shows how loud it is and how far it is held back.
    void bands(Graphics& g, const Box& b) {
        if (!inDamage({b.x - 6, b.y, b.w + 12, b.h})) return; const bool off = shown[CMix] <= 0, tall = b.h > 50; auto& comp = ins.synth.compressor(); fill(g, b, skin().well);
        for (float hz : {50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f}) fill(g, {b.x + b.w * octave10(hz), b.y, 1, 6}, skin().quiet); // a ruler along the top, clear of the words
        const float at[4] = {b.x, splitX({CLow, Split, b}), splitX({CHigh, Split, b}), b.x + b.w}; static const wchar_t* names[3] = {L"Low", L"Mid", L"High"};
        for (int k = 0; k < 3; ++k) {
            const float x = at[k] + 8, w = at[k + 1] - at[k] - 16; if (w < 8) continue; const float level = comp.level[k], moved = comp.moved[k];
            if (!off) { const Box m{x, b.y + b.h - 10, w, 4}; meterBar(g, m, 0, std::clamp((level + 60) / 66, 0.f, 1.f), skin().lamp); if (std::fabs(moved) > .1f) { const float d = w * std::min(1.f, std::fabs(moved) / 24); fill(g, {x + w - d, m.y - 2, d, 8}, skin().words); } } // the lamp shows the level, the white end how far the band is held back
            if (type::width(names[k], type::Title) * 1.01f <= w + 8) text(g, names[k], {x - 4, b.y + (tall ? 8 : 6), w + 8, 20}, type::Title, off ? skin().quiet : skin().words, StringAlignmentCenter, FontStyleBold);
            if (tall && !off && w > 44) { wchar_t t[24]; swprintf(t, 24, L"%+.1f dB", std::fabs(moved) < .05f ? 0.f : moved); text(g, t, {x - 4, b.y + 30, w + 8, 18}, type::Body, skin().quiet); }
        }
        for (int k = 1; k < 3; ++k) { // the two borders: a value you set, held like a slider
            const int p = k == 1 ? CLow : CHigh; const bool hot = (drag >= 0 && ctls[drag].t == Split && ctls[drag].p == p) || (hover >= 0 && hover < (int)ctls.size() && ctls[hover].t == Split && ctls[hover].p == p);
            fill(g, {at[k] - 1, b.y, 2, b.h}, skin().accent); fill(g, {at[k] - 5, b.y, 10, 16}, hot ? skin().discHot : skin().disc); fill(g, {at[k] - 1, b.y + 3, 2, 10}, skin().pointer);
            if (hot) { char t[24]; formatValue(p, shown[p], t, sizeof t); const float w = 60, x = std::clamp(at[k] - w / 2, b.x, b.x + b.w - w); fill(g, {x, b.y + b.h / 2 - 6, w, 20}, skin().control); text(g, wideText(t), {x, b.y + b.h / 2 - 6, w, 20}, type::Body, skin().words); }
        }
    }
    void styles() {
        std::vector<MenuItem> m; int i = 0; for (auto& s : kCompStyles) m.push_back({++i, wideText(s.name)}); m.push_back(MenuItem::line()); m.push_back({100, L"Reset compressor"});
        const int r = popup(m, btn[BStyles]); if (r <= 0) return;
        snapshot(); for (int k = 0; k < 24; ++k) bare(CPush + k, r == 100 ? defaultNorm(CPush + k) : toNorm(CPush + k, kCompStyles[r - 1].v[k]));
        host.stateChanged();
    }
    void compressor(Graphics& g) {
        overlay(g); button(g, BStyles, L"Presets"); const bool off = shown[CMix] <= 0; auto& comp = ins.synth.compressor(); bands(g, bandBar(VComp));
        left(g, off ? L"The compressor is off. Raise Mix or pick a preset." : L"Holds back loud lows, mids and highs separately. Drag the two borders to choose where the bands meet.", {btn[BStyles].x + 104, btn[BStyles].y, 780, 28}, off ? skin().words : skin().quiet);
        static const wchar_t* names[3] = {L"Low", L"Mid", L"High"}; char lo[24], hi[24]; formatValue(CLow, shown[CLow], lo, sizeof lo); formatValue(CHigh, shown[CHigh], hi, sizeof hi); const std::wstring range[3] = {L"below " + wideText(lo), wideText(lo) + L" to " + wideText(hi), L"above " + wideText(hi)};
        Pen grid2(skin().grid, 1), line(off ? skin().off : skin().words, 2); line.SetLineJoin(LineJoinRound);
        for (int b = 0; b < 3; ++b) {
            const Box c = compBox(b); if (!inDamage(c)) continue; fill(g, {c.x, c.y, c.w, 1}, skin().rule); title(g, names[b], c.x, c.y + 6); left(g, range[b], {c.x + 44, c.y + 6, 220, 21}, skin().quiet); button(g, BSolo1 + b, L"Solo", comp.solo == b);
            auto real = [&](int i) { return toReal(C1Thr + b * Compressor::kSettings + i, shown[C1Thr + b * Compressor::kSettings + i]); }; const float thr = real(0), knee = toReal(CKnee, shown[CKnee]);
            const Box q{c.x, c.y + 34, 108, 106}; auto X = [&](float db) { return q.x + q.w * std::clamp((db + 60) / 72, 0.f, 1.f); }; auto Y = [&](float db) { return q.y + q.h * (1 - std::clamp((db + 60) / 72, 0.f, 1.f)); }; // -60 to +12 dB, in to the right, out upwards
            fill(g, q, skin().well); g.DrawLine(&grid2, q.x, q.y + q.h, q.x + q.w, q.y); fill(g, {X(thr) - 1, q.y, 2, q.h}, off ? skin().off : skin().accent);
            std::vector<PointF> v; for (float db = -60; db <= 12; db += 2) v.push_back(PointF(X(db), Y(db + Compressor::change(db, thr, real(1), knee, real(4)) + real(5)))); g.DrawLines(&line, v.data(), (int)v.size());
            const float level = comp.level[b], moved = comp.moved[b]; if (!off && level > -60) { SolidBrush dot(skin().lamp); const float x = std::clamp(X(level), q.x + 4, q.x + q.w - 4), y = std::clamp(Y(level + moved + real(5)), q.y + 4, q.y + q.h - 4); g.FillEllipse(&dot, x - 4, y - 4, 8.f, 8.f); } // whole, inside its square
            const float mx = c.x + 128, mw = c.w - 128, at = mx + mw * (thr + 60) / 72, mid = mx + mw / 2, d = off ? 0 : std::clamp(moved / 24, -1.f, 1.f) * mw / 2; wchar_t t[32]; left(g, L"Level", {mx, c.y + 42, 100, 18}, skin().quiet); left(g, L"Change", {mx, c.y + 90, 100, 18}, skin().quiet);
            meterBar(g, {mx, c.y + 64, mw, 4}, 0, off ? 0 : std::clamp((level + 60) / 72, 0.f, 1.f), skin().lamp); fill(g, {at - 1, c.y + 59, 2, 14}, off ? skin().off : skin().accent); // the threshold
            fill(g, {mx, c.y + 112, mw, 4}, skin().track); fill(g, {d < 0 ? mid + d : mid, c.y + 112, std::fabs(d), 4}, skin().lamp); fill(g, {mid - 1, c.y + 107, 2, 14}, skin().quiet);
            if (!off && level > -60) { swprintf(t, 32, L"%.0f dB", level); text(g, t, {mx + mw - 80, c.y + 42, 80, 18}, type::Body, skin().words, StringAlignmentFar); } if (!off) { swprintf(t, 32, L"%+.1f dB", std::fabs(moved) < .05f ? 0.f : moved); text(g, t, {mx + mw - 80, c.y + 90, 80, 18}, type::Body, skin().words, StringAlignmentFar); }
        }
        fill(g, {kLeft, 412, kRight - kLeft, 1}, skin().rule);
    }

    // ---------- effects ----------
    void grip(Graphics& g, float x, float y, bool hot) { const Color c = hot ? skin().words : skin().quiet; for (int i = 0; i < 6; ++i) fill(g, {x + 4.f * (i % 2), y + 4.f * (i / 2), 2, 2}, c); } // six dots: this can be dragged
    void effects(Graphics& g) {
        left(g, L"Signal path", {kLeft, fxTile[shownOrder[0]].y, 80, 32}, skin().quiet); static const wchar_t* names[kNumFx] = {L"Distortion", L"Phaser", L"Chorus", L"Delay", L"Reverb", L"Compressor", L"EQ"};
        for (int i = 0; i < kNumFx; ++i) { // one at work has a tooth and bold words, one that rests is only its name
            const int f = shownOrder[i]; const Box& b = fxTile[f]; if (!inDamage({b.x, b.y, b.w + 8, b.h})) continue; const bool lit = fxLit(f), hot = hover == 2000 + f || grab == f; fill(g, b, hot ? skin().controlHot : lit ? skin().control : skin().wellAlt); if (grab == f) frame(g, b, skin().words);
            if (lit) tooth(g, b.x + 10, b.y + 12, skin().lamp); text(g, names[f], {b.x + 26, b.y, b.w - 42, b.h}, type::Title, lit ? skin().words : skin().quiet, StringAlignmentNear, lit ? FontStyleBold : FontStyleRegular); grip(g, b.x + b.w - 16, b.y + 11, hot);
            if (i + 1 < kNumFx) { SolidBrush a(skin().quiet); const float x = b.x + b.w + 1.5f, y = b.y + b.h / 2; PointF t[3] = {PointF(x, y - 4), PointF(x + 5, y), PointF(x, y + 4)}; g.FillPolygon(&a, t, 3); }
        }
        if (grab >= 0 && byPanel) { auto around = [&](int f, Color c) { const Box& b = fxBox[f]; frame(g, {b.x - 8, b.y, b.w + 16, b.h}, c); }; around(grab, skin().words); if (over >= 0 && over != grab) around(over, skin().quiet); }
        controls2(g); button(g, BStyles, L"Presets"); button(g, BComp, L"All settings"); button(g, BEqReset, L"Reset");
        if (const Box b{fxBox[FxDistort].x + 156, fxBox[FxDistort].y + 34, 66, 56}; inDamage(b)) { // what the distortion does to a wave
            fill(g, b, skin().well); fill(g, {b.x, b.y + b.h / 2, b.w, 1}, skin().grid); fill(g, {b.x + b.w / 2, b.y, 1, b.h}, skin().grid); Pen l(shown[DistMix] > 0 ? skin().words : skin().off, 2); l.SetLineJoin(LineJoinRound);
            std::vector<PointF> v; for (int i = 0; i <= 60; ++i) { const float x = i / 30.f - 1; v.push_back(PointF(b.x + b.w * i / 60, b.y + b.h * (.5f - .42f * std::clamp(Effects::curveAt((int)toReal(DistType, shown[DistType]), shown[DistDrive], x * .6f), -1.15f, 1.15f)))); } g.DrawLines(&l, v.data(), (int)v.size()); }
        equalizer(g); bands(g, bandBar(VFx));
    }
    bool scopeMoved() { // the live spectrum, about fifteen times a second
        const uint32_t t = platform::ticks(), at = ins.synth.scopeAt(); if (t - scopeTime < 60) return false; scopeTime = t; if (at == scopeSeen && quiet) return false; const bool still = at == scopeSeen; scopeSeen = at;
        constexpr int N = Synth::kScope; std::vector<float> x(N); ins.synth.readScope(x.data()); std::vector<std::complex<double>> f(N); for (int i = 0; i < N; ++i) f[i] = x[i] * (.5 - .5 * std::cos(6.283185307 * i / N)); fft(f, false); const float sr = (float)ins.synth.sampleRate(); bool any = false;
        for (int k = 0; k < kSpecBars; ++k) { const float lo = hzAt((float)k / kSpecBars), hi = hzAt((k + 1.f) / kSpecBars); int a = std::max(1, (int)(lo * N / sr)), b = std::max(a + 1, (int)std::ceil(hi * N / sr)); double m = 0; for (int i = a; i < std::min(b, N / 2); ++i) m = std::max(m, std::norm(f[i])); const float db = still ? -120.f : (float)(10 * std::log10(m * 16 / ((double)N * N) + 1e-12)) + 1.5f * octave10(lo) * 9.97f, v = std::clamp((db + 66) / 66, 0.f, 1.f); spectrum[k] = std::max(v, spectrum[k] - .06f); any |= spectrum[k] > 0; }
        const bool was = quiet; quiet = !any; return any || !was; // while nothing sounds there is nothing to draw again
    }
    void eqGrid(Graphics& g) { // one of the page's still parts
        if (!inDamage(eq)) return; fill(g, eq, skin().well); Pen grid(skin().grid, 1), zero(skin().rule, 1); for (float hz : {50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f}) { const float x = eq.x + eq.w * octave10(hz); g.DrawLine(&grid, x, eq.y, x, eq.y + eq.h); } for (float db : {-12.f, 12.f}) g.DrawLine(&grid, eq.x, dbY(db), eq.x + eq.w, dbY(db)); g.DrawLine(&zero, eq.x, dbY(0), eq.x + eq.w, dbY(0));
    }
    void equalizer(Graphics& g) {
        if (!inDamage({eq.x - 10, eq.y - 10, kRight - eq.x + 10, eq.h + 20})) return; // its points reach over the edge, and the name of the chosen one stands beside it
        if (!quiet) { std::vector<PointF> v; v.push_back(PointF(eq.x, eq.y + eq.h)); for (int k = 0; k < kSpecBars; ++k) v.push_back(PointF(eq.x + eq.w * (k + .5f) / kSpecBars, eq.y + eq.h - spectrum[k] * (eq.h - 4))); v.push_back(PointF(eq.x + eq.w, eq.y + eq.h)); const Color c = skin().lamp; SolidBrush f(Color(70, c.GetR(), c.GetG(), c.GetB())); g.FillPolygon(&f, v.data(), (int)v.size()); }
        float v[NumParams]; for (int p = EOn; p <= EHiCut; ++p) v[p] = toReal(p, shown[p]); const bool on = v[EOn] > .5f; v[EOn] = 1; const float sr = (float)ins.synth.sampleRate(); EqBand b[kEqBands]; int id[kEqBands]; const int n = eqStages(v, sr, b, id); std::vector<PointF> c;
        for (int i = 0; i <= 150; ++i) { const float hz = hzAt(i / 150.f); float a = 1; for (int k = 0; k < n; ++k) a *= b[k].gainAt(hz, sr); c.push_back(PointF(eq.x + eq.w * i / 150, std::min(eq.y + eq.h - 1, dbY(20 * std::log10(std::max(a, 1e-4f)))))); }
        Pen l(on ? skin().words : skin().off, 2); l.SetLineJoin(LineJoinRound); g.DrawLines(&l, c.data(), (int)c.size());
        for (int k = 0; k < kPoints6; ++k) { // a point that does something is a knob's disc, the one in hand is chosen
            const EqPoint& q = kEqPoints[k]; const bool used = on && (q.gain >= 0 ? std::fabs(v[q.gain]) > .02f : q.freq == ELoCut ? v[ELoCut] > 10.5f : v[EHiCut] < 19900), pick2 = k == eqPick; const float x = pointX(k), y = pointY(k), r = 8;
            SolidBrush dot(pick2 ? skin().accent : used ? skin().disc : skin().control); g.FillEllipse(&dot, x - r, y - r, 2 * r, 2 * r); text(g, std::to_wstring(k + 1), {x - 8, y - 8, 16, 16}, type::Small, pick2 ? skin().onAccent : used ? skin().pointer : skin().quiet, StringAlignmentCenter, FontStyleBold);
        }
        text(g, kEqPoints[eqPick].name, {btn[BEqReset].x - 7, eq.y + 78, kCell, 24}, type::Body, skin().words, StringAlignmentCenter, FontStyleBold); if (!on) text(g, L"Off: click EQ in the signal path", {eq.x, eq.y + 6, eq.w, 18}, type::Body, skin().words);
    }

    // ---------- making sounds: works in the background, so nothing stops while it listens ----------
    struct Making { std::thread t; std::atomic<bool> done{false}; std::vector<uint8_t> out; long hands = 0; int rev = 0; ~Making() { if (t.joinable()) t.join(); } };
    template <class F> void make(F job, int from) {
        if (making) return; busy = from; making = std::make_unique<Making>(); Making* m = making.get(); m->hands = hands; m->rev = ins.revision; const uint32_t seed = platform::ticks() * 2654435761u + ++made2; const auto state = ins.save(); // plain captures: GCC's Objective-C++ reads [x = ...] as a message
        m->t = std::thread([m, job, seed, state] { auto i = std::make_unique<Instrument>(); i->load(state.data(), state.size()); job(*i, seed); m->out = i->save(); m->done = true; });
    }
    bool made() { // the window's timer brings the result in as one step for Undo
        if (!making || !making->done) return false; making->t.join(); const auto d = std::move(making->out); const bool late = making->hands != hands || making->rev != ins.revision; making.reset(); busy = -1; if (late) return true; // a knob, a preset or an Undo meanwhile: the later word counts (1.17)
        snapshot(); apply(d); cold(); settled(); return true;
    }
    void drop(Graphics& g, int b, const std::wstring& t) { const Box& q = btn[b]; if (!inDamage(q)) return; fill(g, q, hover == 1000 + b ? skin().controlHot : skin().control); left(g, t, {q.x + 8, q.y, q.w - 26, q.h}, skin().words); chevron(g, q.x + q.w - 12, q.y + q.h / 2, false, skin().quiet); }
    void stripDraw(Graphics& g) {
        drop(g, BKind, wideText(kCategories[kind])); drop(g, BNature, wideText(kCharacters[nature])); drop(g, BHeld, heldNotes ? L"Played" : L"Sequence");
        if (inDamage(btn[BNew])) { fill(g, btn[BNew], hover == 1000 + BNew || busy == BNew ? skin().discHot : skin().controlHot); text(g, busy == BNew ? L"Listening..." : L"New sound", btn[BNew], type::Body, skin().words, StringAlignmentCenter, FontStyleBold); } button(g, BInit, L"Init"); button(g, BVary, busy == BVary ? L"..." : L"Vary"); button(g, BPolish, busy == BPolish ? L"..." : L"Polish");
        for (int i = 0; i < (int)ctls.size(); ++i) if (ctls[i].view == VStrip) control(g, i);
        auto shows = [&](int b, const wchar_t* t, bool on) { const Box& k = btn[b]; if (!inDamage(k)) return; if (hover == 1000 + b) fill(g, k, skin().control); text(g, t, {k.x + 6, k.y, k.w - 22, k.h}, type::Body, skin().quiet); chevron(g, k.x + k.w - 14, k.y + k.h / 2, on, skin().quiet); }; // points the way it goes
        shows(BList, L"Tall window", tall); shows(BKeys, L"Keyboard", kbShown);
    }

    // ---------- morph ----------
    // Runs something that sets parameters directly, then tells the host what changed.
    template <class F> void told(F&& f) { float was[NumParams]; for (int i = 0; i < NumParams; ++i) was[i] = ins.synth.get(i); f(); for (int i = 0; i < NumParams; ++i) if (const float v = ins.synth.get(i); v != was[i]) bare(i, v); }
    void morphOn() { if (ins.synth.get(MMode) < .25f) told([&] { fitMorph(ins, real(ins, MAmount)); }); } // touching the slider is enough: the rest is set to suit the recording
    void useImprint(const Imprint& i, bool keepSource = false) {
        snapshot(); if (!keepSource) { source.clear(); source.shrink_to_fit(); }
        ins.synth.imprint.set(i); told([&] { const float a = real(ins, MAmount); fitMorph(ins, ins.synth.get(MMode) < .25f || a < .2f ? .7f : a); }); cold(); note.clear(); host.stateChanged(); dirty();
    }
    void imprintMenu() { // by the way they are played
        static const struct { const wchar_t* name; std::vector<const char*> of; } groups[] = {{L"Strings and keys", {"Grand Piano", "Harpsichord", "Concert Harp", "Zither Bend", "Pizzicato", "Upright Bass"}}, {L"Mallets and bells", {"Marimba", "Vibraphone", "Glockenspiel", "Tubular Bell", "Hand Chime", "Wood Bars", "Thumb Piano", "Log Drum", "Temple Gong"}}, {L"Bowed and blown", {"Violins", "Cellos", "Bowed Shiver", "Bowed Vibes", "Wine Glass", "Flute", "Clarinet", "Reed Breath", "French Horn", "Trumpet", "Muted Brass", "Cathedral Pipe"}}, {L"Unusual", {"Deep Drone", "Growl", "Hand Wah", "Falling Brass", "Wobble Metal", "Hand Siren"}}, {L"Textures", {"Tape Warmth", "Vinyl Dust", "Grain Cloud", "Tube Glow", "Soft Air", "Analog Drift"}}, {L"Drum & Bass", {"Reese Tear", "Neuro Grind", "Hoover Rasp", "Talking Bass", "Metal Snarl", "Liquid Round", "Foghorn"}}, {L"Orchestra hits", {"Hit Minor", "Hit Major", "Hit Open"}}, {L"Voices", {"Choir Aah", "Choir Ooh", "Angel Eeh", "Solo Aah", "Bass Ooh", "Vowel Walk", "Hum", "Breathy Aah"}}};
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
    void cold() { heat.reset(); if (editing == VMorph) back.reset(); } // another recording
    void heatDraw(Graphics& g) { // the recording in Morph, one of the page's still parts (1.17)
        const Imprint im = ins.synth.imprint.get(); if (im.frames < 2 || !inDamage(map)) return;
        if (!heat) { // time runs right, low tones at the bottom
            const int cols = std::min(im.frames, 528); heat.reset(new Bitmap(cols, kBands, PixelFormat32bppARGB));
            for (int x = 0; x < cols; ++x) for (int b = 0; b < kBands; ++b) {
                const float v = std::clamp((im.level[(size_t)(x * (im.frames - 1) / std::max(1, cols - 1)) * kBands + b] - 70) / 160.f, 0.f, 1.f); const Color* c = skin().heat; auto mix = [&](BYTE lo, BYTE mid, BYTE hi) { return (BYTE)(v < .55f ? lo + (mid - lo) * v / .55f : mid + (hi - mid) * (v - .55f) / .45f); };
                heat->SetPixel(x, kBands - 1 - b, Color(255, mix(c[0].GetR(), c[1].GetR(), c[2].GetR()), mix(c[0].GetG(), c[1].GetG(), c[2].GetG()), mix(c[0].GetB(), c[1].GetB(), c[2].GetB())));
            }
        }
        g.SetInterpolationMode(InterpolationModeHighQualityBilinear); ImageAttributes ia; ia.SetWrapMode(WrapModeTileFlipXY);
        g.DrawImage(heat.get(), RectF(map.x, map.y, map.w, map.h), 0, 0, (REAL)heat->GetWidth(), (REAL)heat->GetHeight(), UnitPixel, &ia);
    }
    Box morphLine(float at) const { return {map.x + map.w * at - 1, map.y, 2, map.h}; }
    void morph(Graphics& g) {
        overlay(g); const int mode = (int)toReal(MMode, shown[MMode]); static const wchar_t* names[] = {L"Off", L"Stab", L"Loop"}; for (int i = 0; i < 3; ++i) button(g, BMOff + i, names[i], mode == i);
        const Imprint im = ins.synth.imprint.get(); const Nature n = natureOf(im); drop(g, BLibrary, wideText(im.name)); button(g, BLoad, L"Load file"); button(g, BRecord, mic ? L"Stop" : L"Record", mic != nullptr);
        text(g, !n.rings ? L"No clear tone in it: colors the synth" : n.restless ? L"Speech or a growl: its tone keeps moving" : n.held ? L"Blown or bowed: sounds while you hold the key" : L"Struck or plucked: rings and dies away", {btn[BRecord].x + 96, btn[BRecord].y, 420, 28}, type::Body, skin().quiet, StringAlignmentNear);
        if (!inDamage(map)) {}
        else if (mic) {
            fill(g, map, skin().well); const size_t at = mic->recorded(), all = 44100 * 12; const float sec = at / 44100.f; SolidBrush on(skin().words);
            for (int i = 0; i < 264; ++i) { const size_t c = (size_t)(i * all / 264); if (c >= at) break; int pk = 0; for (size_t k = c; k < std::min(at, c + all / 264); k += 8) pk = std::max(pk, std::abs((int)mic->data()[k])); const float h = std::max(2.f, map.h * pk / 32768.f); g.FillRectangle(&on, map.x + map.w * i / 264, map.y + (map.h - h) / 2, map.w / 264 - 1, h); }
            wchar_t t[48]; swprintf(t, 48, L"Recording %.1f s of 12 s", sec); text(g, t, {map.x + 10, map.y + 6, 240, 20}, type::Body, skin().words, StringAlignmentNear);
        } else if (im.frames > 1) {
            if (mode) fill(g, morphLine(lastPos), skin().accent);
            wchar_t t[32]; swprintf(t, 32, L"%.1f s", im.frames / kFrameRate); text(g, t, {map.x + map.w - 70, map.y + 4, 62, 18}, type::Body, skin().words, StringAlignmentFar);
        }
        left(g, L"High", {kLeft, map.y, 40, 18}, skin().quiet); left(g, L"Low", {kLeft, map.y + map.h - 18, 40, 18}, skin().quiet);
        text(g, L"Synth", {kLeft, 320 + more(), 130, 28}, type::Lead, skin().words, StringAlignmentFar, FontStyleBold); text(g, fit(wideText(im.name), type::Lead, 124), {974, 320 + more(), 130, 28}, type::Lead, skin().words, StringAlignmentNear, FontStyleBold);
        text(g, L"Turn it into", {kLeft, btn[BRole1].y, 130, 32}, type::Body, skin().quiet, StringAlignmentFar); for (int i = 0; i < kNumRoles; ++i) button(g, BRole1 + i, busy == BRole1 + i ? L"Listening..." : wideText(kRoles[i]).c_str(), busy == BRole1 + i);
        std::wstring line = note; const float tx = kLeft, ty = 428 + more();
        if (longSource()) { button(g, BEarlier, L"Earlier"); button(g, BLater, L"Later"); const int a = (int)sourceAt, total = (int)(source.size() / sourceRate), b = std::min(total, a + 12); if (line.empty()) { wchar_t t[80]; swprintf(t, 80, L"Using %d:%02d to %d:%02d of %d:%02d", a / 60, a % 60, b / 60, b % 60, total / 60, total % 60); line = t; } }
        if (!line.empty()) left(g, line, {tx, ty, 530, 20}, note.empty() ? skin().quiet : skin().words);
        else { static const wchar_t* help[3] = {L"Slide from the synth toward the recording, or let one click build a finished", L"sound around it. Any WAV or MP3 will do: drop one on the window, or record", L"up to 12 seconds."}; for (int i = 0; i < 3; ++i) left(g, help[i], {tx, ty + 18.f * i, 530, 18}, skin().quiet); }
    }
    void fader(Graphics& g, const Ctl& c, bool hot) { // the long Morph slider, with its number on the cap
        const Box& b = c.b; const float v = shown[c.p], x0 = b.x + 14, w = b.w - 28, cy = b.y + b.h / 2, x = x0 + w * v; const bool on = shown[MMode] > .25f;
        meterBar(g, {x0, cy - 4, w, 8}, 0, v, on ? skin().accent : skin().off); for (int k = 0; k <= 10; ++k) fill(g, {x0 + w * k / 10 - (k == 10), cy + 12, 1, k % 5 ? 4.f : 8.f}, skin().quiet);
        fill(g, {x - 20, cy - 14, 40, 28}, hot ? skin().discHot : skin().disc); fill(g, {x - 1, cy + 9, 2, 5}, skin().pointer); wchar_t t[8]; swprintf(t, 8, L"%d", (int)std::lround(v * 100)); text(g, t, {x - 20, cy - 14, 40, 24}, type::Title, skin().pointer, StringAlignmentCenter, FontStyleBold);
    }

    void openController() { close(); if (win) win->searchEnd(); editing = VCtl; relayout(); } // the Presets page and Axechops leave their search box behind otherwise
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
            case BHear: hearAll = !hearAll; if (hearAll) hear(); else hearStop(); break;
            case BLikeThis: { const int r = rowOf(); if (r < 0) { say(L"Save the sound as a preset first: More like this starts from a preset"); break; } const Tags& t = rows[r].tags; const std::string q = bf.query; bf = BrowseFilter(); coll = 0; guitars = false;
                              if (!q.empty()) homeSearch(); if (t.role >= 0) bf.roles = 1u << t.role; if (t.like >= 0) bf.likes = 1u << t.like; nearTo = r; refilter(); top = 0; showPick(); break; } // its role and kind light up, the closest come first
            case BQuick: presetMenu(); break;
            case BColl: { std::vector<MenuItem> m{{1, L"Any character", !bf.traits}, MenuItem::line()}; for (int f = 0; f < 5; ++f) for (int i : kTelling) if (kFamily[i] == f) { MenuItem w{2 + i, wideText(kTraits[i]), (bf.traits >> i & 1) != 0}; w.tint = rgb(kSkins[2].family[f]); m.push_back(w); } // words add up: each one must hold
                          const int r = popup(m, btn[BColl]); if (r > 0) { if (r == 1) bf.traits = 0; else bf.traits ^= 1u << (r - 2); refilter(); top = 0; showPick(); } break; }
            case BTry: trySound = !trySound; platform::remember("Play on click", trySound); if (!trySound) hearStop(); break;
            case BPlayed: { const int r = menuAt(btn[BPlayed], {std::begin(kPlayed), std::end(kPlayed)}, bf.played); if (r >= 0) { bf.played = r; refilter(); top = 0; showPick(); } break; }
            case BShowAll: { const bool typed = !bf.query.empty(); bf = BrowseFilter(); coll = 0; guitars = false; nearTo = -1; if (typed) homeSearch(); refilter(); top = 0; showPick(); break; }
            case BSave: savePreset(); break;
            case BUndoAll: travel(past, future); break;
            case BRedo: travel(future, past); break;
            case BSettings: settings(); break;
            case BModeSeq: case BModeArp: { const bool was = chopPage; if (cs.on || (ins.synth.get(SeqMode) > .5f) != (b == BModeArp) || (b == BModeArp && ins.synth.get(SeqOn) < .5f)) snapshot(); chopPage = false; previewStop(); if (cs.on) { cs.on = 0; pushChops(); } bare(SeqMode, b == BModeArp ? 1.f : 0.f); if (b == BModeArp && ins.synth.get(SeqOn) < .5f) bare(SeqOn, 1); // chosen, an arpeggio plays (1.22). A pattern waits for On, its first step or New line, so that this card also just ends Axechops
                if (was) { win->searchEnd(); relayout(); } else reorder(); break; }
            case BModeChop: chopPage = true; if (!cs.on) { snapshot(); cs.on = 1; pushChops(); } relayout(); chopSearch(); break;
            case BChopGenre: case BChopSub: case BChopRole: chopFilterMenu(b); break;
            case BChopFav: chopFavOnly = !chopFavOnly; cs.page = 0; chopRefilter(); dirty(); break;
            case BChopUp: case BChopDown: cs.page = std::clamp(cs.page + (b == BChopUp ? -kChRows : kChRows), 0, std::max(0, (int)chopFound.size() - kChRows)); dirty(); break;
            case BChopPrev: case BChopNext: chopStep(b == BChopNext ? 1 : -1); break;
            case BFlairOn: cs.flair = !cs.flair; pushChops(); break;
            case BFlairRoll: cs.seed = (int32_t)(platform::ticks() * 2654435761u >> 1) | 1; if (!played() || ins.synth.get(Variance) <= 0) cs.flair = 1; pushChops(); say(cs.flair ? L"Flair rolled again: the passes change in new ways" : L"Rolled again: the player changes other things each time round"); break;
            case BChopMidi: saveChopMidi(); break;
            case BChopPlay: deck(Synth::kDeckPlay); break;
            case BChopPause: deck(Synth::kDeckPause); break;
            case BChopStop: deck(Synth::kDeckStop); break;
            case BChopRoll: { const auto ev = chopEvents(); if (host.toPianoRoll(ev)) { cs.on = 0; pushChops(); say(L"The phrase is in the piano roll. Axechops is off, so the notes play as written"); } else say(L"The piano roll did not take the notes"); break; } // left on, every note there would start a phrase of its own
            case BSeqRoll: patternOut(); break;
            case BSeqClear: snapshot(); for (int i = 0; i < kSeqSteps; ++i) ins.synth.setStep(i, Step{}); host.stateChanged(); break;
            case BSeqLine: { // a whole bar, and it plays: with the Sequencer off or a length of three steps nobody would hear the new line (1.17)
                snapshot(); Step line[kSeqSteps]; for (int i = 0; i < kSeqSteps; ++i) line[i] = ins.synth.step(i); newLine(line, ins.synth.get(VMode) < .25f || ins.synth.get(SeqMode) > .5f, platform::ticks() * 2654435761u + ++made2);
                for (int i = 0; i < kSeqSteps; ++i) ins.synth.setStep(i, line[i]); for (int p : {SeqSteps, SeqOn}) if (ins.synth.get(p) < 1) bare(p, 1); host.stateChanged(); break;
            }
            case BSynth: go(VSynth); break;
            case BSeq: go(VSeq); break;
            case BMorph: go(VMorph); note.clear(); break;
            case BFx: go(VFx); break;
            case BKind: { std::vector<std::wstring> v; for (auto* c : kCategories) v.push_back(wideText(c)); const int r = menuAt(btn[b], v, kind); if (r >= 0) kind = r; break; }
            case BNature: { std::vector<std::wstring> v; for (auto* c : kCharacters) v.push_back(wideText(c)); const int r = menuAt(btn[b], v, nature); if (r >= 0) nature = r; break; }
            case BHeld: { const int r = menuAt(btn[b], {L"Played", L"Sequence"}, !heldNotes); if (r >= 0) heldNotes = r == 0; break; }
            case BInit: preset(0); break;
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
            case BKeys: showKeys(!kbShown); break; case BList: showList(!tall); break;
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
        if (w == 0 || w == (osc ? kPunch2 : kPunch1)) return makeShape(Shape::Saw); if (isTable(osc, (float)w)) return Tables::picture((int)toReal(q.table, s.get(q.table)), s.get(q.pos));
        if (w == 1) return makeShape(Shape::Square, osc ? toReal(q.pw, s.get(q.pw)) / 100 : .5f);
        return makeShape(w == 2 ? Shape::Triangle : Shape::Sine);
    }
    void openEditor(int osc) {
        close(); auto& slot = ins.synth.waves[osc];
        if (!slot.edited || toReal(kOsc[osc].wave, ins.synth.get(kOsc[osc].wave)) != (osc ? kDrawn2 : kDrawn1)) snapshot();
        if (!slot.edited) slot.set(builtIn(ins.synth, osc)); // first visit: start from the sound they hear
        const int p = kOsc[osc].wave;
        if (toReal(p, ins.synth.get(p)) != (osc ? kDrawn2 : kDrawn1)) bare(p, toNorm(p, (float)(osc ? kDrawn2 : kDrawn1)));
        editing = osc; relayout(); wave = slot.get(); spectrumOf(); host.stateChanged();
    }
    void commit() { if (!waveOpen()) return; ins.synth.waves[editing].set(wave); spectrumOf(); dirty(); }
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
            ins.synth.waves[editing].set(wave); hover = kBarHover + to; dirty();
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
    void text(Graphics& g, const std::wstring& s, const Box& b, float size, Color c, StringAlignment al = StringAlignmentCenter, int style = FontStyleRegular) {
        if (!inDamage(b)) return;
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
    // The pieces every page is built from (1.13). Text that could run out of its box goes through fit().
    static std::wstring fit(const std::wstring& s, float size, float w) { if (type::width(s, size) <= w) return s; std::wstring t = s; while (!t.empty() && type::width(t, size) + size * .77f > w) t.pop_back(); while (!t.empty() && t.back() == L' ') t.pop_back(); return t + L"\x2026"; }
    void title(Graphics& g, const std::wstring& s, float x, float y, bool lit = true) { text(g, s, {x, y, 300, 20}, type::Title, lit ? skin().words : skin().quiet, StringAlignmentNear, FontStyleBold); }
    void left(Graphics& g, const std::wstring& s, const Box& b, Color c, float size = type::Body) { if (inDamage(b)) text(g, fit(s, size, b.w), b, size, c, StringAlignmentNear); }
    void value(Graphics& g, const Box& b, const std::wstring& t, bool hot, bool lit = true) { if (!inDamage(b)) return; fill(g, b, hot ? skin().controlHot : skin().control); const float s = type::width(t, type::Body) > b.w - 8 ? type::Small : type::Body; text(g, fit(t, s, b.w - 4), b, s, lit ? skin().words : skin().off); } // a box that opens a menu
    void scroll(Graphics& g, const Box& l, int rows, int of, int from) { if (of <= rows) return; const float h = std::max(16.f, l.h * rows / of), y = l.y + (l.h - h) * from / std::max(1, of - rows); fill(g, {l.x + l.w - 6, l.y, 6, l.h}, skin().wellAlt); fill(g, {l.x + l.w - 6, y, 6, h}, skin().quiet); }
    void listRow(Graphics& g, const Box& b, bool on, bool hot) { if (on || hot) fill(g, b, on ? skin().accent : skin().control); }
    void meterBar(Graphics& g, const Box& b, float from, float to, Color c) { fill(g, b, skin().track); if (to > from) fill(g, {b.x + b.w * from, b.y, b.w * (to - from), b.h}, c); }
    void searchField(Graphics& g, const Box& s) { fill(g, s, skin().field); frame(g, {s.x - 1, s.y - 1, s.w + 2, s.h + 2}, skin().off); }
    void fill(Graphics& g, const Box& b, Color c) { if (!inDamage(b)) return; SolidBrush f(c); g.FillRectangle(&f, b.x, b.y, b.w, b.h); }
    void frame(Graphics& g, const Box& b, Color c) { if (!inDamage(b)) return; Pen o(c, 1); g.DrawRectangle(&o, b.x + .5f, b.y + .5f, b.w - 1, b.h - 1); } // inside its box, on whole pixels
    void chevron(Graphics& g, float cx, float cy, bool up, Color c) { if (!inDamage({cx - 4, cy - 3, 8, 6})) return; SolidBrush f(c); const float d = up ? -1.f : 1.f; PointF v[3] = {PointF(cx - 4, cy - 2 * d), PointF(cx + 4, cy - 2 * d), PointF(cx, cy + 3 * d)}; g.FillPolygon(&f, v, 3); }
    void tooth(Graphics& g, float x, float y, Color c) { if (!inDamage({x, y, 8, 8})) return; SolidBrush f(c); PointF v[3] = {PointF(x, y), PointF(x + 8, y), PointF(x + 8, y + 8)}; g.FillPolygon(&f, v, 3); } // the lamp: one saw tooth, only where something is at work

    void background(Graphics& g) { // the still parts, drawn once: the header and its edge, the page's band, the foot
        fill(g, {0, 0, W, low()}, skin().ground); if (tall && editing == VSynth) fill(g, {0, kPage, 744, more()}, skin().well); fill(g, {0, 0, W, kHead}, skin().band); fill(g, {0, kHead, W, 2}, skin().edge); fill(g, {0, foot(), W, low() - foot()}, skin().band); nameDraw(g);
        auto band = [&](float to) { fill(g, {0, kTop, W, to - kTop}, skin().well); };
        switch (editing) {
            case VSynth: band(198); break; case VSeq: if (chopPage) { band(138); fill(g, {0, 138, 536, foot() - 138}, skin().well); } else band(420 + more()); break;
            case VMorph: band(304 + more()); heatDraw(g); break; case VFx: band(124); eqGrid(g); break; case VUnison: band(240); break; case VComp: band(172); break; case VCtl: band(118); break;
            case VBrowse: fill(g, {kListX, kTop, kListW, foot() - kTop}, skin().well); fill(g, {kSideW + 10, kSideY, 1, foot() - kSideY - 8}, skin().rule); break; default: band(446 + more());
        }
        if (kbShown) { fill(g, {0, low(), W, KB}, skin().band); fill(g, {0, low(), W, 1}, skin().rule); }
    }
    void nameDraw(Graphics& g) { // the only ornament in the window: the name, its saw teeth set to the letters over them
        if (!inDamage({0, 0, btn[BPrev].x, kHead})) return; const float x = 18, y = 47, cap = 31; SolidBrush a(skin().logo), b(skin().accent); GraphicsPath p, q; wordmark::add(p, wordmark::kTappar, x, y, cap); wordmark::add(q, wordmark::kSaw, x, y, cap); wordmark::add(q, wordmark::kTeeth, x, y, cap); g.FillPath(&a, &p); g.FillPath(&b, &q);
    }

    // Where the filter is while a note sounds, with its envelope, the LFOs, the wheel, Key and the touch: a light that runs along the ring of the large Cutoff knob, on both pages that have one (1.17).
    static constexpr int kRingSteps = 490; int seenFilter = -1; // half pixels along the ring, or -1: no light
    int filterPlace() const { const float hz = ins.synth.filterNow(); return hz > 0 ? (int)std::lround(kRingSteps * std::clamp(toNorm(Cutoff, hz), 0.f, 1.f)) : -1; }
    Box ringLight(int at) const { for (const Ctl& c : ctls) if (c.p == Cutoff && c.t == Big && c.view == editing) { const float a = (135 + 270.f * at / kRingSteps) * 3.14159265f / 180; return {c.b.x + c.b.w / 2 + kBigR * std::cos(a) - 4, c.b.y + 8 + kBigR + kBigR * std::sin(a) - 4, 8, 8}; } return {}; }
    static constexpr float kBigR = 52;
    void knobDraw(Graphics& g, float cx, float cy, float r, float v, bool bipolar, bool hot, bool dim = false) { // flat: an arc for the value, a disc, a pointer
        const float a0 = 135, sweep = 270, w = r > 40 ? 8.f : r > 20 ? 4.f : 3.f; Pen track(skin().track, w), val(dim ? skin().off : skin().accent, w); g.DrawArc(&track, cx - r, cy - r, 2 * r, 2 * r, a0, sweep);
        const float from = bipolar ? .5f : 0; if (std::fabs(v - from) > .003f) g.DrawArc(&val, cx - r, cy - r, 2 * r, 2 * r, a0 + sweep * std::min(v, from), sweep * std::fabs(v - from));
        if (bipolar) fill(g, {cx - 1, cy - r - w / 2, 2, w}, dim ? skin().off : skin().words); // a two-way knob shows its middle
        const float q = r - w / 2 - (r > 40 ? 6.f : 3.f); SolidBrush disc(dim ? skin().control : hot ? skin().discHot : skin().disc); g.FillEllipse(&disc, cx - q, cy - q, 2 * q, 2 * q);
        const float an = (a0 + sweep * v) * 3.14159265f / 180, co = std::cos(an), si = std::sin(an); Pen hand(dim ? skin().off : skin().pointer, r > 40 ? 4.f : 2.4f); g.DrawLine(&hand, cx + co * q * .35f, cy + si * q * .35f, cx + co * q, cy + si * q);
    }
    Box selectBox(const Ctl& c) const { const Box& b = c.b; return b.h < 30 ? b : b.w < 60 ? Box{b.x + 1, b.y + 12, b.w - 3, 24} : b.w < 100 ? Box{b.x + 8, b.y + 12, b.w - 16, 24} : Box{b.x, b.y + 12, b.w - 8, 24}; } // a wide one starts where the title over it does
    void selector(Graphics& g, const Ctl& c, bool hot, bool dim) {
        char t[40]; formatValue(c.p, shown[c.p], t, sizeof t); const Box b = selectBox(c); std::wstring word = wideText(t); const Color ink = dim ? skin().off : skin().words;
        if (c.p == BassMono) { const bool on = shown[c.p] > .5f; fill(g, b, on ? skin().accent : hot ? skin().controlHot : skin().control); text(g, c.label, b, type::Body, on ? skin().onAccent : skin().words, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular); return; } // a switch that carries its own name
        for (int o = 0; o < kOscs; ++o) if (c.p == kOsc[o].wave) word = o == 0 && model() ? wideText(kInstruments[model()]) : superSaw(o) ? L"Super Saw" : tabled(o) ? wideText(kTableNames[(int)toReal(kOsc[o].table, shown[kOsc[o].table])]) : waveName(o, (int)toReal(c.p, shown[c.p]));
        if (c.p == FDriveType) word += L" drive"; if (c.p == CrossMode && shown[c.p] < .1f) word = L"No cross"; fill(g, b, hot ? skin().controlHot : skin().control);
        if (b.w < 70) { text(g, word, {b.x - 4, b.y, b.w + 8, b.h}, type::Body, ink); return; } // short words, no arrow
        text(g, fit(word, type::Body, b.w - 28), {b.x + 8, b.y, b.w - 24, b.h}, type::Body, ink, StringAlignmentNear); chevron(g, b.x + b.w - 12, b.y + b.h / 2, false, dim ? skin().off : skin().quiet);
    }
    // What is at work (1.22). An LFO is when it moves something by itself, an oscillator when it can be heard. What is not is drawn in `off`, so that the eye finds what makes and moves the sound.
    bool aims(int target) const { for (const int to : {L2To, L2To2, L3To, L3To2}) if ((int)toReal(to, shown[to]) == target && swings(to + 1)) return true; return false; } // LFO 2 or 3 moves it
    bool swings(int amount) const { return std::fabs(shown[amount] - .5f) > .003f; }
    bool silent(int o) const { return shown[kOsc[o].level] <= 0 && !aims(TLevel1 + o); }
    bool pulse(int o) const { return o && (int)toReal(kOsc[o].wave, shown[kOsc[o].wave]) == 1 && !silent(o); }
    bool filterOff() const { return (int)toReal(FType, shown[FType]) == Filter::Off; }
    bool lfoWorks(int k) const {
        if (!filterOff() && shown[LFilter] > .003f && (int)toReal(FLfo, shown[FLfo]) == k) return true; if (!k) return shown[LPitch] > .003f || (shown[LPwm] > .003f && (pulse(1) || pulse(2)));
        for (const int to : {k == 1 ? L2To : L3To, k == 1 ? L2To2 : L3To2}) if (toReal(to, shown[to]) > .5f && swings(to + 1)) return true; return false;
    }
    int wheelDoes() const { return (int)std::lround(toReal(ModWheel, shown[ModWheel])); } bool wheelLfo(int k) const { return !k && wheelDoes() == WheelVibrato; } // the wheel's vibrato is LFO 1's
    bool idle(int p) const { // no use at the moment
        for (int o = 0; o < kOscs; ++o) { const OscParams& q = kOsc[o]; if (p == q.pw && p >= 0) return !pulse(o); for (int k : {q.oct, q.detune, q.mix, q.width, q.voices, q.pan, q.sep, q.shape, q.stack, q.semi, q.fine, q.table, q.pos, q.posEnv, q.step}) if (k == p && p >= 0) return silent(o) || (p == q.detune && toReal(q.voices, shown[q.voices]) < 1.5f); }
        if ((p >= Ins1 && p <= Ins6) || p == Tuning || p == Mics || p == Ring || isBar(p)) return silent(0);
        if ((p == LRate && toReal(LSync, shown[LSync]) > .5f) || (p == L2Rate && toReal(L2Sync, shown[L2Sync]) > .5f) || (p == L3Rate && toReal(L3Sync, shown[L3Sync]) > .5f)) return true;
        for (int k = 0; k < 3; ++k) { const int w = k == 0 ? LWave : k == 1 ? L2Wave : L3Wave; if (p == w || p == (k ? w + 1 : LSync) || p == (k ? w + 2 : LRate) || (!k && p == LFade)) return !lfoWorks(k) && !wheelLfo(k); }
        if (p == LPwm) return !pulse(1) && !pulse(2); if (p == NoiseHit || p == NoiseKind) return shown[NoiseLevel] <= 0 && !aims(TNoise);
        static const struct { int from, to, f; } fx[] = {{DistType, DistDrive, FxDistort}, {DistTone, DistTone, FxDistort}, {DistFollow, DistFollow, FxDistort}, {PhRate, PhFeed, FxPhaser}, {PhPan, PhPan, FxPhaser}, {ChRate, ChDepth, FxChorus}, {ChType, ChType, FxChorus}, {DlFeed, DlTone, FxDelay}, {DlRoute, DlCut, FxDelay}, {RvSize, RvDamp, FxReverb}, {RvAir, RvAir, FxReverb}, {CPush, CPush, FxComp}, {CLow, C3Gain, FxComp}};
        for (const auto& e : fx) if (p >= e.from && p <= e.to) { if (!fxLit(e.f)) return true; break; } if ((p == DlTime || p == DlFree || p == DlRes) && !fxLit(FxDelay)) return true;
        if (p == CrossMode || p == CrossAmt || p == CrossEnv) return silent(1); if (p == HpReso) return offAt(HiPass, toReal(HiPass, shown[HiPass])) && !aims(THiPass);
        if (p == ArpRotate) { int n = shown[SubLevel] > 0; for (int o = model() ? 1 : 0; o < kOscs; ++o) n += !silent(o); return n < 2; }
        if ((p == Reso || p == FDrive || p == FFeed || p == FEnv || p == FKey || p == VelFilter || p == LFilter) && filterOff()) return true; if (p == FLfo) return filterOff() || shown[LFilter] <= .003f; // which LFO: it says nothing until LFO amt is up
        return p == LowNote ? shown[LowEnd] <= 0 : p == Variance ? !played() : p == DlFree ? toReal(DlTime, shown[DlTime]) != kFreeTime : p == DlRes ? shown[DlFilter] <= 0 : p == SeqKeys || p == SeqFit ? shown[VMode] < .25f : p == MBody || p == MStrike || p == MGrain || p == MSpeed || p == MShift || p == MSmooth ? shown[MMode] < .25f : p == L2Amt || p == L2Amt2 || p == L3Amt || p == L3Amt2 ? shown[p - 1] <= 0 : false; }
    // The value of a control in words. The organ's Percussion and Vibrato are two knobs in one, and the halves have names (1.25)
    std::wstring valued(int p, float v) const {
        if ((p == Ins1 || p == Ins3) && familyOf(model()) == FamOrgan) {
            if (v <= .004f) return L"Off"; const bool right = v > .5f, bell = p == Ins1; const int much = (int)std::lround(!right ? 200 * v : bell ? 100 * v : 200 * v - 100);
            return (bell ? right ? L"3rd " : L"2nd " : right ? L"Vibrato " : L"Chorus ") + std::to_wstring(much) + (bell ? L" %" : L"");
        }
        char t[64]; formatValue(p, v, t, sizeof t); return wideText(t);
    }
    void control(Graphics& g, int i) {
        const Ctl& c = ctls[i]; const float v = shown[c.p]; const bool hot = drag == i || hover == i; const Box& b = c.b; if (!inDamage(reach(c)) || c.t == Ruler || c.t == Split) return; // those two are drawn with the steps and the bands
        if (c.t == Fader) { fader(g, c, hot); return; } char t[40]; formatValue(c.p, v, t, sizeof t);
        const bool dim = (idle(c.p) || (c.p == LFilter && c.view == VSynth && c.b.x > 700 && shown[FLfo] > 0) || (c.view == VFx && c.p >= ELoCut && c.p <= EHiCut && shown[EOn] < .5f)) && !hot; // no use at the moment
        const bool synced = (c.p == LRate && shown[LSync] > 0) || (c.p == L2Rate && shown[L2Sync] > 0) || (c.p == L3Rate && shown[L3Sync] > 0); const std::wstring label = synced ? L"Synced" : (hot && c.t != Select) || c.p == Variance ? valued(c.p, v) : c.label ? c.label : wideText(kParams[c.p].label); const Color lc = dim ? skin().off : hot ? skin().words : skin().quiet;
        const bool bip = kParams[c.p].kind == Kind::Bipolar || c.p == O2Semi || c.p == O2Fine || c.p == O3Semi || c.p == O3Fine || c.p == PEnv || c.p == MShift || c.p == ELoG || c.p == E1G || c.p == E2G || c.p == EHiG;
        const Box under{b.x - 12, b.y + b.h - 20, b.w + 24, 18};
        if (c.t == Mini) { // name, a bar, the value; an effect at zero says Off
            const Box q = miniBar(c); const float cy = b.y + b.h / 2, x = q.x + q.w * v; text(g, c.label ? c.label : wideText(kParams[c.p].label), {b.x, b.y, 76, b.h}, type::Body, hot ? skin().words : skin().quiet, StringAlignmentNear);
            meterBar(g, {q.x, cy - 2, q.w, 4}, 0, v, skin().accent); if (hot || v > 0) { fill(g, {x - 4, cy - 7, 8, 14}, hot ? skin().discHot : skin().disc); fill(g, {x - 1, cy - 4, 2, 8}, skin().pointer); }
            text(g, v > 0 ? wideText(t) : std::wstring(L"Off"), {b.x + b.w - 42, b.y, 42, b.h}, type::Body, v > 0 ? skin().words : skin().off, StringAlignmentFar); return;
        }
        if (c.t == Bend) { // its value takes the name's place under the mouse, as on a knob
            const Box q = miniBar(c); const float cy = b.y + b.h / 2, x = q.x + q.w * v, mid = q.x + q.w / 2; text(g, label, {b.x, b.y, 76, b.h}, type::Body, lc, StringAlignmentNear);
            fill(g, {q.x, cy - 2, q.w, 4}, skin().track); fill(g, {std::min(x, mid), cy - 2, std::fabs(x - mid), 4}, skin().accent); fill(g, {mid - .5f, cy - 5, 1, 10}, skin().quiet); fill(g, {x - 4, cy - 7, 8, 14}, hot ? skin().discHot : skin().disc); fill(g, {x - 1, cy - 4, 2, 8}, skin().pointer); return;
        }
        if (c.t == Drawbar) { drawbar(g, c, v, hot, dim); return; }
        if (c.t == Select) { selector(g, c, hot, dim); if (b.h > 30) { const Box q = selectBox(c); if (q.w >= 100) left(g, label, {q.x, under.y, q.w, 18}, lc); else text(g, label, {q.x - 12, under.y, q.w + 24, 18}, type::Body, lc); } } // under a wide one the name starts where the box does
        else if (c.t == Big) { knobDraw(g, b.x + b.w / 2, b.y + 8 + kBigR, kBigR, v, false, hot); if (seenFilter >= 0) { const Box l = ringLight(seenFilter); SolidBrush lamp(skin().lamp); g.FillEllipse(&lamp, l.x, l.y, l.w, l.h); } text(g, label, {b.x, b.y + b.h - 22, b.w, 20}, type::Title, skin().words, StringAlignmentCenter, FontStyleBold); }
        else if (c.t == Knob) { const float r = b.w < 60 || b.h < 66 ? 17.f : 22.f; knobDraw(g, b.x + b.w / 2, b.y + b.h - 24 - r, r, v, bip, hot, dim); text(g, label, under, type::Body, lc); }
        else { // a slider: the same line and disc, straightened out
            const float cx = b.x + b.w / 2, top = b.y + 8, len = b.h - 38, y = top + len * (1 - v); fill(g, {cx - 2, top, 4, len}, skin().track); fill(g, {cx - 2, y, 4, top + len - y}, skin().accent); cap(g, cx, y, 22, hot); text(g, label, under, type::Body, lc);
        }
    }
    // An organ's drawbar (1.25): it hangs from the rail, and what is pulled out sounds. Its grip carries the step, and is light or dark as on the real thing: the key's own pitch and its octaves light, the fifths and the third dark, the two lowest in the accent.
    static constexpr float kBarWay = 48;
    void drawbar(Graphics& g, const Ctl& c, float v, bool hot, bool dim) {
        static const wchar_t* feet[kDrawbars] = {L"16'", L"5 1/3'", L"8'", L"4'", L"2 2/3'", L"2'", L"1 3/5'", L"1 1/3'", L"1'"}; const int i = c.p - Bar1; const Box& b = c.b; const float cx = b.x + b.w / 2, y = b.y + 4 + kBarWay * v;
        const bool low = i < 2, dark = i == 4 || i == 6 || i == 7; const Color grip = dim ? skin().control : low ? skin().accent : dark ? hot ? skin().controlHot : skin().control : skin().key, ink = dim ? skin().off : low ? skin().onAccent : dark ? skin().words : skin().blackKey;
        fill(g, {cx - 1, b.y + 4, 2, kBarWay + 8}, skin().track); fill(g, {cx - 4, b.y, 8, y - b.y + 2}, dim ? skin().off : skin().disc); fill(g, {b.x, b.y, i < kDrawbars - 1 ? 40.f : b.w, 3}, dim ? skin().off : skin().quiet); // the way it can go, the bar, the rail
        fill(g, {b.x + 4, y, b.w - 8, 16}, grip); if (!low && !dark && !dim) frame(g, {b.x + 4, y, b.w - 8, 16}, skin().blackKey); if (hot) fill(g, {b.x + 4, y + 14, b.w - 8, 2}, skin().pointer); char t[16]; formatValue(c.p, v, t, sizeof t); text(g, wideText(t), {b.x, y, b.w, 16}, type::Small, ink, StringAlignmentCenter, FontStyleBold);
        text(g, feet[i], {b.x - 4, b.y + b.h - 17, b.w + 8, 16}, type::Small, dim ? skin().off : hot ? skin().words : skin().quiet);
    }
    void cap(Graphics& g, float cx, float y, float w, bool hot) { fill(g, {cx - w / 2, y - 5, w, 10}, hot ? skin().discHot : skin().disc); fill(g, {cx - w / 2 + 3, y - 1, w - 6, 2}, skin().pointer); } // what a slider is held by
    // A small line picture of the instrument's family where Osc 1's wave is drawn (1.11): keys, strings, a bell or a tube.
    void insPicture(Graphics& g, int fam, const Box& b) { // (1.11; drawn across the band since 1.13)
        const Color ink = silent(0) ? skin().off : skin().words; Pen p(ink, 2), thin(ink, 1); p.SetLineJoin(LineJoinRound); const float x = b.x, y = b.y + 4, w = b.w, h = b.h - 8, cy = y + h / 2;
        if (fam == FamEPiano || fam == FamPiano) { // three octaves of a keyboard; an electric piano's keys strike tines, drawn over them
            const float ky = fam == FamPiano ? y : y + 26, kh = y + h - ky, kw = w / 21; g.DrawRectangle(&p, x + 1, ky, w - 2, kh - 1); for (int i = 1; i < 21; ++i) { const bool low = i % 7 != 3 && i % 7 != 0; const float from = low ? kh * .6f : 0; fill(g, {x + kw * i - .5f, ky + from, 1, kh - from}, ink); if (low) fill(g, {x + kw * i - kw * .3f, ky, kw * .6f, kh * .6f}, ink); }
            if (fam == FamEPiano) for (int i = 0; i < 21; ++i) { const float len = 20 - i * .6f, cx = x + kw * (i + .5f); g.DrawLine(&p, cx, ky - 3, cx, ky - 3 - len); }
        } else if (fam == FamGuitar) { // the neck: as many strings as it has, heavy to light, and frets that close up towards the body
            const bool bass = model() == MBass; const int n = bass ? 4 : std::clamp(Guitar::kind(model()).strings, 2, 12); for (int i = 0; i < n; ++i) { const float sy = y + 6 + (h - 12) * i / (n - 1); fill(g, {x, sy - 1, w, (bass ? 2 : 1) + std::floor(3.f * i / n)}, ink); } float at = 0, gap = bass ? 78 : 62; // a bass has four, thicker, over longer frets
             fill(g, {x, y, 4, h}, ink); for (int i = 0; i < 9 && at + gap < w; ++i) { at += gap; gap *= .9439f * .94f; fill(g, {x + at, y, 1, h}, skin().quiet); }
        } else if (fam == FamFm) { // one wave pushed by another: the fast one, and what comes of it (1.24)
            const bool bell = model() == MFmBell; std::vector<PointF> a, c; const int n = (int)w; for (int i = 0; i <= n; i += 2) { const float t = (float)i / n, fade = 1 - .75f * t, turn = 6.2832f * t * (bell ? 5 : 3), mod = std::sin(turn * (bell ? 3.5f : 2)); a.push_back(PointF(x + i, y + h * .14f - h * .12f * fade * mod)); c.push_back(PointF(x + i, y + h * .66f - h * .32f * (1 - .45f * t) * std::sin(turn + 2.f * fade * mod))); }
            g.DrawLines(&thin, a.data(), (int)a.size()); g.DrawLines(&p, c.data(), (int)c.size());
        } else if (fam == FamPluck) { // one string of four is plucked
            for (int i = 0; i < 4; ++i) { const float sy = y + 8 + (h - 16) * i / 3; if (i == 1) { g.DrawBezier(&p, PointF(x, sy), PointF(x + w * .2f, sy - 26), PointF(x + w * .3f, sy - 14), PointF(x + w, sy)); g.DrawBezier(&thin, PointF(x, sy), PointF(x + w * .2f, sy + 26), PointF(x + w * .3f, sy + 14), PointF(x + w, sy)); } else g.DrawLine(&p, x, sy, x + w, sy); }
        } else if (fam == FamBowed) { // four strings and the bow across them
            for (int i = 0; i < 4; ++i) { const float sy = y + 8 + (h - 16) * i / 3; g.DrawLine(&p, x, sy, x + w, sy); } PointF v[4] = {PointF(x + w * .58f, y), PointF(x + w * .58f + 10, y), PointF(x + w * .7f + 10, y + h), PointF(x + w * .7f, y + h)}; SolidBrush f(ink); g.FillPolygon(&f, v, 4);
        } else if (fam == FamBrass) { // the bore, opening into the bell
            g.DrawBezier(&p, PointF(x + 12, cy - 4), PointF(x + w * .6f, cy - 5), PointF(x + w * .86f, cy - 12), PointF(x + w - 2, y)); g.DrawBezier(&p, PointF(x + 12, cy + 4), PointF(x + w * .6f, cy + 5), PointF(x + w * .86f, cy + 12), PointF(x + w - 2, y + h));
            g.DrawLine(&p, x + w - 2, y, x + w - 2, y + h); PointF m[4] = {PointF(x, cy - 10), PointF(x + 12, cy - 4), PointF(x + 12, cy + 4), PointF(x, cy + 10)}; g.DrawPolygon(&p, m, 4); for (int i = 0; i < 3; ++i) fill(g, {x + w * .36f + 26 * i, cy - 22, 14, 44}, ink);
        } else if (fam == FamWind) { // the tube and its holes, half of them closed
            g.DrawRectangle(&p, x + 1, cy - 14, w - 2, 28.f); SolidBrush f(ink); for (int i = 0; i < 8; ++i) { const float hx = x + 84 + 32.f * i; if (i < 4) g.FillEllipse(&f, hx - 7, cy - 7, 14.f, 14.f); else g.DrawEllipse(&p, hx - 6, cy - 6, 12.f, 12.f); }
        }
    }
    void curve(Graphics& g, const Wave& w, const Box& b, float thick, int turns = 1, bool dim = false) { // `turns` cycles side by side
        std::vector<PointF> v; const int step = std::max(1, (int)(kPoints * turns / (b.w * 2)));
        for (int k = 0; k < turns; ++k) for (int i = 0; i < kPoints; i += step) v.push_back(PointF(b.x + b.w * (k + (i + .5f) / kPoints) / turns, b.y + b.h * (.5f - .5f * w[i] * .94f)));
        Pen zero(skin().grid, 1); g.DrawLine(&zero, b.x, b.y + b.h / 2, b.x + b.w, b.y + b.h / 2); Pen p(dim ? skin().off : skin().words, thick); p.SetLineJoin(LineJoinRound); g.DrawLines(&p, v.data(), (int)v.size());
    }
    void button(Graphics& g, int i, const wchar_t* t, bool on = false, bool enabled = true) {
        const Box& b = btn[i]; const bool hot = hover == 1000 + i && enabled; if (!inDamage(b)) return;
        fill(g, b, on ? skin().accent : hot ? skin().controlHot : skin().control); text(g, t, b, type::Body, on ? skin().onAccent : enabled ? skin().words : skin().off, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
    }
    void word(Graphics& g, int i, const wchar_t* t, bool on = false) { // a tab or a quiet command: only the chosen one is filled
        const Box& b = btn[i]; if (!inDamage(b)) return; if (on) fill(g, b, skin().accent); text(g, t, b, type::Body, on ? skin().onAccent : hover == 1000 + i ? skin().words : skin().quiet, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
    }
    void header(Graphics& g) {
        const Box& a = btn[BPrev]; const Box& z = btn[BNext]; const Box field{a.x, a.y, z.x + z.w - a.x, a.h};
        if (inDamage(field)) { // one field: the sound's name, with the ways to another sound at its ends
            fill(g, field, skin().field); for (int b : {BPrev, BName, BQuick, BNext}) if (hover == 1000 + b) fill(g, btn[b], skin().control);
            text(g, L"\x2039", a, type::Title, skin().quiet); text(g, L"\x203A", z, type::Title, skin().quiet); const Box& q = btn[BQuick]; chevron(g, q.x + q.w / 2, q.y + q.h / 2, false, skin().quiet);
            const int n = presetIndex(); const std::wstring name = wideText(ins.name); const Box& m = btn[BName]; const std::wstring cat = n ? wideText(kCategories[kPresets[n].category]) : L""; const float a = n ? type::width(cat, type::Body) + 10 : 0, b = type::width(name, type::Title) * 1.02f, x = m.x + (m.w - a - b) / 2;
            if (n && a + b <= m.w - 4) { left(g, cat, {x, m.y, a, m.h}, skin().quiet); left(g, name, {x + a, m.y, m.x + m.w - x - a, m.h}, skin().words, type::Title); } else text(g, fit(name, type::Title, m.w - 4), m, type::Title, skin().words); // a long name has the field to itself
        }
        button(g, BSave, L"Save"); turnArrow(g, BUndoAll, true, !past.empty()); turnArrow(g, BRedo, false, !future.empty());
        const wchar_t* n[] = {L"Synth", cs.on ? L"Axechops" : L"Sequencer", L"Morph", L"FX"}; bool fx = false; for (int f = 0; f < kNumFx; ++f) fx |= fxLit(f); const bool on[] = {false, shown[SeqOn] > .5f || cs.on, shown[MMode] > .25f, fx}; // while Axechops is on, its tab says so from every tab
        word(g, BHome, L"Browser", tab == VBrowse); for (int i = 0; i < 4; ++i) { word(g, BSynth + i, n[i], tab == VSynth + i); if (on[i]) { const Box& b = btn[BSynth + i]; tooth(g, b.x + b.w - 12, b.y + 4, tab == VSynth + i ? skin().onAccent : skin().lamp); } } // a tooth on the tab: something in there is at work
        word(g, BSettings, L"Settings");
    }
    void turnArrow(Graphics& g, int b, bool back, bool enabled) { // Undo and Redo (1.11): an arch with its head where the step goes
        button(g, b, L"", false, enabled); const Box& q = btn[b]; if (!inDamage(q)) return; const float cx = q.x + q.w / 2, cy = q.y + q.h / 2 + 3, r = 7; const Color c = enabled ? skin().words : skin().off;
        Pen p(c, 1.8f); g.DrawArc(&p, cx - r, cy - r, 2 * r, 2 * r, 180.f, 180.f); const float hx = back ? cx - r : cx + r; SolidBrush h(c); PointF v[3] = {PointF(hx - 4.5f, cy - 1), PointF(hx + 4.5f, cy - 1), PointF(hx, cy + 5)}; g.FillPolygon(&h, v, 3);
    }
    void editor(Graphics& g) {
        button(g, BOsc1, L"Osc 1", editing == 0); button(g, BOsc2, L"Osc 2", editing == 1); button(g, BOsc3, L"Osc 3", editing == 2); button(g, BShape, L"Shape", !harm); button(g, BHarm, L"Harmonics", harm);
        button(g, BUndo, L"Undo", false, !past.empty()); button(g, BClose, L"Done");
        text(g, harm ? L"Drag across the bars to set each harmonic" : L"Drag to draw. Hold Shift for a straight line", {btn[BHarm].x + 104, btn[BHarm].y, 360, 28}, type::Body, skin().quiet, StringAlignmentNear);
        text(g, L"Start from", {kLeft, btn[BSine].y, 78, 28}, type::Body, skin().quiet, StringAlignmentNear);
        static const wchar_t* n[] = {L"Sine", L"Triangle", L"Saw", L"Square", L"Pulse", L"Super Saw"}; for (int i = 0; i < 6; ++i) button(g, BSine + i, n[i]);
        button(g, BSmooth, L"Smooth"); button(g, BNorm, L"Normalize"); button(g, BFlip, L"Invert"); button(g, BWLoad, L"Load..."); button(g, BWSave, L"Save");
        Pen grid(skin().grid, 1);
        if (!harm) {
            for (int i = 1; i < 8; ++i) g.DrawLine(&grid, plot.x + plot.w * i / 8, plot.y, plot.x + plot.w * i / 8, plot.y + plot.h);
            for (int i = 1; i < 4; ++i) g.DrawLine(&grid, plot.x, plot.y + plot.h * i / 4, plot.x + plot.w, plot.y + plot.h * i / 4);
            // full height here, so the line sits exactly under the cursor
            std::vector<PointF> v; for (int i = 0; i < kPoints; ++i) v.push_back(PointF(plot.x + plot.w * (i + .5f) / kPoints, plot.y + plot.h * (.5f - .5f * wave[i])));
            Pen pn(skin().words, 2); pn.SetLineJoin(LineJoinRound); g.DrawLines(&pn, v.data(), (int)v.size());
        } else {
            const float bw = plot.w / kBars; SolidBrush br(skin().accent), slot(skin().wellAlt);
            for (int k = 0; k < kBars; ++k) { const float a = barHeight(k), h = a * (plot.h - 22); g.FillRectangle(&slot, plot.x + bw * k + 3, plot.y, bw - 6, plot.h); g.FillRectangle(&br, plot.x + bw * k + 3, plot.y + plot.h - h, bw - 6, h); if (k < 9 || k % 4 == 3) text(g, std::to_wstring(k + 1), {plot.x + bw * k, plot.y + 2, bw, 16}, type::Small, skin().quiet); }
        }
    }
    std::vector<Area> paint(Graphics& g, bool fresh) {
        if (!face) face.open();
        if (changed() || fresh) { all = true; damage.clear(); }
        if (!all && damage.empty()) return {}; // only uncovered: the kept picture is enough
        draw(g); std::vector<Area> drawn; if (all) drawn.push_back({0, 0, width(), height()}); else for (const Box& d : damage) drawn.push_back(device(d));
        all = rest = false; damage.clear(); return drawn;
    }
    // A Mac keeps the picture itself and lets nothing through outside the part it asks for (1.17; until then all of the window was drawn for every move of the level meter).
    // What has changed somewhere else, or only now, is noted and comes with the next tick.
    void paintPart(Graphics& g, const Area& a) {
        if (a.x <= 0 && a.y <= 0 && a.x + a.w >= width() && a.y + a.h >= height()) { paint(g, true); return; }
        if (!face) face.open(); const size_t asked = damage.size(); if (changed() || all) rest = true; const float s = scale(); std::vector<Box> later;
        for (size_t i = 0; i < damage.size(); ++i) { const Area q = device(damage[i]); if (q.w <= 0 || q.h <= 0) continue; if (i >= asked || q.x < a.x || q.y < a.y || q.x + q.w > a.x + a.w || q.y + q.h > a.y + a.h) later.push_back(damage[i]); }
        all = false; damage.assign(1, {a.x / s, a.y / s, a.w / s, a.h / s}); draw(g); damage.swap(later);
    }
    void draw(Graphics& g) { // what is in `damage`, or everything
        if (all) { looked.resize(ctls.size()); for (size_t i = 0; i < ctls.size(); ++i) looked[i] = lookOf((int)i); seenOthers = others(); seenHint = hintLook(); seenNote = noteLook(); } // noted first, so that what changes meanwhile (a message whose time is up) comes with the next tick. For a part changed() has done it
        const bool inHead = inDamage({0, 0, W, kHead + 2}), inPage = inDamage({0, kTop, W, foot() - kTop}), inFoot = inDamage({0, foot(), W, low() - foot()}); // most of the time only the level meter moves, in the foot
        auto setup = [&](Graphics& t) { t.SetSmoothingMode(SmoothingModeAntiAlias); t.SetPixelOffsetMode(PixelOffsetModeHalf); t.SetTextRenderingHint(TextRenderingHintAntiAlias); t.ScaleTransform(scale(), scale()); };
        {
#ifdef _WIN32 // GDI+ is slow enough that the still parts are worth keeping
            if (!back) { back.reset(new Bitmap(width(), height(), PixelFormat32bppPARGB)); Graphics b(back.get()); setup(b); const bool was = all; all = true; background(b); all = was; }
            const InterpolationMode im = g.GetInterpolationMode(); g.SetCompositingMode(CompositingModeSourceCopy); g.SetInterpolationMode(InterpolationModeNearestNeighbor); // a plain copy
            if (all) g.DrawImage(back.get(), 0, 0, width(), height()); else for (const Box& d : damage) { const Area a = device(d); g.DrawImage(back.get(), Rect(a.x, a.y, a.w, a.h), a.x, a.y, a.w, a.h, UnitPixel); }
            g.SetCompositingMode(CompositingModeSourceOver); g.SetInterpolationMode(im); setup(g);
            if (!all) { const float s = scale(); auto cell = [&](const Box& d) { const Area a = device(d); return RectF(a.x / s, a.y / s, a.w / s, a.h / s); }; Region r(cell(damage[0])); for (size_t i = 1; i < damage.size(); ++i) r.Union(cell(damage[i])); g.SetClip(&r); } // on whole pixels, the same ones the background was copied to
#else
            setup(g); background(g);
#endif
            for (auto& s : secs) { // titles under their hairlines; on the effects a tooth says it is at work
                if (s.view == VStrip ? !inFoot : s.view != editing || !inPage) continue; const bool lit = s.osc >= 0 ? !silent(s.osc) : s.lfo >= 0 ? lfoWorks(s.lfo) : s.fx < 0 || fxLit(s.fx);
                if (s.rule) fill(g, {s.b.x, s.b.y, s.b.w, 1}, skin().rule); title(g, wideText(s.title), s.b.x, s.b.y + 6, lit);
                if (s.fx >= 0) { if (lit) tooth(g, s.b.x + s.b.w - 30, s.b.y + 12, skin().lamp); grip(g, s.b.x + s.b.w - 10, s.b.y + 11, hover == 2100 + s.fx || grab == s.fx); }
            }
            if (inPage && tab == VSynth && editing == VSynth) {
                for (int o = 0; o < kOscs; ++o) {
                    const Box& b = waveBox[o]; if (!inDamage(b)) continue; const bool hot = hover == 1000 + BEdit1 + o; if (hot) frame(g, b, skin().quiet);
                    if (o == 0 && model()) { insPicture(g, familyOf(model()), b); continue; }
                    Wave w = superSaw(o) ? makeShape(Shape::SuperSaw) : builtIn(ins.synth, o); if (ins.synth.get(kOsc[o].invert) > .5f) for (float& q : w) q = -q; curve(g, w, {b.x, b.y + 4, b.w, b.h - 8}, 2, 3, silent(o));
                    text(g, L"Edit", editWord(o), type::Body, hot ? skin().words : skin().quiet);
                }
                controls2(g); for (int o = 0; o < kOscs; ++o) if (o || !model()) button(g, BUni1 + o, L"Unison"); lfoHeads(g);
            }
            if (inHead) header(g); if (inFoot) stripDraw(g);
            if (kbShown) keyboard(g);
            if (inDamage(meterBox())) for (int k = 0; k < 2; ++k) { // level: full width is the limiter's threshold, in the warning colour once it works
                const float f = meterLength(k) / meterBox().w; const Box mb = meterBox(); const float x = mb.x, y = mb.y + 6.f * k, w = mb.w; SolidBrush tr(skin().track), lv(meter[k] >= 1 ? skin().warn : skin().lamp); g.FillRectangle(&tr, x, y, w, 4.f); g.FillRectangle(&lv, x, y, w * f, 4.f);
            }
            if ((hints || noting() || naming) && inDamage(hintBox())) text(g, fit(hintText(), type::Body, hintBox().w), {hintBox().x, hintBox().y, hintBox().w + 14, hintBox().h}, type::Body, noting() || naming ? skin().words : skin().quiet, StringAlignmentNear);
            if (inPage) { if (editing == VSeq) sequencer(g); else if (editing == VFx) effects(g); else if (editing == VMorph) morph(g); else if (editing == VUnison) unison(g); else if (editing == VComp) compressor(g); else if (editing == VCtl) controllerPage(g); else if (editing == VBrowse) browserPage(g); else if (waveOpen()) editor(g); if (tall && editing == VSynth) curves(g); }
            if (isTyping && inDamage(typeBox)) fill(g, typeBox, skin().field);
            corner(g);
        }
    }
    bool all = true, rest = false; /* more has changed than a Mac let through */ std::vector<Box> damage; std::vector<uint32_t> looked; uint32_t seenOthers = 0, seenHint = 0, seenNote = 0;

    int lfoTab = 0; bool aimed = false; /* the LFO page has gone to the one that works */ bool soft = true; int heardCount = 0; uint32_t heardAt = 0;
    static constexpr int kBars = 32; float barHeight(int k) const { return std::min(1.f, std::sqrt((float)std::abs(spec[k + 1]) / 1.28f)); }
    PanelHost& host; Instrument& ins; std::unique_ptr<PanelWindow> win; std::unique_ptr<Microphone> mic;
    Typeface face; std::unique_ptr<Bitmap> back;
#ifdef _WIN32
    std::map<int, std::unique_ptr<Font>> fonts; std::unique_ptr<StringFormat> formats[3];
#endif
    std::vector<Ctl> ctls; std::vector<Section> secs; Box btn[BCount] = {}, waveBox[kOscs] = {};
    Box page, plot, grid, map; // these take what a taller window gives (1.18)
    int tab = VBrowse, kind = KSynth, nature = 0, busy = -1, downOn = -1; bool heldNotes = true; uint32_t made2 = 0; std::unique_ptr<Making> making;
    Box eq{}, fxTile[kNumFx] = {}; int eqPick = 2; bool eqDrag = false, overEq = false; float eqOff[2] = {}, grabX = 0, lastMix[kNumFx] = {}; static constexpr int kSpecBars = 75; float spectrum[kSpecBars] = {}; uint32_t scopeSeen = 0, scopeTime = 0; bool quiet = true;
    float shown[NumParams] = {}; int rev = -1, hover = -1, drag = -1, editing = VBrowse; float dragV = 0, lastX = 0, lastY = 0, anchorX = 0, anchorY = 0;
    std::vector<Was> past, future, lost; bool fresh = false; int lastOnce = -1; uint32_t lastTime = 0; // lost: what Redo had before the newest step, until that step has changed something
    Box out{}; float meter[2] = {}; int seenMeter[2] = {}; bool hints = true; int typing = 0; bool isTyping = false; Box typeBox{}; int naming = NotNaming; std::string saveTo, ownFile; std::wstring toast; uint32_t toastUntil = 0;
    const Skin* look = &skin();
    bool arpLaid = false; // the Sequencer tab shows the arpeggiator's controls
    int laidModel = 0;    // the instrument the Synth and Presets pages are laid out for (1.11)
    bool laidPulse[kOscs] = {}; bool pulsed(int o) const { return (int)toReal(kOsc[o].wave, ins.synth.get(kOsc[o].wave)) == 1; } // Osc 2 and 3 show Pulse W for a Pulse and Detune for every other wave (1.22)
    bool laidTable[kOscs] = {}; bool tabled(int o) const { return !(o == 0 && model()) && isTable(o, toReal(kOsc[o].wave, ins.synth.get(kOsc[o].wave))); } // an oscillator with a moving wavetable shows its Position and Envelope (1.24)
    bool laidCross = false; bool crossed() const { return ins.synth.get(CrossMode) > .1f; } // Osc 2 shows Cross's Amount and Envelope while there is one (1.23)
    bool laidAcid = false; // and whether for the Acid filter (1.17)
    std::shared_ptr<bool> alive = std::make_shared<bool>(true); // false once the host has closed the window
    bool kbShown = false; float sized = 0; /* the scale this window was last fitted to */ int kbBase = 36, kbNote = -1, kbDrag = NoDrag; float grabY = 0, grabV = 0, seenBend = 0, seenMod = 0; uint32_t seenKeys = 0, seenTempo = 0; int seenVelocity = -1; std::vector<uint32_t> taps; // the keyboard: its lowest C, the note the mouse holds
    FxOrder shownOrder = kFxDefault, startOrder = kFxDefault; Box fxBox[kNumFx] = {}; int grab = -1, over = -1; bool grabbed = false, byPanel = false; float seen[3][2] = {}, last[3][2] = {};
    int row = 0; bool flag = false, drawing = false, harm = false;
    std::vector<float> source; double sourceRate = 44100; float sourceAt = 0; std::string sourceName;
    std::unique_ptr<Bitmap> heat; std::wstring note; float lastPos = 0;
    Wave wave{}, base{}; std::vector<std::complex<double>> spec = std::vector<std::complex<double>>(kPoints / 2);
};

Panel* Panel::create(void* parent, PanelHost& host) { return new PanelImpl(parent, host); }
