// Undo under random hands. After any click, drag, turn of the wheel, menu, typed value or dropped file one Undo must bring back exactly the sound that was there, and one Redo the change;
// a row of changes must go back step by step; and the host must have heard of every knob that the window moved.
//   UndoFuzz <sessions> <seed> [events in a session]      dev/fuzz/run.sh builds and runs it. Files go to $HOME/Documents, so give it a HOME of its own.
#define main windowMain
#include "PanelFuzz.cpp" // a window, menus, files and questions that are not there
#undef main
#define private public
#include "ui/Panel.cpp"  // the window itself, to look into it
#undef private

struct Told : Host { float told[NumParams]; long tells = 0; void edit(int p, float n) override { Host::edit(p, n); told[p] = n; ++tells; } void heard() { for (int p = 0; p < NumParams; ++p) told[p] = ins.synth.get(p); } };
using State = std::vector<uint8_t>;
// A saved state in parts. The phrase you chose in Axechops, FL's own switches, whether knobs are mapped and the MPE switch stay as they are when you undo, on purpose.
static State part(const State& s, int which) { // 0 the name, 1 knobs, 2 waves, steps, Morph's recording and the order of the effects, 3 how it plays (leaning, taps, velocities), 4 Axechops
    int32_t head[4], tail[2]; std::memcpy(head, s.data(), 16); std::memcpy(tail, s.data() + s.size() - 8, 8); const size_t knobs = 16 + 32, rest = knobs + (size_t)head[2] * 4, chop = s.size() - 8 - (size_t)tail[0];
    if (which == 0) return State(s.begin() + 16, s.begin() + 16 + 1 + (long)strnlen((const char*)s.data() + 16, 31)); if (which == 1) return State(s.begin() + knobs, s.begin() + rest); if (which == 2) return State(s.begin() + rest, s.begin() + chop);
    if (which == 3) { const int32_t f = head[3] & ~(1 | 4 | 1024); return State((const uint8_t*)&f, (const uint8_t*)&f + 4); } return State(s.begin() + chop, s.end());
}
static const char* const kParts[5] = {"the name", "knobs", "waves, steps, Morph or the effects' order", "how it plays", "Axechops"};
static std::string whereIn(const State& s, size_t at);
static std::string first(const State& a, const State& b) { const State x = part(a, 2), y = part(b, 2); if (x == y) return ""; size_t i = 0; while (i < x.size() && i < y.size() && x[i] == y[i]) ++i; char t[64]; snprintf(t, sizeof t, " (%zu and %zu bytes)", x.size(), y.size()); return " first in " + whereIn(x, i) + t; }
static int unlike(const State& a, const State& b, bool chops = false) { for (int k = 0; k < (chops ? 5 : 4); ++k) if (part(a, k) != part(b, k)) return k; return -1; } // the first part that differs, or -1
static std::string whereIn(const State& s, size_t at) { // which part of "waves, steps, Morph or the effects' order" a byte belongs to
    size_t p = 0; auto in = [&](size_t n) { const bool yes = at < p + n; p += n; return yes; }; char b[96]; const size_t wave = 4 + kPoints * 2;
    if (in(wave)) return "wave 1"; if (in(wave)) return "wave 2"; if (in(kSeqSteps * 4)) { snprintf(b, sizeof b, "step %zu", (at - 2 * wave) / 4); return b; } const size_t im = p; Imprint n; if (in(sizeof n.name)) return "Morph's name"; int32_t frames; std::memcpy(&frames, s.data() + p, 4); if (in(4)) return "Morph's frames"; if (in((size_t)frames * kBands)) { snprintf(b, sizeof b, "Morph's map, byte %zu of %d", at - im - sizeof n.name - 4, frames * kBands); return b; }
    if (in(kNumFx)) return "the order of the effects"; if (in(wave)) return "wave 3"; snprintf(b, sizeof b, "Morph's body, byte %zu", at - p); return b;
}
static std::string knobsOf(const State& a, const State& b) { std::string r; int n = 0; for (int p = 0; p < NumParams; ++p) { float x, y; std::memcpy(&x, a.data() + 48 + p * 4, 4); std::memcpy(&y, b.data() + 48 + p * 4, 4); if (x != y && ++n <= 4) { char t[96]; snprintf(t, sizeof t, " %s %g/%g", kParams[p].id, x, y); r += t; } } return r + (n > 4 ? " and " + std::to_string(n - 4) + " more" : "") + first(a, b); }

