// Loads TapparSAW's FL plugin on a Mac the way FL Studio does there, and looks at what a Mac has otherwise than Windows: the SDK's own types for it, the view that FL hands over,
// the mouse and the typing in it, and the sound that goes on in a thread of its own beside all that. What the plugin does for FL is tested on Windows (FakeHost.cpp, whose pretend FL this is).
//   MacHost <TapparSAW_x64.dylib> [pictures/]          Exit code 0 = all checks passed. Runs on macOS, and on GNUstep (dev/machost.sh)
#import <AppKit/AppKit.h>
#include <dlfcn.h>
#include <unistd.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>
#include "fp_plugclass.h"
#include "../engine/Params.h"
using namespace engine;
static int bad = 0; static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
static const int slow = std::getenv("SAW_SLOW") ? std::max(1, std::atoi(std::getenv("SAW_SLOW"))) : 1; // only for dev/walls.sh, where everything takes many times as long
static void pump(double s) { [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:s * slow]]; }

constexpr int kNotes = 80; // of the piano roll at once
static TFruityPlug* plug = nullptr; static TVoiceHandle handles[kNotes]; static TVoiceParams keys[kNotes]; static std::vector<TNoteParams> roll;
static std::atomic<int> locks{0}, changes{0}, lastChanged{-1}, resizes{0}, kills{0}; static std::mutex saying; static std::string said;
static std::string hint() { std::lock_guard<std::mutex> l(saying); return said; }
struct FL : TFruityPlugHost {
    intptr_t _stdcall Dispatcher(TPluginTag, intptr_t what, intptr_t, intptr_t value) override {
        if (what == FHD_EditorResized) ++resizes; else if (what == FHD_AddNotesToPR) { const auto* p = (const TNotesParams*)value; roll.assign(p->NoteParams, p->NoteParams + p->Count); }
        return 0;
    }
    void _stdcall OnParamChanged(TPluginTag, int p, int) override { ++changes; lastChanged = p; }
    void _stdcall OnHint(TPluginTag, char* t) override { std::lock_guard<std::mutex> l(saying); said = t ? t : ""; }
    void _stdcall ComputeLRVol_Old(float&, float&, int, float) override {}
    void _stdcall Voice_Release(intptr_t) override {}
    void _stdcall Voice_Kill(intptr_t s, BOOL k) override { ++kills; if (s < 0 || s >= kNotes) return; if (k && handles[s] > 0) plug->Voice_Kill(handles[s]); handles[s] = -1; }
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

static std::atomic<bool> clean{true};
static double render(int blocks) { // how loud it was
    double e = 0; for (int b = 0; b < blocks; ++b) { float buf[256][2] = {}; int n = 256; plug->Gen_Render((PWAV32FS)buf, n); for (auto& f : buf) { if (!std::isfinite(f[0]) || std::fabs(f[0]) > 4) clean = false; e += f[0] * f[0] + f[1] * f[1]; } }
    return std::sqrt(e / (512. * blocks));
}
static void on(int i, int key) { TVoiceParams& p = keys[i]; p = {}; p.InitLevels.Vol = 1; p.InitLevels.Pitch = key * 100.f; p.FinalLevels.Vol = .5510106f; p.FinalLevels.Pitch = (key - 60) * 100.f; handles[i] = plug->TriggerVoice(&p, i); }
static void off(int i) { if (handles[i] > 0) plug->Voice_Release(handles[i]); }
static float knob(int p) { return plug->ProcessParam(p, 0, REC_GetValue) / 65536.f; }
static std::string word(int what, int p, int v) { char b[256] = ""; plug->GetName(what, p, v, b); return b; }

int main(int argc, char** argv) {
    NSAutoreleasePool* pool = [NSAutoreleasePool new]; [NSApplication sharedApplication];
    std::thread([] { std::this_thread::sleep_for(std::chrono::seconds(120 * slow)); printf("FAIL  it hangs\n"); fflush(stdout); _exit(98); }).detach();
    void* file = argc > 1 ? dlopen(argv[1], RTLD_NOW | RTLD_LOCAL) : nullptr; if (!file) { printf("FAIL  the plugin opens: %s\n", dlerror()); return 1; }
    auto make = (TFruityPlug * (*)(TFruityPlugHost*, TPluginTag))dlsym(file, "CreatePlugInstance"); static FL fl; plug = make ? make(&fl, 77) : nullptr;
    check(plug && plug->HostTag == 77 && plug->Info && !std::strcmp(plug->Info->LongName, "TapparSAW") && plug->Info->NumParams == NumParams, "FL makes an instrument of it"); if (!plug) return 1;
#ifdef __APPLE__
    check(plug->Info->Flags & 1 << 27, "and learns that its window wants an NSView");
#endif
    plug->Dispatcher(FPD_SetSampleRate, 0, 48000); { const float bpm = 130; int v; std::memcpy(&v, &bpm, 4); plug->ProcessEvent(FPE_Tempo, v, 0); }

    { const double before = render(20); for (int i = 0; i < 3; ++i) on(i, 57 + 4 * i); const double held = render(190); for (int i = 0; i < 3; ++i) off(i); render(600); const double after = render(20); printf("      a chord: %.4f before, %.4f held, %.6f three seconds after\n", before, held, after);
      check(before == 0 && held > .01 && after < 1e-4 && handles[0] == -1 && handles[1] == -1 && handles[2] == -1, "a chord sounds, ends when it is let go, and FL gets its voices back"); }
    { kills = 0; for (int i = 0; i < kNotes; ++i) { on(i, 30 + i % 70); render(1); } const double held = render(20); int down = 0; for (int i = 0; i < kNotes; ++i) down += handles[i] > 0; for (int i = 0; i < kNotes; ++i) off(i); render(900);
      check(held > .01 && kills > 0 && down > 40 && down <= 48, "eighty notes at once: the softest make room"); }
    { bool named = true; std::set<std::string> names; for (int p = 0; p < NumParams; ++p) { const std::string n = word(FPN_Param, p, 0); named &= n == kParams[p].id && names.insert(n).second && !word(FPN_ParamValue, p, 40000).empty(); }
      plug->ProcessParam(Cutoff, 20000, REC_UpdateValue); const float set = knob(Cutoff); plug->ProcessParam(Cutoff, 40000, REC_UpdateValue); check(named && std::fabs(set - 20000 / 65536.f) < 1e-4f && std::fabs(knob(Cutoff) - 40000 / 65536.f) < 1e-4f, "FL knows every knob by its name, moves it and reads it back"); }
    const std::vector<uint8_t> first = project(); { plug->ProcessParam(Cutoff, 9000, REC_UpdateValue); plug->ProcessParam(FType, 65536, REC_UpdateValue); const auto other = project(); openProject(first); const auto again = project(); openProject(other); const bool back = std::fabs(knob(Cutoff) - 9000 / 65536.f) < 1e-4f && project() == other; openProject(first);
      check(first.size() > 1000 && other != first && again == first && back, "a project saved, opened and saved again is the same, byte by byte"); }
    { std::ifstream in("tests/state-19.bin", std::ios::binary); std::vector<uint8_t> v((std::istreambuf_iterator<char>(in)), {}); if (v.empty()) printf("      (no tests/state-19.bin here)\n");
      else { const int32_t n = (int32_t)v.size(); v.insert(v.begin(), (const uint8_t*)&n, (const uint8_t*)&n + 4); openProject(v); const bool other = project() != first; on(0, 60); const double loud = render(100); off(0); render(400); check(other && loud > .001, "a project of version 1.9 opens and plays"); openProject(first); } }

    [[NSUserDefaults standardUserDefaults] setObject:[NSNumber numberWithInt:0] forKey:@"TapparSAW.Preset list"]; // the lower window, on any screen
    // FL's window: a view of its own, into which the plugin puts its view
    NSWindow* w = [[NSWindow alloc] initWithContentRect:NSMakeRect(20, 20, 1180, 820) styleMask:NSBorderlessWindowMask backing:NSBackingStoreBuffered defer:NO]; [w makeKeyAndOrderFront:nil];
    NSView* parent = [[[NSView alloc] initWithFrame:NSMakeRect(10, 10, 1120, 780)] autorelease]; [[w contentView] addSubview:parent];
    NSView* v = nil; auto show = [&](bool open) { plug->Dispatcher(FPD_ShowEditor, 0, open ? (intptr_t)parent : 0); v = (NSView*)plug->EditorHandle; pump(.1); };
    show(true); const double wide = v ? [v frame].size.width : 0, high = v ? [v frame].size.height : 0; const float z = (float)wide / 1120; // the size that the machine's screen or an earlier test has set
    const bool tall = high > 700 * z; check(v && [v superview] == parent && wide >= 1120 && std::fabs(high - (tall ? 780 : 672) * z) < 2, "the window opens inside FL's, and FL has its view"); if (!v) return 1;
    auto ev = [&](NSEventType t, float x, float y, NSUInteger mod) { return [NSEvent mouseEventWithType:t location:[v convertPoint:NSMakePoint(x * z, y * z) toView:nil] modifierFlags:mod timestamp:0 windowNumber:[w windowNumber] context:nil eventNumber:0 clickCount:1 pressure:1]; };
    auto click = [&](float x, float y, NSUInteger mod = 0) { [v mouseDown:ev(NSLeftMouseDown, x, y, mod)]; [v mouseUp:ev(NSLeftMouseUp, x, y, mod)]; };
    auto drag = [&](float x, float y, float up) { [v mouseDown:ev(NSLeftMouseDown, x, y, 0)]; for (int k = 1; k <= 6; ++k) [v mouseDragged:ev(NSLeftMouseDragged, x, y - up * k / 6, 0)]; [v mouseUp:ev(NSLeftMouseUp, x, y - up, 0)]; };
    auto box = [&]() -> NSTextField* { for (NSUInteger i = 0; i < [[v subviews] count]; ++i) if ([[[v subviews] objectAtIndex:i] isKindOfClass:[NSTextField class]]) return [[v subviews] objectAtIndex:i]; return nil; };
    auto picture = [&](const char* name) {
        pump(.1); [v display]; NSBitmapImageRep* r;
#ifdef GNUSTEP
        [v lockFocus]; r = [[[NSBitmapImageRep alloc] initWithFocusedViewRect:[v bounds]] autorelease]; [v unlockFocus];
#else
        r = [v bitmapImageRepForCachingDisplayInRect:[v bounds]]; [v cacheDisplayInRect:[v bounds] toBitmapImageRep:r];
#endif
        if (argc > 2) [[r representationUsingType:NSPNGFileType properties:[NSDictionary dictionary]] writeToFile:[NSString stringWithFormat:@"%shost_%s.png", argv[2], name] atomically:YES];
        return r; };
    auto dot = [&](NSBitmapImageRep* r, double x, double y) { const double per = [r pixelsWide] / [v bounds].size.width; return [[r colorAtX:(NSInteger)(x * z * per) y:(NSInteger)(y * z * per)] colorUsingColorSpaceName:NSCalibratedRGBColorSpace]; };
    auto apart = [](NSColor* a, NSColor* b) { return std::fabs([a redComponent] - [b redComponent]) + std::fabs([a greenComponent] - [b greenComponent]) + std::fabs([a blueComponent] - [b blueComponent]); };
    auto colours = [&](NSBitmapImageRep* r) { std::set<int> seen; // how many there are: an empty window has one
        for (int y = 4; y < [r pixelsHigh]; y += 9) for (int x = 4; x < [r pixelsWide]; x += 9) { NSColor* c = [[r colorAtX:x y:y] colorUsingColorSpaceName:NSCalibratedRGBColorSpace]; if (c) seen.insert((int)([c redComponent] * 31) << 10 | (int)([c greenComponent] * 31) << 5 | (int)([c blueComponent] * 31)); } return (int)seen.size(); };
    if (tall) { click(1060, 658); pump(.1); } // an earlier test has left the keyboard open
    { NSBitmapImageRep* first = picture("presets"); const int presets = colours(first); click(789, 36); const int synth = colours(picture("synth")); printf("      colours: %d on the Presets page, %d on the Synth page\n", presets, synth); check(presets > 20 && synth > 20 && !box(), "it draws itself there, and a click on a tab turns the page");
      check(apart(dot(first, 1067, 522), dot(first, 1102, 522)) < .05, "and its level meter does not begin with what was loud long before"); }
    { const int was = changes; const float c0 = knob(Cutoff); drag(96, 400, 40); check(changes > was && lastChanged == Cutoff && knob(Cutoff) > c0 + .1f && hint().find("Filter Cutoff: ") == 0, "FL hears of a knob that is turned, and shows it in its hint bar");
      click(96, 400, NSCommandKeyMask); pump(.3); NSTextView* e = box() ? (NSTextView*)[box() currentEditor] : nil; const bool open = e != nil; if (e) { [e insertText:@"1,5 kHz"]; [e doCommandBySelector:@selector(insertNewline:)]; pump(.2); }
      const float typed = toReal(Cutoff, knob(Cutoff)); printf("      a value's box: %s, %s, 1,5 kHz and Return give %.0f Hz\n", open ? "opens" : "does not open", box() ? "is still there" : "closes", typed); check(open && !box() && std::fabs(typed - 1500) < 2, "a value can be typed into it, and FL reads it"); }
    { // the light on the Cutoff's ring stands where the filter is while a note sounds (1.17)
      for (int p : {FKey, VelFilter, LFilter, RvMix, DlMix}) plug->ProcessParam(p, 0, REC_UpdateValue); plug->ProcessParam(FEnv, 32768, REC_UpdateValue); render(600);
      auto light = [&](float cutoff, const char* name) { plug->ProcessParam(Cutoff, (int)(cutoff * 65536), REC_UpdateValue); render(60); NSBitmapImageRep* dark = picture("rest"); on(1, 60); render(60); NSBitmapImageRep* lit = picture(name); off(1); render(300); double at = 0; int n = 0; // where along the ring, 0 to 1, the two pictures differ
        for (int k = 0; k <= 540; ++k) { const double a = (135 + k * .5) * 3.14159265 / 180, x = 84 + 52 * std::cos(a), y = 404 + 52 * std::sin(a); if (apart(dot(dark, x, y), dot(lit, x, y)) > .3) { at += k / 540.; ++n; } } return n ? at / n : -1; };
      const double half = light(.5f, "light"), low = light(.2f, "lightlow"); printf("      the light: %.3f with Cutoff at .5, %.3f at .2\n", half, low); check(std::fabs(half - .5) < .02 && std::fabs(low - .2) < .02, "a light on the Cutoff's ring shows where the filter is"); openProject(first); }
    { const auto was = project(); click(526, 36); pump(.1); check(project() != was && hint().find("Preset: ") == 0, "the arrow brings the next preset, and FL shows its name"); openProject(first); }
    { resizes = 0; click(1060, 658); pump(.1); const bool grown = resizes > 0 && std::fabs([v frame].size.height - 780 * z) < 2; render(400); [v mouseDown:ev(NSLeftMouseDown, 637, 742, 0)]; const double held = render(60); [v mouseUp:ev(NSLeftMouseUp, 637, 742, 0)]; render(600); const double after = render(20); click(1060, 658); pump(.1);
      check(grown && held > .003 && after < 1e-4 && std::fabs([v frame].size.height - 672 * z) < 2, "the keyboard under the window makes room for itself in FL's, and plays without FL"); }
    { resizes = 0; const double was = [v frame].size.width; [v mouseDown:ev(NSLeftMouseDown, 1115, 667, 0)]; for (int k = 1; k <= 6; ++k) [v mouseDragged:ev(NSLeftMouseDragged, 1115 + 40 * k, 667 + 24 * k, 0)]; const double now = [v frame].size.width, tall = [v frame].size.height; const int told = resizes; for (int k = 5; k >= 0; --k) [v mouseDragged:ev(NSLeftMouseDragged, 1115 + 40 * k, 667 + 24 * k, 0)]; [v mouseUp:ev(NSLeftMouseUp, 1115, 667, 0)]; pump(.1);
      printf("      the corner by 240: %.0f x %.0f from %.0f, and %.0f again\n", now, tall, was, [v frame].size.width); check(told > 0 && std::fabs(now - std::min(1360. * z, 3360.)) < 14 && std::fabs(tall / now - .6) < .002 && std::fabs([v frame].size.width - was) < 1, "the corner at the bottom right sizes the window"); } // (1.17)
    { click(845, 36); click(558, 118); roll.clear(); click(640, 108); const double played = render(200); click(728, 108); render(400); click(1028, 114); pump(.1); bool good = !roll.empty(); for (const auto& n : roll) { float vel; std::memcpy(&vel, &n.Vol, 4); good &= n.Note > 20 && n.Note < 110 && n.Length > 0 && vel > 0 && vel <= 1; }
      printf("      a phrase: %.3f with Play, %d notes to the piano roll\n", played, (int)roll.size()); check(played > .003 && good, "Play plays a phrase, and To piano roll hands FL its notes"); openProject(first); click(789, 36); }
    show(false); check(!v && [[parent subviews] count] == 0, "FL closes the window, and nothing stays in its own");
    for (int i = 0; i < 12; ++i) { show(true); click(789, 36); if (i % 3 == 0) click(96, 400, NSCommandKeyMask); show(false); } check([[parent subviews] count] == 0, "it opens and closes over and over, also while a value is typed");

    { // the mixer goes on in its own thread while a hand is in the window, as it does in FL
        std::atomic<bool> stop{false}; std::atomic<long> blocks{0}; std::thread mixer([&] { unsigned dice = 7; for (int b = 0; !stop; ++b) { const int i = b / 40 % 12; if (b % 40 == 0) { off(i); if (handles[i] <= 0) on(i, 40 + (int)((dice = dice * 1103515245 + 12345) >> 16) % 40); } render(1); ++blocks; if (b % 8 == 0) std::this_thread::sleep_for(std::chrono::milliseconds(1)); } for (int i = 0; i < 12; ++i) off(i); });
        show(true); click(789, 36); for (int k = 0; k < 40; ++k) { drag(96, 400, k % 2 ? 50 : -50); if (k % 4 == 1) click(526, 36); if (k % 5 == 2) click(k % 10 == 2 ? 845 : 789, 36); if (k % 10 == 7) { show(false); show(true); click(789, 36); } if (k % 7 == 3) { const auto p = project(); openProject(p); } plug->Idle_Public(); pump(.03); }
        stop = true; mixer.join(); render(900); printf("      %ld blocks played beside it\n", blocks.load()); check(blocks > 200 && clean && locks == 0, "sound and window work side by side"); openProject(first); }
    { // FL's own view goes first, or comes into its window later than the plugin's
        show(false); parent = [[NSView alloc] initWithFrame:NSMakeRect(10, 10, 1120, 780)]; show(true); const bool in = [v superview] == parent; [[w contentView] addSubview:parent]; pump(.1); const int seen = colours(picture("later")); [parent removeFromSuperview]; [parent release]; pump(.1); render(20); show(false);
        parent = [[[NSView alloc] initWithFrame:NSMakeRect(10, 10, 1120, 780)] autorelease]; [[w contentView] addSubview:parent]; show(true); check(in && seen > 20 && [v superview] == parent && [[parent subviews] count] == 1, "FL's view may come into its window later than the plugin's, and leave before it"); }
    { show(false); int program = 0xC0 | 5 << 8; plug->MIDIIn(program); program = 0xC0 | 6 << 8; const auto was = project(); plug->MIDIIn(program); render(4); plug->Idle_Public(); check(project() != was && hint().find("Preset: ") == 0, "a controller's Next steps through the presets with the window closed"); openProject(first); }
    { // two channels, both with their window open, and the one is deleted
        show(true); TFruityPlug *one = plug, *two = make(&fl, 78); NSView* other = [[[NSView alloc] initWithFrame:NSMakeRect(0, 0, 1120, 780)] autorelease]; [[w contentView] addSubview:other]; two->Dispatcher(FPD_SetSampleRate, 0, 48000); two->Dispatcher(FPD_ShowEditor, 0, (intptr_t)other); pump(.2);
        const bool both = [[parent subviews] count] == 1 && [[other subviews] count] == 1; one->DestroyObject(); pump(.2); const bool gone = [[parent subviews] count] == 0 && [[other subviews] count] == 1; plug = two; v = (NSView*)plug->EditorHandle; const int seen = colours(picture("second")); on(0, 60); const double loud = render(100); off(0); render(600);
        check(both && gone && seen > 20 && loud > .003, "a channel that is deleted takes its window along, and the other plays on"); plug->DestroyObject(); pump(.1); check([[other subviews] count] == 0 && locks == 0, "and so does the last one"); }
    printf("%d failed\n", bad); fflush(stdout); [pool release]; _exit(bad ? 1 : 0);
}
