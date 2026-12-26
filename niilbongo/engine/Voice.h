// One hit of one layer. Analog models are oscillators with a falling pitch (Analog, FM, Metal, Pair); the rest are
// physical models: banks of modes struck once (Membrane, Plate, Bar, Bell), a blown tube, a plucked string, and
// a cymbal made of several hundred modes.
// Every voice also has a noise part with its own filter and decay, and a click for the attack.
#pragma once
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "Kit.h"
#include "Dsp.h"
#include "Bronze.h"
#include "Hits.h"

namespace nb {
static_assert(kNumBronzes == kCymbalsMade && kHitCount == kHitsMade, "loadKit has to know how many cymbals and hits there are (Kit.h)");

// Mode frequencies as ratios of the lowest. Membrane: the zeros of Bessel functions; Plate: a thin square plate;
// Bar: a free bar (xylophone without tuning); Bell: a church bell's hum, prime, tierce, quint, nominal and above.
constexpr int kModes = 12;
inline const float kRatios[4][kModes] = {
    {1, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f, 3.600f, 4.060f, 4.154f, 4.601f},
    {1, 2.5f, 4, 5, 6.5f, 8.5f, 9, 10, 12.5f, 13, 16.25f, 17},
    {1, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f, 24.81f, 31.87f, 39.81f, 48.63f, 58.33f, 68.91f},
    {.5f, 1, 1.183f, 1.506f, 2, 2.514f, 2.662f, 3.011f, 4.166f, 5.433f, 6.796f, 8.215f}};
inline const float kMetal[6] = {1, 1.4827f, 1.8003f, 2.5461f, 2.6303f, 3.8968f}; // the six square waves of a classic analog cymbal

// A cymbal rings in hundreds of narrow modes at once: far too many for a filter each, and noise through a filter
// only hisses. Here the modes are added up in the frequency domain: every 10 ms each one puts its few bins into
// a spectrum, one inverse FFT turns that into sound, and the Hann-shaped frames overlap by half.
// Measured on recordings of a real cymbal (see dev/measure.py): the modes above 2 kHz stay distinct however long
// one listens, the highs bloom some tens of milliseconds after the stick lands, and die away first.
class CymbalBank {
public:
    static constexpr int kPartials = 384, kLobe = 4, kFine = 32;
    void prepare(float rate) { sr = rate; n = rate > 100000 ? 4096 : rate > 50000 ? 2048 : 1024; hop = n / 2; fft = &Fft::of(n); re.assign(n, 0.f); im.assign(n, 0.f); acc.assign(n, 0.f); part.resize(kPartials); pos = 0; lobe(); }
    // tune: where the body begins. fixed: the same number for every hit of one cymbal, so its modes stay where they are.
    // wait: 1.0.15, frames until it is struck: it shimmers on at full strength until then (Voice::swellUp)
    void start(float tune, float decay, float tone, float wash, float edge, float hard, float velocity, float vary, uint32_t fixed, Rng& hit, float waits = 0) {
        wait = (int)std::lround(waits * sr / hop);
        Rng mode; mode.s = fixed * 2654435761u + 977u; if (!mode.s) mode.s = 1;
        const float hi = std::min(18000.f, .46f * sr), lo = std::min(.5f * tune, hi - 500), frame = hop / sr; // 1.0.15: tuned past the highest mode, there is still room for some
        // one mode every 16 Hz at the bottom, further apart higher up, where the ear takes them together anyway
        const float warp = 3000, c0 = warp * std::log(1 + lo / warp), c1 = warp * std::log(1 + hi / warp);
        const float fc = 2000 * std::exp2(3.2f * tone) * (.55f + .45f * edge), fc0 = 700 * std::exp2(3.6f * hard); // where the highs fall away, when ringing and under the stick (the very top answers the stick at once)
        const float bloom = std::clamp(wash * (.35f + .65f * velocity), 0.f, .97f), scatter = .9f + 1.1f * (1 - edge);
        double total = 0;
        for (int k = 0; k < kPartials; ++k) {
            P& p = part[k];
            const float c = c0 + (c1 - c0) * (k + .5f + .4f * mode.next()) / kPartials, f = warp * (std::exp(c / warp) - 1), width = (c1 - c0) / kPartials * (1 + f / warp);
            float power = width / (1 + std::pow(f / fc, 4.f)); if (f < tune) power *= std::pow(f / tune, 4.f);
            power *= std::pow(std::clamp(f, 300.f, 7000.f) / 7000, 1.0f * wash); // a washy cymbal is mostly highs: its low modes are far quieter
            power *= 1 + .8f * (1 - edge) * std::exp(-std::pow(std::log2(f / (tune * 2.2f)), 2.f)); // towards the bell: the middle modes stand out
            const float amp = std::sqrt(power) * std::exp(scatter * mode.next()) * std::exp(.3f * vary * hit.next()); // some modes take the hit far better than their neighbours
            const float sizeHz = 1000 * std::max(1.f, tune / 400); // a sizeHz cymbal keeps its highs for longer
            float ring = std::min(1.f, std::pow(f / 700, 1.3f)) * std::pow(std::max(f, sizeHz) / sizeHz, -.45f) / (1 + std::pow(f / 16000, 4.f)); // lows and highs die first
            ring *= 1 - .5f * wash * std::exp(-std::pow(std::log2(f / 1000), 2.f)); // measured on a crash: the modes around 1 kHz are gone in half the time of their neighbours
            ring = std::max(.004f, decay * ring * std::exp(.35f * mode.next()));
            const float under = 1 / (1 + (f / fc0) * (f / fc0)), tau = (.012f + .03f * std::pow(f / 1000, .65f)) * (.5f + wash);
            p.amp = amp; p.dk = std::exp(-6.908f * frame / ring); p.bl = bloom * (1 - under) / (1 + (f / 6000) * (f / 6000)); p.kb = std::exp(-frame / tau);
            p.jit = 4 * wash * (.4f + .6f * velocity) * std::min(1.f, f / 3000); p.kj = std::exp(-frame / (.1f + .3f * wash)); // right after a hard hit the modes shake each other: a rush of noise that clears into a ring
            const float ph = 3.14159265f * hit.next(), turn = kTau * f * hop / sr, bin = f * n / sr;
            p.pr = std::cos(ph); p.pi = std::sin(ph); p.rr = std::cos(turn); p.ri = std::sin(turn); p.bin = (int)bin; p.fine = (int)((bin - p.bin) * kFine + .5f);
            total += (double)amp * amp;
        }
        const float scale = .32f / (float)std::sqrt(std::max(total * .5, 1e-12)); for (auto& p : part) p.amp *= scale;
        swing = .18f * velocity * wash; for (int g = 0; g < 8; ++g) { swPh[g] = 3.14159265f * hit.next(); swRate[g] = kTau * (1.6f + 1.3f * hit.next()) * frame; } // a hard-hit cymbal sways on its stand
        std::fill(acc.begin(), acc.end(), 0.f); next(); next(); pos = 0; // the frame centred on the hit, and the one after it
    }
    float sample() { if (pos == hop) { next(); pos = 0; } return acc[pos++]; }

private:
    struct P { float amp, dk, bl, kb, pr, pi, rr, ri, jit, kj; int bin, fine; };
    static const float* lobe() { // the Hann window seen in the frequency domain, kFine points to a bin
        static const std::vector<float> t = [] { std::vector<float> v(2 * kLobe * kFine + 1); auto sinc = [](double x) { return std::fabs(x) < 1e-9 ? 1. : std::sin(3.14159265358979 * x) / (3.14159265358979 * x); };
            for (size_t i = 0; i < v.size(); ++i) { const double x = (double)i / kFine - kLobe; v[i] = (float)(.5 * sinc(x) + .25 * sinc(x - 1) + .25 * sinc(x + 1)); } return v; }();
        return t.data();
    }
    void next() {
        std::copy(acc.begin() + hop, acc.end(), acc.begin()); std::fill(acc.begin() + hop, acc.end(), 0.f);
        std::fill(re.begin(), re.end(), 0.f); std::fill(im.begin(), im.end(), 0.f);
        float sw[8]; for (int g = 0; g < 8; ++g) { sw[g] = 1 + swing * std::sin(swPh[g]); swPh[g] += swRate[g]; }
        const float* table = lobe(); const int top = n / 2; const bool falls = wait <= 0; if (!falls) --wait;
        for (int k = 0; k < kPartials; ++k) {
            P& p = part[k]; const float a = p.amp * (1 - p.bl) * sw[(k * 5) & 7]; if (falls) { p.amp *= p.dk; p.bl *= p.kb; }
            if (a > 2e-6f) {
                const float c = a * p.pr, s = a * p.pi; const float* h = table + kFine - p.fine; int bin = p.bin - kLobe + 1; float sign = bin & 1 ? -1.f : 1.f;
                for (int j = 0; j < 2 * kLobe; ++j, ++bin, h += kFine, sign = -sign) if (bin > 0 && bin < top) { const float v = *h * sign; re[bin] += c * v; im[bin] += s * v; }
            }
            if (p.jit > .02f) { // turn the phase by a random step
                shake = shake * 1664525u + 1013904223u; const float w = p.jit * ((shake >> 8) * (2.f / 16777216.f) - 1), cw = std::cos(w), sw2 = std::sin(w);
                const float qr = p.pr * cw - p.pi * sw2; p.pi = p.pr * sw2 + p.pi * cw; p.pr = qr; p.jit *= p.kj; const float nrm = 1 / std::sqrt(p.pr * p.pr + p.pi * p.pi); p.pr *= nrm; p.pi *= nrm; }
            const float pr = p.pr * p.rr - p.pi * p.ri; p.pi = p.pr * p.ri + p.pi * p.rr; p.pr = pr;
        }
        fft->inverse(re.data(), im.data());
        for (int i = 0; i < n; ++i) acc[i] += re[i];
    }
    uint32_t shake = 12345; float sr = 44100, swing = 0, swPh[8] = {}, swRate[8] = {}; int n = 1024, hop = 512, pos = 0, wait = 0; const Fft* fft = nullptr;
    std::vector<float> re, im, acc; std::vector<P> part;
};

// 1.2.0: how many of the song's beats a layer takes, if it is a riser, a downlifter, a fly-by or a reverse suck; 0 for every other sound
inline float beatsOf(const Sound& s) {
    if ((int)std::lround(s.model) != Hit) return 0; const HitKind& kind = kHits[std::clamp((int)std::lround(s.pitch), 0, kHitCount - 1)];
    return kind.beats() != 0 ? std::fabs(kind.beats()) * onTheBeat(std::clamp(s.decay / kind.length(), .02f, 8.f)) : 0; }
inline float beatsLong(const Sound& s) { const float b = beatsOf(s); if (b == 0) return 0; const HitKind& kind = kHits[std::clamp((int)std::lround(s.pitch), 0, kHitCount - 1)]; return kind.myth ? b + 4 : kind.beats() > 0 && kind.future->fadeT > .15f ? 2 * b : b; } // with the way a fly-by takes to go again, and what follows a blow
// 1.1.0: a layer that plays a cinematic hit as it was made, `semitones` above its own pitch. Its knobs stand in the middle
inline Sound hitSound(int which, float semitones = 0) {
    const HitKind& kind = kHits[std::clamp(which, 0, kHitCount - 1)]; Sound s; s.model = Hit; s.pitch = (float)(&kind - kHits); s.tune = kind.body.hz * std::exp2(semitones / 12); s.decay = kind.length();
    s.tone = s.snap = s.body = s.noise = s.drive = s.chr = s.spread = s.noiseRes = .5f; s.velLevel = 1; return s;
}

class Voice {
public:
    int pad = -1, layer = 0, note = -1; bool on = false, held = false; uint64_t born = 0; float loud = 0; // loud: recent peak, for stealing; held: its note is down
    float pressure = 1; // 1.0.11: set before start(): the Touch page's Brush pressure, 1 as made (.5 to 2)
    float shift = 1;    // 1.0.13: set before start(): the kit's tuning knob for this pad, as a ratio. The pad's tune has it already;
                        // the filters that shape its noise, click and metal (which Tune leaves alone) move with it, so the whole sound moves
    float character = 0; // 1.0.14: set before start(): the pad's Character, -1 a clear note .. 0 as made .. 1 noise (see setCharacter)
    bool alone = true;   // 1.0.14: set before start(): no other layer of the pad has a body, so this one's noise is the whole sound
    float others = 0;    // 1.0.14: set before start(): how much noise this layer's note is to take over (noiseToTakeOver)
    HitSound* strike = nullptr; // 1.1.0: set before start(): the engine a cinematic hit plays on, one of Drums' pool; nothing for all other sounds
    bool left = false;  // 1.0.13: set before start(): this stroke is the left hand's (the Hand model; Drums::trigger takes turns)
    float haste = 1;     // 1.0.15: set before start() and steer(): the Touch page's Sweep speed, how much faster a brush moves (.5 to 2)
    float lasts = .5f;   // 1.0.15: set before start() and steer(): seconds a brush's stroke takes where nobody knows yet when its note will end
    bool fades = false;  // 1.0.15: set before start(): Attack was turned up by hand since the sound was made (swellUp)
    int holds = 0;       // 1.0.15: how many held notes keep this brush on the head
    uint32_t hit = 0;    // 1.0.15: the number of the hit that a held note began (Drums::tapNote)
    // 1.0.15: set before start() by fit(): how many times higher the sample rate is than the 44.1 or 48 kHz that the sounds are made at. White noise holds less
    // in every hertz up there, and what a stroke of it sets ringing adds up more of it: at 96 kHz snares, claps and shakers were 3 dB too soft and a tom's
    // shell 9 dB too loud, at 192 kHz twice as much. more: what brings the noise back to its level. Both are exactly 1 from 44.1 to 48 kHz
    float over = 1, more = 1;
    void fit(bool even) { over = even ? sr / std::clamp(sr, 44100.f, 48000.f) : 1.f; more = std::sqrt(over); } // even: see Kit
    // Partials are made up to where 44.1 or 48 kHz can hold them: over that nobody hears them, and they would take their share of the level from the
    // others. A lower rate holds fewer; those that it leaves out keep their share, or the rest would be louder than it should
    bool beyond(float hz) const { return hz > .45f * sr / over; } bool tooHigh(float hz) const { return hz > .45f * sr; }
    void prepare(float rate) { sr = rate; buf.reset(new float[kString]()); cym.prepare(rate); bronze.prepare(rate); noise = noiseTable(); float re, im; push(0, re, im); /* 1.0.15: every table is made now, not in the middle of the first hit that needs it */ }

