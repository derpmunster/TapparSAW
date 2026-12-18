// One note: two oscillators, sub, noise, filter, two envelopes.
#pragma once
#include <cstdint>
#include "Params.h"
#include "WaveTable.h"

namespace engine {

struct VoiceInput {          // per-note values from the host, re-read for every block
    float pitchCents = 6000; // absolute, 100 per semitone, 6900 = A 440 Hz
    float modX = 0;          // -1..1, shifts cutoff by up to 4 octaves
    float modY = 0;          // -1..1, shifts resonance
    float gainL = 0, gainR = 0;
    float velocity = .78f;   // 0..1, read at note start; .78 is FL Studio's default
};

// One sequencer step, packed so it can be swapped atomically.
struct Step {
    bool on = true, slide = false; int semi = 0; float vel = .8f;
    uint32_t pack() const { return (on ? 1u : 0) | (slide ? 2u : 0) | (uint32_t)(semi + 64) << 8 | (uint32_t)std::lround(std::clamp(vel, 0.f, 1.f) * 255) << 16; }
    static Step unpack(uint32_t u) { Step s; s.on = u & 1; s.slide = u & 2; s.semi = std::clamp((int)(u >> 8 & 255) - 64, -24, 24); s.vel = (u >> 16 & 255) / 255.f; return s; }
};
constexpr int kSeqSteps = 16;

struct Patch {               // real-unit values for the current control step
    float v[NumParams];
    float lfo = 0;           // -1..1
    float bendCents = 0, vibratoCents = 0;
    double sr = 44100;
    WaveRef wave[2];
    Step seq[kSeqSteps];
    double bpm = 120;
};

constexpr int kStep = 16;    // control rate, in samples

inline float fastTanh(float x) { // Pade, exact to 0.3 % up to |x| = 3, clamps beyond
    x = std::clamp(x, -3.f, 3.f);
    const float x2 = x * x;
    return x * (27 + x2) / (27 + 9 * x2);
}

struct Rng {
    uint32_t s = 1;
    float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s * (1.f / 2147483648.f); }
};

struct Adsr {
    float v = 0; int stage = 0; // 0 attack, 1 decay/sustain, 2 release
    void start() { v = 0; stage = 0; }
    static float coef(float ms, double sr, float k) { return 1 - std::exp(-k * 1000.f / (ms * (float)sr)); }
    // The attack aims above 1 for the rounded, quick analogue shape.
    float next(float ca, float cd, float s, float cr) {
        if (stage == 0) { v += (1.25f - v) * ca; if (v >= 1) { v = 1; stage = 1; } }
        else if (stage == 1) v += (s - v) * cd;
        else v -= v * cr;
        return v;
    }
};

// Non-linear filters, run at twice the sample rate.
class Filter {
public:
    void reset() { for (float& x : z) x = 0; }
    struct Coef { int type; float g, G, k, drive, makeup; };

    static Coef prepare(int type, float hz, float reso, float drive, double sr) {
        Coef c; c.type = type;
        const float fs = 2 * (float)sr;
        c.g = std::tan(3.14159265f * std::clamp(hz, 16.f, std::min(21000.f, .45f * (float)sr * 1.0f)) / fs);
        c.G = c.g / (1 + c.g);
        c.drive = 0.5f * std::exp2(drive * 5);
        c.makeup = 2 / std::exp2(drive * 2.6f);
        if (type <= 5) c.k = 4.25f * reso * (2 - reso) * (type <= 3 ? 1.f : .99f); // just self-oscillates at the top
        else if (type <= 7) c.k = 2 - 2.04f * std::sqrt(reso);                     // negative damping at the top
        else c.k = 2 - 1.94f * std::sqrt(reso);                                    // always stable, stays clean
        return c;
    }

