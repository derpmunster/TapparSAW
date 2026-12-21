// Guitars (1.12). The player is the source, the strings ring, and the body or the pickups filter what they give: a pick or a finger
// plucks one string of a real guitar at a point along it (sin(n pi place) / n, softened by what plucks it and how hard), the string
// is the one a guitarist would use for the note (its own gauge, the fret it is held at, an open string ringing longer and brighter),
// its partials stretch with the string's stiffness and each fades its own way, fast up high (fd) and in two swings (the string's
// two ways of moving, one fading slower than the other and a fraction of a hertz apart: the slow swell of a held note). An acoustic
// body lifts and dips the partials at its resonances (the air in the box, the top, the wood) and knocks once; an electric pickup hears
// the string from where it sits (a comb that moves with the fret), rings at its own resonance, and a tone pot rounds it off. Palm
// muting and dead notes, the pick's scrape and the fret hand's noise, hammer-ons and pull-offs (a note that changes under the hand),
// strums (the voice is told when its string is reached and which string it is), and courses of two strings (twelve-string, mandolin).
// Measured against FluidR3's GM guitars (MIT; nothing of them ships): see dev/bench/guitar_cmp.py.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#ifdef TAPPARSAW_BENCH
#include <cstdio>
#include <cstdlib>
#include <string>
#endif

