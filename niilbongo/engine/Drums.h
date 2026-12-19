// The drum machine: 32 voices, 64 pads with their own effects, a reverb and a delay bus, and the master chain
// (compressor, glue, tape, limiter). Pads can go to their own outputs, which skip the master chain.
#pragma once
#include <array>
#include <atomic>
#include <mutex>
#include "../../engine/Effects.h" // TapparSAW's reverb drives the reverb bus
#include "Voice.h"

namespace nb {

constexpr int kVoices = 32, kBlock = 64;

struct Biquad { // RBJ shelves and peak
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float run(float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set(int type, float hz, float db, float sr) { // 0 low shelf, 1 peak, 2 high shelf
        const float A = std::pow(10.f, db / 40), w = kTau * std::min(hz, .45f * sr) / sr, c = std::cos(w), s = std::sin(w);
        float n0, n1, n2, d0, d1, d2;
        if (type == 1) { const float al = s / (2 * .9f); n0 = 1 + al * A; n1 = -2 * c; n2 = 1 - al * A; d0 = 1 + al / A; d1 = -2 * c; d2 = 1 - al / A; }
        else { const float al = s / 2 * std::sqrt(2.f), q = 2 * std::sqrt(A) * al, sg = type == 0 ? 1.f : -1.f;
            n0 = A * ((A + 1) - sg * (A - 1) * c + q); n1 = sg * 2 * A * ((A - 1) - sg * (A + 1) * c); n2 = A * ((A + 1) - sg * (A - 1) * c - q);
            d0 = (A + 1) + sg * (A - 1) * c + q; d1 = -sg * 2 * ((A - 1) + sg * (A + 1) * c); d2 = (A + 1) + sg * (A - 1) * c - q; }
        b0 = n0 / d0; b1 = n1 / d0; b2 = n2 / d0; a1 = d1 / d0; a2 = d2 / d0;
    }
};

// A pad's own effects, mono: transient shaper, grit, filter, EQ.
struct PadChain {
    float dc = 0, fast = 0, slow = 0, hold = 0, crushPos = 0, crushHeld = 0; Svf filt; Biquad eq[3]; float eqKey[4] = {-1, -1, -1, -1};
    int tail = 0; // samples left to run after the last voice, so filters and EQ ring out
    void clear() { dc = fast = slow = hold = crushPos = crushHeld = 0; filt.clear(); for (auto& b : eq) b.z1 = b.z2 = 0; }
    void process(float* x, int n, const PadFx& f, float sr) {
        const float dcK = kTau * 12 / sr;
        const bool shape = std::fabs(f.punch) > .01f || std::fabs(f.sustain) > .01f;
        const float fa = 1 - std::exp(-1 / (.0008f * sr)), sa = 1 - std::exp(-1 / (.025f * sr)), ha = std::exp(-1 / (.12f * sr));
        const int grit = (int)f.grit; const float amt = f.gritAmt;
        const int ft = (int)f.filter; if (ft) filt.tune(f.cutoff, .6f + 9 * f.reso * f.reso, sr);
        const bool eqOn = std::fabs(f.eqLow) > .05f || std::fabs(f.eqMid) > .05f || std::fabs(f.eqHigh) > .05f;
        if (eqOn && (eqKey[0] != f.eqLow || eqKey[1] != f.eqMid || eqKey[2] != f.eqMidHz || eqKey[3] != f.eqHigh)) {
            eq[0].set(0, 110, f.eqLow, sr); eq[1].set(1, f.eqMidHz, f.eqMid, sr); eq[2].set(2, 7000, f.eqHigh, sr);
            eqKey[0] = f.eqLow; eqKey[1] = f.eqMid; eqKey[2] = f.eqMidHz; eqKey[3] = f.eqHigh;
        }
        const float hold = std::max(1.f, sr / (44100 * std::exp2(-amt * 5.5f))), bits = std::exp2(16 - 12 * amt);
        for (int i = 0; i < n; ++i) {
            float s = x[i];
            dc += (s - dc) * dcK; s -= dc;
            if (shape) { // punch lifts what is louder than a moment ago; sustain lifts the tail
                const float a = std::fabs(s); fast += (a - fast) * fa; slow += (a - slow) * sa; this->hold = std::max(a, this->hold * ha);
                const float rise = 20 * std::log10((fast + 1e-6f) / (slow + 1e-6f)), below = 20 * std::log10((this->hold + 1e-6f) / (slow + 1e-6f));
                const float db = f.punch * std::clamp(rise, 0.f, 18.f) * .8f + f.sustain * std::clamp(below, 0.f, 30.f) * .45f;
                s *= std::exp2(std::clamp(db, -30.f, 18.f) / 6.02f);
            }
            if (amt > .001f) switch (grit) {
                case GritDrive: { const float g = 1 + amt * amt * 20; s = std::tanh(g * s) / std::sqrt(g) * (1 + amt); break; }
                case GritCrush: { crushPos += 1; if (crushPos >= hold) { crushPos -= hold; crushHeld = std::round(s * bits) / bits; } s = crushHeld; break; }
                default: { const float g = 1 + amt * 6; s = std::sin(std::asin(std::clamp(s * .3f, -1.f, 1.f)) * g) / (1 + amt) * 2; }
            }
            if (ft == FilterLow) s = filt.low(s); else if (ft == FilterBand) s = filt.bandpass(s); else if (ft == FilterHigh) s = filt.high(s);
            if (eqOn) for (auto& b : eq) s = b.run(s);
            x[i] = s;
        }
    }
};

class Compress { // a feed-forward compressor in dB, stereo-linked. Glue: 2:1, slow. Comp: 4:1, Punch lets the hit through first.
public:
    float env = 0, gr = 0;
    void process(float* L, float* R, int n, float amount, float ratio, float att, float rel, float mix, float sr) {
        if (amount <= .001f) { env = 0; gr = 0; return; }
        const float thr = -4 - 26 * amount, ak = std::exp(-1 / (att * sr)), rk = std::exp(-1 / (rel * sr)), make = -thr * (1 - 1 / ratio) * .5f;
        for (int i = 0; i < n; ++i) {
            const float a = std::max(std::fabs(L[i]), std::fabs(R[i])), db = 20 * std::log10(a + 1e-9f);
            const float over = db - thr, want = over > 0 ? over * (1 - 1 / ratio) : 0;
            gr = want > gr ? want + (gr - want) * ak : want + (gr - want) * rk;
            const float g = std::exp2((make - gr) / 6.02f), m = 1 + (g - 1) * mix;
            L[i] *= m; R[i] *= m;
        }
    }
};

class Limiter { // 1.5 ms look-ahead: the gain is already down when a peak arrives, so nothing is clipped
public:
    void prepare(float rate) { sr = rate; n = std::clamp((int)(.0015f * sr), 8, kMax - 1); for (auto& b : buf) std::fill(b, b + kMax, 0.f); std::fill(need, need + kMax, 1.f); w = 0; g = 1; least = 1; }
    void process(float* L, float* R, int count) {
        const float ceil = .891f, att = 1 - std::exp(-4.f / n), rel = 1 - std::exp(-1 / (.09f * sr)); const int mask = kMax - 1;
        for (int i = 0; i < count; ++i) {
            buf[0][w] = L[i]; buf[1][w] = R[i]; float a = std::max(std::fabs(L[i]), std::fabs(R[i]));
            for (auto& b : buf) { // the peak between two samples can be higher than both: look at the point half way too
                const float mid = .5625f * (b[(w - 1) & mask] + b[(w - 2) & mask]) - .0625f * (b[w] + b[(w - 3) & mask]); a = std::max(a, std::fabs(mid)); }
            need[w] = a > ceil ? ceil / a : 1; need[(w - 1) & mask] = std::min(need[(w - 1) & mask], need[w]); need[(w - 2) & mask] = std::min(need[(w - 2) & mask], need[w]);
            float lowest = 1; for (int k = 0; k < n; ++k) lowest = std::min(lowest, need[(w - k) & mask]); // the loudest sample on its way out
            g += (lowest - g) * (lowest < g ? att : rel);
            const int r = (w - n + 1) & mask; w = (w + 1) & mask;
            const float out = std::min(g, need[r]); least = std::min(least, out);
            L[i] = buf[0][r] * out; R[i] = buf[1][r] * out;
        }
    }
    float reduction() { const float r = least; least = 1; return r; }
private:
    static constexpr int kMax = 512;
    float sr = 44100, g = 1, least = 1, buf[2][kMax] = {}, need[kMax] = {}; int n = 64, w = 0;
};

class Echo { // the delay bus: tempo-synced, the repeats darken; ping-pong crosses sides
public:
    void prepare(float rate) { sr = rate; for (auto& b : line) b.assign((size_t)(sr * 4.2f) + 8, 0); w = 0; lp[0] = lp[1] = hp[0] = hp[1] = 0; now = -1; }
    void process(const float* inL, const float* inR, float* L, float* R, int n, const float* m, double bpm) {
        const int size = (int)line[0].size(); const int div = std::clamp((int)std::lround(m[MDlyTime]), 0, 7);
        const float want = std::clamp((float)(kDelayBeats[div] * 60 / std::max(20., bpm) * sr), 16.f, (float)size - 4);
        if (now < 0) now = want;
        const float fb = m[MDlyFeed], a = 1 - std::exp(-kTau * 900 * std::exp2(m[MDlyTone] * 4) / sr), h = kTau * 150 / sr, lv = m[MDlyLevel]; const bool ping = m[MDlyPing] > .5f;
        for (int i = 0; i < n; ++i) {
            now += (want - now) * .0005f;
            float rp = w - now; if (rp < 0) rp += size; const int i0 = (int)rp; const float fr = rp - i0; const int i1 = (i0 + 1) % size;
            float y[2]; for (int c = 0; c < 2; ++c) { y[c] = line[c][i0] + (line[c][i1] - line[c][i0]) * fr; lp[c] += (y[c] - lp[c]) * a; hp[c] += (lp[c] - hp[c]) * h; y[c] = lp[c] - hp[c]; }
            if (ping) { line[0][w] = std::tanh(.5f * (inL[i] + inR[i]) + y[1] * fb); line[1][w] = std::tanh(y[0] * fb); }
            else { line[0][w] = std::tanh(inL[i] + y[0] * fb); line[1][w] = std::tanh(inR[i] + y[1] * fb); }
            w = (w + 1) % size;
            L[i] += y[0] * lv; R[i] += y[1] * lv;
        }
    }
    void clear() { for (auto& b : line) std::fill(b.begin(), b.end(), 0.f); lp[0] = lp[1] = hp[0] = hp[1] = 0; }
private:
    std::vector<float> line[2]; int w = 0; float sr = 44100, now = -1, lp[2] = {}, hp[2] = {};
};

class Drums {
public:
    Kit kit;                       // change it with `edit` held, or through set() for one value
    std::mutex edit;               // held while rendering; take it to change many things at once
    std::atomic<int> revision{0};  // bumped when much changes, so a window redraws
    std::atomic<uint32_t> hit[2] = {}; // pads hit since the window last looked (bit per pad), for lighting them
    std::atomic<float> meter[kPads] = {}; // each pad's recent peak, for the window
    std::atomic<float> outMeter[2] = {}; std::atomic<float> limiting{1};

