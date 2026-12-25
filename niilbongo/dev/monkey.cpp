// The fault hunt's other half: NiilBongo's window used at random, by an impatient player with a host that never keeps still. The window's own
// code runs without a screen (NoGdi.h); menus, files, boxes and the clock are made up here. It looks for crashes, memory errors (monkey.sh checks
// always), knobs out of their range, edits the host was never told the end of, a lock that was not given back, and drawing at places that don't exist.
// Now and then it looks at Undo and Redo: they lead there and back to the byte, whatever the song automates meanwhile (thereAndBack).
// The player's own kits and sounds are looked at after every step: no file of the library changes unless "Replace it" was picked, or the kit that plays was saved again (library).
// Every run is told by its seed: monkey <seed> <steps> <folder of its own>. With MONKEY_TELLS set it prints everything it does.
#include "Desk.h"

struct Host : DrumHost {
    std::unique_ptr<Drums> d{new Drums}; std::map<int, int> open; bool fl = false, app = false; int pairs = kOutputs;
    Drums& drums() override { return *d; } bool insideFL() const override { return fl; } bool standalone() const override { return app; } int outputs() const override { return pairs; }
    void right(int p) { if (p < 0 || p >= kNumParams) fault("a parameter that doesn't exist"); }
    void beginEdit(int p) override { right(p); ++open[p]; } void endEdit(int p) override { right(p); if (--open[p] < 0) { fault("an edit ends that never began"); open[p] = 0; } }
    std::vector<int> turned; void edit(int p, float n) override { right(p); turned.push_back(p); if (open[p] < 1) fault("a knob is turned without a beginning"); if (!(n >= 0 && n <= 1)) fault("the host is told a value outside 0 to 1"); d->set(p, n); }
    void stateChanged() override {} void kitChanged() override {} void resized(int, int) override {} void appMenu(std::vector<MenuItem>& m) override { m.insert(m.begin(), {{20000, L"Audio"}, {20001, L"MIDI"}}); } void appPick(int) override {}
    bool paramMenu(int, PanelWindow& w, int x, int y) override { if (chance(.5f)) return false; w.popup({{1, L"Link"}, {2, L"Reset"}}, x, y); return true; }
    bool toPianoRoll() override { Pattern p; { std::lock_guard<std::mutex> l(d->edit); p = d->groove; } wholeBars(p); return p.count > 0; }
    std::wstring padKey(int i) const override { return app ? std::wstring(1, (wchar_t)(L'A' + i)) : L""; }
} host;
static DrumPanel* panel = nullptr;

static void asItPlays(const fs::path& f) { // 1.0.15: a pad that is dragged out sounds as it plays, its echo in the song's tempo
    if (f.extension() != ".wav") return; Drums& d = *host.d; const auto k = std::make_unique<Kit>(d.kit); const auto file = readFile(f.u8string(), 64u << 20); bool same = false;
    for (int i = 0; i < kPads && !same; ++i) if (!k->pad[i].empty() && f.stem().u8string().rfind(safeName((std::string(k->name) + " - " + k->pad[i].name).c_str()), 0) == 0) same = file == wavOf(renderPad(*k, i, 1, 48000, 12, d.tempo()), 48000);
    if (!same) fault("a pad that is dragged out doesn't sound as it plays");
}
static void sound(int blocks) { static float out[kOutputs * 2][512]; float* o[kOutputs * 2]; for (int i = 0; i < kOutputs * 2; ++i) o[i] = out[i]; for (int b = 0; b < blocks; ++b) host.d->render(o, chance(.5f) ? 1 : kOutputs, 1 + pick(512)); }
static std::vector<Kit*> minded; static std::vector<int> sung; static bool brought = false, stood = false; // kits of thereAndBack that the song's automation counts for, the knobs that moved, whether the host brought a whole kit, and whether it turned a knob while the song stood
static void sing() { // the song moves a knob
    const int p = chance(.15f) ? kFxParam : pick(kNumParams); const float v = unit(); host.d->transport(true, unit() * 64); const float was = host.d->real(p); host.d->setByHost(p, v); sung.push_back(p); /* a value that changes nothing is not noticed: many hosts send every value again and again */ note("  (the song moves %s to %.3f)", paramName(p).c_str(), v);
    if (host.d->real(p) != was) for (Kit* k : minded) if (p == kFxParam) k->applyFx((int)std::lround(fromNorm(kFxField, v))); else *paramPtr(*k, p) = fromNorm(paramField(p), v);
}
static void library(); static void elsewhere(); // the first runs before the host brings in a kit, too: what has been written until then belongs to the one that plays
static void outside() { // what the host and the clock do by themselves
    Drums& d = *host.d; const int a = pick(20); diskNow(); if (chance(.004f)) elsewhere();
    if (a < 8) { now += 15 + pick(chance(.1f) ? 5000 : 40); if (Paper::last) Paper::last->to.onTimer(); }
    else if (a < 13) sound(1 + pick(4));
    else if (a < 15) { if (Paper::last) Paper::last->paint(); }
    else if (a == 15) { const int k = pick(kNumFactoryKits); library(); note("  (the host picks kit %d)", k); switchKit(d, factoryKit(k)); brought = true; }
    else if (a == 16) { library(); note("  (the host opens a project)"); brought = true; static std::vector<uint8_t> kept; if (kept.empty() || chance(.4f)) kept = saveState(d); loadState(d, kept.data(), kept.size()); }
    else if (a == 17) { if (chance(.5f)) sing(); else { d.transport(false, 0); const int p = pick(kNumParams); note("  (the host turns %s)", paramName(p).c_str()); d.setByHost(p, unit()); stood = true; } }
    else if (a == 18) { d.transport(chance(.5f), unit() * 64); d.tapNote(kFirstNote + pick(64), unit()); }
    else d.setTempo(60 + pick(140));
}