namespace engine {

struct Guitar {
    struct Kind {
        int strings; float open[6]; float stiff[6]; // open pitches low to high (MIDI), and each open string's inharmonicity
        float tau, per, fd, aft, aftTau;             // the fade at middle C in s (60 dB), halving every per semitones; Hz above which partials fade faster; the slow swing's share and its longer fade
        float pickHz, place, noiseHz, level, hpHz, radHz; // the pick's brightness, where it plucks (from the bridge, of the length), its scrape, the model's level, where the body stops radiating, up to where it radiates better the higher the partial
        float body[6][3];                            // Hz, Q, dB: the body's resonances, or for an electric the pickup's (body[0]) and the hollow body's
        int electric;                                // 0 acoustic, 1 single coil, 2 humbucker, 3 hollow body
        int courses;                                 // 1 single strings, 2 pairs in unison, 3 the twelve-string's octave pairs on the lower four
    };
    enum { KNylon, KSteel, KParlour, KTwelve, KSingle, KHumbucker, KJazz, KUkulele, KMandolin, KBanjo, kKinds };
    static const Kind& kindAt(int i) {
        static const Kind k[kKinds] = {
            {6, {40, 45, 50, 55, 59, 64}, {4e-5f, 3e-5f, 2.5e-5f, 1.5e-5f, 1.2e-5f, 1e-5f}, 1.17f, 40, 4300, .2f, 4.45f, 2080, .157f, 2575, 1.25f, 41, 234, {{100, 7, 8.5f}, {200, 5, 5}, {420, 5, -1.7f}, {1050, 2, -.7f}, {1700, 3, -4}, {2800, 3, 4.5f}}, 0, 1},      // nylon: the classical guitar (fitted)
            {6, {40, 45, 50, 55, 59, 64}, {1.2e-4f, 9e-5f, 7e-5f, 5e-5f, 3e-5f, 2.5e-5f}, 1.55f, 27.6f, 7400, .2f, 3.f, 8670, .14f, 3000, 1.26f, 29.4f, 526, {{98, 7, 11.8f}, {195, 5, 8.1f}, {430, 4, .9f}, {650, 4, -1.1f}, {1750, 3, -7.3f}, {3500, 3, 4.6f}}, 0, 1},   // steel: a big round body (fitted)
            {6, {40, 45, 50, 55, 59, 64}, {1.2e-4f, 9e-5f, 7e-5f, 5e-5f, 3e-5f, 2.5e-5f}, 1.35f, 27.6f, 7400, .2f, 3.f, 8670, .15f, 3000, 1.33f, 60, 650, {{125, 7, 9}, {245, 5, 6.5f}, {520, 4, 1.5f}, {800, 3, .5f}, {1750, 3, -5}, {3600, 3, 4.5f}}, 0, 1},     // parlour: small and bright (steel moved up a quarter)
            {6, {40, 45, 50, 55, 59, 64}, {1.2e-4f, 9e-5f, 7e-5f, 5e-5f, 3e-5f, 2.5e-5f}, 1.55f, 27.6f, 7400, .2f, 3.f, 8670, .14f, 3000, 1.4f, 29.4f, 526, {{98, 7, 11.8f}, {195, 5, 8.1f}, {430, 4, .9f}, {650, 4, -1.1f}, {1750, 3, -7.3f}, {3500, 3, 4.6f}}, 0, 3},   // twelve-string: the steel body with octave pairs
            {6, {40, 45, 50, 55, 59, 64}, {9e-5f, 7e-5f, 5e-5f, 3.5e-5f, 2.5e-5f, 2e-5f}, 3.15f, 23, 8450, .106f, 3.9f, 4000, .155f, 3000, 1.06f, 42, 319, {{4085, 2, 8.1f}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 1, 1},                        // single coil: bright, glassy (fitted)
            {6, {40, 45, 50, 55, 59, 64}, {9e-5f, 7e-5f, 5e-5f, 3.5e-5f, 2.5e-5f, 2e-5f}, 3.8f, 33, 5500, .12f, 3.5f, 3600, .12f, 2800, 1.26f, 45, 380, {{2700, 1.1f, 6.5f}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}, {0, 1, 0}}, 2, 1},                 // humbucker: warm, thick (between the single coil and the jazz box)
            {6, {40, 45, 50, 55, 59, 64}, {9e-5f, 7e-5f, 5e-5f, 3.5e-5f, 2.5e-5f, 2e-5f}, 4.7f, 27.1f, 3380, .14f, 3.f, 3310, .076f, 2200, 1.f, 42, 455, {{2600, .84f, 6}, {170, 4, 5}, {350, 3, -1.1f}, {600, 3, -1.1f}, {0, 1, 0}, {0, 1, 0}}, 3, 1},         // hollow body jazz (fitted)
            {4, {60, 64, 67, 69, 0, 0}, {2e-5f, 1.5e-5f, 1.2e-5f, 1e-5f, 0, 0}, .9f, 40, 4300, .2f, 4.f, 2200, .2f, 2500, 1.9f, 180, 800, {{250, 6, 6}, {500, 4, 4}, {1100, 3, 1}, {2500, 3, 2}, {0, 1, 0}, {0, 1, 0}}, 0, 1},                          // ukulele: nylon, tiny body (from the nylon fit)
            {4, {55, 62, 69, 76, 0, 0}, {2e-4f, 1.5e-4f, 1e-4f, 7e-5f, 0, 0}, .9f, 28, 7400, .2f, 3.f, 6000, .12f, 3500, 1.5f, 180, 1200, {{240, 5, 6}, {480, 4, 4}, {900, 3, 1}, {2200, 3, 2}, {4000, 3, 3}, {0, 1, 0}}, 0, 2},                          // mandolin: steel pairs, short scale (from the steel fit)
            {5, {50, 55, 59, 62, 67, 0}, {4e-5f, 3e-5f, 2.5e-5f, 2e-5f, 2e-5f, 0}, .58f, 21, 5825, .21f, 2.5f, 4450, .1f, 3500, 1.9f, 70, 877, {{330, 2.5f, 8.1f}, {650, 2, 5}, {1300, 2, -1.7f}, {2600, 2, -.1f}, {4500, 2, 0}, {0, 1, 0}}, 0, 1},               // banjo: a drum head for a body (fitted)
        };
#ifdef TAPPARSAW_BENCH // dev/bench/guitar_fit.py tries values from GKIND="<kind> name=value ..." without a rebuild
        static Kind b[kKinds]; static bool init = false;
        if (!init) { for (int j = 0; j < kKinds; ++j) b[j] = k[j]; init = true;
            if (const char* e = std::getenv("GKIND")) { int j = 0; char name[16]; float val; int at = 0, n = 0; if (std::sscanf(e, "%d%n", &j, &n) == 1) { at = n; Kind& K = b[std::clamp(j, 0, kKinds - 1)];
                while (std::sscanf(e + at, " %15[a-zA-Z0-9]=%f%n", name, &val, &n) == 2) { at += n; std::string nm = name;
                    float* f = nm == "tau" ? &K.tau : nm == "per" ? &K.per : nm == "fd" ? &K.fd : nm == "aft" ? &K.aft : nm == "aftTau" ? &K.aftTau : nm == "pickHz" ? &K.pickHz : nm == "place" ? &K.place : nm == "noiseHz" ? &K.noiseHz
                        : nm == "level" ? &K.level : nm == "hpHz" ? &K.hpHz : nm == "radHz" ? &K.radHz : nm.size() == 2 && nm[0] == 'b' ? &K.body[nm[1] - '0'][2] : nm.size() == 2 && nm[0] == 'h' ? &K.body[nm[1] - '0'][0] : nm.size() == 2 && nm[0] == 'q' ? &K.body[nm[1] - '0'][1] : nullptr;
                    if (f) *f = val; } } } }
        return b[std::clamp(i, 0, kKinds - 1)];
#else
        return k[std::clamp(i, 0, kKinds - 1)];
#endif
    }
    static int kindOf(int model) { return model == MNylon ? KNylon : model == MSteel ? KSteel : std::clamp(model - MParlour + (int)KParlour, (int)KParlour, (int)kKinds - 1); }
    static const Kind& kind(int model) { return kindAt(kindOf(model)); }
    // The string a guitarist plays the note on: the one with the lowest fret, among strings `from` and up, leaving `keep` higher
    // strings for the higher notes of a chord. Below the lowest string the lowest plays it anyway.
    static int stringFor(const Kind& K, float note, int from = 0, int keep = 0) {
        int best = -1; float bestFret = 99;
        for (int s = std::max(from, 0); s < K.strings - keep; ++s) { const float fret = note - K.open[s]; if (fret < -.5f) continue; if (fret < bestFret) { bestFret = fret; best = s; } }
        return best >= 0 ? best : std::clamp(from, 0, K.strings - 1);
    }

