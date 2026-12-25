// A desk for the fault hunt's two programs (monkey.cpp, flmonkey.cpp): chance, a diary of the last things done, and a computer made up for the window,
// with its menus, files, boxes to type in, clipboard and clock. Nothing is drawn (NoGdi.h), but everything is looked at.
#pragma once
#include "NoGdi.h"
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <fstream>
#include <map>
#include <mutex>
#include <random>
#include "niilbongo/ui/DrumPanel.h"
#include "niilbongo/ui/Stickers.h"
#include "niilbongo/engine/Factory.h"
#include "niilbongo/engine/KitFile.h"
#include "niilbongo/engine/KitSwitch.h"
#include "Sane.h"
using namespace nb;

static thread_local std::mt19937 g; static int pick(int n) { return n < 1 ? 0 : (int)(g() % (uint32_t)n); } static float unit() { return (g() >> 8) / 16777215.f; } static bool chance(float p) { return unit() < p; }
static std::string home; static uint32_t now = 1000; static std::map<std::string, int> settings; static std::string board;
static std::deque<std::string> story; static std::mutex storyLock; static long step = 0; static int faults = 0; static uint32_t seed = 1;
template <class... A> static void note(const char* f, A... a) { std::lock_guard<std::mutex> l(storyLock); char s[700]; std::snprintf(s, sizeof s, f, a...); static const bool all = std::getenv("MONKEY_TELLS") != nullptr; if (all) std::printf("%ld %s\n", step, s); story.push_back(s); if (story.size() > 30) story.pop_front(); }
static void fault(const char* what) { std::lock_guard<std::mutex> l(storyLock); if (++faults > 3) return; std::printf("FAULT  seed %u, step %ld: %s\n", seed, step, what); for (auto& line : story) std::printf("         %s\n", line.c_str()); std::fflush(stdout); }
// Every text of the window has the room it needs (1.1.0): GDI+ cuts what is wider off at the edge of its box, in the middle of a letter
static void fits(const wchar_t* t, float size, int style, float room) { const float need = type::width(t, size, style != 0) * type::kSpare; if (need > room + .5f) { note("  the text \"%s\" is %.0f wide and has room for %.0f", std::string(t, t + std::wcslen(t)).c_str(), need, room); fault("a text is cut off"); } }
static const bool watched = (Gdiplus::textSeen = fits, true);
static void outside(); // something that the host or the clock does by itself
static void shut(); // the host closes the window
static bool gone() { if (!chance(.03f)) return false; note("  the host closes the window meanwhile"); shut(); return true; } // while a menu or a box waits for the player. Nothing of the window may be touched after that
static void meanwhile() { static int deep = 0; if (deep > 1) return; ++deep; for (int i = pick(6); i > 0; --i) outside(); --deep; } // what else happens while a menu or a box is open

static std::string someFile() { std::vector<std::string> v; std::error_code ec; for (fs::recursive_directory_iterator it(fs::u8path(home), ec), end; !ec && it != end; it.increment(ec)) if (it->is_regular_file(ec)) v.push_back(it->path().u8string()); std::sort(v.begin(), v.end()); return v.empty() || chance(.1f) ? home + "/no such file.niilbongo" : v[pick((int)v.size())]; }
static std::wstring someText() { static const wchar_t* t[] = {L"", L"kick", L"My kit", L"C5", L"0", L"-6", L"100", L"1e9", L"nan", L"Drums/Loud: \"one\"", L"a name that is a good deal longer than the room there is for one", L"\u00e4\u00f6\u00c5\u4e2d\u6587", L"   ", L"../../up", L"50 %", L"440 Hz", L"."}; return t[pick(17)]; }

namespace platform {
int setting(const char* name, int otherwise) { const auto it = settings.find(name); return it == settings.end() ? otherwise : it->second; }
void remember(const char* name, int value) { settings[name] = value; }
int displayPercent() { static const int p[] = {100, 125, 150, 200, 75}; return p[pick(5)]; }
uint32_t ticks() { return now; }
std::string documents() { return home; } std::string desktop() { return home; }
void reveal(const std::string&) {} void revealFile(const std::string&) {} void beep() {}
std::string clipboardText() { return board; }
bool copyText(const std::string& t) { board = t; if (chance(.2f) && !board.empty()) board[pick((int)board.size())] = (char)g(); return true; }
std::vector<std::string> midiInputs() { return {}; } std::vector<std::string> flMidiInputs() { return {}; }
extern const wchar_t* const kFonts[] = {L"Sans", nullptr};
}

static bool replaces = false, names = false; // "Replace it" has been picked in a menu that asks; the box that is open asks for the name of a kit, a sound or a category
static bool ofTheLibrary(const std::wstring& t) { for (const wchar_t* w : {L"Save kit as", L"Save this kit here", L"New category", L"Save sound as", L"Share this", L"Replace it", L"Keep both", L"Open a kit file"}) if (t.rfind(w, 0) == 0) return true; return false; }
static std::wstring someName() { static const wchar_t* t[] = {L"House", L"Mine", L"Kick", L"Mine/House", L"Mine/Kick", L"K\u00f6ket", L"House (2)"}; return chance(.2f) ? someText() : t[pick(7)]; } // few names, so that they meet

