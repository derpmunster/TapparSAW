// The acoustic guitar's body (1.12, dev/GUITAR.md). Per voice, the body as a filter on the string's partials (the air in the box
// near 100 Hz, the top near 200 Hz, the wood's resonances up to 3.5 kHz, a low cut where the box stops radiating, the top radiating
// the higher partials better) and the knock of the pick on the top. Once per synth, after the voices, the chamber itself
// (`GuitarChamber`): the air inside the box as a small dense reverb of eight short paths, as long as the box is wide and deep,
// ringing a fifth of a second in a big steel body, a tenth in a ukulele, duller in the nylon and the jazz box, bright and short in
// the banjo's pot; Body sets how much of it is heard. Not a generic reverb: a solid-body electric gets none.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include "GuitarString.h"

namespace engine {

struct GuitarBody {
    // What the body does to a partial at f Hz; `amount` is the Body knob doubled (1 = the measured body, 0 = flat, 2 = twice the lifts and dips in dB).
    static float shape(const GuitarKind::Kind& K, float f, float amount) {
        float g = 1;
        for (const auto& b : K.body) { if (b[0] <= 0) break; const float r = f / b[0] - b[0] / f; g *= std::exp2(amount * b[2] / 6.02f / (1 + b[1] * b[1] * r * r)); }
        const float h = (f / K.hpHz) * (f / K.hpHz), rd = (f / K.radHz) * (f / K.radHz);
        return g * h / (1 + h) * std::pow(rd / (1 + rd), .18f); // the box radiates little below hpHz, and the top gives the higher partials out better
    }
    // The pick or the finger meets the string and the top takes the blow: the body's resonances ring briefly, louder when the strings give little (muted, dead).
    static void knock(Modes& md, const GuitarKind::Kind& K, float hz, float thump, Rng& rng) {
        for (const auto& b : K.body) { if (b[0] <= 0 || b[2] <= 0) continue; const float fall = 3.14159265f * b[0] / (K.blow[2] > 0 ? K.blow[2] : b[1] / 1.5f); md.add(b[0] / hz, thump * b[2] * (rng.bi() < 0 ? -1 : 1), fall, fall); } // the wood rings on for a tenth of a second (1.16, as recorded)
    }
};

// The box and the other strings, run once per synth (Synth::block), as the piano has its case. It costs nothing without a guitar.
// Round 5 (the owner heard "a dry synth without any resonance"): the strings not played ring along with what is played
// (sympathetic resonance: every open string's first partials, driven through the bridge, fading as that string does, damped by
// Mute as the hand would), an acoustic's main body modes ring on after the stroke (the air and the top, longer than the per-voice
// filter alone gives), and the chamber rings louder and a little longer. Measured against recordings (dev/bench/guitar_cmp.py,
// the energy between the partials from .15 to .8 s): real guitars keep -25 to -35 dB there, the model had -40 to -55.
struct GuitarChamber {
    static constexpr int kLines = 8; int len = 512; std::vector<float> line = std::vector<float>(kLines * 512, 0.f); int pos = 0; float lp[kLines] = {}, mid = 0, under = 0; bool busy = false, wasEven = true; int was = -1; double wasSr = 0;
    static constexpr int kStrParts = 7, kModeAt = 44, kRes = kModeAt + 8; // six strings' partials, then the body's modes, in fours
    float zr[kRes] = {}, zi[kRes] = {}, cr[kRes] = {}, ci[kRes] = {}, drive[kRes] = {}, side[kRes] = {}; int nStr = 0, nBody = 0; float envFast = 0, envSlow = 0, shake = 0; uint32_t dice = 1;
#ifdef TAPPARSAW_BENCH
    float kSymp = std::getenv("GSYMP") ? (float)std::atof(std::getenv("GSYMP")) : 7e-4f, kModes = std::getenv("GMODES") ? (float)std::atof(std::getenv("GMODES")) : 4e-4f, kShake = std::getenv("GSHAKE") ? (float)std::atof(std::getenv("GSHAKE")) : 25;
#else
    static constexpr float kShake = 25;
    static constexpr float kSymp = 7e-4f, kModes = 4e-4f; // a stroke's kick into the other strings and into the body's modes (an impulse: not scaled by the decay)
#endif
    void prepare(double sr) { int n = 512; while (n < .0061 * sr) n *= 2; if (n != len) { len = n; line.assign(kLines * n, 0.f); pos = 0; } } // the longest path is 6 ms: until 1.16 it was cut at 512 samples, which made a steel guitar at 192 kHz hollow and 6 dB quieter
    void clear() { std::fill(line.begin(), line.end(), 0.f); std::fill(lp, lp + kLines, 0.f); std::fill(zr, zr + kRes, 0.f); std::fill(zi, zi + kRes, 0.f); mid = under = envFast = envSlow = shake = 0; busy = false; }
    void setup(const GuitarKind::Kind& K, int model, double sr, bool even) { // a resonance adds up sample by sample, so at 96 kHz it gets twice the kicks of 48: `even` weighs them (1.17), projects from before keep it as it was
        const float each = even ? 48000 / (float)sr : 1; nStr = nBody = 0; for (float* a : {cr, ci, drive, side}) std::fill(a, a + kRes, 0.f); const bool acoustic = K.electric == 0 || K.electric == 3;
        for (int s = 0; s < K.strings; ++s) { const float hz = 440 * std::exp2((K.open[s] - 69) / 12), B = K.stiff[s], tau = K.loss > 0 ? 1.2f : byKey(K.open[s], K.tau, K.per) * (K.electric ? .6f : 1.2f); // open: it rings a little longer than a fretted note; on an electric, the jazz box too, the hand and the bridge still it sooner
            for (int p = 1; p <= kStrParts; ++p) { const float f = hz * p * std::sqrt((1 + B * p * p) / (1 + B)); if (f > .45f * sr) break;
                const float rate = 6.9f / tau * (1 + (f / K.fd) * (f / K.fd)), r = std::exp(-rate / (float)sr), w = 6.2832f * f / (float)sr;
                const int i = nStr++; cr[i] = r * std::cos(w); ci[i] = r * std::sin(w);
                const float couple = acoustic ? std::min(GuitarBody::shape(K, f, 1), 1.4f) : .7f; // the bridge passes what the body passes (capped: the air resonance must not boom); a solid body a little of everything
                drive[i] = each * kSymp * couple / std::sqrt((float)p); side[i] = (s - (K.strings - 1) * .5f) / (K.strings - 1) * .6f; } } // the low strings a little left, the high ones right
        if (acoustic) for (int b = 0; b < 6 && nBody < 6; ++b) { const float f = K.body[b][0], q = K.body[b][1], dB = K.body[b][2]; if (f <= 0 || dB <= 0 || f > .45f * sr) continue;
            const float r = std::exp(-3.14159f * f / (3 * q) / (float)sr), w = 6.2832f * f / (float)sr; const int i = kModeAt + nBody++; // the mode rings three times longer than its width in the per-voice filter says: wood, not an equalizer
            cr[i] = r * std::cos(w); ci[i] = r * std::sin(w); drive[i] = each * kModes * (std::exp2(dB / 6.02f) - 1); side[i] = 0; }
        std::fill(zr, zr + kRes, 0.f); std::fill(zi, zi + kRes, 0.f);
    }
    static constexpr int kSome = 64; // samples at a time
    // `count` resonances from `at` on, each turning and fading, kicked by x; their sum on the left and on the right. Eight go side by side, since each sample waits for the one before.
    void ring(int at, int count, const float* x, float still, float* L, float* R, int n) {
        for (int i = 0; i < n; i += 4) { F4(0.f).store(L + i); F4(0.f).store(R + i); } const F4 keep(still);
        struct Four { F4 a, b; const F4 c, s, k; F4 next(F4 x, F4 keep) { const F4 a2 = (a * c - b * s) * keep + k * x; b = (a * s + b * c) * keep; a = a2; return b; } };
        auto four = [&](int j) { return Four{F4::load(zr + j), F4::load(zi + j), F4::load(cr + j), F4::load(ci + j), F4::load(drive + j)}; };
        for (int j = at; j < at + count; j += 8) {
            const bool both = j + 4 < at + count; Four p = four(j), q = both ? four(j + 4) : p;
            for (int i = 0; i < n; i += 4) { // four samples of eight resonances, turned round into eight rows of four samples, which are added up one after the other
                F4 y[8] = {}; const int m = std::min(4, n - i); for (int k = 0; k < m; ++k) { const F4 in(x[i + k]); y[k] = p.next(in, keep); if (both) y[4 + k] = q.next(in, keep); }
                F4 l = F4::load(L + i), r = F4::load(R + i); turn4(y[0], y[1], y[2], y[3]); if (both) turn4(y[4], y[5], y[6], y[7]);
                for (int k = 0; k < (both ? 8 : 4); ++k) { l = l + y[k] * F4(1 - side[j + k]); r = r + y[k] * F4(1 + side[j + k]); } l.store(L + i); r.store(R + i);
            }
            p.a.store(zr + j); p.b.store(zi + j); if (both) { q.a.store(zr + j + 4); q.b.store(zi + j + 4); }
        }
    }
    void process(float* L, float* R, int n, int model, float body, float mute, double sr, FretHand* hand = nullptr, bool low = false, bool even = true) {
        const bool guitar = familyOf(model) == FamGuitar; if (!guitar || model == MBass) { if (hand && guitar) hand->holding = false; if (busy) { std::fill(line.begin(), line.end(), 0.f); std::fill(lp, lp + kLines, 0.f); mid = under = 0; std::fill(zr, zr + kRes, 0.f); std::fill(zi, zi + kRes, 0.f); busy = false; } return; }
        const GuitarKind::Kind& K = GuitarKind::kind(model, low); const bool acoustic = K.electric == 0 || K.electric == 3; const int is = model + (low ? (int)kNumInstruments : 0); // a bass has strings of its own
        if (is != was || sr != wasSr || even != wasEven) { std::fill(line.begin(), line.end(), 0.f); setup(K, model, sr, even); was = is; wasSr = sr; wasEven = even; }
        // the other strings: open and ringing to the left of Mute, as they are at .3, stilled by the palm from there on
        // 1.16: on a bass and on every electric the hands lie on the strings that are not played, on a bass always and on an electric as soon as nothing is held: until then a bass
        // kept six guitar strings ringing for up to two seconds after every note, which sounded like reverb. An acoustic's ring along as long as a chord is held and fade with it in
        // a third of a second; to the left of Mute's .3 the hand comes down later and later, and at 0 they ring out for five seconds.
        const bool solid = K.loss > 0, bass = low || K.electric == 4; const float open = bass ? 0.f : mute < .3f ? 1 + .6f * (.3f - mute) / .3f : std::max(0.f, 1 - (mute - .3f) / .3f), symp = .22f * open * (acoustic ? .6f + .8f * body : solid ? .2f : .6f) /* 1.16: 50 dB under the note on three recorded electrics, not 40 */, modes = acoustic ? .5f + body : 0;
        // 1.14: a solid electric's other strings ring from the hands more than from the note: every pick and every landing or lifting finger shakes them
        // (in a real player's raw signal the open A, G and B sit 35 to 45 dB under the note), and when nothing is held a hand lies on all of them, so
        // that behind an amp a rest is a rest
        float jolt = 0; bool held = true; if (hand) { jolt = solid ? hand->jolt.load() : 0.f; held = hand->holding; hand->jolt = 0; hand->holding = false; } if (jolt > 0) shake = std::max(shake, jolt);
        const float lift = K.electric ? .03f : .07f * std::exp2(4 * std::max(0.f, .3f - mute) / .3f), still = !held ? std::exp(-1 / (lift * (float)sr)) : 1.f, shakeFall = std::exp(-1 / (.012f * (float)sr)), hiss = even ? std::sqrt((float)sr / 48000) : 1.f; // the hand comes down: 40 dB in a seventh of a second on an electric, a third on an acoustic
        // what kicks them is the stroke, not the held tone: the drive follows the signal only while it rises (a fast envelope over a slow one), with a
        // little of the steady tone left in, so a partial that lands on another string's pumps it a bit, as it does, without running away
        const float fa = 1 - std::exp(-1 / (.001f * (float)sr)), fr = 1 - std::exp(-1 / (.008f * (float)sr)), sl = 1 - std::exp(-1 / (.06f * (float)sr));
        if (symp > 0 || modes > 0) for (int from = 0; from < n; from += kSome) {
            const int m = std::min(kSome, n - from); float *l = L + from, *r = R + from; alignas(16) float kicks[kSome] = {}, oL[kSome], oR[kSome];
            for (int i = 0; i < m; ++i) { const float x = .5f * (l[i] + r[i]), ax = std::fabs(x);
                envFast += (ax - envFast) * (ax > envFast ? fa : fr); envSlow += (envFast - envSlow) * sl; const float kick = std::min(1.f, .05f + 3 * std::max(0.f, envFast - envSlow) / (envFast + 1e-5f)); kicks[i] = x * (solid ? .1f * kick : kick);
                if (shake > 1e-3f) { dice = dice * 1664525u + 1013904223u; kicks[i] += kShake * hiss * shake * envFast * ((int32_t)dice * 4.6566e-10f); shake *= shakeFall; } }
            ring(0, nStr, kicks, still, oL, oR, m); for (int i = 0; i < m; ++i) { l[i] += symp * oL[i]; r[i] += symp * oR[i]; }
            if (nBody) { ring(kModeAt, nBody, kicks, 1, oL, oR, m); for (int i = 0; i < m; ++i) { l[i] += modes * oL[i]; r[i] += modes * oL[i]; } }
        }
        if (!acoustic) { busy = true; return; }
        const int k = GuitarKind::kindOf(model); // size (of a dreadnought), ring in s, where it dulls, how full below 400 Hz, and how much at Body 1
        static const float size[GuitarKind::kKinds] = {1.f, 1.05f, .8f, 1.05f, 1, 1, 1.1f, .5f, .55f, .6f}, rt[GuitarKind::kKinds] = {.35f, .33f, .25f, .33f, 0, 0, .3f, .13f, .14f, .1f},
            damp[GuitarKind::kKinds] = {3000, 3500, 4000, 3500, 1, 1, 2500, 5000, 6000, 7000}, full[GuitarKind::kKinds] = {.3f, .35f, .2f, .35f, 0, 0, .3f, .1f, .1f, 0}, most[GuitarKind::kKinds] = {.7f, .75f, .6f, .75f, 0, 0, .4f, .5f, .5f, .5f};
        static const float ms[kLines] = {1.13f, 1.61f, 2.27f, 2.93f, 3.47f, 4.19f, 4.73f, 5.39f}; int d[kLines]; float g[kLines];
        for (int j = 0; j < kLines; ++j) { d[j] = std::clamp((int)(ms[j] * size[k] * .001 * sr), 4, (even ? len : 512) - 1); g[j] = std::pow(10.f, -3 * d[j] / (float)sr / rt[k]); }
        const float a = 1 - std::exp(-6.2832f * damp[k] / (float)sr), wet = (GuitarKind::kind(model).electric ? .5f : .3f + 1.4f * body) * most[k], bm = 1 - std::exp(-6.2832f * 400 / (float)sr), sm = 1 - std::exp(-6.2832f * 1500 / (float)sr), box = full[k];
        for (int i = 0; i < n; ++i) {
            float y[kLines], h = 0; for (int j = 0; j < kLines; ++j) { const float v = line[j * len + ((pos - d[j]) & (len - 1))]; lp[j] += (v - lp[j]) * a; y[j] = lp[j] * g[j]; h += y[j]; }
            h *= .25f; const float in = .5f * (L[i] + R[i]); // Householder feedback: every path hears every other, which keeps the energy and spreads it
            for (int j = 0; j < kLines; ++j) line[j * len + pos] = y[j] - h + (j & 1 ? -in : in);
            float both = .175f * (y[0] + y[1] - y[2] - y[3] + y[4] + y[5] - y[6] - y[7]); mid += (both - mid) * bm; both += box * mid; // the box: fuller below 400 Hz
            // 1.16: two microphones in front of one guitar hear nearly the same in the low end, and neither is louder for long. Until 1.15 the four paths with a plus went left and the four with a
            // minus right, so what the string's own sound gained on one side it lost on the other: single notes leaned to the right, a steel guitar's A by 14 dB (recorded: .5 dB from note to note, 2 at most).
            // Now the difference has as many of either sign and none of the low end. What both sides share is as it was: in mono nothing changed.
            const float apart = .2f * (y[0] - y[1] - y[2] + y[3] - y[4] + y[5] + y[6] - y[7]); under += (apart - under) * sm; const float side = apart - under;
            L[i] += wet * (both + side); R[i] += wet * (both - side); pos = (pos + 1) & (len - 1);
        }
        busy = true;
    }
};

} // namespace engine
