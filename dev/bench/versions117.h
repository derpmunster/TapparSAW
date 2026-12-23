// Other versions of a preset without touching engine/Presets.h (1.17): a file, named in the environment as SYNTHS117, has a line for each.
//   Name|Setting=value|...              the preset itself plays with these changes
//   Name@word|Setting=value|...         one more version of it, called Name@word
// Values are plain, as in Presets.h. `Setting+=value` adds to what the preset has. Lines that start with # are skipped.
#pragma once
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include "engine/Instrument.h"
namespace versions {
struct Change { int p; float v; bool add; };
inline std::map<std::string, int> names() { std::ifstream f("engine/Params.h"); std::string t((std::istreambuf_iterator<char>(f)), {}), w; std::map<std::string, int> m; const size_t a = t.find("enum Param {") + 12, b = t.find("NumParams", a); bool note = false; int n = 0;
    for (size_t i = a; i < b; ++i) { if (t[i] == '/' && t[i + 1] == '/') note = true; if (t[i] == '\n') note = false; if (note) continue; if (std::isalnum((unsigned char)t[i])) w += t[i]; else if (t[i] == ',') { m[w] = n++; w.clear(); } } return m; }
inline int setting(const std::string& s) { static const auto m = names(); auto i = m.find(s); if (i == m.end()) { fprintf(stderr, "no setting %s\n", s.c_str()); std::exit(1); } return i->second; }
inline const std::map<std::string, std::vector<Change>>& all() {
    static const auto m = [] { std::map<std::string, std::vector<Change>> m; const char* f = std::getenv("SYNTHS117"); if (!f) return m; std::ifstream in(f); if (!in) { fprintf(stderr, "can't read %s\n", f); std::exit(1); } std::string l;
        while (std::getline(in, l)) { if (l.empty() || l[0] == '#') continue; std::stringstream s(l); std::string n, kv; std::getline(s, n, '|'); auto& c = m[n]; while (std::getline(s, kv, '|')) { const size_t e = kv.find('='); if (e == std::string::npos || !e) continue; const bool add = kv[e - 1] == '+'; c.push_back({setting(kv.substr(0, e - add)), (float)std::atof(kv.c_str() + e + 1), add}); } } return m; }();
    return m; }
inline std::vector<std::string> of(const std::string& preset) { std::vector<std::string> v{preset}; for (auto& c : all()) if (c.first.rfind(preset + "@", 0) == 0) v.push_back(c.first); return v; }
inline int preset(const std::string& version) { const std::string n = version.substr(0, version.find('@')); for (int i = 0; i < engine::kNumPresets; ++i) if (n == engine::kPresets[i].name) return i; fprintf(stderr, "no preset %s\n", n.c_str()); std::exit(1); }
inline void put(engine::Synth& s, const std::string& version) { auto c = all().find(version); if (c == all().end()) { if (version.find('@') == std::string::npos) return; fprintf(stderr, "no version %s\n", version.c_str()); std::exit(1); }
    for (auto& x : c->second) s.set(x.p, engine::toNorm(x.p, x.add ? engine::toReal(x.p, s.get(x.p)) + x.v : x.v)); }
}
