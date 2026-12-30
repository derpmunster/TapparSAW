// The organ (1.25): nine drawbars, each a wheel that turns all the time and is only let through by the key.
//   The wheels stand in even semitones, as the gears of the real thing do, so a drawbar's fifths and thirds are a hair off the pure ones. They never stop: a note finds each wheel wherever it is just now
//   (ModelIn::now), and two keys that share a wheel share it in step. Past the ends of the row of wheels a drawbar folds back by an octave.
//   Click: a key closes nine contacts, one after the other within a few thousandths of a second, each in the middle of its wave. Percussion: one bell for all keys, struck by the first key after all were up
//   (ModelIn::first), so a second key held down on top gets what is left of it. Vibrato: the scanner behind all keys, one movement for all of them. Drive is the amplifier behind them (Effects::organAmp).
//   Type blends three organs: turning wheels, a combo organ's reedy transistors, and a house organ whose upper drawbars fall away after the stroke and which alone listens to the touch.
// Everything a key does lies in the phases of twelve waves: nine drawbars, the percussion and two that leak in from next door.
#pragma once
#include "Models.h"

namespace engine {

struct Organ {
    static constexpr int kWaves = 12, kPerc = 9, kLeak = 10;
    static constexpr float kFoot[kDrawbars] = {.5f, 1.498307f, 1, 2, 2.996614f, 4, 5.039684f, 5.993228f, 8}; // 16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1' against the key
    static constexpr float kLowest = 31.8f, kHighest = 6100, kScan = 6.87f, kPercTime = 1.05f; // the wheels' range in Hz, the scanner's turns a second, how long the percussion takes to fade by 60 dB
    // A drawbar's level: 3 dB a step, and from the first step down to nothing in a straight line.
    static float level(float bar) { return bar <= 0 ? 0.f : bar < 1 ? bar * .0891f : std::exp2((bar - 8) * .49829f); }
    static float folded(float hz) { while (hz > kHighest) hz *= .5f; while (hz < kLowest && hz > 1) hz *= 2; return hz; }
    static uint32_t wheelOf(float hz) { return (uint32_t)std::lround(12 * std::log2(std::max(hz, 1.f) / 440) + 69); } // which wheel gives this pitch
    static float dice(uint32_t of) { uint32_t x = of * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x & 0xffff) / 32767.5f - 1; } // the same for ever: how a wheel came out of the factory

    float ph[kWaves] = {}, ratio[kWaves] = {}, was[kWaves] = {}, own[kWaves] = {}, fall[kWaves] = {}, ring[kWaves] = {}, wait[kWaves] = {}, shut[kWaves] = {}, touching[kWaves] = {}, soft[kWaves] = {}; // where each wave is, in turns; its pitch against the key's; its level now; what its wheel gives; the house organ's fade; a contact: when it closes, whether it does just now, and its edge
    float shaft[kDrawbars] = {}, lean[kDrawbars] = {}, t = 0, rise = .001f, bounce = 0, open = 0, delay = 0, perc = 0, percFall = 0, touch = 1; bool fresh = true, rings = false; Rng rng;

    void strike(const ModelIn& in, uint32_t seed, bool again) {
        const float* k = in.k; rng.s = seed * 1664525u + 1013904223u | 1; for (int i = 0; i < 4; ++i) rng.bi();
        const float worn = k[4], click = k[1]; t = 0; fresh = !again || !rings; rings = true; touch = std::clamp(in.vel, 0.f, 1.f);
        for (int i = 0; i < kDrawbars; ++i) {
            const float f = folded(in.hz * kFoot[i]); const uint32_t w = wheelOf(f); ratio[i] = f / in.hz; own[i] = std::exp2((.06f + .6f * worn) * dice(w)); // new wheels lie within half a dB of each other, worn ones within 4
            shaft[i] = f; while (shaft[i] > 32.7f) shaft[i] *= .5f; lean[i] = .12f * worn * std::fabs(dice(w + 311)); // no wheel is quite round: its tone comes and goes with every turn of its shaft
            fall[i] = 6.9f / (.9f * std::exp2(-.22f * i)); }
        { const float to = folded(in.hz * (k[0] <= .5f ? kFoot[3] : kFoot[4])); ratio[kPerc] = to / in.hz; own[kPerc] = 1; }
        ratio[kLeak] = folded(in.hz * 2 * 1.059463f) / in.hz; ratio[kLeak + 1] = folded(in.hz * 6 * .943874f) / in.hz; own[kLeak] = own[kLeak + 1] = 1; // the wheels next door
        // The wheels turn on whether anybody plays or not: a note finds them where they are.
        for (int i = 0; i < kWaves; ++i) { ring[i] = 1; if (!fresh) continue; const double at = in.now * (double)(in.hz * ratio[i]) + .5 * (1 + dice(wheelOf(in.hz * ratio[i]) + 977)); ph[i] = (float)(at - std::floor(at)); was[i] = shut[i] = touching[i] = soft[i] = 0; }
        // Nine contacts, never all at once, and each bounces before it holds: that is the click. Without it they come up softly together.
        rise = .003f * std::exp2(-8.5f * std::sqrt(click)); bounce = .0065f * click; open = 1 - std::min(1.f, .15f + click); if (fresh) for (float& w : wait) w = (.5f + .5f * rng.bi()) * (.0004f + .0018f * click);
        const float left = std::exp(-6.9f * std::max(in.first, 0.f) / kPercTime); perc = percOf(k[0]) * left; percFall = 6.9f / kPercTime;
    }
    static float percOf(float k) { return k <= .004f ? 0.f : 1.5f * (k <= .5f ? 2 * k : k); } // the second harmonic louder and louder, past the middle the third
    static float reedy(float type) { return std::max(0.f, 1 - std::fabs(2 * type - 1)); }
    static float housey(float type) { return std::max(0.f, 2 * type - 1); }

