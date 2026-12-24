// The effects, in an order the user chooses. Each one is skipped while its mix is at zero.
#pragma once
#include <array>
#include <atomic>
#include <complex>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <new>
#include "Compressor.h"
#include "Voice.h"

namespace engine {

struct Line { // delay line with interpolated reads
    struct Free { void operator()(float* p) const { std::free(p); } };
    std::unique_ptr<float[], Free> b; int w = 0, mask = 0; bool used = false; // the system hands out calloc's memory as it is touched, so an effect that is off costs almost none
    void size(int n) { int s = 1; while (s < n + 4) s <<= 1; if (b && mask == s - 1) { clear(); w = 0; return; } b.reset((float*)std::calloc(s, sizeof(float))); if (!b) throw std::bad_alloc(); mask = s - 1; w = 0; used = false; }
    void clear() { if (used) std::memset(b.get(), 0, (mask + 1) * sizeof(float)); used = false; }
    void push(float x) { used = true; b[w] = x; w = (w + 1) & mask; }
    float at(int d) const { return b[(w - d) & mask]; } // d = 1 is the newest sample
    float read(float d) const { const int i = (int)d; const float f = d - i; return at(i) + (at(i + 1) - at(i)) * f; }
};

struct Lanes { // eight channels side by side, read at eight different distances
    static constexpr int kN = 8; std::unique_ptr<float[], Line::Free> b; int w = 0, mask = 0; bool used = false;
    void size(int n) { int s = 1; while (s < n + 2) s <<= 1; if (b && mask == s - 1) { clear(); w = 0; return; } b.reset((float*)std::calloc((size_t)s * kN, sizeof(float))); if (!b) throw std::bad_alloc(); mask = s - 1; w = 0; used = false; }
    void clear() { if (used) std::memset(b.get(), 0, (size_t)(mask + 1) * kN * sizeof(float)); used = false; }
    void push(F4 x, F4 y) { used = true; float* at = b.get() + (size_t)w * kN; x.store(at); y.store(at + 4); w = (w + 1) & mask; }
    float at(int lane, int d) const { return b[(size_t)((w - d) & mask) * kN + lane]; }
};

// ---- equalizer: low cut, low shelf, two bells, high shelf, high cut. The window draws its curve with the same numbers.
struct EqBand { // one state-variable stage; out = x * m0 + band * m1 + low * m2
    float a1 = 1, a2 = 0, a3 = 0, m0 = 1, m1 = 0, m2 = 0, g = 0, k = 1;
    enum Type { LowCut, LowShelf, Bell, HighShelf, HighCut };
    static EqBand make(int type, float hz, float db, float q, float sr) {
        EqBand b; const float A = std::pow(10.f, db / 40); b.g = std::tan(3.14159265f * std::min(hz, .49f * sr) / sr); b.k = 1 / q;
        switch (type) {
            case LowCut: b.m1 = -b.k; b.m2 = -1; break; case HighCut: b.m0 = 0; b.m2 = 1; break;
            case Bell: b.k = 1 / (q * A); b.m1 = b.k * (A * A - 1); break;
            case LowShelf: b.g /= std::sqrt(A); b.m1 = b.k * (A - 1); b.m2 = A * A - 1; break;
            default: b.g *= std::sqrt(A); b.m0 = A * A; b.m1 = b.k * (1 - A) * A; b.m2 = 1 - A * A; }
        b.a1 = 1 / (1 + b.g * (b.g + b.k)); b.a2 = b.g * b.a1; b.a3 = b.g * b.a2; return b;
    }
    float gainAt(float hz, float sr) const { // how much it lifts or cuts a steady tone
        const std::complex<float> s(0, std::tan(3.14159265f * std::min(hz, .4999f * sr) / sr) / g), d = s * s + k * s + 1.f; return std::abs(m0 + m1 * s / d + m2 / d); }
};
constexpr int kEqBands = 8; // the cuts are two stages each, 24 dB per octave
inline bool eqActive(const float* v) { return v[EOn] > .5f && (v[ELoCut] > 10.5f || v[EHiCut] < 19900 || std::fabs(v[ELoG]) > .02f || std::fabs(v[E1G]) > .02f || std::fabs(v[E2G]) > .02f || std::fabs(v[EHiG]) > .02f); }
// Fills the stages in use and returns how many there are.
inline int eqStages(const float* v, float sr, EqBand* b, int* slots) { // "slots", not "id": the Mac window compiles this as Objective-C++
    int n = 0; auto add = [&](int slot, int type, float hz, float db, float q) { slots[n] = slot; b[n++] = EqBand::make(type, hz, db, q, sr); };
    if (v[ELoCut] > 10.5f) { add(0, EqBand::LowCut, v[ELoCut], 0, .5412f); add(1, EqBand::LowCut, v[ELoCut], 0, 1.3066f); }
    if (std::fabs(v[ELoG]) > .02f) add(2, EqBand::LowShelf, v[ELoF], v[ELoG], .7071f);
    if (std::fabs(v[E1G]) > .02f) add(3, EqBand::Bell, v[E1F], v[E1G], v[E1Q]);
    if (std::fabs(v[E2G]) > .02f) add(4, EqBand::Bell, v[E2F], v[E2G], v[E2Q]);
    if (std::fabs(v[EHiG]) > .02f) add(5, EqBand::HighShelf, v[EHiF], v[EHiG], .7071f);
    if (v[EHiCut] < 19900) { add(6, EqBand::HighCut, v[EHiCut], 0, .5412f); add(7, EqBand::HighCut, v[EHiCut], 0, 1.3066f); }
    return n;
}

enum Fx { FxDistort, FxPhaser, FxChorus, FxDelay, FxReverb, FxComp, FxEq, kNumFx };
using FxOrder = std::array<uint8_t, kNumFx>;
constexpr FxOrder kFxDefault = {FxDistort, FxPhaser, FxChorus, FxDelay, FxReverb, FxEq, FxComp};
constexpr int kNumFx13 = 6; // there was no equalizer up to 1.3
// Completes an order in which some effects are missing: the equalizer goes before a compressor at the end, else last.
inline FxOrder fillOrder(const uint8_t* some, int n) {
    FxOrder o{}; int at = 0; unsigned seen = 0; for (int i = 0; i < n && at < kNumFx; ++i) if (some[i] < kNumFx && !(seen >> some[i] & 1)) { o[at++] = some[i]; seen |= 1u << some[i]; }
    for (int f = 0; f < kNumFx; ++f) if (!(seen >> f & 1)) { int to = at; if (f == FxEq && at && o[at - 1] == FxComp) --to; for (int j = at; j > to; --j) o[j] = o[j - 1]; o[to] = (uint8_t)f; ++at; }
    return o;
}
inline bool validOrder(const FxOrder& o) { unsigned seen = 0; for (uint8_t f : o) { if (f >= kNumFx || seen >> f & 1) return false; seen |= 1u << f; } return true; }
inline uint32_t packOrder(const FxOrder& o) { uint32_t u = 0; for (int i = 0; i < kNumFx; ++i) u |= (uint32_t)o[i] << (4 * i); return u; }
inline FxOrder unpackOrder(uint32_t u) { FxOrder o; for (int i = 0; i < kNumFx; ++i) o[i] = u >> (4 * i) & 15; return o; }

class Effects {
public:
    std::atomic<uint32_t> order{packOrder(kFxDefault)};
    Compressor comp;
    static float curveAt(int type, float drive, float x) { // what a distortion does to a level, for the picture: -1..1 in, about -1..1 out
        const float g = 1.2f * std::exp2(drive * 6); switch (type) {
            case Crush: { const float q = std::exp2(6.5f - 6.2f * drive); return std::floor(x * q + .5f) / q; } case LoFi: { const float q = std::exp2(5 - 4 * drive); return std::tanh(1.4f * (std::floor(x * q) + .5f) / q); }
            case Console: return shape(Console, x * .8f * std::exp2(drive * 2.5f)) * loudness(Console, drive); case Transformer: return (1.3f * shape(Transformer, x * g * .6f)) * loudness(Transformer, drive);
            case Exciter: return (x + (.2f + .6f * drive) * shape(Exciter, x * g * .35f)) * loudness(Exciter, drive); case Rectify: return shape(Rectify, x * g * .6f) * loudness(Rectify, drive);
            case Bias: return shape(Bias, x * 3.2f * (1 - .6f * drive)) * loudness(Bias, drive); case Squash: return shape(Squash, x * g * .4f) * loudness(Squash, drive);
            case CleanAmp: case CrunchAmp: case LeadAmp: case BassAmp: { const AmpVoice& a = kAmps[type - CleanAmp]; return shape(Tube, x * a.gain * std::exp2(drive * a.span) * .5f) * 1.2f; }
            case Over: return .75f * shape(Over, x * g * 1.6f); case Tape: return shape(Tape, x * g * 1.4f); case Fuzz: return shape(Fuzz, x * g * 1.5f); case Zigzag: return shape(Zigzag, x * g * .8f) * .8f; case Octave: return shape(Octave, x * g) * .7f; case Fold: return shape(Fold, x * g) * .9f; default: return shape(type, x * g); } }
    void settle() { now = unpackOrder(order); dip = 1; } // silent: take a new order at once
    void wake() { settle(); rested = true; } // the first note after a rest: nothing glides over from the sound before it