    // 1.0.14 Character towards the note: a pad that was mostly noise (a snare, a side stick) has that noise step back, so to stay as loud its
    // note has to rise to where the noise was. This is what each layer with a note takes over (set as `others` before start()). It counts
    // the noise of the layers that are nothing else, and that of the analog models; the struck ones settle their own (clearModes)
    static float noiseToTakeOver(const Pad& pd, float velocity, float sr, float moved = 1) { // moved: 1.0.15, how far the pad's tuning moves its noise, as a ratio
        float air = 0; int notes = 0;
        for (const Sound& s : pd.layer) {
            if (s.on < .5f || velocity < s.velLo - 1e-4f || velocity > s.velHi + 1e-4f) continue;
            const int kind = (int)std::lround(s.noiseMode); notes += s.body > 0;
            if (s.noise > 0 && kind <= NoiseClap && (s.body <= 0 || (int)std::lround(s.model) <= Pair)) air += s.level * s.level * s.noise * s.noise * noisePower(kind, 200 * std::exp2(s.tone * 6.3f) * moved, s.noiseRes, sr) * heardFor(s.noiseDecay);
        }
        return notes ? air / notes : 0.f;
    }
    static float heardFor(float decay) { return std::min(decay / 13.8f, .1f); } // seconds of a decay that count: an ear adds up about a tenth of a second
    // s: the layer with the pad's tune and decay already applied
    float tempo = 0; // 1.2.0: the song's, set before start(): what leads up to a hit lasts as many beats as it says
    void start(const Sound& s, float velocity, int padIndex, int layerIndex, uint32_t seed, uint64_t when) {
        p = s; pad = padIndex; layer = layerIndex; on = true; bends = false; born = when; t = 0; fade = 1; fading = 0; quiet = 0; peak = 0; loud = 1; rel = 1; relK = 1; gate = 0; held = false;
        rng.s = seed * 2654435761u + 12345u; if (!rng.s) rng.s = 1;
        model = std::clamp((int)std::lround(p.model), 0, kNumModels - 1);
        // round robin: each hit a little different
        const float v = p.vary;
        auto r = [&] { return rng.next(); };
        p.tune *= std::exp2(v * .25f * r() / 12); p.decay *= 1 + v * .12f * r(); p.tone = std::clamp(p.tone + v * .05f * r(), 0.f, 1.f);
        // velocity: softer is quieter, darker and bends less
        const float soft = 1 - std::clamp(velocity, 0.f, 1.f), vt = p.velTone;
        gain = p.level * (model == Hit ? std::pow(10.f, -1.3f * soft * p.velLevel) : std::pow(std::max(velocity, .02f), p.velLevel * 1.6f)) * std::exp2(v * .2f * r()); // a cinematic hit: 2.6 dB for every tenth, so a soft one keeps out of the way
        p.tone = std::clamp(p.tone - vt * soft * .35f, 0.f, 1.f); p.pitch *= 1 - vt * soft * .5f;
        hard = std::clamp(.15f + .45f * p.tone + .4f * p.snap, 0.f, 1.f) * (1 - vt * soft * (model == Hand ? .25f : .5f)); // a finger gives as much in a soft stroke as in a hard one, or nearly
        // 1.0.10 (Eetu: hats, snares, kicks and percussion should change their sound with velocity, like real drums, and in their
        // own synthetic way in the electronic kits). Measured on real drums (CC0 recordings, pp to ff): the beater's click on a kick
        // rises some 13 dB more than its boom, toms brighten by 10-16 dB above 4 kHz, a closed hat's centre climbs from about 7 to
        // 10 kHz and it rings half as long again, a snare's wires brighten a little. Vel tone sets how far a sound goes that way;
        // nothing changes at full velocity, so a hit at 127 sounds as before.
        const float lift = std::pow(std::max(velocity, .02f), 1.5f * vt); // a soft stick, beater or hand: less click
        p.snap *= lift;
        if (model == Cymbal || model == Metal) { p.decay *= 1 - vt * soft * .55f; p.noiseDecay *= 1 - vt * soft * .5f; p.tone = std::clamp(p.tone - vt * soft * .3f, 0.f, 1.f); } // hats and cymbals: darker and shorter
        else if (model <= Pair && p.body > 0) { // the analog and FM drums, like a drum machine's accent: more snap noise, drive and sweep when hit hard
            p.noise *= 1 - vt * soft * .55f; p.noiseDecay *= 1 - vt * soft * .35f; p.drive *= 1 - vt * soft * .7f; p.pitchTime *= 1 - vt * soft * .3f; }
        else if (p.body <= 0) { p.attack *= 1 + vt * soft * .8f; p.begins *= 1 + vt * soft * .8f; p.noiseDecay *= 1 - vt * soft * .25f; } // noise alone (shakers, claps, brushes): a gentler, shorter shake
        noiseMode = model == Hit ? (int)NoiseBand : std::clamp((int)std::lround(p.noiseMode), 0, kNumNoiseModes - 1); holds = 0; // a cinematic hit brings its own noise
        grow = late = 0; ramps = false; growing = false; if (noiseMode == NoiseStir) { land(s, velocity); return; } // 1.0.15: a brush that stays on the head has a life of its own
        if (noiseMode == NoiseWires) p.body *= ((model >= Membrane && model <= Bell) || model == Block ? kHead : 1.f) * std::pow(std::max(velocity, .02f), 1.8f * vt); // 1.0.15: a soft tap of a brush is mostly its wires, a firm one opens the drum
        if (character != 0 && model != Bronze && model != Hit) setCharacter(); else haze = false;
        if (noiseMode <= NoiseClap || noiseMode == NoiseBeads) p.noise *= more; // the brushes weigh theirs themselves
        if (over > 1) { lid.clear(); lid.tune(.5f * sr / over, .7071f, sr); }
        ph[0] = ph[1] = 0; for (int i = 0; i < 6; ++i) mph[i] = rng.next() * .5f + .5f;
        for (auto& m : mode) m = {};
        nf.clear(); cf.clear(); bp[0].clear(); bp[1].clear(); hp = 0; lp = 0; fr = sr / shift;
        nf.tune(200 * std::exp2(p.tone * 6.3f), .5f + 7.5f * p.noiseRes * p.noiseRes, fr);
        brushHz = 200 * std::exp2(p.tone * 6.3f); grain = 0; grainK = over == 1 ? .7f : std::pow(.7f, 1 / over); wob = kTau * (rng.next() * .5f + .5f); wobRate = 1; brushAt = 0;
        cf.tune(model == Tom ? 1500 + 1500 * hard : 1800 + 2600 * hard, .6f, fr); // 1.0.11: a tom's stick clicks at 1.5-3 kHz, for 2-5 ms
        brushHold = (noiseMode == NoiseBrush || noiseMode == NoiseSweep) && p.body <= 0 && p.decay > .011f ? p.decay : 0; // 1.0.10: a brush stroke with no body uses Decay as how long it keeps moving at full strength (after noiseMode is set for this note)
        stroke = noiseMode == NoiseSweep && p.body <= 0; // 1.0.11: a sweep with no body lasts as long as its note
        if (noiseMode == NoiseSweep) setSweep(std::clamp(velocity, 0.f, 1.f));
        if (model >= Membrane && model <= Bell) setModes();
        if (model == Tube) setTube();
        if (model == String) setString();
        if (model == Metal) { bp[0].tune(3000 * std::exp2(p.tone * 2), 1.2f, fr); bp[1].tune(6000 * std::exp2(p.tone * 1.3f), 1.5f, fr); }
        if (model == Pair) bp[0].tune(p.tune * (1.5f + .5f * p.spread), .8f + 2 * (1 - p.tone), sr);
        if (model == Tom) setTom(std::clamp(velocity, 0.f, 1.f));
        if (model == Block) setBlock();
        if (model == Hand) setHand(std::clamp(velocity, 0.f, 1.f));
        if (character < 0 && p.body > 0 && (model == Tom || model == Hand || model == Block || (model >= Membrane && model <= Bell))) clearModes();
        if (noiseMode == NoiseBeads) setBeads(std::clamp(velocity, 0.f, 1.f));
        if (noiseMode == NoiseWires) setWires(std::clamp(velocity, 0.f, 1.f));
        if (model == Cymbal) cym.start(s.tune, p.decay, p.tone, p.chr, p.spread, hard, std::clamp(velocity, 0.f, 1.f), v, (uint32_t)std::lround(s.tune * 8) + 31u * (uint32_t)std::lround(s.spread * 16), rng, fades ? p.attack - std::max(0.f, p.begins) : 0.f); // pads tuned alike are the same cymbal
        if (model == Bronze) setBronze(s, std::clamp(velocity, 0.f, 1.f));
        if (model == Hit) setHit(s, std::clamp(velocity, 0.f, 1.f));
        swellUp(); retune = 0; settled = false; setCurves();
    }
    // 1.1.0 (Eetu: "sliders for attack and decay curves"): the way up and the way down of a layer, bent as TapparSAW bends its envelopes. x is how far up
    // the plain envelope is, 0..1; bent it is x / (1 + b (1 - x)). To the right it holds: up almost at once, down late. To the left it sinks: up at the last
    // moment, down at once with a long quiet tail. Nothing here knows the sixteen models: whatever they play is turned up or down by how far the bent
    // way lies from the plain one, at most 24 dB, and a curve in the middle changes no sample. A stage keeps its length: what is held up is down when its
    // Decay (60 dB) is over, so the plain way aims a little under nothing there.
    void setCurves() {
        const auto much = [](float knob) { return std::fabs(knob) < .004f ? 0.f : std::exp2(-4 * std::clamp(knob, -1.f, 1.f)) - 1; };
        upBend = much(p.attackCurve); downBend = much(p.decayCurve); bends = (upBend != 0 || downBend != 0) && noiseMode != NoiseStir; if (!bends) return; // a brush that stays on the head is the player's hand, not an envelope
        const bool fadesIn = model <= Pair || model == Tube || p.body <= 0; // what follows its Attack from the first moment
        climb = (model == Hit ? fadeIn() : grow > 0 ? grow : model == Bronze ? 0.f : fadesIn && p.attack > .0005f ? p.attack : 0.f) * sr;
        const float lasts = model >= Cymbal && (model == Cymbal || model == Bronze || model == Hit) ? p.decay : p.body <= 0 || model == Tube /* it sounds as long as its breath */ ? p.noiseDecay : p.noise > 0 ? std::max(p.decay, p.noiseDecay) : p.decay;
        sunk = 1; aims = downBend < 0 ? -.001f * downBend : 0; sinks = std::exp(-6.9f / (std::max(lasts, .004f) * sr)); passed = 0; ended = false;
    }
    float bent() { // how much louder than the plain envelope this sample is
        if (passed < climb) { float x = (passed += 1) / climb; if (model == Hit) x *= x; return 1 / (1 + upBend * (1 - std::min(x, 1.f))); }
        const float x = sunk * (1 + aims) - aims; if (x <= 0) { ended = true; return 0; } const float a = (x / sunk) / (1 + downBend * (1 - x)); sunk *= sinks; return a;
    }
    // 1.0.1 (Eetu: simpler and punchier, but long sounds play out when the note is held): a hit that comes with a note
    // rings as long as the note is held; when it is let go, a long sound fades out faster than it would have alone.
    // gate: samples until the hit lets go by itself (a groove's hits), 0: when release() comes, or never (a tap on a pad).
    void hold(int samples) { gate = samples; if (noiseMode == NoiseStir) { if (samples > 0) pace(samples / sr); return; } if (stroke && samples > 0) strokeLen = std::max(samples / sr, p.attack + .02f); }
    void release() {
        if (on && noiseMode == NoiseStir) { if (const int left = (int)((p.attack - stroked) * sr); fades && down && left > 0) { held = false; gate = left; return; } /* 1.1.0: a brush that fades in by hand comes all the way down first */ if (stroked > kMeant) down = false; return; } // 1.0.15: the brush leaves the head, unless the next stroke comes at once
        if (!on || relK < 1 || model == Hit || (p.attack > .1f && noiseMode != NoiseBrush && noiseMode != NoiseSweep && model != Bronze)) return; // risers and swells play out whole, and (1.1.0) a cinematic hit however short its note
        if (model == Bronze && bronze.left() > 0) { gate = bronze.left(); return; } // a crash played backwards and a roll run up to their strike, however short the note
        if (const int left = (int)(std::max(grow, p.attack) * sr) - (int)t; growing || (fades && left > 0)) { gate = std::max(1, left); return; } // 1.0.15: and so does all that fades in by hand
        // A tap of a brush (Eetu: "control the decay with midi/the pianoroll by assigning note length"): a note of up to a tenth of a second ends with the
        // wires pressed into the head, the shorter the drier; past that they bounce off, the drum rings on, and a longer note slides (see tapWires())
        if (noiseMode == NoiseWires) { const float sec = t / sr; if (sec > kMeant && sec < .16f) relK = std::exp(-6.9f / (2.4f * sec * std::max(1.f, std::pow(sec / .06f, 2.6f)) * sr)); return; }
        const float sec = model == Bronze ? std::clamp(.8f * p.decay, .3f, 4.f) /* a cymbal is not damped when the stick leaves it: a short note rings shorter, but still into the air */ : noiseMode == NoiseBrush ? .09f : noiseMode == NoiseSweep ? std::clamp(p.noiseDecay, .05f, 1.5f) : std::clamp(.15f + .25f * std::max(p.decay, p.noiseDecay), .15f, 1.5f); // a kick hardly changes; a crash rings about a second more
        // 1.0.11: a sweep lifts off the head over its noise decay (150 to 300 ms), as a brush does
        // 1.0.10: a brush stroke lasts as long as its note: the brush lifts off the head when the note ends
        relK = std::exp(-6.9f / (sec * sr));
    }
    void leave(float seconds) { if (on && fading == 0) fading = 1 / (seconds * sr); } bool leaving() const { return fading > 0; }
    void damp(float seconds) { if (on) fading = std::max(fading, 1 / (seconds * sr)); } // 1.0.13: a hand on the skin; a firmer one after a lighter one counts too
    void choke() { if (on && fading == 0) fading = 1 / ((model == Hit ? .035f : .004f) * sr); } // a choke group or a new hit on a cutting pad: out in 4 ms (1.1.0: a cinematic hit in 35, or its sub would click)

