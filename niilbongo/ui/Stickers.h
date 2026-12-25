// The window's type, and the stickers on the pads (1.0.13): one designed sticker for each family of drum, its die-cut shape,
// and its lettering fitted line by line to that shape. Nothing here draws, so a test can check the name of every pad of every
// kit (tests/StickerTest.cpp). The colours live with the looks in DrumPanel.cpp.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cwctype>
#include <string>
#include <utility>
#include <vector>

// Type: five sizes, the same as TapparSAW's. Small inside displays and under the pads, Body for every label, button and value,
// Title for groups and longer pad names, Lead for the pad's and the kit's names and for the stickers, Figure for AGGRO's number.
namespace type {
static constexpr float Small = 11, Body = 13, Title = 15, Lead = 18, Figure = 22;
// How wide a line comes out, so a page can fit it before drawing: the Medium weight's own letter widths, in thousandths of the size (SemiBold is 1 % wider).
// 1.0.15: Chinese, Japanese and Korean letters are as wide as they are high, and so is a sign that Windows keeps in two halves (a smiley).
static const uint16_t kWide[95] = {212, 272, 411, 605, 537, 857, 637, 230, 303, 303, 475, 540, 263, 360, 264, 380, 540, 540, 540, 540, 540, 540, 540, 540, 540, 540, 278, 278, 540, 540, 540, 440, 808, 596, 595, 573, 617, 536, 515, 635, 644, 377, 481, 598, 465, 735, 645, 640, 568, 640, 592, 538, 521, 619, 570, 840, 578, 553, 534, 293, 380, 293, 540, 505, 540, 497, 535, 460, 535, 501, 314, 486, 525, 244, 245, 497, 260, 796, 525, 506, 535, 535, 347, 446, 328, 525, 464, 723, 477, 470, 440, 322, 323, 322, 540};
inline float width(const std::wstring& s, float size, bool bold = false) { int n = 0; for (wchar_t c : s) n += c >= 32 && c < 127 ? kWide[c - 32] : c == 0xB7 ? 308 : c == 0x2026 ? 766 : c == 0x2039 || c == 0x203A ? 300 : c < 0x1100 ? 600 : c >= 0xD800 && c < 0xE000 ? 500 : 1000; return n * size / 1000 * (bold ? 1.01f : 1.f); }
static constexpr float kSpare = 1.04f; // what a line is given to spare: hinting can widen small letters a little
}
inline std::wstring fit(const std::wstring& s, float size, float w, bool bold = false) { // cuts what cannot fit, with an ellipsis
    w /= type::kSpare; if (type::width(s, size, bold) <= w) return s; std::wstring t = s; while (!t.empty() && type::width(t, size, bold) + size * .77f > w) t.pop_back(); while (!t.empty() && (t.back() == L' ' || (t.back() >= 0xD800 && t.back() < 0xDC00))) t.pop_back(); return t + L"\x2026"; } // never half a sign

namespace stickers {
enum Family { FKick, FSnare, FHat, FTom, FCymbal, FPerc, FEffect, FOwn, FHit, FTone, kFamilies }; // the last two: 1.1.0, the cinematic kits
struct Pt { float x, y; };

// A family's die-cut shape around (cx, cy); r is about half its height. Straight sides and round corners, as a cutter follows them.
inline void outline(std::vector<Pt>& v, int fam, float cx, float cy, float r) {
    v.clear(); auto put = [&](float x, float y) { v.push_back({cx + x * r, cy + y * r}); }; const float tau = 6.28318531f;
    auto box = [&](float hx, float hy, float c) { const float o[4][2] = {{hx - c, hy - c}, {c - hx, hy - c}, {c - hx, c - hy}, {hx - c, c - hy}}; // corners rounded by c
        for (int q = 0; q < 4; ++q) for (int i = 0; i <= 6; ++i) { const float a = 1.5707963f * (q + i / 6.f); put(o[q][0] + std::cos(a) * c, o[q][1] + std::sin(a) * c); } };
    switch (fam) {
        case FKick: for (int i = 0; i < 48; ++i) { const float a = tau * i / 48; put(std::cos(a), std::sin(a)); } break;                                    // a bass drum's head
        case FSnare: put(-.94f, -.88f); put(.94f, -.88f); put(.94f, .12f); put(.6f, .64f); put(0, .98f); put(-.6f, .64f); put(-.94f, .12f); break;            // a crest
        case FHat: put(-1.2f, 0); put(-.8f, -.66f); put(.8f, -.66f); put(1.2f, 0); put(.8f, .66f); put(-.8f, .66f); break;                                  // a pair of hats, edge on
        case FTom: for (int i = 0; i < 8; ++i) { const float a = tau * (i + .5f) / 8; put(std::cos(a) * 1.06f, std::sin(a) * 1.06f); } break;              // every tom alike
        case FCymbal: for (int i = 0; i < 96; ++i) { const float a = tau * i / 96, k = 1 + .045f * std::cos(16 * a); put(std::cos(a) * 1.16f * k, std::sin(a) * .98f * k); } break; // a hammered edge
        case FPerc: box(1.18f, .84f, .42f); break;                                                                                                      // a round-cornered ticket
        case FEffect: put(-1.22f, -.6f); put(1.22f, -.6f); put(1.0f, 0); put(1.22f, .6f); put(-1.22f, .6f); put(-1.0f, 0); break;                          // a banner, its ends cut
        case FHit: for (int i = 0; i < 32; ++i) { const float a = tau * (i + .5f) / 32, k = i & 1 ? 1 : .9f; put(std::cos(a) * 1.24f * k, std::sin(a) * 1.08f * k); } break;      // a blow: sixteen short points
        case FTone: put(-1.12f, .92f); for (int i = 0; i <= 24; ++i) { const float a = tau / 2 * (1 + i / 24.f); put(std::cos(a) * 1.12f, std::sin(a) * .78f - .2f); } put(1.12f, .92f); break; // an arch, as a bell hangs in one
        default: box(1.2f, .76f, .12f);                                                                                                                   // a plain label
    }
}
// How wide the shape is at height y, both in units of r: the room a line of letters has there.
inline float halfWidth(const std::vector<Pt>& v, float y) {
    float w = 0; for (size_t i = 0; i < v.size(); ++i) { const Pt a = v[i], b = v[(i + 1) % v.size()]; if ((a.y - y) * (b.y - y) > 0 || a.y == b.y) continue; w = std::max(w, std::fabs(a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y))); }
    return w;
}

