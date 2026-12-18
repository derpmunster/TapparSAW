// The whole instrument. Plugin wrappers start and stop voices and call render().
#pragma once
#include <atomic>
#include <cstring>
#include <xmmintrin.h>
#include "Effects.h"
#include "Imprint.h"
#include "Workers.h"

namespace engine {

class Synth {
public:
    static constexpr int kVoices = 48;

    Synth() { for (auto& s : seq) s = Step{}.pack(); for (int i = 0; i < NumParams; ++i) { norm[i] = defaultNorm(i); smooth[i] = norm[i]; cached[i] = -1; } setSampleRate(44100); }

    WaveSlot waves[2]; // the drawn wave of each oscillator

    ImprintSlot imprint; // the recording's tone map for Morph
    float morphPosition() const { return bank.position(); }

    Step step(int i) const { return Step::unpack(seq[i]); }
    void setStep(int i, const Step& s) { seq[i] = s.pack(); }

    // any thread
    void set(int p, float n) { if (p >= 0 && p < NumParams) norm[p] = std::clamp(n, 0.f, 1.f); }
    float get(int p) const { return norm[p]; }

    // audio thread
    void setSampleRate(double s) { if (s < 8000 || s > 400000) return; patch.sr = s; fx.prepare(s); bank.prepare(s); for (auto& v : voices) v.active = false; }
    double sampleRate() const { return patch.sr; }
    void setTempo(double b) { if (b > 1) bpm = b; }
    void setBend(float cents) { bend = cents; }
    void setWheel(float w) { wheel = w; } // 0..1, adds vibrato
    void flush() { fx.flush(); bank.reset(); }

    // Returns a voice index. When all are busy, returns -1: ask quietest() and free one.
    int noteOn(const VoiceInput& in) {
        for (int i = 0; i < kVoices; ++i) if (!voices[i].active) { noteOnAt(i, in); return i; }
        return -1;
    }
    void noteOnAt(int i, const VoiceInput& in) {
        if (!anyActive()) std::copy(std::begin(norm), std::end(norm), smooth); // silent: jump straight to the new patch
        if (norm[MMode] < .75f || !anyActive()) bank.trigger(); // a loop keeps rolling under legato chords
        voices[i].start(patch, in, ++counter, haveLast ? lastPitch : in.pitchCents);
        voices[i].age = counter; target[i] = in; lastPitch = in.pitchCents; haveLast = true;
    }
    int oldest() const { // prefers notes that are already fading
        int best = 0; uint64_t score = ~0ull;
        for (int i = 0; i < kVoices; ++i) { const uint64_t s = voices[i].age + (voices[i].releasing() ? 0 : 1ull << 33); if (s < score) { score = s; best = i; } }
        return best;
    }
    void noteOff(int i) { voices[i].release(); }
    void kill(int i) { voices[i].active = false; }
    bool active(int i) const { return voices[i].active; }
    bool anyActive() const { for (auto& v : voices) if (v.active) return true; return false; }
    void setInput(int i, const VoiceInput& in) { target[i] = in; }

    // Spread voices over several cores. Call from the window or host thread, never while rendering.
    void setMulticore(bool on) { if (on) workers.start(); else workers.stop(); multicore = on; }
    bool isMulticore() const { return multicore; }

    // Overwrites L and R. Host values in setInput() are reached at the end of the call.
    void render(float* L, float* R, int n) {
        const unsigned csr = _mm_getcsr(); _mm_setcsr(csr | 0x8040); // flush denormals
        for (int pos = 0; pos < n; pos += kBlock) block(L + pos, R + pos, std::min(kBlock, n - pos), n - pos);
        _mm_setcsr(csr);
    }

private:
    static constexpr int kBlock = 512, kSteps = kBlock / kStep;

