// A real host around the VST3: the engine of Carla 2.5.10 (falktx, GPL; fetched by realhosts.sh, never shipped) without a sound card, driven the way a
// person uses a host: put in, notes, knobs, another kit from the list, the project saved and opened, the window, the song, taken out again.
// carla.exe <folder of libcarla_standalone2.dll> <NiilBongo.vst3, the file inside> <block size> <a file for the saved state>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "CarlaHost.h"
using namespace CarlaBackend;

static HMODULE lib;
template <class F> static F* fn(const char* name) { auto* p = (F*)GetProcAddress(lib, name); if (!p) { std::printf("Carla has no %s\n", name); std::fflush(stdout); ExitProcess(3); } return p; }
#define C(name) fn<decltype(name)>(#name)
static CarlaHostHandle h;
static int bad = 0;
static void check(bool ok, const char* what, double v = 0) { std::printf("%s  %s", ok ? "PASS" : "FAIL", what); if (v) std::printf(" (%g)", v); std::printf("\n"); std::fflush(stdout); bad += !ok; }

static void idle(int ms) { static auto* run = C(carla_engine_idle); const DWORD end = GetTickCount() + ms;
    do { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } run(h); Sleep(10); } while ((int)(end - GetTickCount()) > 0); }
// the loudest that Carla's meter shows within this time. It is asked every few ms and shows the last block only, so with small blocks it misses the start of a short hit
static float loud(int ms) { float p = 0; for (int i = 0; i < ms; i += 10) { idle(5); p = std::max({p, C(carla_get_output_peak_value)(h, 0, true), C(carla_get_output_peak_value)(h, 0, false)}); } return p; }

static bool still() { for (int i = 0; i < 160; ++i) if (loud(50) < 1e-4f) return true; return false; } // rung out, within 8 s
static bool plays(int ms = 300) { return loud(ms) > .002f; }                                       // anything at all

// a crash says in which file it was, and how it got there
static void where(void* at) { HMODULE m = nullptr; char t[MAX_PATH] = "?"; GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)at, &m); if (m) GetModuleFileNameA(m, t, MAX_PATH);
    const char* q = std::strrchr(t, '\\'); std::printf("    %s +0x%llx\n", q ? q + 1 : t, (unsigned long long)((char*)at - (char*)m)); }
static LONG CALLBACK fault(EXCEPTION_POINTERS* e) { const DWORD c = e->ExceptionRecord->ExceptionCode;
    if (c != EXCEPTION_ACCESS_VIOLATION && c != EXCEPTION_ILLEGAL_INSTRUCTION && c != EXCEPTION_STACK_OVERFLOW && c != 0xC0000374) return EXCEPTION_CONTINUE_SEARCH;
    std::printf("FAIL  CRASH %08lx\n", c); where(e->ExceptionRecord->ExceptionAddress); CONTEXT x = *e->ContextRecord;
    for (int i = 0; i < 24 && x.Rip; ++i) { DWORD64 base; auto* f = RtlLookupFunctionEntry(x.Rip, &base, nullptr);
        if (!f) { x.Rip = *(DWORD64*)x.Rsp; x.Rsp += 8; } else { void* hd; DWORD64 est; RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, x.Rip, f, &x, &hd, &est, nullptr); }
        if (x.Rip) where((void*)x.Rip); }
    std::fflush(stdout); ExitProcess(99); return 0; }

// NiilBongo's own window: the innermost one in the frame that Carla opens for it
static HWND frame() { HWND w = nullptr; EnumWindows([](HWND q, LPARAM l) -> BOOL { char t[200] = {}; GetWindowTextA(q, t, 199); DWORD p = 0; GetWindowThreadProcessId(q, &p); if (p == GetCurrentProcessId() && std::strstr(t, "NiilBongo")) *(HWND*)l = q; return TRUE; }, (LPARAM)&w); return w; }
static HWND inner(HWND w) { while (w && GetWindow(w, GW_CHILD)) w = GetWindow(w, GW_CHILD); return w; }

