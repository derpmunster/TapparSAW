// Starts the standalone app as a user would and checks it from outside: one window of the panel's size, sound from
// the computer keyboard (the pad lights up and the meter moves), Left and Right for the bank, Down for the next kit, a groove on Space, one copy at a time, and the kit
// kept when it closes. Windows only; niilbongo/dev-test.sh app runs it under Wine. Exit code = number of failed checks.
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int bad = 0;
static void check(bool c, const char* s) { printf("%s  %s\n", c ? "PASS" : "FAIL", s); if (!c) ++bad; }
static PROCESS_INFORMATION start() { STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; wchar_t cmd[] = L"NiilBongo.exe"; CreateProcessW(nullptr, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi); return pi; }
static HWND find(int ms) { for (int t = 0; t < ms; t += 100) { if (HWND w = FindWindowW(L"NiilBongoApp", nullptr)) return w; Sleep(100); } return nullptr; }
static int count() { int n = 0; EnumWindows([](HWND w, LPARAM p) { wchar_t c[32]; GetClassNameW(w, c, 32); if (!lstrcmpW(c, L"NiilBongoApp")) ++*(int*)p; return TRUE; }, (LPARAM)&n); return n; }
static std::vector<uint32_t> picture(HWND w) { // what the window shows now
    RECT r; GetClientRect(w, &r); const int W = r.right, H = r.bottom; HDC dc = GetDC(w), mem = CreateCompatibleDC(dc);
    BITMAPINFO bi{}; bi.bmiHeader = {sizeof bi.bmiHeader, W, -H, 1, 32, BI_RGB}; void* bits; HBITMAP b = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ old = SelectObject(mem, b); BitBlt(mem, 0, 0, W, H, dc, 0, 0, SRCCOPY); std::vector<uint32_t> px((uint32_t*)bits, (uint32_t*)bits + W * H);
    SelectObject(mem, old); DeleteObject(b); DeleteDC(mem); ReleaseDC(w, dc); return px;
}
static int differ(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b) { int n = 0; for (size_t i = 0; i < a.size() && i < b.size(); ++i) n += a[i] != b[i]; return n; }
static std::wstring stateFile() { wchar_t p[MAX_PATH]; GetEnvironmentVariableW(L"APPDATA", p, MAX_PATH); return std::wstring(p) + L"\\NiilBongo\\Standalone.state"; }
static std::vector<char> saved() { std::vector<char> d; if (FILE* f = _wfopen(stateFile().c_str(), L"rb")) { char b[4096]; size_t n; while ((n = fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); fclose(f); } return d; }
static void key(HWND panel, int code, bool down) { PostMessageW(panel, down ? WM_KEYDOWN : WM_KEYUP, 0, (LPARAM)(code << 16 | 1 | (down ? 0 : 3u << 30))); }
static void arrow(HWND panel, int vk, int code) { for (int up = 0; up < 2; ++up) PostMessageW(panel, up ? WM_KEYUP : WM_KEYDOWN, vk, (LPARAM)(code << 16 | 1 | 1 << 24 | (up ? 3u << 30 : 0))); } // an arrow key: extended
static void keep(HWND w, const char* file) { // the window as a picture, to look at
    RECT r; GetClientRect(w, &r); const auto px = picture(w); BITMAPFILEHEADER fh{0x4D42}; BITMAPINFOHEADER ih{sizeof ih, r.right, -r.bottom, 1, 32, BI_RGB};
    fh.bfOffBits = sizeof fh + sizeof ih; fh.bfSize = fh.bfOffBits + (DWORD)px.size() * 4;
    if (FILE* f = fopen(file, "wb")) { fwrite(&fh, sizeof fh, 1, f); fwrite(&ih, sizeof ih, 1, f); fwrite(px.data(), 4, px.size(), f); fclose(f); }
}
static void click(HWND panel, double scale, int x, int y) { const LPARAM at = MAKELPARAM((int)(x * scale), (int)(y * scale)); PostMessageW(panel, WM_LBUTTONDOWN, MK_LBUTTON, at); PostMessageW(panel, WM_LBUTTONUP, 0, at); }

int main() {
    DeleteFileW(stateFile().c_str()); // as on a new computer
    DWORD was = 0, size = sizeof was; const bool had = !RegGetValueW(HKEY_CURRENT_USER, L"Software\\NiilBongo", L"Scale", RRF_RT_REG_DWORD, nullptr, &was, &size);
    DWORD hundred = 100; RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\NiilBongo", L"Scale", REG_DWORD, &hundred, 4); // all of it on the test screen
    struct Back { bool had; DWORD was; ~Back() { if (had) RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\NiilBongo", L"Scale", REG_DWORD, &was, 4); } } back{had, was};
    PROCESS_INFORMATION app = start(); HWND w = find(15000);
    check(w != nullptr, "the app opens its window"); if (!w) return bad;
    Sleep(3000);
    wchar_t title[200]; GetWindowTextW(w, title, 200); printf("      title: %ls\n", title);
    check(!lstrcmpW(title, L"NiilBongo"), "and plays: the title shows no problem with the audio output");
    HWND panel = GetWindow(w, GW_CHILD); RECT c, p{}; GetClientRect(w, &c); if (panel) GetClientRect(panel, &p);
    printf("      window %ldx%ld, panel %ldx%ld\n", c.right, c.bottom, p.right, p.bottom); const double scale = c.right / 1040.;
    check(panel && c.right == p.right && c.bottom == p.bottom && std::abs(c.bottom - 708 * scale) < 1.5, "the window is the panel, at its own shape");

    PROCESS_INFORMATION again = start(); const bool quit = WaitForSingleObject(again.hProcess, 10000) == WAIT_OBJECT_0;
    check(quit && count() == 1, "a second start brings the open window forward instead of opening another");

    SetForegroundWindow(w); SetFocus(panel); Sleep(500);
    const auto quiet = picture(w); key(panel, 0x2C, true); Sleep(120); const auto hit = picture(w); key(panel, 0x2C, false); Sleep(3000); const auto after = picture(w);
    const int moved = differ(quiet, hit), left = differ(quiet, after); printf("      pixels changed right after key Z: %d, three seconds later: %d\n", moved, left);
    check(moved > 200 && left < moved / 4, "key Z plays the first pad: it lights up and the meter moves, and both settle");

    // 1.0.15: Alt pressed and let go alone. Windows then waited for the letter of a menu and swallowed the next key, and with it the next note. (Wine does not wait: only on a real Windows does this fail without the line for SC_KEYMENU in Standalone.cpp)
    PostMessageW(panel, WM_SYSKEYDOWN, VK_MENU, 0x38 << 16 | 1 | 1 << 29); PostMessageW(panel, WM_SYSKEYUP, VK_MENU, (LPARAM)(0x38 << 16 | 1 | 3u << 30)); Sleep(400);
    const auto still = picture(w); key(panel, 0x2C, true); Sleep(120); const int lit = differ(still, picture(w)); key(panel, 0x2C, false); Sleep(3000); printf("      pixels changed by Z after the Alt key: %d\n", lit); check(lit > 200, "a note right after the Alt key plays");

    key(panel, 0x39, true); key(panel, 0x39, false); Sleep(1500); const auto g1 = picture(w); Sleep(400); const auto g2 = picture(w);
    key(panel, 0x39, true); key(panel, 0x39, false); Sleep(5000); const auto g3 = picture(w); Sleep(400); const auto g4 = picture(w);
    printf("      pixels changing while the groove plays: %d, after Space again: %d\n", differ(g1, g2), differ(g3, g4));
    check(differ(g1, g2) > 200 && differ(g3, g4) < 20, "Space starts the kit's groove and stops it");

    keep(w, "nbapp_keys.bmp");
    // 1.0.10: Right shows bank B, and Z then plays B1, not A1; Down is the next kit
    const auto bankA = picture(w); arrow(panel, VK_RIGHT, 0x4D); Sleep(800); const auto bankB = picture(w);
    key(panel, 0x2C, true); Sleep(120); const auto hitB = picture(w); key(panel, 0x2C, false); Sleep(3000);
    printf("      pixels changed by Right: %d, by Z on bank B: %d\n", differ(bankA, bankB), differ(bankB, hitB));
    check(differ(bankA, bankB) > 2000 && differ(bankB, hitB) > 200, "Right shows bank B and the keys play its pads");
    arrow(panel, VK_LEFT, 0x4B); Sleep(800); check(differ(bankA, picture(w)) < 200, "Left goes back to bank A");
    arrow(panel, VK_DOWN, 0x50); Sleep(1500); // the next kit
    PostMessageW(w, WM_CLOSE, 0, 0); const bool closed = WaitForSingleObject(app.hProcess, 10000) == WAIT_OBJECT_0;
    const auto d = saved(); const std::string name = d.size() > 48 ? std::string(d.data() + 16, strnlen(d.data() + 16, 32)) : ""; printf("      kept: \"%s\"\n", name.c_str());
    check(closed && d.size() > 48 && !memcmp(d.data(), "NBGO", 4) && name == "Techno", "it closes and keeps the kit you were playing");
    app = start(); w = find(15000); Sleep(1500); check(w != nullptr, "and opens again with it");
    if (w) PostMessageW(w, WM_CLOSE, 0, 0); Sleep(100); PROCESS_INFORMATION next = start(); WaitForSingleObject(app.hProcess, 10000); // 1.0.15
    check(WaitForSingleObject(next.hProcess, 4000) == WAIT_TIMEOUT && count() == 1, "closed and started again at once, it opens too"); if ((w = find(1000))) PostMessageW(w, WM_CLOSE, 0, 0); WaitForSingleObject(next.hProcess, 10000);
    printf("%d failed\n", bad); return bad;
}
