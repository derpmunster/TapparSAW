// Guitars (1.12, dev/GUITAR.md). The player is the source, the strings ring, and the body or the pickups filter what they give.
// This file puts the parts together, one per voice: the kind and its strings (GuitarString.h), what the body does to them and
// its knock (GuitarBody.h), what a pickup hears (GuitarPickup.h), and the hand's noises, slop and wobble (GuitarHuman.h).
// A pluck puts a comb of energy into one string of a real guitar (the one a guitarist would use for the note), its partials
// stretch with the string's stiffness and each fades its own way in two swings, an acoustic body lifts and dips them at its
// resonances and knocks once, an electric pickup hears the string from where it sits and rings at its own resonance. Palm muting
// and dead notes, hammer-ons and pull-offs (a note that changes under the hand), strums (the voice is told when its string is
// reached and which string it is), courses of two strings (twelve-string, mandolin). Stage 2 adds the body's chamber and the
// open strings ringing along, run once per synth; Stage 3 the amp and the cabinet.
// The acoustics are measured against FluidR3's GM guitars (MIT; nothing of them ships): dev/bench/guitar_cmp.py. The solid electrics
// are measured against real players' raw signals since 1.14 (dev/bench/realguitar.py): a sound font's single notes are steady and
// all alike, and an amp turns that into an organ. An electric played an octave down keeps 1.13's heavy strings; the Bass Guitar (1.16)
// has strings, hands and an amp of its own (GuitarBass.h).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "GuitarString.h"
#include "GuitarBass.h"
#include "GuitarSitar.h"
#include "GuitarBody.h"
#include "GuitarPickup.h"
#include "GuitarHuman.h"

