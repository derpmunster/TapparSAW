// The standalone app: TapparSAW without a DAW, on Windows. The window is the plugins' own. Sound goes out through
// Windows audio (WASAPI, shared, so other programs keep playing); notes come from every MIDI input and the computer
// keyboard. Audio, MIDI and tempo choices sit at the top of Settings. What you played last is kept between runs.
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
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <mutex>
#include <thread>
#include "../engine/Files.h"
#include "../ui/Panel.h"
#include "Player.h"

// Written out here so the program needs nothing beyond the Windows headers that every compiler has
static const CLSID kEnumeratorClass = {0xBCDE0395, 0xE52F, 0x467C, {0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E}};
static const IID kEnumeratorId = {0xA95664D2, 0x9614, 0x4F35, {0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6}};
static const IID kClientId = {0x1CB9AD4C, 0xDBFA, 0x4C32, {0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2}};
static const IID kClient3Id = {0x7ED4EE07, 0x8E67, 0x4CD4, {0x8C, 0x1A, 0x2B, 0x7A, 0x59, 0x87, 0xAD, 0x42}};
static const IID kRenderId = {0xF294ACFC, 0x3146, 0x4483, {0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2}};
static const IID kNotifyId = {0x7991EEC9, 0x7E89, 0x4D85, {0x83, 0x90, 0x6C, 0x70, 0x3C, 0xEC, 0x60, 0xC0}};
static const PROPERTYKEY kFriendlyName = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 14};
static const wchar_t* kClass = L"TapparSAWApp";
enum : UINT { AudioLost = WM_APP + 10, DevicesChanged, DefaultChanged };
enum { Short, Medium, Long }; // buffer sizes
enum { ItemDefault = 20000, ItemDevice = 20001, ItemBuffer = 20100, ItemMidi = 20200, ItemKeys = 20300 };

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

