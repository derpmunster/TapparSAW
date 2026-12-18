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
#include <shlobj.h>
#include "Hints.h"

using namespace engine;
using namespace Gdiplus;

float Panel::scale = 0;
static HINSTANCE gInst;
static const wchar_t* kClass = L"TapparSAWPanel";

// palette
static const Color kNight(255, 6, 17, 56), kNavy(255, 12, 37, 118), kBlue(255, 26, 62, 168), kIce(255, 150, 178, 240),
    kWhite(255, 255, 255, 255), kOrange(255, 245, 126, 32), kEmber(255, 190, 84, 10), kSteel(255, 196, 208, 228), kSteelDark(255, 92, 108, 142);

static std::wstring wide(const char* s) { wchar_t t[256]; return MultiByteToWideChar(CP_UTF8, 0, s, -1, t, 256) > 0 ? t : L""; }

struct Box { float x, y, w, h; bool has(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };

class PanelImpl : public Panel {
    enum Type { Knob, Big, Slider, Select };
    struct Ctl { int p; Type t; Box b; int view = -1; }; // view: -1 main panel, else the overlay it belongs to
    enum View { VMain = -1, VOsc1, VOsc2, VSeq, VMorph };
    struct Section { const char* title; Box b; int lamp; }; // lamp: mix parameter that lights the title, or -1
    enum Btn { BPrev, BName, BNext, BSave, BUndoAll, BRedo, BSeq, BMorph, BSettings, BEdit1, BEdit2, // main
               BOsc1, BOsc2, BShape, BHarm, BSine, BTri, BSaw, BSquare, BPulse, BSmooth, BNorm, BUndo, BClose,
               BRun, BSeqClear, BMOff, BMStab, BMLoop, BLibrary, BLoad, BRecord, BEarlier, BLater, BCount };

public:
    PanelImpl(HWND parent, PanelHost& h) : host(h), ins(h.instrument()) {
        GdiplusStartupInput in; GdiplusStartup(&gdi, &in, nullptr);
        if (scale <= 0) scale = firstScale();
        hints = setting(L"Hints", 1) != 0; pickFont(); layout();
        hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, kClass, L"", WS_CHILD | WS_VISIBLE, 0, 0, px(W), px(H), parent, nullptr, gInst, this);
        SetTimer(hwnd, 1, 33, nullptr);
    }
    ~PanelImpl() override { back.reset(); canvas.reset(); heat.reset(); family.reset(); GdiplusShutdown(gdi); }
    HWND window() const override { return hwnd; }
    void destroy() override { stopRecording(false); endTyping(false); HWND w = hwnd; SetWindowLongPtrW(w, GWLP_USERDATA, 0); DestroyWindow(w); delete this; }

    LRESULT message(UINT m, WPARAM wp, LPARAM lp) {
        const float x = GET_X_LPARAM(lp) / scale, y = GET_Y_LPARAM(lp) / scale;
        switch (m) {
            case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps); paint(dc); EndPaint(hwnd, &ps); return 0; }
            case WM_ERASEBKGND: return 1;
            case WM_TIMER: if (changed()) InvalidateRect(hwnd, nullptr, FALSE); return 0;
            case WM_APP: endTyping(wp != 0); return 0;
            case WM_LBUTTONDOWN: if (wp & MK_CONTROL) { typeValue(x, y); return 0; } endTyping(false); down(x, y, wp & MK_SHIFT); return 0;
            case WM_LBUTTONDBLCLK: if (!dbl(x, y)) down(x, y, wp & MK_SHIFT); return 0;
            case WM_MOUSEMOVE: move(x, y, wp & MK_SHIFT); return 0;
            case WM_LBUTTONUP: up(); return 0;
            case MM_WIM_DATA: if (wave_in) stopRecording(true); return 0; // 12 seconds are full
            case WM_DROPFILES: { wchar_t f[1024]; if (DragQueryFileW((HDROP)wp, 0, f, 1024)) { const wchar_t* e = wcsrchr(f, L'.'); if (e && !lstrcmpiW(e, L".tapparsaw")) openPreset(f); else loadFile(f); } DragFinish((HDROP)wp); return 0; }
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
        secs.push_back({"VOICE", {874, y1, 232, h1}, -1});
        knob(SubLevel, 916, y1 + 30); knob(NoiseLevel, 990, y1 + 30); knob(Drift, 1064, y1 + 30); knob(VMode, 916, y1 + 98, Select); knob(Glide, 990, y1 + 98); knob(VelFilter, 1064, y1 + 98);

