// Numbers and words in texts: in the factory kits and grooves, and in what a person types into a knob.
#pragma once
#include <algorithm>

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

} // namespace nb