    float process(const Coef& c, float x) {
        const float a = tick(c, .5f * (last + x)), b = tick(c, x);
        last = x;
        return .5f * (a + b) * c.makeup;
    }

private:
    float tick(const Coef& c, float x) {
        x *= c.drive;
        if (c.type <= 5) { // four one-pole stages with a saturating feedback loop
            const bool poly = c.type <= 3;
            if (poly) x *= 1 + .45f * c.k;    // OTA polysynths keep their bass as resonance rises
            const float G = c.G, b = 1 - G;
            const float S = b * (z[3] + G * (z[2] + G * (z[1] + G * z[0])));
            const float G4 = G * G * G * G;
            float u = (x - c.k * S) / (1 + c.k * G4);
            u = poly ? 1.6f * fastTanh(u * .625f) : fastTanh(u + .06f) - .0599f; // the ladder is softer and slightly lopsided
            float y[5]; y[0] = u;
            for (int i = 0; i < 4; ++i) {
                const float v = (y[i] - z[i]) * G;
                y[i + 1] = v + z[i];
                z[i] = y[i + 1] + v;
            }
            switch (c.type) {
                case 0: case 4: return y[4];
                case 1: case 5: return y[2];
                case 2: return 4.f * (y[2] - 2 * y[3] + y[4]);
                default: return y[0] - 4 * y[1] + 6 * y[2] - 4 * y[3] + y[4];
            }
        }
        const bool grit = c.type <= 7;
        if (grit) x = fastTanh(x * 1.4f) * .9f;
        const float a1 = 1 / (1 + c.g * (c.g + c.k)), a2 = c.g * a1, a3 = c.g * a2;
        const float v3 = x - z[1], v1 = a1 * z[0] + a2 * v3, v2 = z[1] + a2 * z[0] + a3 * v3;
        z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1];
        if (grit) { // diode-style clipping inside the loop: the scream
            z[0] = z[0] > 0 ? fastTanh(z[0]) : 1.35f * fastTanh(z[0] * .74f);
            z[1] = 2.5f * fastTanh(z[1] * .4f);
        } else z[0] = 4 * fastTanh(z[0] * .25f);
        switch (c.type) {
            case 6: case 8: return v2;
            case 7: return x - c.k * v1 - v2;
            case 9: return v1 * std::max(.5f, c.k);
            default: return x - c.k * v1;
        }
    }
    float z[4] = {}, last = 0;
};

class alignas(128) Voice { // own cache lines, so cores rendering neighbouring voices do not slow each other
public:
    bool active = false;
    uint32_t age = 0;
    bool struck = false; // the sequencer started a note in this control step

    void start(const Patch& p, const VoiceInput& in, uint32_t seed, float glideFromCents) {
        rng.s = seed * 2654435761u | 1;
        for (int i = 0; i < 8; ++i) rng.bi();
        for (double& ph : phase) ph = .5 + .5 * rng.bi();
        for (float& d : drift) d = rng.bi();
        subPhase = 0; cur = in; glide = glideFromCents - in.pitchCents;
        amp.start(); env.start(); fl.reset(); fr.reset();
        hpL = hpR = hp2L = hp2R = 0; active = true; first = true; parked = false;
        released = false; seqPos = 0; seqAt = -1; seqCents = seqTarget = 0; seqVel = velNow = 1; accent = 1; seqPlaying = false;
        (void)p;
    }
    // Mono and legato: this note continues from where another one is, without a click.
    void takeOver(const Voice& o, const VoiceInput& in, uint32_t newAge, bool restart) {
        const float from = o.pitchNow(); const bool wasReleased = o.released, dead = o.amp.v < 1e-3f; const float g[2] = {o.cur.gainL, o.cur.gainR};
        *this = o; age = newAge; released = false; parked = false; active = true;
        cur = in; cur.gainL = g[0]; cur.gainR = g[1]; glide = from - in.pitchCents; if (dead) first = true;
        if (restart || wasReleased) { amp.stage = env.stage = 0; seqPos = 0; seqAt = -1; }
    }
    bool parked = false; // still held by the player, silent because a newer note has taken over
    void release() { released = true; amp.stage = env.stage = 2; }
    bool releasing() const { return released; }
    float pitchNow() const { return cur.pitchCents + glide; }