        secs.push_back({"FILTER", {14, y2, 410, h2}, -1});
        ctls.push_back({FType, Select, {28, y2 + 36, 136, 24}});
        ctls.push_back({Cutoff, Big, {28, y2 + 66, 136, 122}});
        knob(Reso, 214, y2 + 38); knob(FDrive, 292, y2 + 38); knob(HiPass, 370, y2 + 38); knob(FEnv, 214, y2 + 116); knob(FKey, 292, y2 + 116); knob(PEnv, 370, y2 + 116);
        auto env = [&](const char* t, float x, int first) { secs.push_back({t, {x, y2, 198, h2}, -1}); for (int i = 0; i < 4; ++i) ctls.push_back({first + i, Slider, {x + 13 + 43.f * i, y2 + 34, 43, 152}}); };
        env("FILTER ENVELOPE", 434, FAtt); env("AMP ENVELOPE", 642, AAtt);
        secs.push_back({"LFO", {850, y2, 256, h2}, -1});
        ctls.push_back({LWave, Select, {868, y2 + 36, 100, 24}}); ctls.push_back({LSync, Select, {868, y2 + 68, 100, 24}});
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
        out = {x, y3, cell + 14, h3}; secs.push_back({"OUT", out, -1}); ctls.push_back({Volume, Knob, {x + 7, y3 + 42, cell, 64}}); ctls.push_back({BassMono, Select, {x + 7, y3 + 104, cell, 52}});

