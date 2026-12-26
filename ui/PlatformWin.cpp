#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <mmsystem.h>
#include <objidl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <algorithm>
#include <cstring>
#include <cwchar>
#include <map>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#include "Platform.h"
#include "Fonts.h"

static HINSTANCE gInst;
static const wchar_t* kClass = L"TapparSAWPanel";
static std::wstring w16(const std::string& s) { std::wstring r(s.size() + 1, 0); const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &r[0], (int)r.size()); r.resize(n > 0 ? n - 1 : 0); return r; }
static std::string u8(const std::wstring& s) { std::string r(s.size() * 3 + 1, 0); const int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, &r[0], (int)r.size(), nullptr, nullptr); r.resize(n > 0 ? n - 1 : 0); return r; }

// GDI+ stays up once a window has been opened. Shutting it down with the window frees objects that
// gdiplus.h caches for the whole process, and the next window then crashes on them.
static void startGdiplus() {
    static const bool once = [] {
        ULONG_PTR token; Gdiplus::GdiplusStartupInput in; Gdiplus::GdiplusStartup(&token, &in, nullptr);
        HMODULE keep; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, L"gdiplus.dll", &keep); // its thread must outlive us
        DWORD n = 0; AddFontMemResourceEx((void*)kFontMedium, (DWORD)kFontMediumSize, nullptr, &n); // the typing boxes are the system's own and draw with GDI, which finds the font by its name
        return true;
    }();
    (void)once;
}

