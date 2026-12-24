// Loads NiilBongo's FL plugin the way FL does, plays it and looks at its window. Exit code 0 = all checks passed.
// The host scaffolding is the one of tests/FakeHost.cpp.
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
#include <memory>
#include <set>
#include <string>
#include <vector>
#include "fp_plugclass.h"
#include "../engine/Voice.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
#include "../engine/Drums.h"
#include "../engine/Groove.h"

static float track[17][256][2]; static int asked = 0; // the mixer tracks after the channel's own
static TFruityPlug* plug; static TVoiceHandle handles[2048], *const extra = handles + 1000; static int strays = 0, kills = 0, changes = 0, locks = 0, menuParam = -1, menuItem = -1;
static int prCount = 0, prNote = -1, prPos = -1; static std::vector<TNoteParams> prNotes; // what reached the piano roll
static int numPresets = 0; // how many presets the plugin told FL it has
static double songBeats = 0; static bool songOn = false; // the song's place, as FL tells it
static std::string hinted; static int namesTold = 0; static std::string roll[128]; // how often FL was told of new names for its piano roll, and the names that it read then
struct Host : TFruityPlugHost {
    intptr_t _stdcall Dispatcher(TPluginTag, intptr_t id, intptr_t index, intptr_t value) override { // offers the same kind of right-click menu as FL
        static TParamMenuEntry e[4] = {{(char*)"Edit events", 0}, {(char*)"-", 0}, {(char*)"Create automation clip", 0}, {(char*)"Link to controller...", 0}};
        if (id == FHD_GetParamMenuEntry) return value < 4 ? (intptr_t)&e[value] : 0;
        if (id == FHD_ParamMenu) { menuParam = (int)index; menuItem = (int)value; }
        if (id == FHD_SetNumPresets) numPresets = (int)value;
        if (id == FHD_AddNotesToPR) { const auto* np = (const TNotesParams*)value; prCount = np->Count; prNote = np->Count ? np->NoteParams[0].Note : -1; prPos = np->Count ? np->NoteParams[np->Count - 1].Position : -1; prNotes.assign(np->NoteParams, np->NoteParams + np->Count); }
        if (id == FHD_NamesChanged && value == FPN_Semitone) { ++namesTold; for (int k = 0; k < 128; ++k) { char t[256]; plug->GetName(FPN_Semitone, k, 0, t); roll[k] = t; } } // it may read them at once
        if (id == FHD_GetMixingTime && index == 0) { ((TFPTime*)value)->t = songBeats; ((TFPTime*)value)->t2 = songBeats; }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag, int, int) override { ++changes; }
    void _stdcall OnHint(TPluginTag, char* s) override { hinted = s ? s : ""; }
    void _stdcall ComputeLRVol_Old(float&, float&, int, float) override {}
    void _stdcall Voice_Release(intptr_t) override {}
    void _stdcall Voice_Kill(intptr_t s, BOOL k) override { ++kills; if (s < 0 || s >= 2048) { ++strays; return; } TVoiceHandle& v = handles[s]; if (k && v > 0) { plug->Voice_Kill(v); } v = -1; }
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
    void* _stdcall GetMixBuffer(int n) override { ++asked; return n >= 1 && n <= 16 ? track[n] : nullptr; } void* _stdcall GetInsBuffer(TPluginTag, int) override { return nullptr; }
    bool _stdcall PromptEdit(int, int, char*, char*, int&) override { return false; } void _stdcall SuspendOutput() override {} void _stdcall ResumeOutput() override {}
    void _stdcall GetSampleRegion(TSampleHandle, int, PSampleRegion) override {}
    void _stdcall ComputeLRVol(float& l, float& r, float pan, float vol) override { l = vol * std::cos((1 + pan) * .7853982f); r = pan <= -1 ? 0 : vol * std::sin((1 + pan) * .7853982f); if (pan >= 1) l = 0; } // FL's circular law, its default
    void _stdcall LockPlugin(TPluginTag) override {} void _stdcall UnlockPlugin(TPluginTag) override {}
    void _stdcall LockMix_Shared_Old() override { ++locks; } void _stdcall UnlockMix_Shared_Old() override { --locks; }
    void _stdcall GetInBuffer(TPluginTag, intptr_t, PIOBuffer) override {} void _stdcall GetOutBuffer(TPluginTag, intptr_t, PIOBuffer) override {}
    TOutVoiceHandle _stdcall TriggerOutputVoice(TVoiceParams*, intptr_t, intptr_t) override { return -1; } void _stdcall OutputVoice_Release(TOutVoiceHandle) override {}
    void _stdcall OutputVoice_Kill(TOutVoiceHandle) override {} int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, intptr_t, intptr_t, intptr_t) override { return 0; }
};
static std::vector<float> out, outR;
static void render(int blocks, void (*each)(int) = nullptr) {
    for (int b = 0; b < blocks; ++b) { if (each) each(b); float buf[256][2] = {}; int n = 256; plug->Gen_Render((PWAV32FS)buf, n); if (songOn) songBeats += 256 * 2. / 48000; for (auto& f : buf) { out.push_back(f[0]); outR.push_back(f[1]); } }
}
static double level(double hz, size_t from, size_t n) { double re = 0, im = 0; for (size_t i = 0; i < n; ++i) { double w = .5 - .5 * cos(2 * 3.14159265358979 * i / n), p = 2 * 3.14159265358979 * hz * i / 48000; re += out[from + i] * w * cos(p); im += out[from + i] * w * sin(p); } return 2 * hypot(re, im) / n; }
// Detuned saws beat against each other, so sum the energy around the pitch.
static double band(double hz, size_t from, size_t n) { double e = 0; for (double c = -18; c <= 18; c += 3) { double l = level(hz * exp2(c / 1200), from, n); e += l * l; } return sqrt(e); }
static TVoiceParams P[3]; static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
// cents is a note number x 100. That is what FL gives in InitLevels; FinalLevels is the distance from C5 (note 60), and the channel's own pitch moves it.
// Until 1.0.14 this host gave the distance from C5 in both, and so did the plugin: every check passed while FL played the pads five octaves too low.
static const float kC5 = 6000;
// The same with velocity (vel, 0 to 1 for 0 to 128): FL hands over the level it stands for on its volume curve, and in FinalLevels that times the
// channel's volume, .551 at the knob's default. Until 1.0.14 this host gave the velocity itself, and so the plugin's mistake went unseen.
static float flLevel(float vel) { return (std::pow(11.f, 1.28f * vel) - 1) / 10; }
static void voice(int i, float vel, float cents, float channel = 0) { P[i] = {}; P[i].InitLevels = {0, flLevel(vel), cents, 0, 0}; P[i].FinalLevels = {0, flLevel(vel) * .5510106f, cents - kC5 + channel, 0, 0}; }
static void on(int i, float cents, float channel = 0) { voice(i, .8f, cents, channel); handles[i] = plug->TriggerVoice(&P[i], i); if (handles[i] > 0) plug->Voice_Release(handles[i]); } // a short note, let go at once
static const float kShift = (nb::kFirstNote - 36) * 100.f; // the checks below were written for 1.0, whose pads began at note 36

static void rclick(HWND w, int x, int y) { const LPARAM p = MAKELPARAM(x, y); SendMessageA(w, WM_RBUTTONDOWN, MK_RBUTTON, p); SendMessageA(w, WM_RBUTTONUP, 0, p); }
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
using namespace nb;
static std::vector<float> trackSum(17);
static void play(int blocks) { // renders, and adds up what reached each mixer track
    for (int b = 0; b < blocks; ++b) { memset(track, 0, sizeof track); float buf[256][2] = {}; int n = 256; plug->Gen_Render((PWAV32FS)buf, n); if (songOn) songBeats += 256 * 2. / 48000;
        for (auto& f : buf) { out.push_back(f[0]); outR.push_back(f[1]); trackSum[0] += fabsf(f[0]) + fabsf(f[1]); } for (int t = 1; t <= 16; ++t) for (auto& f : track[t]) trackSum[t] += fabsf(f[0]) + fabsf(f[1]); }
}
static const int32_t kNotesMark[2] = {0x31544F4E, 6}; static const int kMark = sizeof kNotesMark; // the end of a project from 1.0.14 on: "NOT1", then 1 if its notes may lie five octaves under the pads, 2 if its velocities are read right, 4 (1.1.0) if the channel's knobs count
static void load(const Kit& k, bool old = false) { auto d = saveKit(k); if (!old) d.insert(d.end(), (const uint8_t*)kNotesMark, (const uint8_t*)kNotesMark + kMark); IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); const int32_t n = (int32_t)d.size(); ULONG w; s->Write(&n, 4, &w); s->Write(d.data(), n, &w); LARGE_INTEGER z{}; s->Seek(z, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(s, FALSE); s->Release(); }
static Kit saved() { IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); plug->SaveRestoreState(s, TRUE); HGLOBAL hg; GetHGlobalFromStream(s, &hg); const uint8_t* raw = (const uint8_t*)GlobalLock(hg); int32_t n; memcpy(&n, raw, 4); Kit k; loadKit(k, raw + 4, n); GlobalUnlock(hg); s->Release(); return k; }
static std::vector<uint8_t> project() { IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); plug->SaveRestoreState(s, TRUE); HGLOBAL hg; GetHGlobalFromStream(s, &hg); const uint8_t* raw = (const uint8_t*)GlobalLock(hg); int32_t n; memcpy(&n, raw, 4); std::vector<uint8_t> v(raw, raw + 4 + n); GlobalUnlock(hg); s->Release(); return v; }
static void openProject(const std::vector<uint8_t>& v) { IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); ULONG w; s->Write(v.data(), (ULONG)v.size(), &w); LARGE_INTEGER z{}; s->Seek(z, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(s, FALSE); s->Release(); }
static int reverbOf() { IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); plug->SaveRestoreState(s, TRUE); HGLOBAL hg; GetHGlobalFromStream(s, &hg); const uint8_t* raw = (const uint8_t*)GlobalLock(hg); int32_t n, t[2]; memcpy(&n, raw, 4); n -= kMark + kEndChunk + kPlaceChunk; memcpy(t, raw + 4 + n - (int)kRoomChunk, 8); GlobalUnlock(hg); s->Release(); return t[0] == 0x31425652 ? t[1] : -1; } // the saved project's: 0 as before 1.0.13, 1 the new one, 256 more for a kit that sounds the same at every sample rate (1.1.0)
static float sumOf(size_t from) { float s = 0; for (size_t i = from; i < out.size(); ++i) s += fabsf(out[i]) + fabsf(outR[i]); return s; }
static bool sounds(int key, float channel = 0) { plug->Dispatcher(FPD_Flush, 0, 0); play(4); const size_t at = out.size(); on(0, key * 100.f, channel); play(40); const bool yes = sumOf(at) > 1e-3f; plug->Dispatcher(FPD_Flush, 0, 0); play(4); return yes; } // a note on this key of the piano roll, played by FL
// logical window coordinates, as DrumPanel.cpp lays them out
static POINT padAt(int i) { return {(LONG)(16 + (i % 4) * 116 + 54), (LONG)(80 + (3 - i / 4) * 116 + 30)}; } // 1.0.13: the window's grid moved with its new look
static POINT tabAt(int i) { return {(LONG)(492 + i * 62 + 29), 32}; }   // Quick, Sound, Pad, Master, Touch, Flair, along the header
static POINT knobAt(int i) { return {(LONG)(492 + (i % 7) * 76 + 38), (LONG)(184 + (i / 7) * 120 + 24)}; } // the i-th place of a page's grid, seven to a row

