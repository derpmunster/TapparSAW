// Numbers, words and names in texts: in the factory kits and grooves, and in what a person types.
#pragma once
#include <algorithm>
#include <cstring>
#include <string>

namespace nb {

// A decimal number. A host may have set a language that writes "0,5", and on a Mac the host and its plugins share one C library: its strtof
// then stops at the point of "0.5", and every kit falls apart. This reads a point and a comma the same, whatever the language.
// Moves s behind the number; false, and s stays, where there is none.
inline bool readNumber(const char*& s, float& v) {
    const char* p = s; const bool minus = *p == '-'; if (minus || *p == '+') ++p;
    double n = 0, by = 1; bool any = false, point = false;
    for (;; ++p) {
        if (*p >= '0' && *p <= '9') { any = true; if (n < 1e15) { n = n * 10 + (*p - '0'); if (point) by *= 10; } else if (!point) by /= 10; }
        else if ((*p == '.' || *p == ',') && !point) point = true;
        else break;
    }
    if (!any) return false; v = (float)std::clamp((minus ? -n : n) / by, -1e30, 1e30); s = p; return true;
}
// The same text, in any letters
inline bool same(const char* a, const char* b) { for (; *a && *b; ++a, ++b) if ((*a | 32) != (*b | 32)) return false; return !*a && !*b; }
// Does this word stand in the text? The word in small letters, the text in any
inline bool says(const char* s, const char* word) { for (; *s; ++s) { int i = 0; while (word[i] && (s[i] | 32) == word[i]) ++i; if (!word[i]) return true; } return false; }

// The bytes of the letter (UTF-8) that begins at s: 1 to 4, or 0 where none does: at the end, at half a letter, or at a byte that no letter has
inline int letterAt(const char* s) {
    const auto* p = (const unsigned char*)s; if (*p < 0x80) return *p != 0;
    const int n = *p >= 0xC2 && *p < 0xE0 ? 2 : *p >= 0xE0 && *p < 0xF0 ? 3 : *p >= 0xF0 && *p < 0xF5 ? 4 : 0;
    for (int i = 1; i < n; ++i) if ((p[i] & 0xC0) != 0x80) return 0;
    const bool odd = (*p == 0xE0 && p[1] < 0xA0) || (*p == 0xED && p[1] > 0x9F) || (*p == 0xF0 && p[1] < 0x90) || (*p == 0xF4 && p[1] > 0x8F); // longer than it need be, half of a pair, or beyond the last one
    return odd ? 0 : n;
}
inline bool isText(const char* s) { while (*s) { const int n = letterAt(s); if (!n) return false; s += n; } return true; }
// Puts a text into a name of N bytes, as many whole letters as fit. A letter such as the Finnish a with two dots has two bytes, and half of one is no text: Windows throws at it
// in the name of a file, and macOS gives no string for it. That ended the host when a long name was cut there (until 1.0.14).
template <size_t N> inline void setName(char (&name)[N], const std::string& text) {
    size_t at = 0; for (const char* s = text.c_str(); *s;) { const int n = letterAt(s); if (!n) { ++s; continue; } if (at + n >= N) break; std::memcpy(name + at, s, n); at += n; s += n; }
    std::memset(name + at, 0, N - at);
}

} // namespace nb