    bool swelling() const { return growing || (model == Bronze && bronze.left() > 0) || t < (uint64_t)(p.attack * sr); } // still on its way up, however softly it began
    bool wide() const { return model == Hit || noiseMode == NoiseStir || (model == Bronze && p.spread > .001f); } // 1.0.14: this voice has a left and a right of its own
    // 1.0.14: where this hit stands beside its pad's place, -1 left .. 1 right, as loud wherever it is. Call it after start().
    float toLeft = 1, toRight = 1; bool placed = false;
    void stand(float place) { placed = std::fabs(place) > .001f; const float a = (std::clamp(place, -1.f, 1.f) + 1) * .785398f; toLeft = placed ? std::cos(a) * 1.41421f : 1.f; toRight = placed ? std::sin(a) * 1.41421f : 1.f; }
    // Adds n samples to out. Returns false when the voice has ended. right: the other side of a wide voice.
    bool render(float* out, int n, float* right = nullptr) {
        if (!bends) return play(out, n, right);
        for (int i = 0; i < n;) { // its curves lie over all it plays
            float l[64] = {}, r[64] = {}; const int m = std::min(n - i, 64); const bool more = play(l, m, right ? r : nullptr); float a = 1;
            for (int k = 0; k < m; ++k, ++i) { a = bent(); out[i] += l[k] * a; if (right) right[i] += r[k] * a; }
            loud *= a; if (ended) on = false; if (!more || ended) return false;
        }
        return true;
    }
    bool play(float* out, int n, float* right) {
        if (!on) return false;
        if (noiseMode == NoiseStir) return renderStir(out, right, n);
        if (gate > 0 && (gate -= n) <= 0) release();
        if (model == Bronze) return renderBronze(out, right, n);
        if (model == Hit) return renderHit(out, right, n);
        const float dt = 1 / sr; if (t == 0) workOut(dt);
        const float ampK = rates.amp, noiseK = rates.noise, clickK = rates.click, tick = rates.tick, wind = rates.wind, hot = rates.hot, cooled = rates.cooled;
        for (int i = 0; i < n; ++i, ++t) {
            const float time = t * dt;
            // the pitch, falling from Pitch above Tune
            if (retune-- <= 0) { retune = 15; if (growing && time >= grow) strikes();
                if (!settled) { const float drop = p.pitch * std::pow(std::exp(-time / std::max(p.pitchTime, .001f)), model == Sine ? rates.curve : 1.f); bend = std::exp2(drop / 12); if ((model >= Membrane && model <= Bell) || model == Block || model == Hand) moveModes(); if (model == Tube) moveTube(); if (model == Tom) turnTom(); settled = bend == 1; }
                if (model == Tom) keepTom(); }
            const float f = p.tune * bend;
            const float att = p.attack > .0005f ? std::min(1.f, time / p.attack) : 1;
            if (t == 0) { env = 1; nenv = 1; if (!growing || model != Hand) cenv = 1; }
            float x = 0; const float push = noiseMode == NoiseWires ? landWires() : t == 0 ? 1.f : 0.f; // what sets the head ringing: one stroke, or a brush's wires a few at a time
            switch (model) {
                case Sine: { ph[0] = turned(ph[0] + f * dt); const float q = turned(ph[0] + .75f); const float s = std::sin(kTau * ph[0]), tri = 2 * std::fabs(2 * q - 1) - 1; x = (s + (tri - s) * p.chr) * env * .9f; break; }
                case FM: { const float ratio = rates.ratio, idx = p.chr * 9 * std::exp(-time / std::max(p.decay * .3f, .004f)) * (.4f + .6f * hard);
                           ph[1] = turned(ph[1] + f * ratio * dt); ph[0] = turned(ph[0] + f * dt); x = std::sin(kTau * ph[0] + idx * std::sin(kTau * ph[1])) * env * .85f; break; }
                case Metal: { float sum = 0, ring = 1;
                              for (int k = 0; k < 6; ++k) { mph[k] = turned(mph[k] + f * rates.metal[k] * dt); const float sq = mph[k] < .5f ? 1.f : -1.f; sum += sq; if (k & 1) ring *= sq; }
                              const float raw = (sum / 6) * (1 - p.chr) + ring * p.chr * .5f * (sum >= 0 ? 1 : -1);
                              x = (bp[0].bandpass(raw) + .7f * bp[1].bandpass(raw)) * env * 1.1f; break; }
                case Pair: { const float r2 = 1 + p.spread; ph[0] = turned(ph[0] + f * dt); ph[1] = turned(ph[1] + f * r2 * dt);
                             auto wave = [&](float q) { const float sq = q < .5f ? 1.f : -1.f, tri = 1 - 4 * std::fabs(q - .5f); return sq + (tri - sq) * p.chr; };
                             const float two = .75f * env + .25f * std::exp(-6.9f * time / std::max(p.decay * .15f, .003f));
                             x = bp[0].bandpass(.5f * (wave(ph[0]) + wave(ph[1]))) * two * (1.1f + .5f * p.chr); break; }
                case Tube: { const float breath = rng.next() * nenv * att; float sum = 0; for (int k = 0; k < nModes; ++k) sum += runMode(mode[k], breath * mode[k].in * mode[k].norm); x = sum + breath * p.chr * wind; break; }
                case String: x = runString(); break;
                case Cymbal: x = cym.sample() * att; break;
                case Tom: { // 1.0.11: the head's three partials as turning phasors (no pitch-dependent swell while they glide), the shell, the snare
                    float sum = 0;
                    for (int k = 0; k < 3; ++k) { const float re = tre[k] * tc[k] - tim[k] * ts[k]; tim[k] = tre[k] * ts[k] + tim[k] * tc[k]; tre[k] = re; sum += tim[k] * ta[k]; ta[k] *= tk[k]; }
                    const float stickOn = time < .0015f ? rng.next() * (1 - time * 666.7f) : 0.f; // the stick on the head for a moment: what sets the shell ringing
                    sum += runMode(shell, stickOn * shell.in);
                    if (buzz > 1e-6f) { sum += bp[0].bandpass(rng.next()) * buzz * std::min(1.f, time * 500); buzz *= buzzK; } // the snare's wires answer a hard hit
                    x = sum * .9f; break; }
                case Hand: x = runHand(time); break;
                default: { float sum = 0; for (int k = 0; k < nModes; ++k) sum += runMode(mode[k], push * mode[k].in); x = sum; }
            }
            x *= p.body; if (haze) x = inHaze(x);
            // noise
            if (p.noise > 0 && noiseMode == NoiseSweep) { const float a = p.attack > .0005f ? std::min(1.f, time / p.attack) : 1.f; const float e = nenv * a * a * (3 - 2 * a); if (e > 1e-5f || wenv > 1e-5f) x += sweep(e, time) * p.noise; }
            else if (p.noise > 0 && noiseMode == NoiseWires) { x = nf.high(x); if (landing > 0 || whisper > 1e-5f || slide > 1e-5f) x += tapWires() * p.noise; } // and no thump under the drum's lowest note
            else if (p.noise > 0 && noiseMode == NoiseBeads) {
                while (nextBead < nBeads && t >= (uint64_t)beadAt[nextBead]) { bead += beadAmp[nextBead]; sand += beadAmp[nextBead] * .3f; ++nextBead; }
                if (sand > 1e-5f && rng.next() * .5f + .5f < grainP) bead += sand * (.3f + .4f * (rng.next() * .5f + .5f)); // the sand: smaller beads, ever fewer
                const float e = (bead + .12f * sand) * (late > 0 && time >= late && p.begins > .0005f ? std::clamp((time - late) / p.begins, .15f, 1.f) : 1.f); if (e > 1e-5f) x += nf.bandpass(white()) * e * (1 + 1.5f * p.noiseRes) * p.noise;
                bead *= beadK; if (time >= late) sand *= noiseK;
            }
            else if (p.noise > 0) {
                float e = nenv;
                if (noiseMode == NoiseClap) { const float since = time - late, ms = since * 1000; e = ms < 0 ? 1.f : ms < 33 ? std::exp(-std::fmod(ms, 11.f) / 2.2f) * (1 - ms / 80) : std::exp(-6.9f * (since - .033f) / std::max(p.noiseDecay, .01f)); }
                if (e > 1e-5f) { const float w = white(); float y = noiseMode == NoiseBrush ? brush(w, e * att, dt) : noiseMode == NoiseLow ? nf.low(w) : noiseMode == NoiseHigh ? nf.high(w) : nf.bandpass(w) * (1 + 1.5f * p.noiseRes); x += y * e * p.noise * ((model == Tube && !fades) || ramps ? 1 : att); }
            }
            // the click: a short knock that tells a soft mallet from a hard stick
            if (p.snap > 0 && cenv > 1e-4f && model != Hand) { const float w = tick * rng.next() + .8f * (time < .00035f ? 1.f : -.4f); x += cf.bandpass(w) * cenv * p.snap * (model == Tom ? 1.6f : fades && model == Cymbal ? .6f * att : .6f); cenv *= clickK; }
            if (p.drive > 0) x = std::tanh(hot * x) / cooled * (1 + .5f * p.drive);
            x *= gain * (model <= Pair || ramps ? att : 1.f);
            if (fading > 0) { fade -= fading; if (fade <= 0) { on = false; return false; } x *= fade; }
            if (relK < 1) { x *= rel; rel *= relK; if (rel < 1e-4f) { on = false; return false; } }
            out[i] += x;
            if (time >= p.attack) { env *= ampK; if (time >= p.attack + brushHold && !(stroke && (relK < 1 || gate > 0 || held))) nenv *= noiseK; } // the fade starts once the attack is over (1.0.10: a brush stroke's after its hold; 1.0.11: a sweep's when its note ends)
            const float a = std::fabs(x); if (a > peak) peak = a;
        }
        // finished when quiet for 40 ms
        loud = growing ? std::max(peak, .1f) : peak; if (peak < 3e-5f && t > (uint64_t)(.02f * sr + p.attack * sr)) { if ((quiet += n) > .04f * sr) on = false; } else quiet = 0;
        peak = 0;
        return on;
    }