class App : public PanelHost, public IMMNotificationClient {
public:
    int run(HINSTANCE inst, int show) {
        controls::refresh(false);
        player.tempo = std::clamp(platform::setting("App tempo", 1200), 200, 3000) / 10.;
        keysOn = platform::setting("App keys", 1) != 0; buffer = std::clamp(platform::setting("App buffer", Medium), 0, 2);
        for (int i = 0, v = platform::setting("App velocity", 100); i < kSteps; ++i) if (kVelocities[i] == v) velocity = i;
        if (!loadState()) { player.ins.knobs = true; player.ins.synth.setMulticore(true); } // nothing in the way here: a controller's knobs work at once
        WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = kClass; c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); c.hCursor = LoadCursorW(nullptr, (LPCWSTR)IDC_ARROW); c.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
        RegisterClassW(&c);
        const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
        RECT r{0, 0, Panel::width(), Panel::height(true)}; AdjustWindowRect(&r, style, FALSE);
        int x = platform::setting("App x", INT_MIN), y = platform::setting("App y", INT_MIN); POINT corner{x + 40, y + 20};
        if (x == INT_MIN || !MonitorFromPoint(corner, MONITOR_DEFAULTTONULL)) x = y = CW_USEDEFAULT; // a screen that is gone: let Windows place it
        wnd = CreateWindowExW(0, kClass, L"TapparSAW", style, x, y, r.right - r.left, r.bottom - r.top, nullptr, nullptr, inst, this);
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
    engine::Instrument& instrument() override { return player.ins; }
    void beginEdit(int) override {}
    void edit(int p, float n) override { player.ins.synth.set(p, n); }
    void endEdit(int) override {}
    void stateChanged() override {}
    void setMulticore(bool on) override { std::lock_guard<std::mutex> l(audio); player.ins.synth.setMulticore(on); ++player.ins.revision; }
    void resized(int w, int h) override { RECT r{0, 0, w, h}; AdjustWindowRect(&r, (DWORD)GetWindowLongW(wnd, GWL_STYLE), FALSE); SetWindowPos(wnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); }
    bool usesPitchWheel() const override { return true; }
    bool standalone() const override { return true; }
    double tempo() const override { return player.tempoNow(); }
    void setTempo(double t) override { player.tempo = t; platform::remember("App tempo", (int)std::lround(t * 10)); }
    bool midiClock() const override { return player.clockTempo() > 0; }
    void playNote(int note, float vel) override { player.midi(Player::kWindow | (vel > 0 ? 0x90 | note << 8 | std::clamp((int)std::lround(vel * 127), 1, 127) << 16 : 0x80 | note << 8)); } // the window's keyboard, on a channel of its own
    int typingKeys() const override { return keysOn ? octave : -1; }
    int typingVelocity() const override { return keysOn ? kVelocities[velocity] : 0; }
    int typingSpan() const override { return kSpan; }
    std::wstring typingLetter(int k) const override { // as printed on the key, in the keyboard layout in use; where both rows play a note, the Q row's
        for (int i = (int)(sizeof kKeys / sizeof kKeys[0]) - 1; i >= 0; --i) if (const auto& t = kKeys[i]; t.semi == k) {
            wchar_t c = (wchar_t)(MapVirtualKeyW(MapVirtualKeyW(t.code, MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR) & 0xFFFF);
            if (c <= L' ') return {}; CharUpperBuffW(&c, 1); return std::wstring(1, c);
        }
        return {};
    }
    void appMenu(std::vector<MenuItem>& m) override {
        std::wstring def; shown = outputs(&def);
        MenuItem out{0, L"Audio output"}; out.sub.push_back({ItemDefault, L"Windows default" + (def.empty() ? L"" : L": " + def), want == 0});
        for (size_t i = 0; i < shown.size() && i < 90; ++i) out.sub.push_back({ItemDevice + (int)i, shown[i].name, want == hashOf(shown[i].id)});
        out.sub.push_back(MenuItem::line());
        static const wchar_t* sizes[3] = {L"Short buffer: plays at once", L"Medium buffer", L"Long buffer: for a busy computer"};
        for (int b = 0; b < 3; ++b) out.sub.push_back({ItemBuffer + b, sizes[b], buffer == b});
        out.sub.push_back(MenuItem::line()); { std::lock_guard<std::mutex> l(statusLock); MenuItem s{0, status}; s.grayed = true; out.sub.push_back(s); }
        MenuItem in{0, L"MIDI inputs"};
        for (size_t i = 0; i < midiNames.size(); ++i) in.sub.push_back({ItemMidi + (int)i, w16(midiNames[i]) + (midiOn[i] && !midiOpen[i] ? L" (in use by another program)" : L""), midiOn[i] != 0});
        if (midiNames.empty()) { MenuItem none{0, L"No MIDI inputs found. Plug one in and it is used at once"}; none.grayed = true; in.sub.push_back(none); }
        m.push_back(out); m.push_back(in); m.push_back({ItemKeys, L"Play notes from the computer keyboard", keysOn});
    }
    void appPick(int id) override {
        if (id == ItemDefault || (id >= ItemDevice && id < ItemDevice + (int)shown.size())) { want = id == ItemDefault ? 0 : hashOf(shown[id - ItemDevice].id); platform::remember("App output", want); startAudio(); }
        else if (id >= ItemBuffer && id < ItemBuffer + 3) { buffer = id - ItemBuffer; platform::remember("App buffer", buffer); startAudio(); }
        else if (id >= ItemMidi && id < ItemMidi + (int)midiNames.size()) { const size_t i = id - ItemMidi; platform::remember(("App MIDI off " + std::to_string(hashOf(w16(midiNames[i])))).c_str(), midiOn[i] ? 1 : 0); midiNames.clear(); scanMidi(); }
        else if (id == ItemKeys) { keysOn = !keysOn; platform::remember("App keys", keysOn); if (!keysOn) keysUp(); }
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
            case WM_CREATE: wnd = h; panel = Panel::create(h, *this); return panel ? 0 : -1;
            case WM_SETFOCUS: if (panel) SetFocus((HWND)panel->window()); return 0;
            case WM_SYSCOMMAND: if ((wp & 0xFFF0) == SC_KEYMENU && !lp) return 0; break; // Alt alone, or F10, would wait for a letter of a menu that this window doesn't have, and swallow the next note. Alt and the space bar still open the window's own (1.17)
            case WM_ACTIVATE: if (LOWORD(wp) == WA_INACTIVE) keysUp(); break;
            case WM_TIMER:
                if (wp == 1) { scanMidi(); caption(); if (++beats % 5 == 0) saveState(); if (over.exchange(false)) startAudio(true); } // every 2 s; the sound is kept every 10 s. Windows doesn't tell when an output is free again, so one that could not be opened is tried anew (1.17)
                else { KillTimer(h, wp); if (wp == 2) startAudio(); else if (wp == 3) { scanMidi(); if (!running || (want && playing && playingHash != want && found(want))) startAudio(); } else if (wp == 4) { midiNames.clear(); scanMidi(); } }
                return 0;
            case AudioLost: SetTimer(h, 2, 1000, nullptr); return 0; // the output went away: try again in a second, on the default if it stays gone
            case DefaultChanged: if (!want || !playingHash) SetTimer(h, 2, 300, nullptr); return 0; // also when the chosen one is gone and the default stands in for it
            case DevicesChanged: SetTimer(h, 3, 300, nullptr); return 0; // start anew only when nothing plays or the chosen output is back: every start is a cut in the sound
            case WM_DEVICECHANGE: SetTimer(h, 3, 300, nullptr); break; // a keyboard came or went: look now, so that one pulled out and put back at once is opened again
            case WM_POWERBROADCAST: if (wp == PBT_APMRESUMEAUTOMATIC) SetTimer(h, 4, 1500, nullptr); break; // after sleep the inputs are opened anew: the old ones may be dead
            case WM_EXITSIZEMOVE: { RECT r; if (!IsIconic(h) && GetWindowRect(h, &r)) { platform::remember("App x", r.left); platform::remember("App y", r.top); } break; }
            case WM_CLOSE: case WM_ENDSESSION:
                if (m == WM_ENDSESSION && !wp) return 0;
                ShowWindow(h, SW_HIDE); saveState(); stopAudio(); closeMidi(); // hidden first: whoever starts it again now sees no window and waits for this one to end
                if (panel) { panel->destroy(); panel = nullptr; }
                if (m == WM_CLOSE) DestroyWindow(h);
                return 0;
            case WM_DESTROY: PostQuitMessage(0); return 0;
        }
        return DefWindowProcW(h, m, wp, lp);
    }
    // The title says when there is no sound, and the title bar takes the colour of the look, on Windows 11
    void caption() {
        std::wstring t = L"TapparSAW"; if (!playing) { std::lock_guard<std::mutex> l(statusLock); if (!status.empty()) t += L"  -  " + status; } if (t != title) { title = t; SetWindowTextW(wnd, t.c_str()); }
        const int s = std::clamp(platform::setting("Skin", 0), 0, 2); if (s == skinShown) return; skinShown = s;
        const BOOL dark = s != 2; DwmSetWindowAttribute(wnd, 20, &dark, sizeof dark); // DWMWA_USE_IMMERSIVE_DARK_MODE
        const COLORREF back[3] = {RGB(12, 37, 118), RGB(28, 30, 35), RGB(244, 247, 252)}, text[3] = {RGB(255, 255, 255), RGB(236, 238, 242), RGB(12, 30, 92)};
        DwmSetWindowAttribute(wnd, 35, &back[s], sizeof(COLORREF)); DwmSetWindowAttribute(wnd, 36, &text[s], sizeof(COLORREF)); // caption and its text
        if (IsWindowVisible(wnd)) SetWindowPos(wnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    }

    // ---------- the computer keyboard: FL Studio's two rows of letters as piano keys (1.11), by where they sit, so any layout works ----------
    // The Z row plays from C and the Q row from the C an octave up: two and a half octaves. Left and Right move an octave, Up and Down
    // play harder or softer, and Tab holds the notes like a sustain pedal. Until 1.10.2 the A row played, with Z and X for octaves and C and V for velocity.
    static constexpr struct { int code, semi; } kKeys[] = {
        {0x2C, 0}, {0x1F, 1}, {0x2D, 2}, {0x20, 3}, {0x2E, 4}, {0x2F, 5}, {0x22, 6}, {0x30, 7}, {0x23, 8}, {0x31, 9}, {0x24, 10}, {0x32, 11}, {0x33, 12}, {0x26, 13}, {0x34, 14}, {0x27, 15}, {0x35, 16}, // Z S X D C V G B H N J M , L . ; /
        {0x10, 12}, {0x03, 13}, {0x11, 14}, {0x04, 15}, {0x12, 16}, {0x13, 17}, {0x06, 18}, {0x14, 19}, {0x07, 20}, {0x15, 21}, {0x08, 22}, {0x16, 23}, {0x17, 24}, {0x0A, 25}, {0x18, 26}, {0x0B, 27}, {0x19, 28}, {0x1A, 29}, {0x0D, 30}, {0x1B, 31}}; // Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0 P [ = ]
    static constexpr int kSpan = 32, kSteps = 7, kVelocities[kSteps] = {20, 40, 60, 80, 100, 120, 127};
    enum { kLeft = 0x4B, kRight = 0x4D, kUp = 0x48, kDown = 0x50 };
    bool key(const MSG& m) {
        if (!keysOn || GetKeyState(VK_CONTROL) < 0 || GetKeyState(VK_MENU) < 0) return false;
        wchar_t cls[16] = L""; GetClassNameW(GetFocus(), cls, 16); if (!lstrcmpiW(cls, L"Edit")) return false; // typing a name or a value
        const int code = m.lParam >> 16 & 0xFF; const bool down = m.message == WM_KEYDOWN, again = m.lParam >> 30 & 1, arrow = code == kLeft || code == kRight || code == kUp || code == kDown;
        if ((m.lParam >> 24 & 1) && !arrow) return false; // the other extended keys: Insert, Home, the keypad's Enter and so on
        if (code == kLeft || code == kRight) { if (down && !again) octave = std::clamp(octave + (code == kLeft ? -12 : 12), 12, 96); return true; }
        if (code == kUp || code == kDown) { if (down && !again) { velocity = std::clamp(velocity + (code == kDown ? -1 : 1), 0, kSteps - 1); platform::remember("App velocity", kVelocities[velocity]); } return true; }
        if (code == 0x0F) { if (down != holding) { holding = down; player.midi(0xB0 | 64 << 8 | (down ? 127 : 0) << 16); } return true; } // Tab, as the pedal
        for (auto& k : kKeys) if (k.code == code) {
            if (down && !again && held[code] < 0) { held[code] = std::min(127, octave + k.semi); player.midi(0x90 | held[code] << 8 | kVelocities[velocity] << 16); }
            else if (!down && held[code] >= 0) { player.midi(0x80 | held[code] << 8); held[code] = -1; }
            return true;
        }
        return false;
    }
    void keysUp() { for (auto& k : held) if (k >= 0) { player.midi(0x80 | k << 8); k = -1; } if (holding) { holding = false; player.midi(0xB0 | 64 << 8); } }

    // ---------- MIDI inputs: all of them, unless switched off in Settings. Checked every 2 s for ones plugged in or out ----------
    static void CALLBACK midiIn(HMIDIIN, UINT msg, DWORD_PTR me, DWORD_PTR data, DWORD_PTR) { if (msg == MIM_DATA) ((Player*)me)->midi((uint32_t)data); }
    void scanMidi() {
        const auto now = platform::midiInputs();
        if (now == midiNames && !inputs.empty()) { for (size_t i = 0; i < now.size(); ++i) if (midiOn[i] && !midiOpen[i]) openMidi(i); return; } // one another program had may be free now
        for (const auto& n : midiNames) if (std::find(now.begin(), now.end(), n) == now.end()) gone = true; // its pedal and wheels can't come back up by themselves
        closeMidi(); midiNames = now; midiOn.assign(now.size(), 1); midiOpen.assign(now.size(), 0); inputs.assign(now.size(), nullptr);
        for (size_t i = 0; i < now.size(); ++i) {
            midiOn[i] = platform::setting(("App MIDI off " + std::to_string(hashOf(w16(now[i])))).c_str(), 0) == 0; if (!midiOn[i]) continue;
            openMidi(i);
        }
        if (inputs.empty()) inputs.push_back(nullptr); // remembers that the list was read, even when it is empty
        controls::refresh(false); // a known controller may have come or gone
    }
    void openMidi(size_t i) { if (midiInOpen(&inputs[i], (UINT)i, (DWORD_PTR)&midiIn, (DWORD_PTR)&player, CALLBACK_FUNCTION) == MMSYSERR_NOERROR) { midiInStart(inputs[i]); midiOpen[i] = 1; } else inputs[i] = nullptr; }
    void closeMidi() {
        for (auto& h : inputs) if (h) { midiInStop(h); midiInReset(h); midiInClose(h); }
        inputs.clear(); for (int c = 0; c < 16; ++c) { player.midi(0xB0 | c | 123 << 8); if (gone) player.midi(0xB0 | c | 121 << 8); } gone = false; // notes held on a keyboard that went away, its pedal and its wheels
    }

    // ---------- audio out ----------
    static bool found(int hash) { for (auto& o : outputs()) if (hashOf(o.id) == hash) return true; return false; }
    void startAudio(bool again = false) { // again: the same try once more, the title keeps saying what is wrong
        KillTimer(wnd, 2); stopAudio(); over = false; if (!again) say(L""); std::wstring id;
        if (want) for (auto& o : outputs()) if (hashOf(o.id) == want) id = o.id;
        stop = false; running = true; thread = std::thread([this, id, size = buffer] { play(id, size); });
    }
    void stopAudio() { stop = true; if (thread.joinable()) thread.join(); playing = false; }
    void say(const std::wstring& s) { std::lock_guard<std::mutex> l(statusLock); status = s; }
    void play(const std::wstring& id, int size) {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        IMMDeviceEnumerator* en = nullptr; IMMDevice* dev = nullptr; IAudioClient* ac = nullptr; IAudioRenderClient* out = nullptr; WAVEFORMATEX* f = nullptr; HANDLE ready = CreateEventW(nullptr, FALSE, FALSE, nullptr); bool lost = false, never = false;
        auto shut = [&](HRESULT r) { say((uint32_t)r == 0x8889000A ? L"Another program has the audio output to itself. TapparSAW plays when it is free" : L"The audio output could not be opened. Trying again"); }; // AUDCLNT_E_DEVICE_IN_USE
        [&] {
            if (FAILED(CoCreateInstance(kEnumeratorClass, nullptr, CLSCTX_ALL, kEnumeratorId, (void**)&en))) { say(L"Windows audio is not available"); return; }
            if (!id.empty()) en->GetDevice(id.c_str(), &dev);
            if (!dev && FAILED(en->GetDefaultAudioEndpoint(eRender, eConsole, &dev))) { say(L"No audio output found. Connect one and it is used at once"); return; }
            HRESULT r; if (FAILED(r = dev->Activate(kClientId, CLSCTX_ALL, nullptr, (void**)&ac)) || FAILED(r = ac->GetMixFormat(&f))) { shut(r); return; }
            const auto* x = (const WAVEFORMATEXTENSIBLE*)f; const bool isFloat = f->wFormatTag == WAVE_FORMAT_IEEE_FLOAT || (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE && x->SubFormat.Data1 == 3);
            const int bits = f->wBitsPerSample, ch = f->nChannels, rate = (int)f->nSamplesPerSec;
            if ((isFloat && bits != 32) || (!isFloat && bits != 16 && bits != 24 && bits != 32) || ch < 1) { say(L"The audio output uses a sample format TapparSAW does not know"); never = true; return; }
            // Windows 10 and later let a program ask for a shorter period than the usual 10 ms: Short takes the shortest the
            // output allows, Medium about 5 ms. Long, and outputs that cannot, use the old way with 10 or 40 ms.
            bool open = false;
            if (size != Long) { IAudioClient3* a3 = nullptr; UINT32 def, unit, least, most;
                if (SUCCEEDED(ac->QueryInterface(kClient3Id, (void**)&a3)) && SUCCEEDED(a3->GetSharedModeEnginePeriod(f, &def, &unit, &least, &most)) && unit) {
                    UINT32 want = least; if (size == Medium) want = std::clamp((UINT32)std::lround(rate * .005 / unit) * unit, least, std::max(least, def));
                    if (SUCCEEDED(a3->InitializeSharedAudioStream(AUDCLNT_STREAMFLAGS_EVENTCALLBACK, want, f, nullptr))) open = true; }
                drop(a3);
                if (!open) { drop(ac); if (FAILED(r = dev->Activate(kClientId, CLSCTX_ALL, nullptr, (void**)&ac))) { shut(r); return; } } }
            static const REFERENCE_TIME kLength[3] = {30000, 100000, 400000}; // 3, 10 and 40 ms; Windows rounds up to what it can do
            if (!open && FAILED(r = ac->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, kLength[size], 0, f, nullptr))) { shut(r); return; }
            UINT32 frames = 0; BYTE* data = nullptr;
            if (FAILED(r = ac->SetEventHandle(ready)) || FAILED(r = ac->GetBufferSize(&frames)) || FAILED(r = ac->GetService(kRenderId, (void**)&out))) { shut(r); return; }
            // The whole buffer stays filled: Windows makes it about two periods long, and some outputs take two periods at once
            { std::lock_guard<std::mutex> l(audio); player.start(rate); }
            if (SUCCEEDED(out->GetBuffer(frames, &data))) out->ReleaseBuffer(frames, AUDCLNT_BUFFERFLAGS_SILENT);
            wchar_t s[96]; std::swprintf(s, 96, L"%g kHz, buffer %.1f ms", rate / 1000., 1000. * frames / rate); say(s);
            playingHash = id.empty() ? 0 : hashOf(id); playing = true;
            DWORD task = 0; HANDLE pro = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task); // Windows gives the thread what audio needs
            std::vector<float> mix(isFloat ? 0 : (size_t)frames * ch);
            if (FAILED(r = ac->Start())) { shut(r); playing = false; return; }
            while (!stop) {
                WaitForSingleObject(ready, 200); if (stop) break;
                UINT32 busy = 0; if (FAILED(ac->GetCurrentPadding(&busy))) { lost = true; break; }
                const UINT32 n = frames - busy; if (!n) continue;
                if (FAILED(out->GetBuffer(n, &data))) { lost = true; break; }
                {
                    std::lock_guard<std::mutex> l(audio);
                    if (isFloat) player.render((float*)data, (int)n, ch);
                    else { player.render(mix.data(), (int)n, ch); for (size_t i = 0; i < (size_t)n * ch; ++i) { const double v = std::clamp(mix[i], -1.f, 1.f);
                        if (bits == 16) ((int16_t*)data)[i] = (int16_t)std::lround(v * 32767); else if (bits == 32) ((int32_t*)data)[i] = (int32_t)std::lround(v * 2147483647.);
                        else { const int32_t q = (int32_t)std::lround(v * 8388607); data[3 * i] = (BYTE)q; data[3 * i + 1] = (BYTE)(q >> 8); data[3 * i + 2] = (BYTE)(q >> 16); } } }
                }
                out->ReleaseBuffer(n, 0);
            }
            ac->Stop(); if (pro) AvRevertMmThreadCharacteristics(pro);
            if (lost) say(L"The audio output went away. Trying again");
        }();
        playing = false; drop(out); drop(ac); drop(dev); drop(en); if (f) CoTaskMemFree(f); CloseHandle(ready); CoUninitialize();
        if (lost) PostMessageW(wnd, AudioLost, 0, 0); else if (!stop && !never) over = true;
        running = false;
    }

    // ---------- what was playing last time, in %APPDATA%\TapparSAW ----------
    static std::wstring stateFile() { wchar_t p[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_APPDATA | CSIDL_FLAG_DONT_VERIFY, nullptr, 0, p); std::wstring d = std::wstring(p) + L"\\TapparSAW"; CreateDirectoryW(d.c_str(), nullptr); return d + L"\\Standalone.state"; }
    bool loadState() {
        std::ifstream f(std::filesystem::path(stateFile()), std::ios::binary); std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        int mc = 1; bool knobs = true; if (d.empty() || !player.ins.load(d.data(), d.size(), &mc, &knobs)) return false;
        player.ins.synth.setMulticore(mc != 0); player.ins.knobs = knobs; kept = d; return true;
    }
    void saveState() {
        const auto d = player.ins.save(); if (d == kept) return;
        if (engine::writeFile(stateFile(), d.data(), d.size())) kept = d; // written whole, then swapped in, so a crash or a full disk never leaves half a file
    }

    Player player; Panel* panel = nullptr; HWND wnd = nullptr; IMMDeviceEnumerator* watcher = nullptr;
    std::mutex audio, statusLock; std::thread thread; std::atomic<bool> stop{false}, playing{false}, running{false}, over{false}; // running: an output is being opened or plays. over: it could not be opened, try again
    std::atomic<int> playingHash{0}; std::wstring status;
    std::wstring title = L"TapparSAW"; int want = 0, buffer = Medium, skinShown = -1, beats = 0, octave = 48, velocity = 4; bool keysOn = true, holding = false, gone = false; std::vector<Output> shown; std::vector<uint8_t> kept;
    std::vector<std::string> midiNames; std::vector<char> midiOn, midiOpen; std::vector<HMIDIIN> inputs; int held[256];
public:
    App() { for (auto& k : held) k = -1; }
};

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
    const HANDLE one = CreateMutexW(nullptr, TRUE, L"TapparSAW standalone");
    if (GetLastError() == ERROR_ALREADY_EXISTS) { // one at a time, since a MIDI input opens in only one program: bring the open one forward
        const HWND w = FindWindowW(kClass, nullptr);
        if (w && IsWindowVisible(w)) { if (IsIconic(w)) ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); return 0; }
        if (!one || WaitForSingleObject(one, 5000) == WAIT_TIMEOUT) return 0; // closed a moment ago and still on its way out: take its place when it has gone (1.17)
    }
    SetProcessDPIAware(); // also in the manifest; the window scales itself
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    panelModuleInit(inst);
    auto app = std::make_unique<App>(); const int r = app->run(inst, show); // the synth is too big for the stack
    CoUninitialize(); return r;
}
