// The drum machine: 32 voices, 64 pads with their own effects, a reverb and a delay bus, and the master chain
// (compressor, glue, tape, limiter). Pads can go to their own outputs, which skip the master chain.
#pragma once
#include <array>
#include <atomic>
#include <bitset>
#include <chrono>
#include <mutex>
#include <thread>
#include "../../engine/Effects.h" // TapparSAW's reverb drives the reverb bus of kits from before 1.0.13
#include "Reverb.h"               // and this one theirs since
#include "Hall.h"
#include "Voice.h"
#include "Groove.h"

namespace nb {

constexpr int kVoices = 32, kBlock = 64;

struct Biquad { // RBJ shelves and peak
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float run(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set(int type, float hz, float db, float sr) { // 0 low shelf, 1 peak, 2 high shelf
        const float A = std::pow(10.f, db / 40), w = kTau * std::min(hz, .45f * sr) / sr, c = std::cos(w), s = std::sin(w);
        float n0, n1, n2, d0, d1, d2;
        if (type == 1) { const float al = s / (2 * .9f); n0 = 1 + al * A; n1 = -2 * c; n2 = 1 - al * A; d0 = 1 + al / A; d1 = -2 * c; d2 = 1 - al / A; }
        else { const float al = s / 2 * std::sqrt(2.f), q = 2 * std::sqrt(A) * al, sg = type == 0 ? 1.f : -1.f;
            n0 = A * ((A + 1) - sg * (A - 1) * c + q); n1 = sg * 2 * A * ((A - 1) - sg * (A + 1) * c); n2 = A * ((A + 1) - sg * (A - 1) * c - q);
            d0 = (A + 1) + sg * (A - 1) * c + q; d1 = -sg * 2 * ((A - 1) + sg * (A + 1) * c); d2 = (A + 1) + sg * (A - 1) * c - q; }
        b0 = n0 / d0; b1 = n1 / d0; b2 = n2 / d0; a1 = d1 / d0; a2 = d2 / d0;
    }
};

// A pad's own effects, mono: transient shaper, grit, filter, EQ.
struct PadChain {
    float dc = 0, fast = 0, slow = 0, hold = 0, crushPos = 0, crushHeld = 0; Svf filt; Biquad eq[3]; float eqKey[4] = {-1, -1, -1, -1};
    int tail = 0; // samples left to run after the last voice, so filters and EQ ring out
    void clear() { dc = fast = slow = hold = crushPos = crushHeld = 0; filt.clear(); for (auto& b : eq) b.z1 = b.z2 = 0; for (float& k : eqKey) k = -1; } // the EQ is worked out anew: the sample rate may be another one
    void process(float* x, int n, const PadFx& f, float sr, float* y = nullptr, PadChain* other = nullptr) { // y: the right side of a pad that has one, with a chain of its own; both go side by side
        const float dcK = kTau * 12 / sr;
        if (!other) { float l = dc; for (int i = 0; i < n; ++i) { l += (x[i] - l) * dcK; x[i] -= l; } dc = l; effects(x, n, f, sr); return; }
        float l = dc, r = other->dc; for (int i = 0; i < n; ++i) { l += (x[i] - l) * dcK; x[i] -= l; r += (y[i] - r) * dcK; y[i] -= r; }
        dc = l; other->dc = r; effects(x, n, f, sr); other->effects(y, n, f, sr);
    }
private:
    void effects(float* x, int n, const PadFx& f, float sr) { // one after the other over the whole block: most pads use none
        if (std::fabs(f.punch) > .01f || std::fabs(f.sustain) > .01f) { // punch lifts what is louder than a moment ago; sustain lifts the tail
            const float fa = 1 - std::exp(-1 / (.0008f * sr)), sa = 1 - std::exp(-1 / (.025f * sr)), ha = std::exp(-1 / (.12f * sr));
            for (int i = 0; i < n; ++i) {
                const float a = std::fabs(x[i]); fast += (a - fast) * fa; slow += (a - slow) * sa; hold = std::max(a, hold * ha);
                const float rise = 20 * std::log10((fast + 1e-6f) / (slow + 1e-6f)), below = 20 * std::log10((hold + 1e-6f) / (slow + 1e-6f));
                const float db = f.punch * std::clamp(rise, 0.f, 18.f) * .8f + f.sustain * std::clamp(below, 0.f, 30.f) * .45f;
                x[i] *= std::exp2(std::clamp(db, -30.f, 18.f) / 6.02f);
            }
        }
        if (const float amt = f.gritAmt; amt > .001f) switch ((int)f.grit) {
            case GritDrive: { const float g = 1 + amt * amt * 20, root = std::sqrt(g); for (int i = 0; i < n; ++i) x[i] = std::tanh(g * x[i]) / root * (1 + amt); break; }
            case GritCrush: { const float held = std::max(1.f, sr / (44100 * std::exp2(-amt * 5.5f))), bits = std::exp2(16 - 12 * amt);
                              for (int i = 0; i < n; ++i) { crushPos += 1; if (crushPos >= held) { crushPos -= held; crushHeld = std::round(x[i] * bits) / bits; } x[i] = crushHeld; } break; }
            default: { const float g = 1 + amt * 6; for (int i = 0; i < n; ++i) x[i] = std::sin(std::asin(std::clamp(x[i] * .3f, -1.f, 1.f)) * g) / (1 + amt) * 2; }
        }
        if (const int ft = (int)f.filter) { filt.tune(f.cutoff, .6f + 9 * f.reso * f.reso, sr);
            if (ft == FilterLow) for (int i = 0; i < n; ++i) x[i] = filt.low(x[i]); else if (ft == FilterBand) for (int i = 0; i < n; ++i) x[i] = filt.bandpass(x[i]); else if (ft == FilterHigh) for (int i = 0; i < n; ++i) x[i] = filt.high(x[i]); }
        if (std::fabs(f.eqLow) > .05f || std::fabs(f.eqMid) > .05f || std::fabs(f.eqHigh) > .05f) {
            if (eqKey[0] != f.eqLow || eqKey[1] != f.eqMid || eqKey[2] != f.eqMidHz || eqKey[3] != f.eqHigh) {
                eq[0].set(0, 110, f.eqLow, sr); eq[1].set(1, f.eqMidHz, f.eqMid, sr); eq[2].set(2, 7000, f.eqHigh, sr);
                eqKey[0] = f.eqLow; eqKey[1] = f.eqMid; eqKey[2] = f.eqMidHz; eqKey[3] = f.eqHigh;
            }
            for (int i = 0; i < n; ++i) { float s = x[i]; for (auto& b : eq) s = b.run(s); x[i] = s; }
        }
    }
};

class Compress { // a feed-forward compressor in dB, stereo-linked. Glue: 2:1, slow. Comp: 4:1, Punch lets the hit through first.
public:
    float env = 0, gr = 0;
    void process(float* L, float* R, int n, float amount, float ratio, float att, float rel, float mix, float sr) {
        if (amount <= .001f) { env = 0; gr = 0; return; }
        const float thr = -4 - 26 * amount, ak = std::exp(-1 / (att * sr)), rk = std::exp(-1 / (rel * sr)), make = -thr * (1 - 1 / ratio) * .5f, under = .999f * std::pow(10.f, thr / 20); // what is under its threshold needs no logarithm
        for (int i = 0; i < n; ++i) {
            const float a = std::max(std::fabs(L[i]), std::fabs(R[i])); float want = 0; if (a > under) { const float db = 20 * std::log10(a + 1e-9f), over = db - thr; if (over > 0) want = over * (1 - 1 / ratio); }
            gr = want > gr ? want + (gr - want) * ak : want + (gr - want) * rk;
            const float g = std::exp2((make - gr) / 6.02f), m = 1 + (g - 1) * mix;
            L[i] *= m; R[i] *= m;
        }
    }
};

class Limiter { // 1.5 ms look-ahead: the gain is already down when a peak arrives, so nothing is clipped
public:
    void prepare(float rate) {
        sr = rate; n = std::clamp((int)(.0015f * sr), 8, kMax - 1); att = 1 - std::exp(-4.f / n); rel = 1 - std::exp(-1 / (.09f * sr));
        for (auto& b : buf) std::fill(b, b + kMax, 0.f); std::fill(need, need + kMax, 1.f); w = loud = busy = 0; g = 1; least = 1;
    }
    int latency() const { return n - 1; } // samples: the same whether it limits or not, so switching it never moves the drums in time
    void process(float* L, float* R, int count, bool on = true, bool asBefore = false) { // asBefore: how it was up to 1.0.12, for a kit from then
        const float ceil = on ? .891f : 1e9f;
        for (int i = 0; i < count; ++i) {
            const float a = std::max(std::fabs(L[i]), std::fabs(R[i])); buf[0][w] = L[i]; buf[1][w] = R[i]; need[w] = 1;
            if (!(a < kQuiet)) loud = kTaps; // most of the time nothing is near the ceiling, and there is nothing to look for
            if (loud) { --loud; if (on && peaks(a, ceil, asBefore)) busy = n; }
            float lowest = 1; if (busy) { --busy; lowest = ofNeeds(); } // the loudest sample on its way out
            if (g != lowest) g += (lowest - g) * (lowest < g ? att : rel);
            const int r = (w - n + 1) & kMask; w = (w + 1) & kMask;
            const float out = std::min(g, need[r]); least = std::min(least, out);
            L[i] = buf[0][r] * out; R[i] = buf[1][r] * out;
        }
    }
    float reduction() { const float r = least; least = 1; return r; }
private:
    static constexpr int kMax = 512, kMask = kMax - 1, kTaps = 16;
    static constexpr float kQuiet = .41f; // while no sample is louder than this, no point between them can reach the ceiling: the sizes of a filter below add up to 2.123 at most
    static constexpr float kBetween[kTaps][4] = { // windowed sinc, 16 taps (as the loudness meters read it), at a quarter, a half and three quarters of the way
        {-0.002807f, -0.002843f, -0.001361f, 0}, {0.007678f, 0.008746f, 0.004883f, 0}, {-0.015888f, -0.019040f, -0.011301f, 0}, {0.028788f, 0.035368f, 0.021628f, 0},
        {-0.049262f, -0.061025f, -0.037778f, 0}, {0.085385f, 0.104583f, 0.064396f, 0}, {-0.171628f, -0.197991f, -0.116987f, 0}, {0.898603f, 0.631784f, 0.294993f, 0},
        {0.294993f, 0.631784f, 0.898603f, 0}, {-0.116987f, -0.197991f, -0.171628f, 0}, {0.064396f, 0.104583f, 0.085385f, 0}, {-0.037778f, -0.061025f, -0.049262f, 0},
        {0.021628f, 0.035368f, 0.028788f, 0}, {-0.011301f, -0.019040f, -0.015888f, 0}, {0.004883f, 0.008746f, 0.007678f, 0}, {-0.001361f, -0.002843f, -0.002807f, 0}};
    bool peaks(float a, float ceil, bool asBefore) { // what the newest sample, of size a, and the points between the last ones ask of the gain
        float between = 0; // 1.0.13: the peak between two samples can be higher than both (up to 3 dB on a crushed sound): the four points a quarter apart between samples w-8 and w-7, as a true-peak meter reads them
        if (asBefore) for (auto& b : buf) a = std::max(a, std::fabs(.5625f * (b[(w - 1) & kMask] + b[(w - 2) & kMask]) - .0625f * (b[w] + b[(w - 3) & kMask]))); // (up to 1.0.12: one point half way, by four samples)
        else { engine::F4 l(0.f), r(0.f); for (int k = 0; k < kTaps; ++k) { const int at = (w - kTaps + 1 + k) & kMask; const engine::F4 t = engine::F4::load(kBetween[k]); l = plus(l, t, engine::F4(buf[0][at])); r = plus(r, t, engine::F4(buf[1][at])); }
            float m[4]; max4(abs4(l), abs4(r)).store(m); between = std::max(std::max(m[0], m[1]), m[2]); }
        if (a > ceil) for (int k = 0; k <= 2; ++k) ask(k, ceil / a);
        if (between > ceil) for (int k = 4; k <= 11; ++k) ask(k, ceil / between); // every sample that makes it
        return a > ceil || between > ceil;
    }
    void ask(int k, float gain) { float& x = need[(w - k) & kMask]; x = std::min(x, gain); }
    float ofNeeds() const { // the lowest of the last n
        const int from = (w - n + 1) & kMask, first = std::min(n, kMax - from); engine::F4 m(1.f); float t[4], r = 1;
        auto look = [&](const float* p, int c) { int i = 0; for (; i + 4 <= c; i += 4) m = min4(m, engine::F4::load(p + i)); for (; i < c; ++i) r = std::min(r, p[i]); }; look(need + from, first); look(need, n - first);
        m.store(t); return std::min(r, std::min(std::min(t[0], t[1]), std::min(t[2], t[3])));
    }
    float sr = 44100, g = 1, least = 1, att = 0, rel = 0, buf[2][kMax] = {}, need[kMax] = {}; int n = 64, w = 0, loud = 0, busy = 0; // loud, busy: for how many samples more a loud one, or one that needs a lower gain, plays a part
};

class SubCut { // 1.0.13 (long-run C2, room for the bass): the main pair loses what no speaker plays, under 25 Hz (4th order Butterworth at 24 Hz:
public:         // -7 dB at 20 Hz, -0.7 at 30, nothing from 40 up), so an 808 or a kick's tail keeps its note and the headroom goes to the drums
    void prepare(float sr) { const float q[2] = {.5412f, 1.3066f}; for (int k = 0; k < 2; ++k) { const float w = 2 * 3.14159265f * 24 / sr, c = std::cos(w), al = std::sin(w) / (2 * q[k]), a0 = 1 + al;
            b0[k] = (1 + c) / 2 / a0; b1[k] = -(1 + c) / a0; a1[k] = -2 * c / a0; a2[k] = (1 - al) / a0; } clear(); }
    void clear() { for (auto& z : st) z[0] = z[1] = 0; }
    void process(float* L, float* R, int n) { // transposed direct form II. Both sides and both stages go side by side: the second stage takes what the first one gave a sample before
        using engine::F4; if (n <= 0) return; float l = L[0], r = R[0]; step(0, l), step(2, r); // the first sample's first stage, and at the end the last one's second
        F4 z0 = four(st[0][0], st[2][0], st[1][0], st[3][0]), z1 = four(st[0][1], st[2][1], st[1][1], st[3][1]); const F4 B0 = four(b0[0], b0[0], b0[1], b0[1]), B1 = four(b1[0], b1[0], b1[1], b1[1]), A1 = four(a1[0], a1[0], a1[1], a1[1]), A2 = four(a2[0], a2[0], a2[1], a2[1]); F4 y = four(l, r, 0, 0);
        for (int i = 1; i < n; ++i) { const F4 in = join(L[i], R[i], y); y = plus(z0, B0, in); z0 = less(B1, in, A1 * y) + z1; z1 = less(B0, in, A2 * y); high2(y, L[i - 1], R[i - 1]); }
        float u[4], v[4], o[4]; z0.store(u); z1.store(v); y.store(o); for (int k = 0; k < 4; ++k) { const int to = (k & 1) * 2 + (k >> 1); st[to][0] = u[k]; st[to][1] = v[k]; } l = o[0]; r = o[1]; step(1, l), step(3, r); L[n - 1] = l; R[n - 1] = r;
    }
private:
    void step(int at, float& x) { const int k = at & 1; float* z = st[at]; const float in = x, y = b0[k] * in + z[0]; z[0] = b1[k] * in - a1[k] * y + z[1]; z[1] = b0[k] * in - a2[k] * y; x = y; }
    float b0[2] = {}, b1[2] = {}, a1[2] = {}, a2[2] = {}, st[4][2] = {}; // a state for each side's first and second stage
};

// 1.1.0 (Eetu: "aggro on cinematic acoustic is too distorted at 100"): long hits in a hall, driven and clipped as a drum kit is, were nearly as much
// distortion as drums. How much of AGGRO's drive, tape and clipping the cinematic kits get; it squeezes, tightens and brightens them as ever
constexpr float kHallDrive = .3f, kHallTape = .25f, kHallClip = .35f;
struct Desk { float comp, punch, glue, tape, hard, mellow, trim, volume, lows; }; // the master section's settings, with AGGRO (hard over 50, mellow under it) worked in; trim and volume in dB; lows 1: a kit from before 1.0.13, it keeps what lies under 25 Hz
struct Strip { // the master section: compressor, glue, tape, AGGRO's clip and mellow top, and the low cut
    Compress comp, glue; SubCut sub; float tape[2] = {}, top[2] = {};
    void clear() { comp = glue = {}; sub.clear(); for (int c = 0; c < 2; ++c) tape[c] = top[c] = 0; }
    void process(float* L, float* R, int n, const Desk& k, float sr) {
        comp.process(L, R, n, k.comp, 4, .0005f + .025f * k.punch, .12f, 1, sr);
        glue.process(L, R, n, k.glue, 2, .01f, .3f, .9f, sr);
        if (k.tape > .001f) { // tape: soft, a little uneven, and the highest highs rounded off
            const float d = k.tape, gIn = 1 + 2.5f * d, cut = 1 - std::exp(-kTau * (19000 - 9000 * d) / sr), rest = std::tanh(.08f * d), root = std::sqrt(gIn);
            for (int c = 0; c < 2; ++c) { float* x = c ? R : L; float t = tape[c]; for (int s = 0; s < n; ++s) { const float y = std::tanh(gIn * x[s] + .08f * d) - rest; t += (y / root * (1 + .4f * d) - t) * cut; const float way = (t - x[s]) * d; x[s] = x[s] + way; } tape[c] = t; }
        }
        const float ag = k.hard, mel = k.mellow;
        if (ag > .001f) { const float g = 1 + 6 * ag * ag, back = 1 / std::tanh(g) * (1 - .6f * ag); for (int s = 0; s < n; ++s) { L[s] = std::tanh(g * L[s]) * back; R[s] = std::tanh(g * R[s]) * back; } } // clipped hard at the top
        if (mel > .001f) { const float c = 1 - std::exp(-kTau * (20000 - 17000 * mel) / sr); for (int s = 0; s < n; ++s) { top[0] += (L[s] - top[0]) * c; top[1] += (R[s] - top[1]) * c; L[s] = top[0]; R[s] = top[1]; } } // the top rolled off
        if (k.trim != 0) { const float g = std::pow(10.f, k.trim / 20); for (int s = 0; s < n; ++s) { L[s] *= g; R[s] *= g; } }
        const float vol = k.volume <= -900 ? 0 : std::pow(10.f, k.volume / 20); for (int s = 0; s < n; ++s) { L[s] *= vol; R[s] *= vol; }
        if (k.lows) sub.clear(); else sub.process(L, R, n);
    }
};

class Echo { // the delay bus: tempo-synced, the repeats darken; ping-pong crosses sides
public:
    void prepare(float rate) { sr = rate; for (auto& b : line) b.assign((size_t)(sr * 4.2f) + 8, 0); w = held = 0; lp[0] = lp[1] = hp[0] = hp[1] = 0; now = -1; blank = true; fresh = false; }
    void process(const float* inL, const float* inR, float* L, float* R, int n, const float* m, double bpm) { process(inL, inR, L, R, n, m, bpm, m[MDlyLevel], m[MDlyLevel], true); }
    void process(const float* inL, const float* inR, float* L, float* R, int n, const float* m, double bpm, float from, float to, bool prompt) { // from, to: its level at the start and at the end of the block. prompt: a new time that comes while nothing rings in it is there at once (1.0.15; it glided at the next hit)
        const int size = (int)line[0].size(); const int div = std::clamp((int)std::lround(m[MDlyTime]), 0, 7);
        const float want = std::clamp((float)(kDelayBeats[div] * 60 / std::max(20., bpm) * sr), 16.f, (float)size - 4);
        if (now < 0 || (prompt && held <= 0)) now = want;
        if (blank || fresh) { // nothing has ever come in, as in most grooves, or nothing since restart(): only the time goes on
            bool in = false; for (int i = 0; i < n && !in; ++i) in = inL[i] != 0 || inR[i] != 0;
            if (!in) { for (int i = 0; i < n; ++i) { const float on = now + (want - now) * .0005f; if (on == now) break; now = on; } w = (w + n) % size; if (blank) since = std::min(since + n, 1 << 30); return; }
            if (fresh) { fresh = false; if (!blank) { for (auto& b : line) b[(w + size - 1) % size] = b[(w + size - 2) % size] = 0; since = 2; } } blank = false; // what lies in the line from before restart() is never heard
        }
        float most = 0; const float fb = m[MDlyFeed], a = 1 - std::exp(-kTau * 900 * std::exp2(m[MDlyTone] * 4) / sr), h = kTau * 150 / sr; const bool ping = m[MDlyPing] > .5f;
        for (int i = 0; i < n; ++i) {
            now += (want - now) * .0005f;
            float rp = w - now; if (rp < 0) rp += size; if (rp >= size) rp = 0; /* a hair under 0, plus size, is rounded to size itself: one sample past the end */ const int i0 = (int)rp; const float fr = rp - i0; const int i1 = i0 + 1 < size ? i0 + 1 : 0;
            const bool heard = since > now + 1; since += since < 1 << 30;
            float y[2]; for (int c = 0; c < 2; ++c) { y[c] = heard ? line[c][i0] + (line[c][i1] - line[c][i0]) * fr : 0; lp[c] += (y[c] - lp[c]) * a; hp[c] += (lp[c] - hp[c]) * h; y[c] = lp[c] - hp[c]; }
            if (ping) { line[0][w] = std::tanh(.5f * (inL[i] + inR[i]) + y[1] * fb); line[1][w] = std::tanh(y[0] * fb); }
            else { line[0][w] = std::tanh(inL[i] + y[0] * fb); line[1][w] = std::tanh(inR[i] + y[1] * fb); }
            most = std::max(most, std::max(std::fabs(line[0][w]), std::fabs(line[1][w])));
            if (++w == size) w = 0;
            const float lv = from == to ? to : from + (to - from) * (i + 1) / n; L[i] += y[0] * lv; R[i] += y[1] * lv;
        }
        held = most > 1e-6f ? (int)std::max(now, want) + 2 : std::max(0, held - n);
    }
    bool holds() const { return held > 0; } // a repeat is still to come, however long nothing has been heard
    void clear() { for (auto& b : line) std::fill(b.begin(), b.end(), 0.f); lp[0] = lp[1] = hp[0] = hp[1] = 0; blank = true; fresh = false; held = 0; }
    void restart() { since = held = 0; now = -1; lp[0] = lp[1] = hp[0] = hp[1] = 0; fresh = true; } // forgets what it holds, at once
private:
    std::vector<float> line[2]; int w = 0, since = 1 << 30 /* samples since restart() */, held = 0; float sr = 44100, now = -1, lp[2] = {}, hp[2] = {}; bool blank = true, fresh = false;
};

// 1.0.12 (long-run audit): a hi-hat is one cymbal. Where a groove has an open hat (a choked pad named with the word Open) and a
// closed or pedal hat of the same choke group on the same moment, whichever came second choked the other, and in 959 places in
// 384 grooves that was the open hat, cut as it started. The closed hit goes. It runs after the feel, so no other hit moves, and
// it covers Flair's hits too. window: how close counts as the same moment, in the pattern's sixteenths (the feel moves a hit .15 at most).
inline bool openHat(const Kit& kit, int pad) {
    if (pad >= kPads || kit.pad[pad].fx.choke <= 0 || !std::strstr(kit.pad[pad].name, "Open")) return false;
    for (const Sound& s : kit.pad[pad].layer) if (s.on > .5f && (int)std::lround(s.model) == Hand) return false; // 1.0.13: an open conga is no hat: the other hand's grace stroke just before it stays
    return true;
}
inline int oneHat(Pattern& p, const Kit& kit, float window = .3f) {
    const auto group = [&](int pad) { return pad < kPads ? (int)kit.pad[pad].fx.choke : 0; };
    int n = 0;
    for (int i = 0; i < p.count; ++i) {
        const GrooveHit h = p.hit[i]; const int c = group(h.pad); bool drop = false;
        if (c && !openHat(kit, h.pad)) { // kept hits sit below n, in order, and an open hat is always kept
            for (int j = n - 1; j >= 0 && h.at - p.hit[j].at < window && !drop; --j) drop = group(p.hit[j].pad) == c && openHat(kit, p.hit[j].pad);
            for (int j = i + 1; j < p.count && p.hit[j].at - h.at < window && !drop; ++j) drop = group(p.hit[j].pad) == c && openHat(kit, p.hit[j].pad);
        }
        if (!drop) p.hit[n++] = h;
    }
    const int gone = p.count - n; p.count = n; return gone;
}

// 1.0.14 (Eetu, 2026-12-23: "incorporate fluctuations in panning at least for grooves which are supposed to emulate a real drummer"): how far
// beside its pad's place each hit lands. Two hands never meet a drum on one spot. The strokes of a hand drum or a shaker go from side to side;
// a stick wanders over the hats, the cymbals, the snare and the toms, and quick strokes take turns; a foot always plays the same spot. As wide
// as recorded drums are in their overheads, where one stroke after another lands .3 to 1 dB apart. The same each time a groove is read, and even
// to both sides, so that no drum leaves the place its Pan knob gives it. Machine grooves (Techno, Trance, Trap, Synthwave, Electro, Synthetic)
// have none, and House only in its percussion. humanize: the Touch page's knob, 0 none, 1 as written, 2 twice.
// 1.0.15: a brush that stirs finds its own way round the head (Voice::moveBrush), its taps wander like a stick's.
inline bool brushed(const Sound& s, int mode = -1) { const int m = (int)std::lround(s.noiseMode); return s.on > .5f && s.noise > 0 && (int)std::lround(s.model) != Hit && (mode < 0 ? m == NoiseStir || m == NoiseWires : m == mode); } // 1.1.0: a layer that a wire brush plays
inline bool brushed(const Pad& pd, int mode = -1) { for (const Sound& s : pd.layer) if (brushed(s, mode)) return true; return false; }
enum PlayedBy { Foot, Stick, Cymbals, Hands, Shaken, Struck };
inline int playedBy(const Pad& pd) {
    const int group = plainGroup(pd.fx); bool hand = false, beads = false, cymbal = false;
    for (const Sound& s : pd.layer) if (s.on > .5f) { const int m = (int)std::lround(s.model); hand |= m == Hand; cymbal |= m == Bronze || m == Cymbal; beads |= (int)std::lround(s.noiseMode) == NoiseBeads && s.noise > 0; }
    if (brushed(pd)) return brushed(pd, NoiseStir) ? Foot : Stick;
    return group == 1 + TuneKick || std::strstr(pd.name, "Pedal") || std::strstr(pd.name, "Foot") ? Foot : hand ? Hands : beads ? Shaken : cymbal ? Cymbals : group == 1 + TunePerc ? Struck : group ? Stick : Foot;
}
inline void placeHits(Pattern& p, const Kit& kit, float humanize) {
    const int k = p.kit; if (p.feel <= 0 || humanize <= 0 || k == 1 || k == 2 || k == 6 || k == 7 || k == 8 || k == 19) return;
    int what[kPads]; float sum[kPads] = {}; int hits[kPads] = {};
    for (int i = 0; i < kPads; ++i) what[i] = k == 0 && plainGroup(kit.pad[i].fx) != 1 + TunePerc ? Foot : playedBy(kit.pad[i]);
    struct Turn { float at = -1e9f; bool left = false; } turn[kPads + kChokes + 1]; const float sec = 15 / std::max(20.f, p.bpm);
    for (int lap = 0; lap < 2; ++lap) for (int i = 0; i < p.count; ++i) { // the second lap knows which hand the loop ends with
        GrooveHit& h = p.hit[i]; if (h.pad >= kPads || what[h.pad] == Foot) continue; const int w = what[h.pad], choke = (int)kit.pad[h.pad].fx.choke;
        Turn& t = turn[w == Hands && choke ? kPads + choke : h.pad]; const float at = (h.at + lap * p.steps) * sec; t.left = at - t.at < (w == Hands || w == Shaken ? .4f : .15f) && !t.left; t.at = at; if (!lap) continue; // a hand drum's hands: as in Drums::trigger
        uint32_t x = (uint32_t)p.number * 2654435761u ^ ((uint32_t)std::lround(h.at * 8) * 64u + h.pad + 1) * 1597334677u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; const float r = (int)(x >> 8 & 0xFFFF) / 32767.5f - 1;
        const float side = w == Hands ? .1f : w == Shaken ? .07f : w == Struck ? 0.f : .03f, stray = w == Hands || w == Shaken ? .04f : h.vel < .36f ? .08f : .06f; // a ghost stroke wanders a little more
        h.pan = ((t.left ? -side : side) + stray * r) * humanize; sum[h.pad] += h.pan; ++hits[h.pad];
    }
    for (int i = 0; i < p.count; ++i) { GrooveHit& h = p.hit[i]; if (h.pad < kPads && hits[h.pad]) h.pan = std::clamp(h.pan - sum[h.pad] / hits[h.pad], -1.f, 1.f); }
}

// 1.1.0: a groove writes a cymbal's swell where it peaks, and here it starts as much earlier as it takes: 2.56 and 1.30 s at any tempo, so the
// groove is read again when the song's tempo has moved (Drums::gBpm). 1.2.0: so do the hits that lead somewhere, which take a number of beats.
inline void landSwells(Pattern& p, const Kit& kit, double bpm) {
    if (p.kit < kFirstCinema) return; bool any = false;
    for (int i = 0; i < p.count; ++i) { GrooveHit& h = p.hit[i]; if (h.pad >= kPads) continue; const Sound& s = kit.pad[h.pad].layer[0]; const int which = (int)std::lround(s.model) == Hit ? std::clamp((int)std::lround(s.pitch), 0, kHitCount - 1) : -1; if (which < 0) continue;
        const FutureHit* lead = kHits[which].future; const float steps = which == 48 ? 2.56f * (float)bpm / 15 : which == 49 ? 1.30f * (float)bpm / 15 : lead && lead->beats > 0 ? 4 * beatsOf(s) : 0; if (steps == 0) continue;
        h.at = std::fmod(h.at - steps, (float)p.steps); if (h.at < 0) h.at += p.steps; h.at = std::min(h.at, p.steps - .01f); h.step = (uint8_t)std::min(255, (int)h.at); any = true; }
    if (any) std::sort(p.hit, p.hit + p.count, [](const GrooveHit& a, const GrooveHit& b) { return a.at < b.at || (a.at == b.at && a.pad < b.pad); });
}

// 1.0.15: all that the reading of a groove takes from the kit, as one number: which pads there are (Flair), which hats give way (oneHat) and
// who plays what (placeHits), 1.2.0: and how many beats a riser takes (landSwells). Another kit, a cleared pad or a turned Choke changes what a project gives when it is opened again, so the groove
// that plays is read again as well (Drums::stale). Until then it went on as it had been read, and came back a little different.
inline uint64_t readFrom(const Kit& kit) {
    uint64_t x = 1469598103934665603ull + kit.even; // a kit from before has Humanize's old way
    for (int i = 0; i < kPads; ++i) { const Pad& pd = kit.pad[i]; x = (x ^ (uint64_t)(pd.empty() ? 0 : 1 + 2 * openHat(kit, i) + 4 * playedBy(pd) + 32 * (plainGroup(pd.fx) == 1 + TunePerc) + 64 * (int)pd.fx.choke + 65536 * (int)(8 * beatsOf(pd.layer[0])))) * 1099511628211ull; }
    return x;
}

// 1.1.0: what only the cinematic kits need is made when the first of them comes in, away from the audio thread, and costs no memory before.
// Several threads may ask for it at once: the first one done wins.
template <class T> class OnDemand {
public:
    OnDemand() = default; OnDemand(const OnDemand&) = delete; OnDemand& operator=(const OnDemand&) = delete;
    ~OnDemand() { delete made.load(); }
    void prepare(float sr) { rate = sr; if (T* t = made.load()) t->prepare(sr); } // while nothing plays
    T* get() const { return made.load(std::memory_order_acquire); } // null until it is made
    T* make() {
        T* t = get(); if (t) return t;
        auto fresh = std::make_unique<T>(); float r; do fresh->prepare(r = rate); while (r != rate); // the host may change its rate meanwhile
        return made.compare_exchange_strong(t, fresh.get()) ? fresh.release() : t;
    }
private:
    std::atomic<T*> made{nullptr}; std::atomic<float> rate{44100};
};

// The engines of the cinematic hits. A HitSound takes some 400 kB, so there are twelve for all 32 voices.
class HitPool {
public:
    static constexpr int kMost = 12, kRing = 10; // so many there are, and so many ring on: past those, the quietest bows out under a new one
    void prepare(float sr) { for (auto& h : made) h.prepare(sr); }
    void ready() { HitRecipe::warm(); for (auto& h : made) h.make(); }
    bool complete() const { return made[kMost - 1].get() != nullptr; }
    HitSound* at(int i) { return made[i].make(); } // one that is still missing when a hit comes is made then
private:
    OnDemand<HitSound> made[kMost];
};

// The note a layer sounds at as it is made, before any knob of its pad or its kit: a MIDI note with its fraction. Below 0: the layer has none,
// as metal and noise do, or it is still falling when it fades (a drop, a zap).
inline float ownNote(const Sound& l) {
    const int m = (int)std::lround(l.model); if (l.on < .5f || l.body <= 0 || m == Metal || m == Cymbal || m == Bronze || (m == Hit && !kHits[std::clamp((int)std::lround(l.pitch), 0, kHitCount - 1)].tonal())) return -1;
    if (m != Hit && l.pitch * std::exp(-l.decay / 3 / std::max(l.pitchTime, .001f)) > 1) return -1;
    return 69 + 12 * std::log2(l.tune / 440);
}
// 1.1.0: how far the key moves a pad. The tones of a cinematic kit were made as one, in D, and stay together. The tuned pads of the other kits were
// not made in one key, so each goes the shortest way to the root or the fifth of the key, 3.5 semitones at most; a bass, under E3 as FL Studio
// names it, to the root alone. The pad's own Tune and its group's knob count from there.
inline float keyShift(const Kit& kit, const Pad& p) {
    const int key = (int)std::lround(kit.tuning[TuneKey]) - 1; if (key < 0 || !followsKey(p.fx)) return 0;
    if ((int)std::lround(p.layer[0].model) == Hit) return (float)((key + 4) % 12 - 6);
    float own = -1; for (const Sound& l : p.layer) if (own < 0) own = ownNote(l); if (own < 0) return 0;
    const auto way = [&](int to) { return std::remainder((float)to - own, 12.f); }; const float root = way(key), fifth = way(key + 7);
    if (own < 40) return own + root < 24.5f ? root + 12 : root; // no lower than 34 Hz, where few speakers follow
    return std::fabs(root) <= std::fabs(fifth) ? root : fifth;
}
inline float kitShift(const Kit& kit, const Pad& p) { const int g = plainGroup(p.fx); return (g > 0 && g <= kKnobTunes ? kit.tuning[g - 1] : 0.f) + keyShift(kit, p); } // all that the kit's tuning knobs do to a pad, in semitones
// The note a layer sounds at, to tune a pad to a song: with the pad's Tune, its group's knob and the key in it
inline float layerNote(const Kit& kit, const Pad& p, const Sound& l) { const float own = p.fx.character > .45f ? -1 : ownNote(l); return own < 0 ? -1 : own + p.fx.tune + kitShift(kit, p); }
inline float noteOfPad(const Kit& kit, const Pad& p) { for (const Sound& l : p.layer) if (const float n = layerNote(kit, p, l); n >= 0) return n; return -1; } // the note a pad goes by: its first layer's that has one
class Drums {
public:
    Kit kit;                       // change it with `edit` held, or through set() for one value
    std::mutex edit;               // held while rendering; take it to change many things at once
    std::mutex stepping;           // 1.0.15: held by set() for the moment that an FX state needs to come in
    std::atomic<bool> offline{false}; // 1.0.15: the host renders a file, faster or slower than it sounds
    std::atomic<int> revision{0};  // bumped when much changes, so a window redraws
    uint32_t arrived = 0;          // 1.0.15: how many kits have come in, picked or with a project (Kit::came); under `edit`
    std::shared_ptr<void> left;    // 1.0.15: what a closed window leaves for the next one. Only the window knows what is in it (Left in DrumPanel.cpp)
    std::atomic<uint32_t> hit[2] = {}; // pads hit since the window last looked (bit per pad), for lighting them
    std::atomic<float> meter[kPads] = {}; // each pad's recent peak, for the window
    std::atomic<float> outMeter[2] = {}; std::atomic<float> limiting{1};
    std::atomic<float> bend{0};    // 1.0.15: semitones the host moves every new hit by (the pitch knob of NiilBongo's channel in FL); not saved, not part of the kit