int main(int argc, char** argv) {
    const int sessions = argc > 1 ? atoi(argv[1]) : 4; const uint32_t seed = argc > 2 ? (uint32_t)atoi(argv[2]) : 1u; const int events = argc > 3 ? atoi(argv[3]) : 2000; home = getenv("HOME") ? getenv("HOME") : "/tmp";
    for (const char* d : {"/Documents", "/Desktop"}) fs::create_directories(home + d);
    { std::string w("RIFF\0\0\0\0WAVEfmt \x10\0\0\0\x01\0\x01\0\x44\xac\0\0\x88\x58\x01\0\x02\0\x10\0data", 40); const uint32_t n = 44100; w.append((const char*)&n, 4); for (uint32_t i = 0; i < n / 2; ++i) { const int16_t v = (int16_t)(9000 * std::sin(i * .03) * std::exp(-(i % 9000) * .0004)); w.append((const char*)&v, 2); } std::ofstream(home + "/Desktop/tone.wav", std::ios::binary) << w; }
    canClose = false; long did_ = 0, changes = 0, steps = 0, idle = 0, rows = 0; int bad = 0; std::map<std::string, int> kinds;
    auto fail = [&](const std::string& kind, const std::string& more) { ++bad; if (++kinds[kind] <= 3) { printf("FAIL  %s: %s\n", kind.c_str(), more.c_str()); for (size_t i = trace.size() > 5 ? trace.size() - 5 : 0; i < trace.size(); ++i) printf("        %s\n", trace[i].c_str()); } };
    for (int r = 0; r < sessions; ++r) {
        dice.s = seed * 7919u + (uint32_t)r * 104729u + 1; kept.clear(); kept["Scale"] = 100; kept["Keyboard"] = dice.one(2); gScale = 0; gKeys[0] = gKeys[1] = -1;
        auto h = std::make_unique<Told>(); h->fl = dice.one(2); h->ins.loadPreset(dice.n(kNumPresets)); h->heard(); panel = Panel::create(nullptr, *h); auto* w = static_cast<PanelImpl*>(panel); std::vector<State> row; // what was there before each change
        auto settle = [&] { for (int i = 0; i < 30000 && w->making; ++i) { window->ev.onTimer(); if (w->making) std::this_thread::sleep_for(std::chrono::milliseconds(2)); } window->ev.onTimer(); };
        auto click = [&](float x, float y) { x *= Panel::scale(); y *= Panel::scale(); PanelEvents& ev = window->ev; ev.onMove(x, y, false); ev.onDown(x, y, false, false, false); ev.onUp(); };
        auto drawn = [&](const char* when) { if (!w->waveOpen()) return; const Wave a = h->ins.synth.waves[w->editing].get(); float far = 0; for (int i = 0; i < kPoints; ++i) far = std::max(far, std::fabs(a[i] - w->wave[i])); if (far > 1e-4f) fail(std::string("the wave editor shows another wave than the one that sounds, ") + when, std::to_string(far)); };
        // the song's automation moves a knob: every sound that is held for Undo has it there from now on
        std::vector<State*> held; auto song = [&] { const int p = dice.n(NumParams); const float v = dice.one(4) ? h->ins.synth.get(p) : dice.f(); h->ins.synth.set(p, v); h->ins.bySong(p); const float at = h->ins.synth.get(p); h->told[p] = at; ++kinds["(a knob moved by the song)"]; auto put = [&](State& s) { if (s.size() > 48 + NumParams * 4) std::memcpy(s.data() + 48 + p * 4, &at, 4); }; for (State& s : row) put(s); for (State* s : held) put(*s); };
        for (int e = 0; e < events; ++e, ++did_) {
            held.clear(); if (dice.one(12)) song();
            if (dice.one(50)) { // the window is closed and opened again. Meanwhile the song may move a knob, and a controller's button may bring another preset
                did("closes the window and opens it again"); State s = h->ins.save(); held = {&s}; const size_t deep = w->past.size(), redo = w->future.size(); const std::string file = w->ownFile; panel = nullptr; w->destroy();
                if (dice.one(3)) song(); const bool other = dice.one(3); if (other) { h->ins.step(1 + dice.n(5)); h->heard(); }
                panel = Panel::create(nullptr, *h); w = static_cast<PanelImpl*>(panel); settle(); held.clear(); const bool step = unlike(s, h->ins.save()) >= 0; if (step) { row.push_back(s); if (row.size() > 90) row.erase(row.begin()); } ++kinds[step ? "(the window closed, another preset meanwhile)" : "(the window closed and opened again)"];
                if (w->past.size() != std::min<size_t>(deep + step, 100) || (!step && (w->future.size() != redo || w->ownFile != file))) fail("a closed window forgets", std::to_string(deep) + " steps back and " + std::to_string(redo) + " forth are " + std::to_string(w->past.size()) + " and " + std::to_string(w->future.size()));
            }
            PanelEvents& ev = window->ev; const float W2 = (float)window->w, H2 = (float)window->h; const float sc = Panel::scale(); float x = dice.f() * W2, y = dice.f() * H2; now += 1000; // later than any joined turn
            if (dice.one(6)) { static const int tabs[] = {715, 789, 870, 953, 1013, 1073, 415, 303, 526}; x = tabs[dice.n(9)] * sc; y = 36 * sc; } else if (y < 56 * sc && x > 598 * sc && x < 672 * sc) continue; // Undo and Redo have their turn below
            if (w->waveOpen() && Box{952, 80, 72, 32}.has(x / sc, y / sc)) continue; // and so has the wave editor's own
            State s0 = h->ins.save(); size_t deep = w->past.size(); bool trying = w->browsed; auto first2 = [&] { const auto& b = w->past.back(); return h->ins.withSong(b.state, b.song); }; State tried = trying && deep ? first2() : State(); size_t redo = w->future.size(); std::string file = w->ownFile; const int page = w->editing; 
            switch (dice.n(12)) {
            case 0: case 1: case 2: case 3: case 4: did("click", x, y, (float)page); ev.onMove(x, y, false); if (dice.one(20)) { ev.onReset(x, y); break; } ev.onDown(x, y, dice.one(9), dice.one(9), dice.one(12)); ev.onUp(dice.one(40)); break;
            case 5: case 6: { did("drag", x, y, (float)page); ev.onDown(x, y, dice.one(8), dice.one(6), false); const float dx = (dice.f() - .5f) * 90, dy = (dice.f() - .5f) * 90; for (int k = 0, n = 1 + dice.n(9); k < n; ++k) { x += dx; y += dy; ev.onMove(x, y, dice.one(8)); if (dice.one(6)) ev.onTimer(); } ev.onUp(); break; }
            case 7: did("right-click", x, y, (float)page); ev.onRight(x, y); break;
            case 8: did("wheel", x, y, (float)page); if (dice.one(3)) { const float d = dice.f() * 8 - 4; for (int k = 0; k < 9; ++k) if (!ev.onScroll(x, y, d * 12)) ev.onWheel(x, y, d * .12f, false); } else ev.onWheel(x, y, dice.f() * 8 - 4, dice.one(4)); break;
            case 9: { if (window->find) window->inFind = kSought[dice.n((int)std::size(kSought))]; const int k = dice.n(7); did("key", (float)k, 0, (float)page); ev.onKey(k); break; }
            case 10: if (dice.one(5)) { const std::string f = someFile(dice.one(2) ? ".tapparsaw" : ".wav"); did(("drops " + f.substr(f.size() > 40 ? f.size() - 40 : 0)).c_str()); ev.onDrop(f); } break;
            default: did("a double click", x, y, (float)page); ev.onDown(x, y, false, false, false); ev.onUp(); settle(); now += 1000; { const State half = h->ins.save(); if (unlike(s0, half) >= 0) { if (!(trying && w->browsed) && unlike(s0, half) > 0) row.push_back(s0); s0 = half; } } deep = w->past.size(); trying = w->browsed; tried = trying && deep ? first2() : State(); redo = w->future.size(); file = w->ownFile; { const float s2 = Panel::scale(); if (window->box || (y < 56 * s2 && x > 598 * s2 && x < 672 * s2) || (w->waveOpen() && Box{952, 80, 72, 32}.has(x / s2, y / s2))) break; } ev.onDown(x, y, false, false, true); ev.onUp(); // its first click may be a change of its own, also of the window's size
            }
            if (w->making && dice.one(2)) { // the next preset while a sound is being made: that counts, and the sound is let go
                now += 1000; click(526, 36); const State mine = h->ins.save(); settle(); ++kinds["(another preset while a sound was being made)"]; if (unlike(mine, h->ins.save()) >= 0) fail("a sound came in late, over what was done meanwhile", ""); }
            if (window->box) { const int k = dice.n(20); window->inBox = kTyped[k]; did("  types", (float)k); ev.onTyped(!dice.one(6)); }
            settle();
            State s1 = h->ins.save(); const int what = unlike(s0, s1); held = {&s0, &s1, &tried};
            for (int p = 0; p < NumParams; ++p) if (h->told[p] != h->ins.synth.get(p)) { fail("the host was not told", std::string(kParams[p].id) + " is " + std::to_string(h->ins.synth.get(p)) + ", it heard " + std::to_string(h->told[p])); h->heard(); break; }
            drawn("after a change");
            { const int k = w->rowOf(); if (k >= 0 && w->rows[(size_t)k].name != h->ins.name) fail("the Presets page takes one preset for another", w->rows[(size_t)k].name + " for " + h->ins.name); }
            if (what < 0) { if (w->past.size() > deep && w->past.size() < 100) { if (unlike(s0, s1, true) < 0) fail("a step for Undo in which nothing changed", ""); w->past.pop_back(); }  /* Axechops alone going on or off is a step too (1.23) */ if (w->future.size() != redo && !(s0 != h->ins.save())) fail("nothing changed, and Redo is empty", ""); continue; }
            if (trying && !w->browsed && unlike(tried, s1) < 0) { ++kinds["(Esc gave up the trying)"]; if (!row.empty()) row.pop_back(); if (w->past.size() + 1 != deep) fail("Esc after trying", "its step for Undo stays"); continue; }
            ++changes; const bool more = trying && w->browsed; // one Undo covers all the presets tried in a row
            if (what == 0 && part(s0, 1) == part(s1, 1) && part(s0, 2) == part(s1, 2) && part(s0, 3) == part(s1, 3)) { ++kinds["(only the name changed)"]; if (w->past.size() == deep) continue; } // saved under another name
            const State& want = more ? tried : s0; if (!more) { row.push_back(s0); ++rows; if (row.size() > 90) row.erase(row.begin()); }
            if (dice.one(5)) song(); click(615, 36); settle(); const State back = h->ins.save(); int no = unlike(want, back); drawn("after Undo");
            if (no < 0 && !more && w->ownFile != file) fail("after Undo it is another of your own presets", w->ownFile + " for " + file);
            if (no >= 0) { fail(std::string("one Undo leaves ") + kParts[no] + " other than before", (more ? "(while trying) " : "") + knobsOf(want, back)); row.clear(); w->past.clear(); w->future.clear(); h->heard(); continue; }
            for (int p = 0; p < NumParams; ++p) if (h->told[p] != h->ins.synth.get(p)) { fail("after Undo the host was not told", kParams[p].id); h->heard(); break; }
            if (dice.one(4)) { if (!row.empty()) row.pop_back(); ++steps; continue; } // and on from there, without Redo
            if (dice.one(5)) song(); click(653, 36); settle(); const State again = h->ins.save(); no = unlike(s1, again); drawn("after Redo");
            if (no >= 0) { fail(std::string("Redo leaves ") + kParts[no] + " other than after the change", knobsOf(s1, again)); row.clear(); w->past.clear(); w->future.clear(); h->heard(); continue; }
            ++steps;
            if (dice.one(25) && w->past.size() == row.size()) { // all the way back, and forth again
                const int n = 1 + dice.n((int)row.size()); bool same = true; for (int i = 1; i <= n && same; ++i) { click(615, 36); settle(); const State s = h->ins.save(); if (unlike(row[row.size() - (size_t)i], s) >= 0) { fail("a row of Undos", "step " + std::to_string(i) + " of " + std::to_string(n) + ": " + knobsOf(row[row.size() - (size_t)i], s)); same = false; } }
                for (int i = 1; i <= n && same; ++i) click(653, 36); settle(); if (same && unlike(s1, h->ins.save()) >= 0) fail("a row of Redos", knobsOf(s1, h->ins.save())); if (!same) { row.clear(); w->past.clear(); w->future.clear(); h->heard(); }
            }
        }
        panel = nullptr; w->destroy();
    }
    for (auto& k : kinds) printf("      %5d  %s\n", k.second, k.first.c_str());
    printf("%d sessions, %ld events, %ld changes, %ld taken back and made again, %d failed\n", sessions, did_, changes, steps, bad); return bad != 0;
}
