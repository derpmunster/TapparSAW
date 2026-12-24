// The window's pictures on Windows and under Wine: see Paint.h
#include "Paint.h"
struct Screen {
    HWND top, w; DrumPanelImpl* p; paint::Hands* hands; WinPanel* win;
    explicit Screen(DrumHost& h) {
        static const bool once = (panelModuleInit(GetModuleHandleW(nullptr)), true); (void)once; const char* at = std::getenv("PAINT_AT"); int x = 0, y = 0; if (at) std::sscanf(at, "%d,%d", &x, &y);
        top = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"NiilBongo", WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN, x, y, DrumPanel::W * 2, DrumPanel::H * 2, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        p = (DrumPanelImpl*)DrumPanel::create(top, h); w = (HWND)p->window(); KillTimer(w, 1); win = (WinPanel*)p->win.get(); auto over = std::make_unique<paint::Hands>(std::move(p->win)); hands = over.get(); p->win = std::move(over); }
    ~Screen() { p->destroy(); DestroyWindow(top); for (MSG m; PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE);) {} }
    void tick() { paint::now += 33; SendMessageW(w, WM_TIMER, 1, 0); paint(); }
    void paint() { UpdateWindow(w); }
    void uncover(const Area& a) { RECT r{a.x, a.y, a.x + a.w, a.y + a.h}; InvalidateRect(w, &r, FALSE); paint(); }
    void show(int wide, int high) { SetWindowPos(top, nullptr, 0, 0, wide, high, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE); paint(); }
    void anew() { win->dropCanvas(); p->back.reset(); InvalidateRect(w, nullptr, FALSE); UpdateWindow(w); }
    paint::Sheet look() {
        paint::Sheet s; s.w = DrumPanel::width(); s.h = DrumPanel::height(); s.px.resize((size_t)s.w * s.h * 3); BITMAPINFO b{}; b.bmiHeader.biSize = sizeof b.bmiHeader; b.bmiHeader.biWidth = s.w; b.bmiHeader.biHeight = -s.h; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32;
        void* bits = nullptr; HDC from = GetDC(w), to = CreateCompatibleDC(from); HBITMAP dib = CreateDIBSection(from, &b, DIB_RGB_COLORS, &bits, nullptr, 0); HGDIOBJ old = SelectObject(to, dib); BitBlt(to, 0, 0, s.w, s.h, from, 0, 0, SRCCOPY); GdiFlush();
        const auto* q = (const unsigned char*)bits; for (size_t i = 0; i < (size_t)s.w * s.h; ++i) { s.px[i * 3] = q[i * 4 + 2]; s.px[i * 3 + 1] = q[i * 4 + 1]; s.px[i * 3 + 2] = q[i * 4]; }
        SelectObject(to, old); DeleteObject(dib); DeleteDC(to); ReleaseDC(w, from); return s; }
    static LPARAM at(float x, float y) { return MAKELPARAM((int)x, (int)y); }
    void down(float x, float y, bool shift, bool ctrl, bool twice) { SendMessageW(w, twice ? WM_LBUTTONDBLCLK : WM_LBUTTONDOWN, MK_LBUTTON | (shift ? MK_SHIFT : 0) | (ctrl ? MK_CONTROL : 0), at(x, y)); } void up() { SendMessageW(w, WM_LBUTTONUP, 0, 0); }
    void move(float x, float y, bool shift) { SendMessageW(w, WM_MOUSEMOVE, shift ? MK_SHIFT : 0, at(x, y)); } void leave() { SendMessageW(w, WM_MOUSELEAVE, 0, 0); } void right(float x, float y) { SendMessageW(w, WM_RBUTTONDOWN, MK_RBUTTON, at(x, y)); }
    void wheel(float x, float y, float n, bool shift) { POINT q{(int)x, (int)y}; ClientToScreen(w, &q); SendMessageW(w, WM_MOUSEWHEEL, MAKEWPARAM(shift ? MK_SHIFT : 0, (short)(n * 120)), MAKELPARAM(q.x, q.y)); }
    void typed(bool yes) { SendMessageW(w, WM_APP, yes, (LPARAM)win->box); }
};
int main(int argc, char** argv) { return paint::run<Screen>(argc, argv); }