    float rel = 1, relK = 1; int gate = 0; // the note's release (see release())
    float upBend = 0, downBend = 0, climb = 0, passed = 0, sunk = 1, sinks = 1, aims = 0; bool bends = false, ended = false; // the two curves (setCurves)
private:
    // 1.0.14: a bronze cymbal (Bronze.h). Pitch picks which one, Tune sizes it (1 kHz as made), Decay is how long its air rings, Tone tilts it,
    // Snap is the stick, Body its splash and Noise decay how long that lasts, Noise how much of it is white noise and how much ringing
    // metal, Char how far the highs swell in and Attack how long they take, Spread how wide it sounds. At .5 it is the cymbal's own.
    void setBronze(const Sound& s, float vel) {
        const BronzeKind& kind = kBronzes[std::clamp((int)std::lround(s.pitch), 0, kNumBronzes - 1)]; BronzeHit h;
        h.tune = s.tune / 1000; h.decay = std::max(.02f, p.decay / kind.decay); h.soft = s.velTone * std::pow(1 - vel, 1.5f); h.tone = 2 * std::clamp(s.tone + s.vary * .03f * rng.next(), 0.f, 1.f) - 1; h.stick = 2 * s.snap;
        h.splash = std::pow(2 * s.body, 1.5f); h.air = std::clamp(2 * s.noise - 1 + character, -1.f, 1.f); h.splashTime = std::max(.05f, p.noiseDecay / kind.splash); h.swell = 2 * s.chr; h.swellTime = s.attack / kind.swell; h.width = s.spread; h.loud = more;
        const float own = std::max(kind.swell, s.begins); if (fades && s.attack > own) h.swellTime = own / kind.swell, h.roll = grow = s.attack - own; // 1.0.15: past the time its own highs take, the whole cymbal swells up to its strike. One that rises already takes that much longer
        bronze.start(kind, h, rng);
    }
    bool renderBronze(float* out, float* right, int n) {
        const float g = 1 + p.drive * p.drive * 14, back = p.drive > 0 ? (1 + .5f * p.drive) / std::tanh(g) : 1;
        for (int i = 0; i < n; ++i, ++t) {
            float x, y; bronze.get(x, y);
            if (p.drive > 0) { x = std::tanh(g * x) * back; y = std::tanh(g * y) * back; }
            float a = gain; if (fading > 0) { fade -= fading; if (fade <= 0) { on = false; return false; } a *= fade; }
            if (relK < 1) { a *= rel; rel *= relK; if (rel < 1e-4f) { on = false; return false; } }
            x *= a; y *= a; if (right) { out[i] += x; right[i] += y; } else out[i] += .5f * (x + y);
            peak = std::max(peak, std::max(std::fabs(x), std::fabs(y)));
        }
        loud = peak; if (peak < 3e-5f && t > (uint64_t)((.3f + grow) * sr)) { if ((quiet += n) > .04f * sr) on = false; } else quiet = 0; // its highs may still be on their way for the first moments
        if (bronze.over()) on = false; peak = 0; return on;
    }
    // 1.1.0: a cinematic hit (Hits.h): its players, their sub, the first echoes of a hall and a tail of noise, all mixed on a small desk of its
    // own. Pitch picks which one, Tune is its main pitch or its note, Decay how long it lasts. Char is its size, Body the weight of its sub, Snap
    // the strike, Noise the tail, Noise reso how tightly its players strike together and Players how many they are; Tone, Drive and Spread are
    // what they are everywhere, and Attack fades the hit in. At .5 all the others leave it as it was made.
    void setHit(const Sound& s, float vel) {
        const HitKind& kind = kHits[std::clamp((int)std::lround(s.pitch), 0, kHitCount - 1)]; const auto turned = [](float x) { return 2 * std::clamp(x, 0.f, 1.f) - 1; }; HitKnobs q;
        q.size = turned(s.chr); q.weight = turned(s.body); q.impact = turned(s.snap); q.tail = turned(s.noise); q.drive = turned(s.drive); q.tone = turned(s.tone); q.tight = turned(s.noiseRes); q.spread = turned(s.spread);
        q.length = std::clamp(s.decay / kind.length(), .02f, 8.f); q.vary = s.vary; q.beat = tempo > 0 ? 60 / tempo : .5f; q.players = (int)std::lround(s.players);
        const float semitones = std::clamp(12 * std::log2(s.tune / kind.body.hz), -36.f, 36.f); // three octaves either way: more than the 32 semitones a tonal hit is played over, and further off its sub leaves what its oscillators can play
        HitRecipe recipe(*strike, kind, 1 - (1 - vel) * 2 * s.velTone, semitones, rng, q); recipe.strike();
    }
    // Swell: a hit fades in. It has spent most of itself by the time a long fade is up (a second left a drum 30 dB down), so the fade comes near a
    // tenth of the hit's own length and no further: the whole knob stays of use, on a stick's clack as on a gong
    float fadeIn() const { const float most = .1f * p.decay; return p.attack > 0 ? most * (1 - std::exp(-p.attack / std::max(most, .001f))) : 0; }
    bool renderHit(float* out, float* right, int n) {
        const float up = fadeIn() * sr;
        for (int i = 0; i < n;) {
            float l[64], r[64]; const int m = std::min(n - i, 64); strike->get(l, r, m); t += m;
            for (int k = 0; k < m; ++k, ++i) {
                float a = gain; if (fading > 0) { fade -= fading; if (fade <= 0) { on = false; return false; } a *= fade; }
                if (const float at = (float)(t - m + k) + 1; at < up) a *= at * at / (up * up);
                const float x = l[k] * a, y = r[k] * a; if (right) { out[i] += x; right[i] += y; } else out[i] += .5f * (x + y);
                peak = std::max(peak, std::max(std::fabs(x), std::fabs(y)));
            }
        }
        loud = peak; if (peak < 3e-5f && t > (uint64_t)((.3f + strike->due) * sr + up)) { if ((quiet += n) > .04f * sr) on = false; } else quiet = 0;
        peak = 0; return on;
    }
    struct Mode { float a1 = 0, a2 = 0, y1 = 0, y2 = 0, in = 0, ratio = 1, r = 0, w = 0, norm = 1, then = 0; void ring() { a1 = 2 * r * std::cos(w); a2 = r * r; } }; // then: how it falls once it has been struck (swellUp)
    // 1.0.15 Swell. The window has always said "a slower start, so the hit fades in", but only what holds its level while it attacks did so: the analog
    // models, FM, a tube and plain noise. What is struck, 507 of the 789 pads, rang from its first moment, and at most a little softer. So a layer whose
    // Attack has been turned up by hand since it was made (Sound::begins) is played backwards first, up to its strike: every partial grows as fast as it
    // will die away, under a straight ramp that takes the knock of the stick with it. A clap's hands and a shaker's beads come at the end of it. A hand
    // drum's fingers still land one by one for the first 50 ms of Attack, and a bronze cymbal has a swell of its own (setBronze). The way a sound began as
    // it was made belongs to the strike, so it changes little by little as the knob is turned, and its loudest moment stays as loud.
    static constexpr float kFlick = .05f;
    // How much softer a sound that swells up to its strike has to be for its loudest 20 ms to hold what they do as made. It falls by e^(-fall t)
    // after the strike and comes up to it by e^(rise t): a short one would be up to 9 dB louder for being there on both sides of it.
    static float asMade(float fall, float rise) { return asMade(fall, rise, fall); }
    static float asMade(float fall, float rise, float first) { // first: how fast it falls right after the strike as made, where that is not how it goes on
        const float window = .02f, before = window * fall / (fall + rise); const auto held = [](float k, float s) { return k * s < 1e-4f ? s : (1 - std::exp(-2 * k * s)) / (2 * k); };
        return std::sqrt(held(first, window) / (held(rise, before) + held(fall, window - before)));
    }
    // The turns of the note until the strike, the fall of its pitch in them. What starts that far back stands at the strike as at the start of a hit,
    // so that a pad's layers and partials still meet there, however long they swell.
    double turnsUntil(float at) const {
        const double step = 16 / (double)sr, T = std::ceil(at / step) * step, rate = (model == Sine ? std::exp2((p.spread - .5f) * 3) : 1.f) / std::max(p.pitchTime, .001f), a = p.pitch * .0577622650; double sum = 0, power = 1;
        for (int n = 1; n < 16; ++n) { power *= a / n; sum += power / n * (1 - std::exp(-n * rate * T)); } // the integral of 2^(what is left of the fall): the pitch is set anew every 16 samples, at the start of each
        return p.tune * (T + sum / rate + .5 * step * (std::exp(a) - std::exp(a * std::exp(-rate * T))));
    }
    void swellUp() {
        if (!fades || (noiseMode == NoiseWires && model != Tom) || model == Bronze || model == Hit) return; // what a brush strikes grows with its wires as they land, but a tom rings by itself
        const float own = std::max(0.f, p.begins), fall = 6.9f / std::max(p.decay, .004f), hiss = 6.9f / std::max(p.noiseDecay, .004f);
        const auto even = [&](float falls) { return asMade(falls, 1 / p.attack) / (own > .0005f ? asMade(falls, 1 / own) : 1.f); }; // what has faded in since it was made keeps its level from there on
        float was = p.body * p.body + p.noise * p.noise, is = 0; const auto behind = [&] { if (p.drive > 0 && was > 0 && is > 0) { const float g = std::sqrt(is / was); gain *= g; p.body /= g; p.noise /= g; } }; // it gets softer behind its drive, which would make up for it otherwise
        if ((noiseMode <= NoiseHigh && model != Tube) || noiseMode == NoiseBrush || noiseMode == NoiseSweep) p.noise *= even(hiss);
        if ((noiseMode == NoiseClap || noiseMode == NoiseBeads) && p.noise > 0) late = p.attack - own;
        if (noiseMode == NoiseBeads && late > 0) { for (int i = 0; i < nBeads; ++i) { beadAt[i] += (int)(late * sr); sand += beadAmp[i] * .05f; } if (p.body <= 0) p.attack = late; } // a soft roll of the small beads until then
        growing = late > 0; grow = late; if (p.body <= 0) { is = p.noise * p.noise; behind(); return; }
        const bool struck = (model >= Membrane && model <= Bell) || model == Block || model == Tom || model == String || (model == Hand && p.attack > kFlick);
        if (!struck) {
            if (model <= Pair || model == Cymbal) p.body *= even(fall); if (model == Tube) p.body *= even(hiss); // a tube sounds as long as its breath
            if (model == Sine) ph[0] = turned((float)-std::fmod(turnsUntil(p.attack - own), 1.));
            is = p.body * p.body + p.noise * p.noise; behind(); return;
        }
        if (model != Hand) p.attack -= own; const float ramp = 1 / p.attack; grow = p.attack; growing = ramps = true; const float n = std::max(1.f, grow * sr); const double turns = turnsUntil(grow);
        // A partial that rings while its note falls grows by it, 3 dB an octave: what it does as made comes with the strike, and here the note has fallen before.
        const float falling = .0288811f * p.pitch, speed = 1 / std::max(p.pitchTime, .001f), grows = falling * speed; const auto fallOf = [&](float r) { return -std::log(std::max(r, 1e-6f)) * sr; };
        const auto risen = [&](float r) { const float falls = fallOf(r), top = grows > falls ? std::log(grows / falls) / speed : 0; return std::exp(falling * (std::exp(-grow * speed) - std::exp(-top * speed)) - falls * top); };
        const auto up = [&](float& r, float& then, float slower, float a = 0) { // from 60 dB under the strike at the lowest
            const float from = std::max(std::pow(r, n), .001f), falls = fallOf(r), rises = std::log(from) / -grow, level = asMade(falls, rises + ramp, std::max(0.f, falls - slower)); was += a * a; is += a * a * level * level; then = r; r = std::exp(rises / sr); return from * level; };
        if (model == String) { z = 0; p.body *= asMade(3 * fall, ramp); is = p.body * p.body + p.noise * p.noise; behind(); return; } // its highs go first
        was = 0; if (model == Tom) {
            for (int k = 0; k < 3; ++k) { const double back = -6.283185307179586 * std::fmod(turns * kTomRatio[k], 1.); tre[k] = (float)std::cos(back); tim[k] = (float)std::sin(back); ta[k] *= up(tk[k], tthen[k], 0, ta[k]); }
            shell.in *= up(shell.r, shell.then, 0); shell.ring(); buzz *= up(buzzK, buzzThen, 0); behind(); return; }
        for (int k = 0; k < nModes; ++k) {
            Mode& m = mode[k]; float a = m.in / std::max(.01f / over, std::sin(m.w)); // how strong it rings after the strike
            if (model == Hand) { const Finger& f = finger[0]; float re, im; push(m.w * sr / kTau / f.rate, re, im); a = std::sqrt(re * re + im * im) * f.in[k] / (std::cos(.5f * m.w) * f.rate / sr); }
            a *= risen(m.r); a *= up(m.r, m.then, grows, a); const double back = -6.283185307179586 * std::fmod(turns * m.ratio, 1.); m.in = 0; m.y1 = a / m.r * (float)std::sin(back); m.y2 = a / (m.r * m.r) * (float)std::sin(back - m.w); }
        if (model == Hand && rustle > 0) { // the skin's rustle comes up with it
            const Finger& f = finger[0]; const float falls = 1 / (.7f / f.rate - 2 / (std::log(fastK) * sr)); rub = std::pow(.001f, -1 / n); cenv = .001f * f.amp * asMade(falls, std::log(rub) * sr + ramp); linger = .0001f * f.amp; }
        if (model == Hand) { nFingers = 0; landed = 0; }
        moveModes(); behind();
    }
    void strikes() { // it has reached its strike: from here on it falls as it was made
        growing = false; if (!ramps) return; settled = false;
        if (model == Tom) { std::copy(tthen, tthen + 3, tk); shell.r = shell.then; shell.ring(); buzzK = buzzThen; } else if (model == String) letGo(); else for (int k = 0; k < nModes; ++k) mode[k].r = mode[k].then;
    }
    float grow = 0, late = 0, tthen[3] = {}, buzzThen = 1, rub = 1; bool growing = false, ramps = false; // s it grows, and s its noise waits
    // 1.0.14 Character (Eetu on the cinematic hits: what should be atonal needs "more noise like character and less of a total done"; and a minute
    // later: "Let's also add similar tone and character options to percussion sounds"). One knob from a clear note to noise. Measured on CC0
    // recordings: a real cowbell, conga or wood block is a third note and two thirds noise that hugs its partials, where a struck model is all
    // note. So the body is multiplied by a noise that is slow against its own note: every partial turns into a band of noise of its own width,
    // with the colour, the strike and the decay it had. The overtones go first, the note itself last; the strike stays as made.
    void setCharacter() {
        const float c = std::clamp(character, -1.f, 1.f), less = std::max(0.f, -c); clear = 1 - .9f * less; haze = c > 0 && p.body > 0;
        if (p.body <= 0) { // a sound that is all noise: its filter begins to whistle, or opens. A brush has none
            if (c == 0 || noiseMode == NoiseBrush || noiseMode == NoiseSweep || noiseMode == NoiseWires) return;
            if (c < 0 && !alone) { p.noise *= 1 - less; return; } // beside a layer that has the note, the noise steps back
            const float was = noisePower(p.noiseRes); p.noiseRes = c < 0 ? p.noiseRes + (1 - p.noiseRes) * .9f * less : p.noiseRes * (1 - c); p.noise *= std::sqrt(was / noisePower(p.noiseRes)); return; }
        spare = 0;
        if (less > 0) { // towards the note: no noise, a softer click, fewer overtones, a longer ring
            const bool brush = noiseMode == NoiseBrush || noiseMode == NoiseSweep || noiseMode == NoiseWires; // a brush stays one
            if (p.noise > 0 && !brush) spare = 4 * noisePower(p.noiseRes) * p.noise * p.noise * less * (2 - less) * p.noiseDecay * sr / 13.8f; // what the noise gives up, the note takes over
            if (!brush) p.noise *= 1 - less; p.snap *= 1 - .7f * less; p.decay *= 1 + .4f * less;
            if (model == Sine) p.chr *= 1 - less; if (model == FM) p.chr *= 1 - .8f * less; if (model == Pair) p.chr += (1 - p.chr) * less;
            others *= less * (2 - less) / std::max(p.level * p.level, 1e-6f); if (model <= Pair) p.body *= std::sqrt(std::clamp(others / (.5f * p.body * p.body * keen(p.tune) * heardFor(p.decay) + 1e-12f), 1.f, 16.f)); return; }
        if (!haze) return;
        const bool skin = model == Membrane || model == Hand || model == Tom || model == Sine;
        auto ease = [](float u) { u = std::clamp(u, 0.f, 1.f); return u * u * (3 - 2 * u); };
        const float u = std::pow(c, 1.6f), share[2] = {ease((u - .1f) / .9f), ease(1.6f * u)}, wide[2] = {std::clamp(.5f * p.tune, 45.f, 700.f), std::clamp(1.2f * p.tune, skin ? 90.f : 250.f, 900.f)}, up = 1 + .15f * u;
        splitA = 1 - std::exp(-kTau * std::min(1.7f * p.tune, .4f * sr) / sr); splitLow = 0; under.clear(); under.tune(std::min((skin ? .35f : .65f) * p.tune, .3f * sr), .7f, sr);
        for (int b = 0; b < 2; ++b) { const float a = 1 - std::exp(-kTau * std::min(wide[b], .2f * sr) / sr), r2 = (1 - a) * (1 - a);
            unit[b] = 1 / std::sqrt(a * a * a * a * (1 + r2) / ((1 - r2) * (1 - r2) * (1 - r2)) / 3); // white noise through two one-pole filters, brought back to a level of 1
            slowA[b] = a; keep[b] = std::sqrt(1 - share[b]) * up; add[b] = std::sqrt(share[b]) * 1.703f * up; slow[b][0] = slow[b][1] = .725f / unit[b]; } // it starts at 1, so the strike comes through
        through = 0; throughK = std::exp(-1 / (.004f * sr));
        // What rings on for a while, a bell or a struck piece of metal, must not carry noise as strong as itself all the way down: to an ear
        // that is a broken bell, not a noisy one (Eetu on an anvil half way to noise: "the bell like sound sounds distorted"). Real ones are
        // noisy at the strike and clean after it. So here the noise stays with the strike and the ring gets shorter, and only towards the far
        // end, where the ring has gone, does the noise last as long as the ring did.
        const float rings = model == Plate || model == Bar || model == Bell ? ease((p.chr - .5f) / .3f) : model == FM || model == Pair || model == String ? 1.f : 0.f, w = rings * ease((p.decay - .15f) / .25f);
        const float shorter = 1 - .9f * w * ease((c - .25f) / .6f); airNow = ringNow = 1; airEnd = 1 - w * (1 - ease((c - .55f) / .45f));
        const float even = std::exp2(.38f * w * ease((c - .25f) / .5f) * (1 - ease((c - .75f) / .25f))); // what the shorter ring takes away, the strike gives back
        for (int b = 0; b < 2; ++b) keep[b] *= even, add[b] *= even;
        airK = 1 - std::exp(-1 / ((.035f + .05f * c) * sr)); ringK = std::exp(-6.9f * (1 / std::max(shorter * p.decay, std::min(.12f, p.decay)) - 1 / p.decay) / sr);
    }
    // How strong a layer's noise is behind its filter (white noise of +-1 in), heard by an ear, which is keener over 1 kHz
    float noisePower(float res) const { return noisePower(noiseMode, 200 * std::exp2(p.tone * 6.3f) * shift, res, sr / over); }
    static float noisePower(int kind, float hz, float res, float sr) {
        const float q = .5f + 7.5f * res * res, top = .5f * sr, wide = 1.57f * std::min(hz, .45f * sr);
        return (kind == NoiseLow ? wide * q : kind == NoiseHigh ? std::max(.1f * top, top - hz) + wide * q : (1 + 1.5f * res) * (1 + 1.5f * res) * wide / q) / top / 3 * keen(kind == NoiseHigh ? 2 * hz : hz);
    }
    static float keen(float hz) { return 1 + 1.3f * std::clamp(std::log2(hz / 1000), 0.f, 1.f); }
    void clearModes() { // the overtones step back, and the note takes their place, and that of the noise that went: as loud as before
        const int own = model == Bell ? 1 : 0, count = model == Tom ? 3 : nModes; float before = spare, after = 0;
        for (int k = 0; k < count; ++k) {
            const float a = model == Tom ? ta[k] : mode[k].in / std::max(.01f / over, std::sin(mode[k].w)), ring = model == Tom ? 1 / (1 - tk[k]) : 1 / (1 - mode[k].r), e = (model == Hand ? heard[k] : a * a) * ring * keen(p.tune * (model == Tom ? 1 : mode[k].ratio));
            before += e; after += k == own ? e : e * clear * clear; }
        before = std::max(before, 4 * sr * others);
        const float g = std::min(8.f, std::sqrt(before / std::max(after, 1e-12f)));
        for (int k = 0; k < count; ++k) { const float by = g * (k == own ? 1.f : clear); if (model == Tom) ta[k] *= by; else if (model == Hand) for (auto& f : finger) f.in[k] *= by; else mode[k].in *= by; }
    }
    float white() { const float w = rng.next(); return over > 1 ? lid.low(w) : w; } // the noise of a layer. At high sample rates it stops where 44.1 or 48 kHz would: what nobody hears must not push the rest down in a drive, nor fold into it in a crusher
    float inHaze(float x) {
        splitLow += (x - splitLow) * splitA; const float part[2] = {splitLow, x - splitLow}; float note = 0, air = 0;
        for (int b = 0; b < 2; ++b) { slow[b][0] += (rng.next() - slow[b][0]) * slowA[b]; slow[b][1] += (slow[b][0] - slow[b][1]) * slowA[b];
            const float n = slow[b][1] * unit[b]; note += part[b] * keep[b]; air += part[b] * add[b] * n / std::sqrt(1 + n * n); } // held in, so it neither crackles nor peaks
        const float y = note * ringNow + under.high(air * airNow); // and nothing under the note that was not there
        if (!growing) { ringNow *= ringK; airNow += (airEnd - airNow) * airK; }
        if (model != Hand || nFingers < kFingers) return y;
        through *= throughK; return y + (x - y) * through; // fingers rolled off one by one: each of them lands as made (runHand)
    }
    bool haze = false; float spare = 0, heard[kModes] = {}, clear = 1, splitA = 1, splitLow = 0, slowA[2] = {}, slow[2][2] = {}, unit[2] = {}, keep[2] = {}, add[2] = {}, through = 0, throughK = 0, airNow = 1, airEnd = 1, airK = 0, ringNow = 1, ringK = 1; Svf under;
    struct Rates { float curve, amp, noise, click, tick, wind, hot, cooled, ratio, metal[6]; } rates; // what stays the same from a hit's first sample to its last
    void workOut(float dt) {
        rates.curve = std::exp2((p.spread - .5f) * 3); rates.amp = std::exp(-6.9f * dt / std::max(p.decay, .005f)); rates.noise = std::exp(-6.9f * dt / std::max(p.noiseDecay, .003f));
        rates.click = std::exp(-dt / (model == Tom ? .0007f + .001f * (1 - hard) : .0003f + .0012f * (1 - hard))); rates.tick = .6f * more; rates.wind = .15f * more; rates.hot = 1 + p.drive * p.drive * 14; rates.cooled = noiseMode == NoiseWires ? 1 / warmed(rates.hot) * (1 + .5f * p.drive) : std::tanh(rates.hot); rates.ratio = .5f * std::exp2(p.spread * 4);
        if (model == Metal) for (int k = 0; k < 6; ++k) rates.metal[k] = std::pow(kMetal[k], .5f + p.spread);
    }
    bool settled = false; // the pitch has fallen all the way: nothing to work out any more
    static float turned(float x) { return x >= 0 && x < 1 ? x : x - std::floor(x); } // a place within one turn
    static float runMode(Mode& m, float x) { const float y = m.a1 * m.y1 - m.a2 * m.y2 + x; m.y2 = m.y1; m.y1 = y; return y; }
    void setModes() {
        static constexpr float kSnare[kModes] = {1, 1.667f, 2.684f, 3.39f, 4.31f, 5.23f, 6.1f, 6.9f, 7.45f, 8.3f, 9.2f, 10.1f}; // 1.0.15: the notes a recorded snare drum rings in under a brush, over its lowest (174 Hz)
        const float* ratio = model == Membrane && noiseMode == NoiseWires ? kSnare : kRatios[model - Membrane];
        const float damping = .2f + 2.2f * (1 - p.chr), pos = .05f + .45f * p.spread; // Material: wood and skin lose their high modes fast, metal keeps them
        nModes = 0; float total = 0;
        for (int k = 0; k < kModes; ++k) {
            const float hz = p.tune * ratio[k] * std::exp2(p.pitch / 12);
            if (k > 0 && beyond(hz)) break;
            float amp = std::fabs(std::sin(3.14159265f * (k + 1) * pos)) + .15f; // where it is struck
            amp *= std::exp(-(ratio[k] / ratio[0] - 1) * (1 - hard) * .9f); // a soft mallet excites the upper modes less
            if (model == Bell && k == 0) amp *= .6f;
            total += amp; if (k > 0 && tooHigh(hz)) continue;
            Mode& m = mode[nModes++]; m.ratio = ratio[k]; m.in = amp;
            const float ring = std::max(.004f, p.decay * std::pow(ratio[k] / ratio[0], -damping));
            m.r = std::exp(-6.9f / (ring * sr));
        }
        for (int k = 0; k < nModes; ++k) mode[k].in *= .95f / std::max(total, .5f);
        moveModes();
        for (int k = 0; k < nModes; ++k) mode[k].in *= std::sin(mode[k].w); // an impulse into a resonator rings at 1/sin(w)
    }
    void moveModes() { // the pitch moved: new coefficients, same decay
        for (int k = 0; k < nModes; ++k) { Mode& m = mode[k]; const float w = kTau * std::min(p.tune * bendNow() * m.ratio, .45f * sr) / sr; m.a1 = 2 * m.r * std::cos(w); m.a2 = m.r * m.r; m.w = w; }
    }
    float bendNow() const { return t == 0 ? std::exp2(p.pitch / 12) : bend; }
    void setTube() { // a closed tube: odd harmonics. Overblow moves the breath to the upper ones.
        nModes = 0; const float ring = .004f + .05f * (1 - p.chr);
        for (int k = 0; k < 6; ++k) {
            const float h = 2.f * k + 1; if (beyond(p.tune * h) || tooHigh(p.tune * h)) break;
            Mode& m = mode[nModes++]; m.ratio = h; m.r = std::exp(-6.9f / (ring * sr));
            const float amp = std::exp(-std::fabs(k - p.spread * 4) * 1.1f);
            m.in = amp * 1.6f;
        }
        nenv = 1; moveTube();
    }
    void moveTube() { // noise through a resonator grows with its sharpness: scale the breath so each mode keeps its level
        for (int k = 0; k < nModes; ++k) { Mode& m = mode[k]; const float w = kTau * std::min(p.tune * bendNow() * m.ratio, .45f * sr) / sr, r2 = m.r * m.r, c = std::cos(w);
            m.a1 = 2 * m.r * c; m.a2 = r2; m.norm = std::sqrt((1 - r2) * ((1 + r2) * (1 + r2) - 4 * r2 * c * c) / (1 + r2)); } }
    void setString() { // Karplus-Strong: a burst of noise, shaped by the pick, going round a loop that loses its highs
        len = std::clamp(sr / (p.tune * std::exp2(p.pitch / 12)), 2.f, (float)kString - 4);
        const int n = (int)len; float s = 0, a = .2f + .8f * hard; std::fill(buf.get(), buf.get() + kString, 0.f); if (over != 1) a = 1 - std::pow(1 - a, 1 / over); // the pick is as dull at every sample rate
        for (int i = 0; i < n; ++i) { s += (rng.next() * more - s) * a; buf[i] = s; }
        const int pick = std::max(1, (int)(n * (.05f + .45f * p.spread))); for (int i = n - 1; i >= pick; --i) buf[i] -= buf[i - pick]; // plucked away from the end
        w = n; z = 0; const float damp = .05f + .9f * p.chr; dull = over == 1 ? 1 - damp * .9f : 1 - std::pow(damp * .9f, 1 / over); // and so is the string
    }
    void letGo() { // the string has swelled up: its wave goes into the loop, as long as the note is now and from where it stands
        const int n = w, m = std::max(n, (int)len); for (int i = m - 1; i >= 0; --i) { const float at = i * (float)n / m; const int k = std::min((int)at, n - 1); buf[i] = buf[k] + (buf[(k + 1) % n] - buf[k]) * (at - k); }
        std::rotate(buf.get(), buf.get() + std::min((int)(z * m), m - 1), buf.get() + m); w = m; z = 0;
    }
    float runString() {
        const float hz = p.tune * bend; len += (std::clamp(sr / hz, 2.f, (float)kString - 4) - len) * .5f;
        if (growing) { z += 1 / len; z -= std::floor(z); const float at = z * w; const int i = std::min((int)at, w - 1); return (buf[i] + (buf[(i + 1) % w] - buf[i]) * (at - i)) * .55f; } // 1.0.15: until its strike the pluck's own wave over and over (swellUp), since a loop would lose it. z: where in it, w: how long it is
        float rp = w - len; while (rp < 0) rp += kString; const int i0 = (int)rp; const float fr = rp - i0;
        const float y = buf[i0 % kString] + (buf[(i0 + 1) % kString] - buf[i0 % kString]) * fr;
        const float loss = std::pow(10.f, -3 / (std::max(p.decay, .02f) * hz));
        z += (y - z) * dull;
        buf[w % kString] = z * loss; w = (w + 1) % kString;
        return y * .55f;
    }

