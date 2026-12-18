// shots <dll> <prefix> <skin> commands...   click x y | dbl x y | right x y | wheel x y n | drag x y x y [...] end | key k | shot name | on note | off | render n | set "name" v | print "name" | pump ms
#define NOMINMAX
#define main fake_main
#include "/home/claude/supersaw/tests/FakeHost.cpp"
#undef main
int main(int c, char** a) {
    DWORD k = atoi(a[3]); RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", "Skin", REG_DWORD, &k, 4); HMODULE dll = LoadLibraryA(a[1]); auto make = (TFruityPlug * (_stdcall*)(TFruityPlugHost*, TPluginTag)) GetProcAddress(dll, "CreatePlugInstance"); Host h{}; h.HostVersion = 26001007; plug = make(&h, 42);
    plug->Dispatcher(FPD_SetSampleRate, 0, 48000); float bpm = 120; int tv; memcpy(&tv, &bpm, 4); plug->ProcessEvent(FPE_Tempo, tv, 0); WNDCLASSA wc{}; wc.lpfnWndProc = DefWindowProcA; wc.lpszClassName = "H"; RegisterClassA(&wc); HWND w = CreateWindowA("H", "host", WS_POPUP | WS_VISIBLE, 0, 0, 1120, 672, 0, 0, 0, 0); plug->Dispatcher(FPD_ShowEditor, 0, (intptr_t)w); HWND e = plug->EditorHandle; pump(100); int notes = 0;
    for (int i = 4; i < c; ++i) { std::string s = a[i]; auto n = [&] { return atoi(a[++i]); };
        if (s == "click") { int x = n(), y = n(); click(e, x, y); pump(30); } else if (s == "dbl") { int x = n(), y = n(); SendMessageA(e, WM_LBUTTONDBLCLK, MK_LBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_LBUTTONUP, 0, MAKELPARAM(x, y)); } else if (s == "right") { int x = n(), y = n(); SendMessageA(e, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(x, y)); SendMessageA(e, WM_RBUTTONUP, 0, MAKELPARAM(x, y)); }
        else if (s == "move") { int x = n(), y = n(); SendMessageA(e, WM_MOUSEMOVE, 0, MAKELPARAM(x, y)); } else if (s == "wheel") { POINT p{n(), n()}; int d = n(); ClientToScreen(e, &p); SendMessageA(e, WM_MOUSEWHEEL, MAKEWPARAM(0, 120 * d), MAKELPARAM(p.x, p.y)); }
        else if (s == "drag") { std::vector<POINT> p; while (strcmp(a[i + 1], "end")) { LONG x = n(), y = n(); p.push_back({x, y}); } ++i; dragTo(e, p); } else if (s == "key") { PostMessageA(e, WM_KEYDOWN, (WPARAM)n(), 0); } else if (s == "shot") shot(e, a[2], a[++i]);
        else if (s == "on") { on(notes++ % 3, 100.f * n()); } else if (s == "off") { for (int q = 0; q < notes; ++q) plug->Voice_Release(handles[q]); notes = 0; } else if (s == "render") { int m = n(); for (int q = 0; q < m; ++q) { render(10); pump(10); } } else if (s == "set") { const char* p = a[++i]; setp(p, (float)atof(a[++i])); } else if (s == "print") { char v[64]; const char* p = a[++i]; plug->GetName(FPN_ParamValue, param(p), getp(param(p)), v); printf("%s = %s\n", p, v); } else if (s == "pump") pump(n()); else printf("? %s\n", s.c_str()); }
    plug->Dispatcher(FPD_ShowEditor, 0, 0); plug->DestroyObject(); return 0; }
