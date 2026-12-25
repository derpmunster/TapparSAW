// The whole window under random hands: clicks, drags, the wheel, right-clicks, every menu, typed values, the search box, dropped files, all pages and
// sizes, while an audio thread plays the same sound and the song jumps about. No screen: NullGdi.h stands in for the drawing calls and checks their numbers.
//   PanelFuzz <sessions> <seed> [events in a session]      Files go to $HOME/Documents, so run it with a HOME of its own (dev/fuzz/run.sh does).
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <thread>
#include "ui/MacGdi.h" // the one of this test, see run.sh
#include "ui/Panel.h"
using namespace engine; namespace fs = std::filesystem;
struct Dice { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float f() { return (u() & 0xFFFFFF) / 16777216.f; } int n(int k) { return k > 0 ? int(u() % (uint32_t)k) : 0; } bool one(int in) { return n(in) == 0; } };
static Dice dice{1}; static std::string home; static std::map<std::string, int> kept; static uint32_t now = 1000; static long menus = 0, picks = 0, typed = 0, files = 0; static std::vector<std::string> trace;
static void did(const char* f, float x = 0, float y = 0, float z = 0) { char b[96]; snprintf(b, sizeof b, "%s %.0f %.0f %.2f", f, x, y, z); trace.push_back(b); if (trace.size() > 40) trace.erase(trace.begin()); }

namespace platform {
int setting(const char* n, int def) { auto i = kept.find(n); return i == kept.end() ? def : i->second; }
void remember(const char* n, int v) { kept[n] = v; }
int displayPercent() { return 100; } int displayHeight() { return getenv("LOW") ? 700 : 2160; } /* LOW=1: a small screen, so the lower window without the list */ uint32_t ticks() { return now; }
std::string documents() { return home + "/Documents"; } std::string composed(const std::string& name) { return name; } std::wstring fromHost(const char* s) { return std::wstring(s, s + std::strlen(s)); } std::string desktop() { return home + "/Desktop"; }
void reveal(const std::string&) {} void revealFile(const std::string&) {} void beep() {}
static std::string board; std::string clipboardText() { return dice.one(4) ? std::string("TapparSAW preset\nCutoff = nan") : board; } bool copyText(const std::string& t) { board = t; return true; }
std::vector<std::string> midiInputs() { if (dice.one(3)) return {}; return {"A-PRO 1", "Something else"}; } std::vector<std::string> flMidiInputs() { return midiInputs(); }
const wchar_t* const kFonts[] = {L"A font", nullptr};
}
static std::string someFile(const char* ext) { // one that is there, a broken one, or none
    std::vector<std::string> all; for (const char* d : {"/Desktop", "/Documents"}) for (auto& e : fs::recursive_directory_iterator(home + d)) if (e.is_regular_file() && (dice.one(6) || e.path().extension() == ext)) all.push_back(e.path().string());
    ++files; return all.empty() || dice.one(8) ? home + "/not there" + ext : all[dice.n((int)all.size())];
}
struct Take : Microphone { std::vector<int16_t> d; uint32_t from = now; Take() { d.resize(44100 * 12); for (auto& x : d) x = (int16_t)(dice.u() >> 17); } size_t recorded() const override { return std::min<size_t>(d.size(), size_t(now - from) * 44); } const int16_t* data() const override { return d.data(); } bool full() const override { return recorded() == d.size(); } void stop() override {} };
std::unique_ptr<Microphone> Microphone::start() { if (dice.one(3)) return nullptr; return std::make_unique<Take>(); }

static Panel* panel = nullptr; static long closed = 0; static bool canClose = true; // the window under test
static void maybeClose() { if (panel && canClose && dice.one(40)) { ++closed; did("  the host closes the window meanwhile"); Panel* p = panel; panel = nullptr; p->destroy(); throw PanelGone(); } } // while a menu or a question is open, as PlatformWin.cpp and PlatformMac.mm tell it