static void shut() { panel->destroy(); panel = nullptr; }
// The host closes the window, now and then in the middle of a turn, and opens the next one, which goes on where the last one was
static void reopen(bool held, bool sings, bool elsewhere = false) {
    note("the window closes%s and opens again", held ? " in the middle of a turn" : ""); const int bank = panel->bankShown(); if (Paper* w = held ? Paper::last : nullptr) { const float s = DrumPanel::scale(), x = (530 + 76 * pick(7)) * s, y = (208 + 120 * pick(3)) * s; w->to.onDown(x, y, false, false, false); if (Paper::last == w) w->to.onMove(x, y - 100 * unit() * s, false); }
    if (!panel) { panel = DrumPanel::create(nullptr, host); return; } // a message was open, and the host has closed the window by itself
    panel->destroy(); for (auto& o : host.open) if (o.second) { fault("the window closes in the middle of an edit"); o.second = 0; }
    if (elsewhere) { host.fl = chance(.5f); host.app = !host.fl && chance(.5f); host.pairs = host.app ? 1 : kOutputs; }
    if (sings) sing(); panel = DrumPanel::create(nullptr, host); if (panel->bankShown() != bank) fault("the next window shows another bank");
}
// Whatever the hand did, Undo leads back to where the kit was, to the byte, and Redo to where it went. What the song moves meanwhile (automation) is no
// step of its own: both ends have it.
static std::vector<uint8_t> whole(Kit k) { k.captureFx(k.fxs[k.fxIndex()]); std::vector<uint8_t> v = saveKit(k); const auto* a = (const uint8_t*)&k.aggro; v.insert(v.end(), a, a + sizeof k.aggro); putRest(v, k); putKey(v, k); return v; } // all that a project keeps of a kit (never the kit itself byte by byte: there are holes between its members)
static int bytesApart(const Kit& a, const Kit& b) { const auto x = whole(a), y = whole(b); int n = (int)(std::max(x.size(), y.size()) - std::min(x.size(), y.size())); for (size_t i = 0; i < std::min(x.size(), y.size()); ++i) n += x[i] != y[i]; return n; }
static std::string apart(Kit a, Kit b) { // what differs between two kits, for the report
    std::string s = std::strcmp(a.name, b.name) ? std::string(a.name) + " or " + b.name + "; " : ""; char t[120]; int n = 0; for (int p = 0; p < kNumParams; ++p) if (const float x = *paramPtr(a, p), y = *paramPtr(b, p); x != y && ++n < 6) { std::snprintf(t, sizeof t, "%s %g or %g; ", paramName(p).c_str(), x, y); s += t; }
    for (int f = 0; f < kFxStates; ++f) if (std::memcmp(&a.fxs[f], &b.fxs[f], sizeof a.fxs[f])) { std::snprintf(t, sizeof t, "the effects kept for state %d; ", f); s += t; }
    std::snprintf(t, sizeof t, "%d knobs in all", n); s += t; int m = 0; auto one = [&](int i, const char* what, float x, float y) { if (x != y && ++m < 9) { std::snprintf(t, sizeof t, "; pad %c%d %s %g or %g", 'A' + i / kPadsPerBank, i % kPadsPerBank + 1, what, x, y); s += t; } };
    for (int i = 0; i < kPads; ++i) { const Pad &x = a.pad[i], &y = b.pad[i]; if (std::strcmp(x.name, y.name)) s += std::string("; the name of a pad ") + x.name + " or " + y.name; for (int f = 0; f < PadFx::kCount; ++f) one(i, kPadFields[f].name, (&x.fx.level)[f], (&y.fx.level)[f]); for (int l = 0; l < kLayers; ++l) for (int f = 0; f < Sound::kCount; ++f) one(i, kSoundFields[f].name, (&x.layer[l].model)[f], (&y.layer[l].model)[f]); }
    if (a.kind != b.kind || a.room != b.room || a.even != b.even || std::memcmp(a.aggroTrim, b.aggroTrim, sizeof a.aggroTrim)) { std::snprintf(t, sizeof t, "; kind %d or %d, room %d or %d, even %d or %d", a.kind, b.kind, a.room, b.room, a.even, b.even); s += t; }
    std::snprintf(t, sizeof t, "; %d bytes", bytesApart(a, b)); return s + t; // more than the names above: a 0 with a sign, or what stands behind the end of a name
}
static void thereAndBack() {
    Paper* w = Paper::last; if (!w || w->typing || w->searching) return;
    auto here = [&] { return Paper::last == w && !w->typing && !w->searching; }; auto rest = [&] { now += 4000; for (int i = 0; i < 14; ++i) { now += 33; w->to.onTimer(); } }; // the window looks at the kit at every sixth tick, and takes a step once two looks agree
    auto button = [&](float x) { const float s = DrumPanel::scale(); w->to.onDown(x * s, 32 * s, false, false, false); w->to.onUp(); }; int least = 1 << 30; std::string nearest; auto is = [&](const Kit& k) { const int n = bytesApart(host.d->kit, k); if (n < least) { least = n; nearest = n ? apart(host.d->kit, k) : ""; } return n == 0; };
    rest(); if (!here()) return; Kit a = host.d->kit, b; minded = {&a}; sung.clear(); host.turned.clear(); brought = stood = undid = false; note("there and back:"); hands(); if (Paper::last == w && w->typing) w->to.onTyped(chance(.8f)); library();
    auto again = [&] { if (chance(.1f) && here()) { reopen(false, chance(.3f)); w = Paper::last; } }; // Undo and Redo outlive the window
    bool plain = here() && (sung.empty() || !brought) && !(undid && (stood || brought)); /* a new step empties Redo: after the hand's own Undo nothing leads back */ for (int p : sung) { plain &= std::find(host.turned.begin(), host.turned.end(), p) == host.turned.end() && (p != kFxParam || sung.size() == 1); } // a knob that hand and song turned at the same moment is nobody's, nor is one that the song turned right before another kit came
    if (plain) {
        rest(); b = host.d->kit; minded.push_back(&b); for (int i = pick(4); i > 0; --i) { sing(); rest(); }
        again(); int back = 0; for (; back < 20 && !is(a); ++back) { button(928); again(); if (chance(.3f)) { sing(); rest(); } }
        if (is(a)) { for (int i = 0; i < back; ++i) { button(964); again(); if (chance(.3f)) { sing(); rest(); } } least = 1 << 30; if (back && !is(b)) { note("  the kit and where it went: %s", nearest.c_str()); fault("Redo doesn't lead to where the kit went"); } }
        else { int on = 0; for (; on < 70 && !is(a); ++on) button(964); if (!is(a)) { note("  the nearest of them and where it was: %s", nearest.c_str()); fault("neither Undo nor Redo leads back to where the kit was"); } } // the hand itself may have pressed Undo
    }
    minded.clear();
}
// The player's files under My kits and My sounds: none of them goes, and none is written over, but by the very kit that was opened from it or saved as it while that one plays, or by "Replace it"
static std::map<std::string, std::vector<uint8_t>> shelf; static std::map<std::string, uint32_t> from; // what they hold, and which kit (Kit::came) may write there
static void library() {
    decltype(shelf) there; const uint32_t came = host.d->kit.came;
    for (const char* f : {"/NiilBongo/Kits", "/NiilBongo/Sounds"}) { std::error_code ec; for (fs::recursive_directory_iterator it(fs::u8path(home + f), ec), end; !ec && it != end; it.increment(ec)) if (it->is_regular_file(ec)) { if (it->path().extension() == ".new") { note("  %s", it->path().u8string().c_str()); fault("a file that was written in part is left in the library"); } there[it->path().u8string()] = readFile(it->path().u8string(), 1u << 24); } }
    for (const auto& f : shelf) { const auto it = there.find(f.first); const fs::path p = fs::u8path(f.first); if (it == there.end()) { note("  %s", f.first.c_str()); fault("a file of the library is gone"); }
        else if (it->second != f.second && !replaces && !(p.extension() == ".niilbongo" && from.count(f.first) && from[f.first] == came)) { note("  %s", f.first.c_str()); fault("a kit or a sound of the player was replaced without a word"); } }
    std::vector<Kit> in; for (const auto& o : opened) { Kit k; std::string c; std::vector<Kit> pack; if (loadPackFile(o, c, pack)) in.insert(in.end(), pack.begin(), pack.end()); else if (loadKitFile(o, k)) in.push_back(k); } if (!opened.empty()) in.push_back(host.d->kit); // dropped or saved, and the same as one that is there: then it is that one
    for (const auto& f : there) { const auto was = shelf.find(f.first); bool its = was == shelf.end() || was->second != f.second; const std::string name = fs::u8path(f.first).stem().u8string(); for (const auto& o : opened) its |= o == f.first || o == name; Kit held; if (!its && !in.empty() && loadKitFile(f.first, held)) for (Kit& k : in) { std::memcpy(k.name, held.name, sizeof k.name); k.kind = held.kind; /* a factory kit is shared as the player's own */ its |= saveKitAll(k) == saveKitAll(held); } /* also under another name: "Mine" from elsewhere, the same as "Mine (2)" here, plays as that one */ if (its) from[f.first] = came; }
    shelf.swap(there); opened.clear(); replaces = false;
}
static void elsewhere() { // another NiilBongo saves a kit of its own into one of them, or somebody copies one to another name
    library(); std::vector<std::string> v; for (const auto& f : shelf) if (fs::u8path(f.first).extension() == ".niilbongo") v.push_back(f.first); if (v.empty() || full) return; const std::string f = v[pick((int)v.size())]; if (chance(.4f)) { const std::string to = (fs::u8path(f).parent_path() / fs::u8path("Copy " + std::to_string(pick(3)) + ".niilbongo")).u8string(); note("  (%s becomes %s)", f.c_str(), to.c_str()); shelf[to] = shelf[f]; std::ofstream(to, std::ios::binary).write((const char*)shelf[f].data(), shelf[f].size()); from.erase(to); return; }
    note("  (another NiilBongo saves its own %s)", f.c_str());
    Kit k = factoryKit(pick(kNumFactoryKits)); setName(k.name, fs::u8path(f).stem().u8string()); k.kind = UserKit; saveKitFile(f, k); shelf[f] = readFile(f, 1u << 24); from.erase(f);
}
static void meddle() { // what may come between a kit and the file it came from
    const int a = pick(4); if (a == 0) elsewhere(); else if (a == 1 && Paper::last) { const float s = DrumPanel::scale(); note("  Undo"); undid = brought = true; Paper::last->to.onDown(928 * s, 32 * s, false, false, false); if (Paper::last) Paper::last->to.onUp(); }
    else if (a == 2) { library(); static std::vector<uint8_t> kept; if (kept.empty() || chance(.3f)) kept = saveState(*host.d); else { note("  (the host opens a project)"); brought = true; loadState(*host.d, kept.data(), kept.size()); } } else outside();
}
static void act() {
    const int a = pick(100);
    if (a < 5) thereAndBack(); else if (a < 83) hands();
    else if (a < 85) { const int by = chance(.5f) ? 1 : -1; if (chance(.5f)) panel->moveKit(by); else panel->moveBank(by); note("the next kit or bank"); }
    else if (a < 86) reopen(chance(.3f), chance(.3f), chance(.3f));
    else for (int i = 1 + pick(5); i > 0; --i) outside();
    after();
}

