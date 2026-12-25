// For the tests that open windows on Windows: a message is pressed away as a person would do it, and a test that stands still says what it waits
// for, since nobody can look at the screen of GitHub's machines.
#pragma once
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <string>
#include <thread>

// The only button of a message has the number of "OK" under Wine, and that of "Cancel" on a real Windows: there a command with OK's number does nothing.
inline void pressOnly(HWND message) { if (const HWND b = FindWindowExW(message, nullptr, L"Button", nullptr)) PostMessageW(message, WM_COMMAND, MAKEWPARAM(GetDlgCtrlID(b), BN_CLICKED), (LPARAM)b); }

class Stuck {
public:
    // Ends the program when alive() has not been called for so long.
    explicit Stuck(int seconds) : last(GetTickCount()) { std::thread([this, seconds] { while (GetTickCount() - last < seconds * 1000u) Sleep(250); tell(seconds); TerminateProcess(GetCurrentProcess(), 1); }).detach(); }
    void alive() { last = GetTickCount(); }

private:
    static std::string plain(const wchar_t* s) { std::string o; for (; *s; ++s) o += *s < 32 ? ' ' : *s < 127 ? (char)*s : '?'; return o; }
    static std::string text(HWND h) { wchar_t t[200] = L""; DWORD_PTR n = 0; SendMessageTimeoutW(h, WM_GETTEXT, 200, (LPARAM)t, SMTO_ABORTIFHUNG, 1000, &n); return plain(t); }
    static BOOL CALLBACK part(HWND h, LPARAM) { wchar_t c[80] = L""; GetClassNameW(h, c, 80); if (IsWindowVisible(h)) std::printf("          %s \"%s\"\n", plain(c).c_str(), text(h).c_str()); return TRUE; }
    static BOOL CALLBACK window(HWND h, LPARAM) {
        DWORD of = 0; GetWindowThreadProcessId(h, &of); if (of != GetCurrentProcessId() || !IsWindowVisible(h)) return TRUE;
        wchar_t c[80] = L""; GetClassNameW(h, c, 80); std::printf("      %s \"%s\"%s\n", plain(c).c_str(), text(h).c_str(), h == GetForegroundWindow() ? ", in front" : ""); EnumChildWindows(h, part, 0); return TRUE;
    }
    static void tell(int seconds) {
        std::printf("FAIL  nothing has gone on for %d s. The windows that are open:\n", seconds); EnumWindows(window, 0);
        for (HWND h = nullptr; (h = FindWindowExW(nullptr, h, L"#32768", nullptr));) { DWORD_PTR menu = 0; SendMessageTimeoutW(h, 0x01E1 /* MN_GETHMENU */, 0, 0, SMTO_ABORTIFHUNG, 1000, &menu); if (!IsWindowVisible(h) || !menu) continue;
            std::printf("      a menu:"); for (int i = 0, n = GetMenuItemCount((HMENU)menu); i < n; ++i) { wchar_t t[120] = L""; GetMenuStringW((HMENU)menu, i, t, 120, MF_BYPOSITION); std::printf(" [%s]%s", plain(t).c_str(), GetMenuState((HMENU)menu, i, MF_BYPOSITION) & MF_HILITE ? "*" : ""); } std::printf("\n"); }
        std::fflush(stdout);
    }
    std::atomic<DWORD> last;
};
