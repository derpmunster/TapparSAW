// The clav (1.25): one string to a key and no hammer that flies: a rubber tip under the key presses the string onto an anvil and holds it there. So the strike itself makes the string's end, and a step runs along it.
//   What the pickups give is the string's speed, and the step holds all overtones alike in that. Two pickups hear it near one end, each deaf to the overtones that stand still over it: alone, together or one against the other
//   they are four different combs (Pickup). Letting the key go frees the end: the string is suddenly longer, by the part with the yarn on it, and falls while the yarn stops it: by three semitones on a real one, by much less here (kDrop).
//   Numbers from Gabrielli, Välimäki, Penttinen, Squartini and Bilbao, "A digital waveguide-based approach for Clavinet modeling and synthesis" (EURASIP J. Adv. Signal Process. 2013:103, CC BY), and from physics.
#pragma once
#include "Models.h"

namespace engine {

// The strings that the clav and the electric grand share, one of the two at a time: the one struck now, the one it was a moment ago, and a knock.
struct Wires {
    Modes string[2], knock; int now = 0; float hp = 0, drop = 0, rise = 1, riseBy = 0; // rise: how far the new string's own start has come up
    Modes& fresh(bool again, float quieten) { if (!again) { string[0].clear(); string[1].clear(); knock.clear(); hp = 0; } else string[now].fadeOut(quieten); now ^= 1; string[now].clear(); drop = 0; rise = 1; return string[now]; }
    bool quiet() const { return string[0].quiet() && string[1].quiet() && knock.quiet(); }
};

struct Clav {
    static constexpr float kDrop = .6f; // semitones. A real one falls by three, but the owner heard that as a pitchy drag behind every short note (2026-12-30)
    static float dice(int key, int of) { uint32_t x = (uint32_t)(key * 131 + of) * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x & 0xffff) / 65535.f; } // the same for ever: how this string was strung
    // How much of each pickup, by the knob: the far one, both together, the near one, one against the other. The quarters between them blend.
    static void pickups(float k, float& far1, float& near1) { static constexpr float f[4] = {1, .8f, 0, -.85f}, n[4] = {0, .8f, 1, 1}; const float x = std::clamp(k, 0.f, 1.f) * 3; const int i = std::min(2, (int)x); const float u = x - i; far1 = f[i] + (f[i + 1] - f[i]) * u; near1 = n[i] + (n[i + 1] - n[i]) * u; }
    // The switches for the tone as one knob: soft to the left, everything in the middle, thin and bright to the right.
    static float tone(float k, float hz) { const float dark = 750 * std::exp2(8 * std::min(k, .5f)), thin = 40 * std::exp2(9.2f * std::max(0.f, k - .5f)), a = hz / dark, b = thin / hz, lift = 1 + 1.2f * std::max(0.f, k - .5f) * hz / (hz + 2500); return lift / std::sqrt((1 + a * a * a * a) * (1 + b * b)); }

    static void strike(Wires& w, const ModelIn& in, bool again) {
        const float *k = in.k, note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f); const int key = (int)std::lround(note);
        Modes& s = w.fresh(again, .012f);
        const float stiff = 2.5e-5f * std::exp2((note - 41) / 9.5f), place = std::exp2((note - 46) / 26), x1 = std::min(.42f, .214f * place), x2 = std::min(.3f, .085f * place); // where the pickups lie along the string: it gets shorter up the keyboard, they stay where they are
        float far1, near1; pickups(k[0], far1, near1); near1 *= 1.5f; // the near one hears a smaller swing and stands closer
        const float press = 1500 * std::exp2(2.1f * v + 2.6f * (k[2] - .5f)), throwing = std::pow(.25f + .75f * v, 1.1f); // how fast the tip lands: the step's edge
        const float whole = (note < 60 ? 18.f : 18 * std::exp2((60 - note) / 13)) * around(k[3], 4), mute = k[4] * k[4] * 48, freed = .05f * std::exp2(4 * k[5]); // T60 of the lowest overtones; the foam under the strings; how fast the yarn stops it
        float level[Modes::kMax], heard = 0; int n = 0; const int most = 116;
        for (int h = 1; h <= most; ++h) { const float f = in.hz * h * std::sqrt(1 + stiff * h * h); if (f > 9000 || f > .44f * (float)in.sr) break;
            const float edge = f / press, coil = f / 6400, turn = 3.14159265f * h; level[h] = (far1 * std::sin(turn * x1) + near1 * std::sin(turn * x2)) / std::pow(1 + edge * edge, .8f) / std::sqrt(1 + coil * coil * coil * coil) * tone(k[1], f); heard += level[h] * level[h] * f / (f + 180); n = h; }
        const float norm = .605f * throwing * std::pow(heard + 1e-9f, -.46f);
        for (int h = 1; h <= n; ++h) { const float r = h * std::sqrt(1 + stiff * h * h), f = in.hz * r, ripple = 1 + .22f * std::sin(2.5f * h + 6.28f * dice(key, 7)), t = whole / (1 + 1.1f * std::pow(f / 1000, 1.35f)) * ripple, held = 6.9f / t + mute * (.55f + .45f * f / 700), gone = 6.9f / freed * (.7f + f / 2600);
            const bool pair = h <= 10 && note < 65; const float beat = pair ? (.4f + 1.4f * dice(key, h)) / in.hz : 0, a = level[h] * norm; // it swings up and down and sideways too, a little apart in pitch: that beats slowly
            s.add(r, pair ? a * .8f : a, held, gone, 0, -.25f); if (pair) s.add(r + beat, a * .3f, held * .7f, gone, 0, -.25f); }
        const float thump = (.25f + .75f * v) * throwing * (.012f + .03f * k[2]); // the key and the tip landing: mostly under 1.2 kHz
        for (const auto& t : {std::pair<float, float>{165, 1}, {390, .8f}, {880, .55f}}) w.knock.add(t.first / in.hz, thump * t.second, 6.9f / .05f, 6.9f / .05f);
    }
    static void render(Wires& w, float* out, int len, const ModelIn& in, float gain) {
        const float per = (float)(1 / in.sr); alignas(16) float x[16] = {}, y[16] = {};
        float& drop = w.drop; if (drop != (in.up ? 1.f : 0.f)) { const float to = in.up ? 1.f : 0.f; drop += (to - drop) * (1 - std::exp(-len * per / .005f)); if (std::fabs(to - drop) < .004f) drop = to; }
        w.string[w.now].tune(in.hz * (drop > 0 ? std::exp2(-kDrop * drop / 12) : 1), in.sr, in.up, in.even); w.string[w.now ^ 1].tune(in.hz, in.sr, in.up, in.even); w.knock.tune(in.hz, in.sr, in.up, in.even);
        w.string[0].run(x, len, 1); w.string[1].run(x, len, 1); w.knock.run(y, len, 1);
        const float low = 1 - std::exp(-6.2832f * 45 * per); for (int i = 0; i < len; ++i) { const float s = x[i] * (1 + .16f * x[i] / (1 + std::fabs(x[i]))); w.hp += (s + y[i] - w.hp) * low; out[i] += gain * (s + y[i] - w.hp); } // a magnet pulls harder when the string is near
    }
};

} // namespace engine
