// 1.1.0 (Eetu: "Add cinematic hits to NiilBongo"): a whole hit in one voice, made of up to sixteen players, a sub, a tail and the first
// echoes of a hall, that all meet on one small mixing desk of its own. That desk is why it is one voice and not four layers: most of what
// makes a trailer hit big is how its parts are pressed together, and layers only meet after that.
//
// What sounds (the recipes are in Hits.h):
//   tones    skins, plates and bells: banks of decaying tones, struck a few ms apart, each from its own place. Right after the strike a tone
//            can melt: its pitch and strength begin to wander until it is a narrow band of noise. No note rings on in an atonal hit (Eetu:
//            "more noise like character"), and still its weight stays the same at every strike
//   strokes  short bursts of noise: sticks, skins, what shakes along
//   booms    the sub, tones that fall in pitch. They go past the desk, so nothing presses or distorts them
//   saws     a growl on the first boom's pitch
//   horn     up to sixteen saws, or sines that bend each other, through one filter that opens and shuts, a mouth, and a loudspeaker that can be torn
//   cymbals  up to two banks of Bronze.h
//   tail     every 21 ms the hit listens to itself, and what it hears goes on sounding as noise of the same colour, every note at its own
//            rate of fall. Behind it stands a wall of plain noise
//   stage    two dozen first echoes of the strike
//   desk     a compressor that lets the strike through, then a soft clip, both without the lows; on top of them, where the body can't
//            swallow them, the crack and the smack of the strike
// Inside it always runs at 44.1 or 48 kHz: at 96 or 192 it would cost two or four times as much and sound the same.
#pragma once
#include <cstring>
#include <memory>
#include "../../engine/Simd.h"
#include "Bronze.h"

namespace nb {

using engine::F4;

#if defined(__aarch64__) || defined(_M_ARM64)
inline F4 root4(F4 a) { return vsqrtq_f32(a.v); }
inline F4 sums4(F4 a, F4 b, F4 c, F4 d) { return vpaddq_f32(vpaddq_f32(a.v, b.v), vpaddq_f32(c.v, d.v)); } // the sum of each
inline void parts4(F4 x, F4& e, F4& m) { const int32x4_t b = vreinterpretq_s32_f32(x.v); e = vcvtq_f32_s32(vsubq_s32(vshrq_n_s32(b, 23), vdupq_n_s32(127))); m = vreinterpretq_f32_s32(vorrq_s32(vandq_s32(b, vdupq_n_s32(0x7FFFFF)), vdupq_n_s32(0x3F800000))); }
inline F4 scale4(F4 m, F4 e) { return vreinterpretq_f32_s32(vaddq_s32(vreinterpretq_s32_f32(m.v), vshlq_n_s32(vcvtnq_s32_f32(e.v), 23))); }
inline F4 whole4(F4 a) { return vrndnq_f32(a.v); }
inline F4 lane0(F4 a) { return vdupq_laneq_f32(a.v, 0); }
inline F4 lane1(F4 a) { return vdupq_laneq_f32(a.v, 1); }
inline void turn4(F4& a, F4& b, F4& c, F4& d) { const float32x4x2_t p = vtrnq_f32(a.v, b.v), q = vtrnq_f32(c.v, d.v); a = vcombine_f32(vget_low_f32(p.val[0]), vget_low_f32(q.val[0])); b = vcombine_f32(vget_low_f32(p.val[1]), vget_low_f32(q.val[1])); c = vcombine_f32(vget_high_f32(p.val[0]), vget_high_f32(q.val[0])); d = vcombine_f32(vget_high_f32(p.val[1]), vget_high_f32(q.val[1])); }
#else
inline F4 root4(F4 a) { return _mm_sqrt_ps(a.v); }
inline F4 sums4(F4 a, F4 b, F4 c, F4 d) { const __m128 p = _mm_add_ps(_mm_unpacklo_ps(a.v, b.v), _mm_unpackhi_ps(a.v, b.v)), q = _mm_add_ps(_mm_unpacklo_ps(c.v, d.v), _mm_unpackhi_ps(c.v, d.v)); return _mm_add_ps(_mm_movelh_ps(p, q), _mm_movehl_ps(q, p)); }
inline void parts4(F4 x, F4& e, F4& m) { const __m128i b = _mm_castps_si128(x.v); e = _mm_cvtepi32_ps(_mm_sub_epi32(_mm_srli_epi32(b, 23), _mm_set1_epi32(127))); m = _mm_castsi128_ps(_mm_or_si128(_mm_and_si128(b, _mm_set1_epi32(0x7FFFFF)), _mm_set1_epi32(0x3F800000))); }
inline F4 scale4(F4 m, F4 e) { return _mm_castsi128_ps(_mm_add_epi32(_mm_castps_si128(m.v), _mm_slli_epi32(_mm_cvtps_epi32(e.v), 23))); }
inline F4 whole4(F4 a) { return _mm_cvtepi32_ps(_mm_cvtps_epi32(a.v)); }
inline F4 lane0(F4 a) { return _mm_shuffle_ps(a.v, a.v, 0); }
inline F4 lane1(F4 a) { return _mm_shuffle_ps(a.v, a.v, 0x55); }
inline void turn4(F4& a, F4& b, F4& c, F4& d) { _MM_TRANSPOSE4_PS(a.v, b.v, c.v, d.v); }
#endif
inline F4 log4(F4 x) { F4 e(0.f), m(1.f); parts4(x, e, m); const F4 u = m - F4(1.f); // the natural logarithm of numbers over 0, to a few thousandths
    return F4(.693147f) * e + u * (F4(.999902f) + u * (F4(-.497873f) + u * (F4(.317652f) + u * (F4(-.193768f) + u * (F4(.085569f) + u * F4(-.018336f)))))); }
inline F4 exp4(F4 x) { const F4 y = max4(x * F4(1.442695f), F4(-120.f)), e = whole4(y), u = (y - e) * F4(.693147f); return scale4(F4(1.f) + u * (F4(1.f) + u * (F4(.5f) + u * (F4(.166667f) + u * F4(.041667f)))), e); }
inline F4 hold4(F4 x, F4 lo, F4 hi) { return min4(max4(x, lo), hi); }
inline F4 tanh4(F4 a) { const F4 x = hold4(a, F4(-4.9f), F4(4.9f)), q = x * x; return x * (F4(135135.f) + q * (F4(17325.f) + q * (F4(378.f) + q))) / (F4(135135.f) + q * (F4(62370.f) + q * (F4(3150.f) + q * F4(28.f)))); }

struct Fast2 { // a filter with two memories, worked out four samples at a time: each of them follows straight from the memories and the four that came in, so none has to wait for the one before
    void learn(Svf f, bool high) { take([&](float x, float& a, float& b) { f.z1 = a; f.z2 = b; const float y = high ? f.high(x) : f.low(x); a = f.z1; b = f.z2; return y; }); }
    void dark(float k) { take([&](float x, float& a, float& b) { a += k * (x - a); b += k * (a - b); return .5f * (a + b); }); } // two gentle ones, half after the first and half after the second
    void clear() { z = F4(0.f); }
    void run(float* v, int n) {
        const F4 a(of[0]), b(of[1]), c(of[2]), d(of[3]), e(of[4]), f(of[5]), A(to[0]), B(to[1]), C(to[2]), D(to[3]), E(to[4]), G(to[5]);
        for (int i = 0; i < n; i += 4) { const F4 x0(v[i]), x1(v[i + 1]), x2(v[i + 2]), x3(v[i + 3]), z1 = lane0(z), z2 = lane1(z); (((c * x0 + d * x1) + (e * x2 + f * x3)) + (a * z1 + b * z2)).store(v + i); z = ((C * x0 + D * x1) + (E * x2 + G * x3)) + (A * z1 + B * z2); }
    }
private:
    template <class One> void take(One&& one) { for (int k = 0; k < 6; ++k) { float a = k == 0, b = k == 1; alignas(16) float y[4]; for (int i = 0; i < 4; ++i) y[i] = one(k == 2 + i ? 1.f : 0.f, a, b); of[k] = F4::load(y); to[k] = engine::pair4(a, b); } }
    F4 of[6] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f)}, to[6] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f), F4(0.f)}, z{0.f};
};

class HitSound {
public:
    static constexpr int kStep = 32, kFrame = 2048, kHop = kFrame / 2;
    struct Tone { float hz, amp, t60, ph; };
    struct Desk { float press = 5, hot = 4, ratio = 3, attack = 25, release = 120, split = 95, wide = 0, low = 22, fin = 0, punch = 0, punchMs = 35, dark = 0; }; // dB, dB, -, ms, ms, Hz, dB, Hz, dB, dB, ms, Hz
    struct Level { float top = 0, into = 1, over = 1, out = 1; }; // what the desk is set to: the loudest the press will hear (dB), the gain that brings the pressed sound's peak to 1, the peak with the strike on top, and the gain at the end
    struct Heard { float top = 1e-12f, peak = 1e-9f, over = 1e-9f, out = 1e-9f, body = 1e-9f; Fast2 mid; }; Heard* heard = nullptr; // for dev/hitlevels.cpp: what the desk met. body: the end without the booms