    // Adds n (at most kStep) stereo samples. `in` is where the host values should be at the end.
    void render(float* L, float* R, int n, const VoiceInput& in, const Patch& p) {
        const float* v = p.v;
        const float dt = n / (float)p.sr;

        // pitch
        if (v[Glide] > .5f) glide *= std::exp(-3.f * dt / (v[Glide] * .001f)); else glide = 0;
        for (float& d : drift) { d += (rng.bi() * 1.2f - d) * std::min(1.f, dt * 1.5f); }
        struck = false;
        if (!released) sequence(n, p);
        seqCents += (seqTarget - seqCents) * (sliding ? std::min(1.f, dt / .022f) : 1.f);
        const float base = in.pitchCents + glide + seqCents + 100 * v[PEnv] * env.v + p.bendCents + p.lfo * (v[LPitch] + p.vibratoCents);
        const double f1 = freq(base + 1200 * (v[O1Oct] - 2) + drift[0] * v[Drift] * 8) / p.sr;
        const double f2 = freq(base + 1200 * (v[O2Oct] - 2) + 100 * std::round(v[O2Semi]) + v[O2Fine] + drift[1] * v[Drift] * 12) / p.sr;

        // seven-oscillator stack: uneven spacing and a detune knob that is gentle for most of its range
        static const float spread[7] = {0, -.1100f, -.0629f, -.0195f, .0199f, .0622f, .1075f};
        static const float pan[7] = {0, -.9f, .65f, -.35f, .35f, -.65f, .9f};
        const float d = v[O1Detune], det = .12f * d + .25f * d * d + .63f * d * d * d * d;
        double inc[7]; float gl[7], gr[7];
        const float centre = 1 - .62f * v[O1Mix], side = v[O1Mix] * (1.15f - .5f * v[O1Mix]);
        for (int i = 0; i < 7; ++i) {
            inc[i] = std::min(.45, f1 * (1 + spread[i] * det));
            const float g = (i ? side : centre) * v[O1Level] * .42f, w = pan[i] * v[O1Width];
            gl[i] = g * std::sqrt(1 - w); gr[i] = g * std::sqrt(1 + w);
        }
        const double inc2 = std::min(.45, f2), incS = std::min(.45, f1 * .5);
        const double pw = std::clamp(v[O2PW] * .01 + .45 * p.lfo * v[LPwm], .03, .97);
        const float g2 = v[O2Level] * .55f, gs = v[SubLevel] * .6f, gn = v[NoiseLevel] * .35f;

        // envelopes and filter
        const float fa = Adsr::coef(v[FAtt], p.sr, 1.6f), fd = Adsr::coef(v[FDec], p.sr, 3), frl = Adsr::coef(v[FRel], p.sr, 4);
        const float aa = Adsr::coef(v[AAtt], p.sr, 1.6f), ad = Adsr::coef(v[ADec], p.sr, 3), ar = Adsr::coef(v[ARel], p.sr, 5);
        const float oct = v[FEnv] * accent * env.v * 8 + v[FKey] * (base - 100 * v[PEnv] * env.v - 6000) / 1200 + 4 * p.lfo * v[LFilter] + 4 * std::clamp(in.modX, -1.f, 1.f) + 6 * v[VelFilter] * (in.velocity - .78f);
        const float hz = v[Cutoff] * std::exp2(std::clamp(oct, -12.f, 12.f));
        const float res = std::clamp(v[Reso] + std::clamp(in.modY, -1.f, 1.f), 0.f, 1.f);
        if (first) { cutoffNow = hz; first = false; }
        cutoffNow = std::sqrt(cutoffNow * std::clamp(hz, 10.f, 30000.f)); // half-way each step, in octaves
        const Filter::Coef c = Filter::prepare((int)v[FType], cutoffNow, res, v[FDrive], p.sr);
        const float hpStack = (int)v[O1Wave] == kDrawn1 ? 0 : 1 - std::exp(-6.2832f * (float)std::min(.4, f1) * .7f); // drawn waves stay as drawn
        const float hp = v[HiPass] <= 10.5f ? 0 : 1 - std::exp(-6.2832f * std::min(v[HiPass], 9000.f) / (float)p.sr);

        const int w1 = (int)v[O1Wave], w2 = (int)v[O2Wave];
        const float k = 1.f / n;
        int lev[8]; for (int s = 0; s < 7; ++s) lev[s] = WaveStack::levelFor(inc[s]);
        lev[7] = WaveStack::levelFor(inc2);
        auto drawn = [&](int osc, int s) { // crossfades while the user is drawing
            const WaveRef& w = p.wave[osc]; const float y = w.b->read(lev[s], phase[s]);
            return w.mix >= 1 ? y : w.a->read(lev[s], phase[s]) * (1 - w.mix) + y * w.mix;
        };
        const float vel0 = velNow; velNow += (seqVel - velNow) * .5f;
        for (int i = 0; i < n; ++i) {
            float l = 0, r = 0;
            for (int s = 0; s < 7; ++s) {
                const float x = w1 == 0 ? saw(phase[s], inc[s]) : w1 == 1 ? .8f * pulse(phase[s], inc[s], .5) : w1 == 2 ? 1.2f * tri(phase[s]) : drawn(0, s);
                l += x * gl[s]; r += x * gr[s];
                step(phase[s], inc[s]);
            }
            hpL += (l - hpL) * hpStack; hpR += (r - hpR) * hpStack; l -= hpL; r -= hpR;
            float m = 0;
            if (g2 > 0) m += g2 * (w2 == 0 ? saw(phase[7], inc2) : w2 == 1 ? pulse(phase[7], inc2, pw) : w2 == 2 ? 1.3f * tri(phase[7]) : w2 == 3 ? 1.2f * std::sin(6.2831853f * (float)phase[7]) : drawn(1, 7));
            step(phase[7], inc2);
            if (gs > 0) m += gs * pulse(subPhase, incS, .5);
            step(subPhase, incS);
            if (gn > 0) m += gn * rng.bi();
            l = fl.process(c, l + m); r = fr.process(c, r + m);
            if (hp > 0) { hp2L += (l - hp2L) * hp; hp2R += (r - hp2R) * hp; l -= hp2L; r -= hp2R; }
            env.next(fa, fd, v[FSus], frl);
            const float t = (i + 1) * k, a = amp.next(aa, ad, v[ASus], ar) * (vel0 + (velNow - vel0) * t);
            L[i] += l * a * (cur.gainL + (in.gainL - cur.gainL) * t);
            R[i] += r * a * (cur.gainR + (in.gainR - cur.gainR) * t);
        }
        cur = in;
        if (released && amp.v < 3e-5f) active = false;
    }

private:
    // The pattern runs inside each held note, starting when the note starts, so chords play it
    // together and slides from the host still work on top.
    void sequence(int n, const Patch& p) {
        if (p.v[SeqOn] < .5f) {
            if (seqPlaying) { seqPlaying = false; seqTarget = 0; sliding = false; seqVel = accent = 1; if (amp.stage == 2) amp.stage = env.stage = 0; }
            return;
        }
        seqPlaying = true;
        static const double perBeat[6] = {1, 2, 3, 4, 6, 8};
        const int len = std::clamp((int)std::lround(p.v[SeqSteps]), 1, kSeqSteps);
        long at = (long)seqPos; double frac = seqPos - at;
        const double late = p.v[SeqSwing] * .01;             // swing holds back every second step
        if ((at & 1) && frac < late) { --at; frac += 1; }
        const double length = (at & 1) ? 1 - late : 1 + late; if (at & 1) frac -= late;
        const Step& s = p.seq[at % len]; const Step& next = p.seq[(at + 1) % len];
        if (at != seqAt) {
            const bool tied = s.on && s.slide && seqAt >= 0 && amp.stage != 2;
            seqAt = at;
            if (s.on) {
                seqTarget = 100.f * s.semi; sliding = tied; seqVel = .25f + .9375f * s.vel; accent = 1 + (s.vel - .8f) * 2;
                if (!tied) { amp.stage = env.stage = 0; struck = true; }
            } else amp.stage = env.stage = 2;
        } else if (s.on && !(next.on && next.slide) && frac > length * p.v[SeqGate] * .01) amp.stage = env.stage = 2;
        seqPos += n * p.bpm / 60 * perBeat[(int)p.v[SeqRate]] / p.sr;
    }
    static double freq(float cents) { return 440.0 * std::exp2((cents - 6900) / 1200.0); }
    static void step(double& p, double inc) { p += inc; if (p >= 1) p -= 1; }
    static float blep(double p, double dt) { // smooths the jump at p = 0
        if (p < dt) { const double t = p / dt; return float(t + t - t * t - 1); }
        if (p > 1 - dt) { const double t = (p - 1) / dt; return float(t * t + t + t + 1); }
        return 0;
    }
    static float saw(double p, double dt) { return float(2 * p - 1) - blep(p, dt); }
    static float pulse(double p, double dt, double w) {
        double q = p - w; if (q < 0) q += 1;
        return (p < w ? 1.f : -1.f) + blep(p, dt) - blep(q, dt) - float(2 * w - 1); // centred, so width changes do not thump
    }
    static float tri(double p) { return float(p < .5 ? 4 * p - 1 : 3 - 4 * p); }

    double phase[8] = {}, subPhase = 0;
    float drift[2] = {}, glide = 0, cutoffNow = 1000;
    float hpL = 0, hpR = 0, hp2L = 0, hp2R = 0;
    bool first = true, released = false, sliding = false, seqPlaying = false;
    double seqPos = 0; long seqAt = -1; float seqCents = 0, seqTarget = 0, seqVel = 1, velNow = 1, accent = 1;
    Adsr amp, env;
    Filter fl, fr;
    VoiceInput cur;
    Rng rng;
};

} // namespace engine
