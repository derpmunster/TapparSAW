// NiilBongo's own reverb, since 1.0.13 (Eetu on the reel: the reverb needs more air, its damping and tone did not do the grooves
// justice). Up to 1.0.12 the drums went through TapparSAW's, which cuts the highs before the room and again on every round
// through it: at 8 kHz its tail was gone in a third of the time the middle rings, 8 to 10 dB under it, and no setting of Tone
// got past that. That is right for a pad and dull for drums.
// Here every band has its own decay time, as in a real room: the walls take a share of the highs, the air itself takes the very
// top (36 dB a second at 8 kHz, whatever the room), and the lows go a little sooner too, so nothing booms. At Tone 60 % the highs
// ring as in a live room with hard walls, below that the walls are softer, above it there is more air than a real room has.
// Sixteen lines instead of eight, because a bright tail shows every single echo that a dark one hides. Kits and projects from
// before keep the old one (Kit::room).
#pragma once
#include <cmath>
#include "../../engine/Effects.h" // Lanes, Line and F4
#include "Dsp.h"

namespace nb {

class Room {
public:
    void prepare(float rate) {
        sr = rate; for (int k = 0; k < kRounds; ++k) diff[k].size((int)(kSpan[k] * kMost * .001f * sr) + 2);
        for (auto& t : tank) t.size((int)(kMs[kLines - 1] * kMost * .001f * sr) + 64);
        for (auto& p : pre) p.size((int)(.03f * sr));
        turn = 0; ears.hz = 0; // at another sample rate its filters are worked out anew
        flush();
    }
    void flush() {
        for (auto& d : diff) d.clear();
        for (auto& t : tank) t.clear();
        for (auto& p : pre) p.clear();
        for (float& x : lp) x = 0;
        for (float& x : lo) x = 0;
        for (float& x : top) x = 0;
        ears.clear();
        soft[0] = soft[1] = 0; fresh = true;
    }
    void wake() { fresh = true; } // it has rested, and nothing rings that could be bent out of tune: a new Size needs no walk
    // L and R: what the pads send in, the room alone out. size and tone 0..1, decay in seconds (at 1 kHz)
    void process(float* L, float* R, int n, float size, float decay, float tone) {
        using engine::F4;
        const float sc = .4f + 1.2f * size, most = .34f * n / sr; if (fresh) at = sc; // a new Size: the walls move slowly enough (3 %) that what still rings is not bent out of tune
        at += std::clamp((sc - at) * .02f, -most, most); if (std::fabs(sc - at) < 1e-3f) at = sc;
        // where the echoes of the spreading rounds fall; while Size moves they walk there sample by sample
        static const float place[kRounds][8] = {{.052f, .187f, .334f, .441f, .588f, .672f, .851f, .964f}, {.031f, .214f, .289f, .467f, .541f, .738f, .806f, .991f}, {.083f, .146f, .371f, .402f, .617f, .693f, .874f, .942f}};
        for (int k = 0; k < kRounds; ++k) for (int j = 0; j < 8; ++j) { const int to = std::max(1, (int)(place[k][(j * 5 + 3 * k) & 7] * kSpan[k] * sc * .001f * sr)); int& d = reach[k][j]; d = fresh ? to : d + (to > d) - (to < d); }
        { const int to = (int)((4 + 18 * size) * .001f * sr) + 1; wait = fresh ? to : wait + (to > wait) - (to < wait); }
        // every line's loss in one round: the middle rings `decay`, the highs a share of it that Tone sets, the lows .75 of it
        const float hi = .16f + .74f * tone, corner = 2600 * std::exp2(1.7f * tone), a = 1 - std::exp(-6.2832f * std::min(corner, .4f * sr) / sr), b = 1 - std::exp(-6.2832f * 180 / sr);
        if (at != madeAt || decay != madeDecay || tone != madeTone || fresh) {
            madeAt = at; madeDecay = decay; madeTone = tone; const float airAt = std::min(8000.f, .5f * sr), c = std::cos(6.2832f * airAt / sr), perSecond = 48 * (1.35f - tone) * (airAt / 8000) * (airAt / 8000); // at a rate under 16 kHz: what the air takes at the end of the range (at 8 kHz it took everything, and the room was silent)
            for (int j = 0; j < kLines; ++j) {
                const float t = kMs[j] * .001f * at, s = -3 * t / decay; mid[j] = std::pow(10.f, s); high[j] = std::pow(10.f, s * (1 / hi - 1)); low[j] = 1 - std::pow(10.f, s * (1 / .75f - 1));
                const float G = std::pow(10.f, -.1f * perSecond * t), u = 1 - G * c, w = 1 - G; air[j] = 1 - (u - std::sqrt(std::max(0.f, u * u - w * w))) / w; // a one-pole filter that loses exactly that much at 8 kHz
            }
        }
        // four of the lines sway by a third of a millisecond, so the tail never settles into a tone. The others stand on whole samples and lose nothing.
        turn += .47f * n / sr; turn -= std::floor(turn); const float sw = std::sin(6.2832f * turn), cw = std::cos(6.2832f * turn), sway[4] = {sw, cw, -sw, -cw};
        float len[kLines], add[kLines]; bool still = !fresh;
        for (int j = 0; j < kLines; ++j) {
            float to = kMs[j] * .001f * sr * at; if (j % 4 == 1) to += sway[j / 4] * .00033f * sr; else if (at == sc) to = std::round(to);
            if (fresh) reachT[j] = to; len[j] = reachT[j]; add[j] = (to - reachT[j]) / n; reachT[j] = to; if (j % 4 != 1) still &= add[j] == 0 && len[j] == std::floor(len[j]);
        }
        int whole[kLines]; for (int j = 0; j < kLines; ++j) whole[j] = (int)len[j];
        F4 swayed = four(len[1], len[5], len[9], len[13]); const F4 swaying = four(add[1], add[5], add[9], add[13]), minusL = four(-0.f, 0, 0, 0), minusR = four(0, -0.f, 0, 0);
        fresh = false;
        const float in = tone < .5f ? 1 - std::exp(-6.2832f * std::min(20000 * std::exp2((tone - .5f) * 4), .45f * sr) / sr) : 1;
        ears.set(180 * std::exp2(.9f * tone), 9500, tone < .5f ? (tone - .5f) * 18 : (tone - .5f) * 11, sr);
        static const float t1[4] = {1, -1, -1, 1}, t2[4] = {-1, -1, 1, 1}; const F4 s1 = F4::load(t1), s2 = F4::load(t2), fa(a), fb(b);
        for (int i = 0; i < n; ++i) {
            pre[0].push(L[i]); pre[1].push(R[i]); float x[2] = {pre[0].at(wait), pre[1].at(wait)};
            for (int c = 0; c < 2; ++c) { soft[c] += (x[c] - soft[c]) * in; x[c] = soft[c]; }
            F4 p = four(x[0], x[1], x[0], x[1]), q = p * s1;
            for (int k = 0; k < kRounds; ++k) {
                diff[k].push(p, q); const int* d = reach[k]; const engine::Lanes& g = diff[k];
                p = four(g.at(0, d[0]), g.at(1, d[1]), g.at(2, d[2]), g.at(3, d[3])); q = four(g.at(4, d[4]), g.at(5, d[5]), g.at(6, d[6]), g.at(7, d[7])); mix8(p, q); if (k & 1) p = p * s2, q = q * s1; else p = p * s1, q = q * s2;
            }
            float d[kLines];
            if (still) { float s[4]; read4(swayed).store(s); swayed = swayed + swaying; for (int j = 0; j < kLines; ++j) d[j] = j % 4 == 1 ? s[j >> 2] : tank[j >> 3].at(j & 7, whole[j]); }
            else for (int j = 0; j < kLines; ++j) { d[j] = read(j, len[j]); len[j] += add[j]; }
            F4 v[4] = {four(d[0], d[1], d[2], d[3]), four(d[4], d[5], d[6], d[7]), four(d[8], d[9], d[10], d[11]), four(d[12], d[13], d[14], d[15])};
            // left: d0 - d2 + d4 - d6 + d8 - d10 + d12 - d14, right: d1 - d3 + d5 - d7 - d9 + d11 - d13 + d15, and of the first echoes 0 + 3 - 4 + 7 and 1 - 2 + 5 + 6 of the eight
            const F4 rings = v[0] - upper(v[0]) + v[1] - upper(v[1]) + flip(v[2], minusR) + flip(upper(v[2]), minusL) + flip(v[3], minusR) + flip(upper(v[3]), minusL), first = p + flip(upperTurned(p), minusR) + flip(q, minusL) + upperTurned(q);
            const F4 out = ears.run(plus(first * F4(.4f), rings, F4(.7071f))) * F4(kLevel);
            for (int g = 0; g < 4; ++g) {
                F4 l = F4::load(lp + 4 * g), o = F4::load(lo + 4 * g); l = l + (v[g] - l) * fa; F4 y = l + (v[g] - l) * F4::load(high + 4 * g); // the walls take the highs
                F4 z = F4::load(top + 4 * g); z = z + (y - z) * F4::load(air + 4 * g); y = z; z.store(top + 4 * g); // the air takes the very top
                o = o + (y - o) * fb; y = (y - o * F4::load(low + 4 * g)) * F4::load(mid + 4 * g); l.store(lp + 4 * g); o.store(lo + 4 * g); v[g] = y; // the lows, then everything
            }
            mix8(v[0], v[1]); mix8(v[2], v[3]); const F4 h(.70710678f), a0 = (v[0] + v[2]) * h, a1 = (v[1] + v[3]) * h, a2 = (v[0] - v[2]) * h, a3 = (v[1] - v[3]) * h; // every line into every other
            const F4 f(.35f); tank[0].push(a0 + p * f, a1 + q * f); tank[1].push(a2 + q * f * s1, a3 - p * f * s2);
            unpair4(out, L[i], R[i]);
        }
    }

