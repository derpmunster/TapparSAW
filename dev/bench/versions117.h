// Other versions of a preset without touching engine/Presets.h (1.17): a file, named in the environment as SYNTHS117, has a line for each.
//   Name|Setting=value|...              the preset itself plays with these changes
//   Name@word|Setting=value|...         one more version of it, called Name@word
// Values are plain, as in Presets.h. `Setting+=value` adds to what the preset has. Lines that start with # are skipped. A sound that is all new is a version of Init: Init@Its Name|...
// Four more words take what a preset has besides settings, written as in Presets.h: Pattern=0! . 12~, Wave=5, Morph=3, Order=DPC
// A fifth, Kind=2, is the category a new sound will have (0 bass, 1 synth, 2 lead ...): the benches play it accordingly.
// A sixth, Phrase=Saddle Lead, puts one of Axechops' phrases or licks on the keys.
// A seventh, Home=-1, leaves Morph's body out of Cutoff's reach, as it was until 1.20.
// Two trials of 2027-01-02: Saw=1 puts the chainsaw in place of the Distortion Type, Follow=.8 lets Cutoff open the grit (engine/Effects.h).
#pragma once
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "engine/Instrument.h"
namespace versions {
struct Change { int p; float v; bool add; std::string text; }; // p below 0: what is no setting
enum { Pattern = -1, OwnWave = -2, OwnMorph = -3, Order = -4, Kind = -5, Phrase = -7, Home = -8, Saw = -9, Follow = -10 };
inline std::map<std::string, int> names() { std::ifstream f("engine/Params.h"); std::string t((std::istreambuf_iterator<char>(f)), {}), w; std::map<std::string, int> m; const size_t a = t.find("enum Param {") + 12, b = t.find("NumParams", a); bool note = false; int n = 0;
    for (size_t i = a; i < b; ++i) { if (t[i] == '/' && t[i + 1] == '/') note = true; if (t[i] == '\n') note = false; if (note) continue; if (std::isalnum((unsigned char)t[i])) w += t[i]; else if (t[i] == ',') { m[w] = n++; w.clear(); } } return m; }
inline int setting(const std::string& s) { static const auto m = names(); auto i = m.find(s); if (i == m.end()) { fprintf(stderr, "no setting %s\n", s.c_str()); std::exit(1); } return i->second; }
inline const std::map<std::string, std::vector<Change>>& all() {
    static const auto m = [] { std::map<std::string, std::vector<Change>> m; const char* f = std::getenv("SYNTHS117"); if (!f) return m; std::ifstream in(f); if (!in) { fprintf(stderr, "can't read %s\n", f); std::exit(1); } std::string l;
        while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; std::stringstream s(l); std::string n, kv; std::getline(s, n, '|'); auto& c = m[n]; while (std::getline(s, kv, '|')) { const size_t e = kv.find('='); if (e == std::string::npos || !e) continue; const bool add = kv[e - 1] == '+'; const std::string key = kv.substr(0, e - add), text = kv.substr(e + 1);
            c.push_back({key == "Pattern" ? Pattern : key == "Wave" ? OwnWave : key == "Morph" ? OwnMorph : key == "Order" ? Order : key == "Kind" ? Kind : key == "Phrase" ? Phrase : key == "Home" ? Home : key == "Saw" ? Saw : key == "Follow" ? Follow : setting(key), (float)std::atof(text.c_str()), add, text}); } } return m; }();
    return m; }
inline std::vector<std::string> of(const std::string& preset) { std::vector<std::string> v{preset}; for (auto& c : all()) if (c.first.rfind(preset + "@", 0) == 0) v.push_back(c.first); return v; }
inline int preset(const std::string& version) { const std::string n = version.substr(0, version.find('@')); for (int i = 0; i < engine::kNumPresets; ++i) if (n == engine::kPresets[i].name) return i; fprintf(stderr, "no preset %s\n", n.c_str()); std::exit(1); }
inline int kind(const std::string& version) { auto c = all().find(version); if (c != all().end()) for (auto& x : c->second) if (x.p == Kind) return (int)x.v; return engine::kPresets[preset(version)].category; }
inline void put(engine::Synth& s, const std::string& version) { auto c = all().find(version); if (c == all().end()) { if (version.find('@') == std::string::npos) return; fprintf(stderr, "no version %s\n", version.c_str()); std::exit(1); }
    s.trialParts().trialSaw = false; s.trialParts().trialFollow = 0; bool open = false; struct AtEnd { engine::Synth& s; bool& open; ~AtEnd() { s.home = open ? -1 : s.get(engine::Cutoff); } } atEnd{s, open}; // a finished preset is at home where its Cutoff is
    for (auto& x : c->second)
        if (x.p == Kind) continue;
        else if (x.p == Home) open = true;
        else if (x.p == Saw) s.trialParts().trialSaw = x.v > 0;
        else if (x.p == Follow) s.trialParts().trialFollow = x.v;
        else if (x.p == Phrase) { engine::ChopSettings c; c.on = 1; c.chop = -1; for (int i = 0; i < engine::kNumChops; ++i) if (x.text == engine::kChops[i].name) c.chop = i; if (c.chop < 0) { fprintf(stderr, "no phrase %s\n", x.text.c_str()); std::exit(1); } s.setChops(c); }
        else if (x.p >= 0) { const float v = x.add ? engine::toReal(x.p, s.get(x.p)) + x.v : x.v; const engine::ParamInfo& i = engine::kParams[x.p]; // a choice past the end of its list would quietly be the last one (1.24)
            if (i.kind == engine::Kind::Choice && (v < i.lo || v > i.hi)) { fprintf(stderr, "%s: %s has no choice %g, the last is %g\n", version.c_str(), i.id, v, i.hi); std::exit(1); } s.set(x.p, engine::toNorm(x.p, v)); }
        else if (x.p == Pattern) { engine::Step steps[engine::kSeqSteps]; engine::parsePattern(x.text.c_str(), steps); for (int i = 0; i < engine::kSeqSteps; ++i) s.setStep(i, steps[i]); }
        else if (x.p == OwnWave) { for (int o = 0; o < 2; ++o) s.waves[o].set(engine::presetWave((int)x.v)); }
        else if (x.p == OwnMorph) s.imprint.set(engine::builtInImprint((int)x.v - 1));
        else { uint8_t some[engine::kNumFx]; int n = 0; for (char ch : x.text) if (size_t at = std::string("DPCERXQ").find(ch); at < 7 && n < engine::kNumFx) some[n++] = (uint8_t)at; s.setFxOrder(engine::fillOrder(some, n)); } }
}
