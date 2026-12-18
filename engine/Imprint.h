// Morph: the changing tone colour of a recording, pressed onto the synth.
// A recording is reduced to 24 band levels every 10 ms, plus its body (Body.h).
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include "Body.h"
#include "Simd.h"
#include "WaveTable.h"

namespace engine {

constexpr int kBands = 24;
constexpr float kFrameRate = 100;
constexpr int kMaxFrames = 1200; // 12 s
constexpr int kMaxSourceSeconds = 300; // how much of a long file is read
inline float bandHz(int b) { return 90 * std::pow(11000.f / 90, b / (kBands - 1.f)); }

struct Imprint {
    char name[40] = "";
    int frames = 0;
    std::vector<uint8_t> level; // frames * kBands, 0 = -48 dB, 255 = +15.75 dB, 192 = unity
    std::shared_ptr<const BodyModel> body; // what rings in it
    static float gain(uint8_t v) { return v ? std::pow(10.f, (v - 192) * .25f / 20) : 0; }
};

// Mono samples to imprint. Returns false when there is nothing usable in them.
inline bool analyse(const float* x, size_t n, double sr, const char* name, Imprint& out) {
    if (sr < 4000 || n < (size_t)(sr * .03)) return false;
    float peak = 0; for (size_t i = 0; i < n; ++i) if (std::isfinite(x[i])) peak = std::max(peak, std::fabs(x[i]));
    if (peak < 1e-4f) return false;
    size_t a = 0, b = n; while (a < n && !(std::fabs(x[a]) > peak * .02f)) ++a; while (b > a && !(std::fabs(x[b - 1]) > peak * .006f)) --b; // trim silence
    a = a > (size_t)(sr * .005) ? a - (size_t)(sr * .005) : 0;
    const double hop = sr / kFrameRate; const int frames = std::min(kMaxFrames, (int)((b - a) / hop));
    if (frames < 3) return false;
    size_t N = 1024; while (N < sr * .03) N <<= 1;
    std::vector<std::complex<double>> f(N); std::vector<float> e((size_t)frames * kBands); std::vector<float> loud(frames);
    for (int t = 0; t < frames; ++t) {
        const long c = (long)(a + (t + .5) * hop) - (long)N / 2;
        for (size_t i = 0; i < N; ++i) { const long k = c + (long)i; const double w = .5 - .5 * std::cos(6.283185307 * i / N); const float v = k >= 0 && k < (long)n && std::isfinite(x[k]) ? x[k] / peak : 0; f[i] = v * w; }
        fft(f, false);
        for (int q = 0; q < kBands; ++q) { // triangular, overlapping bands
            const double lo = bandHz(q - 1), mid = bandHz(q), hi = bandHz(q + 1); double s = 1e-12, ws = 1e-9;
            const int i0 = std::max(1, (int)(lo * N / sr)), i1 = std::min((int)N / 2 - 1, (int)std::ceil(hi * N / sr));
            for (int i = i0; i <= i1; ++i) { const double h = i * sr / N, w = h < mid ? (h - lo) / (mid - lo) : (hi - h) / (hi - mid); if (w > 0) { s += w * std::norm(f[i]); ws += w; } }
            e[t * kBands + q] = (float)(10 * std::log10(s / ws + 1e-10) + 3 * std::log2(mid / 1000)); // levels a natural 3 dB per octave fall
        }
        double s = 0; for (int q = 0; q < kBands; ++q) s += std::pow(10., e[t * kBands + q] / 10); loud[t] = (float)(10 * std::log10(s / kBands + 1e-10));
    }
    // A single pitch shows up as spiky harmonics. Blur over frequency so the formants remain, not the note.
    std::vector<float> row(kBands);
    for (int t = 0; t < frames; ++t) { float* r = &e[t * kBands]; for (int q = 0; q < kBands; ++q) { const float l = r[std::max(0, q - 1)], h = r[std::min(kBands - 1, q + 1)]; row[q] = 10 * std::log10((.5f * std::pow(10.f, l / 10) + std::pow(10.f, r[q] / 10) + .5f * std::pow(10.f, h / 10)) / 2); } std::copy(row.begin(), row.end(), r); }
    // Remove the recording's overall tilt, keep its character.
    double mean[kBands] = {}; for (int t = 0; t < frames; ++t) for (int q = 0; q < kBands; ++q) mean[q] += std::max(e[t * kBands + q] - loud[t], -40.f) / frames;
    double sy = 0, sxy = 0, sxx = 0; for (int q = 0; q < kBands; ++q) { const double u = q - (kBands - 1) / 2.; sy += mean[q]; sxy += u * mean[q]; sxx += u * u; }
    const double slope = sxy / sxx; (void)sy;
    const float top = *std::max_element(loud.begin(), loud.end());
    out.frames = frames; out.level.resize((size_t)frames * kBands); std::snprintf(out.name, sizeof out.name, "%s", name);
    for (int t = 0; t < frames; ++t) {
        double p = 0; float v[kBands];
        for (int q = 0; q < kBands; ++q) { v[q] = e[t * kBands + q] - (float)(slope * .8 * (q - (kBands - 1) / 2.)); p += std::pow(10., v[q] / 10); }
        const float norm = (float)(10 * std::log10(p / kBands + 1e-12)), shape = .45f * std::max(loud[t] - top, -60.f); // half the loudness contour survives
        for (int q = 0; q < kBands; ++q) out.level[t * kBands + q] = (uint8_t)std::clamp((int)std::lround((std::max(v[q] - norm, bandHz(q) < 260 ? -9.f : -34.f) + shape) * 4 + 192), 0, 255); // the floor keeps low end under high-pitched recordings
    }
    out.body = std::make_shared<BodyModel>(analyseBody(x, n, sr)); return true;
}

// Minimal, defensive WAV reader: 8/16/24/32-bit and float, any channel count.
inline bool readWav(const uint8_t* d, size_t size, std::vector<float>& mono, double& rate) {
    auto u16 = [&](size_t p) { return (uint32_t)(d[p] | d[p + 1] << 8); }; auto u32 = [&](size_t p) { return u16(p) | u16(p + 2) << 16; };
    if (size < 44 || std::memcmp(d, "RIFF", 4) || std::memcmp(d + 8, "WAVE", 4)) return false;
    uint32_t fmt = 0, ch = 0, bits = 0; rate = 0;
    for (size_t p = 12; p + 8 <= size;) {
        const size_t len = u32(p + 4), body = p + 8;
        if (!std::memcmp(d + p, "fmt ", 4) && len >= 16 && body + 16 <= size) { fmt = u16(body); ch = u16(body + 2); rate = u32(body + 4); bits = u16(body + 14); if (fmt == 0xFFFE && len >= 26 && body + 26 <= size) fmt = u16(body + 24); }
        else if (!std::memcmp(d + p, "data", 4)) {
            const uint32_t bytes = bits / 8; if (!ch || ch > 64 || rate < 4000 || rate > 400000 || bits % 8 || bytes < 1 || bytes > 4 || !(fmt == 1 || (fmt == 3 && bits == 32))) return false;
            const size_t avail = std::min(len, size - body), n = std::min(avail / (bytes * ch), (size_t)(rate * kMaxSourceSeconds)); mono.assign(n, 0);
            for (size_t i = 0; i < n; ++i) { float s = 0; for (uint32_t c = 0; c < ch; ++c) { const uint8_t* q = d + body + (i * ch + c) * bytes; float v;
                if (fmt == 3) std::memcpy(&v, q, 4); else if (bytes == 1) v = (q[0] - 128) / 128.f; else if (bytes == 2) v = (int16_t)(q[0] | q[1] << 8) / 32768.f; else if (bytes == 3) v = (int32_t)((uint32_t)q[0] << 8 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 24) / 2147483648.f; else v = (int32_t)(q[0] | (uint32_t)q[1] << 8 | (uint32_t)q[2] << 16 | (uint32_t)q[3] << 24) / 2147483648.f;
                s += std::isfinite(v) ? v : 0; } mono[i] = s / ch; }
            return n > 0;
        }
        p = body + len + (len & 1); if (len > size) return false;
    }
    return false;
}

bool readAudio(const uint8_t* d, size_t size, std::vector<float>& mono, double& rate); // WAV or MP3

// Window thread replaces the imprint, audio thread plays it. Same scheme as WaveSlot.
class ImprintSlot {
public:
    void set(const Imprint& i) {
        std::lock_guard<std::mutex> g(m); cur = i;
        int free = 0; for (int k = 0; k < 4; ++k) if (k != latest && k != hold) { free = k; break; }
        auto& s = play[free]; s.body = i.body; s.frames = i.frames; s.gain.resize(i.level.size()); for (size_t k = 0; k < i.level.size(); ++k) s.gain[k] = Imprint::gain(i.level[k]);
        latest = free;
    }
    Imprint get() const { std::lock_guard<std::mutex> g(m); return cur; }
    struct Play { int frames = 0; std::vector<float> gain; std::shared_ptr<const BodyModel> body; };
    const Play& use() { for (;;) { const int w = latest; hold = w; if (latest == w) return play[w]; } }
private:
    mutable std::mutex m; Imprint cur; Play play[4]; std::atomic<int> latest{0}, hold{0};
};

// 24 band-pass pairs per side with the imprint's levels as gains, plus a little valve-style rounding.
class MorphBank {
public:
    enum Mode { Off, Stab, Loop };
    float position() const { return shownPos; } // 0..1 for the display
    void prepare(double rate) { sr = (float)rate; shiftNow = 99; reset(); }
    void reset() { std::memset(z, 0, sizeof z); std::memset(g, 0, sizeof g); amt = 0; }
    void trigger() { pos = 0; fresh = true; }