static void (*dragged)(const fs::path&) = nullptr; // a law for every file that is dragged out of the window

struct Paper : PanelWindow {
    PanelEvents& to; bool fresh = true, held = false, typing = false, searching = false; std::wstring typed, looked; Gdiplus::Graphics page; explicit Paper(PanelEvents& e) : to(e) { last = this; ++here; } ~Paper() override { --here; if (last == this) last = nullptr; }
    static Paper* last; static int here; // the window that is used now, and how many there are
    void paint() { for (const Area& a : to.onPaint(page, fresh)) if (a.w < 0 || a.h < 0) fault("it says it drew less than nothing"); fresh = false; if (Gdiplus::lost) { Gdiplus::lost = 0; fault("something is drawn at a place that doesn't exist"); } }
    void* native() const override { return (void*)this; } void redraw() override {} void redrawArea(const Area& a) override { if (a.w < 0 || a.h < 0 || a.w > 20000 || a.h > 20000) fault("an odd area to draw"); }
    void capture(bool on) override { const bool was = held; held = on; if (was) to.onUp(true); } /* as Windows does: a window that gives the mouse back is told at once that it is gone, and so is one that takes it a second time */ void cursor(Cursor) override {} void resize(int, int) override { fresh = true; }
    static void leaves(const std::vector<MenuItem>& m, std::vector<const MenuItem*>& out) { for (auto& i : m) if (i.separator || i.grayed) continue; else if (!i.sub.empty()) leaves(i.sub, out); else out.push_back(&i); }
    int popup(const std::vector<MenuItem>& m, int, int) override { meanwhile(); if (gone()) return 0; std::vector<const MenuItem*> v; leaves(m, v); if (v.empty() || chance(.15f)) { note("  a menu, closed"); return 0; } const MenuItem* i = v[pick((int)v.size())]; if (chance(.5f)) { std::vector<const MenuItem*> l; for (auto* m : v) if (ofTheLibrary(m->text)) l.push_back(m); if (!l.empty()) i = l[pick((int)l.size())]; } note("  a menu: %d \"%s\"", i->id, std::string(i->text.begin(), i->text.end()).c_str()); replaces |= i->text == L"Replace it"; names = ofTheLibrary(i->text); return i->id; }
    void typeStart(const std::wstring& t, int, int, int, int) override { typing = true; typed = t; note("  a box to type in opens"); } std::wstring typeEnd() override { if (!typing) return L""; typing = false; const bool name = names; names = false; return chance(.8f) ? name ? someName() : someText() : typed; }
    void searchStart(const std::wstring& t, int, int, int, int) override { searching = true; looked = t; } std::wstring searchText() const override { return searching ? looked : L""; } void searchFocus() override {} void searchEnd() override { searching = false; }
    std::string askOpen(const std::vector<std::string>&) override { meanwhile(); if (gone()) return ""; const std::string f = chance(.2f) ? "" : someFile(); note("  opens \"%s\"", f.c_str()); return f; }
    std::string askSave(const std::string& folder, const std::string& name, const std::string& ext) override { meanwhile(); const std::string f = chance(.2f) ? "" : home + "/saved/" + (chance(.5f) ? safeName(name.c_str()) : std::to_string(pick(20))) + "." + ext; (void)folder; note("  saves \"%s\"", f.c_str()); std::error_code ec; fs::create_directories(fs::u8path(home + "/saved"), ec); return f; }
    void message(const wchar_t* t) override { note("  a message: %s", std::string(t, t + std::wcslen(t)).c_str()); meanwhile(); gone(); }
    void dragFile(const std::string& f) override { note("  drags out \"%s\"", f.c_str()); std::error_code ec; if (!fs::exists(fs::u8path(f), ec)) fault("the file that is dragged out isn't there"); else if (dragged) dragged(fs::u8path(f)); meanwhile(); gone(); }
};
Paper* Paper::last = nullptr; int Paper::here = 0;
std::unique_ptr<PanelWindow> PanelWindow::open(void*, int, int, PanelEvents& e) { return std::unique_ptr<PanelWindow>(new Paper(e)); }
static void place(float& x, float& y) { static std::deque<std::pair<float, float>> been; if (!been.empty() && chance(.25f)) { const auto& b = been[pick((int)been.size())]; x = b.first + pick(5) - 2; y = b.second + pick(5) - 2; return; } const float s = DrumPanel::scale(); x = unit() * DrumPanel::W * s; y = unit() * DrumPanel::H * s; been.push_back({x, y}); if (been.size() > 12) been.pop_front(); }

