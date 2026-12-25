// The standalone app: NiilBongo without a DAW, on Windows. The window is the plugins' own. Sound goes out through
// Windows audio (WASAPI, shared, so other programs keep playing); hits come from every MIDI input and the computer
// keyboard. Audio, MIDI and tempo choices sit at the top of the menu. The kit in use is kept between runs.
// The Windows side follows TapparSAW's app/Standalone.cpp.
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
#include <climits>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <thread>
#include "../ui/DrumPanel.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
#include "../engine/KitSwitch.h"
#include "../engine/Groove.h"

// Written out here so the program needs nothing beyond the Windows headers that every compiler has
static const CLSID kEnumeratorClass = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const IID kEnumeratorId = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const IID kClientId = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const IID kClient3Id = {0x7ED4EE07, 0x8E67, 0x4CD4, {0x8C, 0x1A, 0x2B, 0x7A, 0x59, 0x87, 0xAD, 0x42}};
static const IID kRenderId = {0xF294ACFC, 0x3146, 0x4483, {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}};
static const IID kNotifyId = {0x7991EEC9, 0x7E89, 0x4D85, {0x83, 0x90, 0x6C, 0x70, 0x3C, 0xEC, 0x60, 0xC0}};
static const PROPERTYKEY kFriendlyName = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 14};
static const wchar_t* kClass = L"NiilBongoApp";
enum : UINT { DevicesChanged = WM_APP + 10, DefaultChanged };
enum { Short, Medium, Long }; // buffer sizes
enum { ItemDefault = 20000, ItemDevice = 20001, ItemBuffer = 20100, ItemMidi = 20200, ItemKeys = 20300, ItemTempo = 20400 };

static std::wstring w16(const std::string& s) { std::wstring r(s.size() + 1, 0); const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &r[0], (int)r.size()); r.resize(n > 0 ? n - 1 : 0); return r; }
static int hashOf(const std::wstring& s) { uint32_t h = 2166136261u; for (wchar_t c : s) h = (h ^ (uint32_t)c) * 16777619u; return (int)(h & 0x7FFFFFFF) | 1; }
template <class T> static void drop(T*& p) { if (p) p->Release(); p = nullptr; }

struct Output { std::wstring id, name; };
static std::vector<Output> outputs(std::wstring* defaultName = nullptr) {
    std::vector<Output> list; IMMDeviceEnumerator* en = nullptr; IMMDeviceCollection* all = nullptr; IMMDevice* d = nullptr;
    if (FAILED(CoCreateInstance(kEnumeratorClass, nullptr, CLSCTX_ALL, kEnumeratorId, (void**)&en))) return list;
    auto describe = [](IMMDevice* dev) { Output o; LPWSTR id = nullptr; IPropertyStore* ps = nullptr; PROPVARIANT v; PropVariantInit(&v);
        if (SUCCEEDED(dev->GetId(&id))) { o.id = id; CoTaskMemFree(id); }
        if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &ps)) && SUCCEEDED(ps->GetValue(kFriendlyName, &v)) && v.vt == VT_LPWSTR) o.name = v.pwszVal;
        PropVariantClear(&v); drop(ps); if (o.name.empty()) o.name = L"Audio output"; return o; };
    UINT n = 0;
    if (SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &all)) && SUCCEEDED(all->GetCount(&n))) for (UINT i = 0; i < n; ++i) if (SUCCEEDED(all->Item(i, &d))) { list.push_back(describe(d)); drop(d); }
    if (defaultName && SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &d))) { *defaultName = describe(d).name; drop(d); }
    drop(all); drop(en); return list;
}