    Drums() { reverbPatch = std::make_unique<engine::Patch>(); std::memset(reverbPatch->v, 0, sizeof reverbPatch->v); reverbPatch->v[engine::ELoCut] = 10; reverbPatch->v[engine::EHiCut] = 20000; setSampleRate(44100); }
    void setSampleRate(double rate) {
        std::lock_guard<std::mutex> g(edit); sr = (float)rate;
        for (auto& v : voices) v.prepare(sr); hits.prepare(sr); hall.prepare(sr);
        verb = std::make_unique<engine::Effects>(); verb->prepare(rate); room.prepare(sr); echo.prepare(sr); lim.prepare(sr); strip.sub.prepare(sr);
        flushLocked();
    }
    void setTempo(double b) { if (b > 10 && b < 1000) bpm = b; } double readAt() const { return gBpm; } // the tempo that the groove was read at
    // 1.0.15: another kit comes in (with `edit` held). What still rings belongs to the kit before: it goes on with that kit's settings, and leaves within 50 ms at the new kit's first hit. Through the new kit's settings it came out up to 11 dB louder
    void bringIn(const Kit& k) { kit = k; if (still) return; parting = true; for (int i = 0; i < kPads; ++i) way[i].old |= chain[i].tail > 0; }
    // Silence, at once. softly (1.0.15): the host goes on asking for sound, as FL does after Stop, and what rang is not cut in the middle of a wave: the last sample dies away in a few ms
    void flush(bool softly = false) { std::lock_guard<std::mutex> g(edit); flushLocked(); if (softly) std::copy(std::begin(last), std::end(last), rest); else std::fill(std::begin(rest), std::end(rest), 0.f); }
    // 1.0.15: a controller's panic button (MIDI's "all sound off"): what sounds, what waits and the groove that plays by itself end. A groove that plays with the song goes on with its next hit
    void panic() { grooveOn = false; { std::lock_guard<std::mutex> g(edit); while (queue[r & (kQueue - 1)].exchange(0)) ++r; } flush(true); }
    // 1.0.15: call it after a kit has come in, on any thread but the audio thread and without the lock: a kit with cinematic hits gets their engines
    void makeReady() { if (kit.room == 2) hall.make(); if (!hits.complete() && hasHits()) hits.ready(); }
    bool isReady() const { return (kit.room != 2 || hall.get()) && (hits.complete() || !hasHits()); } // for the tests: nothing is left for the audio thread to make
    bool hasHits() const { for (const Pad& p : kit.pad) for (const Sound& s : p.layer) if (s.on > .5f && (int)std::lround(s.model) == Hit) return true; return false; }