    void prepare(double rate) {
        sr = (float)rate;
        for (auto& l : ch) l.size((int)(.05f * sr));
        for (auto& l : dl) l.size((int)(4.1f * sr));
        { int n = 2048; while (n < .0264f * sr) n *= 2; if (n != cabLen) { cabLen = n; for (auto& l : cabLine) l.assign(n, 0.f); cabPos = 0; } }
        static const float ms[8] = {31.7f, 37.3f, 41.9f, 47.1f, 53.9f, 59.3f, 67.1f, 73.7f}, ms2[8] = {34.9f, 39.7f, 44.3f, 50.7f, 56.9f, 63.1f, 70.3f, 78.9f};
        for (int i = 0; i < 8; ++i) { base[i] = ms[i] * .001f * sr; rv[i].size((int)(base[i] * 1.7f) + 64); base2[i] = ms2[i] * .001f * sr; rv2[i].size((int)(base2[i] * 1.7f) + 64); }
        for (int k = 0; k < kRounds; ++k) diff[k].size((int)(kSpan[k] * 1.65f * .001f * sr) + 2);
        pre[0].size((int)(.03f * sr)); pre[1].size((int)(.03f * sr)); comp.prepare(rate);
        flush();
    }
    void flush() {
        for (int f = 0; f < kNumFx; ++f) empty(f);
        cabKind = -1; // the cabinet starts afresh too
        rested = true;
    }
    void empty(int f) { // one effect forgets what went through it
        auto zero = [](auto&... a) { ((a[0] = a[1] = 0), ...); };
        switch (f) {
            case FxDistort: zero(dx, dF, dDc, dHp, dPre, dPost, dHold, dNext, dTone, dTone2); dType = -1; break; // the next block starts its memory afresh: its curve integral is not 0 at 0 for every type
            case FxPhaser: zero(phFb); for (auto& s : apz) for (float& x : s) x = 0; break;
            case FxChorus: for (auto& l : ch) l.clear(); for (float& x : chLp) x = 0; for (float& x : chAt) x = -1; break;
            case FxDelay: for (auto& l : dl) l.clear(); zero(dlLp, dlHp); for (auto& c : echo) for (Echo& e : c) e = Echo(); dlNow = -1; break;
            case FxReverb: for (auto& l : rv) l.clear(); for (auto& l : diff) l.clear(); for (auto& l : pre) l.clear(); for (float& x : lp) x = 0; for (auto& q : rvShelf) q[0] = q[1] = 0; zero(rvIn, rvCut); rvFresh = true; wasDense = false; break;
            case FxEq: for (auto& z : eqZ) z = {}; break;
            default: comp.reset();
        }
    }

    void process(float* L, float* R, int n, const Patch& p, double bpm) {
        const float* v = p.v; even = p.clean;
        // mixes glide, so automation and preset changes do not click. After silence they are there at once (1.17): until then the first note after another preset was picked came in without its effects,
        // up to 5 dB softer or louder than the next ones for its first 25 ms
        auto ease = [&](float& m, float target) { m += (target - m) * (1 - std::exp(-n / (.01f * sr))); if (m < 1e-4f && target == 0) m = 0; return m; };
        static const int mixes[kNumFx13] = {DistMix, PhMix, ChMix, DlMix, RvMix, CMix}; bool any = false, off[kNumFx]; for (int f = 0; f < kNumFx; ++f) off[f] = mx[f] <= 0; if (rested) { rested = false; if (p.clean) { for (int f = 0; f < kNumFx13; ++f) mx[f] = v[mixes[f]]; mx[FxEq] = eqActive(v) ? 1.f : 0.f; comp.wake(v[CMix] > 0); } }
        for (int f = 0; f < kNumFx13; ++f) any |= ease(mx[f], v[mixes[f]]) > 0;
        any |= ease(mx[FxEq], eqActive(v) ? 1.f : 0.f) > 0; if (mx[FxEq] > .9999f) mx[FxEq] = 1;
        // An effect stands still while its mix is at nothing. When it goes on it starts empty (1.17): until then a delay or a reverb that was automated up from 0 first played the echoes of whatever had sounded when it was last on
        if (p.clean) for (int f = 0; f < kNumFx; ++f) if (off[f] && mx[f] > 0 && f != FxComp) empty(f);
        const uint32_t want = order; const bool change = want != packOrder(now); if (change && !any) settle();
        for (uint8_t f : now) {
            if (f == FxComp) { comp.process(L, R, n, v, v[CMix] > 0 || mx[f] > 0, mx[f]); continue; }
            if (f == FxDistort) { ampGate = familyOf((int)v[InsModel]) == FamGuitar && GuitarKind::kind((int)v[InsModel]).electric > 0; if (mx[f] > 0) { if ((int)v[InsModel] == MBass) driveBass(L, R, n, v, mx[f]); else distort(L, R, n, (int)v[DistType], v[DistDrive], v[DistTone], mx[f]); } cabinet(L, R, n, v); continue; } // an electric guitar's speaker sits right after its amp
            if (mx[f] <= 0) continue;
            switch (f) {
                case FxPhaser: phase(L, R, n, v[PhRate], v[PhDepth], v[PhFeed], v[PhPan], mx[f]); break;
                case FxChorus: chorus(L, R, n, (int)v[ChType], v[ChRate], v[ChDepth], mx[f]); break;
                case FxDelay: delay(L, R, n, v, mx[f], bpm); break;
                case FxEq: equalize(L, R, n, v, mx[f]); break;
                default: reverb(L, R, n, v[RvSize], v[RvDecay], v[RvDamp], v[RvAir], mx[f], swayOf((int)v[InsModel], v[RvDecay]), familyOf((int)v[InsModel]) == FamPiano);
            }
        }
        if (change || dip < 1) { // a new order takes over in a 5 ms dip, so it never clicks
            const float d = n / (.005f * sr), next = std::clamp(dip + (change ? -d : d), 0.f, 1.f); for (int i = 0; i < n; ++i) { const float g = dip + (next - dip) * (i + 1) / n; L[i] *= g; R[i] *= g; } dip = next; if (change && dip <= 0) now = unpackOrder(want);
        }
    }

