// The standalone app with a pretend sound card: an output another program has to itself, one that is pulled out, one that comes back. Windows only, and it runs under Wine.
// The app's own source is built in here, with Windows' list of outputs and the folder for its files put in their place. Exit code = number of failed checks.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define _ALLOW_KEYWORD_MACROS // for the `private` below
#include <windows.h>
#include <mmsystem.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "../engine/Files.h"
#include "../engine/Instrument.h"
#include "../ui/Controls.h"
#include "../ui/Panel.h"

// ---------- the pretend sound card ----------
struct Card { std::wstring id, name; bool there, taken; };
static std::recursive_mutex hw; static std::vector<Card> cards; static size_t usual = 0; // the default output
static std::atomic<int> starts{0}; static std::atomic<float> loudest{0}; static std::wstring playsOn;
static Card* card(const std::wstring& id) { for (auto& c : cards) if (c.id == id) return &c; return nullptr; }

template <class I> struct Fake : I {
    std::atomic<ULONG> refs{1}; virtual ~Fake() = default;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** o) override { *o = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG n = --refs; if (!n) delete this; return n; }
};
struct Sink : Fake<IAudioRenderClient> { // takes the sound and remembers how loud it was
    std::vector<float> b = std::vector<float>(480 * 2);
    HRESULT STDMETHODCALLTYPE GetBuffer(UINT32, BYTE** d) override { *d = (BYTE*)b.data(); return S_OK; }
    HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32 n, DWORD flags) override { if (!(flags & AUDCLNT_BUFFERFLAGS_SILENT)) for (UINT32 i = 0; i < 2 * n; ++i) if (std::fabs(b[i]) > loudest) loudest = std::fabs(b[i]); return S_OK; }
};
struct Client : Fake<IAudioClient> {
    std::wstring id; HANDLE ready = nullptr; std::thread clock; std::atomic<bool> on{false};
    explicit Client(std::wstring i) : id(std::move(i)) {}
    ~Client() override { Stop(); }
    bool dead() { std::lock_guard<std::recursive_mutex> l(hw); Card* c = card(id); return !c || !c->there; }
    HRESULT STDMETHODCALLTYPE Initialize(AUDCLNT_SHAREMODE, DWORD, REFERENCE_TIME, REFERENCE_TIME, const WAVEFORMATEX*, LPCGUID) override { std::lock_guard<std::recursive_mutex> l(hw); Card* c = card(id); return !c || !c->there ? (HRESULT)0x88890004 : c->taken ? (HRESULT)0x8889000A : S_OK; }
    HRESULT STDMETHODCALLTYPE GetBufferSize(UINT32* n) override { *n = 480; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetStreamLatency(REFERENCE_TIME* t) override { *t = 100000; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetCurrentPadding(UINT32* n) override { *n = 0; return dead() ? (HRESULT)0x88890004 : S_OK; } // AUDCLNT_E_DEVICE_INVALIDATED
    HRESULT STDMETHODCALLTYPE IsFormatSupported(AUDCLNT_SHAREMODE, const WAVEFORMATEX*, WAVEFORMATEX**) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetMixFormat(WAVEFORMATEX** f) override { auto* w = (WAVEFORMATEX*)CoTaskMemAlloc(sizeof(WAVEFORMATEX)); *w = {WAVE_FORMAT_IEEE_FLOAT, 2, 48000, 384000, 8, 32, 0}; *f = w; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDevicePeriod(REFERENCE_TIME* a, REFERENCE_TIME* b) override { if (a) *a = 100000; if (b) *b = 100000; return S_OK; }
    HRESULT STDMETHODCALLTYPE Start() override { { std::lock_guard<std::recursive_mutex> l(hw); playsOn = card(id) ? card(id)->name : L""; } ++starts; on = true; clock = std::thread([this] { while (on) { SetEvent(ready); Sleep(10); } }); return S_OK; }
    HRESULT STDMETHODCALLTYPE Stop() override { on = false; if (clock.joinable()) clock.join(); return S_OK; }
    HRESULT STDMETHODCALLTYPE Reset() override { return S_OK; }
    HRESULT STDMETHODCALLTYPE SetEventHandle(HANDLE h) override { ready = h; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetService(REFIID, void** o) override { *o = static_cast<IAudioRenderClient*>(new Sink); return S_OK; }
};
struct Names : Fake<IPropertyStore> {
    std::wstring name; explicit Names(std::wstring n) : name(std::move(n)) {}
    HRESULT STDMETHODCALLTYPE GetCount(DWORD* n) override { *n = 1; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetAt(DWORD, PROPERTYKEY*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetValue(REFPROPERTYKEY, PROPVARIANT* v) override { v->vt = VT_LPWSTR; v->pwszVal = (LPWSTR)CoTaskMemAlloc((name.size() + 1) * 2); memcpy(v->pwszVal, name.c_str(), (name.size() + 1) * 2); return S_OK; }
    HRESULT STDMETHODCALLTYPE SetValue(REFPROPERTYKEY, REFPROPVARIANT) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE Commit() override { return S_OK; }
};
struct Device : Fake<IMMDevice> {
    Card c; explicit Device(Card x) : c(std::move(x)) {}
    HRESULT STDMETHODCALLTYPE Activate(REFIID, DWORD, PROPVARIANT*, void** o) override { *o = static_cast<IAudioClient*>(new Client(c.id)); return S_OK; }
    HRESULT STDMETHODCALLTYPE OpenPropertyStore(DWORD, IPropertyStore** o) override { *o = new Names(c.name); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetId(LPWSTR* o) override { *o = (LPWSTR)CoTaskMemAlloc((c.id.size() + 1) * 2); memcpy(*o, c.id.c_str(), (c.id.size() + 1) * 2); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetState(DWORD* s) override { *s = DEVICE_STATE_ACTIVE; return S_OK; }
};
struct List : Fake<IMMDeviceCollection> {
    std::vector<Card> v; explicit List(std::vector<Card> x) : v(std::move(x)) {}
    HRESULT STDMETHODCALLTYPE GetCount(UINT* n) override { *n = (UINT)v.size(); return S_OK; }
    HRESULT STDMETHODCALLTYPE Item(UINT i, IMMDevice** o) override { *o = new Device(v[i]); return S_OK; }
};
struct Enumerator : Fake<IMMDeviceEnumerator> {
    HRESULT STDMETHODCALLTYPE EnumAudioEndpoints(EDataFlow, DWORD, IMMDeviceCollection** o) override { std::lock_guard<std::recursive_mutex> l(hw); std::vector<Card> v; for (auto& c : cards) if (c.there) v.push_back(c); *o = new List(v); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDefaultAudioEndpoint(EDataFlow, ERole, IMMDevice** o) override { std::lock_guard<std::recursive_mutex> l(hw); *o = nullptr; if (!cards[usual].there) return E_FAIL; *o = new Device(cards[usual]); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDevice(LPCWSTR id, IMMDevice** o) override { std::lock_guard<std::recursive_mutex> l(hw); Card* c = card(id); *o = nullptr; if (!c || !c->there) return E_FAIL; *o = new Device(*c); return S_OK; }
    HRESULT STDMETHODCALLTYPE RegisterEndpointNotificationCallback(IMMNotificationClient*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE UnregisterEndpointNotificationCallback(IMMNotificationClient*) override { return S_OK; }
};
static HRESULT pretendCreate(REFCLSID, IUnknown*, DWORD, REFIID, void** o) { *o = static_cast<IMMDeviceEnumerator*>(new Enumerator); return S_OK; }
static HRESULT pretendFolder(HWND, int, HANDLE, DWORD, wchar_t* p) { GetTempPathW(MAX_PATH, p); lstrcatW(p, L"TapparSAW app test"); CreateDirectoryW(p, nullptr); return S_OK; } // never the real app's own sound

#define CoCreateInstance pretendCreate
#define SHGetFolderPathW pretendFolder
#define wWinMain theProgram
#define private public // of the app and its player only: everything else is included above
#include "../app/Standalone.cpp"
#undef private

static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
template <class F> static double within(double seconds, F yes) { const double t = Player::now(); while (Player::now() - t < seconds) { if (yes()) return Player::now() - t; Sleep(20); } return -1; }

int main() {
    cards = {{L"{one}", L"Speakers", true, true}, {L"{two}", L"Headphones", true, false}}; // another program has the speakers to itself
    auto app = std::make_unique<App>(); App& a = *app;
    std::thread ui([&] { CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); panelModuleInit(GetModuleHandleW(nullptr)); a.run(GetModuleHandleW(nullptr), SW_HIDE); CoUninitialize(); });
    auto title = [&] { wchar_t t[200] = L""; if (a.wnd) GetWindowTextW(a.wnd, t, 200); return std::wstring(t); };
    auto tell = [&](UINT m) { PostMessageW(a.wnd, m, 0, 0); };
    within(15, [&] { return a.wnd != nullptr; });
    check(within(5, [&] { return title().find(L"Another program has the audio output") != std::wstring::npos; }) >= 0 && starts == 0, "an output that another program has to itself: the title says so");
    a.keysOn = true; for (int k = 0; k < 24; ++k) { a.player.midi(0x90 | (48 + k) << 8 | 110 << 16); a.player.midi(0x80 | (48 + k) << 8); } a.player.midi(0x90 | 60 << 8 | 110 << 16); // played while nothing sounds, the last key stays down
    Sleep(900); { std::lock_guard<std::recursive_mutex> l(hw); cards[0].taken = false; }
    const double t = within(4, [] { return starts == 1; }); Sleep(400); printf("      free again: plays after %.1f s, loudest of the first .4 s %.4f\n", t, loudest.load());
    check(t >= 0 && a.playing && playsOn == L"Speakers", "and plays by itself when it is free again");
    check(loudest < .001f, "what was played meanwhile stays silent");
    a.player.midi(0x90 | 60 << 8 | 110 << 16); Sleep(500); check(loudest > .02f, "and the next key plays"); a.player.midi(0x80 | 60 << 8);
    check(within(3, [&] { return title() == L"TapparSAW"; }) >= 0, "the title is only the name again");
    tell(DevicesChanged); Sleep(1000); check(starts == 1, "a device that has nothing to do with it cuts nothing");
    a.want = hashOf(L"{two}"); tell(DevicesChanged); const double t2 = within(3, [] { return starts == 2; }); check(t2 >= 0 && playsOn == L"Headphones", "the chosen output is used as soon as it is there");
    { std::lock_guard<std::recursive_mutex> l(hw); cards[1].there = false; } tell(DevicesChanged); const double t3 = within(4, [] { return starts == 3; }); printf("      pulled out: on the default after %.1f s\n", t3); check(t3 >= 0 && playsOn == L"Speakers", "pulled out, the default output takes over");
    Sleep(1500); for (int i = 0; i < 5; ++i) { tell(DevicesChanged); Sleep(400); } check(starts == 3, "and plays on without a cut while other devices come and go");
    { std::lock_guard<std::recursive_mutex> l(hw); cards.push_back({L"{three}", L"Screen", true, false}); usual = 2; } tell(DefaultChanged); check(within(3, [] { return starts == 4; }) >= 0 && playsOn == L"Screen", "a new default is followed while the chosen one is away");
    { std::lock_guard<std::recursive_mutex> l(hw); cards[1].there = true; } tell(DevicesChanged); check(within(3, [] { return starts == 5; }) >= 0 && playsOn == L"Headphones", "back again, the chosen one plays");
    { std::lock_guard<std::recursive_mutex> l(hw); for (auto& c : cards) c.there = false; } check(within(4, [&] { return title().find(L"No audio output found") != std::wstring::npos; }) >= 0, "with no output at all the title says so");
    { std::lock_guard<std::recursive_mutex> l(hw); cards[2].there = true; } check(within(4, [] { return starts == 6; }) >= 0 && playsOn == L"Screen", "and the first one that comes is used, even if Windows says nothing");
    { std::lock_guard<std::mutex> l(a.audio); a.player.ins.loadPreset(3); } a.midiNames = {"A keyboard that is gone"}; a.midiOn = {1}; a.midiOpen = {0}; a.inputs = {nullptr};
    a.player.midi(0xB0 | 64 << 8 | 127 << 16); a.player.midi(0x90 | 60 << 8 | 110 << 16); a.player.midi(0x80 | 60 << 8); Sleep(200); const bool down = a.player.pedalDown; tell(WM_DEVICECHANGE); const double t4 = within(1.5, [&] { return !a.player.pedalDown; });
    printf("      pedal down %d, up %.1f s after the keyboard was pulled out\n", (int)down, t4); bool rest = true; for (auto& n : a.player.notes) rest &= !n.held && !n.sustained; check(down && t4 >= 0 && rest, "a keyboard pulled out with the pedal down leaves no note hanging");
    { // Alt pressed and let go, as after Alt and a click on a knob: the next key plays (1.17)
      const HWND w = (HWND)a.panel->window(); auto key = [&](UINT m, int k, int scan, LPARAM more) { PostMessageW(w, m, k, 1 | scan << 16 | more); }; key(WM_SYSKEYDOWN, VK_MENU, 0x38, 1 << 29); key(WM_SYSKEYUP, VK_MENU, 0x38, (LPARAM)3 << 30); Sleep(300); key(WM_KEYDOWN, 'Z', 0x2C, 0); const bool plays = within(2, [&] { return a.held[0x2C] >= 0; }) >= 0;
      key(WM_KEYUP, 'Z', 0x2C, (LPARAM)3 << 30); within(1, [&] { return a.held[0x2C] < 0; }); if (!plays) tell(WM_CANCELMODE); check(plays, "Alt alone does not take the next key from the notes"); }
    tell(WM_CLOSE); ui.join(); wchar_t f[MAX_PATH]; pretendFolder(nullptr, 0, nullptr, 0, f); const std::filesystem::path kept = std::filesystem::path(f) / L"TapparSAW" / L"Standalone.state";
    std::error_code e; check(!a.thread.joinable() && std::filesystem::file_size(kept, e) > 1000 && !std::filesystem::exists(std::filesystem::path(kept) += L".new", e), "it closes, and what was playing is kept");
    std::filesystem::remove(kept, e); return bad;
}