    // Host parameters, 0..1
    void set(int p, float norm) { if (p == kFxParam) { const int to = (int)std::lround(fromNorm(kFxField, norm)); /* 1.0.15: a VST3 host sets it from two threads at once; the second one took the new state for the old one and wrote the old one's effects over it */ const std::lock_guard<std::mutex> g(stepping);
                                                       if (to != kit.fxIndex()) { kit.applyFx(to); ++revision; } return; } /* 1.0.8: a state brings its effects in */
                                 if (p >= 0 && p < kNumParams) *paramPtr(kit, p) = fromNorm(paramField(p), norm); }
    // 1.0.15: the same from the host. While the song plays that is automation, and the window has to know which knobs it moved: they are no step for Undo (DrumPanel::look)
    static constexpr int kKnobWords = kNumParams / 32 + 1; std::atomic<uint32_t> automated[kKnobWords] = {}, moved[kKnobWords] = {}; // a bit for each knob: automated is taken by the window, moved stays
    bool songMoves(int p) const { return p >= 0 && p < kNumParams && (moved[p / 32] >> p % 32 & 1); }
    void setByHost(int p, float norm) { if (p < 0 || p >= kNumParams) return; const float was = real(p); set(p, norm); if (hostPlaying && real(p) != was) { automated[p / 32] |= 1u << p % 32; moved[p / 32] |= 1u << p % 32; } }
    float get(int p) const { return p >= 0 && p < kNumParams ? toNorm(paramField(p), *paramPtr(const_cast<Kit&>(kit), p)) : 0; }
    float real(int p) const { return *paramPtr(const_cast<Kit&>(kit), p); }