class App : public DrumHost, public IMMNotificationClient {
public:
    int run(HINSTANCE inst, int show) {
        tempo = std::clamp(platform::setting("App tempo", 0), 0, 300); if (tempo && tempo < 40) tempo = 0;
        keysOn = platform::setting("App keys", 1) != 0; buffer = std::clamp(platform::setting("App buffer", Medium), 0, 2);
        if (!loadState()) { std::lock_guard<std::mutex> g(d.edit); d.kit = nb::factoryKit(0); }
        d.follow = false; // no song here: a groove plays from its own Play button
        WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = kClass; c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW); c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        RegisterClassW(&c);
        const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        RECT r{0, 0, DrumPanel::width(), DrumPanel::height()}; AdjustWindowRect(&r, style, FALSE);
        int x = platform::setting("App x", INT_MIN), y = platform::setting("App y", INT_MIN); POINT corner{x + 40, y + 20};
        if (x == INT_MIN || !MonitorFromPoint(corner, MONITOR_DEFAULTTONULL)) x = y = CW_USEDEFAULT; // a screen that is gone: let Windows place it
        wnd = CreateWindowExW(0, kClass, L"NiilBongo", style, x, y, r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, this);
        if (!wnd) return 1;
        IMMDeviceEnumerator* en = nullptr; if (SUCCEEDED(CoCreateInstance(kEnumeratorClass, nullptr, CLSCTX_ALL, kEnumeratorId, (void**)&en))) { watcher = en; watcher->RegisterEndpointNotificationCallback(this); }
        want = platform::setting("App output", 0); startAudio(); scanMidi(); caption();
        ShowWindow(wnd, show); SetTimer(wnd, 1, 2000, nullptr);
        MSG m;
        while (GetMessageW(&m, nullptr, 0, 0) > 0) {
            if ((m.message == WM_KEYDOWN || m.message == WM_KEYUP) && key(m)) continue;
            TranslateMessage(&m); DispatchMessageW(&m);
        }
        if (watcher) { watcher->UnregisterEndpointNotificationCallback(this); drop(watcher); }
        return 0;
    }

    // --- the window's calls ---
    nb::Drums& drums() override { return d; }
    void edit(int p, float n) override { d.set(p, n); }
    void stateChanged() override {}
    void resized(int w, int h) override { RECT r{0, 0, w, h}; AdjustWindowRect(&r, (DWORD)GetWindowLongW(wnd, GWL_STYLE), FALSE); SetWindowPos(wnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); }
    int outputs() const override { return 1; }
    bool standalone() const override { return true; }
    void appMenu(std::vector<MenuItem>& m) override {
        std::wstring def; shown = ::outputs(&def);
        MenuItem out{0, L"Audio output"}; out.sub.push_back({ItemDefault, L"Windows default" + (def.empty() ? L"" : L": " + def), want == 0});
        for (size_t i = 0; i < shown.size() && i < 90; ++i) out.sub.push_back({ItemDevice + (int)i, shown[i].name, want == hashOf(shown[i].id)});
        out.sub.push_back(MenuItem::line());
        static const wchar_t* sizes[3] = {L"Short buffer: plays at once", L"Medium buffer", L"Long buffer: for a busy computer"};
        for (int b = 0; b < 3; ++b) out.sub.push_back({ItemBuffer + b, sizes[b], buffer == b});
        out.sub.push_back(MenuItem::line()); { std::lock_guard<std::mutex> l(statusLock); MenuItem s{0, status}; s.grayed = true; out.sub.push_back(s); }
        MenuItem in{0, L"MIDI inputs"}; midiShown = midiNames;
        for (size_t i = 0; i < midiNames.size(); ++i) in.sub.push_back({ItemMidi + (int)i, w16(midiNames[i]) + (midiOn[i] && !midiOpen[i] ? L" (in use by another program)" : L""), midiOn[i] != 0});
        if (midiNames.empty()) { MenuItem none{0, L"No MIDI inputs found. Plug one in and it is used at once"}; none.grayed = true; in.sub.push_back(none); }
        MenuItem tp{0, L"Groove tempo"}; tp.sub.push_back({ItemTempo, L"Each groove's own tempo", tempo == 0}); tp.sub.push_back(MenuItem::line());
        for (int b = 60; b <= 180; b += 5) { MenuItem i{ItemTempo + b, std::to_wstring(b) + L" bpm", tempo == b}; i.newColumn = b == 125; tp.sub.push_back(i); }
        m.push_back(out); m.push_back(in); m.push_back(tp); m.push_back({ItemKeys, L"Play pads from the computer keyboard", keysOn});
    }
    void appPick(int id) override {
        if (id == ItemDefault || (id >= ItemDevice && id < ItemDevice + (int)shown.size())) { want = id == ItemDefault ? 0 : hashOf(shown[id - ItemDevice].id); platform::remember("App output", want); startAudio(); }
        else if (id >= ItemBuffer && id < ItemBuffer + 3) { buffer = id - ItemBuffer; platform::remember("App buffer", buffer); startAudio(); }
        else if (id >= ItemMidi && id < ItemMidi + (int)midiShown.size()) { const std::string off = offName(midiShown[id - ItemMidi]); platform::remember(off.c_str(), !platform::setting(off.c_str(), 0)); midiNames.clear(); scanMidi(); }
        else if (id == ItemKeys) { keysOn = !keysOn; platform::remember("App keys", keysOn); if (panel) panel->redraw(); }
        else if (id >= ItemTempo && id <= ItemTempo + 300) { tempo = id - ItemTempo; platform::remember("App tempo", tempo); }
    }

    // --- Windows tells us when outputs come and go. On its own thread: only post ---
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override { if (IsEqualIID(id, IID_IUnknown) || IsEqualIID(id, kNotifyId)) { *out = (IMMNotificationClient*)this; return S_OK; } *out = nullptr; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
    HRESULT STDMETHODCALLTYPE OnDefaultDeviceChanged(EDataFlow f, ERole r, LPCWSTR) override { if (f == eRender && r == eConsole) PostMessageW(wnd, DefaultChanged, 0, 0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceAdded(LPCWSTR) override { PostMessageW(wnd, DevicesChanged, 0, 0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceRemoved(LPCWSTR) override { PostMessageW(wnd, DevicesChanged, 0, 0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnDeviceStateChanged(LPCWSTR, DWORD) override { PostMessageW(wnd, DevicesChanged, 0, 0); return S_OK; }
    HRESULT STDMETHODCALLTYPE OnPropertyValueChanged(LPCWSTR, const PROPERTYKEY) override { return S_OK; }

private:
    static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM wp, LPARAM lp) {
        if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
        App* a = (App*)GetWindowLongPtrW(h, GWLP_USERDATA);
        return a ? a->on(h, m, wp, lp) : DefWindowProcW(h, m, wp, lp);
    }
    LRESULT on(HWND h, UINT m, WPARAM wp, LPARAM lp) {
        switch (m) {
            case WM_CREATE: wnd = h; panel = DrumPanel::create(h, *this); return panel ? 0 : -1;
            case WM_SETFOCUS: if (panel) SetFocus((HWND)panel->window()); return 0;
            case WM_TIMER:
                if (wp == 1) { scanMidi(); caption(); if (over) startAudio(true); if (++beats % 5 == 0) saveState(); } // every 2 s: without sound, try again (1.0.15: until there is some; Windows says nothing when another program gives the output back). The kit is kept every 10 s
                else if (wp == 2) { KillTimer(h, 2); if (!playing || !want || !wanted().empty()) startAudio(); } // 1.0.15: what plays on another output is not cut while the picked one is still gone
                else { KillTimer(h, wp); if (wp == 4) midiNames.clear(); scanMidi(); } // 1.0.15: a keyboard, see below
                return 0;
            case DefaultChanged: if (want == 0) SetTimer(h, 2, 300, nullptr); return 0;
            case DevicesChanged: if (!playing || (want && playingHash != want)) SetTimer(h, 2, 300, nullptr); return 0;
            // 1.0.15: a keyboard that is pulled out and put back within the 2 s between two looks, or that slept with the computer, is on the list as before, but what was opened may be dead
            case WM_DEVICECHANGE: SetTimer(h, 3, 300, nullptr); break;
            case WM_POWERBROADCAST: if (wp == PBT_APMRESUMEAUTOMATIC) SetTimer(h, 4, 1500, nullptr); break; // everything is opened anew
            case WM_SYSCOMMAND: if ((wp & 0xFFF0) == SC_KEYMENU && !lp) return 0; break; // 1.0.15: Alt pressed and let go alone. There is no menu to open, but Windows waited for its letter, and the next key played nothing
            case WM_EXITSIZEMOVE: { RECT r; if (!IsIconic(h) && GetWindowRect(h, &r)) { platform::remember("App x", r.left); platform::remember("App y", r.top); } break; }
            case WM_CLOSE: case WM_ENDSESSION:
                if (m == WM_ENDSESSION && !wp) return 0;
                ShowWindow(h, SW_HIDE); saveState(); stopAudio(); closeMidi();
                if (panel) { panel->destroy(); panel = nullptr; }
                if (m == WM_CLOSE) DestroyWindow(h);
                return 0;
            case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(h, m, wp, lp);
    }
    // The title says when there is no sound, and the title bar takes the colour of the look, on Windows 11
    void caption() {
        std::wstring t = L"NiilBongo"; if (!playing) { std::lock_guard<std::mutex> l(statusLock); if (!status.empty()) t += L"  -  " + status; } if (t != title) { title = t; SetWindowTextW(wnd, t.c_str()); }
        const int s = std::clamp(platform::setting("Skin", 0), 0, 2); if (s == skinShown) return; skinShown = s;
        const BOOL dark = s != 1; DwmSetWindowAttribute(wnd, 20, &dark, sizeof dark); // DWMWA_USE_IMMERSIVE_DARK_MODE
        const COLORREF back[3] = {RGB(0, 104, 55), RGB(240, 244, 238), RGB(24, 27, 25)}, text[3] = {RGB(255, 255, 255), RGB(10, 60, 34), RGB(236, 240, 236)}; // Classic, Light, Dark
        DwmSetWindowAttribute(wnd, 35, &back[s], sizeof(COLORREF)); DwmSetWindowAttribute(wnd, 36, &text[s], sizeof(COLORREF)); // caption and its text
        if (IsWindowVisible(wnd)) SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }

    // ---------- the computer keyboard: four rows of four keys are the sixteen pads of the bank on show, by where the
    // keys sit, so any layout works: Z X C V the bottom row, then A S D F, Q W E R and 1 2 3 4. Space starts and stops the groove.
    // 1.0.10: the bank on show (it was always bank A), Left and Right pick the bank, Up and Down the kit, and each pad shows its key.
    static constexpr int kKeys[16] = {0x2C, 0x2D, 0x2E, 0x2F, 0x1E, 0x1F, 0x20, 0x21, 0x10, 0x11, 0x12, 0x13, 0x02, 0x03, 0x04, 0x05};
    bool key(const MSG& m) {
        if (!keysOn || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) return false;
        wchar_t cls[16] = L""; GetClassNameW(GetFocus(), cls, 16); if (!lstrcmpiW(cls, L"Edit")) return false; // typing a name or a value
        const bool down = m.message == WM_KEYDOWN, first = down && !(m.lParam >> 30 & 1);
        if (m.wParam == VK_LEFT || m.wParam == VK_RIGHT || m.wParam == VK_UP || m.wParam == VK_DOWN) {
            if (down && panel) { if (m.wParam == VK_LEFT || m.wParam == VK_RIGHT) panel->moveBank(m.wParam == VK_RIGHT ? 1 : -1); else if (first) panel->moveKit(m.wParam == VK_DOWN ? 1 : -1); }
            return true; }
        if (m.lParam >> 24 & 1) return false; // the other keys off the main block
        const int code = m.lParam >> 16 & 0xFF;
        if (code == 0x39) { // with no groove chosen yet, the kit's own first one
            if (first) { if (!d.groove.count) { std::lock_guard<std::mutex> g(d.edit); d.setGroove(nb::kFactoryGrooves[std::max(0, nb::firstGrooveOf(std::max(0, nb::factoryIndexOf(d.kit))))].number); ++d.revision; } d.grooveOn = !d.grooveOn.load(); }
            return true; }
        const int base = panel ? panel->bankShown() * nb::kPadsPerBank : 0;
        for (int i = 0; i < 16; ++i) if (kKeys[i] == code) { if (first) d.tap(base + i, GetKeyState(VK_SHIFT) < 0 ? .5f : .9f); return true; } // Shift: a soft hit
        return false;
    }
    std::wstring padKey(int i) const override { // the letter this keyboard layout has on the key
        if (!keysOn || i < 0 || i >= 16) return {};
        const UINT vk = MapVirtualKeyW((UINT)kKeys[i], MAPVK_VSC_TO_VK); const wchar_t c = (wchar_t)(MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) & 0xFFFF);
        return c > L' ' ? std::wstring(1, (wchar_t)std::towupper(c)) : std::wstring();
    }

    // ---------- MIDI inputs: all of them, unless switched off in Settings. Checked every 2 s for ones plugged in or out ----------
    static void CALLBACK midiIn(HMIDIIN, UINT msg, DWORD_PTR me, DWORD_PTR data, DWORD_PTR) { // a note on is a hit, on any channel; its note off lets a long sound fade sooner
        if (msg == MIM_DATA && (data & 0xF0) == 0x90 && (data >> 16 & 127) > 0) ((nb::Drums*)me)->tapNote((int)(data >> 8 & 127), (float)(data >> 16 & 127) / 127);
        if (msg == MIM_DATA && ((data & 0xF0) == 0x80 || ((data & 0xF0) == 0x90 && (data >> 16 & 127) == 0))) ((nb::Drums*)me)->releaseNote((int)(data >> 8 & 127));
        if (msg == MIM_DATA && (data & 0xF0) == 0xB0 && (data >> 8 & 127) == 120) ((nb::Drums*)me)->panic(); // 1.0.15: a keyboard's panic button, all sound off
        if (msg == MIM_DATA && (data & 0xF0) == 0xB0 && (data >> 8 & 127) == 123) for (int n = 0; n < 128; ++n) ((nb::Drums*)me)->releaseNote(n); // and all notes off: every key counts as let go
        if (msg == MIM_DATA && (data & 0xF0) == 0xC0) nb::switchKit(*(nb::Drums*)me, nb::factoryKit(nb::hostKitAt((int)(data >> 8 & 127) % nb::kNumFactoryKits))); } // a program change (a controller's program buttons): a kit in the menu's order
    static std::string offName(const std::string& input) { return "App MIDI off " + std::to_string(hashOf(w16(input))); } // the setting that keeps an input switched off
    void scanMidi() {
        const auto now = platform::midiInputs();
        if (now == midiNames && !inputs.empty()) { for (size_t i = 0; i < now.size(); ++i) if (midiOn[i] && !midiOpen[i]) openMidi(i); return; } // one another program had may be free now
        closeMidi(); midiNames = now; midiOn.assign(now.size(), 1); midiOpen.assign(now.size(), 0); inputs.assign(now.size(), nullptr);
        for (size_t i = 0; i < now.size(); ++i) {
            midiOn[i] = platform::setting(offName(now[i]).c_str(), 0) == 0; if (!midiOn[i]) continue;
            openMidi(i);
        }
        if (inputs.empty()) inputs.push_back(nullptr); // remembers that the list was read, even when it is empty
    }
    void openMidi(size_t i) { if (midiInOpen(&inputs[i], (UINT)i, (DWORD_PTR)&midiIn, (DWORD_PTR)&d, CALLBACK_FUNCTION) == MMSYSERR_NOERROR) { midiInStart(inputs[i]); midiOpen[i] = 1; } else inputs[i] = nullptr; }
    void closeMidi() {
        bool any = false; for (auto& h : inputs) if (h) { midiInStop(h); midiInReset(h); midiInClose(h); any = true; }
        inputs.clear(); if (any) for (int n = 0; n < 128; ++n) d.dropNote(n); // its keys can't be let go any more: a brush that one of them holds leaves the head
    }

    // ---------- audio out ----------
    std::wstring wanted() const { if (want) for (auto& o : ::outputs()) if (hashOf(o.id) == want) return o.id; return {}; } // nothing: Windows' default, also while the output that was picked is gone
    void startAudio(bool again = false) {
        stopAudio(); if (!again) say(L"");
        stop = over = false; thread = std::thread([this, id = wanted(), size = buffer] { play(id, size); over = true; });
    }
    void stopAudio() { stop = true; if (thread.joinable()) thread.join(); playing = false; }
    void say(const std::wstring& s) { std::lock_guard<std::mutex> l(statusLock); status = s; }
    void play(const std::wstring& id, int size) {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        IMMDeviceEnumerator* en = nullptr; IMMDevice* dev = nullptr; IAudioClient* ac = nullptr; IAudioRenderClient* out = nullptr; WAVEFORMATEX* f = nullptr; HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        [&] {
            if (FAILED(CoCreateInstance(kEnumeratorClass, nullptr, CLSCTX_ALL, kEnumeratorId, (void**)&en))) { say(L"Windows audio is not available"); return; }
            if (!id.empty()) en->GetDevice(id.c_str(), &dev);
            if (!dev && FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev))) { say(L"No audio output found. Connect one and it is used at once"); return; }
            if (FAILED(dev->Activate(kClientId, CLSCTX_ALL, nullptr, (void**)&ac)) || FAILED(ac->GetMixFormat(&f))) { say(L"The audio output could not be opened"); return; }
            const auto* x = (const WAVEFORMATEXTENSIBLE*)f; const bool isFloat = f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE && x->SubFormat.Data1 == 3);
            const int bits = f->wBitsPerSample, ch = f->nChannels, rate = (int)f->nSamplesPerSec;
            if ((isFloat && bits != 32) || (!isFloat && bits != 16 && bits != 24 && bits != 32) || ch < 1) { say(L"The audio output uses a sample format NiilBongo does not know"); return; }
            bool open = false;
            if (size == Short) { IAudioClient3* a3 = nullptr; // Windows 10 and later: the shortest period the driver allows
                UINT32 def, unit, least, most; if (SUCCEEDED(ac->QueryInterface(kClient3Id, (void**)&a3)) && SUCCEEDED(a3->GetSharedModeEnginePeriod(f, &def, &unit, &least, &most)) && SUCCEEDED(a3->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK, least, f, nullptr))) open = true;
                drop(a3);
                if (!open) { drop(ac); if (FAILED(dev->Activate(kClientId, CLSCTX_ALL, nullptr, (void**)&ac))) { say(L"The audio output could not be opened"); return; } } }
            static const REFERENCE_TIME kLength[3] = {30000, 100000, 400000}; // 3, 10 and 40 ms; Windows rounds up to what it can do
            if (!open && FAILED(ac->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, kLength[size], 0, f, nullptr))) { say(L"The audio output could not be opened"); return; }
            UINT32 frames = 0; BYTE* data = nullptr;
            if (FAILED(ac->SetEventHandle(ready)) || FAILED(ac->GetBufferSize(&frames)) || FAILED(ac->GetService(kRenderId, (void**)&out))) { say(L"The audio output could not be opened"); return; }
            { std::lock_guard<std::mutex> l(audio); d.setSampleRate(rate); }
            if (SUCCEEDED(out->GetBuffer(frames, &data))) out->ReleaseBuffer(frames, AUDCLNT_BUFFERFLAGS_SILENT);
            wchar_t s[96]; std::swprintf(s, 96, L"%g kHz, buffer %.1f ms", rate / 1000., 1000. * frames / rate); say(s);
            playingHash = id.empty() ? 0 : hashOf(id); playing = true;
            DWORD task = 0; HANDLE pro = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task); // Windows gives the thread what audio needs
            std::vector<float> mix(isFloat ? 0 : (size_t)frames * ch);
            if (FAILED(ac->Start())) { say(L"The audio output could not be started"); playing = false; return; }
            while (!stop) {
                WaitForSingleObject(ready, 200); if (stop) break;
                UINT32 busy = 0; if (FAILED(ac->GetCurrentPadding(&busy))) break;
                const UINT32 n = frames - busy; if (!n) continue;
                if (FAILED(out->GetBuffer(n, &data))) break;
                {
                    std::lock_guard<std::mutex> l(audio);
                    if (isFloat) render((float*)data, (int)n, ch);
                    else { render(mix.data(), (int)n, ch); for (size_t i = 0; i < (size_t)n * ch; ++i) { const double v = std::clamp(mix[i], -1.f, 1.f);
                        if (bits == 16) ((int16_t*)data)[i] = (int16_t)std::lround(v * 32767); else if (bits == 32) ((int32_t*)data)[i] = (int32_t)std::lround(v * 2147483647.);
                        else { const int32_t q = (int32_t)std::lround(v * 8388607); data[3 * i] = (BYTE)q; data[3 * i + 1] = (BYTE)(q >> 8); data[3 * i + 2] = (BYTE)(q >> 16); } } }
                }
                out->ReleaseBuffer(n, 0);
            }
            ac->Stop(); if (pro) AvRevertMmThreadCharacteristics(pro);
            if (!stop) say(L"The audio output went away. Trying again");
        }();
        playing = false; drop(out); drop(ac); drop(dev); drop(en); if (f) CoTaskMemFree(f); CloseHandle(ready); CoUninitialize();
    }

    // Interleaved, `channels` wide: the drums go to the first two, the rest stay silent. A one-channel device gets both sides mixed.
    void render(float* out, int frames, int channels) {
        const int own = tempo; d.setTempo(own ? own : d.groove.count ? d.groove.bpm : 120); // the groove's tempo is a plain number: read as it is
        for (int pos = 0; pos < frames;) {
            const int n = std::min(512, frames - pos); float* o2[2] = {L, R}; d.render(o2, 1, n);
            float* o = out + (size_t)pos * channels;
            for (int i = 0; i < n; ++i, o += channels) { if (channels == 1) { o[0] = .5f * (L[i] + R[i]); continue; } o[0] = L[i]; o[1] = R[i]; for (int c = 2; c < channels; ++c) o[c] = 0; }
            pos += n;
        }
    }

    // ---------- the kit and groove in use, in %APPDATA%\\NiilBongo ----------
    static std::wstring stateFile() { wchar_t p[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, p); std::wstring f = std::wstring(p) + L"\\NiilBongo"; CreateDirectoryW(f.c_str(), nullptr); return f + L"\\Standalone.state"; }
    bool loadState() {
        std::ifstream f(std::filesystem::path(stateFile()), std::ios::binary); std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (data.empty() || !nb::loadState(d, data.data(), data.size())) return false;
        kept = data; return true;
    }
    void saveState() {
        const auto data = nb::saveState(d); if (data != kept && nb::writeFile(stateFile(), data)) kept = data;
    }

    nb::Drums d; float L[512], R[512]; std::atomic<int> tempo{0}; DrumPanel* panel = nullptr; HWND wnd = nullptr; IMMDeviceEnumerator* watcher = nullptr;
    std::mutex audio, statusLock; std::thread thread; std::atomic<bool> stop{false}, playing{false}, over{false}; /* the last try is over: no sound comes from it any more */ std::atomic<int> playingHash{0}; std::wstring status;
    std::wstring title = L"NiilBongo"; int want = 0, buffer = Medium, skinShown = -1, beats = 0; bool keysOn = true; std::vector<Output> shown; std::vector<uint8_t> kept;
    std::vector<std::string> midiNames, midiShown; std::vector<char> midiOn, midiOpen; std::vector<HMIDIIN> inputs;
};

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    const HANDLE one = CreateMutexW(nullptr, TRUE, L"NiilBongo standalone");
    if (GetLastError() == ERROR_ALREADY_EXISTS) { // one at a time, since a MIDI input opens in only one program: bring the open one forward
        if (const HWND w = FindWindowW(kClass, nullptr); w && IsWindowVisible(w)) { if (IsIconic(w)) ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); return 0; }
        if (WaitForSingleObject(one, 5000) == WAIT_TIMEOUT) return 0; // 1.0.15: one that was closed a moment ago is still on its way out
    }
    SetProcessDPIAware(); // also in the manifest; the window scales itself
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    panelModuleInit(inst);
    auto app = std::make_unique<App>(); const int r = app->run(inst, show); // the drums are too big for the stack
    CoUninitialize(); return r;
}
