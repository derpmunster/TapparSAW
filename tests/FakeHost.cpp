// Loads the plugin DLL the way FL does and drives its voices. Exit code 0 = all checks passed.
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "fp_plugclass.h"

static TFruityPlug* plug; static TVoiceHandle handles[16], extra[120]; static int kills = 0, changes = 0, locks = 0, menuParam = -1, menuItem = -1;
struct Host : TFruityPlugHost {
    intptr_t _stdcall Dispatcher(TPluginTag, intptr_t id, intptr_t index, intptr_t value) override { // offers the same kind of right-click menu as FL
        static TParamMenuEntry e[4] = {{(char*)"Edit events", 0}, {(char*)"-", 0}, {(char*)"Create automation clip", 0}, {(char*)"Link to controller...", 0}};
        if (id == FHD_GetParamMenuEntry) return value < 4 ? (intptr_t)&e[value] : 0;
        if (id == FHD_ParamMenu) { menuParam = (int)index; menuItem = (int)value; }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag, int, int) override { ++changes; }
    void _stdcall OnHint(TPluginTag, char*) override {}
    void _stdcall ComputeLRVol_Old(float&, float&, int, float) override {}
    void _stdcall Voice_Release(intptr_t) override {}
    void _stdcall Voice_Kill(intptr_t s, BOOL k) override { ++kills; TVoiceHandle& v = s >= 1000 ? extra[s - 1000] : handles[s]; if (k && v > 0) { plug->Voice_Kill(v); } v = -1; }
    int _stdcall Voice_ProcessEvent(intptr_t, intptr_t, intptr_t, intptr_t) override { return 0; }
    void _stdcall LockMix() override {} void _stdcall UnlockMix() override {}
    void _stdcall MIDIOut_Delayed(TPluginTag, intptr_t) override {} void _stdcall MIDIOut(TPluginTag, intptr_t) override {}
    void _stdcall AddWave_32FM_32FS_Ramp(void*, void*, int, float, float, float&, float&) override {}
    void _stdcall AddWave_32FS_32FS_Ramp(void*, void*, int, float, float, float&, float&) override {}
    bool _stdcall LoadSample(TSampleHandle&, char*, PWaveFormatExtensible, int) override { return false; }
    void* _stdcall GetSampleData(TSampleHandle, int&) override { return nullptr; } void _stdcall CloseSample(TSampleHandle) override {}
    int _stdcall GetSongMixingTime() override { return 0; } double _stdcall GetSongMixingTime_A() override { return 0; } double _stdcall GetSongPlayingTime() override { return 0; }
    void _stdcall OnControllerChanged(TPluginTag, intptr_t, intptr_t) override {} void* _stdcall GetSendBuffer(intptr_t) override { return nullptr; }
    void _stdcall PlugMsg_Delayed(TPluginTag, intptr_t) override {} void _stdcall PlugMsg_Kill(TPluginTag, intptr_t) override {}
    void _stdcall GetSampleInfo(TSampleHandle, PSampleInfo) override {} void _stdcall DistWave_32FM(int, int, void*, int, float, float, float) override {}
    void* _stdcall GetMixBuffer(int) override { return nullptr; } void* _stdcall GetInsBuffer(TPluginTag, int) override { return nullptr; }
    bool _stdcall PromptEdit(int, int, char*, char*, int&) override { return false; } void _stdcall SuspendOutput() override {} void _stdcall ResumeOutput() override {}
    void _stdcall GetSampleRegion(TSampleHandle, int, PSampleRegion) override {}
    void _stdcall ComputeLRVol(float& l, float& r, float pan, float vol) override { l = vol * std::min(1.f, 1 - pan); r = vol * std::min(1.f, 1 + pan); }
    void _stdcall LockPlugin(TPluginTag) override {} void _stdcall UnlockPlugin(TPluginTag) override {}
    void _stdcall LockMix_Shared_Old() override { ++locks; } void _stdcall UnlockMix_Shared_Old() override { --locks; }
    void _stdcall GetInBuffer(TPluginTag, intptr_t, PIOBuffer) override {} void _stdcall GetOutBuffer(TPluginTag, intptr_t, PIOBuffer) override {}
    TOutVoiceHandle _stdcall TriggerOutputVoice(TVoiceParams*, intptr_t, intptr_t) override { return -1; } void _stdcall OutputVoice_Release(TOutVoiceHandle) override {}
    void _stdcall OutputVoice_Kill(TOutVoiceHandle) override {} int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, intptr_t, intptr_t, intptr_t) override { return 0; }
};
static std::vector<float> out;
static void render(int blocks, void (*each)(int) = nullptr) {
    for (int b = 0; b < blocks; ++b) { if (each) each(b); float buf[256][2] = {}; int n = 256; plug->Gen_Render((PWAV32FS)buf, n); for (auto& f : buf) out.push_back(f[0]); }
}
static double level(double hz, size_t from, size_t n) { double re = 0, im = 0; for (size_t i = 0; i < n; ++i) { double w = .5 - .5 * cos(2 * 3.14159265358979 * i / n), p = 2 * 3.14159265358979 * hz * i / 48000; re += out[from + i] * w * cos(p); im += out[from + i] * w * sin(p); } return 2 * hypot(re, im) / n; }
// Detuned saws beat against each other, so sum the energy around the pitch.
static double band(double hz, size_t from, size_t n) { double e = 0; for (double c = -18; c <= 18; c += 3) { double l = level(hz * exp2(c / 1200), from, n); e += l * l; } return sqrt(e); }
static TVoiceParams P[3]; static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
// cents is a note number x 100; FL hands plugins the distance from C5 (note 60)
static const float kC5 = 6000;
static void on(int i, float cents) { cents -= kC5; P[i] = {}; P[i].InitLevels = {0, .8f, cents, 0, 0}; P[i].FinalLevels = P[i].InitLevels; handles[i] = plug->TriggerVoice(&P[i], i); }

