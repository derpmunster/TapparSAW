// Films TapparSAW's real window while it plays a phrase of the demo reel (the release's video, tools/video.py). dev/listening/play.cpp plays it, exactly as for the reel,
// and the window looks on at that same synth: a knob that moves in the picture is the one that is heard. The clock is the sound's own, so a slow computer drops nothing.
//   film.exe <percent> <seconds> < clip      one clip in play.cpp's words. Raw frames, 30 a second, 32-bit BGR0, top row first, to standard output; "size w h" and "go" to standard error
#define NOMINMAX
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#define main play_main
#include "dev/listening/play.cpp"
#undef main
#include "ui/Panel.h"
constexpr int kFps = 30;
struct Watcher : PanelHost {
    Instrument* i = nullptr; Instrument& instrument() override { return *i; } void edit(int p, float v) override { i->synth.set(p, v); }
    void beginEdit(int) override {} void endEdit(int) override {} void stateChanged() override {} void setMulticore(bool) override {} void resized(int, int) override {} bool insideFL() const override { return true; }
};
static Watcher gHost; static Panel* gPanel; static HDC gMem; static void* gBits; static int gW, gH, gShot, gFrames;
static void look(Instrument& ins, int64_t at) {
    if (!gPanel) {
        gHost.i = &ins; gW = Panel::width(); gH = Panel::height(); HWND f = CreateWindowA("film", "", WS_POPUP | WS_VISIBLE, 0, 0, gW, gH, 0, 0, 0, 0); gPanel = Panel::create(f, gHost);
        BITMAPINFO b{}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), gW, -gH, 1, 32, BI_RGB}; HDC dc = GetDC(nullptr); gMem = CreateCompatibleDC(dc); SelectObject(gMem, CreateDIBSection(dc, &b, DIB_RGB_COLORS, &gBits, nullptr, 0)); ReleaseDC(nullptr, dc);
        MSG m; while (PeekMessageA(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        const LPARAM p = MAKELPARAM(789 * gW / Panel::W, 36 * gW / Panel::W); HWND w = (HWND)gPanel->window(); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, p); SendMessageA(w, WM_LBUTTONUP, 0, p); SendMessageA(w, WM_MOUSELEAVE, 0, 0); // the Synth page
        fprintf(stderr, "size %d %d\ngo\n", gW, gH); fflush(stderr);
    }
    while (gShot < gFrames && at >= (int64_t)gShot * 48000 / kFps) { // one step of the window's own clock for each picture
        HWND w = (HWND)gPanel->window(); SendMessageA(w, WM_TIMER, 1, 0); UpdateWindow(w); HDC dc = GetDC(w); BitBlt(gMem, 0, 0, gW, gH, dc, 0, 0, SRCCOPY); ReleaseDC(w, dc); GdiFlush();
        if (fwrite(gBits, (size_t)gW * 4, (size_t)gH, stdout) != (size_t)gH) exit(3);
        ++gShot;
    }
    if (gShot >= gFrames) { fflush(stdout); ExitProcess(0); }
}
int main(int c, char** a) {
    if (c < 3) return 1; _setmode(_fileno(stdout), _O_BINARY); gFrames = (int)std::lround(atof(a[2]) * kFps);
    auto put = [](const char* n, DWORD v) { RegSetKeyValueA(HKEY_CURRENT_USER, "Software\\TapparSAW", n, REG_DWORD, &v, 4); }; put("Scale", atoi(a[1])); put("Skin", 0); put("Preset list", 0); // the synth's own settings: for Wine and build machines, not for a PC where the synth is in use
    WNDCLASSA k{}; k.lpfnWndProc = DefWindowProcA; k.lpszClassName = "film"; RegisterClassA(&k); panelModuleInit(GetModuleHandleA(nullptr)); gWatch = look;
    Clip clip; std::string l; while (std::getline(std::cin, l)) { std::stringstream s(l); std::string w; s >> w; if (w == "clip") { s >> clip.out >> clip.bpm; std::getline(s >> std::ws, clip.preset); while (!clip.preset.empty() && clip.preset.back() == '\r') clip.preset.pop_back(); }
        else if (w == "n") { Note n; s >> n.at >> n.len >> n.vel >> n.key; clip.notes.push_back(n); } else if (w == "k") { Move m; std::string p; s >> m.a >> m.b >> p >> m.x >> m.y; if (p.back() == '*') { m.times = true; p.pop_back(); } m.p = versions::setting(p); clip.moves.push_back(m); } else if (w == "end") s >> clip.end >> clip.tail; }
    clip.tail += 5; play(clip); return 0;
}
