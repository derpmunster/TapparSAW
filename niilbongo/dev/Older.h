// Projects, for the tests and for the random runs in dev/: one as 1.0.14 would have written it, made from what plays now, and what one gives back.
#pragma once
#include "../engine/Drums.h"

namespace nb {

inline std::vector<uint8_t> as1014(Drums& d) {
    const auto now = saveState(d); auto t = std::make_unique<Drums>(); loadState(*t, now.data(), now.size()); Kit& k = t->kit; k.applyFx(k.fxIndex()); if (t->flair.on) t->flair.on = 1; t->leans = false; // Flair dealt by its first rules, and no hand that keeps the time (1.1.0)
    for (int s = 0; s < 2; ++s) for (int bus = 0; bus < 2; ++bus) { // Dry had no reverb and no echo, Room no echo: their levels were 0
        bool sent = s == 1 && bus == 0; for (const auto& q : k.fxs[s].send) sent |= q[bus] > 0; if (sent) continue;
        const int level = bus ? MDlyLevel : MRevLevel; k.fxs[s].master[level - kFxFirst] = 0; if (s == k.fxIndex()) k.master[level] = 0; }
    const auto all = saveState(*t); std::vector<uint8_t> o; size_t at = 0; const auto copy = [&](size_t n) { o.insert(o.end(), all.begin() + at, all.begin() + at + n); at += n; };
    const auto list = [&](int32_t most) { int32_t n; std::memcpy(&n, all.data() + at, 4); const int32_t kept = std::min(n, most); const auto* b = (const uint8_t*)&kept; o.insert(o.end(), b, b + 4); at += 4; copy(4 * (size_t)kept); at += 4 * (size_t)(n - kept); };
    copy(16 + sizeof k.name); list(kNumMaster);
    for (const Pad& p : k.pad) { copy(sizeof p.name); list(25); copy(4); for (int l = 0; l < kLayers; ++l) list(24); } // a pad had 25 fields and a layer 24
    o.insert(o.end(), all.begin() + at, all.end() - kKeyChunk - kEndChunk); const int32_t room = std::min(k.room, 1); std::memcpy(o.data() + o.size() - kPlaceChunk - 4, &room, 4); return o; // the room had a number without a mark, and "PLC1" was the last chunk
}

inline std::vector<uint8_t> as1015(Drums& d) { // one that 1.0.15 would have written: its hands did not lean on the time yet
    auto all = saveState(d); const int32_t places = d.places; std::memcpy(all.data() + all.size() - kKeyChunk - kEndChunk - 4, &places, 4); all.resize(all.size() - kKeyChunk); return all;
}

inline bool alike(const Pattern& a, const Pattern& b) { // to the bit, field by field: a hit has two bytes that nobody sets
    bool same = a.number == b.number && a.steps == b.steps && a.count == b.count; for (int i = 0; same && i < a.count; ++i) { const GrooveHit &x = a.hit[i], &y = b.hit[i]; same = x.at == y.at && x.pad == y.pad && x.step == y.step && x.vel == y.vel && x.len == y.len && x.pan == y.pan; } return same;
}
inline bool keepsItsGroove(Drums& d) { // the groove that plays is the one that the saved project will play
    const auto v = saveState(d); const auto t = std::make_unique<Drums>(); t->setTempo(d.readAt()); /* 1.1.0: at the same tempo, by which a cinematic kit's cymbal swells begin */ return loadState(*t, v.data(), v.size()) && alike(d.groove, t->groove);
}

} // namespace nb