// The name on a sticker: capitals, at the largest of three sizes that fits, on one, two or three lines broken at spaces. Only a word
// longer than any line is broken inside, where a reader would break it. What still cannot fit is cut, and the hint line shows it whole.
struct Lettering { std::wstring line[3]; int lines = 0; float size = type::Lead; bool cut = false; };
inline float lineHeight(const Lettering& L) { return L.size * (L.lines > 2 ? 1.f : 1.06f); }
inline float rise(int fam) { return fam == FSnare ? -.1f : fam == FTone ? .06f : 0; } // the crest narrows to its point: its words sit a little higher
inline bool vowel(wchar_t c) { return c == L'A' || c == L'E' || c == L'I' || c == L'O' || c == L'U' || c == L'Y' || c == 0xC4 || c == 0xD6 || c == 0xC5; }
inline size_t hyphenAt(const std::wstring& w) { // between two consonants that are not one sound, else after a vowel, near the middle
    size_t best = std::wstring::npos; float score = 1e9f; const float mid = w.size() / 2.f;
    for (size_t k = 3; k + 3 <= w.size(); ++k) { const wchar_t a = w[k - 1], b = w[k]; if (!std::iswalpha(a) || !std::iswalpha(b)) continue;
        const bool pair = (a == L'C' && b == L'K') || (b == L'H' && std::wcschr(L"CSTPKGDB", a)); // one sound: CK, CH, SH, TH, PH, and the aspirates of KH, GH, DH, BH
        const float sc = (!vowel(a) && !vowel(b) && !pair ? 0.f : vowel(a) && !vowel(b) ? 1.5f : 9.f) + std::fabs(k - mid); if (sc < score) { score = sc; best = k; } }
    return score < 9 ? best : std::wstring::npos;
}
inline Lettering lettering(const std::wstring& caps, int fam, float r) {
    std::vector<Pt> v; outline(v, fam, 0, 0, 1);
    auto fits = [&](const Lettering& L) { const float lh = lineHeight(L), cap = .36f * L.size; // each line inside the shape where its capitals stand, 5 px clear of the edge
        for (int i = 0; i < L.lines; ++i) { const float y = rise(fam) * r + (i + .5f - L.lines / 2.f) * lh, room = 2 * r * std::min(halfWidth(v, (y - cap) / r), halfWidth(v, (y + cap) / r)) - 10;
            if (type::width(L.line[i], L.size, true) * type::kSpare > room) return false; }
        return true; };
    auto make = [](float z, const std::wstring& a, const std::wstring& b = L"", const std::wstring& c = L"") { Lettering L; L.size = z; L.line[0] = a; L.line[1] = b; L.line[2] = c; L.lines = c.size() ? 3 : b.size() ? 2 : 1; return L; };
    std::vector<size_t> sp; for (size_t i = 0; i < caps.size(); ++i) if (caps[i] == L' ') sp.push_back(i);
    const float sizes[3] = {type::Lead, type::Title, type::Body}; // the sheet's two sizes, and a third for the longest names
    for (int si = 0; si < 3; ++si) { const float z = sizes[si];
        if (const Lettering L = make(z, caps); fits(L)) return L;
        std::vector<std::pair<float, size_t>> two; // two lines, the most even break first; the longer line on top when they are close
        for (size_t k : sp) { const std::wstring a = caps.substr(0, k), b = caps.substr(k + 1); two.push_back({std::max(type::width(a, z), type::width(b, z)) - (a.size() >= b.size() ? .5f : 0), k}); }
        std::sort(two.begin(), two.end());
        for (auto& t : two) { const std::wstring a = caps.substr(0, t.second), b = caps.substr(t.second + 1); const Lettering L = make(z, a, b); if (!fits(L)) continue;
            if (std::min(a.size(), b.size()) <= 1 && si < 2 && fits(make(sizes[si + 1], caps))) break; // not SNARE over a lone 2: one line, a size down
            return L; }
        if (si > 0) for (size_t i = 0; i + 1 < sp.size(); ++i) for (size_t j = i + 1; j < sp.size(); ++j) { // three lines
            const Lettering L = make(z, caps.substr(0, sp[i]), caps.substr(sp[i] + 1, sp[j] - sp[i] - 1), caps.substr(sp[j] + 1)); if (fits(L)) return L; }
    }
    for (int si = 0; si < 3; ++si) { const float z = sizes[si]; // no line holds a word whole at any size: break the longest word as a reader would
        for (size_t w = 0; w <= sp.size(); ++w) { const size_t from = w ? sp[w - 1] + 1 : 0, to = w < sp.size() ? sp[w] : caps.size(); const std::wstring word = caps.substr(from, to - from); const size_t h = hyphenAt(word); if (h == std::wstring::npos) continue;
            const std::wstring a = caps.substr(0, from + h) + L"-", b = caps.substr(from + h); if (const Lettering L = make(z, a, b); fits(L)) return L;
            if (const size_t k = b.find(L' '); k != std::wstring::npos) { if (const Lettering L = make(z, a, b.substr(0, k), b.substr(k + 1)); fits(L)) return L; }
            if (from) { if (const Lettering L = make(z, caps.substr(0, from - 1), word.substr(0, h) + L"-", caps.substr(from + h)); fits(L)) return L; } }
    }
    Lettering L = sp.empty() ? make(type::Body, caps) : make(type::Body, caps.substr(0, sp[sp.size() / 2]), caps.substr(sp[sp.size() / 2] + 1)); // cut; the hint line under the window has the whole name
    for (int i = 0; i < L.lines; ++i) L.line[i] = fit(L.line[i], type::Body, 1.6f * r, true);
    L.cut = true; return L;
}
inline std::wstring upper(std::wstring t) { for (auto& c : t) { if (c >= L'a' && c <= L'z') c = (wchar_t)(c - 32); else if (c >= 0xE0 && c <= 0xFE && c != 0xF7) c = (wchar_t)(c - 32); } return t; } // the Latin letters, whatever the locale

