// Starts the standalone app as a user would and checks it from outside: one window of the panel's size, sound
// from the computer keyboard and the keyboard under the window (the output meter moves), the tempo box, one copy
// at a time, and the sound kept when it closes.
// Windows only; dev/apptest.sh runs it under Wine. Exit code = number of failed checks.
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); if (!c) ++bad; }

static PROCESS_INFORMATION start() {
    STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; wchar_t cmd[] = L"TapparSAW.exe";
    CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi); return pi;
}
static HWND find(int ms) { for (int t = 0; t < ms; t += 100) { if (HWND w = FindWindowW(L"TapparSAWApp", nullptr)) return w; Sleep(100); } return nullptr; }
static int count() { int n = 0; EnumWindows([](HWND w, LPARAM p) { wchar_t c[32]; GetClassNameW(w, c, 32); if (!lstrcmpW(c, L"TapparSAWApp")) ++*(int*)p; return TRUE; }, (LPARAM)&n); return n; }
static std::vector<uint32_t> picture(HWND w) { // what the window shows now
    RECT r; GetClientRect(w, &r); const int W = r.right, H = r.bottom; HDC dc = GetDC(w), mem = CreateCompatibleDC(dc);
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof bi.bmiHeader, W, -H, 1, 32, BI_RGB}; void* bits; HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, b); BitBlt(mem, 0, 0, W, H, dc, 0, 0, SRCCOPY); std::vector<uint32_t> px((uint32_t*)bits, (uint32_t*)bits + W * H);
    SelectObject(mem, old); DeleteObject(b); DeleteDC(mem); ReleaseDC(w, dc); return px;
}
static int differ(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) { int n = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) n += a[i] != b[i]; return n; }
static std::wstring stateFile() { wchar_t p[MAX_PATH]; GetEnvironmentVariableW(L"APPDATA", p, MAX_PATH); return std::wstring(p) + L"\\TapparSAW\\Standalone.state"; }
static std::string savedName() { std::string n; if (FILE* f = _wfopen(stateFile().c_str(), L"rb")) { char d[48] = {}; if (fread(d, 1, 48, f) == 48) n.assign(d + 16, strnlen(d + 16, 32)); fclose(f); } return n; }
static void key(HWND panel, int code, bool down, bool extended = false) { PostMessageW(panel, down ? WM_KEYDOWN : WM_KEYUP, 0, (LPARAM)(code << 16 | 1 | (extended ? 1 << 24 : 0) | (down ? 0 : 3u << 30))); }
static void press(WORD k) { INPUT i[2] = {}; i[0].type = i[1].type = INPUT_KEYBOARD; i[0].ki.wVk = i[1].ki.wVk = k; i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); Sleep(250); }
static DWORD setting(const wchar_t* name) { DWORD v = 0, size = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", name, RRF_RT_REG_DWORD, nullptr, &v, &size); return v; }
static DWORD tempoSetting() { return setting(L"App tempo"); }
static LPARAM at(double scale, int x, int y) { return MAKELPARAM((int)(x * scale), (int)(y * scale)); }
static void click(HWND panel, double scale, int x, int y) { PostMessageW(panel, WM_LBUTTONDOWN, MK_LBUTTON, at(scale, x, y)); PostMessageW(panel, WM_LBUTTONUP, 0, at(scale, x, y)); }
static void forget(const wchar_t* name) { HKEY k; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\TapparSAW", 0, KEY_SET_VALUE, &k)) { RegDeleteValueW(k, name); RegCloseKey(k); } }

int main() {
    DeleteFileW(stateFile().c_str()); forget(L"App keyboard"); forget(L"App tempo"); forget(L"Keyboard octave"); forget(L"App velocity"); // as on a new computer
    DWORD was = 0, size = sizeof was; const bool had = !RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", RRF_RT_REG_DWORD, nullptr, &was, &size);
    DWORD hundred = 100; RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", REG_DWORD, &hundred, 4); { DWORD low = 0; RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Preset list", REG_DWORD, &low, 4); } // all of it on the test screen
    struct Back { bool had; DWORD was; ~Back() { if (had) RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", REG_DWORD, &was, 4); } } back{had, was};
    PROCESS_INFORMATION app = start(); HWND w = find(15000);
    check(w != nullptr, "the app opens its window"); if (!w) return bad;
    Sleep(3000);
    wchar_t title[200]; GetWindowTextW(w, title, 200); printf("      title: %ls\n", title);
    check(!lstrcmpW(title, L"TapparSAW"), "and plays: the title shows no problem with the audio output");
    HWND panel = FindWindowExW(w, nullptr, L"TapparSAWPanel", nullptr); RECT c, p; GetClientRect(w, &c); if (panel) GetClientRect(panel, &p);
    printf("      window %ldx%ld, panel %ldx%ld\n", c.right, c.bottom, panel ? p.right : 0, panel ? p.bottom : 0);
    const double scale = c.right / 1120.; const int H = 672; // the keyboard lies under that
    check(panel && c.right == p.right && c.bottom == p.bottom && std::abs(c.bottom - (H + 108) * scale) < 1.5, "the window is the panel, at its own shape, with the keyboard under it");

    PROCESS_INFORMATION again = start(); const bool quit = WaitForSingleObject(again.hProcess, 10000) == WAIT_OBJECT_0;
    check(quit && count() == 1, "a second start brings the open window forward instead of opening another");

    SetForegroundWindow(w); SetFocus(panel); Sleep(500);
    const auto quiet = picture(w); key(panel, 0x2C, true); key(panel, 0x14, true); Sleep(700); const auto playing = picture(w);
    key(panel, 0x2C, false); key(panel, 0x14, false); Sleep(4000); const auto after = picture(w);
    const int moved = differ(quiet, playing), left = differ(quiet, after); printf("      pixels changed while keys were held: %d, after letting go: %d\n", moved, left);
    check(moved > 20 && left < moved / 4, "keys Z and T play notes (FL Studio's two rows since 1.11): the output meter moves, and settles when they are let go");
    { // since 1.10.2: Tab holds the notes like a sustain pedal; Up and Down play harder and softer (C and V until 1.10.2)
        const auto calm = picture(w); key(panel, 0x2C, true); Sleep(300); key(panel, 0x2C, false); Sleep(1200); const auto plain = picture(w);
        key(panel, 0x0F, true); key(panel, 0x2C, true); Sleep(300); key(panel, 0x2C, false); Sleep(1200); const auto held = picture(w); key(panel, 0x0F, false); Sleep(4000); const auto freed = picture(w);
        const int a = differ(calm, plain), b = differ(calm, held), c = differ(calm, freed); printf("      pixels changed 1.2 s after letting go of Z: %d alone, %d with Tab down, %d after letting go of Tab\n", a, b, c);
        check(b > 20 && a < b / 4 && c < b / 4, "Tab holds the notes like a sustain pedal and lets them go with it");
        key(panel, 0x50, true, true); key(panel, 0x50, false, true); Sleep(300); const DWORD softer = setting(L"App velocity"); key(panel, 0x48, true, true); key(panel, 0x48, false, true); key(panel, 0x48, true, true); key(panel, 0x48, false, true); Sleep(300);
        printf("      velocity %lu after Down, %lu after Up twice\n", softer, setting(L"App velocity")); check(softer == 80 && setting(L"App velocity") == 120, "Down and Up play softer and harder, and the app keeps the choice");
        forget(L"App velocity");
    }

    { // the keyboard under the window: a click plays, the button hides it and brings it back, the tempo box follows the mouse
        const auto still = picture(w); PostMessageW(panel, WM_LBUTTONDOWN, MK_LBUTTON, at(scale, 593, H + 70)); Sleep(700); const auto held = picture(w);
        PostMessageW(panel, WM_LBUTTONUP, 0, at(scale, 593, H + 70)); Sleep(4000); const auto gone = picture(w); const int on = differ(still, held), off = differ(still, gone);
        printf("      pixels changed while a key was held with the mouse: %d, after letting go: %d\n", on, off); check(on > 200 && off < on / 4, "a click on a key plays it: the key lights up and the meter moves, and both settle");
        click(panel, scale, 1060, H - 14); Sleep(800); RECT a; GetClientRect(w, &a); click(panel, scale, 1060, H - 14); Sleep(800); RECT b; GetClientRect(w, &b);
        printf("      height with the keyboard hidden %ld, shown again %ld\n", a.bottom, b.bottom); check(std::abs(a.bottom - H * scale) < 1.5 && b.bottom == c.bottom, "the Keyboard button hides the keyboard and brings it back");
        const DWORD t0 = tempoSetting() ? tempoSetting() : 1200; PostMessageW(panel, WM_LBUTTONDOWN, MK_LBUTTON, at(scale, 1066, H + 43)); PostMessageW(panel, WM_MOUSEMOVE, MK_LBUTTON, at(scale, 1066, H + 33)); PostMessageW(panel, WM_MOUSEMOVE, MK_LBUTTON, at(scale, 1066, H + 23));
        PostMessageW(panel, WM_LBUTTONUP, 0, at(scale, 1066, H + 23)); Sleep(500); printf("      tempo %.1f after dragging up 20 pixels\n", tempoSetting() / 10.); check(tempoSetting() == t0 + 100, "dragging the tempo box up raises the tempo");
        SetForegroundWindow(w); PostMessageW(panel, WM_LBUTTONDOWN, MK_LBUTTON, at(scale, 1066, H + 43)); PostMessageW(panel, WM_LBUTTONUP, 0, at(scale, 1066, H + 43)); PostMessageW(panel, WM_LBUTTONDBLCLK, MK_LBUTTON, at(scale, 1066, H + 43)); PostMessageW(panel, WM_LBUTTONUP, 0, at(scale, 1066, H + 43)); Sleep(600);
        for (WORD k : {(WORD)VK_BACK, (WORD)VK_BACK, (WORD)VK_BACK, (WORD)VK_BACK, (WORD)VK_BACK, (WORD)'9', (WORD)'6', (WORD)VK_RETURN}) press(k); Sleep(300);
        printf("      tempo %.1f after typing 96\n", tempoSetting() / 10.); check(tempoSetting() == 960, "a double-click on it takes a typed tempo");
    }

    { // the Axechops page leaves the computer keyboard to playing: its search box has it only after a click into it (1.17). A real key, so that it goes wherever the keys go now; the keyboard strip shows what sounds
        auto real = [](WORD scan, bool down) { INPUT i{}; i.type = INPUT_KEYBOARD; i.ki.wScan = scan; i.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP); SendInput(1, &i, sizeof i); };
        auto strip = [&] { const auto all = picture(w); return std::vector<uint32_t>(all.begin() + (size_t)(H * scale + 2) * c.right, all.end()); };
        SetForegroundWindow(w); click(panel, scale, 845, 36); Sleep(500); click(panel, scale, 558, 118); Sleep(1500); const auto still = strip(); int most = 0; real(0x2C, true); for (int i = 0; i < 8; ++i) { Sleep(200); most = std::max(most, differ(still, strip())); }
        real(0x2C, false); Sleep(3000); const int off = differ(still, strip()); printf("      Axechops page: %d pixels of the keyboard changed while Z was held, %d after\n", most, off); check(most > 200 && off < most / 4, "on the Axechops page a key of the computer keyboard plays the phrase at once");
        click(panel, scale, 184, 114); Sleep(500);
    }

    click(panel, scale, 526, 36); Sleep(1500); // the next preset
    SetForegroundWindow(w); click(panel, scale, 1070, 36); Sleep(1500); for (int i = 0; i < 4; ++i) press(VK_DOWN); press(VK_RETURN); Sleep(500); // Settings > Tempo
    for (WORD k : {(WORD)'1', (WORD)'3', (WORD)'2', (WORD)VK_RETURN}) press(k); Sleep(500);
    printf("      tempo kept as %.1f BPM\n", tempoSetting() / 10.); check(tempoSetting() == 1320, "Settings > Tempo takes a typed tempo");
    forget(L"App tempo");
    PostMessageW(w, WM_CLOSE, 0, 0); const bool closed = WaitForSingleObject(app.hProcess, 10000) == WAIT_OBJECT_0;
    const std::string name = savedName(); printf("      kept: \"%s\"\n", name.c_str());
    check(closed && !name.empty() && name != "Init", "it closes and keeps the sound you were playing");

    app = start(); w = find(15000); Sleep(2500); if (w) PostMessageW(w, WM_CLOSE, 0, 0); PROCESS_INFORMATION soon = start(); // closed, and started again in the same moment
    const bool went = WaitForSingleObject(app.hProcess, 10000) == WAIT_OBJECT_0; HWND fresh = nullptr; for (int t = 0; t < 10000 && !fresh; t += 100) { Sleep(100); if (HWND x = FindWindowW(L"TapparSAWApp", nullptr)) { DWORD p2 = 0; GetWindowThreadProcessId(x, &p2); if (p2 == soon.dwProcessId && IsWindowVisible(x)) fresh = x; } }
    check(went && fresh, "closed and started again at once, it opens again"); Sleep(1500); if (fresh) PostMessageW(fresh, WM_CLOSE, 0, 0); WaitForSingleObject(soon.hProcess, 10000);

    app = start(); w = find(15000); Sleep(1500); const std::string again2 = savedName();
    if (w) PostMessageW(w, WM_CLOSE, 0, 0); WaitForSingleObject(app.hProcess, 10000);
    check(w && savedName() == name && again2 == name, "and opens with it next time");
    return bad;
}