    // A hit from any thread: played at the start of the next render call. velocity 0..1
    // held: a note that will be let go with release(), so the sound rings while it is held (see Voice::release)
    // place (1.0.14): how far beside the pad's own place it lands, -1 left .. 1 right (a note's pan in FL's piano roll)
    uint32_t tap(int padIndex, float velocity, bool held = false, float place = 0) { // returns the hit's number, for releaseNote
        return padIndex >= 0 && padIndex < kPads ? post(blow(velocity, held, place) | (uint32_t)padIndex << 16, (int)kit.pad[padIndex].fx.note) : ~0u; }
    uint32_t tapNote(int note, float velocity, float place = 0, bool held = true, float fine = 0) { return isNote(note) ? post(blow(velocity, held, place), note, true, std::clamp(fine, -24.f, 24.f)) : ~0u; } /* fine: 1.1.0, semitones beside the key, for a melody on the lower keys */ // every pad that answers to the note, as the kit is when it is played
    void releaseNote(int note) { if (isNote(note)) post(1u << 30, note); } // the key was let go, and with it every hit of the note that is still held
    void releaseNote(int note, uint32_t hit) { if (isNote(note)) post(1u << 30 | 1u << 28 | (hit & kHits), note); } // 1.0.15: the end of one note: only the hit that it began is let go (see ends)
    void dropNote(int note) { if (isNote(note)) post(1u << 30 | 1u << 29, note); } // 1.0.15: the host forgot the note without letting it go. What it struck rings on by itself, but a brush leaves the head
    // On the audio thread, with `edit` held
    // 1.1.0: the keys under the pads (kLowerFirst to kLowerLast) play one pad as a melody (Kit::lower): each key sounds the note it is named after, in the
    // octave where the pad's own note has a key among the first twelve. Key and its tuning group move the pads, not this. How many semitones over the pad as made, or -99
    float lowerKey(int note) const {
        if (kit.lower < 0 || kit.lower >= kPads || note < kLowerFirst || note > kLowerLast) return -99;
        const Pad& p = kit.pad[kit.lower]; float own = -1; for (const Sound& l : p.layer) if (own < 0) own = layerNote(kit, p, l); if (own < 0) return -99;
        own -= kitShift(kit, p);
        return (float)(note - kLowerFirst - (((int)std::lround(own) - kLowerFirst) % 12 + 12) % 12);
    }
    void trigger(int padIndex, float velocity, int gate = 0, float place = 0, float melody = -99) { // melody: semitones over the pad as made, see lowerKey; gate: samples until the hit lets go by itself (0: a held note's release, or never); place: see tap
        const Pad& pd = kit.pad[padIndex]; if (pd.fx.mute > .5f) return;
        const float vel = 1 - kit.master[MVelocity] * (1 - velocity); // Velocity at 0: every hit full
        const int choke = (int)pd.fx.choke;
        const float moved = (melody > -99 ? melody : kitShift(kit, pd)) + bend.load(std::memory_order_relaxed), whole = moved + (pd.fx.rules > .5f ? pd.fx.tune : 0.f); // 1.0.13: the kit's tuning knob for this pad. whole: how far its noise and its metal move, 1.0.15: with its own Tune, too, which did nothing on a pad of noise alone
        // 1.0.13: a hand drum is one skin under two hands (its strokes share a choke group). A stroke within .4 s of the last one is the other
        // hand's; a whole hand on the skin stops what still rings there, softly, and one finger that bounces off leaves most of it ringing.
        const bool brushes = brushed(pd);
        const Sound* hand = nullptr; for (const Sound& s : pd.layer) if (!hand && !brushes && s.on > .5f && (int)std::lround(s.model) == Hand) hand = &s;
        const float damp = hand && hand->attack < .0004f && (hand->decay > .12f || hand->spread > .6f) ? .25f : .03f; bool left = false; // a short touch away from the rim is one that stays: the heel of the hand, a closed ti
        if (hand) { auto& h = hands[choke ? kPads + choke : padIndex]; h.left = h.used && now - h.at < (uint64_t)(.4f * sr) && !h.left; h.at = now; h.used = true; left = h.left; }
        // 1.0.15: a jazz drummer holds a brush in each hand. The pads of one hand share a choke group: a stroke on one of them carries on the brush
        // that is on the head (Voice::steer), a tap lifts it, and nothing is cut off. The other hand's brush lying on the head deadens a tap.
        float lasts = 0; bool deadened = false;
        if (brushes) {
            auto& h = hands[choke ? kPads + choke : padIndex]; const float since = h.used ? (now - h.at) / sr : 9.f; h.at = now; h.used = true; lasts = since > .11f && since < 1.21f ? since : (float)std::clamp(60 / bpm, .3, 1.2);
            for (auto& v : voices) deadened |= v.onHead() && !oneHand(v.pad, padIndex) && plainGroup(kit.pad[v.pad].fx) == plainGroup(pd.fx);
            for (auto& v : voices) if (v.on && oneHand(v.pad, padIndex)) v.moveOn();
        }
        if (choke) for (auto& v : voices) if (v.on && v.pad != padIndex && (int)kit.pad[v.pad].fx.choke == choke) { if (brushes) { if (v.stirring() && !v.leaving()) v.release(); } else if (hand) v.damp(damp); else v.choke(); }
        bool body = false; for (const Sound& s : pd.layer) body |= s.on > .5f && s.body > 0; // 1.0.14: does the pad have a note, or is it all noise? (Voice::setCharacter)
        if (parting) { parting = false; for (auto& v : voices) if (v.on) v.leave(.05f); } // the kit before leaves, see bringIn, and sooner still where this hit is
        if (way[padIndex].old) { way[padIndex].old = false; for (auto& v : voices) if (v.on && v.pad == padIndex) v.damp(.005f); }
        for (int l = 0; l < kLayers; ++l) {
            const Sound& s = pd.layer[l]; if (s.on < .5f || vel < s.velLo - 1e-4f || vel > s.velHi + 1e-4f) continue;
            if (brushes) {} // every tap rings on under the next
            else if (hand) { for (auto& v : voices) if (v.on && v.pad == padIndex && v.layer == l) v.damp(std::min(damp, .08f)); }
            else if (choke) for (auto& v : voices) if (v.on && v.pad == padIndex && v.layer == l) v.choke(); // a choked pad also cuts itself, like a hi-hat
            if ((int)s.model == Cymbal || (int)s.model == Bronze) { // a cymbal rings for seconds: four hits of it sound at once, the oldest bows out under the new one
                Voice* old = nullptr; int ringing = 0;
                for (auto& v : voices) if (v.on && v.pad == padIndex && v.layer == l && !v.leaving()) { ++ringing; if (!old || v.born < old->born) old = &v; }
                if (ringing >= 4) old->leave(.08f);
            }
            const bool big = (int)std::lround(s.model) == Hit; if (big) { // 1.1.0: cinematic hits ring over each other, ten of them; past that the quietest makes room
                Voice* old = nullptr; int ringing = 0; for (auto& v : voices) if (v.on && v.strike && !v.leaving()) { ++ringing; if (!old || v.loud < old->loud) old = &v; }
                if (ringing >= HitPool::kRing) old->leave(.08f);
            }
            Sound t = s; t.tune *= std::exp2((pd.fx.tune + moved) / 12); t.decay *= pd.fx.decay; t.noiseDecay *= pd.fx.decay;
            aggroSound(t); touchSound(t); const int noise = big ? (int)NoiseBand : (int)std::lround(t.noiseMode); if (deadened && noise == NoiseWires) { t.decay *= .6f; t.noiseDecay *= .8f; }
            Voice* down = nullptr; if (noise == NoiseStir) for (auto& v : voices) if (v.stirring() && !v.leaving() && oneHand(v.pad, padIndex)) down = &v; // this hand's brush, already on the head
            const bool same = down && down->pad == padIndex && down->layer == l;
            Voice& v = same ? *down : free(); if (!same) v.strike = big ? freeHit() : nullptr;
            v.pressure = std::exp2(2 * (kit.touch[TPressure] - .5f)); v.shift = std::exp2(whole / 12); v.left = left; v.fit(kit.even); v.character = pd.fx.character; v.alone = !body; v.others = pd.fx.character < 0 ? Voice::noiseToTakeOver(pd, vel, sr / v.over, pd.fx.rules > .5f ? v.shift : 1.f) : 0.f;
            v.haste = std::exp2(2 * (kit.touch[TSweep] - .5f)); v.lasts = lasts; v.fades = s.begins >= 0 && s.attack > s.begins + .0005f; // its own Attack, not the softer start that AGGRO gives it
            if (same) v.steer(t, vel, ++clock); else { v.tempo = (float)bpm; v.start(t, vel, padIndex, l, ++seed, ++clock); if (down && down != &v) { v.takeOver(*down); down->leave(.02f); } }
            v.hold(gate); if (!same) v.stand(place);
        }
        ++played; still = false; way[padIndex].left = deskLeft = -1; // a hit's start is never softened, see Way
        hit[padIndex >> 5] |= 1u << (padIndex & 31);
        chain[padIndex].tail = (int)(sr * .3f);
    }
    bool oneHand(int a, int b) const { return a == b || (kit.pad[a].fx.choke > .5f && (int)kit.pad[a].fx.choke == (int)kit.pad[b].fx.choke); } // 1.0.15: two pads of the hand that holds one brush
    // AGGRO (1.0.1, Eetu): 50 is the kit as made. Up from there every hit is driven harder, clickier, brighter and
    // shorter, with a deeper pitch drop; the master squeezes, saturates and clips. Down from there the drive and the
    // click go, the sounds darken and ring a little longer, and the master opens up and rolls off the top.
    void aggroSound(Sound& t) const {
        const float a = std::clamp((kit.aggro - .5f) * 2, 0.f, 1.f), m = std::clamp((.5f - kit.aggro) * 2, 0.f, 1.f); if (a == 0 && m == 0) return;
        t.drive = std::clamp(t.drive * (1 - m) + a * (.3f + .5f * a) * (kit.room == 2 ? kHallDrive : 1), 0.f, 1.f); // 1.0.2 (Eetu: a bigger effect both ways)
        t.snap = std::clamp(t.snap * (1 - .9f * m) + ((int)std::lround(t.noiseMode) == NoiseStir ? t.snap : 1.f) * .5f * a, 0.f, 1.f); /* a brush that glides goes on gliding: its Snap is a roll's shake */ if ((int)std::lround(t.model) != Hand && (int)std::lround(t.model) != Hit) t.attack = std::max(t.attack, .008f * m); // 1.0.1b (Eetu: mellow more): a softer start (a hand's Attack is its fingers; a cinematic hit has its own way, see HitBody::turn)
        t.tone = std::clamp(t.tone - .5f * m + .2f * a, 0.f, 1.f);
        if (const int n = (int)std::lround(t.noiseMode); n == NoiseStir || n == NoiseWires) t.level *= 1 - .5f * a + .4f * m; // 1.1.0: a brush is quiet, and the master section lifts what is quiet the more it squeezes. So the brushes keep their level, too
        if ((int)std::lround(t.model) != Bronze && (int)std::lround(t.model) != Hit) t.pitch *= 1 + .9f * a - .6f * m; // a bronze cymbal's Pitch says which cymbal it is, a cinematic hit's which hit
        const float len = 1 - .35f * a + .3f * m; t.decay *= len; t.noiseDecay *= len;
    }
    // 1.0.11 (Eetu's brief): the Touch page's sound knobs, 50 % the kit as made. Tom glide scales how far a tom falls in pitch
    // (none at 0, twice as far at 100), Tom shell how loud its shell rings; Sweep speed moves the brush faster or slower across
    // the head (a quicker swell, a brighter band). Brush pressure goes to the voice (Voice::pressure, see setSweep).
    void touchSound(Sound& t) const {
        if ((int)std::lround(t.model) == Tom) { t.pitch *= 2 * kit.touch[TGlide]; t.chr = std::clamp(t.chr * 2 * kit.touch[TShell], 0.f, 1.f); }
        if ((int)std::lround(t.noiseMode) == NoiseSweep && kit.touch[TSweep] != .5f) { const float sp = std::exp2(2 * (kit.touch[TSweep] - .5f)); t.attack /= sp; if (t.begins > 0) t.begins /= sp; t.tone = std::clamp(t.tone + .1f * std::log2(sp), 0.f, 1.f); }
    }
    void allOff() { for (auto& v : voices) v.choke(); }