static void click(HWND w, int x, int y) { const LPARAM p = MAKELPARAM(x, y); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, p); SendMessageA(w, WM_LBUTTONUP, 0, p); }
static void dragTo(HWND w, std::vector<POINT> p) { SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(p[0].x, p[0].y)); for (auto& q : p) SendMessageA(w, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(q.x, q.y)); SendMessageA(w, WM_LBUTTONUP, 0, MAKELPARAM(p.back().x, p.back().y)); }
static void pump(int ms) { MSG m; DWORD t = GetTickCount(); do { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } Sleep(5); } while (GetTickCount() - t < (DWORD)ms); }
static void shot(HWND w, const char* dir, const char* name) { // saves a 24-bit BMP of the window
    if (!dir) return;
    pump(120); RECT r; GetClientRect(w, &r); HDC dc = GetDC(w), m = CreateCompatibleDC(dc); BITMAPINFO bi{}; bi.bmiHeader = {sizeof bi.bmiHeader, r.right, -r.bottom, 1, 24, BI_RGB, 0, 0, 0, 0, 0}; void* bits; HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); SelectObject(m, b); BitBlt(m, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
    const DWORD size = ((r.right * 3 + 3) & ~3) * r.bottom; BITMAPFILEHEADER h{0x4D42, 54 + size, 0, 0, 54}; char path[300]; snprintf(path, 300, "%s%s.bmp", dir, name); FILE* f = fopen(path, "wb"); fwrite(&h, 14, 1, f); fwrite(&bi.bmiHeader, 40, 1, f); fwrite(bits, size, 1, f); fclose(f); DeleteDC(m); DeleteObject(b); ReleaseDC(w, dc);
}
static int param(const char* n) { char b[256]; for (int i = 0; i < plug->Info->NumParams; ++i) { plug->GetName(FPN_Param, i, 0, b); if (!strcmp(b, n)) return i; } return -1; }
static int getp(int i) { return plug->ProcessParam(i, 0, REC_GetValue); }
static void setp(const char* n, float v) { plug->ProcessParam(param(n), (int)(v * 65536), REC_UpdateValue); }

