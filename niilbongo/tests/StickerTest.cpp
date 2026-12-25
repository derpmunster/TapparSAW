// The stickers' lettering (1.0.13): every pad of every factory kit gets its whole name on its sticker, at one of the three sizes,
// on at most three lines, and every line fits its shape. A name of the user's own may be cut, and then the hint line shows it whole.
//   g++ -std=c++17 -O2 niilbongo/tests/StickerTest.cpp -o /tmp/st && /tmp/st        (from the repository root; add -v to list them)
#include <cstdio>
#include <map>
#include "../ui/Stickers.h"
#include "../engine/FactoryKits.h"

using namespace stickers;

static std::wstring wide(const std::string& s) { std::wstring w; for (size_t i = 0; i < s.size(); ++i) { const unsigned char c = (unsigned char)s[i]; if (c < 0x80) w += (wchar_t)c; else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) { w += (wchar_t)(((c & 31) << 6) | (s[i + 1] & 63)); ++i; } else w += L'?'; } return w; }
static std::string narrow(const std::wstring& w) { std::string s; for (wchar_t c : w) { if (c < 0x80) s += (char)c; else if (c < 0x800) { s += (char)(0xC0 | c >> 6); s += (char)(0x80 | (c & 63)); } else s += "..."; } return s; }

int main(int argc, char** argv) {
    const bool list = argc > 1 && std::string(argv[1]) == "-v"; const float r = 38; // the sticker's size in the window
    int failed = 0, names = 0; std::map<float, int> sizes; std::map<int, int> lines;
    auto fail = [&](const char* what, const std::string& name) { std::printf("FAIL %s: %s\n", what, name.c_str()); ++failed; };
    for (int k = 0; k < nb::kNumFactoryKits; ++k) for (const char* p : nb::kFactoryKits[k].pads) {
        if (!p || !*p) continue;
        const std::string s(p); const size_t a = s.find('|'), b = s.find('|', a + 1); const std::string name = s.substr(0, a), role = s.substr(a + 1, b == std::string::npos ? std::string::npos : b - a - 1);
        if (name.empty()) continue;
        ++names;
        int fam = familyOfRole(role, name.c_str()); if (fam < 0) fam = familyOfName(name.c_str(), false, false);
        const Lettering L = lettering(upper(wide(name)), fam, r); ++sizes[L.size]; ++lines[L.lines];
        if (L.cut) fail("cut", std::string(nb::kFactoryKits[k].name) + " / " + name);
        if (L.lines < 1 || L.lines > 3) fail("lines", name);
        std::wstring joined; for (int i = 0; i < L.lines; ++i) { std::wstring t = L.line[i]; if (!t.empty() && t.back() == L'-') t.pop_back(); else if (i + 1 < L.lines) t += L' '; joined += t; }
        if (joined != upper(wide(name))) fail("letters lost", name);
        if (list) { std::printf("%-16s %-22s %d %4.0f ", nb::kFactoryKits[k].name, name.c_str(), fam, L.size); for (int i = 0; i < L.lines; ++i) std::printf("[%s]", narrow(L.line[i]).c_str()); std::printf("\n"); }
    }
    // the longest name a user can type (23 letters) still makes a sticker of at most three lines that fit
    for (int fam = 0; fam < kFamilies; ++fam) { const Lettering L = lettering(L"BOOMING LOW FLOOR TOM 32", fam, r); if (L.lines < 1 || L.lines > 3) fail("user name lines", std::to_string(fam));
        const Lettering M = lettering(L"ABCDEFGHIJKLMNOPQRSTUVW", fam, r); if (!M.cut || M.line[0].back() != L'\x2026') fail("a long user name is not cut with an ellipsis", std::to_string(fam)); }
    // 1.0.15: letters that are as wide as they are high (a big drum in Japanese), and a sign that Windows keeps in two halves is never cut in two
    for (float w = 20; w < 120; w += 1) { const std::wstring t = fit(L"\u5927\u592a\u9f13\u4f4e\u97f3\u9f13", type::Body, w); float real = 0; for (wchar_t c : t) real += c == 0x2026 ? .766f * type::Body : type::Body; if (t.size() > 1 && real > w) fail("a Japanese name is wider than its room", std::to_string((int)w));
        const std::wstring e = fit(L"Kick \U0001F600\U0001F600\U0001F600\U0001F600", type::Body, w); int open = 0; for (wchar_t c : e) { const bool first = c >= 0xD800 && c < 0xDC00, second = c >= 0xDC00 && c < 0xE000; if (open != (second ? 1 : 0)) open = 9; else open = first; } if (open) fail("a smiley is cut in half", std::to_string((int)w)); }
    std::printf("%d pad names:", names); for (auto& z : sizes) std::printf(" %d at %.0f px", z.second, z.first); std::printf(";"); for (auto& l : lines) std::printf(" %d on %d line%s", l.second, l.first, l.first > 1 ? "s" : ""); std::printf("\n");
    std::printf(failed ? "%d failed\n" : "PASS stickers: every factory name whole\n", failed); return failed ? 1 : 0;
}
