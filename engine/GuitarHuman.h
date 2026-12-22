// The human hand on the guitar (1.12, dev/GUITAR.md): what a player adds that a sampler cleans away. The pick or the finger is
// always heard: a pick CLICKS as it lets the string go (a short ring of the pick itself, 2.5 to 5.5 kHz, a millisecond), a
// finger's pad or a thumb gives a dull short tap (350 to 1,000 Hz, a few ms), never a hiss. The rest is on the Human knob (0 a
// robot, 1 a cottage): the string waits a few ms while the pick rests on it (a pick touches first, then lets go: two clicks), a
// finger's pad rubs softly before it lets go, a fret squeak chirps when the hand slides along a wound string or jumps frets on it
// (a stick-slip whistle that sweeps, bumps over each fret and wavers with the pressure, every slide its own), a fret buzz on soft low notes now and then, a thump on the top when a note is
// hit very hard, a pitch wobble of up to three cents from the finger's pressure, and the fingers coming off the strings. The
// strum's timing slop lives in the synth (Synth::strumAssign) and asks `slop()` here.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "GuitarString.h"

namespace engine {

struct Humanizer {
#ifdef TAPPARSAW_BENCH
    float kThud = std::getenv("GTHUD") ? (float)std::atof(std::getenv("GTHUD")) : .8f;
#else
    static constexpr float kThud = .8f;
#endif
    NoiseBand nbRub, nbSqueak, nbSlide; float lp = 0;
    float rub = 0, rubG = 0; int pre = 0;                                                        // the finger's pad rubbing before the note lets go
    float clickA = 0, clickHz = 0, clickFall = 0, zr[2] = {}, zi[2] = {}, cr[2] = {}, ci[2] = {}; bool clickDue = false; // the click of the pick or the tap of the finger as the string lets go
    float squeak = 0, squeakFall = 0, sqHz = 0, sqTo = 0, sqK = 0, sqPh = 0, sqJit = 0, sqNoiseG = 0; // a fret squeak chirping between 1.5 and 3 kHz
    float slide = 0, slideTo = 0, slideMax = 0, slHz = 1500, slTo = 1500, slPh = 0, slJit = 0, slNoiseG = 0, slow = 0; bool slideUp = false; // the finger sliding along a wound string: a whistle that rises with the speed, wavering with the pressure
    float slidePos = 0, slideScale = 1, slideLevel = 1, bump = 0, bumpFall = 0, bumpG = 0; bool sliding = false; NoiseBand nbBump;   // every slide its own (pitch, loudness), and a bump as the finger crosses each fret
    float buzz = 0, buzzFall = 0, buzzPer = 0, buzzAt = 0, bzr = 0, bzi = 0, bcr = 0, bci = 0;      // a fret buzz: the string slapping a fret at twice its rate, each slap a short clack (a 1.13 resonator; it was a lowpassed impulse, 40 dB too quiet to hear)
    float scrape = 0, scrapeFall = 0, scrapeG = 0; NoiseBand nbScrape;                              // 1.13: the pick's edge raking the winding on a fast, hard down stroke, a short zip before the string lets go
    float damp = 0, dampFall = 0;                                                                 // the fingers coming off the strings
    float wob = 0, wobTo = 0, wobCents = 0; int wobLeft = 0;                                      // the pitch wobble, in cents
    float human = 0, x0 = 0, sr = 48000; bool woundString = false, electric = false, solid = false;
    // Strum timing slop: how many samples early (negative) or late this string's stroke lands, 3 to 8 ms at Human 1.
    static int slop(Rng& rng, float human, double sr) { return (int)((3 + 5 * std::fabs(rng.bi())) * .001 * sr * human) * (rng.bi() < 0 ? -1 : 1); }
    void ring(int j, float hz, float amp, float tau) { const float r = std::exp(-1 / (tau * sr)), w = 6.2832f * std::min(hz, .4f * sr) / sr; cr[j] = r * std::cos(w); ci[j] = r * std::sin(w); zr[j] = amp; zi[j] = 0; }
    // At a pluck. `pick` 0 a thumb to 1 a pick, `v` velocity, `wound` whether the string has a winding, `jump` the frets moved on the
    // same string since the last note (0: none, or another string), `recent` whether that was within a moment, `muted` how much the palm
    // or the hand damps the string (0 to 1). Returns the samples the string waits for the pick or the finger to let it go.
    int strike(const GuitarKind::Kind& K, float level, float pick, float v, float humanAmt, bool wound, bool elec, int jump, bool recent, float hz, float note, Rng& rng, Rng& stroke, double sampleRate, float muted = 0, float clickMul = 1, float sweepMs = 0) {
        sr = (float)sampleRate; human = humanAmt; x0 = level; woundString = wound; electric = elec; nbRub = {}; nbSqueak = {}; nbSlide = {}; nbScrape = {};
        const bool hard = pick >= .5f; // a nail or a pick, else a thumb or a finger's pad
        // the string waits while the pick rests on it or the finger's pad rolls over it: 2 to 5 ms for a pick, 6 to 12 for a finger, less for a hard stroke
        pre = (int)((hard ? 5 - 3 * (pick - .5f) * 2 : 12 - 6 * pick * 2) * .001f * sr * human * (1 - .3f * v));
        // the click as the string lets go: the pick's own ring, higher and shorter the harder the pick and the stroke; a finger's pad a dull tap
        clickHz = hard ? (2500 + 3000 * (pick - .5f) * 2) * (.9f + .2f * v) : 350 + 700 * pick * 2;
        clickA = x0 / std::max(K.level, 1.2f) * (hard ? (.5f + 1.f * v) * 1.f : (.3f + .5f * v) * .5f) * clickMul * (1 + .3f * human * stroke.bi()) * (elec ? .6f : 1.f) * (1 - .6f * muted) * std::clamp(std::sqrt(hz / 220), .7f, 1.6f); // the palm on the strings takes the click down too; a loud kind (the banjo) does not click louder; a strum's strings click lighter than a single pick
        if (K.loss > 0) { clickHz *= .35f; clickA *= .28f; } // 1.14: a pickup hears the string, not the pick: in a real raw signal the moment before a note is a dull knock (-21 dB at 1 to 2 kHz, -33 at 2 to 4), and behind an amp a click is what gives a sample away
        clickFall = hard ? .0009f + .0004f * (1 - v) : .003f; clickDue = true;
        if (pre > 0 && hard) { ring(0, clickHz * 1.3f, clickA * .25f, clickFall); ring(1, clickHz * 2.1f, clickA * .08f, clickFall * .7f); } // the pick touches the string first
        else { zr[0] = zi[0] = zr[1] = zi[1] = 0; }
        rub = pre > 0 && !hard ? x0 * .05f * human * (1 - pick * 2) : 0; rubG = NoiseBand::coefG(600 + 400 * pick * 2, sr); // the pad's soft rub, no hiss
        // a fret squeak when the hand came from another fret on this wound string a moment ago: a chirp up when it moved up the neck
        squeak = 0;
        if (wound && recent && std::abs(jump) >= 3 && stroke.bi() > -.3f) { squeak = x0 * .2f * human * (elec ? .5f : 1.f); squeakFall = std::exp(-1 / (.11f * sr)); // 1.13: a recorded fret squeak stays above -20 dB for 210 to 310 ms (longer on the low strings); .07 s fell silent in 160
            sqHz = jump > 0 ? 1500 : 3000; sqTo = jump > 0 ? 3000 : 1500; sqK = (sqTo - sqHz) / (.06f * sr); sqPh = 0; sqNoiseG = NoiseBand::coefG(.5f * (sqHz + sqTo), sr); }
        // a fret buzz on a soft low note, one in ten to twenty: the string rattles on the next fret at twice its rate for a tenth of a second
        buzz = 0;
        if (v < .4f && note < 52 && human > 0 && std::fabs(stroke.bi()) < .05f + .05f * (1 - v / .4f)) { buzz = x0 * .7f * human; buzzFall = std::exp(-1 / ((.08f + .04f * (1 - v)) * sr)); buzzPer = sr / (2 * hz); buzzAt = 0; clack(2600 + 800 * std::fabs(rng.bi()), .0009f); }
        // 1.13: a hard hit on a low wound string swings wide enough to slap the next fret: a rattle at twice its rate while the swing is wide, one hit in three to five at full force, muted strings never
        else if (v > .8f && note < 50 && wound && human > 0 && muted < .3f && std::fabs(stroke.bi()) < .3f * (v - .8f) / .2f) { const float u = (v - .8f) / .2f; buzz = x0 * 2.2f * human * u; buzzFall = std::exp(-1 / ((.06f + .06f * u) * sr)); buzzPer = sr / (2 * hz); buzzAt = 0; clack(3000 + 1200 * std::fabs(rng.bi()), .0007f); }
        // 1.13: the pick scrape: on a fast down stroke (six strings in under 16 ms) the pick's edge rakes the winding of a wound string, a zip around 3 to 4.5 kHz over the few ms it drags, before the string lets go
        scrape = 0;
        if (hard && wound && sweepMs > 0 && sweepMs < 16 && v > .6f && human > 0 && muted < .5f) { scrape = x0 * 2.0f * human * v * (elec ? .6f : 1.f) * (.8f + .4f * std::fabs(rng.bi())); scrapeFall = std::exp(-1 / ((.003f + .001f * pre / std::max(1.f, .001f * sr)) * sr)); scrapeG = NoiseBand::coefG(3000 + 1500 * std::fabs(rng.bi()), sr); }
        slide = slideTo = 0; slideMax = x0 * .03f * human * (wound ? 1.f : .3f) * (elec ? .5f : 1.f); slHz = slTo = wound ? 1600 : 2400; slPh = 0; slNoiseG = NoiseBand::coefG(slHz, sr);
        slidePos = 0; sliding = false; bump = 0; bumpG = NoiseBand::coefG(wound ? 3000 : 4000, sr); bumpFall = std::exp(-1 / (.003f * sr));
        damp = 0; solid = K.loss > 0; dampFall = std::exp(-1 / ((solid ? .01f : .03f) * sr));
        wobCents = 3 * human; wob = wobTo = 0; wobLeft = 0;
        return pre;
    }
    void clack(float hz, float tau) { const float r = std::exp(-1 / (tau * sr)), w = 6.2832f * std::min(hz, .4f * sr) / sr; bcr = r * std::cos(w); bci = r * std::sin(w); bzr = bzi = 0; } // the fret slap's clack: a short ring, kicked at every slap
    static float thump(float v, float human) { return 1 + 2.5f * std::clamp((v - .86f) / .14f, 0.f, 1.f) * human; } // a very hard hit lands on the top too
    // At the start of a block: the pitch moved `octaves` since the last block (a slide whistles while it moves), the key is `up`.
    // `slideSemis`: a finger slide under way, in semitones a second (the pitch then steps fret by fret; the whistle follows the finger's speed, not the steps).
    void block(float octaves, bool up, bool wasUp, int n, double sampleRate, Rng& rng, float slideSemis = 0, float stop = 1) {
        sr = (float)sampleRate; if (up && !wasUp) damp = solid ? x0 * (stop > 1 ? kThud : .5f * kThud) * (.5f + .7f * human) : x0 * .015f * human; // 1.14, a solid electric: the pick or the palm landing on the string is a dull thud in the pickup, 12 to 15 dB under the note
        const float speed = slideSemis > 0 ? slideSemis / 12 : std::fabs(octaves) * sr / n; // octaves a second: a slide of a fourth in 100 ms is 4
        if (speed > .02f) { if (!sliding) { sliding = true; slideScale = .75f + .5f * std::fabs(rng.bi()); slideLevel = .6f + .7f * std::fabs(rng.bi()); slidePos = 0; } // a new slide: its own pitch and pressure
            if (octaves != 0) slideUp = octaves > 0; slTo = std::clamp((woundString ? 1300.f : 2000.f) * std::pow(speed * .5f, .7f) * slideScale * (slideUp ? 1.1f : 1.f), 600.f, 4500.f); // the whistle's pitch follows the speed of the hand along the winding
            const float before = slidePos; slidePos += octaves * 12; if (std::floor(slidePos) != std::floor(before)) { bump = x0 * (woundString ? .06f : .035f) * human * slideLevel * (.7f + .6f * std::fabs(rng.bi())); slJit += 1.5f * rng.bi(); } } // the finger crosses a fret: a bump, the whistle stumbles
        else sliding = false;
        slideTo = slideMax * std::min(1.f, speed * 1.5f) * slideLevel;
        if (wobLeft <= 0) { wobTo = wobCents * rng.bi(); wobLeft = (int)((.15f + .25f * std::fabs(rng.bi())) * sr); } wobLeft -= n;
        wob += (wobTo - wob) * std::min(1.f, 4.f * n / sr);
    }
    float pitchRatio() const { return wob != 0 ? std::exp2(wob / 1200) : 1.f; }
    bool ringing() const { return std::fabs(zr[0]) + std::fabs(zi[0]) + std::fabs(zr[1]) + std::fabs(zi[1]) > 1e-5f; }
    bool quiet() const { return !clickDue && !ringing() && rub <= 1e-5f && squeak <= 1e-5f && slide <= 1e-5f && slideTo <= 1e-5f && bump <= 1e-5f && buzz <= 1e-5f && std::fabs(bzr) + std::fabs(bzi) <= 1e-6f && damp <= 1e-5f && scrape <= 1e-5f; }
    // Adds the hand's noises to `x` for `len` samples.
    void render(float* x, int len, Rng& rng) {
        if (clickDue || ringing() || rub > 1e-5f) for (int i = 0; i < len; ++i) {
            if (clickDue && pre <= 0) { ring(0, clickHz, clickA, clickFall); ring(1, clickHz * 1.9f, clickA * .45f, clickFall * .6f); clickDue = false; } // the string lets go: the click
            if (pre > 0) { --pre; if (rub > 1e-5f) x[i] += rub * nbRub.next(rng.bi(), rubG, .4f); }
            else if (rub > 1e-5f) rub *= .9f;
            for (int j = 0; j < 2; ++j) { const float a = zr[j] * cr[j] - zi[j] * ci[j]; zi[j] = zr[j] * ci[j] + zi[j] * cr[j]; zr[j] = a; x[i] += zi[j]; }
        }
        if (squeak > 1e-5f) for (int i = 0; i < len; ++i) { sqJit += (rng.bi() - sqJit) * .003f; sqPh += 6.2832f * sqHz * (1 + .06f * sqJit) / sr; if (sqPh > 6.2832f) sqPh -= 6.2832f;
            x[i] += squeak * (.6f * (std::sin(sqPh) + .5f * std::sin(2 * sqPh) + .25f * std::sin(3 * sqPh)) + .3f * nbSqueak.next(rng.bi(), sqNoiseG, .12f)); squeak *= squeakFall; if ((sqK > 0 && sqHz < sqTo) || (sqK < 0 && sqHz > sqTo)) sqHz += sqK; }
        if (slide > 1e-5f || slideTo > 1e-5f) for (int i = 0; i < len; ++i) { slide += (slideTo - slide) * 2e-3f; slHz += (slTo - slHz) * 1e-3f; slJit += (rng.bi() - slJit) * .004f; slow += (rng.bi() - slow) * .0025f;
            slPh += 6.2832f * slHz * (1 + .1f * slJit) / sr; if (slPh > 6.2832f) slPh -= 6.2832f; slNoiseG = NoiseBand::coefG(slHz, sr);
            x[i] += slide * std::clamp(1 + 16 * slow, .15f, 2.2f) * (.8f * (std::sin(slPh) + .12f * std::sin(2 * slPh) + .15f * std::sin(3 * slPh)) + .2f * nbSlide.next(rng.bi(), slNoiseG, .1f)); } // thin and tinny: the whistle and its third // the pressure wavers: the whistle comes and goes
        if (bump > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += bump * nbBump.next(rng.bi(), bumpG, .8f); bump *= bumpFall; }
        if (scrape > 1e-5f) for (int i = 0; i < len; ++i) { x[i] += scrape * nbScrape.next(rng.bi(), scrapeG, .35f); scrape *= scrapeFall; }
        if (buzz > 1e-5f || std::fabs(bzr) + std::fabs(bzi) > 1e-6f) for (int i = 0; i < len; ++i) { buzzAt += 1; if (buzz > 1e-5f && buzzAt >= buzzPer) { buzzAt -= buzzPer; bzr += buzz * (.7f + .3f * rng.bi()); } const float a = bzr * bcr - bzi * bci; bzi = bzr * bci + bzi * bcr; bzr = a; x[i] += bzi; buzz *= buzzFall; }
        if (damp > 1e-5f) for (int i = 0; i < len; ++i) { lp += (rng.bi() - lp) * .08f; x[i] += damp * lp; damp *= dampFall; }
    }
};

} // namespace engine