    void render(float* out, int len, const ModelIn& in, float gain) {
        const float *k = in.k, per = (float)(1 / in.sr), dt = len * per, one = 1.f / len, house = housey(k[5]), reed = .6f * reedy(k[5]), bright = std::exp2(1.6f * (touch - .75f));
        alignas(16) float to[kWaves] = {}, inc[kWaves], less[kWaves];
        float sum = 0; for (int i = 0; i < kDrawbars; ++i) { const float g = level(in.bars[i]); // how loud each wave is by the end of this step
            const float fades = i < 1 ? 0.f : i == 2 ? .35f : .92f; ring[i] *= std::exp(-dt * fall[i]); const float stroke = 1 - fades + fades * ring[i], push = i > 2 ? std::pow(bright, .5f + .25f * (i - 2)) : 1.f, turn = (float)std::fmod(in.now * shaft[i], 1.);
            to[i] = g <= 0 ? 0.f : g * own[i] * (1 + lean[i] * sinCycles1(turn)) * (1 + house * (stroke * push * (i > 2 ? 1.5f : 1.f) - 1)); sum += g * g; }
        const float leak = k[4] <= 0 ? 0.f : .0025f * std::exp2(4 * k[4]) * std::sqrt(sum); perc *= std::exp(-dt * percFall); to[kPerc] = perc; to[kLeak] = leak; to[kLeak + 1] = .8f * leak;
        for (int i = 0; i < kWaves; ++i) { const float f = in.hz * ratio[i], room = std::max(.2f, .5f * (20000 / f - 1)); inc[i] = f * per; less[i] = std::min(.72f, std::exp(-7.5f / room)); } // how much weaker each of a reed's overtones is than the one before: a high tone has no room for them
        // The scanner, one for all keys: up to the middle the sound plain and late together, late by a time that swings, a chorus. From there on the plain one goes and the swing is left, a vibrato.
        const float vib = k[2], chorus = std::min(1.f, 2 * vib), alone = std::max(0.f, 2 * vib - 1), late = std::min(1.f, 6 * vib) * (.4f + .6f * alone), plain = vib <= .003f ? 1.f : (1 - .44f * std::min(1.f, 6 * vib)) * (1 - alone), depth = .00006f + .00044f * chorus;
        const double turn = in.now * kScan; const float d1 = vib > .003f ? depth * (1.1f + std::sin(6.2831853f * (float)(turn - std::floor(turn)))) : 0; if (fresh) delay = d1; const float d0 = delay; delay = d1;
        // The contacts: each closes when it is its turn, and jumps off again a few times
        alignas(16) float edge[kWaves][16]; const bool closing = t < .0025f + bounce + 9 * rise;
        if (closing) { const float c = 1 - std::exp(-per / rise), jump = 5000 * per; for (int i = 0; i < kWaves; ++i) for (int j = 0; j < len; ++j) { const float x = t + j * per - wait[i]; if (x < 0) { edge[i][j] = 0; continue; }
            if (x > bounce) touching[i] = 1; else if (touching[i] == 0 || .5f + .5f * rng.bi() < jump) touching[i] = touching[i] == 1 ? std::max(open, .001f) : 1; shut[i] += (touching[i] - shut[i]) * c; soft[i] += (shut[i] - soft[i]) * c; edge[i][j] = soft[i]; } }
        F4 acc[16] = {}; const bool reeds = reed > 0;
        for (int g = 0; g < kWaves; g += 4) {
            const F4 a0 = F4::load(was + g), a1 = F4::load(to + g), p = F4::load(ph + g), w = F4::load(inc + g), a = F4::load(less + g), hz = w * F4((float)in.sr), top = F4(reed) * (F4(1.f) + a), foot = (F4(1.f) - a) * (F4(1.f) - a), up = F4(4.f) * a;
            if (was[g] + was[g + 1] + was[g + 2] + was[g + 3] + to[g] + to[g + 1] + to[g + 2] + to[g + 3] > 0)
                for (int j = 0; j < len; ++j) {
                    const F4 at = p + w * F4((float)j); F4 much = a0 + (a1 - a0) * F4((j + 1) * one); if (closing) much = much * F4::of(edge[g][j], edge[g + 1][j], edge[g + 2][j], edge[g + 3][j]);
                    auto tone = [&](F4 x) { const F4 y = sinCycles(x); return reeds ? y * (F4(1 - reed) + top / (foot + up * y * y)) : y; }; // a reed: the odd overtones, each `less` times the one before
                    F4 y = tone(at); if (late > 0) y = y * F4(plain) + F4(late) * tone(at - hz * F4(d0 + (d1 - d0) * (j + 1) * one)); acc[j] = acc[j] + y * much; }
        }
        alignas(16) float x[16]; across(acc, x, len);
        for (int i = 0; i < kWaves; ++i) { ph[i] += len * inc[i]; ph[i] -= std::floor(ph[i]); was[i] = to[i]; }
        // The host plays soft notes softer: an organ gives that back, but for the house organ.
        const float even = .4685f / (.15f + .65f * touch * touch), loud = .3f * gain * std::pow(even, 1 - house); for (int j = 0; j < len; ++j) out[j] += loud * x[j];
        t += dt; fresh = false;
    }
};

} // namespace engine
