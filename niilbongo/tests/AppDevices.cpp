// The standalone app with a pretend sound output and a pretend MIDI keyboard in place of Windows': an output that another
// program takes for itself, one that needs a moment before it opens, none at all, every sample format, and a keyboard that
// is unplugged while a key is down. The app's own code runs here, in a thread of its own; the checks listen to what the
// output gets. Windows only; niilbongo/dev-test.sh runs it under Wine. Exit code = number of failed checks.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <avrt.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>
#include "../ui/DrumPanel.h"

namespace pretend {
enum { Here, Taken, Gone }; // Taken: another program has it for itself
struct Card {
    std::wstring id, name; int rate = 48000, channels = 2, bits = 32; bool floats = true; std::atomic<int> is{Here}, opened{0}, tried{0}, tooMuch{0};
    std::mutex m; std::vector<float> heard; // what it played, all channels in turn
    Card(const wchar_t* i, const wchar_t* n) : id(i), name(n) {}
    void clear() { std::lock_guard<std::mutex> g(m); heard.clear(); }
    std::vector<float> take() { std::lock_guard<std::mutex> g(m); return std::move(heard); }
};
static std::vector<Card*> cards; static std::atomic<Card*> standard{nullptr}; static std::atomic<IMMNotificationClient*> watcher{nullptr};
static std::vector<Card*> present() { std::vector<Card*> v; for (Card* c : cards) if (c->is != Gone) v.push_back(c); return v; }

template <class I> struct Com : I { // one interface, counted
    std::atomic<ULONG> refs{1}; virtual ~Com() {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** o) override { *o = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override { const ULONG n = --refs; if (!n) delete this; return n; }
};
static LPWSTR copied(const std::wstring& s) { auto* p = (LPWSTR)CoTaskMemAlloc((s.size() + 1) * sizeof(wchar_t)); std::memcpy(p, s.c_str(), (s.size() + 1) * sizeof(wchar_t)); return p; }

struct Stream : Com<IAudioClient3> {
    Card& c; HANDLE ready = nullptr; UINT32 frames = 0, period = 0; std::atomic<UINT32> queued{0}; std::atomic<bool> runs{false}, broken{false}; std::thread clock; std::vector<BYTE> buffer; int block;
    explicit Stream(Card& card) : c(card), block(card.channels * card.bits / 8) {}
    ~Stream() override { Stop(); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** o) override { static const IID third = {0x7ED4EE07, 0x8E67, 0x4CD4, {0x8C, 0x1A, 0x2B, 0x7A, 0x59, 0x87, 0xAD, 0x42}}; if (!IsEqualIID(id, third)) { *o = nullptr; return E_NOINTERFACE; } AddRef(); *o = (IAudioClient3*)this; return S_OK; }
    HRESULT open(UINT32 each, UINT32 all) { ++c.tried; if (c.is == Taken) return AUDCLNT_E_DEVICE_IN_USE; if (c.is == Gone) return AUDCLNT_E_DEVICE_INVALIDATED; period = each; frames = all; buffer.resize((size_t)frames * block); ++c.opened; return S_OK; }
    HRESULT STDMETHODCALLTYPE Initialize(AUDCLNT_SHAREMODE, DWORD, REFERENCE_TIME length, REFERENCE_TIME, const WAVEFORMATEX* f, LPCGUID) override { if ((int)f->nSamplesPerSec != c.rate || f->nChannels != c.channels) return AUDCLNT_E_UNSUPPORTED_FORMAT; const UINT32 each = c.rate / 100; return open(each, std::max(each * 2, (UINT32)(length * c.rate / 10000000))); }
    HRESULT STDMETHODCALLTYPE GetBufferSize(UINT32* n) override { *n = frames; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetStreamLatency(REFERENCE_TIME* t) override { *t = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetCurrentPadding(UINT32* n) override { if (broken) return AUDCLNT_E_DEVICE_INVALIDATED; *n = queued; return S_OK; }
    HRESULT STDMETHODCALLTYPE IsFormatSupported(AUDCLNT_SHAREMODE, const WAVEFORMATEX*, WAVEFORMATEX**) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetMixFormat(WAVEFORMATEX** out) override {
        if (c.is == Gone) return AUDCLNT_E_DEVICE_INVALIDATED;
        auto* f = (WAVEFORMATEXTENSIBLE*)CoTaskMemAlloc(sizeof(WAVEFORMATEXTENSIBLE)); std::memset(f, 0, sizeof *f); static const GUID real = {3, 0, 0x10, {0x80, 0, 0, 0xAA, 0, 0x38, 0x9B, 0x71}}, whole = {1, 0, 0x10, {0x80, 0, 0, 0xAA, 0, 0x38, 0x9B, 0x71}};
        f->Format = {WAVE_FORMAT_EXTENSIBLE, (WORD)c.channels, (DWORD)c.rate, (DWORD)(c.rate * block), (WORD)block, (WORD)c.bits, 22}; f->Samples.wValidBitsPerSample = (WORD)c.bits; f->SubFormat = c.floats ? real : whole; *out = &f->Format; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDevicePeriod(REFERENCE_TIME* a, REFERENCE_TIME* b) override { if (a) *a = 100000; if (b) *b = 30000; return S_OK; }
    HRESULT STDMETHODCALLTYPE Start() override {
        if (broken || c.is != Here) return AUDCLNT_E_DEVICE_INVALIDATED; runs = true;
        clock = std::thread([this] { auto next = std::chrono::steady_clock::now(); // plays what is there, a period at a time, and asks for more
            while (runs) { next += std::chrono::microseconds(1000000ll * period / c.rate); std::this_thread::sleep_until(next); if (c.is != Here) broken = true; const UINT32 n = std::min<UINT32>(queued, period); queued -= n; if (ready) SetEvent(ready); } });
        return S_OK; }
    HRESULT STDMETHODCALLTYPE Stop() override { runs = false; if (clock.joinable()) clock.join(); return S_OK; }
    HRESULT STDMETHODCALLTYPE Reset() override { queued = 0; return S_OK; }
    HRESULT STDMETHODCALLTYPE SetEventHandle(HANDLE h) override { ready = h; return S_OK; }
    struct Writer : Com<IAudioRenderClient> { // where the app puts its sound
        Stream& s; UINT32 asked = 0; explicit Writer(Stream& t) : s(t) { s.AddRef(); } ~Writer() override { s.Release(); }
        HRESULT STDMETHODCALLTYPE GetBuffer(UINT32 n, BYTE** d) override { if (s.broken) return AUDCLNT_E_DEVICE_INVALIDATED; if (s.queued + n > s.frames) { ++s.c.tooMuch; return AUDCLNT_E_BUFFER_TOO_LARGE; } asked = n; std::memset(s.buffer.data(), 0x55, s.buffer.size()); *d = s.buffer.data(); return S_OK; }
        HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32 n, DWORD flags) override {
            if (n > asked) ++s.c.tooMuch; std::lock_guard<std::mutex> g(s.c.m); auto& to = s.c.heard; const size_t count = (size_t)n * s.c.channels;
            for (size_t i = 0; i < count; ++i) { const BYTE* b = s.buffer.data() + i * (s.c.bits / 8); float v = 0;
                if (flags & AUDCLNT_BUFFERFLAGS_SILENT) v = 0; else if (s.c.floats) std::memcpy(&v, b, 4); else if (s.c.bits == 16) v = *(const int16_t*)b / 32768.f; else if (s.c.bits == 32) v = (float)(*(const int32_t*)b / 2147483648.); else v = (float)((int32_t)((uint32_t)b[0] << 8 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 24) / 2147483648.);
                to.push_back(v); }
            s.queued += n; return S_OK; }
    };
    HRESULT STDMETHODCALLTYPE GetService(REFIID, void** o) override { *o = (IAudioRenderClient*)new Writer(*this); return S_OK; }
    HRESULT STDMETHODCALLTYPE IsOffloadCapable(AUDIO_STREAM_CATEGORY, WINBOOL* b) override { *b = FALSE; return S_OK; }
    HRESULT STDMETHODCALLTYPE SetClientProperties(const AudioClientProperties*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE GetBufferSizeLimits(const WAVEFORMATEX*, WINBOOL, REFERENCE_TIME*, REFERENCE_TIME*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetSharedModeEnginePeriod(const WAVEFORMATEX*, UINT32* usual, UINT32* unit, UINT32* least, UINT32* most) override { *usual = *most = c.rate / 100; *unit = 16; *least = 128; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetCurrentSharedModeEnginePeriod(WAVEFORMATEX**, UINT32*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE InitializeSharedAudioStream(DWORD, UINT32 each, const WAVEFORMATEX*, LPCGUID) override { return open(each, each * 2); }
};
struct Store : Com<IPropertyStore> {
    std::wstring name; explicit Store(const std::wstring& n) : name(n) {}
    HRESULT STDMETHODCALLTYPE GetCount(DWORD* n) override { *n = 1; return S_OK; } HRESULT STDMETHODCALLTYPE GetAt(DWORD, PROPERTYKEY*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetValue(REFPROPERTYKEY, PROPVARIANT* v) override { v->vt = VT_LPWSTR; v->pwszVal = copied(name); return S_OK; }
    HRESULT STDMETHODCALLTYPE SetValue(REFPROPERTYKEY, REFPROPVARIANT) override { return E_NOTIMPL; } HRESULT STDMETHODCALLTYPE Commit() override { return S_OK; }
};
struct Device : Com<IMMDevice> {
    Card& c; explicit Device(Card& card) : c(card) {}
    HRESULT STDMETHODCALLTYPE Activate(REFIID, DWORD, PROPVARIANT*, void** o) override { if (c.is == Gone) return AUDCLNT_E_DEVICE_INVALIDATED; *o = (IAudioClient*)new Stream(c); return S_OK; }
    HRESULT STDMETHODCALLTYPE OpenPropertyStore(DWORD, IPropertyStore** o) override { *o = new Store(c.name); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetId(LPWSTR* o) override { *o = copied(c.id); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetState(DWORD* s) override { *s = DEVICE_STATE_ACTIVE; return S_OK; }
};
struct Collection : Com<IMMDeviceCollection> {
    std::vector<Card*> v = present();
    HRESULT STDMETHODCALLTYPE GetCount(UINT* n) override { *n = (UINT)v.size(); return S_OK; }
    HRESULT STDMETHODCALLTYPE Item(UINT i, IMMDevice** o) override { if (i >= v.size()) return E_INVALIDARG; *o = new Device(*v[i]); return S_OK; }
};
struct Enumerator : Com<IMMDeviceEnumerator> {
    HRESULT STDMETHODCALLTYPE EnumAudioEndpoints(EDataFlow, DWORD, IMMDeviceCollection** o) override { *o = new Collection; return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDefaultAudioEndpoint(EDataFlow, ERole, IMMDevice** o) override { Card* c = standard; if (!c || c->is == Gone) return E_NOTFOUND; *o = new Device(*c); return S_OK; }
    HRESULT STDMETHODCALLTYPE GetDevice(LPCWSTR id, IMMDevice** o) override { for (Card* c : present()) if (c->id == id) { *o = new Device(*c); return S_OK; } return E_NOTFOUND; }
    HRESULT STDMETHODCALLTYPE RegisterEndpointNotificationCallback(IMMNotificationClient* w) override { watcher = w; return S_OK; }
    HRESULT STDMETHODCALLTYPE UnregisterEndpointNotificationCallback(IMMNotificationClient*) override { watcher = nullptr; return S_OK; }
};
static HRESULT create(REFCLSID, LPUNKNOWN, DWORD, REFIID, void** o) { *o = (IMMDeviceEnumerator*)new Enumerator; return S_OK; }

// --- the keyboard ---
typedef void(CALLBACK* Callback)(HMIDIIN, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR);
static std::mutex keysLock; static std::vector<std::string> names; static Callback callback = nullptr; static std::atomic<nb::Drums*> drums{nullptr}; static DWORD_PTR me = 0;
static std::vector<std::string> inputs() { std::lock_guard<std::mutex> g(keysLock); return names; }
static MMRESULT open(LPHMIDIIN h, UINT i, DWORD_PTR cb, DWORD_PTR who, DWORD) { std::lock_guard<std::mutex> g(keysLock); if (i >= names.size()) return MMSYSERR_BADDEVICEID; callback = (Callback)cb; me = who; drums = (nb::Drums*)who; *h = (HMIDIIN)(DWORD_PTR)(i + 1); return MMSYSERR_NOERROR; }
static MMRESULT fine(HMIDIIN) { return MMSYSERR_NOERROR; }
static MMRESULT close(HMIDIIN) { std::lock_guard<std::mutex> g(keysLock); callback = nullptr; return MMSYSERR_NOERROR; }
static void plug(const std::vector<std::string>& now) { std::lock_guard<std::mutex> g(keysLock); names = now; }
static void die() { std::lock_guard<std::mutex> g(keysLock); callback = nullptr; } // what was opened hears nothing any more, though the list may be as before
static void send(int status, int a, int b) { Callback c; { std::lock_guard<std::mutex> g(keysLock); c = callback; } if (c) c((HMIDIIN)1, MIM_DATA, me, (DWORD_PTR)(status | a << 8 | b << 16), 0); }
} // namespace pretend
namespace platform { static std::vector<std::string> pretendedInputs() { return pretend::inputs(); } }

#define CoCreateInstance pretend::create
#define midiInputs pretendedInputs
#define midiInOpen pretend::open
#define midiInStart pretend::fine
#define midiInStop pretend::fine
#define midiInReset pretend::fine
#define midiInClose pretend::close
#define wWinMain startNiilBongo
#include "../app/Standalone.cpp"
#undef CoCreateInstance

using namespace pretend;
static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); fflush(stdout); if (!c) ++bad; }
static void rest(int ms) { Sleep((DWORD)ms); }
static float peak(const std::vector<float>& v, int channels = 0, int one = -1) { float m = 0; for (size_t i = 0; i < v.size(); ++i) if (one < 0 || (int)(i % channels) == one) m = std::max(m, std::fabs(v[i])); return m; }
static HWND wnd() { return FindWindowW(L"NiilBongoApp", nullptr); }
static void key(int code) { const HWND p = GetWindow(wnd(), GW_CHILD); PostMessageW(p, WM_KEYDOWN, 0, (LPARAM)(code << 16 | 1)); PostMessageW(p, WM_KEYUP, 0, (LPARAM)(code << 16 | 1 | 3u << 30)); }
static float press(Card& c) { c.clear(); key(0x2C); rest(500); return peak(c.take()); } // key Z, the first pad: how loud it is
static bool playsWithin(Card& c, int ms) { const DWORD end = GetTickCount() + (DWORD)ms; const int before = c.opened; while (GetTickCount() < end) { if (c.opened > before) { rest(200); return press(c) > .05f; } rest(50); } return false; }
static std::string title() { char t[200] = ""; GetWindowTextA(wnd(), t, 200); return t; }
static void tell() { if (IMMNotificationClient* w = watcher) w->OnDeviceStateChanged(L"", 0); } // Windows says that some output changed

int main() {
    for (const char* n : {"App output", "App buffer", "App keys", "App tempo"}) RegDeleteKeyValueA(HKEY_CURRENT_USER, "Software\\" PRODUCT_NAME, n);
    DWORD hundred = 100; RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\" PRODUCT_NAME, "Scale", REG_DWORD, &hundred, 4); wchar_t data[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, data); DeleteFileW((std::wstring(data) + L"\\NiilBongo\\Standalone.state").c_str()); // as on a new computer
    Card a(L"a", L"Speakers"), b(L"b", L"Interface"); cards = {&a, &b}; standard = &a; plug({"Keyboard"});
    const auto run = [] { startNiilBongo(GetModuleHandleW(nullptr), nullptr, nullptr, SW_SHOW); }; const auto opens = [] { for (int t = 0; t < 150 && !wnd(); ++t) rest(100); rest(1000); return wnd() != nullptr; };
    { // an output that was picked: another one plays while it is gone, without a break each time some output comes or goes
        platform::remember("App output", hashOf(b.id)); std::thread app(run); const bool picked = opens() && b.opened == 1 && press(b) > .05f; b.is = Gone; tell(); const bool other = playsWithin(a, 4000); const int was = a.opened; tell(); rest(1000); tell(); rest(1000);
        check(picked && other && a.opened == was, "the output that was picked plays; while it is gone Windows' own does, and is not cut"); b.is = Here; tell(); check(playsWithin(b, 4000), "and back on it when it returns");
        PostMessageW(wnd(), WM_CLOSE, 0, 0); app.join(); platform::remember("App output", 0); a.opened = 0; }
    std::thread app(run); opens();
    check(wnd() != nullptr, "the app opens with the pretended output and keyboard"); if (!wnd()) return 1;
    check(press(a) > .05f && a.opened == 1, "a key of the computer is heard at the output");
    a.clear(); send(0x90, 60, 100); rest(300); check(peak(a.take()) > .05f, "and a key of the MIDI keyboard"); send(0x80, 60, 0);

    // another program takes the output for itself, as some do, and gives it back six seconds later. Windows says nothing then
    a.is = Taken; rest(6000); const std::string without = title(); for (int i = 0; i < 40; ++i) key(0x2C + i % 4); rest(300); a.clear(); a.is = Here;
    const DWORD since = GetTickCount(); const int before = a.opened; while (a.opened == before && GetTickCount() - since < 8000) rest(20); const DWORD took = GetTickCount() - since;
    printf("      while it is taken the title says \"%s\"; opened again after %lu ms\n", without.c_str(), (unsigned long)took);
    check(a.opened > before && took < 3000, "an output that another program had for itself plays again when it is free");
    rest(700); const float burst = peak(a.take()); printf("      the first .7 s after that: %.3f at most\n", burst); check(burst < .001f, "and what was hit meanwhile doesn't come all at once");
    check(press(a) > .05f, "a new hit is heard");

    // it is switched off, and when it comes back Windows says so before it can be opened
    a.is = Gone; tell(); rest(2500); a.is = Taken; tell(); rest(1500); a.is = Here; check(playsWithin(a, 4000), "an output that needs a moment before it opens is tried again");
    // no output at all, then one appears
    a.is = Gone; standard = nullptr; tell(); std::string none; for (int t = 0; t < 60 && (none = title()).find("No audio") == std::string::npos; ++t) rest(100); printf("      without any output: \"%s\"\n", none.c_str());
    check(none.find("No audio output") != std::string::npos, "without any output the title says so"); standard = &b; tell(); check(playsWithin(b, 4000), "and one that is plugged in then is used");
    a.is = Here; standard = &a; if (IMMNotificationClient* w = watcher) w->OnDefaultDeviceChanged(eRender, eConsole, L"a"); check(playsWithin(a, 4000), "another default of Windows is followed");

    struct Kind { int rate, channels, bits; bool floats; } kinds[] = {{44100, 2, 16, false}, {48000, 2, 24, false}, {96000, 2, 32, false}, {192000, 2, 32, true}, {48000, 1, 32, true}, {44100, 6, 16, false}, {48000, 8, 32, true}};
    bool all = true; for (const Kind& k : kinds) {
        a.is = Gone; rest(400); a.rate = k.rate; a.channels = k.channels; a.bits = k.bits; a.floats = k.floats; const int was = a.opened; a.is = Here; tell(); for (int t = 0; t < 100 && a.opened == was; ++t) rest(50);
        rest(200); a.clear(); key(0x2C); rest(500); const auto v = a.take(); const float l = peak(v, k.channels, 0), r = k.channels > 1 ? peak(v, k.channels, 1) : l; float others = 0; for (int c = 2; c < k.channels; ++c) others = std::max(others, peak(v, k.channels, c));
        const bool fine = a.opened > was && l > .05f && r > .05f && l <= 1 && r <= 1 && others == 0; all &= fine; printf("      %d Hz, %d channels, %d bits%s: %.3f %.3f, the other channels %.3f%s\n", k.rate, k.channels, k.bits, k.floats ? " float" : "", l, r, others, fine ? "" : "  <-"); }
    check(all, "every kind of output gets the sound, on its first two channels"); check(!a.tooMuch && !b.tooMuch, "and is never asked for more room than it has");

    // a brush that a key of the MIDI keyboard holds on the head, and the keyboard is unplugged
    if (nb::Drums* d = drums) { std::lock_guard<std::mutex> g(d->edit); nb::Pad& p = d->kit.pad[0]; p = nb::Pad{}; for (auto& l : p.layer) l.on = 0; p.fx.note = nb::kFirstNote; nb::Sound& s = p.layer[0]; s.on = 1; s.noise = 1; s.noiseMode = nb::NoiseStir; s.tune = 199; s.spread = 1; s.decay = .4f; s.noiseDecay = .1f; }
    send(0x90, nb::kFirstNote, 90); rest(2500); a.clear(); rest(500); const float held = peak(a.take()); plug({}); rest(3500); a.clear(); rest(500); const float gone = peak(a.take());
    printf("      a brush held by a key: %.4f, after its keyboard was unplugged: %.4f\n", held, gone); check(held > .001f && gone < 1e-5f, "a brush leaves the head when the keyboard that holds it is unplugged");
    plug({"Keyboard"}); rest(2500); a.clear(); send(0x90, nb::kFirstNote, 90); rest(400); check(peak(a.take()) > .001f, "and plugged in again it plays"); send(0x80, nb::kFirstNote, 0);
    // a keyboard's panic button sends one of these two, or both
    const auto after = [&](int number) { rest(900); send(0x90, nb::kFirstNote, 90); rest(400); a.clear(); rest(300); const float on = peak(a.take()); send(0xB0, number, 0); rest(number == 120 ? 100 : 900); a.clear(); rest(300); const float off = peak(a.take()); printf("      the brush held again: %.4f, after controller %d: %.6f\n", on, number, off); return on > .001f && off < 1e-5f; };
    check(after(123), "all notes off lifts the brush that a key holds"); check(after(120), "and all sound off ends everything at once");

    // its plug pulled out and put back at once, and a night's sleep of the computer: the list is the same as before, but the input that was open is dead
    if (nb::Drums* d = drums) { std::lock_guard<std::mutex> g(d->edit); d->kit = nb::factoryKit(0); }
    const auto heard = [&] { a.clear(); send(0x90, nb::kFirstNote, 100); rest(300); send(0x80, nb::kFirstNote, 0); return peak(a.take()) > .05f; };
    rest(1500); const bool well = heard(); plug({}); die(); PostMessageW(wnd(), WM_DEVICECHANGE, 7, 0); rest(700); plug({"Keyboard"}); PostMessageW(wnd(), WM_DEVICECHANGE, 7, 0); rest(700); check(well && heard(), "a keyboard that was pulled out and put back at once plays");
    rest(2500); /* the look every 2 s has settled */ die(); const bool dead = !heard(); PostMessageW(wnd(), WM_POWERBROADCAST, PBT_APMRESUMEAUTOMATIC, 0); rest(2200); check(dead && heard(), "and so it does after the computer has slept");

    PostMessageW(wnd(), WM_CLOSE, 0, 0); app.join(); check(!wnd(), "it closes");
    printf("%d failed\n", bad); return bad;
}