class WinPanel : public PanelWindow {
public:
    WinPanel(HWND parent, int w, int h, PanelEvents& e) : ev(e) {
        startGdiplus();
        hwnd = CreateWindowExW(WS_EX_ACCEPTFILES, kClass, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, w, h, parent, nullptr, gInst, this);
        SetTimer(hwnd, 1, 33, nullptr);
    }
    ~WinPanel() override { *life = false; if (asking == Menu) EndMenu(); SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0); DestroyWindow(hwnd); if (searchFont) DeleteObject(searchFont); if (fieldBrush) DeleteObject(fieldBrush); dropCanvas(); }
    void* native() const override { return hwnd; }
    void redraw() override { InvalidateRect(hwnd, nullptr, FALSE); }
    void redrawArea(const Area& a) override { RECT r{a.x, a.y, a.x + a.w, a.y + a.h}; InvalidateRect(hwnd, &r, FALSE); }
    void capture(bool on) override { if (on) SetCapture(hwnd); else if (GetCapture() == hwnd) ReleaseCapture(); }
    void cursor(Cursor c) override { SetCursor(LoadCursor(nullptr, c == Hand ? IDC_HAND : c == Cross ? IDC_CROSS : c == Sides ? IDC_SIZEWE : c == Move ? IDC_SIZEALL : c == Corner ? IDC_SIZENWSE : IDC_ARROW)); }
    void resize(int w, int h) override { SetWindowPos(hwnd, nullptr, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER); }
    int popup(const std::vector<MenuItem>& items, int x, int y) override {
        HMENU m = build(items); POINT p{x, y}; ClientToScreen(hwnd, &p);
        return wait(Menu, [&] { const int r = TrackPopupMenu(m, TPM_RETURNCMD, p.x, p.y, 0, hwnd, nullptr); DestroyMenu(m); return r; });
    }
    void fieldColours(uint32_t words, uint32_t ground) override { auto bgr = [](uint32_t c) { return RGB(c >> 16 & 255, c >> 8 & 255, c & 255); }; fieldWords = bgr(words); fieldGround = bgr(ground); if (fieldBrush) DeleteObject(fieldBrush); fieldBrush = CreateSolidBrush(fieldGround); for (HWND e : {box, search}) if (e) InvalidateRect(e, nullptr, TRUE); }
    void typeStart(const std::wstring& text, int x, int y, int w, int h) override {
        typeEnd(); box = CreateWindowExW(0, L"EDIT", text.c_str(), WS_CHILD | WS_VISIBLE | (fieldBrush ? 0 : WS_BORDER) | ES_CENTER | ES_AUTOHSCROLL, x, y, w, h, hwnd, nullptr, gInst, nullptr);
        SetPropW(box, L"old", (HANDLE)SetWindowLongPtrW(box, GWLP_WNDPROC, (LONG_PTR)boxProc));
        font = CreateFontW(-h * 13 / 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, L"IBM Plex Sans Condensed Medium"); SendMessageW(box, WM_SETFONT, (WPARAM)font, 0); oneLine(box, font, x, y, w, h); SendMessageW(box, EM_SETSEL, 0, -1); SetFocus(box);
    }
    void oneLine(HWND e, HFONT f, int x, int y, int w, int h) { // an edit box writes at its top: so it is one line high, in the middle of the panel's own field
        if (!fieldBrush) return; HDC dc = GetDC(e); HGDIOBJ was = SelectObject(dc, f); TEXTMETRICW t; GetTextMetricsW(dc, &t); SelectObject(dc, was); ReleaseDC(e, dc); const int line = std::min((int)t.tmHeight, h); SetWindowPos(e, nullptr, x, y + (h - line) / 2, w, line, SWP_NOZORDER | SWP_NOACTIVATE);
    }
    std::wstring typeEnd() override { if (!box) return L""; HWND w = box; box = nullptr; wchar_t t[64]; GetWindowTextW(w, t, 64); giveBack(w); DestroyWindow(w); DeleteObject(font); return t; }
    void searchStart(const std::wstring& text, int x, int y, int w, int h, const std::wstring& words) override {
        searchEnd(); cue = words; bare = text.empty(); search = CreateWindowExW(0, L"EDIT", text.c_str(), WS_CHILD | WS_VISIBLE | (fieldBrush ? 0 : WS_BORDER) | ES_LEFT | ES_AUTOHSCROLL, x, y, w, h, hwnd, nullptr, gInst, nullptr);
        SetPropW(search, L"old", (HANDLE)SetWindowLongPtrW(search, GWLP_WNDPROC, (LONG_PTR)searchProc));
        searchFont = CreateFontW(-h * 13 / 22, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, L"IBM Plex Sans Condensed Medium"); SendMessageW(search, WM_SETFONT, (WPARAM)searchFont, 0);
        oneLine(search, searchFont, x, y, w, h); SendMessageW(search, EM_SETSEL, 0, -1);
    }
    // The words in the empty box are written here. Windows has a message for them, EM_SETCUEBANNER, but only in a program whose manifest asks for the newer controls, and a plugin lives in whatever program there is: until 1.16 such a host showed an empty box.
    void showCue() {
        if (cue.empty() || GetWindowTextLengthW(search)) return;
        const bool caret = HideCaret(search); HDC dc = GetDC(search); HGDIOBJ was = SelectObject(dc, searchFont); SetBkMode(dc, TRANSPARENT); auto faint = [&](int k) { return ((fieldWords >> k & 255) * 3 + (fieldGround >> k & 255) * 2) / 5; };
        SetTextColor(dc, fieldBrush ? RGB(faint(0), faint(8), faint(16)) : GetSysColor(COLOR_GRAYTEXT)); RECT r; GetClientRect(search, &r); r.left += LOWORD(SendMessageW(search, EM_GETMARGINS, 0, 0)); DrawTextW(dc, cue.c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, was); ReleaseDC(search, dc); if (caret) ShowCaret(search);
    }
    void searched() { const bool now = !GetWindowTextLengthW(search); if (now != bare && !cue.empty()) InvalidateRect(search, nullptr, TRUE); bare = now; } // the first letter takes them away, the last one brings them back
    std::wstring searchText() const override { if (!search) return L""; wchar_t t[80]; GetWindowTextW(search, t, 80); return t; }
    void searchBlur() override { if (search) giveBack(search); }
    void searchEnd() override { if (!search) return; giveBack(search); DestroyWindow(search); search = nullptr; DeleteObject(searchFont); searchFont = nullptr; }
    std::string askOpen(const std::vector<std::string>& ext) override {
        std::wstring pat, filter; for (auto& e : ext) pat += (pat.empty() ? L"*." : L";*.") + w16(e);
        filter = pat; filter.push_back(0); filter += pat; filter.push_back(0); filter.push_back(0);
        wchar_t file[1024] = L""; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = hwnd; o.lpstrFile = file; o.nMaxFile = 1024; o.lpstrFilter = filter.c_str(); o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
        return wait(Question, [&] { return GetOpenFileNameW(&o) ? u8(file) : std::string(); });
    }
    std::string askSave(const std::string& folder, const std::string& name, const std::string& extension) override {
        const std::wstring dir = w16(folder), ext = w16(extension); std::wstring filter = L"*." + ext; filter.push_back(0); filter += L"*." + ext; filter.push_back(0); filter.push_back(0);
        wchar_t file[1024]; lstrcpynW(file, w16(name).c_str(), 1024); OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = hwnd; o.lpstrFile = file; o.nMaxFile = 1024; o.lpstrInitialDir = dir.c_str(); o.lpstrFilter = filter.c_str(); o.lpstrDefExt = ext.c_str(); o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST;
        return wait(Question, [&] { return GetSaveFileNameW(&o) ? u8(file) : std::string(); });
    }
    void message(const wchar_t* t) override { wait(Question, [&] { return MessageBoxW(hwnd, t, L"TapparSAW", MB_OK); }); }

    static LRESULT CALLBACK proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
        if (m == WM_NCCREATE) { auto* self = (WinPanel*)((CREATESTRUCTW*)lp)->lpCreateParams; self->hwnd = w; SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)self); }
        auto* p = (WinPanel*)GetWindowLongPtrW(w, GWLP_USERDATA);
        try { return p ? p->handle(m, wp, lp) : DefWindowProcW(w, m, wp, lp); } catch (const PanelGone&) { return 0; }
        catch (...) { if (m == WM_PAINT) ValidateRect(w, nullptr); return 0; } // a mistake in our window must not end the program it is in
    }

