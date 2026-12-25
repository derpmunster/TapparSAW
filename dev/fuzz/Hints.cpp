// Every text of the line at the bottom, on every page, for every instrument and every value a knob can show, measured with the window's own font: none may be wider than the line, or it ends in dots.
//   dev/fuzz/run.sh builds and runs it, with a copy of ui/Panel.cpp whose class is open (Open.cpp)
#define main windowMain
#include "PanelFuzz.cpp" // a window that is not there
#undef main
#include "Open.cpp"
int main() {
    home = getenv("HOME") ? getenv("HOME") : "/tmp"; for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); canClose = false; kept["Scale"] = 100; kept["Keyboard"] = 1; using P = PanelImpl;
    std::map<std::wstring, std::string> all; auto h = std::make_unique<Host>(); panel = Panel::create(nullptr, *h); auto* w = static_cast<P*>(panel); auto note = [&](const std::string& where) { all.emplace(w->hintText(), where); };
    for (int app = 0; app < 2; ++app) for (int m = 0; m < kNumInstruments; ++m) {
        h->app = app; h->fl = !app; h->ins.synth.set(InsModel, toNorm(InsModel, (float)m)); w->changed();
        for (int view : {P::VBrowse, P::VSynth, P::VSeq, P::VMorph, P::VFx, P::VUnison, P::VComp, P::VCtl, P::VOsc1, P::VOsc2, P::VOsc3}) for (int chop = 0; chop < (view == P::VSeq ? 2 : 1); ++chop) {
            w->chopPage = chop; w->editing = view; w->relayout(); const std::string page = "page " + std::to_string(view) + (chop ? ", Axechops" : "");
            for (int i = 0; i < (int)w->ctls.size(); ++i) { const int p = w->ctls[i].p; if ((w->ctls[i].view != view && w->ctls[i].view != P::VStrip) || (m && !(p >= Ins1 && p <= Ins6))) continue; const float was = w->shown[p]; w->hover = i; for (int k = 0; k <= 40; ++k) { w->shown[p] = k / 40.f; note(page + ", instrument " + std::to_string(m)); } w->shown[p] = was; }
            if (m) continue; for (int b = 0; b < P::BCount; ++b) { w->hover = 1000 + b; note(page); } for (int q : {2000, 2100, 2999, 3000, 3001, 3002, 3003}) { w->hover = q; note(page); } if (view == P::VSeq && !chop) for (int q = 0; q < 4 * kSeqSteps; ++q) for (int semi : {-24, -1, 0, 24, 99}) for (int arp = 0; arp < 2; ++arp) { w->shown[SeqMode] = (float)arp; Step st; st.on = semi < 99; st.semi = st.on ? semi : 0; st.slide = semi > 0; st.vel = 1; h->ins.synth.setStep(q % kSeqSteps, st); w->hover = P::kStepHover + q; note(page); } if (view == P::VOsc1) for (int q : {(int)P::kWaveHover, P::kBarHover + 31, (int)P::kWareHover}) { w->hover = q; note(page); } if (chop) for (int q = 4000; q < 4026; ++q) { w->hover = q; note(page); } w->hover = -1; note(page); w->overEq = true; note(page); w->overEq = false;
        }
    }
    const float room = w->hintBox().w; int wide = 0; float most = 0; for (auto& a : all) { const float x = type::width(a.first, type::Body); most = std::max(most, x); if (x > room) { ++wide; printf("FAIL  %.0f of %.0f, %s: %s\n", x, room, a.second.c_str(), utf8(a.first).c_str()); } }
    printf("%zu hints, the widest %.0f of %.0f, %d failed\n", all.size(), most, room, wide); return wide > 0;
}