    // 1.0.10: wire bristles dragged over a coated head. The hiss is made of many small catches of the wires on the coating
    // (Noise reso: from a smooth hiss to a gritty crackle) and is brighter while the stroke moves fast (motion: where its
    // envelope is). Spread circles the stroke round the head or flutters it: a slow stir up to a fast fanned roll.
    float brush(float w, float motion, float dt) {
        const float g = p.noiseRes, dens = (.03f + .12f * motion) / over;
        grain *= grainK; if (rng.next() * .5f + .5f < dens) grain += rng.next() * 3;
        const float src = w * more * (1 - .65f * g) + grain * g;
        float am = 1;
        if (p.spread > .05f) { // 0.05..1: about 1.6 Hz (a slow stir) to 30 Hz (a roll); each round a little uneven
            wob += kTau * 1.5f * std::exp2(p.spread * 4.3f) * wobRate * dt; if (wob > kTau) { wob -= kTau; wobRate = .85f + .3f * (rng.next() * .5f + .5f); }
            const float depth = .45f + .2f * p.spread; am = 1 - depth * (.5f + .5f * std::sin(wob));
        }
        if (--brushAt <= 0) { brushAt = 32; nf.tune(brushHz * (.5f + .65f * motion) * (.85f + .15f * am), .9f, fr); }
        return nf.bandpass(src) * am * 1.7f;
    }
    float grain = 0, grainK = .7f, wob = 0, wobRate = 1, brushHz = 3000, brushHold = 0; int brushAt = 0;