    Drums() { reverbPatch = std::make_unique<engine::Patch>(); std::memset(reverbPatch->v, 0, sizeof reverbPatch->v); reverbPatch->v[engine::ELoCut] = 10; reverbPatch->v[engine::EHiCut] = 20000; setSampleRate(44100); }
    void setSampleRate(double rate) {
        std::lock_guard<std::mutex> g(edit); sr = (float)rate;
        for (auto& v : voices) v.prepare(sr);
        verb = std::make_unique<engine::Effects>(); verb->prepare(rate); echo.prepare(sr); lim.prepare(sr);
        flushLocked();
    }
    void setTempo(double b) { if (b > 10 && b < 1000) bpm = b; }
    void flush() { std::lock_guard<std::mutex> g(edit); flushLocked(); }

    // Host parameters, 0..1
    void set(int p, float norm) { if (p >= 0 && p < kNumParams) *paramPtr(kit, p) = fromNorm(paramField(p), norm); }
    float get(int p) const { return p >= 0 && p < kNumParams ? toNorm(paramField(p), *paramPtr(const_cast<Kit&>(kit), p)) : 0; }
    float real(int p) const { return *paramPtr(const_cast<Kit&>(kit), p); }

    // A hit from any thread: played at the start of the next render call. velocity 0..1
    void tap(int padIndex, float velocity) { if (padIndex >= 0 && padIndex < kPads) queue[w.fetch_add(1) & (kQueue - 1)] = 0x80000000u | (uint32_t)padIndex << 16 | (uint32_t)std::lround(std::clamp(velocity, 0.f, 1.f) * 65535); }
    void tapNote(int note, float velocity) { for (int i = 0; i < kPads; ++i) if ((int)kit.pad[i].fx.note == note) tap(i, velocity); }
    // On the audio thread, inside the host's own lock: a note from MIDI
    void noteOn(int note, float velocity) {
        for (int i = 0; i < kPads; ++i) if ((int)kit.pad[i].fx.note == note) trigger(i, velocity);
    }
    void trigger(int padIndex, float velocity) {
        const Pad& pd = kit.pad[padIndex]; if (pd.fx.mute > .5f) return;
        const float vel = 1 - kit.master[MVelocity] * (1 - velocity); // Velocity at 0: every hit full
        const int choke = (int)pd.fx.choke;
        if (choke) for (auto& v : voices) if (v.on && v.pad != padIndex && (int)kit.pad[v.pad].fx.choke == choke) v.choke();
        for (int l = 0; l < kLayers; ++l) {
            const Sound& s = pd.layer[l]; if (s.on < .5f || vel < s.velLo - 1e-4f || vel > s.velHi + 1e-4f) continue;
            if (choke) for (auto& v : voices) if (v.on && v.pad == padIndex && v.layer == l) v.choke(); // a choked pad also cuts itself, like a hi-hat
            Sound t = s; t.tune *= std::exp2(pd.fx.tune / 12); t.decay *= pd.fx.decay; t.noiseDecay *= pd.fx.decay;
            free().start(t, vel, padIndex, l, ++seed, ++clock);
        }
        hit[padIndex >> 5] |= 1u << (padIndex & 31);
        chain[padIndex].tail = (int)(sr * .3f);
    }
    void allOff() { for (auto& v : voices) v.choke(); }

