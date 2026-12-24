// A real host around the VST3: the engine of Carla 2.5.10 (falktx, GPL; fetched by realhosts.sh, never shipped) without a sound card, driven the way a
// person uses a host: put in, notes, knobs, presets from the window, the project saved and opened, the window, the song, taken out again. (From NiilBongo's niilbongo/dev/carla.cpp.)
// carla.exe <folder of libcarla_standalone2.dll> <TapparSAW.vst3, the file inside> <block size> <a file for the saved state>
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
    do { MSG m; while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } run(h); Sleep(5); } while ((int)(end - GetTickCount()) > 0); }
// the loudest that Carla's meter shows within this time. It shows the last block only
static float meter() { return std::max(C(carla_get_output_peak_value)(h, 0, true), C(carla_get_output_peak_value)(h, 0, false)); }
static float loud(int ms) { float p = 0; const DWORD end = GetTickCount() + ms; do { idle(5); p = std::max(p, meter()); } while ((int)(end - GetTickCount()) > 0); return p; }
static bool still() { for (int i = 0; i < 160; ++i) if (loud(50) < 1e-4f) return true; return false; } // rung out, within 8 s
static bool plays(int ms = 300) { return loud(ms) > .002f; }
// how often it starts to sound. A small block may hold a wave's passage through zero, so it counts as quiet only when the last ten looks (50 ms) were
static int beats(int ms) { int n = 0, k = 0; bool on = false; float top = 0, last[10] = {}; const DWORD end = GetTickCount() + ms;
    do { idle(5); last[k++ % 10] = meter(); const float p = *std::max_element(last, last + 10); top = std::max(top * .998f, p); if (!on && p > top * .5f && p > .002f) { on = true; ++n; } else if (on && p < top * .1f) on = false; } while ((int)(end - GetTickCount()) > 0); return n; }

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