    // 1.0.11 Tom (Eetu's brief, set against CC0 recordings of real toms): one head that falls in pitch as it rings (Pitch, Pitch
    // time: some 25-35 % above its note over 120-180 ms, more when hit harder), its partials at 1.6 and 2.3 times (12 and 20 dB
    // under the note, fading two and three times as fast), the stick's click (Snap, 1.5-3 kHz), the shell (Char: 18 dB under
    // the head at 50 %, near 500 Hz, 150 ms) and the snare beside the kit, whose wires buzz 30 dB under a tom hit harder than 100.
    static constexpr float kTomRatio[3] = {1, 1.6f, 2.3f};
    void setTom(float vel) {
        const float pos = std::exp2(2 * (p.spread - .5f)), stick = .6f + .8f * hard; // towards the edge, and a harder stick: more overtones
        const float amp[3] = {1, .25f * pos * stick, .17f * pos * pos * stick}, ring[3] = {1, .45f, .3f};
        for (int k = 0; k < 3; ++k) { tre[k] = 1; tim[k] = 0; ta[k] = amp[k]; tk[k] = std::exp(-6.9f / (std::max(.01f, p.decay * ring[k]) * sr)); }
        turnTom(); keepTom();
        const float fs = std::clamp(500 * std::pow(p.tune / 123, .3f), 300.f, 900.f), w = kTau * fs / sr, r = std::exp(-6.9f / (.15f * sr));
        shell = Mode(); shell.r = r; shell.w = w; shell.ring(); shell.in = .032f * p.chr * (.5f + hard) / (over * more); // it rings the longer, in samples, the higher their rate is, and the stick's noise has more of them
        const float b = std::clamp((vel - .75f) / .2f, 0.f, 1.f); buzz = .14f * b * b * (3 - 2 * b) * more; buzzK = std::exp(-6.9f / (.25f * sr));
        bp[0].tune(7000, 1.2f, fr);
    }
    void turnTom() { for (int k = 0; k < 3; ++k) { const float w = kTau * std::min(p.tune * bendNow() * kTomRatio[k], .45f * sr) / sr; tc[k] = std::cos(w); ts[k] = std::sin(w); } } // the pitch moved: the phasors turn at the new rate
    void keepTom() { for (int k = 0; k < 3; ++k) { const float n = 1 / std::sqrt(std::max(1e-12f, tre[k] * tre[k] + tim[k] * tim[k])); tre[k] *= n; tim[k] *= n; } } // and stay on the unit circle
    float tre[3] = {}, tim[3] = {}, tc[3] = {}, ts[3] = {}, ta[3] = {}, tk[3] = {}, buzz = 0, buzzK = 1; Mode shell;

    // 1.0.11 Sweep (Eetu's brief): a brush stroke across the head. Noise in a band that moves with the brush, from 1.5 kHz at
    // rest up to some 4 kHz at the fastest point of the stroke and back (Tone moves the whole band); Attack is its swell (80-150
    // ms), Noise decay how it lifts off when the note ends (150-300 ms). Under it the head (300-500 Hz, louder and higher the
    // harder the brush presses: velocity) and the snare wires (6-8 kHz, 25 dB under, ringing on for 200 ms). Noise reso adds
    // the grit of the bristles catching; Spread circles the brush round the head (a stir) up to a fanned roll.
    void setSweep(float vel) {
        npos = rng.s; press = std::min(1.25f, std::pow(std::max(vel, .02f), .7f) * pressure); // 1.0.11: Brush pressure (Touch) presses harder or lighter
        strokeLen = std::max(2 * p.attack, p.attack + brushHold) + .02f;
        sweepTone = std::exp2((p.tone - .6f) * 2) * (pressure != 1 ? std::pow(pressure, -.25f) : 1.f); /* pressed harder, a darker band */ nf.clear(); sl.clear(); hb.clear(); wf.clear(); lp1 = hp1 = 0; wenv = 0; motion = 0;
        hb.tune(300 + 200 * press, 2.2f, fr); wf.tune(7000, 1.5f, fr);
        lpA = 1 - std::exp(-kTau * 6000 / fr); hpA = 1 - std::exp(-kTau * 700 / fr); wireK = std::exp(-6.9f / (.2f * sr)); wireAmt = pressure != 1 ? std::sqrt(pressure) : 1.f; // and the wires answer it
    }
    float sweep(float e, float time) {
        const float w = noise[npos++ & (kNoiseTab - 1)] * more;
        if (--brushAt <= 0) { brushAt = 32;
            const float u = time / strokeLen; float m = u < 1 ? std::pow(std::sin(3.14159265f * u), .8f) : 0.f;
            if (p.spread > .05f) { // round and round the head (a stir) up to a fanned roll: 1.6 to 30 turns a second, each a little uneven
                wob += kTau * 1.5f * std::exp2(p.spread * 4.3f) * wobRate * 32 / sr; if (wob > kTau) { wob -= kTau; wobRate = .85f + .3f * (rng.next() * .5f + .5f); }
                m = std::max(m * .5f, .35f + .45f * (.5f + .5f * std::sin(wob))) * (u < 1 ? 1.f : .8f); }
            motion = m; const float fc = 1500 * std::pow(2.667f, m) * sweepTone; nf.tune(fc, 1.1f, fr); sl.tune(std::min(5500.f, 1.5f * fc), .7f, fr);
        }
        const float g = p.noiseRes; grain *= grainK; if (rng.next() * .5f + .5f < (.03f + .12f * motion) / over) grain += rng.next() * 3; // the bristles catching on the coating
        const float y = sl.low(nf.bandpass(w * (1 - .65f * g) + grain * g)) * (.7f + .5f * motion);
        lp1 = y; hp1 += (lp1 - hp1) * hpA; // kept between 800 Hz and 5 kHz
        const float head = hb.bandpass(w) * press * (1.2f + .8f * motion);
        wenv = std::max(e, wenv * wireK); const float wires = wf.bandpass(w) * .045f * wenv * wireAmt;
        return ((lp1 - hp1) * 1.6f + head) * e + wires;
    }
    // 1.0.15 The wire brush (Eetu: "playing that sounds like a jazz drummer actually playing"). Measured on CC0 recordings of a brush stirred over a
    // snare at four speeds, of brush taps, and on a jazz drummer's brushes. The grain of a coated head is a fixed pattern in space, so a faster hand
    // plays it back faster: from slow to fast the noise opens upwards (18 dB more at 4 kHz, 12 at 1.4 kHz) and stays as it is at 500 Hz, where the
    // drum itself is heard through it. So white noise runs through two low-passes whose corners go with the brush's speed (1: once round the head in a
    // second), past a high-pass, with four of the drum's notes ringing briefly in it. Within 2 dB of the recordings in every octave at every speed.
    struct Wires { float l = 0, m = 0, h = 0, a = 1, b = 1, c = 0, g = 1, fit = 1; float run(float w) { l += (w - l) * a; m += (l - m) * b; h += (m - h) * c; return (m - h) * g * fit; } } wire, drag; // at speed 1 as loud as the other noises
    void wireSpeed(Wires& w, float speed) const {
        const float u = std::clamp(speed, .08f, 4.f), tilt = std::exp2(2 * (p.tone - .5f)), k = -kTau / fr, top = .45f * fr, high = k * std::min(3548 * tilt * tilt, top);
        w.a = 1 - std::exp(k * std::min(1151 * std::pow(u, 1.29f) * tilt, top)); w.b = 1 - std::exp(k * std::min(2137 * std::pow(u, .82f) * tilt, top)); w.c = 1 - std::exp(high); w.g = 6.9f * std::pow(u, -.33f);
        const float r = sr / 48000; w.fit = r * (std::exp(-high) - 1) / (std::exp(-high * r) - 1); // under its corner the high-pass lets more through the higher the sample rate: as loud at every rate as at 48 kHz, where this is 1
    }
    void tuneHead(int k, float q) { const float w = kTau * std::min(p.tune * kDrumHz[k], .4f * sr) / sr, r = std::exp(-w / (2 * q)); headNote[k].a1 = 2 * r * std::cos(w); headNote[k].a2 = r * r; headNote[k].in = kDrumIn[k] * 2 * (1 - r) * std::sin(w); }
    void clearWires() { wire = {}; wireLoud = std::sqrt(sr / 48000); } float wireLoud = 1; // white noise holds less in every hertz at a higher sample rate
    struct Drift { float a = 0, b = 0, at = 1; float next(float step, Rng& r) { if ((at += step) >= 1) { at -= std::floor(at); a = b; b = r.next(); } return a + (b - a) * at; } }; // a random line from point to point, -1..1

