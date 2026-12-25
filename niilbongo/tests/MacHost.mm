// Loads NiilBongo's FL plugin on a Mac the way FL Studio does there, and looks at what a Mac has otherwise than Windows: the SDK's own types for it,
// the view that FL hands over, and the mouse and the typing in it. What the plugin does for FL is tested on Windows (FakeHost.cpp, whose pretend FL this is).
//   NBMacHost <NiilBongo_x64.dylib>          Exit code 0 = all checks passed. Runs on macOS, and on GNUstep as MacPanelTest.mm does.
#import <AppKit/AppKit.h>
#include <dlfcn.h>
#include <unistd.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include "fp_plugclass.h"
#include "../engine/Factory.h"
#include "../engine/KitSwitch.h"
using namespace nb;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
static const int slow = std::getenv("NB_SLOW") ? std::max(1, std::atoi(std::getenv("NB_SLOW"))) : 1; // only for niilbongo/dev/walls.sh, where everything takes many times as long
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s * slow]]; }

static float track[17][256][2]; static void* rendering = nullptr; /* the buffer FL asks to be filled right now */ static TFruityPlug* plug = nullptr; static TVoiceHandle handles[64]; static int changes = 0, lastChanged = -1, resizes = 0, presets = 0, locks = 0; static std::string hinted; static std::vector<TNoteParams> notes;
struct FL : TFruityPlugHost {
    intptr_t _stdcall Dispatcher(TPluginTag, intptr_t what, intptr_t, intptr_t value) override {
        if (what == FHD_SetNumPresets) presets = (int)value; else if (what == FHD_EditorResized) ++resizes;
        else if (what == FHD_AddNotesToPR) { const auto* p = (const TNotesParams*)value; notes.assign(p->NoteParams, p->NoteParams + p->Count); }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag, int p, int) override { ++changes; lastChanged = p; }
    void _stdcall OnHint(TPluginTag, char* t) override { hinted = t ? t : ""; }
    void _stdcall ComputeLRVol_Old(float&, float&, int, float) override {}
    void _stdcall Voice_Release(intptr_t) override {}
    void _stdcall Voice_Kill(intptr_t s, BOOL k) override { if (s < 0 || s >= 64) return; if (k && handles[s] > 0) plug->Voice_Kill(handles[s]); handles[s] = -1; }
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
    void* _stdcall GetMixBuffer(int) override { return rendering; } void* _stdcall GetInsBuffer(TPluginTag t, int n) override { return rendering && t == plug->HostTag && n >= 1 && n <= 16 ? track[n] : nullptr; } // as in FL Studio 2026: a pad whose sound goes to GetMixBuffer stays on the channel's own track
    bool _stdcall PromptEdit(int, int, char*, char*, int&) override { return false; } void _stdcall SuspendOutput() override {} void _stdcall ResumeOutput() override {}
    void _stdcall GetSampleRegion(TSampleHandle, int, PSampleRegion) override {}
    void _stdcall ComputeLRVol(float& l, float& r, float pan, float vol) override { l = vol * std::min(1.f, 1 - pan); r = vol * std::min(1.f, 1 + pan); }
    void _stdcall LockPlugin(TPluginTag) override {} void _stdcall UnlockPlugin(TPluginTag) override {}
    void _stdcall LockMix_Shared_Old() override { ++locks; } void _stdcall UnlockMix_Shared_Old() override { --locks; }
    void _stdcall GetInBuffer(TPluginTag, intptr_t, PIOBuffer) override {} void _stdcall GetOutBuffer(TPluginTag, intptr_t, PIOBuffer) override {}
    TOutVoiceHandle _stdcall TriggerOutputVoice(TVoiceParams*, intptr_t, intptr_t) override { return -1; } void _stdcall OutputVoice_Release(TOutVoiceHandle) override {}
    void _stdcall OutputVoice_Kill(TOutVoiceHandle) override {} int _stdcall OutputVoice_ProcessEvent(TOutVoiceHandle, intptr_t, intptr_t, intptr_t) override { return 0; }
};
// FL's stream for a project. On a Mac the SDK's ULONG has 64 bits; a host that fills in only 32 of them has to be read right too.
struct Stream : IStream {
    std::vector<uint8_t> data; size_t at = 0; static void tell(ULONG* n, size_t v) { const uint32_t w = (uint32_t)v; if (n) std::memcpy(n, &w, sizeof w); }
    void QueryInterface() override {} ULONG AddRef() override { return 1; } ULONG Release() override { return 1; }
    HRESULT Read(void* to, ULONG n, ULONG* got) override { const size_t k = std::min<size_t>(n, data.size() - at); std::memcpy(to, data.data() + at, k); at += k; tell(got, k); return k == n ? 0 : 1; }
    HRESULT Write(const void* from, ULONG n, ULONG* put) override { data.insert(data.end(), (const uint8_t*)from, (const uint8_t*)from + n); tell(put, n); return 0; }
    HRESULT Seek(LARGE_INTEGER, DWORD, ULARGE_INTEGER*) override { return 0; } HRESULT SetSize(ULARGE_INTEGER) override { return 0; } HRESULT CopyTo(IStream*, ULARGE_INTEGER, ULARGE_INTEGER*, ULARGE_INTEGER*) override { return 0; }
    HRESULT Commit(DWORD) override { return 0; } HRESULT Revert() override { return 0; } HRESULT LockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return 0; } HRESULT UnlockRegion(ULARGE_INTEGER, ULARGE_INTEGER, DWORD) override { return 0; }
    HRESULT Stat(void*, DWORD) override { return 0; } HRESULT Clone(IStream**) override { return 0; }
};
static std::vector<uint8_t> project() { Stream s; plug->SaveRestoreState(&s, 1); return s.data; }
static void openProject(const std::vector<uint8_t>& v) { Stream s; s.data = v; plug->SaveRestoreState(&s, 0); }
static Kit kitOf(const std::vector<uint8_t>& v) { Kit k; if (v.size() > 4) loadKit(k, v.data() + 4, v.size() - 4); return k; }