// The pad's sound is dragged out of its picture, mostly with all its effects on, as they are in Big: without an echo it would sound the same at every tempo
static void takeSound(Paper* w) {
    const float s = DrumPanel::scale(); auto press = [&](float x, float y, float to) { w->to.onDown(x * s, y * s, false, false, false); if (Paper::last == w && to != x) w->to.onMove(to * s, y * s, false); if (Paper::last == w) w->to.onUp(); };
    note("the sound is taken out of its picture"); if (chance(.7f)) press(610, 476, 610); if (Paper::last == w) press(600 + 300 * unit(), 124, 560);
}
// The player's hands on the window: a click, a drag, a right click, the wheel, a hover or a file dropped
static void hands() {
    Paper* w = Paper::last; if (!w) return; if (chance(.03f)) { takeSound(w); return; } const int a = pick(83); float x, y; place(x, y); const bool shift = chance(.15f), ctrl = chance(.1f);
    if (chance(.06f)) { x = 300 * DrumPanel::scale(); y = 32 * DrumPanel::scale(); } // the kit's name opens the menu of kits; a pad of the first row, with a right click, the pad's own
    else if (a >= 55 && a < 63 && chance(.5f)) { x = (70 + 116 * pick(4)) * DrumPanel::scale(); y = 458 * DrumPanel::scale(); }
    if (a < 55) { const bool twice = chance(.1f), middle = chance(.04f), alt = middle || chance(.08f); note("click at %.0f %.0f%s%s%s%s", x, y, shift ? " shift" : "", ctrl ? " ctrl" : "", twice ? " twice" : "", middle ? " with the middle button" : alt ? " alt" : "");
        if (alt) { const bool done = w->to.onReset(x, y); if (Paper::last != w && !done) fault("a window that is closed wants the click after all"); if (done || middle || Paper::last != w) return; }
        w->to.onDown(x, y, shift, ctrl, twice);
        if (chance(.45f)) for (int i = 1 + pick(6); i > 0 && Paper::last == w; --i) { if (chance(.3f)) x = unit() * 1700 - 300, y = unit() * 1300 - 300; else x += pick(81) - 40, y += pick(121) - 60; note("  moves to %.0f %.0f", x, y); w->to.onMove(x, y, chance(.1f)); if (chance(.2f)) outside(); if (Paper::last == w && chance(.04f)) { note("  something else takes the mouse"); w->capture(false); } }
        if (Paper::last == w) w->to.onUp(); }
    else if (a < 63) { note("right click at %.0f %.0f", x, y); w->to.onRight(x, y); }
    else if (a < 72) { const float n = (pick(9) - 4) * (chance(.2f) ? .25f : 1.f); note("wheel %.2f at %.0f %.0f", n, x, y); w->to.onWheel(x, y, n, shift); }
    else if (a < 80) { w->to.onMove(x, y, shift); if (chance(.2f)) w->to.onLeave(); }
    else { const std::string f = someFile(); note("drops \"%s\"", f.c_str()); w->to.onDrop(f); }
}
// Afterwards: what was typed is kept or dropped, a search goes on, the window is drawn
static void after() {
    Paper* w = Paper::last; if (w && w->typing && chance(.6f)) { const bool yes = chance(.7f); note("typing ends, %s", yes ? "kept" : "dropped"); w->to.onTyped(yes); w = Paper::last; /* the host may have closed the window while a question was open */ }
    if (w && w->searching && chance(.7f)) { w->looked = someText(); w->to.onTimer(); w->paint(); if (chance(.5f)) w->to.onSearchKey(1 + pick(6)); }
    if (w && chance(.6f)) w->paint();
}
// Files a player may drop on the window, good and bad
static void filesOnTheDesk() {
    std::error_code ec; fs::create_directories(fs::u8path(home + "/files"), ec); auto put = [&](const char* name, const std::string& s) { std::ofstream(home + "/files/" + name, std::ios::binary) << s; };
    for (int k : {0, 5, 21}) { saveKitFile(home + "/files/kit" + std::to_string(k) + ".niilbongo", factoryKit(k)); savePadFile(home + "/files/pad" + std::to_string(k) + ".niilpad", factoryKit(k).pad[2]); }
    savePackFile(home + "/files/pack.niilkits", "A pack", {home + "/files/kit0.niilbongo", home + "/files/kit5.niilbongo"}); put("empty.niilbongo", ""); put("noise.niilbongo", std::string(5000, '\x7f')); put("text.txt", "NIILBONGO:AAAA"); std::string half; { std::ifstream f(home + "/files/kit5.niilbongo", std::ios::binary); half.assign(std::istreambuf_iterator<char>(f), {}); } put("half.niilbongo", half.substr(0, half.size() / 2)); put("half.niilpad", half.substr(0, 900)); put("half.niilkits", half);
    Kit k = factoryKit(3); for (int i = 0; i < kPads; i += 3) k.pad[i].layer[0].model = kNumModels + i; saveKitFile(home + "/files/newer.niilbongo", k); savePadFile(home + "/files/newer.niilpad", k.pad[0]); // made with a version to come
}
    