    // Stir: one brush in one hand. While it is on the head there is one sound that goes on; a note does not start a sound, it says where the brush goes
    // next: how long this stroke takes, how hard it presses, round (Spread) or straight across. A stroke starts slowly at its turning place and is
    // fastest and firmest in its middle, so a circle leans into the middle of its note. A longer note goes round again, about once a second. When no
    // note holds it the brush leaves the head, a few wires at a time, over Noise decay. Attack is how gently it lands, Body how much of the drum is in it (as measured at 50 %),
    // Noise reso how much the single wires catch, Snap how much the wrist shakes it (a roll), Decay how long a tap on the pad without a note keeps it moving.
    static constexpr int kStep = 32;
    static constexpr float kDrumHz[4] = {.9616f, 2.1265f, 4.1455f, 7.7648f}, kDrumQ[4] = {7.57f, 8.5f, 9, 2}, kDrumIn[4] = {.219f, .123f, -.116f, -.122f}; // the drum under the brush, as ratios of its own note (a snare's 199 Hz)
public:
    bool stirring() const { return on && noiseMode == NoiseStir; }
    bool onHead() const { return stirring() && touch > .3f; }
    void moveOn() { moved = true; } // the hand's next stroke: a tap that still slides on lifts off
    // The hand's next stroke. s: the layer with the pad's tune applied, as for start()
    void steer(const Sound& s, float velocity, uint64_t when) {
        p = s; fr = sr / shift; p.attack = std::max(.004f, p.attack); born = when; down = true; held = holds > 0; gate = 0; at = 0; from = place; side = -side; lean = 1 + .25f * p.vary * rng.next();
        const float v = p.vary; force = 2 * p.velTone * (std::clamp(velocity, 0.f, 1.f) - .5f); stroked = 0;
        bearsTo = p.level * p.noise * std::pow(std::max(velocity, .02f), p.velLevel * 1.6f) * std::exp2(v * .3f * rng.next()) * std::pow(pressure, .8f); drumTo = 2 * p.body * std::pow(pressure, .5f);
        off = std::max(.02f, p.decay) * sr; pace(lasts); uneven = 1 + .12f * v * rng.next();
        for (int k = 0; k < 4; ++k) tuneHead(k, kDrumQ[k]);
    }
    // Another pad of the same hand takes the brush over: it carries on from where that one is, while the old voice bows out under it
    void takeOver(const Voice& o) {
        touch = o.touch; speed = o.speed; harsh = o.harsh; bears = o.bears * (bearsTo > 0 ? 1.f : 0.f); drum = o.drum; turn = o.turn; place = from = o.place; side = -o.side; wire = o.wire; crisp = o.crisp; sway = o.sway; shiver = o.shiver; wrist = o.wrist; rng = o.rng; stirGain = o.stirGain; brushAt = o.brushAt;
        for (int k = 0; k < 4; ++k) { headNote[k].y1 = o.headNote[k].y1; headNote[k].y2 = o.headNote[k].y2; } wireSpeed(wire, speed); fade = 0; rise = 1 / (.02f * sr);
    }
private:
    void land(const Sound& s, float velocity) { // the first stroke after a rest: the brush comes down moving
        clearWires(); for (auto& m : headNote) m = {}; touch = 0; speed = .5f; bears = 0; drum = 0; turn = rng.next() * .5f + .5f; side = rng.next() < 0 ? -1.f : 1.f; place = 0; sway = shiver = tick = {}; crisp = 0; wrist = 0; stirGain = 0; rise = 0; brushAt = 0;
        steer(s, velocity, born); bears = bearsTo; drum = drumTo; harsh = force;
    }
    void pace(float seconds) { const float turns = std::max(1.f, std::ceil(seconds / 1.2f - .02f)); turnTime = std::max(.06f, seconds / turns); }
    void moveBrush() { // every kStep samples: where the hand is now
        const float dt = kStep / sr, round = std::clamp((p.spread - .02f) * 10, 0.f, 1.f);
        if (!down && touch <= 0) { on = false; return; }
        at += dt / turnTime; while (at >= 1) { at -= 1; from = place; side = -side; }
        // how fast: a circle is long and narrow, so the hand hurries along its two sides, most in the middle of the note and less at its start, and never
        // stands still; straight across it stands for a moment at either side
        const float c1 = std::cos(kTau * (at - .5f)), c2 = std::exp(1.6f * (std::cos(2 * kTau * (at - .5f)) - 1)) - .353f, go = std::pow(at, .75f), hump = 4 * go * (1 - go);
        const float circle = (1 + lean * (.12f * c1 + .42f * c2)) / turnTime, line = (.5f + .95f * hump) * .45f / turnTime;
        const float want = std::min(3.f, (line + (circle - line) * round) * haste * uneven), press = bearsTo * (1 + lean * (round * (.06f * c1 + .16f * c2) + (1 - round) * .2f * (hump - .5f)));
        speed += (want + 1.4f * p.snap - speed) * (1 - std::exp(-dt / .025f)); bears += (press - bears) * (1 - std::exp(-dt / .035f)); drum += (drumTo - drum) * (1 - std::exp(-dt / .035f)); harsh += (force - harsh) * (1 - std::exp(-dt / .035f)); stroked += dt;
        touch = down ? std::min(1.f, touch + dt / (touch > 0 && touch < 1 && fade >= 1 ? std::min(p.attack, .012f + p.attack * (1 - touch)) : p.attack)) : touch - dt / std::max(.02f, std::min(p.noiseDecay, .05f + .5f * stroked)); // a short stroke is over soon
        const float on_ = std::clamp(touch, 0.f, 1.f), held_ = on_ * on_ * (3 - 2 * on_);
        // the hand is never quite even: its pressure and its speed flicker together (measured: about 1 dB at 4 to 16 Hz, .7 dB at 16 to 64 Hz, more of it in the highs)
        const float r1 = sway.next(dt * 17, rng), r2 = shiver.next(dt * 63, rng);
        // Snap is a roll: the wrist shakes the brush in its place, 14 times a second (measured: 13 to 15, 3 to 4 dB up and down, and brighter than a stir)
        float shake = 0; if (p.snap > 0) { wrist += dt * 14 * (1 + .08f * r1); wrist -= std::floor(wrist); shake = p.snap * std::cos(kTau * wrist); }
        // how hard it is played (Vel tone; at half velocity as made): a soft stroke is dark, even and airy, a hard one sings an octave higher and scratches
        wireSpeed(wire, speed * (1 + .11f * r1 + .09f * r2 + .2f * shake) * (1 + .6f * (1 - on_)) * std::pow(pressure, -.15f) * std::exp2(1.1f * harsh));
        const float g = bears * held_ * wireLoud * (1 + .22f * r1 + .16f * (1 + 2 * std::max(0.f, harsh)) * r2 + .2f * shake); gainStep = (g - stirGain) / kStep;
        grit = p.noiseRes * std::exp2(1.6f * harsh) * tick.next(dt * 220, rng); drumNow = drum * on_;
        // where: a circle goes round its pad's place, a straight stroke from one side to the other
        turn += dt / turnTime * haste; turn -= std::floor(turn); const float s = at * at * (3 - 2 * at), x = round * std::sin(kTau * turn) + (1 - round) * (from + (side - from) * s); place += (x - place) * (1 - std::exp(-dt / .03f));
        const float a = (1 + kReach * place) * .785398f; sideL = std::cos(a) * 1.41421f; sideR = std::sin(a) * 1.41421f;
    }
    static constexpr float kReach = .07f; // how far to either side of its pad's place the brush goes
    // A brush is quiet, and a drive that leaves only a full stroke as loud as it was lifts all under it by up to 20 dB. So the brush's
    // drive leaves a stroke of its own size as loud as it was: it gets rougher, not louder, also under AGGRO.
    static float warmed(float g) { constexpr float size = .15f; return size / std::tanh(g * size); }
    bool renderStir(float* out, float* right, int n) {
        const float g = 1 + p.drive * p.drive * 14, back = warmed(g), soft = 1 - std::exp(-kTau * 5000 / fr);
        for (int i = 0; i < n;) {
            if (brushAt <= 0) { brushAt = kStep; moveBrush(); if (!on) return false; }
            const int m = std::min(n - i, brushAt); brushAt -= m;
            for (const int to = i + m; i < to; ++i) {
                float x = wire.run(rng.next()); if (grit != 0) { crisp += (x - crisp) * soft; x += (x - crisp) * grit; }
                float d = 0; for (auto& q : headNote) { const float y = wire.l * q.in + q.a1 * q.y1 - q.a2 * q.y2; q.y2 = q.y1; q.y1 = y; d += y; }
                stirGain += gainStep; x = (x + d * wire.g * drumNow) * stirGain;
                if (p.drive > 0) x = std::tanh(g * x) * back;
                if (rise > 0 || fading > 0) { fade = std::min(1.f, fade + rise) - fading; if (fade <= 0 && fading > 0) { on = false; return false; } if (fade >= 1) rise = 0; x *= fade; }
                if (right) { out[i] += x * sideL; right[i] += x * sideR; } else out[i] += x;
            }
        }
        t += n; if (gate > 0 && (gate -= n) <= 0) { gate = 0; down = held; } else if (gate == 0 && down && !held && (off -= n) <= 0) down = false; // no note holds it: a tap on the pad keeps it moving for Decay
        loud = 1; return true; // never the quietest voice, or a full house would take the brush off the head
    }
    Mode headNote[4]; Drift sway, shiver, tick; bool down = false;
    static constexpr float kMeant = .02f; // seconds: a shorter note is a step of a pattern, which only says when, so the brush plays as made
    float force = 0, harsh = 0, stroked = 0; // soft -1 .. 1 hard, as wanted and as it is; seconds since this stroke began
    float touch = 0, speed = 1, bears = 0, bearsTo = 0, drum = 0, drumTo = 0, drumNow = 0, at = 0, turnTime = .5f, turn = 0, side = 1, place = 0, from = 0, lean = 1, uneven = 1, off = 0, stirGain = 0, gainStep = 0, grit = 0, crisp = 0, wrist = 0, sideL = 1, sideR = 1, rise = 0;

    // Wires: the same brush landing on the head, a tap. Its wires come down in five to eight bunches over Attack. Each bunch sets the pad's model
    // ringing (a membrane then has a snare drum's notes, see setModes()) and adds to a splash of noise as wide as the recorded one: even from the
    // lows up to 5.5 kHz at every strength (Tone moves that corner), where a brush that slides sings higher the faster it goes. The splash stays for
    // a moment, falls over Noise decay, and the last wires whisper on. Body is the drum (a soft tap is mostly wires, see start()), Noise the wires,
    // Noise reso how rough the landing is. Measured on a jazz drummer's strokes, from the skip notes to the accents, in seven octaves and six steps
    // of time, and in the notes the snare drum rings in.
    // While its note is held the brush stays where it landed and slides on, slower, darker and quieter, until the note ends or the
    // same hand plays its next stroke. How hard it is played opens the wires by an octave and sharpens the landing, or closes and softens it.
    static constexpr float kHead = 2.09375f; // the models that the wires push: the head's notes share one stroke between them. So a tap is about as loud as another sound of the same settings
    void setWires(float vel) {
        force = 2 * p.velTone * (vel - .5f); slide = slideTo = 0; moved = false; drag = {};
        clearWires(); auto u = [&] { return rng.next() * .5f + .5f; }; const float over = std::max(.002f, p.attack) * (1.075f - .7f * (vel - .5f)); auto fall = [&](float seconds) { return std::exp(-1 / (seconds * sr)); };
        nLand = landing = 5 + (int)(u() * 3.99f); float sum = 0;
        for (int i = 0; i < nLand; ++i) { landAt[i] = (int)(over * sr * (.4f + (i + .5f * u()) / nLand)); landAmp[i] = .5f + .5f * u(); sum += landAmp[i]; }
        if (fades) { sum = 0; for (int i = 0; i < nLand; ++i) { const float up = (i + 1.f) / nLand; landAmp[i] *= up * up * up; sum += landAmp[i]; } } // its Attack was turned up by hand: the wires come down harder and harder
        for (int i = 0; i < nLand; ++i) landAmp[i] /= sum;
        contact = tip = whisper = 0; tipK = fall(.0016f); dragK = fall(std::max(.01f, p.noiseDecay) / 6.9f); whisperK = fall(std::max(.04f, 4 * p.noiseDecay) / 6.9f);
        dragAt = (int)(sr * (1.2f * over + std::min(.01f, .12f * p.noiseDecay))); // the splash falls from here
        wire.c = 1 - std::exp(-kTau * 95 / fr); wire.g = .55f; brushAt = 0; sway = {}; nf.clear(); nf.tune(.7f * p.tune, .7f, fr);
    }
    float landWires() { float a = 0; for (; landing > 0 && t >= (uint64_t)landAt[nLand - landing]; --landing) a += landAmp[nLand - landing]; contact += a; tip += a * (1 + 2 * p.noiseRes) * (1 + .8f * force); return a; } // the push of the wires that land now
    float tapWires() {
        if (--brushAt <= 0) { brushAt = kStep; const float r = sway.next(kStep / sr * 40, rng); flick = wireLoud * (1 + .25f * r); wire.a = wire.b = 1 - std::exp(-kTau / fr * std::min(5500 * std::exp2(2 * (p.tone - .5f) + force) * (1 + .1f * r), .45f * fr));
            const float since = ((float)t - dragAt) / sr; const bool lies = !moved && since > 0 && (held || gate > 0) && model != Bar && model != Block; /* a rim or a bell is no place to slide on */
            if (lies || slide > 1e-5f) { wireSpeed(drag, (.4f + .9f * std::exp(-since / .8f)) * (1 + .15f * r) * std::exp2(1.1f * force)); const float in = std::clamp((since - .08f) / .1f, 0.f, 1.f); slideTo = lies ? kSlide * std::exp(-since / 1.3f) * in * in * (3 - 2 * in) : 0; slideK = 1 - std::exp(-1 / ((lies ? .01f : .025f) * sr)); } }
        float x = wire.run(rng.next()) * (contact + whisper + tip) * flick; tip *= tipK; whisper = std::max(.17f * contact, whisper * whisperK);
        if (slideTo > 0 || slide > 1e-5f) { slide += (slideTo - slide) * slideK; x += drag.run(rng.next()) * slide * flick; }
        if ((int64_t)t > dragAt) contact *= dragK; return x;
    }
    int nLand = 0, landing = 0, landAt[9] = {}, dragAt = 0; float landAmp[9] = {}, contact = 0, tip = 0, whisper = 0, tipK = 0, dragK = 1, whisperK = 1, flick = 1;
    static constexpr float kSlide = .12f; float slide = 0, slideTo = 0, slideK = 0; bool moved = false; // how loud the brush slides, how loud it should, and whether its hand has moved on

    // 1.0.11 Beads (Eetu's brief): a shaker played as the beads in it. A shake throws 6 to 8 of them at the wall 1 to 3 ms
    // apart (Attack spreads them out; a soft shake is looser), each a flick of noise gone in about a millisecond, and each
    // sets off a sand of smaller ones that thins out over Noise decay. A hard shake (down) bunches its beads at the front, a
    // soft one (up) swells to its middle. Tone is the band: with Vel tone, a shake down at 90-110 sits higher than one up.
    void setBeads(float vel) {
        nBeads = 6 + std::min(2, (int)((rng.next() * .5f + .5f) * 3)); nextBead = 0; bead = 0; sand = 0;
        const float gap = std::clamp((fades ? p.begins : p.attack) / .01f, .4f, 4.5f); float at = 0;
        for (int i = 0; i < nBeads; ++i) {
            const float u = (float)i / (nBeads - 1), front = std::exp(-2.5f * u), swell = std::sin(3.14159265f * (.15f + .7f * u));
            beadAt[i] = (int)(at * sr); beadAmp[i] = (swell + (front - swell) * vel) * (.55f + .45f * (rng.next() * .5f + .5f));
            at += (.001f + .002f * (rng.next() * .5f + .5f)) * gap;
        }
        beadK = std::exp(-1 / (.0003f * sr)); grainP = 600 / sr;
    }
    int nBeads = 0, nextBead = 0, beadAt[8] = {}; float beadAmp[8] = {}, bead = 0, sand = 0, beadK = 0, grainP = 0;