    // outs: pairs of channels, outs[0] and outs[1] the main pair. A pad whose output is missing plays on the main pair.
    void render(float* const* outs, int pairs, int n) {
        const engine::FlushDenormals guard; /* 1.0.6: fading tails made numbers so small the processor crawled; they are zero now */
        for (int c = 0; c < pairs * 2; ++c) std::fill(outs[c], outs[c] + n, 0.f);
        std::unique_lock<std::mutex> g(edit, std::try_to_lock);
        if (!g.owns_lock()) { // the window looks at the kit, changes a pad or brings a kit in: a few microseconds, a tenth of a millisecond at most. Wait for that long, a block of silence would be a click
            const bool file = offline; /* 1.0.15: a file is being made, there is time */ const auto late = std::chrono::steady_clock::now() + std::chrono::microseconds(file ? 2000000 : 300);
            while (!g.try_lock() && std::chrono::steady_clock::now() < late) if (file) std::this_thread::yield();
            if (!g.owns_lock()) return; // 1.0.14; until then it never waited, and an open window cost the sound a block now and then
        }
        if (groove.number >= 0 && (gTouch[0] != kit.touch[THumanize] || gTouch[1] != kit.touch[TGhosts] || (groove.kit >= kFirstCinema && std::fabs(bpm - gBpm) > .02 * gBpm))) regroove(); // 1.0.11: Humanize or Ghost notes moved
        // 1.0.15: with the audio stopped, more can wait here than there is room for. The newest count then, a brush doesn't wait for the end of
        // a note that may be lost, and of the hits only the last kBurst of the last second are played: nobody wants a hundred at once, nor the
        // clicks of a minute without sound when the audio comes back.
        if (const uint32_t waiting = w.load() - r; waiting > (uint32_t)kQueue) { r += waiting - kQueue; for (auto& v : voices) if (v.stirring()) { v.holds = 0; v.held = false; v.release(); } }
        for (int i = 0; i < kQueue; ++i) { const uint64_t both = queue[r & (kQueue - 1)].exchange(0); if (!both) break; const float fine = bent[r & (kQueue - 1)]; const uint32_t e = (uint32_t)both, number = r++ & kHits; const int note = (int)(both >> 32 & 127);
            if (e & 0x80000000u) {
                if (w.load() - r >= (uint32_t)kBurst || (!offline && ((stamp() - (uint32_t)(both >> 40)) & kStamps) > 1000)) continue; // (a file that is being made takes its time: every note counts)
                const bool every = both >> 39 & 1; bool own = false; if (every && kit.lower >= 0) for (const Pad& p : kit.pad) own |= (int)p.fx.note == note && !p.empty(); // a pad on its own note comes first
                const float melody = every && !own ? lowerKey(note) : -99.f;
                for (int pd = melody > -99 ? kit.lower : every ? 0 : e >> 16 & 63; pd < kPads; ++pd) { if (every && melody <= -99 && (int)kit.pad[pd].fx.note != note) continue;
                    const uint64_t before = clock; trigger(pd, (e & 0xFFFF) / 65535.f, 0, ((int)(e >> 22 & 255) - 128) / 127.f, melody > -99 ? melody + fine : -99.f);
                    if (e & 1u << 30) for (auto& v : voices) if (v.on && v.pad == pd && (ends || v.stirring() ? v.born > before : v.born > clock - kLayers)) { if (v.note != note) v.holds = 0; v.held = true; v.note = note; v.hit = number; ++v.holds; }
                    if (!every || melody > -99) break; } }
            else for (auto& v : voices) if (v.on && v.held && v.note == note && (v.stirring() || !(e & 1u << 29))) { /* the note it began with: the pad may have another by now */
                if (v.stirring() ? --v.holds > 0 : ends && e & 1u << 28 && v.hit != (e & kHits)) continue; /* 1.0.15: the next note is down already, so the brush stays on the head; and another hit of the same pad has a note of its own */
                v.held = false; v.release(); } }
        // the groove: with the song when the host plays and "With song" is on, otherwise on its own Play button
        const bool led = ledBySong(), run = groove.count > 0 && (led || grooveOn.load());
        const double len = groove.steps, inc = bpm / 15 / sr; double rate = inc; // sixteenths a sample
        if (run) {
            double want = led ? std::fmod(hostBeats * 4, len) : 0; if (want < 0) want += len;
            double off = want - std::fmod(gpos, len); if (off > len / 2) off -= len; else if (off < -len / 2) off += len;
            if (!running || led != wasLed || (led && std::fabs(off) > .25)) { gpos = want; gnext = 0; glap = 0; past.reset(); while (gnext < groove.count && groove.hit[gnext].at < want - 1e-6) ++gnext; if (gnext == groove.count) { gnext = 0; glap = len; } }
            else if (led) rate = std::max(inc * .5, inc + off / (sr * .25)); // a small error is steered away, never jumped: no hit twice, none lost
        }
        running = run; wasLed = led;
        for (int at = 0; at < n;) {
            int m = std::min(kBlock, n - at);
            if (run) {
                const double wait = (glap + groove.hit[gnext].at - gpos) / rate;
                if (wait < .5) { const GrooveHit& h = groove.hit[gnext]; if (h.pad < kPads) trigger(h.pad, h.vel, std::max(1, (int)(h.len / rate)), h.pan); /* held as long as in its MIDI file */ nextHit(); continue; }
                m = std::min(m, (int)std::ceil(wait - .5));
            }
            block(outs, pairs, at, m); at += m; now += m;
            if (run) { gpos += m * rate; if (gpos >= len && glap >= len) { gpos -= len; glap -= len; } }
        }
        grooveAt = run ? (float)std::fmod(gpos, len) : -1.f; hostBeats += n * bpm / 60 / sr; // until the host says otherwise
        for (int c = 0; c < std::min(pairs, (int)kOutputs) * 2 && n > 0; ++c) { if (float& x = rest[c]; x != 0) { const float k = std::exp(-1 / (.0015f * sr)); for (int i = 0; i < n; ++i) { outs[c][i] += x; x *= k; } if (std::fabs(x) < 1e-5f) x = 0; } last[c] = outs[c][n - 1]; } // see flush
    }
    // ---- grooves. setGroove: inside the edit lock. transport: on the audio thread before render, when the host tells where the song is.
    uint32_t played = 0, mended = 0; // for the tests: hits so far, and how often a broken sample was caught (block)
    Pattern groove; std::atomic<bool> grooveOn{false}, follow{true}; std::atomic<float> grooveAt{-1}; std::atomic<int> written{0}; // written: counts how often `groove` was, for the window that shows it
    int gSpeed = 1; float gSwing = kAsWritten, gFeel = kAsWritten; // 1.0.4: how the groove is played, see readGroove. Change with shapeGroove.
    Flair flair; // 1.0.5: change it inside the edit lock, then setGroove(groove.number)
    float gTouch[2] = {.5f, .5f}; uint64_t gKit = 0; // 1.0.11: the Humanize and Ghost notes the groove was read with. 1.0.15: and what of the kit (readFrom)
    int dealt = kFlairNow; // 1.0.15: whose rules Flair deals by when it is switched on again: a project from before keeps its own until somebody rolls again or turns its Pause
    bool places = true; // 1.0.14: hits land beside their pads' places (a groove's, see placeHits, and notes with a pan). Off in a project from before, which plays as it did until a groove is picked or sent to the piano roll
    bool leans = true; // 1.1.0: a drummer's hand keeps the time in the drummers' kits (timeHand), and two hands are enough (twoHands). Off in a project from before, until a groove is picked
    bool ends = true; // 1.0.15: the end of a note ends the hit it began, and no other. Off in a project from before, where the first of two notes that overlap on one pad cut the second one short as well, and the very first hits rang on past their notes
    void setGroove(int number) { readTouched(number); running = false; }
    uint64_t padMask() const { uint64_t mask = 0; for (int i = 0; i < kPads && i < 64; ++i) if (!kit.pad[i].empty()) mask |= 1ull << i; return mask; }
    bool stale() const { return groove.number >= 0 && gKit != readFrom(kit); } // 1.0.15: the kit has changed in a way that changes the groove: regroove() then. Inside the edit lock
    void readTouched(int number) { gTouch[0] = kit.touch[THumanize]; gTouch[1] = kit.touch[TGhosts]; gKit = readFrom(kit); readGroove(leans ? writtenAnew(number) : number, groove, gSpeed, gSwing, gFeel, &flair, padMask(), 2 * gTouch[0], 2 * gTouch[1], kit.even);
        if (groove.number >= 0) groove.number = number; // also of one written anew
        oneHat(groove, kit, gSpeed == 0 ? .6f : gSpeed == 2 ? .15f : .3f); if (leans) { const float slow = gSpeed == 0 ? 2.f : gSpeed == 2 ? .5f : 1.f; timeHand(groove, 2 * gTouch[0], slow); twoHands(groove, slow); realHats(groove, slow); playRolls(groove, 2 * gTouch[0]); } if (places) placeHits(groove, kit, 2 * gTouch[0]); landSwells(groove, kit, gBpm = bpm); ++written; }
    // 1.0.11: the groove read again under a playing clock (a Touch knob moved): it carries on from where it was. 1.0.15: each hit is a little
    // earlier or later then, and one near the playhead may have crossed it. A hit that was played in this lap isn't played again (`past`); one
    // that was still to come and whose time has gone by comes at once. Until then it was left out, and with it every hit that fell on the first
    // sample of a block: at many a tempo that is the first beat, again and again, for as long as a song moves the knob.
    void regroove() {
        struct { int all = 0, over = 0; uint8_t step[256] = {}; } was[kPads]; int now[kPads] = {}; const bool lap = glap > gpos; // of each pad: its hits, how many of them are over, and the same step by step (16 for each one to come); lap: all of this lap's are over
        for (int i = 0; i < groove.count; ++i) { const GrooveHit& h = groove.hit[i]; auto& w = was[h.pad % kPads]; const bool over = lap || i < gnext || past[i]; ++w.all; w.over += over; w.step[h.step] += over ? 1 : 16; }
        readTouched(groove.number); past.reset(); if (!running || groove.count == 0) return;
        for (int i = 0; i < groove.count; ++i) ++now[groove.hit[i].pad % kPads];
        for (int i = 0; i < groove.count; ++i) {
            const GrooveHit& h = groove.hit[i]; auto& w = was[h.pad % kPads]; uint8_t& there = w.step[h.step];
            if (now[h.pad % kPads] == w.all) { if (w.over > 0) { --w.over; past[i] = true; } } // as many as before: the first of them are over
            else if (there & 15) { --there; past[i] = true; } else if (there) { there -= 16; past[i] = h.at < gpos - .5; } else past[i] = h.at < gpos; // ghost notes went or came back: step by step
        }
        if (lap) glap -= groove.steps; gnext = -1; nextHit();
    }
    void nextHit() { do ++gnext; while (gnext < groove.count && past[gnext]); if (gnext >= groove.count) { gnext = 0; glap += groove.steps; past.reset(); } }
    void shapeGroove(int speed, float swing, float feel) { gSpeed = std::clamp(speed, 0, 2); gSwing = swing; gFeel = feel; setGroove(groove.number); }
    double tempo() const { return bpm; }
    void transport(bool playing, double beats) { hostPlaying = playing; if (std::isfinite(beats)) hostBeats = beats; }
    bool ledBySong() const { return follow.load() && hostPlaying; }
    float rate() const { return sr; }
    int latency() const { return lim.latency(); } // what the host is told, so the drums land on the grid
    bool echoing() const { return bus.even && !echoOff && echo.holds(); } // 1.0.15: a repeat is still to come, however long nothing has been heard
    bool swelling() const { for (auto& v : voices) if (v.on && v.swelling()) return true; return false; } // 1.0.15: something is still on its way up to its strike, however softly it began
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.on; return c; }

private:
    Voice& free() {
        for (auto& v : voices) if (!v.on) return v;
        Voice* best = &voices[0]; for (auto& v : voices) if (v.loud * 1e6f - v.born < best->loud * 1e6f - best->born) best = &v; // the quietest, else the oldest
        return *best;
    }
    HitSound* freeHit() { // an engine no voice plays on; if there is none, the quietest hit gives up its own
        for (int i = 0; i < HitPool::kMost; ++i) { HitSound* h = hits.at(i); bool taken = false; for (const auto& v : voices) taken |= v.on && v.strike == h; if (!taken) return h; }
        Voice* best = nullptr; for (auto& v : voices) if (v.on && v.strike && (!best || v.loud < best->loud)) best = &v; best->on = false; return best->strike;
    }
    void flushLocked() {
        for (auto& v : voices) v.on = false; for (auto& c : chain) { c.clear(); c.tail = 0; } twin.fill(false); for (auto& h : hands) h = {};
        if (verb) verb->flush(); room.flush(); if (Hall* h = hall.get()) h->flush(); echo.clear(); strip.clear(); for (auto& x : way) x.left = -1; deskLeft = -1; still = true; parting = false; lim.prepare(sr); for (auto& b : late) std::fill(b, b + kLate, 0.f); verbQuiet = quiet = 0; asleep = false; // the limiter's look-ahead too: nothing of the old sound comes out after a flush
    }
    void block(float* const* outs, int pairs, int at, int n) {
        float pad[kBlock], other[kBlock], sendL[kBlock] = {}, sendR[kBlock] = {}, dsL[kBlock] = {}, dsR[kBlock] = {};
        bool solo = false; for (auto& p : kit.pad) solo |= p.fx.solo > .5f;
        if (!parting) bus = busOf(kit); const Bus& k = bus;
        if (const int in = k.even ? k.state : kFxStates; in != stateIn) { // 1.0.15: a switch to Dry ends the reverb's tail and the echo's repeats, one to Room the repeats, as their levels of 0 did there until then (Kit::openSends). What still rings is sent as the new state says, or not at all
            stateIn = in; roomEnds = in == 0; echoEnds = in <= 1; for (Way& w : way) for (Heard* h : {&w.now, &w.was}) { if (roomEnds) h->room = h->fx.reverb = 0; if (echoEnds) h->fx.delay = 0; } }
        const float mellow = std::clamp((.5f - k.aggro) * 2, 0.f, 1.f); // AGGRO below 50
        bool live = false; const int over = std::max(1, (int)(.005f * sr)); // samples a change of settings takes, see Way
        Voice* playing[kVoices]; int count = 0; for (auto& v : voices) if (v.on) playing[count++] = &v; const auto on = [&](int i, auto&& what) { for (int q = 0; q < count; ++q) if (Voice& v = *playing[q]; v.on && v.pad == i) what(v); }; // each voice that sounds on a pad
        for (int i = 0; i < kPads; ++i) {
            PadChain& c = chain[i]; if (c.tail <= 0) continue;
            live = true;
            std::fill(pad, pad + n, 0.f); bool any = false, two = twin[i]; // two: 1.0.14, a pad with a wide cymbal on it has a right side of its own, until its effects have rung out
            on(i, [&](Voice& v) { two |= v.wide() || v.placed; });
            if (!two) on(i, [&](Voice& v) { any |= v.render(pad, n); });
            else {
                if (!twin[i]) { twin[i] = true; chain2[i] = c; way[i].chain[1] = way[i].chain[0]; } std::fill(other, other + n, 0.f); float one[kBlock];
                on(i, [&](Voice& v) {
                    if (v.wide() && !v.placed) { any |= v.render(pad, n, other); return; }
                    float side[kBlock]; const bool wide = v.wide(); std::fill(one, one + n, 0.f); if (wide) std::fill(side, side + n, 0.f);
                    any |= v.render(one, n, wide ? side : nullptr); mixIn(pad, one, n, v.toLeft); mixIn(other, wide ? side : one, n, v.toRight); // 1.0.14: a hit beside its pad's place
                });
            }
            if (!any) c.tail -= n; else c.tail = (int)(sr * .3f);
            Way& w = way[i]; Heard want; want.fx = kit.pad[i].fx; const PadFx& f = want.fx; if (w.db != f.level) { w.db = f.level; w.gain = std::pow(10.f, f.level / 20); }
            if (w.pan != f.pan) { w.pan = f.pan; const float a = (std::clamp(f.pan, -1.f, 1.f) + 1) * .785398f; w.toLeft = std::cos(a); w.toRight = std::sin(a); }
            want.level = (f.level <= -59.9f || (solo && f.solo < .5f)) ? 0 : w.gain; want.left = want.level * w.toLeft * 1.41421f; want.right = want.level * w.toRight * 1.41421f;
            { const int o = std::clamp((int)f.output, 0, kOutputs - 1); want.pair = o < pairs ? o : 0; }
            want.room = std::min(1.f, k.room ? f.reverb * (1 + mellow) : f.reverb + (k.state ? .4f * mellow : 0.f)); // AGGRO down: more room (1.0.8: but Dry stays dry; 1.0.13: twice what the state has, so a dry Mix stays a dry one and the kick stays out of it)
            if (w.left < 0) w.old = false; if (w.old) { want = w.now; if (solo && f.solo < .5f) want.level = want.left = want.right = 0; } // the last kit's sound, see bringIn
            if (w.left < 0) { w.now = want; w.left = 0; } else if (w.left == 0 && std::memcmp(&w.now, &want, sizeof want)) { w.was = w.now; w.now = want; w.chain[0] = c; w.chain[1] = chain2[i]; w.left = over; } // see Way
            const float* right = pad; float wasL[kBlock], wasR[kBlock]; const float* wasRight = wasL; const bool both = w.left > 0;
            if (both) { std::copy(pad, pad + n, wasL); if (two) { std::copy(other, other + n, wasR); wasRight = wasR; } w.chain[0].process(wasL, n, w.was.fx, sr, wasR, two ? &w.chain[1] : nullptr); }
            c.process(pad, n, w.now.fx, sr, other, two ? &chain2[i] : nullptr); if (two) { right = other; if (c.tail <= 0) twin[i] = false; }
            { const bool fine = sane(pad, n) && (!two || sane(right, n)) && (!both || (sane(wasL, n) && (!two || sane(wasRight, n)))); // 1.0.15: should a sound ever break, only its own hit is lost: a sample that is no number would stay in every filter and echo it reaches
              if (!fine) { for (auto& v : voices) if (v.pad == i) v.on = false; c.clear(); chain2[i].clear(); c.tail = 0; twin[i] = false; ++mended; continue; } }
            float pk = 0; auto add = [&](const Heard& h, const float* x, const float* y) {
                float* L = outs[h.pair * 2] + at; float* R = outs[h.pair * 2 + 1] + at; const float gl = h.left, gr = h.right, rv = h.room, dl = h.fx.delay;
                mixIn(L, x, n, gl); mixIn(R, y, n, gr); pk = std::max(pk, loudest(x, n) * h.level);
                auto send = [&](float* to, const float* from, float gain, float share) { using engine::F4; const F4 g(gain), w(share); int s = 0; for (; s + 4 <= n; s += 4) plus(F4::load(to + s), F4::load(from + s) * g, w).store(to + s); for (; s < n; ++s) to[s] += from[s] * gain * share; };
                if (rv > 0) send(sendL, x, gl, rv), send(sendR, y, gr, rv);
                if (dl > 0) send(dsL, x, gl, dl), send(dsR, y, gr, dl); };
            if (both) { cross(wasL, pad, n, w.left, over); if (two) cross(wasR, other, n, w.left, over); add(w.was, wasL, wasRight); w.left = std::max(0, w.left - n); }
            add(w.now, pad, right); meter[i] = std::max(pk, meter[i].load() * .97f);
        }
        if (!live && asleep) { still = true; parting = false; outMeter[0] = outMeter[1] = 0; limiting = 1; for (auto& mt : meter) if (mt.load() != 0) mt = 0; return; } /* 1.0.6: nothing rings any more: no work at all until the next hit */
        float* L = outs[0] + at; float* R = outs[1] + at; const float* m = k.m;
        // the reverb bus, fully wet: the kit's room or hall, or TapparSAW's reverb for a kit from before 1.0.13
        const float most = deskLeft < 0 ? 1e9f : (float)n / over; auto go = [&](float& level, float to) { const float was = level; level = std::fabs(to - was) <= most ? to : was + std::clamp(to - was, -most, most); return deskLeft < 0 ? level : was; }; // how far a bus's level goes in a block, at most, see Way
        const bool moving = deskLeft >= 0 && roomIn >= 0 && (k.room != roomIn || roomEnds) && roomLevel > 0, leaving = deskLeft >= 0 && echoEnds && echoLevel > 0; const int kind = moving ? roomIn : k.room; // another kind of room comes in: the old one leaves first, as fast as a level goes
        const float room0 = go(roomLevel, moving ? 0 : m[MRevLevel]), echo0 = go(echoLevel, leaving ? 0 : m[MDlyLevel]); // at the block's start
        if (roomEnds && !moving) { roomEnds = false; roomIn = -1; verbQuiet = (int)(sr * .25f); /* nothing rings in it: it rests */ } if (echoEnds && !leaving) { echoEnds = false; echo.restart(); }
        if ((k.room || moving) && room0 <= 0 && roomLevel <= 0) roomIn = -1; // switched off (Dry): the tail ends there, and does not come back when a state brings the room in again
        bool feed = false; if (live) for (int s = 0; s < n && !feed; ++s) feed = std::fabs(sendL[s]) + std::fabs(sendR[s]) > 1e-7f;
        if ((room0 > 0 || roomLevel > 0) && (feed || verbQuiet < (int)(sr * .25f))) { // 1.0.6: the reverb rests once its tail has died away
            float wl[kBlock], wr[kBlock]; std::copy(sendL, sendL + n, wl); std::copy(sendR, sendR + n, wr); const float size = std::min(1.f, m[MRevSize] + .2f * mellow);
            Hall* const h = kind == 2 ? hall.get() : nullptr; // the room stands in for a hall that is not made yet
            if (kind != roomIn) { roomIn = kind; verb->flush(); room.flush(); if (h) h->flush(); } // no tail left over from the last time it played
            else if (k.even && kind && (asleep || verbQuiet >= (int)(sr * .25f))) { if (h) h->wake(); else room.wake(); } // 1.0.15: what has changed while it rested is in place at once. The first hits after another kit, or another FX state, were in a room that still walked from the old size to the new one
            if (h) h->process(wl, wr, n, size, m[MRevDecay], m[MRevTone]);
            else if (kind) room.process(wl, wr, n, size, m[MRevDecay], m[MRevTone]);
            else {
                float* v = reverbPatch->v; v[engine::RvSize] = size; v[engine::RvDecay] = m[MRevDecay]; v[engine::RvDamp] = .1f + .8f * (1 - m[MRevTone]); v[engine::RvAir] = .35f; v[engine::RvMix] = 1;
                verb->process(wl, wr, n, *reverbPatch, bpm); for (int s = 0; s < n; ++s) { wl[s] -= .65f * sendL[s]; wr[s] -= .65f * sendR[s]; } // less the dry sound that is still in it
            }
            { float wp = 0; for (int s = 0; s < n; ++s) wp = std::max(wp, std::fabs(wl[s]) + std::fabs(wr[s])); verbQuiet = feed || wp > 1e-6f ? 0 : verbQuiet + n; }
            if (room0 == roomLevel) mixIn(L, wl, n, room0), mixIn(R, wr, n, room0);
            else for (int s = 0; s < n; ++s) { const float lv = room0 + (roomLevel - room0) * (s + 1) / n; L[s] += wl[s] * lv; R[s] += wr[s] * lv; }
        }
        if (echo0 > 0 || echoLevel > 0) { if (echoOff) { echoOff = false; echo.restart(); } echo.process(dsL, dsR, L, R, n, m, bpm, echo0, echoLevel, k.even); }
        else if (k.room) echoOff = true; // as with the room: no old repeats when it comes back
        const float ag = std::clamp((k.aggro - .5f) * 2, 0.f, 1.f), mel = std::clamp((.5f - k.aggro) * 2, 0.f, 1.f); // AGGRO, see aggroSound
        Desk want{std::min(1.f, m[MComp] * (1 - .8f * mel) + .7f * ag), m[MCompPunch], std::min(1.f, m[MGlue] * (1 - .6f * mel) + .4f * ag) * .7f, std::min(1.f, m[MTape] * (1 - .9f * mel) + .7f * ag * (k.room == 2 ? kHallTape : 1)), ag * (k.room == 2 ? kHallClip : 1), mel, 0, 0, k.room ? 0.f : 1.f};
        { // AGGRO changes the sound, not the loudness (Eetu): a curve that fits the average kit, and since 1.0.13 what each kit needs
          // on top of it (Kit::aggroTrim, tools/aggrotrim.py). Kits and projects from before keep the curve of 1.0.11
            static const float before[2][11] = {{0.80f, 0.03f, -0.03f, -0.09f, -0.08f, 0, -6.26f, -8.08f, -10.00f, -10.61f, -9.67f}, {1.38f, 0.42f, 0.15f, -0.03f, -0.10f, 0, -3.03f, -4.45f, -6.13f, -6.65f, -5.74f}};
            static const float trims[2][11] = {{1.30f, 0.50f, 0.41f, 0.32f, 0.15f, 0, -5.73f, -7.69f, -9.74f, -10.48f, -9.65f}, {1.97f, 0.94f, 0.61f, 0.35f, 0.14f, 0, -2.55f, -4.07f, -5.86f, -6.50f, -5.69f}}; /* 1.0.8: Dry, then the states with effects; tools/aggrotrim.py */
            const float *trim = (k.room ? trims : before)[k.state == 0 ? 0 : 1], *own = k.own; const float x = std::clamp(k.aggro, 0.f, 1.f) * (kAggroSteps - 1); const int i = std::min(kAggroSteps - 2, (int)x);
            want.trim = trim[i] + own[i] + (trim[i + 1] + own[i + 1] - trim[i] - own[i]) * (x - i);
        }
        want.volume = m[MVolume] <= -59.9f ? -999 : m[MVolume] + k.trim; // 1.0.8: each FX state as loud as the others
        if (deskLeft < 0) { desk = want; deskLeft = 0; } else if (deskLeft == 0 && std::memcmp(&desk, &want, sizeof want)) { deskWas = desk; stripWas = strip; desk = want; deskLeft = over; } // as with a pad, see Way
        if (deskLeft > 0) { float l[kBlock], r[kBlock]; std::copy(L, L + n, l); std::copy(R, R + n, r); stripWas.process(l, r, n, deskWas, sr); strip.process(L, R, n, desk, sr); cross(l, L, n, deskLeft, over); cross(r, R, n, deskLeft, over); for (int s = 0; s < n; ++s) { L[s] += l[s]; R[s] += r[s]; } deskLeft = std::max(0, deskLeft - n); }
        else strip.process(L, R, n, desk, sr);
        lim.process(L, R, n, m[MLimit] > .5f, !k.room); limiting = lim.reduction();
        { if (!sane(L, n) || !sane(R, n)) { flushLocked(); ++mended; for (int c = 0; c < pairs * 2; ++c) std::fill(outs[c] + at, outs[c] + at + n, 0.f); return; } } // 1.0.15: and nothing broken leaves
        { const int dl = lim.latency(), mask = kLate - 1; /* 1.0.4: the other outputs wait as long as the main pair's limiter, so every pad stays in line */
          for (int c = 2; c < pairs * 2 && c < kOutputs * 2; ++c) { float* o = outs[c] + at; float* b = late[c - 2]; int w = lw; for (int s = 0; s < n; ++s) { b[w] = o[s]; o[s] = b[(w - dl) & mask]; w = (w + 1) & mask; } }
          lw = (lw + n) & mask; }
        const float pl = loudest(L, n), pr = loudest(R, n);
        outMeter[0] = std::max(pl, outMeter[0].load() * .97f); outMeter[1] = std::max(pr, outMeter[1].load() * .97f);
        quiet = live || std::max(pl, pr) > 1e-6f ? 0 : quiet + n; asleep = quiet > (int)(sr * .5f) && !echoing(); // it fell asleep before a long echo of a short hit, and the repeat came with the next hit
    }

