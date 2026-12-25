// The hall of the cinematic kits, since 1.1.0 (Kit::room 2): a step above what Reverb.h's room gives in Big. That one has 22 ms at most
// before it answers and no first echoes of its own. Here the strike stands alone for 25 to 70 ms, then come sixteen first echoes, each
// of them eight small ones as from a rough wall, with the walls far apart behind them: a long tail that is dense from the start.
// Next to nothing under 100 Hz goes in, so the sub of a hit stays dry, in the middle, and out of the way of what plays next.
// How the highs and the lows fade is Room's own law, so Tone and Decay mean the same in both.
#pragma once
#include "Reverb.h"

namespace nb {

class Hall {
public:
    void prepare(float rate) {
        sr = rate; const float ms = .001f * sr;
        for (auto& p : pre) p.size((int)(72 * ms));
        for (int k = 0; k < kRounds; ++k) diff[k].size((int)(std::max(kSpan[k], k ? kTapMs[k * kTaps / 2 - 1] : 0) * kMost * ms) + 2); // the first echoes are read from the second and the third
        for (auto& t : tank) t.size((int)((kMs[kLines - 1] * kMost + 1) * ms) + 4);
        for (int s = 0; s < 2; ++s) cut[s] = engine::EqBand::make(engine::EqBand::LowCut, 150, 0, s ? 1.3066f : .5412f, sr);
        turn[0] = turn[1] = 0; flush();
    }
    void flush() {
        for (auto& p : pre) p.clear();
        for (auto& d : diff) d.clear();
        for (auto& t : tank) t.clear();
        for (float& x : lp) x = 0;
        for (float& x : lo) x = 0;
        for (float& x : top) x = 0;
        std::memset(cz, 0, sizeof cz); std::memset(late, 0, sizeof late); soft[0] = soft[1] = 0; fresh = true;
    }
    void wake() { fresh = true; } // as in Room
    // L and R: what the pads send in, the hall alone out. size and tone 0..1, decay in seconds (at 1 kHz)
    void process(float* L, float* R, int n, float size, float decay, float tone) {
        using engine::F4;
        const float to = .7f + .6f * size, most = .34f * n / sr; if (fresh) at = to; // a new Size: the walls move slowly, as in Room
        at += std::clamp((to - at) * .02f, -most, most); if (std::fabs(to - at) < 1e-3f) at = to;
        const float ms = .001f * sr; moving = false; auto walk = [&](Way& d, float want) { const int w = std::max(1, (int)want); if (fresh) d.to = w; d.from = d.to; d.to += (w > d.to) - (w < d.to); moving |= d.to != d.from; }; // a sample further in every block, faded over
        for (int k = 0; k < kRounds; ++k) for (int j = 0; j < 8; ++j) walk(reach[k][j], kPlace[k][j] * kSpan[k] * at * ms);
        for (int t = 0; t < kTaps; ++t) walk(tap[t], kTapMs[t] * at * ms);
        walk(wait, (25 + 45 * size - kTapMs[0] * at) * ms); // the first echo's own way counts too
        const float hi = .16f + .74f * tone, corner = 2600 * std::exp2(1.7f * tone), a = 1 - std::exp(-6.2832f * std::min(corner, .4f * sr) / sr), b = 1 - std::exp(-6.2832f * 200 / sr);
        if (at != madeAt || decay != madeDecay || tone != madeTone || fresh) { // every line's loss in one round
            madeAt = at; madeDecay = decay; madeTone = tone; const float airAt = std::min(8000.f, .5f * sr), c = std::cos(6.2832f * airAt / sr), perSecond = 48 * (1.35f - tone) * (airAt / 8000) * (airAt / 8000); // at a rate under 16 kHz: what the air takes at the end of the range (at 8 kHz it took everything, and the room was silent)
            for (int j = 0; j < kLines; ++j) {
                const float t = kMs[j] * .001f * at, s = -3 * t / decay; mid[j] = std::pow(10.f, s); high[j] = std::pow(10.f, s * (1 / hi - 1)); low[j] = 1 - std::pow(10.f, s * (1 / .6f - 1));
                const float G = std::pow(10.f, -.1f * perSecond * t), u = 1 - G * c, w = 1 - G; air[j] = 1 - (u - std::sqrt(std::max(0.f, u * u - w * w))) / w;
            }
        }
        float len[kLines], add[kLines]; // every line sways a little, each at its own moment, so that no tone settles in the tail
        for (int g = 0; g < 2; ++g) { turn[g] += (g ? .53f : .31f) * n / sr; turn[g] -= std::floor(turn[g]); }
        for (int j = 0; j < kLines; ++j) { const float want = (kMs[j] * at + kSway * std::sin(6.2832f * (turn[j & 1] + .125f * (j >> 1)))) * ms; if (fresh) line[j] = want; len[j] = line[j]; add[j] = (want - line[j]) / n; line[j] = want; }
        fresh = false;
        const float in = 1 - std::exp(-6.2832f * std::min(5000 * std::exp2(2 * tone), .45f * sr) / sr), dull = 1 - std::exp(-6.2832f * std::min(2500 * std::exp2(2 * tone), .45f * sr) / sr);
        F4 gl[kTaps] = {F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0)}, gr[kTaps] = {F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0), F4(0)};
        for (int t = 0; t < kTaps; ++t) { // an odd number of minus signs keeps all eight small echoes of a lane apart
            const float g = (t < 8 ? .14f : .26f) * std::pow(10.f, -.07f * (t & 7) / 1.4f), p = kPan[t]; alignas(16) float s[4] = {1, 1, 1, 1}, q[4] = {1, 1, 1, 1}; s[t & 3] = -1; q[(t * 3 + 1) & 3] = -1; const float e = t & 4 ? -1.f : 1.f;
            gl[t] = F4::load(s) * F4(e * g * std::sqrt(1 - p)); gr[t] = F4::load(q) * F4(g * std::sqrt(1 + p)); }
        static const float t1[4] = {1, -1, -1, 1}, t2[4] = {-1, -1, 1, 1}; const F4 s1 = F4::load(t1), s2 = F4::load(t2), fa(a), fb(b);
        for (int i = 0; i < n; ++i) {
            float x[2] = {L[i], R[i]};
            for (int c = 0; c < 2; ++c) { for (int s = 0; s < 2; ++s) x[c] = svf(cut[s], cz[c][s], x[c]); soft[c] += (x[c] - soft[c]) * in; pre[c].push(soft[c]); x[c] = pre[c].at(wait.to); if (moving) x[c] += (pre[c].at(wait.from) - x[c]) * (1 - (i + 1.f) / n); }
            alignas(16) const float e0[4] = {x[0], x[1], x[0], x[1]}; F4 p = F4::load(e0), q = p * s1; const float way = (i + 1.f) / n; spread(0, p, q, way); p = p * s1; q = q * s2;
            spread(1, p, q, way); p = p * s2; q = q * s1; spread(2, p, q, way); p = p * s1; q = q * s2;
            F4 el[2] = {F4(0), F4(0)}, er[2] = {F4(0), F4(0)}; for (int t = 0; t < kTaps; ++t) { // eight as a wall gives them back, eight from further, broken up once more
                const int k = t >> 3; const engine::Lanes& g = diff[k + 1]; auto from = [&](int d) { return g.b.get() + (size_t)((g.w - d) & g.mask) * 8; }; const float* v = from(tap[t].to); F4 l = F4::load(v), r = F4::load(v + 4);
                if (moving) { const float* o = from(tap[t].from); const F4 f(1 - way), a = F4::load(o), b = F4::load(o + 4); l = l + (a - l) * f; r = r + (b - r) * f; }
                el[k] = el[k] + l * gl[t]; er[k] = er[k] + r * gr[t];
            }
            alignas(16) float e[8], d[kLines]; p.store(e); q.store(e + 4);
            for (int j = 0; j < kLines; ++j) { const int w = (int)len[j]; const float f = len[j] - w, o = tank[j >> 3].at(j & 7, w); d[j] = o + (tank[j >> 3].at(j & 7, w + 1) - o) * f; len[j] += add[j]; } // between two samples: the highs it costs are fewer than the walls take
            F4 v[4] = {F4::load(d), F4::load(d + 4), F4::load(d + 8), F4::load(d + 12)};
            const float w[2] = {(d[0] - d[2] + d[4] - d[6] + d[8] - d[10] + d[12] - d[14]) * 1.13f + (e[0] + e[3] - e[4] + e[7]) * .32f, (d[1] - d[3] + d[5] - d[7] - d[9] + d[11] - d[13] + d[15]) * 1.13f + (e[1] - e[2] + e[5] + e[6]) * .32f};
            for (int g = 0; g < 4; ++g) {
                F4 l = F4::load(lp + 4 * g), o = F4::load(lo + 4 * g); l = l + (v[g] - l) * fa; F4 y = l + (v[g] - l) * F4::load(high + 4 * g); // the walls take the highs
                F4 z = F4::load(top + 4 * g); z = z + (y - z) * F4::load(air + 4 * g); y = z; z.store(top + 4 * g); // the air takes the very top
                o = o + (y - o) * fb; y = (y - o * F4::load(low + 4 * g)) * F4::load(mid + 4 * g); l.store(lp + 4 * g); o.store(lo + 4 * g); v[g] = y; // the lows, then everything
            }
            Room::mix8(v[0], v[1]); Room::mix8(v[2], v[3]); const F4 h(.70710678f), a0 = (v[0] + v[2]) * h, a1 = (v[1] + v[3]) * h, a2 = (v[0] - v[2]) * h, a3 = (v[1] - v[3]) * h; // every line into every other
            const F4 f(.35f); tank[0].push(a0 + p * f, a1 + q * f); tank[1].push(a2 + q * f * s1, a3 - p * f * s2);
            auto sum = [](F4 k) { alignas(16) float k4[4]; k.store(k4); return k4[0] + k4[1] + k4[2] + k4[3]; };
            late[0] += (sum(el[1]) - late[0]) * dull; late[1] += (sum(er[1]) - late[1]) * dull; // the later half of the first echoes has been further
            L[i] = (w[0] + sum(el[0]) + late[0]) * kLevel; R[i] = (w[1] + sum(er[0]) + late[1]) * kLevel;
        }
    }