int main(int argc, char** argv) {
    const char* dir = argc > 2 ? argv[2] : nullptr;
    if (argc > 3) { DWORD k = atoi(argv[3]); RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Skin", REG_DWORD, &k, 4); }
    HMODULE dll = LoadLibraryA(argv[1]); if (!dll) { printf("load failed %lu\n", GetLastError()); return 2; }
    auto make = (TFruityPlug * (_stdcall*)(TFruityPlugHost*, TPluginTag)) GetProcAddress(dll, "CreatePlugInstance");
    Host h{}; h.HostVersion = 26001007; plug = make(&h, 42);
    check(plug && plug->HostTag == 42 && !strcmp(plug->Info->LongName, "TapparSAW") && (plug->Info->Flags & FPF_NewVoiceParams), "plugin created");
    plug->Dispatcher(FPD_SetSampleRate, 0, 48000); float bpm = 120; int tv; memcpy(&tv, &bpm, 4); plug->ProcessEvent(FPE_Tempo, tv, 0);
    setp("Osc 1 Detune", 0); setp("Osc 1 Mix", 0); setp("Drift", 0); setp("Filter Cutoff", 1); setp("Filter Envelope", .5f);
    on(0, 6900); render(100); double a = level(440, 8000, 16384); printf("      440 Hz %.3f, next semitone %.4f\n", a, level(466.2, 8000, 16384)); check(a > .02 && a > 20 * level(466.2, 8000, 16384), "A4 plays at 440 Hz");
    render(100, [](int i) { P[0].FinalLevels.Pitch = 900 + 1200.f * std::min(1.f, i / 50.f); }); size_t end = out.size();
    check(level(880, end - 8192, 8192) > 20 * level(440, end - 8192, 8192), "FL slide lands an octave up");
    setp("Filter Cutoff", .5f); render(60); double dark = level(2640, out.size() - 8192, 8192); render(60, [](int) { P[0].FinalLevels.FCut = .8f; }); check(level(2640, out.size() - 8192, 8192) > 3 * dark, "Mod X opens the filter");
    plug->Voice_Release(handles[0]); render(300); check(kills == 1, "a released note is handed back to FL");
    for (int k = 0; k < 120; ++k) { static TVoiceParams q[120]; q[k] = {}; q[k].FinalLevels = {0, .2f, -1200.f + 40 * k, 0, 0}; extra[k] = plug->TriggerVoice(&q[k], 1000 + k); if (extra[k] < 0) { check(false, "voice refused"); break; } if (k % 8 == 0) render(1); }
    render(20); check(kills >= 1 + 120 - 48, "120 notes at once: oldest are replaced"); for (int k = 0; k < 120; ++k) if (extra[k] > 0) plug->Voice_Release(extra[k]); render(400);

    WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "H"; RegisterClassA(&wc);
    HWND w = CreateWindowA("H", "host", WS_POPUP | WS_VISIBLE, 0, 0, 1120, 672, 0, 0, 0, 0);
    plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); HWND e = plug->EditorHandle; check(e && IsWindow(e), "window opens"); shot(e, dir, "main");
    const int cut = param("Filter Cutoff"), before = getp(cut); dragTo(e, {{96, 400}, {96, 380}, {96, 340}}); check(getp(cut) > before + 5000 && changes > 0, "dragging a knob changes the sound and tells FL");
    SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(96, 400)); SendMessageA(e, WM_LBUTTONUP, 0, 0); 
    for (int i = 0; i < 20; ++i) click(e, 591, 36); shot(e, dir, "preset"); check(getp(param("Osc 1 Level")) >= 0 && changes > 20, "preset arrows work");
    click(e, 100, 170); std::vector<POINT> pts; for (int x = 40; x < 1080; x += 12) pts.push_back({x, (int)(279 - 100 * sin(x * .012) - 24 * sin(x * .05))}); dragTo(e, pts); shot(e, dir, "wave"); check(getp(param("Osc 1 Wave")) == 65536, "drawing switches the oscillator to the drawn wave");
    click(e, 380, 118); dragTo(e, {{48, 170}, {80, 230}, {115, 200}, {180, 320}, {280, 330}}); shot(e, dir, "harmonics"); click(e, 1038, 118);
    click(e, 870, 36); dragTo(e, {{105, 225}, {170, 200}, {235, 180}, {300, 225}, {360, 160}}); click(e, 230, 375); shot(e, dir, "sequencer"); check(getp(param("Sequencer")) == 65536, "sequencer switches on");
    { // pattern length: the marker above the steps, and everything else that works on a control
        const int ln = param("Sequencer Length"); auto steps = [&] { return (int)std::lround(getp(ln) * 15 / 65536.) + 1; }; auto at = [](int step) { return 72 + (int)(63.5 * step) - 30; }; const int c0 = changes;
        dragTo(e, {{1080, 144}, {900, 144}, {620, 144}, {at(7), 144}}); check(steps() == 7 && changes > c0, "dragging the marker shortens the pattern and tells FL"); shot(e, dir, "short");
        click(e, at(4), 144); check(steps() == 4, "clicking a step number ends the pattern there");
        POINT m{at(9), 144}; ClientToScreen(e, &m); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(m.x, m.y)); check(steps() == 5, "one notch of the wheel is one step");
        click(e, 710, 36); const int u1 = steps(); click(e, 710, 36); const int u2 = steps(); click(e, 710, 36); const int u3 = steps(); check(u1 == 4 && u2 == 7 && u3 == 16, "undo takes length changes back one by one"); click(e, 769, 36);
        dragTo(e, {{at(7), 144}, {-60, 144}}); const int lo = steps(); if (dir) shot(e, dir, "one"); dragTo(e, {{at(1), 144}, {3000, 400}}); check(lo == 1 && steps() == 16, "the length stays between 1 and 16 steps");
        SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, MAKELPARAM(at(3), 144)); if (HWND box = GetWindow(e, GW_CHILD)) { SetWindowTextA(box, "12"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); } char v[64]; plug->GetName(FPN_ParamValue, ln, getp(ln), v); check(!strcmp(v, "12 steps"), "a typed length is used");
        menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(at(5), 144)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(at(5), 144)); check(menuParam == ln && menuItem == 2, "the length can be automated from the marker");
    }
    click(e, 1038, 118);
    click(e, 971, 36); click(e, 225, 118); on(1, 5700); render(150); shot(e, dir, "morph"); check(getp(param("Morph Mode")) == 65536, "Morph switches to loop"); plug->Voice_Release(handles[1]); click(e, 1038, 118); shot(e, dir, "after");

    { // compressor page and the order of the effects
        auto name = [&](const char* p) { char v[64]; plug->GetName(FPN_ParamValue, param(p), getp(param(p)), v); return std::string(v); };
        click(e, 985, 522); shot(e, dir, "compoff"); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 70, 118); check(name("Comp Mix") == "100 %" && name("Comp Low Ratio") == "10.0:1", "a compressor style sets all bands");
        render(400); on(1, 5700); render(120); const int t0 = getp(param("Comp Mid Threshold")); dragTo(e, {{420, 315}, {420, 290}}); check(getp(param("Comp Mid Threshold")) > t0, "band knobs"); render(20); shot(e, dir, "comp"); click(e, 338, 157); size_t o = out.size(); render(60); double lows = 0; for (size_t i = o + 8000; i < out.size(); ++i) lows += fabs(out[i]); click(e, 338, 157); o = out.size(); render(60); double all = 0; for (size_t i = o + 8000; i < out.size(); ++i) all += fabs(out[i]); check(lows < all, "solo"); plug->Voice_Release(handles[1]); click(e, 1038, 118);
        const int ch0 = changes; dragTo(e, {{985, 492}, {900, 492}, {600, 492}, {300, 492}, {30, 492}}); shot(e, dir, "order"); menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(60, 492)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(60, 492)); check(menuParam == param("Comp Mix"), "dragging a title moves the effect to the front"); (void)ch0;
        IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); click(e, 710, 36); shot(e, dir, "unmoved"); menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(60, 492)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(60, 492)); check(menuParam == param("Distortion Mix"), "one undo puts it back");
        t->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(t, FALSE); pump(100); menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(60, 492)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(60, 492)); check(menuParam == param("Comp Mix"), "a project remembers the order"); t->Release();
        SendMessageA(e, WM_RBUTTONDOWN, 0, MAKELPARAM(5, 5)); dragTo(e, {{60, 492}, {1000, 492}}); menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(985, 492)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(985, 492)); check(menuParam == param("Comp Mix"), "and it can be dragged back to the end"); setp("Comp Mix", 0);
    }
    { // unison page
        auto name = [&](const char* p) { char v[64]; plug->GetName(FPN_ParamValue, param(p), getp(param(p)), v); return std::string(v); };
        const int v0 = getp(param("Osc 1 Voices")); dragTo(e, {{183, 214}, {183, 190}, {183, 150}}); check(getp(param("Osc 1 Voices")) > v0, "Voices knob on the main page");
        click(e, 248, 109); shot(e, dir, "unison"); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, MAKELPARAM(393, 260)); if (HWND box = GetWindow(e, GW_CHILD)) { SetWindowTextA(box, "9"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); } check(name("Osc 2 Voices") == "9 voices", "typing a voice count");
        dragTo(e, {{777, 260}, {777, 150}}); dragTo(e, {{777, 350}, {777, 240}}); dragTo(e, {{649, 350}, {649, 240}}); check(getp(param("Osc 3 Separation")) > 20000 && getp(param("Osc 3 Level")) > 20000, "oscillator 3 on the unison page"); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 1024, 164); printf("      stack: %s\n", name("Osc 1 Stack").c_str()); check(name("Osc 1 Stack") != "Unison", "choosing a chord stack");
        dragTo(e, {{412, 420}, {412, 250}}); check(name("Unison Phase Lock") == "100 %", "shared knobs"); shot(e, dir, "unison2"); click(e, 1038, 118);
        const int u = getp(param("Osc 2 Voices")); for (int k = 0; k < 9; ++k) click(e, 710, 36); check(getp(param("Osc 2 Voices")) != u, "undo covers unison");
    }
    { // right-click, pick "Create automation clip" with the keyboard, see what FL is asked to automate
        struct { int x, y; const char* p; const char* where; } t[] = {{96, 400, "Filter Cutoff", "knob"}, {520, 380, "Filter Decay", "slider"}, {96, 236, "Osc 1 Wave", "wave selector"}, {96, 170, "Osc 1 Wave", "wave display"}, {90, 320, "Filter Type", "filter selector"}, {870, 36, "Sequencer", "Sequencer button"}, {971, 36, "Morph Mode", "Morph button"}, {850, 494, "Reverb Mix", "effect title"}, {46, 552, "Distortion Type", "effect selector"}, {1075, 600, "Mono Lows", "mono lows"}, {940, 212, "Voice Mode", "voice mode"}, {433, 146, "Osc 2 Octave", "osc 2 octave"}, {900, 560, "Reverb Mix", "reverb mix"}, {1075, 540, "Master Volume", "volume"}};
        bool ok = true; for (auto& k : t) { menuParam = menuItem = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(k.x, k.y)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(k.x, k.y)); if (menuParam != param(k.p) || menuItem != 2) { ok = false; printf("      %s: got parameter %d item %d\n", k.where, menuParam, menuItem); } } check(ok, "right-click offers FL automation on knobs, sliders, selectors, buttons and titles");
        menuParam = -1; SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(1066, 36)); check(menuParam == -1, "no menu where nothing can be automated");
        const int v = plug->ProcessParam(cut, 20000, REC_UpdateValue | REC_FromMIDI | REC_UpdateControl); check(v == 20000 && std::abs(getp(cut) - 20000) < 2, "an automation clip moves the knob");
        float prev = 0, worst = 0; on(2, 4500); render(40); size_t o = out.size(); render(200, [](int i) { plug->ProcessParam(param("Filter Cutoff"), 10000 + (i & 1 ? 45000 : 0), REC_UpdateValue | REC_FromMIDI); }); for (size_t i = o; i < out.size(); ++i) { worst = std::max(worst, std::fabs(out[i] - prev)); prev = out[i]; } plug->Voice_Release(handles[2]); printf("      largest step under violent cutoff automation: %.2f\n", worst); check(worst < .8f, "fast automation does not crackle");
        char nm[256]; bool named = true; for (int i = 0; i < plug->Info->NumParams; ++i) { plug->GetName(FPN_Param, i, 0, nm); named &= nm[0] != 0; plug->GetName(FPN_ParamValue, i, 30000, nm); named &= nm[0] != 0; } check(named, "every parameter has a name and readable values in FL's event editor");
    }
    { // undo, redo, typed values, preset files
        const int c0 = getp(cut); dragTo(e, {{96, 400}, {96, 390}, {96, 430}}); const int c1 = getp(cut); click(e, 710, 36); const int c2 = getp(cut); click(e, 769, 36); check(c1 != c0 && std::abs(c2 - c0) < 2 && std::abs(getp(cut) - c1) < 2, "undo and redo a knob");
        char was[65], now[65]; const int dt = param("Osc 1 Detune"), d0 = getp(dt); click(e, 591, 36); click(e, 710, 36); check(std::abs(getp(dt) - d0) < 2, "one undo brings back the sound before a preset change"); (void)was; (void)now;
        SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, MAKELPARAM(96, 400)); HWND box = GetWindow(e, GW_CHILD); check(box != nullptr, "Ctrl+click opens a value box"); if (box) { SetWindowTextA(box, "1.5 kHz"); shot(e, dir, "typing"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); char v[64]; plug->GetName(FPN_ParamValue, cut, getp(cut), v); check(!strcmp(v, "1.50 kHz") && !GetWindow(e, GW_CHILD), "a typed value is used"); }
        IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); const char* raw = (const char*)GlobalLock(hg); int n; memcpy(&n, raw, 4); const wchar_t* file = L"C:\\\u00c4\u00e4ni testi.tapparsaw"; HANDLE f = CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD w2; WriteFile(f, raw + 4, n, &w2, nullptr); CloseHandle(f); GlobalUnlock(hg); t->Release();
        setp("Filter Cutoff", .9f); const size_t bytes = sizeof(DROPFILES) + (wcslen(file) + 2) * 2; HGLOBAL dh = GlobalAlloc(GHND, bytes); auto* df = (DROPFILES*)GlobalLock(dh); df->pFiles = sizeof(DROPFILES); df->fWide = TRUE; wcscpy((wchar_t*)(df + 1), file); GlobalUnlock(dh); SendMessageA(e, WM_DROPFILES, (WPARAM)dh, 0); char v[64]; plug->GetName(FPN_ParamValue, cut, getp(cut), v); check(!strcmp(v, "1.50 kHz"), "dropping a preset file loads it, umlauts included"); shot(e, dir, "ownpreset");
    }
    IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); plug->SaveRestoreState(s, TRUE); std::vector<int> was; for (int i = 0; i < plug->Info->NumParams; ++i) was.push_back(getp(i));
    TFruityPlug* second = make(&h, 43); s->Seek({}, STREAM_SEEK_SET, nullptr); second->SaveRestoreState(s, FALSE); bool same = true; for (int i = 0; i < plug->Info->NumParams; ++i) same &= second->ProcessParam(i, 0, REC_GetValue) == was[i]; check(same, "project save and reload keeps every setting"); s->Release(); second->DestroyObject();
    plug->Dispatcher(FPD_ShowEditor, 0, 0); check(!plug->EditorHandle && !IsWindow(e), "window closes"); 
    for (int i = 0; i < 30; ++i) { plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); pump(5); RedrawWindow(plug->EditorHandle, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); plug->Dispatcher(FPD_ShowEditor, 0, 0); } check(true, "window survives 30 reopenings");
    { // two channels: closing one window, or removing its channel, must not disturb the other
        TFruityPlug* other = make(&h, 44);
        for (int i = 0; i < 10; ++i) { plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); other->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); (i & 1 ? plug : other)->Dispatcher(FPD_ShowEditor, 0, 0); auto* left = i & 1 ? other : plug; RedrawWindow(left->EditorHandle, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); left->Dispatcher(FPD_ShowEditor, 0, 0); }
        other->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); other->DestroyObject(); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); RedrawWindow(plug->EditorHandle, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); plug->Dispatcher(FPD_ShowEditor, 0, 0); check(true, "two channels open and close their windows independently");
    }
    
    bool fin = true; float pk = 0; for (float x : out) { fin &= std::isfinite(x); pk = std::max(pk, std::fabs(x)); } check(fin && pk <= 2.01f, "output stays finite and limited");
    plug->DestroyObject(); check(locks == 0, "shared mix lock always released"); FreeLibrary(dll); printf("%d failed\n", bad); return bad;
}