    static constexpr int kQueue = 256, kBurst = 64; std::atomic<uint64_t> queue[kQueue] = {}; std::atomic<float> bent[kQueue] = {}; /* 1.1.0: how far beside its key a note is meant, in semitones */ std::atomic<uint32_t> w{0}; uint32_t r = 0; // taps and let-go notes that wait for the next render: what (tap, releaseNote), and above it the note
    uint32_t post(uint32_t what, int note, bool every = false, float fine = 0) { const uint32_t n = w.fetch_add(1); bent[n & (kQueue - 1)] = fine; queue[n & (kQueue - 1)] = (uint64_t)stamp() << 40 | (uint64_t)every << 39 | (uint64_t)(note & 127) << 32 | what; return n; } // every: all pads with this note
    static uint32_t blow(float velocity, bool held, float place) { return 0x80000000u | (held ? 1u << 30 : 0u) | (uint32_t)(128 + std::lround(std::clamp(place, -1.f, 1.f) * 127)) << 22 | (uint32_t)std::lround(std::clamp(velocity, 0.f, 1.f) * 65535); }
    static bool isNote(int note) { return note >= 0 && note < 128; } // FL's piano roll goes four keys higher
    static constexpr uint32_t kHits = (1u << 28) - 1; // a hit's number is its place in the queue, as far as it fits into a release
    static constexpr uint32_t kStamps = (1u << 24) - 1; static uint32_t stamp() { return (uint32_t)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count() & kStamps; } // ms, so that a hit that waited a second for the audio to start is not played any more
    float sr = 44100; double bpm = 120, gBpm = 120; /* gBpm: 1.1.0, the tempo that the groove was read at, see landSwells */ uint32_t seed = 1; uint64_t clock = 0;
    struct HandAt { uint64_t at = 0; bool left = false, used = false; } hands[kPads + kChokes + 1]; uint64_t now = 0; // 1.0.13: whose turn it is on each hand drum, and the time in samples
    std::atomic<bool> hostPlaying{false}; bool running = false, wasLed = false; double hostBeats = 0, gpos = 0, glap = 0; int gnext = 0; std::bitset<kMaxHits> past; /* 1.0.15: hits of this lap that have been played already, though they stand after the playhead now (regroove) */
    std::array<Voice, kVoices> voices; HitPool hits; std::array<PadChain, kPads> chain, chain2; std::array<bool, kPads> twin{}; // chain2: the right side of a pad with a wide cymbal on it
    // 1.0.15: a setting that jumps under a ringing sound (a typed value, a step of automation, Solo, another kit or FX state) was a step in the
    // wave, a click 8 to 25 dB under the sound. Now the pad plays with its old and its new settings for 5 ms, and one fades into the other; so
    // does the master section. A hit takes the settings as they are from its first sample, and while nothing changes not a sample is different.
    struct Heard { PadFx fx; float level, left, right, room; int pair; }; // a pad's settings, and what they come to
    struct Way { Heard now, was; PadChain chain[2]; int left = -1; bool old = false; float db = 0, gain = 1, pan = -1, toLeft = 1, toRight = 0; }; std::array<Way, kPads> way; // left: samples still to go, -1 where a hit takes what is there. old: what rings on the pad is the last kit's, see bringIn
    struct Bus { float m[kNumMaster], own[kAggroSteps], aggro, trim; int room, state; bool even; } bus{}; bool still = true, parting = false; // what the reverb, the echo and the master section read from the kit. still: nothing has sounded since the last silence. parting: the last kit rings, and no hit of the new one yet
    static Bus busOf(const Kit& k) { Bus b; b.state = k.fxIndex(); std::copy(std::begin(k.master), std::end(k.master), b.m); std::copy(std::begin(k.aggroTrim[b.state]), std::end(k.aggroTrim[b.state]), b.own); b.aggro = k.aggro; b.trim = k.fxs[b.state].trim; b.room = k.room; b.even = k.even; return b; }
    static void cross(float* was, float* now, int n, int left, int over) { for (int s = 0; s < n; ++s) { const float w = std::max(0.f, (float)(left - s - 1) / over); was[s] *= w; now[s] *= 1 - w; } }
    Desk desk{}, deskWas{}; Strip strip, stripWas; int deskLeft = -1; float roomLevel = 0, echoLevel = 0; int stateIn = kFxStates; bool roomEnds = false, echoEnds = false; // the FX state of the last block (kFxStates: a kit from before 1.0.15), and what the switch to this one ends
    std::unique_ptr<engine::Effects> verb; std::unique_ptr<engine::Patch> reverbPatch; Room room; OnDemand<Hall> hall; int roomIn = 1; Echo echo; bool echoOff = false; Limiter lim;
    int verbQuiet = 0, quiet = 0; bool asleep = false; float last[kOutputs * 2] = {}, rest[kOutputs * 2] = {}; // the last sample of each output, and what is left of the one that a flush cut
    static constexpr int kLate = 512; float late[(kOutputs - 1) * 2][kLate] = {}; int lw = 0;
};

// What a project keeps: the kit, then the groove and whether it goes with the song. Older projects end after the kit.
inline std::vector<uint8_t> saveState(Drums& d) {
    auto k = std::make_unique<Kit>(); int32_t tail[3] = {0x31565247, -1, 1}; // "GRV1"
    struct { int32_t tag, speed; float swing, feel; } gs{0x31435247}; struct { int32_t tag; Flair f; } fl{0x31524C46}; int32_t pl[4] = {0x31434C50, 0, 0x31444E45, 0}; // "GRC1", 1.0.4, "FLR1", 1.0.5, "PLC1", 1.0.14 (1.1.0: + 2 for `leans`, 1.1.0: + 4 for a multitrack kit, any number but 0 is yes to the versions before), and "END1", 1.0.15
    { std::lock_guard<std::mutex> g(d.edit); *k = d.kit; tail[1] = d.groove.number; tail[2] = d.follow.load(); gs.speed = d.gSpeed; gs.swing = d.gSwing; gs.feel = d.gFeel; fl.f = d.flair; pl[1] = d.places + 2 * d.leans + 4 * d.kit.multi; pl[3] = d.ends; }
    auto o = saveKit(*k); const auto* b = (const uint8_t*)tail; o.insert(o.end(), b, b + sizeof tail);
    const struct { int32_t tag = 0x31524741; float aggro; } ag{0x31524741, k->aggro}; b = (const uint8_t*)&ag; o.insert(o.end(), b, b + sizeof ag); // "AGR1", 1.0.1
    b = (const uint8_t*)&gs; o.insert(o.end(), b, b + sizeof gs); b = (const uint8_t*)&fl; o.insert(o.end(), b, b + sizeof fl);
    putRest(o, *k); // "FXS1" (1.0.8), "TCH1" (1.0.11), "TUN1" and "AGT1" (1.0.13)
    b = (const uint8_t*)pl; o.insert(o.end(), b, b + sizeof pl); putKey(o, *k); /* "KEY1", 1.1.0 */ return o;
}
inline bool loadState(Drums& d, const uint8_t* data, size_t size) {
    auto k = std::make_unique<Kit>(); size_t used = 0; if (!loadKit(*k, data, size, &used)) return false;
    int32_t tail[3] = {0, -1, 1}; if (size - used >= sizeof tail) { std::memcpy(tail, data + used, sizeof tail); if (tail[0] != 0x31565247) { tail[1] = -1; tail[2] = 1; } }
    if (size - used >= sizeof tail + 8) { int32_t tag; float a; std::memcpy(&tag, data + used + sizeof tail, 4); std::memcpy(&a, data + used + sizeof tail + 4, 4); if (tag == 0x31524741 && a >= 0 && a <= 1) k->aggro = a; }
    struct { int32_t tag, speed; float swing, feel; } gs{0, 1, kAsWritten, kAsWritten}; // older projects: every groove as written
    if (size - used >= sizeof tail + 8 + sizeof gs) { std::memcpy(&gs, data + used + sizeof tail + 8, sizeof gs); if (gs.tag != 0x31435247 || gs.speed < 0 || gs.speed > 2 || !(gs.swing >= 0) || !(gs.feel >= 0)) gs = {0, 1, kAsWritten, kAsWritten}; }
    struct { int32_t tag; Flair f; } fl{}; if (size - used >= sizeof tail + 8 + sizeof gs + sizeof fl) { std::memcpy(&fl, data + used + sizeof tail + 8 + sizeof gs, sizeof fl); if (fl.tag != 0x31524C46 || !flairOk(fl.f)) fl.f = Flair(); } // older projects: no flair
    { const size_t at = used + sizeof tail + 8 + sizeof gs + sizeof fl; if (size >= at) getRest(*k, data + at, size - at); } // 1.0.8; older projects: their effects as saved are Mix. 1.0.11: then the Touch knobs, 1.0.13: then the tuning knobs
    int32_t pl[4] = {}; { const size_t at = used + sizeof tail + 8 + sizeof gs + sizeof fl + kRestChunks; if (size > at) std::memcpy(pl, data + at, std::min(size - at, sizeof pl) & ~(size_t)7); if (size > at + sizeof pl) getKey(*k, data + at + sizeof pl, size - at - sizeof pl); } // 1.0.14; older projects: every hit on its pad's own place. 1.0.15; older projects: a note's end ends every hit of its pad
    { std::lock_guard<std::mutex> g(d.edit); d.bringIn(*k); d.kit.came = ++d.arrived; d.places = pl[0] == 0x31434C50 && pl[1] & 3; d.kit.multi = pl[0] == 0x31434C50 && pl[1] & 4; d.leans = d.places && pl[1] & 2; d.ends = pl[2] == 0x31444E45 && pl[3]; d.flair = fl.f; d.dealt = fl.f.on ? fl.f.on : kFlairNow; d.gSpeed = gs.speed; d.gSwing = gs.swing; d.gFeel = gs.feel; d.setGroove(tail[1]); d.follow = tail[2] != 0; d.grooveOn = false; }
    d.makeReady(); ++d.revision; return true;
}

// One pad, played once and rendered until it has faded, as the kit plays it (its effects, sends and the master chain).
// Interleaved stereo. For the window's picture and for dragging a hit out as a WAV. bpm: the song's tempo, by which the echo goes
// (1.0.15; up to then every file had its repeats at 120).
inline std::vector<float> renderPad(const Kit& kit, int padIndex, float velocity, int rate, float maxSeconds = 0, double bpm = 120) { // maxSeconds 0: up to 12 s, a cinematic hit up to 40 (1.1.0: some ring for 20, and their hall after that)
    if (maxSeconds <= 0) { maxSeconds = 12; for (const Sound& s : kit.pad[padIndex].layer) if (s.on > .5f && (int)std::lround(s.model) == Hit) maxSeconds = 40; }
    auto d = std::make_unique<Drums>(); d->setSampleRate(rate); d->setTempo(bpm);
    { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->kit.pad[padIndex].fx.mute = 0; for (auto& p : d->kit.pad) p.fx.solo = 0; d->kit.pad[padIndex].fx.output = 0; }
    d->makeReady(); // 1.1.0: a kit that plays in the hall has its files in the hall, too
    d->tap(padIndex, velocity);
    std::vector<float> out; float L[256], R[256]; float* o[2] = {L, R}; int quiet = 0; const int most = (int)(maxSeconds * rate);
    while ((int)out.size() / 2 < most && (quiet < rate / 4 || d->echoing() || d->swelling())) {
        d->render(o, 1, 256); float pk = 0;
        for (int i = 0; i < 256; ++i) { out.push_back(L[i]); out.push_back(R[i]); pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); }
        quiet = pk < 2e-4f ? quiet + 256 : 0;
    }
    { const size_t cut = std::min(out.size(), (size_t)d->latency() * 2); out.erase(out.begin(), out.begin() + cut); } // 1.0.4: a WAV starts on its hit, not on the limiter's 1.5 ms
    out.resize(out.size() - (size_t)std::min(quiet, (int)out.size() / 2) * 2 + std::min((size_t)quiet * 2, (size_t)512)); // drop the silence at the end
    const int fade = std::min(128, (int)out.size() / 2); for (int i = 0; i < fade; ++i) { const float g = (float)i / fade; out[out.size() - 2 - 2 * i] *= g; out[out.size() - 1 - 2 * i] *= g; }
    return out;
}