private:
    static constexpr int kRounds = 3, kLines = 16, kTaps = 16; static constexpr float kMost = 1.32f, kLevel = .5f, kSway = .35f;
    static constexpr float kSpan[kRounds] = {8, 27, 53}; // ms at medium size
    // The distances are the best of 15,000 sets tried: with them the tail repeats itself least at the sizes from middle to large.
    static constexpr float kPlace[kRounds][8] = {{.021f, .292f, .434f, .548f, .505f, .848f, .892f, .990f}, {.063f, .565f, .161f, .917f, .368f, .020f, .977f, .326f}, {.543f, .210f, .813f, .298f, .045f, .695f, .257f, .860f}};
    static constexpr float kTapMs[kTaps] = {5.1f, 22.7f, 17.3f, 20.5f, 39.5f, 33.8f, 48.6f, 51.8f, 40.4f, 42.4f, 43.9f, 56.3f, 59.6f, 69.8f, 76.7f, 82.7f};
    static constexpr float kPan[kTaps] = {-.35f, .45f, .1f, -.6f, .7f, -.2f, .3f, -.75f, .55f, -.45f, .8f, -.1f, .25f, -.7f, .6f, -.3f};
    static constexpr float kMs[kLines] = {62.0f, 65.9f, 68.5f, 74.6f, 78.3f, 81.9f, 87.0f, 93.1f, 98.8f, 103.1f, 110.9f, 118.2f, 124.8f, 134.9f, 142.7f, 150.0f};
    static float svf(const engine::EqBand& b, float* z, float x) { const float v3 = x - z[1], v1 = b.a1 * z[0] + b.a2 * v3, v2 = z[1] + b.a2 * z[0] + b.a3 * v3; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; return b.m0 * x + b.m1 * v1 + b.m2 * v2; }
    struct Way { int from = 1, to = 1; }; // how far back an echo is read, at the start of a block and at its end
    void spread(int k, engine::F4& p, engine::F4& q, float way) { // one round of eight echoes, every channel into every other
        diff[k].push(p, q); const Way* d = reach[k]; const engine::Lanes& g = diff[k];
        alignas(16) float u[8]; for (int j = 0; j < 8; ++j) u[j] = g.at(j, d[j].to);
        if (moving) for (int j = 0; j < 8; ++j) u[j] += (g.at(j, d[j].from) - u[j]) * (1 - way);
        p = engine::F4::load(u); q = engine::F4::load(u + 4); Room::mix8(p, q);
    }
    engine::Lanes diff[kRounds], tank[2]; engine::Line pre[2]; engine::EqBand cut[2]; float cz[2][2][2] = {}, late[2] = {}, soft[2] = {};
    alignas(16) float lp[kLines] = {}, lo[kLines] = {}, top[kLines] = {}, air[kLines] = {}, mid[kLines] = {}, high[kLines] = {}, low[kLines] = {};
    float sr = 44100, at = 1, turn[2] = {}, line[kLines] = {}, madeAt = 0, madeDecay = 0, madeTone = -1; Way reach[kRounds][8], tap[kTaps], wait; bool fresh = true, moving = false;
};

} // namespace nb
