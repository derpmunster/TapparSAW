// A hand on NiilBongo's window (1.0.15). Every knob on every page answers to everything that a hand does with one: a drag, fine steps with Shift or Ctrl, also when the key comes in the middle of the drag, the
// wheel, a double click, Ctrl and a click to type, Alt and a click or the middle button to set it back, and the right button for the host's menu. Every button can be hit in its middle, every line at the bottom has the room it needs, and wherever a press
// does something the line at the bottom speaks of that place and not of knobs in general. Without a screen (NoGdi.h), over pads of every kit, in FL Studio, in a VST3 host and in the app: habits.sh, some seconds.
#include <cstdio>
#include <map>
#include <set>
#include "niilbongo/ui/DrumPanel.cpp" // habits.sh opens the class, so that everything in it can be asked
using namespace nb;

static uint32_t now = 1000; static std::map<std::string, int> settings; static std::string board; static std::string home = ".";
namespace platform {
int setting(const char* name, int otherwise) { const auto it = settings.find(name); return it == settings.end() ? otherwise : it->second; } void remember(const char* name, int value) { settings[name] = value; }
int displayPercent() { return 100; } uint32_t ticks() { return now; } std::string documents() { return home; } std::string desktop() { return home; } void reveal(const std::string&) {} void revealFile(const std::string&) {} void beep() {}
std::string clipboardText() { return board; } bool copyText(const std::string& t) { board = t; return true; } std::vector<std::string> midiInputs() { return {}; } std::vector<std::string> flMidiInputs() { return {}; }
extern const wchar_t* const kFonts[] = {L"Sans", nullptr};
}
struct Paper : PanelWindow { // a window that is not there: menus open and are closed again, a box stays open until the panel closes it
    PanelEvents& to; int menus = 0, boxes = 0, drags = 0; bool box = false, held = false; std::wstring typed; explicit Paper(PanelEvents& e) : to(e) { last = this; } static Paper* last;
    void* native() const override { return (void*)this; } void redraw() override {} void redrawArea(const Area&) override {} void capture(bool on) override { const bool was = held; held = on; if (was) to.onUp(true); /* as Windows does: a window that gives the mouse back is told, and so is one that takes it a second time */ } void cursor(Cursor) override {} void resize(int, int) override {}
    int popup(const std::vector<MenuItem>&, int, int) override { ++menus; return 0; } void typeStart(const std::wstring& t, int, int, int, int) override { box = true; ++boxes; typed = t; } std::wstring typeEnd() override { box = false; return typed; }
    void searchStart(const std::wstring&, int, int, int, int) override {} std::wstring searchText() const override { return L""; } void searchFocus() override {} void searchEnd() override {}
    std::string askOpen(const std::vector<std::string>&) override { return ""; } std::string askSave(const std::string&, const std::string&, const std::string&) override { return ""; } void message(const wchar_t*) override { ++menus; } void dragFile(const std::string&) override { ++drags; }
};
Paper* Paper::last = nullptr; std::unique_ptr<PanelWindow> PanelWindow::open(void*, int, int, PanelEvents& e) { return std::unique_ptr<PanelWindow>(new Paper(e)); }
struct Host : DrumHost {
    Drums d; bool fl = false, app = false; int began = 0, ended = 0, told = 0, asked = -1; bool inside = false; std::set<std::string>* wrong = nullptr;
    Drums& drums() override { return d; } bool insideFL() const override { return fl; } bool standalone() const override { return app; } int outputs() const override { return app ? 1 : kOutputs; }
    void beginEdit(int) override { ++began; } void endEdit(int) override { ++ended; } void edit(int p, float n) override { ++told; if (began != ended + 1) wrong->insert("a knob is turned without a beginning"); d.set(p, n); }
    void stateChanged() override {} void kitChanged() override {} void resized(int, int) override {} bool paramMenu(int p, PanelWindow&, int, int) override { asked = p; return true; } bool toPianoRoll() override { return true; }
};
static std::set<std::string>* cut = nullptr; static void fits(const wchar_t* t, float size, int style, float room) { if (type::width(t, size, style != 0) * type::kSpare > room + .5f) cut->insert("a text is cut off: " + std::string(t, t + std::wcslen(t))); }
int main() {
    std::set<std::string> wrong; long knobs = 0, buttons = 0, places = 0; using P = DrumPanelImpl; cut = &wrong; Gdiplus::textSeen = fits; std::set<std::wstring> read; Gdiplus::Graphics page0; static const char* const pages[] = {"Sound", "Pad", "Master", "Quick", "Flair", "Touch"};
    for (int where = 0; where < 3; ++where) {
        auto h = std::make_unique<Host>(); h->fl = where == 0; h->app = where == 2; h->wrong = &wrong; Drums& d = h->d; d.setSampleRate(48000); DrumPanel* const panel = DrumPanel::create(nullptr, *h); P* const w = static_cast<P*>(panel); Paper& win = *Paper::last; PanelEvents& ev = *w; const char* const in = where == 0 ? "FL Studio" : where == 1 ? "a VST3 host" : "the app";
        for (int k = 0; k < kNumFactoryKits; ++k) for (int turn = 0; turn < 3; ++turn) for (int tab : {(int)P::TabQuick, (int)P::TabSound, (int)P::TabPad, (int)P::TabMaster, (int)P::TabTouch, (int)P::TabFlair}) {
            switchKit(d, factoryKit(k)); w->endTyping(false); int pad = (k * 7 + turn * 23) % kPads; while (d.kit.pad[pad].empty()) pad = (pad + 1) % kPads; w->bank = pad / kPadsPerBank; w->sel = pad; w->layer = 0; w->tab = (P::Tab)tab; w->layout();
            const std::string page = std::string("page ") + pages[tab] + " in " + in; const float s = DrumPanel::scale(); w->hover = -1; const std::wstring general = w->hintText(); auto look = [&] { if (read.insert(w->hintText()).second) ev.onPaint(page0, true); }; look();
            for (int c = 0; c < (int)w->ctls.size(); ++c) {
                const P::Ctl k0 = w->ctls[c]; const float x = (k0.b.x + k0.b.w / 2) * s, y = (k0.b.y + k0.b.h / 2) * s; char name[80]; std::snprintf(name, sizeof name, "%s, knob %d (%d.%d)", page.c_str(), c, (int)k0.of, k0.field); auto fail = [&](const char* what) { wrong.insert(std::string(name) + ": " + what); };
                if (w->ctlAt(k0.b.x + k0.b.w / 2, k0.b.y + k0.b.h / 2) != c) { fail("something else lies over it"); continue; }
                ++knobs; const Kit kept = d.kit; auto back = [&] { d.kit = kept; w->endTyping(false); w->layout(); now += 1000; }; auto norm = [&] { return toNorm(w->field(c), *w->value(c)); };
                auto start = [&] { back(); const SoundField& f = w->field(c); float v = fromNorm(f, .5f); if (f.steps) v = f.lo + std::round((v - f.lo) / ((f.hi - f.lo) / f.steps)) * ((f.hi - f.lo) / f.steps); *w->value(c) = v; w->layout(); h->began = h->ended = h->told = 0; return norm(); };
                auto shut = [&] { const bool was = win.box; w->endTyping(false); return was; }; auto whole = [&] { if (h->began != h->ended || (w->param(c) >= 0 && h->began != 1)) fail("the host does not hear of one edit with a beginning and an end"); };
                ev.onMove(x, y, false); if (w->hintText() == general) fail("it has no line at the bottom"); look(); const SoundField f = w->field(c); const bool stepped = f.steps > 0;
                if (k0.kind == P::Switch) { const float a = start(); ev.onDown(x, y, false, false, false); ev.onUp(); if (norm() == a) fail("a click does not switch it"); back(); continue; }
                float a = start(); ev.onWheel(x, y, 1, false); const float coarse = norm() - a; if (coarse <= 0) fail("the wheel does not turn it up"); whole(); a = start(); ev.onWheel(x, y, -1, false); if (norm() >= a) fail("the wheel does not turn it down");
                if (!stepped) { a = start(); ev.onWheel(x, y, 1, true); const float fine = norm() - a; if (fine <= 0 || fine > coarse * .5f) fail("the wheel has no fine steps"); }
                auto drag = [&](bool shift, bool ctrl) { const float from = start(); ev.onDown(x, y, shift, ctrl, false); for (int i = 1; i <= 8; ++i) ev.onMove(x, y - 6 * i * s, shift || ctrl); ev.onUp(); return norm() - from; };
                const float way = drag(false, false); if (way <= 0) fail("a drag does not turn it"); whole(); if (shut()) fail("a drag opens the box for typing");
                for (int key = 0; key < 2; ++key) { const float slow = drag(!key, key); const char* const what[2][2] = {{"Shift and a drag has no fine steps", "Shift and a drag opens the box for typing"}, {"Ctrl and a drag has no fine steps", "Ctrl and a drag opens the box for typing"}}; if (!stepped && (slow <= 0 || slow > way * .5f)) fail(what[key][0]); if (shut()) fail(what[key][1]); if (!stepped) whole(); }
                { a = start(); ev.onDown(x, y, false, false, false); ev.onMove(x, y - 48 * s, false); const float before = norm(); ev.onMove(x, y - 49 * s, true); const float then = norm(); if (std::fabs(then - before) > (stepped ? 1.01f / f.steps : .02f)) fail("it jumps when Shift is pressed in the middle of a drag"); ev.onMove(x, y - 80 * s, true); const float slow = norm(); ev.onMove(x, y - 81 * s, false); if (std::fabs(norm() - slow) > (stepped ? 1.01f / f.steps : .02f)) fail("it jumps when Shift is let go in the middle of a drag"); ev.onUp(); whole(); }
                { a = start(); const float def = toNorm(f, w->defaultOf(c)); ev.onDown(x, y, false, false, false); ev.onUp(); ev.onDown(x, y, false, false, true); ev.onUp(); if (std::fabs(norm() - def) > 1e-4f) fail("a double click does not set it back"); shut();
                  start(); if (!ev.onReset(x, y) || std::fabs(norm() - def) > 1e-4f) fail("Alt and a click does not set it back"); whole(); if (shut()) fail("Alt and a click opens the box for typing"); }
                if (!stepped) { a = start(); ev.onDown(x, y, false, true, false); ev.onUp(); if (!win.box || w->typeCtl != c) fail("Ctrl and a click does not let you type"); else { win.typed = w->valueText(c); w->onTyped(true); if (std::fabs(norm() - a) > .01f) fail("the value it shows does not come back when it is typed"); } shut(); }
                { start(); h->asked = -1; win.menus = 0; ev.onRight(x, y); if (w->param(c) >= 0 ? h->asked != w->param(c) : win.menus != 1) fail("the right button opens no menu of its own"); }
                back();
            }
            for (int b = 0; b < P::kNumBtns; ++b) if (w->shown(b) && w->btn[b].w > 0) { const Box& q = w->btn[b]; const float x = q.x + q.w / 2, y = q.y + q.h / 2; ++buttons; const std::string who = page + ", button " + std::to_string(b); ev.onMove(3 * s, 300 * s, false); ev.onMove(x * s, y * s, false);
                if (w->hover != 2000 + b) wrong.insert(who + ": something else lies over it"); if (w->hintText() == general) wrong.insert(who + ": it has no line at the bottom"); look(); }
            if (k % 11 || turn) continue; // the empty places, some kits are enough
            auto whole = [&] { return std::make_tuple(saveState(d), (int)w->tab, w->bank, w->sel, w->layer, win.menus, win.boxes, win.drags, h->told, (int)w->typing, settings, d.played + (uint32_t)w->lit[w->sel]); };
            for (float y = 3; y < DrumPanel::H; y += 7) for (float x = 3; x < DrumPanel::W; x += 7) { ev.onMove(x * s, y * s, false); if (w->hintText() != general) continue; ++places; now += 1000; const auto was = whole(); ev.onDown(x * s, y * s, false, false, false); ev.onMove((x + 9) * s, (y + 9) * s, false); ev.onUp(); ev.onDown(x * s, y * s, false, false, true); ev.onUp(); ev.onWheel(x * s, y * s, 1, false); ev.onReset(x * s, y * s);
                if (whole() == was) continue; char who[160]; std::snprintf(who, sizeof who, "%s: a press at about %d, %d does something, and the line at the bottom speaks of knobs", page.c_str(), (int)x / 40 * 40, (int)y / 40 * 40); wrong.insert(who); w->endTyping(false); }
        }
        panel->destroy();
    }
    int n = 0; for (auto& f : wrong) if (++n <= 60) std::printf("FAIL  %s\n", f.c_str()); std::printf("%ld knobs tried, %ld buttons looked at and %ld empty places pressed, %zu failed\n", knobs, buttons, places, wrong.size()); return !wrong.empty();
}
