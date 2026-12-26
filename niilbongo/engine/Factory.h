// The factory kits, read from the compact strings in FactoryKits.h.
#pragma once
#include <cstdlib>
#include "FactoryKits.h"
#include "Kit.h"

namespace nb {

inline void readFields(const char* s, const char* end, float* f, int count) { // "3=0.5 12=2"
    while (s < end) {
        char* e; const long i = std::strtol(s, &e, 10); if (e == s || *e != '=') break;
        s = e + 1; float v; if (!readNumber(s, v)) break; if (i >= 0 && i < count) f[i] = v; while (s < end && *s == ' ') ++s;
    }
}
// role: what the pad is (kick, snare, hat ...), for the demos and the window's colours
inline Kit factoryKit(int index, std::string* roles = nullptr) {
    Kit k; const FactoryKit& fk = kFactoryKits[std::clamp(index, 0, kNumFactoryKits - 1)];
    std::snprintf(k.name, sizeof k.name, "%s", fk.name); k.kind = fk.kind;
    readFields(fk.master, fk.master + std::strlen(fk.master), k.master, kNumMaster);
    for (int i = 0; i < kPads; ++i) { // banks A and B, (1.0.10) bank C for the Jazz kit's brushes, (1.0.12) the three low toms on C or D
        const char* s = fk.pads[i]; if (!s || !*s) continue;
        Pad& p = k.pad[i]; int part = 0, layer = 0; std::string role;
        for (const char* a = s; ; ++part) {
            const char* b = std::strchr(a, '|'); if (!b) b = a + std::strlen(a);
            if (part == 0) std::snprintf(p.name, sizeof p.name, "%.*s", (int)(b - a), a);
            else if (part == 1) { role.assign(a, b); if (roles) roles[i] = role; }
            else if (*a == 'f') readFields(a + 2, b, p.fx.f(), PadFx::kCount);
            else if (*a == 's' && layer < kLayers) { Sound& l = p.layer[layer++]; l = Sound(); readFields(a + 2, b, l.f(), Sound::kCount); }
            if (!*b) break;
            a = b + 1;
        }
        p.fx.note = (float)(kFirstNote + i); const int plain = tuneGroupOf(role, p.name); p.fx.group = (float)(p.fx.group > 0 ? keyedGroup(plain) : plain); /* a pad with a group of its own in the table follows the key */ // 1.0.13: which tuning knob moves it
    }
    // 1.0.8: the four FX states. Mix is the kit as made, Dry it with no effects; a factory kit starts Dry.
    k.deriveFx(); const FactoryFx& ff = kFactoryFx[std::clamp(index, 0, kNumFactoryKits - 1)];
    for (int st : {1, 3}) {
        const char* s = st == 1 ? ff.room : ff.big; const char* bar = std::strchr(s, '|'); FxState& f = k.fxs[st]; f = k.fxs[2];
        float m[kNumMaster]; std::memcpy(m, k.master, sizeof m); readFields(s, bar ? bar : s + std::strlen(s), m, kNumMaster); std::memcpy(f.master, m + kFxFirst, sizeof f.master);
        for (auto& sd : f.send) sd[0] = sd[1] = 0;
        for (const char* a = bar ? bar + 1 : ""; *a;) { char* e; const long i = std::strtol(a, &e, 10); if (e == a || *e != ':') break; a = e + 1; float r, dl; if (!readNumber(a, r) || *a++ != ':' || !readNumber(a, dl)) break;
            if (i >= 0 && i < kPads) { f.send[i][0] = r; f.send[i][1] = dl; } while (*a == ' ') ++a; }
    }
    if (k.kind == CinemaKit) k.room = 2; // 1.1.0: it plays in the hall, and opens there
    k.openSends(); for (int st = 0; st < kFxStates; ++st) k.fxs[st].trim = ff.trim[st];
    static_assert(sizeof k.aggroTrim == sizeof ff.aggro, "one level for each FX state and AGGRO step"); std::memcpy(k.aggroTrim, ff.aggro, sizeof k.aggroTrim); // 1.0.13
    k.applyFx(k.kind == CinemaKit ? 3 : 0, false);
    return k;
}

// Which factory kit this is, by name and kind, or -1 for a kit of the user's own
inline int factoryIndexOf(const Kit& k) { for (int i = 0; i < kNumFactoryKits; ++i) if (!std::strcmp(kFactoryKits[i].name, k.name) && k.kind == kFactoryKits[i].kind) return i; return -1; }

} // namespace nb