    // outs: pairs of channels, outs[0] and outs[1] the main pair. A pad whose output is missing plays on the main pair.
    void render(float* const* outs, int pairs, int n) {
        for (int c = 0; c < pairs * 2; ++c) std::fill(outs[c], outs[c] + n, 0.f);
        std::unique_lock<std::mutex> g(edit, std::try_to_lock); if (!g.owns_lock()) return; // a kit is being loaded: one block of silence
        for (int i = 0; i < kQueue; ++i) { const uint32_t e = queue[r & (kQueue - 1)].exchange(0); if (!e) break; ++r; trigger(e >> 16 & 0x7FFF, (e & 0xFFFF) / 65535.f); }
        for (int at = 0; at < n; at += kBlock) {
            const int m = std::min(kBlock, n - at);
            block(outs, pairs, at, m);
        }
    }
    int activeVoices() const { int c = 0; for (auto& v : voices) c += v.on; return c; }

private:
    Voice& free() {
        for (auto& v : voices) if (!v.on) return v;
        Voice* best = &voices[0]; for (auto& v : voices) if (v.loud * 1e6f - v.born < best->loud * 1e6f - best->born) best = &v; // the quietest, else the oldest
        return *best;
    }
    void flushLocked() {
        for (auto& v : voices) v.on = false; for (auto& c : chain) { c.clear(); c.tail = 0; }
        if (verb) verb->flush(); echo.clear(); comp.env = glue.env = 0; tape[0] = tape[1] = 0;
    }
    void block(float* const* outs, int pairs, int at, int n) {
        float pad[kBlock], sendL[kBlock] = {}, sendR[kBlock] = {}, dsL[kBlock] = {}, dsR[kBlock] = {};
        bool solo = false; for (auto& p : kit.pad) solo |= p.fx.solo > .5f;
        for (int i = 0; i < kPads; ++i) {
            PadChain& c = chain[i]; if (c.tail <= 0) continue;
            std::fill(pad, pad + n, 0.f); bool any = false;
            for (auto& v : voices) if (v.on && v.pad == i) any |= v.render(pad, n);
            if (!any) c.tail -= n; else c.tail = (int)(sr * .3f);
            const PadFx& f = kit.pad[i].fx;
            c.process(pad, n, f, sr);
            const float g = (f.level <= -59.9f || (solo && f.solo < .5f)) ? 0 : std::pow(10.f, f.level / 20);
            const float pan = std::clamp(f.pan, -1.f, 1.f), gl = g * std::cos((pan + 1) * .785398f) * 1.41421f, gr = g * std::sin((pan + 1) * .785398f) * 1.41421f;
            const int o = std::clamp((int)f.output, 0, kOutputs - 1), pair = o < pairs ? o : 0;
            float* L = outs[pair * 2] + at; float* R = outs[pair * 2 + 1] + at;
            float pk = 0;
            for (int s = 0; s < n; ++s) { const float x = pad[s]; L[s] += x * gl; R[s] += x * gr; pk = std::max(pk, std::fabs(x * g)); }
            if (f.reverb > 0) for (int s = 0; s < n; ++s) { sendL[s] += pad[s] * gl * f.reverb; sendR[s] += pad[s] * gr * f.reverb; }
            if (f.delay > 0) for (int s = 0; s < n; ++s) { dsL[s] += pad[s] * gl * f.delay; dsR[s] += pad[s] * gr * f.delay; }
            meter[i] = std::max(pk, meter[i].load() * .97f);
        }
        float* L = outs[0] + at; float* R = outs[1] + at; const float* m = kit.master;
        // the reverb bus: TapparSAW's reverb, fully wet
        if (m[MRevLevel] > 0) {
            float wl[kBlock], wr[kBlock]; std::copy(sendL, sendL + n, wl); std::copy(sendR, sendR + n, wr);
            float* v = reverbPatch->v; v[engine::RvSize] = m[MRevSize]; v[engine::RvDecay] = m[MRevDecay]; v[engine::RvDamp] = .1f + .8f * (1 - m[MRevTone]); v[engine::RvAir] = .35f; v[engine::RvMix] = 1;
            verb->process(wl, wr, n, *reverbPatch, bpm);
            for (int s = 0; s < n; ++s) { L[s] += (wl[s] - .65f * sendL[s]) * m[MRevLevel]; R[s] += (wr[s] - .65f * sendR[s]) * m[MRevLevel]; }
        }
        if (m[MDlyLevel] > 0) echo.process(dsL, dsR, L, R, n, m, bpm);
        comp.process(L, R, n, m[MComp], 4, .0005f + .025f * m[MCompPunch], .12f, 1, sr);
        glue.process(L, R, n, m[MGlue] * .7f, 2, .01f, .3f, .9f, sr);
        if (m[MTape] > .001f) { // tape: soft, a little uneven, and the highest highs rounded off
            const float d = m[MTape], gIn = 1 + 2.5f * d, cut = 1 - std::exp(-kTau * (19000 - 9000 * d) / sr);
            for (int s = 0; s < n; ++s) for (int c = 0; c < 2; ++c) { float& x = c ? R[s] : L[s]; const float y = std::tanh(gIn * x + .08f * d) - std::tanh(.08f * d); tape[c] += (y / std::sqrt(gIn) * (1 + .4f * d) - tape[c]) * cut; x = x + (tape[c] - x) * d * 1.f; }
        }
        const float vol = m[MVolume] <= -59.9f ? 0 : std::pow(10.f, m[MVolume] / 20);
        for (int s = 0; s < n; ++s) { L[s] *= vol; R[s] *= vol; }
        if (m[MLimit] > .5f) { lim.process(L, R, n); limiting = lim.reduction(); } else limiting = 1;
        float pl = 0, pr = 0; for (int s = 0; s < n; ++s) { pl = std::max(pl, std::fabs(L[s])); pr = std::max(pr, std::fabs(R[s])); }
        outMeter[0] = std::max(pl, outMeter[0].load() * .97f); outMeter[1] = std::max(pr, outMeter[1].load() * .97f);
    }