    Modes str[2], knock; int cur = 0; NoiseBand nb, nb2, nb3; Rng rng; int model = MNylon;
    float noise = 0, noiseFall = 0, ng = 0, nk = 1, hp = 0, lowCut = 0, lp = 0, lpK = 1, damp = 0, dampFall = 0, dl = 0, x0 = 0, noiseAmt = 0, lastHz = 0, tapFall = 0, tap = 0;
    bool rings = false, wasUp = false;
    void strike(int m, const ModelIn& in, uint32_t seed, bool again) {
        const Kind& K = kind(m); model = m; const float note = noteOf(in.hz), v = std::clamp(in.vel, 0.f, 1.f), *k = in.k;
        const int s = in.string >= 0 && in.string < K.strings ? in.string : stringFor(K, note); const float fret = std::max(note - K.open[s], 0.f); const bool open = fret < .5f && note >= K.open[0] - .5f;
        // a string at a fret is the same every time it is played: its beats and fades come from it; only the stroke differs a little, more the harder
        rng.s = (uint32_t)(std::lround(note * 4) + 1000 * m + 97 * s) * 2654435761u | 1; Rng stroke; stroke.s = seed * 1664525u + 1013904223u | 1;
        if (again && !str[cur].quiet()) { str[cur].fadeOut(.03f); cur ^= 1; } // plucked again while ringing: the old swing gives way
        Modes& md = str[cur]; md.clear(); knock.clear(); hp = 0; wasUp = false; lastHz = in.hz; tap = 0;
        // Mute: open and ringing to the left, natural at .3, the palm on the strings towards .75, a dead note at the top
        const float mute = k[2], palm = std::clamp((mute - .3f) / .45f, 0.f, 1.f), dead = std::clamp((mute - .75f) / .25f, 0.f, 1.f), ring = mute < .3f ? std::exp2((.3f - mute) / .3f * .5f) : std::exp2(-3.5f * palm);
        x0 = std::pow(.1f + .9f * v, 1.25f) * (1 + .04f * v * stroke.bi()) * K.level;
        const float place = std::clamp(K.place * std::exp2(-2.2f * (k[1] - .5f)) * (1 + .05f * v * stroke.bi()) * (K.electric ? 1.f : 1 + .25f * std::max(2 - s, 0) / 2), .04f, .48f); // the thumb plucks the bass strings further from the bridge // Position (acoustics): over the neck to the bridge
        const float pick = K.electric ? .55f : k[0]; // electrics: Pick stays the first knob
        const float fc = K.pickHz * std::exp2(2.6f * (k[0] - .5f)) * (.45f + .9f * v) * std::exp2(.1f * v * stroke.bi()) * (open ? 1.1f : 1.f) * std::exp2(-1.2f * palm), soft = .85f + .55f * (1 - k[0]); // a finger rounds more than a pick
        const float fv = 7000 * std::exp2(3 * (v - .7f)); // a soft stroke bends the string over a wider patch: duller, whatever the pick
        const float B = K.stiff[s] * std::exp2(fret / 6), tau1 = std::max(byKey(note, K.tau, K.per) * ring * (open ? 1.25f : 1.f), .05f), fd = K.fd * (open ? 1.2f : 1.f) * std::exp2(-1.5f * palm);
        const float ny = .46f * (float)in.sr, rg = 6.9f / .08f; // let go: the finger or palm stops the string in 80 ms
        // what the body or the pickup does to each partial
        const float bodyAmt = K.electric ? 1.f : 2 * k[3], xp = K.electric ? .22f * std::exp2(-2.14f * k[1]) * std::exp2(fret / 12) : 0; // Pickup: neck to bridge, as a share of the string's sounding length
        auto shape = [&](float f) {
            float g = 1;
            if (K.electric) { const auto& p = K.body[0]; const float r = f / p[0] - p[0] / f; g *= std::exp2(p[2] / 6.02f / (1 + p[1] * p[1] * r * r)) / std::sqrt(1 + std::pow(f / (1.7f * p[0]), 4.f)); // the coil's resonance, then its fall
                for (int i = 1; i < 6; ++i) { const auto& b = K.body[i]; if (b[0] <= 0) break; const float q = f / b[0] - b[0] / f; g *= std::exp2(b[2] / 6.02f / (1 + b[1] * b[1] * q * q)); } }
            else for (const auto& b : K.body) { if (b[0] <= 0) break; const float r = f / b[0] - b[0] / f; g *= std::exp2(bodyAmt * b[2] / 6.02f / (1 + b[1] * b[1] * r * r)); }
            const float h = (f / K.hpHz) * (f / K.hpHz), rd = (f / K.radHz) * (f / K.radHz); return g * h / (1 + h) * std::pow(rd / (1 + rd), .25f); // the body (or a pickup, which hears the string's speed) gives the higher partials out better
        };
        float norm = 0, a[40], r[40]; int parts = 0;
        for (int n = 1; n <= 40; ++n) {
            r[parts] = n * std::sqrt((1 + B * n * n) / (1 + B)); const float f = in.hz * r[parts]; if (f > ny || f > 14000) break;
            float e = std::sin(n * 3.14159265f * place) / n / std::pow(1 + (f / fc) * (f / fc), soft) / (1 + (f / fv) * (f / fv)) * shape(f);
            if (K.electric) e *= std::fabs(std::sin(n * 3.14159265f * xp)) + .08f; // the pickup hears nothing of a partial with a node over it
            a[parts] = e * (1 - .96f * dead); norm += a[parts] * a[parts]; ++parts;
        }
        const float g = x0 / std::sqrt(std::max(norm, 1e-12f)), top = std::sqrt(norm) * 1e-4f;
        auto course = [&](float ratio, float level, float stiffMul, int most) { // one string of the note: its partials, each in its two swings
            for (int i = 0; i < std::min(parts, most); ++i) { if (std::fabs(a[i]) < top) continue; const float f = in.hz * r[i] * ratio, hiP = 1 + (f / fd) * (f / fd);
                const float own = std::exp2(.4f * rng.bi()) * (i == 0 && !K.electric ? std::clamp(.6f + .08f * (note - 52), .6f, 1.f) : 1.f), rr = i == 0 || stiffMul == 1 ? r[i] * ratio : (i + 1) * std::sqrt((1 + B * stiffMul * (i + 1) * (i + 1)) / (1 + B * stiffMul)) * ratio;
                const float aft = i < 20 ? std::min(K.aft * std::exp2(.8f * rng.bi()), .5f) : 0, beat = (rng.bi() > 0 ? 1 : -1) * (.12f + .3f * std::fabs(rng.bi())) / in.hz;
                md.add(rr, g * a[i] * level * (1 - aft), 6.9f * hiP / (tau1 * own), rg, 0, i < 2 ? 0 : .5f + .5f * rng.bi());
                if (aft > 0) md.add(rr + beat, g * a[i] * level * aft, 6.9f * hiP / (tau1 * own * K.aftTau), rg, 0, .5f + .5f * rng.bi()); }
        };
        course(1, 1, 1, 40);
        if (K.courses == 2 || (K.courses == 3 && s >= 4)) { md.startLater((int)(.0015f * in.sr)); course(std::exp2((K.courses == 2 ? 3 : 4) / 1200.f), K.courses == 2 ? 1.f : .8f, 1, 24); } // the pair, a hair apart, reached a moment later
        else if (K.courses == 3) { md.startLater((int)(.002f * in.sr)); course(2 * std::exp2(5 / 1200.f), .55f, .4f, 20); } // the octave string: thinner, brighter
        // the pick meets the string, the body or the pickup takes the blow: louder muted and dead, where the strings give little
        const float thump = x0 * (.35f + .45f * v) * std::exp2(.3f * v * stroke.bi()) * (1 + 1.5f * palm + 2.5f * dead) * (K.electric ? .5f : bodyAmt) * .05f;
        if (K.electric) knock.add(130 / in.hz, thump * 1.5f, 6.9f / .03f, 6.9f / .03f);
        else for (const auto& b : K.body) { if (b[0] <= 0 || b[2] <= 0) continue; knock.add(b[0] / in.hz, thump * b[2] * (rng.bi() < 0 ? -1 : 1), 3.14159265f * b[0] / b[1] * 1.5f, 3.14159265f * b[0] / b[1] * 1.5f); }
        // the pick's scrape (a finger a soft thud), louder for a pick and a hard note; now and then the fret hand on a wound string
        noiseAmt = k[4]; noise = x0 * .5f * k[4] * (.4f + .8f * v) * (.5f + .9f * pick) * (1 + 1.2f * dead) * std::clamp(std::sqrt(in.hz / 220), .6f, 2.f); noiseFall = std::exp(-1 / ((.005f + .007f * (1 - pick)) * (float)in.sr));
        ng = NoiseBand::coefG(K.noiseHz * (.7f + .6f * v) * std::exp2(.8f * (pick - .5f)), in.sr); nk = 1.4f; nb = {}; nb2 = {}; nb3 = {};
        dl = 0; if (!open && s < 3 && stroke.bi() > .3f) { dl = x0 * .05f * k[4]; } // a squeak: set in render as a short band of noise an instant before
        damp = 0; dampFall = std::exp(-1 / (.03f * (float)in.sr)); lowCut = 1 - std::exp(-6.2832f * 30 / (float)in.sr);
        lpK = K.electric ? 1 - std::exp(-6.2832f * std::min(800 * std::exp2(3.6f * k[3]), .45f * (float)in.sr) / (float)in.sr) : 1; // Tone: the pot
        rings = true;
    }
    void render(float* out, int len, const ModelIn& in, float gain) {
        alignas(16) float x[16] = {};
        // a hammer-on or pull-off: the note moved under the hand within one step, the string keeps ringing at the new length with a tap
        if (!in.up && lastHz > 0 && std::fabs(std::log2(in.hz / lastHz)) > .05f) { tap = x0 * .06f * noiseAmt; tapFall = std::exp(-1 / (.006f * (float)in.sr)); }
        lastHz = in.hz;
        for (int b = 0; b < 2; ++b) { str[b].tune(in.hz, in.sr, in.up); str[b].run(x, len, 1); }
        knock.tune(in.hz, in.sr, in.up); knock.run(x, len, 1);
        if (in.up && !wasUp) damp = x0 * .015f * noiseAmt; wasUp = in.up; // the fingers come off the strings
        if (noise > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += noise * nb.next(rng.bi(), ng, nk); noise *= noiseFall; }
        if (dl > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += dl * nb2.next(rng.bi(), ng * .5f, .4f); dl *= .9994f; }
        if (tap > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += tap * nb3.next(rng.bi(), ng * .4f, .6f); tap *= tapFall; }
        if (damp > 1e-5f) for (int i = 0; i < len; ++i) { lp += (rng.bi() - lp) * .08f; x[i] += damp * lp; damp *= dampFall; }
        for (int i = 0; i < len; ++i) { if (lpK < 1) { tone += (x[i] - tone) * lpK; x[i] = tone; } hp += (x[i] - hp) * lowCut; out[i] += gain * (x[i] - hp); }
        rings = !(str[0].quiet() && str[1].quiet() && knock.quiet() && noise <= 1e-5f && damp <= 1e-5f && dl <= 1e-5f);
    }
    float tone = 0;
    bool quiet() const { return !rings; }
};

} // namespace engine