static float sum[17]; // what came out: 0 the channel's own track, then the mixer tracks after it
static void render(int blocks) {
    for (float& s : sum) s = 0;
    for (int b = 0; b < blocks; ++b) { std::memset(track, 0, sizeof track); float buf[256][2] = {}; int n = 256; rendering = buf; plug->Gen_Render((PWAV32FS)buf, n); rendering = nullptr; for (auto& f : buf) sum[0] += std::fabs(f[0]) + std::fabs(f[1]); for (int t = 1; t < 17; ++t) for (auto& f : track[t]) sum[t] += std::fabs(f[0]) + std::fabs(f[1]); }
}
static float hit(int key) { // a note of the piano roll at FL's default velocity, let go at once
    plug->Dispatcher(FPD_Flush, 0, 0); render(8); static TVoiceParams p; p = {}; p.InitLevels.Vol = 1; p.InitLevels.Pitch = key * 100.f; p.FinalLevels.Vol = .5510106f; p.FinalLevels.Pitch = (key - 60) * 100.f;
    handles[0] = plug->TriggerVoice(&p, 0); if (handles[0] > 0) plug->Voice_Release(handles[0]); render(40); float all = 0; for (float s : sum) all += s; return all;
}
static int param(const char* name) { char b[256]; for (int i = 0; i < plug->Info->NumParams; ++i) { plug->GetName(FPN_Param, i, 0, b); if (!std::strcmp(b, name)) return i; } return -1; }

int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication];
    std::thread([] { std::this_thread::sleep_for(std::chrono::seconds(120 * slow)); printf("FAIL  it hangs\n"); fflush(stdout); _exit(1); }).detach();
    void* file = argc > 1 ? dlopen(argv[1], RTLD_NOW | RTLD_LOCAL) : nullptr; if (!file) { printf("FAIL  the plugin opens: %s\n", dlerror()); return 1; }
    auto make = (TFruityPlug * (*)(TFruityPlugHost*, TPluginTag))dlsym(file, "CreatePlugInstance"); static FL fl; plug = make ? make(&fl, 77) : nullptr;
    check(plug && plug->HostTag == 77 && plug->Info && !std::strcmp(plug->Info->LongName, "NiilBongo") && plug->Info->NumParams == kNumParams && presets == kNumFactoryKits, "FL makes an instrument of it"); if (!plug) return 1;
#ifdef __APPLE__
    check(plug->Info->Flags & 1 << 27, "and learns that its window wants an NSView");