struct Blank : PanelWindow { // a window that is not there
    PanelEvents& ev; int w, h; bool box = false, find = false; std::wstring inBox, inFind;
    Blank(PanelEvents& e, int w_, int h_) : ev(e), w(w_), h(h_) {}
    void* native() const override { return (void*)this; } void redraw() override {} void capture(bool) override {} void cursor(Cursor) override {} void resize(int a, int b) override { w = a; h = b; }
    int popup(const std::vector<MenuItem>& m, int x, int y) override {
        ++menus; std::vector<const MenuItem*> all; std::vector<const std::vector<MenuItem>*> open{&m};
        for (size_t i = 0; i < open.size(); ++i) for (auto& e : *open[i]) { if (e.text.size() > 400) { printf("FAIL  a menu entry of %zu letters\n", e.text.size()); abort(); } if (!e.sub.empty()) open.push_back(&e.sub); else if (!e.separator && !e.grayed && e.id) all.push_back(&e); }
        maybeClose(); if (all.empty() || dice.one(8)) return 0; const MenuItem* e = all[dice.n((int)all.size())]; did("  picks", (float)e->id, (float)x, (float)y); ++picks; return e->id;
    }
    void typeStart(const std::wstring& t, int, int, int, int) override { box = true; inBox = t; }
    std::wstring typeEnd() override { box = false; return inBox; }
    void searchStart(const std::wstring& t, int, int, int, int, const std::wstring&) override { find = true; inFind = t; } std::wstring searchText() const override { return inFind; } void searchBlur() override {} void searchEnd() override { find = false; }
    std::string askOpen(const std::vector<std::string>& e) override { maybeClose(); return dice.one(5) ? "" : someFile(("." + (e.empty() ? std::string("wav") : e[dice.n((int)e.size())])).c_str()); }
    std::string askSave(const std::string&, const std::string&, const std::string& e) override { maybeClose(); return dice.one(4) ? "" : dice.one(9) ? home + "/no such folder/x." + e : home + "/Desktop/" + std::to_string(dice.n(6)) + "." + e; }
    void message(const wchar_t*) override { maybeClose(); }
};
static Blank* window = nullptr; struct Closing : Blank { using Blank::Blank; ~Closing() override { if (window == this) window = nullptr; } }; // the one opened last
std::unique_ptr<PanelWindow> PanelWindow::open(void*, int w, int h, PanelEvents& e) { auto b = std::make_unique<Closing>(e, w, h); window = b.get(); return b; }

struct Host : PanelHost {
    Instrument ins; bool fl = false, app = false; int held = 0; std::mutex m; // every host of ours holds it while sound is made, and while the helpers come or go
    Instrument& instrument() override { return ins; } void beginEdit(int) override {} void edit(int p, float n) override { if (p < 0 || p >= NumParams || !std::isfinite(n)) { printf("FAIL  parameter %d is set to %g\n", p, n); abort(); } ins.synth.set(p, n); } void endEdit(int) override {} void stateChanged() override {}
    void setMulticore(bool on) override { std::lock_guard<std::mutex> l(m); ins.synth.setMulticore(on); } void resized(int, int) override {} bool usesPitchWheel() const override { return true; } bool insideFL() const override { return fl; } bool standalone() const override { return app; }
    void appMenu(std::vector<MenuItem>& m) override { MenuItem i; i.id = 20001; i.text = L"Sound card"; m.push_back(i); } double tempo() const override { return ins.synth.tempo(); } void setTempo(double b) override { if (!(b >= 20 && b <= 300)) { printf("FAIL  a tempo of %g\n", b); abort(); } ins.synth.setTempo(b); }
    int typingKeys() const override { return app ? 48 : -1; } int typingVelocity() const override { return app ? 100 : 0; } std::wstring typingLetter(int k) const override { return std::wstring(1, L'A' + k % 26); }
    bool toPianoRoll(const std::vector<ChopEvent>& e) override { return fl && !e.empty(); }
};

static void play(Host& h, std::atomic<bool>& stop, uint32_t seed, std::atomic<int>& bad) { // what the host's audio thread does
    Dice d{seed | 1}; Synth& s = h.ins.synth; int on[24]; int n = 0; double beat = 0; bool runs = false; std::vector<float> L(2048), R(2048);
    while (!stop) {
        const int len = 1 + d.n(d.one(5) ? 2047 : 512); std::unique_lock<std::mutex> l(h.m);
        if (d.one(6) && n < 24) { VoiceInput v; v.pitchCents = 100.f * (24 + d.n(80)); v.velocity = d.f(); v.gainL = v.gainR = .5f; const int k = s.noteOn(v); if (k >= 0) on[n++] = k; }
        if (n && d.one(5)) { const int k = d.n(n); s.noteOff(on[k]); on[k] = on[--n]; }
        if (d.one(200)) { while (n) s.noteOff(on[--n]); }
        if (d.one(60)) s.setBend(d.f() * 2 - 1); if (d.one(60)) s.setWheel(d.f()); if (d.one(90)) s.setPedal(d.one(2));
        if (d.one(80)) runs = !runs; if (d.one(50)) beat = d.n(64); s.setTransport(runs, beat); beat += len * s.tempo() / 60 / s.sampleRate();
        s.render(L.data(), R.data(), len); if (Synth::rescued.exchange(0)) L[0] = NAN; for (int i = 0; i < len; ++i) if (!std::isfinite(L[i]) || !std::isfinite(R[i]) || std::fabs(L[i]) > 4 || std::fabs(R[i]) > 4) { ++bad; printf("FAIL  a sample of %g, %g\n", L[i], R[i]); break; }
        l.unlock(); std::this_thread::sleep_for(std::chrono::microseconds(300));
    }
    while (n) s.noteOff(on[--n]);
}

