// Loads the plugin DLL the way FL does and drives its voices. Exit code 0 = all checks passed.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <shlobj.h>
#include <mmsystem.h>
#include <mmreg.h>
#include <psapi.h>
#include <dbghelp.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include "fp_plugclass.h"

static std::string said; /* what FL's hint bar shows */ static double songBeats = 0; static std::vector<TNoteParams> roll; // what a plugin has put into the piano roll
static TFruityPlug* plug; static TVoiceHandle handles[16], extra[120]; static int kills = 0, changes = 0, locks = 0, menuParam = -1, menuItem = -1;
struct Host : TFruityPlugHost { int fitted = 0; HWND grabs = nullptr; /* a host that takes the mouse for a moment while it does so */
    intptr_t _stdcall Dispatcher(TPluginTag, intptr_t id, intptr_t index, intptr_t value) override { // offers the same kind of right-click menu as FL
        if (id == FHD_EditorResized) { ++fitted; if (grabs) { SetCapture(grabs); ReleaseCapture(); } } // FL fits its own window to the plugin's
        static TParamMenuEntry e[4] = {{(char*)"Edit events", 0}, {(char*)"-", 0}, {(char*)"Cr\xC3\xA9" "er un clip d'automation", 0}, {(char*)"Mit Controller verkn\xFCpfen", 0}}; // an FL Studio in another language: in UTF-8, or in Windows' old letters
        if (id == FHD_GetParamMenuEntry) return value < 4 ? (intptr_t)&e[value] : 0;
        if (id == FHD_ParamMenu) { menuParam = (int)index; menuItem = (int)value; }
        if (id == FHD_GetMixingTime && index == 0) { ((TFPTime*)value)->t = songBeats; ((TFPTime*)value)->t2 = songBeats; }
        if (id == FHD_AddNotesToPR) { const auto* np = (const TNotesParams*)value; roll.assign(np->NoteParams, np->NoteParams + np->Count); }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag, int, int) override { ++changes; }
    void _stdcall OnHint(TPluginTag, char* t) override { said = t ? t : ""; }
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
static std::vector<float> out, outR;
static void render(int blocks, void (*each)(int) = nullptr) {
    for (int b = 0; b < blocks; ++b) { if (each) each(b); float buf[256][2] = {}; int n = 256; plug->Gen_Render((PWAV32FS)buf, n); for (auto& f : buf) { out.push_back(f[0]); outR.push_back(f[1]); } }
}
static double level(double hz, size_t from, size_t n) { double re = 0, im = 0; for (size_t i = 0; i < n; ++i) { double w = .5 - .5 * cos(2 * 3.14159265358979 * i / n), p = 2 * 3.14159265358979 * hz * i / 48000; re += out[from + i] * w * cos(p); im += out[from + i] * w * sin(p); } return 2 * hypot(re, im) / n; }
// Detuned saws beat against each other, so sum the energy around the pitch.
static double band(double hz, size_t from, size_t n) { double e = 0; for (double c = -18; c <= 18; c += 3) { double l = level(hz * exp2(c / 1200), from, n); e += l * l; } return sqrt(e); }
static TVoiceParams P[3]; static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
// cents is a note number x 100; FL hands plugins that number in InitLevels, and what sounds in FinalLevels as its distance from C5 (note 60)
static const float kC5 = 6000;
// FL hands over levels, never the velocity (0 to 128, usually 100): the note's own, and that times the channel's volume, .551 where its knob usually stands
static float flLevel(float velocity) { return (std::pow(11.f, velocity / 100) - 1) / 10; }
static void on(int i, float cents, float velocity = 100) { P[i] = {}; P[i].InitLevels = {0, flLevel(velocity), cents, 0, 0}; P[i].FinalLevels = {0, .551f * flLevel(velocity), cents - kC5, 0, 0}; handles[i] = plug->TriggerVoice(&P[i], i); }

static const int kCats = 8; // built-in preset categories (Voices since 1.10, Keys since 1.11)
static void rclick(HWND w, int x, int y) { const LPARAM p = MAKELPARAM(x, y); SendMessageA(w, WM_RBUTTONDOWN, MK_RBUTTON, p); SendMessageA(w, WM_RBUTTONUP, 0, p); }
static void click(HWND w, int x, int y) { const LPARAM p = MAKELPARAM(x, y); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, p); SendMessageA(w, WM_LBUTTONUP, 0, p); }
static POINT envelopePoint(int point, double decay, double sustain) { return point ? POINT{(LONG)std::lround(20 + 112 * decay), (LONG)std::lround(690 - 140 * sustain)} : POINT{20, 550}; } // on the tall Synth page, the filter's envelope with no attack: its top, or where the sustain begins
static void dragTo(HWND w, std::vector<POINT> p, int held = 0) { SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON | held, MAKELPARAM(p[0].x, p[0].y)); for (auto& q : p) SendMessageA(w, WM_MOUSEMOVE, MK_LBUTTON | held, MAKELPARAM(q.x, q.y)); SendMessageA(w, WM_LBUTTONUP, 0, MAKELPARAM(p.back().x, p.back().y)); }
static void ctrlClick(HWND w, int x, int y) { const LPARAM p = MAKELPARAM(x, y); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, p); SendMessageA(w, WM_LBUTTONUP, MK_CONTROL, p); }
static void pump(int ms) { MSG m; DWORD t = GetTickCount(); do { while (PeekMessageA(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageA(&m); } Sleep(5); } while (GetTickCount() - t < (DWORD)ms); }
static std::vector<uint32_t> grab(HWND w) { // what stands on the screen
    RECT r; GetClientRect(w, &r); HDC dc = GetDC(w), m = CreateCompatibleDC(dc); BITMAPINFO bi{}; bi.bmiHeader = {sizeof bi.bmiHeader, r.right, -r.bottom, 1, 32, BI_RGB, 0, 0, 0, 0, 0}; void* bits; HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ old = SelectObject(m, bm); BitBlt(m, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
    std::vector<uint32_t> v((uint32_t*)bits, (uint32_t*)bits + r.right * r.bottom); SelectObject(m, old); DeleteDC(m); DeleteObject(bm); ReleaseDC(w, dc); for (auto& x : v) x &= 0xFFFFFF; return v;
}
static void calm(HWND w) { for (int i = 0; i < 30; ++i) { const auto was = grab(w); pump(100); if (grab(w) == was) return; } } // until nothing moves in it: the level meter takes a second and a half to fall
static std::string differ(HWND w, const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) { // where two pictures of it are not the same
    RECT r; GetClientRect(w, &r); int x0 = 1 << 30, x1 = -1, y0 = x0, y1 = -1; for (size_t i = 0; i < a.size() && i < b.size(); ++i) if (a[i] != b[i]) { const int x = (int)i % r.right, y = (int)i / r.right; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    return x1 < 0 ? "nowhere" : std::to_string(x0) + ".." + std::to_string(x1) + ", " + std::to_string(y0) + ".." + std::to_string(y1);
}
static void shot(HWND w, const char* dir, const char* name) { // saves a 24-bit BMP of the window
    if (!dir) return;
    pump(120); RECT r; GetClientRect(w, &r); HDC dc = GetDC(w), m = CreateCompatibleDC(dc); BITMAPINFO bi{}; bi.bmiHeader = {sizeof bi.bmiHeader, r.right, -r.bottom, 1, 24, BI_RGB, 0, 0, 0, 0, 0}; void* bits; HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); SelectObject(m, b); BitBlt(m, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY);
    const DWORD size = ((r.right * 3 + 3) & ~3) * r.bottom; BITMAPFILEHEADER h{0x4D42, 54 + size, 0, 0, 54}; char path[300]; snprintf(path, 300, "%s%s.bmp", dir, name); FILE* f = fopen(path, "wb"); fwrite(&h, 14, 1, f); fwrite(&bi.bmiHeader, 40, 1, f); fwrite(bits, size, 1, f); fclose(f); DeleteDC(m); DeleteObject(b); ReleaseDC(w, dc);
}
static int param(const char* n) { char b[256]; for (int i = 0; i < plug->Info->NumParams; ++i) { plug->GetName(FPN_Param, i, 0, b); if (!strcmp(b, n)) return i; } return -1; }
static int getp(int i) { return plug->ProcessParam(i, 0, REC_GetValue); }
static int clipTop = 65536; static int clipAt(double x) { return (int)std::lround(x * clipTop); } // the numbers of an automation clip in this FL Studio
static void setp(const char* n, float v) { plug->ProcessParam(param(n), (int)(v * 65536), REC_UpdateValue); }
static void reopen(int set, int clear) { // the project saved and opened again, with other flags in its header, as another version would have written them
    IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); char* raw = (char*)GlobalLock(hg); int flags; memcpy(&flags, raw + 16, 4); flags = (flags | set) & ~clear; memcpy(raw + 16, &flags, 4); GlobalUnlock(hg);
    t->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(t, FALSE); t->Release();
}

// The computer's keys belong to FL Studio: its space bar starts the song, its letters play notes. A box of ours borrows them while something is typed and gives them back to whoever had them.
// Until 1.16 they stayed with our window after a typed value, and with the search box for as long as the Axechops page was open. A key that reaches our window and has no use there goes on to FL's (1.17).
static int typed[256], letters = 0;
static LRESULT CALLBACK deskProc(HWND w, UINT m, WPARAM wp, LPARAM lp) { if (m == WM_KEYDOWN) ++typed[wp & 255]; if (m == WM_CHAR) ++letters; return DefWindowProcA(w, m, wp, lp); }
static void keys(TFruityPlug* p) {
    WNDCLASSA c{}; c.lpfnWndProc = deskProc; c.lpszClassName = "K"; RegisterClassA(&c);
    HWND desk = CreateWindowA("K", "FL", WS_POPUP | WS_VISIBLE, 0, 0, 1200, 740, 0, 0, 0, 0), frame = CreateWindowA("K", "", WS_CHILD | WS_VISIBLE, 0, 0, 1120, 672, desk, 0, 0, 0), song = CreateWindowA("K", "", WS_CHILD | WS_VISIBLE, 0, 690, 200, 40, desk, 0, 0, 0);
    p->Dispatcher(FPD_ShowEditor, 0, (intptr_t)frame); HWND e = p->EditorHandle; SetForegroundWindow(desk); pump(60);
    auto box = [&] { return GetWindow(e, GW_CHILD); }; auto taken = [&] { pump(30); return box() && GetFocus() == box(); }; auto back = [&](HWND to) { pump(30); const bool ok = GetFocus() == to; if (!ok) printf("      the keys are with %s\n", GetFocus() == e ? "our window" : GetFocus() == box() ? "our box" : GetFocus() == frame ? "the frame around it" : "nobody"); return ok; };
    auto type = [&] { SetFocus(song); ctrlClick(e, 96, 400); return taken(); };
    click(e, 757, 36); pump(30); bool ok = type(); if (box()) { SetWindowTextA(box(), "900 Hz"); SendMessageA(box(), WM_KEYDOWN, VK_RETURN, 0); } ok &= back(song) && !box(); // a value on the Synth page
    ok &= type(); if (box()) SendMessageA(box(), WM_KEYDOWN, VK_ESCAPE, 0); ok &= back(song); ok &= type(); click(e, 700, 60); ok &= back(song); check(ok, "after a typed value the keys go back to FL: Enter, Esc or a click beside it");
    ok = type(); SetFocus(desk); ok &= back(desk) && !box(); check(ok, "and stay where a click on FL itself took them");
    auto search = [&] { SetFocus(song); if (box()) { SendMessageA(box(), WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(20, 5)); SendMessageA(box(), WM_LBUTTONUP, 0, MAKELPARAM(20, 5)); } return taken(); };
    SetFocus(song); click(e, 414, 36); ok = back(song) && box(); ok &= search(); click(e, 420, 163); ok &= back(song); ok &= search(); SendMessageA(box(), WM_KEYDOWN, VK_RETURN, 0); ok &= back(song); ok &= search(); SendMessageA(box(), WM_KEYDOWN, VK_ESCAPE, 0); ok &= back(song);
    ok &= search(); click(e, 757, 36); ok &= back(song) && !box(); check(ok, "the search box of Presets gives them back after a click elsewhere, Enter, Esc and another tab");
    SetFocus(song); click(e, 845, 36); click(e, 558, 118); ok = back(song) && box(); ok &= search(); click(e, 150, 190 + 21 * 3); ok &= back(song); click(e, 150, 190 + 21 * 3); ok &= search(); SendMessageA(box(), WM_KEYDOWN, VK_ESCAPE, 0); ok &= back(song); check(ok, "the Axechops page leaves the keys to playing until its search box is clicked, and a click on a phrase gives them back");
    click(e, 184, 114); click(e, 757, 36); pump(30); auto press = [&](int k, int scan) { std::fill(typed, typed + 256, 0); letters = 0; SetFocus(e); PostMessageA(e, WM_KEYDOWN, k, 1 | scan << 16); PostMessageA(e, WM_KEYUP, k, 1 | scan << 16 | 3u << 30); pump(40); return typed[k]; };
    const int space = press(VK_SPACE, 0x39), made = letters, down = press(VK_DOWN, 0x50); click(e, 414, 36); pump(40); const int inList = press(VK_DOWN, 0x50); printf("      a host that hands its keys to our window gets back: space %d (%d as a letter), Down %d, Down with the list of presets %d\n", space, made, down, inList);
    check(space == 1 && made == 1 && down == 1 && inList == 0, "a key our window has no use for goes on to FL, once"); p->Dispatcher(FPD_ShowEditor, 0, 0); DestroyWindow(desk);
}

// A crash says where it was: the place in its module and the way there, with names where they lie beside it (cmake -DNAMES=ON). All that GitHub's Windows said until then was "SegFault"
static const char* step = ""; // what is being tried
static LONG CALLBACK crashed(EXCEPTION_POINTERS* x) {
    static int told = 0; const EXCEPTION_RECORD& r = *x->ExceptionRecord; const DWORD code = r.ExceptionCode; if ((code != EXCEPTION_ACCESS_VIOLATION && code != EXCEPTION_STACK_OVERFLOW && code != EXCEPTION_ILLEGAL_INSTRUCTION && code != EXCEPTION_INT_DIVIDE_BY_ZERO && code != 0xC0000374 /* the heap is damaged */) || told++) return EXCEPTION_CONTINUE_SEARCH;
    printf("CRASH %08lX", code); if (code == EXCEPTION_ACCESS_VIOLATION && r.NumberParameters > 1) printf(", %s %p", r.ExceptionInformation[0] == 1 ? "writing" : r.ExceptionInformation[0] == 8 ? "running" : "reading", (void*)r.ExceptionInformation[1]); printf(", thread %lu, %s\n", GetCurrentThreadId(), step); fflush(stdout);
    const HMODULE help = LoadLibraryA("dbghelp.dll"); const HANDLE me = GetCurrentProcess(); if (!help) return EXCEPTION_CONTINUE_SEARCH; const auto from = [&](const char* n) { return (void*)GetProcAddress(help, n); };
    const auto walk = (decltype(&StackWalk64))from("StackWalk64"); const auto table = (decltype(&SymFunctionTableAccess64))from("SymFunctionTableAccess64"); const auto base = (decltype(&SymGetModuleBase64))from("SymGetModuleBase64"); const auto name = (decltype(&SymFromAddr))from("SymFromAddr"); const auto line = (decltype(&SymGetLineFromAddr64))from("SymGetLineFromAddr64");
    ((decltype(&SymSetOptions))from("SymSetOptions"))(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME); ((decltype(&SymInitialize))from("SymInitialize"))(me, nullptr, TRUE);
    CONTEXT c = *x->ContextRecord; STACKFRAME64 f{}; f.AddrPC.Offset = c.Rip; f.AddrStack.Offset = c.Rsp; f.AddrFrame.Offset = c.Rbp; f.AddrPC.Mode = f.AddrStack.Mode = f.AddrFrame.Mode = AddrModeFlat;
    for (int i = 0; i < 48 && walk(IMAGE_FILE_MACHINE_AMD64, me, GetCurrentThread(), &f, &c, nullptr, table, base, nullptr) && f.AddrPC.Offset; ++i) {
        const DWORD64 at = f.AddrPC.Offset, b = base(me, at); char file[MAX_PATH] = "?"; if (b) GetModuleFileNameA((HMODULE)(uintptr_t)b, file, MAX_PATH); const char* m = strrchr(file, '\\'); printf("      %s+%llx", m ? m + 1 : file, (unsigned long long)(at - b));
        alignas(SYMBOL_INFO) char room[sizeof(SYMBOL_INFO) + 256] = {}; auto* s = (SYMBOL_INFO*)room; s->SizeOfStruct = sizeof *s; s->MaxNameLen = 255; DWORD64 off = 0; if (name(me, at, &off, s)) printf("  %s + %llu", s->Name, (unsigned long long)off);
        IMAGEHLP_LINE64 l{}; l.SizeOfStruct = sizeof l; DWORD col = 0; if (line(me, at - (i > 0), &col, &l)) printf("  line %lu", l.LineNumber); printf("\n"); fflush(stdout);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

static ULONG heapFlags() { static const auto f = (ULONG(NTAPI*)())(void*)GetProcAddress(GetModuleHandleA("ntdll.dll"), "RtlGetNtGlobalFlags"); return f ? f() : 0; } // 70: freed memory is marked (dev/mark.sh). 2000000: page heap, a wall behind every piece of memory (GitHub's "look")
static bool slow() { return heapFlags() & 0x2000000; } // time and memory say nothing then

int main(int argc, char** argv) {
    AddVectoredExceptionHandler(1, crashed); { ULONG room = 1 << 16; SetThreadStackGuarantee(&room); } // room to tell of a full stack too
    SetUnhandledExceptionFilter([](EXCEPTION_POINTERS* x) -> LONG { TerminateProcess(GetCurrentProcess(), x->ExceptionRecord->ExceptionCode); return EXCEPTION_EXECUTE_HANDLER; }); // and then the end, without a debugger that waits
    const char* dir = argc > 2 ? argv[2] : nullptr;
    if (dir && getenv("GITHUB_ACTIONS")) { DEVMODEW d{}; d.dmSize = sizeof d; d.dmPelsWidth = 1920; d.dmPelsHeight = 1080; d.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT; printf("      a larger screen for the pictures: %ld\n", ChangeDisplaySettingsW(&d, 0)); } // GitHub's has 1024 x 768: what reaches over its edge is black in a picture
    printf("      heap flags %lx\n", heapFlags()); if (argc > 3) { DWORD k = atoi(argv[3]); RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Skin", REG_DWORD, &k, 4); }
    RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Keyboard"); // the plugins open without the keyboard until it is asked for
    { // what FL Studio writes when a controller is switched on in its MIDI settings
        const char* on = "1"; const char* off = "0"; RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Controller"); for (int k = 0; k < 8; ++k) RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", ("CC 3 " + std::to_string(k)).c_str());
        RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\Image-Line\\FL Studio 26\\Devices\\MIDI input\\nanoKONTROL2", "Enabled", REG_SZ, off, 2); RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\Image-Line\\FL Studio 26\\Devices\\MIDI input\\A-PRO 1", "Enabled", REG_SZ, on, 2);
    }
    HMODULE dll = LoadLibraryA(argv[1]); if (!dll) { printf("load failed %lu\n", GetLastError()); return 2; }
    auto make = (TFruityPlug * (_stdcall*)(TFruityPlugHost*, TPluginTag)) GetProcAddress(dll, "CreatePlugInstance");
    Host h{}; h.HostVersion = 26001007; plug = make(&h, 42);
    check(plug && plug->HostTag == 42 && !strcmp(plug->Info->LongName, "TapparSAW") && (plug->Info->Flags & FPF_NewVoiceParams), "plugin created"); check((plug->Info->Flags & FPF_CantSmartDisable) != 0, "FL's Smart disable leaves it alone: it falls asleep by itself");
    plug->Dispatcher(FPD_SetSampleRate, 0, 48000); float bpm = 120; int tv; memcpy(&tv, &bpm, 4); plug->ProcessEvent(FPE_Tempo, tv, 0);
    setp("Osc 1 Detune", 0); setp("Osc 1 Mix", 0); setp("Drift", 0); setp("Filter Cutoff", 1); setp("Filter Envelope", .5f);
    IStream* clean; CreateStreamOnHGlobal(nullptr, TRUE, &clean); plug->SaveRestoreState(clean, TRUE); // a plain saw, for checks that need to know the sound
    on(0, 6900); render(100); double a = level(440, 8000, 16384); printf("      440 Hz %.3f, next semitone %.4f\n", a, level(466.2, 8000, 16384)); check(a > .02 && a > 20 * level(466.2, 8000, 16384), "A4 plays at 440 Hz");
    render(100, [](int i) { P[0].FinalLevels.Pitch = 900 + 1200.f * std::min(1.f, i / 50.f); }); size_t end = out.size();
    check(level(880, end - 8192, 8192) > 20 * level(440, end - 8192, 8192), "FL slide lands an octave up");
    setp("Filter Cutoff", .5f); render(60); double dark = level(2640, out.size() - 8192, 8192); render(60, [](int) { P[0].FinalLevels.FCut = .8f; }); check(level(2640, out.size() - 8192, 8192) > 3 * dark, "Mod X opens the filter");
    plug->Voice_Release(handles[0]); render(300); check(kills == 1, "a released note is handed back to FL");
    for (int k = 0; k < 120; ++k) { static TVoiceParams q[120]; q[k] = {}; q[k].FinalLevels = {0, .2f, -1200.f + 40 * k, 0, 0}; extra[k] = plug->TriggerVoice(&q[k], 1000 + k); if (extra[k] < 0) { check(false, "voice refused"); break; } if (k % 8 == 0) render(1); }
    render(20); check(kills >= 1 + 120 - 48, "120 notes at once: oldest are replaced"); for (int k = 0; k < 120; ++k) if (extra[k] > 0) plug->Voice_Release(extra[k]); render(400);

    { // note properties from the piano roll: pan and Mod X, set before the note starts
        auto play = [](float pan, float cut) { static TVoiceParams q; q = {}; q.InitLevels = {pan, .8f, -300, cut, 0}; q.FinalLevels = q.InitLevels; const size_t o = out.size(); extra[0] = plug->TriggerVoice(&q, 1000); render(60); double l = 0, r = 0, hi = level(2640, o + 4000, 8192) / level(440, o + 4000, 8192); for (size_t i = o; i < out.size(); ++i) { l += out[i] * out[i]; r += outR[i] * outR[i]; } plug->Voice_Release(extra[0]); render(200); struct R { double l, r, hi; }; return R{l, r, hi}; };
        setp("Filter Cutoff", .6f); const auto left = play(-1, 0), right = play(1, 0), dark = play(0, -.5f), open = play(0, .5f); check(left.l > 1000 * left.r && right.r > 1000 * right.l, "note pan from the piano roll"); check(open.hi > 4 * dark.hi, "note cutoff from the piano roll");
    }
    { // how hard a note is played: the usual velocity of 100 is not the hardest there is (1.16), but an older project keeps hearing it so
        auto bright = [](float velocity) { const size_t o = out.size(); on(0, 5700, velocity); render(60); const double x = level(2640, o + 4000, 8192) / level(220, o + 4000, 8192); plug->Voice_Release(handles[0]); render(200); return x; };
        IStream* keep; CreateStreamOnHGlobal(nullptr, TRUE, &keep); plug->SaveRestoreState(keep, TRUE); setp("Filter Cutoff", .5f); setp("Velocity to Filter", .5f);
        const double soft = bright(50), usual = bright(100), hard = bright(128); reopen(0, 512); const double usual16 = bright(100), hard16 = bright(128); reopen(0, 0); const double again = bright(100);
        printf("      brightness at velocity 50, 100 and 128: %.4f %.4f %.4f; in an older project 100 and 128: %.4f %.4f, saved again %.4f\n", soft, usual, hard, usual16, hard16, again);
        check(usual > 2 * soft && hard > 2 * usual, "a note plays as hard as its velocity in FL"); check(std::fabs(usual16 / hard - 1) < .05 && std::fabs(hard16 / hard - 1) < .05 && std::fabs(again / hard - 1) < .05, "an older project sounds as it did, also when it is saved again");
        keep->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(keep, FALSE); keep->Release();
    }
    { // a chord through a mono pattern: every key is heard, and every voice goes back to FL
        setp("Filter Cutoff", 1); setp("Voice Mode", .5f); setp("Sequencer", 1); setp("Sequencer Gate", 1); setp("Osc 1 Voices", 0); const int k0 = kills; const size_t o = out.size(); on(0, 6900); on(1, 7300); on(2, 7600); for (auto& q : P) (void)q; render(24000 / 256 + 1);
        auto at = [&](int step, double hz) { return level(hz, o + 6000 * step + 1200, 4096); }; bool ok = true; const double f[3] = {440, 554.37, 659.26}; for (int k = 0; k < 3; ++k) for (int j = 0; j < 3; ++j) if (j != k) ok &= at(k, f[k]) > 8 * at(k, f[j]); check(ok, "a chord plays through a mono pattern");
        for (int i = 0; i < 3; ++i) { plug->Voice_Release(handles[i]); render(10); } render(300); check(kills == k0 + 3, "and all its notes go back to FL"); setp("Voice Mode", 0); setp("Sequencer", 0); setp("Osc 1 Voices", .4f);
    }
    { // knobs and faders: the A-PRO is the one switched on in FL's settings
        auto cc = [](int n, int v) { int m = 0xB0 | n << 8 | v << 16; plug->MIDIIn(m); plug->Idle_Public(); return m; }; auto near2 = [](int a, int b) { return std::abs(a - b) < 700; }; const int c0 = changes;
        setp("Filter Cutoff", .5f); cc(74, 10); cc(74, 20); check(getp(param("Filter Cutoff")) == 32768 && changes == c0, "a new project leaves the controller alone until its knobs are mapped");
        reopen(4, 0); // a project saved with its knobs mapped
        setp("Filter Cutoff", .5f); cc(74, 64); cc(74, 80); const int a = getp(param("Filter Cutoff")); cc(74, 127); check(near2(a, 80 * 65536 / 127) && getp(param("Filter Cutoff")) == 65536 && changes > c0, "in a project with mapped knobs, FL Studio's controller is found and its first knob moves the cutoff");
        setp("Amp Release", .2f); cc(95, 100); const int b = getp(param("Amp Release")); cc(95, 30); check(near2(b, 100 * 65536 / 127) && near2(getp(param("Amp Release")), 30 * 65536 / 127), "a fader sets its value at once"); setp("Amp Release", .4f);
        TFruityPlug* other = make(&h, 45); int m = 0xB0 | 71 << 8 | 90 << 16; setp("Filter Resonance", 0); plug->MIDIIn(m); other->MIDIIn(m); plug->MIDIIn(m); check(getp(param("Filter Resonance")) == 0, "only the channel in use follows the controller"); plug->Dispatcher(FPD_MIDIIn, 0, 0x90 | 60 << 8 | 90 << 16); cc(71, 1); cc(71, 60); check(near2(getp(param("Filter Resonance")), 60 * 65536 / 127), "and playing a key makes a channel the one in use"); other->DestroyObject();
        check(cc(20, 5) == (0xB0 | 20 << 8 | 5 << 16), "messages without a use are left alone"); setp("Filter Resonance", .15f); setp("Filter Cutoff", .5f);
        // the controller's program change up and down with the window closed: the next and the previous preset, and FL hears of every control
        { IStream* keep; CreateStreamOnHGlobal(nullptr, TRUE, &keep); plug->SaveRestoreState(keep, TRUE); auto every = [&] { std::vector<int> v; for (int i = 0; i < plug->Info->NumParams; ++i) v.push_back(getp(i)); return v; };
          auto pc = [](int n) { int m = 0xC0 | n << 8; plug->MIDIIn(m); render(2); plug->Idle_Public(); }; const auto was = every(); const int c1 = changes; pc(5); const auto first = every(); const int c2 = changes; pc(6); const auto second = every(); pc(5); const auto back = every(); pc(5);
          printf("      program change: FL told of %d values\n", c2 - c1); check(first != was && second != first && back == first && every() == first && c2 > c1, "program change up and down gives the next and the previous preset with the window closed");
          const std::string one = said; pc(6); const std::string two = said; pc(5); printf("      FL's hint bar: \"%s\", then \"%s\"\n", one.c_str(), two.c_str()); check(one != two && said == one && !one.compare(0, 8, "Preset: ") && one.size() > 9, "FL's hint bar names the preset");
          LARGE_INTEGER z{}; keep->Seek(z, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(keep, FALSE); keep->Release(); render(2); plug->Idle_Public(); check(every() == was, "and the sound from before comes back with the project"); }
    }
    { DWORD low = 0; RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Preset list", REG_DWORD, &low, 4); } // the lower window first, on any screen
    WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "H"; RegisterClassA(&wc);
    HWND w = CreateWindowA("H", "host", WS_POPUP | WS_VISIBLE, 0, 0, 1120, 672, 0, 0, 0, 0);
    plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); HWND e = plug->EditorHandle; check(e && IsWindow(e), "window opens"); shot(e, dir, "main"); check(GetWindow(e, GW_CHILD) != nullptr, "on the Presets page, with its search box");
    RECT r0; GetClientRect(e, &r0); const float sc = r0.right / 1120.f; auto S = [sc](float v) { return (int)std::lround(v * sc); }; // these checks also run with the window made larger
    auto dragS = [&](std::vector<POINT> p) { for (auto& q : p) q = {S((float)q.x), S((float)q.y)}; dragTo(e, p); };
    { // how long the window takes to answer: printed, to compare builds (Wine's GDI+ is not Windows', so only the change counts)
        auto ms = [](auto f, int n) { LARGE_INTEGER a, b, q; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); for (int i = 0; i < n; ++i) f(i); QueryPerformanceCounter(&b); return (b.QuadPart - a.QuadPart) * 1000. / q.QuadPart / n; };
        const double whole = ms([&](int) { SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(S(757), S(36))); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(S(757), S(36))); UpdateWindow(e); }, 20); // the Synth tab: everything again
        const int c0 = getp(param("Filter Cutoff")); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(S(96), S(400))); const double knob = ms([&](int i) { SendMessageA(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(S(96), S(400 - (i % 40)))); UpdateWindow(e); }, 40); SendMessageA(e, WM_LBUTTONUP, 0, 0); setp("Filter Cutoff", c0 / 65536.f);
        on(1, 6000); render(20); const double meter = ms([&](int) { render(6); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); }, 30) - ms([&](int) { render(6); }, 30); plug->Voice_Release(handles[1]); render(200); pump(60);
        printf("      window: whole redraw %.1f ms, knob drag %.1f ms a step, level meter while playing %.1f ms a frame\n", whole, knob, meter);
    }
    { // drawing only what changed leaves the same picture as drawing everything
        const int c0 = getp(param("Filter Cutoff")), d0 = getp(param("Amp Decay")), t0 = getp(param("Shape Tone"));
        for (int y : {170, 240, 330, 430}) for (int x = 20; x < 1100; x += 37) { SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(S(x), S(y))); UpdateWindow(e); } // hover over everything
        dragS({{96, 400}, {96, 380}, {96, 350}}); dragS({{719, 380}, {719, 420}}); dragS({{387, 575}, {387, 560}}); for (int x : {200, 500, 900}) { SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(S(x), S(600))); UpdateWindow(e); }
        on(1, 6000); for (int i = 0; i < 10; ++i) { render(6); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); } plug->Voice_Release(handles[1]); for (int i = 0; i < 300; ++i) { render(6); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); }
        SetCursorPos(1390, 890); pump(30); SendMessageA(e, WM_MOUSELEAVE, 0, 0); pump(60); UpdateWindow(e); const auto part = grab(e); if (dir) shot(e, dir, "part"); // Undo below remembers only for its own window, so its button is left out
        plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); e = plug->EditorHandle; click(e, S(757), S(36)); pump(60); UpdateWindow(e); const auto whole = grab(e); // it opens on Presets: to the Synth page
        RECT cr; GetClientRect(e, &cr); const size_t cw = (size_t)cr.right; size_t diff = 0; int x0 = 9999, y0 = 9999, x1 = -1, y1 = -1; for (size_t i = 0; i < std::min(part.size(), whole.size()); ++i) if ((part[i] & 0xFFFFFF) != (whole[i] & 0xFFFFFF) && !((i % cw) * 1120 >= 600 * cw && (i % cw) * 1120 < 660 * cw && (i / cw) * 1120 < 56 * cw)) { ++diff; const int x = (int)(i % cw), y = (int)(i / cw); x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y); }
        if (diff) printf("      differences between %d,%d and %d,%d\n", x0, y0, x1, y1);
        if (dir) shot(e, dir, "whole"); printf("      %zu pixels differ\n", diff); check(part.size() == whole.size() && diff == 0, "drawing only what changed leaves the same picture as drawing everything");
        setp("Filter Cutoff", c0 / 65536.f); setp("Amp Decay", d0 / 65536.f); setp("Shape Tone", t0 / 65536.f); pump(60);
        // the same on the FX page, where the spectrum and the compressor's meters move while a note plays
        setp("Comp Mix", .6f); click(e, S(997), S(36)); pump(60); SetCursorPos(1390, 890); on(1, 6000); render(20);
        auto ms = [](auto f, int n) { LARGE_INTEGER a, b, q; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); for (int i = 0; i < n; ++i) f(i); QueryPerformanceCounter(&b); return (b.QuadPart - a.QuadPart) * 1000. / q.QuadPart / n; };
        const double moving = ms([&](int) { render(6); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); }, 30) - ms([&](int) { render(6); }, 30); printf("      FX page while playing %.1f ms a frame\n", moving);
        plug->Voice_Release(handles[1]); for (int i = 0; i < 60; ++i) { render(30); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); Sleep(70); } SendMessageA(e, WM_MOUSELEAVE, 0, 0); pump(60); UpdateWindow(e); // the spectrum falls in real time
        const auto part2 = grab(e); if (dir) shot(e, dir, "part2"); click(e, S(997), S(36)); pump(60); UpdateWindow(e); const auto whole2 = grab(e); if (dir) shot(e, dir, "whole2"); size_t diff2 = 0; for (size_t i = 0; i < std::min(part2.size(), whole2.size()); ++i) diff2 += (part2[i] & 0xFFFFFF) != (whole2[i] & 0xFFFFFF);
        printf("      %zu pixels differ on the FX page\n", diff2); check(diff2 == 0, "and on the FX page, where the spectrum and meters move"); setp("Comp Mix", 0); click(e, S(757), S(36)); pump(60);
    }
    if (r0.right != 1120) { printf("      window at %d %%: the other checks expect 100 %%\n", (int)std::lround(sc * 100)); plug->DestroyObject(); FreeLibrary(dll); printf("%d failed\n", bad); return bad; }
    const int cut = param("Filter Cutoff"), before = getp(cut); dragTo(e, {{96, 400}, {96, 380}, {96, 340}}); check(getp(cut) > before + 5000 && changes > 0, "dragging a knob changes the sound and tells FL");
    SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(96, 400)); SendMessageA(e, WM_LBUTTONUP, 0, 0); 
    { // the real instruments (1.11): an instrument takes Osc 1's place, with its own knobs where the stack's were, and Off brings them back
      const int k1 = param("Instrument Knob 1"), det = param("Osc 1 Detune"); setp("Instrument", 1.f / 24); pump(60); UpdateWindow(e); shot(e, dir, "instrument"); const int a = getp(k1), d = getp(det);
      dragTo(e, {{82, 229}, {82, 209}, {82, 179}}); const bool own = getp(k1) > a + 3000 && getp(det) == d; setp("Instrument", 0); pump(60); UpdateWindow(e); dragTo(e, {{82, 229}, {82, 209}, {82, 179}});
      check(own && getp(det) != d, "an instrument puts its own knobs where Osc 1's stack was, and Off brings the stack back"); }
    for (int i = 0; i < 20; ++i) click(e, 526, 36); shot(e, dir, "preset"); check(getp(param("Osc 1 Level")) >= 0 && changes > 20 && !said.compare(0, 8, "Preset: "), "preset arrows work, and FL's hint bar names the preset");
    click(e, 100, 170); std::vector<POINT> pts; for (int x = 40; x < 1080; x += 12) pts.push_back({x, (int)(279 - 100 * sin(x * .012) - 24 * sin(x * .05))}); dragTo(e, pts); shot(e, dir, "wave"); check(getp(param("Osc 1 Wave")) == 49152, "drawing switches the oscillator to the drawn wave");
    click(e, 344, 94); dragTo(e, {{48, 170}, {80, 230}, {115, 200}, {180, 320}, {280, 330}}); shot(e, dir, "harmonics"); click(e, 1068, 94);
    click(e, 845, 36); dragTo(e, {{105, 225}, {170, 200}, {235, 180}, {300, 225}, {360, 172}}); click(e, 230, 375); shot(e, dir, "sequencer"); check(getp(param("Sequencer")) == 65536, "sequencer switches on");
    { const int md = param("Sequencer Mode"); auto under = [&](int x, int y) { menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(x, y)); return menuParam; };
      click(e, 302, 114); pump(30); shot(e, dir, "arp"); check(getp(md) == 65536 && under(584, 450) == param("Arp Order") && under(715, 450) == param("Arp Octaves") && under(943, 450) == param("Arp Hold"), "the Sequencer tab switches to the arpeggiator and shows its controls");
      click(e, 184, 114); pump(30); check(getp(md) == 0 && under(584, 450) == param("Sequencer Keys"), "and back to the sequence"); }
    { // Hold keeps an arpeggio going after its keys, and stopping the song ends it, whether FL lets the keys go before it says that the song stands still or after (1.17)
      IStream* keep; CreateStreamOnHGlobal(nullptr, TRUE, &keep); plug->SaveRestoreState(keep, TRUE); setp("Sequencer", 1); setp("Sequencer Mode", 1); setp("Arp Hold", 1);
      auto loud = [] { const size_t at = out.size(); render(100); double e = 0; for (size_t i = at; i < out.size(); ++i) e += out[i] * out[i]; return e; };
      double goes = 1e9, gone = 0; for (bool before : {true, false}) {
          plug->Dispatcher(FPD_SetPlaying, 0, 1); on(0, 5700); render(100); if (before) { plug->Voice_Release(handles[0]); render(200); } goes = std::min(goes, loud());
          plug->Dispatcher(FPD_SetPlaying, 0, 0); if (!before) { render(2); plug->Voice_Release(handles[0]); } render(1500); gone = std::max(gone, loud()); }
      printf("      an arpeggio on Hold: %.3g while the song plays, %.3g after its stop\n", goes, gone); check(goes > 1e-2 && gone < 1e-6 * goes, "stopping the song ends an arpeggio on Hold");
      keep->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(keep, FALSE); keep->Release(); }
    { // Axechops (1.9): the third mode on the Sequencer tab, phrases from a held key, in time with the song, saved with the project
      auto chops = [] { IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); const char* raw = (const char*)GlobalLock(hg); int size; memcpy(&size, raw, 4); std::vector<int> v;
          int tail[2]; memcpy(tail, raw + 4 + size - 8, 8); if (tail[1] == 0x31455841 && tail[0] > 4) { v.resize(tail[0] / 4); memcpy(v.data(), raw + 4 + size - 8 - tail[0], tail[0]); } GlobalUnlock(hg); t->Release(); return v; }; // count, on, phrase, ...
      auto sum = [](size_t from) { double e = 0; for (size_t i = from; i < out.size(); ++i) e += out[i] * out[i]; return e; };
      setp("Reverb Mix", 0); setp("Delay Mix", 0); /* a sound that ends with its key, whichever preset it was */ setp("Sequencer", 0); click(e, 558, 118); pump(30); shot(e, dir, "axechops"); auto c = chops(); check(c.size() > 3 && c[1] == 1, "the Axechops button switches it on, and the project knows");
      click(e, 150, 190 + 21 * 3); pump(30); render(200); for (int i = 0; i < 40; ++i) { pump(25); render(10); } const double heard = sum(out.size() - 600 * 256 > 0 ? out.size() - 400 * 256 : 0); c = chops(); check(c.size() > 3 && c[2] >= 0 && heard > 1, "clicking a phrase chooses it and plays it"); click(e, 150, 190 + 21 * 3); pump(30); check(true, "a second click stops it");
      if (HWND find = GetWindow(e, GW_CHILD)) { const int was = c.size() > 3 ? c[2] : -1; SetWindowTextA(find, "basses uplifting"); pump(120); click(e, 150, 190); pump(30); click(e, 150, 190); pump(30); c = chops(); printf("      \"basses uplifting\": phrase %d, before %d\n", c.size() > 3 ? c[2] : -1, was); check(c.size() > 3 && c[2] >= 0 && c[2] != was, "the search among phrases takes its words in any order, and what a phrase is for (1.17)"); SetWindowTextA(find, ""); pump(120); /* the window reads the box 30 times a second, a real Windows takes longer than Wine to get there */ for (int k = 0; k < 2; ++k) { click(e, 150, 190 + 21 * 3); pump(30); } }
      render(400); size_t at = out.size(); render(100); const double quiet = sum(at); on(0, 5700); at = out.size(); render(400); const double played = sum(at);
      plug->Voice_Release(handles[0]); render(400); at = out.size(); render(100); const double after = sum(at); printf("      Axechops: %.3g before a key, %.3g while held, %.3g after\n", quiet, played, after);
      check(quiet < 1e-6 && played > 1 && after < 1e-6, "a held key plays the phrase, letting go stops it");
      { // the held note's own values from FL reach the phrase while it plays: a slide or per-note pitch, volume, Mod X
        struct R { double e, d; int z; }; IStream* keep; CreateStreamOnHGlobal(nullptr, TRUE, &keep); plug->SaveRestoreState(keep, TRUE); setp("Filter Cutoff", .6f);
        for (const char* p : {"Osc 2 Level", "Osc 3 Level", "Noise Level", "Sub Level", "Low End", "Morph Amount", "Filter Resonance", "Filter Drive", "Distortion Mix"}) setp(p, 0); // one plain wave, so that the zero crossings tell the pitch
        auto pass = [&](float pitch, float vol, float cut) { on(0, 5700); render(1); P[0].FinalLevels.Pitch += pitch; P[0].FinalLevels.Vol *= vol; P[0].FinalLevels.FCut = cut; render(9); const size_t o = out.size(); render(150);
            double e = 0, d = 0; int z = 0; for (size_t i = o + 1; i < out.size(); ++i) { e += out[i] * out[i]; d += (out[i] - out[i - 1]) * (out[i] - out[i - 1]); z += (out[i - 1] < 0) != (out[i] < 0); } plug->Voice_Release(handles[0]); render(400); return R{e, d, z}; };
        const R a = pass(0, 1, 0), up = pass(1200, 1, 0), soft = pass(0, .5f, 0), dark = pass(0, 1, -1);
        printf("      a held note bent an octave: %d zero crossings against %d; at half volume %.2f of the energy; Mod X -1: %.2f of the brightness\n", up.z, a.z, soft.e / a.e, (dark.d / dark.e) / (a.d / a.e));
        check(up.z > 1.4 * a.z && up.z < 2.5 * a.z && soft.e < .6 * a.e && soft.e > .1 * a.e && dark.d / dark.e < .5 * (a.d / a.e), "the phrase follows its note's slides, per-note pitch, volume and Mod X from FL"); keep->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(keep, FALSE); keep->Release();
      }
      songBeats = 16; plug->Dispatcher(FPD_SetPlaying, 0, 1); on(0, 5700); render(100); at = out.size(); render(200); const double song = sum(at); plug->Voice_Release(handles[0]); plug->Dispatcher(FPD_SetPlaying, 0, 0); render(400); check(song > 1, "and plays with the song running");
      { // a note's Vol is a number from 0 to 1, though the header calls it an int (FL reads a whole number there as velocity 0)
        auto sent = [&] { roll.clear(); click(e, 14 + 954 + 60, 114); pump(30); struct R { size_t n; float soft, hard; int from, to; } r{roll.size(), 9, 0, 0, 0}; for (const auto& n : roll) { float v; memcpy(&v, &n.Vol, 4); r.soft = std::min(r.soft, v); r.hard = std::max(r.hard, v); r.from = std::max(r.from, n.Position); r.to = std::max(r.to, n.Position + n.Length); } return r; };
        const auto a = sent(); const int note = roll.empty() ? -1 : roll[0].Note; c = chops(); printf("      To piano roll: %d notes, first %d, velocities %.2f to %.2f, the last starts at %d and all have ended at %d\n", (int)a.n, note, a.soft, a.hard, a.from, a.to);
        check(a.n > 0 && note > 20 && note < 110 && c.size() > 3 && c[1] == 0, "To piano roll puts the phrase into FL's piano roll and switches Axechops off, so the notes play as written");
        check(a.soft > .2f && a.hard <= 1 && a.hard > .6f, "each note arrives with its velocity"); check(a.to <= (a.from / 384 + 1) * 384, "and none rings past the phrase's last bar line, so FL's pattern loops with it");
        click(e, 558, 118); pump(30); reopen(0, 512); const auto b = sent(); check(std::fabs(flLevel(128 * b.hard) - a.hard) < .01f && b.n == a.n, "in an older project the notes arrive with the velocities that it plays as hard"); reopen(512, 0); click(e, 558, 118); pump(30); }
      { // Play, Pause and Stop (1.9.3): the phrase plays with no key, and stops
        auto loud = [&](int n) { render(60); const size_t a = out.size(); render(n); return sum(a); };
        const double still = loud(100); click(e, 640, 108); pump(30); const double played = loud(200); pump(60); shot(e, dir, "deck"); click(e, 684, 108); pump(30); const double paused = loud(100);
        click(e, 640, 108); pump(30); const double again = loud(200); click(e, 728, 108); pump(30); const double stopped = loud(100);
        printf("      Play, Pause and Stop: %.3g before, %.3g playing, %.3g paused, %.3g playing again, %.3g stopped\n", still, played, paused, again, stopped);
        check(still < 1e-6 && played > 1 && paused < played * 1e-6 && again > 1 && stopped < again * 1e-6, "Play plays the phrase without a key, Pause and Stop stop it");
        { double end[2]; for (int song : {0, 1}) { if (song) plug->Dispatcher(FPD_SetPlaying, 0, 1); click(e, 640, 108); pump(30); const double goes = loud(200); if (song) plug->Dispatcher(FPD_SetPlaying, 0, 0); plug->Dispatcher(FPD_Flush, 0, 0); render(300); end[song] = loud(200) / goes; pump(60); }
          printf("      FL's Stop on a phrase on Play: %.3g of it goes on without a song, %.3g with one\n", end[0], end[1]); check(end[0] < 1e-3 && end[1] < 1e-3, "FL Studio's Stop stops the phrase too, and it stays stopped (1.22)"); }
        click(e, 640, 108); pump(30); const double once = loud(200); int panic = 0xB0 | 120 << 8; plug->Dispatcher(FPD_SetFocus, 0, 1); plug->MIDIIn(panic); const double cut = loud(100); printf("      a panic button: %.3g before, %.3g after\n", once, cut); check(once > 1 && cut < once * 1e-3, "a keyboard's panic button ends a phrase on Play"); }
      { // Variance, the one knob on this page: in 1.16.0 a press on it, the wheel and a double click all went to nothing, and only typing and automation could move it
        const int v = param("Variance"), was = getp(v); const POINT k{1062, 442}; dragTo(e, {k, {k.x, k.y - 10}, {k.x, k.y - 40}}); const int up = getp(v); POINT m = k; ClientToScreen(e, &m); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(m.x, m.y)); const int more = getp(v);
        click(e, k.x, k.y); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(k.x, k.y)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(k.x, k.y)); printf("      Variance: %d, after a drag %d, after a turn of the wheel %d, after a double click %d\n", was, up, more, getp(v)); check(up > was + 5000 && more > up + 500 && std::abs(getp(v) - 32768) < 2, "the Variance knob on the Axechops page follows the mouse and its wheel, and a double click sets it back"); }
      click(e, 184, 114); pump(30); c = chops(); auto under2 = [&](int x, int y) { menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(x, y)); return menuParam; };
      check(c.size() > 3 && c[1] == 0 && under2(584, 450) == param("Sequencer Keys"), "the Sequence button switches Axechops off and shows the steps again");
      { // a sequence to the piano roll (1.22): from the key played last, and the Sequencer goes off
        const int sw = param("Sequencer"); const int was = getp(sw); setp("Sequencer", 1); on(0, 5700); render(20); plug->Voice_Release(handles[0]); render(200); roll.clear(); click(e, 868, 108); pump(60); int low = 999, end = 0; for (const auto& n : roll) low = std::min(low, (int)n.Note), end = std::max(end, n.Position + n.Length);
        printf("      a sequence to the piano roll: %d notes from key %d, they end at %d; the Sequencer is %s\n", (int)roll.size(), low, end, getp(sw) ? "on" : "off"); check(!roll.empty() && end <= 32 * 96 && !getp(sw), "To piano roll writes a sequence into FL's piano roll and switches the Sequencer off"); setp("Sequencer", was ? 1.f : 0.f); } }
    { // pattern length: the marker above the steps, and everything else that works on a control
        const int ln = param("Sequencer Length"); auto steps = [&] { return (int)std::lround(getp(ln) * 15 / 65536.) + 1; }; auto at = [](int step) { return 72 + (int)(64.5 * step) - 30; }; const int c0 = changes;
        dragTo(e, {{1080, 156}, {900, 156}, {620, 156}, {at(7), 156}}); check(steps() == 7 && changes > c0, "dragging the marker shortens the pattern and tells FL"); shot(e, dir, "short");
        click(e, at(4), 156); check(steps() == 4, "clicking a step number ends the pattern there");
        POINT m{at(9), 156}; ClientToScreen(e, &m); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(m.x, m.y)); check(steps() == 5, "one notch of the wheel is one step");
        click(e, 629, 36); const int u1 = steps(); click(e, 629, 36); const int u2 = steps(); click(e, 629, 36); const int u3 = steps(); check(u1 == 4 && u2 == 7 && u3 == 16, "undo takes length changes back one by one"); click(e, 653, 36);
        dragTo(e, {{at(7), 156}, {-60, 156}}); const int lo = steps(); if (dir) shot(e, dir, "one"); dragTo(e, {{at(1), 156}, {3000, 400}}); check(lo == 1 && steps() == 16, "the length stays between 1 and 16 steps");
        ctrlClick(e, at(3), 156); if (HWND box = GetWindow(e, GW_CHILD)) { SetWindowTextA(box, "12"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); } char v[64]; plug->GetName(FPN_ParamValue, ln, getp(ln), v); check(!strcmp(v, "12 steps"), "a typed length is used");
        menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(at(5), 156)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(at(5), 156)); check(menuParam == ln && menuItem == 2, "the length can be automated from the marker");
        // New line (1.17): one click writes all sixteen steps and lets them play, and one Undo takes that back
        auto saved = [] { IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); const char* raw = (const char*)GlobalLock(hg); int size; memcpy(&size, raw, 4); std::string all(raw, 4 + size); GlobalUnlock(hg); t->Release(); return all; };
        setp("Sequencer", 0); const auto l0 = saved(); click(e, 980, 108); const auto l1 = saved(); const bool plays = getp(param("Sequencer")) == 65536 && steps() == 16; shot(e, dir, "newline"); click(e, 980, 108); const auto l2 = saved();
        click(e, 629, 36); const bool one = saved() == l1; click(e, 629, 36); check(plays && l1 != l0 && l2 != l1 && one && saved() == l0, "New line writes sixteen steps and lets them play, each click another line, and Undo takes them back one by one"); setp("Sequencer", 1);
    }
    { // Morph: one slider, and one click for a finished sound
        auto wait = [&](int p, int was) { for (int i = 0; i < 400 && getp(p) == was; ++i) pump(50); }; click(e, 933, 36); setp("Morph Mode", 0); dragTo(e, {{640, 330}, {700, 330}, {800, 330}}); const int amount = getp(param("Morph Amount")); check(std::abs(amount - 65536 * 8 / 10) < 700 && getp(param("Morph Mode")) > 0, "the Morph slider switches Morph on and follows the mouse");
        click(e, 1072, 96); on(1, 5700); render(150); shot(e, dir, "morph"); check(getp(param("Morph Mode")) == 65536, "Morph switches to loop"); plug->Voice_Release(handles[1]);
        const int at = param("Amp Attack"), a0 = getp(at); click(e, 755, 388); wait(at, a0); pump(60); char v[64]; plug->GetName(FPN_ParamValue, at, getp(at), v); check(!strcmp(v, "420 ms"), "one click turns the recording into a pad"); shot(e, dir, "role"); click(e, 629, 36); check(getp(at) == a0, "and one undo takes it back"); click(e, 757, 36); shot(e, dir, "after");
    }
    { // new sounds and the shape knobs, under every tab
        const int cutoff = param("Filter Cutoff"), tone = param("Shape Tone"); std::vector<int> was; for (int i = 0; i < plug->Info->NumParams; ++i) was.push_back(getp(i)); auto moved = [&] { int n = 0; for (int i = 0; i < plug->Info->NumParams; ++i) n += getp(i) != was[i]; return n; };
        click(e, 96, 594); check(moved() == 0, "making a sound does not hold up the window"); for (int i = 0; i < 400 && moved() < 5; ++i) pump(50); pump(60); shot(e, dir, "new"); const int n1 = moved(); click(e, 629, 36); check(n1 >= 5 && moved() == 0, "a new sound arrives, and one undo brings the old one back");
        click(e, 210, 594); for (int i = 0; i < 400 && moved() < 3; ++i) pump(50); const int n2 = moved(); click(e, 629, 36); check(n2 >= 3 && moved() == 0, "so does a variation"); (void)cutoff;
        click(e, 96, 594); dragTo(e, {{387, 575}, {387, 545}}); const int mine = getp(tone); for (int i = 0; i < 60; ++i) pump(50); const int n3 = moved(); check(n3 == 1 && getp(tone) == mine && mine > 40000, "a knob turned while a sound is being made counts, not the sound"); click(e, 629, 36); check(moved() == 0, "and one undo turns it back");
        { // Undo beside an automation clip: it takes back the player's work and leaves the knob that the clip moves to the song (1.17). While the song stands still one Undo brings the whole sound back, as ever
          const int cut = param("Filter Cutoff"); auto clip = [&](int v) { plug->ProcessParam(cut, v, REC_UpdateValue | REC_FromMIDI); }; const int c0 = getp(cut), t0 = getp(tone); pump(3100); plug->Dispatcher(FPD_SetPlaying, 0, 1); clip(20000); dragTo(e, {{387, 575}, {387, 545}}); const int t1 = getp(tone); clip(45000); click(e, 629, 36); const int t2 = getp(tone), c2 = getp(cut); clip(50000); click(e, 653, 36); const int t3 = getp(tone), c3 = getp(cut); click(e, 629, 36);
          plug->Dispatcher(FPD_SetPlaying, 0, 0); clip(10000); dragTo(e, {{387, 575}, {387, 545}}); clip(30000); click(e, 629, 36); const int t4 = getp(tone), c4 = getp(cut); clip(c0);
          printf("      Undo beside a clip: the tone %d to %d, back to %d with the cutoff at %d of 45000, and forth to %d with it at %d of 50000; the song stopped: %d and %d of 10000\n", t0, t1, t2, c2, t3, c3, t4, c4); check(t1 != t0 && t2 == t0 && c2 == 45000 && t3 == t1 && c3 == 50000, "Undo and Redo leave a knob that an automation clip moves to the song"); check(t4 == t0 && c4 == 10000, "while the song stands still they bring back the whole sound"); }
        { // the window closed and opened again, as FL Studio does each time another plugin is looked at: Undo and Redo go on where they were (1.17)
          auto again = [&] { plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); e = plug->EditorHandle; pump(60); click(e, 789, 36); }; const int s0 = getp(tone); dragTo(e, {{387, 575}, {387, 545}}); const int s1 = getp(tone); again(); const int s2 = getp(tone); click(e, 629, 36); const int s3 = getp(tone); again(); click(e, 653, 36); const int s4 = getp(tone); click(e, 629, 36);
          printf("      the window closed and opened: the tone %d to %d, %d after it, %d after Undo; again, and %d after Redo\n", s0, s1, s2, s3, s4); check(s1 != s0 && s2 == s1 && s3 == s0 && s4 == s1 && getp(tone) == s0, "Undo and Redo go on after the window was closed"); }
        { const int wave = param("Osc 2 Wave"); click(e, 789, 36); const int w0 = getp(wave); auto dbl = [&](int x, int y) { click(e, x, y); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); pump(60); }; dbl(450, 140); const int w1 = getp(wave); click(e, 629, 36); const int w2 = getp(wave); printf("      a double click on Osc 2's wave: %d, then %d, and %d after one Undo\n", w0, w1, w2); check(w1 != w0 && w2 == w0, "a double click on a wave opens the editor, and draws nothing in it"); click(e, 789, 36); }
        dragTo(e, {{387, 575}, {387, 545}}); check(getp(tone) > 40000, "a shape knob turns"); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(387, 575)); SendMessageA(e, WM_LBUTTONUP, 0, 0); check(std::abs(getp(tone) - 32768) < 3, "and a double-click puts it back in the middle");
    }

    { // compressor page and the order of the effects
        auto name = [&](const char* p) { char v[64]; plug->GetName(FPN_ParamValue, param(p), getp(param(p)), v); return std::string(v); };
        auto menu = [&](int x, int y) { menuParam = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(x, y)); return menuParam; };
        click(e, 998, 36); shot(e, dir, "fx"); setp("Chorus Mix", 0); click(e, 455, 103); const int lit = getp(param("Chorus Mix")); click(e, 455, 103); check(lit > 20000 && getp(param("Chorus Mix")) == 0, "a click on its tile switches an effect on and off");
        setp("EQ Bell 1", .4047f); setp("EQ Bell 1 Gain", .5f); pump(60); { const int f0 = getp(param("EQ Bell 1")), g0 = getp(param("EQ Bell 1 Gain")); dragTo(e, {{386, 425}, {393, 405}, {423, 390}}); check(getp(param("EQ Bell 1")) > f0 + 2000 && getp(param("EQ Bell 1 Gain")) > g0 + 8000, "a point on the EQ curve can be dragged"); on(1, 5700); render(40); pump(150); shot(e, dir, "eq"); plug->Voice_Release(handles[1]); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(423, 390)); SendMessageA(e, WM_LBUTTONUP, 0, 0); check(std::abs(getp(param("EQ Bell 1 Gain")) - 32768) < 3, "and a double-click resets it"); }
        dragTo(e, {{827, 380}, {850, 380}, {876, 380}}); { char v[64]; plug->GetName(FPN_ParamValue, param("Comp Low Crossover"), getp(param("Comp Low Crossover")), v); printf("      low band now ends at %s\n", v); check(std::abs(atof(v) - 300) < 20, "dragging a border changes where two bands meet"); } setp("Comp Low Crossover", .389f);
        click(e, 802, 475); shot(e, dir, "compoff"); for (int i = 0; i < 3; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 60, 96); check(name("Comp Mix") == "100 %" && name("Comp Low Ratio") == "10.0:1", "a compressor preset sets all bands");
        render(400); on(1, 5700); render(120); const int t0 = getp(param("Comp Mid Threshold")); dragTo(e, {{413, 355}, {413, 330}}); check(getp(param("Comp Mid Threshold")) > t0, "band knobs"); render(20); shot(e, dir, "comp"); click(e, 340, 201); size_t o = out.size(); render(60); double lows = 0; for (size_t i = o + 8000; i < out.size(); ++i) lows += fabs(out[i]); click(e, 340, 201); o = out.size(); render(60); double all = 0; for (size_t i = o + 8000; i < out.size(); ++i) all += fabs(out[i]); check(lows < all, "solo"); plug->Voice_Release(handles[1]); click(e, 1068, 94);
        dragTo(e, {{1032, 103}, {900, 103}, {600, 103}, {300, 103}, {110, 103}}); shot(e, dir, "order"); check(menu(167, 103) == param("Comp Mix"), "dragging a tile moves the effect to the front");
        IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); click(e, 629, 36); shot(e, dir, "unmoved"); check(menu(167, 103) == param("Distortion Mix"), "one undo puts it back");
        t->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(t, FALSE); pump(100); check(menu(167, 103) == param("Comp Mix"), "a project remembers the order"); t->Release();
        dragTo(e, {{167, 103}, {600, 103}, {1090, 103}}); check(menu(1032, 103) == param("Comp Mix"), "and it can be dragged back to the end"); setp("Comp Mix", 0); click(e, 757, 36);
        click(e, 998, 36); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(60, 330)); for (POINT q : {POINT{80, 300}, POINT{120, 200}}) SendMessageA(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(q.x, q.y)); shot(e, dir, "paneldrag"); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(120, 200));
        check(menu(167, 103) == param("Reverb Mix") && menu(311, 103) == param("Distortion Mix"), "an effect dropped by its title on another takes that place"); click(e, 629, 36); check(menu(743, 103) == param("Reverb Mix"), "and one undo puts it back");
        { const int mix = getp(param("Phaser Mix")); dragTo(e, {{300, 140}, {600, 200}, {300, 200}}); dragTo(e, {{400, 140}, {400, 140}}); check(menu(311, 103) == param("Phaser Mix") && getp(param("Phaser Mix")) == mix, "back over its own panel or only clicked beside its name, nothing changes");
          click(e, 270, 140); const int turned = getp(param("Phaser Mix")); click(e, 270, 140); check((turned > 0) != (mix > 0) && getp(param("Phaser Mix")) == mix, "a click on its name switches the effect, a second one switches it back as it was"); } click(e, 757, 36); // 1.22
    }
    { // unison page
        auto name = [&](const char* p) { char v[64]; plug->GetName(FPN_ParamValue, param(p), getp(param(p)), v); return std::string(v); };
        const int v0 = getp(param("Osc 1 Voices")); dragTo(e, {{258, 229}, {258, 205}, {258, 165}}); check(getp(param("Osc 1 Voices")) > v0, "Voices knob on the main page");
        click(e, 336, 91); shot(e, dir, "unison"); ctrlClick(e, 409, 285); if (HWND box = GetWindow(e, GW_CHILD)) { SetWindowTextA(box, "9"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); } check(name("Osc 2 Voices") == "9 voices", "typing a voice count");
        dragTo(e, {{709, 285}, {709, 175}}); dragTo(e, {{1077, 285}, {1077, 175}}); dragTo(e, {{977, 285}, {977, 175}}); check(getp(param("Osc 3 Separation")) > 20000 && getp(param("Osc 3 Level")) > 20000, "oscillator 3 on the unison page"); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 280, 342); printf("      stack: %s\n", name("Osc 1 Stack").c_str()); check(name("Osc 1 Stack") != "Unison", "choosing a chord stack");
        dragTo(e, {{60, 460}, {60, 280}}); check(name("Unison Phase Lock") == "100 %", "shared knobs"); shot(e, dir, "unison2"); click(e, 1068, 94);
        const int u = getp(param("Osc 2 Voices")); for (int k = 0; k < 11; ++k) click(e, 629, 36); check(getp(param("Osc 2 Voices")) != u, "undo covers unison"); // back to before the effects were moved; two of the steps are the clicks on the effect's name (1.22)
    }
    { // right-click, pick "Create automation clip" with the keyboard, see what FL is asked to automate
        struct Spot { int x, y; const char* p; const char* where; }; bool ok = true; auto all = [&](std::vector<Spot> t) { for (auto& k : t) { menuParam = menuItem = -1; PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(k.x, k.y)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(k.x, k.y)); if (menuParam != param(k.p) || menuItem != 2) { ok = false; printf("      %s: got parameter %d item %d\n", k.where, menuParam, menuItem); } } };
        all({{96, 400, "Filter Cutoff", "knob"}, {450, 400, "Filter Decay", "slider"}, {136, 91, "Osc 1 Wave", "wave selector"}, {68, 170, "Osc 1 Wave", "wave display"}, {84, 328, "Filter Type", "filter selector"}, {316, 299, "Filter Drive Type", "drive type"}, {845, 36, "Sequencer", "Sequencer tab"}, {933, 36, "Morph Mode", "Morph tab"}, {1067, 632, "Mono Lows", "mono lows"}, {1068, 299, "Voice Mode", "voice mode"}, {406, 238, "Osc 2 Octave", "osc 2 octave"}, {1067, 570, "Master Volume", "volume"}, {292, 450, "Velocity to Filter", "velocity"}, {345, 450, "LFO to Filter", "filter LFO amount"}, {345, 364, "Filter LFO", "filter LFO"}, {387, 570, "Shape Tone", "shape tone"}, {870, 570, "Shape Space", "shape space"}, {966, 570, "Low End", "low end"}, {966, 632, "Low End Note", "low note"}});
        click(e, 998, 36); all({{743, 103, "Reverb Mix", "effect tile"}, {60, 140, "Distortion Mix", "effect title"}, {93, 182, "Distortion Type", "effect selector"}, {202, 452, "Reverb Mix", "reverb mix"}, {569, 182, "Chorus Type", "chorus type"}, {56, 452, "Reverb Air", "air"}, {294, 262, "Phaser Pan", "phaser pan"}, {807, 256, "Delay Filter", "delay filter"}, {1026, 182, "Delay Routing", "delay routing"}, {916, 452, "Comp Push", "push"}});
        click(e, 933, 36); all({{560, 330, "Morph Amount", "Morph slider"}, {604, 445, "Morph Strike", "strike"}}); click(e, 757, 36); check(ok, "right-click offers FL automation on knobs, sliders, selectors, tabs and tiles");
        menuParam = -1; SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(1071, 36)); check(menuParam == -1, "no menu where nothing can be automated");
        { static std::wstring words[2]; struct Look { static VOID CALLBACK at(HWND, UINT, UINT_PTR id, DWORD) { // while the menu is open
              KillTimer(nullptr, id); if (HWND w = FindWindowA("#32768", nullptr)) for (int k : {0, 1}) { wchar_t t[80] = L""; GetMenuStringW((HMENU)SendMessageA(w, 0x01E1 /* MN_GETHMENU */, 0, 0), k + 2, t, 80, MF_BYPOSITION); words[k] = t; } EndMenu(); } };
          SetTimer(nullptr, 0, 60, Look::at); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(96, 400)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(96, 400));
          check(words[0] == L"Cr\u00E9er un clip d'automation" && words[1] == L"Mit Controller verkn\u00FCpfen", "FL Studio's own words in a knob's menu read right in other languages too"); }
        { // automation, as FL does it: since version 20 it asks each plugin whether it takes finer numbers (50, FPD_UseIncreasedMIDIResolution), and a clip or a linked controller goes from 0 to 2^30 for one that says yes, and to 65,536 for all others. It also asks that way how far a knob goes
          clipTop = plug->Dispatcher(50, 0, 0) == 1 ? 1 << 30 : 65536; const int was = getp(cut), least = plug->ProcessParam(cut, 0, REC_FromMIDI), most = plug->ProcessParam(cut, clipTop, REC_FromMIDI); const bool asked = least == 0 && most == 65536 && getp(cut) == was;
          bool right = true; int half = 0; for (int i = 0; i <= 100; ++i) { const int v = plug->ProcessParam(cut, clipAt(i / 100.), REC_UpdateValue | REC_FromMIDI | REC_UpdateControl), at = getp(cut); right &= std::abs(at - (int)std::lround(655.36 * i)) < 2 && v == at; if (i == 50) half = at; }
          TFruityPlug* old = make(&h, 46); old->ProcessParam(cut, 20000, REC_UpdateValue | REC_FromMIDI); const int unasked = old->ProcessParam(cut, 0, REC_GetValue); old->DestroyObject(); // FL Studio 12 never asks, and its numbers go to 65,536
          plug->ProcessParam(cut, 30000, REC_UpdateValue); const int own = getp(cut), over = (plug->ProcessParam(cut, 65600, REC_UpdateValue), getp(cut)); plug->ProcessParam(cut, 40000 << 14, REC_UpdateValue | REC_FromMIDI); const int fine = getp(cut); // a finer number that comes unasked
          printf("      a clip goes to %d, and a knob from %d to %d for FL. A clip half way up gives %d, FL's own number 30000 %d, FL Studio 12's 20000 %d\n", clipTop, least, most, half, own, unasked);
          check(asked && right && own == 30000 && over == 65536 && unasked == 20000 && fine == 40000, "an automation clip puts the knob where it is drawn, and FL learns how far a knob goes"); }
        float prev = 0, worst = 0; on(2, 4500); render(40); size_t o = out.size(); render(200, [](int i) { plug->ProcessParam(param("Filter Cutoff"), clipAt((10000 + (i & 1 ? 45000 : 0)) / 65536.), REC_UpdateValue | REC_FromMIDI); }); for (size_t i = o; i < out.size(); ++i) { worst = std::max(worst, std::fabs(out[i] - prev)); prev = out[i]; } plug->Voice_Release(handles[2]); printf("      largest step under violent cutoff automation: %.2f\n", worst); check(worst < .8f, "fast automation does not crackle");
        { // an automation clip on a list, in a project of 1.16: an LFO's tempo had 11 entries there and has 16 now. It means the same entries, also when that project is saved again; a new project has the longer list (1.17)
          const int sync = param("LFO 2 Sync"); auto word = [&](TFruityPlug* p, int v) { char t[256] = ""; p->GetName(FPN_ParamValue, sync, v, t); return std::string(t); }; auto place = [](int k, int last) { return (int)std::lround(65536. * k / last); };
          auto copy = [](TFruityPlug* from, TFruityPlug* to, bool older) { IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); from->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); char* raw = (char*)GlobalLock(hg); if (older) raw[17] &= ~1; GlobalUnlock(hg); t->Seek({}, STREAM_SEEK_SET, nullptr); to->SaveRestoreState(t, FALSE); t->Release(); }; // (flag 256)
          TFruityPlug *first = make(&h, 47), *again = make(&h, 48); copy(plug, first, true); copy(first, again, false); bool same = true, longer = true; for (int k = 0; k <= 10; ++k) for (TFruityPlug* p : {first, again}) { const std::string today = word(plug, place(k, 15)); p->ProcessParam(sync, place(k, 10), REC_UpdateValue | REC_FromMIDI); const int back = p->ProcessParam(sync, 0, REC_GetValue); same &= back == place(k, 10) && word(p, back) == today && !today.empty(); }
          TFruityPlug* fresh = make(&h, 49); for (int k = 0; k <= 15; ++k) { fresh->ProcessParam(sync, place(k, 15), REC_UpdateValue | REC_FromMIDI); longer &= fresh->ProcessParam(sync, 0, REC_GetValue) == place(k, 15); } printf("      a clip at .8 on an LFO's tempo: %s in a project of 1.16, %s in one of today\n", word(first, place(8, 10)).c_str(), word(fresh, place(8, 10)).c_str());
          for (TFruityPlug* p : {first, again, fresh}) p->DestroyObject(); check(same && longer, "an automation clip on a list means the same entries in an older project, also when that is saved again"); }
        char nm[256]; bool named = true; for (int i = 0; i < plug->Info->NumParams; ++i) { plug->GetName(FPN_Param, i, 0, nm); named &= nm[0] != 0; plug->GetName(FPN_ParamValue, i, 30000, nm); named &= nm[0] != 0; } check(named, "every parameter has a name and readable values in FL's event editor");
    }
    { // the Presets page (1.11: the window opens on it): search, try a sound, Esc puts the old one back; arrows and Enter keep one
        auto all = [] { std::vector<int> v; for (int i = 0; i < plug->Info->NumParams; ++i) v.push_back(getp(i)); return v; }; const auto was = all();
        click(e, 414, 36); pump(40); HWND find = GetWindow(e, GW_CHILD); char cls[16] = ""; if (find) GetClassNameA(find, cls, 16); check(find && !_stricmp(cls, "EDIT") && GetFocus() != find, "clicking the preset name shows the Presets page, its search box without the keys");
        { // the words in the empty box, and only there. Windows' own way needs a program with the newer controls in its manifest, which this one is not: Wine forgives that, a real Windows showed an empty box until 1.16
          auto inked = [&](int from) { RECT r; GetClientRect(find, &r); HDC dc = GetDC(find); const COLORREF ground = GetPixel(dc, r.right - 2, r.bottom / 2); int n = 0; for (int y = 0; y < r.bottom; ++y) for (int x = from; x < r.right - 2; ++x) n += GetPixel(dc, x, y) != ground; ReleaseDC(find, dc); return n; };
          pump(60); const int empty = inked(30); SendMessageA(find, WM_CHAR, 'z', 0); pump(60); const int one = inked(30); SendMessageA(find, WM_CHAR, 8, 0); pump(60); const int again = inked(30); RECT b, w; GetWindowRect(find, &b); GetWindowRect(e, &w); const float mid = (b.top + b.bottom) / 2.f - w.top;
          printf("      the empty search box: %d dots of words, %d after a letter, %d without it, its middle at %.1f\n", empty, one, again, mid); check(empty > 200 && one == 0 && again == empty && std::fabs(mid - 123) < 1.6f, "the empty search box says what it is for, and stops when one types"); }
        shot(e, dir, "browser"); SetWindowTextA(find, "bass zither"); pump(120); shot(e, dir, "browser2"); click(e, 420, 163); pump(30); const auto tried = all(); check(tried != was, "a click on a preset in the list plays it");
        PostMessageA(find, WM_KEYDOWN, VK_ESCAPE, 0); pump(40); check(all() == was && GetWindow(e, GW_CHILD), "Esc brings back the sound from before, and the page stays");
        { auto called = [] { IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); const std::string n((const char*)GlobalLock(hg) + 4 + 16); GlobalUnlock(hg); t->Release(); return n; };
          SetWindowTextA(find, "pianos"); pump(120); PostMessageA(find, WM_KEYDOWN, VK_DOWN, 0); pump(30); const std::string top = called(); printf("      \"pianos\": first %s\n", top.c_str()); shot(e, dir, "browser4"); check(top.find("Piano") != std::string::npos, "a word in the plural finds the presets, first those that are called so (1.17)"); PostMessageA(find, WM_KEYDOWN, VK_ESCAPE, 0); pump(40); }
        SetWindowTextA(find, ""); pump(120); click(e, 80, 215); pump(30); click(e, 240, 141); pump(30); shot(e, dir, "browser3"); // Pad, and the first of what these sound like
        PostMessageA(find, WM_KEYDOWN, VK_DOWN, 0); pump(30); const auto first = all(); PostMessageA(find, WM_KEYDOWN, VK_DOWN, 0); pump(30); check(first != was && all() != first, "the arrow keys step through the list");
        PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); pump(30); const auto third = all(); PostMessageA(e, WM_KEYDOWN, VK_UP, 0); pump(30); check(third != first && all() != third, "and so do they on the window itself");
        PostMessageA(find, WM_KEYDOWN, VK_RETURN, 0); pump(40); const auto kept = all(); click(e, 629, 36); pump(20); check(kept != was && all() == was, "Enter keeps the sound, and one Undo takes back the whole run of trying");
        click(e, 653, 36); pump(20); check(all() == kept, "Redo brings it back");
        click(e, 527, 36); pump(20); const auto next = all(); click(e, 302, 36); pump(20); check(next != kept && all() == kept, "the arrows beside the name step through the filtered list");
        { auto loud = [&](int n) { render(60); const size_t a = out.size(); render(n); double q = 0; for (size_t i = a; i < out.size(); ++i) q += out[i] * out[i]; return q; };
          for (int k = 0; k < 40 && loud(100) > .001; ++k) {} /* the last sound's tail dies away first */ const double still = loud(100); click(e, 880, 476); pump(30); const double heard = loud(200); click(e, 880, 476); pump(30); render(300); const double after = loud(100); shot(e, dir, "hear");
          printf("      Hear it: %.2f before, %.2f while it plays, %.2f after\n", still, heard, after); check(still < .01 && heard > 1 && after < heard * .02, "Hear it plays a phrase with no key, and stops when switched off"); }
        click(e, 1030, 476); pump(30); shot(e, dir, "liked"); check(all() == kept, "More like this keeps the sound"); click(e, 420, 163); pump(30); check(all() == kept, "and lists it first");
        click(e, 280, 93); pump(20); click(e, 757, 36); pump(20); check(!GetWindow(e, GW_CHILD), "Show all clears the filters; another tab hides the search");
    }
    { // Settings > Map controller knobs: off, then on again, which shows the controller page
        auto cc = [](int n, int v) { int m = 0xB0 | n << 8 | v << 16; plug->MIDIIn(m); plug->Idle_Public(); }; auto settings4 = [&] { for (int k = 0; k < 4; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 1071, 36); pump(30); };
        settings4(); setp("Filter Cutoff", .5f); cc(74, 10); cc(74, 20); check(getp(cut) == 32768, "unmapped from Settings: the knobs leave TapparSAW alone");
        settings4(); cc(74, 100); check(std::abs(getp(cut) - 100 * 65536 / 127) < 900, "mapped again from Settings"); shot(e, dir, "mapped"); click(e, 1068, 94);
        // a controller nobody knows: its knobs take the controls in order as they are turned on the controller page
        RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\Image-Line\\FL Studio 26\\Devices\\MIDI input\\A-PRO 1", "Enabled", REG_SZ, "0", 2);
        for (int k = 0; k < 3; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RIGHT, 0); PostMessageA(e, WM_KEYDOWN, VK_UP, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 1071, 36); pump(60); shot(e, dir, "anycontroller");
        setp("Filter Cutoff", .5f); setp("Filter Resonance", .5f); cc(1, 30); pump(40); cc(21, 10); pump(250); cc(21, 40); pump(40); cc(22, 10); pump(250); cc(22, 90); pump(40); shot(e, dir, "anycontroller2"); // the window hands a new knob its control on its next tick: on a busy machine that can take longer than 40 ms
        check(std::abs(getp(cut) - 40 * 65536 / 127) < 900 && std::abs(getp(param("Filter Resonance")) - 90 * 65536 / 127) < 900, "a controller without a profile: the first knob turned takes the cutoff, the next the resonance, the wheel is left alone"); cc(1, 0); // the wheel back down, for the sound checks after this
        RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\Image-Line\\FL Studio 26\\Devices\\MIDI input\\A-PRO 1", "Enabled", REG_SZ, "1", 2); click(e, 1068, 94); for (int k = 0; k < 8; ++k) RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", ("CC 3 " + std::to_string(k)).c_str());
        setp("Filter Resonance", .15f);
    }
    { // the controller page: Settings, MIDI controller, last entry
        click(e, 716, 36); for (int k = 0; k < 2; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RIGHT, 0); PostMessageA(e, WM_KEYDOWN, VK_UP, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 1071, 36); pump(60); check(!GetWindow(e, GW_CHILD), "the controller page opened from Presets leaves no search box behind"); click(e, 1068, 94); click(e, 757, 36);
        for (int k = 0; k < 2; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RIGHT, 0); PostMessageA(e, WM_KEYDOWN, VK_UP, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 1071, 36); pump(60); shot(e, dir, "controller");
        auto cc = [](int n, int v) { int m = 0xB0 | n << 8 | v << 16; plug->MIDIIn(m); plug->Idle_Public(); }; cc(74, 70); shot(e, dir, "controller2");
        click(e, 96, 170); cc(50, 10); pump(120); setp("Filter Cutoff", 0); cc(50, 1); cc(50, 40); check(std::abs(getp(cut) - 40 * 65536 / 127) < 900, "a control can be taught another number"); const int c1 = getp(cut); cc(74, 100); cc(74, 110); check(getp(cut) == c1, "and no longer listens to the old one");
        PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(96, 170)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(96, 170)); cc(74, 1); setp("Filter Cutoff", 0); cc(74, 2); cc(74, 90); check(getp(cut) > 40000, "right-click brings the factory number back"); shot(e, dir, "controller3");
        { // the two preset buttons: taught like a knob, a press steps along the quick menu, letting go does nothing
          IStream* keep; CreateStreamOnHGlobal(nullptr, TRUE, &keep); plug->SaveRestoreState(keep, TRUE); auto every = [&] { std::vector<int> v; for (int i = 0; i < plug->Info->NumParams; ++i) v.push_back(getp(i)); return v; }; auto press = [&](int n) { cc(n, 127); pump(80); cc(n, 0); pump(80); };
          click(e, 970, 446); pump(40); press(23); pump(120); click(e, 726, 446); pump(40); press(24); pump(120); shot(e, dir, "controller4"); const auto was = every();
          press(23); const auto first = every(); press(23); const auto second = every(); press(24); check(first != was && second != first && every() == first, "buttons taught as Next and Previous preset step through the presets, once a press");
          cc(74, 1); cc(74, 64); check(std::abs(getp(cut) - 64 * 65536 / 127) < 900, "and the knobs still work beside them");
          click(e, 970, 446); pump(40); click(e, 970, 446); pump(40); click(e, 726, 446); pump(40); click(e, 726, 446); pump(40); const auto now = every(); press(23); press(24); check(every() == now, "a second click while a button waits takes it away");
          LARGE_INTEGER z{}; keep->Seek(z, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(keep, FALSE); keep->Release(); pump(60); }
        click(e, 1068, 94);
    }
    { // a WAV dropped on the wave editor becomes the wave
        const char* file = "C:\\cycle.wav"; std::vector<unsigned char> d; auto u32 = [&](unsigned v) { for (int i = 0; i < 4; ++i) d.push_back((unsigned char)(v >> (8 * i))); }; auto txt = [&](const char* t) { d.insert(d.end(), t, t + 4); }; txt("RIFF"); u32(36 + 1200); txt("WAVE"); txt("fmt "); u32(16); u32(1 | 1 << 16); u32(44100); u32(88200); u32(2 | 16 << 16); txt("data"); u32(1200); for (int i = 0; i < 600; ++i) { const int v = (int)(20000 * sin(2 * 3.14159265 * 3 * i / 600)); d.push_back((unsigned char)v); d.push_back((unsigned char)(v >> 8)); }
        HANDLE f = CreateFileA(file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD n; WriteFile(f, d.data(), (DWORD)d.size(), &n, nullptr); CloseHandle(f); click(e, 420, 170); setp("Osc 2 Wave", 0);
        const size_t bytes = sizeof(DROPFILES) + strlen(file) + 2; HGLOBAL g = GlobalAlloc(GHND, bytes); auto* df = (DROPFILES*)GlobalLock(g); df->pFiles = sizeof(DROPFILES); strcpy((char*)(df + 1), file); GlobalUnlock(g); SendMessageA(e, WM_DROPFILES, (WPARAM)g, 0); pump(60); shot(e, dir, "wavefile"); check(getp(param("Osc 2 Wave")) == (int)std::lround(65536 * .8), "a WAV dropped on the wave editor becomes the wave"); click(e, 1068, 94);
    }
    { // LFO 2 and 3 behind their tabs
        click(e, 888, 299); dragTo(e, {{778, 445}, {778, 410}}); check(getp(param("LFO 2 Amount A")) > 36000, "LFO 2 has its own page"); setp("LFO 2 Target A", 4 / 24.f); pump(60); shot(e, dir, "lfo2"); click(e, 912, 299); dragTo(e, {{878, 445}, {878, 480}}); check(getp(param("LFO 3 Amount B")) < 28000, "and so has LFO 3"); click(e, 864, 299); setp("LFO 2 Target A", 0); setp("LFO 2 Amount A", .5f); setp("LFO 3 Amount B", .5f);
        { // the light on the Cutoff's ring stands where the filter is, and goes with it (1.17)
          const int look = argc > 3 ? atoi(argv[3]) : 0; const COLORREF lamp = look == 2 ? RGB(40, 96, 200) : look == 1 ? RGB(150, 190, 235) : RGB(150, 200, 255); // ui/Skins.h
          auto place = [&](int ms) { render(ms); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); HDC dc = GetDC(e); double at = 0; int n = 0; for (int k = 0; k <= 540; ++k) { const double w = (135 + k * .5) * 3.14159265 / 180; if (GetPixel(dc, (int)floor(84 + 52 * cos(w)), (int)floor(404 + 52 * sin(w))) == lamp) { at += k / 540.; ++n; } } ReleaseDC(e, dc); return n ? at / n : -1; }; // 0..1 along the ring, or -1: no light
          IStream* was = nullptr; CreateStreamOnHGlobal(nullptr, TRUE, &was); plug->SaveRestoreState(was, TRUE); for (const char* k : {"Filter Key Track", "Velocity to Filter", "LFO to Filter", "Reverb Mix", "Delay Mix"}) setp(k, 0); setp("Filter Envelope", .5f); setp("Filter Cutoff", .5f); render(4000); /* the last sound may ring long */
          const double none = place(10); on(1, 6000); render(100); const double still = place(10); shot(e, dir, "filterlight"); setp("LFO 2 Target A", 4 / 24.f); setp("LFO 2 Amount A", .8f); setp("LFO 2 Sync", 0); setp("LFO 2 Rate", .5f); double low = 9, high = -9; for (int k = 0; k < 60; ++k) { const double x = place(37); if (x >= 0) { low = std::min(low, x); high = std::max(high, x); } } shot(e, dir, "filterlightlfo");
          plug->Voice_Release(handles[1]); render(1500); const double gone = place(10); LARGE_INTEGER zero{}; was->Seek(zero, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(was, FALSE); was->Release(); render(50); pump(60);
          printf("      the light on the Cutoff's ring: %.2f in silence, %.3f under a plain note, %.2f to %.2f with an LFO, %.2f after it\n", none, still, low, high, gone); check(none < 0 && std::fabs(still - .5) < .02 && low < .35 && high > .65 && gone < 0, "a light on the Cutoff's ring shows where the filter is"); }
        auto pick = [&](int y, int nth) { for (int i = 0; i < nth; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 778, y); }; const int wave = param("LFO 2 Wave"), tempo = param("LFO 2 Sync");
        click(e, 888, 299); pick(328, 6); pick(356, 2); const bool last = getp(wave) == 65536 && getp(tempo) == 65536; POINT m{778, 356}; ClientToScreen(e, &m); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, -120), MAKELPARAM(m.x, m.y)); const int next = getp(tempo); shot(e, dir, "rise");
        pick(356, 13); const int song = getp(tempo); printf("      wave %d, tempo %d, then %d and %d\n", getp(wave), last, next, song); check(last && next == 65536 / 15 && std::abs(song - 11 * 65536 / 15) < 2, "an LFO's menus have Rise at the end of the waves, 8 bars right after Free and the song's bars below"); setp("LFO 2 Wave", 0);
        { // a touchpad sends one notch of a wheel in many small parts: rounded one by one they moved no list (until 1.16)
          auto roll = [&](int x, int y, int parts, int by) { POINT at{x, y}; ClientToScreen(e, &at); for (int i = 0; i < parts; ++i) SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, by), MAKELPARAM(at.x, at.y)); }; setp("LFO 2 Sync", 0); roll(778, 356, 1, -120); const int whole = getp(tempo); setp("LFO 2 Sync", 0); roll(778, 356, 9, -12); const int almost = getp(tempo); roll(778, 356, 1, -12); const int parts = getp(tempo); setp("LFO 2 Sync", 0);
          auto list = [&](int n, int by) { roll(700, 300, 200, 120); roll(700, 300, n, by); SendMessageA(e, WM_MOUSELEAVE, 0, 0); pump(60); UpdateWindow(e); return grab(e); }; click(e, 716, 36); calm(e); const auto top = list(0, 0), one = list(1, -120), ten = list(10, -12);
          printf("      a notch of the wheel in ten parts: a tempo goes from 0 to %d after nine, %d after ten (%d in one), the list %s\n", almost, parts, whole, ten == one ? "goes as far as with one notch" : ten == top ? "stays" : ("goes somewhere else, " + differ(e, one, ten)).c_str()); click(e, 789, 36); check(almost == 0 && parts == whole && whole > 0 && one != top && ten == one, "a touchpad's small steps add up"); }
        click(e, 864, 299); // 1.17
    }
    { // undo, redo, typed values, preset files
        { // FL Studio's own ways with a knob (1.17): Ctrl and a drag for fine steps, Alt and a click or the middle button to set it back. Anywhere else Ctrl changes nothing about a click
          auto alt = [](bool down) { BYTE k[256]; GetKeyboardState(k); k[VK_MENU] = down ? 0x80 : 0; SetKeyboardState(k); }; auto turned = [&](int held) { setp("Filter Cutoff", .4f); const int a = getp(cut); dragTo(e, {{96, 400}, {96, 390}, {96, 370}}, held); return getp(cut) - a; };
          const int plain = turned(0), fine = turned(MK_CONTROL), shift = turned(MK_SHIFT); const bool shut = !GetWindow(e, GW_CHILD); printf("      a drag of 30 pixels: %d, with Ctrl %d, with Shift %d\n", plain, fine, shift); check(plain > 5000 && fine > 100 && fine < plain / 4 && std::abs(fine - shift) < 3 && shut, "Ctrl and a drag turns a knob in fine steps, and opens no box");
          int now = 0; setp("Filter Cutoff", 0); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(96, 400)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(96, 400)); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(96, 400)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(96, 400)); const int home = getp(cut);
          setp("Filter Cutoff", .3f); alt(true); click(e, 96, 400); now = getp(cut); setp("Filter Cutoff", .3f); click(e, 526, 36); alt(false); const bool stepped = std::abs(getp(cut) - 19661) > 2; click(e, 629, 36); check(std::abs(now - home) < 2 && home > 1000 && stepped, "Alt and a click sets a knob back, and on a button it is a click"); setp("Filter Cutoff", .3f); SendMessageA(e, WM_MBUTTONDOWN, MK_MBUTTON, MAKELPARAM(96, 400)); SendMessageA(e, WM_MBUTTONUP, 0, MAKELPARAM(96, 400)); check(std::abs(getp(cut) - home) < 2, "and so does the middle button");
          POINT m{96, 400}; ClientToScreen(e, &m); auto roll = [&](int held) { setp("Filter Cutoff", .4f); const int a = getp(cut); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(held, 120), MAKELPARAM(m.x, m.y)); return getp(cut) - a; }; const int notch = roll(0), little = roll(MK_CONTROL); check(notch > 0 && little > 0 && little < notch / 4, "the wheel takes Ctrl for fine steps too"); setp("Filter Cutoff", .3f); ctrlClick(e, 526, 36); const bool next = std::abs(getp(cut) - 19661) > 2; click(e, 629, 36); check(next && std::abs(getp(cut) - 19661) < 2, "Ctrl and a click on a button is a click"); }
        const int c0 = getp(cut); dragTo(e, {{96, 400}, {96, 390}, {96, 430}}); const int c1 = getp(cut); click(e, 629, 36); const int c2 = getp(cut); click(e, 653, 36); check(c1 != c0 && std::abs(c2 - c0) < 2 && std::abs(getp(cut) - c1) < 2, "undo and redo a knob");
        char was[65], now[65]; const int dt = param("Osc 1 Detune"), d0 = getp(dt); click(e, 526, 36); click(e, 629, 36); check(std::abs(getp(dt) - d0) < 2, "one undo brings back the sound before a preset change"); (void)was; (void)now;
        ctrlClick(e, 96, 400); HWND box = GetWindow(e, GW_CHILD); check(box != nullptr, "Ctrl+click opens a value box"); if (box) { SetWindowTextA(box, "1.5 kHz"); shot(e, dir, "typing"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); char v[64]; plug->GetName(FPN_ParamValue, cut, getp(cut), v); check(!strcmp(v, "1.50 kHz") && !GetWindow(e, GW_CHILD), "a typed value is used"); }
        IStream* t; CreateStreamOnHGlobal(nullptr, TRUE, &t); plug->SaveRestoreState(t, TRUE); HGLOBAL hg; GetHGlobalFromStream(t, &hg); const char* raw = (const char*)GlobalLock(hg); int n; memcpy(&n, raw, 4); const wchar_t* file = L"C:\\\u00c4\u00e4ni testi.tapparsaw"; HANDLE f = CreateFileW(file, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD w2; WriteFile(f, raw + 4, n, &w2, nullptr); CloseHandle(f); GlobalUnlock(hg); t->Release();
        setp("Filter Cutoff", .9f); const size_t bytes = sizeof(DROPFILES) + (wcslen(file) + 2) * 2; HGLOBAL dh = GlobalAlloc(GHND, bytes); auto* df = (DROPFILES*)GlobalLock(dh); df->pFiles = sizeof(DROPFILES); df->fWide = TRUE; wcscpy((wchar_t*)(df + 1), file); GlobalUnlock(dh); SendMessageA(e, WM_DROPFILES, (WPARAM)dh, 0); char v[64]; plug->GetName(FPN_ParamValue, cut, getp(cut), v); check(!strcmp(v, "1.50 kHz"), "dropping a preset file loads it, umlauts included"); shot(e, dir, "ownpreset");
        wchar_t docs[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs); const std::wstring lib = std::wstring(docs) + L"\\TapparSAW\\Presets";
        auto exists = [](const std::wstring& p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; };
        auto drop = [&](const wchar_t* path) { const size_t b = sizeof(DROPFILES) + (wcslen(path) + 2) * 2; HGLOBAL g = GlobalAlloc(GHND, b); auto* x = (DROPFILES*)GlobalLock(g); x->pFiles = sizeof(DROPFILES); x->fWide = TRUE; wcscpy((wchar_t*)(x + 1), path); GlobalUnlock(g); SendMessageA(e, WM_DROPFILES, (WPARAM)g, 0); pump(10); };
        auto writeAll = [](const wchar_t* path, const std::string& d) { HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); DWORD k; WriteFile(h, d.data(), (DWORD)d.size(), &k, nullptr); CloseHandle(h); };
        check(exists(lib + L"\\\u00c4\u00e4ni testi.tapparsaw"), "a dropped preset is added to My presets");
        const std::wstring half = lib + L"\\Half \xD800 letter.tapparsaw"; writeAll(half.c_str(), "x"); if (exists(half)) printf("      a file whose name is no text lies among the presets from here on\n"); // Windows allows it (Wine doesn't) and C++'s own text can't hold it: every menu and list must pass it over
        { // Save > New category..., then the name
          for (int k = 0; k < kCats + 2; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 569, 36); // My presets, the built-in categories, New category
          HWND box = GetWindow(e, GW_CHILD); bool ok = box != nullptr; if (box) { SetWindowTextW(box, L"Test Pads"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); }
          box = GetWindow(e, GW_CHILD); ok &= box != nullptr; if (box) { RECT b, w; GetWindowRect(box, &b); GetWindowRect(e, &w); const float mid = (b.top + b.bottom) / 2.f - w.top; printf("      the box for a name: its middle at %.1f of the window, %d high\n", mid, (int)(b.bottom - b.top)); ok &= std::fabs(mid - 36) < 1.6f; SetWindowTextW(box, L"Glass Test"); shot(e, dir, "naming"); SendMessageA(box, WM_KEYDOWN, VK_RETURN, 0); pump(30); }
          std::string saved; { HANDLE h = CreateFileW((lib + L"\\Test Pads\\Glass Test.tapparsaw").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); char b[65536]; DWORD k = 0; if (h != INVALID_HANDLE_VALUE) { ReadFile(h, b, sizeof b, &k, nullptr); CloseHandle(h); } saved.assign(b, k); }
          check(ok && !GetWindow(e, GW_CHILD) && saved.size() > 100 && saved.compare(saved.size() - 4, 4, "TSMT") == 0 && saved.find("Test Pads") != std::string::npos, "Save makes a new category and keeps the sound in it, category written inside");
          shot(e, dir, "saved"); }
        { // copy as text, change something, paste it back
          // Another program has the clipboard open for a moment each time, as Windows' own clipboard history does after a copy: up to 1.16 the copy was lost with a beep then, and a paste found no preset
          auto busy = [] { std::atomic<bool> has{false}; std::thread t([&has] { const HWND w = CreateWindowExA(0, "STATIC", "", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr); for (int k = 0; k < 100 && !OpenClipboard(w); ++k) Sleep(10); has = true;
              Sleep(400); CloseClipboard(); DestroyWindow(w); // from before the menu opens until after its item has run: a real Windows opens and closes it within a few milliseconds, too soon for anybody who waits to see it
              for (int k = 0; k < 50; ++k) { if (const HWND m = FindWindowA("#32770", nullptr)) { char words[120] = ""; GetDlgItemTextA(m, 0xFFFF, words, sizeof words); printf("      a message came: %s\n", words); PostMessageA(m, WM_CLOSE, 0, 0); Sleep(100); } Sleep(10); } }); while (!has) Sleep(1); return t; }; // a message that says what went wrong goes again, or the test would wait for a hand
          setp("Filter Cutoff", .3f); const int before = getp(cut);
          for (int k = 0; k < kCats + 6; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); std::thread first = busy(); const DWORD t0 = GetTickCount(); rclick(e, 414, 36); const DWORD took = GetTickCount() - t0; first.join(); // the quick menu: Init, the categories, My presets, Test Pads, Share, Share category, Copy
          std::string clip; bool open = false; for (int k = 0; k < 50 && !(open = OpenClipboard(nullptr)); ++k) Sleep(10); if (open) { if (HANDLE hc = GetClipboardData(CF_UNICODETEXT)) { const wchar_t* p = (const wchar_t*)GlobalLock(hc); for (; p && *p; ++p) clip += (char)*p; GlobalUnlock(hc); } CloseClipboard(); }
          setp("Filter Cutoff", .8f);
          for (int k = 0; k < kCats + 7; ++k) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); std::thread again = busy(); click(e, 500, 36); again.join(); // ... Paste, from the arrow beside the name
          printf("      preset text with two waves from files: %zu characters, copied after %lu ms\n", clip.size(), took); check(clip.rfind("TapparSAW:", 0) == 0 && clip.size() < 4000 && getp(cut) == before, "a preset goes out as text and comes back from it, also while another program looks into the clipboard"); }
        { // a whole category in one file, as a friend would send it
          IStream* t2; CreateStreamOnHGlobal(nullptr, TRUE, &t2); setp("Filter Cutoff", .25f); const int want = getp(cut); plug->SaveRestoreState(t2, TRUE); HGLOBAL g2; GetHGlobalFromStream(t2, &g2); const char* r2 = (const char*)GlobalLock(g2); int n2; memcpy(&n2, r2, 4); const std::string state(r2 + 4, n2); GlobalUnlock(g2); t2->Release();
          auto u32 = [](uint32_t v) { return std::string((const char*)&v, 4); }; auto txt = [](const std::string& x) { const uint16_t n = (uint16_t)x.size(); return std::string((const char*)&n, 2) + x; };
          auto named = [&](const char* n) { std::string s = state; std::memset(&s[16], 0, 32); std::memcpy(&s[16], n, strlen(n)); const std::string meta = txt("Neon Friends") + txt("") + txt(""); return s + meta + u32((uint32_t)meta.size()) + "TSMT"; };
          const std::string one = named("Shared One"), two = named("Shared Two"); const std::string pack = "TSPK" + u32(1) + txt("Neon Friends") + txt("") + txt("") + u32(2) + u32((uint32_t)one.size()) + one + u32((uint32_t)two.size()) + two;
          writeAll(L"C:\\Friends.tapparsaw", pack); setp("Filter Cutoff", .9f); drop(L"C:\\Friends.tapparsaw");
          check(exists(lib + L"\\Neon Friends\\Shared One.tapparsaw") && exists(lib + L"\\Neon Friends\\Shared Two.tapparsaw") && getp(cut) == want, "dropping a category file adds all its sounds under their category and plays the first");
          drop(L"C:\\Friends.tapparsaw"); check(!exists(lib + L"\\Neon Friends\\Shared One 2.tapparsaw"), "dropping it again adds nothing twice");
          const std::string meta = txt("bass") + txt("") + txt(""); writeAll(L"C:\\Deep One.tapparsaw", state + meta + u32((uint32_t)meta.size()) + "TSMT"); drop(L"C:\\Deep One.tapparsaw");
          check(exists(lib + L"\\Bass\\Deep One.tapparsaw"), "a shared Bass sound lands with your own Bass sounds"); shot(e, dir, "shared");
          const std::string cutName = named("Half\xC3\xA4\xC3"), device = named("Con"); setp("Filter Cutoff", .7f);
          writeAll(L"C:\\Odd names.tapparsaw", "TSPK" + u32(1) + txt("Aux") + txt("") + txt("") + u32(2) + u32((uint32_t)cutName.size()) + cutName + u32((uint32_t)device.size()) + device); drop(L"C:\\Odd names.tapparsaw");
          check(exists(lib + L"\\Aux_\\Half\u00e4.tapparsaw") && exists(lib + L"\\Aux_\\Con_.tapparsaw") && getp(cut) == want, "names cut in a letter, and names Windows keeps for its devices, still make files"); }
        { // a name that another preset of yours has: a menu asks before anything is replaced (1.17). Up from nowhere is its last line
          auto at = [&](const wchar_t* more) { return lib + L"\\\u00c4\u00e4ni testi" + more + L".tapparsaw"; };
          auto bytes = [&](const wchar_t* more) { std::vector<char> b(65536); DWORD k = 0; HANDLE h = CreateFileW(at(more).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (h != INVALID_HANDLE_VALUE) { ReadFile(h, b.data(), (DWORD)b.size(), &k, nullptr); CloseHandle(h); } return std::string(b.data(), k); };
          auto save = [&](std::initializer_list<int> keys) { PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 569, 36); HWND n = GetWindow(e, GW_CHILD); if (!n) return false; // into My presets
              const UINT_PTR guard = SetTimer(nullptr, 0, 3000, [](HWND, UINT, UINT_PTR, DWORD) { EndMenu(); }); // a menu nobody expects must not hold the test up
              SetWindowTextW(n, L"\u00c4\u00e4ni testi"); SendMessageA(n, WM_KEYDOWN, VK_RETURN, 0); for (int k : keys) PostMessageA(e, WM_KEYDOWN, k, 0); pump(60); KillTimer(nullptr, guard); return !GetWindow(e, GW_CHILD); };
          const std::string mine = bytes(L""); click(e, 526, 36); bool ok = !mine.empty() && save({VK_ESCAPE}) && bytes(L"") == mine && !exists(at(L" 2")); ok &= save({VK_UP, VK_RETURN}) && bytes(L"") == mine && bytes(L" 2").size() > 100;
          check(ok, "a name another preset has: Esc saves nothing, and Save as gives the new one a number"); click(e, 526, 36); const bool over = save({VK_UP, VK_UP, VK_RETURN}); const std::string now = bytes(L""); setp("Filter Cutoff", .33f); const bool own = save({});
          check(over && now != mine && own && bytes(L"") != now && !exists(at(L" 3")), "Replace it replaces it, and a preset's own name asks nothing"); DeleteFileW(at(L" 2").c_str()); }
    }
    { // the keyboard under the window: its button, notes from the mouse, keys that light for FL's notes, the two wheels, and drawing in parts
        RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Keyboard octave"); SetWindowPos(w, nullptr, 0, 0, 1120, 780, SWP_NOMOVE | SWP_NOZORDER);
        RECT a; GetClientRect(e, &a); click(e, 1060, 658); pump(60); RECT b; GetClientRect(e, &b); printf("      window height %ld, with the keyboard %ld\n", a.bottom, b.bottom); check(a.bottom == 672 && b.bottom == 780, "the Keyboard button opens the keyboard under the window");
        clean->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(clean, FALSE); render(200); const int k0 = kills;
        size_t o = out.size(); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(637, 742)); render(60); const double c4 = band(261.63, o + 6000, 8192);
        o = out.size(); SendMessageA(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(669, 742)); render(60); const double d4 = band(293.66, o + 6000, 8192), c4after = band(261.63, o + 6000, 8192);
        SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(669, 742)); render(300); o = out.size(); render(40); double tail = 0; for (size_t i = o; i < out.size(); ++i) tail = std::max(tail, (double)std::fabs(out[i]));
        printf("      C4 %.3f, then D4 %.3f with C4 at %.4f, after letting go %.5f\n", c4, d4, c4after, tail); check(c4 > .01 && d4 > .01 && c4after < d4 / 8 && tail < 1e-3 && kills == k0, "a click plays a key, sliding plays the next, letting go ends it, and FL's voices are left alone");
        auto px = [&](int x, int y) { UpdateWindow(e); HDC dc = GetDC(e); const COLORREF c = GetPixel(dc, x, y); ReleaseDC(e, dc); return c; };
        on(1, 6400); P[1].InitLevels.Pitch = 400; P[1].FinalLevels.Pitch = 400; plug->Voice_Kill(handles[1]); handles[1] = plug->TriggerVoice(&P[1], 1); render(10); SendMessageA(e, WM_TIMER, 1, 0); pump(60); const COLORREF both = px(701, 762); plug->Voice_Release(handles[1]); render(300); // both counted from C5
        on(1, 6400); render(10); SendMessageA(e, WM_TIMER, 1, 0); pump(60); const COLORREF lit = px(701, 762); plug->Voice_Release(handles[1]); render(10); SendMessageA(e, WM_TIMER, 1, 0); pump(60); const COLORREF unlit = px(701, 762); render(300);
        printf("      E4 key while FL plays it %06lx, after %06lx\n", lit, unlit); const COLORREF accent = argc > 3 && atoi(argv[3]) == 2 ? RGB(190, 75, 0) : RGB(247, 130, 32); /* the look's own accent, ui/Skins.h */ check(lit == accent && both == accent && GetBValue(unlit) > 200, "a note FL plays lights its key");
        setp("Filter Cutoff", .3f); on(1, 6900); render(60); o = out.size(); render(40); const double shut = level(2640, o, 8192); dragTo(e, {{65, 750}, {65, 720}, {65, 690}}); render(60); o = out.size(); render(40); const double open = level(2640, o, 8192);
        SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(31, 748)); SendMessageA(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(31, 718)); render(60); o = out.size(); render(40); const double bent = level(493.88, o, 8192), straight = level(440, o, 8192);
        SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(31, 718)); render(60); o = out.size(); render(40); const double back = level(440, o, 8192);
        printf("      2640 Hz with the mod wheel down %.4f, up %.4f; bent: 494 Hz %.3f, 440 Hz %.4f; let go: 440 Hz %.3f\n", shut, open, bent, straight, back);
        check(open > 3 * shut, "the mod wheel opens the filter"); check(bent > 10 * straight && back > .01, "the pitch wheel bends two semitones and springs back when let go");
        SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(65, 750)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(65, 750)); render(60); o = out.size(); render(40); check(level(2640, o, 8192) < 1.5 * shut, "a double-click puts the mod wheel back to zero"); plug->Voice_Release(handles[1]); render(200);
        click(e, 143, 728); pump(30); shot(e, dir, "keyboard"); // an octave up
        pump(6500); for (int x = 20; x < 1100; x += 41) { SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(x, 740)); UpdateWindow(e); } on(1, 6200); /* after the last note on the hint line has gone */ for (int i = 0; i < 8; ++i) { render(6); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); } plug->Voice_Release(handles[1]); for (int i = 0; i < 200; ++i) { render(6); SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); }
        SendMessageA(e, WM_MOUSELEAVE, 0, 0); pump(60); UpdateWindow(e); const auto part = grab(e); shot(e, dir, "kbpart"); click(e, 104, 728); click(e, 143, 728); pump(60); UpdateWindow(e); const auto whole = grab(e); shot(e, dir, "kbwhole"); // octave down and up: all of it drawn again
        size_t diff = 0; int x0 = 9999, y0 = 9999, x1 = -1, y1 = -1; for (size_t i = 0; i < std::min(part.size(), whole.size()); ++i) if ((part[i] & 0xFFFFFF) != (whole[i] & 0xFFFFFF) && !((i % 1120) >= 600 && (i % 1120) < 660 && i / 1120 < 56)) { ++diff; const int x = (int)(i % 1120), y = (int)(i / 1120); x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y); }
        if (diff) printf("      differences between %d,%d and %d,%d\n", x0, y0, x1, y1); RECT c; GetClientRect(e, &c);
        printf("      %zu pixels differ with the keyboard shown\n", diff); check(part.size() == whole.size() && diff == 0, "drawing the keyboard in parts leaves the same picture as drawing it all");
        plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); e = plug->EditorHandle; pump(60); GetClientRect(e, &c); check(c.bottom == 780, "a window opened later has the keyboard too");
        click(e, 1060, 658); pump(60); GetClientRect(e, &c); check(c.bottom == 672, "and the button hides it again"); SetWindowPos(w, nullptr, 0, 0, 1120, 672, SWP_NOMOVE | SWP_NOZORDER); RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Keyboard octave");
    }
    { // the taller window (1.18): more presets in view, and the list under every other page
        auto all = [] { std::vector<int> v; for (int i = 0; i < plug->Info->NumParams; ++i) v.push_back(getp(i)); return v; }; auto high = [&] { RECT r; GetClientRect(e, &r); return (int)r.bottom; };
        const auto was = all(); SetWindowPos(w, nullptr, 0, 0, 1120, 1010, SWP_NOMOVE | SWP_NOZORDER); click(e, 950, 658); pump(60); check(high() == 902, "the Preset list button makes the window taller");
        click(e, 716, 36); pump(40); HWND find = GetWindow(e, GW_CHILD); if (find) SetWindowTextA(find, ""); pump(100); click(e, 278, 93); pump(40); shot(e, dir, "tall"); click(e, 440, 708); pump(40); const auto low = all(); click(e, 660, 708); pump(40); const auto right = all(); check(low != was && right != low, "it shows 25 rows of two presets, and a click loads one");
        const auto top = grab(e); dragTo(e, {{787, 150}, {787, 400}, {787, 715}}); pump(40); const auto end = grab(e); check(top != end, "the bar beside the list can be dragged"); dragTo(e, {{787, 715}, {787, 146}}); pump(40); const auto first = grab(e); dragTo(e, {{775, 160}, {775, 300}, {775, 420}}); pump(40); shot(e, dir, "tallletters"); check(grab(e) != first, "the letters beside it go to theirs"); dragTo(e, {{787, 400}, {787, 146}}); pump(40);
        { // Recent keeps its order while one steps through it, although every sound that is tried becomes the newest
          click(e, 80, 378); pump(40); const auto here = all(); click(e, 527, 36); pump(40); const auto next = all(); click(e, 527, 36); pump(40); const auto after = all(); click(e, 302, 36); pump(40); const auto back = all(); shot(e, dir, "tallrecent"); check(next != here && after != next && back == next, "the arrows walk through Recent, there and back"); click(e, 280, 93); pump(40); }
        auto calmPart = [&](const char* what) { for (POINT q : {POINT{400, 600}, POINT{680, 623}, POINT{120, 700}, POINT{960, 560}}) { SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(q.x, q.y)); pump(40); } SendMessageA(e, WM_MOUSELEAVE, 0, 0); pump(60); calm(e); const auto part = grab(e); RedrawWindow(e, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); const auto whole = grab(e); if (part != whole) printf("      %s: they differ at %s\n", what, differ(e, part, whole).c_str()); return part == whole; };
        click(e, 789, 36); pump(40); for (const char* k : {"Filter Attack Curve", "Filter Decay Curve", "Amp Decay Curve"}) setp(k, .5f); setp("Filter Attack", 0); setp("Filter Decay", .5f); setp("Filter Sustain", .1f); pump(60); shot(e, dir, "tallsynth"); // the envelopes as curves: points to drag, and the bars that bend them
        const int decay = param("Filter Decay"), sustain = param("Filter Sustain"), bent = param("Filter Decay Curve"); const int d0 = getp(decay), s0 = getp(sustain); const POINT at = envelopePoint(1, d0 / 65536., s0 / 65536.); dragTo(e, {at, {at.x + 12, at.y - 20}, {at.x + 24, at.y - 40}}); pump(40); check(getp(decay) > d0 + 2000 && getp(sustain) > s0 + 8000, "a point of the envelope's curve sets Decay and Sustain at once");
        dragTo(e, {{500, 481}, {490, 481}, {478, 481}}); pump(40); const int left = getp(bent); shot(e, dir, "tallbent"); dragTo(e, {{478, 481}, {490, 481}, {503, 481}}); pump(40); printf("      the bar for Decay curve: %.2f to the left, %.2f in the middle\n", left / 65536., getp(bent) / 65536.); check(left < 20000 && getp(bent) == 32768, "the Decay curve bar bends it, and its middle is easy to hit");
        bool parts = calmPart("Synth"); for (int x : {716, 878, 954, 1013}) { click(e, x, 36); pump(40); parts &= calmPart(x == 716 ? "Presets" : x == 878 ? "Sequencer" : x == 954 ? "Morph" : "FX"); } check(parts, "every tall page drawn in parts leaves the same picture as drawn whole"); shot(e, dir, "tallfx");
        click(e, 1060, 888); pump(60); check(high() == 1010, "the keyboard goes under it"); shot(e, dir, "tallkeys"); click(e, 1060, 888); pump(60); click(e, 950, 888); pump(60); check(high() == 672, "and the button brings the lower window back"); clean->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(clean, FALSE); render(200); SetWindowPos(w, nullptr, 0, 0, 1120, 672, SWP_NOMOVE | SWP_NOZORDER);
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
    { // several windows open at once: the size, the look and the keyboard belong to all of them. And FL may close a window while one of its menus is open (1.17)
        TFruityPlug* other = make(&h, 45); HWND w2 = CreateWindowA("H", "host 2", WS_POPUP | WS_VISIBLE, 40, 40, 1120, 672, 0, 0, 0, 0);
        plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); other->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w2); HWND a = plug->EditorHandle, b = other->EditorHandle; pump(80); click(a, 715, 36); click(b, 715, 36); pump(80); // both on the Browser: a window opens where it was left (1.22)
        auto wide = [](HWND p) { RECT r; GetClientRect(p, &r); return (int)r.right; };
        auto field = [](HWND p) { HWND f = GetWindow(p, GW_CHILD); RECT r{}; if (f) { GetWindowRect(f, &r); MapWindowPoints(nullptr, p, (POINT*)&r, 2); } return r; }; // the search box of the Presets page
        auto size = [&](HWND on, float now, int place) { for (int k : {VK_DOWN, VK_DOWN, VK_RIGHT}) PostMessageA(on, WM_KEYDOWN, k, 0); for (int k = 0; k < place; ++k) PostMessageA(on, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(on, WM_KEYDOWN, VK_RETURN, 0); click(on, (int)(1073 * now), (int)(36 * now)); pump(120); };
        const RECT was = field(a); size(a, 1, 2); const RECT fa = field(a), fb = field(b); auto grown = [&](const RECT& r) { return std::abs(r.left - was.left * 1.5) < 2 && std::abs(r.top - was.top * 1.5) < 4 && std::abs((r.right - r.left) - (was.right - was.left) * 1.5) < 3; };
        printf("      150 %% picked in one window: %d and %d wide; the search box from %ld to %ld and %ld\n", wide(a), wide(b), (long)was.left, (long)fa.left, (long)fb.left); shot(b, dir, "other150");
        check(wide(a) == 1680 && wide(b) == 1680, "a size picked in one window is every open window's"); check(grown(fa) && grown(fb), "and their search boxes go along");
        size(b, 1.5f, 0); const RECT ga = field(a); check(wide(a) == 1120 && wide(b) == 1120 && ga.left == was.left && ga.right == was.right, "and back");
        { // the corner at the bottom right is dragged (1.17): the window follows the mouse and keeps its shape, the others go along at their next look, and the size is kept for the next time
            auto tall = [](HWND p) { RECT r; GetClientRect(p, &r); return (int)r.bottom; }; auto kept = [] { DWORD v = 0, n = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", RRF_RT_REG_DWORD, nullptr, &v, &n); return (int)v; };
            auto pull = [&](int byX, int byY) { const int x = wide(a) - 5, y = tall(a) - 5; std::vector<POINT> way; for (int i = 0; i <= 8; ++i) way.push_back({x + byX * i / 8, y + byY * i / 8}); dragTo(a, way); }; const int base = tall(a); h.fitted = 0;
            pull(500, base * 500 / 1120); const int w1 = wide(a), h1 = tall(a), k1 = kept(); pump(120); const int w2_ = wide(b); const RECT fb2 = field(b); shot(a, dir, "corner"); const auto all = grab(a); RedrawWindow(a, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); const bool whole = all == grab(a);
            h.grabs = w; pull(-300, -base * 300 / 1120); h.grabs = nullptr; const int w3 = wide(a); pull(5000, 3000); const int w4 = wide(a); const float big = w4 / 1120.f; click(a, (int)(789 * big), (int)(36 * big)); pull(-6000, -5000); pump(120); const RECT fc = field(b); const int w5 = wide(a), k5 = kept(); click(a, 715, 36); pump(60);
            printf("      the corner by 500 to the right: %d x %d (%d %%), the other window %d; back by 300, with a host that takes the mouse: %d; as far as it goes: %d and %d; FL was told %d times\n", w1, h1, k1, w2_, w3, w4, w5, h.fitted);
            check(std::abs(w1 - 1620) < 12 && std::abs(h1 * 1120. / base - w1) < 3 && k1 == (int)std::lround(w1 / 11.2) && w2_ == w1 && std::abs(fb2.left - was.left * w1 / 1120.) < 2 && whole, "the corner sizes the window under the mouse, and every open one goes along");
            check(std::abs(w3 - (w1 - 300)) < 12 && w4 == 3360 && w5 == 1120 && k5 == 100 && fc.left == was.left && wide(b) == 1120 && h.fitted > 20, "also when FL takes the mouse for a moment, and never beyond 100 and 300 %");
        }
        // The keyboard is hidden or shown in one window, and the other has to draw itself before its own next look at things. Until 1.16 it threw its picture away while it was still drawing into it
        bool same = true; for (int k = 0; k < 4; ++k) { click(a, 1060, 658); RedrawWindow(b, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); RECT ra, rb; GetClientRect(a, &ra); GetClientRect(b, &rb); same &= ra.bottom == rb.bottom; const auto kept = grab(b); other->Dispatcher(FPD_ShowEditor, 0, 0); other->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w2); b = other->EditorHandle; pump(60); same &= kept == grab(b); }
        check(same, "a window that has to draw itself just when another one hid the keyboard draws all of itself at its new size");
        static TFruityPlug* closing; closing = other; bool gone = true;
        for (int k = 0; k < 6; ++k) { const int spot[6][3] = {{1073, 36, 0}, {526, 36, 0}, {303, 36, 0}, {400, 163, 1}, {526, 36, 0}, {1073, 36, 0}}; // the settings, Save, the kind, a preset's own menu
            SetTimer(nullptr, 0, 40, [](HWND, UINT, UINT_PTR id, DWORD) { KillTimer(nullptr, id); closing->Dispatcher(FPD_ShowEditor, 0, 0); });
            (spot[k][2] ? rclick : click)(b, spot[k][0], spot[k][1]); pump(80); gone &= !other->EditorHandle && !IsWindow(b); other->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w2); b = other->EditorHandle; pump(30); }
        check(gone, "FL can close the window while one of its menus is open"); RedrawWindow(b, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); other->DestroyObject(); DestroyWindow(w2); plug->Dispatcher(FPD_ShowEditor, 0, 0);
    }
    { TFruityPlug* other = make(&h, 46); keys(other); other->DestroyObject(); }

    { // on every page, drawing only what changed leaves the same picture as drawing everything, after a chord, a phrase and the mouse have moved things in it; and what that costs (1.17: until then nearly all of the page was drawn for every move of the level meter)
        clean->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(clean, FALSE); setp("Reverb Mix", .3f); setp("Chorus Mix", .3f); setp("Comp Mix", .6f); setp("Osc 2 Level", .5f); setp("Morph Mode", 1); SetCursorPos(1390, 890); render(400);
        struct { const char* name; std::vector<POINT> to; bool live; } const pages[] = {{"Presets", {{715, 36}}}, {"Synth", {{789, 36}}}, {"a wave", {{789, 36}, {450, 140}}}, {"Unison", {{789, 36}, {336, 81}}}, {"Morph", {{940, 36}}}, {"FX", {{1005, 36}}, true}, {"the bands", {{1005, 36}, {792, 474}}, true}, {"Sequence", {{845, 36}, {156, 108}}}, {"Arpeggiator", {{845, 36}, {328, 108}}}, {"Axechops", {{845, 36}, {558, 118}}}};
        std::string costs, wrong; double most = 0; HWND e = nullptr; auto tick = [&] { SendMessageA(e, WM_TIMER, 1, 0); UpdateWindow(e); };
        for (auto& p : pages) {
            step = p.name; auto open = [&] { plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); e = plug->EditorHandle; pump(10); for (auto& q : p.to) { click(e, q.x, q.y); pump(10); } pump(40); }; auto rest = [&] { for (int i = 0; i < 60; ++i) tick(); pump(p.live ? 1300 : 40); }; const bool phrase = &p == pages + 9;
            open(); if (phrase) click(e, 640, 108); for (int s = 0; s < 3; ++s) on(s, s ? 6000.f + 300 * s : 4800.f); double busy = 0; LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f);
            for (int i = 0; i < 40; ++i) { render(6); QueryPerformanceCounter(&a); tick(); QueryPerformanceCounter(&b); if (i > 9) busy += (double)(b.QuadPart - a.QuadPart) / f.QuadPart; if (p.live) Sleep(12); } busy = busy / 30 * 30 * 100; most = std::max(most, busy); char c[90]; snprintf(c, sizeof c, "%s%s %.1f", costs.empty() ? "" : ", ", p.name, busy); costs += c;
            for (int k = 0; k < 230; ++k) { SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(20 + 37 * (k * 3 % 29), 20 + 31 * (k * 3 / 29))); UpdateWindow(e); if (k % 20 == 0) { render(6); tick(); } } SendMessageA(e, WM_MOUSELEAVE, 0, 0); rest(); const auto part = grab(e); open(); rest(); const auto whole = grab(e);
            size_t diff = part.size() != whole.size(), first = 0; for (size_t i = 0; i < std::min(part.size(), whole.size()); ++i) if (part[i] != whole[i] && !diff++) first = i; if (diff) { snprintf(c, sizeof c, " %s %zu, the first at %d,%d", p.name, diff, (int)(first % 1120), (int)(first / 1120)); wrong += c; } if (phrase) click(e, 728, 108); for (int s = 0; s < 3; ++s) plug->Voice_Release(handles[s]); render(200);
        }
        printf("      the open window while a chord sounds, %% of a core at thirty pictures a second: %s\n", costs.c_str()); if (!wrong.empty()) printf("      pixels that differ:%s\n", wrong.c_str()); check(wrong.empty(), "on every page, drawing what changed leaves the same picture as drawing everything"); check(most < (GetProcAddress(GetModuleHandleA("ntdll.dll"), "wine_get_version") ? 160 : slow() ? 1000 : 30), "the open window draws only what moves"); // Wine's GDI+ is some 25 times slower than Windows' own, where the dearest page takes 3 %
        // a window that nobody sees, because FL Studio is minimised, is never drawn. Until 1.16 it kept a note of every move of the meter, and each tick went through all of them
        on(0, 4800); ShowWindow(w, SW_HIDE); pump(50); auto ticks = [&](int n) { LARGE_INTEGER f, a, b; QueryPerformanceFrequency(&f); double t = 0; for (int i = 0; i < n; ++i) { render(1); QueryPerformanceCounter(&a); SendMessageA(e, WM_TIMER, 1, 0); QueryPerformanceCounter(&b); t += (double)(b.QuadPart - a.QuadPart) / f.QuadPart; } return t / n * 1000; };
        const double t0 = ticks(200); ticks(600); const double t1 = ticks(200); ShowWindow(w, SW_SHOW); LARGE_INTEGER fq, a, b; QueryPerformanceFrequency(&fq); QueryPerformanceCounter(&a); UpdateWindow(e); QueryPerformanceCounter(&b); const double back = (double)(b.QuadPart - a.QuadPart) / fq.QuadPart * 1000; plug->Voice_Release(handles[0]); render(200); plug->Dispatcher(FPD_ShowEditor, 0, 0);
        printf("      unseen while a note sounds: %.3f ms for a tick, %.3f after 800 more, and %.0f ms for the first picture afterwards\n", t0, t1, back); check(t1 < 3 * t0 + .2, "a window that nobody sees costs no more after a while"); clean->Seek({}, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(clean, FALSE); }

    { // a long day in FL Studio: the window opened and closed a hundred times and thirty channels put in and taken out leave nothing behind. (Wine doesn't count Windows' handles, a real Windows does)
        auto handles = [] { return (int)(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) + GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)); }; auto memory = [] { PROCESS_MEMORY_COUNTERS m{}; m.cb = sizeof m; K32GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m); return m.PagefileUsage / 1048576.; };
        auto look = [&](TFruityPlug* p) { p->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); pump(1); UpdateWindow(p->EditorHandle); p->Dispatcher(FPD_ShowEditor, 0, 0); pump(1); }; for (int i = 0; i < 10; ++i) look(plug); int n[3]; double m[3]; n[0] = handles(); m[0] = memory();
        for (int i = 0; i < 100; ++i) look(plug); n[1] = handles(); m[1] = memory(); for (int i = 0; i < 30; ++i) { TFruityPlug* p = make(&h, 60 + i); look(p); p->DestroyObject(); } n[2] = handles(); m[2] = memory();
        printf("      handles %d, after a hundred windows %d, after thirty channels %d; memory %.1f, %.1f and %.1f MB\n", n[0], n[1], n[2], m[0], m[1], m[2]); check(n[1] <= n[0] + 3 && n[2] <= n[1] + 3 && m[1] < m[0] + 3 && (m[2] < m[1] + 10 /* with freed memory marked Wine keeps a little more of it */ || slow()), "windows and channels that are gone leave nothing behind"); }
    { // Windows has no drawing handles left while the window opens: it draws itself as soon as there are some (until 1.16 it stayed empty)
        step = "no handles"; auto open = [&] { HDC dc = GetDC(w); PatBlt(dc, 0, 0, 1120, 780, BLACKNESS); ReleaseDC(w, dc); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); pump(100); }; open(); click(plug->EditorHandle, 715, 36); /* the Browser, whose search box is above what is compared */ auto list = [&] { pump(1300); auto v = grab(plug->EditorHandle); v.erase(v.begin(), v.begin() + 1120 * 150); return v; }; const auto usual = list(); plug->Dispatcher(FPD_ShowEditor, 0, 0); // without the search box, which is Windows' own and stays plain
        std::vector<HGDIOBJ> all; for (int i = 0; i < 70000; ++i) { const HGDIOBJ one = CreateSolidBrush(i); if (!one) break; all.push_back(one); } const HDC more = CreateCompatibleDC(nullptr); if (more) DeleteDC(more); open(); for (HGDIOBJ one : all) DeleteObject(one);
        check(!more && list() == usual, "a window that opens while Windows has no drawing handles left draws itself when it has"); plug->Dispatcher(FPD_ShowEditor, 0, 0);
    }

    bool fin = true; float pk = 0; for (float x : out) { fin &= std::isfinite(x); pk = std::max(pk, std::fabs(x)); } check(fin && pk <= 2.01f, "output stays finite and limited");
    plug->DestroyObject(); check(locks == 0, "shared mix lock always released"); FreeLibrary(dll); printf("%d failed\n", bad); return bad;
}