// Which layer a pad's note is that of; -1: it has none. An acoustic kick's head and its boom are a tone apart, and the boom is the note one
// hears (1.0.15; up to then the first layer's was named): the layer whose note rings loudest once the strike is over, from 40 ms on, in the
// pad's own sound as renderPad gives it.
inline int noteLayer(const Kit& kit, int padIndex, const std::vector<float>& sound, int rate) {
    int best = -1; double most = 0; const int from = rate / 25, n = std::min(rate / 4, (int)sound.size() / 2 - from);
    for (int l = 0; l < kLayers; ++l) {
        const float note = layerNote(kit, kit.pad[padIndex], kit.pad[padIndex].layer[l]); if (note < 0) continue;
        double re = 0, im = 0, x = 1, y = 0; const double w = 6.283185307179586 * 440 * std::exp2((note - 69) / 12) / rate, c = std::cos(w), s = std::sin(w);
        for (int i = 0; i < n; ++i) { const double v = (sound[2 * (from + i)] + sound[2 * (from + i) + 1]) * (1 - std::cos(6.283185307179586 * (i + .5) / n)); re += v * x; im += v * y; const double t = x * c - y * s; y = x * s + y * c; x = t; }
        if (const double loud = re * re + im * im; best < 0 || loud > most * 1.1) { best = l; most = loud; } // as good as the same: the first
    }
    return best;
}
} // namespace nb