    static constexpr int kQueue = 64; std::atomic<uint32_t> queue[kQueue] = {}; std::atomic<uint32_t> w{0}; uint32_t r = 0;
    float sr = 44100; double bpm = 120; uint32_t seed = 1; uint64_t clock = 0;
    std::array<Voice, kVoices> voices; std::array<PadChain, kPads> chain;
    std::unique_ptr<engine::Effects> verb; std::unique_ptr<engine::Patch> reverbPatch; Echo echo; Compress comp, glue; Limiter lim; float tape[2] = {};
};

// One pad, played once and rendered until it has faded, as the kit plays it (its effects, sends and the master chain).
// Interleaved stereo. For the window's picture and for dragging a hit out as a WAV.
inline std::vector<float> renderPad(const Kit& kit, int padIndex, float velocity, int rate, float maxSeconds = 12) {
    auto d = std::make_unique<Drums>(); d->setSampleRate(rate);
    { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->kit.pad[padIndex].fx.mute = 0; for (auto& p : d->kit.pad) p.fx.solo = 0; d->kit.pad[padIndex].fx.output = 0; }
    d->tap(padIndex, velocity);
    std::vector<float> out; float L[256], R[256]; float* o[2] = {L, R}; int quiet = 0; const int most = (int)(maxSeconds * rate);
    while ((int)out.size() / 2 < most && quiet < rate / 4) {
        d->render(o, 1, 256); float pk = 0;
        for (int i = 0; i < 256; ++i) { out.push_back(L[i]); out.push_back(R[i]); pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); }
        quiet = pk < 2e-4f ? quiet + 256 : 0;
    }
    out.resize(out.size() - (size_t)std::min(quiet, (int)out.size() / 2) * 2 + std::min((size_t)quiet * 2, (size_t)512)); // drop the silence at the end
    const int fade = std::min(128, (int)out.size() / 2); for (int i = 0; i < fade; ++i) { const float g = (float)i / fade; out[out.size() - 2 - 2 * i] *= g; out[out.size() - 1 - 2 * i] *= g; }
    return out;
}
inline bool writeWav(const std::string& path, const std::vector<float>& stereo, int rate) { // 24 bit
    FILE* f = std::fopen(path.c_str(), "wb"); if (!f) return false;
    const uint32_t frames = (uint32_t)stereo.size() / 2, bytes = frames * 6; auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32((uint32_t)rate); u32((uint32_t)rate * 6); u16(6); u16(24); std::fwrite("data", 1, 4, f); u32(bytes);
    for (float x : stereo) { const int32_t v = (int32_t)std::lround(std::clamp(x, -1.f, 1.f) * 8388607); const uint8_t b[3] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16)}; std::fwrite(b, 1, 3, f); }
    return std::fclose(f) == 0;
}

} // namespace nb