// 1.1.0: a pad that plays a note says which one, in the place of the interval its name ends with ("Timpani Fifth" is TIMPANI A2): moved by Key or tuned, the note is right
inline std::wstring withNote(const std::wstring& name, const std::wstring& note) {
    if (note.empty()) return name; for (const wchar_t* w : {L" Root", L" Fifth", L" Octave", L" Twelfth"}) { const size_t n = std::wcslen(w); if (name.size() > n && !name.compare(name.size() - n, n, w)) return name.substr(0, name.size() - n) + L" " + note; }
    return name;
}

// Which family a pad is. A factory kit says it for each pad (its role); a pad of the user's own is known by a word in its name, else by its sound.
inline bool tomName(const std::string& n) { // 1.0.12: a pad named with the word Tom (Low Tom 3, Floor Tom, Concert Tom 2), not Tombak
    for (size_t p = n.find("Tom"); p != std::string::npos; p = n.find("Tom", p + 1)) { const char a = p ? n[p - 1] : ' ', b = p + 3 < n.size() ? n[p + 3] : ' '; if (a == ' ' && (b == ' ' || (b >= '0' && b <= '9'))) return true; }
    return false; }
inline int familyOfRole(const std::string& role, const char* name) {
    auto starts = [&](const char* w) { return !std::strncmp(name, w, std::strlen(w)); };
    if (role == "kick") return FKick;
    if (role == "snare" || role == "clap" || starts("Side Stick") || starts("Cross Stick") || starts("Rim") || starts("Brush Rim")) return FSnare;
    if (role == "hat" || role == "ohat") return std::strstr(name, "Hat") ? FHat : FPerc; // a shaker playing the hat's part is percussion
    if (role == "tom") return FTom;
    if (role == "ride" || role == "cym") return FCymbal;
    if (role == "fx" || role == "riser") return FEffect;
    if (role == "perc") return FPerc;
    if (role == "hit") return FHit;
    if (role == "tone") return FTone;
    return -1;
}
inline int familyOfName(const char* name, bool cymbalModel, bool tomModel) {
    auto has = [&](const char* w) { return std::strstr(name, w) != nullptr; };
    if (has("Kick") || has("808") || has("Bass Drum")) return FKick;
    if (has("Snare") || has("Clap") || has("Rim") || has("Stick") || has("Snap")) return FSnare;
    if (has("Hat")) return FHat;
    if (tomName(name)) return FTom;
    if (has("Crash") || has("Ride") || has("Cymbal") || has("China") || has("Splash") || has("Gong")) return FCymbal;
    if (has("Riser") || has("FX") || has("Zap") || has("Sweep") || has("Laser")) return FEffect;
    return cymbalModel ? FCymbal : tomModel ? FTom : FOwn;
}
} // namespace stickers
