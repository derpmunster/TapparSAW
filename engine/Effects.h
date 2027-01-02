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
#include "Rotary.h"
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

using Step8 = float[8][kStep]; // one control step of eight channels
struct Rows { // eight delay lines of one length, written and read a whole step at a time. The first samples of each stand once more behind its end, so a step's samples always lie in one piece
    static constexpr int kN = 8, kOver = 2 * kStep; std::unique_ptr<float[], Line::Free> b; int len = 0, w = 0; bool used = false;
    void size(int n) { n += 2 * kStep; if (b && len == n) { clear(); w = 0; return; } b.reset((float*)std::calloc((size_t)(n + kOver) * kN, sizeof(float))); if (!b) throw std::bad_alloc(); len = n; w = 0; used = false; }
    void clear() { if (used) std::memset(b.get(), 0, (size_t)(len + kOver) * kN * sizeof(float)); used = false; }
    const float* from(int row, int d) const { int at = w - d; if (at < 0) at += len; return b.get() + (size_t)row * (len + kOver) + at; } // the sample that came d before the next one, and those after it
    void push(const float* const* x, int n) {
        used = true;
        if (w >= kOver && w + kStep <= len) for (int j = 0; j < kN; ++j) { float* to = b.get() + (size_t)j * (len + kOver) + w; for (int i = 0; i < n; i += 4) F4::load(x[j] + i).store(to + i); } // what lies ahead is too old to be heard again
        else for (int j = 0; j < kN; ++j) { float* row = b.get() + (size_t)j * (len + kOver); for (int i = 0; i < n; ++i) { int at = w + i; if (at >= len) at -= len; row[at] = x[j][i]; if (at < kOver) row[len + at] = x[j][i]; } }
        w += n; if (w >= len) w -= len;
    }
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
            case Chainsaw: { const float y = 5 * (std::tanh(x * 4 * std::exp2(drive * 5) + .35f) - .3363756f); return (y > 0 ? 1.f : -1.f) * std::clamp(std::fabs(y) - .16f, 0.f, 1.f); }
            case Over: return .75f * shape(Over, x * g * 1.6f); case Tape: return shape(Tape, x * g * 1.4f); case Fuzz: return shape(Fuzz, x * g * 1.5f); case Zigzag: return shape(Zigzag, x * g * .8f) * .8f; case Octave: return shape(Octave, x * g) * .7f; case Fold: return shape(Fold, x * g) * .9f; default: return shape(type, x * g); } }
    void settle() { now = unpackOrder(order); dip = 1; } // silent: take a new order at once
    void wake() { settle(); rested = true; rotary.speed[0] = rotary.speed[1] = -1; } // the first note after a rest: nothing glides over from the sound before it

    void prepare(double rate) {
        sr = (float)rate; room = {};
        for (auto& l : ch) l.size((int)(.05f * sr));
        for (auto& l : dl) l.size((int)(4.1f * sr));
        { int n = 2048; while (n < .0264f * sr) n *= 2; if (n != cabLen) { cabLen = n; for (auto& l : cabLine) l.assign(n, 0.f); cabPos = 0; } }
        static const float ms[8] = {31.7f, 37.3f, 41.9f, 47.1f, 53.9f, 59.3f, 67.1f, 73.7f}, ms2[8] = {34.9f, 39.7f, 44.3f, 50.7f, 56.9f, 63.1f, 70.3f, 78.9f};
        for (int i = 0; i < 8; ++i) { base[i] = ms[i] * .001f * sr; base2[i] = ms2[i] * .001f * sr; } rv.size((int)(base[7] * 1.7f) + 64); rv2.size((int)(base2[7] * 1.7f) + 64);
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
            case FxDistort: saw = {}; followZ[0] = followZ[1] = {}; followG = -1; heardIn = heardOut = 0; taken = 1; zero(dx, dF, dDc, dHp, dPre, dPost, dHold, dNext, dTone, dTone2); dType = -1; gateEnv = gateRef = 0; gateG = 1; break; // the next block starts its memory afresh: its curve integral is not 0 at 0 for every type
            case FxPhaser: zero(phFb); for (auto& s : apz) for (float& x : s) x = 0; break;
            case FxChorus: for (auto& l : ch) l.clear(); for (float& x : chLp) x = 0; for (float& x : chAt) x = -1; rotary.clear(); break;
            case FxDelay: for (auto& l : dl) l.clear(); zero(dlLp, dlHp); for (auto& c : echo) for (Echo& e : c) e = Echo(); dlNow = -1; break;
            case FxReverb: rv.clear(); for (auto& l : diff) l.clear(); for (auto& l : pre) l.clear(); for (float& x : lp) x = 0; for (auto& q : rvShelf) q[0] = q[1] = 0; zero(rvIn, rvCut); rvFresh = true; wasDense = false; break;
            case FxEq: for (auto& z : eq.z) z = {}; eqOf = -1; break;
            default: comp.reset();
        }
    }

    void process(float* L, float* R, int n, const Patch& p, double bpm) {
        const float* v = p.v; even = p.clean;
        // mixes glide, so automation and preset changes do not click. After silence they are there at once (1.17): until then the first note after another preset was picked came in without its effects,
        // up to 5 dB softer or louder than the next ones for its first 25 ms
        auto ease = [&](float& m, float target) { m += (target - m) * (1 - std::exp(-n / (.01f * sr))); if (m < 1e-4f && target == 0) m = 0; return m; };
        static const int mixes[kNumFx13] = {DistMix, PhMix, ChMix, DlMix, RvMix, CMix}; bool any = false, off[kNumFx]; for (int f = 0; f < kNumFx; ++f) off[f] = mx[f] <= 0; woke = rested && p.clean; if (woke) { for (int f = 0; f < kNumFx13; ++f) mx[f] = v[mixes[f]]; mx[FxEq] = eqActive(v) ? 1.f : 0.f; comp.wake(v[CMix] > 0); } rested = false;
        for (int f = 0; f < kNumFx13; ++f) any |= ease(mx[f], v[mixes[f]]) > 0;
        any |= ease(mx[FxEq], eqActive(v) ? 1.f : 0.f) > 0; if (mx[FxEq] > .9999f) mx[FxEq] = 1;
        // An effect stands still while its mix is at nothing. When it goes on it starts empty (1.17): until then a delay or a reverb that was automated up from 0 first played the echoes of whatever had sounded when it was last on
        if (p.clean) for (int f = 0; f < kNumFx; ++f) if (off[f] && mx[f] > 0 && f != FxComp) empty(f);
        const uint32_t want = order; const bool change = want != packOrder(now); if (change && !any) settle();
        if ((int)v[InsModel] == MOrgan) organAmp.process(L, R, n, v[Ins4], sr); else organAmp.on = false; // the organ's own amplifier, before everything else (1.25)
        for (uint8_t f : now) {
            if (f == FxComp) { comp.process(L, R, n, v, v[CMix] > 0 || mx[f] > 0, mx[f]); continue; }
            if (f == FxDistort) { ampGate = familyOf((int)v[InsModel]) == FamGuitar && GuitarKind::kind((int)v[InsModel]).electric > 0; if (mx[f] > 0) { const bool rough = p.grit > 0 || taken != 1; const float in = rough ? energy(L, R, n) : 0; if ((int)v[InsModel] == MBass) driveBass(L, R, n, v, mx[f]); else grind(L, R, n, v, mx[f]); if (rough) asLoud(L, R, n, in, p.grit); else heardIn = heardOut = 0; } cabinet(L, R, n, v); continue; } // an electric guitar's speaker sits right after its amp
            if (mx[f] <= 0) continue;
            switch (f) {
                case FxPhaser: phase(L, R, n, v[PhRate], v[PhDepth], v[PhFeed], v[PhPan], mx[f]); break;
                case FxChorus: chorus(L, R, n, (int)v[ChType], v[ChRate], v[ChDepth], mx[f], p.rotor); break;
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
    bool woke = false;  // and these are the first samples after it: an echo's time, a room's size and an EQ's cut that were turned meanwhile are there at once (1.17). Until then they slid over under the first note
    float sendTo = 1; // how much of the sound goes into the echo: 1, except that a dub lick opens it for one chop at a time (1.16)
    // `drift`: how far the echoes sway, which keeps a long tail from ringing like metal. A room's echoes stand still around a string that rings (1.16): moving ones detune it by up
    // to two cents and make a piano or a guitar shimmer like a chorus. Around a guitar only a hall, from a second and a half up, starts to move. Around an acoustic piano nothing does,
    // apart from a trace in the longest halls. `dense`: a piano's room has twice as many echoes in place of the sway, or its long tail would ring on a few pitches.
    static float swayOf(int model, float decay) { return familyOf(model) == FamGuitar ? std::clamp((decay - 1.5f) / 2.5f, 0.f, 1.f) : familyOf(model) == FamPiano ? std::clamp((decay - 3.5f) / 8, 0.f, .25f) : 1.f; }
    void reverb(float* L, float* R, int n, float size, float decay, float damp, float air, float mix, float drift = 1, bool dense = false) {
        // What the knobs come to is worked out again only when one of them has moved
        if (air != room.air) { // Air: a low shelf on the reverb alone, down to -30 dB, its corner moving from 200 to 500 Hz
            const float A = std::pow(10.f, -.75f * air); room.air = air; room.sg = std::tan(3.14159265f * 200 * std::exp2(1.32f * air) / sr) / std::sqrt(A); room.sa = 1 / (1 + room.sg * (room.sg + 1.4142f)); room.m1 = 1.4142f * (A - 1); room.m2 = A * A - 1;
        }
        if (damp != room.damp) { room.damp = damp; room.dark = 1 - std::exp(-6.2832f * (14000 * std::exp2(-damp * 3.6f)) / sr); room.soft = 1 - std::exp(-6.2832f * std::min(9000 * std::exp2(-damp * 1.9f), .45f * sr) / sr); }
        const bool shelf = air > .001f; const float sg = room.sg, sa = room.sa, m1 = room.m1, m2 = room.m2, soft = room.soft, rumble = 6.2832f * 35 / sr, sc = .4f + 1.2f * size; if (woke && sc != room.walked) rvFresh = true;
        if (rvFresh) rvSize = sc;
        rvSize += (sc - rvSize) * .02f;
        if (rvSize != room.size || decay != room.decay) { room.size = rvSize; room.decay = decay; for (int i = 0; i < 8; ++i) { room.g[i] = std::pow(10.f, -3 * base[i] * rvSize / (decay * sr)); room.g2[i] = std::pow(10.f, -3 * base2[i] * rvSize / (decay * sr)); } }
        // where every echo of the spreading rounds falls: one per eighth of the span. While Size moves they walk there sample by sample.
        static const float place[kRounds][8] = {{.052f, .187f, .334f, .441f, .588f, .672f, .851f, .964f}, {.031f, .214f, .289f, .467f, .541f, .738f, .806f, .991f}, {.083f, .146f, .371f, .402f, .617f, .693f, .874f, .942f}};
        if (rvFresh || room.walks || sc != room.walked) { room.walks = false; room.walked = sc; for (int k = 0; k < kRounds; ++k) for (int j = 0; j < 8; ++j) { const int to = std::max(1, (int)(place[k][(j * 5 + 3 * k) & 7] * kSpan[k] * sc * .001f * sr)); int& d = reach[k][j]; d = rvFresh ? to : d + (to > d) - (to < d); room.walks |= d != to; } }
        { const int to = (int)((3 + 9 * size) * .001f * sr) + 1; rvPre = rvFresh ? to : rvPre + (to > rvPre) - (to < rvPre); }
        alignas(16) float len[8], add[8], len2[8]; rvPos += .41f * n / sr; if (rvPos >= 1) rvPos -= 1; rvPos2 += .67f * n / sr; if (rvPos2 >= 1) rvPos2 -= 1;
        const float s1 = std::sin(6.2832f * rvPos), c1 = std::cos(6.2832f * rvPos), s2 = std::sin(6.2832f * rvPos2), c2 = std::cos(6.2832f * rvPos2), sway[8] = {s1, c2, -c1, -s2, c1, s2, -s1, -c2};
        for (int i = 0; i < 8; ++i) { const float to = base[i] * rvSize + sway[i] * .00034f * drift * sr; if (rvFresh) rvLen[i] = to; len[i] = rvLen[i]; add[i] = (to - rvLen[i]) / n; rvLen[i] = to; }
        if (dense) { if (!wasDense) { rv2.clear(); std::fill(lp2, lp2 + 8, 0.f); } for (int i = 0; i < 8; ++i) len2[i] = base2[i] * rvSize - sway[i] * .00034f * drift * sr; } wasDense = dense;
        rvFresh = false; const F4 dark(room.dark); static constexpr float even[8] = {1, 1, 1, 1, 1, 1, 1, 1}, turned[2][8] = {{1, -1, -1, 1, -1, -1, 1, 1}, {-1, -1, 1, 1, 1, -1, -1, 1}};
        // in: a little later, without the harshest highs and the rumble, on eight channels
        alignas(16) float in[4][kStep], w[2][kStep]; alignas(16) Step8 e, first, again; const float* row[8];
        for (int i = 0; i < n; ++i) { pre[0].push(L[i]); pre[1].push(R[i]); in[0][i] = pre[0].at(rvPre); in[1][i] = pre[1].at(rvPre); }
        { F4 a = pair4(rvIn[0], rvIn[1]), b = pair4(rvCut[0], rvCut[1]); const F4 ka(soft), kb(rumble); for (int i = 0; i < n; ++i) { a = a + (pair4(in[0][i], in[1][i]) - a) * ka; b = b + (a - b) * kb; unpair4(a - b, in[0][i], in[1][i]); } unpair4(a, rvIn[0], rvIn[1]); unpair4(b, rvCut[0], rvCut[1]); }
        for (int q = n; q & 3; ++q) in[0][q] = in[1][q] = 0;
        for (int q = 0; q < n; q += 4) { (F4(0.f) - F4::load(in[0] + q)).store(in[2] + q); (F4(0.f) - F4::load(in[1] + q)).store(in[3] + q); }
        for (int j = 0; j < 8; ++j) row[j] = in[j < 5 ? j & 1 : j == 5 ? 3 : j == 6 ? 2 : 1];
        // the rounds that spread it, half of the channels upside down after each
        for (int k = 0; k < kRounds; ++k) { diff[k].push(row, n); for (int j = 0; j < 8; ++j) row[j] = diff[k].from(j, n - 1 + reach[k][j]); mix8(row, n, e, turned[k & 1]); for (int j = 0; j < 8; ++j) row[j] = e[j]; }
        // the tail: read, darker, weaker, then every echo into every other and round again
        tail(rv, len, add, lp, room.g, dark, first, n); const F4 less(.4f); auto of = [](const Step8& x, int j, int q) { return F4::load(x[j] + q); };
        for (int q = 0; q < n; q += 4) {
            (of(first, 0, q) - of(first, 2, q) + of(first, 4, q) - of(first, 6, q) + (of(e, 0, q) + of(e, 3, q) - of(e, 4, q) + of(e, 7, q)) * less).store(w[0] + q);
            (of(first, 1, q) - of(first, 3, q) + of(first, 5, q) - of(first, 7, q) + (of(e, 1, q) - of(e, 2, q) + of(e, 5, q) + of(e, 6, q)) * less).store(w[1] + q);
        }
        for (int j = 0; j < 8; ++j) row[j] = first[j]; mix8(row, n, first, even);
        if (dense) {
            alignas(16) static const float still[8] = {}; tail(rv2, len2, still, lp2, room.g2, dark, again, n);
            for (int q = 0; q < n; q += 4) { (F4::load(w[0] + q) + (of(again, 1, q) - of(again, 3, q) + of(again, 4, q) - of(again, 6, q))).store(w[0] + q); (F4::load(w[1] + q) + (of(again, 0, q) - of(again, 2, q) + of(again, 7, q) - of(again, 5, q))).store(w[1] + q); }
            for (int j = 0; j < 8; ++j) row[j] = again[j]; mix8(row, n, again, even);
            const F4 h(.70710678f), into(.35355f), off(-.35355f);
            for (int j = 0; j < 8; ++j) for (int q = 0; q < n; q += 4) { const F4 a = of(first, j, q), b = of(again, j, q); ((a + b) * h + of(e, j, q) * into).store(first[j] + q); ((a - b) * h + of(e, 7 - j, q) * (j & 1 ? off : into)).store(again[j] + q); }
            rv2.push(row, n);
        } else { const F4 into(.5f); for (int j = 0; j < 8; ++j) for (int q = 0; q < n; q += 4) (of(first, j, q) + of(e, j, q) * into).store(first[j] + q); }
        for (int j = 0; j < 8; ++j) row[j] = first[j]; rv.push(row, n);
        if (shelf) {
            F4 z0 = pair4(rvShelf[0][0], rvShelf[1][0]), z1 = pair4(rvShelf[0][1], rvShelf[1][1]); const F4 g(sg), a(sa), k1(m1), k2(m2), two(2.f);
            for (int i = 0; i < n; ++i) { const F4 x = pair4(w[0][i], w[1][i]), v1 = a * (z0 + g * (x - z1)), v2 = z1 + g * v1; z0 = two * v1 - z0; z1 = two * v2 - z1; unpair4(x + (k1 * v1 + k2 * v2), w[0][i], w[1][i]); }
            unpair4(z0, rvShelf[0][0], rvShelf[1][0]); unpair4(z1, rvShelf[0][1], rvShelf[1][1]);
        }
        const F4 room4(kRoom), dry(.35f), mix4x(mix); int i = 0;
        for (; i + 4 <= n; i += 4) { const F4 l = F4::load(L + i), r = F4::load(R + i); (l + (F4::load(w[0] + i) * room4 - dry * l) * mix4x).store(L + i); (r + (F4::load(w[1] + i) * room4 - dry * r) * mix4x).store(R + i); }
        for (; i < n; ++i) { L[i] += (w[0][i] * kRoom - .35f * L[i]) * mix; R[i] += (w[1][i] * kRoom - .35f * R[i]) * mix; }
    }

private:
    struct Eq {
        EqBand b[kEqBands]; int id[kEqBands] = {}, stages = 0; struct { F4 p{0.f}, q{0.f}; } z[kEqBands];
        F4 run(F4 y) { const F4 two(2.f); for (int s = 0; s < stages; ++s) { const EqBand& c = b[s]; auto& m = z[id[s]]; const F4 v3 = y - m.q, v1 = F4(c.a1) * m.p + F4(c.a2) * v3, v2 = m.q + F4(c.a2) * m.p + F4(c.a3) * v3; m.p = two * v1 - m.p; m.q = two * v2 - m.q; y = F4(c.m0) * y + F4(c.m1) * v1 + F4(c.m2) * v2; } return y; }
    } eq, eqWas; int eqOf = -1, eqLeft = 0, eqBlend = 1; // the stages in use, and the ones before with the samples they are still heard for
    void equalize(float* L, float* R, int n, const float* v, float mix) {
        EqBand b[kEqBands]; int id[kEqBands]; const int stages = eqStages(v, sr, b, id); int used = 0; for (int s = 0; s < stages; ++s) used |= 1 << id[s];
        if (used != eqOf) { eqLeft = 0; if (even && eqOf >= 0 && !woke) { eqWas = eq; eqLeft = eqBlend = std::max(1, (int)(.006f * sr)); } eqOf = used; } // a cut or a band comes or goes while something sounds: both ways blend for 6 ms (1.17), until then the step between them clicked
        std::copy(b, b + stages, eq.b); std::copy(id, id + stages, eq.id); eq.stages = stages;
        for (int s = 0; s < kEqBands; ++s) if (!(used >> s & 1)) eq.z[s] = {}; // a stage that went flat starts clean next time
        for (int i = 0; i < n; ++i) {
            const F4 x = F4::of(L[i], R[i], 0, 0); F4 y = eq.run(x); if (eqLeft > 0) { const float t = (float)--eqLeft / eqBlend; y = y + (eqWas.run(x) - y) * F4(t * t * (3 - 2 * t)); }
            alignas(16) float o[4]; y.store(o); L[i] += (o[0] - L[i]) * mix; R[i] += (o[1] - R[i]) * mix;
        }
    }

    // ---- distortion. Every curve is applied through its antiderivative, which keeps aliasing down without oversampling.
    enum Dist { Warm, Hard, Fold, Tube, Tape, Diode, Over, Fuzz, Octave, Zigzag, Crush, LoFi, Console, Transformer, Exciter, Rectify, Bias, Squash, CleanAmp, CrunchAmp, LeadAmp, BassAmp, Chainsaw };
    static bool isAmp(int type) { return type >= CleanAmp && type <= BassAmp; }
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
    // Grit makes a sound rougher, not louder (1.17): what the distortion it adds has gained is taken off again, measured before and after over a fifth of a second. Until then the knob's right end was 8 dB louder
    // on most presets, and up to 19 on a soft one.
    static float energy(const float* L, const float* R, int n) { float e = 0; for (int i = 0; i < n; ++i) e += L[i] * L[i] + R[i] * R[i]; return e / n; }
    void asLoud(float* L, float* R, int n, float in, float share) {
        const float a = 1 - std::exp(-n / (.2f * sr)), was = taken; heardIn += (in - heardIn) * a; heardOut += (energy(L, R, n) - heardOut) * a;
        if (share <= 0) taken = 1; else if (heardIn > 1e-10f) taken = heardOut > heardIn ? std::pow(heardIn / heardOut, .5f * share) : 1;
        for (int i = 0; i < n; ++i) { const float g = was + (taken - was) * (i + 1) / n; L[i] *= g; R[i] *= g; }
    }
    float heardIn = 0, heardOut = 0, taken = 1; // and the gain now
    void driveBass(float* L, float* R, int n, const float* v, float mix) {
        for (int i = 0; i < n; i += 64) { const int m = std::min(64, n - i); float dry[2][64]; std::copy(L + i, L + i + m, dry[0]); std::copy(R + i, R + i + m, dry[1]);
            grind(L + i, R + i, m, v, mix); const float g = 1.2f + 2.4f * v[DistDrive] * mix; bassRig.bottom(dry[0], L + i, m, 0, g, sr); bassRig.bottom(dry[1], R + i, m, 1, g, sr); }
    }
    void distort(float* L, float* R, int n, int type, float drive, float tone, float mix) {
        if (type == Chainsaw) { chainsaw(L, R, n, drive, tone, mix); return; }
        if (isAmp(type)) { if (ampGate && type != CleanAmp) gate(L, R, n); if (even && (type == CrunchAmp || type == LeadAmp)) ampFine(L, R, n, type, drive, tone, mix); else amp(L, R, n, type, drive, tone, mix); return; }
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
    // ---- Chainsaw (1.26): a stage that leans to one side, one with more gain, a dead spot in the middle that buzzes as the wave crosses it, a hard top, then two narrow peaks in the middle. Four times the rate.
    // What lies under 130 Hz goes past it, so the bass stays whole.
    struct Saw { Twice<F4> twice[2]; F4 hp{0.f}, mid{0.f}, lp{0.f}, dc{0.f}, z[2][2] = {{F4(0.f), F4(0.f)}, {F4(0.f), F4(0.f)}}; } saw;
    void chainsaw(float* L, float* R, int n, float drive, float tone, float mix) {
        if (dType != Chainsaw) { dType = Chainsaw; saw = {}; toneNow = tone; } toneNow += (tone - toneNow) * (1 - std::exp(-n / (.01f * sr))); if (std::fabs(tone - toneNow) < 1e-4f) toneNow = tone;
        const float sr4 = 4 * sr; auto below = [&](float hz) { return F4(1 - std::exp(-6.2832f * hz / sr4)); }; const Bq q[2] = {peak(868, 2 + 4 * toneNow, 1.8f, sr4), peak(1278, 2 + 5 * toneNow, 1.8f, sr4)};
        const F4 hp = below(130), mid = below(70), top = below(4500 * std::exp2(1.6f * toneNow)), dc = below(12), gain(4 * std::exp2(drive * 5)), more(5.f), lean(.35f), off(std::tanh(.35f)), gap(.16f), one(1.f), back(.25f), zero(0.f), out(.34f);
        auto step = [&](F4 in) {
            saw.hp = saw.hp + (in - saw.hp) * hp; F4 y = tanhFine((in - saw.hp) * gain + lean) - off; saw.mid = saw.mid + (y - saw.mid) * mid; y = (y - saw.mid) * more;
            y = withSign(min4(max4(abs4(y) - gap, zero), one), y);
            for (int b = 0; b < 2; ++b) { F4* z = saw.z[b]; const F4 o = F4(q[b].b0) * y + z[0]; z[0] = F4(q[b].b1) * y - F4(q[b].a1) * o + z[1]; z[1] = F4(q[b].b2) * y - F4(q[b].a2) * o; y = o; }
            saw.lp = saw.lp + (y - saw.lp) * top; saw.dc = saw.dc + (saw.lp - saw.dc) * dc; return (saw.lp - saw.dc) * out + saw.hp; };
        for (int i = 0; i < n; ++i) { F4 p, q2, u[4]; saw.twice[0].up(F4::of(L[i], R[i], 0, 0), p, q2); saw.twice[1].up(p, u[0], u[1]); saw.twice[1].up(q2, u[2], u[3]); for (F4& x : u) x = step(x);
            p = saw.twice[1].down(u[0], u[1]); q2 = saw.twice[1].down(u[2], u[3]); float l, r; unpair4(back * saw.twice[0].down(p, q2), l, r); L[i] += (l - L[i]) * mix; R[i] += (r - R[i]) * mix; }
    }
    // ---- Follow (1.26). The distortion stands behind the filter and makes the top anew, so a closed Cutoff left the grit. Here what it adds goes through a 24 dB low-pass where the notes' filter stands,
    // with its envelope and LFOs: followHz, from Synth. At 0 it isn't there, at 1 it stands half an octave over the filter.
public:
    float followHz = 20000;
private:
    struct FollowZ { float a[2] = {}, b[2] = {}; } followZ[2]; float followG = -1;
    void grind(float* L, float* R, int n, const float* v, float mix) {
        const int type = (int)v[DistType]; const float much = v[DistFollow]; if (much <= 0) { followG = -1; distort(L, R, n, type, v[DistDrive], v[DistTone], mix); return; }
        if (followG < 0) followZ[0] = followZ[1] = {}; const float hz = std::min(.45f * sr, 20000 * std::pow(std::clamp(1.4f * followHz, 60.f, 20000.f) / 20000, much)), to = std::tan(3.14159265f * hz / sr), from = followG < 0 ? to : followG; followG = to;
        for (int at = 0; at < n; at += 16) { const int m = std::min(16, n - at); float* s[2] = {L + at, R + at}; float dry[2][16]; for (int c = 0; c < 2; ++c) std::copy(s[c], s[c] + m, dry[c]);
            distort(s[0], s[1], m, type, v[DistDrive], v[DistTone], 1);
            for (int i = 0; i < m; ++i) { const float g = from + (to - from) * (at + i + 1) / n; for (int c = 0; c < 2; ++c) { FollowZ& z = followZ[c]; float x = s[c][i];
                for (int k = 0; k < 2; ++k) { const float r = k ? .7654f : 1.8478f, h = (x - (r + g) * z.a[k] - z.b[k]) / (1 + g * (g + r)), b = g * h + z.a[k]; z.a[k] = g * h + b; x = g * b + z.b[k]; z.b[k] = g * b + x; }
                s[c][i] = dry[c][i] + (x - dry[c][i]) * mix; } } }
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
    // ---- Crunch and Lead without false tones (1.17). Their sixty dB of gain make overtones far beyond half the sample rate, which fold back between the notes: in a high solo they lay 23 to 30 dB
    // under it. This is the same amp at four times the rate, both sides side by side, for less than the old one costs. Its tone is the old one's: 14.5 kHz stands for what the old curve's mean took
    // off the top. Dry and wet are mixed inside, or the delay of the way up and down would comb them. Sounds of 1.17 only (even).
    static F4 tanhFine(F4 x) { x = min4(max4(x, F4(-4.97f)), F4(4.97f)); const F4 q = x * x; return x * (F4(135135.f) + q * (F4(17325.f) + q * (F4(378.f) + q))) / (F4(135135.f) + q * (F4(62370.f) + q * (F4(3150.f) + q * F4(28.f)))); } // to a ten thousandth
    static F4 squashFine(F4 x) { // 2 / pi * atan(pi / 2 * x)
        const F4 a = abs4(x) * F4(1.5707963f), one(1.f), z = min4(a, one) / max4(a, one), q = z * z, p = z * (F4(.9998660f) + q * (F4(-.3302995f) + q * (F4(.1801410f) + q * (F4(-.0851330f) + q * F4(.0208351f)))));
        return withSign(pickPositive(a - one, F4(1.5707963f) - p, p) * F4(.63661977f), x);
    }
    struct Fine { Twice<F4> twice[2]; F4 hp, bite, env, soft, sag, lp, dc, z[3][2]; } fine{};
    void ampFine(float* L, float* R, int n, int type, float drive, float tone, float mix) {
        const AmpVoice& a = ampVoice(type - CleanAmp); const float sr4 = 4 * sr; Fine& f = fine; auto time = [&](float s) { return F4(1 - std::exp(-1 / (s * sr4))); }; auto below = [&](float hz) { return F4(1 - std::exp(-6.2832f * hz / sr4)); };
        if (dType != type + 32) { dType = type + 32; f = {}; ampTone = -1; }
        toneNow += (tone - toneNow) * (1 - std::exp(-n / (.01f * sr))); if (std::fabs(tone - toneNow) < 1e-4f) toneNow = tone;
        if (std::fabs(toneNow - ampTone) > 1e-3f) { const float t = ampTone = toneNow; ampC[0] = shelfLo(a.loHz, a.lo0 + t * (a.lo1 - a.lo0), sr4); ampC[1] = peak(a.midHz, a.mid0 + t * (a.mid1 - a.mid0), .7f, sr4); ampC[2] = shelfHi(a.hiHz, a.hi0 + t * (a.hi1 - a.hi0), sr4); }
        const F4 g(a.gain * std::exp2(drive * a.span)), bite(std::exp2(a.bite / 6.02f) - 1), shift(a.shift), power(a.power), sag(a.sag), two(2.f), one(1.f), wet(mix * a.out), dry(1 - mix), back(.25f), in4(std::min(1.f, 100 * mix)); // the last: a mix that comes up from nothing fades in, delay and all
        const F4 up = time(.002f), down = time(.06f), sUp = time(.004f), sDown = time(.22f), hp = below(a.tight), bk = below(a.biteHz), soft = below(14500), lp = below(a.top), dc(6.2832f * 12 / sr4);
        auto step = [&](F4 in) { // the same as in amp()
            F4 x = in * g; f.hp = f.hp + (x - f.hp) * hp; x = x - f.hp; f.bite = f.bite + (x - f.bite) * bk; x = x + bite * (x - f.bite);
            const F4 over = min4(abs4(x), two) - f.env; f.env = f.env + over * pickPositive(over, up, down); const F4 off = shift * f.env;
            f.soft = f.soft + (tanhFine(x + off) - tanhFine(off) - f.soft) * soft; F4 y = f.soft;
            for (int b = 0; b < 3; ++b) { const Bq& q = ampC[b]; F4* z = f.z[b]; const F4 o = F4(q.b0) * y + z[0]; z[0] = F4(q.b1) * y - F4(q.a1) * o + z[1]; z[1] = F4(q.b2) * y - F4(q.a2) * o; y = o; }
            y = y * power; const F4 load = abs4(y) - f.sag; f.sag = f.sag + load * pickPositive(load, sUp, sDown); y = squashFine(y / (one + sag * f.sag));
            f.lp = f.lp + (y - f.lp) * lp; f.dc = f.dc + (f.lp - f.dc) * dc; return (f.lp - f.dc) * wet + in * dry;
        };
        for (int i = 0; i < n; ++i) {
            const F4 x = F4::of(L[i], R[i], 0, 0); F4 p, q, u[4]; f.twice[0].up(x, p, q); f.twice[1].up(p, u[0], u[1]); f.twice[1].up(q, u[2], u[3]); for (F4& v : u) v = step(v);
            p = f.twice[1].down(u[0], u[1]); q = f.twice[1].down(u[2], u[3]); unpair4(x + (back * f.twice[0].down(p, q) - x) * in4, L[i], R[i]);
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
    Bq cabC[5]; float cabZ[2][5][2] = {}; int cabKind = 0; float cabSr = 0, cabGain = 1;
    int cabLen = 2048; std::vector<float> cabLine[2] = {std::vector<float>(2048), std::vector<float>(2048)}; /* 26 ms of room, too short from 88.2 kHz on until 1.16 */ bool even = true, cabEven = true; int cabPos = 0, cabTap[2] = {}; float cabTapG[2] = {};
    float cabMic = -1, cabLpK = 1, cabLp[2] = {}, cabFar = 0; Bq cabProx; float cabProxZ[2][2] = {}; int cabRoom[2][4] = {}; float cabRoomG[2][4] = {};
    void cabinet(float* L, float* R, int n, const float* v) {
#ifdef TAPPARSAW_BENCH // dev/bench/riff.cpp listens at the guitar's own output
        static const bool plug = std::getenv("GUITAR_DI") != nullptr; if (plug) return;
#endif
        const int model = (int)v[InsModel]; const int electric = familyOf(model) == FamGuitar ? GuitarKind::kind(model).electric : 0, ampType = isAmp((int)v[DistType]) ? (int)v[DistType] - CleanAmp : -1; static const int byAmp[4] = {1, 2, 2, 4};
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
    OrganAmp organAmp; Rotary rotary;
    void chorus(float* L, float* R, int n, int type, float rate, float depth, float mix, float push = 0) {
        if (type != chType) { // another type takes over in a 4 ms dip
            chDip -= n / (.004f * sr); if (chDip <= 0) { chDip = 0; if (type == kRotary || chType == kRotary) { ch[0].clear(); ch[1].clear(); rotary.clear(); } chType = type; chFast = 0; for (float& t : chAt) t = -1; } } else chDip = std::min(1.f, chDip + n / (.004f * sr));
        const float m1 = mix * chDip, m0 = chMix; chMix = m1;
        if (chType == kRotary) { rotary.process(L, R, n, sr, rate, depth, push, m0, m1, ch[0], ch[1]); return; }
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
        if (dlNow < 0 || (woke && target != dlGoal)) dlNow = target; dlGoal = target;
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
    // Every channel into every other, at equal power, and `sign` at the end: 1, or -1 for upside down.
    static void mix8(const float* const* x, int n, Step8& out, const float* sign) {
        const F4 g0(.35355339f * sign[0]), g1(.35355339f * sign[1]), g2(.35355339f * sign[2]), g3(.35355339f * sign[3]), g4(.35355339f * sign[4]), g5(.35355339f * sign[5]), g6(.35355339f * sign[6]), g7(.35355339f * sign[7]);
        for (int q = 0; q < n; q += 4) {
            const F4 x0 = F4::load(x[0] + q), x1 = F4::load(x[1] + q), x2 = F4::load(x[2] + q), x3 = F4::load(x[3] + q), x4 = F4::load(x[4] + q), x5 = F4::load(x[5] + q), x6 = F4::load(x[6] + q), x7 = F4::load(x[7] + q);
            const F4 p0 = x0 + x1, p1 = x0 - x1, p2 = x2 + x3, p3 = x2 - x3, p4 = x4 + x5, p5 = x4 - x5, p6 = x6 + x7, p7 = x6 - x7;
            const F4 a0 = p0 + p2, a1 = p1 + p3, a2 = p0 - p2, a3 = p1 - p3, b0 = p4 + p6, b1 = p5 + p7, b2 = p4 - p6, b3 = p5 - p7;
            ((a0 + b0) * g0).store(out[0] + q); ((a1 + b1) * g1).store(out[1] + q); ((a2 + b2) * g2).store(out[2] + q); ((a3 + b3) * g3).store(out[3] + q); ((a0 - b0) * g4).store(out[4] + q); ((a1 - b1) * g5).store(out[5] + q); ((a2 - b2) * g6).store(out[6] + q); ((a3 - b3) * g7).store(out[7] + q);
        }
    }
    // One step of eight long echoes: each read between two samples at a distance that sways, then darker and weaker.
    static void tail(const Rows& b, const float* len, const float* add, float* lp, const float* gain, F4 dark4, Step8& out, int n) {
        alignas(16) float at[kStep][8], x[8][kStep], y[8][kStep]; const float *px[8], *py[8]; // the samples themselves, and the ones before them
        F8 l = F8::load(len), low = F8::load(lp); const F8 step = F8::load(add), g = F8::load(gain), dark(dark4, dark4); for (int i = 0; i < n; ++i) { l.store(at[i]); l = l + step; }
        for (int j = 0; j < 8; ++j) {
            const int d = (int)at[0][j]; if (d == (int)at[n - 1][j]) { py[j] = b.from(j, d + 1); px[j] = py[j] + 1; continue; }
            for (int i = 0; i < kStep; ++i) { const float* p = b.from(j, (int)at[std::min(i, n - 1)][j] + 1 - i); y[j][i] = p[0]; x[j][i] = p[1]; } px[j] = x[j]; py[j] = y[j]; // the distance goes over a whole number on the way
        }
        struct Square { F4 v[4]; Square(const float* const* p, int q) : v{F4::load(p[0] + q), F4::load(p[1] + q), F4::load(p[2] + q), F4::load(p[3] + q)} { turn4(v[0], v[1], v[2], v[3]); } };
        for (int q = 0; q < n; q += 4) {
            Square c(px, q), c2(px + 4, q); const Square d(py, q), d2(py + 4, q);
            for (int i = 0; i < 4 && q + i < n; ++i) {
                const F8 a = F8::load(at[q + i]), now(c.v[i], c2.v[i]), was(d.v[i], d2.v[i]); low = low + (now + (was - now) * (a - F8(toFloat(toInt(a.a)), toFloat(toInt(a.b)))) - low) * dark; const F8 y8 = low * g; c.v[i] = y8.a; c2.v[i] = y8.b;
            }
            turn4(c.v[0], c.v[1], c.v[2], c.v[3]); turn4(c2.v[0], c2.v[1], c2.v[2], c2.v[3]); for (int k = 0; k < 4; ++k) { c.v[k].store(out[k] + q); c2.v[k].store(out[4 + k] + q); }
        }
        low.store(lp);
    }
    static constexpr float kRoom = .78f;

    float sr = 44100, mx[kNumFx] = {}; FxOrder now = kFxDefault; float dip = 1;
    int dType = -1; float dx[2] = {}, dDc[2] = {}, dHp[2] = {}, dPre[2] = {}, dPost[2] = {}, dHold[2] = {}, dNext[2] = {}, dTone[2] = {}, dTone2[2] = {}, dCount = 0, toneNow = 1; double dF[2] = {};
    float phPos = 0, phA[2] = {}, phFb[2] = {}, apz[2][6] = {};
    Line ch[2]; float chPos = 0, chFast = 0, chAt[4] = {-1, -1, -1, -1}, chLp[4] = {}, chDip = 1, chMix = 0; int chType = 0;
    Line dl[2]; float dlNow = -1, dlGoal = 0, dlLp[2] = {}, dlHp[2] = {}, dlDip = 1, dlMix0 = 0; int dlRoute = 0, dlFilter = 0; Echo echo[2][2];
    Rows rv, rv2, diff[kRounds]; Line pre[2]; float base2[8] = {}, lp2[8] = {}; bool wasDense = false; float base[8] = {}, lp[8] = {}, rvPos = 0, rvPos2 = .3f, rvSize = 1, rvShelf[2][2] = {}, rvLen[8] = {}, rvIn[2] = {}, rvCut[2] = {}; int reach[kRounds][8] = {}, rvPre = 1; bool rvFresh = true;
    struct Room { bool walks = false; float walked = -1, air = -1, damp = -1, size = -1, decay = -1, sg = 0, sa = 1, m1 = 0, m2 = 0, dark = 1, soft = 1, g[8] = {}, g2[8] = {}; } room; // what the reverb's knobs came to at the last look
};

} // namespace engine
