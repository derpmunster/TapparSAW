// One thing that a hand does in the window that is open, if there is one: a click, a drag, the wheel, a right-click, or nothing while the window's clock goes on and it is drawn. For Vst3Fuzz.cpp and FlFuzz.cpp, after PanelFuzz.cpp.
#pragma once
static double odd(Dice& d) { static const double k[] = {NAN, INFINITY, -INFINITY, -1, 2, 1e300, -1e300, 1e-310, 0, 1, .5}; return k[d.n(11)]; }
static void hand(Dice& d) {
    if (!window) return; PanelEvents& ev = window->ev; const float x = d.f() * window->w, y = d.f() * window->h;
    try {
        switch (d.n(7)) {
        case 0: case 1: ev.onMove(x, y, false); if (d.one(20)) { ev.onReset(x, y); break; } ev.onDown(x, y, d.one(9), d.one(9), d.one(12)); ev.onUp(); break;
        case 2: ev.onDown(x, y, d.one(8), d.one(6), false); for (int k = d.n(8); k > 0; --k) ev.onMove(x + d.f() * 80 - 40, y + d.f() * 80 - 40, d.one(9)); ev.onUp(); break;
        case 3: ev.onWheel(x, y, d.f() * 8 - 4, d.one(5)); break;
        case 4: if (d.one(3)) ev.onRight(x, y); break;
        default: { ev.onTimer(); static Gdiplus::Graphics g; ev.onPaint(g, d.one(6)); }
        }
    } catch (const PanelGone&) {}
}