    bool rested = true; // nothing has sounded yet, or not for a while
    float sendTo = 1; // how much of the sound goes into the echo: 1, except that a dub lick opens it for one chop at a time (1.16)
    // `drift`: how far the echoes sway, which keeps a long tail from ringing like metal. A room's echoes stand still around a string that rings (1.16): moving ones detune it by up
    // to two cents and make a piano or a guitar shimmer like a chorus. Around a guitar only a hall, from a second and a half up, starts to move. Around an acoustic piano nothing does,
    // apart from a trace in the longest halls. `dense`: a piano's room has twice as many echoes in place of the sway, or its long tail would ring on a few pitches.
    static float swayOf(int model, float decay) { return familyOf(model) == FamGuitar ? std::clamp((decay - 1.5f) / 2.5f, 0.f, 1.f) : familyOf(model) == FamPiano ? std::clamp((decay - 3.5f) / 8, 0.f, .25f) : 1.f; }
    void reverb(float* L, float* R, int n, float size, float decay, float damp, float air, float mix, float drift = 1, bool dense = false) {
        // Air: a low shelf on the reverb alone, down to -30 dB, its corner moving from 200 to 500 Hz
        const bool shelf = air > .001f; const float A = std::pow(10.f, -.75f * air), sg = std::tan(3.14159265f * 200 * std::exp2(1.32f * air) / sr) / std::sqrt(A), sa = 1 / (1 + sg * (sg + 1.4142f)), m1 = 1.4142f * (A - 1), m2 = A * A - 1;
        const float sc = .4f + 1.2f * size, a = 1 - std::exp(-6.2832f * (14000 * std::exp2(-damp * 3.6f)) / sr), soft = 1 - std::exp(-6.2832f * std::min(9000 * std::exp2(-damp * 1.9f), .45f * sr) / sr), rumble = 6.2832f * 35 / sr;
        if (rvFresh) rvSize = sc;
        rvSize += (sc - rvSize) * .02f;
        // where every echo of the spreading rounds falls: one per eighth of the span. While Size moves they walk there sample by sample.
        static const float place[kRounds][8] = {{.052f, .187f, .334f, .441f, .588f, .672f, .851f, .964f}, {.031f, .214f, .289f, .467f, .541f, .738f, .806f, .991f}, {.083f, .146f, .371f, .402f, .617f, .693f, .874f, .942f}};
        for (int k = 0; k < kRounds; ++k) for (int j = 0; j < 8; ++j) { const int to = std::max(1, (int)(place[k][(j * 5 + 3 * k) & 7] * kSpan[k] * sc * .001f * sr)); int& d = reach[k][j]; d = rvFresh ? to : d + (to > d) - (to < d); }
        { const int to = (int)((3 + 9 * size) * .001f * sr) + 1; rvPre = rvFresh ? to : rvPre + (to > rvPre) - (to < rvPre); }
        float len[8], g[8], add[8]; rvPos += .41f * n / sr; rvPos -= std::floor(rvPos); rvPos2 += .67f * n / sr; rvPos2 -= std::floor(rvPos2);
        const float s1 = std::sin(6.2832f * rvPos), c1 = std::cos(6.2832f * rvPos), s2 = std::sin(6.2832f * rvPos2), c2 = std::cos(6.2832f * rvPos2), sway[8] = {s1, c2, -c1, -s2, c1, s2, -s1, -c2};
        for (int i = 0; i < 8; ++i) { const float to = base[i] * rvSize + sway[i] * .00034f * drift * sr; if (rvFresh) rvLen[i] = to; len[i] = rvLen[i]; add[i] = (to - rvLen[i]) / n; rvLen[i] = to; g[i] = std::pow(10.f, -3 * base[i] * rvSize / (decay * sr)); }
        float len2[8], g2[8]; if (dense) { if (!wasDense) { for (auto& l : rv2) l.clear(); std::fill(lp2, lp2 + 8, 0.f); } for (int i = 0; i < 8; ++i) { len2[i] = base2[i] * rvSize - sway[i] * .00034f * drift * sr; g2[i] = std::pow(10.f, -3 * base2[i] * rvSize / (decay * sr)); } } wasDense = dense;
        rvFresh = false; static const float turn1[4] = {1, -1, -1, 1}, turn2[4] = {-1, -1, 1, 1}; const F4 t1 = F4::load(turn1), t2 = F4::load(turn2);
        for (int i = 0; i < n; ++i) {
            pre[0].push(L[i]); pre[1].push(R[i]); float x[2] = {pre[0].at(rvPre), pre[1].at(rvPre)};
            for (int c = 0; c < 2; ++c) { rvIn[c] += (x[c] - rvIn[c]) * soft; rvCut[c] += (rvIn[c] - rvCut[c]) * rumble; x[c] = rvIn[c] - rvCut[c]; }
            alignas(16) const float in[4] = {x[0], x[1], x[0], x[1]}; F4 p = F4::load(in), q = p * t1;
            for (int k = 0; k < kRounds; ++k) {
                diff[k].push(p, q); const int* d = reach[k]; const Lanes& b = diff[k];
                alignas(16) const float u[8] = {b.at(0, d[0]), b.at(1, d[1]), b.at(2, d[2]), b.at(3, d[3]), b.at(4, d[4]), b.at(5, d[5]), b.at(6, d[6]), b.at(7, d[7])};
                p = F4::load(u); q = F4::load(u + 4); mix8(p, q); if (k & 1) p = p * t2, q = q * t1; else p = p * t1, q = q * t2;
            }
            alignas(16) float e[8], s[8]; p.store(e); q.store(e + 4);
            for (int j = 0; j < 8; ++j) { const float d = rv[j].read(len[j]); len[j] += add[j]; lp[j] += (d - lp[j]) * a; s[j] = lp[j] * g[j]; }
            alignas(16) float s2[8]; if (dense) for (int j = 0; j < 8; ++j) { const float d = rv2[j].read(len2[j]); lp2[j] += (d - lp2[j]) * a; s2[j] = lp2[j] * g2[j]; }
            float w[2] = {s[0] - s[2] + s[4] - s[6] + (e[0] + e[3] - e[4] + e[7]) * .4f, s[1] - s[3] + s[5] - s[7] + (e[1] - e[2] + e[5] + e[6]) * .4f};
            if (dense) w[0] += s2[1] - s2[3] + s2[4] - s2[6], w[1] += s2[0] - s2[2] + s2[7] - s2[5];
            if (shelf) for (int c = 0; c < 2; ++c) { float* z = rvShelf[c]; const float v3 = w[c] - z[1], v1 = sa * (z[0] + sg * v3), v2 = z[1] + sg * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; w[c] += m1 * v1 + m2 * v2; }
            p = F4::load(s); q = F4::load(s + 4); mix8(p, q); p.store(s); q.store(s + 4);
            if (dense) { F4 p2 = F4::load(s2), q2 = F4::load(s2 + 4); mix8(p2, q2); const F4 h(.70710678f); const F4 a1 = (p + p2) * h, b1 = (q + q2) * h, a2 = (p - p2) * h, b2 = (q - q2) * h; a1.store(s); b1.store(s + 4); a2.store(s2); b2.store(s2 + 4);
                for (int j = 0; j < 8; ++j) rv[j].push(s[j] + e[j] * .35355f), rv2[j].push(s2[j] + e[7 - j] * (j & 1 ? -.35355f : .35355f)); }
            else for (int j = 0; j < 8; ++j) rv[j].push(s[j] + e[j] * .5f);
            L[i] += (w[0] * kRoom - .35f * L[i]) * mix; R[i] += (w[1] * kRoom - .35f * R[i]) * mix;
        }
    }

private:
    void equalize(float* L, float* R, int n, const float* v, float mix) {
        EqBand b[kEqBands]; int id[kEqBands]; const int stages = eqStages(v, sr, b, id); unsigned used = 0; alignas(16) float x[4] = {};
        for (int s = 0; s < stages; ++s) used |= 1u << id[s];
        for (int s = 0; s < kEqBands; ++s) if (!(used >> s & 1)) eqZ[s] = {}; // a stage that went flat starts clean next time
        for (int i = 0; i < n; ++i) {
            x[0] = L[i]; x[1] = R[i]; F4 y = F4::load(x); const F4 two(2.f);
            for (int s = 0; s < stages; ++s) { const EqBand& c = b[s]; EqState& z = eqZ[id[s]]; const F4 v3 = y - z.q, v1 = F4(c.a1) * z.p + F4(c.a2) * v3, v2 = z.q + F4(c.a2) * z.p + F4(c.a3) * v3; z.p = two * v1 - z.p; z.q = two * v2 - z.q; y = F4(c.m0) * y + F4(c.m1) * v1 + F4(c.m2) * v2; }
            alignas(16) float o[4]; y.store(o); L[i] += (o[0] - L[i]) * mix; R[i] += (o[1] - R[i]) * mix;
        }
    }
    struct EqState { F4 p{0.f}, q{0.f}; } eqZ[kEqBands];

