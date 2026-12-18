#include "Panel.h"
#include <cwchar>
#include <filesystem>
#include <fstream>
#include <iterator>
#ifdef _WIN32
#include <windows.h>
#include <objidl.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#else
#include "MacGdi.h" // the same drawing calls, on top of AppKit
#endif
#include "Controls.h"
#include "Hints.h"

using namespace engine;
using namespace Gdiplus;

static float gScale = 0;
float Panel::scale() { // follows the display until the user picks a size
    if (gScale <= 0) { const int d = platform::displayPercent(); gScale = std::clamp(platform::setting("Scale", d >= 190 ? 200 : d >= 150 ? 150 : d >= 120 ? 125 : 100), 100, 200) / 100.f; }
    return gScale;
}
int Panel::width() { return (int)std::lround(W * scale()); }
int Panel::height() { return (int)std::lround(H * scale()); }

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
namespace fs = std::filesystem;

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class PanelImpl : public Panel, public PanelEvents {
    enum Type { Knob, Big, Slider, Select, Ruler };
    struct Ctl { int p; Type t; Box b; int view = -1; const wchar_t* label = nullptr; }; // view: -1 main panel, else the overlay it belongs to
    enum View { VMain = -1, VOsc1, VOsc2, VOsc3, VSeq, VMorph, VUnison, VComp, VCtl };
    struct Section { const char* title; Box b; int lamp; }; // lamp: mix parameter that lights the title, or -1
    enum Btn { BPrev, BName, BNext, BSave, BUndoAll, BRedo, BSeq, BMorph, BComp, BSettings, BUni1, BUni2, BUni3, BLfo1, BLfo2, BLfo3, BEdit1, BEdit2, BEdit3, // main
               BOsc1, BOsc2, BOsc3, BShape, BHarm, BSine, BTri, BSaw, BSquare, BPulse, BSuper, BSmooth, BNorm, BFlip, BWLoad, BWSave, BUndo, BClose,
               BRun, BSeqClear, BMOff, BMStab, BMLoop, BLibrary, BLoad, BRecord, BEarlier, BLater, BStyles, BSolo1, BSolo2, BSolo3, BPick, BCount };

public:
    PanelImpl(void* parent, PanelHost& h) : host(h), ins(h.instrument()) {
        hints = platform::setting("Hints", 1) != 0; controls::refresh(host.insideFL()); layout();
        win = PanelWindow::open(parent, width(), height(), *this);
    }
    void* window() const override { return win->native(); }
    void destroy() override { ins.synth.compressor().solo = -1; mic.reset(); endTyping(false); back.reset(); heat.reset(); family.reset(); win.reset(); delete this; }

    void onTimer() override { if (changed()) dirty(); if (mic && mic->full()) stopRecording(true); }
    void onDown(float x, float y, bool shift, bool ctrl, bool twice) override {
        x /= scale(); y /= scale(); if (ctrl) { typeValue(x, y); return; }
        endTyping(false); if (!twice || !dbl(x, y)) down(x, y, shift);
    }
    void onMove(float x, float y, bool shift) override { move(x / scale(), y / scale(), shift); }
    void onUp() override { up(); }
    void onLeave() override { hover = -1; dirty(); }
    void onRight(float x, float y) override { right(x / scale(), y / scale()); }
    void onWheel(float x, float y, float d, bool fine) override { wheel(x / scale(), y / scale(), d, fine); }
    void onDrop(const std::string& f) override { if (fs::u8path(f).extension() == ".tapparsaw") openPreset(f); else if (waveOpen()) loadWave(f, editing); else loadFile(f); }
    void onTyped(bool ok) override { endTyping(ok); }
    void onPaint(Graphics& g) override { paint(g); }

private:
    // ---------- layout ----------
    void layout() {
        ctls.clear(); secs.clear(); shownOrder = ins.synth.fxOrder();
        const float y1 = 92, h1 = 170, y2 = 272, h2 = 196, y3 = 478, h3 = 158;
        auto knob = [&](int p, float cx, float cy, Type t = Knob) { ctls.push_back({p, t, {cx - 36, cy, 72, 66}}); };
        for (int o = 0; o < kOscs; ++o) {
            static const char* titles[kOscs] = {"OSC 1", "OSC 2", "OSC 3"}; const OscParams& q = kOsc[o]; const float ox = 14 + 296.f * o;
            secs.push_back({titles[o], {ox, y1, 286, h1}, -1}); waveBox[o] = {ox + 10, y1 + 34, 88, 92}; btn[BEdit1 + o] = waveBox[o]; btn[BUni1 + o] = {ox + 286 - 88, y1 + 6, 72, 22};
            ctls.push_back({q.wave, Select, {ox + 10, y1 + 132, 88, 24}});
            const int ps[2][8] = {{q.oct, q.detune, q.mix, q.width, q.level, q.voices, q.sep, q.pan}, {q.oct, q.semi, q.fine, q.pw, q.level, q.voices, q.sep, q.pan}};
            for (int i = 0; i < 8; ++i) { const int p = ps[o > 0][i]; ctls.push_back({p, kParams[p].kind == Kind::Choice ? Select : Knob, {ox + 101 + 45.5f * (i % 4), y1 + 30 + 68.f * (i / 4), 45, 66}}); }
        }
        secs.push_back({"VOICE", {902, y1, 204, h1}, -1});
        { int i = 0; for (int p : {SubLevel, NoiseLevel, Drift, VMode, Glide, PEnv}) { ctls.push_back({p, p == VMode ? Select : Knob, {908 + 64.f * (i % 3), y1 + 30 + 68.f * (i / 3), 64, 66}}); ++i; } }

        secs.push_back({"FILTER", {14, y2, 410, h2}, -1});
        ctls.push_back({FType, Select, {28, y2 + 36, 136, 24}});
        ctls.push_back({Cutoff, Big, {28, y2 + 66, 136, 122}});
        { int i = 0; for (int p : {Reso, FDrive, HiPass, FLfo, FEnv, FKey, VelFilter, LFilter}) { ctls.push_back({p, p == FLfo ? Select : Knob, {172 + 62.f * (i % 4), y2 + 38 + 78.f * (i / 4), 62, 66}, VMain, p == LFilter ? L"LFO amt" : nullptr}); ++i; } }
        auto env = [&](const char* t, float x, int first) { secs.push_back({t, {x, y2, 198, h2}, -1}); for (int i = 0; i < 4; ++i) ctls.push_back({first + i, Slider, {x + 13 + 43.f * i, y2 + 34, 43, 152}}); };
        env("FILTER ENVELOPE", 434, FAtt); env("AMP ENVELOPE", 642, AAtt);
        secs.push_back({"LFO", {850, y2, 256, h2}, -1});
        for (int i = 0; i < 3; ++i) btn[BLfo1 + i] = {992 + 35.f * i, y2 + 7, 33, 21};
        if (lfoTab == 0) {
            ctls.push_back({LWave, Select, {868, y2 + 36, 100, 24}}); ctls.push_back({LSync, Select, {868, y2 + 68, 100, 24}});
            knob(LRate, 1044, y2 + 38); knob(LPitch, 900, y2 + 116); knob(LFilter, 978, y2 + 116); knob(LPwm, 1056, y2 + 116);
        } else { // the second and third choose what they move
            const int at = lfoTab == 1 ? L2Wave : L3Wave; ctls.push_back({at, Select, {868, y2 + 36, 100, 24}}); ctls.push_back({at + 1, Select, {868, y2 + 68, 100, 24}}); knob(at + 2, 1044, y2 + 38);
            for (int k = 0; k < 2; ++k) { ctls.push_back({at + 3 + 2 * k, Select, {861 + 121.f * k, y2 + 101, 113, 24}}); knob(at + 4 + 2 * k, 917.f + 121 * k, y2 + 129); }
        }

        float x = 14; const float cell = 56.8f, pad = 6; soft = shownFilter() == 0;
        auto fx = [&](const char* t, int cols, std::initializer_list<int> ps, int lamp) { // two rows; -1 leaves a gap
            const float w = cell * cols + 2 * pad; secs.push_back({t, {x, y3, w, h3}, lamp}); int i = 0;
            for (int p : ps) { if (p >= 0) ctls.push_back({p, kParams[p].kind == Kind::Choice ? Select : Knob, {x + pad + cell * (i % cols), y3 + 27 + 65.f * (i / cols), cell, 64}}); ++i; }
            x += w + 7;
        };
        for (uint8_t f : shownOrder) { // in the user's order
            const float from = x;
            switch (f) {
                case FxDistort: fx("DISTORT", 2, {DistType, DistDrive, DistTone, DistMix}, DistMix); break;
                case FxPhaser: fx("PHASER", 3, {PhRate, PhDepth, PhFeed, PhPan, -1, PhMix}, PhMix); break;
                case FxChorus: fx("CHORUS", 2, {ChType, ChRate, ChDepth, ChMix}, ChMix); break;
                case FxDelay: fx("DELAY", 4, {DlTime, DlFree, DlFeed, DlRoute, DlFilter, soft ? DlTone : DlCut, DlRes, DlMix}, DlMix); break;
                case FxReverb: fx("REVERB", 3, {RvSize, RvDecay, RvDamp, RvAir, -1, RvMix}, RvMix); break;
                default: fx("COMP", 2, {-1, -1, CPush, CMix}, CMix); btn[BComp] = {from + pad + 4, y3 + 45, 2 * cell - 8, 24};
            }
            fxBox[f] = {from, y3, x - 7 - from, h3};
        }
        out = {x, y3, cell + 2 * pad, h3}; secs.push_back({"OUT", out, -1}); ctls.push_back({Volume, Knob, {x + pad, y3 + 42, cell, 62}}); ctls.push_back({BassMono, Select, {x + pad, y3 + 100, cell, 54}});

        btn[BPrev] = {290, 20, 26, 32}; btn[BName] = {318, 20, 258, 32}; btn[BNext] = {578, 20, 26, 32}; btn[BSave] = {610, 20, 56, 32};
        btn[BUndoAll] = {682, 20, 56, 32}; btn[BRedo] = {741, 20, 56, 32}; btn[BSeq] = {813, 20, 114, 32}; btn[BMorph] = {931, 20, 80, 32}; btn[BSettings] = {1027, 20, 79, 32};
        const float ey = ed.y + 12;
        for (int o = 0; o < kOscs; ++o) btn[BOsc1 + o] = {ed.x + 18 + 68.f * o, ey, 66, 28};
        btn[BShape] = {ed.x + 240, ey, 74, 28}; btn[BHarm] = {ed.x + 316, ey, 94, 28};
        btn[BUndo] = {ed.x + 884, ey, 84, 28}; btn[BClose] = {ed.x + 974, ey, 100, 28};
        const float by = ed.y + ed.h - 40; float bx = ed.x + 98;
        for (int b : {BSine, BTri, BSaw, BSuper, BSquare, BPulse}) { const float w = b == BSuper ? 88.f : 74.f; btn[b] = {bx, by, w, 28}; bx += w + 4; }
        bx += 14; for (int b : {BSmooth, BNorm, BFlip}) { const float w = b == BNorm ? 92.f : 74.f; btn[b] = {bx, by, w, 28}; bx += w + 4; }
        bx += 14; for (int b : {BWLoad, BWSave}) { btn[b] = {bx, by, 84, 28}; bx += 88; }
        btn[BPick] = {ed.x + 18, ey, 330, 28};
        btn[BRun] = {ed.x + 18, ey, 90, 28}; btn[BSeqClear] = {ed.x + 884, ey, 84, 28};
        for (int i = 0; i < 3; ++i) btn[BMOff + i] = {ed.x + 18 + 80.f * i, ey, 76, 28};
        btn[BLibrary] = {ed.x + 18, ed.y + ed.h - 100, 190, 28}; btn[BLoad] = {ed.x + 216, ed.y + ed.h - 100, 100, 28}; btn[BRecord] = {ed.x + 324, ed.y + ed.h - 100, 100, 28};
        btn[BEarlier] = {ed.x + 18, ed.y + ed.h - 56, 76, 28}; btn[BLater] = {ed.x + 98, ed.y + ed.h - 56, 76, 28};
        ctls.push_back({SeqSteps, Ruler, {grid.x, grid.y - 20, grid.w, 19}, VSeq});
        float kx = ed.x + 168; for (int p : {SeqRate, SeqSteps, SeqGate, SeqSwing, SeqKeys, SeqFit}) { const float w = p == SeqKeys ? 104.f : 78.f; ctls.push_back({p, kParams[p].kind == Kind::Choice ? Select : Knob, {kx, ed.y + ed.h - 74, w, 68}, VSeq}); kx += w + 44; }
        for (int o = 0; o < kOscs; ++o) { // unison page: a row per oscillator, then what they share
            const OscParams& q = kOsc[o]; const float y = unisonBox(o).y + 6; float ux = 362; for (int p : {q.voices, q.detune, q.mix, q.width, q.sep, q.pan, q.level}) { ctls.push_back({p, Knob, {ux, y, 62, 68}, VUnison}); ux += 64; }
            ctls.push_back({q.shape, Select, {816, y + 4, 136, 59}, VUnison}); ctls.push_back({q.stack, Select, {954, y + 4, 144, 59}, VUnison});
        }
        kx = 362; for (int p : {UPhase, UDrift, UFollow}) { ctls.push_back({p, Knob, {kx + 14, ed.y + ed.h - 72, 72, 68}, VUnison}); kx += 111; }
        for (int b = 0; b < 3; ++b) { const Box c = compBox(b); for (int i = 0; i < Compressor::kSettings; ++i) ctls.push_back({C1Thr + b * Compressor::kSettings + i, Knob, {c.x + 1 + 57.f * i, c.y + c.h + 2, 57, 74}, VComp}); btn[BSolo1 + b] = {c.x + c.w - 62, c.y + 6, 56, 22}; }
        btn[BStyles] = {ed.x + 18, ey, 90, 28}; kx = 224; for (int p : {CLow, CHigh, CPush, CKnee, COut, CMix}) { ctls.push_back({p, Knob, {kx, ed.y + ed.h - 78, 72, 70}, VComp}); kx += 120; }
        kx = ed.x + 498; for (int p : {MBody, MStrike, MGrain, MAmount, MSpeed, MShift, MSmooth}) { if (p == MAmount) kx += 22; ctls.push_back({p, Knob, {kx, ed.y + ed.h - 92, 78, 78}, VMorph}); kx += 80; }
    }

    int px(float v) const { return (int)std::lround(v * scale()); }
    void dirty() { if (win) win->redraw(); }
    bool visible(int b) const {
        if (b <= BSettings) return true;
        switch (editing) { case VMain: return b <= BEdit3; case VSeq: return b == BClose || b == BRun || b == BSeqClear; case VMorph: return b == BClose || (b >= BMOff && b <= BLater && (b < BEarlier || longSource())); case VComp: return b == BClose || (b >= BStyles && b <= BSolo3); case VCtl: return b == BClose || b == BPick; case VUnison: return b == BClose; default: return b >= BOsc1 && b <= BClose; }
    }
    bool waveOpen() const { return editing >= VOsc1 && editing <= VOsc3; }
    int buttonAt(float x, float y) const { for (int b = 0; b < BCount; ++b) if (visible(b) && btn[b].has(x, y)) return b; return -1; }
    int ctlAt(float x, float y) const { const int view = editing >= 0 && ed.has(x, y) ? editing : VMain; for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == view && ctls[i].b.has(x, y)) return (int)i; return -1; }

    int shownFilter() const { return (int)toReal(DlFilter, ins.synth.get(DlFilter)); }
    void reorder() { if (ins.synth.fxOrder() != shownOrder || (shownFilter() == 0) != soft) relayout(); } // at once, so the next click lands where it looks
    void relayout() { layout(); back.reset(); hover = -1; dirty(); }
    bool changed() {
        bool c = false; if (drag < 0 && (ins.synth.fxOrder() != shownOrder || (shownFilter() == 0) != soft)) { relayout(); c = true; }
        if (editing == VCtl) { auto& k = controls::state(); if (k.taught >= 0 && k.teach >= 0) { controls::number(k.teach, k.taught); k.teach = -1; k.taught = -1; c = true; } if (k.count != heardCount) { heardCount = k.count; heardAt = platform::ticks(); c = true; } if (heardAt && platform::ticks() - heardAt > 700) { heardAt = 0; c = true; } }
        if (editing == VComp) for (int b = 0; b < 3; ++b) { auto& k = ins.synth.compressor(); const float l = k.level[b], m = k.moved[b]; if (std::fabs(l - seen[b][0]) > .2f || std::fabs(m - seen[b][1]) > .1f) { seen[b][0] = l; seen[b][1] = m; c = true; } }
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != shown[i]) { shown[i] = v; c = true; } }
        if (ins.revision != rev) { rev = ins.revision; c = true; heat.reset(); if (waveOpen()) { wave = ins.synth.waves[editing].get(); spectrumOf(); } }
        if (editing == VMorph && (mic || (shown[MMode] > .25f && ins.synth.morphPosition() != lastPos))) { lastPos = ins.synth.morphPosition(); c = true; }
        if (&skin() != look) { look = &skin(); back.reset(); heat.reset(); c = true; } // also when another window changed it
        for (int k = 0; k < 2; ++k) { const float now = std::max(ins.synth.takePeak(k), meter[k] * .86f), v = now < .002f ? 0 : now; if (std::fabs(v - meter[k]) > .004f || (v == 0) != (meter[k] == 0)) c = true; meter[k] = v; }
        return c;
    }

    // ---------- mouse ----------
    void setParam(int p, float n) { host.edit(p, std::clamp(n, 0.f, 1.f)); dirty(); }
    void bare(int p, float n) { host.beginEdit(p); setParam(p, n); host.endEdit(p); }
    void once(int p, float n) { // repeated nudges of one control count as a single step for Undo
        const uint32_t t = platform::ticks(); if (lastOnce != p || t - lastTime > 900) snapshot();
        lastOnce = p; lastTime = t; if (p == DlFree) freeTime(); bare(p, n);
    }
    void freeTime() { if (toReal(DlTime, ins.synth.get(DlTime)) != kFreeTime) bare(DlTime, 1); }

    void down(float x, float y, bool shift) {
        if (editing == VSeq && grid.has(x, y)) { snapshot(); win->capture(true); drawing = true; stepDown(x, y); return; }
        if ((grab = titleAt(x, y)) >= 0) { grabbed = false; win->capture(true); dirty(); return; }
        if (waveOpen() && plot.has(x, y)) { snapshot(); win->capture(true); drawing = true; lastX = x; lastY = y; anchorX = x; anchorY = y; base = wave; draw(x, y, shift); return; }
        const int b = buttonAt(x, y);
        if (b >= 0) { press(b); return; }
        if (editing == VCtl && ed.has(x, y)) { auto& k = controls::state(); const int at = hardwareAt(x, y); k.taught = -1; k.teach = at == k.teach ? -1 : at; dirty(); return; }
        const int c = ctlAt(x, y);
        if (c < 0) return;
        if (ctls[c].t == Select) { choose(c); return; }
        drag = c; dragV = ins.synth.get(ctls[c].p); lastX = x; lastY = y;
        snapshot(); win->capture(true); host.beginEdit(ctls[c].p); if (ctls[c].t == Ruler) endPattern(x); dirty();
    }
    // Effects move by their titles. The one under the mouse trades places with a neighbour once the mouse passes its middle.
    int titleAt(float x, float y) const { for (int f = 0; f < kNumFx; ++f) if (Box{fxBox[f].x, fxBox[f].y, fxBox[f].w, 28}.has(x, y)) return f; return -1; }
    void slide(float x) {
        FxOrder o = ins.synth.fxOrder(); int at = 0; while (o[at] != grab) ++at; const int was = at;
        while (at + 1 < kNumFx && x > fxBox[o[at + 1]].x + fxBox[o[at + 1]].w / 2) { std::swap(o[at], o[at + 1]); ++at; }
        if (at == was) while (at > 0 && x < fxBox[o[at - 1]].x + fxBox[o[at - 1]].w / 2) { std::swap(o[at], o[at - 1]); --at; }
        if (at == was) return;
        if (!grabbed) { snapshot(); grabbed = true; } ins.synth.setFxOrder(o); relayout();
    }
    void move(float x, float y, bool shift) {
        if (grab >= 0) { slide(x); return; }
        if (drawing) { if (editing == VSeq) stepPaint(x, y); else draw(x, y, shift); return; }
        if (drag >= 0 && ctls[drag].t == Ruler) { endPattern(x); return; }
        if (drag >= 0) {
            const float range = ctls[drag].t == Slider ? 104.f : 170.f;
            dragV = std::clamp(dragV + ((lastY - y) + (ctls[drag].t == Slider ? 0 : (x - lastX) * .5f)) / range * (shift ? .12f : 1.f), 0.f, 1.f);
            lastX = x; lastY = y; if (ctls[drag].p == DlFree) freeTime(); setParam(ctls[drag].p, dragV); return;
        }
        const int b = buttonAt(x, y), c = b >= 0 ? -1 : ctlAt(x, y), title = b >= 0 || c >= 0 ? -1 : titleAt(x, y), h = b >= 0 ? 1000 + b : title >= 0 ? 2000 + title : c;
        if (h != hover) { hover = h; dirty(); }
        win->cursor(waveOpen() && plot.has(x, y) ? PanelWindow::Cross : title >= 0 || (c >= 0 && ctls[c].t == Ruler) ? PanelWindow::Sides : (editing == VSeq && grid.has(x, y)) || (editing == VCtl && b < 0 && hardwareAt(x, y) >= 0) || h >= 1000 || (c >= 0 && ctls[c].t == Select) ? PanelWindow::Hand : PanelWindow::Arrow);
    }
    void up() {
        if (grab >= 0) { grab = -1; if (grabbed) host.stateChanged(); dirty(); }
        if (drag >= 0) { const int p = ctls[drag].p; drag = -1; host.endEdit(p); dirty(); }
        if (drawing) { drawing = false; host.stateChanged(); dirty(); }
        win->capture(false);
    }
    bool dbl(float x, float y) {
        if ((waveOpen() && plot.has(x, y)) || (editing == VSeq && grid.has(x, y)) || buttonAt(x, y) >= 0) return false;
        const int c = ctlAt(x, y); if (c < 0 || ctls[c].t == Select || ctls[c].t == Ruler) return false;
        once(ctls[c].p, defaultNorm(ctls[c].p)); return true;
    }
    // The parameter behind whatever is under the mouse, or -1. Buttons that switch a parameter count too.
    int paramAt(float x, float y) const {
        switch (buttonAt(x, y)) {
            case -1: break;
            case BSeq: case BRun: return SeqOn;
            case BMorph: case BMOff: case BMStab: case BMLoop: return MMode;
            case BSettings: return -1;
            case BEdit1: case BEdit2: case BEdit3: return kOsc[buttonAt(x, y) - BEdit1].wave;
            default: return -1;
        }
        const int c = ctlAt(x, y); if (c >= 0) return ctls[c].p;
        if (!(editing >= 0 && ed.has(x, y))) for (auto& s : secs) if (s.lamp >= 0 && Box{s.b.x, s.b.y, s.b.w, 28}.has(x, y)) return s.lamp; // effect title: its mix
        return -1;
    }
    void right(float x, float y) {
        if (editing == VCtl && ed.has(x, y)) { const int at = hardwareAt(x, y); if (at >= 0 && win->popup({{1, L"Back to the factory number"}}, px(x), px(y)) == 1) controls::number(at, -1); dirty(); return; }
        const int param = paramAt(x, y); if (param < 0 || drag >= 0 || grab >= 0 || drawing) return;
        if (host.paramMenu(param, *win, px(x), px(y))) return;
        if (win->popup({{1, L"Reset to default"}}, px(x), px(y)) == 1) once(param, defaultNorm(param));
    }
    void wheel(float x, float y, float d, bool fine) {
        if (drag >= 0 || drawing) return;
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
    void waveMenu(int osc, const Box& b) {
        const OscParams& q = kOsc[osc]; const int now = (int)toReal(q.wave, ins.synth.get(q.wave)), drawn = osc ? kDrawn2 : kDrawn1; const bool flipped = ins.synth.get(q.invert) > .5f;
        std::vector<MenuItem> m{{1, L"Super Saw", superSaw(osc)}, {2, L"Saw", now == 0 && !superSaw(osc)}}; for (int i = 1; i <= drawn; ++i) m.push_back({2 + i, waveName(osc, i), now == i});
        std::vector<std::string> files; m.push_back(MenuItem::line()); m.push_back(ownWaves(files)); m.push_back(MenuItem::line()); m.push_back({50, L"Invert", flipped});
        const int r = popup(m, b);
        if (r == 1) { snapshot(); auto least = [&](int p, float v) { if (ins.synth.get(p) < .05f) bare(p, v); }; bare(q.wave, 0); bare(q.voices, toNorm(q.voices, 7)); bare(q.shape, 0); bare(q.stack, 0); least(q.detune, .35f); least(q.mix, .7f); least(q.width, .7f); } // seven voices around the note, as on the original
        else if (r == 2) { snapshot(); bare(q.wave, 0); bare(q.voices, 0); }
        else if (r > 2 && r < 50) once(q.wave, toNorm(q.wave, (float)(r - 2)));
        else if (r == 50) once(q.invert, flipped ? 0.f : 1.f);
        else if (r >= 100 && (size_t)(r - 100) < files.size()) loadWave(files[r - 100], osc);
    }
    void loadWave(const std::string& path, int osc) {
        std::vector<uint8_t> d; std::vector<float> m; double rate = 44100; Wave w;
        if (!readFile(path, d, 64 << 20) || !(wavePoints(d.data(), d.size(), w) || (readAudio(d.data(), d.size(), m, rate) && waveFromAudio(m, rate, w)))) { win->message(L"That file could not be read as a wave. Use a WAV or MP3."); return; }
        snapshot(); const OscParams& q = kOsc[osc]; ins.synth.waves[osc].set(w); if (toReal(q.wave, ins.synth.get(q.wave)) != (osc ? kDrawn2 : kDrawn1)) bare(q.wave, 1);
        if (editing == osc) { wave = w; spectrumOf(); } host.stateChanged(); dirty();
    }
    void waveFiles() {
        std::vector<std::string> files; std::vector<MenuItem> m{ownWaves(files), MenuItem::line(), {1, L"Open a file..."}, {2, L"Open wave folder"}}; const int r = popup(m, btn[BWLoad]);
        if (r == 1) { const std::string f = win->askOpen({"wav", "mp3"}); if (!f.empty()) loadWave(f, editing); } else if (r == 2) platform::reveal(waveFolder()); else if (r >= 100 && (size_t)(r - 100) < files.size()) loadWave(files[r - 100], editing);
    }
    void saveWave() {
        const std::string f = win->askSave(waveFolder(), "My wave", "wav"); if (f.empty()) return;
        const auto d = waveToWav(wave); std::ofstream o(fs::u8path(f), std::ios::binary); o.write((const char*)d.data(), (std::streamsize)d.size()); o.close(); if (!o) win->message(L"The wave could not be saved there. Try another folder.");
    }

    void choose(int c) {
        for (int o = 0; o < kOscs; ++o) if (ctls[c].p == kOsc[o].wave) { waveMenu(o, selectBox(ctls[c])); return; }
        const int p = ctls[c].p; std::vector<std::wstring> v; for (int i = 0; i <= (int)kParams[p].hi; ++i) v.push_back(wideText(kParams[p].choices[i]));
        const int r = menuAt(selectBox(ctls[c]), v, (int)toReal(p, ins.synth.get(p)));
        if (r >= 0) once(p, toNorm(p, (float)r));
    }
    void preset(int i) {
        i = (i + kNumPresets) % kNumPresets; snapshot();
        ins.loadPresetExtras(i);
        // through the host, so automation recording and undo see it
        applyPreset(i, [&](int p, float v) { if (v != ins.synth.get(p)) bare(p, v); });
        reorder(); host.stateChanged(); dirty();
    }
    int presetIndex() const { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(ins.name, kPresets[i].name)) return i; return 0; }
    void presetMenu() { // category > sounds, then sequences
        const int now = presetIndex(); std::vector<MenuItem> root{{1, L"Init", now == 0 && !std::strcmp(ins.name, "Init")}, MenuItem::line()};
        for (int c = 0; c < 5; ++c) {
            MenuItem cat{0, wideText(kCategories[c]), now && kPresets[now].category == c};
            for (int seq = 0; seq < 2; ++seq) {
                MenuItem sub{0, seq ? L"Sequences" : L"Sounds"};
                for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == c && kPresets[i].sequence == (seq == 1)) { MenuItem it{i + 1, wideText(kPresets[i].name), i == now}; it.newColumn = !sub.sub.empty() && sub.sub.size() % 20 == 0; sub.checked |= i == now; sub.sub.push_back(it); }
                cat.sub.push_back(sub);
            }
            root.push_back(cat);
        }
        const auto own = ownPresets(); MenuItem mine{0, L"My presets"}; // the user's files
        for (size_t i = 0; i < own.size(); ++i) { const std::string n = stem(own[i], 200); MenuItem it{2000 + (int)i, wideText(n.c_str()), !now && n == ins.name}; it.newColumn = i && i % 25 == 0; mine.sub.push_back(it); }
        if (own.empty()) { MenuItem none{0, L"Use Save to add one"}; none.grayed = true; mine.sub.push_back(none); }
        root.push_back(MenuItem::line()); root.push_back(mine);
        const int r = popup(root, btn[BName]); if (r >= 2000 && (size_t)(r - 2000) < own.size()) openPreset(own[r - 2000]); else if (r > 0 && r <= kNumPresets) preset(r - 1);
    }
    int popup(const std::vector<MenuItem>& m, const Box& b) { return win->popup(m, px(b.x), px(b.y + b.h)); }
    void overlay(Graphics& g) { GraphicsPath p; plate(p, ed, 22); SolidBrush f(skin().overlay); g.FillPath(&f, &p); Pen o(skin().edge, 1.6f); g.DrawPath(&o, &p); button(g, BClose, L"Done"); for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == editing) control(g, (int)i); }

    // ---------- history and own presets ----------
    // Every change starts with a snapshot of the whole sound, so one Undo covers knobs, presets, waves, steps and Morph.
    void snapshot() { past.push_back(ins.save()); if (past.size() > 100) past.erase(past.begin()); future.clear(); lastOnce = -1; }
    void travel(std::vector<std::vector<uint8_t>>& from, std::vector<std::vector<uint8_t>>& to) {
        if (from.empty()) return;
        to.push_back(ins.save()); const auto d = from.back(); from.pop_back(); apply(d); lastOnce = -1;
    }
    bool apply(const std::vector<uint8_t>& d) {
        float was[NumParams]; for (int i = 0; i < NumParams; ++i) was[i] = ins.synth.get(i);
        if (!ins.load(d.data(), d.size())) return false;
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != was[i]) bare(i, v); } // tell the host
        reorder(); host.stateChanged(); dirty(); return true;
    }
    static std::string presetFolder() { std::error_code e; const fs::path d = fs::u8path(platform::documents()) / "TapparSAW" / "Presets"; fs::create_directories(d, e); return d.u8string(); }
    static std::vector<std::string> ownPresets() { return filesIn(presetFolder(), ".tapparsaw"); }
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
    void savePreset() {
        std::string n = ins.name; for (char& c : n) if (std::strchr("\\/:*?\"<>|", c)) c = ' ';
        std::string f = win->askSave(presetFolder(), n, "tapparsaw"); if (!f.empty()) writePreset(f);
    }
    void writePreset(const std::string& file) {
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str()); const auto d = ins.save();
        std::ofstream f(fs::u8path(file), std::ios::binary); f.write((const char*)d.data(), (std::streamsize)d.size()); f.close();
        if (!f) win->message(L"The preset could not be saved there. Try another folder.");
        host.stateChanged(); dirty();
    }
    void openPreset(const std::string& file) {
        std::vector<uint8_t> d; readFile(file, d, 1 << 20); snapshot();
        if (!apply(d)) { past.pop_back(); win->message(L"That file is not a TapparSAW preset."); return; }
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str()); dirty();
    }

    // ---------- settings, remembered for every window ----------
    void resize(int percent) { gScale = percent / 100.f; platform::remember("Scale", percent); back.reset(); win->resize(width(), height()); host.resized(width(), height()); }
    MenuItem controllerMenu() {
        controls::refresh(host.insideFL()); auto& k = controls::state(); MenuItem m{0, L"MIDI controller"};
        std::wstring a = L"Automatic"; if (k.choice == controls::Automatic) a += L" (" + (k.profile < 0 ? L"none found" : controls::name(k, wideText)) + L")";
        m.sub.push_back({2990, a, k.choice == controls::Automatic}); m.sub.push_back({2991, L"Off", k.choice == controls::Off}); m.sub.push_back(MenuItem::line());
        for (int i = 0; i < kNumControllers; ++i) { const std::wstring maker = wideText(kControllers[i].maker); if (m.sub.back().text != maker) m.sub.push_back({0, maker}); const bool on = k.choice == controls::idOf(i); m.sub.back().sub.push_back({3000 + i, wideText(kControllers[i].name), on}); m.sub.back().checked |= on; }
        m.sub.push_back(MenuItem::line()); m.sub.push_back({2992, L"Any other: standard MIDI numbers", k.choice == controls::Standard}); m.sub.push_back({2993, L"Show what each knob does..."}); return m;
    }
    void pickController(int r) {
        if (r == 2993) { close(); editing = VCtl; } else if (r >= 2990 && r < 2993) controls::choose(r - 2990); else if (r >= 3000 && r < 3000 + kNumControllers) controls::choose(controls::idOf(r - 3000));
        controls::state().teach = -1; dirty();
    }
    // the controller as a picture: its knobs and faders with what they do, filling in as they move
    Box hardware(const ControllerLayout& l, int i) const { // knobs first, then faders
        const int k = (int)l.knobs.size(), f = (int)l.faders.size(), rows = k ? (k + l.perRow - 1) / l.perRow : 0; const float top = ed.y + 56, tall = rows > 2 ? 58.f : 76.f;
        if (i < k) { const float w = std::min(118.f, (ed.w - 36) / l.perRow); return {ed.x + 18 + w * (i % l.perRow) + ((ed.w - 36) - w * l.perRow) / 2, top + tall * (i / l.perRow), w, tall}; }
        const float w = std::min(118.f, (ed.w - 36) / std::max(f, 1)); return {ed.x + 18 + w * (i - k) + ((ed.w - 36) - w * f) / 2, top + tall * rows + 8, w, 112}; }
    int hardwareAt(float x, float y) const { const ControllerLayout* l = controls::state().layout; if (!l) return -1; for (int i = 0; i < (int)(l->knobs.size() + l->faders.size()); ++i) if (hardware(*l, i).has(x, y)) return i; return -1; }
    void controllerPage(Graphics& g) {
        overlay(g); auto& k = controls::state(); const ControllerLayout* l = k.layout; button(g, BPick, controls::name(k, wideText).c_str()); { const Box& b = btn[BPick]; PointF v[3] = {PointF(b.x + b.w - 17, b.y + 11), PointF(b.x + b.w - 9, b.y + 11), PointF(b.x + b.w - 13, b.y + 16)}; SolidBrush ob(skin().accent); g.FillPolygon(&ob, v, 3); }
        text(g, k.choice == controls::Automatic ? (k.profile < 0 ? L"Automatic: no known controller is connected" : k.fromFL ? L"Automatic: the controller FL Studio uses" : L"Automatic: the controller that is connected") : L"Chosen by you", {btn[BPick].x + 344, btn[BPick].y, 500, 28}, 14, skin().soft, StringAlignmentNear);
        const int cc = k.lastCC; const bool fresh = heardAt != 0; int i = 0;
        if (!l) text(g, k.choice == controls::Off ? L"Knobs and faders are switched off." : L"Connect a controller, or pick yours from the list above.", {ed.x, ed.y + 150, ed.w, 30}, 16, skin().soft);
        else for (auto* row : {&l->knobs, &l->faders}) for (auto& c : *row) {
            const Box b = hardware(*l, i); const bool live = fresh && (c.cc[0] == cc || c.cc[1] == cc), teach = k.teach == i; const float v = c.param >= 0 ? shown[c.param] : 0; const bool bip = c.param >= 0 && kParams[c.param].kind == Kind::Bipolar;
            if (live || teach) { SolidBrush w(skin().well); g.FillRectangle(&w, b.x + 3, b.y, b.w - 6, b.h - 2); Pen o(skin().accent, 1.4f); g.DrawRectangle(&o, b.x + 3, b.y, b.w - 6, b.h - 2); }
            if (row == &l->knobs) knobDraw(g, b.x + b.w / 2, b.y + 21, 15, v, bip, live);
            else { const float cx = b.x + b.w / 2, top = b.y + 8, len = 58, y = top + len * (1 - v); SolidBrush tr(skin().track), on(skin().accent), cap(live ? skin().rimHot : skin().rimA); g.FillRectangle(&tr, cx - 2.f, top, 4.f, len); g.FillRectangle(&on, cx - 2.f, y, 4.f, top + len - y); g.FillRectangle(&cap, cx - 11, y - 5, 22.f, 10.f); }
            const float ty = row == &l->knobs ? b.y + 38 : b.y + 72; wchar_t t[24]; if (c.cc[1] >= 0) swprintf(t, 24, L"CC %d / %d", c.cc[0], c.cc[1]); else swprintf(t, 24, L"CC %d", c.cc[0]);
            text(g, c.param >= 0 ? wideText(kParams[c.param].id) : L"Free", {b.x, ty, b.w, 16}, 12, live || teach ? skin().text : skin().soft); if (b.h > 60 || teach) text(g, teach ? L"Move it now" : t, {b.x, ty + 15, b.w, 15}, 11, teach ? skin().accent : skin().off); ++i;
        }
        std::wstring line = L"A knob does something else? Click it here, then move it on the controller. Right-click to undo that."; if (cc >= 0) { wchar_t t[80]; swprintf(t, 80, L"   Last heard: CC %d, value %d", cc, (int)k.lastValue); line += t; }
        text(g, line, {ed.x + 18, ed.y + ed.h - 30, ed.w - 36, 22}, 13, skin().soft, StringAlignmentNear);
    }
    void settings() {
        MenuItem size{0, L"Window size"}, bend{0, L"Pitch bend range"};
        for (int p : {100, 125, 150, 175, 200}) size.sub.push_back({p, std::to_wstring(p) + L" %", px(100) == p});
        const int now = (int)std::lround(toReal(BendRange, ins.synth.get(BendRange))); for (int s : {1, 2, 3, 4, 5, 7, 12, 24}) bend.sub.push_back({500 + s, std::to_wstring(s) + (s == 1 ? L" semitone" : L" semitones"), s == now});
        MenuItem looks{0, L"Look"}; for (int i = 0; i < kNumSkins; ++i) looks.sub.push_back({10 + i, kSkins[i].name, &skin() == &kSkins[i]});
        std::vector<MenuItem> m{looks, size, controllerMenu()}; if (host.usesPitchWheel()) m.push_back(bend);
        m.push_back({1, L"Multicore", ins.synth.isMulticore()}); m.push_back({2, L"Show hints", hints}); m.push_back(MenuItem::line()); { MenuItem o{5, L"Reset effects order"}; o.grayed = ins.synth.fxOrder() == kFxDefault; m.push_back(o); } m.push_back({3, L"Open preset folder"}); m.push_back({4, L"About TapparSAW"});
        const int r = popup(m, btn[BSettings]);
        if (r >= 2990) pickController(r); else if (r >= 500) once(BendRange, toNorm(BendRange, (float)(r - 500))); else if (r >= 100) resize(r);
        else if (r >= 10 && r < 10 + kNumSkins) { gSkin = r - 10; platform::remember("Skin", gSkin); }
        else if (r == 1) { host.setMulticore(!ins.synth.isMulticore()); host.stateChanged(); }
        else if (r == 2) { hints = !hints; platform::remember("Hints", hints); }
        else if (r == 5) { snapshot(); ins.synth.setFxOrder(kFxDefault); reorder(); host.stateChanged(); }
        else if (r == 3) platform::reveal(presetFolder());
        else if (r == 4) win->message(L"TapparSAW 1.4\n\nA free super saw synth, MIT licence.\nNot affiliated with the Tappara hockey club, Image-Line or Steinberg.\n\nMorph sources: CC0 recordings by Versilian Studios.");
        changed(); dirty();
    }

    // ---------- typing a value (Ctrl+click, Command+click on a Mac) ----------
    void typeValue(float x, float y) {
        const int c = buttonAt(x, y) >= 0 ? -1 : ctlAt(x, y); if (c < 0 || ctls[c].t == Select) return;
        endTyping(false); typing = ctls[c].p; isTyping = true; char t[64]; formatValue(typing, ins.synth.get(typing), t, sizeof t); const Box& b = ctls[c].b;
        const float mid = ctls[c].t == Ruler ? std::clamp(x, b.x + 36, b.x + b.w - 36) : b.x + b.w / 2;
        win->typeStart(wideText(t), px(mid - 36), px(b.y + b.h - 22), px(72), px(22));
    }
    void endTyping(bool keep) {
        if (!isTyping) return;
        isTyping = false; const std::string t = ascii(win->typeEnd()); float n; if (!keep) return;
        if (parseValue(typing, t.c_str(), n)) once(typing, n); else platform::beep();
    }
    std::wstring hintText() const {
        static const struct { int b; const wchar_t* t; } k[] = {{BPrev, L"Previous preset"}, {BNext, L"Next preset"}, {BName, L"Browse presets by category, including your own"}, {BSave, L"Save this sound as your own preset"}, {BUndoAll, L"Undo the last change of any kind"}, {BRedo, L"Bring back what you undid"}, {BSeq, L"Open the step sequencer. Patterns can be 1 to 16 steps long"}, {BMorph, L"Colour the sound with the tone of a recording"}, {BComp, L"Open the three-band compressor"}, {BStyles, L"Ready-made compressor settings"}, {BPick, L"Choose your MIDI controller, or let TapparSAW find it"}, {BSuper, L"Seven saws caught in one wave"}, {BFlip, L"Turns the wave upside down"}, {BWLoad, L"Your saved waves, or one cycle from any WAV or MP3"}, {BWSave, L"Saves this wave as a WAV other synths can open too"}, {BSolo1, L"Hear only the lows"}, {BSolo2, L"Hear only the mids"}, {BSolo3, L"Hear only the highs"}, {BSettings, L"Window size, multicore, hints and more"}, {BLfo1, L"Shows LFO 1: vibrato, filter and pulse width"}, {BLfo2, L"Shows LFO 2, which can move two things of your choice"}, {BLfo3, L"Shows LFO 3, which can move two things of your choice"}, {BUni1, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BUni2, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BUni3, L"Stack up to 16 voices of each oscillator, detuned or as a chord"}, {BEdit3, L"Click to draw your own wave for oscillator 3"}, {BEdit1, L"Click to draw your own wave for oscillator 1"}, {BEdit2, L"Click to draw your own wave for oscillator 2"}, {BSmooth, L"Rounds off corners for a softer tone"}, {BNorm, L"Stretches the wave to full height"}, {BSeqClear, L"Sets every step back to the note you play"}, {BLibrary, L"Choose a built-in recording"}, {BLoad, L"Load a WAV or MP3"}, {BRecord, L"Record up to 12 seconds from your microphone"}, {BEarlier, L"Use an earlier part of the file"}, {BLater, L"Use a later part of the file"}};
        const int h = drag >= 0 ? drag : hover;
        if (h >= 2000) return L"Drag a title left or right to change the order. Sound runs through the effects from left to right";
        if (h >= 1000) { for (auto& e : k) if (e.b == h - 1000) return e.t; return L""; }
        if (h >= 0) { char v[64]; const int p = ctls[h].p; formatValue(p, shown[p], v, sizeof v); return wideText(kParams[p].id) + L": " + wideText(v) + L".  " + (ctls[h].t == Ruler ? L"Drag the marker or click a number to end the pattern there" : kHints[p]); }
        return 
#ifdef __APPLE__
            L"Drag to change. Shift for fine, double-click to reset, Command+click to type a value, right-click to automate.";
#else
            L"Drag to change. Shift for fine, double-click to reset, Ctrl+click to type a value, right-click to automate.";
#endif
    }

    // ---------- sequencer ----------
    static constexpr float kPitchH = 148, kVelH = 40, kRowH = 22;
    int stepAt(float x) const { return std::clamp((int)((x - grid.x) / grid.w * kSeqSteps), 0, kSeqSteps - 1); }
    void endPattern(float x) { const float n = toNorm(SeqSteps, (float)stepAt(x) + 1); if (n != ins.synth.get(SeqSteps)) setParam(SeqSteps, n); } // the step under the mouse is the last one
    void stepDown(float x, float y) {
        const float r = y - grid.y; row = r < kPitchH ? 0 : r < kPitchH + kVelH ? 1 : r < kPitchH + kVelH + kRowH ? 2 : 3;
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
        overlay(g); const bool run = shown[SeqOn] > .5f; button(g, BRun, run ? L"On" : L"Off", run); button(g, BSeqClear, L"Clear");
        text(g, shown[VMode] > .25f ? L"Hold a key or a chord: every held key feeds the steps. Drag steps for pitch, the orange marker for the length." : L"Hold a note to play the pattern. Drag steps up or down for pitch, and the orange marker to set the length.", {ed.x + 124, btn[BRun].y, 750, 28}, 14, skin().soft, StringAlignmentNear);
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
    Box compBox(int b) const { return {32 + 358.f * b, ed.y + 48, 344, 146}; }
    void styles() {
        std::vector<MenuItem> m; int i = 0; for (auto& s : kCompStyles) m.push_back({++i, wideText(s.name)}); m.push_back(MenuItem::line()); m.push_back({100, L"Reset compressor"});
        const int r = popup(m, btn[BStyles]); if (r <= 0) return;
        snapshot(); for (int k = 0; k < 24; ++k) bare(CPush + k, r == 100 ? defaultNorm(CPush + k) : toNorm(CPush + k, kCompStyles[r - 1].v[k]));
        host.stateChanged();
    }
    void compressor(Graphics& g) {
        overlay(g); button(g, BStyles, L"Presets"); const bool off = shown[CMix] <= 0; auto& comp = ins.synth.compressor();
        text(g, off ? L"The compressor is off. Raise Mix or pick a preset." : L"Holds back loud lows, mids and highs separately. Upward also lifts the quiet parts.", {ed.x + 124, btn[BStyles].y, 700, 28}, 14, off ? skin().accent : skin().soft, StringAlignmentNear);
        static const wchar_t* names[3] = {L"LOW", L"MID", L"HIGH"}; char lo[24], hi[24]; formatValue(CLow, shown[CLow], lo, sizeof lo); formatValue(CHigh, shown[CHigh], hi, sizeof hi); const std::wstring range[3] = {L"below " + wideText(lo), wideText(lo) + L" to " + wideText(hi), L"above " + wideText(hi)};
        SolidBrush well(skin().well), on(skin().accent), tr(skin().track), lv(skin().level); Pen grid(skin().grid, 1), line(skin().line, 1), curve(off ? skin().track : skin().accent, 2); curve.SetLineJoin(LineJoinRound);
        for (int b = 0; b < 3; ++b) {
            const Box c = compBox(b); g.FillRectangle(&well, c.x, c.y, c.w, c.h); text(g, names[b], {c.x + 10, c.y + 6, 50, 20}, 15, skin().text, StringAlignmentNear, FontStyleBold); text(g, range[b], {c.x + 58, c.y + 6, 200, 20}, 13, skin().soft, StringAlignmentNear); button(g, BSolo1 + b, L"Solo", comp.solo == b);
            auto real = [&](int i) { return toReal(C1Thr + b * Compressor::kSettings + i, shown[C1Thr + b * Compressor::kSettings + i]); }; const float thr = real(0), knee = toReal(CKnee, shown[CKnee]);
            const Box q{c.x + 10, c.y + 32, 106, 106}; auto X = [&](float db) { return q.x + q.w * std::clamp((db + 60) / 72, 0.f, 1.f); }; auto Y = [&](float db) { return q.y + q.h * (1 - std::clamp((db + 60) / 72, 0.f, 1.f)); }; // -60 to +12 dB, in to the right, out upwards
            g.DrawRectangle(&grid, q.x, q.y, q.w, q.h); g.DrawLine(&grid, q.x, q.y + q.h, q.x + q.w, q.y); g.DrawLine(&line, X(thr), q.y, X(thr), q.y + q.h);
            std::vector<PointF> v; for (float db = -60; db <= 12; db += 2) v.push_back(PointF(X(db), Y(db + Compressor::change(db, thr, real(1), knee, real(4)) + real(5)))); g.DrawLines(&curve, v.data(), (int)v.size());
            const float level = comp.level[b], moved = comp.moved[b]; if (!off && level > -60) { SolidBrush dot(skin().text); const float x = X(level), y = Y(level + moved + real(5)); g.FillEllipse(&dot, x - 3.5f, y - 3.5f, 7.f, 7.f); }
            const float mx = c.x + 132, mw = c.w - 146; wchar_t t[32]; text(g, L"Level", {mx, c.y + 42, 100, 18}, 13, skin().soft, StringAlignmentNear); text(g, L"Change", {mx, c.y + 90, 100, 18}, 13, skin().soft, StringAlignmentNear);
            g.FillRectangle(&tr, mx, c.y + 62, mw, 7.f); g.FillRectangle(&tr, mx, c.y + 110, mw, 7.f); const float wide = std::clamp((level + 60) / 72, 0.f, 1.f) * mw, at = mx + mw * (thr + 60) / 72; if (!off) g.FillRectangle(&lv, mx, c.y + 62, wide, 7.f); g.FillRectangle(&on, at - 1, c.y + 58, 2.f, 15.f);
            const float mid = mx + mw / 2, d = off ? 0 : std::clamp(moved / 24, -1.f, 1.f) * mw / 2; g.FillRectangle(&on, d < 0 ? mid + d : mid, c.y + 110, std::fabs(d), 7.f); g.DrawLine(&line, mid, c.y + 106, mid, c.y + 121);
            if (!off && level > -60) { swprintf(t, 32, L"%.0f dB", level); text(g, t, {mx + mw - 80, c.y + 42, 80, 18}, 13, skin().text, StringAlignmentFar); } if (!off) { swprintf(t, 32, L"%+.1f dB", std::fabs(moved) < .05f ? 0.f : moved); text(g, t, {mx + mw - 80, c.y + 90, 80, 18}, 13, skin().text, StringAlignmentFar); }
        }
    }

    // ---------- morph ----------
    void useImprint(const Imprint& i, bool keepSource = false) {
        snapshot(); if (!keepSource) { source.clear(); source.shrink_to_fit(); }
        ins.synth.imprint.set(i); if (ins.synth.get(MMode) < .25f) bare(MMode, 1); heat.reset(); note.clear(); host.stateChanged(); dirty();
    }
    void imprintMenu() {
        std::vector<std::wstring> v; int now = -1; const std::string cur = ins.synth.imprint.get().name;
        for (int i = 0; i < kNumBuiltIns; ++i) { v.push_back(wideText(kBuiltIns[i].name)); if (cur == kBuiltIns[i].name) now = i; }
        const int r = menuAt(btn[BLibrary], v, now); if (r >= 0) useImprint(builtInImprint(r));
    }
    void browse() {
        const std::string f = win->askOpen({"wav", "mp3"}); if (!f.empty()) loadFile(f);
    }
    void loadFile(const std::string& path) {
        stopRecording(false); editing = VMorph; dirty(); std::vector<uint8_t> d; std::vector<float> m; double rate;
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
        overlay(g); const int mode = (int)toReal(MMode, shown[MMode]); static const wchar_t* names[] = {L"Off", L"Stab", L"Loop"};
        for (int i = 0; i < 3; ++i) button(g, BMOff + i, names[i], mode == i);
        text(g, mode == 1 ? L"Every note plays the recording's tone once, and strikes its body" : mode == 2 ? L"The recording's tone drifts back and forth while its body rings" : L"Gives the synth the body and the changing tone of a recording", {btn[BMLoop].x + 92, btn[BMOff].y, 420, 28}, 14, skin().soft, StringAlignmentNear);
        const Imprint im = ins.synth.imprint.get();
        button(g, BLibrary, wideText(im.name).c_str()); button(g, BLoad, L"Load file"); button(g, BRecord, mic ? L"Stop" : L"Record", mic != nullptr);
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
        std::wstring line = note; float tx = ed.x + 18;
        if (longSource()) { button(g, BEarlier, L"Earlier"); button(g, BLater, L"Later"); tx += 172; const int a = (int)sourceAt, total = (int)(source.size() / sourceRate), b = std::min(total, a + 12); if (line.empty()) { wchar_t t[80]; swprintf(t, 80, L"Using %d:%02d to %d:%02d of %d:%02d", a / 60, a % 60, b / 60, b % 60, total / 60, total % 60); line = t; } }
        text(g, line.empty() ? L"Drop a WAV or MP3 on the window, or record up to 12 seconds." : line, {tx, ed.y + ed.h - 56, 460, 28}, 13, note.empty() ? skin().soft : skin().accent, StringAlignmentNear);
    }

    void close() { stopRecording(false); ins.synth.compressor().solo = -1; controls::state().teach = -1; editing = VMain; }
    void press(int b) {
        switch (b) {
            case BPrev: preset(presetIndex() - 1); break;
            case BNext: preset(presetIndex() + 1); break;
            case BName: presetMenu(); break;
            case BSave: savePreset(); break;
            case BUndoAll: travel(past, future); break;
            case BRedo: travel(future, past); break;
            case BSettings: settings(); break;
            case BSeqClear: snapshot(); for (int i = 0; i < kSeqSteps; ++i) ins.synth.setStep(i, Step{}); host.stateChanged(); break;
            case BSeq: if (editing == VSeq) close(); else { close(); editing = VSeq; if (shown[SeqOn] < .5f) once(SeqOn, 1); } break;
            case BLfo1: case BLfo2: case BLfo3: lfoTab = b - BLfo1; relayout(); break;
            case BUni1: case BUni2: case BUni3: close(); editing = VUnison; break;
            case BComp: if (editing == VComp) close(); else { close(); editing = VComp; } break;
            case BStyles: styles(); break;
            case BSolo1: case BSolo2: case BSolo3: { auto& solo = ins.synth.compressor().solo; solo = solo == b - BSolo1 ? -1 : b - BSolo1; break; }
            case BMorph: if (editing == VMorph) close(); else { close(); editing = VMorph; note.clear(); } break;
            case BRun: once(SeqOn, ins.synth.get(SeqOn) > .5f ? 0.f : 1.f); break;
            case BMOff: case BMStab: case BMLoop: once(MMode, (b - BMOff) / 2.f); break;
            case BLibrary: imprintMenu(); break;
            case BLoad: browse(); break;
            case BRecord: record(); break;
            case BEarlier: shiftSection(-1); break;
            case BLater: shiftSection(1); break;
            case BEdit1: case BEdit2: case BEdit3: openEditor(b - BEdit1); break;
            case BOsc1: case BOsc2: case BOsc3: openEditor(b - BOsc1); break;
            case BShape: harm = false; break;
            case BHarm: harm = true; spectrumOf(); break;
            case BClose: close(); break;
            case BUndo: travel(past, future); break;
            case BSmooth: { snapshot(); for (int k = 0; k < 4; ++k) { Wave w = wave; for (int i = 0; i < kPoints; ++i) wave[i] = .25f * w[(i + kPoints - 1) % kPoints] + .5f * w[i] + .25f * w[(i + 1) % kPoints]; } commit(); host.stateChanged(); break; }
            case BNorm: { snapshot(); float lo = 9, hi = -9; for (float v : wave) { lo = std::min(lo, v); hi = std::max(hi, v); } const float mid = (lo + hi) / 2, half = (hi - lo) / 2; if (half > 1e-4f) for (float& v : wave) v = (v - mid) / half; commit(); host.stateChanged(); break; }
            case BPick: pickController(popup(controllerMenu().sub, btn[BPick])); break;
            case BFlip: { snapshot(); for (float& v : wave) v = -v; commit(); host.stateChanged(); break; }
            case BWLoad: waveFiles(); break;
            case BWSave: saveWave(); break;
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
        editing = osc; wave = slot.get(); spectrumOf(); host.stateChanged();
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
        Font f(family.get(), size, family->IsStyleAvailable(style) ? style : FontStyleRegular, UnitPixel); SolidBrush br(c);
        StringFormat sf(StringFormat::GenericTypographic()); sf.SetAlignment(al); sf.SetLineAlignment(StringAlignmentCenter); sf.SetFormatFlags(StringFormatFlagsNoWrap);
        g.DrawString(s.c_str(), -1, &f, RectF(b.x, b.y, b.w, b.h), &sf, &br);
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
            GraphicsPath p; plate(p, s.b, 16); SolidBrush f(skin().plate); g.FillPath(&f, &p);
            Pen o(skin().plateLine, 1); g.DrawPath(&o, &p);
        }
        SolidBrush w(skin().well); for (auto& b : waveBox) g.FillRectangle(&w, b.x, b.y, b.w, b.h);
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
        char t[40]; formatValue(c.p, shown[c.p], t, sizeof t); const Box b = selectBox(c); const bool narrow = b.w < 70; std::wstring word = wideText(t); for (int o = 0; o < kOscs; ++o) if (c.p == kOsc[o].wave) word = superSaw(o) ? L"Super Saw" : waveName(o, (int)toReal(c.p, shown[c.p]));
        SolidBrush f(hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, word, narrow ? Box{b.x - 4, b.y, b.w + 8, b.h} : Box{b.x + 9, b.y, b.w - 22, b.h}, std::clamp((narrow ? b.w - 2 : b.w - 29) / (.52f * word.size()), 9.5f, 13.f), skin().text, narrow ? StringAlignmentCenter : StringAlignmentNear);
        if (!narrow) { PointF v[3] = {PointF(b.x + b.w - 15, b.y + 10), PointF(b.x + b.w - 7, b.y + 10), PointF(b.x + b.w - 11, b.y + 15)}; SolidBrush ob(skin().accent); g.FillPolygon(&ob, v, 3); }
    }
    bool idle(int p) const { return p == DlFree ? toReal(DlTime, shown[DlTime]) != kFreeTime : p == DlRes ? shown[DlFilter] <= 0 : p == SeqKeys || p == SeqFit ? shown[VMode] < .25f : p == MBody || p == MStrike || p == MGrain ? shown[MMode] < .25f : p == L2Amt || p == L2Amt2 || p == L3Amt || p == L3Amt2 ? shown[p - 1] <= 0 : false; }
    void control(Graphics& g, int i) {
        const Ctl& c = ctls[i]; const float v = shown[c.p]; const bool hot = drag == i || hover == i; const Box& b = c.b;
        char t[40]; formatValue(c.p, v, t, sizeof t);
        if (c.t == Ruler) return; // drawn with the steps
        struct Veil { Graphics& g; const Box& b; bool on; ~Veil() { if (on) { const Color o = skin().overlay; SolidBrush dim(Color(140, o.GetR(), o.GetG(), o.GetB())); g.FillRectangle(&dim, b.x, b.y, b.w, b.h); } } } veil{g, b, (idle(c.p) || (c.p == LFilter && c.b.x > 850 && shown[FLfo] > 0)) && !hot}; // no use at the moment
        const bool synced = (c.p == LRate && shown[LSync] > 0) || (c.p == L2Rate && shown[L2Sync] > 0) || (c.p == L3Rate && shown[L3Sync] > 0); const std::wstring label = synced ? L"Synced" : hot && c.t != Select ? wideText(t) : c.label ? c.label : wideText(kParams[c.p].label); const Color lc = hot ? skin().text : skin().soft;
        const bool bip = kParams[c.p].kind == Kind::Bipolar || c.p == O2Semi || c.p == O2Fine || c.p == O3Semi || c.p == O3Fine || c.p == PEnv || c.p == MShift;
        if (c.t == Select) { selector(g, c, hot); if (b.h > 30) text(g, label, {b.x - 7, b.y + b.h - 20, b.w + 14, 18}, c.p == BassMono ? 12.f : 13.f, lc); }
        else if (c.t == Big) { knobDraw(g, b.x + b.w / 2, b.y + 50, 42, v, false, hot); text(g, label, {b.x, b.y + b.h - 22, b.w, 20}, 15, lc); }
        else if (c.t == Knob) { const float r = b.w < 60 ? 18.f : 20.f; knobDraw(g, b.x + b.w / 2, b.y + b.h - 22 - r, r, v, bip, hot); { const bool tight = b.w < 50 && label.size() > 7; text(g, label, {b.x - (tight ? 8 : 4), b.y + b.h - 20, b.w + (tight ? 16 : 8), 18}, tight ? 11.5f : b.w < 50 ? 12.f : 13.f, lc); } }
        else {
            const float cx = b.x + b.w / 2, top = b.y + 10, len = 104; SolidBrush tr(skin().track), on(skin().accent); g.FillRectangle(&tr, cx - 2.5f, top, 5.f, len); const float y = top + len * (1 - v); g.FillRectangle(&on, cx - 2.5f, y, 5.f, top + len - y);
            PointF w[5] = {PointF(cx - 13, y - 7), PointF(cx + 8, y - 7), PointF(cx + 15, y), PointF(cx + 8, y + 7), PointF(cx - 13, y + 7)}; // cap with a ground edge
            LinearGradientBrush cap(PointF(0, y - 8), PointF(0, y + 8), hot ? skin().rimHot : skin().rimA, skin().rimB); g.FillPolygon(&cap, w, 5); Pen l(skin().capB, 1.6f); g.DrawLine(&l, cx - 10, y, cx + 7, y);
            text(g, label, {b.x - 4, b.y + b.h - 20, b.w + 8, 18}, hot ? 12.f : 14.f, lc);
        }
    }
    void curve(Graphics& g, const Wave& w, const Box& b, float thick) {
        std::vector<PointF> v; const int step = b.w < 300 ? 4 : 1;
        for (int i = 0; i < kPoints; i += step) v.push_back(PointF(b.x + b.w * (i + .5f) / kPoints, b.y + b.h * (.5f - .5f * w[i] * .94f)));
        std::vector<PointF> f = v; f.push_back(PointF(b.x + b.w, b.y + b.h / 2)); f.push_back(PointF(b.x, b.y + b.h / 2));
        SolidBrush fb(Color(50, 245, 126, 32)); g.FillPolygon(&fb, f.data(), (int)f.size()); Pen p(skin().accent, thick); p.SetLineJoin(LineJoinRound); g.DrawLines(&p, v.data(), (int)v.size());
    }
    void button(Graphics& g, int i, const wchar_t* t, bool on = false, bool enabled = true) {
        const Box& b = btn[i]; const bool hot = hover == 1000 + i && enabled;
        SolidBrush f(on ? skin().accent : hot ? skin().buttonHot : skin().button); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(on ? skin().accent : skin().line, 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, t, b, 14, on ? skin().onAccent : enabled ? skin().text : skin().off, StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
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
    void paint(Graphics& g) {
        if (!family) pickFont();
        changed(); auto setup = [&](Graphics& t) { t.SetSmoothingMode(SmoothingModeAntiAlias); t.SetPixelOffsetMode(PixelOffsetModeHalf); t.SetTextRenderingHint(TextRenderingHintAntiAlias); t.ScaleTransform(scale(), scale()); };
        {
#ifdef _WIN32 // GDI+ is slow enough that the still parts are worth keeping
            if (!back) { back.reset(new Bitmap(width(), height(), PixelFormat32bppPARGB)); Graphics b(back.get()); setup(b); background(b); }
            g.DrawImage(back.get(), 0, 0, width(), height()); setup(g);
#else
            setup(g); background(g);
#endif
            for (auto& s : secs) { // title with a lamp-coloured tooth in front
                const bool lit = s.lamp < 0 || shown[s.lamp] > 0; SolidBrush b(lit ? skin().accent : skin().off); PointF v[3] = {PointF(s.b.x + 9, s.b.y + 10), PointF(s.b.x + 18, s.b.y + 10), PointF(s.b.x + 16, s.b.y + 21)}; g.FillPolygon(&b, v, 3);
                text(g, wideText(s.title), {s.b.x + 24, s.b.y + 5, s.b.w - 22, 20}, 15, lit ? skin().text : skin().soft, StringAlignmentNear, FontStyleBold);
            }
            for (int o = 0; o < kOscs; ++o) { const Box& b = waveBox[o]; { Wave w = superSaw(o) ? makeShape(Shape::SuperSaw) : builtIn(ins.synth, o); if (ins.synth.get(kOsc[o].invert) > .5f) for (float& q : w) q = -q; curve(g, w, {b.x + 6, b.y + 6, b.w - 12, b.h - 12}, 2); } const bool hot = hover == 1000 + BEdit1 + o; Pen p(hot ? skin().accent : skin().line, 1); g.DrawRectangle(&p, b.x, b.y, b.w, b.h); text(g, L"Edit", {b.x + b.w - 40, b.y - 21, 40, 18}, 13, hot ? skin().accent : skin().soft, StringAlignmentFar); }
            for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == VMain) control(g, (int)i);
            button(g, BPrev, L"\x2039"); button(g, BNext, L"\x203A"); { const int n = presetIndex(); std::wstring t = wideText(ins.name); if (n) t = wideText(kCategories[kPresets[n].category]) + L"  /  " + t; button(g, BName, t.c_str()); }
            button(g, BComp, shown[CMix] > 0 ? L"Bands on" : L"Bands", shown[CMix] > 0); if (grab >= 0) { const Box& b = fxBox[grab]; Pen p(skin().accent, 2); g.DrawRectangle(&p, b.x, b.y, b.w, b.h); }
            for (int o = 0; o < kOscs; ++o) button(g, BUni1 + o, L"Unison");
            { static const wchar_t* n[] = {L"1", L"2", L"3"}; for (int i = 0; i < 3; ++i) button(g, BLfo1 + i, n[i], lfoTab == i); }
            button(g, BSeq, shown[SeqOn] > .5f ? L"Sequencer on" : L"Sequencer", shown[SeqOn] > .5f); button(g, BMorph, shown[MMode] > .25f ? L"Morph on" : L"Morph", shown[MMode] > .25f);
            button(g, BSave, L"Save"); button(g, BUndoAll, L"Undo", false, !past.empty()); button(g, BRedo, L"Redo", false, !future.empty()); button(g, BSettings, L"Settings");
            for (int k = 0; k < 2; ++k) { // level: full width is the limiter's threshold, orange once it works
                const float db = meter[k] > 0 ? 20 * std::log10(meter[k]) : -60, f = std::clamp((db + 48) / 48, 0.f, 1.f); const float x = out.x + 9, y = out.y + 29 + 7.f * k, w = out.w - 18; SolidBrush tr(skin().track), lv(meter[k] >= 1 ? skin().accent : skin().level); g.FillRectangle(&tr, x, y, w, 5.f); g.FillRectangle(&lv, x, y, w * f, 5.f);
            }
            if (hints) text(g, hintText(), {16, H - 23, W - 32, 20}, 13, skin().soft, StringAlignmentNear);
            if (editing == VSeq) sequencer(g); else if (editing == VMorph) morph(g); else if (editing == VUnison) unison(g); else if (editing == VComp) compressor(g); else if (editing == VCtl) controllerPage(g); else if (waveOpen()) editor(g);
        }
    }

    int lfoTab = 0; bool soft = true; int heardCount = 0; uint32_t heardAt = 0;
    static constexpr int kBars = 32;
    PanelHost& host; Instrument& ins; std::unique_ptr<PanelWindow> win; std::unique_ptr<Microphone> mic;
    std::unique_ptr<FontFamily> family; std::unique_ptr<Bitmap> back;
    std::vector<Ctl> ctls; std::vector<Section> secs; Box btn[BCount] = {}, waveBox[kOscs] = {};
    const Box ed{14, 92, 1092, 376}, plot{32, 144, 1056, 270}, grid{72, 156, 1016, kPitchH + kVelH + 2 * kRowH}, map{76, 144, 1012, 212};
    float shown[NumParams] = {}; int rev = -1, hover = -1, drag = -1, editing = -1; float dragV = 0, lastX = 0, lastY = 0, anchorX = 0, anchorY = 0;
    std::vector<std::vector<uint8_t>> past, future; int lastOnce = -1; uint32_t lastTime = 0;
    Box out{}; float meter[2] = {}; bool hints = true; int typing = 0; bool isTyping = false;
    const Skin* look = &skin();
    FxOrder shownOrder = kFxDefault; Box fxBox[kNumFx] = {}; int grab = -1; bool grabbed = false; float seen[3][2] = {};
    int row = 0; bool flag = false, drawing = false, harm = false;
    std::vector<float> source; double sourceRate = 44100; float sourceAt = 0; std::string sourceName;
    std::unique_ptr<Bitmap> heat; std::wstring note; float lastPos = 0;
    Wave wave{}, base{}; std::vector<std::complex<double>> spec = std::vector<std::complex<double>>(kPoints / 2);
};

Panel* Panel::create(void* parent, PanelHost& host) { return new PanelImpl(parent, host); }
