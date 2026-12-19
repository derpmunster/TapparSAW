// Damaged preset files, packs and pasted preset text must be refused or read, never crash.
#include <cstdio>
#include <memory>
#include "engine/Instrument.h"
#include "engine/PresetFile.h"
using namespace engine;
struct Dice { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } };
int main(int argc, char** argv) {
    const int rounds = argc > 1 ? atoi(argv[1]) : 20000; Dice g{99}; int read = 0, bad = 0; auto ins = std::make_unique<Instrument>();
    std::vector<std::vector<uint8_t>> one; std::vector<std::string> texts; std::vector<PackEntry> es;
    for (int p : {3, 77, 210, 335, 480, 640}) { auto a = std::make_unique<Instrument>(); a->loadPreset(p); PresetMeta m{"My pads", "Somebody", "a note", "Pad, Trance"}; one.push_back(presetFile(a->save(), m)); es.push_back({one.back()}); texts.push_back(presetText(*a)); }
    const auto pack = packFile(es, {"Pack", "Me", "", ""});
    for (int r = 0; r < rounds; ++r) {
        const int kind = r % 3;
        if (kind < 2) {
            std::vector<uint8_t> d = kind ? pack : one[g.u() % one.size()]; const int how = g.u() % 4;
            if (how == 0) d.resize(g.u() % (d.size() + 1)); else if (how == 1) for (int k = 0, n = 1 + g.u() % 20; k < n; ++k) d[g.u() % d.size()] = (uint8_t)g.u();
            else if (how == 2) { const uint32_t v[] = {0xFFFFFFFFu, 0x7FFFFFFFu, 0x80000000u, 0xFFFFu, 65536u, 0u}; for (int k = 0; k < 3; ++k) { const size_t at = g.u() % (d.size() - 4); std::memcpy(&d[at], &v[g.u() % 6], 4); } }
            else { const size_t at = d.size() - 1 - g.u() % std::min<size_t>(d.size() - 1, 300); for (size_t i = at; i < d.size(); ++i) d[i] = (uint8_t)g.u(); } // the notes at the end
            if (d.empty()) d.push_back(0);
            if (isPack(d.data(), d.size())) { std::vector<PackEntry> s; PresetMeta m; if (readPack(d.data(), d.size(), s, m)) for (auto& e : s) { PresetMeta mm; const size_t n = splitPreset(e.file.data(), e.file.size(), mm); read += ins->load(e.file.data(), n); cleanName(mm.category); } }
            else { PresetMeta m; const size_t n = splitPreset(d.data(), d.size(), m); if (n > d.size()) { ++bad; printf("FAIL  split past the end\n"); } read += ins->load(d.data(), n); cleanName(m.category); cleanName(m.author); }
        } else {
            std::string t = texts[g.u() % texts.size()]; const int how = g.u() % 4;
            if (how == 0) t.resize(g.u() % (t.size() + 1)); else if (how == 1) for (int k = 0, n = 1 + g.u() % 10; k < n; ++k) t[g.u() % t.size()] = (char)g.u();
            else if (how == 2) { std::vector<uint8_t> raw; for (int k = 0, n = g.u() % 400; k < n; ++k) raw.push_back((uint8_t)g.u()); t = std::string(kTextMark) + engine::pf::base64(raw); }
            else t.insert(g.u() % t.size(), "\r\n  ");
            std::vector<uint8_t> st; if (fromPresetText(t, st)) read += ins->load(st.data(), st.size());
        }
    }
    float L[256], R[256]; ins->synth.setSampleRate(48000); ins->synth.render(L, R, 256);
    printf("%d rounds, %d read, %d failed\n", rounds, read, bad); return bad;
}
