// The low end (1.16): one clean, steady tone under the note, in the middle and after every effect. It listens to how much of that tone
// the sound has already and plays only what is missing, in step with it. So nothing cancels, nothing doubles, the lows of a detuned
// stack stop beating, and a sound that has its low end already stays as it is.
#pragma once
#include <algorithm>
#include <cmath>

namespace engine {

class LowTone {
public:
    void reset() { *this = LowTone(); }
    bool sounding() const { return std::fabs(play[0]) + std::fabs(play[1]) > 1e-6f; }
    static float amount(float knob) { return 2 * knob * knob; } // fine steps at the bottom of the knob, plenty at the top
    // Under a low B there is little to hear and a lot of headroom to lose; over 110 Hz it would be one more voice. It fades towards both.
    static float taper(float hz) { return hz < 30 ? (hz / 30) * (hz / 30) : hz > 110 ? 110 / hz : 1; }

    // One control step, added to both sides alike. hz: the tone's pitch. want: how loud it should be at the step's end. fresh: a note starts here.
    void process(float* L, float* R, int n, float hz, float want, bool fresh, float sr) {
        hz = std::clamp(hz, 8.f, 500.f); if (fresh) settle = 4 / hz, since = 0;
        const float turn = 6.2831853f * hz / sr, k = 1 - std::exp(-.3f * turn), step = 1 - std::exp(-.3f * turn * n), rc = std::cos(turn), rs = std::sin(turn), per = 1.f / n;
        float c = std::cos(6.2831853f * (float)phase), s = std::sin(6.2831853f * (float)phase); phase += (double)hz * n / sr; phase -= std::floor(phase);
        const float add0 = (next[0] - play[0]) * per, add1 = (next[1] - play[1]) * per;
        for (int i = 0; i < n; ++i) {
            const float m = L[i] + R[i], re = m * c, im = -m * s; // the middle, turned by the tone itself: what stands still is the sound's own share of it
            for (int q = 0; q < 2; ++q) { const float x = q ? im : re; once[q] += (x - once[q]) * k; own[q] += (once[q] - own[q]) * k; }
            play[0] += add0; play[1] += add1; const float y = play[0] * c - play[1] * s; L[i] += y; R[i] += y;
            const float c1 = c * rc - s * rs; s = c * rs + s * rc; c = c1;
        }
        // the tone comes in as slowly as the sound's own share is heard, a cycle or so, and takes its place in the wave from it; it goes faster than it comes
        const float drop = 1 - std::exp(-.8f * turn * n); rise += (want - rise) * (want < rise ? drop : step); level += (rise - level) * (rise < level ? drop : step); const float has = std::sqrt(own[0] * own[0] + own[1] * own[1]), dt = n / sr;
        if (has > 1e-6f) { const float off = std::atan2(at[0] * own[1] - at[1] * own[0], at[0] * own[0] + at[1] * own[1]), most = 6.2831853f * dt * (settle > 0 ? 40.f : 1.f) * has / (has + level + 1e-9f), by = std::clamp(off, -most, most), bc = std::cos(by), bs = std::sin(by); const float x = at[0] * bc - at[1] * bs; at[1] = at[0] * bs + at[1] * bc; at[0] = x;
            const float size = 1 / std::sqrt(at[0] * at[0] + at[1] * at[1]); at[0] *= size; at[1] *= size; if (since > 1.2f / hz && std::fabs(off) < .15f) settle = 0; }
        settle = std::max(0.f, settle - dt); since += dt;
        const float share = level < 1e-7f ? 0 : std::clamp(3.3333f * level / std::max(has, 1e-9f) - 2.3333f, 0.f, 1.f), full = std::max(has, level); // a sound that has plenty of its own is left alone
        for (int q = 0; q < 2; ++q) next[q] = share * (full * at[q] - own[q]);
    }

private:
    double phase = 0; float once[2] = {}, own[2] = {}, play[2] = {}, next[2] = {}, at[2] = {1, 0}, rise = 0, level = 0, settle = 0, since = 0;
};

} // namespace engine
