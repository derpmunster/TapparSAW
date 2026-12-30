// Tags and filters for the preset browser: what a preset is for (its role, the categories), the music styles it suits and the
// instrument it sounds most like. Built-in presets take theirs from PresetTags.h, own presets carry them in their file.
#pragma once
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "PresetCharacter.h"
#include "PresetTags.h"
#include "Presets.h"

namespace engine {

// Character words (since 1.11), from measuring the sound (dev/bench/character.cpp), never from guessing.
inline const char* const kTraits[] = {"Dark", "Bright", "Wide", "Moving", "Dirty", "Punchy", "Soft",
                                       "Warm", "Clear", "Steady", "Gritty", "Clean", "Spacious"}; // since 1.17, so that every preset has some
constexpr int kNumTraits = (int)(sizeof kTraits / sizeof kTraits[0]);
inline constexpr int kFamily[] = {0, 0, 3, 2, 1, 4, 4, 0, 0, 2, 1, 0, 3}; // of kTraits, each word's color in the window (1.19): 0 tone, 1 grit, 2 movement, 3 space, 4 touch
enum Trait { TDark, TBright, TWide, TMoving, TDirty, TPunchy, TSoft, TWarm, TClear, TSteady, TGritty, TClean, TSpacious };
inline constexpr int kTelling[] = {TDirty, TMoving, TWide, TPunchy, TSoft, TBright, TDark, TWarm, TGritty, TSpacious, TClear, TSteady, TClean}; // which to name first where there is room for two
// The words a measurement earns (tools/character_111.py has the marks). Brightness is ranked within the preset's role, so a bright
// bass is bright for a bass: the darkest and brightest fifth of each. Width, movement, dirt and punch use fixed marks.
inline uint32_t traitsOf(const Character& c) {
    uint32_t t = 0;
    if (c.bright <= 20) t |= 1u << TDark; if (c.bright >= 80) t |= 1u << TBright;
    if (c.wide >= 60) t |= 1u << TWide; if (c.motion >= 60) t |= 1u << TMoving; if (c.dirt >= 70) t |= 1u << TDirty;
    if (c.punch >= 75) t |= 1u << TPunchy; if (c.punch <= 20) t |= 1u << TSoft;
    if (c.bright > 20 && c.bright <= 45) t |= 1u << TWarm; if (c.bright >= 55 && c.bright < 80) t |= 1u << TClear; if (c.motion <= 12) t |= 1u << TSteady; if (c.dirt >= 25 && c.dirt < 70) t |= 1u << TGritty; if (c.dirt == 0) t |= 1u << TClean;
    return t;
}

enum { PlaysSteps, PlaysArp, PlaysPhrase, kNumPlays };
inline const char* const kPlays[kNumPlays] = {"Sequence", "Arpeggio", "Axechops"}; // the steps written on the Sequencer tab, the arpeggiator, or a phrase

struct Tags {
    int role = -1;          // a category, -1 when not known
    uint32_t styles = 0;    // bits of kStyles
    int like = -1;          // one of kLikes, -1 when not known
    bool sequence = false;  // plays by itself while a key is held
    int plays = PlaysSteps; // and then what (since 1.21): one of kPlays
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
inline std::string joined(const std::string& s) { std::string o; for (char c : s) if (c != ' ' && c != '-') o += c; return o; }
// How a word begins that players type for what is called otherwise here (1.17), without blanks and hyphens, and what is looked for then as well.
struct OtherWord { const char *typed, *here; };
inline const OtherWord kOtherWords[] = {
    {"303", "acid"}, {"tb303", "acid"}, {"dnb", "drum & bass"}, {"d&b", "drum & bass"}, {"bassline", "bass"}, {"psytrance", "psy"}, {"gabber", "hardstyle"}, {"hardcore", "hardstyle"},
    {"80s", "synthwave"}, {"eighties", "synthwave"}, {"retro", "synthwave"}, {"chiptune", "chip"}, {"8bit", "chip"}, {"16bit", "chip"}, {"game", "chip"}, {"video", "chip"}, {"console", "chip"}, {"lounge", "chillout"}, {"downtempo", "chillout"},
    {"atmos", "ambient"}, {"soundscape", "ambient"}, {"texture", "ambient"}, {"film", "cinematic"}, {"orchestra", "cinematic"},
    {"vocal", "voice"}, {"vox", "voice"}, {"singer", "voice"}, {"rhodes", "tine piano"}, {"wurli", "reed piano"}, {"dx7", "fm"}, {"d50", "digital"}, {"jd800", "digital"}, {"ppg", "wavetable"}, {"hammond", "organ"}, {"leslie", "rotary"}, {"clavi", "clav"}, {"cp70", "electric grand"}, {"cp80", "electric grand"}, {"keyboard", "keys"},
    {"detune", "supersaw"}, {"unison", "supersaw"}, {"pump", "sidechain"}, {"sidechain", "pumping"}, {"90s", "rave"}, {"distort", "dirty"}, {"overdr", "dirty"}, {"effect", "fx"}, {"sfx", "fx"}, {"uplifter", "riser"}, {"sequencer", "sequence"}, {"pattern", "sequence"}, {"axechop", "lick"}, {"analogue", "analog"}, {"vintage", "analog"}, {"moog", "analog"}, {"minimoog", "analog"}, {"juno", "analog"}, {"jupiter", "analog"}, {"polysix", "analog"}, {"ms20", "analog"}, {"sh101", "analog"}, {"harbour", "harbor"}, {"parlour", "parlor"}};
// What was typed, word by word. Every word must be found, in any order. A word in the plural finds the singular ("pads", "basses"), unless it is one of our own ("strings"),
// blanks and hyphens make no difference ("hip-hop", "hiphop", "supersaw"), and "and" may stand for "&" or be left out. Until 1.17 all of these found nothing.
struct Typed {
    struct Word { std::string as, one, close, here; };
    std::vector<Word> words;
    template <class Own> Typed(const std::string& query, Own own) {
        std::string q = plain(query); size_t a = 0; for (const char* two : {"8 bit", "16 bit", "hip hop"}) if (a = q.find(two); a != std::string::npos) q.erase(q.find(' ', a), 1); a = 0; // one word in two: "hip" and "hop" would find a chip in a shop
        while (a < q.size()) {
            size_t b = q.find(' ', a); if (b == std::string::npos) b = q.size();
            Word w; w.as = q.substr(a, b - a); a = b + 1; if (w.as.empty()) continue;
            const size_t n = w.as.size(); w.close = joined(w.as); if (w.close.size() < 4) w.close.clear();
            if (n > 3 && w.as.back() == 's' && !own(w.as)) w.one = w.as.substr(0, n - (n > 5 && w.as[n - 2] == 'e' && w.as[n - 3] == 's' ? 2 : 1));
            for (const auto& o : kOtherWords) if (joined(w.as).rfind(o.typed, 0) == 0) { w.here = o.here; break; }
            words.push_back(w);
        }
        if (words.size() > 1) words.erase(std::remove_if(words.begin(), words.end(), [](const Word& w) { return w.as == "and" || w.as == "&"; }), words.end());
    }
    bool in(const std::string& text) const { // as plain() makes it
        std::string close; auto has = [&](const std::string& w) { return !w.empty() && text.find(w) != std::string::npos; };
        for (const auto& w : words) {
            if (has(w.as) || has(w.one) || has(w.here)) continue;
            if (w.close.empty()) return false;
            if (close.empty()) close = joined(text);
            if (close.find(w.close) == std::string::npos) return false;
        }
        return true;
    }
};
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
        if (browse::same(w, kPlays[PlaysArp])) { t.plays = PlaysArp; continue; } // beside "Sequence", which an older version knows
        if (browse::same(w, kPlays[PlaysPhrase])) { t.plays = PlaysPhrase; continue; }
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
    if (t.sequence) { add("Sequence"); if (t.plays != PlaysSteps) add(kPlays[t.plays]); }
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
// What the measuring can't tell apart (1.17): a note that only dies away is not a moving one, and a pure tone's few new overtones are not dirt.
inline void settle(int preset, uint32_t& traits) {
    float v[NumParams]; applyPreset(preset, [&](int p, float x) { v[p] = toReal(p, x); });
    if (v[InsModel] > .5f) return; const bool moves = v[SeqOn] > .5f || v[MMode] > .5f || v[LFilter] > .05f || v[LPitch] > 20 || v[LPwm] > .1f || v[PhMix] > .15f || (v[L2To] > .5f && std::fabs(v[L2Amt]) > .05f) || (v[L3To] > .5f && std::fabs(v[L3Amt]) > .05f) || v[AAtt] > 400 || v[FAtt] > 400;
    if (v[ASus] < .1f && !moves) traits &= ~(1u << TMoving); if (v[DistMix] * v[DistDrive] < .06f && v[FDrive] < .35f && traits >> TDirty & 1) traits = (traits & ~(1u << TDirty)) | 1u << TGritty;
}
// The tags of a built-in preset: role and pattern from the preset, styles and likeness from PresetTags.h, character from PresetCharacter.h.
inline const Tags& builtInTags(int preset) {
    static const std::vector<Tags> all = [] {
        std::vector<Tags> v(kNumPresets);
        for (int i = 0; i < kNumPresets; ++i) {
            for (const auto& t : kPresetTags) if (!std::strcmp(t.name, kPresets[i].name)) { v[i] = parseTags(t.tags); break; }
            v[i].role = kPresets[i].category; v[i].sequence = kPresets[i].sequence;
            if (v[i].sequence && !*kPresets[i].pattern) v[i].plays = PlaysPhrase; // it opens with a phrase of its own name
            for (const auto& kv : kPresets[i].set) if (kv.first == SeqMode && kv.second > .5f) v[i].plays = PlaysArp;
            if (const Character* c = builtInCharacter(i)) v[i].traits = traitsOf(*c);
            for (const auto& kv : kPresets[i].set) if ((kv.first == RvMix && kv.second >= .28f) || (kv.first == DlMix && kv.second >= .25f)) v[i].traits |= 1u << TSpacious;
            settle(i, v[i].traits);
        }
        return v;
    }();
    static const Tags none;
    return preset >= 0 && preset < kNumPresets ? all[preset] : none;
}

// What else a built-in preset may be looked for by (1.17), beside its name and tags: the group it was made for, its instrument, and how it plays. Only searched, never shown.
inline const std::string& builtInWords(int preset) {
    static const std::vector<std::string> all = [] {
        std::vector<std::string> v(kNumPresets);
        for (int i = 0; i < kNumPresets; ++i) {
            const Preset& p = kPresets[i]; std::string& s = v[i]; auto add = [&](const char* w) { (s += ", ") += w; };
            auto at = [&](int k) { for (const auto& [what, value] : p.set) if (what == k) return value; return 0.f; };
            if (const int k = (int)at(InsModel)) { // the groups of real instruments say less than the instrument
                add(kInstruments[k]);
                if (k <= 6) add(k <= 3 ? "electric piano, e-piano" : "acoustic piano"); else if (k == 7 || k == 8 || k == 25 || k == 26) add("acoustic guitar"); else if (k >= 27 && k <= 29) add("electric guitar"); else if (k == 33) add("electric bass");
                if (k == 36) add("drawbar organ"); if (k == 38) add("electric piano"); // 1.25
                if (k >= 34 && p.sub) add(p.sub); // the FM instruments are synths too (1.24)
            } else if (p.sub) add(p.sub);
            if (at(O1Wave) == 5 || at(O2Wave) == 6 || at(O3Wave) == 6) add("wavetable"); // 1.24
            if (at(ChType) == kRotary && at(ChMix) > 0) add("rotary speaker"); // 1.25
            if (p.morph >= 55 && p.morph <= 57) add("orchestra hit");
            if (at(SeqMode) > 0) add("arpeggio, arpeggiator"); else if (p.sequence && !*p.pattern) add("lick, riff"); // it opens with a phrase of its own name
            if (const float k = at(VMode); k > 0) add(k > 1 ? "mono, legato" : "mono");
            if (at(Glide) > 0) add("glide, portamento");
            for (int l : {(int)L2Wave, (int)L3Wave}) if (const float wave = at(l), to = at(l + 3); (wave == 2 || wave == 5) && at(l + 1) == 6 && (to == 16 || to == 25)) { add("sidechain, pumping"); break; } // a saw on every beat turns it down
            s = browse::plain(s);
        }
        return v;
    }();
    static const std::string none;
    return preset >= 0 && preset < kNumPresets ? all[preset] : none;
}

// What the browser shows. In one list any chosen tag will do; across the lists every one must hold.
struct BrowseFilter {
    uint32_t roles = 0, styles = 0, likes = 0; // bits; 0 = all
    uint32_t traits = 0;                       // bits of kTraits (since 1.11): every one chosen must hold
    bool recent = false;                       // only what was loaded lately (since 1.11)
    int played = 0;                            // 0 all, 1 what you play yourself, 2 and on only one of kPlays
    bool favourites = false;
    std::string query;                         // in the name, any tag or builtInWords(), letters in any case, with or without their marks
    bool any() const { return roles || styles || likes || traits || recent || played || favourites || !query.empty(); }
};
enum BrowseList { ByRole, ByStyle, ByLike, ByTrait };
inline browse::Typed typedWords(const std::string& query) { // the words of our own tags are what they are: "strings" are no Twelve-String
    return browse::Typed(query, [](const std::string& w) { auto in = [&](const char* const* list, int n) { for (int i = 0; i < n; ++i) if (browse::lower(list[i]).find(w) != std::string::npos) return true; return false; };
        return in(kCategories, kNumCategories) || in(kStyles, kNumStyles) || in(kLikes, kNumLikes) || in(kTraits, kNumTraits); });
}

inline std::string searchedIn(const std::string& name, Tags t, const std::string& also = {}) { if (t.plays == PlaysPhrase) t.plays = PlaysSteps; return browse::plain(name) + ", " + browse::lower(tagsText(t)) + also; } // "chop" means a name, not every phrase of Axechops; `also`: builtInWords(), an own preset has none
// `skip`: leave that list out, to count how many each of its tags would show with the others as they are.
inline bool browseMatch(const std::string& name, const Tags& t, bool favourite, const BrowseFilter& f, int skip = -1, const std::string& also = {}) {
    if (skip != ByRole && f.roles && !(t.role >= 0 && (f.roles >> t.role & 1))) return false;
    if (skip != ByStyle && f.styles && !(t.styles & f.styles)) return false;
    if (skip != ByLike && f.likes && !(t.like >= 0 && (f.likes >> t.like & 1))) return false;
    if (skip != ByTrait && (t.traits & f.traits) != f.traits) return false;
    if (f.played == 1 && t.sequence) return false;
    if (f.played >= 2 && !(t.sequence && t.plays == f.played - 2)) return false;
    if (f.favourites && !favourite) return false;
    return f.query.empty() || typedWords(f.query).in(searchedIn(name, t, also));
}

} // namespace engine
