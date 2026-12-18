#include "Panel.h"
#include <objidl.h>
#include <windowsx.h>
#include <string>
#include <vector>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <shellapi.h>

using namespace engine;
using namespace Gdiplus;

float Panel::scale = 1;
static HINSTANCE gInst;
static const wchar_t* kClass = L"TapparSAWPanel";

// palette
static const Color kNight(255, 6, 17, 56), kNavy(255, 12, 37, 118), kBlue(255, 26, 62, 168), kIce(255, 150, 178, 240),
    kWhite(255, 255, 255, 255), kOrange(255, 245, 126, 32), kEmber(255, 190, 84, 10), kSteel(255, 196, 208, 228), kSteelDark(255, 92, 108, 142);

static std::wstring wide(const char* s) { return std::wstring(s, s + std::strlen(s)); }

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class PanelImpl : public Panel {
    enum Type { Knob, Big, Slider, Select };
    struct Ctl { int p; Type t; Box b; int view = -1; }; // view: -1 main panel, else the overlay it belongs to
    enum View { VMain = -1, VOsc1, VOsc2, VSeq, VMorph };
    struct Section { const char* title; Box b; int lamp; }; // lamp: mix parameter that lights the title, or -1
    enum Btn { BPrev, BName, BNext, BSeq, BMorph, BMulti, BSize, BEdit1, BEdit2, // main
               BOsc1, BOsc2, BShape, BHarm, BSine, BTri, BSaw, BSquare, BPulse, BSmooth, BNorm, BUndo, BClose,
               BRun, BMOff, BMStab, BMLoop, BLibrary, BLoad, BRecord, BEarlier, BLater, BCount };

public:
    PanelImpl(HWND parent, PanelHost& h) : host(h), ins(h.instrument()) {
        GdiplusStartupInput in; GdiplusStartup(&gdi, &in, nullptr);
        pickFont(); layout();
        hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, kClass, L"", WS_CHILD | WS_VISIBLE, 0, 0, px(W), px(H), parent, nullptr, gInst, this);
        SetTimer(hwnd, 1, 33, nullptr);
    }
    ~PanelImpl() override { back.reset(); canvas.reset(); heat.reset(); family.reset(); GdiplusShutdown(gdi); }
    HWND window() const override { return hwnd; }
    void destroy() override { stopRecording(false); HWND w = hwnd; SetWindowLongPtrW(w, GWLP_USERDATA, 0); DestroyWindow(w); delete this; }

    LRESULT message(UINT m, WPARAM wp, LPARAM lp) {
        const float x = GET_X_LPARAM(lp) / scale, y = GET_Y_LPARAM(lp) / scale;
        switch (m) {
            case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps); paint(dc); EndPaint(hwnd, &ps); return 0; }
            case WM_ERASEBKGND: return 1;
            case WM_TIMER: if (changed()) InvalidateRect(hwnd, nullptr, FALSE); return 0;
            case WM_LBUTTONDOWN: down(x, y, wp & MK_SHIFT); return 0;
            case WM_LBUTTONDBLCLK: if (!dbl(x, y)) down(x, y, wp & MK_SHIFT); return 0;
            case WM_MOUSEMOVE: move(x, y, wp & MK_SHIFT); return 0;
            case WM_LBUTTONUP: up(); return 0;
            case MM_WIM_DATA: if (wave_in) stopRecording(true); return 0; // 12 seconds are full
            case WM_DROPFILES: { wchar_t f[1024]; if (DragQueryFileW((HDROP)wp, 0, f, 1024)) loadFile(f); DragFinish((HDROP)wp); return 0; }
            case WM_CAPTURECHANGED: up(); return 0;
            case WM_MOUSELEAVE: hover = -1; tracking = false; dirty(); return 0;
            case WM_RBUTTONDOWN: right(x, y); return 0;
            case WM_MOUSEWHEEL: { POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(hwnd, &p); wheel(p.x / scale, p.y / scale, GET_WHEEL_DELTA_WPARAM(wp) / 120.f, GET_KEYSTATE_WPARAM(wp) & MK_SHIFT); return 0; }
        }
        return DefWindowProcW(hwnd, m, wp, lp);
    }