namespace engine {

struct Guitar : GuitarKind {
    Modes str[2], knock; int cur = 0; GuitarString gs; Humanizer human; Rng rng; NoiseBand nbTap; int model = MNylon;
    float x0 = 0, hp = 0, lowCut = 0, lpK = 1, tone = 0, tap = 0, tapFall = 0, lastHz = 0, lastOct = 0, humanAmt = 0;
#ifdef TAPPARSAW_BENCH
    static float benchOf(const char* n, float d) { const char* e = std::getenv(n); return e ? (float)std::atof(e) : d; }
    float kPlaceVar = benchOf("GPLACE", .28f), kPickVar = benchOf("GPICK", .5f), kLoudVar = benchOf("GLOUD", .15f), kFleshVar = benchOf("GFLESH", .5f), kLoudBody = benchOf("GBODY", .25f), kLean = benchOf("GLEAN", .3f), kSharp = benchOf("GSHARP", 4), kDull = benchOf("GDULL", 2.5f), kWorn = benchOf("GWORN", 45), kWaver = benchOf("GWAVER", .12f), kBite = benchOf("GBITE", 1.5f), kSpot = benchOf("GSPOT", .3f), kTouch = benchOf("GTOUCH", .75f);
#else
    static constexpr float kPlaceVar = .28f, kPickVar = .5f, kLoudVar = .15f, kFleshVar = .5f, kLoudBody = .25f, kLean = .3f, kSharp = 4, kDull = 2.5f, kWorn = 45, kWaver = .12f, kBite = 1.5f, kSpot = .3f, kTouch = .75f; // two notes in a row on a solid electric: octaves of the pick's place, its edge, the loudness, the finger's flesh, and cents; on every guitar (1.16) how far the hand wanders along the strings, in octaves, and how far one partial strays from one stroke to the next, in doublings
#endif
    // 1.14: a finger that shakes or bends the string: the treble dips as the string is pushed up (1 to 3 dB at 2 kHz for half a semitone, in real playing) and wears away twice as fast as under a finger that holds still
    float cents = 0, resting = 0, worn = 0, waver = 0, waverB = 0, bite = 0, biteLow = 0, wornG = 1, shelfLow = 0, shelfG = 1, struckHz = 0;
    void shake(float* x, int len, float hz, float sr) {
        const float c = 1200 * std::log2(hz / struckHz), dt = len / sr; if (std::fabs(c - cents) > 45) resting += c - cents; // another fret, not a bend
        cents = c; resting += (c - resting) * std::min(1.f, dt / .3f); const float d = std::clamp(c - resting, -80.f, 80.f); worn = std::min(worn + dt * kWorn * std::fabs(d) / 25, 30.f);
        { const float to = 1 - std::exp(-dt * 6.2832f * 14); waver += (rng.bi() - waver) * to; waverB += (waver - waverB) * to; } // the finger's own unrest, up to some 14 times a second
        const float g = std::pow(10.f, -(kDull * d / 50 + worn) / 20) * std::max(1 + kWaver * std::sqrt(3 / std::max(dt * 6.2832f * 14, 1e-4f)) * waverB * (.35f + 1.85f * humanAmt), .3f), all = std::pow(10.f, -.1f * worn / 20), k = 1 - std::exp(-6.2832f * 900 / sr), step = (g - shelfG) / len, stepAll = (all - wornG) / len;
        const float kb = 1 - std::exp(-6.2832f * 3500 / sr), fall = std::exp(-1 / (.06f * sr)); // the bite: a picked string starts 6 dB brighter at 3 kHz and 12 at 5 kHz than it is a tenth of a second later, more than its partials' own fades give
        for (int i = 0; i < len; ++i) { shelfG += step; shelfLow += (x[i] - shelfLow) * k; wornG += stepAll; x[i] = wornG * (shelfLow + shelfG * (x[i] - shelfLow)); biteLow += (x[i] - biteLow) * kb; x[i] += bite * (x[i] - biteLow); bite *= fall; }
    }
    float sharp = 0; // this note's own cents, from the finger that presses it (1.14)
    bool rings = false, wasUp = false, solid = false; float liftMul = 1; // the lift's fade against the string's own (1.12 round 3)
    bool bass = false, sitar = false; // the electric bass (1.16), the electric sitar (1.25)
    int riseWait = 0; float riseT = 1, riseStep = 0; // the stroke's rise (1.12, round 2): the string comes up over 4 to 15 ms on an eased curve, not in a sample
    void strike(int m, const ModelIn& in, uint32_t seed, bool again) {
        const Kind& K = kind(m, in.low); model = m; bass = K.electric == 4; sitar = m == MSitar; if (bass) { strikeBass(K, in, seed, again); return; } if (sitar) { strikeSitar(K, in, seed, again); return; }
        solid = K.loss > 0; const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k;
        const int s = in.string >= 0 && in.string < K.strings ? in.string : K.loss > 0 ? leadString(K, note, in.tuning) : stringFor(K, note, 0, 0, in.tuning); const float fret = std::max(note - openOf(K, s, in.tuning), 0.f); const bool open = fret < .5f && note >= openOf(K, 0, in.tuning) - .5f;
        // a string at a fret is the same every time it is played: its beats and fades come from it; only the stroke differs a little, more the harder
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * m + 97 * s) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1;
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.03f); cur ^= 1; } // plucked again while ringing: the old swing gives way
        Modes& md = str[cur]; md.clear(); knock.clear(); hp = 0; wasUp = false; lastHz = in.hz; lastOct = 0; tap = 0;
        // Mute: open and ringing to the left, natural at .3, the palm on the strings towards .75, a dead note at the top
        const float mute = k[2], palm = std::clamp((mute - .3f) / .45f, 0.f, 1.f), dead = std::clamp((mute - .75f) / .25f, 0.f, 1.f), ring = mute < .3f ? std::exp2((.3f - mute) / .3f * .5f) : std::exp2(-3.5f * palm);
        x0 = std::pow(.1f + .9f * v, 1.25f) * (1 + .04f * v * stroke.bi()) * K.level; humanAmt = k[4];
        const float pick = k[0], position = K.electric ? .5f : k[1]; // Pick: a thumb, a finger, a nail, a pick; Position (acoustics): over the neck to the bridge
        GuitarPluck pl = GuitarPluck::of(K, pick, position, v, s, open, K.loss > 0 ? .2f * palm : palm, stroke.bi()); // a muted electric string starts as bright as an open one (1.16)
        if (!in.low) pl.fc *= std::exp2(K.tilt * (s - .5f * (K.strings - 1))); // each string its own brightness (1.13: the recorded single coil climbs from 470 Hz on the low E to 2600 on the high E); a bass, played an octave down, has strings of its own
        const float palmed = std::exp2(-1.5f * palm); float B = K.stiff[s] * std::exp2(fret / 6), tau1 = std::max(byKey(note, K.tau, K.per) * ring * (open ? 1.25f : 1.f), .05f), fd = K.fd * (open ? 1.2f : 1.f) * palmed * (K.electric ? std::exp2(3 * (k[3] - kModels[m].def[3])) : 1.f); // 1.13: on an electric, Tone is the strings' age too: at the model's default Tone the strings as fitted, old strings (Tone down) lose their treble fast, new ones (Tone up) ring bright for longer
        float own = 1, lean = 0; bite = sharp = cents = resting = worn = 0; shelfG = wornG = 1; struckHz = in.hz;
        if (K.loss > 0) { x0 *= std::exp2(.45f * palm * (1 - dead)); /* a muted string is struck as loud as an open one, though it gives less (1.16) */ // 1.14: how much two notes in a row differ on a real electric: 5 dB in how bright they start (ours differed by 0.8, and sounded like a sequencer), 2 dB in loudness, 5 cents in pitch. The pick lands nearer the bridge or the neck, flatter or on its edge; a finger presses the string sharp or lies flatter and dulls it
            auto dice = [&] { return stroke.bi() + stroke.bi() + stroke.bi(); }; const float loose = (in.string >= 0 && in.sweep != 0 ? .6f : 1.f) * (.5f + 1.45f * humanAmt) * in.loose, flat = dice(); // a chord's grip holds its strings more alike than single notes are
            pl.place = std::clamp(pl.place * std::exp2(kPlaceVar * loose * dice()), .05f, .3f); pl.fc *= std::exp2(kPickVar * loose * flat); x0 *= std::exp2(kLoudVar * loose * dice());
            own = std::exp2(kFleshVar * loose * dice()) * (open ? 1.f : 1 + .7f * std::clamp(std::log2(in.hz / 110) / 1.5f, 0.f, 1.f)); /* the treble goes twice as fast under a finger high on the neck as on a long string */ bite = pick < .4f ? 0 : kBite * (.35f + .85f * v) * (1 - .5f * palm) * std::exp2(.4f * dice()); sharp = open ? 0 : std::clamp(kSharp * loose * (dice() + .4f), -14.f, 18.f); }
        else if (m == MMandolin) x0 *= std::exp2(kLoudBody * (in.sweep != 0 ? .3f : 1.f) * (.35f + 1.3f * humanAmt) * in.loose * (stroke.bi() + stroke.bi() + stroke.bi())); // its pairs of strings do the rest
        else { const float loose = (in.string >= 0 && in.sweep != 0 ? .85f : 1.f) * (.35f + 1.3f * humanAmt) * in.loose; auto dice = [&] { return stroke.bi() + stroke.bi() + stroke.bi(); }; lean = kLean * (.6f + .9f * pick) * loose * dice(); x0 *= std::exp2(kLoudBody * loose * dice()); } // 1.16: and on a guitar with a body, about 1 dB in loudness and 2 dB in brightness between two equal notes (a pick flatter or on its edge, a nail or more flesh); until then a lead line had a third of a decibel
        { const float depth = stroke.bi(); x0 *= 1 + .06f * depth; pl.fc *= std::exp2(.2f * depth); tau1 *= 1 + .15f * stroke.bi(); // every note its own (1.12 round 3): a deeper pull is louder and fuller, a lighter one thinner, and no two fades are alike
          if (pick < .5f && in.string >= 0) { if (s <= 2) { pl.fc *= .9f; pl.soft += .06f; } else if (s == 5) { pl.fc *= .93f; x0 *= .95f; } else if (s == 4) pl.fc *= .96f; } // the thumb's flesh on the wound strings; the ring and the middle lighter and rounder than the index
          liftMul = 51 / (40 + 80 * (.5f + .5f * stroke.bi()) * (s <= 2 ? 1.2f : 1.f)); } // the fade once the finger lets go: 40 to 120 ms, the bass strings slower
        if (in.harm) { pl.fc *= .5f; pl.soft += .3f; tau1 *= 1.5f; x0 *= .7f; } // a natural harmonic: the finger lets only the node's partials through, pure and bell-like, and it rings long
        const float ny = .46f * (float)in.sr, rg = 6.9f / .08f; // let go: the finger or palm stops the string in 80 ms
        // 1.16: the hand that picks stays where it is while the other one shortens the string, so the pluck lies nearer the middle of what still sounds on every higher fret, and every fret gets
        // an uneven mix of partials of its own. And no two strokes are alike: on six recorded players the same partial of the same note, played again, came 3 dB (the second) to 6 dB (from the
        // seventh up) louder or softer, each for itself. Until then all frets had one mix and two strokes differed by half a decibel, which is what a sampled keyboard does (dev/LEDGER-116.md, 3f).
        const float loose = (.35f + 1.3f * humanAmt) * in.loose; { float p = pl.place * std::exp2(fret / 12 + in.reach); if (K.loss <= 0) p *= std::exp2(kSpot * loose * (stroke.bi() + stroke.bi())); pl.place = std::max(p > .5f ? 1 - p : p, .03f); }
        float touch[GuitarString::kParts + 1]; for (int n = 1; n <= GuitarString::kParts; ++n) touch[n] = std::exp2(lean * std::log2((float)n) + (model == MMandolin ? .5f : K.loss > 0 ? .8f : 1.f) * kTouch * loose * std::min(1.f, .1f + .2f * (n - 1)) * (stroke.bi() + stroke.bi() + stroke.bi()));
        float lin = 0, quad = 6.9f / (tau1 * fd * fd); if (K.wear[0] + K.wear[1] > 0) { const float w = std::pow(K.wear[2], (float)s) * (open ? .8f : 1.f) / (palmed * palmed); lin = K.wear[0] * w * 1.151e-4f; quad = K.wear[1] * w * 1.151e-7f; } // the finger that holds the string takes some too
        // what the body or the pickup does to each partial
        const float bodyAmt = K.electric ? 1.f : 2 * k[3], xp = K.electric ? GuitarPickup::place(k[1], fret) : 0;
        if (K.electric) gs.partials(in.hz, B, ny, pl, [&](float f) { return GuitarPickup::shape(K, f); }, [&](int n) { return touch[n] * (K.loss > 0 ? GuitarPickup::combSigned(n, xp, K.electric == 2 ? .009f * std::exp2(fret / 12) : 0) : GuitarPickup::comb(n, xp)); }, dead, x0);
        else gs.partials(in.hz, B, ny, pl, [&](float f) { return GuitarBody::shape(K, f, bodyAmt); }, [&](int n) { return touch[n]; }, dead, x0);
        if (in.scrape > 0) gs.parts = 0; // no note, only the pick on the winding
        // the hand: the string waits while the pick drags over it, then lets go
        const int pre = human.strike(K, x0, pick, v, humanAmt, wound(K, s), K.electric != 0, in.hz, note, rng, stroke, in.sr, std::max(palm, dead), (in.string >= 0 ? .7f : 1.f) * (in.harm ? .3f : 1.f), in.sweep); // a string reached in a strum clicks lighter
        if (in.scrape > 0) human.rakeFor(in.scrape, x0, in.hz, stroke);
        md.startLater(pre);
        if (K.loss > 0) { // 1.14: the solid electrics. The palm's grip: light at .58, firm at .71, heavy at .84, a dead note above. Below .58 it eases in (1.16): until then a Mute of .35 already took 5 dB and most of the ring from a chord, and half the clean presets sat just there
            const float ease = std::min(1.f, palm / .62f), grip = std::exp2(2.2f * (palm - 1)) * ease * ease, rung = std::max(byKey(note, K.tau, K.per) * (mute < .3f ? std::exp2((.3f - mute) / .3f * .5f) : 1.f) * (open ? 1.25f : 1.f), .05f) * (1 + .15f * stroke.bi()) * (in.harm ? 1.5f : 1.f);
            gs.solid(md, K, in.hz, rung, K.wear[0] > 0 ? K.wear[0] * std::pow(K.wear[2], (float)s) * 1.151e-4f : K.loss, grip, dead, wound(K, s), std::exp2(.4f * stroke.bi()), rng, in.harm ? 5 : GuitarString::kParts, own); liftMul = 1;
        } else gs.course(md, K, in.hz, B, note, tau1, lin, quad, rg, rng, stroke, 1, 1, 1, in.harm ? 5 : GuitarString::kParts);
        if (K.courses >= 2) { // 1.13: each pair is tuned its own way, as on a real twelve-string (3 to 8 cents, the octave strings a shade sharp), and the stroke reaches the second string of the pair 1 to 3 ms after the first: the thin octave string sits above and goes first on a down stroke, last on an up stroke
            const uint32_t hs = (uint32_t)(s * 2654435761u + m * 40503u); const float cents = K.courses == 2 ? 1.5f + 2.5f * ((hs >> 8) % 1000) / 999.f : 3 + 5 * ((hs >> 8) % 1000) / 999.f, sign = K.courses == 3 && s < 4 ? 1.f : ((hs >> 20) & 1 ? 1.f : -1.f);
            const float gap = (K.courses == 2 ? .1f + .2f * std::fabs(stroke.bi()) : 1 + 2 * std::fabs(stroke.bi())) * .001f * (float)in.sr; /* a mandolin's pairs lie closer than a twelve-string's: at 3 ms the two strings cancelled each other's deepest tone (1.16) */ const bool pairFirst = in.sweep > 0; const int dPair = pairFirst ? 0 : (int)gap, dMain = pairFirst ? (int)gap : 0;
            if (dMain > 0) md.shiftStart(dMain); // the main string was added above: it waits when the pair's string goes first
            if (K.courses == 2 || s >= 4) { md.startLater(pre + dPair); gs.course(md, K, in.hz, B, note, tau1, lin, quad, rg, rng, stroke, std::exp2(sign * cents / 1200.f), K.courses == 2 ? 1.f : .8f, 1, 24, false); } // the unison pair
            else { md.startLater(pre + dPair); gs.course(md, K, in.hz, B, note, tau1, lin, quad, rg, rng, stroke, 2 * std::exp2(cents / 1200.f), .55f, .4f, 20, false); } } /* 1.13 cycle 34: the second string of a pair has no swell doubles, the pair beats by itself (a fifth of the twelve-string's modes) */ // the octave string: thinner, brighter
        // the pick meets the string, the body or the pickup takes the blow: louder muted and dead, where the strings give little, and on a very hard hit
        const float thump = x0 * (K.blow[2] > 0 ? .63f + .1f * v : .35f + .45f * v) * std::exp2(.3f * v * stroke.bi()) * (1 + 1.5f * palm + 2.5f * dead) * (K.electric ? .5f : bodyAmt * K.blow[1]) * .05f * Humanizer::thump(v, humanAmt);
        knock.startLater(pre);
        { const float riseMs = (std::max(palm, dead) > .3f ? 3 + 6 * (1 - v) : pick > .5f ? 4 + 12 * (1 - v) : 14 + 24 * (1 - v)) * (s < 2 ? 1.25f : 1.f) * (K.electric ? .6f : 1.f); riseWait = pre; riseT = 0; riseStep = 1 / (riseMs * .001f * (float)in.sr); } // a pick rises faster than a finger, a soft stroke and a bass string slower, a muted one quickest
        if (K.electric) knock.add(130 / in.hz, thump * 1.5f, 6.9f / .03f, 6.9f / .03f); else GuitarBody::knock(knock, K, in.hz, thump, rng);
        nbTap = {}; lowCut = 1 - std::exp(-6.2832f * 30 / (float)in.sr);
        lpK = K.electric ? GuitarPickup::toneK(k[3], in.sr) : 1; // Tone: the pot
        rings = true;
        if (in.hand) in.hand->shake((.3f + .7f * v) * (1 - palm)); // the pick and the landing finger shake the other strings too (1.14)
    }
    // 1.16: the electric bass. Two fingers take turns, the second a shade softer and rounder; after a rest the first one starts. Human sets how far two strokes lie apart.
    void strikeBass(const Kind& K, const ModelIn& in, uint32_t seed, bool again) {
        const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k; const int s = in.string >= 0 && in.string < K.strings ? in.string : stringFor(K, note); const float fret = std::max(note - K.open[s], 0.f);
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * MBass + 97 * s) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; auto dice = [&] { return stroke.bi() + stroke.bi() + stroke.bi(); };
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.03f); cur ^= 1; }
        Modes& md = str[cur]; md.clear(); knock.clear(); hp = 0; wasUp = false; solid = true; lastHz = struckHz = in.hz; lastOct = 0; tap = 0; bite = 0; cents = resting = worn = 0; shelfG = wornG = 1;
        const float pick = k[0], mute = k[2], palm = std::clamp((mute - .3f) / .45f, 0.f, 1.f), dead = std::clamp((mute - .75f) / .25f, 0.f, 1.f), loose = (.4f + 1.2f * k[4]) * in.loose; humanAmt = k[4];
        const int turn = in.hand ? in.hand->turn() : 0;
        const float second = turn && pick < .55f ? 1.f : 0.f, up = turn && pick >= .55f && in.sweep == 0 ? 1.f : 0.f; // the other finger, or the pick coming back up
        x0 = 1.1f * std::pow(.1f + .9f * v, 1.55f) * K.level * std::exp2(.8f * loose * dice() - (.12f * second + .08f * up) * std::min(1.f, 2.5f * humanAmt)) * (1 - .5f * dead);
        const BassString::Hand hand = BassString::Hand::of(pick, k[1], v, palm, std::exp2(.15f * loose * dice() + .05f * second + in.reach), .5f * loose * dice() - .2f * second + .12f * up, .15f * loose * dice(), s);
        sharp = fret < .5f ? 0 : std::clamp(2.5f * loose * dice(), -8.f, 8.f);
        const float grip = 105 * std::pow(palm / .667f, 1.5f) + 900 * dead * dead;
        const int pre = human.strike(K, x0, pick, v, humanAmt, true, true, in.hz, note, rng, stroke, in.sr, std::max(palm, dead), 1 - .7f * palm); md.startLater(pre); // under the palm the tap is all but gone
        BassString::pluck(md, K, in.hz, s, fret, .46f * (float)in.sr, x0, hand, k[3], palm, grip, std::exp2(.4f * stroke.bi()), rng); liftMul = 1;
        riseWait = pre; riseT = 0; riseStep = 1 / ((pick >= .55f ? 1.2f : 6 + 3 * (1 - v)) * (1 + 3.2f * palm * hand.pads) * .001f * (float)in.sr); // a pick lets go at once, a finger rolls off the string, and a finger under the palm slower still: too sharp a start is what gives a modelled bass away
        nbTap = {}; lowCut = 1 - std::exp(-6.2832f * 10 / (float)in.sr); lpK = 1; rings = true;
    }
    // 1.25: the electric sitar. A pick near the bridge, as a rule; the string bites a few cents sharp and settles, and the strings beside the frets answer.
    void strikeSitar(const Kind& K, const ModelIn& in, uint32_t seed, bool again) {
        const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k; const int s = in.string >= 0 && in.string < K.strings ? in.string : leadString(K, note, in.tuning); const float fret = std::max(note - openOf(K, s, in.tuning), 0.f); const bool open = fret < .5f && note >= openOf(K, 0, in.tuning) - .5f;
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * MSitar + 97 * s) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1; auto dice = [&] { return stroke.bi() + stroke.bi() + stroke.bi(); };
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.03f); cur ^= 1; }
        Modes& md = str[cur]; md.clear(); knock.fadeOut(.6f); if (knock.n > 60 || knock.quiet()) knock.clear(); /* the halo of the note before may go on a little */ hp = 0; wasUp = false; solid = true; lastHz = struckHz = in.hz; lastOct = 0; tap = 0; bite = 0; cents = resting = worn = 0; shelfG = wornG = 1;
        const float mute = k[2], palm = std::clamp((mute - .3f) / .45f, 0.f, 1.f), dead = std::clamp((mute - .75f) / .25f, 0.f, 1.f), loose = (.35f + 1.3f * k[4]) * in.loose; humanAmt = k[4];
        x0 = std::pow(.1f + .9f * v, 1.25f) * K.level * std::exp2(.14f * loose * dice());
        GuitarPluck pl = GuitarPluck::of(K, k[0], .5f, v, s, open, .2f * palm, stroke.bi()); pl.fc *= std::exp2(K.tilt * (s - .5f * (K.strings - 1)) + .3f * loose * dice()); { float p = pl.place * std::exp2(fret / 12 + in.reach + .2f * loose * dice()); pl.place = std::max(p > .5f ? 1 - p : p, .03f); }
        const float ease = std::min(1.f, palm / .62f), grip = std::exp2(2.2f * (palm - 1)) * ease * ease, ring = std::max(byKey(note, K.tau, K.per) * (mute < .3f ? std::exp2((.3f - mute) / .3f * .5f) : 1.f) * (open ? 1.2f : 1.f), .05f) * (1 + .12f * stroke.bi());
        sharp = 9 * k[1] * v * v * (1 - palm);
        const int pre = human.strike(K, x0, k[0], v, humanAmt, wound(K, s), true, in.hz, note, rng, stroke, in.sr, std::max(palm, dead), in.string >= 0 ? .7f : 1.f, in.sweep); if (in.scrape > 0) human.rakeFor(in.scrape, x0, in.hz, stroke);
        md.startLater(pre); if (in.scrape <= 0) { SitarString::pluck(md, in.hz, fret, K.stiff[s] * std::exp2(fret / 6), .46f * (float)in.sr, x0, pl, k[0], k[1] * (1 - .7f * palm), v, ring, grip, dead, wound(K, s), std::exp2(.3f * stroke.bi()), .5f * loose, rng, stroke); SitarString::halo(knock, in.hz, x0 * (1 - .8f * palm), k[3], rng); }
        liftMul = 1; riseWait = pre; riseT = 0; riseStep = 1 / ((k[0] > .5f ? 1.5f + 2 * (1 - v) : 5 + 5 * (1 - v)) * .001f * (float)in.sr);
        nbTap = {}; lowCut = 1 - std::exp(-6.2832f * 40 / (float)in.sr); lpK = 1; rings = true; if (in.hand) in.hand->shake((.3f + .7f * v) * (1 - palm));
    }
    void render(float* out, int len, const ModelIn& in, float gain) {
        alignas(16) float x[16] = {};
        // a hammer-on or pull-off: the note jumped under the hand within one step (not a slide, which moves a little every step), the string keeps ringing at the new length with a tap
        const float oct = lastHz > 0 ? std::log2(in.hz / lastHz) : 0;
        if (!in.up && in.slideRate <= 0 && std::fabs(oct) > .05f && std::fabs(lastOct) < .005f) { tap = x0 * .06f * humanAmt; tapFall = std::exp(-1 / (.006f * (float)in.sr)); } // a slide's fret steps bump instead (Humanizer)
        if (in.up && !wasUp) { const float lift = solid ? in.stop : liftMul; str[0].slower(lift); str[1].slower(lift); if (in.hand) in.hand->shake(.35f); } // the finger lets go: this note's own lift
        if (in.hand && !in.up) in.hand->holding.store(true, std::memory_order_relaxed);
        human.block(oct, in.up, wasUp, len, in.sr, rng, in.slideRate, in.stop); lastHz = in.hz; lastOct = oct; wasUp = in.up;
        if (sitar && sharp > 0) { sharp *= std::exp(-len / (.22f * (float)in.sr)); if (sharp < .05f) sharp = 0; } // the swing narrows and the string settles
        const float hz = in.hz * human.pitchRatio() * std::exp2(sharp / 1200);
        for (int b = 0; b < 2; ++b) { str[b].tune(hz, in.sr, in.up, in.even); str[b].run(x, len, 1); }
        if (solid && !bass && !sitar && struckHz > 0) shake(x, len, in.hz, (float)in.sr);
        if (riseT < 1) for (int i = 0; i < len; ++i) { if (riseWait > 0) { --riseWait; continue; } const float u = 1 - riseT; x[i] *= 1 - u * u * u * u * u; riseT = std::min(1.f, riseT + riseStep); } // ease-out quint: fast at first, easing into full level
        knock.tune(sitar ? struckHz : in.hz, in.sr, in.up, in.even); knock.run(x, len, 1);
        human.render(x, len, rng);
        if (tap > 1e-5f) { const float g = NoiseBand::coefG(2500, in.sr); for (int i = 0; i < len; ++i) { x[i] += tap * nbTap.next(rng.bi(), g, .6f); tap *= tapFall; } }
        for (int i = 0; i < len; ++i) { if (lpK < 1) { tone += (x[i] - tone) * lpK; x[i] = tone; } hp += (x[i] - hp) * lowCut; out[i] += gain * (x[i] - hp); }
        rings = !(str[0].quiet() && str[1].quiet() && knock.quiet() && human.quiet() && tap <= 1e-5f);
    }
    void choke() { str[0].fadeOut(.045f); str[1].fadeOut(.045f); human.slide = human.slideTo = 0; } // the pick lands on the ringing string: it stops, a new note is coming
    bool quiet() const { return !rings; }
};

} // namespace engine