int main(int argc, char** argv) {
    const char* dir = argc > 2 ? argv[2] : nullptr;
    { DWORD k = argc > 3 ? atoi(argv[3]) : 0; RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\NiilBongo", "Skin", REG_DWORD, &k, 4); DWORD s = 100; RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\NiilBongo", "Scale", REG_DWORD, &s, 4); }
    auto ms = [] { LARGE_INTEGER q, t; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&t); return 1000. * t.QuadPart / q.QuadPart; }; const double t0 = ms(); // 1.0.14: how long the first opening takes
    HMODULE dll = LoadLibraryA(argv[1]); if (!dll) { printf("load failed %lu\n", GetLastError()); return 2; }
    auto make = (TFruityPlug * (_stdcall*)(TFruityPlugHost*, TPluginTag)) GetProcAddress(dll, "CreatePlugInstance");
    static Host host; plug = make(&host, 1); const double loaded = ms() - t0; check(plug && plug->Info && !strcmp(plug->Info->LongName, "NiilBongo"), "the plugin loads as NiilBongo");
    check(plug->Info->NumParams == kNumParams, "it shows the master section, six values per pad and Aggro");
    char name[256]; plug->GetName(FPN_Param, kNumMaster + 6, 0, name); check(!strcmp(name, "Pad A2 Level"), "pad parameters are named by bank and pad");
    plug->GetName(FPN_Semitone, kFirstNote, 0, name); check(!strcmp(name, "Kick"), "the piano roll shows pad names");
    plug->Dispatcher(FPD_SetSampleRate, 0, 48000);

    // a note is a hit; FL's voice is let go at once
    on(0, (3600 + kShift)); play(40); check(sumOf(0) > 50, "the first note (C5 in FL) plays the kick"); check(kills >= 1, "FL's voice is released after the hit starts");
    { size_t at = out.size(); play(400); float tail = 0; for (size_t i = out.size() - 4800; i < out.size(); ++i) tail += fabsf(out[i]); check(tail < 1e-3f, "the hit fades to silence"); (void)at; }
    { size_t at = out.size(); on(1, 2000); play(40); check(sumOf(at) < 1e-3f, "a note without a pad is silent"); }
    // 1.0.14 (Eetu: "the pads are not aligned with where they actually sit"): the piano roll's names and what plays
    { int wrong = 0; for (int key = 0; key < 128; ++key) { plug->GetName(FPN_Semitone, key, 0, name); if (sounds(key) != (name[0] != 0)) { ++wrong; printf("      key %d (%s)\n", key, name); } }
      check(wrong == 0, "every key with a pad's name plays, every other key is silent");
      const int level = kNumMaster + 0 * kPadParams + PLevel, was = getp(level); const auto fresh = project(); plug->ProcessParam(level, 0, REC_UpdateValue);
      check(!sounds(kFirstNote) && !sounds(kFirstNote, 200) && !sounds(kFirstNote, -1200), "the key named Kick plays the kick, wherever the channel's pitch knob stands"); plug->ProcessParam(level, was, REC_UpdateValue);
      openProject(fresh); check(sounds(kFirstNote) && !sounds(kFirstNote - 60), "and so it is once the project is opened again");
      load(factoryKit(0), true); const bool low = sounds(kFirstNote - 60), own = sounds(kFirstNote); plug->ProcessParam(level, 0, REC_UpdateValue); const bool kick = !sounds(kFirstNote - 60); plug->ProcessParam(level, was, REC_UpdateValue);
      check(low && kick && own, "a project from 1.0.13 or older still plays the notes five octaves under the pads, and now those on their own keys"); openProject(project()); check(sounds(kFirstNote - 60) && sounds(kFirstNote), "also after it is saved again");
      openProject(fresh); check(!sounds(kFirstNote - 60), "a new project does not"); play(100); }
    // velocity
    { size_t at = out.size(); voice(0, .2f, 3600 + kShift); { auto v = plug->TriggerVoice(&P[0], 0); if (v > 0) plug->Voice_Release(v); } play(60); const float soft = sumOf(at); at = out.size(); voice(0, 1, 3600 + kShift); { auto v = plug->TriggerVoice(&P[0], 0); if (v > 0) plug->Voice_Release(v); } play(60); check(sumOf(at) > soft * 2, "a harder hit is louder"); play(300); }
    // 1.0.14: a note's velocity is the strength it plays with, as in the other versions; a project from before keeps the strengths it had
    { Kit k = factoryKit(0); for (Pad& p : k.pad) for (Sound& l : p.layer) l.vary = 0; const auto fresh = project(), bytes = saveKit(k); auto own = std::make_unique<Drums>(); own->setSampleRate(48000); loadState(*own, bytes.data(), bytes.size());
      for (int i = 0; i < 8; ++i) own->tap(0, 1); /* the very first hits after opening ring on past their notes, here as in the plugin; compare later ones */
      { float L[256], R[256]; float* o[2] = {L, R}; own->render(o, 1, 256); own->flush(); for (int b = 0; b < 4; ++b) own->render(o, 1, 256); }
      auto loud = [&](size_t from) { double e = 1e-12; for (size_t i = from; i < out.size(); ++i) e += out[i] * out[i] + outR[i] * outR[i]; return 10 * std::log10(e); };
      auto played = [&](float vel) { plug->Dispatcher(FPD_Flush, 0, 0); play(4); const size_t at = out.size(); voice(0, vel, kC5); const TVoiceHandle v = plug->TriggerVoice(&P[0], 0); if (v > 0) plug->Voice_Release(v); play(60); return loud(at); };
      auto meant = [&](float vel) { own->flush(); const size_t at = out.size(); own->tap(0, vel, true); own->releaseNote((int)k.pad[0].fx.note); float L[256], R[256]; float* o[2] = {L, R}; for (int b = 0; b < 60; ++b) { own->render(o, 1, 256); for (int i = 0; i < 256; ++i) { out.push_back(L[i]); outR.push_back(R[i]); } } return loud(at); };
      load(k); double off = 0; for (float vel : {.15f, .4f, 100 / 128.f, 1.f}) off = std::max(off, std::fabs(played(vel) - meant(vel))); printf("      a note's strength against the synth's own hit: %.2f dB apart at most\n", off); check(off < .3, "a note plays as hard as its velocity says");
      auto was = bytes; const int32_t mark[2] = {0x31544F4E, 0}; was.insert(was.end(), (const uint8_t*)mark, (const uint8_t*)mark + 8); const int32_t n = (int32_t)was.size(); was.insert(was.begin(), (const uint8_t*)&n, (const uint8_t*)&n + 4); openProject(was);
      const double full = meant(1), half = meant(flLevel(.5f)); check(std::fabs(played(100 / 128.f) - full) < .3 && std::fabs(played(1) - full) < .3 && std::fabs(played(.5f) - half) < .3, "in a project from before, FL's default velocity is a full hit, as it was"); openProject(project());
      check(std::fabs(played(100 / 128.f) - full) < .3, "also after it is saved again"); openProject(fresh); play(100); }
    // 1.1.0: the volume, panning and pitch of the channel, which FL leaves to the plugin. Held against the same engine without them, sample by sample
    { const auto fresh = project(); Kit k = factoryKit(0); { Pad& p = k.pad[0]; const float note = p.fx.note; p = {}; std::snprintf(p.name, sizeof p.name, "Tone"); p.fx.note = note; Sound& t = p.layer[0]; t = {}; t.on = 1; t.tune = 440; t.decay = 8; t.snap = t.noise = t.vary = t.pitch = 0; for (int l = 1; l < kLayers; ++l) p.layer[l].on = 0; }
      std::unique_ptr<Drums> own = std::make_unique<Drums>(); own->kit = k; const auto bytes = saveState(*own); auto made = bytes; made.insert(made.end(), (const uint8_t*)kNotesMark, (const uint8_t*)kNotesMark + kMark); { const int32_t n = (int32_t)made.size(); made.insert(made.begin(), (const uint8_t*)&n, (const uint8_t*)&n + 4); } std::vector<float> refL, refR; size_t base = 0;
      auto turn = [](float knob, float pan, float cents) { const TLevelParams& n = P[0].InitLevels; P[0].FinalLevels = {std::clamp(n.Pan + pan, -1.f, 1.f), n.Vol * (std::pow(11.f, knob) - 1) / 10, n.Pitch - kC5 + cents, 0, 0}; };
      auto both = [&](int blocks) { play(blocks); float L[256], R[256]; float* o[2] = {L, R}; for (int b = 0; b < blocks; ++b) { own->render(o, 1, 256); refL.insert(refL.end(), L, L + 256); refR.insert(refR.end(), R, R + 256); } };
      TVoiceHandle ringing = 0; auto strike = [&](float knob, float pan, float cents, float notePan = 0, float strength = .8f) { if (ringing > 0) { plug->Voice_Release(ringing); play(1); } plug->Dispatcher(FPD_Flush, 0, 0); play(8); own = std::make_unique<Drums>(); own->setSampleRate(48000); loadState(*own, bytes.data(), bytes.size()); for (int i = 0; i < 8; ++i) own->tap(1, 1); { float L[256], R[256]; float* o[2] = {L, R}; own->render(o, 1, 256); own->flush(); for (int b = 0; b < 4; ++b) own->render(o, 1, 256); }
          refL.clear(); refR.clear(); base = out.size(); P[0] = {}; P[0].InitLevels = {notePan, flLevel(.8f), kC5, 0, 0}; turn(knob, pan, cents); ringing = plug->TriggerVoice(&P[0], 0); own->tapNote(kFirstNote, strength, notePan); };
      auto gain = [&](int from, int count, int side = 0) { double a = 0, b = 1e-12; const auto &x = side ? outR : out, &r = side ? refR : refL; for (int i = from; i < from + count; ++i) { a += (double)x[base + i] * r[i]; b += (double)r[i] * r[i]; } return a / b; }; // how loud against the engine alone
      auto same = [&] { size_t n = 0; for (size_t i = 0; i < refL.size(); ++i) n += out[base + i] != refL[i] || outR[base + i] != refR[i]; return n == 0; };
      auto pitch = [&] { int n = 0; double first = 0, last = 0; for (size_t i = base + 4800; i + 1 < out.size(); ++i) if (out[i] <= 0 && out[i + 1] > 0) { last = i - out[i] / (out[i + 1] - out[i]); if (!n++) first = last; } return (n - 1) * 48000 / (last - first); };
      openProject(made); const float rest = 100 / 128.f; { for (int i = 0; i < 8; ++i) on(0, kC5); play(8); } // past the first hits after opening, see above
      strike(rest, 0, 0); both(100); const double a4 = pitch(); check(same() && std::fabs(a4 - 440) < .2, "the channel's knobs at rest change no sample");
      auto law = [&](float knob) { return (std::pow(11.f, knob) - 1) / 10 / .5510106f; };
      turn(1, 0, 0); both(40); const size_t step = refL.size() - 40 * 256; const double early = gain((int)step, 110), late = gain((int)step + 4800, 4800); turn(.5f, 0, 0); both(40); const double half = gain((int)refL.size() - 4800, 4800); turn(0, 0, 0); both(40); const double none = gain((int)refL.size() - 2400, 2400); turn(rest, 0, 0); both(40); const double back = gain((int)refL.size() - 4800, 4800);
      printf("      volume knob at 100, 50, 0 and 78 %%: %.4f %.4f %.4f %.4f times as loud, %.2f within the first 2 ms\n", late, half, none, back, early); check(std::fabs(late - law(1)) < 1e-3 && std::fabs(half - law(.5f)) < 1e-3 && none == 0 && std::fabs(back - 1) < 1e-6, "the channel's volume knob sets how loud NiilBongo is, also while a sound rings"); check(early > 1.02 && early < 1.5, "and it moves without a step");
      turn(rest, -1, 0); both(40); const int end = (int)refL.size() - 4800; const double l1 = gain(end, 4800, 0), r1 = gain(end, 4800, 1); turn(rest, .5f, 0); both(40); const int end2 = (int)refL.size() - 4800; const double l2 = gain(end2, 4800, 0), r2 = gain(end2, 4800, 1); check(std::fabs(l1 - 1.4142) < .001 && r1 == 0 && std::fabs(l2 - .5412) < .001 && std::fabs(r2 - 1.3066) < .001, "its panning knob moves the kit by FL's own panning law");
      strike(1, 0, 0); both(8); check(std::fabs(gain(0, 480) - law(1)) < 1e-3, "a note after silence starts at the knob's level at once"); strike(rest, .4f, 0, -.4f); both(40); check(std::fabs(gain(4800, 4800, 1) / gain(4800, 4800, 0) - 1.9626) < .002, "a note's own pan and the channel's add up");
      strike(rest, 0, 200); both(100); const double up = pitch(); strike(rest, 0, -1200); both(100); const double down = pitch(); strike(rest, 0, -6000); both(100); const double root = pitch(); printf("      the pad's note at the channel's pitch 0, +2 and -12 semitones: %.1f %.1f %.1f Hz\n", a4, up, down); check(std::fabs(up / a4 - std::exp2(2 / 12.)) < .001 && std::fabs(down / a4 - .5) < .001 && std::fabs(root - a4) < .2, "its pitch knob tunes the pads, a root note of its own doesn't");
      const auto now = project(); openProject(now); strike(1, 0, 0); both(8); check(std::fabs(gain(0, 480) - law(1)) < 1e-3, "and so it is when the project is opened again");
      for (int bits : {0, 2}) { auto was = now; was[was.size() - 4] = (uint8_t)bits; openProject(was); { for (int i = 0; i < 8; ++i) on(1, kC5 + 100); play(8); } plug->ProcessEvent(FPE_MIDI_Vol, 20, 0); plug->ProcessEvent(FPE_MIDI_Pitch, 300, 0); strike(1, -1, 200, 0, bits ? .8f : 1.f); both(40); check(same(), bits ? "a project from 1.0.14 keeps its sound, wherever the channel's knobs stand" : "and so does one from before it"); }
      openProject(made); { for (int i = 0; i < 8; ++i) on(0, kC5); play(8); } strike(rest, 0, 0); P[0].FinalLevels = {NAN, NAN, NAN, 0, 0}; both(40); plug->ProcessEvent(FPE_MIDI_Pitch, 0, 0); { float no = NAN; int bits; memcpy(&bits, &no, 4); plug->ProcessEvent(FPE_MIDI_Vol, 100, bits); } both(8); check(same(), "a knob that is no number counts as one at rest");
      if (ringing > 0) plug->Voice_Release(ringing); play(1); plug->Dispatcher(FPD_Flush, 0, 0); openProject(fresh); play(100); }
    // 1.1.0: FL may stop asking a plugin for sound while it plays no notes; NiilBongo's own groove and a click on a pad need it all the time
    check(plug->Info->Flags & FPF_CantSmartDisable, "FL's Smart disable leaves NiilBongo alone");
    // 1.1.0: a brush stays on the head as long as FL's note, and no longer: also when FL forgets a note, or holds more of them than there are handles for
    { const auto fresh = project(); Kit k = factoryKit(0); { Pad& p = k.pad[0]; const float note = p.fx.note; p = {}; std::snprintf(p.name, sizeof p.name, "Stir"); p.fx.note = note; for (Sound& l : p.layer) l.on = 0; Sound& t = p.layer[0]; t.on = 1; t.model = Membrane; t.tune = 200; t.body = .5f; t.noise = .8f; t.noiseMode = NoiseStir; t.spread = 1; t.noiseDecay = .1f; t.decay = .3f; }
      load(k); auto start = [&] { voice(0, .8f, kC5); return plug->TriggerVoice(&P[0], 0); }; auto down = [&] { play(100); const size_t at = out.size(); play(40); return sumOf(at) > 5; }; auto up = [&] { play(200); const size_t at = out.size(); play(40); const bool still = sumOf(at) < .1f; plug->Dispatcher(FPD_Flush, 0, 0); play(4); return still; };
      TVoiceHandle h = start(); bool stays = down(); plug->Voice_Release(h); const bool released = stays && up(); h = start(); stays = down(); plug->Voice_Kill(h); const bool killed = stays && up();
      std::vector<TVoiceHandle> many; for (int i = 0; i < 400; ++i) { many.push_back(start()); if (i % 8 == 7) play(1); } int none = 0; stays = down(); for (auto v : many) if (v > 0) plug->Voice_Release(v); else ++none; const bool crowd = stays && up();
      printf("      released %d, killed %d, 400 notes at once (%d without a handle) %d\n", released, killed, none, crowd); check(released && killed && crowd && none > 0, "a brush leaves the head with FL's note, also when FL kills the note or holds hundreds"); openProject(fresh); play(100); }
    // choke: the closed hat cuts the open hat
    { size_t at = out.size(); on(0, (4600 + kShift)); play(60); const float ring = sumOf(out.size() - 256 * 20); (void)at; play(400); at = out.size(); on(0, (4600 + kShift)); play(8); on(1, (4200 + kShift)); play(52); play(40); const float cut = sumOf(out.size() - 256 * 20);
      at = out.size(); on(0, (4600 + kShift)); play(100); const float open = sumOf(out.size() - 256 * 20); check(open > cut * 4 && ring > 0, "the closed hat chokes the open hat"); play(400); }
    // parameters
    { const int p = kNumMaster + 0 * kPadParams + PLevel; plug->ProcessParam(p, 0, REC_UpdateValue); size_t at = out.size(); on(0, (3600 + kShift)); play(60); check(sumOf(at) < 1e-3f, "Pad A1 Level at zero silences the kick"); plug->ProcessParam(p, (int)(toNorm(kPadFields[0], 0) * 65536), REC_UpdateValue); play(200); }
    { // an automation clip: FL asks which numbers a plugin wants (question 50, since its version 20; no answer means 0 to 65,536), then how far the knob goes, and moves it
      const int p = MVolume, was = getp(p); const bool plain = !plug->Dispatcher(50, 0, 0) && plug->ProcessParam(p, 0, REC_FromMIDI) == 0 && plug->ProcessParam(p, 65536, REC_FromMIDI) == 65536 && getp(p) == was;
      plug->ProcessParam(p, 65536, REC_UpdateValue | REC_FromMIDI); const int top = getp(p); plug->ProcessParam(p, 0, REC_UpdateValue | REC_FromMIDI); const int bottom = getp(p); plug->ProcessParam(p, was, REC_UpdateValue); check(plain && top == 65536 && bottom == 0 && getp(p) == was, "an automation clip reaches both ends of a knob"); }
    { plug->GetName(FPN_ParamValue, MDlyTime, (int)(toNorm(kMasterFields[MDlyTime], 3) * 65536), name); check(!strcmp(name, "1/8 D"), "values read in words"); }
    // outputs: pads on their own mixer tracks
    { Kit k = factoryKit(0); k.applyFx(2, false); /* 1.0.8: Dry has no reverb bus to reach */ k.pad[0].fx.output = 3; k.pad[0].fx.reverb = 0; /* 1.0.13: in Mix every pad has a little */ k.pad[2].fx.output = 16; k.pad[2].fx.reverb = .5f; load(k); play(4); std::fill(trackSum.begin(), trackSum.end(), 0.f); on(0, (3600 + kShift)); play(60);
      check(trackSum[3] > 50 && trackSum[0] < 1e-3f, "a pad sent to track +3 plays there and not on the channel's own track"); play(300); std::fill(trackSum.begin(), trackSum.end(), 0.f); on(0, (3800 + kShift)); play(200);
      check(trackSum[16] > 20 && trackSum[0] > .5f && trackSum[3] < 1e-3f, "its reverb send still reaches the main output"); check(locks == 0, "mixer locks are balanced");
      const Kit back = saved(); check(back.pad[0].fx.output == 3 && back.pad[2].fx.reverb == .5f && !strcmp(back.name, "House"), "the project keeps the kit and its routing"); }
    { uint8_t junk[64] = {1, 2, 3}; IStream* s; CreateStreamOnHGlobal(nullptr, TRUE, &s); const int32_t n = 60; ULONG w; s->Write(&n, 4, &w); s->Write(junk, 60, &w); LARGE_INTEGER z{}; s->Seek(z, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(s, FALSE); s->Release(); check(!strcmp(saved().name, "House"), "a state that is not ours changes nothing"); }
    // every factory kit loads and plays without trouble
    { bool fine = true, loud = true; for (int k = 0; k < kNumFactoryKits; ++k) { load(factoryKit(k)); size_t at = out.size(); for (int n = kFirstNote; n < kFirstNote + 32; ++n) { voice(0, .9f, n * 100.f); { auto v = plug->TriggerVoice(&P[0], 0); if (v > 0) plug->Voice_Release(v); } play(6); } play(30); float pk = 0; for (size_t i = at; i < out.size(); ++i) { fine &= std::isfinite(out[i]) && std::isfinite(outR[i]); pk = std::max(pk, fabsf(out[i])); } loud &= pk > .05f && pk <= 1; play(60); }
      check(fine, "all the kits play finite sound"); check(loud, "the limiter keeps every kit under full scale"); load(factoryKit(0)); play(400); }

    // the window
    WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "H"; RegisterClassA(&wc);
    HWND w = CreateWindowA("H", "host", WS_POPUP | WS_VISIBLE, 0, 0, 1040, 708, 0, 0, 0, 0);
    const double t1 = ms(); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); HWND e = plug->EditorHandle; RedrawWindow(e, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); const double shown = ms() - t1; check(e && IsWindow(e), "window opens");
    printf("      loaded in %.0f ms, the window drawn in %.0f ms\n", loaded, shown); check(loaded + shown < 3000, "the plugin opens at once"); /* it once took over 5 seconds in FL Studio; it is .2 to .3 here */ RECT c; GetClientRect(e, &c); check(c.right == 1040 && c.bottom == 708, "at its own size"); shot(e, dir, "quick");
    { pump(300); HDC dc = GetDC(e); const COLORREF band = GetPixel(dc, 488, 140), page = GetPixel(dc, 488, 300), foot = GetPixel(dc, 8, 700), head = GetPixel(dc, 8, 8), logo = GetPixel(dc, 60, 33); ReleaseDC(e, dc); check(band != page && foot != page && head != logo && head != page, "the pad's display hangs under the header, the groove and the hint line are under the pages"); }
    // 1.0.2: AGGRO turns red at full and light blue at mellow (a picture each for the eye)
    dragTo(e, {{904, 496}, {904, 100}}); pump(80); shot(e, dir, "aggro_max"); check(getp(kAggroParam) > 60000, "AGGRO drags to full"); dragTo(e, {{904, 496}, {904, 900}}); pump(80); shot(e, dir, "aggro_mellow"); { auto dot = [&] { pump(200); HDC dc = GetDC(e); const COLORREF c = GetPixel(dc, 924, 520); ReleaseDC(e, dc); return c; }; const COLORREF blue = dot(); plug->ProcessParam(kAggroParam, 32768, REC_UpdateValue); check(dot() != blue, "a knob FL moves is drawn again"); }
    // 1.0.8: the FX switch next to AGGRO picks a state; the master follows and Undo takes it back
    { pump(900); const int was = getp(kFxParam); click(e, 610, 476); pump(900); shot(e, dir, "fx_big"); const int big = getp(kFxParam), rev = getp(MRevLevel); click(e, 928, 32); pump(200); /* 900 ms: the window takes a change as an undo step once it has stood still, and Windows' timers tick slower than Wine's */
      const int after = getp(kFxParam); if (big != 65536 || rev <= 0 || after != was) std::printf("      FX was %d, Big %d, reverb %d, after Undo %d\n", was, big, rev, after);
      check(big == 65536 && rev > 0 && after == was, "the FX switch picks Big, its reverb comes in, Undo takes it back"); click(e, 530, 440); pump(200); check(getp(kFxParam) == 0 && getp(MRevLevel) == 0, "and Dry has no reverb"); }
    // 1.0.14 (Eetu: "The per pad channel selection needs to be more accessible"): the pad's own mixer track, from the corner of its display on every page and from its right-click menu
    { auto keys = [&](int downs, int after = -1) { for (int i = 0; i < downs; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); if (after >= 0) { PostMessageA(e, WM_KEYDOWN, VK_RIGHT, 0); for (int i = 0; i < after; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); } PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); };
      auto outs = [&] { const Kit k = saved(); std::vector<int> o; for (const Pad& p : k.pad) o.push_back((int)p.fx.output); return o; }; auto want = outs(); bool pages = true;
      for (int t = 0; t < 6; ++t) { click(e, tabAt(t).x, tabAt(t).y); pump(20); keys(t + 2); click(e, 976, 86); pump(20); want[0] = t + 1; pages &= outs() == want; if (t == 1) shot(e, dir, "track"); } // the menu: Main, then Track +1 to +16
      check(pages, "the Track button sends the selected pad to a mixer track, on every page"); plug->Dispatcher(FPD_Flush, 0, 0); play(4); std::fill(trackSum.begin(), trackSum.end(), 0.f); on(0, 3600 + kShift); play(60); check(trackSum[6] > 50 && trackSum[0] < 1e-3f, "and the pad plays there"); play(300);
      click(e, tabAt(0).x, tabAt(0).y); pump(900); keys(5, 2); rclick(e, padAt(2).x, padAt(2).y); pump(20); want[2] = 2; check(outs() == want, "so does Mixer track in a pad's right-click menu"); /* Rename, Copy, Paste, Clear, Mixer track > Main, +1, +2 */
      pump(900); click(e, 928, 32); pump(200); want[2] = 0; check(outs() == want, "and Undo takes it back"); click(e, padAt(0).x, padAt(0).y); keys(1); click(e, 976, 86); pump(900); want[0] = 0; check(outs() == want, "Main brings a pad back"); play(300); }
    { size_t at = out.size(); const POINT p = padAt(2); click(e, p.x, p.y); play(60); check(sumOf(at) > 20, "clicking a pad plays it"); pump(80); shot(e, dir, "hit"); play(300); }
    // 1.0.14: Note/Noise on the Quick page is the selected pad's Character; the project keeps it and Undo takes it back
    { pump(900); const float was = saved().pad[2].fx.character; dragTo(e, {knobAt(10), {knobAt(10).x, knobAt(10).y - 38}}); const float now = saved().pad[2].fx.character; pump(900); shot(e, dir, "character"); click(e, 928, 32); pump(200);
      check(now > was + .1f && now <= 1 && saved().pad[2].fx.character == was, "the Note/Noise knob moves the pad's character, Undo takes it back"); }
    { // values typed into knobs: as the knob shows them, as people write them, and nothing at all when the box is left as it opened
      pump(900); const auto was = project(); click(e, padAt(0).x, padAt(0).y); click(e, tabAt(2).x, tabAt(2).y); const int cutoff = kNumMaster + PCutoff;
      auto type = [&](int knob, const wchar_t* text) { const LPARAM at = MAKELPARAM(knobAt(knob).x, knobAt(knob).y); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, at); SendMessageA(e, WM_LBUTTONUP, MK_CONTROL, at);
          const HWND box = FindWindowExW(e, nullptr, L"EDIT", nullptr); if (!box) return PadFx(); if (text) SetWindowTextW(box, text); SendMessageW(box, WM_KEYDOWN, VK_RETURN, 0); pump(80); return saved().pad[0].fx; };
      const float left = type(1, L"30% left").pan, again = type(1, nullptr).pan, centre = type(1, L"Centre").pan; check(std::fabs(left + .3f) < 1e-4f && again == left && centre == 0, "a panning typed as it is shown goes to its side, and stays when the box is left as it opened");
      const float comma = type(8, L"1,5").cutoff, bare = type(8, L"450").cutoff, times = type(3, L"x1.5").decay; check(std::fabs(comma - 1500) < 1 && std::fabs(bare - 450) < .5f && std::fabs(times - 1.5f) < 1e-3f, "typed values are read as the knob shows them, with a point or a comma");
      plug->ProcessParam(cutoff, 40001, REC_UpdateValue | REC_UpdateControl); pump(60); const float odd = saved().pad[0].fx.cutoff; const int before = changes; check(type(8, nullptr).cutoff == odd && changes == before, "Enter in a box that was not changed changes nothing");
      openProject(was); click(e, tabAt(0).x, tabAt(0).y); play(300); }
    { // 1.1.0: FL hears when a key of its piano roll has another name. Until then it heard only of a kit that was picked in the window: a pad kept its old name there when it was renamed or got another note, and so did a whole kit when a project was opened
      pump(900); const auto was = project(); bool all = true; click(e, padAt(0).x, padAt(0).y); click(e, tabAt(2).x, tabAt(2).y); namesTold = 0;
      auto heard = [&](const char* after, int times = 1) { const Kit k = saved(); int off = 0; for (int key = 0; key < 128; ++key) off += roll[key] != keyName(k, key); if (namesTold != times || off) { all = false; printf("      after %s FL was told %d times, and shows %d wrong names\n", after, namesTold, off); } namesTold = 0; };
      auto turn = [&](int knob) { POINT p = knobAt(knob); ClientToScreen(e, &p); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(p.x, p.y)); pump(20); };
      click(e, 520, 86); if (const HWND box = FindWindowExW(e, nullptr, L"EDIT", nullptr)) { SetWindowTextW(box, L"Hyv\u00e4"); SendMessageW(box, WM_KEYDOWN, VK_RETURN, 0); } pump(80); heard("a pad was renamed"); all &= roll[kFirstNote] == "Hyv\xC3\xA4";
      turn(19); heard("a pad got another note"); all &= roll[kFirstNote].empty() && roll[kFirstNote + 1] == "Hyv\xC3\xA4"; turn(0); click(e, tabAt(0).x, tabAt(0).y); turn(1); heard("two knobs were turned", 0);
      dragTo(e, {padAt(0), {padAt(0).x + 20, padAt(0).y}, padAt(5)}); pump(20); heard("two pads changed places"); click(e, 460, 32); pump(900); heard("the next kit"); click(e, 928, 32); pump(200); heard("Undo"); int program = 0xC0 | 5 << 8; plug->MIDIIn(program); heard("a program change"); openProject(was); heard("a project was opened");
      check(all, "FL's piano roll shows the pads' names as they are now, and is told once for each change"); }
    { // 1.1.0: the computer's keys are the host's. A box for typing borrows them and gives them back to whoever had them; until then they fell to NiilBongo's window, and the host's space bar was dead until a click on it
      const auto was = project(); const HWND song = CreateWindowA("H", "song", WS_CHILD | WS_VISIBLE, 0, 0, 8, 8, w, 0, 0, 0), desk = CreateWindowA("H", "desk", WS_CHILD | WS_VISIBLE, 8, 0, 8, 8, w, 0, 0, 0); click(e, tabAt(2).x, tabAt(2).y);
      auto box = [&] { return FindWindowExW(e, nullptr, L"EDIT", nullptr); }; auto type = [&] { SetFocus(song); const LPARAM at = MAKELPARAM(knobAt(8).x, knobAt(8).y); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON | MK_CONTROL, at); SendMessageA(e, WM_LBUTTONUP, MK_CONTROL, at); pump(40); return box() && GetFocus() == box(); };
      auto back = [&](HWND to) { pump(60); if (GetFocus() != to) printf("      the keys are with %s\n", GetFocus() == e ? "NiilBongo's window" : GetFocus() == w ? "the window around it" : box() ? "the box" : "nobody"); return !box() && GetFocus() == to; };
      bool ok = type(); if (box()) SendMessageW(box(), WM_KEYDOWN, VK_RETURN, 0); ok &= back(song); ok &= type(); if (box()) SendMessageW(box(), WM_KEYDOWN, VK_ESCAPE, 0); ok &= back(song); ok &= type(); click(e, 6, 300); ok &= back(song); check(ok, "after a typed value the computer's keys go back to FL: Enter, Esc or a click beside the box");
      ok = type(); SetFocus(desk); ok &= back(desk); check(ok, "and stay where a click on FL itself took them");
      static int heard = 0; const LONG_PTR plain = SetWindowLongPtrA(w, GWLP_WNDPROC, (LONG_PTR)(WNDPROC)[](HWND h, UINT m, WPARAM k, LPARAM l) -> LRESULT { heard += (m == WM_KEYDOWN || m == WM_KEYUP) && k == VK_SPACE; return DefWindowProcA(h, m, k, l); });
      PostMessageA(e, WM_KEYDOWN, VK_SPACE, 1 | 0x39 << 16); PostMessageA(e, WM_KEYUP, VK_SPACE, 1 | 0x39 << 16 | 3u << 30); pump(40); SetWindowLongPtrA(w, GWLP_WNDPROC, plain); check(heard == 2, "a key that a host hands to NiilBongo's window goes on to the host"); DestroyWindow(song); DestroyWindow(desk); openProject(was); click(e, tabAt(0).x, tabAt(0).y); play(300); }
    { // names typed in letters of two bytes, longer than their place: the last letter was cut in half until 1.0.14, and Windows throws at half a letter in the name of a file, which ended the host
      pump(900); const auto was = project(); click(e, padAt(0).x, padAt(0).y); click(e, tabAt(2).x, tabAt(2).y); auto keys = [&](int downs) { for (int i = 0; i < downs; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); };
      auto enter = [&](const wchar_t* t) { const HWND box = FindWindowExW(e, nullptr, L"EDIT", nullptr); if (!box) return false; SetWindowTextW(box, t); SendMessageW(box, WM_KEYDOWN, VK_RETURN, 0); pump(80); return true; };
      const std::wstring dots(1, (wchar_t)0xE4); std::wstring longName, fits; std::vector<uint8_t> bytes; for (int i = 0; i < 40; ++i) { longName += dots; if (i < 11) { fits += dots; bytes.push_back(0xC3); bytes.push_back(0xA4); } } // a pad's name has room for 23 bytes: eleven letters
      click(e, 520, 86); const bool named = enter(longName.c_str()); const auto now = project(); const auto at = std::search(now.begin(), now.end(), bytes.begin(), bytes.end()); check(named && now.end() - at > 22 && at[22] == 0, "a name too long for a pad ends with a whole letter");
      wchar_t docs[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs); const std::wstring file = std::wstring(docs) + L"\\NiilBongo\\Sounds\\" + fits + L".niilpad"; DeleteFileW(file.c_str());
      keys(8); rclick(e, padAt(0).x, padAt(0).y); pump(20); const bool asked = enter(longName.c_str()); check(asked && GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES, "and a sound saved under such a name is there"); DeleteFileW(file.c_str()); // Rename, Copy, Paste, Clear, Mixer track, My sounds, Sound from a kit, Save sound as
      openProject(was); click(e, tabAt(0).x, tabAt(0).y); play(300); }
    { // 1.1.0: a file of yours stays. Until then a kit or a sound that was saved, shared or dropped on the window took the place of any other with its name, without a word
      pump(900); const auto was = project(); std::error_code ec; wchar_t docs[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_PERSONAL, nullptr, 0, docs);
      const fs::path mine = fs::path(docs) / L"NiilBongo", kits = mine / L"Kits", sounds = mine / L"Sounds", out = fs::temp_directory_path(ec) / L"NB dropped"; for (const auto& f : {kits, sounds, out}) fs::create_directories(f, ec);
      auto tidy = [&] { for (const auto& f : {kits, sounds, out}) for (const wchar_t* n : {L"", L" (2)", L" (3)"}) for (const wchar_t* t : {L".niilbongo", L".niilpad"}) fs::remove(f / (std::wstring(L"NB Stay") + n + t), ec); }; tidy();
      auto file = [](const fs::path& p) { return readFile(p.u8string(), 1u << 23); }; auto there = [&](const fs::path& p) { return fs::exists(p, ec); }; auto kit = [&] { return std::string(saved().name); };
      auto drop = [&](const fs::path& p) { const std::wstring t = p.wstring(); const HGLOBAL g = GlobalAlloc(GHND, sizeof(DROPFILES) + (t.size() + 2) * sizeof(wchar_t)); auto* d = (DROPFILES*)GlobalLock(g); d->pFiles = sizeof(DROPFILES); d->fWide = TRUE; memcpy((char*)d + sizeof(DROPFILES), t.c_str(), t.size() * sizeof(wchar_t)); GlobalUnlock(g); SendMessageW(e, WM_DROPFILES, (WPARAM)g, 0); pump(100); };
      auto keys = [&](int downs) { for (int i = 0; i < downs; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, downs ? VK_RETURN : VK_ESCAPE, 0); };
      auto type = [&](const wchar_t* t, int downs) { const HWND box = FindWindowExW(e, nullptr, L"EDIT", nullptr); if (!box) return false; SetWindowTextW(box, t); SendMessageW(box, WM_KEYDOWN, VK_RETURN, 0); keys(downs); pump(120); return true; }; // and the answer in the menu that asks: 2 replaces, 3 keeps both, 0 is Esc
      Kit a = factoryKit(0), b = factoryKit(1); a.kind = b.kind = UserKit; setName(a.name, "NB Stay"); setName(b.name, "NB Stay"); const fs::path own = kits / L"NB Stay.niilbongo", second = kits / L"NB Stay (2).niilbongo", other = out / L"NB Stay.niilbongo"; saveKitFile(own.u8string(), a); saveKitFile(other.u8string(), b); const auto first = file(own);
      drop(other); const bool stays = file(own) == first && there(second) && kit() == "NB Stay (2)"; drop(other); const bool once = kit() == "NB Stay (2)" && !there(kits / L"NB Stay (3).niilbongo"); drop(own); const bool same = kit() == "NB Stay" && file(own) == first && !there(kits / L"NB Stay (3).niilbongo");
      check(stays && once && same, "a dropped kit goes beside your own of that name, and only once"); drop(other);
      auto saveAs = [&](int downs) { keys(4); click(e, 300, 32); pump(20); return type(L"NB Stay", downs); }; // Drum kits, Percussion kits, My kits, Save kit as
      const bool box = saveAs(0), none = box && file(own) == first && kit() == "NB Stay (2)"; saveAs(3); const bool both = file(own) == first && kit() == "NB Stay (2)"; saveAs(2); const bool replaced = file(own) != first && kit() == "NB Stay";
      if (!none || !both || !replaced) std::printf("      a box %d, Esc %d, keep both %d, replace %d, now \"%s\"\n", box, none, both, replaced, kit().c_str()); check(none && both && replaced, "a kit saved under the name of another one asks first: replace it, keep both, or neither");
      const auto now = file(own); click(e, tabAt(3).x, tabAt(3).y); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 20}}); saveAs(0); check(file(own) != now && !there(kits / L"NB Stay (3).niilbongo"), "but not when the kit that plays is saved again");
      { const auto then = file(own); plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); e = plug->EditorHandle; pump(300); click(e, tabAt(3).x, tabAt(3).y); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y + 20}}); saveAs(0); check(file(own) != then && !there(kits / L"NB Stay (3).niilbongo"), "nor when the window was closed in between"); }
      Pad p = factoryKit(1).pad[0]; setName(p.name, "NB Stay"); const fs::path thump = sounds / L"NB Stay.niilpad", next = sounds / L"NB Stay (2).niilpad"; savePadFile(thump.u8string(), p); const auto sound = file(thump); click(e, padAt(3).x, padAt(3).y);
      auto saveSound = [&](int downs) { for (int i = 0; i < 8; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); rclick(e, padAt(3).x, padAt(3).y); pump(20); return type(L"NB Stay", downs); };
      const bool open = saveSound(0), neither = file(thump) == sound && !there(next); saveSound(3); Pad kept; const bool two = file(thump) == sound && loadPadFile(next.u8string(), kept) && !std::strcmp(kept.name, "NB Stay"); saveSound(2); const bool gone = file(thump) != sound;
      if (!open || !neither || !two || !gone) std::printf("      a box %d, Esc %d, keep both %d, replace %d\n", open, neither, two, gone); check(open && neither && two && gone, "and so it is with a sound: every kit has a pad called Kick");
      // 1.1.0: a kit that somebody made with a newer version opens, and a message says why some of it is silent. Until then those sounds played as others
      static std::wstring said; auto hear = [](HWND, UINT, UINT_PTR, DWORD) { const HWND m = FindWindowW(L"#32770", L"NiilBongo"); if (!m) return; wchar_t t[300] = {}; GetDlgItemTextW(m, 0xFFFF, t, 300); if (*t) said = t; PostMessageW(m, WM_COMMAND, IDOK, 0); }; const UINT_PTR ears = SetTimer(nullptr, 0, 50, hear);
      Kit n = factoryKit(2); n.kind = UserKit; setName(n.name, "NB Stay"); for (auto& l : n.pad[0].layer) l.on = 0; n.pad[0].layer[0].on = 1; n.pad[0].layer[0].model = kNumModels; tidy(); saveKitFile(other.u8string(), n);
      drop(other); const bool newer = said.find(L"newer NiilBongo") != std::wstring::npos, quiet = kit() == "NB Stay" && !std::strcmp(saved().pad[1].name, n.pad[1].name) && saved().pad[0].layers() == 0; said.clear(); saveKitFile(other.u8string(), b); drop(other); const bool silent = said.empty(); std::ofstream(other, std::ios::binary) << "a letter"; drop(other); const bool none2 = said.find(L"is not a NiilBongo kit") != std::wstring::npos;
      KillTimer(nullptr, ears); if (!newer || !quiet || !silent || !none2) std::printf("      a newer kit %d, its sound silent %d, a kit of today without a message %d, a letter %d\n", newer, quiet, silent, none2); check(newer && quiet && silent && none2, "a kit made with a newer version opens, and a message says why some of it is silent");
      tidy(); openProject(was); click(e, tabAt(0).x, tabAt(0).y); play(300); }
    { // 1.1.0: a right click ends typing as a click does. The box stayed open, and the name went to the pad that had been right-clicked
      pump(900); const auto was = project(); const std::string before = saved().pad[1].name; click(e, padAt(0).x, padAt(0).y); click(e, tabAt(2).x, tabAt(2).y); click(e, 520, 86); const HWND box = FindWindowExW(e, nullptr, L"EDIT", nullptr); if (box) SetWindowTextW(box, L"NB Mine");
      PostMessageA(e, WM_KEYDOWN, VK_ESCAPE, 0); rclick(e, padAt(1).x, padAt(1).y); pump(60); const HWND open = FindWindowExW(e, nullptr, L"EDIT", nullptr); if (open) { SendMessageW(open, WM_KEYDOWN, VK_RETURN, 0); pump(60); } const Kit k = saved();
      if (std::strcmp(k.pad[0].name, "NB Mine") || before != k.pad[1].name) std::printf("      the box %s, A1 \"%s\", A2 \"%s\"\n", open ? "stays" : "closes", k.pad[0].name, k.pad[1].name); check(box && !open && !std::strcmp(k.pad[0].name, "NB Mine") && before == k.pad[1].name, "a right click elsewhere ends typing, and the name goes to its own pad");
      // 1.1.0: a touchpad turns the wheel by parts of a step. On a knob with steps each was rounded away
      auto wheel = [&](int delta) { POINT at = knobAt(7); ClientToScreen(e, &at); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, (WORD)delta), MAKELPARAM(at.x, at.y)); return (int)std::lround(saved().pad[0].fx.filter); };
      openProject(was); click(e, padAt(0).x, padAt(0).y); const int start = (int)std::lround(saved().pad[0].fx.filter); int part[4]; for (int& v : part) v = wheel(30); const int whole = wheel(120), down = wheel(-120), less = wheel(-60), less2 = wheel(-60);
      if (part[2] != start || part[3] != start + 1 || whole != start + 2) std::printf("      Filter %d: quarters of a step %d %d %d %d, a step %d, back %d, halves %d %d\n", start, part[0], part[1], part[2], part[3], whole, down, less, less2);
      check(part[0] == start && part[2] == start && part[3] == start + 1 && whole == start + 2 && down == start + 1 && less == start + 1 && less2 == start, "small turns of a touchpad add up on a knob with steps"); openProject(was); click(e, tabAt(0).x, tabAt(0).y); play(300); }
    click(e, tabAt(1).x, tabAt(1).y); shot(e, dir, "sound"); click(e, tabAt(2).x, tabAt(2).y); shot(e, dir, "pad"); click(e, tabAt(3).x, tabAt(3).y); shot(e, dir, "master");
    { const int before = changes; const int vol = MVolume; const int was = getp(vol); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 38}}); check(getp(vol) > was && changes > before, "dragging the Volume knob tells FL"); plug->ProcessParam(vol, was, REC_UpdateValue);
    // 1.0.3: Undo and Redo: a knob's drag is one step
    { const int vol = MVolume; pump(900); const int was = getp(vol); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 38}}); const int moved = getp(vol); pump(900);
      click(e, 928, 32); pump(200); const int back = getp(vol); click(e, 964, 32); pump(200); check(moved != was && back == was && getp(vol) == moved, "Undo takes a knob's drag back, Redo brings it again"); plug->ProcessParam(vol, was, REC_UpdateValue); pump(900);
      /* a change right after Undo leaves nothing to redo; pressed within half a second, Redo used to take a kit from an empty list */
      const Kit before = saved(); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 38}}); pump(900); click(e, 928, 32); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 20}}); const int turned = getp(vol); click(e, 964, 32); const Kit after = saved(); const int kept = getp(vol); click(e, 928, 32); pump(200);
      check(kept == turned && !memcmp(after.pad, before.pad, sizeof before.pad) && getp(vol) == was, "a change right after Undo leaves nothing to redo, and can be taken back at once"); plug->ProcessParam(vol, was, REC_UpdateValue); pump(900); }
      { // 1.1.0: automation is no step for Undo: a knob turned here can be taken back while the song plays, and the automated knobs stay where the song has them
        const int size = MRevSize; const int first = getp(vol), rev = getp(size), fx = getp(kFxParam); pump(900); dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 38}}); const int turned = getp(vol); pump(900);
        songBeats = 0; songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); auto sung = [&](int p, int value) { plug->ProcessParam(p, value, REC_UpdateValue | REC_FromMIDI); play(20); pump(500); };
        play(20); for (int k = 1; k <= 3; ++k) sung(size, 20000 + 9000 * k); sung(kFxParam, 65536); sung(size, 30000); const int now = getp(size);
        click(e, 928, 32); pump(500); const int back = getp(vol), stays = getp(size), state = getp(kFxParam); sung(size, 40000); click(e, 964, 32); pump(500); const int again = getp(vol), on = getp(size);
        songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); play(20); if (back != first || again != turned || stays != now || on != 40000 || state != 65536) std::printf("      Volume %d, turned %d, Undo %d, Redo %d; Size %d stays %d, then %d; FX %d\n", first, turned, back, again, now, stays, on, state);
        check(turned != first && back == first && again == turned && stays == now && on == 40000 && state == 65536, "while a song automates other knobs, Undo and Redo take what was turned here, and leave those where the song has them");
        plug->ProcessParam(kFxParam, fx, REC_UpdateValue); plug->ProcessParam(size, rev, REC_UpdateValue); plug->ProcessParam(vol, first, REC_UpdateValue); pump(900); }
      { // 1.1.0: what was turned here and what the song moved right before another kit is picked belong to the kit that goes: Undo brings it back with both, and the next Undo takes the knob turned here back
        const auto was = project(); const Kit old = saved(); const int size = MRevSize, first = getp(vol), rev = getp(size), sung = rev > 32768 ? 9000 : 57000; songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); play(20); pump(900);
        dragTo(e, {knobAt(20), {knobAt(20).x, knobAt(20).y - 38}}); const int turned = getp(vol); plug->ProcessParam(size, sung, REC_UpdateValue | REC_FromMIDI); play(2); click(e, 460, 32); const bool other = strcmp(saved().name, old.name) != 0; pump(900);
        click(e, 928, 32); pump(500); const bool home = !strcmp(saved().name, old.name); const int v1 = getp(vol), s1 = getp(size); click(e, 928, 32); pump(500); const int v2 = getp(vol), s2 = getp(size); songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); play(20);
        const bool good = other && home && turned != first && v1 == turned && s1 == sung && v2 == first && s2 == sung; if (!good) std::printf("      another kit %d, back %d; Volume %d, turned %d, Undo %d and %d; Size %d, moved to %d, Undo %d and %d\n", other, home, first, turned, v1, v2, rev, sung, s1, s2);
        check(good, "a knob turned right before another kit is picked is a step of its own, and what the song moved then stays moved"); openProject(was); pump(900); }
      { // 1.1.0: another kit is picked, and a moment later the song moves the FX switch: Undo brings the first kit back with its own Dry, Room, Mix and Big (they were those of the kit that was picked)
        const auto whole = [] { const auto v = project(); auto own = std::make_unique<Drums>(); loadState(*own, v.data() + 4, v.size() - 4 - kMark); return own->kit; }; /* with the effects kept for each FX state: saved() leaves them out */
        const auto was = project(); const Kit old = whole(); songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); play(20); pump(3200); /* nothing was turned here for 3 seconds: what moves is the song's */
        click(e, 460, 32); const Kit next = whole(); plug->ProcessParam(kFxParam, 65536, REC_UpdateValue | REC_FromMIDI); play(2); pump(900); click(e, 928, 32); pump(500); const Kit back = whole(); songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); play(20);
        int own = 0, others = 0; for (int f = 0; f < kFxStates; ++f) { own += !memcmp(&back.fxs[f], &old.fxs[f], sizeof old.fxs[f]); others += memcmp(&next.fxs[f], &old.fxs[f], sizeof old.fxs[f]) != 0; }
        const bool good = strcmp(next.name, old.name) && others && !strcmp(back.name, old.name) && own == kFxStates && getp(kFxParam) == 65536; if (!good) std::printf("      from %s to %s and back to %s; %d of %d FX states are its own, FX %d\n", old.name, next.name, back.name, own, kFxStates, getp(kFxParam));
        check(good, "a kit that Undo brings back has the effects of its own FX states, whatever the song did meanwhile"); openProject(was); pump(900); }
      const int lim = getp(MLimit); click(e, knobAt(18).x, knobAt(18).y); const int off = getp(MLimit); click(e, knobAt(18).x, knobAt(18).y); check(lim == 65536 && off == 0 && getp(MLimit) == 65536, "a click flips the Limiter switch"); }
    { click(e, tabAt(4).x, tabAt(4).y); pump(60); shot(e, dir, "touch"); const int gh = kTouchParam + TGhosts, was = getp(gh); /* 1.0.11: the Touch page */
      dragTo(e, {knobAt(8), {knobAt(8).x, knobAt(8).y - 38}}); check(getp(gh) > was, "on Touch, dragging Ghost notes up tells FL"); plug->ProcessParam(gh, was, REC_UpdateValue); pump(900);
      /* 1.1.0: a tuning knob is a step of its own for Undo (it went back only together with the change before it) */
      const POINT at = knobAt(17); int tune = -1; const auto all = [&] { std::vector<int> v; for (int p = 0; p < kNumParams; ++p) v.push_back(getp(p)); return v; }; const auto rest = all(); dragTo(e, {knobAt(8), {knobAt(8).x, knobAt(8).y - 38}}); const int ghosts = getp(gh); pump(900);
      dragTo(e, {at, {at.x, at.y - 38}}); for (int p = kTuneParam; p < kNumParams; ++p) if (getp(p) != rest[p]) tune = p; pump(900); click(e, 928, 32); pump(500); const bool one = tune >= 0 && getp(tune) == rest[tune] && getp(gh) == ghosts; click(e, 928, 32); pump(500);
      if (!one || all() != rest) std::printf("      tuning knob %d, ghost notes %d, turned %d, after Undo %d\n", tune - kTuneParam, was, ghosts, getp(gh)); check(one && all() == rest, "a tuning knob is one step for Undo, and the knob turned before it is the next"); }
    { // 1.1.0: a host closes the window whenever another plugin is looked at. The next one goes on from there: the pad, the page, and the steps of Undo and Redo. Until then all of it was gone
      pump(900); const auto was = project(); const auto all = [] { std::vector<int> v; for (int p = 0; p < kNumParams; ++p) v.push_back(getp(p)); return v; }; const auto moved = [](const std::vector<int>& a, const std::vector<int>& b) { int n = 0, at = -1; for (int p = 0; p < kNumParams; ++p) if (a[p] != b[p]) { ++n; at = p; } return n == 1 ? at : -1; };
      const auto again = [&] { plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); e = plug->EditorHandle; pump(60); }; const auto turn = [&](int k, int by) { dragTo(e, {knobAt(k), {knobAt(k).x, knobAt(k).y - by}}); }; const auto press = [&](int x) { click(e, x, 32); pump(60); };
      click(e, padAt(6).x, padAt(6).y); click(e, tabAt(2).x, tabAt(2).y); const auto first = all(); turn(1, 40); const auto second = all(); pump(900); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(knobAt(0).x, knobAt(0).y)); SendMessageA(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(knobAt(0).x, knobAt(0).y + 40)); const auto third = all();
      again(); SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(knobAt(0).x, 300)); const bool still = all() == third; press(928); const bool one = all() == second; again(); press(928); const bool two = all() == first; again(); press(964); press(964); const bool on = all() == third;
      turn(1, -30); const int pan = moved(first, second), level = moved(second, third), same = moved(third, all()); if (!still || !one || !two || !on || pan < 0 || level < 0 || same != pan) std::printf("      closed in the middle of a turn: still %d; Undo %d and %d, Redo %d; Pan %d and Level %d turned, then %d\n", still, one, two, on, pan, level, same);
      check(still && one && two && on, "Undo and Redo go on in the next window, also from a turn that the closing cut short"); check(pan >= 0 && level >= 0 && same == pan, "which opens with the same pad on the same page");
      openProject(was); pump(900); }
    click(e, tabAt(1).x, tabAt(1).y); // back to Sound
    { pump(900); const Kit was = saved(); click(e, padAt(0).x, padAt(0).y); /* 1.1.0: a layer becomes a cinematic hit: as that was made, with knobs of its own */
      auto wheel = [&](int knob, int notches) { POINT p = knobAt(knob); ClientToScreen(e, &p); for (int i = 0; i < std::abs(notches); ++i) SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, notches > 0 ? 120 : -120), MAKELPARAM(p.x, p.y)); };
      wheel(0, kNumModels); Sound first = saved().pad[0].layer[0]; const float level = was.pad[0].layer[0].level;
      if (kModelsOffered <= Hit) { const int last = (int)first.model; Kit k = was; Sound& l = k.pad[0].layer[0]; l = was.pad[0].layer[0]; l.model = Membrane; l.noiseMode = 0; load(k); wheel(16, kNumNoiseModes); const int noise = (int)saved().pad[0].layer[0].noiseMode;
          check(last == kModelsOffered - 1 && noise == kNoisesOffered - 1, "the window offers no model and no noise that waits for its kit"); // a kit that has a hit shows it all the same
          l = hitSound(0); l.level = level; load(k); wheel(0, 1); first = saved().pad[0].layer[0]; }
      wheel(2, 1); wheel(3, 9); const Sound a = saved().pad[0].layer[0]; const float hz = kHits[1].body.hz;
      check((int)first.model == Hit && first.pitch == 0 && std::fabs(first.tune - kHits[0].body.hz) < .01f && first.tone == .5f && first.body == .5f && first.level == level, kModelsOffered > Hit ? "on the Sound page a layer turns into a cinematic hit as it was made" : "a kit that has a cinematic hit shows it as it was made");
      check((int)a.pitch == 1 && std::fabs(a.tune - hz) < .01f && (int)a.players == 9, "the next hit comes with its own pitch, and the knob beside it sets its players"); pump(300); shot(e, dir, "cinematic");
      plug->Dispatcher(FPD_Flush, 0, 0); on(0, kC5); render(40); const size_t at = out.size() - 256 * 8; double ring = 0; for (size_t i = at; i < out.size(); ++i) ring += (double)out[i] * out[i]; check(ring > 1e-3, "and it rings on after a short note"); plug->Dispatcher(FPD_Flush, 0, 0); load(was); }
    { pump(900); const Kit was = saved(); click(e, padAt(0).x, padAt(0).y); /* 1.1.0: a knob with steps walks through them under the mouse; it used to run through all of them within a few pixels, the more steps the faster */
      auto drag = [&](int knob, int up) { const POINT p = knobAt(knob); dragTo(e, {p, {p.x, p.y - up / 2}, {p.x, p.y - up}}); return saved().pad[0]; };
      const int model = (int)(drag(0, 40).layer[0].model - was.pad[0].layer[0].model); click(e, tabAt(2).x, tabAt(2).y); pump(20); const int note = (int)(drag(19, 12).fx.note - was.pad[0].fx.note), output = (int)(drag(6, 38).fx.output - was.pad[0].fx.output), filter = (int)(drag(7, 48).fx.filter - was.pad[0].fx.filter);
      printf("      a drag of 40 pixels on Model: %d steps, 12 on Note: %d, 38 on Output: %d, 48 on Filter: %d\n", model, note, output, filter); check(model == 2 && note == 4 && output == 2 && filter == 2, "a knob with steps walks through them under the mouse"); load(was); click(e, tabAt(1).x, tabAt(1).y); pump(900); }
    { const Kit a = saved(); dragTo(e, {padAt(0), {padAt(0).x + 20, padAt(0).y}, padAt(5)}); const Kit b = saved(); check(!strcmp(b.pad[5].name, a.pad[0].name) && !strcmp(b.pad[0].name, a.pad[5].name) && b.pad[5].fx.note == a.pad[5].fx.note, "dragging a pad onto another swaps their sounds, not their notes"); shot(e, dir, "swapped"); load(a); }
    click(e, 16 + 44 + 20, 566); shot(e, dir, "bank_b"); click(e, 16 + 20, 566);
    // grooves
    { // 1.1.0: Stop in FL does not cut what rings in the middle of a wave: the last sample dies away, and four blocks later all is silent. Before FL renders a file the cut is at once, so that nothing old is in it
      double rang = 0, step = 0, left = 0, file = 0;
      for (int i = 0; i < 8; ++i) for (int mode : {0, PM_HQ_NonRealtime | PM_IsRendering}) {
          plug->Dispatcher(FPD_ProcessMode, 0, mode); on(0, kC5); play(6 + i); const float was = out.back(); plug->Dispatcher(FPD_Flush, 0, 0); const size_t at = out.size(); play(10);
          if (mode) file = std::max(file, (double)sumOf(at)); else { rang = std::max(rang, (double)fabsf(was)); step = std::max(step, (double)fabsf(out[at] - was)); for (size_t k = at + 4 * 256; k < out.size(); ++k) left = std::max(left, (double)fabsf(out[k])); } }
      plug->Dispatcher(FPD_ProcessMode, 0, 0); printf("      a kick rings at up to %.3f when Stop comes, the first step after it is %.4f\n", rang, step); check(rang > .05 && step < rang / 20 && left == 0, "Stop in FL Studio ends a ringing sound without a step"); check(file == 0, "a file that FL renders begins with silence"); }
    { play(40); plug->Dispatcher(FPD_Flush, 0, 0); play(4); size_t at = out.size(); play(100); check(sumOf(at) < 1e-3f, "no groove plays until one is asked for");
      at = out.size(); click(e, 16 + 20, 604 + 16); play(400); check(sumOf(at) > 100, "Play starts the kit's own groove"); pump(60); shot(e, dir, "groove");
      click(e, 16 + 20, 604 + 16); play(900); at = out.size(); play(100); check(sumOf(at) < 1e-3f, "Play again stops it");
      songBeats = 0; songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); at = out.size(); play(400); check(sumOf(at) > 100, "the groove starts with the song");
      songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); play(900); at = out.size(); play(100); check(sumOf(at) < 1e-3f, "and stops with it");
      IStream* st; CreateStreamOnHGlobal(nullptr, TRUE, &st); plug->SaveRestoreState(st, TRUE); HGLOBAL hg; GetHGlobalFromStream(st, &hg); const uint8_t* raw = (const uint8_t*)GlobalLock(hg); int32_t n, tail[3]; memcpy(&n, raw, 4); n -= kMark + kEndChunk + kPlaceChunk; int32_t plTag[2]; memcpy(plTag, raw + 4 + n, 8); const int K = (int)kRestChunks; memcpy(tail, raw + 4 + n - K - 112, 12); int32_t agTag, grTag, flTag, fxTag, tcTag, tuTag, atTag, rvTag[2]; memcpy(&tcTag, raw + 4 + n - (int)(kTouchChunk + kTuneChunk + kAggroChunk + kRoomChunk), 4); memcpy(&tuTag, raw + 4 + n - (int)(kTuneChunk + kAggroChunk + kRoomChunk), 4); memcpy(&atTag, raw + 4 + n - (int)(kAggroChunk + kRoomChunk), 4); memcpy(rvTag, raw + 4 + n - (int)kRoomChunk, 8); memcpy(&agTag, raw + 4 + n - K - 100, 4); memcpy(&grTag, raw + 4 + n - K - 92, 4); memcpy(&flTag, raw + 4 + n - K - 76, 4); memcpy(&fxTag, raw + 4 + n - K, 4); GlobalUnlock(hg);
      check(tail[0] == 0x31565247 && tail[1] == 0 && tail[2] == 1, "the project keeps the groove and With song"); check(agTag == 0x31524741, "and the AGGRO knob"); check(grTag == 0x31435247, "and the groove's Speed, Swing and Feel"); check(flTag == 0x31524C46, "and its Flair"); check(fxTag == 0x31535846, "and its FX states"); check(tcTag == 0x31484354, "and its TOUCH knobs"); check(tuTag == 0x314E5554, "and its tuning knobs"); check(atTag == 0x31544741, "and its AGGRO levels"); check(rvTag[0] == 0x31425652 && rvTag[1] == 0, "and which reverb it plays through (this one was loaded as a project from before 1.0.13)"); check(plTag[0] == 0x31434C50 && plTag[1] == 1, "and that its groove was picked with 1.0.14, whose hits have places of their own");
      { // 1.0.5: the Flair page
        auto flairOn = [&] { IStream* s2; CreateStreamOnHGlobal(nullptr, TRUE, &s2); plug->SaveRestoreState(s2, TRUE); HGLOBAL h2; GetHGlobalFromStream(s2, &h2); const uint8_t* r2 = (const uint8_t*)GlobalLock(h2); int32_t n2, v[4]; memcpy(&n2, r2, 4); n2 -= kMark + kEndChunk + kPlaceChunk; memcpy(v, r2 + 4 + n2 - (int)kRestChunks - 72, 16); GlobalUnlock(h2); s2->Release(); return std::pair<int, int>(v[0], v[2]); };
        click(e, tabAt(5).x, tabAt(5).y); pump(20); shot(e, dir, "flair_off"); check(flairOn().first == 0, "Flair starts switched off");
        click(e, 492 + 48, 160 + 14); pump(20); check(flairOn().first == 1 && flairOn().second == 4, "Flair on: the button switches it on, fills every four bars");
        click(e, 604 + 51, 232 + 18); pump(20); shot(e, dir, "flair"); check(flairOn().second == 8, "a click on a box takes the next choice");
        click(e, 492 + 48, 160 + 14); pump(20); check(flairOn().first == 0, "and the button switches it off again"); click(e, tabAt(0).x, tabAt(0).y); pump(20); }
      click(e, 396 + 38, 604 + 16); songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); at = out.size(); play(200); check(sumOf(at) < 1e-3f, "With song off: the song does not start the groove"); songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0);
      LARGE_INTEGER z{}; st->Seek(z, STREAM_SEEK_SET, nullptr); plug->SaveRestoreState(st, FALSE); st->Release(); songBeats = 8; songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); at = out.size(); play(200); check(sumOf(at) > 50, "a loaded project plays its groove again");
      songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); play(900);
      plug->Dispatcher(FPD_SetTimeSig, 0, (intptr_t)new TTimeSigInfo{16, 4, 96}); click(e, 912 + 56, 604 + 16);
      check(prCount > 4 && prNote >= nb::kFirstNote && prNote < nb::kFirstNote + 32 && prPos > 0 && prPos < 96 * 16, "To piano roll puts the groove's notes into FL's piano roll");
      { int silent = 0; for (const TNoteParams& n : prNotes) silent += !sounds(n.Note); check(silent == 0, "and FL plays every one of them"); }
      { // 1.0.14 (Eetu, 2026-12-23): every velocity came in as 0, the last notes hung over the bar line and there was no panning. Read here as FL
        // reads it: Vol is a float from 0 to 1 (its Delphi header: "Vol: Single; // default=100/128"), Pan a whole number from -64 to 64
        auto vol = [](const TNoteParams& n) { float v; memcpy(&v, &n.Vol, 4); return v; }; nb::Pattern g; nb::readGroove(0, g); int end = 0, moved = 0, kick = 0; bool fine = true; std::set<int> strengths;
        for (const TNoteParams& n : prNotes) { end = std::max(end, n.Position + n.Length); fine &= vol(n) > .03f && vol(n) <= 1 && n.Length > 0 && std::abs(n.Pan) <= 16; strengths.insert((int)std::lround(vol(n) * 128)); moved += n.Pan != 0; kick += n.Note == nb::kFirstNote && n.Pan != 0; }
        check(fine && strengths.size() >= 5, "with the velocity of its hit, in the form FL reads"); check(end <= g.steps * 24 && end > (g.steps - 16) * 24, "no note crosses the last bar line, so the pattern loops"); check(moved > 8 && kick == 0, "and the shaker's strokes bring their pan");
        auto sides = [&](float pan) { plug->Dispatcher(FPD_Flush, 0, 0); play(4); voice(0, .8f, kC5); P[0].InitLevels.Pan = P[0].FinalLevels.Pan = pan; const size_t from = out.size(); const TVoiceHandle v = plug->TriggerVoice(&P[0], 0); if (v > 0) plug->Voice_Release(v); play(40); P[0].InitLevels.Pan = 0;
            double l = 1e-12, r = 1e-12; for (size_t i = from; i < out.size(); ++i) { l += out[i] * out[i]; r += outR[i] * outR[i]; } plug->Dispatcher(FPD_Flush, 0, 0); play(4); return 10 * std::log10(l / r); };
        const double mid = sides(0), left = sides(-1), right = sides(1), bit = sides(.25f); check(std::fabs(mid) < .01 && left > 40 && right < -40 && bit < -2 && bit > -6, "a note's pan in the piano roll moves its hit from the pad's place"); }
      { // and how hard: FL plays the notes back as loud, beat by beat, as NiilBongo plays the groove itself
        nb::Pattern g; nb::readGroove(0, g); int length = g.steps / 4; /* beats */
        auto beats = [&](bool notes) { std::vector<double> sum; std::vector<TVoiceParams> v(prNotes.size()); std::vector<TVoiceHandle> h(prNotes.size(), 0); plug->Dispatcher(FPD_Flush, 0, 0); play(8); const double perBlock = 256 * 2. / 48000; const int blocks = (int)std::lround(length / perBlock);
            if (!notes) { click(e, 396 + 38, 604 + 16); songBeats = 0; songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); } const size_t from = out.size();
            for (int b = 0; b < blocks; ++b) { if (notes) for (size_t i = 0; i < v.size(); ++i) { const TNoteParams& n = prNotes[i]; const double at = n.Position / 96., end = (n.Position + n.Length) / 96., now = b * perBlock; float vel; memcpy(&vel, &n.Vol, 4);
                    if (at >= now && at < now + perBlock) { v[i] = {}; v[i].InitLevels = {n.Pan / 64.f, flLevel(vel), n.Note * 100.f, 0, 0}; v[i].FinalLevels = {n.Pan / 64.f, flLevel(vel) * .5510106f, n.Note * 100.f - kC5, 0, 0}; h[i] = plug->TriggerVoice(&v[i], (intptr_t)(100 + i)); }
                    if (h[i] > 0 && end >= now && end < now + perBlock) { plug->Voice_Release(h[i]); h[i] = 0; } } play(1); }
            if (!notes) { songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); click(e, 396 + 38, 604 + 16); } for (const TVoiceHandle q : h) if (q > 0) plug->Voice_Release(q); /* those that end with the last bar: FL lets go of a note before its data goes, and the plugin reads that data as long as the note sounds */ plug->Dispatcher(FPD_Flush, 0, 0); play(8);
            for (int k = 0; k < length; ++k) { double s = 1e-9; for (size_t i = from + k * 24000 - 960; i < from + (k + 1) * 24000 - 960; ++i) s += out[i] * out[i] + outR[i] * outR[i]; sum.push_back(10 * std::log10(s)); } return sum; }; // from 20 ms before the beat, so that a hit that comes a little early counts for its own beat
        auto mean = [&](bool notes) { std::vector<double> all(length); for (int i = 0; i < 4; ++i) { const auto one = beats(notes); for (int k = 0; k < length; ++k) all[k] += one[k] / 4; } return all; }; // no two hits are alike: one playing differs from the next by up to half a dB, the mean of four by much less
        auto alike = [&](const char* what) { const auto own = mean(false), fl = mean(true); double off = 0, worst = 0; for (int k = 0; k < length; ++k) { off += std::fabs(own[k] - fl[k]) / length; worst = std::max(worst, std::fabs(own[k] - fl[k])); }
            printf("      the groove from FL's piano roll against NiilBongo's own, %s: %.2f dB apart, beat by beat, %.2f at most\n", what, off, worst); return off < .4 && worst < .9; }; // read as a straight line, as up to 1.0.13: .88 and 1.92
        check(alike("a new project"), "FL plays the notes as loud as NiilBongo plays the groove");
        { auto told = [&](int id, int value, float fine) { int bits; memcpy(&bits, &fine, 4); plug->ProcessEvent(id, value, bits); }; const auto full = beats(false); told(FPE_MIDI_Vol, 64, .5f); const auto half = beats(false); told(FPE_MIDI_Vol, 100, .78125f); const auto back = beats(false); // no note sounds, so FL tells of the knob with an event
          double down = 0, off = 0; for (int k = 0; k < length; ++k) { down += (full[k] - half[k]) / length; off += (full[k] - back[k]) / length; } printf("      NiilBongo's own groove at half the channel's volume: %.2f dB down, the knob says 7.52, and %.2f when it is back\n", down, off); check(std::fabs(down - 7.525) < .3 && std::fabs(off) < .3, "the channel's volume counts for NiilBongo's own groove too"); }
        const auto fresh = project(); auto old = fresh; old[old.size() - 4] = 0; openProject(old); click(e, 912 + 56, 604 + 16); check(alike("a project from before"), "also in a project from before, which reads velocities as it always did");
        // 1.1.0: and they ring as long. Until then the end of a note also ended the next hit of its pad, which had begun: grooves that ring a lot lost 2 to 4 dB on the whole
        auto with = [&](int kit, int number) { auto d = std::make_unique<nb::Drums>(); { std::lock_guard<std::mutex> l(d->edit); d->kit = nb::factoryKit(kit); d->setGroove(number); } auto v = nb::saveState(*d); v.insert(v.end(), (const uint8_t*)kNotesMark, (const uint8_t*)kNotesMark + kMark); const int32_t n = (int32_t)v.size(); v.insert(v.begin(), (const uint8_t*)&n, (const uint8_t*)&n + 4); return v; };
        bool rings = true; int lapped = 0; for (const auto& [kit, number, name] : {std::tuple{11, 187, "Rock Tom Groove"}, std::tuple{8, 143, "Electro Trans Rail"}, std::tuple{18, 291, "Bells Chime"}}) { openProject(with(kit, number)); click(e, 912 + 56, 604 + 16); nb::readGroove(number, g); length = g.steps / 4; rings &= alike(name);
            for (const TNoteParams& a : prNotes) for (const TNoteParams& b : prNotes) lapped += a.Note == b.Note && b.Position > a.Position && b.Position < a.Position + a.Length; } check(rings, "and cymbals, toms and bells ring as long"); check(lapped == 0 && prNotes.size() > 20, "no note lies over the next one on its key");
        { // two notes that do overlap, drawn by hand
          const nb::Kit k = nb::factoryKit(20); int pad = 0; while (std::strcmp(k.pad[pad].name, "Crash")) ++pad; const auto now = with(20, 20 * 16); auto before = now; before.erase(before.end() - kMark - (int)kEndChunk, before.end() - kMark); { const int32_t n = (int32_t)before.size() - 4; memcpy(before.data(), &n, 4); }
          auto crash = [&](const std::vector<uint8_t>& in, bool under) { openProject(in); plug->Dispatcher(FPD_Flush, 0, 0); play(8); TVoiceHandle one = 0; if (under) { voice(0, .3f, k.pad[pad].fx.note * 100); one = plug->TriggerVoice(&P[0], 0); } play(94); voice(1, .9f, k.pad[pad].fx.note * 100); const TVoiceHandle two = plug->TriggerVoice(&P[1], 1); play(38); if (one > 0) plug->Voice_Release(one); play(112); const size_t from = out.size(); play(188); double s = 1e-9; for (size_t i = from; i < out.size(); ++i) s += out[i] * out[i] + outR[i] * outR[i]; plug->Voice_Release(two); play(4); return 10 * std::log10(s); };
          const double alone = crash(now, false), lap = crash(now, true), then = crash(before, true); printf("      a crash that is held, .8 to 1.8 s after its strike: %.1f dB alone, %.1f dB when the note under it has ended, %.1f dB in a project from before\n", alone, lap, then); check(std::fabs(lap - alone) < 2, "a note's end leaves the next hit of its pad alone"); check(then < alone - 6, "in a project from before it cuts it short, as it did"); }
        openProject(fresh); click(e, 912 + 56, 604 + 16); }
      songOn = true; plug->Dispatcher(FPD_SetPlaying, 0, 1); at = out.size(); play(200); check(sumOf(at) < 1e-3f, "and switches With song off, so it does not play twice"); songOn = false; plug->Dispatcher(FPD_SetPlaying, 0, 0); play(400); }
    { // 1.0.6: the window keeps its background and redraws only what changed; the result must be the picture a whole redraw gives
      auto grabPixels = [&] { RECT r; GetClientRect(e, &r); HDC dc = GetDC(e), m = CreateCompatibleDC(dc); BITMAPINFO bi{}; bi.bmiHeader = {sizeof bi.bmiHeader, r.right, -r.bottom, 1, 32, BI_RGB, 0, 0, 0, 0, 0}; void* bits; HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, 0, 0); HGDIOBJ old = SelectObject(m, b); BitBlt(m, 0, 0, r.right, r.bottom, dc, 0, 0, SRCCOPY); std::vector<uint32_t> v((uint32_t*)bits, (uint32_t*)bits + (size_t)r.right * r.bottom); SelectObject(m, old); DeleteDC(m); DeleteObject(b); ReleaseDC(e, dc); return v; };
      auto park = [&] { /* the real cursor off the window: a resize makes Windows send a mouse move from where it is, and a hover drawn then is not a redraw fault */
          POINT c; RECT w; GetCursorPos(&c); GetWindowRect(e, &w); if (!PtInRect(&w, c)) return; const int x0 = GetSystemMetrics(SM_XVIRTUALSCREEN), y0 = GetSystemMetrics(SM_YVIRTUALSCREEN), x1 = x0 + GetSystemMetrics(SM_CXVIRTUALSCREEN) - 1, y1 = y0 + GetSystemMetrics(SM_CYVIRTUALSCREEN) - 1;
          for (POINT p : {POINT{x1, y1}, POINT{x0, y1}, POINT{x1, y0}, POINT{x0, y0}}) if (!PtInRect(&w, p)) { SetCursorPos(p.x, p.y); break; } SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(5, 700)); };
      auto differ = [&](const char* what) { park(); pump(900); const auto part = grabPixels(); SetWindowPos(e, nullptr, 0, 0, 1041, 708, SWP_NOMOVE | SWP_NOZORDER); pump(150); SetWindowPos(e, nullptr, 0, 0, 1040, 708, SWP_NOMOVE | SWP_NOZORDER); pump(300); const auto whole = grabPixels();
          int n = 0; if (part.size() == whole.size()) { for (size_t i = 0; i < part.size(); ++i) n += (part[i] & 0xFFFFFF) != (whole[i] & 0xFFFFFF); } else n = -1; if (n) printf("      %s: %d pixels differ\n", what, n); return n; };
      SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(5, 700)); click(e, tabAt(0).x, tabAt(0).y); pump(100);
      for (int i = 0; i < 6; ++i) { click(e, 16 + 54 + (i % 4) * 116, 80 + 54 + (i % 3) * 116); pump(60); } check(differ("pads") == 0, "after pad hits the window is the picture a whole redraw gives");
      dragTo(e, {{knobAt(0).x, knobAt(0).y + 14}, {knobAt(0).x, knobAt(0).y - 6}, {knobAt(0).x, knobAt(0).y - 20}}); SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(knobAt(3).x, knobAt(3).y + 14)); pump(60); SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(5, 700)); check(differ("knob") == 0, "after a knob drag and a hover too");
      for (int t : {1, 2, 5, 4, 3}) { click(e, tabAt(t).x, tabAt(t).y); pump(60); } check(differ("tabs") == 0, "and after stepping through the tabs"); click(e, tabAt(0).x, tabAt(0).y); pump(60); }
    plug->Dispatcher(FPD_ShowEditor, 0, 0); check(!plug->EditorHandle && !IsWindow(e), "window closes");
    { const auto held = [] { return (int)(GetGuiResources(GetCurrentProcess(), GR_GDIOBJECTS) + GetGuiResources(GetCurrentProcess(), GR_USEROBJECTS)); }; int before = 0; // fonts, bitmaps, menus, windows; Wine counts none of them, Windows does
      for (int i = 0; i < 20; ++i) { if (i == 5) before = held(); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); pump(5); click(plug->EditorHandle, tabAt(i % 6).x, tabAt(i % 6).y); RedrawWindow(plug->EditorHandle, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW); plug->Dispatcher(FPD_ShowEditor, 0, 0); } check(true, "window survives 20 reopenings");
      const int more = held() - before; printf("      Windows keeps %d things for this process, %d more after 15 reopenings\n", before, more); check(more < 10, "and gives back every font, bitmap and menu it took"); }
    { // a host can close the window while one of its menus is open, or a name is being typed: the wait then ends in a window that is gone (1.0.14)
      static bool closed; auto closes = [](HWND h, UINT, UINT_PTR id, DWORD) { KillTimer(h, id); plug->Dispatcher(FPD_ShowEditor, 0, 0); closed = true; EndMenu(); }; bool all = true;
      const POINT at[] = {padAt(0), knobAt(0), {300, 32}, {1004, 32}}; /* a pad's menu, a knob's, the kits', the main menu */
      for (int i = 0; i < 12; ++i) { closed = false; plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); const HWND e = plug->EditorHandle; pump(5); SetTimer(w, 77, 60, closes); const POINT p = at[i % 4];
          if (i % 4 < 2) rclick(e, p.x, p.y); else click(e, p.x, p.y); for (int k = 0; k < 40 && !closed; ++k) pump(10); all &= closed && !IsWindow(e); }
      for (int i = 0; i < 4; ++i) { plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); const HWND e = plug->EditorHandle; pump(5); click(e, tabAt(2).x, tabAt(2).y); click(e, 520, 86); all &= FindWindowExW(e, nullptr, L"EDIT", nullptr) != nullptr; plug->Dispatcher(FPD_ShowEditor, 0, 0); pump(20); }
      check(all, "the window can be closed while a menu is open or a name is typed"); }
    { // FL lets several windows be open at once: a look or a size picked in one NiilBongo reaches the others too, whole, and either closes first (1.1.0)
      static Host second; TFruityPlug* const other = make(&second, 2); HWND w2 = CreateWindowA("H", "host 2", WS_POPUP | WS_VISIBLE, 1100, 0, 1040, 708, 0, 0, 0, 0); bool all = true;
      for (int round = 0; round < 2; ++round) { TFruityPlug *one = round ? other : plug, *two = round ? plug : other; one->Dispatcher(FPD_ShowEditor, 0, (intptr_t)(round ? w2 : w)); two->Dispatcher(FPD_ShowEditor, 0, (intptr_t)(round ? w : w2)); const HWND a = one->EditorHandle, b = two->EditorHandle; pump(200);
          auto pick = [&](int item, int place) { for (int i = 0; i < item; ++i) PostMessageA(a, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(a, WM_KEYDOWN, VK_RIGHT, 0); for (int i = 0; i < place; ++i) PostMessageA(a, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(a, WM_KEYDOWN, VK_RETURN, 0); RECT r; GetClientRect(a, &r); click(a, 1004 * r.right / 1040, 32 * r.right / 1040); pump(200); };
          auto width = [](HWND h) { RECT r; GetClientRect(h, &r); return (int)r.right; }; auto ground = [](HWND h) { int n[2] = {}; HDC dc = GetDC(h); for (int y = 90; y < 560; y += 47) for (int x : {4, 1036}) { const COLORREF c = GetPixel(dc, x, y); ++n[GetRValue(c) + GetGValue(c) + GetBValue(c) > 380]; } ReleaseDC(h, dc); return n[1] * 100 / (n[0] + n[1]); }; // how much of the page's edge is light, in %
          const int dark = ground(b); pick(5, 1); const int light = ground(b); pick(5, 0); const int back = ground(b); pick(6, 2); const int large = width(b), same = width(a); pick(6, 0); const int small = width(b);
          if (dark || light != 100 || back || large != 1560 || same != 1560 || small != 1040) { all = false; printf("      the other window: %d %% light, %d after Light was picked, %d after Classic; %d (%d) wide after 150 %%, %d after 100 %%\n", dark, light, back, large, same, small); }
          if (round) { /* a pad copied in one is pasted into the other, on its own key (Rename, Copy, Paste) */ auto item = [&](HWND h, int pad, int down) { for (int i = 0; i < down; ++i) PostMessageA(h, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(h, WM_KEYDOWN, VK_RETURN, 0); rclick(h, padAt(pad).x, padAt(pad).y); pump(60); };
              item(a, 0, 2); item(b, 9, 3); char from[256] = "", to[256] = ""; other->GetName(FPN_Semitone, kFirstNote, 0, from); plug->GetName(FPN_Semitone, kFirstNote + 9, 0, to); click(b, 928, 32); pump(60); const bool over = *from && !std::strcmp(from, to); if (!over) printf("      \"%s\" was copied, \"%s\" is there\n", from, to); check(over, "a pad copied in one NiilBongo can be pasted into another (1.1.0)"); }
          one->Dispatcher(FPD_ShowEditor, 0, 0); click(b, tabAt(3).x, tabAt(3).y); pump(60); all &= IsWindow(b) && !IsWindow(a); two->Dispatcher(FPD_ShowEditor, 0, 0); }
      DestroyWindow(w2); other->DestroyObject(); check(all, "with two windows open, a look or a size picked in one is the other's too"); }
    // 1.0.1: the kits as FL's presets, for its arrows and a controller's Next and Previous buttons; a program change picks one too
    { char nm[256] = ""; plug->GetName(FPN_Preset, 12, 0, nm); check(numPresets == kNumFactoryKits && !strcmp(nm, "GM Acoustic"), "FL lists the kits as presets, in the kit menu's order");
      plug->Dispatcher(FPD_SetPreset, 13, 0); check(!strcmp(saved().name, "Jazz"), "FL's next preset changes the kit"); check(reverbOf() == (1 | kEven), "a kit picked now plays through the new reverb, and sounds the same at every sample rate (1.1.0)");
      int msg = 0xC0 | 14 << 8; plug->MIDIIn(msg); check(!strcmp(saved().name, "Metal"), "a program change from a controller changes the kit"); check(hinted == "Kit: Metal", "and FL's hint bar names it (1.1.0)"); }
    // 1.1.0: a controller's panic button. FL ends its own notes; a groove on Play, a pad struck in the window and what still rings are NiilBongo's
    { plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); const HWND e = plug->EditorHandle; pump(60); size_t at = out.size(); click(e, 16 + 20, 604 + 16); play(300); const double was = sumOf(at); int panic = 0xB0 | 120 << 8; plug->MIDIIn(panic); play(10); at = out.size(); play(400);
      printf("      the groove on Play %.0f, after the panic button %.6f\n", was, sumOf(at)); check(was > 100 && sumOf(at) == 0, "a controller's panic button ends the groove and all that rings (1.1.0)"); plug->Dispatcher(FPD_ShowEditor, 0, 0); }
    { // Windows gives a program 10,000 drawing handles, and a host with many plugin windows can use them up. A window that opens just then draws itself as soon as there are some; until 1.1.0 it stayed empty
      play(400); auto open = [&] { HDC dc = GetDC(w); PatBlt(dc, 0, 0, 1040, 708, BLACKNESS); ReleaseDC(w, dc); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); pump(200); }; auto picture = [&] { pump(500); std::vector<uint32_t> px(1040 * 708); BITMAPINFO b{}; b.bmiHeader = {sizeof b.bmiHeader, 1040, -708, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
          void* bits = nullptr; HDC dc = GetDC(plug->EditorHandle), m = CreateCompatibleDC(dc); HBITMAP d = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &bits, nullptr, 0); HGDIOBJ o = SelectObject(m, d); BitBlt(m, 0, 0, 1040, 708, dc, 0, 0, SRCCOPY); GdiFlush(); std::memcpy(px.data(), bits, px.size() * 4); SelectObject(m, o); DeleteObject(d); DeleteDC(m); ReleaseDC(plug->EditorHandle, dc); return px; };
      open(); const auto usual = picture(); plug->Dispatcher(FPD_ShowEditor, 0, 0); std::vector<HGDIOBJ> all; for (int i = 0; i < 70000; ++i) { const HGDIOBJ one = CreateSolidBrush(i); if (!one) break; all.push_back(one); } const HDC more = CreateCompatibleDC(nullptr); if (more) DeleteDC(more);
      open(); for (HGDIOBJ one : all) DeleteObject(one); const auto now = picture(); size_t off = 0; for (size_t i = 0; i < now.size(); ++i) off += now[i] != usual[i]; if (off) printf("      %zu brushes, then %zu of %zu pixels are others\n", all.size(), off, now.size());
      check(!more && !off, "a window that opens while Windows has no drawing handles left draws itself when it has (1.1.0)"); plug->Dispatcher(FPD_ShowEditor, 0, 0); }
    // 1.0.1: a long sound fades sooner when its note is let go early, and rings while the note is held
    { load(factoryKit(11)); play(200); voice(0, .9f, (kFirstNote + 13) * 100.f);
      TVoiceHandle h = plug->TriggerVoice(&P[0], 0); play(8); plug->Voice_Release(h); play(80); size_t at = out.size(); play(80); const float early = sumOf(at); play(1500);
      h = plug->TriggerVoice(&P[0], 0); play(88); at = out.size(); play(80); const float held = sumOf(at); plug->Voice_Release(h); play(1500);
      check(early < held * .5f && early > 0, "a short note lets the crash fade sooner, a held one lets it ring"); }
    check(!strays, "FL hears of no voice that it doesn't know"); plug->DestroyObject(); printf("%d failed\n", bad); return bad ? 1 : 0;
}
