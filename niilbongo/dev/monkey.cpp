// The fault hunt's other half: NiilBongo's window used at random, by an impatient player with a host that never keeps still. The window's own
// code runs without a screen (NoGdi.h); menus, files, boxes and the clock are made up here. It looks for crashes, memory errors (monkey.sh checks
// always), knobs out of their range, edits the host was never told the end of, a lock that was not given back, and drawing at places that don't exist.
// Every run is told by its seed: monkey <seed> <steps> <folder of its own>. With MONKEY_TELLS set it prints everything it does.
#include "Desk.h"

struct Host : DrumHost {
    std::unique_ptr<Drums> d{new Drums}; std::map<int, int> open; bool fl = false, app = false; int pairs = kOutputs;
    Drums& drums() override { return *d; } bool insideFL() const override { return fl; } bool standalone() const override { return app; } int outputs() const override { return pairs; }
    void right(int p) { if (p < 0 || p >= kNumParams) fault("a parameter that doesn't exist"); }
    void beginEdit(int p) override { right(p); ++open[p]; } void endEdit(int p) override { right(p); if (--open[p] < 0) { fault("an edit ends that never began"); open[p] = 0; } }
    void edit(int p, float n) override { right(p); if (open[p] < 1) fault("a knob is turned without a beginning"); if (!(n >= 0 && n <= 1)) fault("the host is told a value outside 0 to 1"); d->set(p, n); }
    void stateChanged() override {} void kitChanged() override {} void resized(int, int) override {} void appMenu(std::vector<MenuItem>& m) override { m.insert(m.begin(), {{20000, L"Audio"}, {20001, L"MIDI"}}); } void appPick(int) override {}
    bool paramMenu(int, PanelWindow& w, int x, int y) override { if (chance(.5f)) return false; w.popup({{1, L"Link"}, {2, L"Reset"}}, x, y); return true; }
    bool toPianoRoll() override { Pattern p; { std::lock_guard<std::mutex> l(d->edit); p = d->groove; } wholeBars(p); return p.count > 0; }
    std::wstring padKey(int i) const override { return app ? std::wstring(1, (wchar_t)(L'A' + i)) : L""; }
} host;
static DrumPanel* panel = nullptr;

static void sound(int blocks) { static float out[kOutputs * 2][512]; float* o[kOutputs * 2]; for (int i = 0; i < kOutputs * 2; ++i) o[i] = out[i]; for (int b = 0; b < blocks; ++b) host.d->render(o, chance(.5f) ? 1 : kOutputs, 1 + pick(512)); }
static void outside() { // what the host and the clock do by themselves
    Drums& d = *host.d; const int a = pick(20);
    if (a < 8) { now += 15 + pick(chance(.1f) ? 5000 : 40); if (Paper::last) Paper::last->to.onTimer(); }
    else if (a < 13) sound(1 + pick(4));
    else if (a < 15) { if (Paper::last) Paper::last->paint(); }
    else if (a == 15) { const int k = pick(kNumFactoryKits); note("  (the host picks kit %d)", k); switchKit(d, factoryKit(k)); }
    else if (a == 16) { note("  (the host opens a project)"); static std::vector<uint8_t> kept; if (kept.empty() || chance(.4f)) kept = saveState(d); loadState(d, kept.data(), kept.size()); }
    else if (a == 17) { const int p = pick(kNumParams); d.set(p, unit()); }
    else if (a == 18) { d.transport(chance(.5f), unit() * 64); d.tapNote(kFirstNote + pick(64), unit()); }
    else d.setTempo(60 + pick(140));
}

static void shut() { panel->destroy(); panel = nullptr; }
static void act() {
    const int a = pick(100);
    if (a < 83) hands();
    else if (a < 85) { const int by = chance(.5f) ? 1 : -1; if (chance(.5f)) panel->moveKit(by); else panel->moveBank(by); note("the next kit or bank"); }
    else if (a < 86) { note("the window closes and opens again"); panel->destroy(); for (auto& o : host.open) if (o.second) { fault("the window closes in the middle of an edit"); o.second = 0; } if (chance(.3f)) { host.fl = chance(.5f); host.app = !host.fl && chance(.5f); host.pairs = host.app ? 1 : kOutputs; } panel = DrumPanel::create(nullptr, host); }
    else for (int i = 1 + pick(5); i > 0; --i) outside();
    after();
}

int main(int argc, char** argv) {
    seed = argc > 1 ? (uint32_t)std::strtoul(argv[1], nullptr, 10) : 1; const long steps = argc > 2 ? std::atol(argv[2]) : 3000; home = argc > 3 ? argv[3] : "/tmp/niilbongo-monkey/home"; g.seed(seed);
    filesOnTheDesk(); host.d->setSampleRate(44100); { std::lock_guard<std::mutex> l(host.d->edit); host.d->kit = factoryKit(pick(kNumFactoryKits)); } host.fl = seed % 3 == 0; host.app = seed % 3 == 1; host.pairs = host.app ? 1 : kOutputs;
    panel = DrumPanel::create(nullptr, host); Paper::last->paint();
    for (; step < steps && faults < 3; ++step) { act(); if (!panel) { panel = DrumPanel::create(nullptr, host); Paper::last->paint(); }
        if (!host.d->edit.try_lock()) { fault("the lock was not given back"); break; } host.d->edit.unlock(); if (!sane(host.d->kit)) { fault("a knob is out of its range"); switchKit(*host.d, factoryKit(0)); }
        for (auto& o : host.open) if (o.second) { char t[90]; std::snprintf(t, sizeof t, "the host was not told that an edit of %s ended", paramName(o.first).c_str()); fault(t); o.second = 0; } }
    panel->destroy(); std::printf("seed %u: %ld steps, %ld drawing calls, %d faults\n", seed, step, Gdiplus::drawn, faults); return faults != 0;
}