// TapparSAW's own window: the innermost one in the frame that Carla opens for it
static HWND frame() { HWND w = nullptr; EnumWindows([](HWND q, LPARAM l) -> BOOL { char t[200] = {}; GetWindowTextA(q, t, 199); DWORD p = 0; GetWindowThreadProcessId(q, &p); if (p == GetCurrentProcessId() && std::strstr(t, "TapparSAW")) *(HWND*)l = q; return TRUE; }, (LPARAM)&w); return w; }
static HWND inner(HWND w) { for (int d = 0; w && d < 9; ++d) { RECT r; for (HWND c = GetWindow(w, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) { char t[64] = {}; GetClassNameA(c, t, 63); if (!std::strcmp(t, "Edit") || !std::strcmp(t, "EDIT")) return w; } HWND c = GetWindow(w, GW_CHILD); if (!c) return w; GetClientRect(c, &r); w = c; } return w; } // the search box is inside it

int main(int n, char** a) {
    if (n < 5) return 2; const std::string dir = a[1], file = a[4]; AddVectoredExceptionHandler(1, fault);
    SetDllDirectoryA(a[1]); lib = LoadLibraryA((dir + "\\libcarla_standalone2.dll").c_str()); if (!lib) { std::printf("no library, error %lu\n", GetLastError()); return 2; }
    h = C(carla_standalone_host_init)(); const auto opt = [&](EngineOption o, int v, const char* s = "") { C(carla_set_engine_option)(h, o, v, s); };
    opt(ENGINE_OPTION_PROCESS_MODE, ENGINE_PROCESS_MODE_CONTINUOUS_RACK); // the only mode that the engine without a sound card takes
    opt(ENGINE_OPTION_TRANSPORT_MODE, ENGINE_TRANSPORT_MODE_INTERNAL); opt(ENGINE_OPTION_AUDIO_BUFFER_SIZE, std::atoi(a[3])); opt(ENGINE_OPTION_AUDIO_SAMPLE_RATE, 48000);
    opt(ENGINE_OPTION_PATH_BINARIES, 0, a[1]); opt(ENGINE_OPTION_MAX_PARAMETERS, 1000); opt(ENGINE_OPTION_OSC_ENABLED, 0);
    if (!C(carla_engine_init)(h, "Dummy", "TapparSAW")) { std::printf("no engine: %s\n", C(carla_get_last_error)(h)); return 2; }

    const auto add = [&] { return C(carla_add_plugin)(h, BINARY_WIN64, PLUGIN_VST3, a[2], "TapparSAW", "TapparSAW", 0, nullptr, 0x3ff); };
    const bool in = add(); check(in, in ? "TapparSAW comes in" : C(carla_get_last_error)(h)); if (!in) return 1; C(carla_set_active)(h, 0, true); idle(200);
    const uint32_t params = C(carla_get_parameter_count)(h, 0); std::printf("  %u knobs, %u programs, %u outputs, %u samples of delay\n", params, C(carla_get_program_count)(h, 0), C(carla_get_audio_port_count_info)(h, 0)->outs, C(carla_get_plugin_latency)(h, 0));
    if (n > 5) for (uint32_t i = 0; i < params; ++i) std::printf("    %u %s\n", i, C(carla_get_parameter_info)(h, 0, i)->name);
    const auto shown = [&](uint32_t p) { return C(carla_get_current_parameter_value)(h, 0, p); }; const auto inside = [&](uint32_t p) { return C(carla_get_internal_parameter_value)(h, 0, p); };
    const auto find = [&](const char* name) { for (uint32_t i = 0; i < params; ++i) if (!std::strcmp(C(carla_get_parameter_info)(h, 0, i)->name, name)) return (int)i; check(false, name); return 0; };
    const auto turn = [&](int p, float v, int ms) { C(carla_set_parameter_value)(h, 0, p, v); idle(ms); }; const auto note = [&](int k, int v) { C(carla_send_midi_note)(h, 0, 0, (uint8_t)k, (uint8_t)v); };
    const auto apart = [&] { int off = 0; for (uint32_t i = 0; i < params; ++i) if (std::fabs(shown(i) - inside(i)) > 1e-4f && ++off < 6) std::printf("    %s: Carla shows %g, it is %g\n", C(carla_get_parameter_info)(h, 0, i)->name, shown(i), inside(i)); return off; };
    const auto click = [&](int x, int y, int ms) { HWND w = inner(frame()); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y)); SendMessageA(w, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); idle(ms); };

    // notes and knobs. Until a state comes in, this version of Carla shows every knob of any plugin at 0, so one comes in first
    C(carla_save_plugin_state)(h, 0, file.c_str()); C(carla_load_plugin_state)(h, 0, file.c_str()); idle(200); check(std::fabs(shown(find("Osc 1 Octave")) - .5f) < 1e-3f, "Carla shows the knobs of a new TapparSAW");
    check(loud(300) < 1e-4f, "silent while nothing is played"); note(60, 110); check(plays(), "a note plays"); note(60, 0); check(still(), "and ends"); check(!apart(), "Carla shows every knob as it is");
    const int cut = find("Filter Cutoff"), seq = find("Sequencer"), rate = find("Sequencer Rate"), steps = find("Sequencer Length"), gate = find("Sequencer Gate"), rel = find("Amp Release");
    turn(cut, .3f, 200); check(std::fabs(shown(cut) - .3f) < 1e-3f && std::fabs(inside(cut) - .3f) < 1e-3f, "a knob turned in Carla arrives");

    // the window
    for (int k = 0; k < 3; ++k) { C(carla_show_custom_ui)(h, 0, true); idle(700); HWND w = frame(), c = inner(w); RECT r = {}, q = {}; if (w) GetClientRect(w, &r); if (c) GetClientRect(c, &q);
        check(w && c != w && q.right == 1120 && q.bottom == 672 && r.right == q.right && r.bottom == q.bottom, "the window opens at its own size", q.right == 1120 ? 0 : q.right);
        if (!k) { std::vector<float> was; for (uint32_t i = 0; i < params; ++i) was.push_back(shown(i)); click(526, 36, 500); int other = 0; for (uint32_t i = 0; i < params; ++i) other += std::fabs(shown(i) - was[i]) > 1e-4f; check(other > 10 && !apart(), "the next preset from the window: Carla knows its knobs", other);
            click(615, 36, 500); other = 0; for (uint32_t i = 0; i < params; ++i) other += std::fabs(shown(i) - was[i]) > 1e-4f; check(!other && !apart(), "Undo in the window, and Carla shows the sound from before", other); click(526, 36, 500);
            click(1060, 658, 300); GetClientRect(c, &q); GetClientRect(w, &r); check(q.bottom == 780 && r.bottom == 780, "the keyboard in the window makes both windows taller", r.bottom); check(still(), "nothing sounds yet");
            SendMessageA(c, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(560, 760)); const bool on = plays(); SendMessageA(c, WM_LBUTTONUP, 0, MAKELPARAM(560, 760)); check(on, "a key clicked there plays"); check(still(), "until it is let go"); click(1060, 658, 300); }
        if (k < 2) { C(carla_show_custom_ui)(h, 0, false); idle(200); } }

    // the project, in the same TapparSAW and in a new one
    note(60, 110); idle(100); turn(rel, .2f, 0); turn(seq, 1, 300); turn(cut, .55f, 100); note(60, 0); std::vector<float> saved; for (uint32_t i = 0; i < params; ++i) saved.push_back(inside(i));
    const auto lost = [&] { int off = 0; for (uint32_t i = 0; i < params; ++i) if (std::fabs(inside(i) - saved[i]) > 1e-4f && ++off < 6) std::printf("    %s: %g, it was %g\n", C(carla_get_parameter_info)(h, 0, i)->name, inside(i), saved[i]); return off; };
    check(C(carla_save_plugin_state)(h, 0, file.c_str()), "its state is saved"); click(526, 36, 300); C(carla_load_plugin_state)(h, 0, file.c_str()); idle(500); check(!lost() && !apart(), "and comes back as it was");
    C(carla_remove_plugin)(h, 0); idle(200); check(add(), "taken out and put in again"); C(carla_set_active)(h, 0, true); idle(200); C(carla_load_plugin_state)(h, 0, file.c_str()); idle(500); check(!lost() && !apart(), "the saved state opens in a new one");
    const bool quiet = still(); note(60, 110); check(quiet && plays(), "which plays"); note(60, 0); check(still(), "and ends");

    // the song: a pattern of quarter notes at the song's tempo, and a phrase on Play by itself and with the song
    turn(rate, 0, 0); turn(steps, 0, 0); turn(gate, .1f, 0); turn(rel, 0, 200);
    const double block = std::atoi(a[3]) / 48., fast = block / std::floor(block); // the engine without a sound card waits whole milliseconds only: with blocks of 64 samples it runs a third too fast
    for (double bpm : {90., 180.}) { C(carla_transport_bpm)(h, bpm); C(carla_transport_relocate)(h, 0); C(carla_transport_play)(h); idle(100); note(60, 110); const int got = beats(4000), want = (int)std::lround(bpm / 15 * fast); note(60, 0); C(carla_transport_pause)(h); still();
        std::printf("  quarter notes at %g BPM: %d in 4 s, %d expected\n", bpm, got, want); check(std::abs(got - want) <= 1, "a pattern runs at Carla's tempo", got); }
    turn(seq, 0, 100); C(carla_show_custom_ui)(h, 0, true); idle(700); click(845, 36, 200); click(558, 118, 200); check(still(), "nothing sounds on the Axechops page"); click(640, 108, 0); check(plays(1500), "Play there plays the phrase while the song stands");
    C(carla_transport_relocate)(h, 0); C(carla_transport_play)(h); check(plays(1500), "it goes on with Carla's song"); C(carla_transport_relocate)(h, 48000 * 7); check(plays(1500), "and from another place"); C(carla_transport_pause)(h); check(plays(1500), "and when the song stops"); click(728, 108, 0); check(still(), "and Stop ends it"); C(carla_show_custom_ui)(h, 0, false); idle(300);

    for (int k = 0; k < 6; ++k) { C(carla_remove_plugin)(h, 0); idle(30); add(); C(carla_set_active)(h, 0, true); note(60 + k, 100); idle(60); } check(C(carla_get_current_plugin_count)(h) == 1, "put in and taken out six times");
    C(carla_set_engine_about_to_close)(h); C(carla_remove_all_plugins)(h); idle(100); C(carla_engine_close)(h); std::printf("%d failed\n", bad); std::fflush(stdout); return bad; }
