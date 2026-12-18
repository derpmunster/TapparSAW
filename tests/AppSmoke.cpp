// Starts the standalone app as a user would and checks it from outside: one window of the panel's size, sound
// from the computer keyboard (the output meter moves), one copy at a time, and the sound kept when it closes.
// Windows only; dev/apptest.sh runs it under Wine. Exit code = number of failed checks.
#include <windows.h>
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
static void key(HWND panel, int code, bool down) { PostMessageW(panel, down ? WM_KEYDOWN : WM_KEYUP, 0, (LPARAM)(code << 16 | 1 | (down ? 0 : 3u << 30))); }
static void press(WORD k) { INPUT i[2] = {}; i[0].type = i[1].type = INPUT_KEYBOARD; i[0].ki.wVk = i[1].ki.wVk = k; i[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, i, sizeof(INPUT)); Sleep(250); }
static DWORD tempoSetting() { DWORD v = 0, size = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"App tempo", RRF_RT_REG_DWORD, nullptr, &v, &size); return v; }
static void click(HWND panel, double scale, int x, int y) { const LPARAM at = MAKELPARAM((int)(x * scale), (int)(y * scale)); PostMessageW(panel, WM_LBUTTONDOWN, MK_LBUTTON, at); PostMessageW(panel, WM_LBUTTONUP, 0, at); }

int main() {
    DeleteFileW(stateFile().c_str());
    DWORD was = 0, size = sizeof was; const bool had = !RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", RRF_RT_REG_DWORD, nullptr, &was, &size);
    DWORD hundred = 100; RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", REG_DWORD, &hundred, 4); // all of it on the test screen
    struct Back { bool had; DWORD was; ~Back() { if (had) RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", L"Scale", REG_DWORD, &was, 4); } } back{had, was};
    PROCESS_INFORMATION app = start(); HWND w = find(15000);
    check(w != nullptr, "the app opens its window"); if (!w) return bad;
    Sleep(3000);
    wchar_t title[200]; GetWindowTextW(w, title, 200); printf("      title: %ls\n", title);
    check(!lstrcmpW(title, L"TapparSAW"), "and plays: the title shows no problem with the audio output");
    HWND panel = FindWindowExW(w, nullptr, L"TapparSAWPanel", nullptr); RECT c, p; GetClientRect(w, &c); if (panel) GetClientRect(panel, &p);
    printf("      window %ldx%ld, panel %ldx%ld\n", c.right, c.bottom, panel ? p.right : 0, panel ? p.bottom : 0);
    check(panel && c.right == p.right && c.bottom == p.bottom && c.right * 3 == c.bottom * 5, "the window is the panel, at its own shape");
    const double scale = c.right / 1120.;

    PROCESS_INFORMATION again = start(); const bool quit = WaitForSingleObject(again.hProcess, 10000) == WAIT_OBJECT_0;
    check(quit && count() == 1, "a second start brings the open window forward instead of opening another");

    SetForegroundWindow(w); SetFocus(panel); Sleep(500);
    const auto quiet = picture(w); key(panel, 0x1E, true); key(panel, 0x14, true); Sleep(700); const auto playing = picture(w);
    key(panel, 0x1E, false); key(panel, 0x14, false); Sleep(4000); const auto after = picture(w);
    const int moved = differ(quiet, playing), left = differ(quiet, after); printf("      pixels changed while keys were held: %d, after letting go: %d\n", moved, left);
    check(moved > 20 && left < moved / 4, "keys A and T play notes: the output meter moves, and settles when they are let go");

    click(panel, scale, 526, 36); Sleep(1500); // the next preset
    SetForegroundWindow(w); click(panel, scale, 1070, 36); Sleep(1500); for (int i = 0; i < 4; ++i) press(VK_DOWN); press(VK_RETURN); Sleep(500); // Settings > Tempo
    for (WORD k : {(WORD)'1', (WORD)'3', (WORD)'2', (WORD)VK_RETURN}) press(k); Sleep(500);
    printf("      tempo kept as %.1f BPM\n", tempoSetting() / 10.); check(tempoSetting() == 1320, "Settings > Tempo takes a typed tempo");
    { HKEY k; if (!RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\TapparSAW", 0, KEY_SET_VALUE, &k)) { RegDeleteValueW(k, L"App tempo"); RegCloseKey(k); } }
    PostMessageW(w, WM_CLOSE, 0, 0); const bool closed = WaitForSingleObject(app.hProcess, 10000) == WAIT_OBJECT_0;
    const std::string name = savedName(); printf("      kept: \"%s\"\n", name.c_str());
    check(closed && !name.empty() && name != "Init", "it closes and keeps the sound you were playing");

    app = start(); w = find(15000); Sleep(1500); const std::string again2 = savedName();
    if (w) PostMessageW(w, WM_CLOSE, 0, 0); WaitForSingleObject(app.hProcess, 10000);
    check(w && savedName() == name && again2 == name, "and opens with it next time");
    return bad;
}
