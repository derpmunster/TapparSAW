// The human hand on the guitar (1.12, dev/GUITAR.md): what a player adds that a sampler cleans away, all on the Human knob
// (0 a robot, 1 a cottage). The pick's scrape before the string sounds (the string waits 5 to 15 ms for it: a hard pick is
// quick, a soft finger slow), a nail click as the string lets go, a fret squeak when the hand slides along a wound string or jumps
// frets on it, a fret buzz on soft low notes now and then, a thump on the top when a note is hit very hard, a pitch wobble of up
// to three cents from the finger's pressure while the note rings, and the fingers coming off the strings. The strum's timing slop
// lives in the synth (Synth::strumAssign) and asks `slop()` here.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "GuitarString.h"

namespace engine {

struct Humanizer {
    NoiseBand nbScrape, nbSqueak, nbSlide; float lp = 0;
    float scrape = 0, scrapeTo = 0, scrapeFall = 0, scrapeG = 0; int pre = 0;        // the scrape before the note, then the nail click
    float squeak = 0, squeakFall = 0, squeakG = 0, squeakG1 = 0, squeakK = 0;        // a fret squeak sweeping between 1.5 and 3 kHz
    float slide = 0, slideTo = 0, slideG = 0, slideMax = 0;                          // the finger sliding along a wound string
    float buzz = 0, buzzFall = 0, buzzPer = 0, buzzAt = 0, buzzLp = 0, buzzK = 0;    // a fret buzz: the string rattling on a fret at twice its rate
    float damp = 0, dampFall = 0;                                                    // the fingers coming off the strings
    float wob = 0, wobTo = 0, wobCents = 0; int wobLeft = 0;                         // the pitch wobble, in cents
    float human = 0, x0 = 0; bool woundString = false, electric = false;
    // Strum timing slop: how many samples early (negative) or late this string's stroke lands, 3 to 8 ms at Human 1.
    static int slop(Rng& rng, float human, double sr) { return (int)((3 + 5 * std::fabs(rng.bi())) * .001 * sr * human) * (rng.bi() < 0 ? -1 : 1); }
    // At a pluck. `pick` 0 a thumb to 1 a pick, `v` velocity, `wound` whether the string has a winding, `jump` the frets moved on the
    // same string since the last note (0: none, or another string), `recent` whether that was within a moment. Returns the samples the
    // string waits for the scrape.
    int strike(const GuitarKind::Kind& K, float level, float pick, float v, float humanAmt, bool wound, bool elec, int jump, bool recent, float hz, float note, Rng& rng, Rng& stroke, double sr) {
        human = humanAmt; x0 = level; woundString = wound; electric = elec; nbScrape = {}; nbSqueak = {}; nbSlide = {};
        const float scrapeHz = K.noiseHz * (.7f + .6f * v) * std::exp2(.8f * (pick - .5f));
        // the scrape: a pick drags over the string for 5 ms, a finger's pad for 15; the string sounds when it lets go, with a short click of the nail
        pre = (int)((15 - 10 * pick) * .001 * sr * human * (1 - .3f * v));
        scrapeTo = x0 * 1.2f * human * (.4f + .8f * v) * (.5f + .9f * pick) * std::clamp(std::sqrt(hz / 220), .6f, 2.f); scrape = pre > 0 ? scrapeTo * .35f : scrapeTo;
        scrapeG = NoiseBand::coefG(scrapeHz, sr); scrapeFall = std::exp(-1 / ((.004f + .006f * (1 - pick)) * (float)sr));
        // a fret squeak when the hand came from another fret on this wound string a moment ago: a sweep up when it moved up the neck
        squeak = 0;
        if (wound && recent && std::abs(jump) >= 3 && stroke.bi() > -.3f) { squeak = x0 * .25f * human * (elec ? .5f : 1.f); squeakFall = std::exp(-1 / (.07f * (float)sr));
            const float f0 = jump > 0 ? 1500 : 3000, f1 = jump > 0 ? 3000 : 1500; squeakG = NoiseBand::coefG(f0, sr); squeakG1 = NoiseBand::coefG(f1, sr); squeakK = (squeakG1 - squeakG) / (.06f * (float)sr); }
        // a fret buzz on a soft low note, one in ten to twenty: the string rattles on the next fret at twice its rate for a tenth of a second
        buzz = 0;
        if (v < .4f && note < 52 && human > 0 && std::fabs(stroke.bi()) < .05f + .05f * (1 - v / .4f)) { buzz = x0 * .14f * human; buzzFall = std::exp(-1 / ((.08f + .04f * (1 - v)) * (float)sr)); buzzPer = (float)sr / (2 * hz); buzzAt = 0; buzzK = 1 - std::exp(-6.2832f * 3000 / (float)sr); }
        slide = slideTo = 0; slideMax = x0 * .16f * human * (wound ? 1.f : .25f) * (elec ? .5f : 1.f); slideG = NoiseBand::coefG(2200, sr);
        damp = 0; dampFall = std::exp(-1 / (.03f * (float)sr));
        wobCents = 3 * human; wob = wobTo = 0; wobLeft = 0;
        return pre;
    }
    static float thump(float v, float human) { return 1 + 2.5f * std::clamp((v - .86f) / .14f, 0.f, 1.f) * human; } // a very hard hit lands on the top too
    // At the start of a block: the pitch moved `octaves` since the last block (a slide squeaks while it moves), the key is `up`.
    void block(float octaves, bool up, bool wasUp, int n, double sr, Rng& rng) {
        if (up && !wasUp) damp = x0 * .015f * human;
        const float speed = std::fabs(octaves) * (float)sr / n; slideTo = slideMax * std::min(1.f, speed * 1.5f); // octaves a second: a slide of a fourth in 100 ms is 4
        slideG = NoiseBand::coefG(octaves > 0 ? 2600 : 1900, sr);
        if (wobLeft <= 0) { wobTo = wobCents * rng.bi(); wobLeft = (int)((.15f + .25f * std::fabs(rng.bi())) * sr); } wobLeft -= n;
        wob += (wobTo - wob) * std::min(1.f, 4.f * n / (float)sr);
    }
    float pitchRatio() const { return wob != 0 ? std::exp2(wob / 1200) : 1.f; }
    bool quiet() const { return scrape <= 1e-5f && squeak <= 1e-5f && slide <= 1e-5f && slideTo <= 1e-5f && buzz <= 1e-5f && damp <= 1e-5f; }
    // Adds the hand's noises to `x` for `len` samples.
    void render(float* x, int len, Rng& rng) {
        if (scrape > 1e-5f || pre > 0) for (int i = 0; i < len; ++i) { x[i] += scrape * nbScrape.next(rng.bi(), scrapeG, 1.4f); if (pre > 0) { --pre; scrape += (scrapeTo - scrape) * .002f; if (pre == 0) scrape = scrapeTo; } else scrape *= scrapeFall; }
        if (squeak > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += squeak * nbSqueak.next(rng.bi(), squeakG, .5f); squeak *= squeakFall; if ((squeakK > 0 && squeakG < squeakG1) || (squeakK < 0 && squeakG > squeakG1)) squeakG += squeakK; }
        if (slide > 1e-5f || slideTo > 1e-5f) for (int i = 0; i < len; ++i) { slide += (slideTo - slide) * 2e-3f; x[i] += slide * nbSlide.next(rng.bi(), slideG, .45f); }
        if (buzz > 1e-5f) for (int i = 0; i < len; ++i) { buzzAt += 1; float hit = 0; if (buzzAt >= buzzPer) { buzzAt -= buzzPer; hit = buzz * (.7f + .3f * rng.bi()); } buzzLp += (hit - buzzLp) * buzzK; x[i] += buzzLp; buzz *= buzzFall; }
        if (damp > 1e-5f) for (int i = 0; i < len; ++i) { lp += (rng.bi() - lp) * .08f; x[i] += damp * lp; damp *= dampFall; }
    }
};

} // namespace engine
