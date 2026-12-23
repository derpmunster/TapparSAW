// 1.0.14 (Eetu on the crashes: "too tonal", "lighter and more airy", "a bit more of a midrange splash at the start, but that should decay
// quickly and leave room for an airy decay", "match the crashes from classic drum kits and cymbals as closely as possible"): a cymbal
// with all of its modes.
// The older Cymbal (Voice.h) adds up 384 tones whose highs come at once and which soon ring as steady notes. Measured on recorded crashes, a
// real one starts with the stick and a dense, note-free splash in the middle, its highs climb for a tenth to a quarter of a second, and
// what rings on is so dense that no note stands out: an 18 inch plate has a mode every 12 Hz or so, all the way up.
// So here are all of them, some 1,400 a hit. Every 10 ms each puts its few bins into a spectrum, and one inverse FFT makes left and
// right at once. The modes never hold quite still (they waver by a few Hz, widely while the metal is still shaking), which keeps the
// tail a shimmer. Every band of the spectrum has its own level, its own swell after the stick, and two rates of fall.
// Heard, that was still "a metallic, machine-like drone" with "too much of a sustained tonality": what rang on for seconds were tones, however
// many. So now most of a cymbal is noise, in the very shape of its modes (same bands, same swell, same falls, same power); the
// modes that are left are the metal in it.
#pragma once
#include "Dsp.h"

