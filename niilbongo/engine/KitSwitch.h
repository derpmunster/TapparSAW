// Changing kits, from the window or from the host (a controller's Next and Previous buttons, a program change).
#pragma once
#include <mutex>
#include "Drums.h"
#include "Factory.h"

namespace nb {

// The factory kits in the kit menu's order: drum kits, then percussion kits, 1.1.0: then cinematic kits. Kits added later keep their numbers
// (grooves and projects use them), so the order is worked out rather than the numbers changed. 1.1.0: Tech DnB stands after DnB.
inline int kitAt(int place) {
    int n = 0; for (int kind : {(int)DrumKit, (int)PercKit, (int)CinemaKit}) for (int i = 0; i < kNumFactoryKits; ++i) { if (kFactoryKits[i].kind != kind || i == 23) continue; if (n++ == place) return i; if (i == 3 && n++ == place) return 23; }
    return 0;
}
// 1.1.0: a host counts the kits by their place: a VST3 host's list and its automation, FL's presets, a controller's program change. The 23 kits
// of 1.0.1 to 1.0.15 keep their places there, or an automated list would bring other kits. The VST3 list stays 23 long, the others go on after it.
constexpr int kHostKits = 23;
inline int hostKitAt(int place) { if (place >= kHostKits) return place < kNumFactoryKits ? place : 0; int n = 0; for (int kind : {(int)DrumKit, (int)PercKit}) for (int i = 0; i < kHostKits; ++i) if (kFactoryKits[i].kind == kind && n++ == place) return i; return 0; }
inline int hostPlaceOf(int kit) { for (int p = 0; p < kNumFactoryKits; ++p) if (hostKitAt(p) == kit) return p; return 0; }
inline int placeOfKit(int kit) { for (int p = 0; p < kNumFactoryKits; ++p) if (kitAt(p) == kit) return p; return -1; }
inline int stepKit(int kit, int by) { const int p = placeOfKit(kit); return kitAt(p < 0 ? 0 : ((p + by) % kNumFactoryKits + kNumFactoryKits) % kNumFactoryKits); }

constexpr int kBrushPlace[8] = {1, 2, 13, 10, 9, 5, 4, 6}; // swing, ballad, ballad with a stick, up tempo, two feel, waltz, bossa, shuffle: where the Jazz kit's old brush grooves and its other grooves of these styles are

// Puts a kit in. A kit's own groove makes way for the new kit's groove in the same place (a variation keeps its place
// in the family); a groove picked from another kit stays.
inline void switchKit(Drums& d, const Kit& k) {
    std::unique_lock<std::mutex> g(d.edit);
    const int was = groovesOf(factoryIndexOf(d.kit)), to = groovesOf(factoryIndexOf(k)); int groove = d.groove.number;
    if (groove >= 0 && was >= 0 && to >= 0 && d.groove.kit == was) {
        // 1.1.0: a variation written anew is 24576 + what the one it replaced has after 4096, and has its place
        if (groove >= kNewVariations && groove < kRollGrooves) groove -= kNewVariations - 4096;
        // a variation is 4096 + groove * 8 + place, or (1.0.2) 16384 + groove * 16 + place
        // 1.1.0: a brush groove is 32768 + family * 16 + place, and each family has a place among the Jazz kit's sixteen
        const int base = groove < 4096 ? groove : groove < 16384 ? (groove - 4096) / 8 : groove < kRollGrooves ? (groove - 16384) / 16 : groove < kBrushGrooves ? (groove - kRollGrooves) / 8 : kBrushPlace[(groove - kBrushGrooves) / 16 % 8], same = to * 16 + base % 16;
        if (was != to || groove < kBrushGrooves) groove = groove < 4096 || groove >= kBrushGrooves ? same : groove < 16384 ? 4096 + same * 8 + (groove - 4096) % 8 : groove < kRollGrooves ? 16384 + same * 16 + (groove - 16384) % 16 : kRollGrooves + same * 8 + groove % 8;
        if (grooveIndex(groove) < 0) groove = grooveIndex(same) >= 0 ? same : kFactoryGrooves[firstGrooveOf(to)].number;
        if (groove >= 4096 && groove < 16384 && grooveIndex(groove + kNewVariations - 4096) >= 0) groove += kNewVariations - 4096;
        if (kFactoryGrooves[grooveIndex(groove)].hidden) for (int f = 0; f < 8; ++f) if (same % 16 == kBrushPlace[f]) { groove = kBrushGrooves + f * 16; break; } // an old brush groove was made for the old brush: the kit brings the new one
    }
    // 1.0.3: the pads' notes and outputs belong to the project, not to the kit: once any pad has been sent to a mixer
    // track or output, or given another note, they stay as they are when another kit comes in, so a kit can be swapped
    // under a finished mix. A kit that has never been routed takes the new kit's own.
    bool routed = false; for (int i = 0; i < kPads; ++i) routed |= d.kit.pad[i].fx.output != 0 || (int)d.kit.pad[i].fx.note != (int)d.kit.pad[0].fx.note + i;
    routed |= (int)d.kit.pad[0].fx.note != kFirstNote;
    Kit in = k; if (in.fxIndex() != d.kit.fxIndex() && factoryIndexOf(k) >= 0 && (k.kind == CinemaKit) == (d.kit.room == 2)) in.applyFx(d.kit.fxIndex(), false); // 1.0.8: a factory kit comes in with the FX state picked. 1.1.0: but a cinematic kit opens in its hall, and the first kit after one opens dry
    if (routed) for (int i = 0; i < kPads; ++i) { in.pad[i].fx.output = d.kit.pad[i].fx.output; in.pad[i].fx.note = d.kit.pad[i].fx.note; }
    d.bringIn(in); d.kit.came = ++d.arrived; if (groove != d.groove.number) { d.places = d.leans = true; d.setGroove(groove); } else if (d.stale()) d.regroove(); // 1.0.15: a groove that stays is read for the new kit's pads, without losing its place
    g.unlock(); d.makeReady(); ++d.revision; // 1.1.0: a kit with cinematic hits finds their engines ready
}

// 1.0.15: whether a key of the host's piano roll has another name (keyName in Kit.h) since the last time this was asked: another kit,
// or a pad that was renamed, moved or given another note. Then the wrapper tells its host. Not while d.edit is held
struct KeyNames {
    std::string last; // the pads' notes and names
    bool changed(Drums& d) {
        const std::lock_guard<std::mutex> g(d.edit); std::string now;
        for (const Pad& p : d.kit.pad) if (p.name[0]) { now += std::to_string((int)p.fx.note); now += p.name; now += '\n'; }
        if (now == last) return false; last.swap(now); return true;
    }
};

} // namespace nb