private:
    // While one of these is open Windows goes on handing out messages, so the host may close the window, and delete this object, before the answer comes.
    enum Asking { Nothing, Menu, Question }; Asking asking = Nothing; std::shared_ptr<bool> life = std::make_shared<bool>(true);
    template <class Ask> auto wait(Asking what, Ask ask) -> decltype(ask()) { const auto here = life; const Asking before = asking; asking = what; auto r = ask(); if (!*here) throw PanelGone(); asking = before; return r; }
    LRESULT handle(UINT m, WPARAM wp, LPARAM lp) {
        const float x = (float)GET_X_LPARAM(lp), y = (float)GET_Y_LPARAM(lp); const bool shift = wp & MK_SHIFT, ctrl = wp & MK_CONTROL;
        switch (m) {
            case WM_PAINT: {
                // The picture lives in a DIB that GDI+ draws into and GDI copies to the screen: only what changed is drawn, only that and what is uncovered is copied.
                // It is brought up to date before BeginPaint: afterwards Windows lets nothing through that was not asked for, and some things are only found to have changed in here (1.17; such a part could stay as it was on the screen).
                for (int round = 0; round < 2; ++round) { // twice when the window has followed another one's size in here. Its old picture must last until then: something still draws into it (1.17)
                    RECT r; GetClientRect(hwnd, &r); const bool fresh = !canvas || cw != r.right || ch != r.bottom; if (r.right <= 0 || r.bottom <= 0 || (round && !fresh)) break;
                    if (fresh) { HDC own = GetDC(hwnd); makeCanvas(own, r.right, r.bottom); ReleaseDC(hwnd, own); if (!canvas) break; }
                    Gdiplus::Graphics g(canvas.get()); for (const Area& a : ev.onPaint(g, fresh)) redrawArea(a);
                }
                PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps); if (canvas) BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top, mem, ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
                EndPaint(hwnd, &ps); return 0;
            }
            case WM_ERASEBKGND: return 1;
            case WM_COMMAND: if (search && (HWND)lp == search && HIWORD(wp) == EN_CHANGE) searched(); break;
            case WM_CTLCOLOREDIT: if (!fieldBrush) break; SetTextColor((HDC)wp, fieldWords); SetBkColor((HDC)wp, fieldGround); return (LRESULT)fieldBrush;
            case WM_TIMER: if (!canvas) RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN); ev.onTimer(); return 0;
            case WM_APP: if ((HWND)lp == box) ev.onTyped(wp != 0); return 0; // a box that is gone already has its answer
            case WM_APP + 1: if ((HWND)lp == search) ev.onKey((int)wp); return 0;
            case WM_KEYDOWN: case WM_KEYUP: // the arrows go through the Presets list (1.11). The rest is the host's, where it hands its keys to this window; it makes the letters of them itself, so WM_CHAR stays here (1.17)
                if (!ev.onKey(m == WM_KEYDOWN ? keyOf(wp) : 0)) if (HWND p = GetParent(hwnd)) PostMessageW(p, m, wp, lp);
                break;
            case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: if (GetKeyState(VK_MENU) < 0 && ev.onReset(x, y)) break; // Windows sees it too, or letting go of Alt would open the menu
                ev.onDown(x, y, shift, ctrl, m == WM_LBUTTONDBLCLK); return 0;
            case WM_MBUTTONDOWN: ev.onReset(x, y); return 0;
            case WM_MOUSEMOVE: if (!tracking) { TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, hwnd, 0}; TrackMouseEvent(&t); tracking = true; } ev.onMove(x, y, shift || ctrl); return 0;
            case WM_LBUTTONUP: case WM_CAPTURECHANGED: ev.onUp(m == WM_CAPTURECHANGED); return 0;
            case WM_MOUSELEAVE: tracking = false; ev.onLeave(); return 0;
            case WM_RBUTTONDOWN: ev.onRight(x, y); return 0;
            case WM_MOUSEWHEEL: { POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)}; ScreenToClient(hwnd, &p); ev.onWheel((float)p.x, (float)p.y, GET_WHEEL_DELTA_WPARAM(wp) / 120.f, GET_KEYSTATE_WPARAM(wp) & (MK_SHIFT | MK_CONTROL)); return 0; }
            case WM_DROPFILES: { wchar_t f[1024]; const bool one = DragQueryFileW((HDROP)wp, 0, f, 1024) != 0; DragFinish((HDROP)wp); if (one) ev.onDrop(u8(f)); return 0; }
        }
        return DefWindowProcW(hwnd, m, wp, lp);
    }
    static HBITMAP square(uint32_t c) { // one of each color, kept: a menu does not free its pictures
        static std::map<uint32_t, HBITMAP> made; HBITMAP& b = made[c]; if (b) return b; const int n = GetSystemMetrics(SM_CXMENUCHECK) * 3 / 4; BITMAPINFO i{}; i.bmiHeader.biSize = sizeof i.bmiHeader; i.bmiHeader.biWidth = i.bmiHeader.biHeight = n; i.bmiHeader.biPlanes = 1; i.bmiHeader.biBitCount = 32;
        void* p = nullptr; b = CreateDIBSection(nullptr, &i, DIB_RGB_COLORS, &p, nullptr, 0); if (b) std::fill_n((uint32_t*)p, n * n, 0xFF000000u | c); return b;
    }
    static HMENU build(const std::vector<MenuItem>& items) {
        HMENU m = CreatePopupMenu();
        for (auto& i : items) {
            if (i.separator) { AppendMenuW(m, MF_SEPARATOR, 0, nullptr); continue; }
            const UINT f = MF_STRING | (i.checked ? MF_CHECKED : 0) | (i.grayed ? MF_GRAYED : 0) | (i.newColumn ? MF_MENUBARBREAK : 0);
            std::wstring t; for (wchar_t c : i.text) { t += c; if (c == L'&') t += c; } // shown as written: an & would underline the next letter
            if (i.sub.empty()) AppendMenuW(m, f, i.id, t.c_str()); else AppendMenuW(m, f | MF_POPUP, (UINT_PTR)build(i.sub), t.c_str());
            if (HBITMAP b = i.tint ? square(i.tint) : nullptr) { MENUITEMINFOW q{}; q.cbSize = sizeof q; q.fMask = MIIM_BITMAP; q.hbmpItem = b; SetMenuItemInfoW(m, i.id, FALSE, &q); }
        }
        return m;
    }
    static int keyOf(WPARAM k) { return k == VK_UP ? PanelEvents::Up : k == VK_DOWN ? PanelEvents::Down : k == VK_PRIOR ? PanelEvents::PageUp : k == VK_NEXT ? PanelEvents::PageDown : k == VK_RETURN ? PanelEvents::Enter : k == VK_ESCAPE ? PanelEvents::Escape : 0; }
    // Whoever has the keys when a box takes them gets them back: FL Studio's window, or this one in the app. Until 1.16 they fell to this window, and the host's space bar was dead until a click on the host.
    HWND before = nullptr;
    static WinPanel* of(HWND box) { return (WinPanel*)GetWindowLongPtrW(GetParent(box), GWLP_USERDATA); }
    static void took(HWND box, HWND from) { if (auto* p = of(box)) if (from != p->box && from != p->search) p->before = from; }
    void giveBack(HWND from) { for (HWND w : {before, GetParent(hwnd), hwnd}) if (GetFocus() == from && IsWindowVisible(w)) SetFocus(w); } // where a click has taken them elsewhere, they stay there
    static LRESULT CALLBACK searchProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
        auto old = (WNDPROC)GetPropW(w, L"old");
        if (m == WM_GETDLGCODE) return DLGC_WANTALLKEYS;
        if (m == WM_SETFOCUS) took(w, (HWND)wp);
        if (m == WM_KEYDOWN) if (const int k = keyOf(wp)) { PostMessageW(GetParent(w), WM_APP + 1, k, (LPARAM)w); return 0; }
        if (m == WM_CHAR && (wp == '\r' || wp == 27)) return 0;
        if (m == WM_NCDESTROY) RemovePropW(w, L"old");
        const LRESULT r = CallWindowProcW(old, w, m, wp, lp); if (m == WM_PAINT) if (auto* p = of(w); p && p->search == w) p->showCue();
        return r;
    }
    static LRESULT CALLBACK boxProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
        auto old = (WNDPROC)GetPropW(w, L"old");
        if (m == WM_GETDLGCODE) return DLGC_WANTALLKEYS;
        if (m == WM_KEYDOWN && (wp == VK_RETURN || wp == VK_ESCAPE)) { PostMessageW(GetParent(w), WM_APP, wp == VK_RETURN, (LPARAM)w); return 0; }
        if (m == WM_CHAR && (wp == '\r' || wp == 27)) return 0;
        if (m == WM_SETFOCUS) took(w, (HWND)wp);
        if (m == WM_KILLFOCUS) PostMessageW(GetParent(w), WM_APP, 0, (LPARAM)w);
        if (m == WM_NCDESTROY) RemovePropW(w, L"old");
        return CallWindowProcW(old, w, m, wp, lp);
    }
    void makeCanvas(HDC dc, int w, int h) { // none when Windows has no drawing handles left. The timer asks again until it has; until 1.16 such a window stayed empty (1.17)
        dropCanvas(); BITMAPINFO bi{}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = w; bi.bmiHeader.biHeight = -h; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; bi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr; dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); mem = CreateCompatibleDC(dc); if (!dib || !mem) { dropCanvas(); return; } old = SelectObject(mem, dib);
        canvas.reset(new Gdiplus::Bitmap(w, h, w * 4, PixelFormat32bppPARGB, (BYTE*)bits)); cw = w; ch = h;
    }
    void dropCanvas() { canvas.reset(); if (mem) { SelectObject(mem, old); DeleteDC(mem); mem = nullptr; } if (dib) { DeleteObject(dib); dib = nullptr; } cw = ch = 0; }
    PanelEvents& ev; HWND hwnd = nullptr, box = nullptr, search = nullptr; HFONT font = nullptr, searchFont = nullptr; std::wstring cue; bool bare = true; HBRUSH fieldBrush = nullptr; COLORREF fieldWords = 0, fieldGround = 0; bool tracking = false; std::unique_ptr<Gdiplus::Bitmap> canvas; HDC mem = nullptr; HBITMAP dib = nullptr; HGDIOBJ old = nullptr; int cw = 0, ch = 0;
};
std::unique_ptr<PanelWindow> PanelWindow::open(void* parent, int w, int h, PanelEvents& e) { return std::make_unique<WinPanel>((HWND)parent, w, h, e); }