namespace nb {

struct BronzeBand { float hz, level, dip, swell, fall, ring, down, air; }; // Hz; dB; dB missing at the strike, and the s it takes to come; s to fall by 60 dB at first and later on; dB down where the later rate takes over; how much of the band is noise (0 all metal, 1 all noise)
struct BronzeKind { // one cymbal. Levels and times typed in by hand, set against measurements of real cymbals and drum machines
    const char* name;
    float gap, uneven;              // Hz from one mode to the next, and how unequal they are (0: all alike)
    float waver, settled, calm;     // how far the modes waver in Hz right after a hard hit and once settled, and the s in between
    float decay, splash, swell;     // what Decay, Splash time and Swell time say when it plays as written
    float stick, stickHz, stickMs;  // the stick: level, Hz, ms
    float bits, top, end;           // a sampler's grain: bits (0: none), the highest Hz, and the s after which the sound is cut (0: never)
    int bands; BronzeBand band[9];
    float melt = 0;                 // s in which its metal melts into air: it rings at the stick and leaves no note behind (0: the share stays as it is)
    float grain = 0;                // dB: fine hills and valleys in its air, a 24th of an octave apart and the same at every hit, as a plate's are. Even noise is a hiss; with them the ear hears metal, and still no note
};

struct BronzeHit { float tune = 1, decay = 1, tone = 0, air = 0, stick = 1, splash = 1, splashTime = 1, swell = 1, swellTime = 1, width = 1, soft = 0; }; // tune to swellTime: times the kind's own, but tone and air: -1..1, 0 as the kind has it; soft: 0 a full hit, 1 the softest

class BronzeBank {
public:
    static constexpr int kMost = 1472, kZones = 36, kLobe = 4, kFine = 32, kPad = 8;
    void prepare(float rate) {
        sr = rate; n = rate > 100000 ? 4096 : rate > 50000 ? 2048 : 1024; hop = n / 2; fft = &Fft::of(n); noise = noiseTable(); lobe();
        for (auto* v : {&bin, &rr, &ri, &gain, &qr, &qi, &pr, &pi, &was}) v->assign(kMost, 0.f);
        for (auto* v : {&re, &im}) v->assign(n, 0.f); arch.resize(n); for (int i = 0; i < n; ++i) arch[i] = std::sin(3.14159265f * (i + .5f) / n); for (auto& v : spec) v.assign(n / 2 + 2 * kPad + 2, 0.f); rough.assign(n / 2 + 1, 1.f); for (auto& v : acc) v.assign(n, 0.f);
        made = nullptr; pos = 0;
    }
    void start(const BronzeKind& kind, const BronzeHit& h, Rng& hit) {
        k = &kind; const float frame = hop / sr;
        if (made != &kind || madeTune != h.tune || madeWidth != h.width) build(kind, h.tune, h.width);
        end = kind.end > 0 ? kind.end * h.decay : 0; time = 0;
        for (int z = 0; z <= kZones; ++z) { zone[z] = zoneOf(kind, h, z); zone[z].a *= scale; zone[z].b *= scale; }
        melts = kind.melt > 0 ? std::exp(-frame / kind.melt) : 1; airy = melts < 1; for (int z = 0; z <= kZones; ++z) airy |= zone[z].air > 0;
        for (int i = 0; i < count; ++i) { const float ph = 3.14159265f * hit.next(); pr[i] = std::cos(ph); pi[i] = std::sin(ph); was[i] = 0; }
        const float bins = n / sr; waver = kind.waver * (1 - .6f * h.soft) * bins; settled = kind.settled * bins; calm = std::exp(-frame / kind.calm);
        sway = .1f * (1 - h.soft); for (int g = 0; g < 4; ++g) { swayAt[g] = 3.14159265f * hit.next(); swayBy[g] = kTau * (1.7f + 1.1f * hit.next()) * frame; } // it swings on its stand
        level[0] = level[1] = 0; shake = hit.s; for (auto& v : acc) std::fill(v.begin(), v.end(), 0.f); next(); next(); pos = 0; // the frame centred on the hit, and the one after it
        if (h.stick > 0 && kind.stick > 0) { // the stick itself: a few ms of noise, duller when it comes down softly
            Svf f; f.tune(kind.stickHz * std::pow(h.tune, .5f) * std::exp2(-1.2f * h.soft + .4f * h.tone), .55f, sr); const float K = std::exp(-1 / (kind.stickMs * .001f * sr)); float e = kind.stick * h.stick * .8f; const int m = std::min(hop, (int)(.02f * sr));
            for (int i = 0; i < m; ++i, e *= K) { const float x = f.bandpass(hit.next()) * e; acc[0][i] += x; acc[1][i] += x; }
        }
        grains();
    }
    void get(float& l, float& r) { if (pos == hop) { next(); pos = 0; grains(); } l = acc[0][pos]; r = acc[1][pos++]; }
    bool over() const { return end > 0 && time > end + 2 * hop / sr; }

private:
    struct Zone { float a, b, ka, kb, dip, kd, metal, air; };
    static const float* lobe() { // the Hann window seen from the frequency side: 8 bins for each of kFine places a mode can have between two bins
        static const std::vector<float> t = [] { std::vector<float> v((kFine + 1) * 2 * kLobe); auto sinc = [](double x) { return std::fabs(x) < 1e-9 ? 1. : std::sin(3.14159265358979 * x) / (3.14159265358979 * x); };
            for (int f = 0; f <= kFine; ++f) for (int j = 0; j < 2 * kLobe; ++j) { const double x = j - (kLobe - 1) - (double)f / kFine; v[f * 2 * kLobe + j] = (float)((j & 1 ? -1 : 1) * (.5 * sinc(x) + .25 * sinc(x - 1) + .25 * sinc(x + 1))); } return v; }();
        return t.data();
    }
    Zone zoneOf(const BronzeKind& kind, const BronzeHit& h, int z) const { // one zone of the spectrum: its level and how it moves, read off the kind's bands
        const float f = mid[z], at = std::log2(f / h.tune), frame = hop / sr; int b = 0; while (b < kind.bands - 2 && at > std::log2(kind.band[b + 1].hz)) ++b;
        const BronzeBand &lo = kind.band[b], &hi = kind.band[b + 1]; const float x = std::clamp((at - std::log2(lo.hz)) / std::log2(hi.hz / lo.hz), 0.f, 1.f);
        auto lin = [&](float a, float c) { return a + (c - a) * x; }; auto geo = [&](float a, float c) { return a * std::pow(c / a, x); };
        const float up = std::max(0.f, std::log2(f / 800)), low = std::clamp((3200 * h.tune - f) / (1600 * h.tune), 0.f, 1.f); // how far above the splash; 1 where the splash is
        const float level = lin(lo.level, hi.level) + 3 * h.tone * std::log2(f / 2500) - 9 * h.soft * up; // a soft hit is darker, the more the higher up
        const float dip = lin(lo.dip, hi.dip) * h.swell * (1 - .8f * h.soft), down = std::pow(10.f, -lin(lo.down, hi.down) / 20), first = 1 + (h.splash - 1) * low, g = std::pow(10.f, level / 20) / (1 + down);
        const float fall = geo(lo.fall, hi.fall) * (low * h.splashTime + (1 - low) * h.decay), ring = geo(lo.ring, hi.ring) * h.decay;
        const float own = lin(lo.air, hi.air), air = std::clamp(h.air < 0 ? own * (1 + h.air) : own + (1 - own) * h.air, 0.f, 1.f); // metal and noise share the power, so the cymbal keeps its level and its shape whatever the share
        return {g * first, g * down, std::exp(-6.908f * frame / fall), std::exp(-6.908f * frame / ring), 1 - std::pow(10.f, -std::max(0.f, dip) / 20), std::exp(-frame / std::max(1e-4f, geo(lo.swell, hi.swell) * h.swellTime * (1 + .5f * h.soft))), std::sqrt(1 - air), std::sqrt(air)};
    }
    void build(const BronzeKind& kind, float tune, float width) { // what stays the same from hit to hit: the cymbal
        made = &kind; madeTune = tune; madeWidth = width; Rng m; m.s = 0x9E3779B9u ^ ((uint32_t)std::lround(kind.gap * 1000) * 2654435761u + (uint32_t)std::lround(kind.band[1].level * 77 + kind.band[2].ring * 991)); if (!m.s) m.s = 1; for (int i = 0; i < 8; ++i) m.next(); const uint32_t own = m.s;
        auto bell = [&] { return (m.next() + m.next() + m.next()) * 1.0f; }; // about normal, sigma 1
        const float lo = std::max(120.f, kind.band[0].hz * tune), hi = std::min({kind.top * std::max(1.f, tune), .46f * sr, 19500.f}), warp = 9000; // the modes stand a little wider apart towards the top, where the ear takes them together anyway
        const float c0 = std::log(1 + lo / warp), c1 = std::log(1 + hi / warp); float gap = kind.gap * tune / warp; count = (int)((c1 - c0) / gap); if (count > kMost) { count = kMost; } gap = (c1 - c0) / count;
        std::vector<float>& at = was; { float sum = 0; for (int i = 0; i < count; ++i) { const float u = .5f + .4999f * m.next(), step = std::sqrt(-std::log(1 - u)); at[i] = sum + .5f * step; sum += step; } for (int i = 0; i < count; ++i) at[i] *= count / sum; } // the gaps are as uneven as a plate's: modes set out like the teeth of a comb would beat together, a flutter
        const float turn = kTau * hop / sr; double power[kZones] = {}; int z = 0; const float l0 = std::log2(lo), per = kZones / (std::log2(hi) - l0); from[0] = 0;
        for (int q = 0; q <= kZones; ++q) mid[q] = std::exp2(l0 + q / per);
        for (int i = 0; i < count; ++i) {
            const float f = warp * (std::exp(c0 + gap * at[i]) - 1), wide = std::sqrt(1 + f / warp);
            for (const int up = std::min(kZones - 1, (int)((std::log2(std::max(f, lo)) - l0) * per)); z < up;) from[++z] = i;
            bin[i] = f * n / sr; rr[i] = std::cos(turn * f); ri[i] = std::sin(turn * f); gain[i] = wide * std::exp(kind.uneven * bell()); power[z] += .5 * gain[i] * gain[i];
            const float ph = 3.14159265f * width * std::clamp((f - 150) / 350, 0.f, 1.f) * m.next(), g = std::exp(.2f * width * m.next()); qr[i] = g * std::cos(ph); qi[i] = g * std::sin(ph); // the same mode, heard from the other side
        }
        while (z < kZones) from[++z] = count;
        stereo = width > .001f; const float u = 2 * kind.uneven, spread = u > .001f ? std::sinh(u) / u : 1; // the modes' power is the same in every Hz, so the noise's is too
        hiss = std::sqrt(1.5f * spread * spread * spread / (gap * warp) * sr / n); both = std::sqrt(1 - .45f * width); apart = std::sqrt(.45f * width);
        std::fill(rough.begin(), rough.end(), 1.f);
        if (kind.grain > 0) { // the hills: a level for every 24th of an octave above 60 Hz and a line from each to the next. Every third of an octave keeps its power, so they stay a grain and never whistle
            Rng g; g.s = (own ^ 0x5BD1E995u) | 1; float hill[204], relief[204]; for (auto& v : hill) v = std::exp((g.next() + g.next() + g.next()) * kind.grain * .1405f);
            for (int j = 0; j < 204; ++j) { float e = 0; const int a = std::max(0, j - 4), b = std::min(203, j + 4); for (int i = a; i <= b; ++i) e += hill[i] * hill[i]; relief[j] = std::log(hill[j] / std::sqrt(e / (b - a + 1))); }
            for (int i = 1; i <= n / 2; ++i) { const float u = std::clamp(24 * std::log2(i * sr / n / (60 * tune)), 0.f, 202.f); const int j = (int)u; rough[i] = std::exp(relief[j] + (relief[j + 1] - relief[j]) * (u - j)); }
        }
        double sum = 1e-9; BronzeHit plain; plain.tune = tune; const int frames = std::max(1, (int)(.4f * sr / hop)); // every kind is about as loud over its first .4 s as it is written
        for (int q = 0; q < kZones; ++q) { Zone w = zoneOf(kind, plain, q); for (int t = 0; t < frames; ++t) { const double e = (w.a + w.b) * (1 - w.dip); sum += e * e * power[q] / frames; w.a *= w.ka; w.b *= w.kb; w.dip *= w.kd; } }
        scale = .16f / (float)std::sqrt(sum);
    }
    void next() {
        for (auto& v : acc) { std::copy(v.begin() + hop, v.end(), v.begin()); std::fill(v.begin() + hop, v.end(), 0.f); }
        const int half = n / 2; for (auto& v : spec) std::fill(v.begin(), v.end(), 0.f);
        float *ar = spec[0].data() + kPad, *ai = spec[1].data() + kPad, *br = spec[2].data() + kPad, *bi = spec[3].data() + kPad; const float* table = lobe();
        float sw[4]; for (int g = 0; g < 4; ++g) { sw[g] = 1 + sway * std::sin(swayAt[g]); swayAt[g] += swayBy[g]; }
        const float roam = waver; waver = settled + (waver - settled) * calm; shake = shake * 1664525u + 1013904223u; const float* rnd = noise + (shake >> 8) % (kNoiseTab - kMost);
        float edge[kZones + 1]; bool rings[kZones + 1]; float wash[kZones + 1]; // how loud the modes are now at every zone's edge; in between they follow a straight line
        for (int z = 0; z <= kZones; ++z) { Zone& q = zone[z]; const float e = (q.a + q.b) * (1 - q.dip) * sw[z & 3]; edge[z] = e * q.metal; wash[z] = e * q.air; rings[z] = q.metal * (q.a + q.b) > 2e-7f; q.a *= q.ka; q.b *= q.kb; q.dip *= q.kd; if (melts < 1 && q.metal > 0) { q.metal *= melts; if (q.metal < .03f) q.metal = 0; q.air = std::sqrt(1 - q.metal * q.metal); } }
        for (int z = 0; z < kZones; ++z) {
            const int here = from[z + 1] - from[z]; if (!here || !(rings[z] || rings[z + 1])) continue; float e = edge[z]; const float up = (edge[z + 1] - e) / here; e += .5f * up;
            for (int i = from[z]; i < from[z + 1]; ++i, e += up) {
                const float d = roam * rnd[i], x = 1.5707963f * (was[i] + d), xx = x * x, co = 1 - xx * (.5f - xx * (1 / 24.f)), si = x * (1 - xx * (1 / 6.f - xx * (1 / 120.f))); was[i] = d; // the phase follows the wavering frequency, so frames meet without a dip
                const float tr = rr[i] * co - ri[i] * si, ti = rr[i] * si + ri[i] * co; float a = pr[i] * tr - pi[i] * ti, b = pr[i] * ti + pi[i] * tr; const float g = 1.5f - .5f * (a * a + b * b); pr[i] = a *= g; pi[i] = b *= g;
                const float at = bin[i] + d; const int whole = (int)at, first = whole - (kLobe - 1); const float* h = table + 2 * kLobe * (int)((at - whole) * kFine + .5f); const float amp = first & 1 ? -e * gain[i] : e * gain[i];
                const float cr = amp * a, ci = amp * b; float *R = ar + first, *I = ai + first; for (int j = 0; j < 2 * kLobe; ++j) R[j] += cr * h[j]; for (int j = 0; j < 2 * kLobe; ++j) I[j] += ci * h[j];
                if (stereo) { const float dr = cr * qr[i] - ci * qi[i], di = cr * qi[i] + ci * qr[i]; R = br + first; I = bi + first; for (int j = 0; j < 2 * kLobe; ++j) R[j] += dr * h[j]; for (int j = 0; j < 2 * kLobe; ++j) I[j] += di * h[j]; }
            }
        }
        turn(); for (int i = 0; i < n; ++i) { acc[0][i] += re[i]; acc[1][i] += (stereo ? im : re)[i]; }
        if (airy) { // the air: noise in the same shape. Its frames have nothing in common, so they meet under a sine window, which keeps their power level
            for (auto& v : spec) std::fill(v.begin(), v.end(), 0.f); shake = shake * 1664525u + 1013904223u; rnd = noise + (shake >> 8) % (kNoiseTab - 4 * half);
            for (int z = 0; z < kZones; ++z) {
                const int a = std::clamp((int)(mid[z] * n / sr + .5f), 1, half), b = std::clamp((int)(mid[z + 1] * n / sr + .5f), 1, half); if (a == b) continue; float e = hiss * wash[z]; const float up = (hiss * wash[z + 1] - e) / (b - a); e += .5f * up;
                for (int i = a; i < b; ++i, e += up) { const float *r = rnd + 4 * i, w = e * rough[i]; ar[i] = w * r[0]; ai[i] = w * r[1]; if (stereo) { const float x = w * apart * r[2], y = w * apart * r[3]; br[i] = both * ar[i] - x; bi[i] = both * ai[i] - y; ar[i] = both * ar[i] + x; ai[i] = both * ai[i] + y; } }
            }
            turn(); for (int i = 0; i < n; ++i) { acc[0][i] += arch[i] * re[i]; acc[1][i] += arch[i] * (stereo ? im : re)[i]; }
        }
    }
    void turn() { // both sides in one inverse FFT: left comes out as its real part, right as its imaginary one
        const int half = n / 2; const float *ar = spec[0].data() + kPad, *ai = spec[1].data() + kPad, *br = spec[2].data() + kPad, *bi = spec[3].data() + kPad;
        re[0] = im[0] = re[half] = im[half] = 0;
        if (stereo) for (int i = 1; i < half; ++i) { re[i] = .5f * (ar[i] - bi[i]); im[i] = .5f * (ai[i] + br[i]); re[n - i] = .5f * (ar[i] + bi[i]); im[n - i] = .5f * (br[i] - ai[i]); }
        else { std::copy(ar + 1, ar + half, re.begin() + 1); std::copy(ai + 1, ai + half, im.begin() + 1); std::fill(re.begin() + half, re.end(), 0.f); std::fill(im.begin() + half, im.end(), 0.f); }
        fft->inverse(re.data(), im.data());
    }
    void grains() { // the hop about to be heard, through the sampler: few bits, which follow the level as they did there, and the end of its chip
        if (k->bits > 0) { const float steps = std::exp2(k->bits - 1), fall = std::exp(-1 / (.03f * sr));
            for (int c = 0; c < 2; ++c) { float lv = level[c]; for (int i = 0; i < hop; ++i) { float& x = acc[c][i]; lv = std::max(std::fabs(x), lv * fall); const float g = steps / std::max(lv, 1e-6f); x = std::round(x * g) / g; } level[c] = lv; } }
        if (end > 0) for (int i = 0; i < hop; ++i) { const float t = time + i / sr, g = std::clamp((end - t) / (.25f * end), 0.f, 1.f); acc[0][i] *= g; acc[1][i] *= g; }
        time += hop / sr;
    }
    const BronzeKind *k = nullptr, *made = nullptr; float madeTune = 0, madeWidth = 0, hiss = 0, both = 1, apart = 0, sr = 44100, scale = 1, waver = 0, settled = 0, calm = 1, melts = 1, sway = 0, swayAt[4] = {}, swayBy[4] = {}, mid[kZones + 1] = {}, level[2] = {}, end = 0, time = 0;
    int n = 1024, hop = 512, pos = 0, count = 0, from[kZones + 1] = {}; bool stereo = false, airy = false; uint32_t shake = 1; const Fft* fft = nullptr; const float* noise = nullptr; Zone zone[kZones + 1] = {};
    std::vector<float> bin, rr, ri, gain, qr, qi, pr, pi, was, re, im, arch, rough, spec[4], acc[2]; // one entry a mode; then one a bin or a sample
};

// The cymbals. Saved by number (a sound's Pitch): never change one once it has been released, add new ones at the end.
// Bands: Hz, level dB, dB missing at the strike, s to come up, s to fall by 60 dB at first, and later, dB down where the later fall takes over
inline const BronzeKind kBronzes[] = {
    {"17 inch", 12.6f, .36f, 14, 6, .35f, 4, .42f, .09f, .13f, 3600, 1.5f, 0, 18000, 0, 8, {
        {250, -15, 4, .12f, .34f, 2.4f, 25, .6f}, {500, -5, 0, .12f, .42f, 2.6f, 24, .6f}, {1000, -7, 3, .1f, .44f, 2.8f, 23, .65f}, {1700, -12, 9, .09f, .55f, 3.2f, 19.5f, .7f},
        {3000, -11.5f, 14, .085f, 1.2f, 4, 11, .8f}, {5500, -11.5f, 15, .085f, 1.7f, 4.2f, 9, .85f}, {9000, -16.5f, 12, .09f, 1.7f, 3.7f, 9, .9f}, {16000, -24, 8, .1f, 1.5f, 3, 10, .95f}}},
    {"Machine", 12.6f, .4f, 14, 5, .35f, 3, .19f, .05f, .1f, 5000, 1.5f, 6, 15800, 1.6f, 8, {
        {250, -9, 3, .05f, .17f, 2, 25, .6f}, {500, -1, 0, .05f, .19f, 2.2f, 26, .6f}, {1000, -4, 2, .05f, .19f, 2.2f, 24, .65f}, {1700, -8.5f, 5, .05f, .32f, 2.4f, 17, .7f},
        {3000, -9.5f, 7, .05f, 1.1f, 3, 8.5f, .8f}, {5500, -7.5f, 7, .05f, 1.8f, 3, 7, .85f}, {9000, -12.5f, 6, .05f, 1.9f, 2.7f, 7, .9f}, {15800, -19.5f, 5, .05f, 1.8f, 2.4f, 7, .95f}}},
    {"Short chip", 12.6f, .4f, 14, 5, .35f, 1.4f, .22f, .06f, .16f, 5500, 1.2f, 6, 12500, 1.05f, 8, {
        {250, -18, 3, .045f, .29f, 3.4f, 28.5f, .6f}, {500, -12, 0, .045f, .26f, 3, 30, .6f}, {1000, -9, 0, .045f, .26f, 2.3f, 30, .65f}, {1700, -10, 5, .044f, .37f, 2.6f, 28.5f, .7f},
        {3000, -9.5f, 7, .045f, .69f, 3.3f, 26.5f, .8f}, {5500, -11, 12, .046f, .88f, 3.1f, 27, .85f}, {9000, -13, 13, .049f, .81f, 3.1f, 27.5f, .9f}, {12500, -15, 12.5f, .051f, .78f, 3.2f, 27.5f, .95f}}},
    {"Long air", 12.6f, .36f, 14, 6, .35f, 4, .24f, .13f, .08f, 6500, 1.2f, 0, 18000, 3.2f, 8, {
        {250, -28.5f, 0, .147f, .28f, 3.1f, 30, .6f}, {500, -17.5f, 0, .147f, .21f, 4.3f, 30, .6f}, {1000, -10, 0, .147f, .2f, 1.8f, 30, .65f}, {1700, -11.5f, 0, .147f, .24f, 3.5f, 30, .7f},
        {3000, -11, 7, .136f, .37f, 3.6f, 19, .8f}, {5500, -8.5f, 12.5f, .128f, .54f, 4.9f, 7, .85f}, {9000, -9.5f, 14.5f, .118f, .66f, 4.8f, 3.5f, .9f}, {16000, -12.5f, 14.5f, .114f, .69f, 4.2f, 3.5f, .95f}}},
    {"Tight 16", 12.6f, .36f, 14, 6, .35f, 2, .3f, .07f, .16f, 4500, 1.5f, 0, 18000, 0, 8, {
        {250, -22, 3.5f, .05f, .2f, 2.1f, 29.5f, .6f}, {500, -15.5f, 2.5f, .05f, .19f, 2, 29.5f, .6f}, {1000, -9.5f, 0, .051f, .23f, 1.6f, 30, .65f}, {1700, -9, 0, .052f, .3f, 2.4f, 30, .7f},
        {3000, -9.5f, 11.5f, .057f, .6f, 3.7f, 30, .8f}, {5500, -10, 17.5f, .075f, 1.09f, 4.7f, 29, .85f}, {9000, -11, 19, .079f, 1.05f, 4.7f, 29.5f, .9f}, {16000, -12.5f, 18.5f, .079f, .97f, 4.6f, 29.5f, .95f}}},
    {"Old break", 12.6f, .4f, 14, 5, .35f, 1.6f, .36f, .08f, .14f, 3800, 1.6f, 8, 13500, 0, 8, {
        {250, -22.5f, 6.5f, .048f, .24f, 2.9f, 28.5f, .6f}, {500, -13, 6.5f, .049f, .26f, 2.7f, 28.5f, .6f}, {1000, -5.5f, 3, .053f, .38f, 2.2f, 28, .65f}, {1700, -5.5f, 4.5f, .066f, .53f, 2.1f, 25, .7f},
        {3000, -10, 10, .085f, .79f, 3.5f, 21, .8f}, {5500, -13, 12, .087f, 1.12f, 2.6f, 22, .85f}, {9000, -15, 13.5f, .086f, 1.13f, 2.8f, 22, .9f}, {13500, -17, 13, .086f, 1.12f, 3, 22, .95f}}},
    {"Dusty 18", 12.6f, .4f, 14, 5, .35f, 3, .45f, .09f, .12f, 3000, 2, 8, 12800, 0, 8, {
        {250, -6, 8, .025f, .22f, 2.1f, 24.5f, .6f}, {500, -2.5f, 4.5f, .021f, .28f, 1.9f, 30, .6f}, {1000, -6.5f, 6, .023f, .34f, 3.1f, 30, .65f}, {1700, -13.5f, 9, .042f, .46f, 3.4f, 27.5f, .7f},
        {3000, -15, 6.5f, .091f, 2.75f, 3.6f, 21, .8f}, {5500, -18, 10.5f, .186f, 4.38f, 3, 17, .85f}, {9000, -20, 17, .183f, 1.86f, 2.1f, 14.5f, .9f}, {12800, -19, 18.5f, .172f, 1.83f, 1.9f, 13.5f, .95f}}},
    {"Electric", 12.6f, .4f, 14, 6, .35f, 4, .2f, .09f, .1f, 7000, 1, 0, 18000, 0, 8, {
        {250, -28, 5, .133f, .14f, 2, 22.5f, .6f}, {500, -20.5f, 4, .142f, .13f, 2, 25, .6f}, {1000, -13.5f, 0, .16f, .14f, 2.2f, 29, .65f}, {1700, -11, 2.5f, .174f, .28f, 2.7f, 24.5f, .7f},
        {3000, -9.5f, 12.5f, .17f, .38f, 4.7f, 12, .8f}, {5500, -6, 12.5f, .138f, .68f, 4.3f, 6, .85f}, {9000, -9.5f, 8.5f, .156f, .55f, 3.1f, 9, .9f}, {16000, -14.5f, 5.5f, .167f, .46f, 2.8f, 10.5f, .95f}}},
    {"Spark", 12.6f, .4f, 14, 6, .35f, 1.3f, .2f, .13f, .14f, 7500, 1, 0, 19000, 0, 8, {
        {250, -26, 5, .156f, .11f, 1.6f, 25, .6f}, {500, -19, 4, .162f, .12f, 1.4f, 27.5f, .6f}, {1000, -12, 0, .171f, .14f, 1, 30, .65f}, {1700, -10, 2, .174f, .18f, 1.2f, 27, .7f},
        {3000, -10.5f, 9.5f, .165f, .33f, 1.9f, 18.5f, .8f}, {5500, -8.5f, 9, .139f, .77f, 1.9f, 15.5f, .85f}, {9000, -10, 8.5f, .128f, .75f, 1.8f, 16, .9f}, {16000, -13, 8, .125f, .67f, 1.7f, 16.5f, .95f}}},
    {"8-bit", 12.6f, .4f, 14, 5, .35f, 2.2f, .42f, .1f, .1f, 2600, 2, 8, 14000, 1.9f, 8, {
        {250, -9.5f, 9.5f, .181f, .23f, 2, 21, .6f}, {500, -4.5f, 2.5f, .201f, .33f, 2.1f, 27.5f, .6f}, {1000, -7, 2, .234f, .39f, 3.3f, 30, .65f}, {1700, -15, 14.5f, .25f, .52f, 3.2f, 26.5f, .7f},
        {3000, -13.5f, 21.5f, .283f, 1.83f, 2.9f, 23.5f, .8f}, {5500, -13, 24, .255f, 2.92f, 2.7f, 21.5f, .85f}, {9000, -13.5f, 24, .233f, 2.56f, 2.5f, 20, .9f}, {14000, -15.5f, 24, .223f, 2.38f, 2.5f, 19.5f, .95f}}},
    {"Funk 16", 12.6f, .4f, 14, 5, .35f, 1.8f, .42f, .08f, .14f, 3200, 1.8f, 8, 12800, 0, 8, {
        {250, -8.5f, 8.5f, .036f, .29f, 2, 28, .6f}, {500, -5, 9, .036f, .34f, 2, 27.5f, .6f}, {1000, -4, 7.5f, .038f, .4f, 2.2f, 28, .65f}, {1700, -9, 8, .051f, .44f, 2.6f, 28.5f, .7f},
        {3000, -15, 12, .07f, .92f, 3.4f, 26.5f, .8f}, {5500, -17.5f, 12.5f, .086f, 1.42f, 3.7f, 25.5f, .85f}, {9000, -19, 14.5f, .093f, 1.19f, 2.6f, 27, .9f}, {12800, -20, 15, .094f, 1.16f, 2.3f, 27.5f, .95f}}},
    {"Tape", 12.6f, .36f, 14, 6, .35f, 3.5f, .45f, .13f, .06f, 2200, 2.5f, 0, 9500, 0, 8, {
        {250, -16.5f, 7.5f, .037f, .36f, 3.5f, 30, .6f}, {500, -10.5f, 7.5f, .038f, .35f, 3.4f, 30, .6f}, {1000, -7.5f, 8, .045f, .39f, 3.4f, 29.5f, .65f}, {1700, -11.5f, 13, .069f, .56f, 3.7f, 29.5f, .7f},
        {3000, -13.5f, 19.5f, .11f, 2.05f, 4.2f, 28, .8f}, {5000, -11, 24, .109f, 2.63f, 3.9f, 27, .85f}, {7000, -13, 24, .121f, 2.41f, 3.6f, 26.5f, .9f}, {9500, -20, 24, .16f, 2.67f, 3.6f, 26.5f, .95f}}},
    {"16 inch", 12.6f, .36f, 14, 6, .35f, 2.4f, .36f, .09f, .13f, 3600, 1.5f, 0, 18000, 0, 8, {
        {250, -20, 1.5f, .033f, .33f, 2.8f, 29, .6f}, {500, -12.5f, 0, .032f, .35f, 2.9f, 30, .6f}, {1000, -9, 2.5f, .035f, .38f, 2.3f, 30, .65f}, {1700, -12, 12.5f, .058f, .4f, 3.4f, 30, .7f},
        {3000, -12.5f, 20.5f, .116f, 1.03f, 2.4f, 28.5f, .8f}, {5500, -9, 24, .118f, 1.39f, 1.8f, 27.5f, .85f}, {9000, -12.5f, 24, .125f, 1.31f, 1.6f, 27, .9f}, {16000, -18.5f, 24, .131f, 1.31f, 1.6f, 27, .95f}}},
    {"Dark 19", 12.6f, .36f, 14, 6, .35f, 4.5f, .45f, .15f, .09f, 2800, 2, 0, 17000, 0, 8, {
        {250, -13.5f, 4, .165f, .33f, 3.2f, 27.5f, .6f}, {500, -7, .5f, .162f, .39f, 2.9f, 26.5f, .6f}, {1000, -9, 7, .164f, .55f, 3.1f, 24.5f, .65f}, {1700, -13.5f, 16.5f, .151f, .7f, 4, 25, .7f},
        {3000, -10.5f, 20, .114f, 2.66f, 4.7f, 24.5f, .8f}, {5500, -11.5f, 19, .164f, 4.12f, 4.9f, 24, .85f}, {9000, -16, 17.5f, .188f, 3.52f, 4.8f, 24.5f, .9f}, {16000, -21.5f, 16, .194f, 3.29f, 4.7f, 24.5f, .95f}}},
    {"Bright 18", 12.6f, .36f, 14, 6, .35f, 4, .38f, .08f, .17f, 4200, 1.4f, 0, 18500, 0, 8, {
        {250, -22, 1, .128f, .41f, 2, 21.5f, .6f}, {500, -14.5f, 0, .128f, .38f, 2.2f, 21, .6f}, {1000, -10.5f, .5f, .128f, .39f, 2.7f, 20, .65f}, {1700, -11.5f, 7, .13f, .51f, 2.8f, 19.5f, .7f},
        {3000, -8.5f, 11, .141f, 1.08f, 5.3f, 11, .8f}, {5500, -9.5f, 10.5f, .21f, 1.3f, 7.3f, 6, .85f}, {9000, -12, 11.5f, .22f, 1.88f, 5.1f, 6, .9f}, {16000, -14.5f, 12, .209f, 2.25f, 4.2f, 6.5f, .95f}}},
    // rides: a clear stick over an airy wash. A little metal rings under the stick and melts away; what stays is air with the hills and valleys of a plate in it, no note
    {"Machine ride", 12.4f, .4f, 14, 5, .35f, 2.6f, .1f, .05f, 1.36f, 6500, 2.3f, 6, 15800, 1.7f, 8, {
        {250, -22.5f, 0, .02f, .64f, 2.5f, 1, .71f}, {500, -16, 0, .02f, .53f, 2.6f, 1.5f, .71f}, {1000, -10.5f, 0, .02f, .43f, 2.9f, 1, .71f}, {1700, -8.5f, 0, .02f, .68f, 2.8f, 0, .71f},
        {3000, -4, 0, .02f, 1.01f, 2.8f, 0, .71f}, {5500, 0, 0, .02f, 1.14f, 2.6f, 0, .71f}, {9000, .5f, 0, .02f, .99f, 2.5f, 0, .71f}, {15800, -1, 0, .02f, .9f, 2.5f, 0, .71f}}, .17f, 5.2f},
    {"Dry chip ride", 12.7f, .4f, 14, 5, .35f, 1.8f, .1f, .05f, .71f, 5000, 2, 6, 14500, 1.3f, 8, {
        {250, -15, 0, .02f, .51f, 3.2f, 23, .55f}, {500, -13, 0, .02f, .62f, 3.2f, 23, .55f}, {1000, -9, 0, .02f, .75f, 3.2f, 23, .55f}, {1700, -3.5f, 0, .02f, .71f, 2.9f, 23, .55f},
        {3000, -1.5f, 0, .02f, 1.04f, 1.9f, 23.5f, .55f}, {5500, 1, 0, .02f, .96f, 1.6f, 23.5f, .55f}, {9000, 2, 0, .02f, .81f, 1.7f, 23, .55f}, {14500, 2, 0, .02f, .74f, 2, 23, .55f}}, .22f, 4.9f},
    {"High ride", 12.6f, .36f, 14, 6, .35f, 5.9f, .1f, .05f, 1.59f, 8500, 2.5f, 0, 18000, 0, 8, {
        {250, -29, 0, .02f, .6f, 5.9f, 11, .49f}, {500, -23.5f, 0, .02f, .65f, 5.5f, 11.5f, .49f}, {1000, -18.5f, 0, .02f, .87f, 5.3f, 12, .49f}, {1700, -14, 0, .02f, 1.33f, 5.7f, 10.5f, .49f},
        {3000, -7, 0, .02f, 1.45f, 5.5f, 11, .49f}, {5500, -2.5f, 0, .02f, 1.85f, 5.9f, 10.5f, .49f}, {9000, 0, 0, .02f, 2.04f, 6, 10, .49f}, {16000, 1.5f, 0, .02f, 2.01f, 5.9f, 10, .49f}}, .18f, 4.4f},
    {"Clear 8-bit ride", 12.7f, .4f, 14, 5, .35f, 4.8f, .1f, .05f, 6.55f, 8000, 2.3f, 8, 16000, 2.6f, 8, {
        {250, -13, 0, .02f, .77f, 5.6f, 1.5f, .51f}, {500, -11.5f, 0, .02f, 1.14f, 4.8f, 1, .51f}, {1000, -9, 0, .02f, 2.42f, 4.5f, 0, .51f}, {1700, -6.5f, 0, .02f, 3.3f, 5.5f, 0, .51f},
        {3000, -2.5f, 0, .02f, 3.3f, 5, 0, .51f}, {5500, 0, 0, .02f, 3.1f, 4.9f, 0, .51f}, {9000, 0, 0, .02f, 2.16f, 4.1f, 1.5f, .51f}, {16000, -.5f, 0, .02f, 1.75f, 3.6f, 2.5f, .51f}}, .2f, 5.5f},
    {"Electric ride", 12.9f, .4f, 14, 6, .35f, 1.8f, .1f, .05f, .38f, 7500, 1.9f, 0, 18000, 0, 8, {
        {250, -37.5f, 0, .02f, .58f, 2.8f, 9.5f, .79f}, {500, -26.5f, 0, .02f, .5f, 2.7f, 10.5f, .79f}, {1000, -16, 0, .02f, .43f, 2.2f, 12.5f, .79f}, {1700, -10, 0, .02f, .63f, 2.1f, 12.5f, .79f},
        {3000, -4, 0, .02f, .9f, 2, 12.5f, .79f}, {5500, .5f, 0, .02f, 1.17f, 1.5f, 13.5f, .79f}, {9000, 0, 0, .02f, .98f, 1.6f, 14, .79f}, {16000, -1.5f, 0, .02f, .88f, 1.9f, 14.5f, .79f}}, .32f, 4.6f},
    {"Spark ride", 12.9f, .4f, 14, 6, .35f, 1.7f, .1f, .05f, .93f, 10000, 1.4f, 0, 19000, 0, 8, {
        {250, -35.5f, 0, .02f, .4f, 3.7f, 13.5f, .9f}, {500, -29, 0, .02f, .39f, 3.6f, 14, .9f}, {1000, -22.5f, 0, .02f, .46f, 3.3f, 14.5f, .9f}, {1700, -17, 0, .02f, .79f, 2.9f, 13.5f, .9f},
        {3000, -11.5f, 0, .02f, 1.17f, 2.8f, 11.5f, .9f}, {5500, -4, 0, .02f, 1.46f, 1.7f, 11.5f, .9f}, {9000, 0, 0, .02f, 1.54f, 1.5f, 11, .9f}, {16000, 1.5f, 0, .02f, 1.55f, 1.5f, 10.5f, .9f}}, .2f, 4.5f},
    {"Dusty ride", 12.9f, .4f, 14, 5, .35f, 4.3f, .1f, .05f, 6.18f, 3600, 3.3f, 8, 14000, 0, 8, {
        {250, -27.5f, 0, .02f, 1.6f, 7.2f, 14, .48f}, {500, -27, 0, .02f, 2.28f, 7.5f, 13, .48f}, {1000, -16, 0, .02f, 3.81f, 7.3f, 12, .48f}, {1700, -6, 0, .02f, 4.02f, 5.9f, 12.5f, .48f},
        {3000, -1.5f, 0, .02f, 4.25f, 5.3f, 13, .48f}, {5500, -1, 0, .02f, 3.62f, 5.4f, 14, .48f}, {9000, -2, 0, .02f, 2.72f, 5.3f, 14, .48f}, {14000, -3.5f, 0, .02f, 2.43f, 5.2f, 14, .48f}}, .17f, 5.5f},
    {"Funk ride", 12.5f, .4f, 14, 5, .35f, 2.6f, .1f, .05f, 6.78f, 3600, 3.9f, 8, 14500, 0, 8, {
        {250, -19.5f, 0, .02f, .45f, 3.5f, 12.5f, .7f}, {500, -18.5f, 0, .02f, .6f, 3.3f, 10.5f, .7f}, {1000, -12.5f, 0, .02f, .91f, 3.1f, 7.5f, .7f}, {1700, -5, 0, .02f, .87f, 2.8f, 6.5f, .7f},
        {3000, -3, 0, .02f, .9f, 2.7f, 5.5f, .7f}, {5500, -2, 0, .02f, .9f, 2.6f, 5.5f, .7f}, {9000, -1, 0, .02f, .76f, 2.4f, 5.5f, .7f}, {14500, -.5f, 0, .02f, .71f, 2.3f, 6, .7f}}, .23f, 5.1f},
    {"Old break ride", 12.2f, .4f, 14, 5, .35f, 2.4f, .1f, .05f, 2.24f, 5500, 2.8f, 8, 15500, 0, 8, {
        {250, -28.5f, 0, .02f, .43f, 2.2f, 12, .71f}, {500, -21.5f, 0, .02f, .45f, 2.5f, 11, .71f}, {1000, -12.5f, 0, .02f, .59f, 2.5f, 9.5f, .71f}, {1700, -4, 0, .02f, .86f, 2, 9.5f, .71f},
        {3000, 0, 0, .02f, .89f, 2.2f, 9.5f, .71f}, {5500, .5f, 0, .02f, .97f, 2.1f, 10.5f, .71f}, {9000, -.5f, 0, .02f, .97f, 2.4f, 11.5f, .71f}, {15500, -2, 0, .02f, .96f, 2.6f, 11.5f, .71f}}, .28f, 4.7f},
    {"Tight ride", 12.6f, .36f, 14, 6, .35f, 4.8f, .1f, .05f, 6, 8500, 2.8f, 0, 18000, 0, 8, {
        {250, -10, 0, .02f, .08f, 3, 15, .73f}, {500, -9, 0, .02f, .13f, 3.6f, 18, .73f}, {1000, -7.5f, 0, .02f, .38f, 5.1f, 21, .73f}, {1700, -6, 0, .02f, .64f, 4.3f, 22.5f, .73f},
        {3000, 0, 0, .02f, .72f, 3.6f, 23.5f, .73f}, {5500, 2.5f, 0, .02f, .8f, 3.6f, 23, .73f}, {9000, 1.5f, 0, .02f, .74f, 3.9f, 22, .73f}, {16000, .5f, 0, .02f, .67f, 4, 22, .73f}}, .26f, 5.8f},
    {"Tape ride", 12.3f, .36f, 14, 5, .35f, 3.6f, .1f, .05f, 8.62f, 3000, 2.4f, 0, 12500, 0, 8, {
        {250, -21.5f, 0, .02f, .36f, 3.6f, 2, .62f}, {500, -19.5f, 0, .02f, .39f, 4.4f, 1, .62f}, {1000, -12.5f, 0, .02f, .63f, 5.6f, .5f, .62f}, {1700, -7, 0, .02f, 1.47f, 5.7f, .5f, .62f},
        {3000, -6.5f, 0, .02f, 2.07f, 5.7f, .5f, .62f}, {5000, -8.5f, 0, .02f, 1.99f, 4.9f, 1.5f, .62f}, {7000, -9.5f, 0, .02f, 1.82f, 4.9f, 2, .62f}, {12500, -10.5f, 0, .02f, 1.71f, 5.3f, 2, .62f}}, .13f, 6.1f},
    {"22 inch ride", 12.2f, .36f, 14, 6, .35f, 6.6f, .1f, .05f, 5.9f, 7500, 1.5f, 0, 18000, 0, 8, {
        {250, -3.5f, 0, .02f, .17f, 8, 0, .81f}, {500, -2.5f, 0, .02f, .23f, 7.4f, 0, .81f}, {1000, -3, 0, .02f, .47f, 8, 0, .81f}, {1700, -3.5f, 0, .02f, .87f, 8, 0, .81f},
        {3000, -1.5f, 0, .02f, 1.46f, 8, 0, .81f}, {5500, -.5f, 0, .02f, 1.86f, 8, 0, .81f}, {9000, -1, 0, .02f, 1.59f, 5.9f, .5f, .81f}, {16000, -.5f, 0, .02f, 1.43f, 4.8f, 2, .81f}}, .44f, 4.5f},
    {"20 inch ride", 12.2f, .36f, 14, 6, .35f, 3.1f, .1f, .05f, 6.42f, 8500, 2.6f, 0, 18000, 0, 8, {
        {250, -7.5f, 0, .02f, .24f, 4, 2, .68f}, {500, -6.5f, 0, .02f, .23f, 4.1f, 2.5f, .68f}, {1000, -4, 0, .02f, .2f, 4.4f, 4, .68f}, {1700, -2, 0, .02f, .15f, 4.5f, 2.5f, .68f},
        {3000, -.5f, 0, .02f, .13f, 4.2f, 2, .68f}, {5500, 0, 0, .02f, .17f, 4.4f, 2, .68f}, {9000, -.5f, 0, .02f, .2f, 3.6f, 3, .68f}, {16000, -1, 0, .02f, .22f, 3.1f, 4, .68f}}, .47f, 4.5f},
    {"Dark 21 ride", 12.3f, .36f, 14, 5, .35f, 3.8f, .1f, .05f, 3.19f, 6000, 2.2f, 0, 16500, 0, 8, {
        {250, -16.5f, 0, .02f, .4f, 8, 5, .83f}, {500, -16.5f, 0, .02f, .38f, 8, 5, .83f}, {1000, -11, 0, .02f, .32f, 8, 4, .83f}, {1700, -5.5f, 0, .02f, .25f, 8, 2.5f, .83f},
        {3000, -4, 0, .02f, .27f, 8, 1.5f, .83f}, {5500, -5, 0, .02f, .4f, 7.8f, 2, .83f}, {9000, -6, 0, .02f, .46f, 5.7f, 3, .83f}, {16000, -6.5f, 0, .02f, .52f, 3.9f, 3.5f, .83f}}, .39f, 5},
    {"Bright ride", 12.5f, .36f, 14, 6, .35f, 4, .1f, .05f, 8.7f, 7500, 2.4f, 0, 18500, 0, 8, {
        {250, -27.5f, 0, .02f, .53f, 4.4f, .5f, .71f}, {500, -22.5f, 0, .02f, .56f, 4.7f, 0, .71f}, {1000, -13, 0, .02f, .63f, 5, 0, .71f}, {1700, -4.5f, 0, .02f, .6f, 4.5f, 0, .71f},
        {3000, -1.5f, 0, .02f, .5f, 4.5f, 0, .71f}, {5500, -2.5f, 0, .02f, .46f, 4.6f, 0, .71f}, {9000, -3.5f, 0, .02f, .44f, 3.8f, 0, .71f}, {16000, -4.5f, 0, .02f, .43f, 3.6f, 0, .71f}}, .14f, 5.7f},
};
constexpr int kNumBronzes = sizeof kBronzes / sizeof *kBronzes;
} // namespace nb