int main(int argc, char** argv) {
    seed = argc > 1 ? (uint32_t)std::strtoul(argv[1], nullptr, 10) : 1; const long steps = argc > 2 ? std::atol(argv[2]) : 3000; home = argc > 3 ? argv[3] : "/tmp/niilbongo-monkey/home"; g.seed(seed);
    filesOnTheDesk(); host.d->setSampleRate(44100); { std::lock_guard<std::mutex> l(host.d->edit); host.d->kit = factoryKit(pick(kNumFactoryKits)); } host.d->makeReady(); host.fl = seed % 3 == 0; host.app = seed % 3 == 1; host.pairs = host.app ? 1 : kOutputs;
    dragged = asItPlays; between = meddle; looked = library; panel = DrumPanel::create(nullptr, host); Paper::last->paint();
    for (; step < steps && faults < 3; ++step) { act(); if (!panel) { panel = DrumPanel::create(nullptr, host); Paper::last->paint(); }
        library();
        if (!host.d->edit.try_lock()) { fault("the lock was not given back"); break; } host.d->edit.unlock(); if (!sane(host.d->kit)) { fault("a knob is out of its range"); switchKit(*host.d, factoryKit(0)); } grooveKept(*host.d);
        if (!host.d->isReady()) { fault("the sound has a cinematic hit or the hall to play, and its engine isn't made yet"); host.d->makeReady(); }
        for (auto& o : host.open) if (o.second) { char t[90]; std::snprintf(t, sizeof t, "the host was not told that an edit of %s ended", paramName(o.first).c_str()); fault(t); o.second = 0; } }
    panel->destroy(); if (full) { full = false; disk(false); } std::printf("seed %u: %ld steps, %ld drawing calls, %d faults\n", seed, step, Gdiplus::drawn, faults); return faults != 0;
}
