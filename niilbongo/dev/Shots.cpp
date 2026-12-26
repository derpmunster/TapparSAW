// Pictures and redraw times of NiilBongo's window, after a list of actions (the design pass of 1.0.13).
//   shots <dll> <prefix> <skin>[,<size %>] commands...      coordinates are at 100 %
//   kit n | click x y | dbl x y | right x y | move x y | drag x y x y ... end | wheel x y n | shot name | pump ms | on note | rename pad "name"
//   time x y name: how long a click there takes to draw (median of 25) | turn x y name: one step of a drag from there | paint name: the whole window
// Above 100 % the screen must be big enough: Xvfb -screen 0 2400x1600x24
#define NOMINMAX
#define main fake_main
#include "../tests/FakeHost.cpp"
#undef main
int main(int c, char** a) {
    DWORD k = atoi(a[3]), size = strchr(a[3], ',') ? atoi(strchr(a[3], ',') + 1) : 100; RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\NiilBongo", "Skin", REG_DWORD, &k, 4); RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\NiilBongo", "Scale", REG_DWORD, &size, 4);
    HMODULE dll = LoadLibraryA(a[1]); if (!dll) { printf("load failed\n"); return 2; } auto make = (TFruityPlug * (_stdcall*)(TFruityPlugHost*, TPluginTag)) GetProcAddress(dll, "CreatePlugInstance"); static Host h{}; plug = make(&h, 42); plug->Dispatcher(FPD_SetSampleRate, 0, 48000);
    WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "H"; RegisterClassA(&wc); HWND w = CreateWindowA("H", "host", WS_POPUP | WS_VISIBLE, 0, 0, (int)(10.4f * size), (int)(7.08f * size), 0, 0, 0, 0);
    plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); HWND e = plug->EditorHandle; pump(150); RECT rc; GetClientRect(e, &rc); const float sc = rc.right / 1040.f; int notes = 0;
    auto timed = [&](auto&& act, int tries) { std::vector<double> t; LARGE_INTEGER q, u, v; QueryPerformanceFrequency(&q); for (int n = 0; n < tries; ++n) { pump(5); QueryPerformanceCounter(&u); act(n); UpdateWindow(e); QueryPerformanceCounter(&v); t.push_back((v.QuadPart - u.QuadPart) * 1000. / q.QuadPart); } std::sort(t.begin(), t.end()); return t[t.size() / 2]; };
    for (int i = 4; i < c; ++i) { std::string s = a[i]; auto n = [&] { return atoi(a[++i]); }; auto xy = [&] { return (int)std::lround(sc * atoi(a[++i])); };
        if (s == "kit") { load(factoryKit(n())); pump(150); }
        else if (s == "multi") { for (int k : {VK_DOWN, VK_DOWN, VK_DOWN, VK_DOWN, VK_RIGHT, VK_RIGHT}) PostMessageA(e, WM_KEYDOWN, k, 0); const int place = n(); for (int i = 0; i < place; ++i) PostMessageA(e, WM_KEYDOWN, VK_DOWN, 0); PostMessageA(e, WM_KEYDOWN, VK_RETURN, 0); click(e, 300, 20); pump(200); } // a drum kit by its place in the list, from the kit menu's Multitrack kits
        else if (s == "click") { int x = xy(), y = xy(); click(e, x, y); pump(40); }
        else if (s == "dbl") { int x = xy(), y = xy(); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); pump(40); }
        else if (s == "right") { int x = xy(), y = xy(); rclick(e, x, y); pump(40); }
        else if (s == "move") { int x = xy(), y = xy(); SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); pump(40); }
        else if (s == "wheel") { POINT p{xy(), xy()}; int d = n(); ClientToScreen(e, &p); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, 120 * d), MAKELPARAM(p.x, p.y)); pump(40); }
        else if (s == "drag") { std::vector<POINT> p; while (strcmp(a[i + 1], "end")) { LONG x = xy(), y = xy(); p.push_back({x, y}); } ++i; dragTo(e, p); pump(40); }
        else if (s == "shot") shot(e, a[2], a[++i]);
        else if (s == "pump") pump(n());
        else if (s == "on") { voice(0, .9f, n() * 100.f); auto v = plug->TriggerVoice(&P[0], notes++ % 3); if (v > 0) plug->Voice_Release(v); }
        else if (s == "rename") { const int p = n(); Kit kt = saved(); snprintf(kt.pad[p].name, sizeof kt.pad[p].name, "%s", a[++i]); load(kt); pump(150); }
        else if (s == "time") { int x = xy(), y = xy(); printf("%s %.2f ms\n", a[++i], timed([&](int) { click(e, x, y); }, 25)); }
        else if (s == "turn") { int x = xy(), y = xy(); SendMessageA(e, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(x, y)); printf("%s %.2f ms\n", a[i + 1], timed([&](int k) { SendMessageA(e, WM_MOUSEMOVE, MK_LBUTTON, MAKELPARAM(x, y - 1 - k % 40)); }, 61)); ++i; SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); }
        else if (s == "paint") printf("%s %.2f ms\n", a[++i], timed([&](int) { InvalidateRect(e, nullptr, FALSE); }, 25));
        else printf("? %s\n", s.c_str()); }
    plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->DestroyObject(); return 0;
}