    void block(float* L, float* R, int n, int remaining) {
        // 1. settings for every control step, shared by all voices
        const int count = (n + kStep - 1) / kStep;
        for (int s = 0; s < count; ++s) { control(std::min(kStep, n - s * kStep)); steps[s] = patch; struck[s].store(false, std::memory_order_relaxed); }
        // 2. voices are independent, so they can run side by side
        jobs = 0;
        for (int i = 0; i < kVoices; ++i) if (voices[i].active) list[jobs++] = i;
        blockN = n; blockRemaining = remaining;
        const int lanes = workers.lanes();
        const bool parallel = lanes > 1 && jobs >= 4 && jobs * n >= 1024; // below that, waking helpers costs more than it saves
        const int used = parallel ? lanes : 1;
        for (int l = 0; l < used; ++l) std::memset(mixBuf[l], 0, sizeof mixBuf[l]);
        auto job = [](void* c, int index, int lane) { static_cast<Synth*>(c)->voice(index, lane); };
        if (parallel) workers.run(job, this, jobs); else for (int j = 0; j < jobs; ++j) voice(j, 0);
        for (int i = 0; i < n; ++i) { L[i] = mixBuf[0][0][i]; R[i] = mixBuf[0][1][i]; }
        for (int l = 1; l < used; ++l) for (int i = 0; i < n; ++i) { L[i] += mixBuf[l][0][i]; R[i] += mixBuf[l][1][i]; }
        // 3. effects and volume
        const ImprintSlot::Play& map = imprint.use();
        for (int s = 0; s < count; ++s) {
            const int pos = s * kStep, m = std::min(kStep, n - pos); const float* v = steps[s].v;
            if (struck[s].load(std::memory_order_relaxed) && (int)v[MMode] == MorphBank::Stab) bank.trigger();
            bank.process(L + pos, R + pos, m, map, (int)v[MMode], v[MAmount], v[MSpeed], v[MShift], v[MSmooth]);
            fx.process(L + pos, R + pos, m, steps[s], bpm);
            const float vol = steps[s].v[Volume], g = vol <= -35.9f ? 0 : .6f * std::pow(10.f, vol / 20);
            for (int i = 0; i < m; ++i) { const float a = gain + (g - gain) * (i + 1) / m; L[pos + i] = limit(L[pos + i] * a); R[pos + i] = limit(R[pos + i] * a); }
            gain = g;
        }
    }
    void voice(int index, int lane) {
        const int i = list[index];
        VoiceInput now = from[i]; const VoiceInput to = target[i];
        if (seen[i] != voices[i].age) { now = to; seen[i] = voices[i].age; }
        for (int s = 0, pos = 0; pos < blockN && voices[i].active; ++s, pos += kStep) {
            const int m = std::min(kStep, blockN - pos);
            const float t = (float)m / (blockRemaining - pos);
            now.pitchCents += (to.pitchCents - now.pitchCents) * t; now.modX += (to.modX - now.modX) * t; now.modY += (to.modY - now.modY) * t;
            now.gainL += (to.gainL - now.gainL) * t; now.gainR += (to.gainR - now.gainR) * t;
            voices[i].render(mixBuf[lane][0] + pos, mixBuf[lane][1] + pos, m, now, steps[s]);
            if (voices[i].struck) struck[s].store(true, std::memory_order_relaxed);
        }
        from[i] = now;
    }

    // Untouched below 1.0, then bends towards a ceiling of 2.0 (+6 dB): protects ears from runaway settings.
    static float limit(float x) { const float a = std::fabs(x); return a <= 1 ? x : std::copysign(1 + std::tanh(a - 1), x); }
    void control(int n) {
        const float a = 1 - std::exp(-n / (.006f * (float)patch.sr));
        for (int i = 0; i < NumParams; ++i) {
            const float t = norm[i];
            if (kParams[i].kind == Kind::Choice) smooth[i] = t; else if (smooth[i] != t) { smooth[i] += (t - smooth[i]) * a; if (std::fabs(t - smooth[i]) < 1e-5f) smooth[i] = t; }
            if (smooth[i] != cached[i]) { cached[i] = smooth[i]; patch.v[i] = toReal(i, smooth[i]); }
        }
        for (int i = 0; i < kSeqSteps; ++i) patch.seq[i] = Step::unpack(seq[i]);
        patch.bpm = bpm;
        for (int i = 0; i < 2; ++i) patch.wave[i] = waves[i].ref(n / (.008f * (float)patch.sr));
        lfoPos += patch.v[LRate] * n / patch.sr;
        if (lfoPos >= 1) { lfoPos -= std::floor(lfoPos); held = rng.bi(); }
        const float p = (float)lfoPos;
        float x = 0;
        switch ((int)patch.v[LWave]) {
            case 0: x = std::sin(6.2831853f * p); break;
            case 1: x = p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; break;
            case 2: x = 1 - 2 * p; break;
            case 3: x = p < .5f ? 1.f : -1.f; break;
            default: x = held;
        }
        patch.lfo += (x - patch.lfo) * std::min(1.f, n / (.001f * (float)patch.sr)); // 1 ms: rounds hard edges
        patch.bendCents += (bend - patch.bendCents) * a;
        patch.vibratoCents += (wheel * 50 - patch.vibratoCents) * a;
    }

    std::atomic<uint32_t> seq[kSeqSteps];
    std::atomic<float> norm[NumParams];
    float smooth[NumParams] = {}, cached[NumParams];
    Patch patch{};
    Voice voices[kVoices];
    Patch steps[kSteps];
    alignas(64) float mixBuf[Workers::kMax + 1][2][kBlock];
    int list[kVoices] = {}, jobs = 0, blockN = 0, blockRemaining = 0;
    bool multicore = false;
    struct alignas(64) Input : VoiceInput { Input& operator=(const VoiceInput& v) { VoiceInput::operator=(v); return *this; } };
    Input from[kVoices], target[kVoices];
    uint32_t seen[kVoices] = {}; alignas(64) uint32_t counter = 0;
    Effects fx;
    MorphBank bank;
    std::atomic<bool> struck[kSteps] = {};
    Rng rng{12345};
    double lfoPos = 0; std::atomic<double> bpm{120};
    float held = 0, bend = 0, wheel = 0, lastPitch = 6000, gain = 0;
    bool haveLast = false;
    Workers workers; // last member: stops before anything it uses is destroyed
};

} // namespace engine