static const wchar_t* const kTyped[] = {L"12", L"-5", L"0", L"1e9", L"-1e30", L"nan", L"inf", L"", L"   ", L"440 Hz", L"3 st", L"50 %", L"1/8", L"C#4", L"Song 4 bars", L"My own sound", L"a/b\\c:d*?", L"..", L"\u00c4\u00f6 \u4f60\u597d", L"x"};
static const wchar_t* const kSought[] = {L"", L"acid", L"piano", L"a", L"zzz", L"bass zither", L"  ", L"%s%n", L"supersaw trance", L"pads", L"hip-hop", L"-", L"drum and bass", L"&", L"303 lines", L"\u00c4\u00e4 s", L"ssss", L"e-piano  chords and"};
int main(int argc, char** argv) {
    const int sessions = argc > 1 ? atoi(argv[1]) : 20; const uint32_t seed = argc > 2 ? (uint32_t)atoi(argv[2]) : 1u; const int events = argc > 3 ? atoi(argv[3]) : 4000; home = getenv("HOME") ? getenv("HOME") : "/tmp";
    for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); { std::ofstream(home + "/Desktop/broken.tapparsaw") << "not a preset"; std::ofstream(home + "/Desktop/broken.wav") << "RIFF....WAVEfmt "; }
    { std::string w("RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x44\xac\0\0\x88\x58\x01\0\x02\0\x10\0data", 40); const uint32_t n = 44100; w.append((const char*)&n, 4); for (uint32_t i = 0; i < n / 2; ++i) { const int16_t v = (int16_t)(9000 * std::sin(i * .03) + 3000 * std::sin(i * .11)); w.append((const char*)&v, 2); } std::ofstream(home + "/Desktop/tone.wav", std::ios::binary) << w; }
    std::atomic<int> bad{0}; long did_ = 0;
    for (int r = 0; r < sessions && !bad; ++r) {
        dice.s = seed * 7919u + (uint32_t)r * 104729u + 1; kept.clear(); kept["Scale"] = (const int[]){100, 100, 125, 150, 200}[dice.n(5)]; kept["Skin"] = dice.n(4); kept["Keyboard"] = dice.one(2);
        auto h = std::make_unique<Host>(); h->fl = dice.one(2); h->app = !h->fl && dice.one(2); h->ins.synth.setSampleRate((const double[]){44100, 48000, 96000}[dice.n(3)]); h->ins.synth.setTempo(60 + dice.n(140)); if (dice.one(2)) h->ins.loadPreset(dice.n(kNumPresets));
        std::atomic<bool> stop{false}; std::thread audio(play, std::ref(*h), std::ref(stop), dice.u(), std::ref(bad)); Gdiplus::Graphics g; float x = 100, y = 100;
        auto h2 = std::make_unique<Host>(); h2->fl = h->fl; h2->app = h->app; Panel* second = dice.one(2) ? Panel::create(nullptr, *h2) : nullptr; Blank* beside = second ? window : nullptr; // another TapparSAW with its window open, that nobody touches
        panel = Panel::create(nullptr, *h);
        for (int e = 0; e < events && !bad; ++e, ++did_) {
            PanelEvents& ev = window->ev; const float W = (float)window->w, H = (float)window->h, sc = Panel::scale(); auto place = [&] { if (dice.one(4)) { static const int tabs[] = {715, 789, 870, 953, 1013, 1073, 415, 303, 526}; x = tabs[dice.n(9)] * sc; y = 36 * sc; } else { x = dice.f() * (W + 40) - 20; y = dice.f() * (H + 40) - 20; } };
            now += (uint32_t)dice.n(dice.one(20) ? 4000 : 60);
            if (beside && dice.one(4)) { beside->ev.onTimer(); beside->ev.onPaint(g, false); if (beside->w != Panel::width() || beside->h != Panel::height(h->app)) { printf("FAIL  the other window is %d x %d, not %d x %d\n", beside->w, beside->h, Panel::width(), Panel::height(h->app)); ++bad; } }
            try {
            switch (dice.n(20)) {
            case 0: case 1: case 2: case 3: case 4: case 5: place(); did("click", x / sc, y / sc); ev.onMove(x, y, false); if (dice.one(20)) { ev.onReset(x, y); break; } ev.onDown(x, y, dice.one(9), dice.one(9), dice.one(12)); ev.onUp(dice.one(40)); break;
            case 6: case 7: case 8: { place(); did("drag", x / sc, y / sc); ev.onDown(x, y, dice.one(8), dice.one(6), false); const float dx = (dice.f() - .5f) * 90, dy = (dice.f() - .5f) * 90; for (int k = 0, n = 1 + dice.n(14); k < n; ++k) { x += dx; y += dy; ev.onMove(x, y, dice.one(8)); if (dice.one(6)) { now += 33; ev.onTimer(); ev.onPaint(g, false); } } if (!dice.one(25)) ev.onUp(); break; }
            case 9: case 10: place(); did("right-click", x / sc, y / sc); ev.onRight(x, y); break;
            case 11: case 12: { place(); const float d = dice.f() * 8 - 4; did("wheel", x / sc, y / sc, d); if (dice.one(3)) for (int k = 0; k < 9; ++k) { if (!ev.onScroll(x, y, d * 12)) ev.onWheel(x, y, d * .12f, false); } else ev.onWheel(x, y, d, dice.one(4)); break; } // a wheel, or two fingers on a trackpad
            case 13: ev.onMove(dice.f() * W, dice.f() * H, false); if (dice.one(6)) ev.onLeave(); break;
            case 14: { if (window->find) window->inFind = kSought[dice.n((int)std::size(kSought))]; const int k = dice.n(7); did("key", (float)k); ev.onKey(k); break; } // from the search box, or straight to the window
            case 15: now += 9000; break; // a while without anything
            case 16: if (dice.one(12)) { const std::string f = someFile(dice.one(2) ? ".tapparsaw" : ".wav"); did(("drops " + f.substr(f.size() > 40 ? f.size() - 40 : 0)).c_str()); ev.onDrop(f); } break;
            case 17: if (dice.one(6)) { did("a preset comes from the host"); h->ins.loadPreset(dice.n(kNumPresets)); } else if (dice.one(6)) { const auto d = h->ins.save(); h->ins.load(d.data(), d.size()); did("the host loads the project"); } else { const int q = dice.n(NumParams); h->ins.synth.set(q, dice.f()); did("the host turns", (float)q); } break;
            default: ev.onTimer(); ev.onPaint(g, dice.one(6)); }
            if (window->box && !dice.one(5)) { const int k = dice.n(20); window->inBox = kTyped[k]; const bool ok = !dice.one(6); did(ok ? "types and presses Enter" : "types and gives up", (float)k); ++typed; ev.onTyped(ok); }
            } catch (const PanelGone&) {} // it was closed under a menu or a question
            if (dice.one(900) && panel) { did("closes and opens again"); Panel* p = panel; panel = nullptr; p->destroy(); if (window) { printf("FAIL  the window stays after closing\n"); ++bad; break; } }
            if (!panel) panel = Panel::create(nullptr, *h);
        }
        { Panel* p = panel; panel = nullptr; p->destroy(); } if (second) second->destroy(); stop = true; audio.join(); const auto d = h->ins.save(); auto two = std::make_unique<Instrument>(); if (!two->load(d.data(), d.size())) { printf("FAIL  session %d: its project does not load\n", r); ++bad; }
        for (int q = 0; q < NumParams; ++q) if (!std::isfinite(h->ins.synth.get(q)) || two->synth.get(q) != h->ins.synth.get(q)) { printf("FAIL  session %d: parameter %d is %g, saved %g\n", r, q, h->ins.synth.get(q), two->synth.get(q)); ++bad; break; }
        if (bad) for (auto& t : trace) printf("        %s\n", t.c_str());
    }
    printf("%d sessions, %ld events, %ld menus with %ld choices, %ld values typed, %ld files, %ld windows closed under a menu, %ld shapes drawn, %d failed\n", sessions, did_, menus, picks, typed, files, closed, Gdiplus::drawn, (int)bad); return bad;
}
