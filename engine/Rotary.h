// What stands behind the organ (1.25): its amplifier, and the speaker that turns, which is the last of the chorus types and works on any sound.
//   The speaker: one channel in, split at 800 Hz. Above it a horn turns, below it a drum, each with a motor of its own: they take their time to get to a new speed, the drum longer than the horn. Two microphones
//   hear them from two sides. A rotor that looks at a microphone is louder there, a little brighter for the horn, and nearer, so its pitch bends as it comes and goes. What looks away is heard back from the
//   cabinet's wall. The lowest notes go around the drum and hardly move.
//   Measured in a real one, 44 notes through the horn and 32 through the drum at both speeds (Zenodo 3562442, CC BY 4.0), and the winding up in recordings of another one (freesound 136652 and 136653, CC0).
#pragma once
#include <algorithm>
#include <cmath>

namespace engine {

struct Rotary {
    static constexpr float kFast = 7, kDrumPace = .85f, kSplit = 800, kStill = 300, kSide = .16f; // the wheel's top speed in turns a second; the drum against the horn; Hz; how far the microphones stand to each side, in turns
    float turns[2] = {.1f, .4f}, speed[2] = {-1, -1}, late[6] = {-1, -1, -1, -1, -1, -1}, loud[6] = {}, dark[2] = {}, still[2] = {}; // where the horn and the drum look, how fast they turn; each way to a microphone: how late, how loud, how dark
    float ic[2] = {}, low = 0, hum = 0, shade[2] = {}, top[2][2] = {};
    void clear() { speed[0] = speed[1] = -1; for (float& x : late) x = -1; ic[0] = ic[1] = low = hum = shade[0] = shade[1] = 0; top[0][0] = top[0][1] = top[1][0] = top[1][1] = 0; }
    static float wanted(float rate, float push) { return rate * std::pow(std::max(1.f, kFast / rate), push); } // the mod wheel pushes it up to full speed
    template <class Line> static float read(const Line& l, float d) { const int i = (int)d; const float f = d - i, a = l.at(i - 1), b = l.at(i), c = l.at(i + 1), e = l.at(i + 2); return b + .5f * f * (c - a + f * (2 * a - 5 * b + 4 * c - e + f * (3 * (b - c) + e - a))); }
    // Rate: the horn's turns a second. Depth: how much the turning is heard. push: the mod wheel, 0 to 1. m0, m1: the mix at the start and the end of these samples.
    template <class Line> void process(float* L, float* R, int n, float sr, float rate, float depth, float push, float m0, float m1, Line& horn, Line& drum) {
        const float dt = n / sr, want = wanted(rate, push), one = 1.f / n, ms = .001f * sr, swing = std::pow(depth, .8f);
        for (int r = 0; r < 2; ++r) { const float to = want * (r ? kDrumPace : 1); if (speed[r] < 0) speed[r] = to; const float slow = r ? (to > speed[r] ? 2.2f : 2.6f) : to > speed[r] ? .45f : .8f; speed[r] += (to - speed[r]) * (1 - std::exp(-dt / slow)); turns[r] += speed[r] * dt; turns[r] -= std::floor(turns[r]); }
        // Where each way to a microphone is at the end of these samples. 0 to 3: the horn, straight and by the wall, left and right. 4 and 5: the drum
        float to[6], gain[6], dim[2], bass[2]; const float hornDb = 20 * swing, drumDb = 17 * swing;
        for (int c = 0; c < 2; ++c) {
            const float side = c ? kSide : -kSide, face = std::cos(6.2831853f * (turns[0] - side)), away = .5f * (1 - face), look = .5f * (1 - std::cos(6.2831853f * (-turns[1] - side))); // the drum turns the other way
            to[2 * c] = (.6f + .9f * swing * away) * ms; gain[2 * c] = std::pow(10.f, -.05f * hornDb * away); to[2 * c + 1] = (1.75f + .9f * swing * (1 - away)) * ms; gain[2 * c + 1] = .32f * std::pow(10.f, -.05f * hornDb * (1 - away)); dim[c] = away;
            to[4 + c] = (.6f + 1.1f * swing * look) * ms; gain[4 + c] = std::pow(10.f, -.05f * drumDb * look); bass[c] = std::pow(10.f, -.05f * 2 * swing * look); }
        const float makeUp = std::pow(10.f, .05f * .36f * hornDb), drumUp = std::pow(10.f, .05f * .36f * drumDb); for (int k = 0; k < 6; ++k) gain[k] *= k < 4 ? makeUp : drumUp; // as loud on average as it went in
        float by[6], more[6], dimBy[2], bassBy[2]; const bool first = late[0] < 0; for (int k = 0; k < 6; ++k) { if (first) { late[k] = to[k]; loud[k] = gain[k]; } by[k] = (to[k] - late[k]) * one; more[k] = (gain[k] - loud[k]) * one; }
        for (int c = 0; c < 2; ++c) { const float a = 1 - std::exp(-6.2831853f * std::min(.4f * sr, 11000 * std::exp2(-1.6f * swing * dim[c])) / sr); if (first) { dark[c] = a; still[c] = bass[c]; } dimBy[c] = (a - dark[c]) * one; bassBy[c] = (bass[c] - still[c]) * one; }
        const float g = std::tan(3.14159265f * kSplit / sr), a1 = 1 / (1 + g * (g + 2)), a2 = g * a1, a3 = g * a2, split = 1 - std::exp(-6.2831853f * kStill / sr), rumble = 6.2831853f * 45 / sr;
        const float tg = std::tan(3.14159265f * std::min(6500.f, .42f * sr) / sr), t1 = 1 / (1 + tg * (tg + 1.2f)), t2 = tg * t1, t3 = tg * t2; // the horn has little to say above 6 kHz
        for (int i = 0; i < n; ++i) {
            const float x = .5f * (L[i] + R[i]), v3 = x - ic[1], v1 = a1 * ic[0] + a2 * v3, v2 = ic[1] + a2 * ic[0] + a3 * v3; ic[0] = 2 * v1 - ic[0]; ic[1] = 2 * v2 - ic[1];
            low += (v2 - low) * split; hum += (low - hum) * rumble; horn.push(2 * v1 + v2 - x); drum.push(v2 - low); // the horn's half the other way up, so that the two halves meet at the split
            for (int k = 0; k < 6; ++k) { late[k] += by[k]; loud[k] += more[k]; }
            const float m = m0 + (m1 - m0) * (i + 1) * one;
            for (int c = 0; c < 2; ++c) {
                dark[c] += dimBy[c]; still[c] += bassBy[c]; shade[c] += (read(horn, late[2 * c]) * loud[2 * c] - shade[c]) * dark[c]; const float h = shade[c] + read(horn, late[2 * c + 1]) * loud[2 * c + 1];
                const float w3 = h - top[c][1], w1 = t1 * top[c][0] + t2 * w3, w2 = top[c][1] + t2 * top[c][0] + t3 * w3; top[c][0] = 2 * w1 - top[c][0]; top[c][1] = 2 * w2 - top[c][1];
                float& s = c ? R[i] : L[i]; s += (1.1f * (w2 + drum.read(late[4 + c]) * loud[4 + c] + (low - hum) * still[c]) - s) * m;
            }
        }
    }
};

// The organ's amplifier: clean at first, then full chords growl. A valve's curve, a little off its middle, taken through its integral so that it folds nothing back.
struct OrganAmp {
    struct Side { double at = 0; float dc = 0, top = 0; } side[2]; bool on = false; // the last sample in, and the two filters
    static double lncosh(double x) { const double a = std::fabs(x); return a + std::log1p(std::exp(-2 * a)) - .69314718056; }
    void process(float* L, float* R, int n, float drive, float sr) {
        if (drive <= 0) { on = false; return; }
        const double off = .4 * std::min(1.f, 2 * drive), t = std::tanh(off), slope = 1 / (1 - t * t); const float s = .35f * std::exp2(4.6f * drive), r = .36f * s, out = r / (std::tanh(r) * s), hp = 6.2831853f * 12 / sr, lp = 1 - std::exp(-6.2831853f * std::min(.45f * sr, 15000 * std::exp2(-1.4f * drive)) / sr);
        auto F = [&](double x) { return (lncosh(x + off) - x * t) * slope; }; auto run = [&](Side& q, float* x) { if (!on) q = {s * x[0], 0, x[0]};
            double last = F(q.at); for (int i = 0; i < n; ++i) { const double to = s * x[i], d = to - q.at, now = F(to); const float y = (float)(std::fabs(d) > 1e-5 ? (now - last) / d : (std::tanh(.5 * (to + q.at) + off) - t) * slope); q.at = to; last = now; q.dc += (y - q.dc) * hp; q.top += ((y - q.dc) * out - q.top) * lp; x[i] = q.top; } };
        const bool alike = std::equal(L, L + n, R) && (!on || (side[0].at == side[1].at && side[0].dc == side[1].dc && side[0].top == side[1].top)); // an organ is the same on both sides until its speaker
        run(side[0], L); if (alike) { std::copy(L, L + n, R); side[1] = side[0]; } else run(side[1], R); on = true;
    }
};

} // namespace engine