        btn[BPrev] = {290, 20, 26, 32}; btn[BName] = {318, 20, 258, 32}; btn[BNext] = {578, 20, 26, 32}; btn[BSave] = {610, 20, 56, 32};
        btn[BUndoAll] = {682, 20, 56, 32}; btn[BRedo] = {741, 20, 56, 32}; btn[BSeq] = {813, 20, 114, 32}; btn[BMorph] = {931, 20, 80, 32}; btn[BSettings] = {1027, 20, 79, 32};
        btn[BEdit1] = waveBox[0]; btn[BEdit2] = waveBox[1];
        const float ey = ed.y + 12;
        btn[BOsc1] = {ed.x + 18, ey, 74, 28}; btn[BOsc2] = {ed.x + 94, ey, 74, 28};
        btn[BShape] = {ed.x + 196, ey, 84, 28}; btn[BHarm] = {ed.x + 282, ey, 100, 28};
        btn[BUndo] = {ed.x + 884, ey, 84, 28}; btn[BClose] = {ed.x + 974, ey, 100, 28};
        const float by = ed.y + ed.h - 40; float bx = ed.x + 112;
        for (int b = BSine; b <= BPulse; ++b) { btn[b] = {bx, by, 78, 28}; bx += 82; }
        btn[BRun] = {ed.x + 18, ey, 90, 28}; btn[BSeqClear] = {ed.x + 884, ey, 84, 28};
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
        if (b <= BSettings) return true;
        switch (editing) { case VMain: return b <= BEdit2; case VSeq: return b == BClose || b == BRun || b == BSeqClear; case VMorph: return b == BClose || (b >= BMOff && (b < BEarlier || longSource())); default: return b >= BOsc1 && b <= BClose; }
    }
    bool waveOpen() const { return editing == VOsc1 || editing == VOsc2; }
    int buttonAt(float x, float y) const { for (int b = 0; b < BCount; ++b) if (visible(b) && btn[b].has(x, y)) return b; return -1; }
    int ctlAt(float x, float y) const { const int view = editing >= 0 && ed.has(x, y) ? editing : VMain; for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == view && ctls[i].b.has(x, y)) return (int)i; return -1; }

    bool changed() {
        bool c = false;
        for (int i = 0; i < NumParams; ++i) { const float v = ins.synth.get(i); if (v != shown[i]) { shown[i] = v; c = true; } }
        if (ins.revision != rev) { rev = ins.revision; c = true; heat.reset(); if (waveOpen()) { wave = ins.synth.waves[editing].get(); spectrumOf(); } }
        if (editing == VMorph && (wave_in || (shown[MMode] > .25f && ins.synth.morphPosition() != lastPos))) { lastPos = ins.synth.morphPosition(); c = true; }
        for (int k = 0; k < 2; ++k) { const float now = std::max(ins.synth.takePeak(k), meter[k] * .86f), v = now < .002f ? 0 : now; if (std::fabs(v - meter[k]) > .004f || (v == 0) != (meter[k] == 0)) c = true; meter[k] = v; }
        return c;
    }

    // ---------- mouse ----------
    void setParam(int p, float n) { host.edit(p, std::clamp(n, 0.f, 1.f)); dirty(); }
    void bare(int p, float n) { host.beginEdit(p); setParam(p, n); host.endEdit(p); }
    void once(int p, float n) { // repeated nudges of one control count as a single step for Undo
        const DWORD t = GetTickCount(); if (lastOnce != p || t - lastTime > 900) snapshot();
        lastOnce = p; lastTime = t; bare(p, n);
    }

    void down(float x, float y, bool shift) {
        if (editing == VSeq && grid.has(x, y)) { snapshot(); SetCapture(hwnd); drawing = true; stepDown(x, y); return; }
        if (waveOpen() && plot.has(x, y)) { snapshot(); SetCapture(hwnd); drawing = true; lastX = x; lastY = y; anchorX = x; anchorY = y; base = wave; draw(x, y, shift); return; }
        const int b = buttonAt(x, y);
        if (b >= 0) { press(b); return; }
        const int c = ctlAt(x, y);
        if (c < 0) return;
        if (ctls[c].t == Select) { choose(c); return; }
        drag = c; dragV = ins.synth.get(ctls[c].p); lastX = x; lastY = y;
        snapshot(); SetCapture(hwnd); host.beginEdit(ctls[c].p); dirty();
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
            case BSettings: return -1;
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
        i = (i + kNumPresets) % kNumPresets; snapshot();
        ins.loadPresetExtras(i);
        // through the host, so automation recording and undo see it
        applyPreset(i, [&](int p, float v) { if (v != ins.synth.get(p)) bare(p, v); });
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
        const auto own = ownPresets(); HMENU mine = CreatePopupMenu(); // the user's files
        for (size_t i = 0; i < own.size(); ++i) { const std::string n = stem(own[i], 200); AppendMenuW(mine, MF_STRING | (!now && n == ins.name ? MF_CHECKED : 0) | (i && i % 32 == 0 ? MF_MENUBARBREAK : 0), 2000 + i, wide(n.c_str()).c_str()); }
        if (own.empty()) AppendMenuW(mine, MF_STRING | MF_GRAYED, 0, L"Use Save to add one");
        AppendMenuW(root, MF_SEPARATOR, 0, nullptr); AppendMenuW(root, MF_POPUP, (UINT_PTR)mine, L"My presets");
        const int r = popup(root, btn[BName]); if (r >= 2000 && (size_t)(r - 2000) < own.size()) openPreset(presetFolder() + L"\\" + own[r - 2000]); else if (r > 0) preset(r - 1);
    }
    int popup(HMENU m, const Box& b) { POINT p{px(b.x), px(b.y + b.h)}; ClientToScreen(hwnd, &p); const int r = TrackPopupMenu(m, TPM_RETURNCMD, p.x, p.y, 0, hwnd, nullptr); DestroyMenu(m); return r; }
    void overlay(Graphics& g) { GraphicsPath p; plate(p, ed, 22); SolidBrush f(Color(252, 7, 20, 66)); g.FillPath(&f, &p); Pen o(kSteel, 1.6f); g.DrawPath(&o, &p); button(g, BClose, L"Done"); for (size_t i = 0; i < ctls.size(); ++i) if (ctls[i].view == editing) control(g, (int)i); }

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
        host.stateChanged(); dirty(); return true;
    }
    static std::wstring presetFolder() {
        wchar_t p[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, p); std::wstring d = std::wstring(p) + L"\\TapparSAW"; CreateDirectoryW(d.c_str(), nullptr); d += L"\\Presets"; CreateDirectoryW(d.c_str(), nullptr); return d;
    }
    static std::vector<std::wstring> ownPresets() {
        std::vector<std::wstring> v; WIN32_FIND_DATAW f; HANDLE h = FindFirstFileW((presetFolder() + L"\\*.tapparsaw").c_str(), &f);
        if (h != INVALID_HANDLE_VALUE) { do v.push_back(f.cFileName); while (v.size() < 1000 && FindNextFileW(h, &f)); FindClose(h); }
        std::sort(v.begin(), v.end(), [](auto& a, auto& b) { return lstrcmpiW(a.c_str(), b.c_str()) < 0; }); return v;
    }
    static std::string stem(const std::wstring& path, size_t max) {
        size_t a = path.find_last_of(L"\\/"); a = a == std::wstring::npos ? 0 : a + 1; size_t b = path.find_last_of(L'.'); if (b == std::wstring::npos || b < a) b = path.size();
        std::wstring n = path.substr(a, b - a); char t[256];
        for (;;) { const int k = WideCharToMultiByte(CP_UTF8, 0, n.c_str(), -1, t, sizeof t, nullptr, nullptr); if (k > 0 && (size_t)k <= max) return t; if (n.empty()) return ""; n.pop_back(); }
    }
    void savePreset() {
        wchar_t file[1024]; const std::wstring dir = presetFolder(); std::wstring n = wide(ins.name); for (wchar_t& c : n) if (wcschr(L"\\/:*?\"<>|", c)) c = L' '; lstrcpynW(file, n.c_str(), 1024);
        OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = hwnd; o.lpstrFile = file; o.nMaxFile = 1024; o.lpstrInitialDir = dir.c_str(); o.lpstrFilter = L"TapparSAW preset\0*.tapparsaw\0"; o.lpstrDefExt = L"tapparsaw"; o.lpstrTitle = L"Save preset"; o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
        if (GetSaveFileNameW(&o)) writePreset(file);
    }
    bool writePreset(const wchar_t* file) {
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str()); const auto d = ins.save(); DWORD w = 0;
        HANDLE h = CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); const bool ok = h != INVALID_HANDLE_VALUE && WriteFile(h, d.data(), (DWORD)d.size(), &w, nullptr) && w == d.size(); if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        if (!ok) MessageBoxW(hwnd, L"The preset could not be saved there. Try another folder.", L"TapparSAW", MB_ICONWARNING);
        host.stateChanged(); dirty(); return ok;
    }
    void openPreset(const std::wstring& file) {
        HANDLE h = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); std::vector<uint8_t> d(1 << 20); DWORD n = 0; if (h != INVALID_HANDLE_VALUE) { if (!ReadFile(h, d.data(), (DWORD)d.size(), &n, nullptr)) n = 0; CloseHandle(h); } d.resize(n);
        snapshot(); if (!apply(d)) { past.pop_back(); MessageBoxW(hwnd, L"That file is not a TapparSAW preset.", L"TapparSAW", MB_ICONWARNING); return; }
        std::snprintf(ins.name, sizeof ins.name, "%s", stem(file, sizeof ins.name).c_str()); dirty();
    }

    // ---------- settings, remembered for every window ----------
    static DWORD setting(const wchar_t* n, DWORD def) { DWORD v = def, s = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", n, RRF_RT_REG_DWORD, nullptr, &v, &s); return v; }
    static void remember(const wchar_t* n, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", n, REG_DWORD, &v, sizeof v); }
    static float firstScale() { // follows the Windows display scale until the user picks a size
        UINT dpi = 96; if (auto f = (UINT(WINAPI*)())(void*)GetProcAddress(GetModuleHandleW(L"user32"), "GetDpiForSystem")) dpi = f();
        const DWORD pc = setting(L"Scale", dpi >= 192 ? 200 : dpi >= 144 ? 150 : dpi >= 120 ? 125 : 100); return std::clamp((float)pc, 100.f, 200.f) / 100;
    }
    void resize(int percent) { scale = percent / 100.f; remember(L"Scale", percent); back.reset(); canvas.reset(); SetWindowPos(hwnd, nullptr, 0, 0, px(W), px(H), SWP_NOMOVE | SWP_NOZORDER); host.resized(px(W), px(H)); }
    void settings() {
        HMENU m = CreatePopupMenu(), size = CreatePopupMenu(); static const int pc[] = {100, 125, 150, 175, 200}, st[] = {1, 2, 3, 4, 5, 7, 12, 24};
        for (int p : pc) AppendMenuW(size, MF_STRING | (px(100) == p ? MF_CHECKED : 0), p, (std::to_wstring(p) + L" %").c_str());
        AppendMenuW(m, MF_POPUP, (UINT_PTR)size, L"Window size");
        if (host.usesPitchWheel()) { HMENU bend = CreatePopupMenu(); const int now = (int)std::lround(toReal(BendRange, ins.synth.get(BendRange))); for (int s : st) AppendMenuW(bend, MF_STRING | (s == now ? MF_CHECKED : 0), 500 + s, (std::to_wstring(s) + (s == 1 ? L" semitone" : L" semitones")).c_str()); AppendMenuW(m, MF_POPUP, (UINT_PTR)bend, L"Pitch bend range"); }
        AppendMenuW(m, MF_STRING | (ins.synth.isMulticore() ? MF_CHECKED : 0), 1, L"Multicore"); AppendMenuW(m, MF_STRING | (hints ? MF_CHECKED : 0), 2, L"Show hints");
        AppendMenuW(m, MF_SEPARATOR, 0, nullptr); AppendMenuW(m, MF_STRING, 3, L"Open preset folder"); AppendMenuW(m, MF_STRING, 4, L"About TapparSAW");
        const int r = popup(m, btn[BSettings]);
        if (r >= 500) once(BendRange, toNorm(BendRange, (float)(r - 500))); else if (r >= 100) resize(r);
        else if (r == 1) { host.setMulticore(!ins.synth.isMulticore()); host.stateChanged(); }
        else if (r == 2) { hints = !hints; remember(L"Hints", hints); }
        else if (r == 3) ShellExecuteW(hwnd, L"open", presetFolder().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        else if (r == 4) MessageBoxW(hwnd, L"TapparSAW 1.0\n\nA free super saw synth, MIT licence.\nNot affiliated with the Tappara hockey club, Image-Line or Steinberg.\n\nMorph sources: CC0 recordings by Versilian Studios.", L"About TapparSAW", MB_OK);
        dirty();
    }

    // ---------- typing a value (Ctrl+click) ----------
    static LRESULT CALLBACK boxProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
        auto old = (WNDPROC)GetPropW(w, L"old");
        if (m == WM_GETDLGCODE) return DLGC_WANTALLKEYS;
        if (m == WM_KEYDOWN && (wp == VK_RETURN || wp == VK_ESCAPE)) { PostMessageW(GetParent(w), WM_APP, wp == VK_RETURN, 0); return 0; }
        if (m == WM_CHAR && (wp == '\r' || wp == 27)) return 0;
        if (m == WM_KILLFOCUS) PostMessageW(GetParent(w), WM_APP, 0, 0);
        if (m == WM_NCDESTROY) RemovePropW(w, L"old");
        return CallWindowProcW(old, w, m, wp, lp);
    }
    void typeValue(float x, float y) {
        const int c = buttonAt(x, y) >= 0 ? -1 : ctlAt(x, y); if (c < 0 || ctls[c].t == Select) return;
        endTyping(false); typing = ctls[c].p; char t[64]; formatValue(typing, ins.synth.get(typing), t, sizeof t); const Box& b = ctls[c].b;
        box = CreateWindowExW(0, L"EDIT", wide(t).c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | ES_CENTER | ES_AUTOHSCROLL, px(b.x + b.w / 2 - 36), px(b.y + b.h - 22), px(72), px(22), hwnd, nullptr, gInst, nullptr);
        SetPropW(box, L"old", (HANDLE)SetWindowLongPtrW(box, GWLP_WNDPROC, (LONG_PTR)boxProc)); boxFont = CreateFontW(-px(13), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, L"Segoe UI"); SendMessageW(box, WM_SETFONT, (WPARAM)boxFont, 0); SendMessageW(box, EM_SETSEL, 0, -1); SetFocus(box);
    }
    void endTyping(bool keep) {
        if (!box) return;
        HWND w = box; box = nullptr; wchar_t t[64]; GetWindowTextW(w, t, 64); DestroyWindow(w); DeleteObject(boxFont); if (!keep) return;
        char a[64]; WideCharToMultiByte(CP_UTF8, 0, t, -1, a, sizeof a, nullptr, nullptr); a[63] = 0; float n; if (parseValue(typing, a, n)) once(typing, n); else MessageBeep(MB_ICONWARNING);
    }
    std::wstring hintText() const {
        static const struct { int b; const wchar_t* t; } k[] = {{BPrev, L"Previous preset"}, {BNext, L"Next preset"}, {BName, L"Browse presets by category, including your own"}, {BSave, L"Save this sound as your own preset"}, {BUndoAll, L"Undo the last change of any kind"}, {BRedo, L"Bring back what you undid"}, {BSeq, L"Open the 16-step sequencer"}, {BMorph, L"Colour the sound with the tone of a recording"}, {BSettings, L"Window size, multicore, hints and more"}, {BEdit1, L"Click to draw your own wave for oscillator 1"}, {BEdit2, L"Click to draw your own wave for oscillator 2"}, {BSmooth, L"Rounds off corners for a softer tone"}, {BNorm, L"Stretches the wave to full height"}, {BSeqClear, L"Sets every step back to the note you play"}, {BLibrary, L"Choose a built-in recording"}, {BLoad, L"Load a WAV or MP3"}, {BRecord, L"Record up to 12 seconds from your microphone"}, {BEarlier, L"Use an earlier part of the file"}, {BLater, L"Use a later part of the file"}};
        const int h = drag >= 0 ? drag : hover;
        if (h >= 1000) { for (auto& e : k) if (e.b == h - 1000) return e.t; return L""; }
        if (h >= 0) { char v[64]; const int p = ctls[h].p; formatValue(p, shown[p], v, sizeof v); return wide(kParams[p].id) + L": " + wide(v) + L".  " + kHints[p]; }
        return L"Drag to change. Shift for fine, double-click to reset, Ctrl+click to type a value, right-click to automate.";
    }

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
        overlay(g); const bool run = shown[SeqOn] > .5f; button(g, BRun, run ? L"On" : L"Off", run); button(g, BSeqClear, L"Clear");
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
        snapshot(); if (!keepSource) { source.clear(); source.shrink_to_fit(); }
        ins.synth.imprint.set(i); if (ins.synth.get(MMode) < .25f) bare(MMode, 1); heat.reset(); note.clear(); host.stateChanged(); dirty();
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
            case BSave: savePreset(); break;
            case BUndoAll: travel(past, future); break;
            case BRedo: travel(future, past); break;
            case BSettings: settings(); break;
            case BSeqClear: snapshot(); for (int i = 0; i < kSeqSteps; ++i) ins.synth.setStep(i, Step{}); host.stateChanged(); break;
            case BSeq: if (editing == VSeq) close(); else { close(); editing = VSeq; if (shown[SeqOn] < .5f) once(SeqOn, 1); } break;
            case BMorph: if (editing == VMorph) close(); else { close(); editing = VMorph; note.clear(); } break;
            case BRun: once(SeqOn, ins.synth.get(SeqOn) > .5f ? 0.f : 1.f); break;
            case BMOff: case BMStab: case BMLoop: once(MMode, (b - BMOff) / 2.f); break;
            case BLibrary: imprintMenu(); break;
            case BLoad: browse(); break;
            case BRecord: record(); break;
            case BEarlier: shiftSection(-1); break;
            case BLater: shiftSection(1); break;
            case BEdit1: case BEdit2: openEditor(b - BEdit1); break;
            case BOsc1: case BOsc2: openEditor(b - BOsc1); break;
            case BShape: harm = false; break;
            case BHarm: harm = true; spectrumOf(); break;
            case BClose: close(); break;
            case BUndo: travel(past, future); break;
            case BSmooth: { snapshot(); for (int k = 0; k < 4; ++k) { Wave w = wave; for (int i = 0; i < kPoints; ++i) wave[i] = .25f * w[(i + kPoints - 1) % kPoints] + .5f * w[i] + .25f * w[(i + 1) % kPoints]; } commit(); host.stateChanged(); break; }
            case BNorm: { snapshot(); float lo = 9, hi = -9; for (float v : wave) { lo = std::min(lo, v); hi = std::max(hi, v); } const float mid = (lo + hi) / 2, half = (hi - lo) / 2; if (half > 1e-4f) for (float& v : wave) v = (v - mid) / half; commit(); host.stateChanged(); break; }
            default: if (b >= BSine && b <= BPulse) { snapshot(); wave = makeShape((Shape)(b - BSine)); commit(); host.stateChanged(); }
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
        if (!slot.edited || toReal(osc ? O2Wave : O1Wave, ins.synth.get(osc ? O2Wave : O1Wave)) != (osc ? kDrawn2 : kDrawn1)) snapshot();
        if (!slot.edited) slot.set(builtIn(ins.synth, osc)); // first visit: start from the sound they hear
        const int p = osc ? O2Wave : O1Wave;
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
    Box selectBox(const Ctl& c) const { return c.b.h < 30 ? c.b : Box{c.b.x + (c.b.w < 60 ? 1 : 8), c.b.y + (c.b.h > 70 ? 14 : c.b.h < 60 ? 6 : 12), c.b.w - (c.b.w < 60 ? 3 : 16), 24}; }
    void selector(Graphics& g, const Ctl& c, bool hot) {
        char t[40]; formatValue(c.p, shown[c.p], t, sizeof t); const Box b = selectBox(c); const bool narrow = b.w < 70;
        SolidBrush f(hot ? Color(255, 34, 70, 180) : Color(255, 18, 42, 120)); g.FillRectangle(&f, b.x, b.y, b.w, b.h); Pen o(Color(150, 150, 178, 240), 1); g.DrawRectangle(&o, b.x, b.y, b.w, b.h);
        text(g, wide(t), narrow ? b : Box{b.x + 9, b.y, b.w - 24, b.h}, 13, kWhite, narrow ? StringAlignmentCenter : StringAlignmentNear);
        if (!narrow) { PointF v[3] = {PointF(b.x + b.w - 15, b.y + 10), PointF(b.x + b.w - 7, b.y + 10), PointF(b.x + b.w - 11, b.y + 15)}; SolidBrush ob(kOrange); g.FillPolygon(&ob, v, 3); }
    }
    void control(Graphics& g, int i) {
        const Ctl& c = ctls[i]; const float v = shown[c.p]; const bool hot = drag == i || hover == i; const Box& b = c.b;
        char t[40]; formatValue(c.p, v, t, sizeof t);
        const std::wstring label = c.p == LRate && shown[LSync] > 0 ? L"Synced" : hot && c.t != Select ? wide(t) : wide(kParams[c.p].label); const Color lc = hot ? kWhite : kIce;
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
        button(g, BUndo, L"Undo", false, !past.empty()); button(g, BClose, L"Done");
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
            button(g, BSave, L"Save"); button(g, BUndoAll, L"Undo", false, !past.empty()); button(g, BRedo, L"Redo", false, !future.empty()); button(g, BSettings, L"Settings");
            for (int k = 0; k < 2; ++k) { // level: full width is the limiter's threshold, orange once it works
                const float db = meter[k] > 0 ? 20 * std::log10(meter[k]) : -60, f = std::clamp((db + 48) / 48, 0.f, 1.f); const float x = out.x + 9, y = out.y + 29 + 7.f * k, w = out.w - 18; SolidBrush tr(Color(255, 34, 52, 110)), lv(meter[k] >= 1 ? kOrange : kIce); g.FillRectangle(&tr, x, y, w, 5.f); g.FillRectangle(&lv, x, y, w * f, 5.f);
            }
            if (hints) text(g, hintText(), {16, H - 23, W - 32, 20}, 13, kIce, StringAlignmentNear);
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
    std::vector<std::vector<uint8_t>> past, future; int lastOnce = -1; DWORD lastTime = 0;
    Box out{}; float meter[2] = {}; bool hints = true; HWND box = nullptr; HFONT boxFont = nullptr; int typing = 0;
    int row = 0; bool flag = false, tracking = false, drawing = false, harm = false;
    std::vector<float> source; double sourceRate = 44100; float sourceAt = 0; std::string sourceName;
    std::unique_ptr<Bitmap> heat; std::wstring note; float lastPos = 0;
    HWAVEIN wave_in = nullptr; WAVEHDR head{}; std::vector<int16_t> take; DWORD started = 0;
    Wave wave{}, base{}; std::vector<std::complex<double>> spec = std::vector<std::complex<double>>(kPoints / 2);
};

static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_NCCREATE) SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
    auto* p = (PanelImpl*)GetWindowLongPtrW(w, GWLP_USERDATA);
    return p && p->window() == w ? p->message(m, wp, lp) : DefWindowProcW(w, m, wp, lp);
}
Panel* Panel::create(HWND parent, PanelHost& host) { return new PanelImpl(parent, host); }
void panelModuleInit(HINSTANCE i) { gInst = i; WNDCLASSW c{}; c.style = CS_DBLCLKS; c.lpfnWndProc = proc; c.hInstance = i; c.lpszClassName = kClass; RegisterClassW(&c); }
void panelModuleExit(HINSTANCE i) { UnregisterClassW(kClass, i); }