    static void mix8(engine::F4& a, engine::F4& b) { // every channel into every other, at equal power
        using engine::F4; a = stir4(a); b = stir4(b); const F4 k(.35355339f), s = (a + b) * k; b = (a - b) * k; a = s;
    }

private:
    static constexpr int kRounds = 3, kLines = 16; static constexpr float kMost = 1.65f, kLevel = .8f;
    static constexpr float kSpan[kRounds] = {5, 13, 31}; // ms at medium size
    static constexpr float kMs[kLines] = {29.3f, 31.9f, 34.7f, 37.1f, 41.3f, 43.9f, 47.3f, 51.1f, 53.9f, 57.7f, 61.1f, 66.7f, 71.3f, 76.9f, 82.3f, 88.1f};
    struct Ear { // what leaves the room: the lows cut (12 dB per octave), a little less around 3 kHz where a snare cracks and a room turns harsh, and the air lifted
        engine::EqBand cut, dip; float k = 0, up = 1, hz = 0, shelf = 1e9f; engine::F4 z[4] = {zero(), zero(), zero(), zero()}, h = zero(); // left and right side by side
        static engine::F4 zero() { return engine::F4(0.f); } void clear() { for (auto& s : z) s = zero(); h = zero(); }
        void set(float low, float high, float db, float sr) {
            if (low == hz && db == shelf) return;
            hz = low; shelf = db; cut = engine::EqBand::make(engine::EqBand::LowCut, low, 0, .7071f, sr); dip = engine::EqBand::make(engine::EqBand::Bell, 3000, -2.2f, .6f, sr);
            k = 1 - std::exp(-6.2832f * std::min(high, .4f * sr) / sr); up = std::pow(10.f, db / 20);
        }
        static engine::F4 eq(const engine::EqBand& b, engine::F4* q, engine::F4 x) { using engine::F4; const F4 two(2.f), v3 = x - q[1], v1 = plus(F4(b.a2) * v3, F4(b.a1), q[0]), v2 = plus(plus(q[1], F4(b.a2), q[0]), F4(b.a3), v3); q[0] = less(two, v1, q[0]); q[1] = less(two, v2, q[1]); return plus(plus(F4(b.m1) * v1, F4(b.m0), x), F4(b.m2), v2); }
        engine::F4 run(engine::F4 x) { const engine::F4 y = eq(dip, z + 2, eq(cut, z, x)); h = plus(h, y - h, engine::F4(k)); return plus(h, y - h, engine::F4(up)); }
    };
    float read(int j, float d) const { // between the samples, through four of them: two would dull the highs on every round
        const int i = (int)d; const float f = d - i; const engine::Lanes& t = tank[j >> 3]; const int c = j & 7; if (f == 0) return t.at(c, i);
        const float ym = t.at(c, i - 1), y0 = t.at(c, i), y1 = t.at(c, i + 1), y2 = t.at(c, i + 2);
        return y0 + f * (y1 - ym * (1 / 3.f) - y0 * .5f - y2 * (1 / 6.f) + f * ((ym + y1) * .5f - y0 + f * ((y2 - ym) * (1 / 6.f) + (y0 - y1) * .5f)));
    }
    engine::F4 read4(engine::F4 d) const { // the same for the four lines that sway: 1, 5, 9 and 13
        using engine::F4; const engine::I4 whole = engine::toInt(d); uint32_t w[4]; whole.store(w); const F4 f = d - engine::toFloat(whole); const engine::Lanes &a = tank[0], &b = tank[1];
        auto from = [&](int k) { return four(a.at(1, (int)w[0] + k), a.at(5, (int)w[1] + k), b.at(1, (int)w[2] + k), b.at(5, (int)w[3] + k)); };
        const F4 ym = from(-1), y0 = from(0), y1 = from(1), y2 = from(2), third(1 / 3.f), half(.5f), sixth(1 / 6.f);
        const F4 in = plus(less(ym + y1, half, y0), f, plus((y0 - y1) * half, y2 - ym, sixth)); return plus(y0, f, plus(minus(minus(minus(y1, ym, third), y0, half), y2, sixth), f, in));
    }
    engine::Lanes diff[kRounds], tank[2]; engine::Line pre[2]; Ear ears;
    alignas(16) float lp[kLines] = {}, lo[kLines] = {}, top[kLines] = {}, air[kLines] = {}, mid[kLines] = {}, high[kLines] = {}, low[kLines] = {};
    float sr = 44100, at = 1, turn = 0, reachT[kLines] = {}, soft[2] = {}, madeAt = 0, madeDecay = 0, madeTone = -1; int reach[kRounds][8] = {}, wait = 1; bool fresh = true;
};

} // namespace nb
