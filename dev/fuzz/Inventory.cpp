// Every control and button of every page, with its place and its hint, one line each: compare two versions to see that a new layout has lost nothing.
//   bash dev/fuzz/inventory.sh > list.tsv      page, height, what, name, x, y, w, h, hint
#define main windowMain
#include "PanelFuzz.cpp" // a window that is not there
#undef main
#include "Open.cpp"
int main() {
    home = getenv("HOME") ? getenv("HOME") : "/tmp"; for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d); canClose = false; kept["Scale"] = 100; kept["Keyboard"] = 1; using P = PanelImpl;
    auto h = std::make_unique<Host>(); Synth& s = h->ins.synth; panel = Panel::create(nullptr, *h); auto* w = static_cast<P*>(panel);
    static const struct { int view; const char* name; } pages[] = {{P::VBrowse, "Browser"}, {P::VSynth, "Synth"}, {P::VSeq, "Sequencer"}, {P::VMorph, "Morph"}, {P::VFx, "FX"}, {P::VUnison, "Unison"}, {P::VComp, "Compressor"}, {P::VCtl, "Controller"}, {P::VOsc1, "Wave editor"}};
    auto line = [&](const std::string& page, const char* what, const std::string& name, const Box& b, std::wstring t) { for (auto& c : t) if (c == L'\t' || c == L'\n') c = L' '; std::string u; for (wchar_t c : t) { if (c < 128) u += (char)c; else u += '?'; } std::printf("%s\t%d\t%s\t%s\t%g\t%g\t%g\t%g\t%s\n", page.c_str(), w->tall ? 1 : 0, what, name.c_str(), b.x, b.y, b.w, b.h, u.c_str()); };
    for (int tall = 0; tall < 2; ++tall) for (auto& pg : pages) for (int kind = 0; kind < (pg.view == P::VSeq || pg.view == P::VSynth ? 3 : 1); ++kind) {
        gList = tall; s.set(SeqMode, pg.view == P::VSeq && kind == 1 ? 1.f : 0.f); if (pg.view == P::VSynth) w->lfoTab = kind; w->chopPage = pg.view == P::VSeq && kind == 2; w->editing = pg.view; w->changed(); w->tall = tall; w->relayout();
        const std::string page = std::string(pg.name) + (pg.view == P::VSeq ? kind == 1 ? ", Arpeggiator" : kind == 2 ? ", Axechops" : ", Sequence" : pg.view == P::VSynth ? ", LFO " + std::to_string(kind + 1) : "");
        for (int b = 0; b < P::BCount; ++b) if (w->visible(b) && w->btn[b].w > 0) { w->hover = 1000 + b; line(page, "button", std::to_string(b), w->btn[b], w->hintText()); w->hover = -1; }
        for (auto& c : w->ctls) if (c.view == pg.view || c.view == P::VStrip) line(page, c.t == P::Select ? "list" : c.t == P::Slider ? "slider" : "knob", kParams[c.p].id, c.b, kHints[c.p]);
    }
    return 0;
}
