// The window as it is while it is used, drawn part by part, against a picture of it that is drawn anew: a part that was forgotten, or something left
// behind, shows as a difference. PaintWin.cpp is the system's side of it on Windows (and under Wine), PaintMac.mm on a Mac (and on GNUstep).
// bash niilbongo/dev/paint.sh runs both here. One program:
//   pages <n> <of> <size in %>        the mouse over every place of every page: what lights up under it does so as a whole, and goes dark again. One of `of` programs that share the lines
//   <first seed> <seeds> <events>     clicks, drags, the wheel, menus, notes, a groove, kits and knobs that the host turns, at random
// On a find: what was done last, and two pictures in the folder it was started in (*.ppm).
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <deque>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

// The window's own code, with everything in it open to this test, and a clock, settings and folders that are made up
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
#include <shobjidl.h>
#include <commdlg.h>
namespace Gdiplus { using std::max; using std::min; }
#include <gdiplus.h>
#else
#include "../../../ui/MacGdi.h"
#endif
#include "../../engine/Factory.h"
#include "../../engine/KitFile.h"
#include "../../engine/KitSwitch.h"
#define private public
#define class struct // the first part of the window's class is private without a word; its templates say typename
#include "../../ui/DrumPanel.cpp"
#undef class
#define setting realSetting
#define remember realRemember
#define ticks realTicks
#define documents realDocuments
#define reveal realReveal
#define revealFile realRevealFile
#ifdef _WIN32
#include "../../../ui/PlatformWin.cpp"
#else
#include "../../../ui/PlatformMac.mm"
#endif
#undef private
#undef setting
#undef remember
#undef ticks
#undef documents
#undef reveal
#undef revealFile
namespace paint {
static uint32_t now = 100000; static std::map<std::string, int> settings; static std::string home = "paint-home";
static std::mt19937 dice; static int pick(int n) { return n > 0 ? (int)(dice() % (unsigned)n) : 0; } static bool one(int in) { return pick(in) == 0; } static float unit() { return (dice() % 100001) / 100000.f; }
}
namespace platform {
int setting(const char* n, int def) { const auto i = paint::settings.find(n); return i == paint::settings.end() ? def : i->second; } void remember(const char* n, int v) { paint::settings[n] = v; }
uint32_t ticks() { return paint::now; } std::string documents() { return paint::home; } void reveal(const std::string&) {} void revealFile(const std::string&) {}
}

