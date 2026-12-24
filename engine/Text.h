// Text that comes from outside: a number someone typed, a name out of a file or a project (1.17).
#pragma once
#include <cstdint>
#include <string>

namespace engine {

// The number at the start of a text, with a point or a comma before its decimals. Returns what follows it, or null when there is none. Not strtof: on a Mac a plugin shares that with the program it
// runs in, and once a host has set Finnish or German there, "0.5" is 0.
inline const char* readNumber(const char* s, double& x) {
    while (*s == ' ') ++s; const bool minus = *s == '-'; if (*s == '-' || *s == '+') ++s;
    double v = 0, unit = 1; int digits = 0; for (; *s >= '0' && *s <= '9'; ++s, ++digits) v = v * 10 + (*s - '0');
    if (*s == '.' || *s == ',') for (++s; *s >= '0' && *s <= '9'; ++s, ++digits) v += (*s - '0') * (unit /= 10);
    if (!digits) return nullptr;
    if ((*s | 32) == 'e' && ((s[1] >= '0' && s[1] <= '9') || ((s[1] == '-' || s[1] == '+') && s[2] >= '0' && s[2] <= '9'))) { const bool down = *++s == '-'; if (*s == '-' || *s == '+') ++s; int e = 0; for (; *s >= '0' && *s <= '9'; ++s) e = e < 100 ? e * 10 + (*s - '0') : e; v *= std::pow(10., down ? -e : e); } // 1e-05, as a host may write it
    x = minus ? -v : v; return s;
}

// A name in whole letters of UTF-8, at most so many bytes. What is no letter becomes a space: Windows' file library stops the program at such a name, and a Mac shows none at all.
inline std::string wholeText(const char* s, size_t most) {
    std::string r; bool broken = false;
    for (const auto* p = (const unsigned char*)s; *p;) {
        const int n = *p < 0x80 ? 1 : *p >= 0xC2 && *p < 0xE0 ? 2 : (*p & 0xF0) == 0xE0 ? 3 : *p >= 0xF0 && *p < 0xF5 ? 4 : 0; int have = n ? 1 : 0; uint32_t c = n > 1 ? *p & (0x7F >> n) : *p;
        for (; have && have < n && (p[have] & 0xC0) == 0x80; ++have) c = c << 6 | (p[have] & 0x3F); // the zero at the end is no part of a letter
        const bool whole = n && have == n && !(n == 3 && (c < 0x800 || (c >= 0xD800 && c < 0xE000))) && !(n == 4 && (c < 0x10000 || c > 0x10FFFF));
        if (r.size() + (whole ? n : 1) > most) break;
        broken = !whole; if (whole) r.append((const char*)p, (size_t)n); else r += ' ';
        p += whole ? n : 1;
    }
    while (broken && !r.empty() && r.back() == ' ') r.pop_back(); // cut in the middle of its last letter
    return r;
}

} // namespace engine
