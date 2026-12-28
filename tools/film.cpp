// Films TapparSAW's real window while it plays a phrase of the demo reel (the release's video, tools/video.py). dev/listening/play.cpp plays it, exactly as for the reel,
// and the window looks on at that same synth: a knob that moves in the picture is the one that is heard. The clock is the sound's own, so a slow computer drops nothing.
//   film.exe <percent> <seconds> < clip      raw frames, 30 a second, 32-bit BGR0, top row first, to standard output
// The clip is in play.cpp's words, and three more: "own <bars>" holds one key, so that the sound plays its own pattern or lick at that one's tempo (as tools/reel_116.cpp does), "s <number> <value>" sets a
// knob by its place in engine/Params.h, and a k may name its knob so too, as #17. For the sounds of tools/demo_16.py the sustain pedal is left out: it changes nothing in the picture.
// To standard error, before the first picture: "size <w> <h>", "bpm <n>", "note <beat> <beats long> <velocity> <key>" for all that is heard, also where one key plays a pattern, and "go".
#define NOMINMAX
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#define main play_main
#include "dev/listening/play.cpp"
#undef main
#include "engine/PatternNotes.h"
#include "ui/Panel.h"
constexpr int kFps = 30;
struct Watcher : PanelHost {
    Instrument* i = nullptr; Instrument& instrument() override { return *i; } void edit(int p, float v) override { i->synth.set(p, v); }
    void beginEdit(int) override {} void endEdit(int) override {} void stateChanged() override {} void setMulticore(bool) override {} void resized(int, int) override {} bool insideFL() const override { return true; }
};
static Watcher gHost; static Panel* gPanel; static HDC gMem; static void* gBits; static int gW, gH, gShot, gFrames;
static Clip gClip;
static void score(Instrument& ins) { // the notes that sound
    Synth& s = ins.synth; const ChopSettings cs = s.chops(); const bool phrase = cs.on != 0, pattern = !phrase && toReal(SeqOn, s.get(SeqOn)) > .5f; auto say = [](double at, double len, float vel, float key) { fprintf(stderr, "note %.4f %.4f %.3f %g\n", at, len, vel, key); };
    if (!phrase && !pattern) { for (auto& n : gClip.notes) say(n.at, n.len, n.vel, n.key); return; }
    const std::vector<uint8_t> state = ins.save();
    for (size_t i = 0, j; i < gClip.notes.size(); i = j) { // the keys that are struck together
        std::vector<int> keys; const Note& n = gClip.notes[i]; for (j = i; j < gClip.notes.size() && std::fabs(gClip.notes[j].at - n.at) < .05; ++j) keys.push_back((int)std::lround(gClip.notes[j].key));
        std::vector<ChopEvent> ev; double beats; if (phrase) { const ChopNeck k = s.neck(); ev = chopNotes(cs, keys[0] % 12, -1, 1, s.guitar(), s.tuning(), &k, s.get(Variance)); beats = chopBeats(cs, s.guitar(), 1); } else { PatternNotes p = patternNotes(state, keys, gClip.bpm); ev = p.notes; beats = p.beats; }
        if (beats <= 0) continue;
        for (double lap = std::floor(n.at / beats) * beats; lap < n.at + n.len; lap += beats) for (auto& e : ev) if (lap + e.at > n.at - .02 && lap + e.at < n.at + n.len - .02) say(lap + e.at, std::min(e.len, n.at + n.len - lap - e.at), e.vel, (float)e.note); // it keeps the song's time
    }
}
static void look(Instrument& ins, int64_t at) {
    if (!gPanel) {
        gHost.i = &ins; gW = Panel::width(); gH = Panel::height(); HWND f = CreateWindowA("film", "", WS_POPUP | WS_VISIBLE, 0, 0, gW, gH, 0, 0, 0, 0); gPanel = Panel::create(f, gHost);
        BITMAPINFO b{}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), gW, -gH, 1, 32, BI_RGB}; HDC dc = GetDC(nullptr); gMem = CreateCompatibleDC(dc); SelectObject(gMem, CreateDIBSection(dc, &b, DIB_RGB_COLORS, &gBits, nullptr, 0)); ReleaseDC(nullptr, dc);
        MSG m; while (PeekMessageA(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageA(&m);
        const LPARAM p = MAKELPARAM(789 * gW / Panel::W, 36 * gW / Panel::W); HWND w = (HWND)gPanel->window(); SendMessageA(w, WM_LBUTTONDOWN, MK_LBUTTON, p); SendMessageA(w, WM_LBUTTONUP, 0, p); SendMessageA(w, WM_MOUSELEAVE, 0, 0); // the Synth page
        fprintf(stderr, "size %d %d\nbpm %g\n", gW, gH, gClip.bpm); score(ins); fprintf(stderr, "go\n"); fflush(stderr);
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
    Clip& clip = gClip; std::string l; auto knob = [](const std::string& p) { return p[0] == '#' ? atoi(p.c_str() + 1) : versions::setting(p); };
    while (std::getline(std::cin, l)) {
        while (!l.empty() && l.back() == '\r') l.pop_back();
        std::stringstream s(l); std::string w; s >> w;
        if (w == "clip") { s >> clip.out >> clip.bpm; std::getline(s >> std::ws, clip.preset); }
        else if (w == "n") { Note n; s >> n.at >> n.len >> n.vel >> n.key; clip.notes.push_back(n); }
        else if (w == "s") { Move m; s >> m.p >> m.x; m.y = m.x; m.a = -1; m.b = 1e9; clip.moves.push_back(m); }
        else if (w == "k") { Move m; std::string p; s >> m.a >> m.b >> p >> m.x >> m.y; if (p.back() == '*') { m.times = true; p.pop_back(); } m.p = knob(p); clip.moves.push_back(m); }
        else if (w == "own") { int bars; s >> bars; auto i = std::make_unique<Instrument>(); i->loadPreset(versions::preset(clip.preset)); const ChopSettings cs = i->synth.chops(); const int c = std::clamp((int)cs.chop, 0, kNumChops - 1);
            clip.bpm = cs.on ? kChops[c].bpm : 126; clip.end = bars * 4; const double back = .05 * clip.bpm / 60; clip.notes.push_back({-back, clip.end, .8f, cs.on ? 48.f + kChops[c].root : 36.f}); } // the breath of play.cpp is not in the reel here
        else if (w == "end") s >> clip.end >> clip.tail;
    }
    clip.tail += 5; play(clip); return 0;
}