private:
    // ---------- layout ----------
    void layout() {
        const float y1 = 92, h1 = 170, y2 = 272, h2 = 196, y3 = 478, h3 = 158;
        auto knob = [&](int p, float cx, float cy, Type t = Knob) { ctls.push_back({p, t, {cx - 36, cy, 72, 66}}); };
        auto osc = [&](const char* t, float x, int wave, std::initializer_list<int> ps, int which) {
            secs.push_back({t, {x, y1, 420, h1}, -1});
            waveBox[which] = {x + 14, y1 + 34, 160, 92};
            ctls.push_back({wave, Select, {x + 14, y1 + 132, 160, 24}});
            int i = 0; for (int p : ps) { knob(p, x + 220 + 78 * (i % 3), y1 + 30 + 68 * (i / 3), kParams[p].kind == Kind::Choice ? Select : Knob); ++i; }
        };
        osc("OSC 1", 14, O1Wave, {O1Oct, O1Detune, O1Mix, O1Width, O1Level}, 0);
        osc("OSC 2", 444, O2Wave, {O2Oct, O2Semi, O2Fine, O2PW, O2Level}, 1);
        secs.push_back({"BLEND", {874, y1, 232, h1}, -1});
        knob(SubLevel, 936, y1 + 30); knob(NoiseLevel, 1044, y1 + 30); knob(Drift, 936, y1 + 98); knob(Glide, 1044, y1 + 98);

        secs.push_back({"FILTER", {14, y2, 410, h2}, -1});
        ctls.push_back({FType, Select, {28, y2 + 36, 136, 24}});
        ctls.push_back({Cutoff, Big, {28, y2 + 66, 136, 122}});
        knob(Reso, 214, y2 + 38); knob(FDrive, 292, y2 + 38); knob(HiPass, 370, y2 + 38); knob(FEnv, 214, y2 + 116); knob(FKey, 292, y2 + 116); knob(PEnv, 370, y2 + 116);
        auto env = [&](const char* t, float x, int first) { secs.push_back({t, {x, y2, 198, h2}, -1}); for (int i = 0; i < 4; ++i) ctls.push_back({first + i, Slider, {x + 13 + 43.f * i, y2 + 34, 43, 152}}); };
        env("FILTER ENVELOPE", 434, FAtt); env("AMP ENVELOPE", 642, AAtt);
        secs.push_back({"LFO", {850, y2, 256, h2}, -1});
        ctls.push_back({LWave, Select, {868, y2 + 56, 100, 24}});
        knob(LRate, 1044, y2 + 38); knob(LPitch, 900, y2 + 116); knob(LFilter, 978, y2 + 116); knob(LPwm, 1056, y2 + 116);

        float x = 14; const float cell = 51;
        auto fx = [&](const char* t, std::initializer_list<int> ps, int lamp) {
            const float w = cell * ps.size() + 14; secs.push_back({t, {x, y3, w, h3}, lamp});
            float cx = x + 7; for (int p : ps) { ctls.push_back({p, kParams[p].kind == Kind::Choice ? Select : Knob, {cx, y3 + 48, cell, 78}}); cx += cell; }
            x += w + 8;
        };
        fx("DISTORT", {DistType, DistDrive, DistMix}, DistMix);
        fx("PHASER", {PhRate, PhDepth, PhFeed, PhMix}, PhMix);
        fx("CHORUS", {ChRate, ChDepth, ChMix}, ChMix);
        fx("DELAY", {DlTime, DlFeed, DlTone, DlMix}, DlMix);
        fx("REVERB", {RvSize, RvDecay, RvDamp, RvMix}, RvMix);
        fx("OUT", {Volume}, -1);

        btn[BPrev] = {296, 20, 28, 32}; btn[BName] = {326, 20, 280, 32}; btn[BNext] = {608, 20, 28, 32};
        btn[BSeq] = {654, 20, 116, 32}; btn[BMorph] = {776, 20, 96, 32}; btn[BMulti] = {892, 20, 116, 32}; btn[BSize] = {1014, 20, 74, 32};
        btn[BEdit1] = waveBox[0]; btn[BEdit2] = waveBox[1];
        const float ey = ed.y + 12;
        btn[BOsc1] = {ed.x + 18, ey, 74, 28}; btn[BOsc2] = {ed.x + 94, ey, 74, 28};
        btn[BShape] = {ed.x + 196, ey, 84, 28}; btn[BHarm] = {ed.x + 282, ey, 100, 28};
        btn[BUndo] = {ed.x + 884, ey, 84, 28}; btn[BClose] = {ed.x + 974, ey, 100, 28};
        const float by = ed.y + ed.h - 40; float bx = ed.x + 112;
        for (int b = BSine; b <= BPulse; ++b) { btn[b] = {bx, by, 78, 28}; bx += 82; }
        btn[BRun] = {ed.x + 18, ey, 90, 28};
        for (int i = 0; i < 3; ++i) btn[BMOff + i] = {ed.x + 18 + 80.f * i, ey, 76, 28};
        btn[BLibrary] = {ed.x + 18, ed.y + ed.h - 100, 190, 28}; btn[BLoad] = {ed.x + 216, ed.y + ed.h - 100, 100, 28}; btn[BRecord] = {ed.x + 324, ed.y + ed.h - 100, 100, 28};
        btn[BEarlier] = {ed.x + 18, ed.y + ed.h - 56, 76, 28}; btn[BLater] = {ed.x + 98, ed.y + ed.h - 56, 76, 28};
        float kx = ed.x + 300; for (int p : {SeqRate, SeqSteps, SeqGate, SeqSwing}) { ctls.push_back({p, kParams[p].kind == Kind::Choice ? Select : Knob, {kx, ed.y + ed.h - 74, 72, 68}, VSeq}); kx += 130; }
        kx = ed.x + 560; for (int p : {MAmount, MSpeed, MShift, MSmooth}) { ctls.push_back({p, Knob, {kx, ed.y + ed.h - 92, 90, 78}, VMorph}); kx += 124; }
        bx += 24; btn[BSmooth] = {bx, by, 84, 28}; btn[BNorm] = {bx + 88, by, 96, 28};
    }

    int px(float v) const { return (int)std::lround(v * scale); }
    void dirty() { InvalidateRect(hwnd, nullptr, FALSE); }
    bool visible(int b) const {
        if (b <= BSize) return true;
        switch (editing) { case VMain: return b <= BEdit2; case VSeq: return b == BClose || b == BRun; case VMorph: return b == BClose || (b >= BMOff && (b < BEarlier || longSource())); default: return b >= BOsc1 && b <= BClose; }
    }
    bool waveOpen() const { return editing == VOsc1 || editing == VOsc2; }
    int buttonAt(float x, float y) const { for (int b = 0; b < BCount; ++b) if (visible(b) && btn[b].has(x, y)) return b; return -1; }
    int ctlAt(float x, float y) const { const int view = editing >= 0 && ed.has(x, y) ? editing : VMain; for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == view && ctls[i].b.has(x, y)) return (int)i; return -1; }

    bool changed() {
        bool c = false;
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != shown[i]) { shown[i] = v; c = true; } }
        if (ins.revision != rev) { rev = ins.revision; c = true; heat.reset(); if (waveOpen()) { wave = ins.synth.waves[editing].get(); spectrumOf(); } }
        if (editing == VMorph && (wave_in || (shown[MMode] > .25f && ins.synth.morphPosition() != lastPos))) { lastPos = ins.synth.morphPosition(); c = true; }
        return c;
    }

    // ---------- mouse ----------
    void setParam(int p, float n) { host.edit(p, std::clamp(n, 0.f, 1.f)); dirty(); }
    void once(int p, float n) { host.beginEdit(p); setParam(p, n); host.endEdit(p); }

    void down(float x, float y, bool shift) {
        if (editing == VSeq && grid.has(x, y)) { SetCapture(hwnd); drawing = true; stepDown(x, y); return; }
        if (waveOpen() && plot.has(x, y)) { pushUndo(); SetCapture(hwnd); drawing = true; lastX = x; lastY = y; anchorX = x; anchorY = y; base = wave; draw(x, y, shift); return; }
        const int b = buttonAt(x, y);
        if (b >= 0) { press(b); return; }
        const int c = ctlAt(x, y);
        if (c < 0) return;
        if (ctls[c].t == Select) { choose(c); return; }
        drag = c; dragV = ins.synth.get(ctls[c].p); lastX = x; lastY = y;
        SetCapture(hwnd); host.beginEdit(ctls[c].p); dirty();
    }
    void move(float x, float y, bool shift) {
        if (!tracking) { TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, hwnd, 0}; TrackMouseEvent(&t); tracking = true; }
        if (drawing) { if (editing == VSeq) stepPaint(x, y); else draw(x, y, shift); return; }
        if (drag >= 0) {
            const float range = ctls[drag].t == Slider ? 104.f : 170.f;
            dragV = std::clamp(dragV + ((lastY - y) + (ctls[drag].t == Slider ? 0 : (x - lastX) * .5f)) / range * (shift ? .12f : 1.f), 0.f, 1.f);
            lastX = x; lastY = y; setParam(ctls[drag].p, dragV); return;
        }
        const int b = buttonAt(x, y), c = b >= 0 ? -1 : ctlAt(x, y), h = b >= 0 ? 1000 + b : c;
        if (h != hover) { hover = h; dirty(); }
        SetCursor(LoadCursor(nullptr, waveOpen() && plot.has(x, y) ? IDC_CROSS : (editing == VSeq && grid.has(x, y)) || h >= 1000 || (c >= 0 && ctls[c].t == Select) ? IDC_HAND : IDC_ARROW));
    }
    void up() {
        if (drag >= 0) { const int p = ctls[drag].p; drag = -1; host.endEdit(p); dirty(); }
        if (drawing) { drawing = false; host.stateChanged(); dirty(); }
        if (GetCapture() == hwnd) ReleaseCapture();
    }
    bool dbl(float x, float y) {
        if ((waveOpen() && plot.has(x, y)) || (editing == VSeq && grid.has(x, y)) || buttonAt(x, y) >= 0) return false;
        const int c = ctlAt(x, y); if (c < 0 || ctls[c].t == Select) return false;
        once(ctls[c].p, defaultNorm(ctls[c].p)); return true;
    }
    // The parameter behind whatever is under the mouse, or -1. Buttons that switch a parameter count too.
    int paramAt(float x, float y) const {
        switch (buttonAt(x, y)) {
            case -1: break;
            case BSeq: case BRun: return SeqOn;
            case BMorph: case BMOff: case BMStab: case BMLoop: return MMode;
            case BEdit1: return O1Wave;
            case BEdit2: return O2Wave;
            default: return -1;
        }
        const int c = ctlAt(x, y); if (c >= 0) return ctls[c].p;
        if (!(editing >= 0 && ed.has(x, y))) for (auto& s : secs) if (s.lamp >= 0 && Box{s.b.x, s.b.y, s.b.w, 28}.has(x, y)) return s.lamp; // effect title: its mix
        return -1;
    }
    void right(float x, float y) {
        const int param = paramAt(x, y); if (param < 0 || drag >= 0 || drawing) return;
        POINT p{px(x), px(y)}; ClientToScreen(hwnd, &p);
        if (host.paramMenu(param, hwnd, p)) return;
        HMENU m = CreatePopupMenu(); AppendMenuW(m, MF_STRING, 1, L"Reset to default");
        if (TrackPopupMenu(m, TPM_RETURNCMD, p.x, p.y, 0, hwnd, nullptr) == 1) once(param, defaultNorm(param));
        DestroyMenu(m);
    }
    void wheel(float x, float y, float d, bool fine) {
        if (drag >= 0 || drawing) return;
        const int c = ctlAt(x, y); if (c < 0) return;
        const int p = ctls[c].p; const ParamInfo& i = kParams[p];
        const float step = i.kind == Kind::Choice ? 1 / i.hi : p == O2Semi ? 1 / 24.f : fine ? .005f : .03f;
        once(p, ins.synth.get(p) + d * (i.kind == Kind::Choice ? -step : step));
    }
    int menuAt(const Box& b, const std::vector<std::wstring>& items, int current) {
        HMENU m = CreatePopupMenu(); for (size_t i = 0; i < items.size(); ++i) AppendMenuW(m, MF_STRING | ((int)i == current ? MF_CHECKED : 0), i + 1, items[i].c_str());
        POINT p{px(b.x), px(b.y + b.h)}; ClientToScreen(hwnd, &p);
        const int r = TrackPopupMenu(m, TPM_RETURNCMD, p.x, p.y, 0, hwnd, nullptr); DestroyMenu(m); return r - 1;
    }
    void choose(int c) {
        const int p = ctls[c].p; std::vector<std::wstring> v; for (int i = 0; i <= (int)kParams[p].hi; ++i) v.push_back(wide(kParams[p].choices[i]));
        const int r = menuAt(selectBox(ctls[c]), v, (int)toReal(p, ins.synth.get(p)));
        if (r >= 0) once(p, toNorm(p, (float)r));
    }
    void preset(int i) {
        i = (i + kNumPresets) % kNumPresets;
        ins.loadPresetExtras(i);
        // through the host, so automation recording and undo see it
        applyPreset(i, [&](int p, float v) { if (v != ins.synth.get(p)) once(p, v); });
        host.stateChanged(); dirty();
    }
    int presetIndex() const { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(ins.name, kPresets[i].name)) return i; return 0; }
    void presetMenu() { // category > sounds, then sequences
        HMENU root = CreatePopupMenu(); const int now = presetIndex();
        AppendMenuW(root, MF_STRING, 1, L"Init"); AppendMenuW(root, MF_SEPARATOR, 0, nullptr);
        for (int c = 0; c < 5; ++c) {
            HMENU cat = CreatePopupMenu();
            for (int seq = 0; seq < 2; ++seq) {
                HMENU sub = CreatePopupMenu(); bool here = false;
                for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == c && kPresets[i].sequence == (seq == 1)) { AppendMenuA(sub, MF_STRING | (i == now ? MF_CHECKED : 0), i + 1, kPresets[i].name); here |= i == now; }
                AppendMenuW(cat, MF_POPUP | (here ? MF_CHECKED : 0), (UINT_PTR)sub, seq ? L"Sequences" : L"Sounds");
            }
            AppendMenuW(root, MF_POPUP | (now && kPresets[now].category == c ? MF_CHECKED : 0), (UINT_PTR)cat, wide(kCategories[c]).c_str());
        }
        const int r = popup(root, btn[BName]); if (r > 0) preset(r - 1);
    }
    int popup(HMENU m, const Box& b) { POINT p{px(b.x), px(b.y + b.h)}; ClientToScreen(hwnd, &p); const int r = TrackPopupMenu(m, TPM_RETURNCMD, p.x, p.y, 0, hwnd, nullptr); DestroyMenu(m); return r; }
    void overlay(Graphics& g) { GraphicsPath p; plate(p, ed, 22); SolidBrush f(Color(252, 7, 20, 66)); g.FillPath(&f, &p); Pen o(kSteel, 1.6f); g.DrawPath(&o, &p); button(g, BClose, L"Done"); for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == editing) control(g, (int)i); }

    // ---------- sequencer ----------
    static constexpr float kPitchH = 160, kVelH = 44, kRowH = 22;
    int stepAt(float x) const { return std::clamp((int)((x - grid.x) / grid.w * kSeqSteps), 0, kSeqSteps - 1); }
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
        overlay(g); const bool run = shown[SeqOn] > .5f; button(g, BRun, run ? L"On" : L"Off", run);
        text(g, L"Hold a note or chord to play the pattern. Drag up or down to set the pitch of a step.", {ed.x + 124, btn[BRun].y, 640, 28}, 14, kIce, StringAlignmentNear);
        const int len = (int)std::lround(toReal(SeqSteps, shown[SeqSteps])); const float w = grid.w / kSeqSteps;
        SolidBrush cell(Color(255, 4, 11, 38)), cell4(Color(255, 11, 25, 76)), on(kOrange), off(Color(255, 34, 52, 110)), night(kNight); Pen zero(Color(150, 150, 178, 240), 1), oct(Color(50, 120, 150, 230), 1);
        for (int i = 0; i < kSeqSteps; ++i) {
            const Step s = ins.synth.step(i); const float x = grid.x + w * i; const bool live = i < len; float y = grid.y;
            g.FillRectangle(i / 4 % 2 ? &cell : &cell4, x + 1, y, w - 2, grid.h);
            for (int k : {-12, 12}) g.DrawLine(&oct, x + 1, y + kPitchH * (24 - k) / 48, x + w - 1, y + kPitchH * (24 - k) / 48);
            g.DrawLine(&zero, x + 1, y + kPitchH / 2, x + w - 1, y + kPitchH / 2);
            if (s.on) { // note block with one ground-off corner
                const float ny = y + std::clamp(kPitchH * (24 - s.semi) / 48 - 9, 1.f, kPitchH - 19); PointF v[4] = {PointF(x + 5, ny), PointF(x + w - 13, ny), PointF(x + w - 5, ny + 18), PointF(x + 5, ny + 18)};
                g.FillPolygon(live ? &on : &off, v, 4); wchar_t t[8]; swprintf(t, 8, s.semi ? L"%+d" : L"0", s.semi); text(g, t, {x + 5, ny, w - 14, 18}, 13, live ? kNight : kIce, StringAlignmentCenter, FontStyleBold);
            }
            y += kPitchH + 4; const float h = (kVelH - 8) * s.vel; g.FillRectangle(live && s.on ? &on : &off, x + 9, y + (kVelH - 8) - h, w - 18, h);
            y = grid.y + kPitchH + kVelH;
            for (int k = 0; k < 2; ++k, y += kRowH) { const bool lit = k ? s.slide : s.on; g.FillRectangle(lit ? (live ? &on : &off) : &night, x + 5, y + 2, w - 10, kRowH - 4); text(g, k ? L"Slide" : s.on ? L"On" : L"Rest", {x, y, w, kRowH}, 12, lit && live ? kNight : kIce); }
        }
        text(g, L"Pitch", {ed.x + 8, grid.y, 48, kPitchH}, 13, kIce); text(g, L"Accent", {ed.x + 8, grid.y + kPitchH, 48, kVelH}, 13, kIce);
    }

    // ---------- morph ----------
    void useImprint(const Imprint& i, bool keepSource = false) {
        if (!keepSource) { source.clear(); source.shrink_to_fit(); }
        ins.synth.imprint.set(i); if (shown[MMode] < .25f) once(MMode, 1); heat.reset(); note.clear(); host.stateChanged(); dirty();
    }
    void imprintMenu() {
        std::vector<std::wstring> v; int now = -1; const std::string cur = ins.synth.imprint.get().name;
        for (int i = 0; i < kNumBuiltIns; ++i) { v.push_back(wide(kBuiltIns[i].name)); if (cur == kBuiltIns[i].name) now = i; }
        const int r = menuAt(btn[BLibrary], v, now); if (r >= 0) useImprint(builtInImprint(r));
    }
    void browse() {
        wchar_t file[1024] = L""; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = hwnd; o.lpstrFile = file; o.nMaxFile = 1024; o.lpstrFilter = L"WAV or MP3\0*.wav;*.mp3\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
        if (GetOpenFileNameW(&o)) loadFile(file);
    }
    void loadFile(const wchar_t* path) {
        editing = VMorph; dirty();
        HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); LARGE_INTEGER size{};
        std::vector<uint8_t> d; bool ok = h != INVALID_HANDLE_VALUE && GetFileSizeEx(h, &size);
        if (ok) { d.resize((size_t)std::min<long long>(size.QuadPart, 200 << 20)); DWORD got = 0; ok = ReadFile(h, d.data(), (DWORD)d.size(), &got, nullptr); d.resize(got); }
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        std::vector<float> m; double rate;
        if (!ok) { note = L"That file could not be opened."; return; }
        if (!readAudio(d.data(), d.size(), m, rate)) { note = L"That file could not be read. Use a WAV or MP3."; return; }
        const wchar_t* base = path; for (const wchar_t* c = path; *c; ++c) if (*c == L'\\' || *c == L'/') base = c + 1;
        char nm[40] = "";  WideCharToMultiByte(CP_UTF8, 0, std::wstring(base).substr(0, 24).c_str(), -1, nm, sizeof nm, nullptr, nullptr); nm[39] = 0; if (char* dot = std::strrchr(nm, '.')) *dot = 0;
        source.swap(m); sourceRate = rate; sourceName = nm; sourceAt = 0; section();
    }
    // Files longer than 12 seconds are used one section at a time.
    bool longSource() const { return source.size() > sourceRate * 12.5 && !wave_in; }
    void section() {
        const size_t from = std::min(source.size(), (size_t)(sourceAt * sourceRate)), n = std::min(source.size() - from, (size_t)(sourceRate * 12)); Imprint im;
        if (analyse(source.data() + from, n, sourceRate, sourceName.c_str(), im)) { const bool keep = longSource(); useImprint(im, keep); }
        else { note = L"That part is silent or too short."; dirty(); }
    }
    void shiftSection(int dir) { const float last = std::max(0.f, (float)(source.size() / sourceRate) - 3); sourceAt = std::clamp(sourceAt + dir * 6.f, 0.f, last); section(); }
    void record() {
        if (wave_in) { stopRecording(true); return; }
        WAVEFORMATEX f{}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = 88200;
        if (waveInOpen(&wave_in, WAVE_MAPPER, &f, (DWORD_PTR)hwnd, 0, CALLBACK_WINDOW) != MMSYSERR_NOERROR) { wave_in = nullptr; note = L"No microphone available. Check that one is connected and that Windows allows apps to use it."; dirty(); return; }
        take.assign(44100 * 12, 0); head = {}; head.lpData = (LPSTR)take.data(); head.dwBufferLength = (DWORD)(take.size() * 2);
        waveInPrepareHeader(wave_in, &head, sizeof head); waveInAddBuffer(wave_in, &head, sizeof head); waveInStart(wave_in); started = GetTickCount(); note.clear(); dirty();
    }
    void stopRecording(bool keep) {
        if (!wave_in) return;
        HWAVEIN w = wave_in; wave_in = nullptr; waveInReset(w); waveInUnprepareHeader(w, &head, sizeof head); waveInClose(w);
        if (!keep) return;
        const size_t n = std::min(take.size(), (size_t)head.dwBytesRecorded / 2); std::vector<float> m(n); for (size_t i = 0; i < n; ++i) m[i] = take[i] / 32768.f;
        Imprint im; if (analyse(m.data(), n, 44100, "My recording", im)) useImprint(im); else { note = L"Nothing was heard. Check the microphone level and try again."; dirty(); }
    }
    void morph(Graphics& g) {
        overlay(g); const int mode = (int)toReal(MMode, shown[MMode]); static const wchar_t* names[] = {L"Off", L"Stab", L"Loop"};
        for (int i = 0; i < 3; ++i) button(g, BMOff + i, names[i], mode == i);
        text(g, mode == 1 ? L"Every note plays the recording's tone once" : mode == 2 ? L"The recording's tone drifts back and forth" : L"Presses the changing tone of a recording onto the synth", {btn[BMLoop].x + 92, btn[BMOff].y, 420, 28}, 14, kIce, StringAlignmentNear);
        const Imprint im = ins.synth.imprint.get();
        button(g, BLibrary, wide(im.name).c_str()); button(g, BLoad, L"Load file"); button(g, BRecord, wave_in ? L"Stop" : L"Record", wave_in != nullptr);
        SolidBrush bk(Color(255, 4, 11, 38)); g.FillRectangle(&bk, map.x, map.y, map.w, map.h);
        if (wave_in) {
            const float sec = (GetTickCount() - started) / 1000.f; const size_t at = std::min(take.size(), (size_t)(sec * 44100)); SolidBrush on(kOrange);
            for (int i = 0; i < 264; ++i) { const size_t c = (size_t)(i * take.size() / 264); if (c >= at) break; int pk = 0; for (size_t k = c; k < std::min(at, c + take.size() / 264); k += 8) pk = std::max(pk, std::abs((int)take[k])); const float h = std::max(2.f, map.h * pk / 32768.f); g.FillRectangle(&on, map.x + map.w * i / 264, map.y + (map.h - h) / 2, map.w / 264 - 1, h); }
            wchar_t t[48]; swprintf(t, 48, L"Recording %.1f s of 12 s", sec); text(g, t, {map.x + 10, map.y + 6, 240, 20}, 14, kWhite, StringAlignmentNear);
        } else if (im.frames > 1) {
            if (!heat) { // time runs right, low tones at the bottom
                const int cols = std::min(im.frames, 528); heat.reset(new Bitmap(cols, kBands, PixelFormat32bppARGB));
                for (int x = 0; x < cols; ++x) for (int b = 0; b < kBands; ++b) {
                    const float v = std::clamp((im.level[(size_t)(x * (im.frames - 1) / std::max(1, cols - 1)) * kBands + b] - 70) / 160.f, 0.f, 1.f); auto mix = [&](int lo, int mid, int hi) { return (BYTE)(v < .55f ? lo + (mid - lo) * v / .55f : mid + (hi - mid) * (v - .55f) / .45f); };
                    heat->SetPixel(x, kBands - 1 - b, Color(255, mix(4, 26, 255), mix(11, 62, 140), mix(38, 168, 40)));
                }
            }
            g.SetInterpolationMode(InterpolationModeHighQualityBilinear); ImageAttributes ia; ia.SetWrapMode(WrapModeTileFlipXY);
            g.DrawImage(heat.get(), RectF(map.x, map.y, map.w, map.h), 0, 0, (REAL)heat->GetWidth(), (REAL)heat->GetHeight(), UnitPixel, &ia);
            if (mode) { const float x = map.x + map.w * ins.synth.morphPosition(); SolidBrush w(kWhite); g.FillRectangle(&w, x - 1, map.y, 2.f, map.h); }
            wchar_t t[32]; swprintf(t, 32, L"%.1f s", im.frames / kFrameRate); text(g, t, {map.x + map.w - 70, map.y + 4, 62, 18}, 12, kWhite, StringAlignmentFar);
        }
        text(g, L"High", {map.x - 46, map.y, 40, 18}, 12, kIce, StringAlignmentFar); text(g, L"Low", {map.x - 46, map.y + map.h - 18, 40, 18}, 12, kIce, StringAlignmentFar);
        std::wstring line = note; float tx = ed.x + 18;
        if (longSource()) { button(g, BEarlier, L"Earlier"); button(g, BLater, L"Later"); tx += 172; const int a = (int)sourceAt, total = (int)(source.size() / sourceRate), b = std::min(total, a + 12); if (line.empty()) { wchar_t t[80]; swprintf(t, 80, L"Using %d:%02d to %d:%02d of %d:%02d", a / 60, a % 60, b / 60, b % 60, total / 60, total % 60); line = t; } }
        text(g, line.empty() ? L"Drop a WAV or MP3 anywhere on the window, or record up to 12 seconds." : line, {tx, ed.y + ed.h - 56, 520, 28}, 13, note.empty() ? kIce : kOrange, StringAlignmentNear);
    }

    void close() { stopRecording(false); editing = VMain; }
    void press(int b) {
        switch (b) {
            case BPrev: preset(presetIndex() - 1); break;
            case BNext: preset(presetIndex() + 1); break;
            case BName: presetMenu(); break;
            case BSeq: if (editing == VSeq) close(); else { close(); editing = VSeq; if (shown[SeqOn] < .5f) once(SeqOn, 1); } break;
            case BMorph: if (editing == VMorph) close(); else { close(); editing = VMorph; note.clear(); } break;
            case BRun: once(SeqOn, ins.synth.get(SeqOn) > .5f ? 0.f : 1.f); break;
            case BMOff: case BMStab: case BMLoop: once(MMode, (b - BMOff) / 2.f); break;
            case BLibrary: imprintMenu(); break;
            case BLoad: browse(); break;
            case BRecord: record(); break;
            case BEarlier: shiftSection(-1); break;
            case BLater: shiftSection(1); break;
            case BMulti: host.setMulticore(!ins.synth.isMulticore()); host.stateChanged(); break;
            case BSize: { const int r = menuAt(btn[BSize], {L"100 %", L"125 %", L"150 %", L"200 %"}, scale < 1.1f ? 0 : scale < 1.4f ? 1 : scale < 1.8f ? 2 : 3);
                if (r >= 0) { static const float s[4] = {1, 1.25f, 1.5f, 2}; scale = s[r]; back.reset(); canvas.reset(); SetWindowPos(hwnd, nullptr, 0, 0, px(W), px(H), SWP_NOMOVE | SWP_NOZORDER); host.resized(px(W), px(H)); } break; }
            case BEdit1: case BEdit2: openEditor(b - BEdit1); break;
            case BOsc1: case BOsc2: openEditor(b - BOsc1); break;
            case BShape: harm = false; break;
            case BHarm: harm = true; spectrumOf(); break;
            case BClose: close(); break;
            case BUndo: if (!undo[editing].empty()) { wave = undo[editing].back(); undo[editing].pop_back(); commit(); host.stateChanged(); } break;
            case BSmooth: { pushUndo(); for (int k = 0; k < 4; ++k) { Wave w = wave; for (int i = 0; i < kPoints; ++i) wave[i] = .25f * w[(i + kPoints - 1) % kPoints] + .5f * w[i] + .25f * w[(i + 1) % kPoints]; } commit(); host.stateChanged(); break; }
            case BNorm: { pushUndo(); float lo = 9, hi = -9; for (float v : wave) { lo = std::min(lo, v); hi = std::max(hi, v); } const float mid = (lo + hi) / 2, half = (hi - lo) / 2; if (half > 1e-4f) for (float& v : wave) v = (v - mid) / half; commit(); host.stateChanged(); break; }
            default: if (b >= BSine && b <= BPulse) { pushUndo(); wave = makeShape((Shape)(b - BSine)); commit(); host.stateChanged(); }
        }
        dirty();
    }

    // ---------- waveform editor ----------
    static Wave builtIn(const Synth& s, int osc) {
        const int w = (int)toReal(osc ? O2Wave : O1Wave, s.get(osc ? O2Wave : O1Wave));
        if (w == (osc ? kDrawn2 : kDrawn1)) return s.waves[osc].get();
        if (w == 0) return makeShape(Shape::Saw);
        if (w == 1) return makeShape(Shape::Square, osc ? toReal(O2PW, s.get(O2PW)) / 100 : .5f);
        return makeShape(w == 2 ? Shape::Triangle : Shape::Sine);
    }
    void openEditor(int osc) {
        stopRecording(false); auto& slot = ins.synth.waves[osc];
        if (!slot.edited) slot.set(builtIn(ins.synth, osc)); // first visit: start from the sound they hear
        const int p = osc ? O2Wave : O1Wave;
        if (toReal(p, ins.synth.get(p)) != (osc ? kDrawn2 : kDrawn1)) once(p, 1);
        editing = osc; wave = slot.get(); spectrumOf(); host.stateChanged();
    }
    void pushUndo() { auto& u = undo[editing]; u.push_back(wave); if (u.size() > 64) u.erase(u.begin()); }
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
        for (const wchar_t* n : {L"Bahnschrift SemiBold Condensed", L"Bahnschrift", L"Segoe UI", L"Arial", L"Liberation Sans"}) { family.reset(new FontFamily(n)); if (family->IsAvailable()) { fontName = n; return; } }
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
        LinearGradientBrush bg(PointF(0, 0), PointF(0, H), kNavy, kNight); g.FillRectangle(&bg, 0, 0, W, H);
        // two long cutting edges sweeping through the panel
        for (int i = 0; i < 2; ++i) {
            GraphicsPath p; const float o = i * 330.f;
            p.AddBezier(PointF(250 + o, H), PointF(420 + o, 470), PointF(650 + o, 250), PointF(1010 + o, 60));
            p.AddBezier(PointF(1010 + o, 60), PointF(740 + o, 290), PointF(560 + o, 480), PointF(470 + o, H)); p.CloseFigure();
            LinearGradientBrush b(PointF(250 + o, H), PointF(1010 + o, 60), Color(8, 255, 255, 255), Color(46, 120, 160, 255)); g.FillPath(&b, &p);
        }
        // header: steel-edged blade with orange teeth
        GraphicsPath head; head.AddLine(0, 0, W, 0); head.AddLine(W, 0, W, 58);
        head.AddBezier(PointF(W, 58), PointF(840, 82), PointF(330, 84), PointF(0, 72)); head.CloseFigure();
        LinearGradientBrush hb(PointF(0, 0), PointF(0, 80), Color(255, 22, 54, 150), Color(255, 9, 26, 88)); g.FillPath(&hb, &head);
        Pen edge(kSteel, 2.4f); g.DrawBezier(&edge, PointF(W, 58), PointF(840, 82), PointF(330, 84), PointF(0, 72));
        Pen glint(Color(120, 245, 126, 32), 1.2f); g.DrawBezier(&glint, PointF(W, 61), PointF(840, 85), PointF(330, 87), PointF(0, 75));
        wordmark(g);
        for (auto& s : secs) {
            GraphicsPath p; plate(p, s.b, 16); SolidBrush f(Color(150, 5, 14, 48)); g.FillPath(&f, &p);
            Pen o(Color(90, 120, 150, 230), 1); g.DrawPath(&o, &p);
        }
        SolidBrush w(Color(255, 4, 11, 38)); for (auto& b : waveBox) g.FillRectangle(&w, b.x, b.y, b.w, b.h);
    }
    void wordmark(Graphics& g) { // plain heavy lettering; the only ornament is a row of saw teeth under SAW
        GraphicsPath a, b; StringFormat sf(StringFormat::GenericTypographic());
        const int st = family->IsStyleAvailable(FontStyleBold) ? FontStyleBold : FontStyleRegular;
        a.AddString(L"Tappar", -1, family.get(), st, 42, PointF(0, 0), &sf); RectF ra; a.GetBounds(&ra);
        b.AddString(L"SAW", -1, family.get(), st, 42, PointF(0, 0), &sf); RectF rb; b.GetBounds(&rb);
        const float baseY = 14; float capA = rb.Height;
        Matrix ma(1, 0, -.16f, 1, 24 - ra.X + 8, baseY - rb.Y), mb(1, 0, -.16f, 1, 24 + ra.Width + 8 + 5 - rb.X, baseY - rb.Y);
        a.Transform(&ma); b.Transform(&mb); SolidBrush wh(kWhite), orr(kOrange); g.FillPath(&wh, &a); g.FillPath(&orr, &b);
        RectF r; b.GetBounds(&r); GraphicsPath t; teeth(t, r.X - 2, baseY + capA + 3, r.Width + 2, 9, 7); g.FillPath(&orr, &t);
    }

    void knobDraw(Graphics& g, float cx, float cy, float r, float v, bool bipolar, bool hot) {
        const float a0 = 135, sweep = 270; Pen track(Color(255, 34, 52, 110), r * .17f); g.DrawArc(&track, cx - r, cy - r, 2 * r, 2 * r, a0, sweep);
        const float from = bipolar ? .5f : 0; Pen val(kOrange, r * .17f);
        if (std::fabs(v - from) > .003f) g.DrawArc(&val, cx - r, cy - r, 2 * r, 2 * r, a0 + sweep * std::min(v, from), sweep * std::fabs(v - from));
        const float q = r * .76f;
        LinearGradientBrush rim(PointF(cx - q, cy - q - 1), PointF(cx + q, cy + q + 1), hot ? kWhite : kSteel, kSteelDark); g.FillEllipse(&rim, cx - q, cy - q, 2 * q, 2 * q);
        const float c = q * .84f; LinearGradientBrush cap(PointF(cx, cy - c - 1), PointF(cx, cy + c + 1), Color(255, 30, 52, 122), Color(255, 10, 22, 66)); g.FillEllipse(&cap, cx - c, cy - c, 2 * c, 2 * c);
        const float an = (a0 + sweep * v) * 3.14159265f / 180, co = std::cos(an), si = std::sin(an); // wedge pointer, sharp end outwards
        PointF w[3] = {PointF(cx + co * q * .97f, cy + si * q * .97f), PointF(cx + co * q * .28f - si * r * .12f, cy + si * q * .28f + co * r * .12f), PointF(cx + co * q * .28f + si * r * .12f, cy + si * q * .28f - co * r * .12f)};
        SolidBrush wb(kWhite); g.FillPolygon(&wb, w, 3);
    }
    Box selectBox(const Ctl& c) const { return c.b.h < 30 ? c.b : Box{c.b.x + (c.b.w < 60 ? 1 : 8), c.b.y + (c.b.h > 70 ? 14 : 12), c.b.w - (c.b.w < 60 ? 3 : 16), 24}; }
    void selector(Graphics& g, const Ctl& c, bool hot) {
        char t[40]; formatValue(c.p, shown[c.p], t, sizeof t); const Box b = selectBox(c); const bool narrow = b.w < 70;
        SolidBrush f(hot ? Color(255, 34, 70, 180) : Color(255, 18, 42, 120)); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(Color(150, 150, 178, 240), 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, wide(t), narrow ? b : Box{b.x + 9, b.y, b.w - 24, b.h}, 13, kWhite, narrow ? StringAlignmentCenter : StringAlignmentNear);
        if (!narrow) { PointF v[3] = {PointF(b.x + b.w - 15, b.y + 10), PointF(b.x + b.w - 7, b.y + 10), PointF(b.x + b.w - 11, b.y + 15)}; SolidBrush ob(kOrange); g.FillPolygon(&ob, v, 3); }
    }
    void control(Graphics& g, int i) {
        const Ctl& c = ctls[i]; const float v = shown[c.p]; const bool hot = drag == i || hover == i; const Box& b = c.b;
        char t[40]; formatValue(c.p, v, t, sizeof t);
        const std::wstring label = hot && c.t != Select ? wide(t) : wide(kParams[c.p].label); const Color lc = hot ? kWhite : kIce;
        const bool bip = kParams[c.p].kind == Kind::Bipolar || c.p == O2Semi || c.p == O2Fine || c.p == PEnv || c.p == MShift;
        if (c.t == Select) { selector(g, c, hot); if (b.h > 30) text(g, label, {b.x, b.y + b.h - 20, b.w, 18}, 13, lc); }
        else if (c.t == Big) { knobDraw(g, b.x + b.w / 2, b.y + 50, 42, v, false, hot); text(g, label, {b.x, b.y + b.h - 22, b.w, 20}, 15, lc); }
        else if (c.t == Knob) { const float r = b.w < 60 ? 18.f : 20.f; knobDraw(g, b.x + b.w / 2, b.y + b.h - 22 - r, r, v, bip, hot); text(g, label, {b.x - 4, b.y + b.h - 20, b.w + 8, 18}, 13, lc); }
        else {
            const float cx = b.x + b.w / 2, top = b.y + 10, len = 104; SolidBrush tr(Color(255, 34, 52, 110)), on(kOrange); g.FillRectangle(&tr, cx - 2.5f, top, 5.f, len); const float y = top + len * (1 - v); g.FillRectangle(&on, cx - 2.5f, y, 5.f, top + len - y);
            PointF w[5] = {PointF(cx - 13, y - 7), PointF(cx + 8, y - 7), PointF(cx + 15, y), PointF(cx + 8, y + 7), PointF(cx - 13, y + 7)}; // cap with a ground edge
            LinearGradientBrush cap(PointF(0, y - 8), PointF(0, y + 8), hot ? kWhite : kSteel, kSteelDark); g.FillPolygon(&cap, w, 5); Pen l(kNight, 1.6f); g.DrawLine(&l, cx - 10, y, cx + 7, y);
            text(g, label, {b.x - 4, b.y + b.h - 20, b.w + 8, 18}, hot ? 12.f : 14.f, lc);
        }
    }
    void curve(Graphics& g, const Wave& w, const Box& b, float thick) {
        std::vector<PointF> v; const int step = b.w < 300 ? 4 : 1;
        for (int i = 0; i < kPoints; i += step) v.push_back(PointF(b.x + b.w * (i + .5f) / kPoints, b.y + b.h * (.5f - .5f * w[i] * .94f)));
        std::vector<PointF> f = v; f.push_back(PointF(b.x + b.w, b.y + b.h / 2)); f.push_back(PointF(b.x, b.y + b.h / 2));
        SolidBrush fb(Color(50, 245, 126, 32)); g.FillPolygon(&fb, f.data(), (int)f.size()); Pen p(kOrange, thick); p.SetLineJoin(LineJoinRound); g.DrawLines(&p, v.data(), (int)v.size());
    }
    void button(Graphics& g, int i, const wchar_t* t, bool on = false, bool enabled = true) {
        const Box& b = btn[i]; const bool hot = hover == 1000 + i && enabled;
        SolidBrush f(on ? kOrange : hot ? Color(255, 34, 70, 180) : Color(255, 18, 42, 120)); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(on ? kOrange : Color(130, 150, 178, 240), 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, t, b, 14, on ? kNight : enabled ? kWhite : Color(255, 96, 116, 170), StringAlignmentCenter, on ? FontStyleBold : FontStyleRegular);
    }
    void editor(Graphics& g) {
        GraphicsPath p; plate(p, ed, 22); SolidBrush f(Color(252, 7, 20, 66)); g.FillPath(&f, &p); Pen o(kSteel, 1.6f); g.DrawPath(&o, &p);
        button(g, BOsc1, L"OSC 1", editing == 0); button(g, BOsc2, L"OSC 2", editing == 1); button(g, BShape, L"Shape", !harm); button(g, BHarm, L"Harmonics", harm);
        button(g, BUndo, L"Undo", false, !undo[editing].empty()); button(g, BClose, L"Done");
        text(g, harm ? L"Drag across the bars to set each harmonic" : L"Drag to draw. Hold Shift for a straight line", {btn[BHarm].x + 120, btn[BHarm].y, 360, 28}, 14, kIce, StringAlignmentNear);
        text(g, L"Start from", {ed.x + 18, btn[BSine].y, 90, 28}, 14, kIce, StringAlignmentNear);
        static const wchar_t* n[] = {L"Sine", L"Triangle", L"Saw", L"Square", L"Pulse"}; for (int i = 0; i < 5; ++i) button(g, BSine + i, n[i]);
        button(g, BSmooth, L"Smooth"); button(g, BNorm, L"Normalise");
        SolidBrush w(Color(255, 4, 11, 38)); g.FillRectangle(&w, plot.x, plot.y, plot.w, plot.h); Pen grid(Color(60, 120, 150, 230), 1);
        if (!harm) {
            for (int i = 1; i < 8; ++i) g.DrawLine(&grid, plot.x + plot.w * i / 8, plot.y, plot.x + plot.w * i / 8, plot.y + plot.h);
            for (int i = 1; i < 4; ++i) g.DrawLine(&grid, plot.x, plot.y + plot.h * i / 4, plot.x + plot.w, plot.y + plot.h * i / 4);
            // full height here, so the line sits exactly under the cursor
            std::vector<PointF> v; for (int i = 0; i < kPoints; ++i) v.push_back(PointF(plot.x + plot.w * (i + .5f) / kPoints, plot.y + plot.h * (.5f - .5f * wave[i])));
            auto fl = v; fl.push_back(PointF(plot.x + plot.w, plot.y + plot.h / 2)); fl.push_back(PointF(plot.x, plot.y + plot.h / 2)); SolidBrush fb(Color(46, 245, 126, 32)); g.FillPolygon(&fb, fl.data(), (int)fl.size());
            Pen pn(kOrange, 2.4f); pn.SetLineJoin(LineJoinRound); g.DrawLines(&pn, v.data(), (int)v.size());
        } else {
            const float bw = plot.w / kBars; SolidBrush br(kOrange), slot(Color(255, 12, 26, 78));
            for (int k = 0; k < kBars; ++k) { const float a = std::min(1.f, std::sqrt((float)std::abs(spec[k + 1]) / 1.28f)), h = a * (plot.h - 22); g.FillRectangle(&slot, plot.x + bw * k + 3, plot.y, bw - 6, plot.h); g.FillRectangle(&br, plot.x + bw * k + 3, plot.y + plot.h - h, bw - 6, h); if (k < 9 || k % 4 == 3) text(g, std::to_wstring(k + 1), {plot.x + bw * k, plot.y + 2, bw, 16}, 11, kIce); }
        }
    }
    void paint(HDC dc) {
        changed(); const int w = px(W), h = px(H);
        auto setup = [&](Graphics& g) { g.SetSmoothingMode(SmoothingModeAntiAlias); g.SetPixelOffsetMode(PixelOffsetModeHalf); g.SetTextRenderingHint(TextRenderingHintAntiAlias); g.ScaleTransform(scale, scale); };
        if (!back) { back.reset(new Bitmap(w, h, PixelFormat32bppPARGB)); canvas.reset(new Bitmap(w, h, PixelFormat32bppPARGB)); Graphics g(back.get()); setup(g); background(g); }
        {
            Graphics g(canvas.get()); g.DrawImage(back.get(), 0, 0, w, h); setup(g);
            for (auto& s : secs) { // title with a lamp-coloured tooth in front
                const bool lit = s.lamp < 0 || shown[s.lamp] > 0; SolidBrush b(lit ? kOrange : kSteelDark); PointF v[3] = {PointF(s.b.x + 9, s.b.y + 10), PointF(s.b.x + 18, s.b.y + 10), PointF(s.b.x + 16, s.b.y + 21)}; g.FillPolygon(&b, v, 3);
                text(g, wide(s.title), {s.b.x + 24, s.b.y + 5, s.b.w - 30, 20}, 15, lit ? kWhite : kIce, StringAlignmentNear, FontStyleBold);
            }
            for (int o = 0; o < 2; ++o) { const Box& b = waveBox[o]; curve(g, builtIn(ins.synth, o), {b.x + 6, b.y + 6, b.w - 12, b.h - 12}, 2); const bool hot = hover == 1000 + BEdit1 + o; Pen p(hot ? kOrange : Color(120, 150, 178, 240), 1); g.DrawRectangle(&p, b.x, b.y, b.w, b.h); text(g, L"Edit wave", {b.x + b.w - 70, b.y - 21, 70, 18}, 13, hot ? kOrange : kIce, StringAlignmentFar); }
            for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == VMain) control(g, (int)i);
            button(g, BPrev, L"\x2039"); button(g, BNext, L"\x203A"); { const int n = presetIndex(); std::wstring t = wide(ins.name); if (n) t = wide(kCategories[kPresets[n].category]) + L"  /  " + t; button(g, BName, t.c_str()); }
            button(g, BSeq, shown[SeqOn] > .5f ? L"Sequencer on" : L"Sequencer", shown[SeqOn] > .5f); button(g, BMorph, shown[MMode] > .25f ? L"Morph on" : L"Morph", shown[MMode] > .25f);
            button(g, BMulti, ins.synth.isMulticore() ? L"Multicore on" : L"Multicore off", ins.synth.isMulticore()); wchar_t s[16]; swprintf(s, 16, L"%d %%", px(100)); button(g, BSize, s);
            if (editing == VSeq) sequencer(g); else if (editing == VMorph) morph(g); else if (waveOpen()) editor(g);
        }
        Graphics out(dc); out.DrawImage(canvas.get(), 0, 0, w, h);
    }

    static constexpr int kBars = 32;
    PanelHost& host; Instrument& ins; HWND hwnd = nullptr; ULONG_PTR gdi = 0;
    std::unique_ptr<FontFamily> family; const wchar_t* fontName = L""; std::unique_ptr<Bitmap> back, canvas;
    std::vector<Ctl> ctls; std::vector<Section> secs; Box btn[BCount] = {}, waveBox[2] = {};
    const Box ed{14, 92, 1092, 376}, plot{32, 144, 1056, 270}, grid{72, 140, 1016, kPitchH + kVelH + 2 * kRowH}, map{76, 144, 1012, 212};
    float shown[NumParams] = {}; int rev = -1, hover = -1, drag = -1, editing = -1; float dragV = 0, lastX = 0, lastY = 0, anchorX = 0, anchorY = 0;
    int row = 0; bool flag = false, tracking = false, drawing = false, harm = false;
    std::vector<float> source; double sourceRate = 44100; float sourceAt = 0; std::string sourceName;
    std::unique_ptr<Bitmap> heat; std::wstring note; float lastPos = 0;
    HWAVEIN wave_in = nullptr; WAVEHDR head{}; std::vector<int16_t> take; DWORD started = 0;
    Wave wave{}, base{}; std::vector<std::complex<double>> spec = std::vector<std::complex<double>>(kPoints / 2); std::vector<Wave> undo[2];
};

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCCREATE) SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* p = (PanelImpl*)GetWindowLongPtrW(w, GWLP_USERDATA);
    return p && p->window() == w ? p->message(m, wp, lp) : DefWindowProcW(w, m, wp, lp);
}
Panel* Panel::create(HWND parent, PanelHost& host) { return new PanelImpl(parent, host); }
void panelModuleInit(HINSTANCE i) { gInst = i; WNDCLASSW c{}; c.style = CS_DBLCLKS; c.lpfnWndProc = proc; c.hInstance = i; c.lpszClassName = kClass; RegisterClassW(&c); }
void panelModuleExit(HINSTANCE i) { UnregisterClassW(kClass, i); }
