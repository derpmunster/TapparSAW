// The electric grand (1.25): a grand's keys, hammers and strings in a flight case, without a soundboard. The bass strings are a third as long as a concert grand's, so they are thick for their length: their overtones
//   lie wide apart, which makes low notes ring like bells. A piezo under each string's end hears it straight off the bridge: how steeply the string pulls there, every overtone alike in the measure the hammer gave it, and
//   no wood takes the fundamental away or colors what is between. And as there is no board to drive, a note rings longer and more evenly than on a piano.
//   Two strings to a key from the middle of the bass up, a hair apart (Shimmer): without a board between them they just beat. From physics; see dev/LEDGER-125.md for what the numbers come from.
#pragma once
#include "Clav.h"

namespace engine {

struct StageGrand {
    static float stretch(float note) { return note < 52 ? 3.6e-4f * std::exp2((52 - note) / 18) : 3.6e-4f * std::exp2(1.75f * std::max(0.f, note - 56) / 12); }
    // Electric: from the strings alone to a stage piano's tone. The overtones move to where a tone generator has them and stop wandering, the second to the sixth stand out as a pickup close to the string hears them,
    // the high ones leave sooner, and the pickup bends what is loud, so that hard notes bark.
    static float magnet(int h, float e) { return 1 + e * (h == 1 ? -.35f : h <= 6 ? 1.5f * std::sin(3.14159265f * (h - 1) / 6.f) : -.3f); }
    static float bent(float x, float e) { const float d = x * (1 + 2.2f * e); return (d + .55f * e * d * d / (1 + std::fabs(d))) / (1 + .75f * e * std::fabs(d)) / (1 + .5f * e); }
    static void strike(Wires& w, const ModelIn& in, uint32_t seed, bool again) {
        const float *k = in.k, e = std::clamp(k[4], 0.f, 1.f), note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f); const int key = (int)std::lround(note); Rng own; own.s = (uint32_t)key * 2654435761u | 1; own.bi(); Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; stroke.bi();
        Modes& s = w.fresh(again, .05f); const float B = stretch(note) * (1 - .93f * e), place = 1 / (8.2f + 1.6f * std::clamp((note - 50) / 40, 0.f, 1.f)), force = std::pow(.1f + .9f * v, 1.15f); // where the hammer strikes, and how hard
        const float packed = std::pow(v, 2.2f), edge = (330 + 2500 * packed) * std::exp2((note - 60) / 28) * std::exp2(2.6f * (k[0] - .5f) + 1.2f * e) * std::exp2(.18f * own.bi() + .08f * stroke.bi()); // a hard blow packs the hammer together: it leaves the string sooner and lets more overtones live
        const float whole = 13 * std::exp2((60 - note) / (note < 60 ? 40 : 16)) * around(k[3], 3), stop = .09f * std::exp2(3.6f * k[5]) * std::exp2((60 - note) / 40);
        const bool two = note > 40.5f; const float apart = two ? (.12f + 1.1f * k[2] + 5 * k[2] * k[2] * k[2]) * (1 + .4f * own.bi()) * std::exp2((60 - std::max(note, 48.f)) / 40) : 0; // cents
        float level[64], ratio[64], heard = 0; int n = 0; w.rise = 0; w.riseBy = 1 / ((.0006f + .0014f * (1 - v)) * (float)in.sr);
        for (int h = 1; h < 64; ++h) { ratio[n] = h * std::sqrt((1 + B * h * h) / (1 + B)); const float f = in.hz * ratio[n]; if (f > 9500 || f > .44f * (float)in.sr) break; const float q = f / edge, coil = f / 6500; level[n] = std::sin(3.14159265f * h * place) / (1 + q * q) / std::sqrt(1 + coil * coil * coil * coil) * Clav::tone(k[1], f) * std::exp2((.25f * own.bi() + .12f * stroke.bi()) * (1 - .8f * e)) * magnet(h, e); heard += level[n] * level[n] * f / (f + 180); ++n; }
        const float norm = .52f * force * std::pow(heard + 1e-9f, -.46f) * std::exp2(std::max(0.f, note - 64) / 22);
        for (int i = 0; i < n; ++i) { const float f = in.hz * ratio[i], a = level[i] * norm; if (i > 3 && std::fabs(a) < 2e-5f * force) continue;
            const float t = whole / (1 + (.9f + 1.6f * e) * std::pow(f / 1500, 1.2f)) * std::exp2(.7f * own.bi() * (1 - .85f * e)), held = 6.9f / t, gone = 6.9f / stop * (.7f + .3f * std::min(3.f, f / 600)), up = 1 / in.hz, ph = -.25f + .22f * own.bi() * std::min(1.f, i / 4.f), /* the overtones reach the bridge one after the other, the stiff string sees to that: all at once would be a spike */ off = f * 5.7762e-4f * .5f * apart;
            if (two && i < 40) { const float lean = .08f * own.bi(); s.add(ratio[i] - off * up, a * (.5f + lean), held, gone, 0, ph); s.add(ratio[i] + off * up, a * (.5f - lean), held, gone, 0, ph); } else s.add(ratio[i], a * .85f, held, gone, 0, ph);
            if (i < 24) s.add(ratio[i] + (.1f + .25f * std::fabs(own.bi())) * (own.bi() < 0 ? -up : up), a * .16f * (1 - e), held * .35f, gone, 0, ph); } // sideways the bridge holds it firmer: that swing fades slowest
        const float thump = force * (.3f + .7f * v) * .085f * (1 - .8f * e); const float at = std::exp2((note - 60) / 50); for (const auto& t : {std::pair<float, float>{120, .9f}, {235, 1}, {410, .8f}, {760, .5f}, {1300, .3f}}) w.knock.add(t.first * at * (1 + .05f * own.bi()) / in.hz, thump * t.second * (own.bi() < 0 ? -1 : 1), 6.9f / .07f, 6.9f / .07f, 0, -.25f);
    }
    static void render(Wires& w, float* out, int len, const ModelIn& in, float gain) {
        const float e = std::clamp(in.k[4], 0.f, 1.f); alignas(16) float x[16] = {}; w.string[0].tune(in.hz, in.sr, in.up, in.even); w.string[1].tune(in.hz, in.sr, in.up, in.even); w.knock.tune(in.hz, in.sr, in.up, in.even);
        w.string[w.now].run(x, len, 1); for (int i = 0; i < len && w.rise < 1; ++i) { x[i] *= .5f - .5f * std::cos(3.14159265f * w.rise); w.rise += w.riseBy; } // the hammer's contact
        w.string[w.now ^ 1].run(x, len, 1); w.knock.run(x, len, 1); const float low = 1 - std::exp(-6.2832f * 25 / (float)in.sr); for (int i = 0; i < len; ++i) { const float s = e > 0 ? bent(x[i], e) : x[i]; w.hp += (s - w.hp) * low; out[i] += gain * (s - w.hp); }
    }
};

} // namespace engine
