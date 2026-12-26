// Every button has to have a hint, and every control on every page has to answer to everything a hand does with a knob: a drag, the wheel, a double click, Ctrl and a click to type, Ctrl and a drag for fine steps,
// Alt and a click or the middle button to set it back, and the right button for the host's menu. Until 1.16 the Variance knob on the Axechops page knew neither the wheel nor the double click.
//   dev/fuzz/run.sh builds and runs it, with a copy of ui/Panel.cpp whose class is open (Open.cpp)
#define main windowMain
#include "PanelFuzz.cpp" // a window that is not there
#undef main
#include "Open.cpp"
struct Asked : Host { int asked = -1; bool paramMenu(int p, PanelWindow&, int, int) override { asked = p; return true; } };
int main() {
    home = getenv("HOME") ? getenv("HOME") : "/tmp"; for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); canClose = false; kept["Scale"] = 100; kept["Keyboard"] = 1; using P = PanelImpl;
    auto h = std::make_unique<Asked>(); Synth& s = h->ins.synth; panel = Panel::create(nullptr, *h); auto* w = static_cast<P*>(panel); std::map<std::string, std::string> wrong; long tried = 0, buttons = 0; std::map<int, int> seen;
    for (int model : {0, 4, 12, 27}) for (int mode = 0; mode < 2; ++mode) for (int view : {P::VBrowse, P::VSynth, P::VSeq, P::VMorph, P::VFx, P::VUnison, P::VComp, P::VCtl, P::VOsc1, P::VOsc2, P::VOsc3}) for (int chop = 0; chop < (view == P::VSeq ? 2 : 1); ++chop) {
        s.set(InsModel, toNorm(InsModel, (float)model)); s.set(SeqMode, (float)mode); w->changed(); w->endTyping(false); w->chopPage = chop; w->editing = view; w->relayout(); const auto all = w->ctls;
        for (int b = 0; b < P::BCount; ++b) if (w->visible(b) && w->btn[b].w > 0) { // every button can be hit in its middle, and the line at the bottom says what it does
            const Box& q = w->btn[b]; ++buttons; const std::string who = "page " + std::to_string(view) + (chop ? ", Axechops" : "") + ", button " + std::to_string(b); if (w->buttonAt(q.x + q.w / 2, q.y + q.h / 2) != b) wrong.emplace(who + ": something else lies over it", ""); w->hover = 1000 + b; if (w->hintText().empty()) wrong.emplace(who + ": no hint", ""); w->hover = -1;
        }
        for (int i = 0; i < (int)all.size(); ++i) {
            const auto& c = all[i]; if (c.view != view && c.view != P::VStrip) continue; const int p = c.p; float x = c.b.x + c.b.w / 2; const float y = c.b.y + c.b.h / 2, home = s.get(p); auto start = [&](float v) { s.set(p, v); w->changed(); if (c.t == P::Split) x = w->splitX(c); return s.get(p); }; if (c.t == P::Split) x = w->splitX(c); if (w->ctlAt(x, y) < 0) continue; // out of use now
            const std::string who = "page " + std::to_string(view) + (chop ? ", Axechops" : "") + ", " + kParams[p].id; auto fail = [&](const char* what) { wrong.emplace(who + ": " + what, ""); }; if (w->ctlAt(x, y) != i || w->buttonAt(x, y) >= 0) { fail("something else lies over it"); continue; }
            PanelEvents& ev = window->ev; const ParamInfo& k = kParams[p]; const bool list = c.t == P::Select, steps = k.kind == Kind::Choice || isCount(p) || p == O2Semi || p == O3Semi || P::isSync(p); const float mid = k.kind == Kind::Choice ? std::ceil(k.hi / 2) / k.hi : .43f, def = defaultNorm(p);
            auto click = [&](bool ctrl, bool twice) { ev.onDown(x, y, false, ctrl, twice); ev.onUp(); }; auto drag = [&](bool ctrl) { ev.onDown(x, y, false, ctrl, false); for (int j = 1; j < 6; ++j) ev.onMove(x + j * 5, y - j * 5, ctrl); ev.onUp(); }; auto shut = [&] { const bool open = window->box; w->endTyping(false); window->box = false; return open; };
            ++tried; ++seen[p]; now += 1000; float a = start(mid); ev.onWheel(x, y, 1, false); const float coarse = std::fabs(s.get(p) - a); if (coarse < 1e-5f) fail("the wheel does nothing");
            if (!steps) { a = start(mid); ev.onWheel(x, y, 1, true); const float fine = std::fabs(s.get(p) - a); if (fine < 1e-6f || fine > coarse * .5f) fail("no fine steps on the wheel"); }
            float way = 0; if (!list) { a = start(mid); drag(false); way = std::fabs(s.get(p) - a); if (way < 1e-5f) fail("a drag does nothing"); if (shut()) fail("a drag opens the box for typing"); }
            if (!list && c.t != P::Ruler && c.t != P::Fader) { start(mid); click(false, false); click(false, true); if (std::fabs(s.get(p) - def) > 1e-4f) fail("a double click does not set it back"); shut(); }
            now += 1000; start(mid); h->asked = -1; ev.onRight(x, y); if (h->asked != p) fail("the right button asks for another menu");
            if (!list) { start(mid); click(true, false); if (!window->box || w->typing != p) fail("Ctrl and a click does not let you type"); shut(); }
#ifndef BEFORE_117
            if (!list) { a = start(mid); drag(true); const float slow = std::fabs(s.get(p) - a); if (shut()) fail("Ctrl and a drag opens the box for typing"); if (!steps && (c.t == P::Knob || c.t == P::Slider) && (slow < 1e-6f || slow > way * .5f)) fail("Ctrl and a drag is not finer"); }
            start(mid); if (!ev.onReset(x, y) || std::fabs(s.get(p) - def) > 1e-4f) fail("Alt and a click does not set it back");
#endif
            if (w->ctls.size() != all.size()) { w->changed(); w->relayout(); } // a list may bring other knobs
            start(home); if (w->editing != view) { fail("the page has changed"); w->editing = view; w->relayout(); }
        }
    }
    { // the points of the equalizer, the mod wheel under the window and the app's tempo have habits of their own
        w->endTyping(false); w->editing = P::VFx; w->relayout(); PanelEvents& ev = window->ev; auto at = [&](int k) { w->changed(); return std::make_pair(w->pointX(k), w->pointY(k)); }; auto freq = [&](int k) { return s.get(P::kEqPoints[k].freq); };
        for (int k = 0; k < P::kPoints6; ++k) for (int way = 0; way < 3; ++way) {
            const int f = P::kEqPoints[k].freq; s.set(f, k < 3 ? .3f + .05f * k : .6f + .05f * k); auto [x, y] = at(k); if (w->pointAt(x, y) != k) { s.set(f, defaultNorm(f)); continue; } const float a = freq(k); ++tried; const std::string who = "point " + std::to_string(k) + " of the equalizer: ";
            ev.onDown(x, y, false, false, false); ev.onMove(x + 20, y - 10, false); ev.onUp(); if (std::fabs(freq(k) - a) < 1e-4f) wrong.emplace(who + "a drag does nothing", ""); std::tie(x, y) = at(k); now += 1000;
            if (way == 0) { ev.onDown(x, y, false, false, false); ev.onUp(); ev.onDown(x, y, false, false, true); ev.onUp(); } else if (way == 1) ev.onDown(x, y, false, true, false), ev.onUp();
#ifndef BEFORE_117
            else ev.onReset(x, y);
#endif
            if (way != 1 && std::fabs(freq(k) - defaultNorm(f)) > 1e-4f) wrong.emplace(who + (way ? "Alt and a click does" : "a double click does") + " not set it back", ""); s.set(f, defaultNorm(f));
        }
    }
    { // the pictures under the Synth page follow every setting they show while it moves, not only when the hand lets go (1.19: until then the four curves waited for that)
        w->endTyping(false); w->editing = P::VSynth; w->relayout(); /* the lower window for a small screen has no pictures there */ auto hits = [&](int p, int box) { s.set(p, .37f); w->changed(); w->all = false; w->damage.clear(); s.set(p, .71f); w->changed(); const auto b = w->curveBox(box); bool in = w->all; for (const auto& d : w->damage) in |= d.x <= b.x && d.y <= b.y && d.x + d.w >= b.x + b.w && d.y + d.h >= b.y + b.h; s.set(p, defaultNorm(p)); ++tried; return in; };
        if (w->tall) for (int p = FAtt; p <= ARel; ++p) if (!hits(p, p >= AAtt)) wrong.emplace(std::string(kParams[p].id) + ": its picture does not follow", ""); if (w->tall) for (int p = FAttC; p <= ADecC; ++p) if (!hits(p, p >= AAttC)) wrong.emplace(std::string(kParams[p].id) + ": its picture does not follow", "");
    }
    { // a click on a preset plays one note, C3 (36) for a bass and C5 (60) for the rest, and never a melody; what plays a pattern of its own still does (1.19)
        int one = 0; for (int i = 1; i < kNumPresets; ++i) { h->ins.loadPreset(i); w->changed(); const auto v = w->heard(false); const bool own = s.get(SeqOn) > .5f || s.chops().on; if (own) { if (v.empty()) wrong.emplace(std::string(kPresets[i].name) + ": a click plays nothing", ""); continue; } ++one;
            if (v.size() != 1 || v[0].note != (kPresets[i].category == 0 ? 36 : 60)) wrong.emplace(std::string(kPresets[i].name) + ": a click plays more than its one note, or another", ""); }
        if (one < 900) wrong.emplace("too few presets that play one note", ""); h->ins.loadPreset(0); w->changed();
        for (auto [d, high, want] : {std::array<int, 3>{100, 1080, 100}, {150, 1440, 150}, {100, 2160, 125}, {150, 2160, 187}, {200, 2160, 202}, {200, 1800, 200}, {125, 2160, 156}}) if (Panel::firstPercent(d, high) != want) wrong.emplace("the first size at " + std::to_string(d) + " % on " + std::to_string(high) + " lines is " + std::to_string(Panel::firstPercent(d, high)), "");
    }
    { // presets that took American names in 1.19: favorites and projects with the old ones still find them, and a star can be taken away again
        const std::string f = PanelImpl::favFile(); fs::create_directories(fs::path(f).parent_path()); { std::ofstream o(f); o << "Factory/Warm Analogue\nFactory/Night Drive\n"; } w->loadFavs(); w->buildRows(); auto row = [&](const char* n) -> P::Row& { for (auto& r : w->rows) if (r.name == n) return r; return w->rows[0]; };
        if (!w->isFav(row("Warm Analog")) || !w->isFav(row("Night Drive"))) wrong.emplace("a favorite under its old name is lost", ""); w->toggleFav(row("Warm Analog")); w->loadFavs(); if (w->isFav(row("Warm Analog")) || w->favs.size() != 1) wrong.emplace("a star under an old name can't be taken away", "");
        std::snprintf(h->ins.name, sizeof h->ins.name, "Harbour Light"); if (!w->presetIndex() || std::strcmp(kPresets[w->presetIndex()].name, "Harbor Light")) wrong.emplace("a project with an old name does not find its preset", ""); h->ins.loadPreset(0); w->changed();
    }
    long places = 0;
    { // wherever a press does something, the line at the bottom speaks of that place and not of knobs in general
        w->endTyping(false); PanelEvents& ev = window->ev; w->under(-1, false); const std::wstring general = w->hintText(); auto now_ = [&] { return std::make_tuple(h->ins.save(), w->editing, w->chopPage, w->kbShown, controls::state().teach.load(), w->pick, w->top, w->naming); };
        for (int view : {P::VBrowse, P::VSynth, P::VSeq, P::VMorph, P::VFx, P::VUnison, P::VComp, P::VCtl, P::VOsc1, P::VOsc2, P::VOsc3}) for (int more = 0; more < (view == P::VSeq || view >= P::VOsc1 && view <= P::VOsc3 ? 2 : 1); ++more) { // the other half of a page: Axechops, and the harmonics of a wave
            auto open = [&] { w->endTyping(false); w->chopPage = view == P::VSeq && more; w->harm = view != P::VSeq && more; w->editing = view; w->relayout(); }; open();
            for (float y = 3; y < P::H + 108; y += 7) for (float x = 3; x < P::W; x += 7) {
                ev.onMove(x, y, false); if (w->hintText() != general) continue; ++places; now += 1000; const auto was = now_(); ev.onDown(x, y, false, false, false); ev.onMove(x + 9, y + 9, false); ev.onUp(); if (now_() == was) continue;
                char who[120]; snprintf(who, sizeof who, "page %d%s: a press at about %d, %d does something, and the line at the bottom speaks of knobs", view, more ? ", second half" : "", (int)x / 40 * 40, (int)y / 40 * 40); wrong.emplace(who, ""); open();
            }
        }
    }
    for (auto& f : wrong) printf("FAIL  %s\n", f.first.c_str()); printf("%ld controls tried, %zu different ones, %ld buttons looked at and %ld empty places pressed, %zu failed\n", tried, seen.size(), buttons, places, wrong.size()); return !wrong.empty();
}