    void prepare(float rate) {
        times = rate > 100000 ? 4 : rate > 50000 ? 2 : 1; sr = rate / times; fft = &Fft::of(kFrame); noise = noiseTable();
        four.resize(kFours); for (auto* v : {&fall1, &fall2, &share, &level1, &level2, &cut, &apart, &power, &e2, &p[0], &p[1], &p[2], &p[3]}) v->assign(kHop + 4, 0.f); upTo.assign(kHop + 1, 0.); for (auto* v : {&re, &im, &heardLately, &tail[0], &tail[1]}) v->assign(kFrame, 0.f);
        arch.resize(kFrame); for (int i = 0; i < kFrame; ++i) arch[i] = std::sin(3.14159265f * (i + .5f) / kFrame); line.assign(kReach + kFrame, 0.f);
        for (auto& b : cymbal) b.prepare(sr);
        auto kaiser = [](float x) { float sum = 1, term = 1; for (int i = 1; i < 20; ++i) { term *= (6.6f * .5f / i) * (6.6f * .5f / i) * std::max(0.f, 1 - x * x); sum += term; } return sum; }; // the curve through every fourth sample: its images lie 70 dB down, those of the lowest notes much further
        for (int j = 0; j < 4; ++j) { float sum = 0; for (int k = 0; k < 8; ++k) { const float x = 4 * (3 - k) + j, y = x == 0 ? 1.f : std::sin(.785398f * x) / (.785398f * x); fill[k][j] = std::fabs(x) < 16 ? y * kaiser(x / 16) : 0; sum += fill[k][j]; } for (auto& f : fill) f[j] /= sum; }
    }
    // ---- a strike: begin(), the parts, then strike()
    void begin(uint32_t fixed, Rng& each) {
        own.s = fixed * 2654435761u | 1; for (int i = 0; i < 8; ++i) own.next(); luck = &each; wander = each.s;
        melt = {}; fours = melts = laneCount = boomCount = sawCount = tapCount = cymbals = crowded = reeds = winds = 0; due = 0; now = 0; pos = kStep; hopAt = 0; frames = 0; lowEdge = 0; zones = 0; ownOn = false; listening = true;
        for (auto& e : ear) for (auto& s : e) std::fill(s, s + kStep + kEars, 0.f); std::fill(line.begin(), line.end(), 0.f); lineAt = kReach; std::fill(heardLately.begin(), heardLately.end(), 0.f);
        for (auto& t : tail) std::fill(t.begin(), t.end(), 0.f); std::fill(level1.begin(), level1.end(), 0.f); std::fill(level2.begin(), level2.end(), 0.f);
        for (int i = 0; i < kTaps; ++i) tap[i] = kReach - kStep, tapK[i] = tapL[i] = tapR[i] = tapZ[i] = 0;
        gapBy = 0; press = 0; gain = 1; lastL = lastR = 0; lastS[0] = lastS[1] = 1; finL = finR = 0; finS[0] = finS[1] = 1; up[0] = up[1] = {}; quiet = 0;
    }
    // how the notes melt: amount 0..1, the ms it takes, how wide (Hz, or a share of the note), and how even the noise stays (0 as it falls, 1 without swells). The booms and the lowest notes share one, so the weight of a hit moves as one thing
    void melting(float amount, float ms, float wide, float even, float lowAmount, float lowMs, float lowHz, float lowEven, float below) { melt = {amount, ms, wide, even}; lowEdge = lowAmount > 0 ? 1.4f * below : 0; addMelt(lowHz, lowAmount, lowMs, lowEven); }
    // One thing struck: its tones, at s, from a place -1..1. The lows stay in the middle, the rest stands where the player stands. bend: how much sharper it starts. solid: it keeps its notes, and takes so many ms to speak
    void bank(float at, float pan, float bend, float bendMs, const Tone* t, int n, float together = 130, float solid = -1, float meltMs = 0, float meltWide = 0) {
        const float edge[4] = {0, together, std::max(together, 260.f), 20000};
        for (int part = 0; part < 3; ++part) {
            float lowest = 1e9f; for (int i = 0; i < n; ++i) if (t[i].hz >= edge[part] && t[i].hz < edge[part + 1]) lowest = std::min(lowest, t[i].hz);
            if (lowest > 1e8f) continue;
            const bool stays = solid >= 0; const int m = stays || melt.amount <= 0 ? -1 : lowest < lowEdge ? 0 : addMelt(std::max(10.f, (meltMs > 0 ? meltWide : melt.wide) * lowest), melt.amount, meltMs > 0 ? meltMs : melt.ms, melt.even);
            const int place = std::clamp((int)std::lround((pan * .5f * part + 1) * (kPlaces - 1) / 2), 0, kPlaces - 1) + (stays ? kPlaces : 0), wait = (int)std::lround(at * sr / kStep); int lane = 4; bool deep = false;
            auto add = [&](float hz, float amp, float fall, float ph) { // fall: of the logarithm, a sample
                if (lane == 4) { if (fours == kFours) return; Four& f = four[fours++]; std::memset((void*)&f, 0, sizeof f); f.bend = bend; f.bendK = std::exp(-kStep / (bendMs * .001f * sr)); f.melt = m; f.wait = wait; f.place = place; f.deep = deep; lane = 0; }
                Four& f = four[fours - 1]; const float by = deep ? 4.f : 1.f, w = by * kTau * hz / sr, k = std::exp(-by * fall); f.s[lane] = amp * std::sin(ph); f.c[lane] = amp * std::cos(ph); f.r[lane] = k * std::cos(w); f.i[lane] = k * std::sin(w); f.w[lane] = w; f.amp[lane] = std::fabs(amp); f.fall[lane++] = fall; };
            for (int low = 1; low >= 0; --low) { deep = low; auto here = [&](const Tone& q) { return q.hz >= edge[part] && q.hz < edge[part + 1] && (q.hz < kDeep * sr) == deep; };
                lane = 4; for (int i = 0; i < n; ++i) if (here(t[i])) add(t[i].hz, t[i].amp, 6.908f / (t[i].t60 * sr), t[i].ph);
                if (solid > 0) { lane = 4; for (int i = 0; i < n; ++i) if (here(t[i])) add(t[i].hz, -t[i].amp, 6.908f / (t[i].t60 * sr) + 1000 / (solid * sr), t[i].ph); } } // speaks slowly: the same tones once more, upside down and soon gone
        }
    }
    // a burst of noise in a band that slides from hz to hz2; ms: to fall by 60 dB
    void stroke(float at, float hz, float hz2, float sweepMs, float q, float attack, float ms, float level, float pan, float width, bool top = false) {
        const float gl = std::cos((pan + 1) * .785398f) * 1.41421f * level, gr = std::sin((pan + 1) * .785398f) * 1.41421f * level; const Lane l{at, hz, hz2, sweepMs, q, attack, ms, gl, gr, top};
        if (width < .13f) { addLane(l); return; } // as good as one point
        const float c = std::sqrt(1 - .5f * width), s = std::sqrt(.5f * width); Lane a = l, b = l; a.l *= c; a.r *= c; b.l *= s; b.r *= -s; addLane(a); addLane(b);
    }
    void crack(float at, float hz, float hz2, float sweepMs, float q, float attack, float ms, float level, float pan, float width) { stroke(at, hz, hz2, sweepMs, q, attack, ms, level, pan, width, true); } // goes on top, past the desk
    // f0 falls to f1 within tau1, then to f2 within tau2; it holds, then falls by 60 dB in t1 s at first and in t2 s from `down` of its level on
    void boom(float f0, float f1, float tau1, float f2, float tau2, float curve, float attack, float hold, float t1, float t2, float down, float level, float drive, bool melts_, float phase = 0) {
        if (boomCount == kBooms) return; Boom& b = booms[boomCount++]; b = {f0, f1, tau1, f2, tau2, curve, hold, t1, t2, melts_}; const int g = (boomCount - 1) >> 2, i = (boomCount - 1) & 3; if (i == 0) std::memset((void*)&low[g], 0, sizeof low[g]);
        Low4& q = low[g]; q.c[i] = std::cos(phase); q.s[i] = std::sin(phase); q.hz[i] = std::min(f0, .3f * sr); q.up[i] = 1; q.upK[i] = std::exp(-1 / (std::max(1e-5f, attack) * sr)); q.a[i] = 1 - down; q.b[i] = down; const float push = drive > 0 ? 1 + drive * drive * 12 : 1; q.push[i] = push; q.level[i] = drive > 0 ? level / std::tanh(push) : level; q.clean[i] = drive > 0 ? 0.f : 1.f; q.driven |= drive > 0;
    }
    void saw(float times_, float detune, float level, float lp0, float lp1, float lpTime, float q, float attack, float t60, float pan, float drive) {
        if (sawCount == kSaws) return; const int g = sawCount >> 2, i = sawCount++ & 3; Saw4& w = saws[g]; if (i == 0) { std::memset((void*)&w, 0, sizeof w); w.f0 = lp0 - lp1; w.f1 = lp1; w.sink = std::exp(-kStep / (lpTime * sr)); w.q = q; w.env = 1; w.envK = std::exp(-6.908f / (t60 * sr)); w.rise = 1; w.riseK = std::exp(-1 / (attack * sr)); w.push = 1 + drive * drive * 12; }
        w.by[i] = times_ * (1 + detune); w.x[i] = .37f * pan + .5f; w.l[i] = std::cos((pan + 1) * .785398f) * level; w.r[i] = std::sin((pan + 1) * .785398f) * level;
    }
    // 1.2.0: things that lead somewhere. Up to s `climb` they grow from `from` dB, then fall by 60 dB within `after` s
    struct Climb { float s = 0, from = -50, shape = 1; // shape: over 1 most of it comes late
        float at(float t) const { return t >= s ? 1.f : std::pow(10.f, from * (1 - std::pow(std::max(0.f, t) / s, shape)) / 20); } };
    struct Cut { float depth = 0, beat = .5f; int slow = 2, fast = 8; // cut into pieces, counted back from where it leads to, twice as many in each part of the way: from `slow` to `fast` a beat
        float open(float t, float end) const { if (depth <= 0) return 1; const float u = std::clamp(t / std::max(1e-3f, end), 0.f, 1.f); int parts = 1; while (slow << parts <= fast) ++parts; const float left = std::fabs(end - t) / beat * (float)(slow << std::min(parts - 1, (int)(u * parts))), y = left - std::floor(left); return 1 - depth * std::clamp(.5f - 10 * (y - .5f) * (t < end ? 1 : -1), 0.f, 1.f); } };
    struct Horn { // everything that holds a note: braams, and the grit of a boom
        float attack = .05f, hold = 1, t60 = 2;                             // s
        float shut = 200, open = 2000, opens = .1f, closes = 1, q = .7f;    // the filter goes from shut to open (Hz) and back (s)
        float mouth1 = 0, gain1 = 0, mouth2 = 0, gain2 = 0;                 // two bands that stand out (Hz, how many times as loud)
        float push = 0, crook = 0, gap = 0, top = 12000;                    // the loudspeaker: dB into it, how lopsided, how much is lost around nothing (a torn cone), and where it ends
        float flutter = 0, depth = 0, uneven = 0;                           // the lips or the motor: Hz, how deep, how restless
        float index = 0, ratio = 1, indexT = 1, indexEnd = 0;               // sines that bend: how far, by what, and how soon they calm down
        float scoop = 0, scoopT = .05f;                                     // semitones off its note at first
        float sway = 0, swayHz = .2f;                                       // the filter never stands still: octaves, and how fast
        float haze = 0, hazeHz = 30;                                        // how far a pitch wanders (share of itself), and how fast: enough of it and no note is left
        float bottom = 34;                                                  // Hz: what lies under it belongs to the sub, or the two would come and go against each other
        float buzz = 0, level = 1;                                          // noise that only sounds while the cone is far out
        float pulse = 0, pulseHz = .3f;                                     // each saw meets itself turned over and moved, further and closer: a pulse that never stands still
        float ring = 0, ringHz = 0;                                         // multiplied by a sine: how much of it, and its pitch
        float crushHz = 0, bits = 16; bool looks = false;                                     // held still between so many looks a second, and rounded. A whole number of times the note keeps the harm in tune. looks: as fine when it is quiet, or it would be gone too soon
        float flange = 0, flangeHz = .2f, flangeMs = 3;                     // it meets itself a moment later, and later still
        float talk = 0, talkHz = 1, talkQ = 7;                              // the two mouth bands move between vowels: how much of them, how many vowels a second, how sharp
        float gate = 0, gateHz = 16, gateEnd = 16, gateT = 1;               // cut into pieces: how deep, how fast at first and in the end, and how soon it slows down (s)
        Climb climb; Cut cut; float lift = 0, liftShape = 1;                // where it leads to: it grows up to there, and rises to its note by so many semitones, there a little early, or nobody would hear which note it is. Attack and hold are not asked then
        float dive = 0, diveT = 1;                                          // semitones it falls once it is let go, as if somebody pulled the plug
    };
    struct Wind { Climb climb; Cut cut; float after = .05f, level = 1, hz0 = 300, hz1 = 6000, bend = 1, q = 1, fallTo = 0, fallT = 1, pan0 = 0, pan1 = 0, width = .5f; }; // noise in a band that travels, and stands somewhere else when it arrives
    void wind(const Wind& w) { if (winds == kWinds) return; blow[winds] = w; std::fill(blowF + 4 * winds, blowF + 4 * winds + 4, Svf{}); blowL[winds] = blowR[winds] = 0; ++winds; }
    float due = 0; // s that are still to come, however quiet it is now
    void horn(const Horn& h) { horned = h; reeds = 0; std::fill(hornF, hornF + 16, Svf{}); hornLast[0] = hornLast[1] = 0; hornRoot[0] = hornRoot[1] = 1; hornAmp = 0; hornShake = 0; hornGate = .5f; hornRing = 0; for (int c = 0; c < 2; ++c) { hornLook[c] = 0; hornHeld[c] = 0; } hornLate = 0; std::fill(&hornPast[0][0], &hornPast[0][0] + 2 * kPast, 0.f); hornTurn = own.next() * 3.14159f; hornSway = luck->next() * 3.14159f; hornRest = false; }
    void reed(float hz, float level, float pan) { // one more of them
        if (reeds == kReeds) return; const int i = reeds++; reedHz[i] = hz / sr; reedX[i] = .5f + .5f * own.next(); reedM[i] = .5f + .5f * own.next(); reedOff[i] = 0; reedL[i] = std::cos((pan + 1) * .785398f) * 1.41421f * level; reedR[i] = std::sin((pan + 1) * .785398f) * 1.41421f * level; for (int k = reeds; k < kReeds; ++k) reedHz[k] = reedX[k] = reedM[k] = reedOff[k] = reedL[k] = reedR[k] = 0; }
    void sawHaze(float amount, float hz) { sawHazy = amount; for (int g = 0; g < 2; ++g) sawMelt[g] = -1; if (amount > 0) for (int i = 0; i < sawCount; ++i) { if ((melts & 3) && (i & 3) == 0) melts = (melts + 3) & ~3; const int m = addMelt(hz, 0, 1, 0); if ((i & 3) == 0) sawMelt[i >> 2] = m; } }
    void bronze(const BronzeKind& kind, float level, Rng& each, float width = 1) { // one of Bronze.h's cymbals, made to order. The same plate again needs no building
        const int c = cymbals++; if (std::memcmp((const void*)&plate[c], (const void*)&kind, sizeof kind)) { plate[c] = kind; cymbal[c].forget(); } cymbalLevel[c] = level; BronzeHit hit; hit.width = std::clamp(width, 0.f, 1.f); cymbal[c].start(plate[c], hit, each); }
    void crowd(const float* at, int n) { crowded = std::min(n, 16); std::copy(at, at + crowded, crowdAt); crowdNow = 0; } // several of them, who strike at these times (s): their metal comes in one after the other, and together it is as loud as one
    void stage(float level, float cutHz, int n, float first, float last, float tau, float bright, float dark) { // the first echoes of the floor and the walls, in ms, each darker than the one before
        echoCut(cutHz); for (int i = 0; i < n; ++i) { const float x = (i + .5f + .4f * own.next()) / n, ms = first * std::pow(last / first, x), g = level * std::exp(-(ms - first) / tau) * (.975f + .275f * own.next()) * (own.next() < .6f ? 1.f : -1.f), a = (i & 1 ? 1.f : -1.f) * (.675f + .325f * own.next()), an = (a + 1) * .785398f; echo(ms, g * std::cos(an), g * std::sin(an), bright * std::pow(dark / bright, x)); }
    }
    void echoCut(float hz) { Svf f; f.tune(hz, .7f, sr); stageCut[0].learn(f, true); stageCut[0].clear(); stageCut[1] = stageCut[0]; }
    void echo(float ms, float l, float r, float hz) { if (tapCount == kTaps) return; const int i = tapCount++; tap[i] = std::clamp((int)(ms * .001f * sr), kStep, kReach - kStep); tapK[i] = 1 - std::exp(-kTau * hz / sr); tapL[i] = l; tapR[i] = r; }
    // The tail made of the hit's own notes: level (dB) and its tilt (dB an octave), colour: from the outline (0) to every single note (1), drop: how much lower the slow part of the fall begins (dB), its time at 250 Hz, that time's tilt (octaves an octave), and the fast part's time
    void tailOf(float level, float tilt, float colour, float drop, float time, float timeTilt, float fast) { ownOn = true; ownColour = colour; const float d = std::pow(10.f, -.1f * drop); slowShare = d;
        shape(share, [&](float hz) { return hz < 30 ? 0.f : std::pow(10.f, .1f * (level + tilt * std::log2(hz / 500))); }); auto T = [&](float hz) { const float o = std::max(0.f, std::log2(hz / 250)); return std::max(.4f, time * std::exp2(-timeTilt * o * (1 + .12f * o))); };
        shape(fall1, [&](float hz) { return std::exp(-13.816f * kHop / sr / std::min(fast, T(hz))); }); shape(fall2, [&](float hz) { return std::exp(-13.816f * kHop / sr / T(hz)); }); }
    // The wall behind it, noise without a note. level: dB an octave at 250 Hz and .1 s; tilt and high: dB an octave, over 1 kHz more; drop: dB lower at 1 s, and dropTilt an octave; time: s to fall by 60 dB at 250 Hz, timeTilt as above
    void wall(float level, float tilt, float high, float drop, float dropTilt, float time, float timeTilt, float fast) {
        zones = 0; const float lo = 28, hi = std::min(16000.f, .45f * sr); const int n = (int)std::ceil(std::log2(hi / lo) * 3);
        for (int i = 0; i < n && zones < kZones; ++i) { Zone& z = zone[zones]; const float a = lo * std::exp2(std::log2(hi / lo) * i / n), b = lo * std::exp2(std::log2(hi / lo) * (i + 1) / n), hz = std::sqrt(a * b), o = std::log2(hz / 250), a1 = level + tilt * o + high * std::max(0.f, o - 2) - (hz < 36 ? 4.f : 0.f), T = std::max(.5f, time * std::exp2(-timeTilt * std::max(0.f, o) * (1 + .12f * std::max(0.f, o))));
            const float early = std::pow(10.f, a1 / 20), late = std::min(std::pow(10.f, (a1 - drop - dropTilt * std::max(0.f, o)) / 20) * std::exp(std::min(20.f, 6.908f / T)), early * std::exp(.6908f / T) * .98f), first = std::max(1e-9f, (early - late * std::exp(-.6908f / T)) * std::exp(.6908f / fast)); // so that it is where it should be at .1 s and at 1 s
            z.from = std::max(1, (int)(a * kFrame / sr + .5f)); z.to = std::min(kHop, std::max(z.from + 1, (int)(b * kFrame / sr + .5f))); const float g = std::sqrt(std::log2(b / a) / (4.f * (z.to - z.from))); z.a = first * g; z.b = late * g; z.ka = std::exp(-6.908f * kHop / sr / fast); z.kb = std::exp(-6.908f * kHop / sr / T); z.build = 1; z.buildK = std::exp(-kHop / sr / (hz < 200 ? .03f : hz < 1500 ? .022f : .012f)); z.turn = 3.14159f * luck->next(); z.by = kTau * (.7f + .5f * luck->next()) * kHop / sr; ++zones; }
    }
    // what the tail loses: under cutHz (the bass belongs to the boom, which ends when it is told to), around scoopHz (room for chords and voices), in the middle (it stands at the sides) and in the first ms (the strike stands alone)
    void tailShape(float cutHz, float scoop, float scoopHz, float centre, float gap, float gapMs, float width, float monoHz) {
        const float s = std::pow(10.f, scoop / 20) - 1; middle = std::pow(10.f, centre / 20); gapBy = 1 - std::pow(10.f, -gap / 20); gapK = 1000.f / (gapMs * sr);
        shape(cut, [&](float hz) { const float x = hz / cutHz, x2 = x * x, h = x2 * x2 * x2 * x2 / (((1 - x2) * (1 - x2) + x2 / (.54f * .54f)) * ((1 - x2) * (1 - x2) + x2 / 1.69f)), y = hz / scoopHz, q = y / .45f, re_ = 1 - y * y, d = re_ * re_ + q * q, br = q * q / d, bi = q * re_ / d; return h * ((1 + s * br) * (1 + s * br) + s * s * bi * bi); });
        shape(apart, [&](float hz) { return std::clamp((hz - monoHz) / (1.7f * monoHz), 0.f, 1.f) * width; });
    }
    // About how loud the press will find this strike (dB), worked out from its parts: every tone and burst by its strength, by how much of it
    // the press hears, and by how long it lasts beside the time the press takes. FactoryHits.h says how far each hit is from that, so the
    // desk is set right for every note and every turn of a knob without having heard the hit first.
    float guess(const Desk& d) const {
        const float slow = 1.7f * d.attack * .001f * sr, split_ = std::max(20.f, d.split); auto heardOf = [&](float hz) { const float x = hz * hz / (split_ * split_); return x * (4 + x) / ((1 + x) * (1 + x)); }; float sum = 1e-12f;
        for (int i = 0; i < fours; ++i) { const Four& f = four[i]; for (int k = 0; k < 4; ++k) if (f.amp[k] > 0) { const float lasts = .5f / f.fall[k]; sum += f.amp[k] * f.amp[k] * heardOf(f.w[k] * sr / (f.deep ? 4 * kTau : kTau)) * lasts / (lasts + slow); } }
        for (int i = 0; i < laneCount; ++i) { const Lane& l = lane[i]; if (l.top) continue; const float hz = std::sqrt(l.hz * l.hz2), lasts = l.ms * .001f * sr / 13.8f; sum += (l.l * l.l + l.r * l.r) * std::min(.33f, 1.05f * hz / (l.q * sr)) * heardOf(hz) * lasts / (lasts + slow); }
        for (int i = 0; i < sawCount; ++i) { const Saw4& w = saws[i >> 2]; sum += .55f * (w.l[i & 3] * w.l[i & 3] + w.r[i & 3] * w.r[i & 3]); }
        if (reeds) { float all = 0; for (int i = 0; i < reeds; ++i) all += reedL[i] * reedL[i] + reedR[i] * reedR[i]; sum += .5f * all * horned.level * horned.level; }
        for (int i = 0; i < winds; ++i) sum += .5f * blow[i].level * blow[i].level;
        for (int c = 0; c < cymbals; ++c) sum += kCymbal * cymbalLevel[c] * cymbalLevel[c];
        return 10 * std::log10(sum) + .5f * d.punch;
    }
    void strike(const Desk& d, const Level& set) {
        desk = d; at = set; sortStrokes(); float loudest = 0; for (int i = 0; i < fours; ++i) for (float a : four[i].amp) loudest = std::max(loudest, a);
        for (auto& a : many) for (int& m : a) m = 0; for (int i = 0; i < fours; ++i) { Four& f = four[i]; float last = 0; for (int k = 0; k < 4; ++k) if (f.amp[k] > 0) last = std::max(last, std::log(f.amp[k] / (loudest * 2e-4f)) / f.fall[k]); f.rest = (int)(last / kStep) + 1; if (last > 0) list[f.deep][f.place][many[f.deep][f.place]++] = (uint8_t)i; } // a tone is dropped once it is 74 dB under the loudest one
        auto cut2 = [&](Fast2& f, float hz, float q, bool high) { Svf s; s.tune(hz, q, sr); f.learn(s, high); f.clear(); }; auto same = [](Fast2* f) { f[1] = f[0]; };
        cut2(split[0], std::max(20.f, d.split), .5f, false); same(split); cut2(rumble[0], 16, .7f, true); same(rumble); floor = rumble[0]; cut2(mid, d.low, .7f, true); if (heard) heard->mid = mid; cut2(side[0], 160, .7f, true); cut2(side[1], 105, .62f, true); side[2] = side[1]; if (sawCount) { cut2(sawCut[0], 95, .7f, true); for (int i = 1; i < 4; ++i) sawCut[i] = sawCut[0]; }
        if (d.dark > 0) { dark[0].dark(1 - std::exp(-kTau * d.dark / sr)); dark[0].clear(); same(dark); }
        wideBy = std::pow(10.f, d.wide / 20) - 1; upK = 1 - std::exp(-4 / (d.attack * .001f * sr)); downK = 1 - std::exp(-4 / (d.release * .001f * sr)); squeeze = -.5f * (1 - 1 / d.ratio); limit = std::pow(10.f, .1f * (set.top - d.press));
        hot = std::pow(10.f, d.hot / 20); back = std::sqrt(1 + hot * hot) / hot; finHot = std::pow(10.f, d.fin / 20); finBack = std::sqrt(1 + finHot * finHot) / finHot; punch = std::pow(10.f, d.punch / 20) - 1; punchK = std::exp(-kStep / (d.punchMs * .001f * sr));
        for (auto& a : deepEar) for (auto& x : a) std::fill(x, x + kDeepLine, 0.f); deepLeft[0] = deepLeft[1] = 0; sing(true); onward(0); onward(1);
        tailFrame(true); tailFrame(true); // the frame centred on the strike and the one after it
    }
    void get(float* l, float* r, int n) {
        while (n > 0) { if (pos == kStep * times) { step(); pos = 0; } const int m = std::min(n, kStep * times - pos); std::copy(out[0] + pos, out[0] + pos + m, l); std::copy(out[1] + pos, out[1] + pos + m, r); pos += m; l += m; r += m; n -= m; }
    }
    Rng own; Rng* luck = nullptr; // own: the same at every strike, who the players are. luck: another each time
    float rate() const { return sr; }

private:
    static constexpr int kFours = 224, kPlaces = 11, kMelts = 48, kLanes = 96, kBooms = 8, kSaws = 8, kTaps = 24, kZones = 32, kEars = 24, kReach = 8192, kReeds = 16, kPending = kLanes, kQuarter = kStep / 4, kDeepLine = 3 + 2 * kQuarter + kEars / 4; static constexpr float kDeep = .058f, kCymbal = .06f; // tones under 2.8 kHz are worked out at a quarter of the rate
    struct Four { float s[4], c[4], r[4], i[4], w[4], amp[4], fall[4], bend, bendK; int melt, wait, place, rest; bool deep; }; // four tones of one bank: where they are, and how far they turn (and fall) in a sample
    struct Way { float amount, ms, wide, even; };
    struct Lane { float at, hz, hz2, sweepMs, q, attack, ms, l, r; bool top; };
    struct Noise4 { float z1[4], z2[4], env[4], envK[4], rise[4], riseK[4], hz[4], slide[4], slideK[4], k[4], l[4], r[4]; int wait[4], rest; uint32_t from; };
    struct Boom { float f0, f1, tau1, f2, tau2, curve, hold, t1, t2; bool melts; };
    struct Low4 { float c[4], s[4], hz[4], up[4], upK[4], a[4], b[4], push[4], level[4], clean[4]; bool driven; };
    struct Saw4 { float x[4], by[4], l[4], r[4], z1[4], z2[4], f0, f1, sink, q, env, envK, rise, riseK, push; };
    struct Zone { float a, b, ka, kb, build, buildK, turn, by; int from, to; };