class WinMic : public Microphone {
public:
    bool begin() {
        WAVEFORMATEX f{}; f.wFormatTag = WAVE_FORMAT_PCM; f.nChannels = 1; f.nSamplesPerSec = 44100; f.wBitsPerSample = 16; f.nBlockAlign = 2; f.nAvgBytesPerSec = 88200;
        if (waveInOpen(&in, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) { in = nullptr; return false; }
        head.lpData = (LPSTR)take.data(); head.dwBufferLength = (DWORD)(take.size() * 2); waveInPrepareHeader(in, &head, sizeof head); waveInAddBuffer(in, &head, sizeof head); waveInStart(in); started = GetTickCount(); return true;
    }
    ~WinMic() override { stop(); }
    size_t recorded() const override { return in && !(head.dwFlags & WHDR_DONE) ? std::min(take.size(), (size_t)((GetTickCount() - started) * 44.1)) : head.dwBytesRecorded / 2; }
    const int16_t* data() const override { return take.data(); }
    bool full() const override { return head.dwFlags & WHDR_DONE; }
    void stop() override { if (!in) return; waveInReset(in); waveInUnprepareHeader(in, &head, sizeof head); waveInClose(in); in = nullptr; }
private:
    HWAVEIN in = nullptr; WAVEHDR head{}; std::vector<int16_t> take = std::vector<int16_t>(44100 * 12); DWORD started = 0;
};
std::unique_ptr<Microphone> Microphone::start() { auto m = std::make_unique<WinMic>(); if (!m->begin()) return nullptr; return m; }

namespace platform {
int setting(const char* n, int def) { DWORD v = (DWORD)def, s = sizeof v; RegGetValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", w16(n).c_str(), RRF_RT_REG_DWORD, nullptr, &v, &s); return (int)v; }
void remember(const char* n, int value) { DWORD v = (DWORD)value; RegSetKeyValueW(HKEY_CURRENT_USER, L"Software\\TapparSAW", w16(n).c_str(), REG_DWORD, &v, sizeof v); }
int displayHeight() { return GetSystemMetrics(SM_CYSCREEN); }
int displayPercent() { UINT dpi = 96; if (auto f = (UINT(WINAPI*)())(void*)GetProcAddress(GetModuleHandleW(L"user32"), "GetDpiForSystem")) dpi = f(); return (int)(dpi * 100 / 96); }
uint32_t ticks() { return GetTickCount(); }
std::vector<std::string> midiInputs() { std::vector<std::string> v; for (UINT i = 0, n = midiInGetNumDevs(); i < n; ++i) { MIDIINCAPSW c{}; if (midiInGetDevCapsW(i, &c, sizeof c) == MMSYSERR_NOERROR) v.push_back(u8(c.szPname)); } return v; }
std::vector<std::string> flMidiInputs() { // Software\\Image-Line\\FL Studio <n>\\Devices\\MIDI input\\<device>, value Enabled. Of several versions, the one that saved last
    std::vector<std::string> best; unsigned long long newest = 0; HKEY root; if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Image-Line", 0, KEY_READ, &root)) return best;
    wchar_t name[256]; DWORD len; for (DWORD i = 0; len = 256, !RegEnumKeyExW(root, i, name, &len, nullptr, nullptr, nullptr, nullptr); ++i) {
        if (wcsncmp(name, L"FL Studio ", 10)) continue;
        HKEY in; if (RegOpenKeyExW(root, (std::wstring(name) + L"\\Devices\\MIDI input").c_str(), 0, KEY_READ, &in)) continue;
        std::vector<std::string> on; unsigned long long when = 0; wchar_t dev[256]; FILETIME t; for (DWORD k = 0; len = 256, !RegEnumKeyExW(in, k, dev, &len, nullptr, nullptr, nullptr, &t); ++k) {
            when = std::max(when, (unsigned long long)t.dwHighDateTime << 32 | t.dwLowDateTime); wchar_t val[16] = L""; DWORD num = 0, size = sizeof val; bool yes = !RegGetValueW(in, dev, L"Enabled", RRF_RT_REG_SZ, nullptr, val, &size) && val[0] == L'1'; size = sizeof num;
            if (!yes) yes = !RegGetValueW(in, dev, L"Enabled", RRF_RT_REG_DWORD, nullptr, &num, &size) && num == 1; if (yes) on.push_back(u8(dev)); }
        RegCloseKey(in); if (!on.empty() && when >= newest) { newest = when; best.swap(on); }
    }
    RegCloseKey(root); return best;
}
std::string composed(const std::string& name) { return name; }
std::wstring fromHost(const char* s) {
    for (const UINT page : {(UINT)CP_UTF8, (UINT)CP_ACP}) if (const int n = MultiByteToWideChar(page, page == CP_UTF8 ? MB_ERR_INVALID_CHARS : 0, s, -1, nullptr, 0); n > 0) { std::wstring w((size_t)n, 0); MultiByteToWideChar(page, 0, s, -1, &w[0], n); w.pop_back(); return w; }
    return {};
}
// Not verified: for a Documents folder on a drive or server that is away right now Windows otherwise answers with nothing, and presets went to a folder beside whatever the host had open last (1.17). Now saving says that it didn't work.
std::string documents() { for (int id : {CSIDL_PERSONAL, CSIDL_PROFILE}) if (wchar_t p[MAX_PATH] = L""; SHGetFolderPathW(nullptr, id | CSIDL_FLAG_DONT_VERIFY, nullptr, 0, p) == S_OK && p[0]) return u8(p); return {}; }
void reveal(const std::string& f) { ShellExecuteW(nullptr, L"open", w16(f).c_str(), nullptr, nullptr, SW_SHOWNORMAL); }
// Explorer reads its own command line, and takes a path there with backslashes only.
void revealFile(const std::string& f) { std::wstring w = w16(f); std::replace(w.begin(), w.end(), L'/', L'\\'); const std::wstring a = L"/select,\"" + w + L"\""; ShellExecuteW(nullptr, L"open", L"explorer.exe", a.c_str(), nullptr, SW_SHOWNORMAL); }
std::string desktop() { wchar_t p[MAX_PATH] = L""; SHGetFolderPathW(nullptr, CSIDL_DESKTOPDIRECTORY, nullptr, 0, p); return p[0] ? u8(p) : documents(); }
// Only one program at a time can have the clipboard open, and Windows' own clipboard history looks into it after every copy: so it is tried for half a second.
static bool openClipboard() { for (int i = 0; i < 50; ++i) { if (OpenClipboard(nullptr)) return true; Sleep(10); } return false; }
std::string clipboardText() {
    std::string r; if (!openClipboard()) return r;
    if (HANDLE h = GetClipboardData(CF_UNICODETEXT)) if (const wchar_t* p = (const wchar_t*)GlobalLock(h)) { r = u8(p); GlobalUnlock(h); }
    CloseClipboard(); return r;
}
bool copyText(const std::string& t) {
    const std::wstring w = w16(t); if (!openClipboard()) return false; EmptyClipboard(); bool ok = false;
    if (HGLOBAL h = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * sizeof(wchar_t))) { std::memcpy(GlobalLock(h), w.c_str(), (w.size() + 1) * sizeof(wchar_t)); GlobalUnlock(h); ok = SetClipboardData(CF_UNICODETEXT, h) != nullptr; if (!ok) GlobalFree(h); }
    CloseClipboard(); return ok;
}
void beep() { MessageBeep(MB_ICONWARNING); }
const wchar_t* const kFonts[] = {L"Bahnschrift SemiBold Condensed", L"Bahnschrift", L"Segoe UI", L"Arial", L"Liberation Sans", nullptr};
}

void panelModuleInit(void* i) { gInst = (HINSTANCE)i; WNDCLASSW c{}; c.style = CS_DBLCLKS; c.lpfnWndProc = WinPanel::proc; c.hInstance = gInst; c.lpszClassName = kClass; RegisterClassW(&c); }
void panelModuleExit(void* i) { UnregisterClassW(kClass, (HINSTANCE)i); }
#endif
