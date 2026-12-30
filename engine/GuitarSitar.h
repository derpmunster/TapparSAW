// The electric sitar (1.25): a solid guitar whose strings run over a flat, gently curved bridge. A string that swings wide keeps touching it a little further out, so every swing ends in a kiss: that feeds the overtones,
// which first swell and then stand almost as loud as the note itself, all the way up to some three thousand hertz, where a guitar's have long gone. A wide swing is also a shorter string, a few cents sharp until it settles.
// Beside the frets lie thirteen thin strings that nobody plucks, tuned to all the notes there are: whatever is played finds its own among them, and it rings on softly by itself.
// Measured on ten free recordings of sitars and tanpuras by eight people (dev/LEDGER-125.md): the middle of the spectrum climbs by half within a quarter of a second and is back after one, the first overtone lies 5 to 25 dB
// under the strongest, those up to the twentieth within some 10 dB of each other, and one partial wavers against the next by 5 dB.
#pragma once
#include "GuitarString.h"
#include "GuitarPickup.h"

namespace engine {

struct SitarString {
    static constexpr int kParts = 40;
    // `buzz`: how flat the bridge lies, `v`: how hard the string is struck; `grip`, `dead`: the palm, as on a solid guitar.
    static void pluck(Modes& md, float hz, float fret, float B, float ny, float x0, const GuitarPluck& pl, float pick, float buzz, float v, float ring, float grip, float dead, bool wound, float lift, float wander, Rng& own, Rng& stroke) {
        const float xp = GuitarPickup::place(.62f, fret), reach = 3000 * std::exp2(.9f * (buzz - .5f) + .8f * (v - .7f) + 1.1f * (pick - .6f)), kiss = buzz <= 0 ? 0.f : 1.2f * std::exp2(2.7f * (buzz - .5f)) * std::min(1.f, 6 * buzz) * (.45f + .8f * v); // up to where the bridge feeds the overtones, and how much
        float r[kParts], a[kParts], b[kParts], norm = 0, body = 0; int parts = 0; for (int n = 1; n <= 6; ++n) { const float x = pl.at(n, hz * n) * std::pow((float)n, .65f) * GuitarPickup::combSigned(n, xp, 0); body += x * x / 6; } body = std::sqrt(body); // how much the pluck gives the first few overtones: the bridge can only give back what is there
        for (int n = 1; n <= kParts; ++n) { const float ratio = n * std::sqrt((1 + B * n * n) / (1 + B)), f = hz * ratio; if (f > ny || f > 9000) break;
            const float q = f / reach, comb = GuitarPickup::combSigned(n, xp, 0), coil = 1 / std::sqrt(1 + std::pow(f / 6500, 4.f)), touch = std::exp2(wander * std::min(1.f, .2f * (n - 1)) * (stroke.bi() + stroke.bi()));
            r[parts] = ratio; a[parts] = pl.at(n, f) * n * std::pow((float)n, -.35f) * comb * coil * touch; // the pluck itself, as the pickup hears it
            b[parts] = kiss * (n < 2 ? .15f : n < 4 ? .6f : 1.f) * .4f * body / (1 + q * q * q * q) * (.35f + .65f * std::fabs(comb)) * (comb < 0 ? -1 : 1) * std::exp2(1.1f * own.bi()) * touch; const float all = a[parts] + b[parts]; norm += all * all * f / (f + 200); ++parts; }
        const float g = x0 * std::pow(std::max(norm, 1e-9f), -.46f) * .7f * (1 - .5f * dead), up = 1 / hz;
        for (int i = 0; i < parts; ++i) { const float f = hz * r[i], palm = grip > 0 || dead > 0 ? GuitarString::palmLoss(hz, r[i], wound, grip, dead) : 0, hand = GuitarString::handLoss(f) * lift, wear = std::exp2(.35f * own.bi());
            const float low = 6.9f / ring * (1 + std::pow(f / 1600, 1.5f)) * wear + palm, sung = 6.9f / (1.15f * ring) * (1 + std::pow(f / 2100, 2.2f)) * wear + 1.6f * palm; const float phase = -.25f + .1f * own.bi();
            md.add(r[i], g * a[i], low, low + hand, 0, phase); if (std::fabs(b[i]) < .004f) continue;
            const float sway = (own.bi() < 0 ? -up : up) * (.4f + 1.6f * std::fabs(own.bi())); // it swings up and down and sideways, each touching the bridge its own way: every overtone wavers
            md.add(r[i] + sway, g * b[i], sung, sung + hand, 0, phase); if (i > 2) md.add(r[i] + sway, -.85f * g * b[i], sung + 1 / .06f, sung + hand + 1 / .06f, 0, phase); } // the kisses add up over the first tenth of a second
    }
    // The string beside the frets that has this note, and the one an octave over it: they come up slowly, ring for seconds and don't mind the hand.
    static void halo(Modes& md, float hz, float x0, float much, Rng& own) {
        if (much <= 0) return; const float level = .11f * x0 * much * (.4f + .6f * much), T = 3.2f + 3 * much;
        for (const auto& p : {std::pair<float, float>{1, .7f}, {2, 1}, {3, .55f}, {4, .7f}, {6, .35f}, {8, .3f}}) { const float f = hz * p.first; if (f > 7000) break; const float cents = (own.bi() < 0 ? -1 : 1) * (1.2f + 2.4f * std::fabs(own.bi())), r = p.first * std::exp2(cents / 1200), t = 6.9f / T * (1 + f / 2600), a = level * p.second * std::exp2(.5f * own.bi());
            md.add(r, a, t, t, 0, -.25f); md.add(r, -a, t + 1 / .12f, t + 1 / .12f, 0, -.25f); }
    }
};

} // namespace engine
