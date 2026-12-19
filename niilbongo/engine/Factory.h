// The factory kits, read from the compact strings in FactoryKits.h.
#pragma once
#include <cstdlib>
#include "FactoryKits.h"
#include "Kit.h"

namespace nb {

inline void readFields(const char* s, const char* end, float* f, int count) { // "3=0.5 12=2"
    while (s < end) {
        char* e; const long i = std::strtol(s, &e, 10); if (e == s || *e != '=') break;
        const float v = std::strtof(e + 1, &e); if (i >= 0 && i < count) f[i] = v; s = e; while (s < end && *s == ' ') ++s;
    }
}
// role: what the pad is (kick, snare, hat ...), for the demos and the window's colours
inline Kit factoryKit(int index, std::string* roles = nullptr) {
    Kit k; const FactoryKit& fk = kFactoryKits[std::clamp(index, 0, kNumFactoryKits - 1)];
    std::snprintf(k.name, sizeof k.name, "%s", fk.name); k.kind = fk.kind;
    readFields(fk.master, fk.master + std::strlen(fk.master), k.master, kNumMaster);
    for (int i = 0; i < 32; ++i) {
        const char* s = fk.pads[i]; if (!s || !*s) continue;
        Pad& p = k.pad[i]; int part = 0, layer = 0;
        for (const char* a = s; ; ++part) {
            const char* b = std::strchr(a, '|'); if (!b) b = a + std::strlen(a);
            if (part == 0) std::snprintf(p.name, sizeof p.name, "%.*s", (int)(b - a), a);
            else if (part == 1) { if (roles) roles[i].assign(a, b); }
            else if (*a == 'f') readFields(a + 2, b, p.fx.f(), PadFx::kCount);
            else if (*a == 's' && layer < kLayers) { Sound& l = p.layer[layer++]; l = Sound(); readFields(a + 2, b, l.f(), Sound::kCount); }
            if (!*b) break;
            a = b + 1;
        }
        p.fx.note = (float)(kFirstNote + i);
    }
    return k;
}

// Which factory kit this is, by name and kind, or -1 for a kit of the user's own
inline int factoryIndexOf(const Kit& k) { for (int i = 0; i < kNumFactoryKits; ++i) if (!std::strcmp(kFactoryKits[i].name, k.name) && k.kind == kFactoryKits[i].kind) return i; return -1; }

} // namespace nb