    // 1.0.11 Block (Eetu's brief: cowbells and wood blocks with 3-4 inharmonic partials): four modes struck with a stick.
    // Material goes from wood (two close modes at the note that beat, then 1.63 and 2.3 times, 17 dB under and losing their
    // ring fast, as measured on a CC0 wood block) to metal (a cowbell: 800, 1150 and 1450 Hz in the brief, so 1, 1.44 and 1.81
    // times, and 2.6, ringing on together). Position: how loud the upper partials are, from the middle out to the edge.
    static constexpr float kWood[4] = {1, 1.07f, 1.63f, 2.3f}, kWoodAmp[4] = {1, .8f, .3f, .45f};
    static constexpr float kBell4[4] = {1, 1.4375f, 1.8125f, 2.6f}, kBellAmp[4] = {1, .6f, .45f, .2f};
    void setBlock() {
        const float m = std::clamp(p.chr, 0.f, 1.f), pos = std::exp2(2 * (p.spread - .5f)), damping = .3f + .6f * (1 - m);
        nModes = 0; float total = 0;
        for (int k = 0; k < 4; ++k) {
            const float ratio = kWood[k] + (kBell4[k] - kWood[k]) * m;
            const float hz = p.tune * ratio * std::exp2(p.pitch / 12); if (k > 0 && beyond(hz)) break;
            const float amp = (kWoodAmp[k] + (kBellAmp[k] - kWoodAmp[k]) * m) * (k ? pos : 1.f) * std::exp(-(ratio - 1) * (1 - hard) * .9f);
            total += amp; if (k > 0 && tooHigh(hz)) continue;
            Mode& md = mode[nModes++]; md.ratio = ratio; md.r = std::exp(-6.9f / (std::max(.004f, p.decay * std::pow(ratio, -damping)) * sr)); md.in = amp;
        }
        for (int k = 0; k < nModes; ++k) mode[k].in *= .95f / std::max(total, .5f);
        moveModes();
        for (int k = 0; k < nModes; ++k) mode[k].in *= std::sin(mode[k].w);
    }
    // 1.0.13 Hand (Eetu on the hand drums: "that feel of five finger/palm/backhand differing touches is not there, too robotic"): a drum
    // played with bare hands. A stick touches once, for .3 ms; a hand is soft and lands in parts. Measured on CC0 recordings of congas,
    // bongos, a darbuka and frame drums: a stroke takes 3 to 10 ms to reach its height; an open tone then rings nearly in one note, its
    // overtones 15 to 25 dB under it (6 to 9 at the rim) with a low breath of air from the shell; the skin's rustle starts 20 to 30 dB
    // under the note and lingers; and two strokes of one strength differ by up to 9 dB above 2 kHz and 5 to 15 dB in their overtones.
    // So up to five fingers, each a soft push with a length, a strength and a place of its own, feed the modes of one head.
    //   Tone, Snap: the flesh, from a palm (8 ms) over flat fingers (3 ms) to fingertips and a slap (.4 ms). Snap also brings the skin's rustle.
    //   Spread:     where the hand lands, from the middle (one deep note) to the rim (bright).
    //   Attack:     how far apart the fingers land. 0: one finger; 1 to 4 ms: four fingers together; over 15 ms: the fingers rolled off one by one.
    //   Char:       the shell, from deep and open (a breath of air at 80 to 140 Hz: conga, djembe, darbuka) to small and closed; past the
    //               middle the skin is loaded with paste and its overtones come into tune (tabla, mridangam).
    //   Vary:       how much one stroke differs from the next, and the left hand (a little softer, darker and nearer the middle) from the right.
    static constexpr int kFingers = 5, kRim = 7; // modes: the note, seven that a stroke near the rim wakes, two of the middle, the head's lowest under the note, the shell's air
    static constexpr float kSkin[kRim] = {1.5f, 1.95f, 2.4f, 2.85f, 3.35f, 4.05f, 4.9f};
    void setHand(float vel) {
        const float live = std::min(1.f, 2 * p.vary), other = left ? live : 0.f, load = std::clamp(2 * p.chr - 1, 0.f, 1.f), deep = std::clamp(1 - 2 * p.chr, 0.f, 1.f);
        auto u = [&] { return rng.next() * .5f + .5f; };
        const float at = std::clamp(p.spread + live * .08f * rng.next() - .06f * other, 0.f, 1.f), rest = u(); // where the hand lands
        p.tune *= std::exp2((.18f * live * rng.next() * at - .1f * other) / 12);
        const float ringing = p.decay * (1 - .4f * live * rest * rest * rest); // now and then the hand stays a moment longer
        const float flesh = .012f * std::exp(-3.9f * hard) * std::exp2(live * .3f * rng.next() + .2f * other); // how long the skin gives, in seconds
        // the head
        nModes = 0; float amp[kModes];
        auto add = [&](float ratio, float a, float ring) {
            if (p.tune * ratio > .42f * sr / std::max(over, 1.f) || nModes >= kModes) return;
            Mode& m = mode[nModes]; m.ratio = ratio; m.r = std::exp(-6.9f / (std::max(.004f, ring) * sr));
            amp[nModes] = a * std::exp2(live * (nModes == 0 ? .1f : ratio > 1 ? .8f : .4f) * rng.next()); ++nModes;
        };
        add(1, 1 - .75f * load * at, ringing);
        for (int k = 0; k < kRim; ++k) { const float ratio = kSkin[k] + (k + 2 - kSkin[k]) * load; add(ratio, (.1f + 1.65f * at * at) * std::exp(-.12f * k) * (1 + .5f * load), ringing * std::pow(ratio, -.6f + .2f * load)); }
        const float mid = (1 - at) * (1 - at), low = std::clamp((at - .12f) / .3f, 0.f, 1.f);
        add(2.3f + .7f * load, .32f * mid, ringing * .5f); add(3.6f + 1.4f * load, .2f * mid, ringing * .35f);
        add(.64f, .26f * low * (1 - load), ringing * .6f);
        add(85 * std::pow(p.tune / 200, .35f) / p.tune, .5f * low * deep * (1 - .5f * at), std::min(.22f, .4f * p.decay + .05f));
        moveModes();
        // the fingers
        const bool one = p.attack < .0004f || (fades && p.attack > kFlick), rolled = !one && p.attack > .015f; nFingers = one ? 1 : rolled ? 5 : vel < .3f ? 2 : vel < .6f ? 3 : 4;
        const float apart = p.attack * (.6f + .8f * u()) * (1 + .4f * (1 - vel)); landed = 0;
        for (int c = 0; c < nFingers; ++c) {
            Finger& f = finger[c]; f.last = 0; const float len = flesh * std::exp2(live * .5f * rng.next()), place = std::clamp(at + live * .1f * rng.next(), 0.f, 1.f);
            f.at = nFingers > 1 ? apart * std::max(0.f, c + (c ? .35f * live * rng.next() : 0.f)) / (nFingers - 1) : 0.f; f.rate = 1 / std::max(len, 2 / sr);
            f.amp = (.65f + .35f * u()) * (rolled ? .7f + .3f * c / (nFingers - 1) : 1.f); landed = std::max(landed, f.at + len);
            for (int k = 0; k < nModes; ++k) f.in[k] = amp[k] * (k > 0 && k <= kRim ? .4f + .6f * place / std::max(at, .05f) : 1.f) * f.amp * std::cos(.5f * mode[k].w) * f.rate / sr; // a push of area 1 rings like an impulse, less what it is too long for; it is fed as its change from sample to sample (see runHand)
        }
        // level: what the strokes add up to at the note and above it (where the note starts, if it falls), so the hand's timing changes the
        // sound and hardly the level; a tenth of it counts each finger for itself, or fingers that cancel the note would raise all the rest
        float total = 0; const float start = p.tune * std::exp2(p.pitch * std::exp(-.5f * landed / std::max(p.pitchTime, .001f)) / 12);
        for (int k = 0; k < nModes; ++k) {
            float re = 0, im = 0, each = 0; for (int c = 0; c < nFingers; ++c) { const Finger& f = finger[c]; const float hz = start * mode[k].ratio, ph = kTau * hz * f.at, co = std::cos(ph), si = std::sin(ph); float a, b; push(hz / f.rate, a, b); re += (a * co - b * si) * amp[k] * f.amp; im += (a * si + b * co) * amp[k] * f.amp; each += (a * a + b * b) * amp[k] * amp[k] * f.amp * f.amp; }
            heard[k] = .9f * (re * re + im * im) + .1f * each; total += std::sqrt(heard[k]) * (k ? .6f : 1.f);
        }
        const float scale = .95f / std::max(total, .02f) * std::exp2(live * .25f * rng.next() - .12f * other); for (int c = 0; c < nFingers; ++c) for (int k = 0; k < nModes; ++k) finger[c].in[k] *= scale;
        for (int k = 0; k < nModes; ++k) heard[k] *= scale * scale;
        // the skin's rustle under the fingers, and what lingers of it
        cf.tune(700 * std::exp2(2.7f * hard + .4f * live * rng.next()), .5f, fr); cenv = 0; linger = 0; rustle = 3 * p.snap * (.6f + p.snap) * std::exp2(live * .7f * rng.next() - .4f * other);
        if (character < 0) { // towards the note (see clearModes): what the rustle gave up
            const float less = std::min(1.f, -character), was = p.snap / (1 - .7f * less), full = 3 * was * (.6f + was), hz = 700 * std::exp2(2.7f * hard); float push = 0;
            for (int c = 0; c < nFingers; ++c) { const Finger& f = finger[c]; push += f.amp * f.amp * (.257f / f.rate + .51f * (.0008f + .25f * flesh)); }
            spare += 4 * std::max(0.f, full * full - rustle * rustle) * push * over * sr * kTau * hz / sr / 3 * keen(hz);
        }
        rustle *= more;
        fastK = std::exp(-1 / ((.0008f + .25f * flesh) * sr)); slowK = std::exp(-6.9f / ((.06f + .45f * p.decay) * sr));
    }
    // One push: slow in and quick out (the flesh gives, then leaves), so a stroke swells and still ends bright. shape: its force at u of
    // its length, 1 on average; push: how much of a wave with x periods in that length it still moves (its spectrum, from a table).
    static float shape(float u) { return 2 * u * (1 - std::cos(kTau * u * u)); }
    static void push(float x, float& re, float& im) {
        static constexpr int kN = 97; static constexpr float kStep = 8; // up to 12 periods, an eighth apart (static: Microsoft's compiler wants plain ones captured below)
        static const std::vector<float> t = [] { std::vector<float> v(2 * kN); double area = 0; for (int i = 0; i < 512; ++i) area += shape((i + .5f) / 512);
            for (int k = 0; k < kN; ++k) for (int i = 0; i < 512; ++i) { const double u = (i + .5) / 512, a = 6.283185307179586 * u * k / kStep; v[2 * k] += (float)(shape((float)u) * std::cos(a) / area); v[2 * k + 1] += (float)(shape((float)u) * std::sin(a) / area); }
            return v; }();
        const float q = std::min(x * kStep, kN - 1.001f); const int i = (int)q; const float f = q - i; re = t[2 * i] + (t[2 * i + 2] - t[2 * i]) * f; im = t[2 * i + 1] + (t[2 * i + 3] - t[2 * i + 1]) * f;
    }
    float runHand(float time) {
        float force[kModes] = {}, touch = 0;
        if (time < landed + .001f) for (int c = 0; c < nFingers; ++c) {
            Finger& f = finger[c]; const float u = (time - f.at) * f.rate, v = u > 0 && u < 1 ? shape(u) : 0.f, dv = v - f.last; if (dv == 0) continue;
            f.last = v; through = std::max(through, std::min(1.f, 2 * v)); touch = std::max(touch, v * .35f * f.amp); for (int k = 0; k < nModes; ++k) force[k] += dv * f.in[k]; // the change, so the push itself (the skin pressed down, no sound) does not show
        }
        float sum = 0; for (int k = 0; k < nModes; ++k) sum += runMode(mode[k], force[k]);
        if (rustle > 0) {
            if (growing) { cenv *= rub; linger *= rub; } else { cenv = std::max(touch, cenv * fastK); linger = std::max(.1f * touch, linger * slowK); }
            const float e = cenv + linger; if (e > 1e-4f) sum += cf.bandpass(rng.next()) * e * rustle;
        }
        return sum;
    }
    struct Finger { float at = 0, rate = 1, amp = 1, last = 0, in[kModes] = {}; };
    Finger finger[kFingers]; int nFingers = 0; float landed = 0, linger = 0, rustle = 0, fastK = 0, slowK = 0;
    const float* noise = nullptr; uint32_t npos = 0; bool stroke = false;
    float wireAmt = 1, press = 1, strokeLen = .2f, sweepTone = 1, lp1 = 0, hp1 = 0, lpA = 1, hpA = 0, wenv = 0, wireK = 1, motion = 0; Svf sl, hb, wf;
    static constexpr int kString = 4096; // lowest string 11 Hz at 44.1 kHz, 47 Hz at 192 kHz
    Sound p; int model = 0, noiseMode = 0, nModes = 0, retune = 0, w = 0; uint64_t t = 0;
    float sr = 44100, fr = 44100, gain = 1, hard = .5f, env = 1, nenv = 1, cenv = 1, bend = 1, fade = 1, fading = 0, peak = 0, hp = 0, lp = 0, len = 100, z = 0, dull = 1; int quiet = 0;
    float ph[2] = {}, mph[6] = {};
    Mode mode[kModes]; Svf nf, cf, lid, bp[2]; Rng rng; std::unique_ptr<float[]> buf; CymbalBank cym; BronzeBank bronze;
};

} // namespace nb
