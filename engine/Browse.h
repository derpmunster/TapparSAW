// Tags and filters for the preset browser: what a preset is for (its role, the categories), the music styles it suits and the
// instrument it sounds most like. Built-in presets take theirs from PresetTags.h, own presets carry them in their file.
#pragma once
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "PresetTags.h"
#include "Presets.h"

namespace engine {

struct Tags {
    int role = -1;          // a category, -1 when not known
    uint32_t styles = 0;    // bits of kStyles
    int like = -1;          // one of kLikes, -1 when not known
    bool sequence = false;  // plays a pattern of its own
};

namespace browse {
inline std::string lower(std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; }
inline bool same(const std::string& a, const char* b) { return lower(a) == lower(b); }
}

// "Lead, Trance, Progressive, Supersaw, Sequence": any order, unknown words are skipped, so newer files still open.
inline Tags parseTags(const std::string& text) {
    Tags t; size_t a = 0;
    while (a <= text.size()) {
        size_t b = text.find(',', a); if (b == std::string::npos) b = text.size();
        std::string w = text.substr(a, b - a); a = b + 1;
        while (!w.empty() && w.front() == ' ') w.erase(0, 1);
        while (!w.empty() && w.back() == ' ') w.pop_back();
        if (w.empty()) continue;
        if (browse::same(w, "Sequence")) { t.sequence = true; continue; }
        for (int i = 0; i < kNumCategories; ++i) if (browse::same(w, kCategories[i])) t.role = i;
        for (int i = 0; i < kNumStyles; ++i) if (browse::same(w, kStyles[i])) t.styles |= 1u << i;
        for (int i = 0; i < kNumLikes; ++i) if (browse::same(w, kLikes[i])) t.like = i;
    }
    return t;
}
inline std::string tagsText(const Tags& t) {
    std::string s; auto add = [&](const char* w) { if (!s.empty()) s += ", "; s += w; };
    if (t.role >= 0 && t.role < kNumCategories) add(kCategories[t.role]);
    for (int i = 0; i < kNumStyles; ++i) if (t.styles >> i & 1) add(kStyles[i]);
    if (t.like >= 0 && t.like < kNumLikes) add(kLikes[t.like]);
    if (t.sequence) add("Sequence");
    return s;
}

// The tags of a built-in preset: role and pattern from the preset, styles and likeness from PresetTags.h.
inline const Tags& builtInTags(int preset) {
    static const std::vector<Tags> all = [] {
        std::vector<Tags> v(kNumPresets);
        for (int i = 0; i < kNumPresets; ++i) {
            for (const auto& t : kPresetTags) if (!std::strcmp(t.name, kPresets[i].name)) { v[i] = parseTags(t.tags); break; }
            v[i].role = kPresets[i].category; v[i].sequence = kPresets[i].sequence;
        }
        return v;
    }();
    static const Tags none;
    return preset >= 0 && preset < kNumPresets ? all[preset] : none;
}

// What the browser shows. In one list any chosen tag will do; across the lists every one must hold.
struct BrowseFilter {
    uint32_t roles = 0, styles = 0, likes = 0; // bits; 0 = all
    int played = 0;                            // 0 both, 1 played only, 2 sequences only
    bool favourites = false;
    std::string query;                         // in the name or any tag, letters in any case
    bool any() const { return roles || styles || likes || played || favourites || !query.empty(); }
};
enum BrowseList { ByRole, ByStyle, ByLike };

// `skip`: leave that list out, to count how many each of its tags would show with the others as they are.
inline bool browseMatch(const std::string& name, const Tags& t, bool favourite, const BrowseFilter& f, int skip = -1) {
    if (skip != ByRole && f.roles && !(t.role >= 0 && (f.roles >> t.role & 1))) return false;
    if (skip != ByStyle && f.styles && !(t.styles & f.styles)) return false;
    if (skip != ByLike && f.likes && !(t.like >= 0 && (f.likes >> t.like & 1))) return false;
    if (f.played == 1 && t.sequence) return false;
    if (f.played == 2 && !t.sequence) return false;
    if (f.favourites && !favourite) return false;
    if (!f.query.empty()) {
        const std::string q = browse::lower(f.query); size_t a = 0; // every word must be found
        while (a < q.size()) {
            size_t b = q.find(' ', a); if (b == std::string::npos) b = q.size();
            const std::string w = q.substr(a, b - a); a = b + 1; if (w.empty()) continue;
            if (browse::lower(name).find(w) == std::string::npos && browse::lower(tagsText(t)).find(w) == std::string::npos) return false;
        }
    }
    return true;
}

} // namespace engine
