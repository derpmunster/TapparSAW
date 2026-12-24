// Tags and filters for the preset browser: what a preset is for (its role, the categories), the music styles it suits and the
// instrument it sounds most like. Built-in presets take theirs from PresetTags.h, own presets carry them in their file.
#pragma once
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "PresetCharacter.h"
#include "PresetTags.h"
#include "Presets.h"

namespace engine {

// Character words (since 1.11), from measuring the sound (dev/bench/character.cpp), never from guessing.
inline const char* const kTraits[] = {"Dark", "Bright", "Wide", "Moving", "Dirty", "Punchy", "Soft"};
constexpr int kNumTraits = (int)(sizeof kTraits / sizeof kTraits[0]);
enum Trait { TDark, TBright, TWide, TMoving, TDirty, TPunchy, TSoft };
// The words a measurement earns (tools/character_111.py has the marks). Brightness is ranked within the preset's role, so a bright
// bass is bright for a bass: the darkest and brightest fifth of each. Width, movement, dirt and punch use fixed marks.
inline uint32_t traitsOf(const Character& c) {
    uint32_t t = 0;
    if (c.bright <= 20) t |= 1u << TDark; if (c.bright >= 80) t |= 1u << TBright;
    if (c.wide >= 60) t |= 1u << TWide; if (c.motion >= 60) t |= 1u << TMoving; if (c.dirt >= 70) t |= 1u << TDirty;
    if (c.punch >= 75) t |= 1u << TPunchy; if (c.punch <= 20) t |= 1u << TSoft;
    return t;
}

struct Tags {
    int role = -1;          // a category, -1 when not known
    uint32_t styles = 0;    // bits of kStyles
    int like = -1;          // one of kLikes, -1 when not known
    bool sequence = false;  // plays a pattern of its own
    uint32_t traits = 0;    // bits of kTraits (since 1.11)
};

namespace browse {
inline std::string lower(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; } // no tolower(): a host's language must not touch the bytes of an ä
// What a name is searched by (1.17): small letters without their marks. So "äijä" finds "Äijä Bass", which it did not, "aija" does too, and it is the same whether the file's name has an ä as one letter or, from a Mac, as an a and its dots.
inline std::string plain(const std::string& s) {
    static const char base[] = "aaaaaaaceeeeiiiidnooooo*ouuuuytsaaaaaaaceeeeiiiidnooooo/ouuuuyty" // U+00C0 to U+00FF
        "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs"; // to U+017F
    static_assert(sizeof base == 193); std::string o; for (size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = (unsigned char)s[i], d = i + 1 < s.size() ? (unsigned char)s[i + 1] : 0; const bool pair = (d & 0xC0) == 0x80;
        if (pair && (c == 0xCC || (c == 0xCD && d < 0xB0))) ++i; // a mark by itself: it belongs to the letter before
        else if (pair && c >= 0xC3 && c <= 0xC5) o += base[(c - 0xC3) * 64 + (d - 0x80)], ++i;
        else o += c >= 'A' && c <= 'Z' ? (char)(c + 32) : (char)c; }
    return o;
}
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
        for (int i = 0; i < kNumTraits; ++i) if (browse::same(w, kTraits[i])) t.traits |= 1u << i;
    }
    return t;
}
inline std::string tagsText(const Tags& t) {
    std::string s; auto add = [&](const char* w) { if (!s.empty()) s += ", "; s += w; };
    if (t.role >= 0 && t.role < kNumCategories) add(kCategories[t.role]);
    for (int i = 0; i < kNumStyles; ++i) if (t.styles >> i & 1) add(kStyles[i]);
    if (t.like >= 0 && t.like < kNumLikes) add(kLikes[t.like]);
    if (t.sequence) add("Sequence");
    for (int i = 0; i < kNumTraits; ++i) if (t.traits >> i & 1) add(kTraits[i]);
    return s;
}

// The measured character of a built-in preset, or nullptr.
inline const Character* builtInCharacter(int preset) {
    static const std::vector<const Character*> all = [] {
        std::vector<const Character*> v(kNumPresets, nullptr);
        for (int i = 0; i < kNumPresets; ++i) for (const auto& c : kCharacter) if (!std::strcmp(c.name, kPresets[i].name)) { v[i] = &c; break; }
        return v;
    }();
    return preset >= 0 && preset < kNumPresets ? all[preset] : nullptr;
}
// The tags of a built-in preset: role and pattern from the preset, styles and likeness from PresetTags.h, character from PresetCharacter.h.
inline const Tags& builtInTags(int preset) {
    static const std::vector<Tags> all = [] {
        std::vector<Tags> v(kNumPresets);
        for (int i = 0; i < kNumPresets; ++i) {
            for (const auto& t : kPresetTags) if (!std::strcmp(t.name, kPresets[i].name)) { v[i] = parseTags(t.tags); break; }
            v[i].role = kPresets[i].category; v[i].sequence = kPresets[i].sequence;
            if (const Character* c = builtInCharacter(i)) v[i].traits = traitsOf(*c);
        }
        return v;
    }();
    static const Tags none;
    return preset >= 0 && preset < kNumPresets ? all[preset] : none;
}

// What the browser shows. In one list any chosen tag will do; across the lists every one must hold.
struct BrowseFilter {
    uint32_t roles = 0, styles = 0, likes = 0; // bits; 0 = all
    uint32_t traits = 0;                       // bits of kTraits (since 1.11): every one chosen must hold
    bool recent = false;                       // only what was loaded lately (since 1.11)
    int played = 0;                            // 0 both, 1 played only, 2 sequences only
    bool favourites = false;
    std::string query;                         // in the name or any tag, letters in any case, with or without their marks
    bool any() const { return roles || styles || likes || traits || recent || played || favourites || !query.empty(); }
};
enum BrowseList { ByRole, ByStyle, ByLike, ByTrait };

// `skip`: leave that list out, to count how many each of its tags would show with the others as they are.
inline bool browseMatch(const std::string& name, const Tags& t, bool favourite, const BrowseFilter& f, int skip = -1) {
    if (skip != ByRole && f.roles && !(t.role >= 0 && (f.roles >> t.role & 1))) return false;
    if (skip != ByStyle && f.styles && !(t.styles & f.styles)) return false;
    if (skip != ByLike && f.likes && !(t.like >= 0 && (f.likes >> t.like & 1))) return false;
    if (skip != ByTrait && (t.traits & f.traits) != f.traits) return false;
    if (f.played == 1 && t.sequence) return false;
    if (f.played == 2 && !t.sequence) return false;
    if (f.favourites && !favourite) return false;
    if (!f.query.empty()) {
        const std::string q = browse::plain(f.query), n = browse::plain(name), tags = browse::lower(tagsText(t)); size_t a = 0; // every word must be found
        while (a < q.size()) {
            size_t b = q.find(' ', a); if (b == std::string::npos) b = q.size();
            const std::string w = q.substr(a, b - a); a = b + 1; if (w.empty()) continue;
            if (n.find(w) == std::string::npos && tags.find(w) == std::string::npos) return false;
        }
    }
    return true;
}

} // namespace engine