    // ---- distortion. Every curve is applied through its antiderivative, which keeps aliasing down without oversampling.
    enum Dist { Warm, Hard, Fold, Tube, Tape, Diode, Over, Fuzz, Octave, Zigzag, Crush, LoFi, Console, Transformer, Exciter, Rectify, Bias, Squash, CleanAmp, CrunchAmp, LeadAmp, BassAmp };
    static double lncosh(double x) { const double a = std::fabs(x); return a + std::log1p(std::exp(-2 * a)) - .69314718056; }
    static constexpr float kBias = .6f, kBiasT = .53704957f;                         // tube: tanh around an off-centre point
    static constexpr float kGap = .05f, kTop = .55f, kLow = .4f, kDeep = .62f;       // fuzz: a dead spot, then steep, clipping lower on one side
    static constexpr float kHalf = 1.5707963f, kStarve = .85f, kCross = .3f, kBack = .15f; // console: a sine up to its top. bias: the middle starved. rectify: the lower half held back
    static float shape(int t, float x) {
        switch (t) {
            case Warm: case Over: return std::tanh(x);
            case Hard: return std::clamp(x, -1.f, 1.f);
            case Fold: return std::sin(x * 1.5f);
            case Tube: case CleanAmp: case CrunchAmp: case LeadAmp: case BassAmp: return std::tanh(x + kBias) - kBiasT;
            case Tape: return x / std::sqrt(1 + x * x);
            case Diode: return x >= 0 ? -std::expm1(-x) : .5f * std::expm1(2 * x);
            case Fuzz: return x > 0 ? std::clamp((x - kGap) / (kTop - kGap), 0.f, 1.f) : -kDeep * std::clamp((-x - kGap) / (kLow - kGap), 0.f, 1.f);
            case Octave: { const float y = std::tanh(x); return .35f * y + 1.1f * std::fabs(y); }
            case Console: return std::fabs(x) < kHalf ? std::sin(x) : x > 0 ? 1.f : -1.f;
            case Transformer: return x / (1 + std::fabs(x));
            case Exciter: { const float y = std::tanh(x); return y + .3f * y * y; }
            case Rectify: return x > 0 ? std::tanh(x) : kBack * std::tanh(x);
            case Bias: return std::tanh(x) - kStarve * x / (1 + x * x / (kCross * kCross));
            case Squash: return .63661977f * std::atan(1.5707963f * x);
            default: { float r = (x + 1) * .25f; r = 4 * (r - std::floor(r)) - 1; return r <= 1 ? r : 2 - r; } // zigzag
        }
    }
    static double shapeF(int t, double x) {
        const double a = std::fabs(x);
        switch (t) {
            case Warm: case Over: return lncosh(x);
            case Hard: return a < 1 ? .5 * x * x : a - .5;
            case Fold: return -std::cos(x * 1.5) / 1.5;
            case Tube: case CleanAmp: case CrunchAmp: case LeadAmp: case BassAmp: return lncosh(x + kBias) - x * kBiasT;
            case Tape: return std::sqrt(1 + x * x);
            case Diode: return x >= 0 ? x + std::expm1(-x) : -.5 * x + .25 * std::expm1(2 * x);
            case Fuzz: { const double top = x > 0 ? kTop : kLow, w = top - kGap, u = std::clamp(a - kGap, 0., w), area = .5 * u * u / w + std::max(0., a - top); return x > 0 ? area : kDeep * area; }
            case Octave: return .35 * lncosh(x) + (x > 0 ? 1.1 : -1.1) * lncosh(x);
            case Console: return a < kHalf ? 1 - std::cos(x) : a - kHalf + 1;
            case Transformer: return a - std::log1p(a);
            case Exciter: return lncosh(x) + .3 * (x - std::tanh(x));
            case Rectify: return (x > 0 ? 1 : kBack) * lncosh(x);
            case Bias: return lncosh(x) - kStarve * .5 * kCross * kCross * std::log1p(x * x / (kCross * kCross));
            case Squash: { const double k = 1.5707963267948966; return .6366197723675814 * (x * std::atan(k * x) - std::log1p(k * k * x * x) / (2 * k)); }
            default: { double r = (x + 1) * .25; r = 4 * (r - std::floor(r)) - 1; return r <= 1 ? .5 * r * r : 2 * r - .5 * r * r - 1; }
        }
    }
    float bend(int c, int type, float x) { // one sample through the curve
        const float diffx = x - dx[c]; const double F = shapeF(type, x);
        const float y = std::fabs(diffx) > 1e-3f ? float((F - dF[c]) / ((double)x - dx[c])) : shape(type, .5f * (x + dx[c]));
        dx[c] = x; dF[c] = F; return y;
    }
    static float loudness(int type, float d) { // evens out the types, so trying them does not jump
        if (type >= CleanAmp) return 1;
        static const float k[18][3] = {{}, {}, {}, {1.02f, -.36f, .05f}, {1.f, -.4f, .06f}, {1.15f, -.36f, .06f}, {1.22f, -.4f, .03f}, {.72f, -.1f, 0}, {1.22f, -.5f, .2f}, {.85f, 0, 0}, {1.45f, 0, 0}, {1.5f, 0, 0},
                                       {1.26f, 2.15f, -2.26f}, {1.11f, .61f, -1.21f}, {.9f, 6.15f, -4.23f}, {3.32f, -4.59f, 2.23f}, {.53f, .81f, 5.88f}, {2.11f, -2.38f, .94f}};
        return k[type][0] + d * (k[type][1] + d * k[type][2]);
    }
    // The bass's distortion (1.16): the clean bottom goes past it.
    void driveBass(float* L, float* R, int n, const float* v, float mix) {
        for (int i = 0; i < n; i += 64) { const int m = std::min(64, n - i); float dry[2][64]; std::copy(L + i, L + i + m, dry[0]); std::copy(R + i, R + i + m, dry[1]);
            distort(L + i, R + i, m, (int)v[DistType], v[DistDrive], v[DistTone], mix); const float g = 1.2f + 2.4f * v[DistDrive] * mix; bassRig.bottom(dry[0], L + i, m, 0, g, sr); bassRig.bottom(dry[1], R + i, m, 1, g, sr); }
    }
    void distort(float* L, float* R, int n, int type, float drive, float tone, float mix) {
        if (type >= CleanAmp) { if (ampGate && type != CleanAmp) gate(L, R, n); amp(L, R, n, type, drive, tone, mix); return; }
        const float g = 1.2f * std::exp2(drive * 6), out = type == Fold ? .5f : type <= Hard ? .75f / (.6f + .5f * drive) : loudness(type, drive);
        if (type != dType) { dType = type; for (int c = 0; c < 2; ++c) { dF[c] = shapeF(type, dx[c]); dDc[c] = dHp[c] = dPre[c] = dPost[c] = dHold[c] = dNext[c] = 0; } dCount = 0; }
        toneNow += (tone - toneNow) * (1 - std::exp(-n / (.01f * sr))); if (std::fabs(tone - toneNow) < 1e-4f) toneNow = tone;
        const bool toned = toneNow < 1; const float ta = 1 - std::exp(-6.2832f * std::min(.45f * sr, 350 * std::exp2(toneNow * 5.8f)) / sr);
        const float dc = 6.2832f * 12 / sr, hp = 1 - std::exp(-6.2832f * 620 / sr), em = 1 - std::exp(-6.2832f * 2600 / sr), lo = 1 - std::exp(-6.2832f * 220 / sr);
        const float soft = .8f * std::exp2(drive * 2.5f), starve = 3.2f * (1 - .6f * drive); // console stays gentle; bias starves more as drive rises
        const double q = type == Crush ? std::exp2(6.5 - 6.2 * drive) : 1; const float hold = sr / std::min(sr, 18000.f * std::exp2(-4.2f * drive));
        for (int c = 0; c < 2; ++c) {
            float* s = c ? R : L; float count = dCount;
            for (int i = 0; i < n; ++i) {
                const float x = s[i]; float y;
                switch (type) {
                    case Warm: case Hard: case Fold: y = bend(c, type, x * g); break;
                    case Over: { dHp[c] += (x - dHp[c]) * hp; y = .75f * bend(c, type, (x - dHp[c]) * g * 1.6f) + 1.1f * dHp[c] / (1 + .4f * std::fabs(dHp[c])); break; } // the lows stay clean
                    case Tape: { dPre[c] += (x - dPre[c]) * em; y = bend(c, type, (x + 1.6f * (x - dPre[c])) * g * .8f); dPost[c] += (y - dPost[c]) * em * .3846f / (1 - em * .6154f); y = dPost[c] + (y - dPost[c]) * .3846f; break; } // the highs saturate first
                    case Crush: { const double v = std::clamp(x, -1.5f, 1.5f), d = v - dx[c], k = std::floor(v * q + .5), F = (k * v - k * k / (2 * q)) / q; y = std::fabs(d) > 1e-6 ? (float)((F - dF[c]) / d) : (float)(k / q); dx[c] = (float)v; dF[c] = (k * (double)dx[c] - k * k / (2 * q)) / q; break; }
                    case LoFi: { count += 1; if (count >= hold) { count -= hold; const float f = std::min(1.f, count); dHold[c] = dNext[c]; dNext[c] = x; y = dHold[c] + (x - dHold[c]) * f; dHold[c] = x; } else y = dHold[c]; y = std::tanh(y); break; }
                    case Fuzz: y = bend(c, type, x * g * 1.5f); break;
                    case Zigzag: y = bend(c, type, x * g * .8f); break;
                    case Console: y = bend(c, type, x * soft); break;
                    case Transformer: { dPre[c] += (x - dPre[c]) * lo; y = 1.3f * bend(c, type, dPre[c] * g * .6f) + (x - dPre[c]); break; } // the lows saturate, the highs pass
                    case Exciter: { dPre[c] += (x - dPre[c]) * em; y = x + (.2f + .6f * drive) * bend(c, type, (x - dPre[c]) * g * .35f); break; } // new harmonics from the highs, added to the sound
                    case Rectify: y = bend(c, type, x * g * .6f); break;
                    case Bias: y = bend(c, type, x * starve); break;
                    case Squash: y = bend(c, type, x * g * .4f); break;
                    default: y = bend(c, type, x * g);
                }
                dDc[c] += (y - dDc[c]) * dc; y -= dDc[c]; // uneven curves and uneven waves leave an offset
                if (toned) { dTone[c] += (y - dTone[c]) * ta; dTone2[c] += (dTone[c] - dTone2[c]) * ta; y = dTone2[c]; } else { dTone[c] = dTone2[c] = y; }
                s[i] += (y * out - s[i]) * mix;
            }
            if (c) dCount = count;
        }
    }
    struct Bq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; }; // one biquad's coefficients (RBJ), the state lives with its owner
    static Bq peak(float hz, float db, float q, float sr) { const float A = std::pow(10.f, db / 40), w = 6.2832f * std::min(hz, .45f * sr) / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al / A; return {(1 + al * A) / a0, -2 * c / a0, (1 - al * A) / a0, -2 * c / a0, (1 - al / A) / a0}; }
    static Bq high(float hz, float q, float sr) { const float w = 6.2832f * hz / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al; return {(1 + c) / 2 / a0, -(1 + c) / a0, (1 + c) / 2 / a0, -2 * c / a0, (1 - al) / a0}; }
    static Bq low(float hz, float q, float sr) { const float w = 6.2832f * std::min(hz, .45f * sr) / sr, al = std::sin(w) / (2 * q), c = std::cos(w), a0 = 1 + al; return {(1 - c) / 2 / a0, (1 - c) / a0, (1 - c) / 2 / a0, -2 * c / a0, (1 - al) / a0}; }
    // ---- the amps (1.13). Four distortion types that are a guitar amplifier rather than a curve: a preamp stage whose operating
    // point slides with the signal (the coupling capacitor charges on a big note, so even harmonics grow with drive), a passive
    // tone stack between the stages (Tone turns it from dark and full to bright and scooped), a power stage that sags under a
    // loud chord (one to three dB that come back within a quarter of a second) and the output transformer's top. The speaker
    // cabinet follows for any sound that plays through an amp (cabinet()). Clean stays nearly linear until pushed, Crunch breaks
    // up early with a mid push, Lead has the most gain and a scooped stack, Bass is dark with a low mid dip.
    struct AmpVoice { float gain, span, shift, loHz, lo0, lo1, midHz, mid0, mid1, hiHz, hi0, hi1, power, sag, top, out, tight, bite, biteHz; };
    static const AmpVoice& ampVoice(int i) {
#ifdef TAPPARSAW_BENCH // dev/bench/ampwav.cpp tries values: AMPV="gain span shift loHz lo0 lo1 midHz mid0 mid1 hiHz hi0 hi1 power sag top out tight bite biteHz"
        static AmpVoice b; static const bool has = [] { const char* e = std::getenv("AMPV"); if (!e) return false; float* f = &b.gain; int n = 0; for (; n < 19 && std::sscanf(e, "%f%n", f + n, &i0) == 1; ++n) e += i0; return true; }(); if (has) return b;
#endif
        return kAmps[i];
    }
#ifdef TAPPARSAW_BENCH
    static inline int i0 = 0;
#endif
    static constexpr AmpVoice kAmps[4] = { // gain, drive span (octaves), bias shift, low shelf Hz dB at Tone 0 and 1, mid Hz dB dB, high shelf Hz dB dB, power gain, sag, transformer top Hz, output
    // Crunch and Lead gain tripled in 1.13 cycle 27: a decaying string has to stay in the clipping region for seconds, as it does through a real amp's 40 to 60 dB (the recordings hold their level and their 2.5 to 5 kHz bite for 1.5 s where ours faded 6 to 11 dB)
        {1.0f, 2.0f, .12f, 120, 2, -2, 700, -1, -4, 2800, -6, 5, 1.2f, .15f, 9000, 1.3f, 0, 0, 1000},
        {16.f, 3.5f, .4f, 120, -2, -7, 500, -3, -8, 2800, 1, 12, 2.f, .35f, 6500, 1.f, 150, 2.5f, 3000},
        {58.f, 4.0f, .49f, 120, -5, -11, 500, -6, -12, 2800, 5, 17, 2.05f, .24f, 5900, 1.f, 227, 2.5f, 3280},
        {1.6f, 2.5f, .18f, 80, 4, 0, 350, -2, -6, 1800, -9, 2, 1.6f, .25f, 4500, 1.f, 0, 0, 1000}};
    static float bendS(int type, float x, float& px, double& pF) { // one sample through a curve by its antiderivative, with its own memory
        const float d = x - px; const double F = shapeF(type, x); const float y = std::fabs(d) > 1e-3f ? float((F - pF) / (double)d) : shape(type, .5f * (x + px)); px = x; pF = F; return y;
    }
    static Bq shelfLo(float hz, float db, float sr) { const float A = std::pow(10.f, db / 40), w = 6.2832f * hz / sr, c = std::cos(w), al = std::sin(w) / 2 * std::sqrt(2.f), sa = 2 * std::sqrt(A) * al, a0 = (A + 1) + (A - 1) * c + sa; return {A * ((A + 1) - (A - 1) * c + sa) / a0, 2 * A * ((A - 1) - (A + 1) * c) / a0, A * ((A + 1) - (A - 1) * c - sa) / a0, -2 * ((A - 1) + (A + 1) * c) / a0, ((A + 1) + (A - 1) * c - sa) / a0}; }
    static Bq shelfHi(float hz, float db, float sr) { const float A = std::pow(10.f, db / 40), w = 6.2832f * std::min(hz, .4f * sr) / sr, c = std::cos(w), al = std::sin(w) / 2 * std::sqrt(2.f), sa = 2 * std::sqrt(A) * al, a0 = (A + 1) - (A - 1) * c + sa; return {A * ((A + 1) + (A - 1) * c + sa) / a0, -2 * A * ((A - 1) + (A + 1) * c) / a0, A * ((A + 1) + (A - 1) * c - sa) / a0, 2 * ((A - 1) - (A + 1) * c) / a0, ((A + 1) - (A - 1) * c - sa) / a0}; }
    // The player's noise gate, in front of the driven amps when an electric guitar plays (1.14): with sixty dB of gain behind it, what
    // is left of a stopped string still fills the rest at full level. It listens to how far the signal has dropped under what was just
    // played (a long note's own fade never closes it) and shuts below 34 dB, two dB for one, within some hundredths of a second.
    bool ampGate = false; float gateEnv = 0, gateRef = 0, gateG = 1;
    void gate(float* L, float* R, int n) {
        const float down = std::exp(-1 / (.012f * sr)), ref = std::exp(-1.6f / sr), open = 1 - std::exp(-1 / (.0008f * sr)), shut = 1 - std::exp(-1 / (.02f * sr));
        for (int i = 0; i < n; ++i) {
            const float x = std::max(std::fabs(L[i]), std::fabs(R[i])); gateEnv = std::max(x, gateEnv * down); gateRef = std::max(gateEnv, gateRef * ref);
            const float u = gateEnv / (gateRef * .02f + 1e-9f), to = u >= 1 ? 1.f : u * u; gateG += (to - gateG) * (to > gateG ? open : shut); L[i] *= gateG; R[i] *= gateG;
        }
    }
    Bq ampC[3]; float ampZ[2][3][2] = {}, ampEnv[2] = {}, ampSag[2] = {}, ampX1[2] = {}, ampX2[2] = {}, ampLp[2] = {}, ampHp[2] = {}, ampBite[2] = {}, ampTone = -1; double ampF1[2] = {}, ampF2[2] = {};
    void amp(float* L, float* R, int n, int type, float drive, float tone, float mix) {
        const AmpVoice& a = ampVoice(type - CleanAmp);
        if (type != dType) { dType = type; for (int c = 0; c < 2; ++c) { ampX1[c] = ampX2[c] = 0; ampF1[c] = shapeF(Warm, 0); ampF2[c] = shapeF(Squash, 0); ampEnv[c] = ampSag[c] = ampLp[c] = ampHp[c] = ampBite[c] = dDc[c] = 0; for (auto& z : ampZ[c]) z[0] = z[1] = 0; } ampTone = -1; }
        toneNow += (tone - toneNow) * (1 - std::exp(-n / (.01f * sr))); if (std::fabs(tone - toneNow) < 1e-4f) toneNow = tone;
        if (std::fabs(toneNow - ampTone) > 1e-3f) { ampTone = toneNow; const float t = toneNow; ampC[0] = shelfLo(a.loHz, a.lo0 + t * (a.lo1 - a.lo0), sr); ampC[1] = peak(a.midHz, a.mid0 + t * (a.mid1 - a.mid0), .7f, sr); ampC[2] = shelfHi(a.hiHz, a.hi0 + t * (a.hi1 - a.hi0), sr); }
        const float g = a.gain * std::exp2(drive * a.span), up = 1 - std::exp(-1 / (.002f * sr)), down = 1 - std::exp(-1 / (.06f * sr)), sUp = 1 - std::exp(-1 / (.004f * sr)), sDown = 1 - std::exp(-1 / (.22f * sr)), lp = 1 - std::exp(-6.2832f * a.top / sr), dc = 6.2832f * 12 / sr;
        const float hp = a.tight > 0 ? 1 - std::exp(-6.2832f * a.tight / sr) : 0, bk = 1 - std::exp(-6.2832f * a.biteHz / sr), bite = std::exp2(a.bite / 6.02f) - 1; // 1.14: what goes into the first stage, the lows held back by its small coupling capacitor and the pick's bite let through
        for (int c = 0; c < 2; ++c) {
            float* s = c ? R : L;
            for (int i = 0; i < n; ++i) {
                float x = s[i] * g; if (hp > 0) { ampHp[c] += (x - ampHp[c]) * hp; x -= ampHp[c]; ampBite[c] += (x - ampBite[c]) * bk; x += bite * (x - ampBite[c]); }
                const float ax = std::min(std::fabs(x), 2.f); ampEnv[c] += (ax - ampEnv[c]) * (ax > ampEnv[c] ? up : down); const float off = a.shift * ampEnv[c];
                float y = bendS(Warm, x + off, ampX1[c], ampF1[c]) - std::tanh(off); // the first stage, its operating point pushed by the note
                for (int b = 0; b < 3; ++b) { const Bq& q = ampC[b]; float* z = ampZ[c][b]; const float o = q.b0 * y + z[0]; z[0] = q.b1 * y - q.a1 * o + z[1]; z[1] = q.b2 * y - q.a2 * o; y = o; }
                const float lv = std::fabs(y) * a.power; ampSag[c] += (lv - ampSag[c]) * (lv > ampSag[c] ? sUp : sDown);
                y = bendS(Squash, y * a.power / (1 + a.sag * ampSag[c]), ampX2[c], ampF2[c]); // the power stage, sagging under a loud chord
                ampLp[c] += (y - ampLp[c]) * lp; y = ampLp[c]; dDc[c] += (y - dDc[c]) * dc; y -= dDc[c];
                s[i] += (y * a.out - s[i]) * mix;
            }
        }
    }
    // ---- the electric guitar's speaker cabinet (1.12, round 5). An electric guitar is never heard straight from the pickup: the
    // speaker and its box take the fizz off the top (a steep fall from 4 to 6 kHz), thump at the box's tuning, push the presence
    // range, and the close microphone hears the box's first reflections. Runs right after the distortion (the amp) for every
    // electric guitar model, by kind: 1 a bright open-back 1x12 for the single coil, 2 a closed 2x12 for the humbucker, 3 a warm
    // 1x15 for the jazz box, 4 a bass cabinet when the guitar plays an octave down. Since 1.13 any sound played through one of the
    // amp types gets the box its amp implies (Clean 1, Crunch and Lead 2, Bass 4). Nothing for acoustics or plain distortions.
    // 1.13: the microphone (Tone). Tone up is a close mic on the cone's axis: bright, the proximity lift under 150 Hz, little of the
    // room. Tone down moves it off the axis and back into the room: a roll-off from 4.6 kHz and the room's first reflections, four to
    // a side at different times, so the box sits in a space and the two sides differ. The reflections are an LTI stage, so they
    // change nothing between a held note's partials (the ledger's halo), only the attack and the width.
    BassRig bassRig; // the Bass Guitar's own amp (1.16)
    Bq cabC[5]; float cabZ[2][5][2] = {}; int cabKind = 0; float cabSr = 0, cabGain = 1, cabDry = 0;
    int cabLen = 2048; std::vector<float> cabLine[2] = {std::vector<float>(2048), std::vector<float>(2048)}; /* 26 ms of room, too short from 88.2 kHz on until 1.16 */ bool even = true, cabEven = true; int cabPos = 0, cabTap[2] = {}; float cabTapG[2] = {};
    float cabMic = -1, cabLpK = 1, cabLp[2] = {}, cabFar = 0; Bq cabProx; float cabProxZ[2][2] = {}; int cabRoom[2][4] = {}; float cabRoomG[2][4] = {};
    void cabinet(float* L, float* R, int n, const float* v) {
#ifdef TAPPARSAW_BENCH // dev/bench/riff.cpp listens at the guitar's own output
        static const bool plug = std::getenv("GUITAR_DI") != nullptr; if (plug) return;
#endif
        const int model = (int)v[InsModel]; const int electric = familyOf(model) == FamGuitar ? GuitarKind::kind(model).electric : 0, ampType = (int)v[DistType] - CleanAmp; static const int byAmp[4] = {1, 2, 2, 4};
        const int kind = electric == 4 ? 5 : electric ? (v[O1Oct] < 1.5f ? 4 : electric) : ampType >= 0 && v[DistMix] > 0 ? byAmp[ampType] : 0; // an electric guitar's own box, else the box its amp type implies (1.13)
        if (kind != cabKind || sr != cabSr || even != cabEven) {
            cabKind = kind; cabSr = sr; cabEven = even; bassRig.reset(); for (auto& c : cabZ) for (auto& z : c) z[0] = z[1] = 0; for (auto& l : cabLine) std::fill(l.begin(), l.end(), 0.f); cabMic = -1; for (auto& z : cabProxZ) z[0] = z[1] = 0; cabLp[0] = cabLp[1] = 0;
            if (kind) { // the box's tuning (Hz, Q), the presence bell (Hz, dB, Q), the cone's top (Hz, in two stages), the reflections (ms, gain) and the level that keeps a clean tone as loud as it was
                static const float t[6][11] = {{}, {95, 1.3f, 3200, 4, 1.1f, 7000, 8000, 1.3f, -.28f, 2.9f, .18f}, {80, 1.6f, 2400, 3, 1.f, 5500, 6300, 1.5f, -.3f, 3.3f, .2f}, {70, 1.2f, 2000, 2, 1.f, 4300, 5000, 1.7f, -.25f, 3.6f, .16f}, {45, 1.1f, 1200, 2, 1.f, 3600, 4200, 1.9f, -.25f, 3.9f, .16f}, {46, .9f, 1900, 1.5f, .9f, 4600, 5600, 2.1f, -.1f, 4.3f, .07f}}; // the last: the Bass Guitar's own (1.16), deep and even
                const float* k = t[kind]; cabC[0] = high(k[0], k[1], sr); cabC[1] = peak(k[2], k[3], k[4], sr); cabC[2] = low(k[5], .9f, sr); cabC[3] = low(k[6], .6f, sr); cabC[4] = peak(k[0] * 1.6f, kind == 5 ? 0.f : -1.5f, .7f, sr);
                cabTap[0] = std::clamp((int)(k[7] * .001f * sr), 1, cabLen - 1); cabTapG[0] = k[8]; cabTap[1] = std::clamp((int)(k[9] * .001f * sr), 1, cabLen - 1); cabTapG[1] = k[10]; cabGain = 1.12f; }
        }
        if (!kind) return; if (kind == 5) bassRig.process(L, R, n, v[Ins6], sr);
        const float mic = std::clamp(v[DistTone], 0.f, 1.f);
        if (mic != cabMic) { // the mic's place: a roll-off from 4.6 kHz at Tone 0 that is out of the way from Tone .6 up (where the presets sit), the proximity lift above that and the thinner far mic below, the room's share (a close mic hears little of it)
            cabMic = mic; cabLpK = 1 - std::exp(-6.2832f * std::min(.45f * sr, 16000 * std::exp2((mic - .6f) * 3)) / sr); cabProx = shelfLo(120, 1.5f * (mic - .6f), sr); cabFar = .1f + .9f * (1 - mic) * (1 - mic);
            static const float ms[2][4] = {{5.9f, 11.3f, 17.9f, 26.3f}, {7.1f, 13.1f, 19.7f, 24.1f}}, g[2][4] = {{.2f, -.15f, .12f, -.17f}, {-.18f, .14f, -.11f, .15f}}; // each side sums to zero: no tilt on a held tone
            for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k) { cabRoom[c][k] = std::clamp((int)(ms[c][k] * .001f * sr), 1, (even ? cabLen : 2048) - 1); cabRoomG[c][k] = g[c][k] * cabFar; } }
        for (int c = 0; c < 2; ++c) { float* s = c ? R : L;
            for (int i = 0; i < n; ++i) { float x = s[i];
                for (int b = 0; b < 5; ++b) { const Bq& q = cabC[b]; float* z = cabZ[c][b]; const float y = q.b0 * x + z[0]; z[0] = q.b1 * x - q.a1 * y + z[1]; z[1] = q.b2 * x - q.a2 * y; x = y; }
                float* ln = cabLine[c].data(); const int pos = (cabPos + i) & (cabLen - 1); ln[pos] = x; x += cabTapG[0] * ln[(pos - cabTap[0]) & (cabLen - 1)] + cabTapG[1] * ln[(pos - cabTap[1]) & (cabLen - 1)]; // the box and the floor answer the cone a few milliseconds later
                for (int k = 0; k < 4; ++k) x += cabRoomG[c][k] * ln[(pos - cabRoom[c][k]) & (cabLen - 1)]; // the room
                { const Bq& q = cabProx; float* z = cabProxZ[c]; const float y = q.b0 * x + z[0]; z[0] = q.b1 * x - q.a1 * y + z[1]; z[1] = q.b2 * x - q.a2 * y; x = y; }
                cabLp[c] += (x - cabLp[c]) * cabLpK; x = cabLp[c];
                s[i] = x * cabGain; } }
        cabPos = (cabPos + n) & (cabLen - 1);
    }
    void phase(float* L, float* R, int n, float rate, float depth, float feed, float pan, float mix) {
        const float side[2] = {mix * (1 - std::max(0.f, pan)), mix * (1 + std::min(0.f, pan))}; // panned, the other side stays dry
        for (int i = 0; i < n; ++i) {
            phPos += rate / sr; if (phPos >= 1) phPos -= 1;
            if ((i & 7) == 0) for (int c = 0; c < 2; ++c) {
                float t = phPos + c * .25f; t -= std::floor(t);
                const float tri = t < .5f ? 4 * t - 1 : 3 - 4 * t;
                const float g = std::tan(3.14159f * std::min(.45f, 700.f * std::exp2(tri * depth * 2.4f) / sr));
                phA[c] = (g - 1) / (g + 1);
            }
            for (int c = 0; c < 2; ++c) {
                float& s = c ? R[i] : L[i];
                float x = s + phFb[c] * feed * .85f;
                for (float& z : apz[c]) { const float y = phA[c] * x + z; z = x - phA[c] * y; x = y; }
                phFb[c] = fastTanh(x);
                s += (x - s) * side[c] * .5f;
            }
        }
    }
    // ---- chorus. Wide is this synth's own. The others follow the circuits of classic synths: at the default Rate and
    // Depth they run at the original's speed and sweep, and the two knobs stretch that.
    struct ChorusKind {
        int taps; float base, slow, slowHz, fast, fastHz; bool triangle; // times in ms around `base`
        float phase[3], toL[3], toR[3], dry, wet, dark, sway;            // dark: the delay chips' top end in Hz. sway: loudness moving from side to side
    };
    static const ChorusKind& chorusKind(int t) {
        static const ChorusKind k[9] = {{},
            {2, 3.40f, 1.87f, .513f, 0, 0, true, {0, .5f}, {1, 0}, {0, 1}, .62f, .79f, 9000, 0},                  // June I: measured 1.5 to 5.3 ms, the sides in opposite directions
            {2, 3.40f, 1.87f, .863f, 0, 0, true, {0, .5f}, {1, 0}, {0, 1}, .62f, .79f, 9000, 0},                  // June II: the same, faster
            {2, 3.43f, .18f, 9.75f, 0, 0, false, {0, 0}, {1, 0}, {0, 1}, .62f, .79f, 9000, 0},                    // June I+II: a quick shimmer, the sides together
            {2, 7.20f, 2.60f, .36f, .10f, 5.1f, true, {0, .5f}, {1, .25f}, {.25f, 1}, .60f, .74f, 4600, 0},       // Jove 4: slow, deep and dark
            {3, 5.00f, 1.30f, .60f, .16f, 6.0f, false, {0, .3333f, .6667f}, {.85f, .55f, .15f}, {.15f, .55f, .85f}, 0, .95f, 6500, 0},   // Solana: string ensemble, three lines and no dry sound
            {3, 8.50f, 2.30f, .42f, .22f, 4.3f, false, {0, .3333f, .6667f}, {.75f, .35f, .55f}, {.35f, .75f, .55f}, .30f, .88f, 8000, 0}, // Polyhex: longer lines, broader sweep
            {2, 4.60f, 1.10f, .78f, .05f, 6.3f, false, {0, .25f}, {1, .2f}, {.2f, 1}, .55f, .78f, 7000, .16f},    // C-sharp 80: turning, a little like a rotating speaker
            {2, 6.50f, .75f, .50f, 0, 0, true, {0, .5f}, {1, -.55f}, {-.55f, 1}, .80f, .62f, 10000, 0}};          // Space D: wide without wobble
        return k[t];
    }
    static float swing(double p, bool triangle) { p -= std::floor(p); return triangle ? (float)(p < .5 ? 4 * p - 1 : 3 - 4 * p) : std::sin(6.2831853f * (float)p); }
    void chorus(float* L, float* R, int n, int type, float rate, float depth, float mix) {
        if (type != chType) { // another type takes over in a 4 ms dip
            chDip -= n / (.004f * sr); if (chDip <= 0) { chDip = 0; chType = type; chFast = 0; for (float& t : chAt) t = -1; } } else chDip = std::min(1.f, chDip + n / (.004f * sr));
        const float m1 = mix * chDip, m0 = chMix; chMix = m1;
        if (chType == 0) {
            for (int i = 0; i < n; ++i) {
                chPos += rate / sr; if (chPos >= 1) chPos -= 1;
                const float tri = chPos < .5f ? 4 * chPos - 1 : 3 - 4 * chPos;
                const float sweep = tri * depth * .0035f * sr, mid = .0075f * sr;
                ch[0].push(L[i]); ch[1].push(R[i]);
                // left and right sweep in opposite directions, as in the classic string and poly choruses
                const float l = ch[0].read(mid + sweep), r = ch[1].read(mid * 1.07f - sweep), mx1 = chDip < 1 || m0 != m1 ? m0 + (m1 - m0) * (i + 1) / n : mix;
                L[i] += (l - .3f * L[i]) * mx1 * .8f; R[i] += (r - .3f * R[i]) * mx1 * .8f;
            }
            return;
        }
        const ChorusKind& k = chorusKind(chType); const float speed = rate * 2, reach = depth * 2, ms = .001f * sr, a = 1 - std::exp(-6.2832f * std::min(k.dark, .4f * sr) / sr);
        chPos += k.slowHz * speed * n / sr; chPos -= std::floor(chPos); chFast += k.fastHz * std::sqrt(speed) * n / sr; chFast -= std::floor(chFast);
        float to[4], add[4]; for (int t = 0; t < k.taps; ++t) {
            const float sweep = std::min(k.slow * reach, k.base - .5f) * swing(chPos + k.phase[t], k.triangle) + k.fast * reach * swing(chFast + k.phase[t], false);
            to[t] = std::max(.3f, k.base * (t == 1 && k.taps == 2 ? 1.03f : 1) + sweep) * ms; if (chAt[t] < 0) chAt[t] = to[t]; add[t] = (to[t] - chAt[t]) / n; }
        to[3] = k.sway * std::min(1.5f, reach) * swing(chPos, false); if (chAt[3] < -.9f) chAt[3] = to[3]; add[3] = (to[3] - chAt[3]) / n;
        for (int i = 0; i < n; ++i) {
            ch[0].push(L[i]); ch[1].push(R[i]); float l = 0, r = 0;
            for (int t = 0; t < k.taps; ++t) { chAt[t] += add[t]; if (k.toL[t] != 0) l += k.toL[t] * ch[0].read(chAt[t]); if (k.toR[t] != 0) r += k.toR[t] * ch[1].read(chAt[t]); }
            chLp[0] += (l - chLp[0]) * a; chLp[1] += (r - chLp[1]) * a; chLp[2] += (chLp[0] - chLp[2]) * a; chLp[3] += (chLp[1] - chLp[3]) * a; chAt[3] += add[3];
            const float m = m0 + (m1 - m0) * (i + 1) / n;
            L[i] = (L[i] * (1 - (1 - k.dry) * m) + chLp[2] * k.wet * m) * (1 + chAt[3] * m); R[i] = (R[i] * (1 - (1 - k.dry) * m) + chLp[3] * k.wet * m) * (1 - chAt[3] * m);
        }
    }
    // ---- delay. Every repeat passes through the filter again.
    struct Echo { float ic[2] = {}; float run(float x, float g, float k, float a1, int out) { // one state-variable stage: 0 low, 1 high, 2 band, 3 notch
        const float v3 = x - ic[1], v1 = a1 * (ic[0] + g * v3), v2 = ic[1] + g * v1; ic[0] = 2 * v1 - ic[0]; ic[1] = 2 * v2 - ic[1]; return out == 0 ? v2 : out == 1 ? x - k * v1 - v2 : out == 2 ? k * v1 : x - k * v1; } };
    static float echoWidth(float res) { return 1.4142f * std::exp2(res * -2.237f); } // damping, 1.41 (flat) to 0.3 (a 10 dB peak)
    float send = 1; // glides to sendTo
    void delay(float* L, float* R, int n, const float* v, float mix, double bpm) {
        static const double beats[8] = {.25, 1 / 3., .5, .75, 2 / 3., 1, 1.5, 2};
        const int div = (int)v[DlTime], route = (int)v[DlRoute], filter = (int)v[DlFilter]; const float feed = v[DlFeed], tone = v[DlTone];
        const float target = std::clamp((float)((div >= kFreeTime ? v[DlFree] * .001 : beats[div] * 60 / std::max(20., bpm)) * sr), 32.f, 4 * sr);
        if (dlNow < 0) dlNow = target;
        if (route != dlRoute || filter != dlFilter) { // another routing or filter takes over in a 4 ms dip
            dlDip -= n / (.004f * sr); if (dlDip <= 0) { dlDip = 0; dlRoute = route; dlFilter = filter; for (auto& c : echo) for (Echo& e : c) e = Echo(); } } else dlDip = std::min(1.f, dlDip + n / (.004f * sr));
        const float m1 = mix * dlDip, m0 = dlMix0; dlMix0 = m1;
        const float a = 1 - std::exp(-6.2832f * (800 * std::exp2(tone * 4.2f)) / sr), h = 6.2832f * (dlFilter ? 18 : 120) / sr, slew = 1 - std::exp(-1 / (.08f * sr));
        const float fg = std::tan(3.14159265f * std::min(v[DlCut], .45f * sr) / sr), k = echoWidth(v[DlRes]), a1 = 1 / (1 + fg * (fg + k)), b1 = 1 / (1 + fg * (fg + 1.8478f)), peak = dlFilter == 5 || dlFilter == 6 ? 1 : 1 / std::sqrt(std::max(1.f, 1 / k));
        const bool steep = dlFilter == 2 || dlFilter == 4; const int out = dlFilter <= 2 ? 0 : dlFilter <= 4 ? 1 : dlFilter - 3; const float g = feed * .95f * (dlFilter ? peak : 1);
        const float open = 1 - std::exp(-1 / (.003f * sr));
        for (int i = 0; i < n; ++i) {
            dlNow += (target - dlNow) * slew; send += (sendTo - send) * open;
            const float l = dl[0].read(dlNow), r = dlRoute == 2 ? l : dl[1].read(dlNow);
            float wl, wr;
            if (!dlFilter) { dlLp[0] += (l - dlLp[0]) * a; dlLp[1] += (r - dlLp[1]) * a; }
            else {
                float x = echo[0][0].run(l, fg, k, a1, out); if (steep) x = echo[0][1].run(x, fg, 1.8478f, b1, out); dlLp[0] = x;
                if (dlRoute != 2) { x = echo[1][0].run(r, fg, k, a1, out); if (steep) x = echo[1][1].run(x, fg, 1.8478f, b1, out); } dlLp[1] = x;
            }
            dlHp[0] += (dlLp[0] - dlHp[0]) * h; dlHp[1] += (dlLp[1] - dlHp[1]) * h;
            wl = dlLp[0] - dlHp[0]; wr = dlLp[1] - dlHp[1];
            if (dlRoute == 0) { // ping-pong: the repeats cross sides
                dl[0].push(fastTanh((.5f * (L[i] + R[i]) * send + wr * g) * .5f) * 2);
                dl[1].push(fastTanh(wl * g * .5f + .0f) * 2);
            } else if (dlRoute == 1) { dl[0].push(fastTanh((L[i] * send + wl * g) * .5f) * 2); dl[1].push(fastTanh((R[i] * send + wr * g) * .5f) * 2); }
            else { const float x = fastTanh((.5f * (L[i] + R[i]) * send + wl * g) * .5f) * 2; dl[0].push(x); dl[1].push(x); }
            const float m = dlDip < 1 || m0 != m1 ? m0 + (m1 - m0) * (i + 1) / n : mix;
            L[i] += wl * m; R[i] += wr * m;
        }
    }
    // ---- reverb. Three rounds of "spread in time, then mix" turn a sound into hundreds of soft echoes within its first
    // 50 ms, so even a click blends at once. A loop of eight slowly moving delays then carries the tail.
    static constexpr int kRounds = 3; static constexpr float kSpan[kRounds] = {5, 13, 31}; // ms at medium size
    static void mix8(F4& a, F4& b) { // every channel into every other, at equal power
        auto four = [](F4 v) { alignas(16) float t[4]; v.store(t); const float p = t[0] + t[1], q = t[0] - t[1], r = t[2] + t[3], s = t[2] - t[3]; alignas(16) const float o[4] = {p + r, q + s, p - r, q - s}; return F4::load(o); };
        a = four(a); b = four(b); const F4 k(.35355339f), s = (a + b) * k; b = (a - b) * k; a = s;
    }
    static constexpr float kRoom = .78f;

    float sr = 44100, mx[kNumFx] = {}; FxOrder now = kFxDefault; float dip = 1;
    int dType = -1; float dx[2] = {}, dDc[2] = {}, dHp[2] = {}, dPre[2] = {}, dPost[2] = {}, dHold[2] = {}, dNext[2] = {}, dTone[2] = {}, dTone2[2] = {}, dCount = 0, toneNow = 1; double dF[2] = {};
    float phPos = 0, phA[2] = {}, phFb[2] = {}, apz[2][6] = {};
    Line ch[2]; float chPos = 0, chFast = 0, chAt[4] = {-1, -1, -1, -1}, chLp[4] = {}, chDip = 1, chMix = 0; int chType = 0;
    Line dl[2]; float dlNow = -1, dlLp[2] = {}, dlHp[2] = {}, dlDip = 1, dlMix0 = 0; int dlRoute = 0, dlFilter = 0; Echo echo[2][2];
    Line rv[8], rv2[8], pre[2]; float base2[8] = {}, lp2[8] = {}; bool wasDense = false; Lanes diff[kRounds]; float base[8] = {}, lp[8] = {}, rvPos = 0, rvPos2 = .3f, rvSize = 1, rvShelf[2][2] = {}, rvLen[8] = {}, rvIn[2] = {}, rvCut[2] = {}; int reach[kRounds][8] = {}, rvPre = 1; bool rvFresh = true;
};

} // namespace engine
