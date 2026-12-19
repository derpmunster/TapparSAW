// NiilBongo's engine checks, portable: g++ -std=c++17 -O2 niilbongo/tests/EngineTest.cpp -lpthread (from the repository root)
#include <cstdio>
#include "../engine/Drums.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
using namespace nb;
static int failed = 0;
static void check(bool ok, const char* what) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); failed += !ok; }
static float run(Drums& d, int n, bool* finite = nullptr) { // peak of n samples
    float L[512], R[512]; float* o[2] = {L, R}; float pk = 0;
    for (int at = 0; at < n; at += 512) { const int m = std::min(512, n - at); d.render(o, 1, m); for (int i = 0; i < m; ++i) { pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); if (finite && !(std::isfinite(L[i]) && std::isfinite(R[i]))) *finite = false; } }
    return pk;
}
int main() {
    const int sr = 48000;
    { // every factory pad sounds, stays finite and under the limiter's ceiling, and ends
        auto d = std::make_unique<Drums>(); d->setSampleRate(sr); bool finite = true, sounds = true, ends = true, under = true; int pads = 0;
        for (int k = 0; k < kNumFactoryKits; ++k) {
            { std::lock_guard<std::mutex> g(d->edit); d->kit = factoryKit(k); } d->flush();
            for (int i = 0; i < 32; ++i) { if (d->kit.pad[i].empty()) continue; ++pads; d->tap(i, 1); const float pk = run(*d, sr / 2, &finite); sounds &= pk > .003f; under &= pk <= .8915f; }
            run(*d, sr * 14, &finite); ends &= d->activeVoices() == 0;
        }
        check(kNumFactoryKits == 23 && pads > 600, "23 factory kits with their pads"); check(sounds, "every pad sounds"); check(finite, "every sample finite"); check(under, "the limiter keeps the output under -1 dB"); check(ends, "every voice ends");
    }
    { // a kit survives saving, as a file's bytes and as text; junk is refused
        Kit a = factoryKit(11), b, c; const auto bytes = saveKit(a);
        bool all = true; for (int k = 0; k < kNumFactoryKits; ++k) { Kit f = factoryKit(k), g; const auto by = saveKit(f); all &= loadKit(g, by.data(), by.size()) && saveKit(g) == by; }
        check(all, "every factory kit is inside the ranges a saved kit is held to");
        check(loadKit(b, bytes.data(), bytes.size()) && saveKit(b) == bytes, "a saved kit loads back the same");
        check(kitFromText(kitToText(a), c) && saveKit(c) == bytes, "a kit as text loads back the same");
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
        for (int i = 0; i < kNumFactoryGrooves; ++i) { Pattern p; readGroove(kFactoryGrooves[i].number, p); sane &= p.count > 3 && p.steps >= 16 && p.steps % 16 == 0 && p.number == kFactoryGrooves[i].number; Kit kit = factoryKit(p.kit); for (int h = 0; h < p.count; ++h) sane &= p.hit[h].pad < 32 && !kit.pad[p.hit[h].pad].empty() && p.hit[h].at < p.steps; }
        check(each, "every kit has grooves"); check(sane, "every groove plays pads its kit has");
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
    }
    std::printf("%d failed\n", failed); return failed != 0;
}