int main(int n, char** a) {
    if (n < 5) return 2; const std::string dir = a[1], file = a[4]; AddVectoredExceptionHandler(1, fault);
    SetDllDirectoryA(a[1]); lib = LoadLibraryA((dir + "\\libcarla_standalone2.dll").c_str()); if (!lib) { std::printf("no library, error %lu\n", GetLastError()); return 2; }
    h = C(carla_standalone_host_init)(); const auto opt = [&](EngineOption o, int v, const char* s = "") { C(carla_set_engine_option)(h, o, v, s); };
    opt(ENGINE_OPTION_PROCESS_MODE, ENGINE_PROCESS_MODE_CONTINUOUS_RACK); // the only mode that the engine without a sound card takes
    opt(ENGINE_OPTION_TRANSPORT_MODE, ENGINE_TRANSPORT_MODE_INTERNAL); opt(ENGINE_OPTION_AUDIO_BUFFER_SIZE, std::atoi(a[3])); opt(ENGINE_OPTION_AUDIO_SAMPLE_RATE, 48000);
    opt(ENGINE_OPTION_PATH_BINARIES, 0, a[1]); opt(ENGINE_OPTION_MAX_PARAMETERS, 1000); opt(ENGINE_OPTION_OSC_ENABLED, 0);
    if (!C(carla_engine_init)(h, "Dummy", "NiilBongo")) { std::printf("no engine: %s\n", C(carla_get_last_error)(h)); return 2; }

    const auto add = [&] { return C(carla_add_plugin)(h, BINARY_WIN64, PLUGIN_VST3, a[2], "NiilBongo", "NiilBongo", 0, nullptr, 0x3ff); };
    const bool in = add(); check(in, in ? "NiilBongo comes in" : C(carla_get_last_error)(h)); if (!in) return 1; C(carla_set_active)(h, 0, true); idle(200);
    const uint32_t params = C(carla_get_parameter_count)(h, 0); std::printf("  %u knobs, %u programs, %u outputs, %u samples of delay\n", params, C(carla_get_program_count)(h, 0), C(carla_get_audio_port_count_info)(h, 0)->outs, C(carla_get_plugin_latency)(h, 0));
    const auto shown = [&](uint32_t p) { return C(carla_get_current_parameter_value)(h, 0, p); }; const auto inside = [&](uint32_t p) { return C(carla_get_internal_parameter_value)(h, 0, p); };
    const auto find = [&](const char* name) { for (uint32_t i = 0; i < params; ++i) if (!std::strcmp(C(carla_get_parameter_info)(h, 0, i)->name, name)) return (int)i; check(false, name); return 0; };
    const auto turn = [&](int p, float v, int ms) { C(carla_set_parameter_value)(h, 0, p, v); idle(ms); }; const auto note = [&](int k, int v) { C(carla_send_midi_note)(h, 0, 0, (uint8_t)k, (uint8_t)v); };
    const auto apart = [&] { int off = 0; for (uint32_t i = 0; i < params; ++i) off += std::fabs(shown(i) - inside(i)) > 1e-4f; return off; };

    // notes, knobs, the kit list
    check(loud(300) < 1e-4f, "silent while nothing is hit"); note(60, 110); check(plays(), "a note plays the kick"); note(60, 0); check(!apart(), "Carla shows every knob as it is", apart());
    const int kit = find("Kit"), level = find("Pad A1 Level"), tune = find("Pad A1 Tune"), fx = find("FX"); turn(level, .3f, 200); check(std::fabs(shown(level) - .3f) < 1e-3f && std::fabs(inside(level) - .3f) < 1e-3f, "a knob turned in Carla arrives");
    { std::vector<float> was; for (uint32_t i = 0; i < params; ++i) was.push_back(shown(i)); turn(kit, 11 / 22.f, 400); int other = 0; for (uint32_t i = 0; i < params; ++i) other += std::fabs(shown(i) - was[i]) > 1e-4f; check(other > 50 && !apart(), "another kit from the list brings its knobs along", other); }

    // the project, in the same NiilBongo and in a new one
    note(60, 110); idle(100); turn(tune, .7f, 0); turn(fx, 1, 300); turn(level, .55f, 100); std::vector<float> saved; for (uint32_t i = 0; i < params; ++i) saved.push_back(inside(i));
    const auto lost = [&] { int off = 0; for (uint32_t i = 0; i < params; ++i) if (std::fabs(inside(i) - saved[i]) > 1e-4f && ++off < 6) std::printf("    %s: %g, it was %g\n", C(carla_get_parameter_info)(h, 0, i)->name, inside(i), saved[i]); return off; };
    check(C(carla_save_plugin_state)(h, 0, file.c_str()), "its state is saved"); turn(kit, 0, 300); C(carla_load_plugin_state)(h, 0, file.c_str()); idle(500); check(!lost() && !apart(), "and comes back as it was", lost() + apart());
    C(carla_remove_plugin)(h, 0); idle(200); check(add(), "taken out and put in again"); C(carla_set_active)(h, 0, true); idle(200); C(carla_load_plugin_state)(h, 0, file.c_str()); idle(500); check(!lost() && !apart(), "the saved state opens in a new one", lost() + apart());
    const bool quiet = still(); note(60, 110); check(quiet && plays(), "which plays"); note(60, 0);

    // the window
    const auto click = [&](int x, int y, int ms) { HWND w = inner(frame()); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y)); SendMessageA(w, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); idle(ms); };
    for (int k = 0; k < 3; ++k) { C(carla_show_custom_ui)(h, 0, true); idle(700); HWND w = frame(), c = inner(w); RECT r = {}, q = {}; if (w) GetClientRect(w, &r); if (c) GetClientRect(c, &q);
        check(w && c != w && q.right == 1040 && r.right == q.right && r.bottom == q.bottom, "the window opens at its own size");
        if (!k) { const bool quiet = still(); click(74, 454, 0); check(quiet && plays(), "a click on a pad plays it"); click(460, 32, 500); check(!apart(), "another kit from the window: Carla knows its knobs", apart()); }
        if (k < 2) { C(carla_show_custom_ui)(h, 0, false); idle(200); } }

    // the song, with the window open (With song is on, as in every new NiilBongo)
    check(still(), "the click has rung out"); click(36, 620, 0); check(plays(600), "Play in the window plays the groove while the song stands"); click(36, 620, 0); check(still(), "and stops it");
    C(carla_transport_bpm)(h, 140); C(carla_transport_play)(h); check(plays(1500), "the groove goes with Carla's song"); C(carla_transport_pause)(h); check(still(), "and stops with it");
    C(carla_transport_relocate)(h, 48000 * 7); C(carla_transport_play)(h); check(plays(600), "and goes on from another place"); C(carla_transport_pause)(h); C(carla_show_custom_ui)(h, 0, false); idle(300);

    for (int k = 0; k < 6; ++k) { C(carla_remove_plugin)(h, 0); idle(30); add(); C(carla_set_active)(h, 0, true); note(60 + k, 100); idle(60); } check(C(carla_get_current_plugin_count)(h) == 1, "put in and taken out six times");
    C(carla_set_engine_about_to_close)(h); C(carla_remove_all_plugins)(h); idle(100); C(carla_engine_close)(h); std::printf("%d failed\n", bad); std::fflush(stdout); return bad; }
