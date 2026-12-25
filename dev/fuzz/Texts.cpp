// Every word in the window against its box and against the other words: is one wider than its place, cut short with dots, or written over another? Every page, instrument, preset, phrase and choice, and
// every knob at its ends.
//   dev/fuzz/window.sh builds and runs it, with a copy of ui/Panel.cpp whose class is open and tells what it writes (Open.cpp)
#include <string>
#include <vector>
struct Word { std::wstring s; float x, y, w, h, size; int align, style; bool over; };
static std::vector<Word> written; static std::vector<std::pair<std::wstring, float>> dotted;
#define TOLD(s, b, size, align, style) written.push_back({s, b.x, b.y, b.w, b.h, size, align, style, false});
#define DOTS(s, size, w) dotted.push_back({s, w});
#define main windowMain
#include "PanelFuzz.cpp" // a window that is not there
#undef main
#include "Open.cpp"
int main() {
    home = getenv("HOME") ? getenv("HOME") : "/tmp"; for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); canClose = false; kept["Scale"] = 100; kept["Keyboard"] = 1; using P = PanelImpl;
    auto h = std::make_unique<Host>(); Synth& s = h->ins.synth; panel = Panel::create(nullptr, *h); auto* w = static_cast<P*>(panel); std::map<std::string, std::pair<int, std::string>> wrong; long looks = 0, seen = 0; Gdiplus::Graphics g;
    auto say = [&](const std::string& what, const std::string& where) { auto& a = wrong[what]; if (!a.first++) a.second = where; };
    auto look = [&](const std::string& where) {
        written.clear(); dotted.clear(); w->changed(); window->ev.onPaint(g, true); ++looks; seen += (long)written.size(); char t[400];
        for (auto& d : dotted) if (d.first.size() < 31) say("cut short: \"" + utf8(d.first) + "\"", where); // a name of one's own may be longer than its place: the line at the bottom has all of it
        struct Ink { float x0, x1, y0, y1; const Word* w; }; std::vector<Ink> ink;
        for (auto& q : written) { if (q.s.empty() || q.s.find_first_not_of(L' ') == std::wstring::npos) continue; const float wide = type::width(q.s, q.size) * (q.style & Gdiplus::FontStyleBold ? 1.01f : 1.f), x0 = q.align == 0 ? q.x : q.align == 2 ? q.x + q.w - wide : q.x + (q.w - wide) / 2, mid = q.y + q.h / 2;
            if (wide > q.w + .5f) { snprintf(t, sizeof t, "wider than its box by %.0f of %.0f: \"%s\"", wide - q.w, q.w, utf8(q.s).c_str()); say(t, where); }
            ink.push_back({x0, x0 + wide, mid - .36f * q.size, mid + .36f * q.size, &q}); }
        std::sort(ink.begin(), ink.end(), [](const Ink& a, const Ink& b) { return a.x0 < b.x0; });
        for (size_t i = 0; i < ink.size(); ++i) for (size_t j = i + 1; j < ink.size() && ink[j].x0 < ink[i].x1 - 1; ++j) if (std::min(ink[i].y1, ink[j].y1) - std::max(ink[i].y0, ink[j].y0) > 1) {
            if (ink[i].w->s.size() == 1 && ink[j].w->s.size() == 1) continue; // two points of the equalizer at one place
            snprintf(t, sizeof t, "over each other: \"%s\" and \"%s\" at %.0f, %.0f", utf8(ink[i].w->s).c_str(), utf8(ink[j].w->s).c_str(), ink[j].x0, ink[j].y0); say(t, where); }
    };
    auto shown = [&](int p) { char v[64]; formatValue(p, s.get(p), v, sizeof v); return std::string(v); };
    auto page = [&](int view, bool more) { w->endTyping(false); w->chopPage = view == P::VSeq && more; w->harm = view >= P::VOsc1 && view <= P::VOsc3 && more; w->editing = view; w->relayout(); };
    const int views[] = {P::VBrowse, P::VSynth, P::VSeq, P::VMorph, P::VFx, P::VUnison, P::VComp, P::VCtl, P::VOsc1, P::VOsc2, P::VOsc3}; auto two = [](int v) { return v == P::VSeq || (v >= P::VOsc1 && v <= P::VOsc3) ? 2 : 1; };
    for (int app = 0; app < 2; ++app) { h->app = app; h->fl = !app; w->relayout();
        for (int m = 0; m < kNumInstruments; ++m) { s.set(InsModel, toNorm(InsModel, (float)m)); for (int v : views) for (int more = 0; more < two(v); ++more) { if (m && v != P::VSynth && v != P::VFx && v != P::VMorph) continue; page(v, more); look("page " + std::to_string(v) + (more ? ", second half" : "") + (app ? ", app" : "") + ", " + kInstruments[m]); } } s.set(InsModel, 0); }
    h->app = false; h->fl = true;
    for (int v : views) for (int more = 0; more < two(v); ++more) { page(v, more); std::vector<int> ps; for (auto& c : w->ctls) if (c.view == v || c.view == P::VStrip) ps.push_back(c.p); std::sort(ps.begin(), ps.end()); ps.erase(std::unique(ps.begin(), ps.end()), ps.end());
        for (int p : ps) { const float was = s.get(p); const ParamInfo& k = kParams[p]; const int n = k.kind == Kind::Choice ? (int)(k.hi - k.lo) : 6; for (int i = 0; i <= n; ++i) { s.set(p, (float)i / n); w->changed(); w->relayout(); look("page " + std::to_string(v) + (more ? ", second half" : "") + ", " + k.id + " " + shown(p)); } s.set(p, was); w->changed(); w->relayout(); } }
    page(P::VSynth, false); for (int p = 0; p < kNumPresets; ++p) { h->ins.loadPreset(p); w->changed(); look(std::string("preset ") + kPresets[p].name); }
    page(P::VBrowse, false); for (int from = 0; from < kNumPresets; from += 20) { w->top = from; w->all = true; look("the list of presets from " + std::to_string(from)); }
    for (int m : {0, (int)MGrand, (int)MTine, (int)MNylon, (int)MSingleCoil, (int)MHumbucker, (int)MBanjo, (int)MBass}) { // the phrases, each in the list and chosen, and every style
        s.set(InsModel, toNorm(InsModel, (float)m)); w->changed(); page(P::VSeq, true); w->chopQuery.clear(); w->cs.on = 1; w->cs.genre = w->cs.sub = w->cs.role = -1; w->pushChops(); w->chopRefilter(); const auto all = w->chopFound;
        for (int k = 0; k < (int)all.size(); k += m ? 7 : 1) { w->cs.chop = all[k]; w->chopShow(k); w->pushChops(); look(std::string("phrase ") + kChops[all[k]].name + " on " + kInstruments[m]); }
        for (int q = 0; q < kChopGenres; ++q) for (int k = -1; k < kChopSubCount[q]; ++k) for (int r = -1; r < (m ? 0 : kChopRoles); ++r) { w->cs.genre = q; w->cs.sub = k; w->cs.role = r; w->cs.page = 0; w->pushChops(); w->chopRefilter(); look(std::string("phrases of ") + kChopGenreNames[q] + (k < 0 ? "" : std::string(", ") + kChopSubNames[q][k])); }
    }
    s.setChops(ChopSettings()); s.set(InsModel, 0); w->changed();
    for (const wchar_t* n : {L"WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW", L"Extremely Long Name For A Sound", L"\u00C4\u00E4nekosken Yll\u00E4tt\u00E4v\u00E4 J\u00E4\u00E4"}) for (const char* c : {"My presets", "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW"}) { page(P::VBrowse, false); w->naming = P::NameSound; w->saveTo = c; w->named(n); w->homeOpen(); look("a preset of one's own with a long name"); for (int v : views) { page(v, false); look("page " + std::to_string(v) + ", a preset of one's own with a long name"); } }
    page(P::VBrowse, false); for (int k = 0; k < (int)w->colls.size(); ++k) { w->coll = k; w->buildRows(); w->refilter(); look("collection " + w->colls[k]); }
    { Imprint im = s.imprint.get(); std::memset(im.name, 'W', sizeof im.name - 1); im.name[sizeof im.name - 1] = 0; s.imprint.set(im); page(P::VMorph, false); look("a recording with a long name"); page(P::VSynth, false); look("Synth, a recording with a long name"); }
    for (int k = -2; k < kNumControllers; ++k) { controls::choose(k == -2 ? (int)controls::Standard : k == -1 ? (int)controls::Any : controls::idOf(k)); page(P::VCtl, false); look(std::string("controller ") + (k < 0 ? k == -2 ? "standard" : "any" : kControllers[k].name)); }
    for (auto& f : wrong) printf("%s  (%d times, first: %s)\n", f.first.c_str(), f.second.first, f.second.second.c_str()); printf("%ld pictures, %ld words, %zu failed\n", looks, seen, wrong.size()); return !wrong.empty();
}
