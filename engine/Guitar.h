// Guitars (1.12, dev/GUITAR.md). The player is the source, the strings ring, and the body or the pickups filter what they give.
// This file puts the parts together, one per voice: the kind and its strings (GuitarString.h), what the body does to them and
// its knock (GuitarBody.h), what a pickup hears (GuitarPickup.h), and the hand's noises, slop and wobble (GuitarHuman.h).
// A pluck puts a comb of energy into one string of a real guitar (the one a guitarist would use for the note), its partials
// stretch with the string's stiffness and each fades its own way in two swings, an acoustic body lifts and dips them at its
// resonances and knocks once, an electric pickup hears the string from where it sits and rings at its own resonance. Palm muting
// and dead notes, hammer-ons and pull-offs (a note that changes under the hand), strums (the voice is told when its string is
// reached and which string it is), courses of two strings (twelve-string, mandolin). Stage 2 adds the body's chamber and the
// open strings ringing along, run once per synth; Stage 3 the amp and the cabinet.
// Measured against FluidR3's GM guitars (MIT; nothing of them ships): see dev/bench/guitar_cmp.py.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "GuitarString.h"
#include "GuitarBody.h"
#include "GuitarPickup.h"
#include "GuitarHuman.h"

namespace engine {

struct Guitar : GuitarKind {
    Modes str[2], knock; int cur = 0; GuitarString gs; Humanizer human; Rng rng; NoiseBand nbTap; int model = MNylon;
    float x0 = 0, hp = 0, lowCut = 0, lpK = 1, tone = 0, tap = 0, tapFall = 0, lastHz = 0, lastOct = 0, humanAmt = 0;
    bool rings = false, wasUp = false; float liftMul = 1; // the lift's fade against the string's own (1.12 round 3)
    int riseWait = 0; float riseT = 1, riseStep = 0; // the stroke's rise (1.12, round 2): the string comes up over 4 to 15 ms on an eased curve, not in a sample
    void strike(int m, const ModelIn& in, uint32_t seed, bool again) {
        const Kind& K = kind(m); model = m; const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k;
        const int s = in.string >= 0 && in.string < K.strings ? in.string : stringFor(K, note, 0, 0, in.tuning); const float fret = std::max(note - openOf(K, s, in.tuning), 0.f); const bool open = fret < .5f && note >= openOf(K, 0, in.tuning) - .5f;
        // the fret hand (shared by the synth's voices): did it come along this string from another fret a moment ago (a squeak), and how far
        int jump = 0; bool recent = false;
        if (FretHand* h = in.hand) { if (h->fret[s] >= 0 && h->now - h->at[s] < (int64_t)(.6f * in.sr)) { jump = (int)std::lround(fret - h->fret[s]); recent = true; } h->fret[s] = fret; h->at[s] = h->now; }
        // a string at a fret is the same every time it is played: its beats and fades come from it; only the stroke differs a little, more the harder
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * m + 97 * s) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1;
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.03f); cur ^= 1; } // plucked again while ringing: the old swing gives way
        Modes& md = str[cur]; md.clear(); knock.clear(); hp = 0; wasUp = false; lastHz = in.hz; lastOct = 0; tap = 0;
        // Mute: open and ringing to the left, natural at .3, the palm on the strings towards .75, a dead note at the top
        const float mute = k[2], palm = std::clamp((mute - .3f) / .45f, 0.f, 1.f), dead = std::clamp((mute - .75f) / .25f, 0.f, 1.f), ring = mute < .3f ? std::exp2((.3f - mute) / .3f * .5f) : std::exp2(-3.5f * palm);
        x0 = std::pow(.1f + .9f * v, 1.25f) * (1 + .04f * v * stroke.bi()) * K.level; humanAmt = k[4];
        const float pick = k[0], position = K.electric ? .5f : k[1]; // Pick: a thumb, a finger, a nail, a pick; Position (acoustics): over the neck to the bridge
        GuitarPluck pl = GuitarPluck::of(K, pick, position, v, s, open, palm, stroke.bi());
        if (!in.low) pl.fc *= std::exp2(K.tilt * (s - .5f * (K.strings - 1))); // each string its own brightness (1.13: the recorded single coil climbs from 470 Hz on the low E to 2600 on the high E); a bass, played an octave down, has strings of its own
        float B = K.stiff[s] * std::exp2(fret / 6), tau1 = std::max(byKey(note, K.tau, K.per) * ring * (open ? 1.25f : 1.f), .05f), fd = K.fd * (open ? 1.2f : 1.f) * std::exp2(-1.5f * palm) * (K.electric ? std::exp2(3 * (k[3] - kModels[m].def[3])) : 1.f); // 1.13: on an electric, Tone is the strings' age too: at the model's default Tone the strings as fitted, old strings (Tone down) lose their treble fast, new ones (Tone up) ring bright for longer
        { const float depth = stroke.bi(); x0 *= 1 + .06f * depth; pl.fc *= std::exp2(.2f * depth); tau1 *= 1 + .15f * stroke.bi(); // every note its own (1.12 round 3): a deeper pull is louder and fuller, a lighter one thinner, and no two fades are alike
          if (pick < .5f && in.string >= 0) { if (s <= 2) { pl.fc *= .9f; pl.soft += .06f; } else if (s == 5) { pl.fc *= .93f; x0 *= .95f; } else if (s == 4) pl.fc *= .96f; } // the thumb's flesh on the wound strings; the ring and the middle lighter and rounder than the index
          liftMul = 51 / (40 + 80 * (.5f + .5f * stroke.bi()) * (s <= 2 ? 1.2f : 1.f)); } // the fade once the finger lets go: 40 to 120 ms, the bass strings slower
        if (in.harm) { pl.fc *= .5f; pl.soft += .3f; tau1 *= 1.5f; x0 *= .7f; } // a natural harmonic: the finger lets only the node's partials through, pure and bell-like, and it rings long
        const float ny = .46f * (float)in.sr, rg = 6.9f / .08f; // let go: the finger or palm stops the string in 80 ms
        // what the body or the pickup does to each partial
        const float bodyAmt = K.electric ? 1.f : 2 * k[3], xp = K.electric ? GuitarPickup::place(k[1], fret) : 0;
        if (K.electric) gs.partials(in.hz, B, ny, pl, [&](float f) { return GuitarPickup::shape(K, f); }, [&](int n) { return GuitarPickup::comb(n, xp); }, dead, x0);
        else gs.partials(in.hz, B, ny, pl, [&](float f) { return GuitarBody::shape(K, f, bodyAmt); }, [](int) { return 1.f; }, dead, x0);
        // the hand: the string waits while the pick drags over it, then lets go
        const int pre = human.strike(K, x0, pick, v, humanAmt, wound(K, s), K.electric != 0, jump, recent, in.hz, note, rng, stroke, in.sr, std::max(palm, dead), (in.string >= 0 ? .7f : 1.f) * (in.harm ? .3f : 1.f), in.sweep); // a string reached in a strum clicks lighter
        md.startLater(pre); gs.course(md, K, in.hz, B, note, tau1, fd, rg, rng, 1, 1, 1, in.harm ? 5 : GuitarString::kParts);
        if (K.courses >= 2) { // 1.13: each pair is tuned its own way, as on a real twelve-string (3 to 8 cents, the octave strings a shade sharp), and the stroke reaches the second string of the pair 1 to 3 ms after the first: the thin octave string sits above and goes first on a down stroke, last on an up stroke
            const uint32_t hs = (uint32_t)(s * 2654435761u + m * 40503u); const float cents = 3 + 5 * ((hs >> 8) % 1000) / 999.f, sign = K.courses == 3 && s < 4 ? 1.f : ((hs >> 20) & 1 ? 1.f : -1.f);
            const float gap = (1 + 2 * std::fabs(stroke.bi())) * .001f * (float)in.sr; const bool pairFirst = in.sweep > 0; const int dPair = pairFirst ? 0 : (int)gap, dMain = pairFirst ? (int)gap : 0;
            if (dMain > 0) md.shiftStart(dMain); // the main string was added above: it waits when the pair's string goes first
            if (K.courses == 2 || s >= 4) { md.startLater(pre + dPair); gs.course(md, K, in.hz, B, note, tau1, fd, rg, rng, std::exp2(sign * cents / 1200.f), K.courses == 2 ? 1.f : .8f, 1, 24, false); } // the unison pair
            else { md.startLater(pre + dPair); gs.course(md, K, in.hz, B, note, tau1, fd, rg, rng, 2 * std::exp2(cents / 1200.f), .55f, .4f, 20, false); } } /* 1.13 cycle 34: the second string of a pair has no swell doubles, the pair beats by itself (a fifth of the twelve-string's modes) */ // the octave string: thinner, brighter
        // the pick meets the string, the body or the pickup takes the blow: louder muted and dead, where the strings give little, and on a very hard hit
        const float thump = x0 * (.35f + .45f * v) * std::exp2(.3f * v * stroke.bi()) * (1 + 1.5f * palm + 2.5f * dead) * (K.electric ? .5f : bodyAmt) * .05f * Humanizer::thump(v, humanAmt);
        knock.startLater(pre);
        { const float riseMs = (std::max(palm, dead) > .3f ? 3 + 6 * (1 - v) : pick > .5f ? 4 + 12 * (1 - v) : 14 + 24 * (1 - v)) * (s < 2 ? 1.25f : 1.f) * (K.electric ? .6f : 1.f); riseWait = pre; riseT = 0; riseStep = 1 / (riseMs * .001f * (float)in.sr); } // a pick rises faster than a finger, a soft stroke and a bass string slower, a muted one quickest
        if (K.electric) knock.add(130 / in.hz, thump * 1.5f, 6.9f / .03f, 6.9f / .03f); else GuitarBody::knock(knock, K, in.hz, thump, rng);
        nbTap = {}; lowCut = 1 - std::exp(-6.2832f * 30 / (float)in.sr);
        lpK = K.electric ? GuitarPickup::toneK(k[3], in.sr) : 1; // Tone: the pot
        rings = true;
    }
    void render(float* out, int len, const ModelIn& in, float gain) {
        alignas(16) float x[16] = {};
        // a hammer-on or pull-off: the note jumped under the hand within one step (not a slide, which moves a little every step), the string keeps ringing at the new length with a tap
        const float oct = lastHz > 0 ? std::log2(in.hz / lastHz) : 0;
        if (!in.up && in.slideRate <= 0 && std::fabs(oct) > .05f && std::fabs(lastOct) < .005f) { tap = x0 * .06f * humanAmt; tapFall = std::exp(-1 / (.006f * (float)in.sr)); } // a slide's fret steps bump instead (Humanizer)
        if (in.up && !wasUp) { str[0].slower(liftMul); str[1].slower(liftMul); } // the finger lets go: this note's own lift
        human.block(oct, in.up, wasUp, len, in.sr, rng, in.slideRate); lastHz = in.hz; lastOct = oct; wasUp = in.up;
        const float hz = in.hz * human.pitchRatio();
        for (int b = 0; b < 2; ++b) { str[b].tune(hz, in.sr, in.up); str[b].run(x, len, 1); }
        if (riseT < 1) for (int i = 0; i < len; ++i) { if (riseWait > 0) { --riseWait; continue; } const float u = 1 - riseT; x[i] *= 1 - u * u * u * u * u; riseT = std::min(1.f, riseT + riseStep); } // ease-out quint: fast at first, easing into full level
        knock.tune(in.hz, in.sr, in.up); knock.run(x, len, 1);
        human.render(x, len, rng);
        if (tap > 1e-5f) { const float g = NoiseBand::coefG(2500, in.sr); for (int i = 0; i < len; ++i) { x[i] += tap * nbTap.next(rng.bi(), g, .6f); tap *= tapFall; } }
        for (int i = 0; i < len; ++i) { if (lpK < 1) { tone += (x[i] - tone) * lpK; x[i] = tone; } hp += (x[i] - hp) * lowCut; out[i] += gain * (x[i] - hp); }
        rings = !(str[0].quiet() && str[1].quiet() && knock.quiet() && human.quiet() && tap <= 1e-5f);
    }
    void choke() { str[0].fadeOut(.045f); str[1].fadeOut(.045f); human.slide = human.slideTo = 0; } // the pick lands on the ringing string: it stops, a new note is coming
    bool quiet() const { return !rings; }
};

} // namespace engine