namespace paint {
struct Sheet { // a picture, three bytes for each pixel
    int w = 0, h = 0; std::vector<unsigned char> px; int box[4] = {};
    uint64_t sum() const { uint64_t s = 1469598103934665603ull; size_t i = 0; for (; i + 8 <= px.size(); i += 8) { uint64_t v; std::memcpy(&v, &px[i], 8); s = (s ^ v) * 1099511628211ull; s ^= s >> 29; } for (; i < px.size(); ++i) s = (s ^ px[i]) * 1099511628211ull; return s; }
    // How many squares of two by two pixels are not the other's (`box`: from where to where). A single row or column is a letter's soft edge, cut where only a part is drawn: nobody sees it
    int apart(const Sheet& o) {
        if (w != o.w || h != o.h) return w * h; int n = 0; box[0] = w; box[1] = h; box[2] = box[3] = -1; std::vector<char> above(w), here(w);
        for (int y = 0; y < h; ++y, above.swap(here)) {
            const unsigned char *a = &px[(size_t)y * w * 3], *b = &o.px[(size_t)y * w * 3]; std::fill(here.begin(), here.end(), 0); if (!std::memcmp(a, b, (size_t)w * 3)) continue;
            for (int x = 0; x < w; ++x) {
                int off = 0; for (int k = 0; k < 3; ++k) off = std::max(off, std::abs(a[x * 3 + k] - b[x * 3 + k])); if (off <= 6) continue; here[x] = 1;
                if (x && here[x - 1] && above[x] && above[x - 1]) { ++n; box[0] = std::min(box[0], x - 1); box[1] = std::min(box[1], y - 1); box[2] = std::max(box[2], x); box[3] = std::max(box[3], y); }
            }
        }
        return n;
    }
    bool empty() const { return px.size() < 6 || !std::memcmp(&px[0], &px[3], px.size() - 3); } // one colour from corner to corner: nothing was drawn, or there is no screen
    void save(const std::string& to) const { if (FILE* f = std::fopen(to.c_str(), "wb")) { std::fprintf(f, "P6 %d %d 255\n", w, h); std::fwrite(px.data(), 1, px.size(), f); std::fclose(f); } }
};

// Stands between the window and the system: takes something from every menu that opens, says no to every dialog, and notes what is to be drawn again. `meanwhile`: while a menu is open the system's clock and its drawing go on
struct Hands : PanelWindow {
    std::unique_ptr<PanelWindow> real; std::vector<Area> asked; std::vector<std::string>* did = nullptr; std::function<void()> meanwhile; explicit Hands(std::unique_ptr<PanelWindow> w) : real(std::move(w)) {}
    void* native() const override { return real->native(); } void redraw() override { asked.assign(1, {0, 0, 1 << 20, 1 << 20}); real->redraw(); } void redrawArea(const Area& a) override { asked.push_back(a); real->redrawArea(a); }
    void capture(bool on) override { real->capture(on); } void cursor(Cursor c) override { real->cursor(c); } void resize(int w, int h) override { real->resize(w, h); }
    static void leaves(const std::vector<MenuItem>& m, std::vector<const MenuItem*>& out) { for (auto& i : m) if (i.separator || i.grayed) continue; else if (!i.sub.empty()) leaves(i.sub, out); else out.push_back(&i); }
    int popup(const std::vector<MenuItem>& m, int, int) override { if (meanwhile) meanwhile(); std::vector<const MenuItem*> v; leaves(m, v); if (v.empty() || one(4)) return 0; const MenuItem* i = v[pick((int)v.size())]; for (const wchar_t* no : {L"Save", L"Share", L"New category", L"Open", L"Export", L"Copy", L"Paste"}) if (i->text.rfind(no, 0) == 0) return 0; if (did) did->push_back("  picks \"" + utf8(i->text) + "\""); return i->id; } // nothing that writes a file
    void fieldColours(uint32_t a, uint32_t b) override { real->fieldColours(a, b); } void typeStart(const std::wstring& t, int x, int y, int w, int h) override { real->typeStart(t, x, y, w, h); } std::wstring typeEnd() override { return real->typeEnd(); }
    void searchStart(const std::wstring& t, int x, int y, int w, int h) override { real->searchStart(t, x, y, w, h); } std::wstring searchText() const override { return real->searchText(); } void searchFocus() override { real->searchFocus(); } void searchEnd() override { real->searchEnd(); }
    std::string askOpen(const std::vector<std::string>&) override { return ""; } std::string askSave(const std::string&, const std::string&, const std::string&) override { return ""; } void message(const wchar_t*) override {} void dragFile(const std::string&) override {}
};
struct Host : DrumHost { std::unique_ptr<Drums> d{new Drums}; bool app = false; Drums& drums() override { return *d; } void edit(int p, float n) override { d->set(p, n); } void stateChanged() override {} void resized(int, int) override {} bool standalone() const override { return app; } std::wstring padKey(int i) const override { return app ? std::wstring(1, (wchar_t)(L'A' + i)) : L""; } };

// `Screen` is a window of NiilBongo's on this system with the hands on it: `p` the window's code, `hands` (above), tick() its clock and the drawing that this brings, paint() what has been asked for until now, anew() everything
// from the start, look() what is on the screen, uncover() a part that the system asks for by itself, show() how much of it can be seen, down() up() move() leave() right() wheel() the mouse in pixels of the window, typed() the end of a box to type in.
template <class Screen> struct Run {
    Host host; Drums& d = *host.d; std::unique_ptr<Screen> s; std::vector<std::string> did; std::deque<std::pair<float, float>> been; /* where the mouse was */ int bad = 0, looks = 0; bool soon = false; std::string name;
    explicit Run(const std::string& n) : name(n) { d.setSampleRate(48000); d.follow = false; host.app = one(4); { std::lock_guard<std::mutex> g(d.edit); d.kit = factoryKit(0); } s = std::make_unique<Screen>(host); s->hands->did = &did; s->hands->meanwhile = [this] { sound(pick(3)); s->tick(); }; s->anew(); }
    DrumPanelImpl& p() { return *s->p; }
    void say(const char* f, ...) { char t[200]; va_list a; va_start(a, f); std::vsnprintf(t, sizeof t, f, a); va_end(a); did.push_back(t); }
    void sound(int blocks) { static float out[2][512]; float* o[2] = {out[0], out[1]}; for (int i = 0; i < blocks; ++i) d.render(o, 1, 512); }
    void still() { // what moves by itself comes to rest: the groove, the meters, the lamps
        if (p().typing) s->typed(false); d.transport(false, 0); d.panic(); for (int i = 0; i < 400 && (!i || d.outMeter[0] > 0 || d.outMeter[1] > 0); ++i) sound(4); for (int i = 0; i < 30; ++i) s->tick(); s->tick(); }
    bool compare(const std::string& where) {
        Sheet kept = s->look(); s->anew(); Sheet whole = s->look(); if (whole.empty()) { std::printf("FAIL  %s: an empty picture\n", where.c_str()); std::exit(3); } ++looks; const int n = kept.apart(whole); if (!n) return true;
        ++bad; std::printf("FAIL  %s: %d in %d..%d x %d..%d%s", where.c_str(), n, kept.box[0], kept.box[2], kept.box[1], kept.box[3], did.empty() ? "" : ", after:"); for (size_t i = did.size() > 16 ? did.size() - 16 : 0; i < did.size(); ++i) std::printf(" %s;", did[i].c_str()); std::printf("\n"); std::fflush(stdout);
        if (bad <= 6) { const std::string f = name + "-" + std::to_string(bad); kept.save(f + " in parts.ppm"); whole.save(f + " anew.ppm"); } return false;
    }
    void random();
    void work(int events) { for (int e = 1; e <= events; ++e) { random(); if (e % 9 == 0 || soon) { soon = false; if (one(2)) { s->up(); if (one(2)) s->leave(); } still(); s->show(DrumPanel::width(), DrumPanel::height()); compare("event " + std::to_string(e)); did.clear(); } } }
    void pages(int mine, int of) {
        static const struct { int button; const char* name; } all[] = {{DrumPanelImpl::BQuick, "Quick"}, {DrumPanelImpl::BSound, "Sound"}, {DrumPanelImpl::BPadTab, "Pad"}, {DrumPanelImpl::BMaster, "Master"}, {DrumPanelImpl::BTouchTab, "Touch"}, {DrumPanelImpl::BFlairTab, "Flair"}}; const float k = DrumPanel::scale();
        for (auto& page : all) {
            p().press(page.button); s->leave(); still(); std::map<int, uint64_t> drawn; std::set<std::pair<int, int>> seen; int was = -1;
            auto look = [&](float x, float y) { const int is = p().hover; if (is == was) return; const auto way = std::make_pair(was, is); was = is; s->tick(); if (!seen.insert(way).second) return;
                if (const auto i = drawn.find(is); i != drawn.end() && i->second == s->look().sum()) { ++looks; return; } compare(std::string(page.name) + ", the mouse at " + std::to_string((int)x) + " " + std::to_string((int)y)); drawn[is] = s->look().sum(); };
            for (int y = 1 + 3 * mine; y < DrumPanel::H; y += 3 * of) { for (int x = 1; x < DrumPanel::W; x += 3) { s->move(x * k, y * k, false); look((float)x, (float)y); } s->leave(); look(-1, (float)y); }
        }
    }
};
// The grooves whose last hit comes latest: its bar reaches the end of the field
static int lateGroove() {
    static const std::vector<int> all = [] { std::vector<std::pair<float, int>> v; auto p = std::make_unique<Pattern>(); for (const auto& g : kFactoryGrooves) { readGroove(g.number, *p); float at = 0; for (int i = 0; i < p->count; ++i) at = std::max(at, p->hit[i].at); v.push_back({(at + 1 - p->steps) / p->steps, g.number}); }
        std::sort(v.rbegin(), v.rend()); v.resize(std::min<size_t>(v.size(), 6)); std::vector<int> n; for (auto& i : v) n.push_back(i.second); return n; }(); return all[pick((int)all.size())];
}
template <class Screen> void Run<Screen>::random() {
    const float k = DrumPanel::scale(); float x = unit() * DrumPanel::W, y = unit() * DrumPanel::H; if (!been.empty() && one(4)) { x = been[pick((int)been.size())].first; y = been[pick((int)been.size())].second; } else { been.push_back({x, y}); if (been.size() > 10) been.pop_front(); }
    if (one(9)) { x = 492 + 62.f * pick(6) + 29; y = 32; } // the ways to the pages
    else if (one(3) && !p().ctls.empty()) { const int n = (int)p().ctls.size(); const Box& b = p().ctls[one(4) ? n - 1 - pick(std::min(n, 4)) : pick(n)].b; x = b.x + b.w / 2; y = b.y + b.h / 2; } // a knob, a button: hands go there more than elsewhere
    else if (one(3)) for (int i = 0; i < 40; ++i) if (const Box& b = p().btn[pick(DrumPanelImpl::kNumBtns)]; b.w > 0) { x = b.x + b.w / 2; y = b.y + b.h / 2; break; }
    const bool shift = one(8), ctrl = one(12); const int a = pick(52); if (a < 27) s->move(x * k, y * k, shift); // a mouse is there before it does anything
    if (a < 8) { say("mouse %.0f %.0f", x, y); }
    else if (a < 17) { const bool twice = one(8); say("click %.0f %.0f%s%s", x, y, ctrl ? " ctrl" : "", twice ? " twice" : ""); s->down(x * k, y * k, shift, ctrl, twice); if (one(3)) s->tick(); s->up(); if (p().typing && one(2)) { say("typing ends"); s->typed(p().typing == DrumPanelImpl::PadName || p().typing == DrumPanelImpl::Value ? one(2) : false); } soon |= one(2); }
    else if (a < 22) { say("drag %.0f %.0f", x, y); s->down(x * k, y * k, shift, false, false); for (int i = 1 + pick(7); i > 0; --i) { x += pick(121) - 60; y += pick(121) - 60; s->move(x * k, y * k, shift); if (one(2)) s->paint(); if (one(3)) s->tick(); } if (!one(5)) { say("  to %.0f %.0f", x, y); s->up(); } else say("  at %.0f %.0f, held", x, y); }
    else if (a < 24) { say("right click %.0f %.0f", x, y); s->right(x * k, y * k); }
    else if (a < 27) { const float n = one(2) ? 1.f : -1.f; say("wheel %.0f %.0f", x, y); for (int i = 1 + pick(5); i > 0; --i) s->wheel(x * k, y * k, n, shift); }
    else if (a < 29) { say("the mouse leaves"); s->leave(); }
    else if (a < 32) { const int q = one(6) ? kFxParam : one(6) ? kTouchParam + THumanize + pick(2) : pick(kNumParams); const float v = one(4) ? (float)pick(2) : unit(); say("the song moves %s to %.2f", paramName(q).c_str(), v); d.transport(true, unit() * 64); d.setByHost(q, v); }
    else if (a < 36) { say("notes"); for (int i = 1 + pick(4); i > 0; --i) d.tapNote(kFirstNote + pick(kPads), unit()); sound(1 + pick(6)); }
    else if (a == 36) { const int n = pick(kNumFactoryKits); say("the host picks kit %d", n); switchKit(d, factoryKit(n)); }
    else if (a == 37) { const int n = one(3) ? lateGroove() : kFactoryGrooves[pick(kNumFactoryGrooves)].number; say("groove %d", n); p().useGroove(n); d.grooveOn = true; sound(20 + pick(40)); }
    else if (a == 38) { say("another tempo"); d.setTempo(60.f + pick(140)); }
    else if (a < 43 && !p().ctls.empty()) { // between two ticks: a knob of this page moves, the one beside it lights up under the mouse and is drawn, or only the line at the bottom with its value is, and maybe the knob goes back
        const int c = pick((int)p().ctls.size()), q = p().param(c); const Box b = p().ctls[c].b, h = p().hintBox; if (q < 0) return; const float was = d.get(q), v = unit(); const bool back = one(2), line = one(3); say("the song moves %s to %.2f%s%s", paramName(q).c_str(), v, back ? " and back" : "", line ? ", the system asks for the bottom line" : "");
        x = b.x + b.w / 2 + (line || one(2) ? 0 : one(2) ? 76.f : -76.f); y = b.y + b.h / 2; if (line) { s->move(x * k, y * k, false); s->tick(); }
        d.transport(true, unit() * 64); d.setByHost(q, v); if (line) s->uncover({(int)(h.x * k), (int)(h.y * k), (int)(h.w * k), (int)(h.h * k)}); else { s->move(x * k, y * k, false); s->paint(); } if (back) d.setByHost(q, was); soon = true; }
    else if (a < 47) { // the same with what else moves by itself: the Play button, the line in the pattern, the FX state, the tempo
        const int what = pick(4); const bool was = d.grooveOn; const float fx = d.get(kFxParam), tempo = d.tempo(); static const char* const names[] = {"the groove starts or stops", "the line in the pattern", "the FX state", "the tempo"}; say("%s, and back", names[what]);
        const Box b = what == 0 ? p().btn[DrumPanelImpl::BGPlay] : what == 1 ? p().grooveBox : what == 2 ? p().btn[DrumPanelImpl::BFx + pick(kFxStates)] : p().btn[DrumPanelImpl::BKit];
        if (what < 2) { d.grooveOn = !was; if (what) sound(1 + pick(3)); } else if (what == 2) d.setByHost(kFxParam, (float)pick(kFxStates) / (kFxStates - 1)); else d.setTempo(60.f + pick(140));
        s->move((b.x + 5) * k, (b.y + 5) * k, false); s->paint(); if (what < 2) { d.grooveOn = was; if (what) sound(1); } else if (what == 2) d.setByHost(kFxParam, fx); else d.setTempo(tempo); soon = true; }
    else if (a == 47) { say("a late last hit, and another groove"); p().useGroove(lateGroove()); s->tick(); p().useGroove(kFactoryGrooves[pick(kNumFactoryGrooves)].number); soon = true; }
    else if (a == 48) { const int w = 20 + pick(300), h = 10 + pick(200); say("the system asks for %.0f %.0f, %d x %d", x, y, w, h); s->uncover({(int)(x * k), (int)(y * k), w, h}); }
    else if (a == 49) { const int w = 200 + pick(DrumPanel::width()), h = 200 + pick(DrumPanel::height()); say("only %d x %d of the window can be seen", w, h); s->show(w, h); }
    else { say("the clock"); sound(pick(3)); for (int i = pick(9); i > 0; --i) s->tick(); }
    if (!one(4)) s->paint(); if (!one(3)) s->tick();
}
template <class Screen> int run(int argc, char** argv) {
    if (argc > 4 && !std::strcmp(argv[1], "pages")) { settings["Scale"] = std::atoi(argv[4]); Run<Screen> r(std::string("page") + argv[2]); r.pages(std::atoi(argv[2]), std::max(1, std::atoi(argv[3]))); std::printf("every place at %s %%, part %d of %s: %d looks, %d failed\n", argv[4], std::atoi(argv[2]) + 1, argv[3], r.looks, r.bad); return r.bad > 0; }
    const int first = argc > 1 ? std::atoi(argv[1]) : 1, seeds = argc > 2 ? std::atoi(argv[2]) : 1, events = argc > 3 ? std::atoi(argv[3]) : 900; int bad = 0, looks = 0;
    for (int n = first; n < first + seeds; ++n) { dice.seed((unsigned)n); static const int size[] = {100, 100, 125, 150, 100, 125, 150, 200}; settings.clear(); settings["Scale"] = size[n % 8]; settings["Skin"] = pick(3); gScale = 0; gSkin = -1; Run<Screen> r("seed" + std::to_string(n)); r.work(events); bad += r.bad; looks += r.looks; }
    std::printf("seeds %d to %d, %d events each: %d looks, %d failed\n", first, first + seeds - 1, events, looks, bad); return bad > 0;
}
} // namespace paint
