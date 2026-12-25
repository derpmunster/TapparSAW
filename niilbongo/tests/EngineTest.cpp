// NiilBongo's engine checks, portable: g++ -std=c++17 -O2 niilbongo/tests/EngineTest.cpp -lpthread (from the repository root)
#include <array>
#include <atomic>
#include <chrono>
#include <clocale>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <new>
#include <random>
#include <set>
#include <thread>
#include <tuple>
#include "../engine/Drums.h"
#include "../engine/BrushPlay.h"
#include "../dev/Older.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
#include "../engine/KitSwitch.h"
#ifdef _WIN32
#include <share.h>
#else
#include <csignal>
#include <sys/resource.h>
#endif
using namespace nb;
static bool audio = false; static long asked = 0; // 1.0.15: is the audio running, and how often did it ask the system for memory? See the fault hunt's block
void* operator new(size_t n) { if (audio) ++asked; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
static int failed = 0;
static void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); failed += !ok; }
static float run(Drums& d, int n, bool* finite = nullptr) { // peak of n samples
    float L[512], R[512]; float* o[2] = {L, R}; float pk = 0;
    for (int at = 0; at < n; at += 512) { const int m = std::min(512, n - at); d.render(o, 1, m); for (int i = 0; i < m; ++i) { pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); if (finite && !(std::isfinite(L[i]) && std::isfinite(R[i]))) *finite = false; } }
    return pk;
}
int main() {
    std::setvbuf(stdout, nullptr, _IONBF, 0); // every line out at once, so a crash in CI still shows the last check that ran
    static constexpr int sr = 48000;
    { // every factory pad sounds, stays finite and under the limiter's ceiling, and ends
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); bool finite = true, sounds = true, ends = true, under = true; int pads = 0;
        for (int k = 0; k < kNumFactoryKits; ++k) {
            { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(k); } d->flush();
            for (int i = 0; i < kPads; ++i) { if (d->kit.pad[i].empty()) continue; ++pads; d->tap(i, 1); const float pk = run(*d, sr / 2, &finite); sounds &= pk > .003f; under &= pk <= .8915f; }
            run(*d, sr * 14, &finite); ends &= d->activeVoices() == 0;
        }
        check(kNumFactoryKits == 24 && pads > 600, "24 factory kits with their pads"); check(sounds, "every pad sounds"); check(finite, "every sample finite"); check(under, "the limiter keeps the output under -1 dB"); check(ends, "every voice ends");
    }
    { // a kit survives saving, as a file's bytes and as text; junk is refused
        Kit a = factoryKit(11), b, c; const auto bytes = saveKit(a);
        bool all = true; for (int k = 0; k < kNumFactoryKits; ++k) { Kit f = factoryKit(k), g; const auto by = saveKit(f); all &= loadKit(g, by.data(), by.size()) && saveKit(g) == by; }
        check(all, "every factory kit is inside the ranges a saved kit is held to");
        check(loadKit(b, bytes.data(), bytes.size()) && saveKit(b) == bytes, "a saved kit loads back the same");
        check(kitFromText(kitToText(a), c) && saveKit(c) == bytes, "a kit as text loads back the same");
        { // 1.0.3: routing and notes stay when another kit comes in
            auto d = std::make_unique<Drums>(); d->setSampleRate(48000); switchKit(*d, factoryKit(0)); switchKit(*d, factoryKit(1));
            check(d->kit.pad[0].fx.output == 0 && (int)d->kit.pad[3].fx.note == kFirstNote + 3 && !std::strcmp(d->kit.name, "Techno"), "a kit that was never routed comes in as it is");
            d->kit.pad[0].fx.output = 5; d->kit.pad[2].fx.note = 38; switchKit(*d, factoryKit(5));
            check(d->kit.pad[0].fx.output == 5 && (int)d->kit.pad[2].fx.note == 38 && !std::strcmp(d->kit.name, "Hip-Hop") && !std::strcmp(d->kit.pad[0].name, factoryKit(5).pad[0].name), "outputs and notes stay when the kit changes");
        }
        { // 1.0.3: the library: categories, a category as one file, a pad's sound as a file and as text
            std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "nb-library-test"; fs::remove_all(dir, ec); const std::string root = dir.u8string();
            const Kit house = factoryKit(0), jazz = factoryKit(21); std::string cat, name; splitCategory(" Live sets / My kit ", cat, name);
            check(cat == "Live sets" && name == "My kit", "Category/Name splits");
            check(saveKitFile(root + "/Kits/Loose.niilbongo", house) && saveKitFile(root + "/Kits/Live sets/A.niilbongo", house) && saveKitFile(root + "/Kits/Live sets/B.niilbongo", jazz), "kits save into a category");
            const auto files = libraryFiles(root + "/Kits", ".niilbongo"); const auto cats = libraryCategories(root + "/Kits");
            check(files.size() == 3 && files[0].name == "Loose" && files[0].category.empty() && files[2].name == "B" && files[2].category == "Live sets" && cats.size() == 1 && cats[0] == "Live sets", "the library lists loose kits, then categories");
            std::vector<std::string> in = {files[1].path, files[2].path}; std::vector<Kit> back; std::string got;
            check(savePackFile(root + "/Shared/Live sets.niilbongo", "Live sets", in) && loadPackFile(root + "/Shared/Live sets.niilbongo", got, back) && got == "Live sets" && back.size() == 2 && saveKit(back[1]) == saveKit(jazz), "a category travels as one file");
            Kit no; check(!loadPackFile(root + "/Kits/Loose.niilbongo", got, back) && !loadKitFile(root + "/Shared/Live sets.niilbongo", no), "a kit is not a category, a category is not a kit");
            { std::ofstream(fs::u8path(root + "/film.niilbongo"), std::ios::binary) << "NBPACK1\n"; fs::resize_file(fs::u8path(root + "/film.niilbongo"), 600u << 20, ec); // 600 MB of nothing
              const auto from = std::chrono::steady_clock::now(); const bool taken = loadPackFile(root + "/film.niilbongo", got, back) || loadKitFile(root + "/film.niilbongo", no); const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - from).count();
              check(!ec && !taken && took < 1, "a file larger than any kit is not read at all"); fs::remove(fs::u8path(root + "/film.niilbongo"), ec); }
#ifndef _WIN32
            fs::create_directory_symlink(dir / "nowhere", dir / "Kits" / "0 gone", ec); check(libraryFiles(root + "/Kits", ".niilbongo").size() == 3 && libraryCategories(root + "/Kits").size() == 1, "a link to nowhere among the kits hides nothing"); fs::remove(dir / "Kits" / "0 gone", ec);
#endif
            { // 1.0.15: a file is written whole, or the old one stays
                const std::string mine = root + "/Mine.niilbongo"; Kit back2; bool kept = saveKitFile(mine, house) && loadKitFile(mine, back2) && saveKit(back2) == saveKit(house); std::ifstream open(fs::u8path(mine), std::ios::binary); open.get();
                check(kept && saveKitFile(mine, jazz) && loadKitFile(mine, back2) && saveKit(back2) == saveKit(jazz) && !fs::exists(fs::u8path(mine + ".new"), ec), "a kit is saved over an older one, also while another program reads it"); open.close();
#ifndef _WIN32
                rlimit was, little; getrlimit(RLIMIT_FSIZE, &was); little = was; auto* before = std::signal(SIGXFSZ, SIG_IGN); int lost = 0, said = 0; const auto size = (rlim_t)saveKitAll(house).size(); // a disk with less room than the kit needs
                for (rlim_t room : {(rlim_t)0, (rlim_t)3000, size / 2, size - 1}) { little.rlim_cur = room; setrlimit(RLIMIT_FSIZE, &little); said += saveKitFile(mine, house); setrlimit(RLIMIT_FSIZE, &was); lost += !loadKitFile(mine, back2) || saveKit(back2) != saveKit(jazz); }
                std::signal(SIGXFSZ, before); char say[160]; std::snprintf(say, sizeof say, "on a full disk the kit that was there stays, and saving says that it failed (%d of 4 lost, %d of 4 said to be saved)", lost, said); check(!lost && !said, say);
#else
                std::FILE* held = _wfsopen(fs::u8path(mine).c_str(), L"rb", _SH_DENYWR); const bool said = saveKitFile(mine, house); if (held) std::fclose(held); // a backup or a cloud drive that lets nobody write to it
                check(held && !said && loadKitFile(mine, back2) && saveKit(back2) == saveKit(jazz) && !fs::exists(fs::u8path(mine + ".new"), ec), "a kit that another program keeps to itself stays as it is, and saving says that it failed");
#endif
            }
            Pad snare = house.pad[2], p1, p2; check(savePadFile(root + "/Sounds/Snare.niilpad", snare) && loadPadFile(root + "/Sounds/Snare.niilpad", p1) && !std::memcmp(p1.layer, snare.layer, sizeof snare.layer) && !std::strcmp(p1.name, snare.name), "a pad's sound saves and loads");
            check(padFromText("look: " + padToText(snare) + "\n", p2) && !std::memcmp(p2.layer, snare.layer, sizeof snare.layer) && !padFromText(kitToText(house), p2), "a sound as text loads back the same");
            Pad to = house.pad[40]; to.fx.note = 77; to.fx.output = 3; putSound(to, snare); check(to.fx.note == 77 && to.fx.output == 3 && !std::memcmp(to.layer, snare.layer, sizeof snare.layer), "a sound keeps the pad's note and output");
            fs::remove_all(dir, ec);
        }
        std::vector<uint8_t> junk(5000, 0x5A); check(!loadKit(b, junk.data(), junk.size()) && !loadKit(b, bytes.data(), 40) && !kitFromText("NIILBONGO:!!!!", b), "junk is not a kit");
    }
    { // the same cymbal hit twice is the same cymbal; a fifth hit lets the first one go
        Kit k = factoryKit(11); auto a = renderPad(k, 13, 1, sr, 1), b = renderPad(k, 13, 1, sr, 1); double same = 0, pa = 0; const size_t n = std::min(a.size(), b.size());
        for (size_t i = 0; i < n; ++i) { same += (double)a[i] * b[i]; pa += (double)a[i] * a[i]; }
        check(n > 40000 && pa > 0, "a crash rings for more than a moment");
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = k; }
        for (int i = 0; i < 8; ++i) { d->tap(15, 1); run(*d, sr / 4); } run(*d, sr / 2);
        check(d->activeVoices() <= 4, "at most four hits of one cymbal ring at once");
    }
    { // grooves
        check(kNumFactoryGrooves >= 80, "the groove library is there");
        bool each = true, sane = true; for (int k = 0; k < kNumFactoryKits; ++k) each &= firstGrooveOf(k) >= 0;
        for (int i = 0; i < kNumFactoryGrooves; ++i) { Pattern p; readGroove(kFactoryGrooves[i].number, p); sane &= p.count > 3 && p.steps >= 16 && p.steps % 16 == 0 && p.number == kFactoryGrooves[i].number; Kit kit = factoryKit(p.kit); for (int h = 0; h < p.count; ++h) sane &= (p.hit[h].pad < 48 || (p.kit == 21 && p.hit[h].pad <= 50)) && !kit.pad[p.hit[h].pad].empty() && p.hit[h].at < p.steps; }
        check(each, "every kit has grooves"); check(sane, "every groove plays pads its kit has");
        { bool whole = true; auto p = std::make_unique<Pattern>(); for (const FactoryGroove& g : kFactoryGrooves) { readGroove(g.number, *p); std::string want = g.name; if (g.number >= 4096 && g.number != g.family) for (const FactoryGroove& m : kFactoryGrooves) if (m.number == g.family) want = std::string(m.name) + " " + g.label;
              if (want != g.name || want != p->name) { if (whole) std::printf("      \"%s\" should be \"%s\"\n", p->name, want.c_str()); whole = false; } }
          check(whole, "and its whole name: a variation has its groove's name and its own (1.0.15)"); }
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->setGroove(0); } d->setTempo(120);
        const int hits = d->groove.count, lap = (int)(d->groove.steps / 4 * .5 * sr); // samples a time through at 120
        run(*d, sr); check(d->played == 0, "a groove waits for Play");
        d->grooveOn = true; run(*d, lap * 3); check((int)d->played == hits * 3, "on Play it plays every hit, time after time");
        d->grooveOn = false; const uint32_t before = d->played; run(*d, sr); check(d->played == before, "and stops");
        // with the song: the host says where it is, block by block, a little unevenly
        d->played = 0; double beats = 0; float L[512], R[512]; float* o[2] = {L, R}; int done = 0;
        while (done < lap * 4) { const int m = 64 + (done * 7) % 449; d->transport(true, beats + ((done / 64) % 3 - 1) * 1e-4); d->render(o, 1, m); done += m; beats += m * 2. / sr; }
        const int expect = (int)((double)done / lap * hits); check(std::abs((int)d->played - expect) <= hits / 8 + 2 && d->played >= (uint32_t)hits * 4 - 2, "with the song it plays in step with the host");
        const uint32_t was = d->played; d->transport(false, beats); run(*d, sr); check(d->played == was, "and stops when the song stops");
        d->transport(true, 2.0); d->render(o, 1, 64); const float atStep = d->grooveAt.load(); check(atStep > 7.9f && atStep < 8.2f, "a jump in the song is followed at once");
        d->follow = false; const uint32_t off = d->played; d->transport(true, 0); run(*d, sr); check(d->played == off, "With song off: the song does not start it");
        Pattern p; readGroove(0, p); int notes[kPads]; for (int i = 0; i < kPads; ++i) notes[i] = 36 + i; const auto mid = grooveMidi(p, notes, 124);
        check(mid.size() > 100 && !std::memcmp(mid.data(), "MThd", 4) && mid[mid.size() - 3] == 0xFF && mid[mid.size() - 2] == 0x2F, "a groove leaves as a MIDI file");
        { // 1.0.13 (long-run C6): a dragged groove keeps the player's feel: every hit's place within a tick and its strength within one step of 127
            Pattern q; readGroove(9 * 16, q); const auto m = grooveMidi(q, notes, q.bpm); std::vector<std::pair<int, int>> on; size_t at = 22; int t = 0;
            while (at < m.size()) { uint32_t dt = 0; do dt = dt << 7 | (m[at] & 127); while (m[at++] & 128); t += (int)dt;
                if (m[at] == 0xFF) { at += 2; uint32_t len = 0; do len = len << 7 | (m[at] & 127); while (m[at++] & 128); at += len; } else { if (m[at] == 0x99) on.push_back({t, m[at + 2]}); at += 3; } }
            bool same = (int)on.size() == q.count; int off = 0; std::set<int> vels;
            for (int i = 0; same && i < q.count; ++i) { same &= std::abs(on[i].first - (int)std::lround(q.hit[i].at * 120)) <= 1 && std::abs(on[i].second - (int)std::lround(q.hit[i].vel * 127)) <= 1; off += on[i].first % 60 != 0; vels.insert(on[i].second); }
            check(same && off * 2 > q.count && vels.size() >= 8, "a dragged groove keeps its feel (Breakbeat Main: places off the grid, strengths as played)"); }
    }
    { // 1.0.14 (Eetu, 2026-12-23): what leaves for FL's piano roll or a MIDI file fits its bars, so that a loop has no hole, and drummers' grooves move a little
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); auto p = std::make_unique<Pattern>(); int over = 0, part = 0, empty = 0, twice = 0, lapped = 0, struck = 0, moved = 0, doubles = 0, keys[kPads]; for (int i = 0; i < kPads; ++i) keys[i] = kFirstNote + i; float widest = 0, off = 0, kick = 0; int moving = 0, machine = 0, humans = 0; bool tight = true;
        for (int i = 0; i < kNumFactoryGrooves; ++i) {
            const FactoryGroove& g = kFactoryGrooves[i]; if (!i || kFactoryGrooves[i - 1].kit != g.kit) d->kit = factoryKit(g.kit);
            for (int speed = 1; speed < (i % 5 ? 2 : 3); ++speed) {
                readGroove(g.number, *p, speed); const int was = p->steps; wholeBars(*p); twice += p->steps != was; part += p->steps % 16 != 0;
                for (int ppq : {96, 480}) { int end = 0; for (int h = 0; h < p->count; ++h) { const NoteSpan s = noteSpan(*p, p->hit[h], ppq); over += s.from < 0 || s.length < 1 || s.from + s.length > p->steps * ppq / 4; end = std::max(end, s.from + s.length); } empty += end <= (p->steps - 16) * ppq / 4;
                    const auto cut = noteSpans(*p, keys, ppq); int last[kPads]; std::fill(last, last + kPads, -1); // and no note is still down when its pad is struck again
                    for (int h = 0; h < p->count; ++h) { const NoteSpan s = noteSpan(*p, p->hit[h], ppq); int& before = last[p->hit[h].pad]; if (!cut[h].length) { ++doubles; continue; } moved += cut[h].from != s.from || cut[h].length > s.length; if (before >= 0) { ++struck; lapped += cut[before].from + cut[before].length > cut[h].from; } before = h; } }
            }
            d->setGroove(g.number); float most = 0, sum[kPads] = {}; int n[kPads] = {};
            for (int h = 0; h < d->groove.count; ++h) { const GrooveHit& q = d->groove.hit[h]; most = std::max(most, std::fabs(q.pan)); sum[q.pad] += q.pan; ++n[q.pad]; if ((int)std::lround(d->kit.pad[q.pad].fx.group) == 1 + TuneKick) kick = std::max(kick, std::fabs(q.pan)); }
            for (int k = 0; k < kPads; ++k) if (n[k]) off = std::max(off, std::fabs(sum[k] / n[k]));
            widest = std::max(widest, most); if (g.kit == 1 || g.kit == 2 || g.kit == 6 || g.kit == 7 || g.kit == 8 || g.kit == 19) machine += most > 0; else if (g.feel > 0) { ++humans; moving += most > 0; } else tight &= most == 0;
        }
        check(over == 0 && part == 0 && empty == 0 && twice > 50, "every groove leaves in whole bars: no note crosses the last bar line, and half a bar is written twice");
        check(lapped == 0 && moved == 0 && struck > 100000 && doubles < 100, "and no note overlaps the next one on its pad");
        check(widest > .08f && widest < .25f && off < 1e-4f && kick == 0, "a drummer's hits land a little beside their pads' places, evenly to both sides, and the kick stays put");
        check(moving > humans * 9 / 10 && machine == 0 && tight, "in the grooves people play, not in the machines' or a tight one");
        { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(12); d->setGroove(12 * 16); d->kit.touch[THumanize] = 0; d->setGroove(12 * 16); } float still = 0; for (int h = 0; h < d->groove.count; ++h) still += std::fabs(d->groove.hit[h].pan); check(still == 0, "Humanize at 0 keeps every hit in place");
        { std::lock_guard<std::mutex> g(d->edit); d->kit.touch[THumanize] = .5f; d->setGroove(12 * 16); } const auto now = saveState(*d); auto o = std::make_unique<Drums>(); o->setSampleRate(sr); float in = 0, before = 0;
        const bool ok = loadState(*o, now.data(), now.size()) && o->places; for (int h = 0; h < o->groove.count; ++h) in += std::fabs(o->groove.hit[h].pan);
        const bool old = loadState(*o, now.data(), now.size() - kEndChunk - kPlaceChunk) && !o->places; for (int h = 0; h < o->groove.count; ++h) before += std::fabs(o->groove.hit[h].pan);
        check(ok && in > 0 && old && before == 0, "a project keeps them, and one from before 1.0.14 plays every hit on its pad's own place, as it did");
        // a hit's own place: as loud wherever it is, and one in the middle is the same sound as ever
        auto hit = [&](float place) { auto q = std::make_unique<Drums>(); q->setSampleRate(sr); { std::lock_guard<std::mutex> g(q->edit); q->kit = factoryKit(20); q->kit.pad[2].fx.pan = 0; } std::vector<float> l(256), r(256); float* out[2] = {l.data(), r.data()}; q->tap(2, .8f, false, place); std::pair<double, double> e{};
            for (int b = 0; b < 60; ++b) { q->render(out, 1, 256); for (int s = 0; s < 256; ++s) { e.first += l[s] * l[s]; e.second += r[s] * r[s]; } } return e; };
        const auto c = hit(0), l = hit(-.5f), r = hit(.5f), edge = hit(1); const double all = c.first + c.second;
        check(std::fabs(c.first / c.second - 1) < 1e-4 && l.first > l.second * 4 && r.second > r.first * 4 && edge.second > edge.first * 1e4, "a hit's place moves it left or right of its pad's");
        check(std::fabs(10 * std::log10((l.first + l.second) / all)) < .3 && std::fabs(10 * std::log10((r.first + r.second) / all)) < .3, "and it stays as loud");
    }
    { // 1.0.4: Speed, Swing and Feel for any groove, kept in the project; older projects play as written
        Pattern a, h, dbl, st, hv, ti; readGroove(0, a); readGroove(0, h, 0); readGroove(0, dbl, 2); readGroove(0, st, 1, 0, 0); readGroove(0, hv, 1, 1 / 3.f, 0); readGroove(0, ti, 1, kAsWritten, 0);
        bool ok = h.steps == a.steps * 2 && dbl.steps == a.steps / 2 && h.count == a.count && dbl.count == a.count;
        for (int i = 0; i < a.count; ++i) ok &= std::fabs(h.hit[i].at - 2 * a.hit[i].at) < 1e-4f && std::fabs(dbl.hit[i].at - a.hit[i].at / 2) < 1e-4f && dbl.hit[i].at < dbl.steps;
        check(ok, "half and double speed keep every hit, twice or half as far apart");
        bool grid = true, swung = false; for (int i = 0; i < st.count; ++i) grid &= st.hit[i].at == std::floor(st.hit[i].at) && st.hit[i].len == 2;
        for (int i = 0; i < hv.count; ++i) if (hv.hit[i].step & 1) swung |= std::fabs(hv.hit[i].at - hv.hit[i].step - 1 / 3.f) < 1e-4f;
        check(grid && swung, "Straight and Tight put every hit on the grid; Heavy swing moves the off sixteenths a third");
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->setGroove(0); d->shapeGroove(0, .22f, 1.3f); }
        auto state = saveState(*d); auto e = std::make_unique<Drums>(); e->setSampleRate(sr);
        check(loadState(*e, state.data(), state.size()) && e->gSpeed == 0 && e->gSwing == .22f && e->gFeel == 1.3f && e->groove.steps == a.steps * 2, "a project keeps them");
        auto f = std::make_unique<Drums>(); f->setSampleRate(sr); check(loadState(*f, state.data(), state.size() - kAfterFlair - 16 - 76) && f->gSpeed == 1 && f->gSwing == kAsWritten && f->groove.steps == a.steps && f->kit.aggro == d->kit.aggro, "a project from before 1.0.4 plays its groove as written");
    }
    { // 1.0.5 Flair: fills, variations, hits and pauses on any groove
        Pattern a; readGroove(0, a); Flair f; f.on = 1; for (auto& q : f.part) q.every = 0;
        auto with = [&](const Flair& fl, int number = 0) { Pattern p; readGroove(number, p, 1, kAsWritten, kAsWritten, &fl, ~0ull); return p; };
        auto inWin = [](const Pattern& p, int w0, int w1, int pad = -1) { int n = 0; for (int i = 0; i < p.count; ++i) n += p.hit[i].step >= w0 && p.hit[i].step < w1 && (pad < 0 || p.hit[i].pad == pad); return n; };
        Pattern plain = with(f); check(plain.steps == 128 && plain.count == a.count * (128 / a.steps), "Flair lays the groove out over eight bars");
        Flair off = f; off.on = 0; off.part[FFill].every = 1; check(with(off).steps == a.steps && with(off).count == a.count, "switched off it leaves the groove alone");
        Flair pz = f; pz.part[FPause] = {4, 4, 2, 1.f}; Pattern pp = with(pz);
        check(inWin(pp, 60, 64) == 0 && inWin(pp, 124, 128) == 0 && inWin(pp, 0, 60) == inWin(plain, 0, 60) && inWin(pp, 28, 32) == inWin(plain, 28, 32), "a pause empties the last beat of every fourth bar and nothing else");
        Flair pm = f; pm.part[FPause] = {1, 8, 1, 1.f}; Pattern pmid = with(pm); check(inWin(pmid, 4, 12) == 0 && inWin(pmid, 0, 4) == inWin(plain, 0, 4) && inWin(pmid, 20, 28) == 0, "in the middle of the bar when asked, every bar");
        Flair fi = f; fi.part[FFill] = {4, 8, 2, .8f}; Pattern pf = with(fi); int toms = 0; for (int pad : {2, 5, 7, 9, 11, 12, 14, 32, 33, 34}) toms += inWin(pf, 56, 64, pad) - inWin(plain, 56, 64, pad);
        check(toms >= 4 && inWin(pf, 1, 56) == inWin(plain, 1, 56) && inWin(pf, 64, 65, 13) == 1, "a fill plays snare and toms at the end of the fourth bar, and a crash follows on the one");
        Flair hi = f; hi.part[FHits] = {1, 16, 0, 1.f}; Flair lo = hi; lo.part[FHits].amount = .25f; check(with(hi).count > with(lo).count && with(lo).count > plain.count, "hits: the more Amount, the more of them");
        Flair va = f; va.part[FVary] = {2, 16, 0, 1.f}; Pattern pv = with(va); bool same = pv.count == plain.count; if (same) for (int i = 0; i < pv.count; ++i) same &= pv.hit[i].step == plain.hit[i].step && pv.hit[i].vel == plain.hit[i].vel;
        bool firstBar = true; for (int i = 0; i < plain.count && plain.hit[i].step < 16; ++i) firstBar &= pv.hit[i].step == plain.hit[i].step && pv.hit[i].pad == plain.hit[i].pad;
        check(!same && firstBar, "a variation every second bar changes that bar and leaves the first as it was");
        Flair all; all.on = 1; Pattern x = with(all), y = with(all); bool eq = x.count == y.count; for (int i = 0; i < x.count && eq; ++i) eq &= x.hit[i].at == y.hit[i].at && x.hit[i].pad == y.hit[i].pad;
        Flair roll = all; roll.seed = 77; Pattern z = with(roll); bool diff = z.count != x.count; for (int i = 0; i < std::min(x.count, z.count) && !diff; ++i) diff |= x.hit[i].at != z.hit[i].at || x.hit[i].pad != z.hit[i].pad;
        check(eq && diff, "the same roll gives the same groove, a new roll another");
        { bool kept = true; for (uint32_t sd = 1; sd <= 40; ++sd) { Flair w; w.on = 1; w.seed = sd; w.part[FFill].every = 0; w.part[FVary] = {1, 16, 0, 1.f}; w.part[FHits] = {1, 16, 0, 1.f}; w.part[FPause] = {2, 8, 1, .5f}; Pattern q = with(w);
              for (int i = 0; i < plain.count; ++i) if (plain.hit[i].pad == 0) { bool found = false, other = false; for (int j = 0; j < q.count; ++j) if (q.hit[j].step == plain.hit[i].step) { if (q.hit[j].pad == 0) found = q.hit[j].vel == plain.hit[i].vel; } kept &= found && !other; } }
          check(kept, "variations, hits and part pauses never take a kick away or soften it"); }
        { Pattern dr; readGroove(6 * 16 + 3, dr, 1, kAsWritten, 0.f); int n = 0, half = 0; float last = -1; bool grows = true; /* 1.0.7: Trap Drill ends on a snare roll in thirty-second notes */
          for (int i = 0; i < dr.count; ++i) if (dr.hit[i].pad == 2 && dr.hit[i].at >= 28) { ++n; if (dr.hit[i].at - std::floor(dr.hit[i].at) == .5f) ++half; if (last >= 0) grows &= dr.hit[i].at - last == .5f; last = dr.hit[i].at; }
          check(n == 8 && half == 4 && grows && dr.steps == 32, "a roll row plays two thirty-second notes a step"); }
        bool sane = true; for (int i = 0; i < kNumFactoryGrooves; i += 7) { Flair w; w.on = 1; w.seed = i; w.part[FPause].every = 2; w.part[FHits].amount = 1; w.part[FFill].amount = 1; Kit kit = factoryKit(kFactoryGrooves[i].kit); uint64_t mask = 0; for (int q = 0; q < 64; ++q) if (!kit.pad[q].empty()) mask |= 1ull << q;
            for (int sp = 0; sp < 3; ++sp) { Pattern p; readGroove(kFactoryGrooves[i].number, p, sp, kAsWritten, kAsWritten, &w, mask); sane &= p.count > 0 && p.count <= kMaxHits && p.steps % 8 == 0; for (int h = 0; h < p.count; ++h) sane &= (mask >> p.hit[h].pad & 1) && p.hit[h].at >= 0 && p.hit[h].at < p.steps && p.hit[h].vel > 0 && (h == 0 || p.hit[h].at >= p.hit[h - 1].at); } }
        check(sane, "with every part at full, every groove still plays only pads its kit has, in order and inside its bars");
        { // 1.0.12 (long-run audit): an open hat is never cut by a closed hat written on the same moment, and nothing else changes
            int gone = 0, clash = 0; bool kept = true, opens = true;
            for (int i = 0; i < kNumFactoryGrooves; ++i) { const FactoryGroove& g = kFactoryGrooves[i]; const Kit kit = factoryKit(g.kit);
                for (int sp = 0; sp < 3; ++sp) { Pattern raw, p; readGroove(g.number, raw, sp); readGroove(g.number, p, sp); gone += oneHat(p, kit, sp == 0 ? .6f : sp == 2 ? .15f : .3f);
                    int j = 0; for (int h = 0; h < raw.count; ++h) { const GrooveHit& r = raw.hit[h]; if (j < p.count && p.hit[j].at == r.at && p.hit[j].pad == r.pad && p.hit[j].vel == r.vel) { ++j; continue; } kept &= kit.pad[r.pad].fx.choke > 0; opens &= !openHat(kit, r.pad); }
                    kept &= j == p.count;
                    for (int h = 0; h < p.count; ++h) if (openHat(kit, p.hit[h].pad)) for (int k = 0; k < p.count; ++k) clash += k != h && std::fabs(p.hit[k].at - p.hit[h].at) < (sp == 0 ? .6f : sp == 2 ? .15f : .3f) && kit.pad[p.hit[k].pad].fx.choke == kit.pad[p.hit[h].pad].fx.choke && !openHat(kit, p.hit[k].pad); } }
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr); int flairClash = 0;
            for (int n : {0, 5 * 16, 6 * 16, 9 * 16}) { { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(n / 16); d->flair.on = 1; d->flair.part[FHits] = {1, 16, 0, 1.f}; d->flair.part[FVary] = {1, 16, 0, 1.f}; d->setGroove(n); }
                const Pattern& p = d->groove; for (int h = 0; h < p.count; ++h) if (openHat(d->kit, p.hit[h].pad)) for (int k = 0; k < p.count; ++k) flairClash += k != h && std::fabs(p.hit[k].at - p.hit[h].at) < .3f && d->kit.pad[p.hit[k].pad].fx.choke == d->kit.pad[p.hit[h].pad].fx.choke && !openHat(d->kit, p.hit[k].pad); }
            std::printf("  one hi-hat: %d closed hits under an open hat taken out of the factory grooves (three speeds)\n", gone);
            check(gone > 2000 && kept && opens && clash == 0 && flairClash == 0, "an open hat is never cut by a closed hat on the same moment (Flair's hits too); every other hit stays as it was"); }
        { // 1.0.12 (Eetu: the tom fills were way too fast; part 2b: "very rapid hits of multiple bongos"; part 2c: as real drummers
          // play them): Flair's fills on the drum grooves move 110 ms from tom to tom (85 for a pair on one drum, 100 into the crash),
          // eighth triplets at the finest, start at the high rack tom (a higher tom once at most, as the first note; no Hi Tom or Hi
          // Tom 2 in the break kits, House, Hip-Hop or Lo-fi), the note caps, at most two tom notes in a break kit's fill, which the snare leads
            bool ok = true; int fills = 0, tri = 0, snareLed = 0; std::string bad;
            for (int i = 0; i < kNumFactoryGrooves; i += 5) { const FactoryGroove& g = kFactoryGrooves[i]; if ((g.kit >= 12 && g.kit < 20) || std::strstr(g.name, "Brush")) continue;
                Kit kit = factoryKit(g.kit); uint64_t mask = 0; for (int q = 0; q < 64; ++q) if (!kit.pad[q].empty()) mask |= 1ull << q;
                auto tom = [&](int pad) { return std::strstr(kit.pad[pad].name, "Tom") != nullptr; };
                const bool brk = g.kit == 3 || g.kit == 4 || g.kit == 8 || g.kit == 9, noTop = brk || g.kit == 0 || g.kit == 5 || g.kit == 10;
                static const int topOf[23] = {4, 1, 3, 3, 3, 3, 1, 2, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 2, 1};
                const int nine[9] = {14, 12, 11, 9, 7, 5, g.kit == 21 ? 50 : 34, g.kit == 21 ? 49 : 33, g.kit == 21 ? 48 : 32};
                auto above = [&](int pad) { for (int j = 0; j < 9; ++j) if (nine[j] == pad) return noTop ? j < 2 : j < topOf[g.kit]; return false; };
                for (int len : {4, 8, 16}) for (float amt : {.5f, .9f}) for (uint32_t sd = 1; sd <= 2; ++sd) {
                    Flair w; w.on = 1; w.seed = sd; for (auto& q : w.part) q.every = 0; w.part[FFill] = {4, len, 2, amt};
                    Pattern p, q; readGroove(g.number, p, 1, kAsWritten, 0.f, &w, mask); Flair off = w; off.on = 0; readGroove(g.number, q, 1, kAsWritten, 0.f, &off, mask);
                    const float ms = 15000.f / p.bpm; const int qs = q.steps;
                    std::vector<GrooveHit> f; for (int h = 0; h < p.count; ++h) { const GrooveHit& x = p.hit[h]; if (x.step < 64 - len || x.step >= 64 || x.pad == 0) continue;
                        bool old = false; for (int k = 0; k < q.count && !old; ++k) old = q.hit[k].pad == x.pad && std::fabs(std::fmod(q.hit[k].at, (float)qs) - std::fmod(x.at, (float)qs)) < .01f && qs >= 16;
                        if (!old && (tom(x.pad) || x.pad == 2)) f.push_back(x); }
                    int toms = 0, tops = 0, firstTom = -1; bool snare = false;
                    for (size_t k = 0; k < f.size(); ++k) { if (tom(f[k].pad)) { if (firstTom < 0) firstTom = (int)k; ++toms; if (above(f[k].pad)) { ++tops; if ((int)k != firstTom || noTop) tops += 10; } } else snare = true;
                        if (tom(f[k].pad) && std::fabs(f[k].at - std::round(f[k].at)) > .1f && std::fabs(f[k].at - std::round(f[k].at) - p.swing) > .01f) { ++tri; const float r = std::fmod(f[k].at * 3 + .01f, 4.f); if (r > .03f) { ok = false; if (bad.empty()) bad = std::string(g.name) + " sixteenth triplet"; } } }
                    fills += !f.empty(); snareLed += brk && snare;
                    if (tops > (noTop ? 0 : 1) || toms > (brk ? 2 : len <= 4 ? 4 : len <= 8 ? 6 : 10)) { ok = false; if (bad.empty()) bad = std::string(g.name) + " toms " + std::to_string(toms) + " top " + std::to_string(tops); }
                    std::vector<std::pair<float, std::vector<int>>> at; // the notes by time: two at once are both hands
                    for (auto& x : f) { if (at.empty() || x.at - at.back().first > 1e-3f) at.push_back({x.at, {}}); at.back().second.push_back(x.pad); }
                    for (size_t k = 1; k < at.size(); ++k) { const float d = (at[k].first - at[k - 1].first) * ms; bool anyTom = false, same = false;
                        for (int a : at[k].second) for (int b : at[k - 1].second) { anyTom |= tom(a) || tom(b); same |= a == b; }
                        if (anyTom && d < (same ? 84.5f : k + 1 == at.size() ? 99.5f : 109.5f)) { ok = false; if (bad.empty()) bad = std::string(g.name) + " " + std::to_string(len) + " " + std::to_string(amt) + " " + std::to_string(d); } } } }
            check(ok && fills > 100 && tri > 10 && snareLed > 20, ("Flair's fills on the drum grooves move as drummers do: 110 ms from tom to tom, eighth triplets at the finest, from the high rack tom down, the break kits' led by the snare " + bad).c_str());
        }
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->flair = fi; d->flair.seed = 9; d->setGroove(0); }
        auto state = saveState(*d); auto e = std::make_unique<Drums>(); e->setSampleRate(sr);
        check(loadState(*e, state.data(), state.size()) && e->flair.on == 1 && e->flair.seed == 9 && e->flair.part[FFill].every == 4 && e->groove.steps == 128 && e->groove.count == d->groove.count, "a project keeps the flair");
        auto o = std::make_unique<Drums>(); o->setSampleRate(sr); check(loadState(*o, state.data(), state.size() - kAfterFlair - 76) && o->flair.on == 0 && o->groove.steps == a.steps, "a project from before 1.0.5 has none");
    }
    { // 1.0.4: the limiter's look-ahead is told to the host, and every output waits the same time
        auto first = [&](int out, bool limit) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->kit.pad[0].fx.output = (float)out; d->kit.master[MLimit] = limit; }
            std::vector<float> b[4]; for (auto& x : b) x.assign(4096, 0.f); float* o[4] = {b[0].data(), b[1].data(), b[2].data(), b[3].data()}; d->tap(0, 1); d->render(o, 2, 4096);
            const auto& x = b[out ? 2 : 0]; float pk = 0; for (float v : x) pk = std::max(pk, std::fabs(v)); for (int i = 0; i < 4096; ++i) if (std::fabs(x[i]) > pk * .01f) return i - d->latency(); return 9999; };
        const int a = first(0, true), b = first(0, false), c = first(1, true);
        check(std::abs(a - b) <= 2 && std::abs(a - c) <= 2 && a >= 0 && a < 64, "a hit comes out at the same time on the main pair, on its own output, and with the limiter off");
    }
    { // 1.0.13 (Eetu: AGGRO changes the sound, not the volume): every factory kit is as loud at both ends of the knob as at 50, over the three grooves it was measured with
        struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } }; // K weighting, BS.1770
        auto loud = [&](Kit kit, int number, float aggro) { auto d = std::make_unique<Drums>(); d->setSampleRate(48000); kit.aggro = aggro; { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->setGroove(number); } d->setTempo(d->groove.bpm); d->grooveOn = true;
            Bq f[2][2]; for (auto& c : f) { c[0] = {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585}; c[1] = {1, -2, 1, -1.99004745483398, .99007225036621}; }
            float L[480], R[480]; float* o[2] = {L, R}; double e = 0; long n = 0; const int total = (int)(48000 * 60 / d->groove.bpm * 8);
            for (int at = 0; at < total; at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480; ++i) { const double l = f[0][1].run(f[0][0].run(L[i])), r = f[1][1].run(f[1][0].run(R[i])); e += l * l + r * r; ++n; } } return 10 * std::log10(e / n + 1e-12); };
        double worst = 0; int at = 0, end = 0; for (int k = 0; k < kNumFactoryKits; ++k) { const Kit kit = factoryKit(k); std::vector<int> mains; for (const auto& g : kFactoryGrooves) if (g.kit == groovesOf(k) && g.number < kBrushGrooves && !std::strcmp(g.label, "Main")) mains.push_back(g.number);
            double off[2] = {}; for (size_t i : {(size_t)0, mains.size() / 3, 2 * mains.size() / 3}) { const double mid = loud(kit, mains[i], .5f); for (int e : {0, 1}) off[e] += (loud(kit, mains[i], (float)e) - mid) / 3; }
            for (int e : {0, 1}) if (std::fabs(off[e]) > std::fabs(worst)) { worst = off[e]; at = k; end = e; } }
        std::printf("      AGGRO moves %s the most: %+.1f dB at %d\n", factoryKit(at).name, worst, end * 100); check(std::fabs(worst) < 2, "AGGRO at 0 and at 100: every kit as loud as at 50, within 2 dB");
        { // 1.1.0: a brush's drive makes it rougher, not louder (it lifted a ballad's by 20 dB). What is left is the feet and the master section, which squeezes and lifts whatever is quiet
          const Kit jazz = factoryKit(21); const double sticks = loud(jazz, 336, 1); double most = -99, up = -99, down = 99, by = 0; int n = 0; for (int f = 0; f < 8; ++f) { const int number = kBrushGrooves + 16 * f; const double mid = loud(jazz, number, .5f), hot = loud(jazz, number, 1), soft = loud(jazz, number, 0) - mid; most = std::max(most, hot); if (f != 2) { up = std::max(up, hot - mid); by += hot - mid; ++n; } down = std::min(down, soft); }
          std::printf("      AGGRO on brushes: %+.1f dB at 100 on average, at most %+.1f; %+.1f at 0; the loudest %.1f dB beside sticks\n", by / n, up, down, most - sticks); check(by / n < 7 && up < 10 && down > -3 && most < sticks - 4, "AGGRO lifts the brush grooves no more than the ones of 1.0.15 (7 dB on average, 11 at most), and they stay quieter than the kit with sticks"); }
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(14); } const float own = d->kit.aggroTrim[0][10]; const auto st = saveState(*d); auto e = std::make_unique<Drums>(), old = std::make_unique<Drums>(); e->setSampleRate(sr); old->setSampleRate(sr);
        bool none = loadState(*old, st.data(), st.size() - kEndChunk - kPlaceChunk - kRoomChunk - kAggroChunk); for (auto& s : old->kit.aggroTrim) for (float x : s) none &= x == 0;
        check(own != 0 && loadState(*e, st.data(), st.size()) && e->kit.aggroTrim[0][10] == own && none && old->kit.tuning[0] == d->kit.tuning[0], "a project keeps its kit's AGGRO levels; one from before 1.0.13 has none and plays as it did");
        Kit back; const auto bytes = saveKitAll(d->kit); check(loadKitAll(back, bytes.data(), bytes.size()) && back.aggroTrim[0][10] == own && kitFromText(kitToText(d->kit), back) && back.aggroTrim[0][10] == own, "a kit file and a shared kit keep them too");
    }
    { // 1.0.6: the engine rests when nothing rings; the next hit must come out as from a fresh engine
        auto hitAfter = [&](int silence) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(1); }
            std::vector<float> L(256), R(256), out; float* o[2] = {L.data(), R.data()}; for (int at = 0; at < silence; at += 256) d->render(o, 1, 256);
            d->tap(2, 1); for (int at = 0; at < sr; at += 256) { d->render(o, 1, 256); out.insert(out.end(), L.begin(), L.end()); } return out; };
        const auto a = hitAfter(0), b = hitAfter(sr * 4); double diff = 0, sum = 0; bool finite = true; for (size_t i = 0; i < a.size(); ++i) { diff += std::fabs(a[i] - b[i]); sum += std::fabs(a[i]); finite &= std::isfinite(b[i]); }
        check(finite && sum > 10 && diff < sum * 1e-3, "a hit after a long silence sounds as it does on a fresh engine");
    }
    { // 1.0.14: the echo never reads past the end of its memory. A delay a hair longer than a whole number of samples did so once a round, at every tempo that isn't a round one
        double odd = 0; for (int rate : {44100, 48000, 96000, 176400, 192000}) { // a steady input comes back steady, whatever the place in the memory: any step is a sample that isn't the echo's
            auto e = std::make_unique<Echo>(); e->prepare((float)rate); float m[kNumMaster]; std::copy(kMasterDefaults, kMasterDefaults + kNumMaster, m); m[MDlyTime] = 3; m[MDlyFeed] = 0; m[MDlyTone] = 1; m[MDlyLevel] = 1; m[MDlyPing] = 0;
            const double bpm = kDelayBeats[3] * 60 * rate / 20000.002; const int size = (int)(rate * 4.2f) + 8; float in[64], l[64], r[64]; std::fill(in, in + 64, 1.f);
            for (int at = 0; at < size * 3; at += 64) { std::fill(l, l + 64, 0.f); std::fill(r, r + 64, 0.f); e->process(in, in, l, r, 64, m, bpm); if (at > size + rate / 2) for (float x : l) odd = std::max(odd, (double)std::fabs(x)); } }
        char say[120]; std::snprintf(say, sizeof say, "the echo stays inside its memory at every sample rate (a steady sound strays by %.4f)", odd); check(odd < .001, say);
    }
    { // 1.0.14: the window looks at the kit five times a second, for a few microseconds, and the sound waits for it. Until then it left out a block instead: a click now and then
        const engine::FlushDenormals quick; float L[64], R[64]; float* o[2] = {L, R}; auto d = std::make_unique<Drums>(); d->setSampleRate(48000); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); Pad& p = d->kit.pad[1]; const float note = p.fx.note; p = Pad{}; p.fx.note = note; for (Sound& l : p.layer) l.on = 0; Sound& s = p.layer[0]; s.on = 1; s.model = Sine; s.tune = 220; s.decay = 12; s.vary = 0; }
        d->tap(1, .9f); run(*d, 4800); std::atomic<int> look{0}; std::thread window([&] { for (;;) { const int now = look; if (now < 0) return; if (now != 1) { std::this_thread::yield(); continue; } std::lock_guard<std::mutex> g(d->edit); look = 2; const auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(30); while (std::chrono::steady_clock::now() < until) {} } });
        int gaps = 0; for (int b = 0; b < 300; ++b) { look = 1; while (look != 2) std::this_thread::yield(); d->render(o, 1, 64); bool any = false; for (int i = 0; i < 64; ++i) any |= L[i] != 0; gaps += !any; } look = -1; window.join();
        char say[120]; std::snprintf(say, sizeof say, "the window's looks at the kit leave no gap in the sound (%d gaps in 300 looks)", gaps); check(gaps <= 15, say); // a busy computer may stop the window in the middle of a look
        d = std::make_unique<Drums>(); d->setSampleRate(48000); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->setGroove(0); } d->follow = true; const uint32_t before = d->played; double beat = 0; bool fine = true;
        for (int b = 0; b < 400; ++b) { d->transport(true, b % 50 == 7 ? NAN : b % 50 == 8 ? INFINITY : beat); run(*d, 512, &fine); beat += 512 * d->tempo() / 60 / 48000; }
        check(fine && d->played - before > 10 && d->grooveAt >= 0, "a song position that is not a number is passed over, and the groove plays on");
    }
    { // 1.0.13 (Eetu: "a more dry mix", with the space settings for showing space): how far the reverb and echo alone sit under each kit's main groove
        auto space = [&](int k, int state, float aggro) { double drums = 0, room = 0; std::vector<float> dry;
            for (int wet = 0; wet < 2; ++wet) { auto d = std::make_unique<Drums>(); d->setSampleRate(48000); Kit kit = factoryKit(k); kit.applyFx(state, false); kit.aggro = aggro; kit.master[MComp] = kit.master[MTape] = kit.master[MGlue] = kit.master[MLimit] = 0;
                if (!wet) for (Pad& pad : kit.pad) pad.fx.reverb = pad.fx.delay = 0;
                { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->setGroove(kFactoryGrooves[firstGrooveOf(k)].number); } d->setTempo(d->groove.bpm); d->grooveOn = true; float l[480], r[480]; float* o[2] = {l, r}; size_t at = 0;
                for (int b = 0, n = (int)(48000 * 480 / d->groove.bpm / 480); b < n; ++b) { d->render(o, 1, 480); for (int i = 0; i < 480; ++i) for (float x : {l[i], r[i]}) { if (!wet) { dry.push_back(x); drums += x * x; } else { const double y = x - dry[at++]; room += y * y; } } } }
            return (float)(10 * std::log10((room + 1e-12) / (drums + 1e-12))); };
        float most = -99, mellow = -99; bool grows = true; int at = 0;
        for (int k = 0; k < kNumFactoryKits; ++k) { const float mix = space(k, 2, .5f), little = space(k, 1, .5f), big = space(k, 3, .5f); if (mix > most) most = mix, at = k; mellow = std::max(mellow, space(k, 2, 0)); grows &= little > mix + 1 && big > little + 1; }
        std::printf("      the most room in Mix: %s, %.1f dB under the drums; at AGGRO 0 %.1f\n", factoryKit(at).name, most, mellow);
        check(most < -22 && mellow < -18, "Mix is a dry mix in every kit, with AGGRO all the way down too"); check(grows, "Room has more space than Mix in every kit, and Big more than Room");
    }
    { // 1.0.8: FX states. Every kit starts Dry; Room, Mix and Big bring their effects in; a project keeps them; AGGRO adds no room in Dry
        bool dry = true, distinct = true; for (int k = 0; k < kNumFactoryKits; ++k) { const Kit f = factoryKit(k); dry &= f.fxIndex() == 0 && f.master[MComp] == 0 && f.master[MTape] == 0 && f.master[MGlue] == 0;
            for (const Pad& p : f.pad) dry &= p.fx.reverb == 0 && p.fx.delay == 0; distinct &= f.fxs[1].master[MRevSize - kFxFirst] != f.fxs[3].master[MRevSize - kFxFirst]; }
        check(dry, "every factory kit starts Dry: no reverb, echo, compressor, tape, glue or sends"); check(distinct, "and every kit has a Room and a Big of its own");
        auto tail = [&](int state, float aggro) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->kit.aggro = aggro; d->set(kFxParam, toNorm(kFxField, (float)state)); }
            d->tap(2, 1); run(*d, sr); return run(*d, sr / 2); }; // what is left a second after a snare
        check(tail(0, .5f) < 1e-3f && tail(3, .5f) > 3e-3f, "Dry leaves no tail after the snare; Big does");
        check(tail(0, 0) < 1e-3f, "AGGRO at mellow adds no room to a Dry kit");
        Kit k = factoryKit(4); k.applyFx(1); const float room = k.master[MRevSize]; k.master[MRevSize] = .12f; k.applyFx(2); const bool mixIn = k.master[MRevSize] == k.fxs[2].master[MRevSize - kFxFirst]; k.applyFx(1);
        check(room > 0 && mixIn && k.master[MRevSize] == .12f, "a tweak made in one state is still there on the way back");
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = k; d->kit.applyFx(3); d->kit.master[MDlyFeed] = .61f; }
        auto st = saveState(*d); auto e = std::make_unique<Drums>(); e->setSampleRate(sr);
        check(loadState(*e, st.data(), st.size()) && e->kit.fxIndex() == 3 && e->kit.master[MDlyFeed] == .61f && e->kit.fxs[1].master[MRevSize - kFxFirst] == .12f && e->kit.fxs[0].trim == d->kit.fxs[0].trim, "a project keeps its FX state and all four");
        auto o = std::make_unique<Drums>(); o->setSampleRate(sr);
        check(loadState(*o, st.data(), st.size() - kAfterFlair) && o->kit.fxIndex() == 2 && o->kit.master[MDlyFeed] == .61f && o->kit.fxs[2].trim == 0 && o->kit.fxs[0].master[MRevLevel - kFxFirst] == 0, "a project from before 1.0.8 keeps its effects as they were, as its Mix");
        Kit back; const auto bytes = saveKitAll(d->kit); check(loadKitAll(back, bytes.data(), bytes.size()) && back.fxIndex() == 3 && back.fxs[1].master[MRevSize - kFxFirst] == .12f, "a kit file keeps its four states");
        auto u = std::make_unique<Drums>(); u->setSampleRate(sr); { std::lock_guard<std::mutex> g(u->edit); u->kit = factoryKit(0); } u->set(kFxParam, toNorm(kFxField, 2)); const bool viaHost = u->kit.fxIndex() == 2 && u->kit.master[MRevLevel] > 0;
        char t[32]; formatParam(kFxParam, 3, t, sizeof t); float back3 = -1; check(viaHost && !std::strcmp(t, "Big") && parseParam(kFxParam, "Room", back3, 3) && back3 == 1, "the host's FX parameter picks a state by name");
        auto loud = [&](int state) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->kit.applyFx(state); d->setGroove(0); } d->grooveOn = true;
            std::vector<float> L(512), R(512); float* o2[2] = {L.data(), R.data()}; double e2 = 0; for (int at = 0; at < sr * 8; at += 512) { d->render(o2, 1, 512); for (int i = 0; i < 512; ++i) e2 += L[i] * L[i] + R[i] * R[i]; } return 10 * std::log10(e2 + 1e-12); };
        const double l0 = loud(0), l1 = loud(1), l2 = loud(2), l3 = loud(3);
        check(std::fabs(l1 - l0) < 2.5 && std::fabs(l2 - l0) < 2.5 && std::fabs(l3 - l0) < 2.5, "a groove is about as loud in every state");
    }
    { // 1.0.10: brush sweeps hold while the note is held, from a fresh engine too; soft hits are darker than hard ones
        auto padOf = [](const Kit& k, const char* name) { for (int i = 0; i < kPads; ++i) if (!std::strcmp(k.pad[i].name, name)) return i; return -1; };
        auto take = [&](int kit, const char* name, float vel, int gate, int len) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(kit); }
            std::vector<float> L(256), R(256), out; float* o[2] = {L.data(), R.data()}; const int i = padOf(d->kit, name); if (i < 0) return out;
            d->trigger(i, vel, gate); for (int at = 0; at < len; at += 256) { d->render(o, 1, 256); out.insert(out.end(), L.begin(), L.end()); } return out; };
        auto rms = [](const std::vector<float>& x, double a, double b) { double e = 0; int n = 0; for (size_t i = (size_t)(a * 48000); i < (size_t)(b * 48000) && i < x.size(); ++i, ++n) e += x[i] * x[i]; return n ? std::sqrt(e / n) : 0.0; };
        const auto stir = take(21, "Brush Stir", .8f, (int)(1.5 * sr), sr * 5 / 2);
        check(stir.size() && rms(stir, 1.3, 1.45) > .5 * rms(stir, .4, .55) && rms(stir, 2.1, 2.4) < .001 * rms(stir, .4, .55), "a held brush stir keeps moving until the note ends, then the hand lifts it and it stops");
        auto bright = [&](const std::vector<float>& x) { double e = 0, d = 0; for (size_t i = 1; i < x.size() && i < 4800; ++i) { e += x[i] * x[i]; d += (x[i] - x[i - 1]) * (x[i] - x[i - 1]); } return e > 0 ? d / e : 0.0; };
        bool darker = true; for (const char* n : {"Kick", "Snare", "Closed Hat"}) darker &= bright(take(20, n, .3f, 0, sr / 4)) < .9 * bright(take(20, n, 1, 0, sr / 4));
        check(darker, "in GM Acoustic a soft kick, snare and hat are darker than hard ones, not only quieter");
        check(bright(take(0, "Snare", .3f, 0, sr / 4)) < .95 * bright(take(0, "Snare", 1, 0, sr / 4)), "and the House snare too");
        { // 1.0.11: Flair's fills on a brush groove stay on brushes (Eetu: the toms in the brush fills sound bad)
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr); bool brushOnly = true; int fillHits = 0;
            for (int num : {337, 338, 346}) { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(21); d->flair.on = 1; d->flair.part[FFill] = {1, 8, 2, 1.f}; d->flair.part[FVary] = d->flair.part[FHits] = {0, 16, 0, 0}; d->setGroove(num);
                for (int i = 0; i < d->groove.count; ++i) { const int pad = d->groove.hit[i].pad; brushOnly &= pad != 2 && pad != 5 && pad != 7 && pad != 9 && pad != 11 && pad != 13 && pad != 14; fillHits += pad == 33 || pad == 34; } }
            check(brushOnly && fillHits > 0, "Flair fills on the brush grooves play brush strokes, no stick snare, toms or crash");
        }
    }
    { // 1.0.15: the wire brush. Notes that touch are one brush that stays on the head, a gap lifts it, and a jazz drummer has two hands
        enum { Left = 38, LeftTap = 18, Right = 32 };
        struct Note { int pad; double on, off; float vel; };
        float wrist = 0, aggro = .5f; int under = Membrane; // a roll's shake, the AGGRO knob, and what the taps land on
        auto play = [&](const std::vector<Note>& notes, double secs, bool overlap, int* most = nullptr) { // overlap: the next key goes down a moment before the last one comes up, as fingers do
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr);
            { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(21); d->kit.aggro = aggro;
              for (int pad : {(int)Left, (int)LeftTap, (int)Right}) { Pad& q = d->kit.pad[pad]; for (auto& l : q.layer) l.on = 0; Sound& l = q.layer[0]; l = Sound(); l.on = 1; l.model = Membrane; l.tune = 199; l.snap = 0; l.noise = pad == Left ? 1.f : .0825f; l.noiseMode = (float)(pad == Left ? NoiseStir : NoiseWires); l.body = .6f; l.spread = pad == Left ? 1.f : .3f;
                  l.attack = pad == Left ? .03f : .008f; l.decay = .6f; l.noiseDecay = pad == Left ? .09f : .3f; l.vary = .4f; q.fx.choke = pad == Right ? 6.f : 5.f; q.fx.level = pad == Left ? -26.f : 11.f; l.level = pad == Left ? 1.f : 2.f; q.fx.reverb = q.fx.delay = 0; if (pad != Left) l.tone = .68f, l.velTone = 1, l.body = .32f, l.noise = .15f, l.noiseRes = .5f, l.attack = .005f, l.noiseDecay = .265f, l.model = (float)under; else l.snap = wrist; } }
            struct Event { long at; bool on; int pad; float vel; }; std::vector<Event> ev;
            for (const Note& n : notes) { ev.push_back({std::lround(n.on * sr / 64) * 2 + (overlap ? 0 : 1), true, n.pad, n.vel}); ev.push_back({std::lround(n.off * sr / 64) * 2 + (overlap ? 1 : 0), false, n.pad, 0}); }
            std::sort(ev.begin(), ev.end(), [](const Event& a, const Event& b) { return a.at < b.at; });
            std::vector<float> L(64), R(64), out; float* o[2] = {L.data(), R.data()}; size_t e = 0; if (most) *most = 0;
            for (long b = 0; b < (long)(secs * sr / 64); ++b) {
                for (; e < ev.size() && ev[e].at / 2 <= b; ++e) { if (ev[e].on) d->tap(ev[e].pad, ev[e].vel, true); else d->releaseNote((int)d->kit.pad[ev[e].pad].fx.note); }
                d->render(o, 1, 64); out.insert(out.end(), L.begin(), L.end()); if (most) *most = std::max(*most, d->activeVoices());
            }
            return out; };
        auto levels = [](const std::vector<float>& x, double a, double b) { // the wires' level (the highs) in steps of 20 ms, dB
            std::vector<double> v; for (size_t i = std::max<size_t>(1, (size_t)(a * 48000)); i + 960 <= std::min(x.size(), (size_t)(b * 48000)); i += 960) { double q = 1e-14; for (size_t k = i; k < i + 960; ++k) q += (x[k] - x[k - 1]) * (x[k] - x[k - 1]); v.push_back(10 * std::log10(q)); } return v; };
        auto middle = [](std::vector<double> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; }; auto least = [](const std::vector<double>& v) { return *std::min_element(v.begin(), v.end()); };
        std::vector<Note> on; for (int i = 0; i < 6; ++i) on.push_back({Left, i * .45, (i + 1) * .45, i % 2 ? .6f : .5f});
        for (bool overlap : {true, false}) { int most = 0; const auto v = levels(play(on, 2.7, overlap, &most), .15, 2.65); check(least(v) > middle(v) - 12 && most == 1, overlap ? "brush notes that overlap are one brush that never leaves the head" : "brush notes that touch are one brush that never leaves the head"); }
        const auto gap = play({{Left, 0, .3, .5f}, {Left, .5, 1.1, .5f}}, 2, false); const double moving = middle(levels(gap, .12, .28));
        check(middle(levels(gap, .42, .49)) < moving - 40 && middle(levels(gap, .6, 1.05)) > moving - 5 && middle(levels(gap, 1.4, 1.95)) < moving - 40, "a gap between the notes lifts the brush, and the next note puts it down again");
        const std::vector<Note> stay = {{Left, 0, 2, .5f}};
        auto with = [&](int pad) { auto n = stay; n.push_back({pad, .6, .8, .5f}); return play(n, 2, false); };
        const double before = middle(levels(play(stay, 2, false), 1.3, 1.9));
        check(std::fabs(middle(levels(with(Right), 1.3, 1.9)) - before) < 3, "the right hand's tap leaves the left hand's brush on the head");
        check(middle(levels(with(LeftTap), 1.3, 1.9)) < before - 20, "a tap of the same hand takes its brush off the head");
        auto crossings = [](const std::vector<float>& x) { int c = 0; for (size_t i = 24000; i < x.size(); ++i) c += (x[i - 1] < 0) != (x[i] < 0); return c / (double)(x.size() - 24000); };
        std::vector<Note> slow, fast; for (int i = 0; i < 2; ++i) slow.push_back({Left, (double)i, i + 1., .5f}); for (int i = 0; i < 5; ++i) fast.push_back({Left, i * .4, (i + 1) * .4, .5f});
        const auto a = play(slow, 2, true), b = play(fast, 2, true); check(crossings(b) > 1.25 * crossings(a) && middle(levels(b, .5, 1.9)) > middle(levels(a, .5, 1.9)) + 3, "a shorter stroke moves the brush faster: brighter and louder");
        // How long a note is says how long the stroke lasts, and how hard it is played whether it whispers or scratches (Eetu's ask with take C)
        auto tapped = [&](double length, float vel) { return play({{Right, 0, length, vel}}, 1.2, false); };
        { const double dry = middle(levels(tapped(.03, .5f), .08, .14)), damp = middle(levels(tapped(.06, .5f), .08, .14)), rings = middle(levels(tapped(.13, .5f), .08, .14)), pattern = middle(levels(tapped(.005, .5f), .08, .14));
          check(dry < damp - 4 && damp < rings - 4, "the shorter the note, the drier the tap"); check(std::fabs(pattern - rings) < 1.5, "a step of a pattern, which has next to no length, plays the tap as made");
          const auto slides = tapped(.9, .5f); check(middle(levels(slides, .5, .85)) > middle(levels(tapped(.13, .5f), .5, .85)) + 25 && middle(levels(slides, 1., 1.18)) < middle(levels(slides, .5, .85)) - 25, "a tap that is held slides on until its note ends"); }
        { const auto soft = play({{Left, 0, 1.4, .25f}}, 1.4, false), hard = play({{Left, 0, 1.4, .9f}}, 1.4, false); check(crossings(hard) > 1.3 * crossings(soft) && middle(levels(hard, .5, 1.3)) > middle(levels(soft, .5, 1.3)) + 12, "a hard stroke of the brush is brighter than a soft one, not only louder");
          auto keen = [&](const std::vector<float>& x) { double e = 0, h = 0; for (size_t i = 2; i < 2400; ++i) { const double u = x[i] - x[i - 1], v = u - (x[i - 1] - x[i - 2]); e += u * u; h += v * v; } return h / e; }; /* of the wires alone: the drum under them grows, too */ check(keen(tapped(.13, .95f)) > 1.5 * keen(tapped(.13, .25f)), "and so is a hard tap"); }
        { auto two = [&](double second) { return play({{Right, 0, 1.1, .5f}, {Right, second, second + .13, .5f}}, 1.2, false); }; const auto x = two(.5); check(middle(levels(x, .95, 1.1)) < middle(levels(two(5), .95, 1.1)) - 15, "a slide ends with the same hand's next stroke"); }
        { // 1.1.0: Snap makes a roll of a brush that glides, the wrist shakes it 14 times a second; AGGRO, which adds Snap to every other sound, leaves it gliding
          auto shakes = [&](float snap, float knob) { wrist = snap; aggro = knob; const auto x = play({{Left, 0, 3, .5f}}, 3, false); wrist = 0; aggro = .5f; // how much of the level's movement between 5 and 40 Hz lies at 11 to 17
              std::vector<double> v; double mean = 0; for (size_t i = 24000; i + 240 <= x.size(); i += 240) { double q = 0; for (size_t k = i; k < i + 240; ++k) q += (x[k] - x[k - 1]) * (x[k] - x[k - 1]); v.push_back(std::sqrt(q)); mean += v.back() / 500; }
              double in = 0, all = 0; for (double f = 5; f < 40; f += .4) { double c = 0, s = 0; for (size_t i = 0; i < v.size(); ++i) { const double w = .5 - .5 * std::cos(2 * M_PI * i / v.size()); c += (v[i] - mean) * w * std::cos(2 * M_PI * f * i / 200); s += (v[i] - mean) * w * std::sin(2 * M_PI * f * i / 200); } all += c * c + s * s; if (f >= 11 && f <= 17) in += c * c + s * s; }
              return in / all; };
          const double still = shakes(0, .5f), roll = shakes(.6f, .5f), angry = shakes(0, 1); char say[160]; std::snprintf(say, sizeof say, "Snap shakes a gliding brush 14 times a second, a roll, and AGGRO alone doesn't (%.2f of its movement, %.2f without, %.2f at full AGGRO)", roll, still, angry);
          check(roll > 2 * still && roll > .5 && angry < 1.5 * still, say); }
        { const double head = middle(levels(tapped(.9, .5f), .5, .85)); under = Block; const double rim = middle(levels(tapped(.9, .5f), .5, .85)); under = Membrane; char say[120]; std::snprintf(say, sizeof say, "a brush held on a rim doesn't slide, as it does on a head (%.0f dB under it)", head - rim); check(rim < head - 25, say); }
        { // whatever a layer is made of, its noise can be changed without a shock: the taps were 20 to 40 dB louder than any other sound on every model
          float top = 0, low = 9; int worst = 0; for (int c = 0; c < Hit * kNumNoiseModes; ++c) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); Pad& q = d->kit.pad[0]; for (auto& l : q.layer) l.on = 0; Sound& l = q.layer[0]; l = Sound(); l.on = 1; l.noise = 1; l.model = (float)(c / kNumNoiseModes); l.noiseMode = (float)(c % kNumNoiseModes); q.fx.output = 1; }
              std::vector<float> out[4]; float* o[4]; for (int k = 0; k < 4; ++k) out[k].resize(256), o[k] = out[k].data(); float x = 0; d->tap(0, 1); for (int b = 0; b < 48; ++b) { d->render(o, 2, 256); for (int k = 2; k < 4; ++k) for (float v : out[k]) x = std::max(x, std::fabs(v)); } if (x > top) top = x, worst = c; low = std::min(low, x); }
          char say[200]; std::snprintf(say, sizeof say, "every model plays with every kind of noise at a sane level (peaks %.2f to %.2f, the loudest model %d with noise %d)", low, top, worst / kNumNoiseModes, worst % kNumNoiseModes); check(top < 3.5f && low > .2f, say); }
    }
    { // 1.1.0: Flair in brush language (BrushPlay.h). Whatever it deals, a drummer with two hands and two brushes can play it
        namespace br = brush; using Strokes = Few<GrooveHit, 2 * kMaxHits>;
        struct Time { float bpm; int bar; bool swung; float swing; };
        const Time times[] = {{62, 16, true, 0}, {132, 16, true, -.176f}, {210, 16, true, -.48f}, {138, 12, true, -.1f}, {124, 16, false, 0}}; // a ballad, medium swing, up tempo, a waltz, a bossa nova
        auto keepsTime = [](const Time& t, Strokes& v) { // eight bars: the left brush goes round, the right hand taps the time, the feet keep it
            v.cut(v.begin()); const float ms = t.bpm / 15000; auto add = [&](float at, int pad, float vel, float len) { v.push_back({at, (uint8_t)pad, (uint8_t)std::lround(at), vel, std::min(len, 8.f * t.bar - at)}); };
            for (int b = 0; b < 8; ++b) for (int beat = 0; beat < t.bar / 4; ++beat) { const float at = b * t.bar + beat * 4.f, late = at + 3 + (t.swung ? t.swing : 0.f);
                add(at, br::Kick, .2f, 2); if (beat & 1) add(at, br::FootHat, .5f, 2); add(at, br::Tap, beat & 1 ? .5f : .4f, 150 * ms); if (beat & 1) add(late, br::Tap, .3f, 150 * ms);
                if (t.bar == 12 ? beat == 0 : !(beat & 1)) add(at, br::Circle, .5f, t.bar == 12 ? 12.f : 8.f); if (b % 3 == 2 && beat == 1) add(late, br::LTap, .3f, 150 * ms); } };
        auto played = [&](const Time& t, const Flair& f, uint64_t mask, Strokes& v) { keepsTime(t, v); brushFlair(v, f, 32768, mask, 8 * t.bar, t.bar, t.bpm, t.swung, t.swing, 1.f); partBrushes(v, 8 * t.bar, t.bpm); };
        auto fair = [](const Time& t, Strokes& v) { // no hand strikes twice within 80 ms or while its brush lies on the head, and nothing goes on past the last bar
            const float ms = t.bpm / 15000; int bad = 0; float last[2] = {-99, -99}, down = -99;
            for (auto& h : v) { bad += h.at < 0 || h.at + h.len > 8 * t.bar + .001f || h.vel <= 0 || h.vel > 1; if (br::foot(h.pad)) continue; const int hand = br::left(h.pad);
                if (br::glides(h.pad)) { if (hand) down = std::max(down, h.at + h.len); continue; } bad += h.at - last[hand] < 80 * ms; bad += hand && h.at < down - .02f; last[hand] = h.at; }
            return bad; };
        auto same = [](Strokes& a, Strokes& b) { if (a.size() != b.size()) return false; for (size_t i = 0; i < a.size(); ++i) if (a[i].at != b[i].at || a[i].pad != b[i].pad || a[i].vel != b[i].vel || a[i].len != b[i].len) return false; return true; };
        auto v = std::make_unique<Strokes>(), w = std::make_unique<Strokes>(); std::mt19937 dice(11); auto pick = [&](std::initializer_list<float> l) { return l.begin()[dice() % l.size()]; };
        int bad = 0, deals = 0, moved = 0, twice = 0, foreign = 0, toms = 0, strokes = 0;
        for (int seed = 1; seed <= 240; ++seed) for (auto& t : times) { Flair f; f.on = 2; f.seed = seed; for (auto& p : f.part) p = {(int32_t)pick({0, 0, 1, 2, 4, 8}), (int32_t)pick({2, 4, 8, 16}), (int32_t)pick({0, 1, 2}), pick({.1f, .25f, .5f, .75f, 1.f})};
            played(t, f, ~0ull, *v); bad += fair(t, *v); ++deals; played(t, f, ~0ull, *w); twice += same(*v, *w); f.seed += 1000; played(t, f, ~0ull, *w); moved += !same(*v, *w);
            for (auto& h : *v) toms += h.pad == br::FloorTom || h.pad == br::HiTom, ++strokes; played(t, f, ~(1ull << br::Accent | 1ull << br::LTap), *w); for (auto& h : *w) foreign += h.pad == br::Accent; }
        char b[200]; std::snprintf(b, sizeof b, "Flair for brushes: two hands play every one of %d deals, and nothing sounds past the last bar (%d faults)", deals, bad); check(!bad, b);
        check(twice == deals && moved > deals / 2, "the same seed deals the same strokes, another one others");
        std::snprintf(b, sizeof b, "its fills leave the toms nearly alone (%d of %d strokes)", toms, strokes); check(toms * 50 < strokes, b);
        check(!foreign, "a pad that the kit does without isn't played");
        // a fill of half a bar ends in an accent with the kick on the next one, a pause of a whole bar takes both brushes off the head
        int landed = 0, fills = 0, sounds = 0; for (int seed = 1; seed <= 40; ++seed) for (auto& t : times) { Flair f; f.on = 2; f.seed = seed; for (auto& p : f.part) p.every = 0; f.part[FFill] = {2, 8, 2, .6f}; played(t, f, ~0ull, *v);
            for (int bar = 0; bar < 8; bar += 2) { bool hand = false, kick = false; for (auto& h : *v) if (std::fabs(h.at - bar * t.bar) < .5f) hand |= (h.pad == br::Accent || h.pad == br::LSlap) && h.vel > .45f, kick |= h.pad == br::Kick && h.vel >= .5f; landed += hand && kick; ++fills; }
            f.part[FFill].every = 0; f.part[FPause] = {4, 16, 0, 1}; played(t, f, ~0ull, *v); for (auto& h : *v) for (int bar : {3, 7}) sounds += h.at < (bar + 1) * t.bar - .4f && h.at + (br::glides(h.pad) ? h.len : 0.f) > bar * t.bar + .1f; }
        std::snprintf(b, sizeof b, "a brush fill lands on the next one, with the kick (%d of %d)", landed, fills); check(landed == fills, b);
        std::snprintf(b, sizeof b, "in a whole bar's pause both brushes are off the head and the feet rest (%d sounds)", sounds); check(!sounds, b);
    }
    { // 1.1.0: the 174 variations written anew say something that their Main doesn't, and the old ones stay for the projects that play them
        char say[300]; auto p = std::make_unique<Pattern>(), m = std::make_unique<Pattern>(); int many = 0, homeless = 0, dull = 0, kickless = 0, straight = 0, loose = 0; std::string where; const auto has = [](uint64_t set, int pad) { return (set >> pad & 1) != 0; };
        const auto strokes = [](const Pattern& p, int bars) { std::set<std::pair<int, int>> s; for (int from = 0; from < bars * 16; from += p.steps) for (int i = 0; i < p.count; ++i) if (from + p.hit[i].step < bars * 16) s.insert({p.hit[i].pad, from + p.hit[i].step}); return s; };
        for (const FactoryGroove& g : kFactoryGrooves) if (g.number >= kNewVariations && g.number < kRollGrooves) { ++many; const std::string label = g.label; const bool drums = g.kit < 12 || g.kit >= 20; int wrong = 0;
            const int o = grooveIndex(g.number - kNewVariations + 4096); wrong += o < 0 || g.hidden || !kFactoryGrooves[o].hidden || std::strcmp(kFactoryGrooves[o].name, g.name) || kFactoryGrooves[o].kit != g.kit || kFactoryGrooves[o].family != g.family; homeless += wrong;
            readGroove(g.number, *p, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 0); readGroove(g.family, *m, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 0); const int bars = std::max(p->steps, m->steps) / 16; const auto a = strokes(*p, bars), b = strokes(*m, bars); int other = 0; for (const auto& x : a) other += !b.count(x); for (const auto& x : b) other += !a.count(x);
            const bool same = other < 3; dull += same; wrong += same;
            if (drums && label == "Intro") { bool in = false, own = false; for (const auto& x : a) in |= has(kKicksOf[g.kit], x.first); for (const auto& x : b) own |= has(kKicksOf[g.kit], x.first); kickless += own && !in; wrong += own && !in; }
            if (drums && label == "Half time") { int back = 0; for (int i = 0; i < p->count; ++i) { const int at = p->hit[i].step % 16; back += has(kSnaresOf[g.kit], p->hit[i].pad) && p->hit[i].vel > .6f && (at == 4 || at == 12); } const bool on = back * 2 * 16 > p->steps; straight += on; wrong += on; } // one stroke in two bars may lead into the next
            readGroove(g.number, *p); for (int i = 0; i < p->count; ++i) if (p->hit[i].at < 0 || p->hit[i].at >= p->steps) { ++loose; ++wrong; break; } if (wrong && where.empty()) where = std::string(", first ") + g.name; }
        std::snprintf(say, sizeof say, "%d variations are written anew, each in the place of an old one that left the menu (%d are not%s)", many, homeless, where.c_str()); check(many == 174 && !homeless, say);
        std::snprintf(say, sizeof say, "each of them plays something else than its Main (%d don't), an intro has the kick (%d don't), a half time has no backbeat on two and four (%d do), and all keep to their bars (%d don't)", dull, kickless, straight, loose); check(!dull && !kickless && !straight && !loose, say);
        auto d = std::make_unique<Drums>(), o = std::make_unique<Drums>(); d->setSampleRate(sr); o->setSampleRate(sr); const auto put = [](Drums& d, int n) { std::lock_guard<std::mutex> l(d.edit); d.setGroove(n); }; int lost = 0, moved = 0, tried = 0;
        for (const FactoryGroove& g : kFactoryGrooves) if (g.number >= kNewVariations && g.number < kRollGrooves) { const int old = g.number - kNewVariations + 4096; switchKit(*d, factoryKit(g.kit)); put(*d, old); const Pattern before = d->groove; const auto was = saveState(*d); lost += !loadState(*o, was.data(), was.size()) || o->groove.number != old || !alike(o->groove, before);
            const int to = (g.kit + 1) % 23; switchKit(*d, factoryKit(to)); const FactoryGroove& now = kFactoryGrooves[grooveIndex(d->groove.number)]; ++tried; moved += now.kit != to || now.hidden; put(*d, g.number); switchKit(*d, factoryKit(to)); switchKit(*d, factoryKit(g.kit)); }
        std::snprintf(say, sizeof say, "a project that plays an old one keeps it stroke for stroke (%d of %d don't), and another kit brings a groove from its menu (%d don't)", lost, tried, moved); check(!lost && !moved, say);
        switchKit(*d, factoryKit(6)); const int back = kNewVariations + 6 * 16 * 8; int at = -1; for (int i = 0; i < 8 && at < 0; ++i) if (grooveIndex(back + i) >= 0) at = back + i; put(*d, at); switchKit(*d, factoryKit(6)); const bool stays = at >= 0 && d->groove.number == at; put(*d, at - kNewVariations + 4096); switchKit(*d, factoryKit(6)); check(stays && d->groove.number == at, "the kit picked once more keeps a new one and brings it for an old one");
    }
    { // 1.1.0 (Eetu: "a synth DnB kit "Tech DnB" ... it should still be able to play all DnB grooves")
        char say[300]; std::string part[2][kPads]; const Kit a = factoryKit(3, part[0]), b = factoryKit(23, part[1]); int other = 0, same = 0; for (int i = 0; i < kPads; ++i) { other += part[0][i] != part[1][i] || a.pad[i].fx.group != b.pad[i].fx.group || a.pad[i].fx.choke != b.pad[i].fx.choke; same += !a.pad[i].empty() && !std::memcmp(a.pad[i].layer, b.pad[i].layer, sizeof a.pad[i].layer); }
        std::snprintf(say, sizeof say, "Tech DnB has the DnB kit's pads in their places (%d are not), and a sound of its own on each (%d are DnB's)", other, same); check(!std::strcmp(b.name, "Tech DnB") && !other && !same, say);
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); int all = 0, lost = 0, back = 0, off = 0; for (const FactoryGroove& g : kFactoryGrooves) if (g.kit == 3 && !g.hidden) { ++all; switchKit(*d, a); { std::lock_guard<std::mutex> l(d->edit); d->setGroove(g.number); } const Pattern was = d->groove;
            switchKit(*d, b); lost += [&] { std::vector<std::array<float, 3>> x[2]; for (int v = 0; v < 2; ++v) { const Pattern& p = v ? d->groove : was; for (int i = 0; i < p.count; ++i) x[v].push_back({(float)p.hit[i].pad, p.hit[i].at, p.hit[i].vel}); std::sort(x[v].begin(), x[v].end()); } bool ok = x[0].size() == x[1].size() && d->groove.number == was.number; for (size_t i = 0; ok && i < x[0].size(); ++i) ok = x[0][i][0] == x[1][i][0] && x[0][i][2] == x[1][i][2] && std::fabs(x[0][i][1] - x[1][i][1]) * 15000 / was.bpm < 15; return !ok; }(); /* placeHits starts a shaker that swells a little earlier than a quick one */ switchKit(*d, a); back += !alike(d->groove, was); switchKit(*d, b); switchKit(*d, factoryKit(4)); off += d->groove.kit != 4; }
        std::snprintf(say, sizeof say, "all %d grooves of DnB play on it stroke for stroke (%d don't) and go back with the kit (%d don't); another kit brings its own (%d don't)", all, lost, back, off); check(all > 90 && !lost && !back && !off, say);
        int places = 0, host = 0; const int then[23] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 20, 21, 22, 12, 13, 14, 15, 16, 17, 18, 19}; for (int k = 0; k < kNumFactoryKits; ++k) places += placeOfKit(k) >= 0 && kitAt(placeOfKit(k)) == k && hostKitAt(hostPlaceOf(k)) == k; for (int p = 0; p < 23; ++p) host += hostKitAt(p) == then[p];
        check(places == kNumFactoryKits && stepKit(3, 1) == 23 && stepKit(23, 1) == 4 && stepKit(4, -1) == 23, "it stands after DnB in the menu, and every kit has one place"); check(host == 23, "a host's list has the 23 kits where they were, so automation from before brings the same ones");
        switchKit(*d, b); const auto data = saveState(*d); auto e = std::make_unique<Drums>(); check(loadState(*e, data.data(), data.size()) && factoryIndexOf(e->kit) == 23 && alike(e->groove, d->groove), "a project keeps the kit and its groove");
    }
    { // 1.1.0 (Eetu: "machine-gun like snare fills and variations"): the rolls of DnB and drill
        char say[300]; auto p = std::make_unique<Pattern>(); int many = 0, fills = 0, weak = 0, crowded = 0; float fastest = 99; std::string where;
        for (const FactoryGroove& g : kFactoryGrooves) if (g.number >= kRollGrooves && g.number < kBrushGrooves) { ++many; const bool fill = !std::strcmp(g.label, "Roll fill"); fills += fill; readGroove(g.number, *p); std::vector<const GrooveHit*> s; for (int i = 0; i < p->count; ++i) if (kSnaresOf[g.kit] >> p->hit[i].pad & 1) s.push_back(&p->hit[i]);
            std::vector<std::pair<float, float>> bursts; std::vector<int> sizes; float top = 0; int run = 1; auto ends = [&](size_t i) { if (run > 3) { bursts.push_back({s[i]->at, top}); sizes.push_back(run); } run = 1; top = 0; }; // four strokes or more, each within 80 ms of the one before
            for (size_t i = 1; i < s.size(); ++i) { const float ms = (s[i]->at - s[i - 1]->at) * 15000 / g.bpm; if (ms < 20) continue; if (s[i]->pad == s[i - 1]->pad) fastest = std::min(fastest, ms); if (ms < 80) ++run, top = std::max(top, s[i]->vel); else ends(i - 1); } if (!s.empty()) ends(s.size() - 1);
            int before = 0; float loud = 0; for (const auto& b : bursts) if (b.first < 47) ++before, loud = std::max(loud, b.second); const bool lands = !bursts.empty() && bursts.back().first > 60 && sizes.back() >= 6 && bursts.back().second > .8f, few = before <= (fill ? 0 : 1) && bursts.size() <= (fill ? 3 : 2) && loud < .8f && p->steps == 64; weak += !lands; crowded += !few; if ((!lands || !few) && where.empty()) where = std::string(", first ") + g.name; }
        std::snprintf(say, sizeof say, "%d grooves with snare rolls, %d of them fills: each has its roll at the end of its four bars (%d don't), and at most a short soft one before (%d have more%s)", many, fills, weak, crowded, where.c_str()); check(many == 25 && fills == 11 && !weak && !crowded, say);
        std::snprintf(say, sizeof say, "their fastest strokes are %.0f ms apart", fastest); check(fastest > 35 && fastest < 50, say);
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); const auto put = [](Drums& d, int n) { std::lock_guard<std::mutex> l(d.edit); d.setGroove(n); };
        switchKit(*d, factoryKit(3)); put(*d, kRollGrooves + 48 * 8 + 2); switchKit(*d, factoryKit(3)); const bool stays = d->groove.number == kRollGrooves + 48 * 8 + 2; switchKit(*d, factoryKit(0)); check(stays && d->groove.number == 0, "the kit picked once more keeps such a groove, and another kit brings its own in that place");
    }
    { // 1.1.0 (Eetu: "playing that sounds like a jazz drummer actually playing"): the sixty brush grooves, as the synth reads them, and the 49 from before
        namespace br = brush; char say[400]; auto p = std::make_unique<Pattern>(), q = std::make_unique<Pattern>(); std::set<int> families; int many = 0, hidden = 0, loose = 0; uint64_t mask = 0; { const Kit k = factoryKit(21); for (int i = 0; i < kPads; ++i) if (!k.pad[i].empty()) mask |= 1ull << i; }
        const auto faults = [](const Pattern& p) { // a hand strikes twice within 70 ms (two soft strokes, as in a drag: 42) or while its brush lies on the head, or a stroke hangs over the end. Either hand reaches a tom, the hat or a cymbal
            const float ms = p.bpm / 15000; int bad = 0; float last[2] = {-99, -99}, hard[2] = {}, down = -99;
            for (int i = 0; i < p.count; ++i) { const GrooveHit& h = p.hit[i]; bad += h.at < 0 || h.at + h.len > p.steps + .01f || h.vel <= 0 || h.vel > 1 || (i && h.at < p.hit[i - 1].at); if (br::foot(h.pad) || (h.pad >= br::HiTom && h.pad <= 47)) continue;
                const int hand = br::left(h.pad); if (br::glides(h.pad)) { if (hand) down = std::max(down, h.at + h.len); continue; }
                bad += h.at - last[hand] < (h.vel < .45f || hard[hand] < .45f ? 42 : 70) * ms; bad += hand && h.at < down - .02f; last[hand] = h.at; hard[hand] = h.vel; }
            return bad; };
        double astray = 0; int bad = 0, twins = 0, bars = 0, dealt = 0, unfair = 0, late = 0, early = 0; std::string where; std::vector<double> slow, mid, fast;
        for (const FactoryGroove& g : kFactoryGrooves) { hidden += g.hidden && (g.number < 4096 || g.number >= 16384 || grooveIndex(g.number + kNewVariations - 4096) < 0); if (g.number < kBrushGrooves) { if (g.kit == 21 && !g.hidden) { readGroove(g.number, *p); for (int i = 0; i < p->count; ++i) loose += p->hit[i].pad == 3 || p->hit[i].pad == 4 || p->hit[i].pad == 18 || p->hit[i].pad == 19 || (p->hit[i].pad >= 32 && p->hit[i].pad < 48); } continue; }
            ++many; families.insert(g.family); readGroove(g.number, *p); const int n = faults(*p); bad += n; if (n && where.empty()) where = std::string(", first in ") + g.name;
            const int bar = g.steps % 12 ? 16 : 12; std::vector<std::vector<int>> each(g.steps / bar); std::vector<double> skips; for (int i = 0; i < p->count; ++i) { const GrooveHit& h = p->hit[i]; if (br::glides(h.pad)) continue; each[std::min((int)each.size() - 1, h.step / bar)].insert(each[std::min((int)each.size() - 1, h.step / bar)].end(), {h.pad, h.step % bar, (int)std::lround(h.vel * 127)}); if (const float in = std::fmod(h.at, 4.f); h.pad == br::Flick && g.swing && (std::fabs(in - 3 - g.swing) < .3f || std::fabs(in - 8 / 3.f) < .3f)) skips.push_back(in - 3 - g.swing); /* its place in the swing, or in a run of triplets */ }
            for (size_t i = 0; i < each.size(); ++i) for (size_t j = 0; j < i; ++j) twins += each[i].size() > 6 && each[i] == each[j]; bars += (int)each.size();
            if (skips.size() > 5) { std::sort(skips.begin(), skips.end()); astray = std::max(astray, std::fabs(skips[skips.size() / 2])); (g.bpm < 80 ? slow : g.bpm < 180 ? mid : fast).push_back((3 + g.swing) / (1 - g.swing)); }
            for (int speed : {0, 1, 2}) for (float human : {0.f, 2.f}) { readGroove(g.number, *q, speed, kAsWritten, kAsWritten, nullptr, ~0ull, human, human, true); for (int i = 0; i < q->count; ++i) late += q->hit[i].at < 0 || q->hit[i].at + q->hit[i].len > q->steps + .01f; early += q->count < 10; } // a hand may be hurried at double speed, but nothing leaves its bars
            for (uint32_t seed = 1; seed <= 6; ++seed) { Flair f; f.on = 1 + seed % 2; f.seed = seed * 31; f.part[FHits].amount = seed / 6.f; f.part[FPause].every = seed % 3 * 2; readGroove(g.number, *q, 1, kAsWritten, kAsWritten, &f, mask, 1, 1, true); ++dealt; unfair += faults(*q) != 0 || q->steps != (bar == 12 ? 96 : 128); } }
        const auto range = [](const std::vector<double>& v) { const auto [a, b] = std::minmax_element(v.begin(), v.end()); return std::pair<double, double>(*a, *b); }; const auto s = range(slow), m = range(mid), f = range(fast);
        std::snprintf(say, sizeof say, "%d brush grooves in %d families, for two hands and two feet, strictly in their bars (%d faults%s); no two of %d bars are the same (%d are)", many, (int)families.size(), bad, where.c_str(), bars, twins); check(many == 60 && families.size() == 8 && !bad && !twins, say);
        std::snprintf(say, sizeof say, "they swing as jazz drummers do: %.1f to %.1f : 1 in ballads, %.1f to %.1f in the middle, %.1f to %.1f up tempo, and the skipped strokes keep to it (%.2f sixteenths)", s.first, s.second, m.first, m.second, f.first, f.second, astray); check(astray < .25 && s.first > 2.2 && s.second < 3.1 && m.first > 1.9 && m.second < 2.9 && f.first > 1.35 && f.second < 2, say);
        std::snprintf(say, sizeof say, "at any speed and any Humanize nothing leaves its bars (%d), and two hands play every one of %d deals of Flair (%d not)", late + early, dealt, unfair); check(!late && !early && !unfair, say);
        std::snprintf(say, sizeof say, "the %d brush grooves from before are out of the menu, and no other groove of the Jazz kit plays a brush (%d strokes)", hidden, loose); check(hidden == 49 && !loose, say);
        { int at = 0, seen = 0; bool shows = true; do { at = stepGroove(at, 1); shows &= !kFactoryGrooves[at].hidden; ++seen; } while (at && seen < 9999); check(shows && seen == kNumFactoryGrooves - 49 - 174 && !kFactoryGrooves[stepGroove(grooveIndex(337), 1)].hidden && !kFactoryGrooves[stepGroove(grooveIndex(337), -1)].hidden, "Next and Previous step over them, also from one of them"); }
        { readGroove(32768, *p, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 0); int grid = 0, struck = 0; for (int i = 0; i < p->count; ++i) if (const GrooveHit& h = p->hit[i]; !br::glides(h.pad)) { const float in = std::fmod(h.at, 4.f), skip = 3 + kFactoryGrooves[grooveIndex(32768)].swing; ++struck; float best = 9; for (float t : {0.f, 4 / 3.f, skip, 4.f}) best = std::min(best, std::fabs(in - t)); grid += best < .02f; }
          readGroove(32768, *q, 1, .333f, kAsWritten); int moved = 0; readGroove(32768, *p); for (int i = 0; i < p->count; ++i) moved += p->hit[i].at != q->hit[i].at; std::snprintf(say, sizeof say, "at Humanize 0 %% every stroke stands on its place (%d of %d), and Swing moves the skip notes (%d)", grid, struck, moved); check(grid == struck && moved > 10, say); }
        { auto d = std::make_unique<Drums>(), o = std::make_unique<Drums>(); d->setSampleRate(sr); o->setSampleRate(sr); switchKit(*d, factoryKit(21)); auto put = [&](Drums& d, int n) { std::lock_guard<std::mutex> l(d.edit); d.setGroove(n); };
          put(*d, 337); const Pattern old = d->groove; const auto was = as1015(*d); const bool kept = loadState(*o, was.data(), was.size()) && o->groove.number == 337 && o->groove.count == old.count && keepsItsGroove(*o); switchKit(*o, factoryKit(21)); const bool renewed = o->groove.number == 32768;
          put(*o, 32768 + 5 * 16 + 3); switchKit(*o, factoryKit(20)); const bool leaves = o->groove.number == 20 * 16 + 5; switchKit(*o, factoryKit(21)); const bool stays = o->groove.number == 21 * 16 + 5; put(*o, 32768 + 7 * 16 + 2); switchKit(*o, factoryKit(21)); const bool same = o->groove.number == 32768 + 7 * 16 + 2;
          put(*d, 32768 + 17); const auto now = saveState(*d); const bool back = loadState(*o, now.data(), now.size()) && alike(o->groove, d->groove);
          check(kept && renewed && leaves && stays && same && back, "a project keeps an old brush groove until its kit is picked again; another kit brings a groove in the same place, and a new one comes back from a project as it was"); }
    }
    { // 1.0.11: the Touch page's six knobs: 50 % is the kit as made; saved with the project and the kit file; the groove ones reshape a playing groove
        auto padOf = [](const Kit& k, const char* name) { for (int i = 0; i < kPads; ++i) if (!std::strcmp(k.pad[i].name, name)) return i; return -1; };
        auto take = [&](int kit, const char* name, int knob, float value, float vel, int gate, int len) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(kit); if (knob >= 0) d->kit.touch[knob] = value; }
            std::vector<float> L(256), R(256), out; float* o[2] = {L.data(), R.data()}; const int i = padOf(d->kit, name); if (i < 0) return out;
            d->trigger(i, vel, gate); for (int at = 0; at < len; at += 256) { d->render(o, 1, 256); out.insert(out.end(), L.begin(), L.end()); } return out; };
        check(take(20, "Low Tom", -1, 0, .9f, 0, sr / 2) == take(20, "Low Tom", TGlide, .5f, .9f, 0, sr / 2) && take(21, "Swish Long", -1, 0, .5f, sr / 4, sr / 2) == take(21, "Swish Long", TPressure, .5f, .5f, sr / 4, sr / 2), "at 50 % the Touch knobs leave the sound exactly as made");
        auto crossings = [](const std::vector<float>& x, int n) { int c = 0; for (int i = 1; i < n && i < (int)x.size(); ++i) c += (x[i - 1] < 0) != (x[i] < 0); return c; };
        auto lp = [](std::vector<float> x) { float a = 0, b = 0; const float k = 1 - std::exp(-6.2832f * 250 / 48000); for (auto& v : x) { a += (v - a) * k; b += (a - b) * k; v = b; } return x; }; // 1.0.12: the head's note alone, not its overtones and the stick
        check(crossings(lp(take(20, "Low Tom", TGlide, 1, 1, 0, sr / 4)), sr / 10) > crossings(lp(take(20, "Low Tom", TGlide, 0, 1, 0, sr / 4)), sr / 10) + 2, "Tom glide: a tom starts higher at 100 % than at 0 %");
        auto band = [](const std::vector<float>& x, float lo, float hi) { double e = 0, a = 0, b = 0; const float ka = 1 - std::exp(-6.2832f * hi / 48000), kb = 1 - std::exp(-6.2832f * lo / 48000); for (float v : x) { a += (v - a) * ka; b += (a - b) * kb; e += (a - b) * (a - b); } return e; };
        { const auto a = take(20, "Low Tom", TShell, 1, .6f, 0, sr / 4), b = take(20, "Low Tom", TShell, 0, .6f, 0, sr / 4); std::vector<float> dif(a.size()); for (size_t i = 0; i < a.size(); ++i) dif[i] = a[i] - b[i];
          double ed = 0, eb = 0; for (size_t i = 0; i < b.size(); ++i) { ed += dif[i] * dif[i]; eb += b[i] * b[i]; }
          const int zc = crossings(dif, sr / 10); check(zc > 60 && zc < 140 && ed > .01 * eb, "Tom shell: at 100 % the shell rings near 500 Hz, at 0 % it is gone"); }
        check(band(take(21, "Swish Long", TPressure, 1, .5f, sr / 4, sr / 2), 250, 600) > 1.5 * band(take(21, "Swish Long", TPressure, 0, .5f, sr / 4, sr / 2), 250, 600), "Brush pressure: a sweep pressed harder has more of the head in it");
        auto rise = [](const std::vector<float>& x) { float pk = 0; for (float v : x) pk = std::max(pk, std::fabs(v)); for (size_t i = 0; i < x.size(); ++i) if (std::fabs(x[i]) > .5f * pk) return (int)i; return 0; };
        check(rise(take(21, "Swish Long", TSweep, 1, .5f, sr / 4, sr / 2)) < rise(take(21, "Swish Long", TSweep, 0, .5f, sr / 4, sr / 2)), "Sweep speed: a faster sweep swells sooner");
        Pattern as, none, twice, flat; readGroove(192, as); readGroove(192, none, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 1, 0); readGroove(192, twice, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 1, 2); readGroove(192, flat, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 0, 1);
        int ghosts = 0; float most = 0; for (int i = 0; i < as.count; ++i) if (as.hit[i].vel < .3f) ++ghosts; for (int i = 0; i < twice.count; ++i) most = std::max(most, twice.hit[i].vel);
        check(ghosts > 20 && none.count <= as.count - ghosts / 2 && twice.count == as.count && most <= 1, "Ghost notes: 0 % drops a groove's ghost strokes, 100 % plays them louder");
        double lean = 0; for (int i = 0; i < flat.count; ++i) lean += flat.hit[i].at; for (int i = 0; i < as.count; ++i) lean -= as.hit[i].at; lean /= std::max(1, as.count);
        check(flat.count == as.count && lean > .02, "Humanize at 0 % takes the percussion's lean ahead of the beat away");
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(12); d->setGroove(192); } d->grooveOn = true; run(*d, sr * 2);
        const uint32_t before = d->played; d->set(kTouchParam + TGhosts, 0); run(*d, sr * 2); const uint32_t during = d->played - before; d->set(kTouchParam + TGhosts, .5f); const uint32_t b2 = d->played; run(*d, sr * 2);
        check(d->kit.touch[TGhosts] == .5f && during > 10 && during < d->played - b2, "turning Ghost notes down while a groove plays: it carries on, with fewer hits");
        { std::lock_guard<std::mutex> g(d->edit); d->kit.touch[TGlide] = .2f; d->kit.touch[THumanize] = .9f; } const auto st = saveState(*d); auto e = std::make_unique<Drums>(); e->setSampleRate(sr);
        check(loadState(*e, st.data(), st.size()) && e->kit.touch[TGlide] == .2f && e->kit.touch[THumanize] == .9f, "a project keeps the Touch knobs");
        auto f = std::make_unique<Drums>(); f->setSampleRate(sr); check(loadState(*f, st.data(), st.size() - kEndChunk - kPlaceChunk - kRoomChunk - kAggroChunk - kTuneChunk - kTouchChunk) && f->kit.touch[TGlide] == .5f && f->kit.fxIndex() == d->kit.fxIndex(), "a project from before 1.0.11 has them at 50 %");
        Kit back; const auto bytes = saveKitAll(d->kit); check(loadKitAll(back, bytes.data(), bytes.size()) && back.touch[TGlide] == .2f, "a kit file keeps them too");
        char t[32]; formatParam(kTouchParam + TShell, .75f, t, sizeof t); check(kTuneParam == kTouchParam + 6 && paramName(kTouchParam + TGhosts) == "Ghost notes" && !std::strcmp(t, "75 %"), "they are host parameters, after FX");
    }
    { // 1.0.13 (Eetu: tuning controls for the kick and bass, snares, hats, toms and percussion): five knobs, each moving its group of pads
        auto padOf = [](const Kit& k, const char* name) { for (int i = 0; i < kPads; ++i) if (!std::strcmp(k.pad[i].name, name)) return i; return -1; };
        auto groupOf = [&](const Kit& k, const char* name) { const int i = padOf(k, name); return i < 0 ? -1 : (int)k.pad[i].fx.group; };
        bool drums = true, guessed = true; int counts[kTunes + 1] = {};
        for (int k = 0; k < kNumFactoryKits; ++k) { const Kit f = factoryKit(k); int in[kTunes + 1] = {};
            for (const Pad& p : f.pad) if (!p.empty()) { ++in[(int)p.fx.group]; ++counts[(int)p.fx.group]; guessed &= guessTuneGroup(f.name, f.kind, p.name) == (int)p.fx.group && guessTuneGroup("", UserKit, p.name) == (int)p.fx.group; }
            if (f.kind == DrumKit) drums &= in[1 + TuneKick] >= 1 && in[1 + TuneSnare] >= 2 && in[1 + TuneHats] >= 2 && in[1 + TuneToms] >= 9 && in[1 + TunePerc] >= 1 && in[0] >= 2; }
        const Kit house = factoryKit(0), jazz = factoryKit(21), pop = factoryKit(11);
        check(drums && groupOf(house, "Kick") == 1 + TuneKick && groupOf(house, "Side Stick") == 1 + TuneSnare && groupOf(house, "Clap") == 1 + TuneSnare && groupOf(house, "Open Hat") == 1 + TuneHats && groupOf(house, "Shaker") == 1 + TunePerc
              && groupOf(house, "Crash") == 0 && groupOf(jazz, "Cross Stick") == 1 + TuneSnare && groupOf(jazz, "Brush Swirl") == 1 + TuneSnare && groupOf(jazz, "Ride") == 0 && groupOf(pop, "Stick Click") == 1 + TunePerc,
              "every drum kit's pads are in their groups: kick, snare with the rims and claps, the hats alone, its toms, percussion; cymbals in none");
        check(guessed, "a pad saved before 1.0.13 finds the same group by its name, in its own kit or any other");
        auto take = [&](int kit, const char* name, int knob, float st) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(kit); if (knob >= 0) d->kit.tuning[knob] = st; }
            std::vector<float> L(256), R(256), out; float* o[2] = {L.data(), R.data()}; const int i = padOf(d->kit, name); if (i < 0) return out;
            d->trigger(i, .9f); for (int at = 0; at < sr / 4; at += 256) { d->render(o, 1, 256); out.insert(out.end(), L.begin(), L.end()); } return out; };
        check(take(11, "Low Tom", -1, 0) == take(11, "Low Tom", TuneToms, 0) && take(11, "Kick", -1, 0) == take(11, "Kick", TuneToms, 12) && take(11, "Crash", -1, 0) == take(11, "Crash", TuneHats, 12),
              "at 0 the kit sounds exactly as made, and a knob leaves the other groups and the cymbals alone");
        auto lp = [](std::vector<float> x, float hz) { float a = 0, b = 0; const float k = 1 - std::exp(-6.2832f * hz / 48000); for (auto& v : x) { a += (v - a) * k; b += (a - b) * k; v = b; } return x; };
        auto crossings = [](const std::vector<float>& x, int from, int n) { int c = 0; for (int i = from + 1; i < from + n && i < (int)x.size(); ++i) c += (x[i - 1] < 0) != (x[i] < 0); return c; };
        const int t0 = crossings(lp(take(11, "Low Tom", -1, 0), 400), sr / 20, sr / 10), up = crossings(lp(take(11, "Low Tom", TuneToms, 12), 900), sr / 20, sr / 10), down = crossings(lp(take(11, "Low Tom", TuneToms, -5), 400), sr / 20, sr / 10);
        check(up > 1.8f * t0 && up < 2.2f * t0 && down < .8f * t0 && down > .68f * t0, "Toms at +12 plays an octave up, at -5 a fourth down");
        auto centre = [&](const std::vector<float>& x) { int c = 0; for (size_t i = 1; i < x.size(); ++i) c += (x[i - 1] < 0) != (x[i] < 0); return c; }; // noise: its crossings follow its band
        const int h0 = centre(take(0, "Closed Hat", -1, 0)), h1 = centre(take(0, "Closed Hat", TuneHats, -12)), h2 = centre(take(0, "Closed Hat", TuneHats, 12)), s0 = centre(take(0, "Shaker", -1, 0)), s1 = centre(take(0, "Shaker", TunePerc, -12));
        check(h1 < .85f * h0 && h2 > 1.25f * h0 && s1 < .85f * s0, "Hats and Perc move a hat's metal and a shaker's noise with them, not only the body"); // white noise through a moved band: an octave moves its centre by about a quarter
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(5); } d->set(kTuneParam + TuneSnare, toNorm(kTuneFields[TuneSnare], -2.37f));
        const auto st = saveState(*d); auto e = std::make_unique<Drums>(); e->setSampleRate(sr);
        check(std::fabs(d->kit.tuning[TuneSnare] + 2.37f) < 1e-4f && loadState(*e, st.data(), st.size()) && e->kit.tuning[TuneSnare] == d->kit.tuning[TuneSnare] && e->kit.tuning[TuneKick] == 0, "a project keeps the tuning knobs, to the cent");
        auto f = std::make_unique<Drums>(); f->setSampleRate(sr); check(loadState(*f, st.data(), st.size() - kEndChunk - kPlaceChunk - kRoomChunk - kAggroChunk - kTuneChunk) && f->kit.tuning[TuneSnare] == 0 && f->kit.touch[TGlide] == d->kit.touch[TGlide], "a project from before 1.0.13 has them at 0");
        Kit back; const auto bytes = saveKitAll(d->kit); check(loadKitAll(back, bytes.data(), bytes.size()) && back.tuning[TuneSnare] == d->kit.tuning[TuneSnare] && kitFromText(kitToText(d->kit), back) && back.tuning[TuneSnare] == d->kit.tuning[TuneSnare], "a kit file and a shared kit keep them too");
        { // a kit as 1.0.12 saved it: 23 fields a pad, no group
            Kit k = factoryKit(21); k.pad[padOf(k, "Mid Tom")].fx.group = 0; std::vector<uint8_t> o; auto put = [&](const void* p, size_t n) { auto* b = (const uint8_t*)p; o.insert(o.end(), b, b + n); };
            const int32_t head[4] = {0x4F47424E, 1, kPads, k.kind}; put(head, sizeof head); put(k.name, sizeof k.name); putF(o, k.master, kNumMaster);
            for (const Pad& p : k.pad) { put(p.name, sizeof p.name); putF(o, p.fx.f(), kGroupField); const int32_t n = kLayers; put(&n, 4); for (const Sound& s : p.layer) putF(o, s.f(), Sound::kCount); }
            Kit old; bool same = loadKit(old, o.data(), o.size()); const Kit made = factoryKit(21); for (int i = 0; i < kPads; ++i) same &= old.pad[i].fx.group == made.pad[i].fx.group;
            Kit mine = made; mine.pad[padOf(mine, "Mid Tom")].fx.group = 0; const auto now = saveKit(mine); Kit again; check(same && loadKit(again, now.data(), now.size()) && groupOf(again, "Mid Tom") == 0, "a kit from before 1.0.13 gets its pads' groups; a group set by hand stays as set"); }
        char a[32], b[32], c[32]; formatParam(kTuneParam + TuneToms, 2.5f, a, sizeof a); formatParam(kTuneParam + TuneKick, -3, b, sizeof b); formatParam(kTuneParam + TunePerc, 0, c, sizeof c); float v1 = 0, v2 = 0;
        check(kNumParams == kTuneParam + 5 && kTuneParam == kTouchParam + 6 && paramName(kTuneParam + TuneToms) == "Toms tune" && !std::strcmp(a, "+2.50 st") && !std::strcmp(b, "-3 st") && !std::strcmp(c, "0 st")
              && parseParam(kTuneParam, "-150 ct", v1, 0) && v1 == -1.5f && parseParam(kTuneParam, "+7", v2, 0) && v2 == 7 && paramDefault(kTuneParam + TuneHats) == 0, "they are host parameters, after the Touch knobs, shown and typed in semitones and cents");
        { int odd = 0; for (const char* word : {"nan", "-nan", "NAN", "nan %", "nan left", "nan right", "nan ct", "inf", "-inf"}) { // to strtof all of these are numbers
              for (int p = 0; p < kNumParams; ++p) { float v = 0; if (parseParam(p, word, v, 1)) odd += !(v >= paramField(p).lo && v <= paramField(p).hi); } for (const SoundField& f : kSoundFields) { float v = 0; if (parseField(f, word, v, 1)) odd += !(v >= f.lo && v <= f.hi); } }
          check(odd == 0, "whatever is typed into a knob, it stays a number within the knob's range"); }
    }
    { // a host may have set a language that writes "0,5", and on a Mac its C library is the plugin's too: until 1.0.14 every kit was cut at its points there
        const auto all = [] { std::vector<uint8_t> o; for (int k = 0; k < kNumFactoryKits; ++k) { const auto b = saveKitAll(factoryKit(k)); o.insert(o.end(), b.begin(), b.end()); }
            auto p = std::make_unique<Pattern>(); for (const FactoryGroove& g : kFactoryGrooves) { readGroove(g.number, *p); for (int i = 0; i < p->count; ++i) for (float f : {p->hit[i].at, p->hit[i].vel, p->hit[i].len, (float)p->hit[i].pad}) { const auto* b = (const uint8_t*)&f; o.insert(o.end(), b, b + 4); } } return o; };
        // a knob set to whatever it can show, shown, and typed back
        const auto typed = [] { int odd = 0; char a[64], b[64]; for (int p = 0; p < kNumParams; ++p) for (int i = 0; i <= 20; ++i) { const float x = fromNorm(paramField(p), i / 20.f); float v = -1e9f; formatParam(p, x, a, sizeof a); odd += !parseParam(p, a, v, paramDefault(p)); formatParam(p, v, b, sizeof b); odd += std::strcmp(a, b) && std::fabs(v - x) > .001f * std::fabs(x); } return odd; };
        const auto here = all(); const int oddHere = typed(); const std::string was = std::setlocale(LC_ALL, nullptr); char half[16] = "";
        for (const char* name : {"fi_FI.UTF-8", "de_DE.UTF-8", "fr_FR.UTF-8", "fi-FI", "German"}) { if (std::setlocale(LC_ALL, name)) std::snprintf(half, sizeof half, "%.1f", .5); if (half[1] == ',') break; }
        const bool comma = half[1] == ','; const auto there = all(); const int oddThere = typed(); std::setlocale(LC_ALL, was.c_str());
        if (!comma) std::printf("      no language with a decimal comma on this machine: the next check says little\n");
        check(!here.empty() && here == there, "a host in a language that writes 0,5 gets the same kits and grooves"); check(!oddHere && !oddThere, "what a knob shows can be typed back, in every language");
    }
    { // values as people type them. A number without a unit has the one that the knob shows, or the other one where only that fits
        struct Typed { const SoundField& f; float shown; const char* text; float want; }; const SoundField &cutoff = kPadFields[5], &decay = kSoundFields[2], &attack = kSoundFields[15], &level = kPadFields[0], &tune = kPadFields[2], &times = kPadFields[3], &reso = kPadFields[6], &punch = kPadFields[9];
        const Typed list[] = {{cutoff, 20000, "1,5", 1500}, {cutoff, 20000, "1.2k", 1200}, {cutoff, 20000, "450", 450}, {cutoff, 450, "2", 2000}, {cutoff, 450, "300", 300}, {cutoff, 450, "1.2 kHz", 1200}, {cutoff, 5000, "80 Hz", 80},
            {decay, .35f, "400", .4f}, {decay, .35f, "2", 2}, {decay, .35f, "0,5", .5f}, {decay, 1.5f, "400", .4f}, {decay, 1.5f, "3", 3}, {decay, 1.5f, "80 ms", .08f}, {decay, .35f, "1.2 s", 1.2f}, {attack, 0, "5", .005f}, {attack, .02f, "0", 0},
            {level, 0, "Off", -60}, {level, 0, "-3,5", -3.5f}, {level, 0, "+2 dB", 2}, {times, 1, "x1,5", 1.5f}, {times, 1, "2", 2}, {tune, 0, "-150 cents", -1.5f}, {reso, 0, "35", .35f}, {punch, 0, "-30 %", -.3f}, {punch, 0, "0,25", .25f}};
        int odd = 0; for (const Typed& t : list) { float v = -1e9f; const bool read = parseField(t.f, t.text, v, t.shown); if (!read || std::fabs(v - t.want) > 1e-4f * std::max(1.f, std::fabs(t.want))) { ++odd; std::printf("      %s over %g: \"%s\" is %g\n", t.f.name, t.shown, t.text, v); } }
        { float a = -1, b = -1, c = -1; odd += !parseParam(MDlyTime, "1/8", a, 0) || a != 2 || !parseParam(MDlyTime, "1/8 d", b, 0) || b != 3 || !parseParam(kFxParam, "big", c, 0) || c != 3; } // a knob with steps takes its words, in any letters
        const std::pair<const char*, float> pans[] = {{"30% left", -.3f}, {"30 left", -.3f}, {"L30", -.3f}, {"r 45", .45f}, {"-20", -.2f}, {"100% right", 1}, {"Centre", 0}, {"center", 0}, {"0", 0}};
        for (auto& t : pans) { float v = -1e9f; if (!parseParam(kNumMaster + PPan, t.first, v, 0) || std::fabs(v - t.second) > 1e-4f) { ++odd; std::printf("      Pan: \"%s\" is %g\n", t.first, v); } }
        for (const char* t : {"", " ", "-", ".", ",", "abc", "left"}) { float v; for (int p : {(int)MVolume, kNumMaster + PPan, kNumMaster + PCutoff, kAggroParam, kTuneParam}) if (parseParam(p, t, v, 0)) { ++odd; std::printf("      %s: \"%s\" is a value\n", paramName(p).c_str(), t); } }
        check(!odd, "typed values are read as people write them");
        // 1.0.15: whatever a knob shows is what it shows again when that is typed ("1000 Hz" was "1.00 kHz" then), a 0 has no sign, and only a level can be "Off" (a tone knob at -15 dB said it too)
        int other = 0; const auto same = [&](const std::string& name, const SoundField& f, auto&& write, auto&& read) { for (int i = 0; i <= 1000; ++i) { const float x = fromNorm(f, i / 1000.f); char a[64], b[64] = ""; float v = 0; write(x, a); if (read(a, v, x)) write(v, b);
            if (std::strcmp(a, b) || (std::strchr("+-", a[0]) && std::strtod(a, nullptr) == 0) || (!std::strcmp(a, "Off") && f.lo > -60 && !f.steps)) if (++other < 6) std::printf("      %s: \"%s\" typed back gives \"%s\"\n", name.c_str(), a, b); } };
        for (int p = 0; p < kNumParams; ++p) if (p < kNumMaster + kPadParams || p >= kAggroParam) same(paramName(p), paramField(p), [p](float x, char* t) { formatParam(p, x, t, 64); }, [p](const char* t, float& v, float shown) { return parseParam(p, t, v, shown); });
        const auto fields = [&](const SoundField* f, int n) { for (; n-- > 0; ++f) if (!f->steps) same(f->name, *f, [f](float x, char* t) { formatField(*f, x, t, 64); }, [f](const char* t, float& v, float shown) { return parseField(*f, t, v, shown); }); };
        fields(kSoundFields, Sound::kCount); fields(kPadFields, PadFx::kCount); check(!other, "what a knob shows reads back as itself, and a 0 has no sign");
    }
    { // names as people type them, in any letters and too long for their place. A letter cut in half is no text, and Windows throws at it in the name of a file: until 1.0.14 that ended the host
        const std::string dots = "\xC3\xA4", euro = "\xE2\x82\xAC", face = "\xF0\x9F\xA5\x81"; char pad[24], kit[32]; bool whole = true, most = true; // letters of two, three and four bytes
        auto times = [](const std::string& s, int n) { std::string r; while (n-- > 0) r += s; return r; };
        for (const std::string& letter : {dots, euro, face}) for (int lead = 0; lead < 4; ++lead) for (int n = 0; n < 40; ++n) {
            auto fits = [&](int bytes) { return std::string(lead, 'x') + times(letter, std::min(n, (bytes - 1 - lead) / (int)letter.size())); }; const std::string t = fits(1000);
            setName(pad, t); setName(kit, t); whole &= isText(pad) && isText(kit); most &= fits(24) == pad && fits(32) == kit; }
        check(whole && most, "a name too long for its place ends with a whole letter");
        const char* good[] = {"\xC2\x80", "\xDF\xBF", "\xE0\xA0\x80", "\xED\x9F\xBF", "\xEE\x80\x80", "\xF0\x90\x80\x80", "\xF4\x8F\xBF\xBF"}; bool all = true, none = false; for (const char* t : good) all &= isText(t);
        const char* bad[] = {"\xC3", "\x80", "\xC0\x80", "\xE0\x9F\xBF", "\xE2\x82", "\xED\xA0\x80", "\xF0\x8F\xBF\xBF", "\xF0\x9F\xA5", "\xF4\x90\x80\x80", "\xF5\x80\x80\x80", "\xFF"}; for (const char* t : bad) none |= isText(t); check(all && !none, "text is told from bytes that are none");
        uint32_t seed = 5; auto any = [&](int n) { seed = seed * 1664525u + 1013904223u; return (int)((seed >> 8) % n); }; bool text = true, path = true;
        try { for (int i = 0; i < 20000; ++i) { std::string t; for (int n = any(40); n > 0; --n) { const int k = any(6); if (k > 2) t += (char)(1 + any(255)); else t += k == 0 ? dots : k == 1 ? euro : face; }
            const std::string f = safeName(t.c_str()); text &= !f.empty() && isText(f.c_str()); path &= fs::u8path(f + ".niilbongo").u8string() == f + ".niilbongo"; } } catch (const std::exception&) { path = false; }
        check(text && path, "any bytes at all give a name that a file can have");
        check(safeName("Con") == "_Con" && safeName("aux.low") == "_aux.low" && safeName("LPT1") == "_LPT1" && safeName("Conga") == "Conga" && safeName("Com") == "Com" && safeName("a/b:c. ") == "a_b_c" && safeName("..") == "Kit", "and none that Windows keeps for itself");
        std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "nb-names-test"; fs::remove_all(dir, ec); const std::string root = dir.u8string(); Kit k = factoryKit(0), back; Pad sound; const std::string category = times(dots, 60);
        setName(k.name, times(dots, 40)); setName(k.pad[0].name, times(dots, 40)); const bool saved = saveKitFile(root + "/" + safeName(category.c_str()) + "/" + safeName(k.name) + ".niilbongo", k) && savePadFile(root + "/" + safeName(k.pad[0].name) + ".niilpad", k.pad[0]);
        const auto files = libraryFiles(root, ".niilbongo"), sounds = libraryFiles(root, ".niilpad"); check(saved && files.size() == 1 && files[0].name == k.name && files[0].category == category && libraryCategories(root) == std::vector<std::string>{category} && loadKitFile(files[0].path, back) && !std::strcmp(back.name, k.name)
            && sounds.size() == 1 && loadPadFile(sounds[0].path, sound) && !std::strcmp(sound.name, k.pad[0].name), "a kit, a category and a sound with long names are saved and found again");
#ifdef _WIN32
        const fs::path odd = dir / (std::wstring(1, (wchar_t)0xD83E) + L".niilbongo");
#else
        const fs::path odd = dir / "\xC3.niilbongo"; /* a Mac refuses to make it */
#endif
        { std::ofstream f(odd, std::ios::binary); f << "x"; } bool passed = false; try { passed = libraryFiles(root, ".niilbongo").size() == 1 && kitFiles(root).empty(); } catch (const std::exception&) {} check(passed, "a file whose name is no text is passed over"); fs::remove_all(dir, ec);
        std::memcpy(k.name, times(dots, 16).c_str(), 31); k.name[31] = 0; std::memcpy(k.pad[0].name, times(dots, 12).c_str(), 23); k.pad[0].name[23] = 0; const auto old = saveKitAll(k); // as versions before 1.0.14 cut them
        check(loadKitAll(back, old.data(), old.size()) && back.name == times(dots, 15) && back.pad[0].name == times(dots, 11), "a project that has such a name gets it whole");
    }
    { // a file of yours is never replaced by accident (1.0.15)
        std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / "nb-taken-test"; fs::remove_all(dir, ec); fs::create_directories(dir, ec); const std::string root = dir.u8string() + "/", house = root + "House.niilbongo";
        Kit a = factoryKit(0), b = factoryKit(1); setName(a.name, "House"); setName(b.name, "House"); saveKitFile(house, a); { std::ofstream f(dir / "Broken.niilbongo", std::ios::binary); f << "x"; }
        check(taken(house, b) && !taken(house, a) && !taken(root + "Techno.niilbongo", b) && taken(root + "Broken.niilbongo", a), "a name is taken by another kit, or by a file that can't be read, not by the same kit"); fs::remove_all(dir, ec);
        auto free = [](const std::string& name, const std::vector<std::string>& there, size_t most = 31) { return freeName(name, most, [&](const std::string& n) { return std::find(there.begin(), there.end(), n) != there.end(); }); };
        check(free("House", {}) == "House" && free("House", {"House"}) == "House (2)" && free("House", {"House", "House (2)"}) == "House (3)" && free("House (2)", {"House (2)"}) == "House (3)" && free("Kick (808)", {"Kick (808)"}) == "Kick (808) (2)" && free("(2)", {"(2)"}) == "(2) (2)", "the next kit of a name gets the next number");
        std::string dots; for (int i = 0; i < 15; ++i) dots += "\xC3\xA4"; const std::string cut = free(dots, {dots}); check(cut.size() <= 31 && isText(cut.c_str()) && cut.substr(cut.size() - 4) == " (2)" && freeName("House", 31, [](const std::string&) { return true; }).empty(), "a long name makes room for it by whole letters, and where every number is taken there is none");
    }
    { // a kit made with a newer version (1.0.15): what this one doesn't have is silent, and is counted, so that the window can say so. The nearest model would be another sound
        Kit k = factoryKit(0); for (int i = 0; i < 6; ++i) for (int l = 1; l < kLayers; ++l) k.pad[i].layer[l].on = 0; const Kit was = k; auto one = [&](int i) -> Sound& { Sound& s = k.pad[i].layer[0]; s.on = 1; return s; };
        one(0).model = kNumModels; one(1).noiseMode = kNumNoiseModes; one(1).noise = .5f; one(1).model = Sine; one(2).model = Bronze; one(2).pitch = kNumBronzes; one(3).model = Hit; one(3).pitch = kHitCount; // four of the future
        one(4).model = Hit; one(4).pitch = kHitCount - 1; one(4).noiseMode = kNumNoiseModes - 1; one(5).model = Bronze; one(5).pitch = kNumBronzes - 1; // and two of today
        Kit in; int newer = 0; const auto d = saveKitAll(k); const bool read = loadKitAll(in, d.data(), d.size(), &newer); bool rest = true; for (int i = 6; i < kPads; ++i) rest &= !std::memcmp(in.pad[i].layer, was.pad[i].layer, sizeof was.pad[i].layer);
        check(read && newer == 4 && in.pad[0].layer[0].on == 0 && in.pad[1].layer[0].on == 1 && in.pad[1].layer[0].noise == 0 && in.pad[2].layer[0].on == 0 && in.pad[3].layer[0].on == 0 && in.pad[4].layer[0].on == 1 && in.pad[5].layer[0].on == 1 && rest, "what a newer version has added to a kit is silent, and the rest plays");
        newer = 0; for (int i = 0; i < kNumFactoryKits; ++i) { const auto f = saveKitAll(factoryKit(i)); loadKitAll(in, f.data(), f.size(), &newer); } Pad p; int alone = 0; const bool nothing = !padFromText(padToText(k.pad[0]), p, &alone); check(newer == 0 && nothing && alone == 1, "no kit of this version is newer than itself, and a sound with nothing left to play isn't taken");
    }
    { // a sound dragged or exported for a song stays there as it is. Until 1.0.14 the next one of its name was written over it, and a song that only notes where a sound lies changed with it
        std::error_code ec; const fs::path dir = fs::temp_directory_path(ec) / fs::u8path("nb-sounds-j\xC3\xA4\xC3\xA4"); fs::remove_all(dir, ec); Kit k = factoryKit(0); auto sound = [&](int i) { return wavOf(renderPad(k, i, 1, sr), sr); }; const auto kick = sound(0), clap = sound(3); k.pad[0].fx.tune = 5; const auto higher = sound(0);
        auto drag = [&](const std::vector<uint8_t>& w) { return keepSound(dir / "Dragged out", "House - Kick", w); }; const std::string a = drag(kick), b = drag(higher), c = drag(higher), e = drag(kick);
        check(kick != higher && a == e && b == c && fs::u8path(a).filename() == "House - Kick.wav" && fs::u8path(b).filename() == "House - Kick (2).wav" && readFile(a, 1u << 24) == kick && readFile(b, 1u << 24) == higher, "a sound dragged out stays as it is, another one gets a number, and the same one again is the file that is there");
        const auto first = keepSounds(dir, "House", {{"A01 Kick.wav", kick}, {"A04 Clap.wav", clap}}), other = keepSounds(dir, "House", {{"A01 Kick.wav", higher}, {"A04 Clap.wav", clap}}), again = keepSounds(dir, "House", {{"A01 Kick.wav", kick}, {"A04 Clap.wav", clap}});
        check(first == again && fs::u8path(first).filename() == "House" && fs::u8path(other).filename() == "House (2)" && readFile(first + "/A01 Kick.wav", 1u << 24) == kick && readFile(other + "/A01 Kick.wav", 1u << 24) == higher && readFile(other + "/A04 Clap.wav", 1u << 24) == clap, "and so do all the sounds of a kit");
        { std::ofstream f(dir / "a file"); f << "x"; } check(keepSound(dir / "a file", "House - Kick", kick).empty() && keepSounds(dir / "a file", "House", {{"A01 Kick.wav", kick}}).empty() && keepSounds(dir, "Empty", {}).empty(), "and where nothing can be written, that is told"); fs::remove_all(dir, ec);
    }
    { // 1.0.13: hand drums are played by two hands on one skin
        using Stroke = std::pair<double, const char*>;
        auto play = [&](int kit, const std::vector<Stroke>& strokes, double seconds, float character = 2) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(kit); if (character < 2) for (auto& p : d->kit.pad) p.fx.character = character; }
            std::vector<float> L(64), R(64), out; float* o[2] = {L.data(), R.data()}; size_t next = 0;
            for (int at = 0; at < (int)(seconds * sr); at += 64) { for (; next < strokes.size() && strokes[next].first * sr <= at; ++next) for (int i = 0; i < kPads; ++i) if (!std::strcmp(d->kit.pad[i].name, strokes[next].second)) d->trigger(i, .8f);
                d->render(o, 1, 64); out.insert(out.end(), L.begin(), L.end()); } return out; };
        auto rms = [](const std::vector<float>& x, double a, double b) { double e = 0; int n = 0; for (size_t i = (size_t)(a * 48000); i < (size_t)(b * 48000) && i < x.size(); ++i, ++n) e += x[i] * x[i]; return n ? std::sqrt(e / n) : 0.0; };
        auto bright = [](const std::vector<float>& x, double a, double b) { double e = 0, d = 0; for (size_t i = (size_t)(a * 48000) + 1; i < (size_t)(b * 48000) && i < x.size(); ++i) { e += x[i] * x[i]; d += (x[i] - x[i - 1]) * (x[i] - x[i - 1]); } return 10 * std::log10(d / (e + 1e-12) + 1e-12); };
        bool turns = true, slow = true;
        for (Stroke drum : {Stroke(12, "Conga Open"), Stroke(13, "Djembe Tone"), Stroke(14, "Darbuka Tek"), Stroke(15, "Tabla Na")}) for (double gap : {.25, .5}) { // two hundred strokes: every second one against the others
            std::vector<Stroke> many; for (int i = 0; i < 200; ++i) many.push_back({i * gap, drum.second}); const auto x = play((int)drum.first, many, 200 * gap); double b[2] = {}; for (int i = 0; i < 200; ++i) b[i & 1] += bright(x, i * gap, i * gap + .1) / 100;
            if (gap < .4) turns &= b[1] < b[0] - .7; else slow &= std::fabs(b[1] - b[0]) < .4; }
        check(turns && slow, "a run on a hand drum takes turns between two hands, the left one darker; slow strokes are all the right hand's");
        const Stroke open(0, "Conga Open"), doum(0, "Darbuka Doum"); auto left = [&](int kit, std::vector<Stroke> strokes) { return rms(play(kit, strokes, .5), .2, .3); }; // what still sounds a moment after the second stroke
        const double ring = left(12, {open}), low = left(14, {doum});
        check(left(12, {open, {.12, "Conga Heel"}}) < .3 * ring && left(12, {open, {.12, "Conga Tips"}}) < .3 * ring && left(12, {open, {.12, "Bongo Macho"}}) > .8 * ring && left(14, {doum, {.12, "Darbuka Tek"}}) > .4 * low && left(14, {doum, {.12, "Darbuka Slap"}}) < .3 * low,
              "a hand on the skin stops what rings there; one finger at the rim, or a stroke on another drum, does not");
        auto lands = [&](const char* name, float character = 2) { const auto x = play(12, {{0, name}}, .3, character); std::vector<double> e; double top = 0; int n = 0; for (int k = 0; k < 20; ++k) { double v = 0; for (int i = std::max(2, k * 240); i < (k + 1) * 240; ++i) { const double c = x[i] - 2 * x[i - 1] + x[i - 2]; v += c * c; } e.push_back(v); top = std::max(top, v); }
            for (int k = 0; k < 20; ++k) n += e[k] > .3 * top && (!k || e[k - 1] < e[k]) && (k == 19 || e[k + 1] <= e[k]); return n; }; // how many times something touches the skin in 100 ms
        check(lands("Conga Fingers") >= 4 && lands("Conga Slap") == 1, "Conga Fingers rolls five fingers off one by one; a slap lands at once");
        check(lands("Conga Fingers", 0) >= 4 && lands("Conga Fingers", 1) >= 4 && lands("Conga Fingers", -1) >= 4, "every finger lands, from a clear note to noise");
        auto ahead = [](const Pattern& q, float lo, float hi) { int n = 0; for (int i = 0; i < q.count; ++i) { const float off = q.hit[i].at - std::floor(q.hit[i].at); n += off > lo && off < hi; } return n; };
        Pattern flam, roll; readGroove(192, flam, 1, 0, 0); readGroove(224, roll, 1, 0, 0);
        check(ahead(flam, .75f, .9f) == 2 && ahead(roll, .4f, .6f) == 2 && ahead(flam, .01f, .99f) == 2, "in a tight groove a flam's first touch still leads its stroke and a roll's second stroke still falls halfway");
    }
    { // 1.0.13: the airier reverb (Reverb.h), and the old one for what was made with it
        auto rings = [&](float size, float decay, float tone, float hz, bool before) { // the time a band takes to fade by 60 dB, from a burst into the room alone
            const int n = sr / 64 * 64; std::vector<float> L(n), R(n); L[0] = R[0] = 1; auto e = std::make_unique<engine::Effects>(); auto r = std::make_unique<Room>(); auto p = std::make_unique<engine::Patch>(); std::memset(p->v, 0, sizeof p->v);
            p->v[engine::ELoCut] = 10; p->v[engine::EHiCut] = 20000; p->v[engine::RvSize] = size; p->v[engine::RvDecay] = decay; p->v[engine::RvDamp] = .1f + .8f * (1 - tone); p->v[engine::RvAir] = .35f; p->v[engine::RvMix] = 1; e->prepare(sr); r->prepare(sr);
            for (int at = 0; at < n; at += 64) if (before) e->process(&L[at], &R[at], 64, *p, 120); else r->process(&L[at], &R[at], 64, size, decay, tone);
            engine::EqBand b = engine::EqBand::make(engine::EqBand::Bell, hz, 0, 4, sr); double z[3][2] = {}, first = 0, later = 0; const int a = (int)((.05f + .1f * size) * sr), w = (int)(std::min(.4f, decay * .45f) / 2 * sr); // once the room has filled
            for (int i = 0; i < n; ++i) { double x = L[i]; for (auto& q : z) { const double v3 = x - q[1], v1 = b.a1 * q[0] + b.a2 * v3, v2 = q[1] + b.a2 * q[0] + b.a3 * v3; q[0] = 2 * v1 - q[0]; q[1] = 2 * v2 - q[1]; x = b.k * v1; } if (i >= a && i < a + w) first += x * x; else if (i >= a + w && i < a + 2 * w) later += x * x; }
            return 60 * (w / (double)sr) / (10 * std::log10(first / later)); };
        bool knob = true; for (float t : {.5f, 1.1f, 2.5f}) for (float size : {.3f, .8f}) { const double got = rings(size, t, .6f, 1000, false); knob &= got > .8 * t && got < 1.25 * t; } check(knob, "the reverb rings as long as its Decay says, in a small room and a big one");
        const double mid = rings(.42f, 1.1f, .6f, 1000, false), open = rings(.42f, 1.1f, .6f, 8000, false), dull = rings(.42f, 1.1f, .6f, 8000, true), dark = rings(.42f, 1.1f, 0, 8000, false), airy = rings(.42f, 1.1f, 1, 8000, false);
        check(open > .45 * mid && open > 1.35 * dull && dark < .6 * open && airy > 1.25 * open, "its highs ring on as in a real live room, longer than they did up to 1.0.12, and Tone goes from dark to airy");
        { auto r = std::make_unique<Room>(); r->prepare(sr); uint32_t s = 1; double early = 0, late = 0; bool fine = true; for (int at = 0; at < sr * 4; at += 64) { float L[64], R[64]; for (int i = 0; i < 64; ++i) { s = s * 1664525u + 1013904223u; L[i] = R[i] = at < sr ? (int32_t)s / 2147483648.f : 0; } r->process(L, R, 64, 1, 10, 1); for (float x : L) { fine &= std::isfinite(x) != 0; (at < sr * 2 ? early : late) += at < sr ? 0 : x * x; } } check(fine && late < early, "the longest and brightest room dies away"); }
        auto d = std::make_unique<Drums>(), kept = std::make_unique<Drums>(), older = std::make_unique<Drums>(); for (Drums* q : {d.get(), kept.get(), older.get()}) q->setSampleRate(sr);
        { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(11); d->kit.applyFx(3, false); } const int snare = [&] { for (int i = 0; i < kPads; ++i) if (std::strstr(d->kit.pad[i].name, "Snare")) return i; return 0; }(); const auto st = saveState(*d);
        check(loadState(*kept, st.data(), st.size()) && kept->kit.room == 1 && loadState(*older, st.data(), st.size() - kEndChunk - kPlaceChunk - kRoomChunk) && older->kit.room == 0, "a project keeps the new reverb; one from before 1.0.13 keeps the one it was made with");
        Kit back; const auto bytes = saveKitAll(d->kit); check(loadKitAll(back, bytes.data(), bytes.size()) && back.room == 1 && kitFromText(kitToText(d->kit), back) && back.room == 1 && loadKitAll(back, bytes.data(), bytes.size() - kRoomChunk) && back.room == 0, "so do a kit file and a shared kit");
        auto energy = [&](Drums& q, double seconds) { std::vector<float> L(64), R(64); float* o[2] = {L.data(), R.data()}; double e = 0; for (int at = 0; at < seconds * sr; at += 64) { q.render(o, 1, 64); for (float x : L) e += x * x; } return e; };
        d->tap(snare, 1); energy(*d, .8); const double tail = energy(*d, .1); for (int s : {0, 3}) { { std::lock_guard<std::mutex> g(d->edit); d->kit.applyFx(s); } if (!s) energy(*d, .8); } check(tail > 1e-4 && energy(*d, 1) < tail * 1e-5, "Dry ends the reverb and the echo: nothing old comes back with the next state");
    }
    { // 1.0.14, the new cymbals (Eetu: "too tonal", "a midrange splash at the start, but that should decay quickly", "white noise and less tonality", then "a lot better"): all 71 pads of them
        const int N = 8192; const Fft fft(N); std::vector<double> p; std::vector<float> re(N), im(N); // the power spectrum of a stretch, left and right together, in Hann windows half over each other
        auto look = [&](const std::vector<float>& x, double from, double len) { p.assign(N / 2, 0); const int w = std::min(N, (int)(len * sr)); int frames = 0;
            for (int s = (int)(from * sr); s + w <= (int)((from + len) * sr) + 1; s += w / 2, ++frames) { for (int j = 0; j < N; ++j) { const size_t q = 2 * (size_t)(s + j); const float h = j < w && q + 1 < x.size() ? .5f - .5f * (float)std::cos(2 * 3.14159265358979 * j / w) : 0; re[j] = h > 0 ? x[q] * h : 0; im[j] = h > 0 ? x[q + 1] * h : 0; }
                fft.inverse(re.data(), im.data()); for (int b = 1; b < N / 2; ++b) p[b] += ((double)re[b] * re[b] + (double)im[b] * im[b] + (double)re[N - b] * re[N - b] + (double)im[N - b] * im[N - b]) / w / w; }
            for (auto& v : p) v /= std::max(1, frames); };
        auto band = [&](double lo, double hi) { double e = 1e-20; for (int b = (int)(lo * N / sr); b < hi * N / sr; ++b) e += p[b]; return 10 * std::log10(e); };
        auto centre = [&] { double a = 0, b = 1e-20; for (int j = 200 * N / sr; j < N / 2; ++j) a += p[j] * j * sr / N, b += p[j]; return a / b; };
        int pads = 0, crashes = 0; double note = 0, bell = 0, least = 1, late = 0, left = -99, under = -99, fold = 0, side = 0, soft = 9, mids = 0, climb = 99, alike = 99; std::string worst, twins; std::vector<std::pair<std::string, std::vector<double>>> maps;
        for (int k = 0; k < kNumFactoryKits; ++k) { const Kit was = factoryKit(k); for (int i = 0; i < kPads; ++i) {
            bool ours = false; for (const auto& l : was.pad[i].layer) ours |= l.on > .5f && (int)std::lround(l.model) == Bronze; if (!ours) continue; ++pads;
            Kit kit = was; for (auto& l : kit.pad[i].layer) l.vary = 0; kit.pad[i].fx.pan = kit.pad[i].fx.reverb = kit.pad[i].fx.delay = 0; const auto x = renderPad(kit, i, 1, sr, 2.2f); const std::string name = std::string(kit.name) + " " + kit.pad[i].name; const Sound* metal = kit.pad[i].layer; while ((int)std::lround(metal->model) != Bronze || metal->on < .5f) ++metal; /* under a brush the wires come first */ const bool live = metal->spread > .5f, up = kBronzes[(int)metal->pitch].rise != 0;
            float peak = 0; for (float v : x) peak = std::max(peak, std::fabs(v)); size_t at = 0; while (at < x.size() && std::fabs(x[at]) < .02f * peak) ++at; const double t0 = at / 2. / sr;
            double l2 = 1e-20, r2 = 1e-20, mo = 0, lr = 0; for (size_t j = 0; j + 1 < x.size(); j += 2) { l2 += (double)x[j] * x[j]; r2 += (double)x[j + 1] * x[j + 1]; mo += .25 * ((double)x[j] + x[j + 1]) * ((double)x[j] + x[j + 1]); lr = std::max(lr, (double)std::fabs(x[j] - x[j + 1])); }
            fold = std::min(fold, 10 * std::log10(2 * mo / (l2 + r2))); if (!live) side = std::max(side, lr / peak);
            if (!up) { look(x, t0 + .5, .8); double& most = std::strstr(kit.pad[i].name, "Bell") ? bell : note; std::vector<double> m(21); for (int b = 200 * N / sr; b < 12000 * N / sr; ++b) { if (p[b] < 1e-13) continue; std::copy(p.begin() + b - 10, p.begin() + b + 11, m.begin()); std::nth_element(m.begin(), m.begin() + 10, m.end()); const double d = 10 * std::log10(p[b] / (m[10] + 1e-20)); if (d > most) { most = d; if (&most == &note) worst = name; } } } // the strongest note half a second after the hit, over the sound around it
            if (i != 13) continue; ++crashes;
            double flat = 0; look(x, t0 + .02, .3); { for (double c : {500., 630., 794., 1000., 1260., 1587.}) { double logs = 0, sum = 0; int n = 0; for (int b = (int)(c * .891 * N / sr); b < c * 1.122 * N / sr; ++b, ++n) { logs += std::log(p[b] + 1e-15); sum += p[b]; } flat += std::log(std::exp(logs / n) / (sum / n)) / 6; } } least = std::min(least, std::exp(flat)); // spectral flatness of the splash: a struck cymbal is dense, a chord is not
            double top = -99, when = 0, first = 0, wash = -99, open = 0; for (int s = 0; s < 20; ++s) { look(x, t0 + s * .02, .02); const double e = band(500, 3000), h = band(4000, 8000); if (e > top) top = e, when = s * .02; if (!s) open = h; if (h > wash) wash = h, first = s * .02; }
            mids = std::max(mids, when); late = std::max(late, first); look(x, t0 + .5, .2); left = std::max(left, band(500, 3000) - top); if (live) { climb = std::min(climb, wash - open); under = std::max(under, band(500, 3000) - band(4000, 8000)); look(x, t0 + .02, .38); const double loudHz = centre(); look(renderPad(kit, i, .3f, sr, 2.2f), t0 + .02, .38); soft = std::min(soft, loudHz / centre()); }
            std::vector<double> map; double mean = 0; for (auto [from, len] : {std::pair<double, double>{0, .04}, {.04, .08}, {.12, .16}, {.28, .3}, {.6, .4}}) { look(x, t0 + from, len); for (double f = 250; f < 16000; f *= 2) map.push_back(std::max(-90., band(f, 2 * f))); } for (double v : map) mean += v / map.size(); for (double& v : map) v -= mean;
            for (const auto& o : maps) { double d = 0; for (size_t j = 0; j < map.size(); ++j) d += std::fabs(map[j] - o.second[j]) / map.size(); if (d < alike) alike = d, twins = o.first + " and " + kit.name; } maps.push_back({kit.name, map}); } }
        std::printf("      %d new cymbals: strongest note half a second later %.0f dB over the rest (%s), in the bells %.0f; the least dense splash %.2f, its middle loudest by %.0f ms, then %.0f dB down after half a second; folded to mono %.1f dB; nearest two crashes %.1f dB (%s)\n", pads, note, worst.c_str(), bell, least, mids * 1000 + 20, left, fold, alike, twins.c_str());
        check(pads == 71 + 4 && crashes == 16 && least > .4, "every kit's crash is dense from the start, not a chord"); check(mids < .1 && left < -20, "a splash of midrange opens it and is gone in half a second");
        check(note < 15 && bell < 30, "no crash, ride, splash or china leaves a note ringing, and a ride bell no single one"); check(late <= .32 && climb > 2 && under < -12, "a live kit's highs climb after the stick, and air is what stays");
        check(soft > 1.5, "a live crash is darker when it is hit softly"); check(fold > -3 && side < 1e-3, "the live cymbals fold to mono with little loss, the machines' are mono"); check(alike > 2.4, "every kit has a crash of its own");
    }
    { // 1.0.14: a cymbal that plays up to its strike (backwards, or a soft roll): loudest at the strike, and a short note still gets there
        bool there = true, whole = true; int n = 0;
        for (int k = 0; k < kNumFactoryKits; ++k) { const Kit kit = factoryKit(k); for (int i = 0; i < kPads; ++i) { const Sound& l = kit.pad[i].layer[0]; if (l.on < .5f || (int)std::lround(l.model) != Bronze) continue; const float rise = std::fabs(kBronzes[(int)l.pitch].rise); if (rise <= 0) continue; ++n;
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->kit.applyFx(0, false); } d->trigger(i, 1, sr / 50); std::vector<double> e; float L[480], R[480]; float* o[2] = {L, R}; for (int b = 0; b < 600; ++b) { d->render(o, 1, 480); double s = 0; for (int j = 0; j < 480; ++j) s += L[j] * L[j] + R[j] * R[j]; e.push_back(s); }
            size_t top = 0; double most = 0; for (size_t b = 0; b + 5 <= e.size(); ++b) { double s = 0; for (size_t j = b; j < b + 5; ++j) s += e[j]; if (s > most) most = s, top = b; } there &= std::fabs((top + 2) * .01 - rise) < .13; whole &= d->activeVoices() == 0 && e.back() < most * 1e-8; } }
        check(n == 3 && there, "a reversed crash and a soft roll are loudest at their strike, also from a short note"); check(whole, "and the note ends after it");
    }
    { // a project from before 1.0.14 keeps its cymbals: the pads saved with it play the older Cymbal type just as they did (levels in dB, octave by octave, as 1.0.13 gives them)
        Pad was; for (auto& l : was.layer) l.on = 0; const char* rows[] = {"0=10 1=2520 2=3.15 3=1 6=.2 8=0 10=.85 11=.9 12=.03 13=2 18=0", "3=.85 4=.35 5=0 6=1 12=.135 13=2 14=.1 17=.6 18=0 19=.4", "0=10 1=3400 2=2.4 3=.9 4=.6 6=.1 8=0 10=.25 11=.45 12=.02 13=2 18=0"};
        for (int l = 0; l < 3; ++l) { was.layer[l] = Sound(); readFields(rows[l], rows[l] + std::strlen(rows[l]), was.layer[l].f(), Sound::kCount); } Kit old = factoryKit(0); was.fx.note = (float)kFirstNote; was.fx.level = -8; std::snprintf(was.name, sizeof was.name, "Old crash"); old.pad[0] = was;
        const auto bytes = saveKit(old); Kit back; const bool loads = loadKit(back, bytes.data(), bytes.size()) && !std::memcmp(back.pad[0].layer, was.layer, sizeof was.layer); back.applyFx(0, false); const auto x = renderPad(back, 0, .9f, sr, 3); double level[2][4] = {}; const double centres[4] = {1500, 4000, 7500, 12000};
        for (int c = 0; c < 4; ++c) { double a1 = 0, a2 = 0; const double w = 2 * 3.14159265358979 * centres[c] / sr, r = .97; for (size_t j = 0; j + 1 < x.size(); j += 2) { const double y = x[j] + 2 * r * std::cos(w) * a1 - r * r * a2; a2 = a1; a1 = y; const double t = j / 2. / sr; if (t < .1) level[0][c] += y * y; else if (t > .5 && t < 1) level[1][c] += y * y; } }
        std::printf("      an old project's crash:"); for (auto& r : level) for (double& v : r) { v = 10 * std::log10(v + 1e-20); std::printf(" %.2f", v); } std::printf("\n");
        const double want[2][4] = {{32.35, 36.83, 34.01, 28.71}, {23.94, 31.33, 26.36, 17.38}}; bool same = loads; for (int s = 0; s < 2; ++s) for (int c = 0; c < 4; ++c) same &= std::fabs(level[s][c] - want[s][c]) < .1;
        check(same, "a project from before 1.0.14 keeps its cymbals as they were");
    }
    { // and a project from before 1.0.14 keeps its percussion: a cowbell, a conga and a slap as 1.0.13 saved them (levels in dB at four frequencies, as 1.0.13 gives them)
        const char* rows[3][2] = {{"0=3 1=560 2=0.32 3=0.55 4=0.2 8=0 10=0 11=0.48 17=0.6", ""}, {"0=13 1=262 2=0.45 3=0.28 4=0.22 8=0.4 9=0.025 10=0.05 11=0.43 15=0.002 17=0.6 18=0.5", ""}, {"0=4 1=363 2=0.1 3=0.8 4=0.85 8=2.4 9=0.012 10=0.45 11=0.45 17=0.6 18=0.35", "3=0.37 4=0 5=0 6=1 12=0.045 14=0.35 15=0.001 17=0.6 18=0.4 19=0.9"}};
        const double centres[4] = {300, 600, 1500, 5000}, want[3][4] = {{52.53, 55.70, 41.44, 18.30}, {63.76, 55.87, 38.51, 17.78}, {48.49, 44.51, 32.75, 9.40}}; bool same = true; std::printf("      an old project's cowbell, conga and slap:");
        for (int n = 0; n < 3; ++n) {
            Kit old = factoryKit(0); Pad& p = old.pad[0]; for (auto& l : p.layer) l.on = 0; for (int l = 0; l < 2; ++l) if (rows[n][l][0]) { p.layer[l] = Sound(); readFields(rows[n][l], rows[n][l] + std::strlen(rows[n][l]), p.layer[l].f(), Sound::kCount); }
            p.fx = PadFx(); p.fx.note = (float)kFirstNote; p.fx.level = -8; old.applyFx(0, false); const auto x = renderPad(old, 0, .9f, sr, .5f);
            for (int c = 0; c < 4; ++c) { double a1 = 0, a2 = 0, e = 0; const double w = 2 * 3.14159265358979 * centres[c] / sr, r = .98; for (size_t j = 0; j + 1 < x.size(); j += 2) { const double y = x[j] + 2 * r * std::cos(w) * a1 - r * r * a2; a2 = a1; a1 = y; e += y * y; }
                e = 10 * std::log10(e + 1e-20); same &= std::fabs(e - want[n][c]) < .1; std::printf(" %.2f", e); } }
        std::printf("\n"); check(same, "a project from before 1.0.14 keeps its percussion as it was");
    }
    { // and the whole master section of 1.0.11, the last version published before 1.0.14: its lows, its limiter and AGGRO's levels
      // (dB of three sounds at three AGGRO settings, as 1.0.11 gives them; niilbongo/dev/old.sh compares whole projects sample by sample)
        static const char* rows[3] = {"1=22 2=1 5=1 8=0", "1=185 2=0.16 3=0.55 4=0.35 5=0.65 6=0.75 7=0.3 8=10 9=0.02 10=0.2 12=0.2 13=2 14=0.1 17=0.65", "1=45 2=2.5 4=0.12 7=0.75 8=14 9=0.045 10=0.05 17=0.3"}; // a low sine, a snare, a long distorted kick
        static const double want[3][3] = {{32.21, 29.86, 32.70}, {27.57, 25.78, 24.42}, {42.68, 37.99, 36.88}}; bool same = true; std::printf("      an old project's lows, limiter and AGGRO:");
        for (int n = 0; n < 3; ++n) for (int a = 0; a < 3; ++a) {
            Kit old; old.room = 0; Pad& p = old.pad[0]; for (auto& l : p.layer) l.on = 0; p.layer[0] = Sound(); readFields(rows[n], rows[n] + std::strlen(rows[n]), p.layer[0].f(), Sound::kCount); p.layer[0].vary = 0;
            p.fx = PadFx(); p.fx.note = (float)kFirstNote; p.fx.level = n == 1 ? -6.4f : -9; old.master[MComp] = old.master[MCompPunch] = old.master[MGlue] = .4f; old.master[MTape] = .45f; old.master[MRevLevel] = old.master[MDlyLevel] = 0; old.aggro = a == 0 ? .5f : a == 1 ? .1f : .9f;
            double e = 1e-20; for (float v : renderPad(old, 0, 1, sr, 1)) e += (double)v * v; e = 10 * std::log10(e); same &= std::fabs(e - want[n][a]) < .05; std::printf(" %.2f", e); }
        std::printf("\n"); check(same, "a project from before 1.0.13 keeps its lows, its limiter and AGGRO's levels");
    }
    { // 1.0.14 Character: one knob a pad, from a clear note (-1) over as made (0) to noise (1), as loud all the way and never off its note
        auto hit = [&](const Kit& kit, int i, float c, float st, float seconds) { Kit k = kit; for (auto& l : k.pad[i].layer) l.vary = 0; auto& f = k.pad[i].fx; f.pan = f.reverb = f.delay = 0; f.character = c; f.tune += st; return renderPad(k, i, 1, sr, seconds); };
        auto loud = [&](const std::vector<float>& x) { std::vector<double> e; double a1 = 0, a2 = 0, b1 = 0, b2 = 0; const size_t step = sr / 50; // to the ear: the loudest tenth of a second
            for (size_t j = 0; j + 1 < x.size(); j += 2) { const double v = x[j] + 1.69065929318241 * a1 - .73248077421585 * a2, y = 1.53512485958697 * v - 2.69169618940638 * a1 + 1.19839281085285 * a2; a2 = a1; a1 = v;
                const double w = y + 1.99004745483398 * b1 - .99007225036621 * b2, z = w - 2 * b1 + b2; b2 = b1; b1 = w; if (j / 2 / step >= e.size()) e.push_back(0); e[j / 2 / step] += z * z; }
            double top = 1e-20; for (size_t j = 0; j < e.size(); ++j) { double q = 0; for (size_t z = j; z < std::min(j + 5, e.size()); ++z) q += e[z]; top = std::max(top, q); } return 10 * std::log10(top); };
        const int N = 8192; const Fft fft(N); std::vector<float> re(N), im(N); std::vector<double> p(N / 2);
        auto spectrum = [&](const std::vector<float>& x) { for (int j = 0; j < N; ++j) { re[j] = 2 * (size_t)j < x.size() ? x[2 * j] * (.5f + .5f * (float)std::cos(3.14159265358979 * j / N)) : 0; im[j] = 0; } fft.inverse(re.data(), im.data()); for (int b = 0; b < N / 2; ++b) p[b] = (double)re[b] * re[b] + (double)im[b] * im[b]; };
        auto strongest = [&](int from, int to) { int top = from; for (int b = from; b < to; ++b) if (p[b] > p[top]) top = b; return top; };
        auto pure = [&](int at) { double line = 0, all = 1e-20; for (int b = (int)(at / 1.41); b < std::min(N / 2, (int)(at * 1.41) + 1); ++b) { all += p[b]; if (std::abs(b - at) <= 2) line += p[b]; } return line / all; }; // how much of the octave around a line is that line
        auto middle = [&](double hz) { double a = 0, b = 1e-20; for (int j = (int)(hz / 1.3 * N / sr); j <= hz * 1.3 * N / sr; ++j) a += p[j] * std::log2(j * (double)sr / N / hz), b += p[j]; return 12 * a / b; }; // semitones from hz to the middle of what is there
        int own = 0, notes = 0, tuned = 0, n = 0; int all = 0; double sum[4] = {}, most[4] = {}, line[3] = {}, off = 0; bool ends = true; std::string worst[4], offPad;
        for (int k = 0; k < kNumFactoryKits; ++k) { std::string roles[kPads]; const Kit kit = factoryKit(k, roles); for (int i = 0; i < kPads; ++i) {
            const Pad& pad = kit.pad[i]; if (!pad.layers()) continue; const float made = pad.fx.character; if (made != 0) { ++own; ends &= made > 0 && made <= 1; } const bool perc = roles[i] == "perc"; if (++all % (perc ? 3 : 7) || roles[i] == "cym" || roles[i] == "ride") continue; // every third percussion pad, and some of the others
            ++n;
            const auto x = hit(kit, i, 0, 0, .5f); const double was = loud(x); const float way[4] = {-1, -.5f, .5f, 1};
            for (int c = 0; c < 4; ++c) { const auto y = hit(kit, i, way[c], 0, .5f); const double d = loud(y) - was; sum[c] += d; if (std::fabs(d) > std::fabs(most[c])) most[c] = d, worst[c] = std::string(kit.name) + " " + pad.name; }
            if (!perc) continue;
            spectrum(x); const int at = strongest(100 * N / sr, 6000 * N / sr); if (pure(at) < .7) continue; ++notes; line[0] += pure(at); spectrum(hit(kit, i, .5f, 0, .5f)); line[1] += pure(at); spectrum(hit(kit, i, 1, 0, .5f)); line[2] += pure(at);
            double hz = 0; for (const Sound& l : pad.layer) if (!hz && l.on > .5f && l.body > 0) hz = l.tune * std::exp2(pad.fx.tune / 12.); // the note, as the window names it
            if (made <= 0 || made > .4f || std::fabs(12 * std::log2(at * (double)sr / N / hz)) > 1) continue; ++tuned; // (a deep drum's shell can be stronger than its note, and stays where it is.) A pad with a note, as the kit has it, half an octave down and up: the note goes where it should
            for (int st : {-6, 0, 6}) { double mean = 0; for (int h = 0; h < 4; ++h) { Kit q = kit; q.pad[i].fx.character = made + .001f * h; spectrum(hit(q, i, q.pad[i].fx.character, (float)st, .5f)); mean += middle(hz * std::exp2(st / 12.)) / 4; } if (std::fabs(mean) > std::fabs(off)) off = mean, offPad = std::string(kit.name) + " " + pad.name; }
        } }
        std::printf("      Character: %d pads have one. %d pads at -1, -.5, .5, 1: %+.1f %+.1f %+.1f %+.1f dB to the ear on average, at most %+.1f (%s) %+.1f (%s) %+.1f (%s) %+.1f (%s)\n", own, n, sum[0] / n, sum[1] / n, sum[2] / n, sum[3] / n, most[0], worst[0].c_str(), most[1], worst[1].c_str(), most[2], worst[2].c_str(), most[3], worst[3].c_str());
        std::printf("      %d with a note: it is %.0f %% of its octave as made, %.0f %% halfway to noise, %.0f %% at noise; %d of them tuned half an octave down and up: at most %+.2f semitones off (%s)\n", notes, 100 * line[0] / notes, 100 * line[1] / notes, 100 * line[2] / notes, tuned, off, offPad.c_str());
        bool even = true, never = true; for (int c = 0; c < 4; ++c) { even &= std::fabs(sum[c] / n) < 1.2; never &= std::fabs(most[c]) < 6; }
        check(even && never, "a pad stays about as loud along the whole knob"); check(notes > 20 && line[0] / notes > .8 && line[2] / notes < .25 && line[1] < line[0] && line[2] < line[1], "its note dissolves into noise step by step");
        check(own > 150 && ends, "the kits' percussion has a character of its own"); check(tuned > 10 && std::fabs(off) < 1, "a pad with a note keeps it, also tuned half an octave down and up");
        // a kit as 1.0.13 saved it: 24 fields a pad, no Character, so its pads sound as they did; a Character set by hand is saved
        Kit k = factoryKit(12); std::vector<uint8_t> o; auto put = [&](const void* q, size_t size) { auto* b = (const uint8_t*)q; o.insert(o.end(), b, b + size); }; const int32_t head[4] = {0x4F47424E, 1, kPads, k.kind}; put(head, sizeof head); put(k.name, sizeof k.name); putF(o, k.master, kNumMaster);
        for (const Pad& q : k.pad) { put(q.name, sizeof q.name); putF(o, q.fx.f(), kCharacterField); const int32_t layers = kLayers; put(&layers, 4); for (const Sound& l : q.layer) putF(o, l.f(), Sound::kCount); }
        Kit old; bool same = loadKit(old, o.data(), o.size()); int had = 0; for (int i = 0; i < kPads; ++i) { had += k.pad[i].fx.character != 0; same &= old.pad[i].fx.character == 0 && old.pad[i].fx.group == k.pad[i].fx.group && !std::memcmp(old.pad[i].layer, k.pad[i].layer, sizeof k.pad[i].layer); }
        Kit mine = factoryKit(0); mine.pad[3].fx.character = -.35f; const auto now = saveKit(mine); Kit again; check(same && had > 10 && loadKit(again, now.data(), now.size()) && again.pad[3].fx.character == -.35f && again.pad[4].fx.character == mine.pad[4].fx.character, "a kit from before 1.0.14 has it at 0; one set by hand is saved with the kit");
    }
    { // what rings on keeps its noise at the strike (Eetu on an anvil half way to noise: "the bell like sound sounds distorted"): two hits that differ only in their noise, so half their difference is noise and half their sum is mostly the note
        const char* rings[][2] = {{"Metal and Bells", "Anvil"}, {"Metal and Bells", "Iron Bell"}, {"Metal and Bells", "Pipe Hit"}, {"Orchestral", "Triangle"}, {"Orchestral", "Anvil"}, {"Latin", "Agogo Lo"}, {"Indian", "Manjira"}}; bool clean = true, noisy = true, gone = true; int n = 0; std::printf("      noise against the note at the strike, and .15 s later:");
        for (int k = 0; k < kNumFactoryKits; ++k) for (int i = 0; i < kPads; ++i) { const Kit kit = factoryKit(k); bool on = false; for (auto& r : rings) on |= !std::strcmp(kit.name, r[0]) && !std::strcmp(kit.pad[i].name, r[1]); if (!on) continue; ++n;
            auto part = [&](float c, double& strike, double& ring) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->kit.applyFx(0, false); for (auto& l : d->kit.pad[i].layer) l.vary = 0; auto& f = d->kit.pad[i].fx; f.pan = f.reverb = f.delay = 0; f.character = c; }
                std::vector<float> hit[2]; float L[512], R[512]; float* o[2] = {L, R}; for (auto& h : hit) { d->tap(i, 1); for (int b = 0; b < 400; ++b) { d->render(o, 1, 512); h.insert(h.end(), L, L + 512); } } // each hit rings out before the next (4.6 s)
                double a[2] = {}, b[2] = {}; for (size_t j = 0; j < (size_t)(.3 * sr); ++j) { const int w = j < .04 * sr ? 0 : j >= .15 * sr ? 1 : -1; if (w < 0) continue; const double q = .5 * (hit[0][j] - hit[1][j]), v = .5 * (hit[0][j] + hit[1][j]); a[w] += q * q; b[w] += std::max(0., v * v - q * q); }
                strike = 10 * std::log10((a[0] + 1e-20) / (b[0] + 1e-20)); ring = 10 * std::log10((a[1] + 1e-20) / (b[1] + 1e-20)); };
            double s, r, s2, r2; part(.5f, s, r); part(1, s2, r2); clean &= r < -12 && r < s - 8; noisy &= s > -14; gone &= r2 > 0; std::printf(" %s %+.0f %+.0f (at the far end %+.0f)", kit.pad[i].name, s, r, r2); }
        std::printf("\n"); check(n == 7 && clean, "a bell half way to noise rings clean: the noise stays with its strike"); check(noisy && gone, "its strike is noisy, and at the far end all of it is noise");
    }
    for (int set = 0; set < 2; ++set) { // 1.1.0: the cinematic hits (Hits.h), each as a pad of a dry kit; a kit has room for half of them
        Kit hall; std::snprintf(hall.name, sizeof hall.name, "Hits"); int pads = 0;
        auto add = [&](int hit, float note) { Pad& p = hall.pad[pads++]; std::snprintf(p.name, sizeof p.name, "%.18s %+d", kHits[hit].name, (int)note); Sound& s = p.layer[0]; s = Sound(); s.model = Hit; s.pitch = (float)hit; s.tune = kHits[hit].body.hz * std::exp2(note / 12); s.decay = kHits[hit].length(); s.tone = s.snap = s.body = s.noise = s.drive = s.chr = s.spread = s.noiseRes = .5f; s.velLevel = 1; };
        for (int h = set ? kHitCount / 2 : 0; h < (set ? kHitCount : kHitCount / 2); ++h) for (float note : {0.f, 7.f, 12.f, 19.f}) if (note == 0 || kHits[h].tonal()) add(h, note);
        hall.deriveFx(); hall.applyFx(0, false);
        struct Take { std::vector<float> l, r; float peak = 0; bool finite = true; int left = 0; };
        auto play = [](const Kit& kit, int pad, float vel, float seconds, int rate = 48000, int gate = 0, int strikes = 1) { // the last of some strikes, each into silence
            auto d = std::make_unique<Drums>(); d->setSampleRate(rate); { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->kit.master[MLimit] = 0; } d->makeReady(); Take k; float L[480], R[480]; float* o[2] = {L, R};
            for (int s = 0; s < strikes; ++s) { k = Take(); d->flush(); d->trigger(pad, vel, gate); for (int at = 0; at < (int)(seconds * rate); at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480; ++i) { k.finite &= std::isfinite(L[i]) && std::isfinite(R[i]); k.peak = std::max(k.peak, std::max(std::fabs(L[i]), std::fabs(R[i]))); } k.l.insert(k.l.end(), L, L + 480); k.r.insert(k.r.end(), R, R + 480); } }
            k.left = d->activeVoices(); return k; };
        auto power = [](const std::vector<float>& x, double from, double to, int rate = 48000) { double e = 0; const size_t a = (size_t)(from * rate), b = std::min(x.size(), (size_t)(to * rate)); for (size_t i = a; i < b; ++i) e += (double)x[i] * x[i]; return 10 * std::log10(e / std::max<size_t>(1, b - a) + 1e-20); };
        const Fft fft(32768); auto spectrum = [&](const Take& k, int from, std::vector<double>& p, bool sides = false) { std::vector<float> re(32768), im(32768, 0.f); for (int i = 0; i < 32768; ++i) { const float w = .5f - .5f * std::cos(kTau * i / 32768); re[i] = w * .5f * (k.l[from + i] + (sides ? -1 : 1) * k.r[from + i]); } fft.inverse(re.data(), im.data()); p.assign(16384, 0); for (int i = 0; i < 16384; ++i) p[i] = (double)re[i] * re[i] + (double)im[i] * im[i]; };
        auto between = [](const std::vector<double>& p, double lo, double hi) { double e = 1e-20; for (int i = (int)(lo * 32768 / 48000); i < (int)(hi * 32768 / 48000); ++i) e += p[i]; return 10 * std::log10(e); };
        std::vector<Take> loud(pads); { std::vector<std::thread> w; for (int t = 0; t < 4; ++t) w.emplace_back([&, t] { for (int i = t; i < pads; i += 4) loud[i] = play(hall, i, 1, 14); }); for (auto& x : w) x.join(); }
        bool level = true, clean = true, ends = true, bass = true, mono = true, room = true; float most = 0, least = 9; double shaken = -99, lost = 0; std::vector<double> mid, side;
        for (int i = 0; i < pads; ++i) { const Take& k = loud[i]; most = std::max(most, k.peak); least = std::min(least, k.peak); level &= k.peak > .5f && k.peak < .9f; clean &= k.finite; ends &= k.left == 0 && power(k.l, 13, 14) < -100; double sum = 0; for (float x : k.l) sum += x; clean &= std::fabs(sum / k.l.size()) < 1e-4;
            spectrum(k, 0, mid); spectrum(k, 0, side, true); if (between(mid, 20, 90) > between(mid, 20, 16000) - 30) shaken = std::max(shaken, between(side, 20, 90) - between(mid, 20, 90)); /* a cymbal has no bass to stand anywhere */ double all = 0, one = 0; for (size_t j = 0; j < 48000; ++j) { all += .5 * ((double)k.l[j] * k.l[j] + (double)k.r[j] * k.r[j]); const double m = .5 * (k.l[j] + k.r[j]); one += m * m; } lost = std::min(lost, 10 * std::log10(one / all)); room &= between(side, 1000, 8000) > between(mid, 1000, 8000) - 16; }
        std::printf("      Hits: %d pads, peaks %.1f to %.1f dB; under 90 Hz the sides are %.0f dB below the middle at least; one speaker loses %.1f dB at most\n", pads, 20 * std::log10(least), 20 * std::log10(most), -shaken, -lost);
        check(pads >= 20 && level, "every cinematic hit peaks between -6 and -1 dB, before the limiter"); check(clean, "no hit has a broken sample or leans to one side of zero"); check(ends, "every hit rings out and frees its voice"); bass = shaken < -20; mono = lost > -4; check(bass && mono && room, "its bass stands in the middle, its highs are wide, and one speaker keeps it");
        { // tonal hits: every semitone from six under the first pad to six over the last is in tune, by the bell's prime and by the sub, and about as loud
            for (int bell = 0; bell < pads; ++bell) { const HitKind& kind = kHits[(int)hall.pad[bell].layer[0].pitch]; if (!kind.tonal() || (bell && hall.pad[bell - 1].layer[0].pitch == hall.pad[bell].layer[0].pitch)) continue; const float root = hall.pad[bell].layer[0].tune; double off = 0, low = 99, high = -99; std::vector<double> cents(32), lufs(32); std::vector<std::thread> w;
            for (int t = 0; t < 4; ++t) w.emplace_back([&, t] { std::vector<double> p; for (int n = t; n < 32; n += 4) { Kit k = hall; k.pad[bell].layer[0].tune = root * std::exp2((n - 6) / 12.f); std::vector<double> one; Take x; p.assign(16384, 0); for (int s = 1; s <= 6; ++s) for (int part = 0; part < 4; ++part) { if (!part) x = play(k, bell, 1, 3, 48000, 0, s); spectrum(x, 9600 + part * 32768, one); const double e = std::pow(10, between(one, 100, 4000) / 10); for (int b = 0; b < 16384; ++b) p[b] += one[b] / e; } const double hz = k.pad[bell].layer[0].tune; double worst = 0; // over the first three seconds: its partials beat, so in one moment they are a few cents to either side
                for (double want : {2 * hz, hz}) { if (want < 100 || (want > hz && kind.kettle) /* a kettle's octave is flat, as a real one's */ || (want == hz && kind.note && kind.note->set == 1)) continue; /* too low for so short a look; a tube is heard an octave up */ double e = 0, c = 0; const int from = (int)(want * .985 * 32768 / 48000), to = (int)(want * 1.015 * 32768 / 48000) + 1; const double hiss = (p[from - 1] + p[from - 2] + p[to + 1] + p[to + 2]) / 4; /* the strike's noise around the note is no part of its tuning */ for (int b = from; b <= to; ++b) { const double v = std::max(0., p[b] - hiss); e += v; c += v * b; } worst = std::max(worst, std::fabs(1200 * std::log2(c / e * 48000 / 32768 / want))); }
                double s = kind.bell ? hz : 0; while (s >= 54) s /= 2; if (s < 31.6) s *= 2; /* the louder of its two subs */ if (s > 0) { int b = (int)std::lround(s * 32768 / 48000); while (p[b + 1] > p[b]) ++b; while (p[b - 1] > p[b]) --b; const double a = std::log(p[b - 1]), m = std::log(p[b]), z = std::log(p[b + 1]); worst = std::max(worst, std::fabs(1200 * std::log2((b + .5 * (a - z) / (a - 2 * m + z)) * 48000 / 32768 / s))); }
                cents[n] = worst; lufs[n] = std::max(power(x.l, 0, .4), power(x.r, 0, .4)); } }); for (auto& x : w) x.join();
            for (int n = 0; n < 32; ++n) { off = std::max(off, cents[n]); low = std::min(low, lufs[n]); high = std::max(high, lufs[n]); } double step = 0; for (int n = 1; n < 32; ++n) step = std::max(step, std::fabs(lufs[n] - lufs[n - 1]));
            std::printf("      %s over 32 semitones: at most %.1f cents off, %.1f dB between the loudest and the quietest, %.1f dB from one semitone to the next\n", kind.name, off, high - low, step); check(off < 5 && high - low < 5 && step < 2, "a tonal hit is in tune and even at every semitone of its range"); } }
        { // atonal hits: once the strike is over no single note stands out of the noise (Eetu: "more noise like character")
            double worst = 0; int which = 0; std::vector<double> p; for (int i = 0; i < pads; ++i) { if (kHits[(int)hall.pad[i].layer[0].pitch].tonal()) continue; std::vector<double> one; p.assign(16384, 0); for (int s = 1; s <= 4; ++s) { spectrum(play(hall, i, 1, 1, 48000, 0, s), 7200, one); for (int b = 0; b < 16384; ++b) p[b] += one[b]; } std::vector<double> band; double stands = 0; // four strikes, as noise wanders
                for (double f = 200; f < 8000; f *= std::exp2(1 / 24.)) band.push_back(between(p, f * std::exp2(-1 / 48.), f * std::exp2(1 / 48.))); for (int b = 8; b + 8 < (int)band.size(); ++b) { double m = 0; for (int c = -8; c <= 8; ++c) if (std::abs(c) > 1) m += std::pow(10, band[b + c] / 10) / 14; stands = std::max(stands, band[b] - 10 * std::log10(m)); } if (stands > worst) worst = stands, which = i; }
            std::printf("      Atonal hits: at most %.1f dB of any quarter tone over its half octave (%s)\n", worst, hall.pad[which].name); check(worst < 14, "no note stands out in the tail of an atonal hit"); } // the approved Tam-Tam High has 12, a bell 20
        { // softer is quieter and duller, and a hit rings out however short its note is
            bool softer = true, darker = true, rings = true; std::vector<double> p, q; for (int i = 0; i < pads; i += 3) { const Take soft = play(hall, i, .4f, 1.2f), brief = play(hall, i, 1, 1.2f, 48000, 480); const Take& k = loud[i]; const float down = 20 * std::log10(soft.peak / k.peak); softer &= down < -13 && down > -19; spectrum(soft, 0, p); spectrum(k, 0, q); darker &= between(p, 2000, 10000) - between(p, 40, 400) < between(q, 2000, 10000) - between(q, 40, 400) - 4; for (size_t j = 0; j < brief.l.size(); ++j) rings &= brief.l[j] == k.l[j]; }
            check(softer && darker, "a softer hit is quieter, some 16 dB at two fifths of the strength, and duller"); check(rings, "a hit rings out however short its note"); }
        { // choked: gone within 50 ms, without a click
            Kit k = hall; k.pad[0].fx.choke = k.pad[1].fx.choke = 3; for (auto& l : k.pad[1].layer) l.on = 0; auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = k; } d->trigger(0, 1); run(*d, sr / 2); float L[2400], R[2400]; float* o[2] = {L, R}; d->render(o, 1, 2400); float was = 0; for (int i = 1; i < 2400; ++i) was = std::max(was, std::fabs(L[i] - L[i - 1])); const float last = L[2399]; d->trigger(1, 1); d->render(o, 1, 2400); float step = std::fabs(L[0] - last); for (int i = 1; i < 2400; ++i) step = std::max(step, std::fabs(L[i] - L[i - 1]));
            check(d->activeVoices() == 0 && step < 1.2f * was, "a choked hit is gone in a moment, and without a click"); }
        { // forty hits on top of each other: no more than a dozen engines, never a broken sample, the first ones make room without a click
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = hall; } bool finite = true; int rung = 0; float pk = 0; const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 40; ++i) { d->trigger(i * 7 % pads, .8f); pk = std::max(pk, run(*d, sr / 12, &finite)); rung = std::max(rung, d->activeVoices()); } const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / (40 / 12.);
            std::printf("      Forty hits in 3.3 s: at most %d ring together, and they take %.0f %% of the time they last\n", rung, 100 * took); check(finite && rung <= HitPool::kMost && rung >= HitPool::kRing && pk <= .8915f, "many hits at once share a dozen engines"); }
        { // at every sample rate the same hit, and at every end of every knob one that is about as loud
            bool same = true; for (int i : {1, 5, 9, 13, 16}) for (int rate : {44100, 96000, 192000}) { const Take k = play(hall, i, 1, 1, rate); same &= std::fabs(power(k.l, 0, .5, rate) - power(loud[i].l, 0, .5)) < 1.5 && std::fabs(20 * std::log10(k.peak / loud[i].peak)) < 2.5; } check(same, "a hit is the same at 44.1, 96 and 192 kHz");
            struct Turn { int pad, field; float to; }; std::vector<Turn> turns; for (int i : {1, 5, 9, 13, 16}) { for (int f : {3, 4, 5, 6, 7, 10, 11, 14}) for (float to : {0.f, 1.f}) turns.push_back({i, f, to}); for (float n : {1.f, 16.f}) turns.push_back({i, 24, n}); } std::vector<double> change(turns.size()); std::vector<std::thread> w; std::atomic<bool> fine{true};
            auto level_ = [&](const Take& k) { return 10 * std::log10(std::pow(10, power(k.l, 0, .4) / 10) + std::pow(10, power(k.r, 0, .4) / 10)); };
            for (int t = 0; t < 4; ++t) w.emplace_back([&, t] { for (size_t j = t; j < turns.size(); j += 4) { Kit k = hall; k.pad[turns[j].pad].layer[0].f()[turns[j].field] = turns[j].to; const Take x = play(k, turns[j].pad, 1, .5f, 48000, 0, 2); change[j] = level_(x) - level_(loud[turns[j].pad]); if (!x.finite || x.peak > 1.2f) fine = false; } }); for (auto& x : w) x.join();
            double widest = 0; size_t at = 0; for (size_t j = 0; j < turns.size(); ++j) if (std::fabs(change[j]) > std::fabs(widest)) widest = change[j], at = j; std::printf("      Its knobs at both ends change its level by %+.1f dB at most (%s, %s at %g)\n", widest, hall.pad[turns[at].pad].name, kSoundFields[turns[at].field].name, turns[at].to); check(fine && std::fabs(widest) < 5, "a hit stays about as loud along every knob"); }
        { // Players is a new field at the end of a sound: a project from before has none, and one with hits comes back as it was
            Kit k = hall, back; k.pad[2].layer[0].players = 9; const auto bytes = saveKit(k); bool ok = loadKit(back, bytes.data(), bytes.size()) && back.pad[2].layer[0].players == 9 && back.pad[3].layer[0].players == 0; for (int i = 0; i < pads; ++i) ok &= !std::memcmp(back.pad[i].layer, k.pad[i].layer, sizeof k.pad[i].layer);
            const Kit f = factoryKit(4); std::vector<uint8_t> o; auto put = [&](const void* q, size_t size) { auto* b = (const uint8_t*)q; o.insert(o.end(), b, b + size); }; const int32_t head[4] = {0x4F47424E, 1, kPads, f.kind}; put(head, sizeof head); put(f.name, sizeof f.name); putF(o, f.master, kNumMaster);
            for (const Pad& q : f.pad) { put(q.name, sizeof q.name); putF(o, q.fx.f(), kRulesField); const int32_t layers = kLayers; put(&layers, 4); for (const Sound& l : q.layer) putF(o, l.f(), 24); } Kit old; ok &= loadKit(old, o.data(), o.size()); for (int i = 0; i < kPads; ++i) ok &= !std::memcmp(old.pad[i].layer, f.pad[i].layer, sizeof f.pad[i].layer); check(ok, "a kit with hits comes back as it was, and one from before the hits too"); }
    }
    { // 1.0.15: what the fault hunt found (dev/soak.cpp plays, turns and loads things at random). Each of these went wrong once
        const engine::FlushDenormals quick; char say[200]; float L[4096], R[4096]; float* o[2] = {L, R};
        auto fresh = [&](int rate = 48000) { auto d = std::make_unique<Drums>(); d->setSampleRate(rate); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); } for (int i = 0; i < 8; ++i) d->tap(i, 1); d->render(o, 1, 64); d->flush(); return d; };
        auto put = [&](Drums& d, int at, const Sound& s) { std::lock_guard<std::mutex> g(d.edit); Pad& p = d.kit.pad[at]; const float note = p.fx.note; p = Pad{}; p.fx.note = note; for (Sound& l : p.layer) l.on = 0; p.layer[0] = s; p.layer[0].on = 1; };
        // tuned to the end of the range, at every sample rate a host may use, no sound breaks: no sample that is not a number, and none that had to be caught
        { int broken = 0, tried = 0; for (int rate : {8000, 22050, 44100, 48000, 96000}) { auto d = fresh(rate); d->kit.tuning[2] = 12; auto one = [&](Sound s) { put(*d, 6, s); d->kit.pad[6].fx.tune = 24; d->kit.pad[6].fx.group = 3; const uint32_t before = d->mended; bool fine = true; run(*d, 1, &fine); d->tap(6, 1); run(*d, rate / 4, &fine); d->flush(); ++tried; broken += !fine || d->mended != before; };
              for (float tune : {20.f, 1000.f, 4500.f, 8000.f}) for (float tone : {0.f, 1.f}) { Sound s; s.model = Cymbal; s.tune = tune; s.tone = tone; s.decay = 2; one(s); s = Sound(); s.model = Bronze; s.tune = tune; s.tone = tone; s.pitch = 3; s.decay = 2; s.noiseMode = 0; s.snap = .5f; one(s); s.pitch = 20; one(s); }
              for (int hit : {0, 6, 9, 11, 15, 16}) for (float tune : {20.f, 2000.f, 8000.f}) for (float drive : {.5f, 1.f}) { Sound s = hitSound(hit, 0); s.tune = tune; s.drive = drive; s.level = 2; one(s); } }
          std::snprintf(say, sizeof say, "tuned to either end of the range, no cymbal and no cinematic hit breaks its sound (%d of %d broke)", broken, tried); check(broken == 0, say); }
        // a broken sample costs its own hit, not the kit
        { auto d = fresh(); Sound s; s.model = Sine; s.tune = 200; s.decay = 3; s.vary = 0; put(*d, 1, s); d->tap(1, .8f); run(*d, 4800); s.tune = NAN; put(*d, 2, s); d->tap(2, 1); bool fine = true; const float ring = run(*d, 9600, &fine); d->tap(0, 1); const float kick = run(*d, 9600, &fine);
          check(fine && d->mended == 1 && ring > .01f && kick > .1f, "should a sound ever break, only its own hit is lost: the others ring on and the next hit plays"); }
        // more notes at once than there is room for: the last ones play, and nothing comes late
        { auto d = fresh(); const uint32_t before = d->played; for (int i = 0; i < 1000; ++i) d->tap(i % 16, .5f); d->render(o, 1, 64); const uint32_t burst = d->played - before; bool each = true; for (int i = 0; i < 300; ++i) { d->tap(i % 16, .5f); d->render(o, 1, 64); each &= d->played - before == burst + i + 1; }
          std::snprintf(say, sizeof say, "a thousand hits while the audio is stopped: the last %u play when it starts, and from then on every hit comes at once", burst); check(burst > 0 && burst <= 64 && each, say); }
        // the audio never waits for the system's memory: every kit, a hit on every pad, and the knobs that read a playing groove again
        { long most = 0, sum = 0; const char* where = ""; auto d = fresh(); std::fill(d->flair.part, d->flair.part + 4, FlairPart{1, 8, 2, .7f}); d->flair.on = 1;
          for (int k = 0; k < kNumFactoryKits; ++k) { switchKit(*d, factoryKit(k)); { std::lock_guard<std::mutex> g(d->edit); d->setGroove(groovesOf(k) * 16); } d->setTempo(d->groove.bpm); d->follow = false; d->grooveOn = true; asked = 0;
              for (int b = 0; b < 192; ++b) { if (b % 3 == 0) d->tap(b / 3, .7f); if (b % 48 == 20) d->kit.touch[THumanize] = b / 192.f; if (b % 48 == 40) d->kit.touch[TGhosts] = b / 192.f; audio = true; d->render(o, 1, 256); audio = false; } sum += asked; if (asked > most) { most = asked; where = kFactoryKits[k].name; } }
          std::snprintf(say, sizeof say, "the audio never asks for memory while it runs, in no kit, nor when Humanize and Ghost notes turn under a groove with Flair (%ld times%s%s)", sum, most ? ", most in " : "", where); check(sum == 0, say); }
        // a brush stays on the head as long as its notes, whatever happens to them
        { Sound s; s.model = Membrane; s.tune = 200; s.body = .5f; s.noise = .8f; s.noiseMode = NoiseStir; s.spread = 1; s.noiseDecay = .1f; s.decay = .3f; auto d = fresh(); const int n = (int)d->kit.pad[5].fx.note; put(*d, 5, s); { std::lock_guard<std::mutex> g(d->edit); d->kit.pad[6] = d->kit.pad[5]; d->kit.pad[6].fx.note = n + 1; d->kit.pad[5].fx.choke = d->kit.pad[6].fx.choke = 6; }
          auto down = [&] { run(*d, 24000); return run(*d, 9600) > .003f; }; auto up = [&] { run(*d, 48000); const bool still = run(*d, 9600) < 1e-3f; d->flush(); return still; };
          d->tapNote(n, .7f); bool stays = down(); { std::lock_guard<std::mutex> g(d->edit); d->kit.pad[5].fx.note = 20; } d->releaseNote(n); const bool moved = stays && up(); { std::lock_guard<std::mutex> g(d->edit); d->kit.pad[5].fx.note = (float)n; }
          d->tapNote(n, .7f); run(*d, 4800); { std::lock_guard<std::mutex> g(d->edit); d->trigger(5, .6f, 9600); } stays = down(); d->releaseNote(n); const bool shared = stays && up();
          d->tapNote(n, .7f); run(*d, 4800); d->tapNote(n, .7f); d->releaseNote(n); stays = down(); d->releaseNote(n); const bool touching = stays && up();
          d->tapNote(n, .7f); stays = down(); d->dropNote(n); const bool dropped = stays && up();
          d->tapNote(n, .7f); run(*d, 4800); for (int i = 0; i < 700; ++i) d->tap(12, .1f); run(*d, 4800); const bool lost = up();
          d->tapNote(n, .7f); run(*d, 4800); d->tapNote(n + 1, .7f); d->releaseNote(n); stays = down(); d->releaseNote(n + 1); const bool other = stays && up();
          std::printf("      note moved %d, shared with a groove %d, touching %d, dropped %d, lost %d, two pads %d\n", moved, shared, touching, dropped, lost, other);
          check(moved && shared && touching && dropped && lost && other, "a brush leaves the head when its last note ends: also if the pad's note has changed, a groove used the brush meanwhile, or the host lost the note"); }
        // a setting that jumps under a ringing sound goes over in 5 ms and makes no click. A low sine rings, and all over 5 kHz that is louder than what the sound has there by itself is the click (until 1.0.15: 19 to 43 dB over it)
        { struct High { double b, a1, a2, x = 0, y = 0; High(double q) { const double w = 2 * 3.14159265 * 5000 / 48000, al = std::sin(w) / (2 * q), a0 = 1 + al; b = (1 + std::cos(w)) / 2 / a0; a1 = -2 * std::cos(w) / a0; a2 = (1 - al) / a0; } double run(double in) { const double out = b * in + x; x = -2 * b * in - a1 * out + y; y = b * in - a2 * out; return out; } };
          struct Jump { const char* what; void (*first)(Kit&); void (*then)(Kit&); }; const Jump jumps[] = {
              {"Level", [](Kit&) {}, [](Kit& k) { k.pad[1].fx.level = -60; }}, {"Pan", [](Kit&) {}, [](Kit& k) { k.pad[1].fx.pan = -1; }}, {"Solo", [](Kit&) {}, [](Kit& k) { k.pad[5].fx.solo = 1; }}, {"EQ", [](Kit&) {}, [](Kit& k) { k.pad[1].fx.eqHigh = 12; }},
              {"another kit", [](Kit&) {}, [](Kit& k) { k = factoryKit(20); }}, {"Room", [](Kit&) {}, [](Kit& k) { k.applyFx(1); }}, {"Room to Dry", [](Kit& k) { k.applyFx(1); }, [](Kit& k) { k.applyFx(0); }}, {"Big to Dry", [](Kit& k) { k.applyFx(3); }, [](Kit& k) { k.applyFx(0); }},
              {"another kind of room", [](Kit& k) { k.applyFx(3); k.pad[1].fx.reverb = .8f; }, [](Kit& k) { k.room = 2; }}, {"AGGRO up", [](Kit&) {}, [](Kit& k) { k.aggro = 1; }}, {"AGGRO down", [](Kit&) {}, [](Kit& k) { k.aggro = 0; }}, {"Volume", [](Kit&) {}, [](Kit& k) { k.master[MVolume] = -12; }}, {"Comp", [](Kit&) {}, [](Kit& k) { k.master[MComp] = 1; }}, {"Tape", [](Kit&) {}, [](Kit& k) { k.master[MTape] = 1; }}, {"Glue", [](Kit&) {}, [](Kit& k) { k.master[MGlue] = 1; }},
              {"a kit from before 1.0.13", [](Kit&) {}, [](Kit& k) { k.room = 0; }}, {"a new kit after it", [](Kit& k) { k.room = 0; }, [](Kit& k) { k.room = 1; }}};
          double worst = -99; const char* which = ""; for (const Jump& j : jumps) for (int phase = 0; phase < 3; ++phase) {
              auto d = fresh(); Sound s; s.model = Sine; s.tune = 220; s.decay = 12; s.vary = s.snap = 0; s.level = .6f; put(*d, 1, s); { std::lock_guard<std::mutex> g(d->edit); d->kit.pad[1].fx.group = 0; j.first(d->kit); } d->tap(1, .8f); High one(.5412), two(1.3066); double own = 1e-9, click = 0;
              for (int b = 0; b < 400 + phase + 60; ++b) { if (b == 400 + phase) { std::lock_guard<std::mutex> g(d->edit); j.then(d->kit); } d->render(o, 1, 64); const int since = b - 400 - phase; for (int i = 0; i < 64; ++i) { const double y = std::fabs(two.run(one.run(L[i]))); if (since >= 0 && since < 20) click = std::max(click, y); else if (since > 40 || (b > 300 && since < 0)) own = std::max(own, y); } }
              if (const double over = 20 * std::log10(click / own); over > worst) { worst = over; which = j.what; } }
          std::snprintf(say, sizeof say, "a setting that jumps under a ringing sound makes no click (%s: %.1f dB over what the sound has up there)", which, worst); check(worst < 12, say); }
        // FL's Stop cuts what rings. The last sample dies away then instead of a step to nothing, and soon all is silent; a flush with no more sound to come is silent at once
        { double step = 0, late = 0, plain = 0; for (int phase = 0; phase < 6; ++phase) for (bool softly : {true, false}) { auto d = fresh(); Sound s; s.model = Sine; s.tune = 220; s.decay = 12; s.vary = s.snap = 0; s.level = .6f; put(*d, 1, s); d->tap(1, .8f); run(*d, 9600 + 64 * phase); d->render(o, 1, 64); const float was = L[63];
              d->flush(softly); d->render(o, 1, 64); if (softly) step = std::max(step, (double)std::fabs(L[0] - was)); else plain = std::max(plain, (double)std::fabs(L[0])); run(*d, 1440); if (softly) late = std::max(late, (double)run(*d, 480)); }
          check(step < .01 && late == 0 && plain == 0, "FL's Stop ends a ringing sound without a click, and 30 ms later all is silent"); }
        // while a host renders a file, there is time to wait for the window, however long it is stopped in the middle of a look
        { auto d = fresh(); Sound s; s.model = Sine; s.tune = 220; s.decay = 12; s.vary = 0; put(*d, 1, s); d->tap(1, .9f); run(*d, 4800); int gaps[2] = {}; for (int mode = 0; mode < 2; ++mode) { d->offline = mode == 1; for (int b = 0; b < 10; ++b) { std::atomic<bool> looks{false}; std::thread window([&] { std::lock_guard<std::mutex> g(d->edit); looks = true; std::this_thread::sleep_for(std::chrono::milliseconds(5)); }); while (!looks) std::this_thread::yield(); d->render(o, 1, 64); bool any = false; for (int i = 0; i < 64; ++i) any |= L[i] != 0; gaps[mode] += !any; window.join(); } }
          std::snprintf(say, sizeof say, "a file that a host renders has no gap, even if the window is slow (%d gaps in 10 looks of 5 ms, %d while it plays)", gaps[1], gaps[0]); check(gaps[1] == 0, say); }
    }
    { // another kit comes in while the last one rings (1.0.15): what rings goes on as if nothing had happened, until the new kit is struck. Through the new kit's settings it came out up to 11 dB louder
        engine::FlushDenormals quick; char say[160]; float L[256], R[256]; float* o[2] = {L, R}; int differ = 0, stay = 0, silent = 0;
        for (int k = 0; k < kNumFactoryKits; ++k) { std::vector<float> heard[2]; for (int change = 0; change < 2; ++change) {
            auto d = std::make_unique<Drums>(); d->setSampleRate(48000); switchKit(*d, factoryKit(k)); d->set(kFxParam, k % 4 / 3.f); for (int p = 0; p < 16; ++p) d->tap(p, .9f); for (int b = 0; b < 30; ++b) d->render(o, 1, 256);
            if (change) { Kit in = factoryKit((k + 7) % kNumFactoryKits); for (Sound& l : in.pad[31].layer) l.on = 0; in.pad[31].fx.mute = 0; switchKit(*d, in); }
            for (int b = 0; b < 60; ++b) { d->render(o, 1, 256); heard[change].insert(heard[change].end(), L, L + 256); heard[change].insert(heard[change].end(), R, R + 256); }
            if (change) { silent += !d->activeVoices(); d->tap(31, .5f); for (int b = 0; b < 12; ++b) d->render(o, 1, 256); stay += d->activeVoices(); } } // an empty pad of the new kit: a hit, and nothing of its own to hear
            differ += heard[0] != heard[1]; }
        std::snprintf(say, sizeof say, "another kit leaves what still rings as it was (%d of 23 kits differ, %d had fallen silent)", differ, silent); check(differ == 0 && silent < 5, say);
        std::snprintf(say, sizeof say, "and with the new kit's first hit the last one leaves (%d voices stay)", stay); check(stay == 0, say);
    }
    { // what was hit while no audio ran (1.0.15): the app without an output, a host that stands still. It came all at once when the audio started, up to 64 hits
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); d->kit = factoryKit(0); run(*d, sr / 4); for (int i = 0; i < 40; ++i) d->tap(i % 16, 1); std::this_thread::sleep_for(std::chrono::milliseconds(1200)); const float old = run(*d, sr / 2);
        d->tap(0, 1); std::this_thread::sleep_for(std::chrono::milliseconds(250)); const float fresh = run(*d, sr / 4); check(old == 0 && fresh > .1f, "hits that waited a second for the audio are not played any more, one that waited a moment is");
        run(*d, sr); d->offline = true; d->tap(0, 1); std::this_thread::sleep_for(std::chrono::milliseconds(1100)); const float file = run(*d, sr / 4); check(file > .1f, "while a host renders a file, slowly, a note that waited is played");
    }
    { // Humanize or Ghost notes moves while a groove plays (1.0.15): every hit comes, and comes once. Until then a hit on the first sample of a block was left out, at many a tempo the first beat of every bar, and one that crossed the playhead was lost or came twice
        char say[260]; float L[128], R[128]; float* o[2] = {L, R}; const int turns = 3; int hits = 0, lost = 0, twice = 0, most = 0; std::string who;
        for (int number : {0, 16, 80, 192, 336}) for (int knob : {(int)THumanize, (int)TGhosts}) for (int way = 0; way < 3; ++way) { // ways: a song turns it slowly, a hand types a value now and then, the same at half the groove's speed
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr); switchKit(*d, factoryKit(number / 16)); int least[kPads], highest[kPads] = {}, struck[kPads] = {}; std::fill(least, least + kPads, 999);
            { std::lock_guard<std::mutex> g(d->edit); for (Pad& p : d->kit.pad) for (Sound& s : p.layer) s.on = 0; /* only the clock matters here */ if (way == 2) d->gSpeed = 0;
              for (int i = 0; i <= 20; ++i) { d->kit.touch[knob] = i / 20.f; d->setGroove(number); int n[kPads] = {}; for (int h = 0; h < d->groove.count; ++h) ++n[d->groove.hit[h].pad]; for (int k = 0; k < kPads; ++k) { least[k] = std::min(least[k], n[k]); highest[k] = std::max(highest[k], n[k]); } }
              d->kit.touch[knob] = .5f; d->setGroove(number); }
            d->setTempo(125); d->follow = false; d->grooveOn = true; const int lap = d->groove.steps * 45; // 45 blocks of 128 samples a sixteenth, so every beat falls on the first sample of one
            for (int b = 0; b < lap * turns; ++b) { d->kit.touch[knob] = way == 1 ? (b / 97 * 37 % 101) / 100.f : .5f + .5f * (float)std::sin(b * 6.2832 / (lap * 2.5)); d->render(o, 1, 128); for (int w = 0; w < 2; ++w) for (uint32_t now = d->hit[w].exchange(0), i = 0; now; now >>= 1, ++i) struck[w * 32 + i] += now & 1; }
            for (int k = 0; k < kPads; ++k) if (highest[k] > 0 && least[k] == highest[k]) { const int more = struck[k] - turns * highest[k]; hits += turns * highest[k]; lost += std::max(0, -more); twice += std::max(0, more); if (more && who.empty()) who = std::string(", first ") + d->groove.name + ", " + d->kit.pad[k].name; } }
        for (int number : {48, 80, 192}) for (int when = 1; when < 32; when += 3) { // the ghost notes come back in the middle of a lap: those whose time has gone by stay out
            auto d = std::make_unique<Drums>(); d->setSampleRate(sr); switchKit(*d, factoryKit(number / 16)); { std::lock_guard<std::mutex> g(d->edit); d->kit.touch[TGhosts] = 0; d->setGroove(number); } d->setTempo(125); d->follow = false; d->grooveOn = true;
            for (int b = 0; b < when * 45 + 20; ++b) d->render(o, 1, 128); const uint32_t before = d->played; d->kit.touch[TGhosts] = 1; d->render(o, 1, 128); most = std::max(most, (int)(d->played - before)); }
        std::snprintf(say, sizeof say, "Humanize and Ghost notes move under a playing groove: each of %d hits comes once (%d lost, %d twice%s), and ghost notes that come back don't come all at once (%d in one block)", hits, lost, twice, who.c_str(), most); check(hits > 5000 && lost == 0 && twice == 0 && most <= 2, say);
    }
    { // what no other check had ever reached, found by counting the lines that run (1.0.15)
        const engine::FlushDenormals quick; char say[240];
        auto fresh = [&](int state) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(0); d->kit.applyFx(state); } return d; };
        auto put = [&](Drums& d, int at, const Sound& s) { std::lock_guard<std::mutex> g(d.edit); Pad& p = d.kit.pad[at]; const float note = p.fx.note; p = Pad{}; p.fx.note = note; for (Sound& l : p.layer) l.on = 0; p.layer[0] = s; p.layer[0].on = 1; };
        { bool fine = true, back = true; unsigned caught = 0; for (int state : {0, 3}) for (int m = 0; m < kNumMaster; ++m) { auto d = fresh(state); d->tap(0, 1); run(*d, 4800, &fine); const float was = d->kit.master[m]; d->kit.master[m] = NAN; d->tap(0, 1); run(*d, 4800, &fine); caught += d->mended > 0; d->kit.master[m] = was; run(*d, 512, &fine); d->tap(0, 1); back &= run(*d, 4800, &fine) > .1f; }
          std::snprintf(say, sizeof say, "should the mix itself ever break (%u of its %d knobs can do it here), nothing broken leaves, and the next hit plays", caught, 2 * kNumMaster); check(fine && back && caught >= 4, say); }
        { auto d = fresh(0); d->kit.master[MVolume] = -60; d->tap(0, 1); const float off = run(*d, 9600); d->kit.master[MVolume] = -50; d->tap(0, 1); const float low = run(*d, 9600); check(off == 0 && low > 5e-4f && low < 5e-3f, "Volume at its bottom is off, and just over it isn't"); }
        { auto d = fresh(0); for (int i = 0; i < 20; ++i) put(*d, i, hitSound(i % kHitCount)); d->makeReady(); for (int i = 0; i < 20; ++i) d->tap(i, 1); bool fine = true; const float loud = run(*d, sr / 2, &fine); const int ring = d->activeVoices(); run(*d, sr * 10, &fine);
          std::snprintf(say, sizeof say, "twenty cinematic hits at one moment, more than there are engines for: %d ring on, and all end", ring); check(fine && loud > .3f && loud <= .8915f && d->played == 20 && ring > 0 && ring <= 12 && d->activeVoices() == 0, say); }
        { float left[2]; for (int let = 0; let < 2; ++let) { auto d = fresh(0); Sound s; s.model = Membrane; s.body = s.snap = s.vary = 0; s.noise = 1; s.noiseMode = NoiseBrush; s.noiseDecay = s.decay = 1.5f; s.attack = .05f; put(*d, 5, s); const int n = (int)d->kit.pad[5].fx.note; d->tapNote(n, .8f); run(*d, 9600); if (let) d->releaseNote(n); run(*d, 4800); left[let] = run(*d, 4800); }
          check(left[0] > .3f && left[1] < .003f, "a brush of an older project leaves the head when its note ends"); }
    }
    { // a note's end ends the hit it began (1.0.15). Until then the first of two notes that overlap on one pad cut the second one short as well
        auto fresh = [](bool ends) { auto d = std::make_unique<Drums>(); d->setSampleRate(sr); std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(20); d->ends = ends; for (Pad& p : d->kit.pad) for (Sound& s : p.layer) s.vary = 0; return d; };
        const Kit kit = factoryKit(20); int crash = 0; while (std::strcmp(kit.pad[crash].name, "Crash")) ++crash; const int note = (int)kit.pad[crash].fx.note;
        auto level = [](Drums& d, double from, double to) { run(d, (int)(from * sr)); double e = 1e-12; float L[64], R[64]; float* o[2] = {L, R}; for (int at = 0; at < (to - from) * sr; at += 64) { d.render(o, 1, 64); for (int i = 0; i < 64; ++i) e += L[i] * L[i] + R[i] * R[i]; } return 10 * std::log10(e); };
        auto second = [&](bool lapped, bool ends, bool numbered) { // how loud a crash that is held rings, 1 to 2 s after it was struck; lapped: a note before it on the same pad ends .2 s after it began
            auto d = fresh(ends); for (int i = 0; i < 6; ++i) { d->tap(0, .01f); run(*d, 2000); } uint32_t one = 0; if (lapped) one = d->tapNote(note, .3f); run(*d, sr / 2); d->tapNote(note, .9f); run(*d, sr / 5);
            if (lapped) { if (numbered) d->releaseNote(note, one); else d->releaseNote(note); } return level(*d, .8, 1.8); };
        const double alone = second(false, true, true), now = second(true, true, true), all = second(true, true, false), before = second(true, false, true), then = second(true, false, false); std::printf("      A crash under a note, 1 to 2 s on: %.1f dB alone, %.1f when the note before it has ended, %.1f in an older project\n", alone, now, before);
        check(std::fabs(now - alone) < 1, "the end of a note leaves the next hit of the same pad alone"); check(all < alone - 6, "a key that is let go ends every hit it holds"); check(before == then && before < alone - 6, "an older project plays such notes as it did");
        auto first = [&](bool ends, bool letGo) { auto d = fresh(ends); const uint32_t hit = d->tapNote(note, .9f); run(*d, sr / 5); if (letGo) d->releaseNote(note, hit); return level(*d, .8, 1.8); }; // the very first hit of all
        check(first(true, true) < first(true, false) - 6, "the very first hit ends with its note too"); check(first(false, true) == first(false, false), "and rings on in an older project, as it did");
        { auto d = fresh(true); run(*d, 2000); bool none = true; for (int key : {note + 128, note - 128, note + 256, -1, 131}) { d->tapNote(key, 1); none &= run(*d, 2000) == 0; } d->tapNote(note, .9f); run(*d, 2000); for (int key : {note + 128, note - 128}) d->releaseNote(key); check(none && level(*d, .8, 1.8) > alone - 1, "a key that no pad can have strikes none and ends none"); }
        auto d = fresh(true), o = fresh(true); const auto st = saveState(*d); const bool keeps = loadState(*o, st.data(), st.size()) && o->ends, older = loadState(*o, st.data(), st.size() - kEndChunk) && !o->ends && o->places, stays = !loadState(*d, st.data(), 3) && d->ends;
        const auto st2 = saveState(*o); check(keeps && older && stays && loadState(*d, st2.data(), st2.size()) && !d->ends && d->places, "a project remembers which of the two it is");
    }
    { // an FX state from two threads at once (1.0.15): a VST3 host sends a change of its list to process and to the controller. The second one wrote the old state's effects into the new state
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); d->kit = factoryKit(11); float own[kFxStates][kNumMaster], to = 0; for (int s = 0; s < kFxStates; ++s) { d->set(kFxParam, toNorm(kFxField, (float)s)); std::memcpy(own[s], d->kit.master, sizeof own[s]); }
        std::atomic<int> go{0}, done{0}; std::thread host([&] { for (int seen = 1; seen <= 20000; ++seen) { while (go < seen) std::this_thread::yield(); for (volatile int i = 0; i < seen % 40; ++i) {} d->set(kFxParam, to); done = seen; } });
        int broken = 0; for (int i = 1; i <= 20000; ++i) { const int s = (i * 7 + i / 3) % kFxStates; to = toNorm(kFxField, (float)s); go = i; for (volatile int k = 0; k < i / 40 % 60; ++k) {} d->set(kFxParam, to); while (done < i) std::this_thread::yield(); broken += std::memcmp(d->kit.master, own[s], sizeof own[s]) != 0; }
        host.join(); check(!broken, "an FX state that two threads bring in at once leaves every state its own effects");
    }
    { // another sample rate while NiilBongo is open (1.0.15): another audio device, or an export at another rate. A pad's EQ and the room's tone stayed as they were worked out for the old one, up to 4.6 dB off
        const engine::FlushDenormals quick; float L[512], R[512]; float* o[2] = {L, R};
        for (int room : {0, 1, 2}) { bool same = true; for (const auto& [before, now] : {std::pair<int, int>{44100, 48000}, {48000, 96000}, {96000, 44100}}) {
            auto after = [&, now = now](int rate) { auto d = std::make_unique<Drums>(); d->setSampleRate(rate); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(11); d->kit.room = room; d->kit.applyFx(3); }
                std::vector<int> pads; for (int i = 0; i < kPads && pads.size() < 5; ++i) { bool old = d->kit.pad[i].empty(); for (const Sound& l : d->kit.pad[i].layer) old |= l.on > .5f && (int)l.model == Cymbal; /* its dice go on from hit to hit */ if (!old) pads.push_back(i); }
                for (int i : pads) { PadFx& f = d->kit.pad[i].fx; f.eqLow = 6; f.eqMid = -8; f.eqHigh = 5; f.filter = FilterHigh; f.cutoff = 200; f.punch = .4f; f.reverb = .5f; f.delay = .4f; }
                std::vector<float> heard; auto play = [&](bool keep) { for (int i : pads) { d->tap(i, .8f); for (int b = 0; b < 16; ++b) { d->render(o, 1, 512); if (keep) { heard.insert(heard.end(), L, L + 512); heard.insert(heard.end(), R, R + 512); } } } }; play(false); d->setSampleRate(now); play(true); return heard; };
            same &= after(before) == after(now); }
          char say[160]; std::snprintf(say, sizeof say, "after a change of the sample rate a kit sounds as if it had never known another one (%s)", room == 0 ? "the reverb of before 1.0.13" : room == 1 ? "the room" : "the hall"); check(same, say); }
    }
    { // the same sound at every sample rate (1.0.15). At a high one white noise holds less in every hertz, what it sets ringing adds up more of it, and partials that nobody hears took their share
      // from the others: at 96 kHz snares, claps and shakers were 3 dB too soft, a tom's shell was 9 dB too loud, a rim shot at full AGGRO lost up to 3 dB, and a big drum turned to its note gained 4; at 192 kHz twice as much
        const engine::FlushDenormals quick; auto sound = [](int model, float tune, float decay, auto more) { Sound l; l.model = (float)model; l.tune = tune; l.decay = decay; l.vary = 0; l.snap = 0; l.pitch = 0; l.on = 1; more(l); return l; };
        auto noise = [&](int kind, float tone) { return sound(Sine, 100, .1f, [&](Sound& l) { l.body = 0; l.noise = 1; l.noiseMode = (float)kind; l.tone = tone; l.noiseDecay = .2f; l.decay = kind == NoiseBrush || kind == NoiseSweep ? .15f : .1f; l.noiseRes = .3f; }); };
        struct Kind { const char* name; Sound l; float character = 0; }; const Kind all[] = {{"low noise", noise(NoiseLow, .7f)}, {"a band", noise(NoiseBand, .6f)}, {"high noise", noise(NoiseHigh, .7f)}, {"a clap", noise(NoiseClap, .5f)}, {"a brush", noise(NoiseBrush, .6f)}, {"a sweep", noise(NoiseSweep, .6f)}, {"beads", noise(NoiseBeads, .7f)},
            {"a click", sound(Sine, 100, .1f, [](Sound& l) { l.body = 0; l.snap = .1f; l.tone = 0; })}, {"a tom's shell", sound(Tom, 90, .05f, [](Sound& l) { l.chr = 1; l.snap = .1f; l.tone = 1; })}, {"a tom's snare", sound(Tom, 22, .05f, [](Sound& l) { l.chr = 0; l.snap = .1f; l.tone = 1; })},
            {"a tube", sound(Tube, 400, .3f, [](Sound& l) { l.chr = 1; })}, {"a string", sound(String, 330, 1, [](Sound& l) { l.tone = .5f; l.snap = .5f; l.chr = .3f; })}, {"a hand", sound(Hand, 250, .1f, [](Sound& l) { l.snap = 1; l.tone = .8f; l.chr = .5f; l.spread = .9f; l.noise = 0; })},
            {"a rim shot", sound(Bar, 1700, .1f, [](Sound& l) { l.tone = 1; l.snap = 1; l.chr = .8f; l.spread = .3f; })}, {"a driven snare", sound(Sine, 190, .15f, [](Sound& l) { l.noise = 1; l.noiseMode = NoiseHigh; l.tone = .6f; l.noiseDecay = .2f; l.drive = 1; })}, {"a cymbal's stick", sound(Bronze, 1000, 1, [](Sound& l) { l.pitch = 22; l.noiseMode = 0; l.snap = 1; l.body = .01f; l.noise = .5f; l.chr = .5f; l.spread = 0; l.tone = .5f; l.decay = .02f; })},
            {"a high tube, driven", sound(Tube, 3000, .2f, [](Sound& l) { l.chr = .2f; l.spread = 1; l.drive = .4f; })}, {"a high block", sound(Block, 7000, .1f, [](Sound& l) { l.chr = .7f; l.snap = 1; l.tone = 1; })},
            {"a big drum turned to its note", sound(Membrane, 40, .6f, [](Sound& l) { l.chr = 1; l.snap = .8f; l.tone = .7f; l.spread = 1; }), -1}, {"a snare turned to its note", sound(Membrane, 220, .02f, [](Sound& l) { l.noise = 1; l.noiseMode = NoiseBand; l.tone = .5f; l.noiseDecay = .3f; }), -1},
            {"a drum machine's snare turned to its note", sound(Sine, 250, .1f, [](Sound& l) { l.noise = 1; l.noiseMode = NoiseHigh; l.tone = .5f; l.noiseDecay = .3f; l.body = .3f; }), -1}, {"a hand turned to its note", sound(Hand, 250, .1f, [](Sound& l) { l.snap = 1; l.tone = .8f; l.chr = .5f; l.spread = .9f; }), -1},
            {"a bell turned to noise", sound(Bell, 400, .6f, [](Sound& l) { l.chr = .8f; l.snap = .5f; l.tone = .6f; }), 1},
            {"a wire brush that stays on the head", sound(Membrane, 199, .6f, [](Sound& l) { l.noise = 1; l.noiseMode = NoiseStir; l.tone = .6f; l.body = .6f; l.spread = 1; l.attack = .03f; l.noiseDecay = .09f; })}, {"a wire brush's tap", sound(Membrane, 199, .6f, [](Sound& l) { l.noise = .1f; l.noiseMode = NoiseWires; l.tone = .5f; l.body = .6f; l.spread = .3f; l.attack = .008f; l.noiseDecay = .3f; })}};
        auto played = [](const Kind& kind, int rate, bool even, int hits) { std::vector<float> x; float a[256], b[256], c[256], e[256]; float* o[4] = {a, b, c, e}; auto d = std::make_unique<Drums>(); d->setSampleRate(rate); { std::lock_guard<std::mutex> g(d->edit); Kit k; k.even = even; k.applyFx(0); Pad& p = k.pad[0]; p.layer[0] = kind.l; p.fx.output = 1; p.fx.character = kind.character; d->kit = k; }
            while (hits--) { d->tap(0, .95f); for (int n = 0; n < rate / 256 / 3; ++n) { d->render(o, 2, 256); x.insert(x.end(), c, c + 256); } } return x; };
        using Ear = std::array<float, 8>; auto hear = [&](const Kind& kind, int rate, bool even) { // the level of 24 hits in eight octaves, 62 Hz to 16 kHz
            const std::vector<float> x = played(kind, rate, even, 24); const int n = rate / 1000 * 4096 / 48; const Fft fft(n); std::vector<float> re(n), im(n); Ear sum{};
            for (size_t at = 0; at + n <= x.size(); at += n / 2) { for (int i = 0; i < n; ++i) re[i] = x[at + i] * (.5f - .5f * std::cos(kTau * i / n)), im[i] = 0; fft.inverse(re.data(), im.data()); for (int b = 1; b < n / 2; ++b) { const int q = (int)std::floor(std::log2(b * 48000.f / 4096 / 62.5f)); if (q >= 0 && q < 8) sum[q] += re[b] * re[b] + im[b] * im[b]; } }
            for (float& v : sum) v = 10 * std::log10(v / n / n + 1e-12f); return sum; };
        auto apart = [](const Ear& x, const Ear& y, int most = 8) { const float top = *std::max_element(y.begin(), y.end()); float worst = 0; for (int q = 0; q < most; ++q) { const float d = (x[q] - y[q]) * (q == 7 ? .6f : 1.f); if (y[q] > top - 15 && std::fabs(d) > std::fabs(worst)) worst = d; } return worst; }; // where it differs most, of the octaves that count; the last one, where every filter loses its highs at 48 kHz, counts for less
        float worst = 0; const char* which = ""; bool same = true, kept = true; std::string told; for (const Kind& kind : all) { const Ear at48 = hear(kind, 48000, true);
            for (int rate : {24000, 96000, 192000}) { const float x = apart(hear(kind, rate, true), at48, rate < 48000 ? 6 : 8); if (std::fabs(x) > std::fabs(worst)) worst = x, which = kind.name; }
            for (int rate : {44100, 48000}) same &= played(kind, rate, true, 4) == played(kind, rate, false, 4); }
        { const float hiss = apart(hear(all[2], 96000, false), hear(all[2], 48000, false)), shell = apart(hear(all[8], 96000, false), hear(all[8], 48000, false)); kept = std::fabs(hiss + 3) < 1 && std::fabs(shell - 9) < 1.5f; told = std::to_string(hiss) + " and " + std::to_string(shell); }
        char say[200]; std::snprintf(say, sizeof say, "every kind of sound is the same at 24, 96 and 192 kHz as at 48, octave by octave (the furthest is %s, %+.1f dB)", which, worst); check(std::fabs(worst) < 2, say); check(same, "and at 44.1 and 48 kHz nothing has changed");
        Kit now = factoryKit(5), before = now, a, b, c; before.even = false; auto bytes = [](const Kit& k) { return saveKitAll(k); }; const auto x = bytes(now), y = bytes(before); const bool file = loadKitAll(a, x.data(), x.size()) && a.even && loadKitAll(b, y.data(), y.size()) && !b.even && b.room == 1 && kitFromText(kitToText(now), c) && c.even;
        auto d = std::make_unique<Drums>(), e = std::make_unique<Drums>(); d->bringIn(before); auto project = saveState(*d); const bool one = loadState(*e, project.data(), project.size()) && !e->kit.even; d->bringIn(now); project = saveState(*d); const bool two = loadState(*e, project.data(), project.size()) && e->kit.even;
        std::snprintf(say, sizeof say, "a kit from before keeps the sound it had at 96 kHz (its noise and a tom's shell %s dB from 48 kHz), in a file and in a project", told.c_str()); check(kept && file && one && two, say);
    }
    { // a voice forgets what it has played before (1.0.15). Every model with every noise, in two engines whose dice stand alike: in one the voices have played other sounds before it, tuned up and down, in the other plain ones.
      // The wire brush kept the rate that the sound before it had been tuned for, and after hats tuned up it was an octave too bright
        const engine::FlushDenormals quick; std::unique_ptr<Drums> d[2]; float buf[2][4][256]; float* o[2][4]; for (int e = 0; e < 2; ++e) for (int c = 0; c < 4; ++c) o[e][c] = buf[e][c];
        for (int e = 0; e < 2; ++e) { d[e] = std::make_unique<Drums>(); d[e]->setSampleRate(48000); Kit k; k.even = true; k.applyFx(0); k.pad[0].fx.output = 1;
            for (int i = 1; i <= 4; ++i) { Pad& p = k.pad[i]; Sound& l = p.layer[0]; l = Sound(); l.on = 1; if (!e) continue; /* the plain ones */ p.fx.group = (float)i; k.tuning[i - 1] = i % 2 ? 12.f : -12.f; l.noise = .5f; l.drive = .3f; l.attack = .001f;
                l.model = (float)(i == 1 ? Tom : i == 2 ? Bronze : i == 3 ? String : Hand); l.pitch = i == 2 ? 22.f : 12.f; l.noiseMode = (float)(i == 1 ? NoiseSweep : i == 2 ? 0 : i == 3 ? NoiseBeads : NoiseClap); p.fx.character = i == 4 ? -1.f : 0.f; }
            std::lock_guard<std::mutex> g(d[e]->edit); d[e]->kit = k; }
        int sounds = 0, other = 0; std::string which; for (int model = 0; model < Hit; ++model) for (int kind = 0; kind < kNumNoiseModes; ++kind) { if (model == Cymbal || (model == Bronze && kind)) continue; // the old cymbal's dice go on from hit to hit
            for (auto& q : d) { std::lock_guard<std::mutex> g(q->edit); Sound& l = q->kit.pad[0].layer[0]; l = Sound(); l.on = 1; l.model = (float)model; l.noiseMode = (float)kind; l.noise = .7f; l.pitch = model == Bronze ? 5.f : 4.f; l.drive = kind % 2 ? .4f : 0.f; }
            bool same = true; for (int e = 0; e < 2; ++e) { for (int v = 0; v < kVoices; ++v) d[e]->tap(1 + v % 4, .7f); d[e]->render(o[e], 2, 256); d[e]->flush(false); for (int b = 0; b < 4; ++b) d[e]->render(o[e], 2, 256); d[e]->tap(0, .8f); }
            for (int b = 0; b < 60; ++b) { for (int e = 0; e < 2; ++e) d[e]->render(o[e], 2, 256); for (int c = 2; c < 4; ++c) same &= !std::memcmp(buf[0][c], buf[1][c], sizeof buf[0][c]); }
            ++sounds; if (!same) { ++other; which = " model " + std::to_string(model) + " with noise " + std::to_string(kind); } }
        char say[200]; std::snprintf(say, sizeof say, "a voice forgets what it played before: %d sounds, %d of them other after other sounds%s", sounds, other, which.c_str()); check(!other && sounds > 100, say);
    }
    { // several NiilBongos in one project: a host renders them at the same time, each in a thread of its own. Each must sound as it does alone
        auto plays = [](int seed) { engine::FlushDenormals quick; std::mt19937 g(seed); auto pick = [&](int n) { return (int)(g() % (unsigned)n); }; auto d = std::make_unique<Drums>(); d->setSampleRate(48000); switchKit(*d, factoryKit(seed * 5 % kNumFactoryKits));
            { std::lock_guard<std::mutex> l(d->edit); d->setGroove(seed * 5 % kNumFactoryKits * 16 + seed); } d->setTempo(d->groove.bpm); d->follow = false; d->grooveOn = true; float L[256], R[256]; float* o[2] = {L, R}; uint64_t h = 1469598103934665603ull;
            for (int b = 0; b < 400; ++b) { if (!pick(6)) d->tap(pick(kPads), .3f + .1f * pick(8)); if (!pick(30)) d->set(pick(kFxParam), pick(1001) / 1000.f); if (b == 200) switchKit(*d, factoryKit(pick(kNumFactoryKits)));
                const int n = 1 + pick(256); d->render(o, 1, n); for (int i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { uint32_t bits; std::memcpy(&bits, &x, 4); h = (h ^ bits) * 1099511628211ull; } }
            return h; };
        uint64_t together[6], alone[6]; { std::vector<std::thread> t; for (int i = 0; i < 6; ++i) t.emplace_back([&, i] { together[i] = plays(i); }); for (auto& x : t) x.join(); }
        bool same = true; for (int i = 0; i < 6; ++i) { alone[i] = plays(i); same &= alone[i] == together[i]; } check(same && alone[0] != alone[1], "six NiilBongos that play at the same time sound as each does alone");
    }
    { // 1.1.0: the hall of the cinematic kits (Hall.h)
        engine::FlushDenormals quick; struct Answer { std::vector<float> l, r; int rate; };
        auto answer = [](float size, float decay, float tone, double seconds, int rate = 48000) { // what comes back after one click
            Answer a{std::vector<float>((size_t)(seconds * rate) / 64 * 64), {}, rate}; a.r = a.l; a.l[0] = a.r[0] = 1; auto h = std::make_unique<Hall>(); h->prepare((float)rate); for (size_t at = 0; at < a.l.size(); at += 64) h->process(&a.l[at], &a.r[at], 64, size, decay, tone); return a; };
        auto fades = [](const Answer& a, float hz) { // the time a band takes to fade by 60 dB, from its first 20
            const engine::EqBand b = engine::EqBand::make(engine::EqBand::Bell, hz, 0, 4, (float)a.rate); std::vector<double> e(a.l.size()); double z[3][2] = {}, sum = 0; for (size_t i = 0; i < e.size(); ++i) { double x = a.l[i]; for (auto& q : z) { const double v3 = x - q[1], v1 = b.a1 * q[0] + b.a2 * v3, v2 = q[1] + b.a2 * q[0] + b.a3 * v3; q[0] = 2 * v1 - q[0]; q[1] = 2 * v2 - q[1]; x = b.k * v1; } e[i] = x * x; }
            for (size_t i = e.size(); i--;) e[i] = sum += e[i]; size_t from = 0, to = 0; while (e[from] > sum * std::pow(10, -.5)) ++from; to = from; while (e[to] > sum * std::pow(10, -2.5)) ++to; return 3 * (to - from) / (double)a.rate; };
        auto energy = [](const std::vector<float>& x) { double e = 0; for (float v : x) e += (double)v * v; return e; };
        bool knob = true, alone = true; double shortest = 9, longest = 0; for (float size : {0.f, .75f, 1.f}) { for (float t : {2.f, 5.f, 9.f}) { const double got = fades(answer(size, t, .5f, t * 1.5), 700) / t; shortest = std::min(shortest, got); longest = std::max(longest, got); }
            const Answer a = answer(size, 5, .5f, .2); int first = 0; while (std::fabs(a.l[first]) < 1e-5f && std::fabs(a.r[first]) < 1e-5f) ++first; alone &= std::fabs(first / 48. - (25 + 45 * size)) < 2; }
        knob = shortest > .8 && longest < 1.1; std::printf("      The hall fades in %.2f to %.2f of its Decay\n", shortest, longest); check(knob, "the hall rings as long as its Decay says, whatever its size"); check(alone, "a strike stands alone for 25 ms in the smallest hall and 70 in the largest");
        const Answer a = answer(.75f, 5, .5f, 4); const double all = energy(a.l) + energy(a.r); check(fades(a, 6000) < .5 * fades(a, 700), "its highs fade first: it is dark");
        { int over = 0; double e = 0; const int from = 9600, n = 960; for (int i = from; i < from + n; ++i) e += a.l[i] * a.l[i] / n; for (int i = from; i < from + n; ++i) over += a.l[i] * a.l[i] > e; check(over > .85 * .3173 * n, "a fifth of a second after a click its tail is as dense as noise"); }
        { double one = 0; for (size_t i = 0; i < a.l.size(); ++i) one += .5 * (a.l[i] + a.r[i]) * (a.l[i] + a.r[i]); check(std::fabs(10 * std::log10(energy(a.l) / energy(a.r))) < 1 && one / all > .4, "it is as loud on the left as on the right, and one speaker keeps it"); }
        { const Fft fft(65536); std::vector<double> p(32768, 0.); for (const auto* x : {&a.l, &a.r}) { std::vector<float> re(65536), im(65536, 0.f); for (int i = 0; i < 65536; ++i) re[i] = (*x)[24000 + i] * (.5f - .5f * std::cos(kTau * i / 65536)); fft.inverse(re.data(), im.data()); for (int b = 0; b < 32768; ++b) p[b] += (double)re[b] * re[b] + (double)im[b] * im[b]; }
            auto band = [&](double hz, double w) { double e = 0; const int lo = (int)(hz / w * 65536 / 48000), hi = (int)(hz * w * 65536 / 48000); for (int b = lo; b <= hi; ++b) e += p[b] / (hi - lo + 1); return e; };
            double tone = 0; for (double hz = 250; hz < 4000; hz *= std::pow(2, 1 / 24.)) tone = std::max(tone, 10 * std::log10(band(hz, std::pow(2, 1 / 48.)) / band(hz, std::pow(2, .25)))); check(tone < 3.5, "no tone rings in its tail"); check(10 * std::log10(band(45, 1.3) / band(500, 1.3)) < -40, "the sub stays out of it"); }
        { auto h = std::make_unique<Hall>(); h->prepare(48000); uint32_t s = 1; double early = 0, late = 0; bool fine = true; for (int at = 0; at < 48000 * 6; at += 64) { float L[64], R[64]; for (int i = 0; i < 64; ++i) { s = s * 1664525u + 1013904223u; L[i] = R[i] = at < 48000 ? (int32_t)s / 2147483648.f : 0; } h->process(L, R, 64, 1, 10, 1); for (float x : L) { fine &= std::isfinite(x) != 0; (at < 48000 * 3 ? early : late) += at < 48000 ? 0 : x * x; } } check(fine && late < early, "the longest and brightest hall dies away"); }
        { auto h = std::make_unique<Hall>(); h->prepare(48000); double still = 0, moving = 0, l1 = 0, l2 = 0; for (int at = 0; at < 48000 * 6; at += 64) { float L[64], R[64]; for (int i = 0; i < 64; ++i) L[i] = R[i] = .3f * std::sin(kTau * 400 * (at + i) / 48000.); h->process(L, R, 64, at < 48000 * 3 ? .2f : 1, 3, .5f); for (float x : L) { const double c = std::fabs(x - 2 * l1 + l2); l2 = l1; l1 = x; if (at > 48000 * 2) { double& m = at < 48000 * 3 ? still : moving; m = std::max(m, c); } } } std::printf("      A new Size: %.1f times the bend of a steady tone\n", moving / still); check(moving < 3 * still, "a new Size while it rings makes no click"); }
        bool same = true; for (int rate : {44100, 96000, 192000}) { const Answer b = answer(.75f, 5, .5f, 4, rate); same &= std::fabs(fades(b, 700) / fades(a, 700) - 1) < .1 && std::fabs(fades(b, 4000) / fades(a, 4000) - 1) < .1; } check(same, "it fades the same at 44.1, 96 and 192 kHz");
        // in the synth: Kit::room 2. A project and a kit file keep it, one from before keeps its own room, and Dry ends it
        auto d = std::make_unique<Drums>(), kept = std::make_unique<Drums>(); d->setSampleRate(48000); kept->setSampleRate(48000); { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(11); d->kit.room = 2; d->kit.applyFx(3, false); } d->makeReady(); const auto st = saveState(*d), file = saveKitAll(d->kit); Kit back;
        check(loadState(*kept, st.data(), st.size()) && kept->kit.room == 2 && loadKitAll(back, file.data(), file.size()) && back.room == 2 && kitFromText(kitToText(d->kit), back) && back.room == 2 && factoryKit(11).room == 1, "a project, a kit file and a shared kit keep the hall, and a factory kit its own room");
        auto plays = [&](double seconds) { double e = 0; float L[64], R[64]; float* o[2] = {L, R}; for (int at = 0; at < seconds * 48000; at += 64) { d->render(o, 1, 64); for (float x : L) e += x * x; } return e; };
        d->tap(1, 1); plays(1.2); const double tail = plays(.2); { std::lock_guard<std::mutex> g(d->edit); d->kit.applyFx(0); } plays(1); { std::lock_guard<std::mutex> g(d->edit); d->kit.applyFx(3); } check(tail > 1e-5 && plays(1) < tail * 1e-4, "a pad rings in the hall, and Dry ends it for good");
    }
    { // 1.0.15: the room and the hall at the low sample rates of a Bluetooth headset. At 8 kHz both were silent: what stands for the air took everything
        engine::FlushDenormals quick; char say[200]; const char* names[2] = {"room", "hall"};
        auto tail = [](auto& room, int rate) { // how loud a click comes back around 700 Hz, .3 to 1 second later, in dB. The click holds the same at every rate
            const engine::EqBand b = engine::EqBand::make(engine::EqBand::Bell, 700, 0, 4, (float)rate); double z[3][2] = {}, e = 0; room.prepare((float)rate);
            for (int at = 0; at < rate; at += 64) { float L[64] = {}, R[64] = {}; if (!at) L[0] = R[0] = rate / 48000.f; room.process(L, R, 64, .75f, 3, .5f);
                for (int i = 0; i < 64; ++i) { double x = L[i]; for (auto& q : z) { const double v3 = x - q[1], v1 = b.a1 * q[0] + b.a2 * v3, v2 = q[1] + b.a2 * q[0] + b.a3 * v3; q[0] = 2 * v1 - q[0]; q[1] = 2 * v2 - q[1]; x = b.k * v1; } if (at + i > .3 * rate) e += x * x / rate; } }
            return 10 * std::log10(e + 1e-30); };
        double most = 0; int kind = 0, where = 0; auto one = [&](auto& room, int which) { const double as = tail(room, 48000); for (int rate : {8000, 11025, 12000, 16000, 22050, 32000}) { const double d = tail(room, rate) - as; if (std::fabs(d) > std::fabs(most)) { most = d; kind = which; where = rate; } } };
        { auto room = std::make_unique<Room>(); one(*room, 0); } { auto hall = std::make_unique<Hall>(); one(*hall, 1); }
        std::snprintf(say, sizeof say, "the room and the hall are as loud at 8 to 32 kHz as at 48 (the furthest is the %s at %d Hz, %+.1f dB)", names[kind], where, most); check(std::fabs(most) < 2, say);
    }
    { // 1.0.15, what trying the user's guide promise by promise found. "You can still turn any of them after choosing": in Dry the reverb's and the echo's level stood at 0, in Room and in three kits' Big the echo's, so a pad's
      // Room and Echo knobs did nothing there. "Pitch: the whole pad up or down": it left the noise and the metal of a pad where they were, and so did nothing on a pad made of those alone
        const engine::FlushDenormals quick; char say[260]; static constexpr int kRate = 48000;
        auto made = [&](const Kit& k) { auto d = std::make_unique<Drums>(); d->setSampleRate(kRate); { std::lock_guard<std::mutex> g(d->edit); d->kit = k; } d->follow = false; d->makeReady(); return d; };
        auto hear = [](Drums& d, float seconds) { std::vector<float> x; float a[64], b[64]; float* o[2] = {a, b}; for (int i = 0; i < (int)(seconds * kRate / 64); ++i) { d.render(o, 1, 64); for (int j = 0; j < 64; ++j) x.push_back(a[j]), x.push_back(b[j]); } return x; };
        auto loudest = [](const std::vector<float>& x, float from, float to) { float top = 0; for (size_t i = 2 * (size_t)(from * kRate); i < 2 * (size_t)(to * kRate) && i < x.size(); ++i) top = std::max(top, std::fabs(x[i])); return 20 * std::log10(top + 1e-10f); };
        auto tick = [](Kit& k, float reverb, float echo, float noise = 0) { Pad& p = k.pad[0]; p.fx = PadFx(); p.fx.reverb = reverb; p.fx.delay = echo; for (Sound& l : p.layer) l.on = 0; Sound& l = p.layer[0]; l = Sound(); l.on = 1; l.tune = 900; l.pitch = 0; l.decay = l.noiseDecay = .008f; l.vary = 0; l.noise = noise; l.body = 1 - noise; }; // a short sound, the same each time
        { float room = 0, echo = 0, none = -200; for (int k = 0; k < kNumFactoryKits; ++k) for (int state = 0; state < kFxStates; ++state) for (int sent = 0; sent < 3; ++sent) { Kit f = factoryKit(k); f.applyFx(state); tick(f, sent == 1, sent == 2); f.master[MDlyTime] = 0; /* a sixteenth */ auto d = made(f); d->tap(0, 1); const auto x = hear(*d, .4f);
              if (sent == 0) none = std::max(none, loudest(x, .11f, .4f)); if (sent == 1) room = std::min(room, loudest(x, .11f, .4f)); if (sent == 2) echo = std::min(echo, loudest(x, .11f, .2f)); }
          std::snprintf(say, sizeof say, "a pad's Room and Echo are heard in every FX state of every kit, Dry too (%.0f and %.0f dB at least, %.0f without them)", room, echo, none); check(room > -50 && echo > -30 && none < -80, say); }
        { std::atomic<int> apart{0}; std::vector<std::thread> w; for (int t = 0; t < 4; ++t) w.emplace_back([&, t] { const engine::FlushDenormals quick; for (int k = t; k < kNumFactoryKits; k += 4) for (int state = 0; state < 2; ++state) for (float aggro : {0.f, 1.f}) { std::vector<float> x[2]; for (int shut = 0; shut < 2; ++shut) { Kit f = factoryKit(k); f.applyFx(state); f.aggro = aggro;
              if (shut) f.master[MDlyLevel] = 0; if (shut && state == 0) f.master[MRevLevel] = 0; auto d = made(f); { std::lock_guard<std::mutex> g(d->edit); d->setGroove(firstGrooveOf(k)); } d->grooveOn = true; x[shut] = hear(*d, 2); } apart += x[0] != x[1]; } }); for (auto& x : w) x.join();
          std::snprintf(say, sizeof say, "Dry has no reverb and no echo, Room no echo: a groove is the very same with their levels at zero, at both ends of AGGRO (%d of %d apart)", apart.load(), kNumFactoryKits * 4); check(apart == 0, say); }
        { float soon[2] = {-200, -200}, late[2] = {-200, -200}; for (int to = 0; to < 2; ++to) for (int from = 2; from < 4; ++from) { std::vector<float> x[2]; for (int sent = 0; sent < 2; ++sent) { Kit f = factoryKit(0); f.applyFx(from); tick(f, sent && to == 0, (float)sent); auto d = made(f); d->tap(0, 1); hear(*d, .1f); d->set(kFxParam, toNorm(kFxField, (float)to)); x[sent] = hear(*d, 4); }
              for (size_t i = 0; i < x[0].size(); ++i) x[1][i] -= x[0][i]; soon[to] = std::max(soon[to], loudest(x[1], .02f, .2f)); late[to] = std::max(late[to], loudest(x[1], .2f, 4)); } // beside the same hit that is sent nowhere. What is left at first is the low cut's own end, as after any sound
          std::snprintf(say, sizeof say, "a switch to Dry ends the reverb and the repeats within some milliseconds, one to Room the repeats, and nothing of them comes later (%.0f and %.0f dB, then %.0f and %.0f)", soon[0], soon[1], late[0], late[1]); check(soon[0] < -75 && soon[1] < -75 && late[0] < -130 && late[1] < -130, say); }
        { std::vector<float> x[2]; for (int used = 0; used < 2; ++used) { Kit f = factoryKit(0); f.applyFx(3); tick(f, 0, (float)used, 1); auto d = made(f); d->tap(0, 1); hear(*d, .1f); d->set(kFxParam, 0); hear(*d, 2); d->set(kFxParam, 1); { std::lock_guard<std::mutex> g(d->edit); d->kit.pad[0].fx.delay = 1; } d->tap(0, 1); x[used] = hear(*d, 1); }
          float top = 0, most = 0; for (size_t i = 0; i < x[0].size(); ++i) { top = std::max(top, std::fabs(x[0][i] - x[1][i])); if (i > (size_t)kRate / 5) most = std::max(most, std::fabs(x[0][i])); } std::snprintf(say, sizeof say, "the first repeat after a switch is whole, from its first sample on (%.0f dB apart)", 20 * std::log10(top / most + 1e-10f)); check(most > .01f && top < most * 1e-4f, say); }
        { int apart = 0, still = 0, moved = 0; for (int k = 0; k < kNumFactoryKits; ++k) { Kit own = factoryKit(k), group = own, none = own; for (float& t : group.tuning) t = 5; for (int i = 0; i < kPads; ++i) { own.pad[i].fx.tune = 5; if (own.pad[i].fx.group < .5f) group.pad[i].fx.tune = 5; }
              auto a = made(own), b = made(group), c = made(none); for (int i = 0; i < kPads; ++i) { if (own.pad[i].empty()) continue; for (Drums* d : {a.get(), b.get(), c.get()}) { d->panic(); d->tap(i, .8f); } const auto x = hear(*a, .06f), y = hear(*b, .06f), z = hear(*c, .06f); apart += x != y; still += x == z; ++moved; } }
          std::snprintf(say, sizeof say, "a pad's own Pitch moves all of it, just as its group's tuning knob does: %d pads, %d apart, %d that stay", moved, apart, still); check(moved == 824 && apart == 0 && still == 0, say); }
        { auto now = made(factoryKit(0)); const auto then = as1014(*now); auto d = std::make_unique<Drums>(); d->setSampleRate(kRate); bool ok = loadState(*d, then.data(), then.size()) && d->kit.room == 1 && !d->kit.even && d->kit.master[MRevLevel] == 0 && d->kit.master[MDlyLevel] == 0; for (const Pad& p : d->kit.pad) ok &= p.fx.rules == 0;
          const auto kept = saveState(*d); auto e = std::make_unique<Drums>(); e->setSampleRate(kRate); ok &= loadState(*e, kept.data(), kept.size()); for (const Pad& p : e->kit.pad) ok &= p.fx.rules == 0; Pad travels; ok &= padFromText(padToText(e->kit.pad[16]), travels) && travels.fx.rules == 0; check(ok, "a project from 1.0.14 stays what it is: no reverb and no echo in its Dry, and each pad's Pitch does what it did, also after saving, and wherever the pad is copied to");
          std::vector<float> x[2]; for (int up = 0; up < 2; ++up) { auto f = std::make_unique<Drums>(); f->setSampleRate(kRate); loadState(*f, then.data(), then.size()); { std::lock_guard<std::mutex> g(f->edit); f->kit.pad[16].fx.tune = 12.f * up; } f->tap(16, 1); x[up] = hear(*f, .1f); } check(x[0] == x[1], "so its shaker, all noise, stays where it was under Pitch"); }
        { auto d = made(factoryKit(0)); const int own = kNumMaster + kPadParams + PTune; d->setByHost(own, .7f); const bool rest = d->songMoves(own); d->transport(true, 0); d->setByHost(own, .7f); const bool same = d->songMoves(own); d->setByHost(own, .8f); d->set(MRevLevel, .3f); check(!rest && !same && d->songMoves(own) && !d->songMoves(MRevLevel) && !d->songMoves(-1) && !d->songMoves(kNumParams), "NiilBongo knows which knobs the song moves: not those that a hand turns, or that a host sets while it stands"); }
        { auto named = [&](const Kit& k, const char* name) { int i = 0; while (i < kPads && std::strcmp(k.pad[i].name, name)) ++i; if (i == kPads) return -2.f; const int l = noteLayer(k, i, renderPad(k, i, .9f, kRate, 1), kRate); return l < 0 ? -1.f : layerNote(k, k.pad[i], k.pad[i].layer[l]); };
          Kit gm = factoryKit(20); const float boom = named(gm, "Kick"), pop = named(factoryKit(11), "Kick"); gm.tuning[TuneKick] = 3; const float up = named(gm, "Kick"); gm.tuning[TuneKick] = 0; gm.pad[0].layer[1].on = 0; const float head = named(gm, "Kick"), crash = named(gm, "Crash"), tom = named(gm, "Low Tom");
          std::printf("      The note named: GM kick %.2f, three up %.2f, its head alone %.2f, Pop Rock's kick %.2f, a tom %.2f, a crash %.0f\n", boom, up, head, pop, tom, crash); check(std::fabs(boom - 31.79f) < .02f && std::fabs(up - boom - 3) < .02f && std::fabs(head - 33.62f) < .02f && std::fabs(pop - 31.49f) < .02f && tom > 0 && crash == -1, "the note that the Pitch knob names is the one that rings: an acoustic kick's boom, not the skin's; a crash has none"); }
    }
    { // what comes after silence (1.0.15). NiilBongo rests while nothing sounds. It fell asleep before a long echo of a short, dry hit (a quarter note at 60 BPM), and the repeat came out with the next hit instead.
      // And what had changed meanwhile, the room of another kit or the echo's time, only began to move there when the next hit came
        const engine::FlushDenormals quick; char say[240]; static constexpr int kRate = 48000; const char* names[2] = {"room", "hall"};
        auto kitWith = [](int time, float size, int room, bool even) { Kit k; k.even = even; k.applyFx(2); k.room = room; Pad& p = k.pad[0]; Sound& l = p.layer[0]; l = Sound(); l.on = 1; l.tune = 900; l.pitch = 0; l.decay = .02f; l.vary = 0; // a tick, the same each time
            k.master[MRevSize] = size; k.master[MRevLevel] = room == 2 || time < 0 ? 1.f : 0.f; k.master[MDlyLevel] = time < 0 ? 0.f : .5f; k.master[MDlyTime] = (float)std::max(0, time); k.master[MDlyFeed] = .5f; k.master[MDlyPing] = 0; p.fx.reverb = time < 0 ? 1.f : 0.f; p.fx.delay = time < 0 ? 0.f : 1.f; return k; };
        auto made = [&](const Kit& k) { auto d = std::make_unique<Drums>(); d->setSampleRate(kRate); { std::lock_guard<std::mutex> g(d->edit); d->kit = k; } d->follow = false; d->setTempo(60); d->makeReady(); return d; };
        auto hear = [](Drums& d, float seconds, bool hit = true) { std::vector<float> x; float a[64], b[64]; float* o[2] = {a, b}; if (hit) d.tap(0, 1); for (int i = 0; i < (int)(seconds * kRate / 64); ++i) { d.render(o, 1, 64); x.insert(x.end(), a, a + 64); } return x; };
        auto loudest = [](const std::vector<float>& x, float from, float to, int* at = nullptr) { float top = 0; for (int i = (int)(from * kRate); i < (int)(to * kRate) && i < (int)x.size(); ++i) if (std::fabs(x[i]) > top) { top = std::fabs(x[i]); if (at) *at = i; } return 20 * std::log10(top + 1e-10f); };
        float worst = 0; bool rests = true; { auto d = made(kitWith(0, .5f, 1, true)); const auto x = hear(*d, 2); const float first = loudest(x, .2f, .3f), second = loudest(x, .45f, .55f); // a sixteenth, a quarter of a second
            for (int time = 3; time < 8; ++time) { const float want = kDelayBeats[time]; auto e = made(kitWith(time, .5f, 1, true)); const auto y = hear(*e, want * 24 + 1); worst = std::max({worst, std::fabs(loudest(y, want - .05f, want + .05f) - first), std::fabs(loudest(y, 2 * want - .05f, 2 * want + .05f) - second)}); rests &= loudest(y, want * 24, want * 24 + 1) < -190; } }
        const float before = loudest(hear(*made(kitWith(5, .5f, 1, false)), 4), .5f, 4); std::snprintf(say, sizeof say, "a long echo of a short hit comes when nothing else sounds, as loud as a short one (%.1f dB apart at most), and then NiilBongo rests", worst); check(worst < 1 && rests, say);
        std::snprintf(say, sizeof say, "an older project keeps what it had: no repeat after more than half a second of silence (%.0f dB)", before); check(before < -190, say);
        int at = 0; { auto d = made(kitWith(7, .5f, 1, true)); int first = 0; hear(*d, 50); /* until the last repeat has gone */ { std::lock_guard<std::mutex> g(d->edit); d->kit.master[MDlyTime] = 0; } const auto x = hear(*d, 1); loudest(x, 0, .05f, &first); loudest(x, .1f, .4f, &at); at -= first; } std::snprintf(say, sizeof say, "an echo time picked while nothing sounds is there at the next hit (%.2f ms for 250)", at * 1000. / kRate); check(std::abs(at - kRate / 4) < kRate / 1000, say);
        const auto wav = renderPad(kitWith(5, .5f, 1, true), 0, 1, kRate, 12, 60); std::vector<float> left; for (size_t i = 0; i < wav.size(); i += 2) left.push_back(wav[i]); const float one = loudest(left, .95f, 1.05f), two = loudest(left, 1.95f, 2.05f); std::snprintf(say, sizeof say, "a pad's WAV file holds the repeats of a long echo, in the song's tempo (%.0f and %.0f dB, %.1f s)", one, two, left.size() / (float)kRate); check(one > -20 && two > -26 && std::fabs(one - two - 6) < 1, say); // a quarter note at 60 BPM
        { const Kit k = kitWith(-1, .5f, 2, true); const auto file = renderPad(k, 0, 1, kRate); auto d = made(k); const auto x = hear(*d, file.size() / 2 / (float)kRate); const size_t late = (size_t)d->latency(); double apart = 0, all = 0; // without the hall's engine the room stood in for it
            for (size_t i = 0; 2 * i + 1024 < file.size() && i + late < x.size(); ++i) { const double e = file[2 * i] - x[i + late]; apart += e * e; all += x[i + late] * x[i + late]; } const double db = 10 * std::log10(apart / all + 1e-20); std::snprintf(say, sizeof say, "a pad's WAV file is in the hall when its kit plays there (%.0f dB apart)", db); check(db < -60, say); }
        for (int room = 1; room <= 2; ++room) { auto d = made(kitWith(-1, .1f, room, true)), e = made(kitWith(-1, 1, room, true)); hear(*d, 14); { std::lock_guard<std::mutex> g(d->edit); d->bringIn(kitWith(-1, 1, room, true)); } hear(*d, 1, false); hear(*e, 1, false);
            const auto x = hear(*d, .12f), y = hear(*e, .12f); double apart = 0, all = 0; for (int i = kRate / 40; i < (int)x.size(); ++i) apart += (x[i] - y[i]) * (x[i] - y[i]), all += y[i] * y[i]; const double db = 10 * std::log10(apart / all + 1e-20); std::snprintf(say, sizeof say, "the first hit after another kit is in the new kit's %s, not in one that still moves there (%.0f dB apart)", names[room - 1], db); check(db < -12, say); }
    }
    { // 1.0.15, Swell: "a slower start, so the hit fades in". Only what holds its level while it begins did so: 507 of the 789 pads rang from their first moment whatever the knob said. What is turned by hand now remembers
      // how it was made (turnAttack), and swells up to its strike
        const engine::FlushDenormals quick; char say[260]; static constexpr int kRate = 48000; static constexpr float kBy = .2f; struct Heard { float start = 0, loud = 0; };
        const auto play = [&](const Kit& k, int pad, float seconds, bool shortNote = false) { auto d = std::make_unique<Drums>(); d->setSampleRate(kRate); { std::lock_guard<std::mutex> g(d->edit); d->bringIn(k); } d->grooveOn = false; const int note = (int)k.pad[pad].fx.note; d->tapNote(note, .9f);
            std::vector<float> x(((int)(seconds * kRate) + 255) / 256 * 256), other(x.size()); for (size_t i = 0; i < x.size(); i += 256) { if (shortNote && i == 1024) d->releaseNote(note); float* o[2] = {&x[i], &other[i]}; d->render(o, 1, 256); } for (size_t i = 0; i < x.size(); ++i) x[i] = .5f * (x[i] + other[i]); return x; };
        const auto look = [&](const std::vector<float>& x) { std::vector<double> e(x.size() / 240); for (size_t i = 0; i < e.size() * 240; ++i) e[i / 240] += x[i] * x[i]; double top = 0, m = 1e-20; for (size_t i = 0; i + 3 < e.size(); ++i) m = std::max(m, e[i] + e[i + 1] + e[i + 2] + e[i + 3]);
            for (double v : e) top = std::max(top, v); size_t a = 0; while (a < e.size() && e[a] < .1 * top) ++a; return Heard{a * .005f, (float)(10 * std::log10(m / 960))}; };
        const auto turned = [](Kit k, int pad, float by) { for (Sound& l : k.pad[pad].layer) if (l.on > .5f) turnAttack(l, l.attack + by); return k; };
        int pads = 0, atOnce = 0, before = 0, cut = 0, back = 0; std::vector<float> apart; std::string who, names;
        for (int k = 0; k < kNumFactoryKits; ++k) { Kit kit = factoryKit(k); kit.master[MLimit] = 0; for (int p = 0; p < kPads; ++p) { if (kit.pad[p].empty()) continue; bool more = false, rises = false; float own = 0; for (const Sound& l : kit.pad[p].layer) if (l.on > .5f) more |= l.body > 0 || l.noise > 0, own = std::max(own, l.attack), rises |= l.model == Bronze && kBronzes[(int)l.pitch].rise != 0; if (!more || rises) continue; // nothing but a click has nothing to fade in, and a crash played backwards rises as it is made
            kit.pad[p].fx.level -= 12; const auto made = play(kit, p, own + .3f), slow = play(turned(kit, p, kBy), p, own + kBy + .3f), brief = play(turned(kit, p, kBy), p, kBy, true); const Heard a = look(made), b = look(slow); ++pads; if (b.start < a.start + .2f * kBy) ++atOnce, who = kit.pad[p].name;
            apart.push_back(b.loud - a.loud); cut += !std::equal(brief.begin(), brief.begin() + (int)(.98f * kBy * kRate), slow.begin());
            Kit old = kit; for (Sound& l : old.pad[p].layer) l.attack += kBy; before += look(play(old, p, own + kBy + .3f)).start < a.start + .2f * kBy; Kit there = turned(kit, p, kBy); for (int l = 0; l < kLayers; ++l) turnAttack(there.pad[p].layer[l], kit.pad[p].layer[l].attack); back += play(there, p, own + .3f) == made; } }
        std::sort(apart.begin(), apart.end()); const float middle = apart[apart.size() / 2];
        std::snprintf(say, sizeof say, "Swell fades in every pad that is more than a click: %d of %d still begin at once%s%s (%d in a project that never knew the new knob)", atOnce, pads, atOnce ? ", such as " : "", who.c_str(), before); check(!atOnce && before > 450, say);
        std::snprintf(say, sizeof say, "a pad that fades in stays as loud as it was made (%+.1f dB in the middle, a ride without its stick's ping %+.1f, the loudest %+.1f)", middle, apart.front(), apart.back()); check(std::fabs(middle) < 1 && apart.front() > -14 && apart.back() < 9, say);
        std::snprintf(say, sizeof say, "a short note is not cut off on its way up to the strike (%d of %d are), and a knob turned there and back leaves the sound as it was made (%d of %d)", cut, pads, back, pads); check(!cut && back == pads, say);
        double worst = -99; int count = 0; for (int k = 0; k < kNumFactoryKits; ++k) { const Kit kit = factoryKit(k); for (int p = 0; p < kPads; ++p) for (int l = 0; l < kLayers; ++l) { const Sound& s = kit.pad[p].layer[l]; const int m = (int)std::lround(s.model); if (kit.pad[p].empty() || s.on < .5f || s.body <= 0 || m == Bronze || m == Cymbal || count++ % 6) continue; // the bodies alone: noise would hide a click
            Kit one = kit; Pad& q = one.pad[p]; const float note = q.fx.note; q.fx = PadFx(); q.fx.note = note; q.fx.level = -20; for (auto& o : q.layer) o.on = 0; q.layer[l] = s; q.layer[l].noise = q.layer[l].vary = 0; q.layer[l].velLo = 0; q.layer[l].velHi = 1; const auto x = play(turned(one, p, .1f), p, s.attack + .13f); const float peak = m <= Pair || m == Tube || m == Hand ? s.attack + .1f : .1f; // where what holds its level reaches its own, too
            const int at = (int)((peak + .0015f) * kRate); double in = 0, out = 1e-9, loud = 1e-9; for (int i = at - 720; i < at + 720; ++i) { const double bend = std::fabs(x[i] - 2 * x[i - 1] + x[i - 2]); loud = std::max(loud, (double)std::fabs(x[i])); (std::abs(i - at) < 100 ? in : out) = std::max(std::abs(i - at) < 100 ? in : out, bend); }
            const double over = std::min(20 * std::log10(in / out + 1e-9), 40 + 20 * std::log10(in / loud + 1e-9)); if (over > worst) worst = over, names = kit.pad[p].name; } }
        std::snprintf(say, sizeof say, "nothing clicks where the swell meets the strike (%d layers, the sharpest bend is %.1f dB over what is round it, in %s)", count / 6, worst, names.c_str()); check(worst < 14, say);
        int empty = 0, risers = 0; for (int k = 0; k < kNumFactoryKits; ++k) { Kit kit = factoryKit(k); for (int p = 0; p < kPads; ++p) { float own = 0, least = 9; for (const Sound& l : kit.pad[p].layer) if (l.on > .5f) own = std::max(own, l.attack), least = std::min(least, l.model == Bronze ? 0 : l.attack); if (kit.pad[p].empty() || least < .5f) continue; kit.pad[p].fx.level -= 14; ++risers; empty += renderPad(kit, p, .9f, 44100).size() / 88200. < own; } }
        std::snprintf(say, sizeof say, "the WAV file of a riser that is turned down is as long as the riser (%d of %d were empty)", empty, risers); check(!empty && risers > 2, say);
    }
    { // 1.0.15, Flair: what a project from before has dealt stays as it was (Flair::on is 1), and what is dealt from now on (2) knows the kit's kicks, snares and drums, a pause's four steps and a waltz's bars
        char say[300]; const auto deals = [](int on, double& vel, double& at) { // a third of all grooves, each with a deal of its own, as one number whatever the order of the notes
            uint64_t x = 0; vel = at = 0; uint32_t dice = 7; const auto r = [&](int n) { dice = dice * 1664525u + 1013904223u; return (int)((dice >> 8) % n); };
            std::vector<int> older; for (const auto& g : kFactoryGrooves) if (g.number < kNewVariations) older.push_back(g.number); // the ones it could have
            for (int i = 0; i < (int)older.size(); i += 3) { Flair f; f.on = on; f.seed = 1 + r(1000); for (auto& q : f.part) { static const int every[] = {0, 1, 2, 4}, len[] = {2, 4, 8, 16}; q.every = every[r(4)]; q.len = len[r(4)]; q.pos = r(3); q.amount = .25f * (1 + r(4)); }
                Pattern p; readGroove(older[i], p, 1, kAsWritten, kAsWritten, &f, i % 2 ? ~0ull : 0xFFFFFFFFFFFFull);
                for (int h = 0; h < p.count; ++h) { uint64_t y = (uint64_t)(i * 65536 + p.hit[h].step * 64 + p.hit[h].pad + 1) * 0x9E3779B97F4A7C15ull; x += y ^ y >> 29; vel += p.hit[h].vel; at += p.hit[h].at; } }
            return x; };
        double vel, at; const uint64_t before = deals(1, vel, at); check(before == 0xe0c467cd45f2c560ull && std::fabs(vel - 122064.6) < 1 && std::fabs(at - 11963956) < 10, "a project from before keeps what Flair dealt it, to the note"); // 1.0.14 gives these three numbers

        std::vector<Kit> kits; uint64_t mask[kNumFactoryKits] = {}; bool tables = true;
        for (int k = 0; k < kNumFactoryKits; ++k) { kits.push_back(factoryKit(k)); uint64_t kicks = 0, snares = 0, drums = 0;
            for (int i = 0; i < kPads; ++i) if (!kits[k].pad[i].empty()) { const int g = (int)kits[k].pad[i].fx.group; mask[k] |= 1ull << i; (g == 0 ? kicks : g == 1 + TuneKick ? kicks : g == 1 + TuneSnare ? snares : drums) |= g ? 1ull << i : 0; }
            const int t = groovesOf(k); tables &= kicks == kKicksOf[t] && snares == kSnaresOf[t] && (snares | drums) == kDrumsOf[t]; }
        check(tables, "Flair knows the kicks, the snares and the drums of each kit");

        const auto group = [&](const Pattern& p, const GrooveHit& h) { return (int)kits[p.kit].pad[h.pad].fx.group; }; // 0: a cymbal, a ride or an effect
        const auto kick = [&](const Pattern& p, const GrooveHit& h) { return group(p, h) == 1 + TuneKick; }; const auto snare = [&](const Pattern& p, const GrooveHit& h) { return group(p, h) == 1 + TuneSnare; };
        const auto deal = [&](const FactoryGroove& g, int part = -1, FlairPart q = {}, uint32_t seed = 1) { Flair f; f.on = kFlairNow; f.seed = seed; for (auto& o : f.part) o.every = 0; if (part >= 0) f.part[part] = q; Pattern p; readGroove(g.number, p, 1, kAsWritten, kAsWritten, &f, mask[g.kit]); return p; };
        const auto same = [](const GrooveHit& a, const GrooveHit& b) { return a.at == b.at && a.pad == b.pad && a.step == b.step && a.vel == b.vel; };
        const auto holds = [&](const Pattern& p, const GrooveHit& h) { for (int i = 0; i < p.count; ++i) if (const GrooveHit& x = p.hit[i]; x.at == h.at && x.pad == h.pad && x.vel >= h.vel) return true; return false; }; // where it was, and no softer
        const auto doubles = [](const Pattern& p) { int n = 0; for (int i = 0; i < p.count; ++i) for (int j = i + 1; j < p.count && (p.hit[j].at - p.hit[i].at) * 15000 < 20 * p.bpm; ++j) n += p.hit[j].pad == p.hit[i].pad; return n; }; // strokes of one drum within 20 ms
        const auto drumKit = [](const FactoryGroove& g) { return g.kit < 12 || g.kit >= 20; }; const auto bar = [](const FactoryGroove& g) { return g.steps == 48 ? 12 : 16; };
        const auto tell = [&](std::string& where, const FactoryGroove& g, const char* what) { if (where.empty()) where = std::string(", first ") + g.name + ", " + what; };

        { int pauses = 0, wrong = 0, steps = 0; long all = 0, left[4] = {}; std::string where; // every second bar: its first or last quarter, half of it or all of it
          for (const FactoryGroove& g : kFactoryGrooves) if (g.number < 4096) for (int len : {4, 8, 16}) for (int pos : {0, 2}) { const Pattern plain = deal(g); const int b = bar(g), w = len == 4 ? 4 : len * b / 16, from = b + (pos ? b - w : 0); std::set<int> counts;
              const auto in = [&](const GrooveHit& h) { const int s = h.step % (2 * b); return s >= from && s < from + w; };
              for (int a = 1; a <= 4; ++a) { const Pattern p = deal(g, FPause, {2, len, pos, .25f * a}); std::vector<GrooveHit> want; std::map<int, int> one; int kept = 0; for (int h = 0; h < p.count; ++h) kept += in(p.hit[h]); counts.insert(kept);
                  for (int h = 0; h < plain.count; ++h) { const GrooveHit& x = plain.hit[h]; const bool k = in(x) && kick(plain, x); all += in(x) && a == 1 && !drumKit(g); if (k) one.emplace(x.step / (2 * b), x.step); // the kick's first stroke in this pause: the notes come in the order of their steps but for a few milliseconds
                      if (k) one[x.step / (2 * b)] = std::min(one[x.step / (2 * b)], (int)x.step); }
                  if (!drumKit(g)) { left[a - 1] += kept; continue; }
                  for (int h = 0; h < plain.count; ++h) { const GrooveHit& x = plain.hit[h]; const bool k = kick(plain, x); if (!in(x) || (a == 1 && (k || snare(plain, x))) || (a == 2 && k) || (a == 3 && k && x.step == one[x.step / (2 * b)])) want.push_back(x); }
                  bool ok = (int)want.size() == p.count; for (int h = 0; ok && h < p.count; ++h) ok = same(want[h], p.hit[h]); ++pauses; wrong += !ok; if (!ok) tell(where, g, std::to_string(25 * a).c_str()); }
              steps += drumKit(g) && len == 16 && counts.size() == 4; }
          std::snprintf(say, sizeof say, "a pause at 25 %% keeps kick and snare, at 50 %% the kick, at 75 %% its first stroke, at 100 %% nothing (%d pauses, %d otherwise%s)", pauses, wrong, where.c_str()); check(pauses > 5000 && !wrong, say);
          std::snprintf(say, sizeof say, "in a whole bar that is four different pauses in %d of 480; on a percussion kit %ld, %ld, %ld and %ld of %ld strokes stay", steps, left[0], left[1], left[2], left[3], all); check(steps > 300 && left[0] > left[1] && left[1] > left[2] && left[2] > 0 && !left[3], say); }

        { int added = 0, astray = 0, had = 0, gone = 0, varied = 0, notes = 0, twice = 0; std::string where;
          for (const FactoryGroove& g : kFactoryGrooves) if (g.number < 4096) for (uint32_t seed = 1; seed <= 3; ++seed) { const Pattern plain = deal(g); uint64_t used = 0; std::set<int> there, beat; for (int h = 0; h < plain.count; ++h) { const GrooveHit& x = plain.hit[h]; used |= 1ull << x.pad; there.insert(x.step * 64 + x.pad); if (kick(plain, x)) beat.insert(x.step); }
              const Pattern hits = deal(g, FHits, {1, 16, 0, 1.f}, seed), fill = deal(g, FFill, {4, 8, 2, .4f}, seed), other = deal(g, FVary, {1, 16, 0, 1.f}, seed);
              for (const Pattern* p : {&hits, &fill}) for (int h = 0; h < p->count; ++h) { const GrooveHit& x = p->hit[h]; if (there.count(x.step * 64 + x.pad)) continue; ++added; // a groove of low drums alone, on a percussion kit, has nothing else to add
                  const bool bad = group(*p, x) == 0 || (p == &hits && ((kick(*p, x) && (used & kDrumsOf[g.kit])) || (drumKit(g) && beat.count(x.step)))); astray += bad; if (bad) tell(where, g, kits[g.kit].pad[x.pad].name); }
              for (const Pattern* p : {&hits, &fill, &other}) { const int n = doubles(*p) - doubles(plain); notes += p->count; twice += std::max(0, n); if (n > 0) tell(where, g, "struck twice"); }
              varied += other.count != plain.count; if (drumKit(g)) for (int h = 0; h < plain.count; ++h) { const GrooveHit& x = plain.hit[h]; const int s = x.step % bar(g); if (!kick(plain, x) && !(snare(plain, x) && (s % 8 == 4 || (s % 4 == 0 && x.vel >= .6f)))) continue; ++had; if (!holds(other, x)) { ++gone; tell(where, g, kits[g.kit].pad[x.pad].name); } } }
          std::snprintf(say, sizeof say, "Flair never strikes one drum twice at a moment (%d of %d notes%s)", twice, notes, where.c_str()); check(notes > 100000 && !twice, say);
          std::snprintf(say, sizeof say, "an extra note is never a cymbal, a ride or an effect, nor a kick or on one (%d notes, %d otherwise); a variation leaves the kick and the backbeat alone (%d strokes, %d are gone%s)", added, astray, had, gone, where.c_str()); check(added > 5000 && !astray && had > 10000 && !gone && varied > 300, say); }

        { int waltzes = 0, wrong = 0, ones = 0, second = 0; std::string where;
          for (const FactoryGroove& g : kFactoryGrooves) if (g.number < 4096) { const Pattern plain = deal(g), fill = deal(g, FFill, {4, 8, 2, .8f}); const int b = bar(g), one = 4 * b;
              if (b == 12) { ++waltzes; bool ok = fill.steps == 96 && plain.steps == 96; int played = 0; for (int h = 0; h < fill.count; ++h) { const int s = fill.hit[h].step % 48; if (s < 42 && (s || !drumKit(g))) ok &= holds(plain, fill.hit[h]); else played += !holds(plain, fill.hit[h]); } ok &= played > 4; wrong += !ok; if (!ok) tell(where, g, "a waltz"); }
              bool own = false, first = false; for (int h = 0; h < plain.count; ++h) if (const GrooveHit& x = plain.hit[h]; x.step == one && kick(plain, x)) { own = true; first |= x.pad == 0; } if (!drumKit(g) || !own || first) continue; // the groove has a kick of its own there, on another pad than the first
              ++ones; for (int h = 0; h < fill.count; ++h) if (fill.hit[h].step == one && fill.hit[h].pad == 0) { ++second; tell(where, g, "two kicks"); } }
          std::snprintf(say, sizeof say, "a waltz has eight bars of three beats and its fill at the end of one (%d waltzes, %d otherwise); after a fill comes the groove's own kick (%d times, %d with a second one%s)", waltzes, wrong, ones, second, where.c_str()); check(waltzes == 2 && !wrong && ones > 20 && !second, say); }
    }
    { // 1.0.15, Humanize: "from none at 0 % to twice as much at 100 %". At 0 % a groove kept what its feel moves, up to 24 ms, and a kit from before does so still
        char say[300]; int hits = 0, off = 0, dealt = 0, dealtOff = 0, apart = 0; double once = 0, twice = 0; std::string where; Flair f; f.on = kFlairNow; for (auto& q : f.part) q = {1, 8, 2, .75f}; f.part[FPause].every = 0;
        const auto flams = [](const char* s) { while ((s = std::strchr(s, '@'))) { float by = 0; readNumber(++s, by); if (std::fabs(by) >= 20) return true; } return false; }; // a stroke 20 ms or more beside its step is written, not felt
        const auto free = [](const Pattern& p, int h) { if (p.number < kBrushGrooves) return false; const GrooveHit& x = p.hit[h]; if (brush::glides(x.pad)) return true; for (int k = h + 1; k < p.count && p.hit[k].at < x.at + 95 * p.bpm / 15000; ++k) if (p.hit[k].vel > 1.7f * x.vel) return true; return false; }; // a brush on the head goes where the hand has time, and the two soft strokes of a drag come before their stroke
        const auto offGrid = [&](const Pattern& p) { int n = 0; for (int h = 0; h < p.count; ++h) { if (free(p, h)) continue; const float at = p.hit[h].at, sixth = at * 6, swung = at - p.swing, step = std::round(swung); n += std::fabs(sixth - std::round(sixth)) > .01f && (!((int)step & 1) || std::fabs(swung - step) > .002f); } return n; }; // sixteenths, swung or not, thirty-seconds and triplets
        const auto at = [&](const FactoryGroove& g, float humanize, const Flair* flair = nullptr) { Pattern p; readGroove(g.number, p, 1, kAsWritten, kAsWritten, flair, ~0ull, humanize, 1, true); return p; };
        for (const FactoryGroove& g : kFactoryGrooves) { const Pattern none = at(g, 0), one = at(g, 1); Pattern was; readGroove(g.number, was); apart += !alike(one, was);
            if (!flams(g.hits)) { const int n = offGrid(none); hits += none.count; off += n; if (n && where.empty()) where = std::string(", first ") + g.name; if (g.number < 4096) { const Pattern p = at(g, 0, &f); dealt += p.count; dealtOff += offGrid(p); } }
            if (g.feel > 0) { const Pattern two = at(g, 2); std::map<int, std::pair<float, float>> place; for (int h = 0; h < none.count; ++h) place[none.hit[h].step * 64 + none.hit[h].pad].first = none.hit[h].at; for (int h = 0; h < one.count; ++h) place[one.hit[h].step * 64 + one.hit[h].pad].second = one.hit[h].at;
                for (int h = 0; h < two.count; ++h) { const auto& w = place[two.hit[h].step * 64 + two.hit[h].pad]; once += std::fabs(w.second - w.first); twice += std::fabs(two.hit[h].at - w.first); } } }
        std::snprintf(say, sizeof say, "at 0 %% every hit is on the grid (%d hits, %d are not%s), what Flair deals as well (%d, %d are not)", hits, off, where.c_str(), dealt, dealtOff); check(hits > 100000 && !off && dealt > 10000 && !dealtOff, say);
        std::snprintf(say, sizeof say, "at 50 %% a groove is as it was written (%d are not), at 100 %% %.2f times as loose", apart, twice / once); check(!apart && twice / once > 1.8 && twice / once < 2.1, say);
        const auto d = std::make_unique<Drums>(); d->setSampleRate(sr); Pattern now[2]; for (int even : {0, 1}) { std::lock_guard<std::mutex> l(d->edit); d->kit = factoryKit(10); d->kit.even = even != 0; d->kit.touch[THumanize] = 0; d->setGroove(160); now[even] = d->groove; }
        int beside = 0; for (int h = 0; h < now[1].count; ++h) beside += now[1].hit[h].pan != 0; std::snprintf(say, sizeof say, "a Lo-fi groove at 0 %%: %d of %d hits off the grid and %d beside their pads' places; in a kit from before %d stay off the grid", offGrid(now[1]), now[1].count, beside, offGrid(now[0])); check(now[1].count > 10 && !offGrid(now[1]) && !beside && offGrid(now[0]) > now[0].count / 2, say);
    }
    { // 1.1.0 (Eetu's pick from the list): a hand keeps the time on the hats and rides of the drummers' kits. It leans on its accents, no two of eight bars are the same, and everything else stays as it was
        char say[400]; int with = 0, once = 0, longer = 0, twins = 0, others = 0, off = 0, lost = 0, moved = 0, again = 0, plain = 0; std::string where; std::vector<double> range[2], level, stray; auto a = std::make_unique<Pattern>(), b = std::make_unique<Pattern>(), c = std::make_unique<Pattern>();
        const auto read = [](Pattern& p, const FactoryGroove& g, float humanize, bool hand, int speed = 1, float ghosts = 1, const Flair* f = nullptr) { readGroove(g.number, p, speed, kAsWritten, kAsWritten, f, ~0ull, humanize, ghosts, true); oneHat(p, factoryKit(g.kit), speed == 0 ? .6f : speed == 2 ? .15f : .3f); if (hand) timeHand(p, humanize, speed == 0 ? 2.f : speed == 2 ? .5f : 1.f); };
        const auto timing = [](const Pattern& p, int i) { return p.hit[i].pad < 64 && (kTimeOf[p.kit] >> p.hit[i].pad & 1); }; const auto dB = [](float v) { return 22.4 * std::log10(v); };
        const auto apart = [&](const Pattern& p) { std::vector<double> v; for (int i = 0; i < p.count; ++i) if (timing(p, i)) v.push_back(dB(p.hit[i].vel)); std::sort(v.begin(), v.end()); return v[v.size() * 9 / 10] - v[v.size() / 10]; };
        const auto power = [&](const Pattern& p) { double e = 0; for (int i = 0; i < p.count; ++i) if (timing(p, i)) e += std::pow(p.hit[i].vel, 2.24); return e / p.steps; };
        for (const FactoryGroove& g : kFactoryGrooves) {
            read(*a, g, 1, false); read(*b, g, 1, true); if (alike(*a, *b)) { plain += !kTimeOf[g.kit] || g.feel <= 0; continue; } ++with; if (!kTimeOf[g.kit] || g.feel <= 0) ++others;
            const int laps = b->steps / a->steps; if (playedOnce(g)) ++once, longer += laps != 1; else longer += b->steps != (g.steps == 48 ? 96 : 128);
            std::vector<std::array<float, 4>> x, y; for (int l = 0; l < laps; ++l) for (int i = 0; i < a->count; ++i) { const GrooveHit& h = a->hit[i]; (timing(*a, i) ? y : x).push_back({(float)h.pad, h.at + l * a->steps, h.vel, (float)(h.step + l * a->steps)}); }
            std::vector<std::array<float, 4>> x2, y2; for (int i = 0; i < b->count; ++i) { const GrooveHit& h = b->hit[i]; (timing(*b, i) ? y2 : x2).push_back({(float)h.pad, h.at, h.vel, (float)h.step}); off += h.at < 0 || h.at >= b->steps || h.vel < .05f || h.vel > 1; }
            const auto order = [](const std::array<float, 4>& p, const std::array<float, 4>& q) { return std::tie(p[0], p[3], p[1]) < std::tie(q[0], q[3], q[1]); }; for (auto* v : {&x, &y, &x2, &y2}) std::sort(v->begin(), v->end(), order);
            others += x != x2; lost += y.size() != y2.size(); double beside = 0; for (size_t i = 0; i < y.size() && i < y2.size(); ++i) { const double ms = (y2[i][1] - y[i][1]) * 15000 / g.bpm; beside += ms * ms; } stray.push_back(std::sqrt(beside / y.size()));
            const int bar = g.steps == 48 ? 12 : 16; std::vector<std::vector<int>> bars(b->steps / bar); for (int i = 0; i < b->count; ++i) if (timing(*b, i)) bars[b->hit[i].step / bar].insert(bars[b->hit[i].step / bar].end(), {b->hit[i].pad, b->hit[i].step % bar, (int)std::lround(b->hit[i].vel * 127)});
            for (size_t i = 0; i < bars.size(); ++i) for (size_t j = 0; j < i; ++j) if (bars[i].size() > 6 && bars[i] == bars[j]) { ++twins; if (where.empty()) where = std::string(" (") + g.name + ")"; }
            range[0].push_back(apart(*a)); range[1].push_back(apart(*b)); level.push_back(10 * std::log10(power(*b) / power(*a))); read(*c, g, 1, true); again += !alike(*b, *c);
            read(*a, g, 0, false); read(*b, g, 0, true); wholeBars(*b); moved += !alike(*a, *b); // Humanize at 0 %: as written, and it leaves at its own length
        }
        const auto mid = [](std::vector<double> v) { std::sort(v.begin(), v.end()); return v[v.size() / 2]; }; const auto [least, most] = std::minmax_element(level.begin(), level.end());
        std::snprintf(say, sizeof say, "in %d grooves a hand keeps the time over eight bars, no two of them alike%s, and in %d that a song plays once over their own (%d are not)", with - once, where.c_str(), once, longer); check(with > 1200 && once > 300 && !twins && !longer, say);
        std::snprintf(say, sizeof say, "its strokes lie %.1f dB apart, before %.1f, and %.1f ms beside their old places; together they are as loud as before (%+.2f dB, from %+.2f to %+.2f)", mid(range[1]), mid(range[0]), mid(stray), mid(level), *least, *most);
        check(mid(range[1]) > 6 && mid(range[1]) < 9 && mid(range[1]) > 1.5 * mid(range[0]) && mid(stray) > 2 && mid(stray) < 7 && std::fabs(mid(level)) < .2 && *least > -1.4 && *most < .1, say);
        std::snprintf(say, sizeof say, "no other drum changes (%d), no stroke is lost (%d) or out of bounds (%d), and the same groove is the same each time (%d are not); %d grooves of other kits, or played tight, have no such hand", others, lost, off, again, plain); check(!others && !lost && !off && !again && plain > 2300, say);
        std::snprintf(say, sizeof say, "Humanize at 0 %%: the groove as written, and at its own length in a piano roll (%d are not)", moved); check(!moved, say);
        { const FactoryGroove& g = kFactoryGrooves[grooveIndex(176)]; Flair f; f.on = kFlairNow; int steps[4]; bool stays = true; read(*a, g, 1, true); read(*b, g, 1, true, 1, .5f); for (int i = 0; i < a->count; ++i) stays &= a->count == b->count && a->hit[i].at == b->hit[i].at; // the Ghost notes knob deals nobody new strokes
            for (int s = 0; s < 3; ++s) { read(*c, g, 1, true, s); steps[s] = c->steps; } read(*c, g, 1, true, 1, 1, &f); steps[3] = c->steps; check(stays && steps[0] == 128 && steps[1] == 128 && steps[2] == 128 && steps[3] == 128, "eight bars at half and at double speed too, and with Flair"); }
        auto d = std::make_unique<Drums>(), o = std::make_unique<Drums>(); d->setSampleRate(sr); o->setSampleRate(sr); switchKit(*d, factoryKit(11)); { std::lock_guard<std::mutex> l(d->edit); d->setGroove(176); }
        const bool keeps = keepsItsGroove(*d) && d->groove.steps == 128; const auto was = as1015(*d); const bool old = loadState(*o, was.data(), was.size()) && !o->leans && o->places && o->ends; readGroove(176, *a, 1, kAsWritten, kAsWritten, nullptr, ~0ull, 1, 1, true); oneHat(*a, d->kit); placeHits(*a, d->kit, 1);
        const bool asWas = alike(*a, o->groove) && keepsItsGroove(*o), then = [&] { std::lock_guard<std::mutex> l(o->edit); o->kit.touch[THumanize] = .7f; o->regroove(); return o->groove.steps == 64; }(); switchKit(*o, factoryKit(20)); const bool now = o->leans && o->groove.steps == 128;
        check(keeps && old && asWas && then && now, "a project from 1.0.15 plays its groove as it did, until another groove comes in");
        d->setTempo(100); d->follow = false; d->grooveOn = true; std::vector<float> L(512), R(512); float* out[2] = {L.data(), R.data()}; bool on = true; double before = 0; for (int i = 0; i < 900; ++i) { { std::lock_guard<std::mutex> l(d->edit); d->kit.touch[THumanize] = i / 899.f; } d->render(out, 1, 512); const double at = d->grooveAt; on &= std::fabs(at - before - 512 * 100 / 15. / sr) < .01 || (i == 0); before = at; }
        check(on && d->groove.steps == 128, "Humanize moves while it plays, from 0 to 100 %: the groove goes on from where it was");
    }
    { // 1.1.0 (Eetu: "Yes, in all 46 grooves"): two hands play every groove of the drummers' kits, at every speed and with any deal of Flair; a project from before keeps its third hand
        char say[300]; int asked = 0, rest = 0, later = 0, still = 0, others = 0, deals = 0, helped = 0; auto a = std::make_unique<Pattern>(), b = std::make_unique<Pattern>();
        const auto held = [](const Pattern& p, int i) { for (uint64_t m : kHeldOf[p.kit]) if (p.hit[i].pad < 64 && (m >> p.hit[i].pad & 1)) return true; return false; };
        const auto third = [&](const Pattern& p, float slow) { int n = 0; const float w = .0249f * p.bpm / 15 * slow; for (int i = 0; i < p.count; ++i) if (held(p, i)) { int k = 0; for (int j = i; j < p.count && p.hit[j].at - p.hit[i].at < w; ++j) k += held(p, j); n += k > 2; } return n; };
        const auto rests = [&](const Pattern& p, const Pattern& q) { int j = 0; for (int i = 0; i < p.count; ++i) { const GrooveHit &h = p.hit[i], &k = q.hit[std::min(j, std::max(0, q.count - 1))]; if (j < q.count && h.pad == k.pad && h.at == k.at && h.vel == k.vel && h.len == k.len) ++j; else others += !held(p, i); } others += j != q.count; };
        for (const FactoryGroove& g : kFactoryGrooves) { const Kit kit = factoryKit(g.kit); readGroove(g.number, *a); oneHat(*a, kit); *b = *a; twoHands(*b); if (g.number < kNewVariations) asked += a->count != b->count, rest += a->count - b->count; else later += a->count != b->count; still += third(*b, 1) != 0; rests(*a, *b);
            if (!kHeldOf[g.kit][0]) continue; for (int speed : {0, 1, 2}) { Flair f; f.on = kFlairNow; f.seed = 7 + g.number; f.part[FHits].amount = 1; const float slow = speed == 0 ? 2.f : speed == 2 ? .5f : 1.f; readGroove(g.number, *a, speed, kAsWritten, kAsWritten, &f, ~0ull, 1, 1, true); oneHat(*a, kit); timeHand(*a, 1, slow); *b = *a; twoHands(*b, slow); ++deals; helped += a->count != b->count; still += third(*b, slow) != 0; rests(*a, *b); } }
        std::snprintf(say, sizeof say, "two hands play every groove: %d needed a third one, where %d strokes rest now, %d of the new variations, and %d of %d deals of Flair; %d still do, and %d other strokes changed", asked, rest, later, helped, deals, still, others); check(asked == 46 && rest == 142 && later == 4 && !still && !others && helped > 46, say);
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); switchKit(*d, factoryKit(9)); { std::lock_guard<std::mutex> l(d->edit); d->setGroove(147); } const int now = third(d->groove, 1); { std::lock_guard<std::mutex> l(d->edit); d->leans = false; d->setGroove(147); } check(!now && third(d->groove, 1), "a project from before plays such a groove as it did");
    }
    { // 1.0.15: the groove that plays is the one a project keeps. It is read for the kit's pads (what Flair may play, one hi-hat, who strikes what). After another kit, a cleared pad or a turned Choke it went on as it had been read, and was another one when the project was opened again
        const auto d = std::make_unique<Drums>(); d->setSampleRate(sr); int kits = 0, read = 0; char say[300]; std::string where;
        const auto turn = [&](const std::function<void(Kit&)>& change) { const std::lock_guard<std::mutex> l(d->edit); change(d->kit); if (!d->stale()) return false; d->regroove(); return true; };
        d->flair.on = kFlairNow; for (int k = 0; k < kNumFactoryKits; ++k) { const int number = kFactoryGrooves[firstGrooveOf((k + 9) % kNumFactoryKits)].number; switchKit(*d, factoryKit(k)); { const std::lock_guard<std::mutex> l(d->edit); d->setGroove(number); }
            switchKit(*d, factoryKit((k + 1) % kNumFactoryKits)); if (d->groove.number == number && keepsItsGroove(*d)) ++kits; else if (where.empty()) where = std::string(d->groove.name) + " on " + d->kit.name; }
        std::snprintf(say, sizeof say, "another kit under a groove from elsewhere: it is read for the new pads, as when the project is opened again (%d of %d %s)", kits, kNumFactoryKits, where.c_str()); check(kits == kNumFactoryKits, say);
        switchKit(*d, factoryKit(5)); { const std::lock_guard<std::mutex> l(d->edit); d->setGroove(5 * 16); } int open = -1; for (int i = 0; i < kPads; ++i) if (open < 0 && openHat(d->kit, i)) open = i;
        read += turn([](Kit& k) { k.pad[2] = Pad(); for (Sound& s : k.pad[2].layer) s.on = 0; }) && keepsItsGroove(*d); read += turn([&](Kit& k) { k.pad[open].fx.choke = 0; }) && keepsItsGroove(*d); read += turn([](Kit& k) { k.pad[4].fx.group = 1 + TunePerc; }) && keepsItsGroove(*d);
        const bool idle = !turn([](Kit& k) { k.pad[0].fx.level = -6; k.pad[0].fx.tune = 3; k.pad[4].layer[0].decay = .2f; k.touch[TShell] = .9f; }) && keepsItsGroove(*d); check(read == 3 && idle, "a cleared pad, a turned Choke and another Tuning are heard in the groove at once; a pad's sound leaves it alone");
    }
    std::printf("%d failed\n", failed); return failed != 0;
}