#endif
    plug->Dispatcher(FPD_SetSampleRate, 0, 48000);

    { int quiet = 0; for (int i = 0; i < 16; ++i) quiet += hit(kFirstNote + i) < 1; char name[256] = ""; plug->GetName(FPN_Semitone, kFirstNote, 0, name); check(quiet == 0 && !std::strcmp(name, "Kick"), "every key of bank A plays its pad, and has its name"); }
    const std::vector<uint8_t> first = project();
    { auto d = std::make_unique<Drums>(); d->kit = factoryKit(21); d->kit.pad[2].fx.output = 3; std::vector<uint8_t> v = saveState(*d); const int32_t n = (int32_t)v.size(); v.insert(v.begin(), (const uint8_t*)&n, (const uint8_t*)&n + 4); openProject(v);
      const Kit k = kitOf(project()); hit(kFirstNote + 2); check(!std::strcmp(k.name, "Jazz") && k.pad[2].fx.output == 3 && sum[3] > 1 && sum[0] < 1e-3f, "a project opens, and its pad on Track +3 plays there"); }
    openProject(first); check(project() == first && !std::strcmp(kitOf(first).name, "House"), "a project saved, opened and saved again is the same, byte by byte");

    // FL's window: a view of its own, into which the plugin puts its view
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1100, 760) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    NSView* parent = [[[NSView alloc] initWithFrame:NSMakeRect(10, 10, 1040, 708)] autorelease]; [[w contentView] addSubview:parent];
    NSView* v = nil; auto show = [&](bool on) { plug->Dispatcher(FPD_ShowEditor, 0, on ? (intptr_t)parent : 0); v = (NSView*)plug->EditorHandle; pump(.1); };
    show(true); check(v && [v superview] == parent && [v frame].size.width >= 780 && std::fabs([v frame].size.width / [v frame].size.height - 1040 / 708.) < .01, "the window opens inside FL's, and FL has its view");
    const float z = (float)[v frame].size.width / 1040; // the size that the machine's screen or an earlier test has set
    auto ev = [&](NSEventType t, float x, float y, NSUInteger mod) { return [NSEvent mouseEventWithType:t location:[v convertPoint:NSMakePoint(x * z, y * z) toView:nil] modifierFlags:mod timestamp:0 windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:1 pressure:1]; };
    auto click = [&](float x, float y, NSUInteger mod = 0) { [v mouseDown:ev(NSLeftMouseDown, x, y, mod)]; [v mouseUp:ev(NSLeftMouseUp, x, y, mod)]; };
    auto knobAt = [](int i) { return NSMakePoint(492 + (i % 7) * 76 + 38, 184 + (i / 7) * 120 + 24); };
    auto box = [&]() -> NSTextField* { for (NSUInteger i = 0; i < [[v subviews] count]; ++i) if ([[[v subviews] objectAtIndex:i] isKindOfClass:[NSTextField class]]) return [[v subviews] objectAtIndex:i]; return nil; };
    { plug->Dispatcher(FPD_Flush, 0, 0); render(8); click(16 + 2 * 116 + 54, 80 + 3 * 116 + 30); render(40); check(sum[0] > 1, "a click on a pad is heard in FL's mixer"); }
    click(492 + 2 * 62 + 29, 32); // the Pad page
    { const int before = changes, p = param("Pad A3 Cutoff"); [v mouseDown:ev(NSLeftMouseDown, knobAt(8).x, knobAt(8).y, 0)]; for (int y = 0; y <= 60; y += 10) [v mouseDragged:ev(NSLeftMouseDragged, knobAt(8).x, knobAt(8).y + y, 0)]; [v mouseUp:ev(NSLeftMouseUp, knobAt(8).x, knobAt(8).y + 60, 0)];
      check(p >= 0 && changes > before && lastChanged == p && hinted.find("Cutoff") != std::string::npos, "FL hears of a knob that is turned, and shows it in its hint bar");
      click(knobAt(8).x, knobAt(8).y, NSCommandKeyMask); pump(.3); NSTextView* e = box() ? (NSTextView*)[box() currentEditor] : nil; const bool open = e != nil; if (e) { [e insertText:@"1,5 kHz"]; [e doCommandBySelector:@selector(insertNewline:)]; pump(.2); }
      const float typed = kitOf(project()).pad[2].fx.cutoff; printf("      a value's box: %s, %s, 1,5 kHz and Return give %.0f Hz\n", open ? "opens" : "does not open", box() ? "is still there" : "closes", typed);
      check(open && !box() && std::fabs(typed - 1500) < 1, "a value can be typed into it, and FL saves it"); }
    { click(36, 620); render(200); const float groove = sum[0]; click(36, 620); notes.clear(); click(968, 620); int on = 0; float strong = 0; for (const TNoteParams& n : notes) { float vel; std::memcpy(&vel, &n.Vol, 4); on += n.Note >= kFirstNote && n.Note < kFirstNote + kPads && n.Length > 0 && vel > 0 && vel <= 1; strong = std::max(strong, vel); }
      check(groove > 10 && notes.size() > 10 && on == (int)notes.size() && strong > .5f, "Play starts a groove, and To piano roll hands FL its notes"); }
    show(false); check(!v && [[parent subviews] count] == 0, "FL closes the window, and nothing stays in its own");
    for (int i = 0; i < 12; ++i) { show(true); if (i % 3 == 0) click(knobAt(8).x, knobAt(8).y, NSCommandKeyMask); show(false); } check([[parent subviews] count] == 0 && hit(kFirstNote) > 1, "it opens and closes over and over, also while a value is typed");
    show(true); plug->Dispatcher(FPD_SetPreset, 4, 0); pump(.2); check(kitOf(project()).name == std::string(kFactoryKits[hostKitAt(4)].name), "FL's own preset arrows change the kit under the open window");
    plug->DestroyObject(); pump(.1); check([[parent subviews] count] == 0 && locks == 0, "a channel that is deleted takes its window along");
    plug = make(&fl, 78); show(true); check(plug->HostTag == 78 && v, "and a new one opens"); plug->DestroyObject();
    printf("%d failed\n", bad); fflush(stdout); [pool release]; _exit(bad ? 1 : 0);
}