    template <class F> void shape(std::vector<float>& v, F&& f) { // a curve over the bins, worked out six times an octave and drawn straight in between
        int i = 1; float a = f(sr / kFrame); v[0] = 0; v[1] = a; while (i < kHop) { const int j = std::min(kHop, std::max(i + 1, (int)(i * 1.1225f))); const float b = f(j * sr / kFrame); for (int k = i + 1; k <= j; ++k) v[k] = a + (b - a) * (k - i) / (j - i); a = b; i = j; } }
    const float* random(int n) { wander = wander * 1664525u + 1013904223u; return noise + (wander >> 8) % (kNoiseTab - n); }
    int addMelt(float hz, float amount, float ms, float even) {
        if (melts == kMelts) return kMelts - 1; const int m = melts++; const double k = 1 - std::exp(-kTau * hz * kStep / sr), q = 1 - k, v = std::pow(k, 4.) * (1 + q * q) / std::pow(1 - q * q, 3.);
        slowK[m] = (float)k; slowG[m] = (float)std::sqrt(3 / v); for (float* z : {slowA, slowB, slowC, slowD}) z[m] = .55f * luck->next() / slowG[m]; const float x = slowG[m] * slowB[m], y = slowG[m] * slowD[m], h = 1.27f / std::sqrt(1 + .5f * (x * x + y * y)); slowX[m] = x * h; slowY[m] = y * h;
        meltBy[m] = amount; meltT[m] = 0; meltTo[m] = kStep * 1000.f / (sr * ms); meltPow[m] = .5f * (1 - even); meltMost[m] = std::tan(.5f * std::min(1.2f, kTau * 3 * hz * kStep / sr)); meltLog[m] = 0; meltR[m] = deepR[m] = 1; meltI[m] = deepI[m] = 0; return m;
    }
    void addLane(const Lane& l) { if (laneCount < kPending) lane[laneCount++] = l; }
    void sortStrokes() { // four of about the same length share a filter
        std::sort(lane, lane + laneCount, [](const Lane& a, const Lane& b) { return a.top != b.top ? a.top : a.ms > b.ms; }); noises = 0; topped = 0;
        for (int i = 0; i < laneCount;) { const bool top = lane[i].top; Noise4& n = noise4[noises++]; std::memset((void*)&n, 0, sizeof n); n.from = top ? 4096u * (uint32_t)noises + 7u : (uint32_t)(luck->next() * 16000 + 16384); topped += top; // the crack on top is the same noise at every strike: it makes the peak
            for (int j = 0; j < 4; ++j) { n.wait[j] = 1 << 30; n.k[j] = 1; if (i < laneCount && lane[i].top == top) { const Lane& l = lane[i++]; n.env[j] = 1; n.envK[j] = std::exp(-6.908f / (l.ms * .001f * sr)); n.rise[j] = 1; n.riseK[j] = l.attack > 0 ? std::exp(-1 / (l.attack * .001f * sr)) : 0; n.hz[j] = l.hz2; n.slide[j] = l.hz - l.hz2; n.slideK[j] = std::exp(-kStep / (l.sweepMs * .001f * sr)); n.k[j] = 1 / l.q; n.l[j] = l.l; n.r[j] = l.r; n.wait[j] = (int)std::lround(l.at * sr / kStep); n.rest = std::max(n.rest, n.wait[j] + (int)((l.attack * 3 + l.ms * 1.5f) * .001f * sr / kStep) + 1); } } }
    }
    void wanders() { // the slow noises, and by how much each melting bank turns and swells in a sample of this step
        const F4 one(1.f), T(1.f / kStep);
        for (int m = 0; m < melts; m += 4) {
            const float* r = random(8); const F4 k = F4::load(slowK + m), g = F4::load(slowG + m); F4 a = F4::load(slowA + m), b = F4::load(slowB + m), c = F4::load(slowC + m), d = F4::load(slowD + m);
            a = a + k * (F4::load(r) - a); b = b + k * (a - b); c = c + k * (F4::load(r + 4) - c); d = d + k * (c - d); a.store(slowA + m); b.store(slowB + m); c.store(slowC + m); d.store(slowD + m);
            F4 x = g * b, y = g * d; const F4 h = F4(1.27f) / root4(one + F4(.5f) * (x * x + y * y)); x = x * h; y = y * h; // held in, so that no swell stands far over the rest
            const F4 lx = F4::load(slowX + m), ly = F4::load(slowY + m); x.store(slowX + m); y.store(slowY + m); lx.store(slowWas + m);
            const F4 t = F4::load(meltT + m) + F4::load(meltTo + m), by = F4::load(meltBy + m) * (one - exp4(F4(0.f) - t * t)); t.store(meltT + m); // from the note it is to a band of noise
            const F4 co = lx * x + ly * y, si = lx * y - ly * x, most = F4::load(meltMost + m), u = hold4(si / (root4(co * co + si * si) + co + F4(1e-9f)), F4(0.f) - most, most), uu = u * u, turn = by * F4(2.f) * T * u * (one - uu * (F4(1 / 3.f) - uu * (F4(.2f) - uu * F4(1 / 7.f))));
            const F4 lg = by * F4::load(meltPow + m) * log4(F4(.5f) * (x * x + y * y) + F4(1e-4f)), s = (lg - F4::load(meltLog + m)) * T, e = one + s * (one + s * (F4(.5f) + s * F4(1 / 6.f))); lg.store(meltLog + m);
            const F4 r1 = e * (one - F4(.5f) * turn * turn), i1 = e * turn, r2 = r1 * r1 - i1 * i1, i2 = (r1 + r1) * i1; r1.store(meltR + m); i1.store(meltI + m);
            (r2 * r2 - i2 * i2).store(deepR + m); ((r2 + r2) * i2).store(deepI + m); // four samples in one go
        }
    }
    void tones() { // the deep ones are always a step ahead, because the samples between them need a few of those that come after
        sing(false); sing(true);
        for (int kind = 0; kind < 2; ++kind) if (deepLeft[kind] > 0) { --deepLeft[kind]; for (int s = 0; s < 2; ++s) { const float* x = deepEar[kind][s]; float* to = ear[kind][s];
            for (int i = 0; i < kQuarter; ++i, to += 4) { F4 y = F4::load(to); for (int k = 0; k < 8; k += 2) y = y + (F4(x[i + k]) * F4::load(fill[k]) + F4(x[i + k + 1]) * F4::load(fill[k + 1])); y.store(to); } } onward(kind); }
    }
    void onward(int kind) { for (auto& x : deepEar[kind]) { std::copy(x + kQuarter, x + kDeepLine, x); std::fill(x + kDeepLine - kQuarter, x + kDeepLine, 0.f); } }
    void sing(bool deep) { // every place sums its tones, then goes to both ears, a little later to the one further away
        const int n = deep ? kQuarter : kStep; const float *R = deep ? deepR : meltR, *I = deep ? deepI : meltI;
        for (int p = 0; p < 2 * kPlaces; ++p) {
            int& left = many[deep][p]; if (!left) continue; uint8_t* q = list[deep][p]; alignas(16) float acc[4 * kStep]; Four* on[kFours + 3]; int count = 0;
            for (int j = 0; j < left;) { Four& f = four[q[j]]; if (f.wait > 0) { --f.wait; ++j; continue; } if (f.rest-- <= 0) { q[j] = q[--left]; continue; } on[count++] = &f; ++j; }
            if (!count) continue; const int kind = p >= kPlaces; if (deep) deepLeft[kind] = 3; std::memset(acc, 0, 4 * n * sizeof(float)); while (count & 3) on[count++] = &none;
            for (int j = 0; j < count; j += 4) {
                F4 r[4] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f)}, i[4] = {F4(0.f), F4(0.f), F4(0.f), F4(0.f)};
                for (int k = 0; k < 4; ++k) { Four& f = *on[j + k]; if (&f == &none) break; F4 a = F4::load(f.r), b = F4::load(f.i);
                    if (f.bend > 1e-5f) { const F4 x = F4::load(f.w) * F4(f.bend), xx = x * x, co = F4(1.f) - xx * (F4(.5f) - xx * F4(1 / 24.f)), si = x * (F4(1.f) - xx * F4(1 / 6.f)), t = a * co - b * si; b = a * si + b * co; a = t; f.bend *= f.bendK; }
                    if (f.melt >= 0) { const F4 co(R[f.melt]), si(I[f.melt]), t = a * co - b * si; b = a * si + b * co; a = t; }
                    r[k] = a; i[k] = b; }
                Four &A = *on[j], &B = *on[j + 1], &C = *on[j + 2], &D = *on[j + 3]; F4 s0 = F4::load(A.s), c0 = F4::load(A.c), s1 = F4::load(B.s), c1 = F4::load(B.c), s2 = F4::load(C.s), c2 = F4::load(C.c), s3 = F4::load(D.s), c3 = F4::load(D.c);
                for (int k = 0; k < 4 * n; k += 4) { (F4::load(acc + k) + ((s0 + s1) + (s2 + s3))).store(acc + k); const F4 w0 = s0 * r[0] + c0 * i[0], w1 = s1 * r[1] + c1 * i[1], w2 = s2 * r[2] + c2 * i[2], w3 = s3 * r[3] + c3 * i[3];
                    c0 = c0 * r[0] - s0 * i[0]; c1 = c1 * r[1] - s1 * i[1]; c2 = c2 * r[2] - s2 * i[2]; c3 = c3 * r[3] - s3 * i[3]; s0 = w0; s1 = w1; s2 = w2; s3 = w3; }
                s0.store(A.s); c0.store(A.c); s1.store(B.s); c1.store(B.c); s2.store(C.s); c2.store(C.c); s3.store(D.s); c3.store(D.c);
            }
            const float x = 2.f * (p % kPlaces) / (kPlaces - 1) - 1, an = (.8f * x + 1) * .785398f, later = x * .42e-3f * sr * (deep ? .25f : 1.f); const F4 gl(std::cos(an) * 1.41421f), gr(std::sin(an) * 1.41421f);
            float *l = (deep ? deepEar[kind][0] + 3 + kQuarter : ear[kind][0]) + std::max(0, (int)std::lround(later)), *rr = (deep ? deepEar[kind][1] + 3 + kQuarter : ear[kind][1]) + std::max(0, (int)std::lround(-later));
            for (int k = 0; k < n; k += 4) { const float* a = acc + 4 * k; const F4 y = sums4(F4::load(a), F4::load(a + 4), F4::load(a + 8), F4::load(a + 12)); (F4::load(l + k) + y * gl).store(l + k); (F4::load(rr + k) + y * gr).store(rr + k); }
        }
    }
    void strokes(Noise4& n, float* L, float* R) { // adds four bursts to L and R, both in lanes of four
        const F4 one(1.f); alignas(16) float env[4], rise[4], envK[4], riseK[4], gl[4], gr[4], g[4];
        for (int j = 0; j < 4; ++j) { const bool on = n.wait[j] <= 0; if (!on) --n.wait[j]; env[j] = n.env[j]; rise[j] = n.rise[j]; envK[j] = on ? n.envK[j] : 1; riseK[j] = on ? n.riseK[j] : 1; gl[j] = on ? n.l[j] * n.k[j] : 0; gr[j] = on ? n.r[j] * n.k[j] : 0;
            const float x = 3.14159265f * std::min(n.hz[j] + n.slide[j], .3f * sr) / sr, xx = x * x; g[j] = x * (1 + xx * (1 / 3.f + xx * (2 / 15.f + xx * (17 / 315.f + xx * .0219f)))); if (on) n.slide[j] *= n.slideK[j]; }
        const F4 G = F4::load(g), k = F4::load(n.k), a1 = one / (one + G * (G + k)), a2 = G * a1, a3 = G * a2, L4 = F4::load(gl), R4 = F4::load(gr), eK = F4::load(envK), rK = F4::load(riseK); F4 e = F4::load(env), u = F4::load(rise), z1 = F4::load(n.z1), z2 = F4::load(n.z2);
        const float* x = noise + (n.from & (kNoiseTab - 1)) % (kNoiseTab - 4 * kStep); n.from += 4 * kStep + 1;
        for (int i = 0; i < 4 * kStep; i += 4) { const F4 v3 = F4::load(x + i) - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3; z1 = v1 + v1 - z1; z2 = v2 + v2 - z2; const F4 y = v1 * e * (one - u); e = e * eK; u = u * rK; (F4::load(L + i) + y * L4).store(L + i); (F4::load(R + i) + y * R4).store(R + i); }
        z1.store(n.z1); z2.store(n.z2); e.store(n.env); u.store(n.rise); --n.rest;
    }
    void lows() { // the booms, straight into sub. The first one's pitch is what the saws follow. The quick sine below only holds for a turn under .45 of the rate: past .3 of it no boom goes (8 kHz)
        std::fill(sub, sub + kStep, 0.f); const float t = now / sr, t1 = t + kStep / sr;
        for (int g = 0; 4 * g < boomCount; ++g) {
            Low4& q = low[g]; alignas(16) float wr[4] = {1, 1, 1, 1}, wi[4] = {}, qr[4] = {1, 1, 1, 1}, qi[4] = {}, ka[4] = {1, 1, 1, 1}, kb[4] = {1, 1, 1, 1}; bool any = false;
            for (int i = 0; i < 4 && 4 * g + i < boomCount; ++i) { const Boom& b = booms[4 * g + i]; const float to = std::min(.3f * sr, b.f2 + (b.f1 - b.f2) * std::exp(-(b.curve == 1 ? t1 / b.tau2 : std::pow(t1 / b.tau2, b.curve))) + (b.f0 - b.f1) * std::exp(-t1 / b.tau1)), w = kTau * q.hz[i] / sr, dw = kTau * (to - q.hz[i]) / (sr * kStep);
                if (4 * g + i == 0) { sawFrom = q.hz[0] / sr; sawTo = to / sr; } q.hz[i] = to; float cr = 1 - .5f * w * w * (1 - w * w / 12), ci = w * (1 - w * w / 6); if (b.melts) { const float x = cr * meltR[0] - ci * meltI[0]; ci = cr * meltI[0] + ci * meltR[0]; cr = x; } wr[i] = cr; wi[i] = ci; qr[i] = 1 - .5f * dw * dw; qi[i] = dw;
                if (t >= b.hold) { ka[i] = std::exp(-6.908f / (b.t1 * sr)); kb[i] = std::exp(-6.908f / (b.t2 * sr)); } any |= q.a[i] + q.b[i] > 3e-5f; }
            if (!any) continue;
            F4 c = F4::load(q.c), s = F4::load(q.s), a = F4::load(wr), b = F4::load(wi), u = F4::load(q.up), ea = F4::load(q.a), eb = F4::load(q.b); const F4 da = F4::load(qr), db = F4::load(qi), uK = F4::load(q.upK), KA = F4::load(ka), KB = F4::load(kb), push = F4::load(q.push), lv = F4::load(q.level), clean = F4::load(q.clean), one(1.f); alignas(16) float y[4 * kStep];
            for (int i = 0; i < 4 * kStep; i += 4) { const F4 x = s * (one - u) * (ea + eb) * push; (lv * (q.driven ? clean * x + (one - clean) * tanh4(x) : x)).store(y + i); const F4 s2 = s * a + c * b, a2 = a * da - b * db; c = c * a - s * b; s = s2; b = a * db + b * da; a = a2; u = u * uK; ea = ea * KA; eb = eb * KB; }
            c.store(q.c); s.store(q.s); u.store(q.up); ea.store(q.a); eb.store(q.b); for (int i = 0; i < kStep; i += 4) { const float* p = y + 4 * i; (F4::load(sub + i) + sums4(F4::load(p), F4::load(p + 4), F4::load(p + 8), F4::load(p + 12))).store(sub + i); }
        }
    }
    void growls(float* L, float* R) { // saws with rounded edges, through a filter that sinks, each swelling on its own
        const F4 one(1.f), two(2.f); alignas(16) float l[4 * kStep] = {}, r[4 * kStep] = {}; const float t = now / sr, h = 1.5708f * sawHazy * (1 - std::exp(-t * t * 400)); bool any = false;
        for (int g = 0; 4 * g < sawCount; ++g) { Saw4& w = saws[g]; if (w.env < 3e-5f) continue; any = true;
            const float hz = w.f1 + w.f0, G = std::tan(3.14159265f * std::min(hz, .45f * sr) / sr), K = 1 / w.q, A = 1 / (1 + G * (G + K)); w.f0 *= w.sink; const F4 a1(A), a2(G * A), a3(G * G * A), by = F4::load(w.by), dStep = by * F4((sawTo - sawFrom) / kStep), L4 = F4::load(w.l), R4 = F4::load(w.r), push(w.push), norm(1 / std::tanh(w.push));
            F4 x = F4::load(w.x), d = by * F4(sawFrom), z1 = F4::load(w.z1), z2 = F4::load(w.z2), haze(1.f), hazeBy(0.f); const F4 sharp = one / max4(d, F4(1e-5f)); float e = w.env, u = w.rise; if (sawHazy > 0 && sawMelt[g] >= 0) { const F4 co(std::cos(h)), si(1.1f * std::sin(h)); haze = co + si * F4::load(slowWas + sawMelt[g]); hazeBy = si * (F4::load(slowX + sawMelt[g]) - F4::load(slowWas + sawMelt[g])) * F4(1.f / kStep); }
            for (int i = 0; i < 4 * kStep; i += 4) { x = x + d; d = d + dStep; x = x - pickPositive(x - one, one, F4(0.f)); const F4 p = max4(F4(0.f), one - x * sharp), q = max4(F4(0.f), one - (one - x) * sharp), y = (x + x - one + p * p - q * q) * haze; haze = haze + hazeBy;
                const F4 v3 = y - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3; z1 = v1 + v1 - z1; z2 = v2 + v2 - z2; const F4 z = tanh4(push * v2 * F4(e * (1 - u))) * norm; e *= w.envK; u *= w.riseK; (F4::load(l + i) + z * L4).store(l + i); (F4::load(r + i) + z * R4).store(r + i); }
            w.env = e; w.rise = u; x.store(w.x); z1.store(w.z1); z2.store(w.z2); }
        if (!any) { sawCount = 0; return; }
        alignas(16) float a[kStep] = {}, b[kStep] = {}; addFours(a, l); addFours(b, r); sawCut[0].run(a, kStep); sawCut[1].run(a, kStep); sawCut[2].run(b, kStep); sawCut[3].run(b, kStep); add(L, a, 1); add(R, b, 1);
    }
    static F4 wave4(F4 x) { // sin(2 pi x)
        const F4 y = x - whole4(x), a = engine::abs4(y), z = pickPositive(a - F4(.25f), F4(.5f) - a, a), u = pickPositive(y, z, F4(0.f) - z) * F4(kTau), q = u * u; return u * (F4(1.f) + q * (F4(-.16666667f) + q * (F4(.0083333f) + q * (F4(-.00019841f) + q * F4(.0000026f)))));
    }
    void horns(float* L, float* R) {
        const Horn& h = horned; const bool leads = h.climb.s > 0; const float t = now / sr, rise = leads ? h.climb.at(t) : 1 - std::exp(-t * t / (.36f * h.attack * h.attack + 1e-9f)), after = std::max(0.f, leads ? t - h.climb.s : t - h.attack - h.hold), way = leads ? std::min(1.f, t / h.climb.s) : 1.f, env = rise * std::exp(-6.908f * after / h.t60 * (after < .15f ? after / .15f : 1.f)); if (after > 0 && env < 3e-5f) { hornRest = true; return; }
        const float dt = kStep / sr, wide = 1 - std::exp(-kTau * h.hazeHz * dt), bend = std::exp2(h.scoop / 12 * std::exp(-t / h.scoopT) - (h.dive != 0 ? h.dive / 12 * (1 - std::exp(-after / h.diveT)) : 0.f) + (leads ? h.lift / 12 * (std::pow(std::min(1.f, 1.07f * way), h.liftShape) - 1) : 0.f)); alignas(16) float step_[kReeds], mod[kReeds];
        for (int i = 0; i < reeds; ++i) { reedOff[i] += wide * (luck->next() - reedOff[i]); step_[i] = std::min(.45f, reedHz[i] * bend * (1 + h.haze * reedOff[i] / std::sqrt(wide + 1e-6f))); mod[i] = step_[i] * h.ratio; } for (int i = reeds; i < ((reeds + 3) & ~3); ++i) step_[i] = mod[i] = 0;
        alignas(16) float l[4 * kStep] = {}, r[4 * kStep] = {}, a[kStep] = {}, b[kStep] = {}; const F4 one(1.f), zero(0.f); const float index = (h.indexEnd + (h.index - h.indexEnd) * std::exp(-t / h.indexT)) / kTau;
        for (int g = 0; g < reeds; g += 4) { F4 x = F4::load(reedX + g), m = F4::load(reedM + g); const F4 d = F4::load(step_ + g), dm = F4::load(mod + g), gl = F4::load(reedL + g), gr = F4::load(reedR + g);
            if (h.index <= 0) { const F4 sharp = one / max4(d, F4(1e-5f)); for (int i = 0; i < 4 * kStep; i += 4) { x = x + d; x = x - pickPositive(x - one, one, zero); const F4 p = max4(zero, one - x * sharp), q = max4(zero, one - (one - x) * sharp), y = x + x - one + p * p - q * q; (F4::load(l + i) + y * gl).store(l + i); (F4::load(r + i) + y * gr).store(r + i); }
                if (h.pulse > 0) { const F4 turned(h.pulse), apart(.5f + .38f * std::sin(kTau * (h.pulseHz * t + .13f * g))); F4 z = F4::load(reedX + g) + apart; z = z - pickPositive(z - one, one, zero); for (int i = 0; i < 4 * kStep; i += 4) { z = z + d; z = z - pickPositive(z - one, one, zero); const F4 p = max4(zero, one - z * sharp), q = max4(zero, one - (one - z) * sharp), y = (z + z - one + p * p - q * q) * turned; (F4::load(l + i) - y * gl).store(l + i); (F4::load(r + i) - y * gr).store(r + i); } } }
            else { const F4 by(index); for (int i = 0; i < 4 * kStep; i += 4) { x = x + d; x = x - pickPositive(x - one, one, zero); m = m + dm; m = m - pickPositive(m - one, one, zero); const F4 y = wave4(x + by * wave4(m)); (F4::load(l + i) + y * gl).store(l + i); (F4::load(r + i) + y * gr).store(r + i); } m.store(reedM + g); }
            x.store(reedX + g); }
        addFours(a, l); addFours(b, r);
        hornShake += .06f * (luck->next() - hornShake); hornTurn += kTau * h.flutter * dt * (1 + 3 * h.uneven * hornShake); if (hornTurn > 100) hornTurn -= kTau * 16; const float beat = .5f - .5f * std::cos(hornTurn); float amp = env * (1 - h.depth * beat);
        if (h.gate > 0) { hornGate += dt * (h.gateEnd + (h.gateHz - h.gateEnd) * std::exp(-t / h.gateT)); if (hornGate >= 1) hornGate -= std::floor(hornGate); amp *= 1 - h.gate * std::clamp(.5f - 4 * std::cos(kTau * hornGate), 0.f, 1.f); }
        amp *= h.cut.open(t, h.climb.s);
        const float opened = leads ? std::pow(way, 1.5f) * std::exp(-after / h.closes) : (1 - std::exp(-t / h.opens)) * std::exp(-std::max(0.f, t - h.opens) / h.closes), swing = h.sway * std::sin(kTau * h.swayHz * t + hornSway) * std::min(1.f, t), hz = std::min(.42f * sr, h.shut * std::pow(h.open / h.shut, opened) * std::exp2(swing - .5f * h.depth * beat));
        float m1 = h.mouth1, m2 = h.mouth2; if (h.talk > 0) { // oo, ah, eh, ee, oh: how far each vowel lies from the bands it was given
            static constexpr float kVowels[5][2] = {{.55f, .6f}, {1.3f, .95f}, {1, 1.4f}, {.6f, 1.75f}, {.85f, .7f}}; const float v = t * h.talkHz; const int i = (int)v; float y = v - i; y = y * y * (3 - 2 * y); const float *p = kVowels[i % 5], *q = kVowels[(i + 1) % 5]; m1 *= 1 + h.talk * (p[0] + (q[0] - p[0]) * y - 1); m2 *= 1 + h.talk * (p[1] + (q[1] - p[1]) * y - 1); }
        const float in = std::pow(10.f, h.push / 20), out_ = h.level * (h.push > 0 ? std::sqrt(1 + in * in) / in : 1 / in); float* v[2] = {a, b};
        for (int c = 0; c < 2; ++c) { float* x = v[c]; Svf* f = hornF + 8 * c; f[0].tune(hz, .6f, sr); f[1].tune(hz, h.q, sr); f[2].tune(std::max(40.f, m1), h.talk > 0 ? h.talkQ : 3, sr); f[3].tune(std::max(40.f, m2), h.talk > 0 ? h.talkQ : 4, sr); f[4].tune(std::min(.42f * sr, h.top), .7f, sr); f[5].tune(1800, .8f, sr); f[6].tune(h.bottom, .54f, sr); f[7].tune(h.bottom, 1.31f, sr); const float was = hornAmp, up_ = (amp - was) / kStep;
            for (int i = 0; i < kStep; ++i) { const float y = f[1].low(f[0].low(x[i])); x[i] = (y + h.gain1 * f[2].bandpass(y) + h.gain2 * f[3].bandpass(y)) * (was + up_ * (i + 1)); }
            if (h.gap > 0) for (int i = 0; i < kStep; ++i) x[i] -= h.gap * std::tanh(x[i] / h.gap); // the cone only moves once it is pushed hard enough
            if (h.crook != 0) for (int i = 0; i < kStep; ++i) x[i] += h.crook * x[i] * x[i];
            if (h.buzz > 0) { const float* z = random(kStep); for (int i = 0; i < kStep; ++i) { const float far_ = std::max(0.f, x[i] - .35f); x[i] += h.buzz * std::min(1.f, 2 * far_) * f[5].high(z[i]); } }
            if (h.ring > 0) { float a_ = hornRing + .25f * c; const float d = h.ringHz * bend / sr; for (int i = 0; i < kStep; ++i) { a_ += d; x[i] *= 1 - h.ring + 1.41421f * h.ring * std::sin(kTau * a_); } if (c) { hornRing += d * kStep; hornRing -= std::floor(hornRing); } }
            clip(x, hornLast[c], hornRoot[c], in, out_);
            if (h.crushHz > 0) { const float d = std::min(1.f, h.crushHz * bend / sr), steps = std::exp2(h.bits) / out_ / (h.looks ? std::max(1e-4f, env) : 1.f), back = 1 / steps; for (int i = 0; i < kStep; ++i) { hornLook[c] += d; float y = hornHeld[c]; if (hornLook[c] >= 1) { hornLook[c] -= 1; const float part = std::min(1.f, hornLook[c] / d), next_ = std::floor(x[i] * steps + .5f) * back; y += part * (next_ - y); hornHeld[c] = next_; } x[i] = y; } }
            if (h.flange > 0) { const float turn = kTau * h.flangeHz, base = .0004f * sr, reach = .5f * std::min(kPast - 40.f - base, .001f * h.flangeMs * sr), a_ = base + reach * (1 - std::cos(turn * t + 1.2f * c)), b_ = base + reach * (1 - std::cos(turn * (t + dt) + 1.2f * c)); for (int i = 0; i < kStep; ++i) { const float back = a_ + (b_ - a_) * i / kStep, at_ = hornLate + i - back + 2 * kPast; const int k = (int)at_; const float y = at_ - k, late = hornPast[c][k % kPast] * (1 - y) + hornPast[c][(k + 1) % kPast] * y; hornPast[c][(hornLate + i) % kPast] = x[i] + .55f * h.flange * late; x[i] = (x[i] + h.flange * late) * .8f; } if (c) hornLate = (hornLate + kStep) % kPast; }
            for (int i = 0; i < kStep; ++i) x[i] = f[4].low(f[7].high(f[6].high(x[i]))); }
        hornAmp = amp; add(L, a, 1); add(R, b, 1);
    }
    void blows(int w, float* L, float* R) {
        const Wind& b = blow[w]; const float t = now / sr, end = b.climb.s, late = std::max(0.f, t - end), way = end > 0 ? std::min(1.f, t / end) : 1.f, amp = b.level * b.climb.at(t) * std::exp(-6.908f * late / b.after) * b.cut.open(t, end); if (late > 0 && amp < 3e-6f) return;
        const float to = b.hz1 * (late > 0 && b.fallTo > 0 ? b.fallTo / b.hz1 + (1 - b.fallTo / b.hz1) * std::exp(-late / b.fallT) : 1.f), hz = std::min(.4f * sr, late > 0 ? to : b.hz0 * std::pow(b.hz1 / b.hz0, std::pow(way, b.bend)));
        const float over = late > 0 ? 1 + .6f * (1 - std::exp(-late / (.3f * end + .02f))) : way, pan = std::clamp(b.pan0 + (b.pan1 - b.pan0) * (end > 0 ? .5f * over * over * (3 - 2 * std::min(1.f, over)) : .5f), -1.f, 1.f), an = (pan + 1) * .785398f, c = std::sqrt(1 - .5f * b.width), s = std::sqrt(.5f * b.width), even = std::sqrt(std::min(3.f, 3000 / hz)) * amp, gl = 1.41421f * std::cos(an) * even, gr = 1.41421f * std::sin(an) * even; // as much of it wherever the band lies
        Svf* f = blowF + 4 * w; for (int i = 0; i < 4; ++i) f[i].tune(hz, i & 1 ? .7f : b.q, sr); const float *x = random(kStep), *y = random(kStep), bl = (gl - blowL[w]) / kStep, br = (gr - blowR[w]) / kStep; float l = blowL[w], r = blowR[w];
        for (int i = 0; i < kStep; ++i) { const float m = c * f[1].low(f[0].bandpass(x[i])), d = s * f[3].low(f[2].bandpass(y[i])); l += bl; r += br; L[i] += l * (m + d); R[i] += r * (m - d); }
        blowL[w] = gl; blowR[w] = gr;
    }
    void listen() { // what sounded in the last two hops, split into its notes: each of them holds the tail up where it is louder than what is left there
        const bool first = frames == 2; for (int i = 0; i < kFrame; ++i) { re[i] = heardLately[first ? (i + kHop) & (kFrame - 1) : i] * arch[i] * (first && i >= kHop ? 0.f : 1.f); im[i] = 0; } // the first look has only one hop to look at
        fft->inverse(re.data(), im.data()); double sum = 0; upTo[0] = upTo[1] = 0; const float ws = 2.f / kFrame;
        for (int k = 1; k < kHop; ++k) { power[k] = (re[k] * re[k] + im[k] * im[k]) * ws + 1e-20f; sum += power[k]; upTo[k + 1] = sum; }
        for (int k = 1; k < kHop; ++k) { const int a = std::max(1, (int)(k * .79f)), b = std::min(kHop, (int)(k * 1.26f) + 2); re[k] = (float)((upTo[b] - upTo[a]) / (b - a)) + 1e-20f; } // its outline: the mean over a third of an octave to either side
        const F4 c(ownColour), o(1 - ownColour), d1(1 - slowShare), d2(slowShare); bool lifts = false;
        for (int k = 1; k < kHop; k += 4) { const F4 q = F4::load(share.data() + k) * exp4(c * log4(F4::load(power.data() + k)) + o * log4(F4::load(re.data() + k))), k1 = F4::load(fall1.data() + k), k2 = F4::load(fall2.data() + k), w1 = first ? k1 : k1 * k1, w2 = first ? k2 : k2 * k2, a = F4::load(level1.data() + k), b = F4::load(level2.data() + k), a1 = max4(a, q * d1 * w1), b1 = max4(b, q * d2 * w2); // it hears a hop late, so what it heard has fallen for a hop
            a1.store(level1.data() + k); b1.store(level2.data() + k); if (!lifts) { alignas(16) float t[4]; (b1 - b * F4(1.02f)).store(t); lifts = t[0] > 0 || t[1] > 0 || t[2] > 0 || t[3] > 0; } }
        level1[0] = level2[0] = 0; idle = lifts ? 0 : idle + 1; if (idle > 2 && frames > 12) listening = false; // nothing new for a while: the hit is over, only its tail sounds
    }
    void tailFrame(bool wallOnly = false) { // the next 43 ms of the tail, under a sine window: noise in the shape of what was heard, and the wall
        for (auto& t : tail) { std::copy(t.begin() + kHop, t.end(), t.begin()); std::fill(t.begin() + kHop, t.end(), 0.f); }
        const float gain = .6724f / kFrame; const F4 g(3 * gain); const float* r = random(4 * kHop);
        if (ownOn && !wallOnly) for (int k = 0; k < kHop; k += 4) { const F4 a = F4::load(level1.data() + k), b = F4::load(level2.data() + k); ((a + b) * g).store(e2.data() + k); (a * F4::load(fall1.data() + k)).store(level1.data() + k); (b * F4::load(fall2.data() + k)).store(level2.data() + k); }
        else std::fill(e2.begin(), e2.end(), 0.f);
        for (int i = 0; i < zones; ++i) { Zone& z = zone[i]; const float e = (z.a + z.b) * (frames ? 1 - z.build : 1 - z.buildK) * (1 + .12f * std::sin(z.turn)), p = 3 * e * e; z.turn += z.by; if (frames) { z.a *= z.ka; z.b *= z.kb; z.build *= z.buildK; } for (int k = z.from; k < z.to; ++k) e2[k] += p; }
        const F4 half(.5f), one(1.f), m(middle); 
        for (int k = 0; k < kHop; k += 4) { const F4 e = root4(F4::load(e2.data() + k) * F4::load(cut.data() + k)), w = half * F4::load(apart.data() + k), c = root4(one - w) * m * e, s = root4(w) * e; const float* x = r + 4 * k; 
            const F4 mr = c * F4::load(x), mi = c * F4::load(x + 4), sr_ = s * F4::load(x + 8), si = s * F4::load(x + 12), lr = mr + sr_, li = mi + si, rr = mr - sr_, ri = mi - si; (lr - ri).store(p[0].data() + k); (li + rr).store(p[1].data() + k); (lr + ri).store(p[2].data() + k); (rr - li).store(p[3].data() + k); }
        re[0] = im[0] = re[kHop] = im[kHop] = 0; for (int k = 1; k < kHop; ++k) { re[k] = p[0][k]; im[k] = p[1][k]; re[kFrame - k] = p[2][k]; im[kFrame - k] = p[3][k]; }
        fft->inverse(re.data(), im.data()); for (int i = 0; i < kFrame; i += 4) { const F4 a = F4::load(arch.data() + i); (F4::load(tail[0].data() + i) + F4::load(re.data() + i) * a).store(tail[0].data() + i); (F4::load(tail[1].data() + i) + F4::load(im.data() + i) * a).store(tail[1].data() + i); }
        ++frames;
    }
    static void clip(float* x, float& last, float& lastRoot, float in, float out_) { // x / sqrt(1 + x^2) by way of its antiderivative: it rounds the peaks, is never flat, and makes next to no false tones
        alignas(16) float q[kStep + 4], s[kStep + 4]; const F4 g(in), one(1.f), o(out_); q[3] = last; s[3] = lastRoot; for (int i = 0; i < kStep; i += 4) { const F4 a = F4::load(x + i) * g; a.store(q + 4 + i); root4(one + a * a).store(s + 4 + i); }
        for (int i = 0; i < kStep; i += 4) (o * (F4::load(q + 4 + i) + F4::load(q + 3 + i)) / (F4::load(s + 4 + i) + F4::load(s + 3 + i))).store(x + i);
        last = q[kStep + 3]; lastRoot = s[kStep + 3];
    }
    void step() {
        if (now > 0 && hopAt == kHop) { hopAt = 0; if (ownOn && listening) { listen(); std::copy(heardLately.begin() + kHop, heardLately.end(), heardLately.begin()); } tailFrame(); }
        wanders(); tones(); lows();
        alignas(16) float sl[4 * kStep] = {}, sr4[4 * kStep] = {}, l[kStep], r[kStep], mono[kStep]; bool any = false;
        for (int i = topped; i < noises; ++i) if (noise4[i].rest > 0) { strokes(noise4[i], sl, sr4); any = true; }
        std::copy(ear[0][0], ear[0][0] + kStep, l); std::copy(ear[0][1], ear[0][1] + kStep, r);
        if (any) { addFours(l, sl); addFours(r, sr4); }
        if (sawCount) growls(l, r);
        for (int i = 0; i < winds; ++i) blows(i, l, r);
        float in = 1, by = 0; if (crowded) { int here = 0; for (int i = 0; i < crowded; ++i) here += crowdAt[i] * sr < now + kStep; in = crowdNow; crowdNow += (std::sqrt((float)here / crowded) - crowdNow) * .3f; by = (crowdNow - in) / kStep; }
        for (int c = 0; c < cymbals; ++c) { float g = cymbalLevel[c] * in; const float up_ = cymbalLevel[c] * by; for (int i = 0; i < kStep; ++i, g += up_) { float a, b; cymbal[c].get(a, b); l[i] += g * a; r[i] += g * b; } }
        for (int i = 0; i < kStep; ++i) mono[i] = .5f * (l[i] + r[i]);
        const float *tl = ear[1][0], *tr = ear[1][1]; for (int i = 0; i < kStep; ++i) { l[i] += tl[i]; r[i] += tr[i]; } if (reeds && !hornRest) horns(l, r); if (listening) { float* h = heardLately.data() + kHop + hopAt; for (int i = 0; i < kStep; ++i) h[i] = .5f * (l[i] + r[i]); }
        if (tapCount) echoes(mono, l, r); // a steady note's echoes would comb it, some semitones loud and others gone: the strike's are enough, so the solid tones have none
        { const float g0 = 1 + punch, g1 = 1 + punch * punchK; punch *= punchK; float g = g0; const float by = (g1 - g0) / kStep; for (int i = 0; i < kStep; ++i, g += by) { l[i] *= g; r[i] *= g; } }
        { const float *a = tail[0].data() + hopAt, *b = tail[1].data() + hopAt; const float t0 = now * gapK, t1 = (now + kStep) * gapK; if (gapBy != 0 && t0 < 3.5f) { float g = 1 - gapBy * std::exp(-t0 * t0); const float by = (1 - gapBy * std::exp(-t1 * t1) - g) / kStep; for (int i = 0; i < kStep; ++i, g += by) { l[i] += g * a[i]; r[i] += g * b[i]; } } else for (int i = 0; i < kStep; ++i) { l[i] += a[i]; r[i] += b[i]; } }
        mix(l, r);
        for (auto& e : ear) for (auto& s : e) { std::copy(s + kStep, s + kStep + kEars, s); std::fill(s + kEars, s + kEars + kStep, 0.f); }
        now += kStep; hopAt += kStep;
    }
    void echoes(const float* mono, float* l, float* r) { // four of them at a time, four samples at a time
        if (lineAt + kStep > (int)line.size()) { std::copy(line.begin() + lineAt - kReach, line.begin() + lineAt, line.begin()); lineAt = kReach; }
        float* in = line.data() + lineAt; std::copy(mono, mono + kStep, in); stageCut[0].run(in, kStep); stageCut[1].run(in, kStep); lineAt += kStep;
        F4 most(0.f); for (int i = 0; i < kStep; i += 4) most = max4(most, engine::abs4(F4::load(in + i))); alignas(16) float q[4]; most.store(q); quiet = std::max(std::max(q[0], q[1]), std::max(q[2], q[3])) > 1e-5f ? 0 : quiet + kStep; if (quiet > kReach) return; // the hit is over, and so are its echoes
        for (int g = 0; g < tapCount; g += 4) {
            const float *a = in - tap[g], *b = in - tap[g + 1], *c = in - tap[g + 2], *d = in - tap[g + 3]; const F4 k = F4::load(tapK + g), k1 = F4(1.f) - k, k2 = k1 * k1, k3 = k2 * k1, k4 = k2 * k2, gl = F4::load(tapL + g), gr = F4::load(tapR + g); F4 z = F4::load(tapZ + g);
            for (int i = 0; i < kStep; i += 4) {
                F4 x0 = F4::load(a + i), x1 = F4::load(b + i), x2 = F4::load(c + i), x3 = F4::load(d + i); turn4(x0, x1, x2, x3); const F4 u0 = k * x0, u1 = k * x1 + k1 * u0, u2 = k * x2 + k1 * u1, u3 = k * x3 + k1 * u2, y0 = u0 + k1 * z, y1 = u1 + k2 * z, y2 = u2 + k3 * z; z = u3 + k4 * z;
                (F4::load(l + i) + sums4(y0 * gl, y1 * gl, y2 * gl, z * gl)).store(l + i); (F4::load(r + i) + sums4(y0 * gr, y1 * gr, y2 * gr, z * gr)).store(r + i);
            }
            z.store(tapZ + g);
        }
    }
    void mix(float* l, float* r) { // the desk
        alignas(16) float ll[kStep], lr[kStep], m[kStep], d[kStep], w[kStep]; std::copy(l, l + kStep, ll); std::copy(r, r + kStep, lr); split[0].run(ll, kStep); split[1].run(lr, kStep);
        for (int i = 0; i < kStep; i += 4) { const F4 a = F4::load(l + i) - F4::load(ll + i), b = F4::load(r + i) - F4::load(lr + i); a.store(l + i); b.store(r + i); alignas(16) float t[4]; (a * a + b * b).store(t); const float p = .125f * (t[0] + t[1] + t[2] + t[3]); press += (p > press ? upK : downK) * (p - press); }
        if (heard) heard->top = std::max(heard->top, press);
        const float want = press > limit ? std::pow(press / limit, squeeze) : 1.f; ramp(l, r, gain, want); gain = want;
        if (heard) heard->peak = std::max(heard->peak, loudest(l, r));
        const float in = hot * at.into; clip(l, lastL, lastS[0], in, back); clip(r, lastR, lastS[1], in, back); rumble[0].run(l, kStep); rumble[1].run(r, kStep);
        add(l, ll, back * in); add(r, lr, back * in); // what went through the clip comes back turned a little against the lows that went round it: the skins' deepest notes lose 2 to 5 dB, and the boom has that room to itself
        if (desk.dark > 0) { dark[0].run(l, kStep); dark[1].run(r, kStep); } // a softer strike stays on the skin longer, and shakes the highs less
        if (topped && noise4[0].rest > 0) { // the longest come first: when those are over, all are
            alignas(16) float a[4 * kStep] = {}, b[4 * kStep] = {}; for (int i = 0; i < topped; ++i) strokes(noise4[i], a, b); addFours(l, a); addFours(r, b); }
        if (heard) heard->over = std::max(heard->over, loudest(l, r));
        if (finHot > 1) { const float g = finHot / at.over; clip(l, finL, finS[0], g, at.over * finBack); clip(r, finR, finS[1], g, at.over * finBack); } // the strike's peaks rounded once more, together with its crack
        const F4 half(.5f); for (int i = 0; i < kStep; i += 4) { const F4 a = half * F4::load(l + i), b = half * F4::load(r + i); (a + b).store(m + i); (a - b).store(d + i); }
        floor.run(m, kStep); alignas(16) float bare[kStep]; if (heard) { std::copy(m, m + kStep, bare); heard->mid.run(bare, kStep); } add(m, sub, 1); mid.run(m, kStep); if (wideBy != 0) { std::copy(d, d + kStep, w); side[0].run(w, kStep); add(d, w, wideBy); } side[1].run(d, kStep); side[2].run(d, kStep); // the sides end over 100 Hz, so the bass stands in the middle
        float* o[2] = {times > 1 ? halfOut[0] : out[0], times > 1 ? halfOut[1] : out[1]}; const F4 g(at.out); for (int i = 0; i < kStep; i += 4) { const F4 a = F4::load(m + i), b = F4::load(d + i); (g * (a + b)).store(o[0] + i); (g * (a - b)).store(o[1] + i); }
        if (heard) { heard->out = std::max(heard->out, loudest(o[0], o[1])); for (int i = 0; i < kStep; ++i) heard->body = std::max(heard->body, at.out * (std::fabs(bare[i]) + std::fabs(d[i]))); }
        if (times > 1) for (int c = 0; c < 2; ++c) { if (times == 2) up[c].twice(halfOut[c], out[c], kStep, 0); else { float t[2 * kStep]; up[c].twice(halfOut[c], t, kStep, 0); up[c].twice(t, out[c], 2 * kStep, 1); } }
    }
    // small things done to a step of samples
    static void add(float* to, const float* x, float level) { const F4 g(level); for (int i = 0; i < kStep; i += 4) (F4::load(to + i) + g * F4::load(x + i)).store(to + i); }
    static void addFours(float* to, const float* x) { for (int i = 0; i < kStep; i += 4, x += 16) (F4::load(to + i) + sums4(F4::load(x), F4::load(x + 4), F4::load(x + 8), F4::load(x + 12))).store(to + i); }
    static void ramp(float* l, float* r, float from, float to) { const float by = (to - from) / kStep; alignas(16) const float first[4] = {from + by, from + 2 * by, from + 3 * by, from + 4 * by}; F4 g = F4::load(first); const F4 on(4 * by); for (int i = 0; i < kStep; i += 4, g = g + on) { (F4::load(l + i) * g).store(l + i); (F4::load(r + i) * g).store(r + i); } }
    static float loudest(const float* l, const float* r) { float m = 0; for (int i = 0; i < kStep; ++i) m = std::max(m, std::max(std::fabs(l[i]), std::fabs(r[i]))); return m; }
    struct Up { float z[2][16] = {}; // twice the rate: the samples stay, and one more between each two is worked out from the eight on either side
        void twice(const float* x, float* y, int n, int stage) { static constexpr float h[8] = {.6331f, -.2024f, .1127f, -.0697f, .0434f, -.0258f, .0139f, -.0065f}; float* q = z[stage]; for (int i = 0; i < n; ++i) { for (int k = 0; k < 15; ++k) q[k] = q[k + 1]; q[15] = x[i]; float v = 0; for (int k = 0; k < 8; ++k) v += h[k] * (q[7 - k] + q[8 + k]); y[2 * i] = q[7]; y[2 * i + 1] = v; } } };

    float sr = 48000; int times = 1, now = 0, pos = 0, hopAt = 0, frames = 0, idle = 0; const Fft* fft = nullptr; const float* noise = nullptr; uint32_t wander = 1; Way melt{}; float lowEdge = 0;
    std::vector<Four> four; Four none{}; int fours = 0, many[2][2 * kPlaces] = {}; uint8_t list[2][2 * kPlaces][kFours] = {}; float ear[2][2][kStep + kEars] = {}, deepEar[2][2][kDeepLine] = {}, fill[8][4] = {}; int deepLeft[2] = {};
    alignas(16) float slowK[kMelts] = {}, slowG[kMelts] = {}, slowA[kMelts] = {}, slowB[kMelts] = {}, slowC[kMelts] = {}, slowD[kMelts] = {}, slowX[kMelts] = {}, slowY[kMelts] = {}, slowWas[kMelts] = {}, meltBy[kMelts] = {}, meltT[kMelts] = {}, meltTo[kMelts] = {}, meltPow[kMelts] = {}, meltMost[kMelts] = {}, meltLog[kMelts] = {}, meltR[kMelts] = {}, meltI[kMelts] = {}, deepR[kMelts] = {}, deepI[kMelts] = {}; int melts = 0;
    Lane lane[kPending] = {}; int laneCount = 0, noises = 0, topped = 0; Noise4 noise4[kLanes / 4 + 2] = {};
    Boom booms[kBooms] = {}; Low4 low[kBooms / 4] = {}; int boomCount = 0; float sub[kStep] = {}, sawFrom = 0, sawTo = 0, sawHazy = 0; Saw4 saws[kSaws / 4] = {}; int sawCount = 0, sawMelt[2] = {-1, -1}; Fast2 sawCut[4];
    BronzeBank cymbal[2]; BronzeKind plate[2] = {}; float cymbalLevel[2] = {}; int cymbals = 0, crowded = 0; float crowdAt[16] = {}, crowdNow = 0;
    static constexpr int kWinds = 3; Wind blow[kWinds]; Svf blowF[4 * kWinds]; float blowL[kWinds] = {}, blowR[kWinds] = {}; int winds = 0;
    Horn horned; int reeds = 0; alignas(16) float reedHz[kReeds] = {}, reedX[kReeds] = {}, reedM[kReeds] = {}, reedOff[kReeds] = {}, reedL[kReeds] = {}, reedR[kReeds] = {}; Svf hornF[16]; float hornLast[2] = {}, hornRoot[2] = {1, 1}, hornShake = 0, hornTurn = 0, hornSway = 0, hornAmp = 0; bool hornRest = false; static constexpr int kPast = 1024; float hornGate = .5f, hornRing = 0, hornLook[2] = {}, hornHeld[2] = {}, hornPast[2][kPast] = {}; int hornLate = 0;
    int tapCount = 0, tap[kTaps] = {}, lineAt = kReach; alignas(16) float tapK[kTaps] = {}, tapL[kTaps] = {}, tapR[kTaps] = {}, tapZ[kTaps] = {}; Fast2 stageCut[2]; int quiet = 0; std::vector<float> line;
    Zone zone[kZones] = {}; int zones = 0; bool ownOn = false, listening = true; float ownColour = .5f, slowShare = .1f, middle = 1, gapBy = 0, gapK = 0; std::vector<float> fall1, fall2, share, level1, level2, cut, apart, power, re, im, arch, heardLately, tail[2], e2, p[4]; std::vector<double> upTo;
    Desk desk; Level at; Fast2 split[2], rumble[2], dark[2], side[3], mid, floor; float press = 0, gain = 1, limit = 1, squeeze = 0, upK = 0, downK = 0, hot = 1, back = 1, finHot = 1, finBack = 1, lastL = 0, lastR = 0, lastS[2] = {1, 1}, finL = 0, finR = 0, finS[2] = {1, 1}, punch = 0, punchK = 0, wideBy = 0;
    float out[2][kStep * 4] = {}, halfOut[2][kStep] = {}; Up up[2];
};

} // namespace nb