    // `grain` breaks the map into small pieces: every band reads its own spot near the playhead and keeps jumping to new ones.
    void process(float* L, float* R, int n, const ImprintSlot::Play& p, int mode, float amount, float speed, float shift, float smoothMs, float grain = 0) {
        const float want = mode == Off || p.frames < 2 ? 0 : amount;
        amt += (want - amt) * (1 - std::exp(-n / (.02f * sr))); if (want == 0 && amt < 1e-4f) { amt = 0; return; }
        if (shift != shiftNow) { shiftNow = shift; tune(shift); }
        // where we are in the recording
        float target[kBands] = {};
        if (p.frames >= 2 && mode != Off) {
            const double last = p.frames - 1; double at = pos;
            if (mode == Loop) { at = std::fmod(pos, 2 * last); if (at > last) at = 2 * last - at; } // there and back: never a seam
            const int i = std::min((int)std::min(at, last), p.frames - 2); const float f = (float)std::min(1., at - i);
            const float tail = mode == Stab && pos > last ? std::exp(-(float)(pos - last) / 12) : 1; // past the end, the colour falls away
            if (grain <= 0) for (int b = 0; b < kBands; ++b) { const float* a = &p.gain[(size_t)i * kBands]; target[b] = (a[b] + (a[b + kBands] - a[b]) * f) * tail; }
            else for (int b = 0; b < kBands; ++b) { // two overlapping grains per band
                float sum = 0; for (Piece& g : piece[b]) {
                    g.left -= (float)n / sr; if (g.left <= 0) { g.len = .025f + .05f * (.5f + .5f * roll()); g.left = &g == &piece[b][0] ? g.len : std::min(g.len, piece[b][0].left * .5f + g.len * .5f); g.away = grain * 14 * roll(); g.gain = std::exp2(grain * .9f * roll()); }
                    const double q = std::clamp(at + (double)g.away, 0., last); const int j = std::min((int)q, p.frames - 2); const float* a = &p.gain[(size_t)j * kBands]; const float u = g.left / g.len; sum += (a[b] + (a[b + kBands] - a[b]) * (float)(q - j)) * g.gain * 4 * u * (1 - u); }
                target[b] = sum * .75f * tail; }
            shownPos = (float)(std::min(at, last) / last);
            pos += (double)n / sr * kFrameRate * speed;
        }
        const float c = 1 - std::exp(-n / ((fresh ? 1.5f : .5f * smoothMs * (1 - .7f * grain)) * .001f * sr)); fresh = false;
        float step[kBands], now[kBands]; for (int b = 0; b < kBands; ++b) { now[b] = g[b]; g[b] += (target[b] - g[b]) * c; step[b] = (g[b] - now[b]) / n; }
        for (int ch = 0; ch < 2; ++ch) {
            float* s = ch ? R : L; float (*q)[kBands] = z[ch]; alignas(16) float gg[kBands]; std::copy(now, now + kBands, gg);
            for (int i = 0; i < n; ++i) {
                const float x = s[i]; F4 sum(0.f); const F4 in(x), two(2.f);
                for (int b = 0; b < kBands; b += 4) { // two band-pass stages in series, four bands at once
                    const F4 A1 = F4::load(a1 + b), A2 = F4::load(a2 + b), A3 = F4::load(a3 + b), K = F4::load(k + b); F4 v = in;
                    for (int st = 0; st < 4; st += 2) {
                        const F4 s1 = F4::load(q[st] + b), s2 = F4::load(q[st + 1] + b), v3 = v - s2;
                        const F4 v1 = A1 * s1 + A2 * v3, v2 = s2 + A2 * s1 + A3 * v3;
                        (two * v1 - s1).store(q[st] + b); (two * v2 - s2).store(q[st + 1] + b); v = v1 * K;
                    }
                    const F4 G = F4::load(gg + b) + F4::load(step + b); G.store(gg + b);
                    sum = sum + v * G * F4::load(sign + b);
                }
                alignas(16) float t[4]; sum.store(t); float y = (t[0] + t[1] + t[2] + t[3]) * 1.5f;
                y = y > 0 ? y / (1 + .16f * y) : y / (1 - .10f * y); // soft and slightly uneven, like a warm summing stage
                s[i] = x + (y - x) * amt;
            }
        }
    }

private:
    void tune(float shift) {
        for (int b = 0; b < kBands; ++b) {
            const float hz = std::min(bandHz(b) * std::exp2(shift / 12), .44f * sr), gv = std::tan(3.14159265f * hz / sr); k[b] = .30f; // Q about 3
            a1[b] = 1 / (1 + gv * (gv + k[b])); a2[b] = gv * a1[b]; a3[b] = gv * a2[b]; sign[b] = b & 1 ? -1.f : 1.f; // alternating, so neighbours add instead of cancelling
        }
    }
    struct Piece { float left = 0, len = .05f, away = 0, gain = 1; } piece[kBands][2]; uint32_t dice = 77; float roll() { dice ^= dice << 13; dice ^= dice >> 17; dice ^= dice << 5; return (int32_t)dice / 2147483648.f; }
    float sr = 44100, amt = 0, shiftNow = 99; std::atomic<float> shownPos{0}; double pos = 0; bool fresh = false;
    alignas(16) float a1[kBands], a2[kBands], a3[kBands], k[kBands], sign[kBands], z[2][4][kBands] = {}; float g[kBands] = {};
};

struct BuiltIn { const char* name; int frames; const char* data; }; // one frame per 20 ms
extern const BuiltIn kBuiltIns[]; extern const int kNumBuiltIns;

std::shared_ptr<const BodyModel> builtInBody(int index); // unpacked once, shared by every plugin in the project

inline Imprint builtInImprint(int index) {
    const BuiltIn& b = kBuiltIns[index]; Imprint i; std::snprintf(i.name, sizeof i.name, "%s", b.name); i.frames = b.frames * 2 - 1; i.level.resize((size_t)i.frames * kBands);
    auto val = [&](int f, int q) { int c = (unsigned char)b.data[f * kBands + q]; if (c > 92) --c; return (c - 33) * 255 / 93; };
    for (int f = 0; f < i.frames; ++f) for (int q = 0; q < kBands; ++q) i.level[(size_t)f * kBands + q] = (uint8_t)((val(f / 2, q) + val((f + 1) / 2, q)) / 2);
    i.body = builtInBody(index); return i;
}

// For imprints saved before 1.4, which have no body: harmonics as loud as the map is on average, and a soft hiss.
inline std::shared_ptr<const BodyModel> bodyFromMap(const Imprint& im) {
    for (int i = 0; i < kNumBuiltIns; ++i) if (!std::strcmp(im.name, kBuiltIns[i].name)) return builtInBody(i);
    auto m = std::make_shared<BodyModel>(); if (im.frames < 3) return m;
    double mean[kBands] = {}, all = 0; for (int f = 0; f < im.frames; ++f) for (int b = 0; b < kBands; ++b) { const float g = Imprint::gain(im.level[(size_t)f * kBands + b]); mean[b] += (double)g * g / im.frames; }
    for (int k = 0; k < 24; ++k) { const float hz = 220.f * (k + 1), at = std::log(hz / 90) / std::log(11000.f / 90) * (kBands - 1); const int b = std::clamp((int)at, 0, kBands - 2); const double g = (mean[b] + (mean[b + 1] - mean[b]) * (at - b)) / ((k + 1.) * (k + 1.)); m->ratio[k] = (float)(k + 1); m->gain[k] = (float)std::sqrt(g); m->ring[k] = .34f / std::sqrt(k + 1.f); all += g; }
    if (all <= 0) return m;
    for (float& g : m->gain) g /= (float)std::sqrt(all);
    m->modes = 24; m->held = 1; m->knock = .1f; m->breath = .1f; uint32_t s = 7; float z = 0; for (int i = 0; i < BodyModel::kNoise; ++i) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; z += ((int32_t)s / 2147483648.f - z) * .4f; m->noise[i] = BodyModel::pack(z * (i < BodyModel::kStrike ? 1 - (float)i / BodyModel::kStrike : 1)); }
    return m;
}

} // namespace engine
