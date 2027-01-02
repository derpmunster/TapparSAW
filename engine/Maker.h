// Makes useful sounds without knowing the synth: new ones bred from the factory presets, variations, sounds built around a
// recording, and a finishing touch for any sound. Everything made here is played off-line first, measured, levelled and, where
// it is sharp or muddy, put right with the equalizer. None of this runs on the audio thread.
#pragma once
#include "Instrument.h"

namespace engine {

enum Kind5 { KBass, KSynth, KLead, KPad, KPluck, KFx, KVoice, KKeys, kNumKinds }; // in the order of the preset categories

// ---------- listening ----------
constexpr int kOctaves9 = 9; // up to 90, 180, 360, 720, 1440, 2880, 5760, 11520 Hz, and above
struct Heard {
    float loud = -99, peak = 0;      // the loudest half second as the ear weighs it, in dB; the highest sample
    float octave[kOctaves9] = {};    // dB in each octave against the whole
    float top[kOctaves9] = {};       // where in that octave most of it is, in Hz
    float side = -60, lowSide = -60; // the stereo difference against the middle, in dB: everywhere, and under 150 Hz
};
// Loudness every kind is brought to, and how much of each octave a sound of that kind can have before it is hard to mix.
inline constexpr float kLoudness[kNumKinds] = {-15.5f, -16.5f, -14.5f, -17.f, -16.5f, -16.5f, -16.5f, -16.5f};
inline constexpr float kCeiling[kNumKinds][kOctaves9] = {
    {0, -4, -5, -9, -13, -18, -24.5f, -33, -46}, {-22, -12, -3, -3, -4, -7, -11.5f, -17.5f, -26}, {-26, -18, -3, -3, -4, -6.5f, -10.5f, -15.5f, -24}, {-28, -13, -3, -3, -4, -9, -14, -21, -31}, {-26, -17, -2.5f, -3, -4, -7, -11.5f, -17.5f, -26}, {-22, -12, -4, -3, -3, -5, -8, -12, -18}, {-28, -13, -3, -3, -4, -8, -12, -19, -29}, {-20, -11, -3, -3, -4, -7, -11.5f, -17.5f, -26}}; // FX may be brighter, voices keep a singer's ring near 3 kHz, keys reach a little lower than synths. A bare super saw has -14, -17.5 and -26 in the top three

// What is slower than we listen goes through once meanwhile, and is as slow as before afterwards (1.17): a riser is as loud as its top, a filter that opens over eight bars as loud as when it is open, and a
// slow pad as loud as when it is there. Polish listened to the beginning only, and made a riser 3 to 9 dB too loud.
struct Quicker {
    Synth& s; int n = 0, which[9]; float was[9];
    Quicker(Synth& s, int sync, float ms) : s(s) { // no wave longer than that, and no attack
        auto put = [&](int p, float v) { was[n] = s.get(p); which[n++] = p; s.set(p, toNorm(p, v)); }; auto now = [&](int p) { return toReal(p, s.get(p)); };
        const int lfo[3][2] = {{LSync, LRate}, {L2Sync, L2Rate}, {L3Sync, L3Rate}}; const float hz = 124 / (60 * (float)kSyncBeats[sync]);
        for (auto& l : lfo) if (const int k = (int)now(l[0])) { if (kSyncBeats[k] > kSyncBeats[sync]) put(l[0], (float)sync); } else if (now(l[1]) < hz) put(l[1], hz);
        for (int p : {AAtt, FAtt}) if (now(p) > ms) put(p, ms); if (s.get(LFade) > 0) put(LFade, 0);
    }
    ~Quicker() { while (n) { --n; s.set(which[n], was[n]); } }
    Quicker(const Quicker&) = delete; Quicker& operator=(const Quicker&) = delete;
};

inline Heard listen(Instrument& ins, int kind) { // plays what is usually played with that kind of sound
    const Quicker quick(ins.synth, kind == KLead ? 4 : 3, kind == KLead ? 500.f : 1200.f); // a bar, or half of one for each of a lead's two notes
    Synth& s = ins.synth; s.setMulticore(false); s.setSampleRate(48000); s.setTempo(124); const bool seq = s.get(SeqOn) > .5f, one = kind == KBass || kind == KLead || kind == KFx;
    const double hold = seq ? 2.2 : kind == KFx ? 4.0 : std::clamp(.9 + 1.5e-3 * toReal(AAtt, s.get(AAtt)), quick.n ? 2.1 : .9, 2.6); const size_t n = (size_t)(hold * 48000) / 256 * 256; std::vector<float> L(n), R(n); Heard h;
    VoiceInput v; v.velocity = .78f; int held[3], notes = 0; for (int k : {0, 3, 7}) { if (k && one) break; v.pitchCents = 100.f * ((kind == KBass ? 36 : 60) + k); v.gainL = v.gainR = one ? .7f : .45f; held[notes++] = s.noteOn(v); }
    for (size_t p = 0; p < n; p += 256) { if (kind == KLead && p == n / 2 / 256 * 256) { s.noteOff(held[0]); v.pitchCents = 7200; held[0] = s.noteOn(v); } s.render(&L[p], &R[p], 256); } // a lead also has to behave high up
    const size_t win = std::min<size_t>(24000, n); std::vector<double> w(n); double e = 0, best = 0, mm = 0, ss = 0, lm = 0, ls = 0, zm = 0, zs = 0;
    for (auto* b : {&L, &R}) { double q = 0, z = 0; for (size_t i = 0; i < n; ++i) { const double x = (*b)[i]; h.peak = std::max(h.peak, std::fabs((*b)[i])); q += (x - q) * .0095; const double y = x - q; z += (y - z) * .18; const double u = y + .6 * (y - z); w[i] += u * u; } }
    for (size_t i = 0; i < n; ++i) { e += w[i]; if (i >= win) e -= w[i - win]; best = std::max(best, e); const double m = .5 * (L[i] + R[i]), d = .5 * (L[i] - R[i]); mm += m * m; ss += d * d; zm += (m - zm) * .0194; zs += (d - zs) * .0194; lm += zm * zm; ls += zs * zs; }
    h.loud = (float)(10 * std::log10(best / (2 * win) + 1e-12)); h.side = (float)(10 * std::log10((ss + 1e-9) / (mm + 1e-9))); h.lowSide = (float)(10 * std::log10((ls + 1e-9) / (lm + 1e-9)));
    constexpr size_t N = 4096; std::vector<std::complex<double>> f(N); std::vector<double> power(N / 2, 0.); // left and right at once: their spectra fold apart
    for (size_t t = 0; t + N <= n; t += N) { for (size_t i = 0; i < N; ++i) { const double a = .5 - .5 * std::cos(6.283185307179586 * i / N); f[i] = {L[t + i] * a, R[t + i] * a}; } fft(f, false); for (size_t k = 1; k < N / 2; ++k) power[k] += std::norm(f[k]) + std::norm(f[N - k]); }
    double all = 1e-12; for (double p : power) all += p;
    for (int o = 0; o < kOctaves9; ++o) { const double lo = o ? 90 * std::exp2(o - 1.) : 20, hi = o < kOctaves9 - 1 ? 90 * std::exp2((double)o) : 20000; double sum = 1e-12, most = 0, third[3] = {};
        for (size_t k = std::max<size_t>(1, (size_t)(lo * N / 48000)); k < N / 2 && k * 48000. / N < hi; ++k) { sum += power[k]; third[std::min(2, (int)(3 * std::log2(std::max(1., k * 48000. / N / lo)) / std::log2(hi / lo)))] += power[k]; }
        int at = 0; for (int q = 0; q < 3; ++q) if (third[q] > most) most = third[q], at = q; h.octave[o] = (float)(10 * std::log10(sum / all)); h.top[o] = (float)(lo * std::pow(hi / lo, (at + .5) / 3)); }
    return h;
}

// ---------- finishing ----------
inline void put(Instrument& i, int p, float real) { i.synth.set(p, toNorm(p, real)); }
inline float real(Instrument& i, int p) { return toReal(p, i.synth.get(p)); }
inline float excess(const Heard& h, int kind, int octave) { return h.octave[octave] - kCeiling[kind][octave]; }

// How far a sound is from ready: too much of something, too quiet or too loud to level, hollow in mono.
inline float trouble(Instrument& i, const Heard& h, int kind) {
    float t = 0; for (int o = 0; o < kOctaves9; ++o) t += std::max(0.f, excess(h, kind, o)); const float lift = kLoudness[kind] - h.loud, volume = real(i, Volume) + lift;
    if (!std::isfinite(h.loud) || h.loud < -70) return 999; if (volume > 12) t += 2 * (volume - 12); t += 3 * std::max(0.f, h.side + 1); t += 12 * std::max(0.f, h.peak * std::exp2(lift / 6.02f) - 1.1f); return t;
}
// The peak of the loudest thing people play with it, five keys struck hard, in dB over the point where the output is held back (1.17). Over 3.6 that gets rough, so the factory presets stay under it.
inline float hardChord(Instrument& i, int kind) {
    const Quicker quick(i.synth, 5, 400); Synth& s = i.synth; const bool stack = real(i, O1Stack) + real(i, O2Stack) + real(i, O3Stack) > .5f; const float was = s.get(Volume); put(i, Volume, real(i, Volume) - 20); const float down = was - s.get(Volume); // quiet enough to pass untouched
    std::vector<int> keys = kind == KBass ? std::vector<int>{36} : real(i, VMode) > .5f ? std::vector<int>{60} : stack || kind == KLead ? std::vector<int>{57, 69} : std::vector<int>{45, 57, 60, 64, 69}; std::vector<int> on; float L[256], R[256], peak = 1e-6f;
    s.setMulticore(false); s.setSampleRate(48000); for (int k : keys) { VoiceInput v; v.pitchCents = 100.f * k; v.velocity = .8f; v.gainL = v.gainR = .566f; on.push_back(s.noteOn(v)); }
    const int blocks = s.get(SeqOn) > .5f ? 1500 : 160; // .85 s, and with a pattern 8 s: its echoes pile up
    for (int b = 0; b < blocks; ++b) { s.render(L, R, 256); for (int k = 0; k < 256; ++k) peak = std::max(peak, std::max(std::fabs(L[k]), std::fabs(R[k]))); } for (int v : on) s.noteOff(v);
    s.set(Volume, was); return 20 * std::log10(peak) + down * (kParams[Volume].hi - kParams[Volume].lo);
}
// Takes off sharp edges and mud with the equalizer, keeps the lows in the middle, and brings the loudness to where every other sound of its kind is.
inline Heard polish(Instrument& i, int kind, bool equalizer = true) {
    Heard h = listen(i, kind);
    if (equalizer) {
        for (int p = EOn; p <= EHiCut; ++p) i.synth.set(p, defaultNorm(p)); h = listen(i, kind);
        if (kind != KBass && std::max(excess(h, kind, 0), excess(h, kind, 1)) > 0) put(i, ELoCut, kind == KLead ? 150.f : kind == KPad ? 130.f : 110.f);
        auto worst = [&](int from, int to) { int at = from; for (int o = from; o <= to; ++o) if (excess(h, kind, o) > excess(h, kind, at)) at = o; return at; };
        for (int round = 0; round < 2; ++round) {
            const int body = worst(2, 4), edge = worst(5, 6), air = worst(7, 8); const float x = excess(h, kind, body), y = excess(h, kind, edge), z = excess(h, kind, air); bool any = false;
            auto cut = [&](int f, int g, float hz, float by, float most) { if (by < .7f) return; const float was = real(i, g); if (was == 0) put(i, f, hz); put(i, g, std::max(-most, was - .7f * by)); any = true; };
            cut(E1F, E1G, h.top[body], x, 5); cut(E2F, E2G, h.top[edge], y, 7); cut(EHiF, EHiG, air == 7 ? 6000.f : 10000.f, z, 9); if (!any) break; h = listen(i, kind);
        }
    }
    if (h.lowSide > -9) put(i, BassMono, 1);
    for (int round = 0; round < 3; ++round) { h = listen(i, kind); { float sum = std::pow(10.f, h.loud / 10), lo = h.loud, hi = h.loud; int n = 1; // slow free-running movement makes one take louder than the next: listen until two agree, four at most
            while (n < 2 || (n < 4 && hi - lo > 1)) { const Heard again = listen(i, kind); sum += std::pow(10.f, again.loud / 10); lo = std::min(lo, again.loud); hi = std::max(hi, again.loud); h.peak = std::max(h.peak, again.peak); ++n; } h.loud = 10 * std::log10(sum / n); } float d = kLoudness[kind] - h.loud; const float room = 20 * std::log10(1.1f / std::max(h.peak, 1e-3f)); if (d > room) d = room; if (!std::isfinite(d) || std::fabs(d) < .25f) break; put(i, Volume, std::clamp(real(i, Volume) + d, -30.f, 12.f)); }
    const bool line = i.synth.get(SeqOn) > .5f; // the loudest moment of eight seconds is another one each time, by a dB or so
    if (const float over = hardChord(i, kind) - (line ? 2.8f : 3.6f); over > 0) put(i, Volume, real(i, Volume) - std::min(over, line ? 6.f : 4.f));
    return h;
}

// ---------- new sounds ----------
enum Part { POsc, PFilter, PAmp, PMove, PFx, PPattern, PMorph, PNone };
inline Part partOf(int p) {
    if (p <= O2Level || p == SubLevel || p == NoiseLevel || p == NoiseHit || p == NoiseKind || p == Drift || (p >= O1Voices && p <= UFollow) || (p >= O3Wave && p <= O3Pan) || (p >= O1Inv && p <= O3Inv) || p == LowEnd || p == LowNote || (p >= CrossMode && p <= CrossEnv) || (p >= O1Table && p <= O3Step)) return POsc; // the low end goes with the waves: they decide its octave
    if ((p >= FType && p <= FRel) || p == PEnv || p == VelFilter || p == FDriveType || p == FAttC || p == FDecC || p == HpReso || p == FFeed) return PFilter;
    if ((p >= AAtt && p <= ARel) || p == Glide || p == VMode || p == AAttC || p == ADecC) return PAmp;
    if ((p >= LWave && p <= LPwm) || p == LSync || p == LFade || (p >= FLfo && p <= L3Amt2)) return PMove;
    if ((p >= DistType && p <= RvMix) || (p >= CPush && p <= C3Gain) || (p >= DistTone && p <= RvAir) || p == PhPan || p == BassMono || p == DistFollow || (p >= EOn && p <= EHiCut)) return PFx;
    if ((p >= SeqOn && p <= SeqSwing) || p == SeqKeys || p == SeqFit || p == SeqFill || (p >= SeqMode && p <= ArpHold) || p == ArpRotate) return PPattern;
    if ((p >= MMode && p <= MSmooth) || (p >= MBody && p <= MGrain)) return PMorph;
    return PNone; // loudness, bend range and the shape knobs
}
struct Dice { Rng r; explicit Dice(uint32_t seed) { r.s = seed * 2654435761u | 1; for (int i = 0; i < 8; ++i) r.bi(); } float bi() { return r.bi(); } float one() { return .5f + .4999f * r.bi(); } int pick(int n) { return (int)(one() * n); } bool chance(float p) { return one() < p; } };

// Small random steps on everything that only changes degree, never kind. `size` 1 is a clear relative of the sound, not a stranger.
inline void nudge(Instrument& i, Dice& d, float size) {
    auto by = [&](int p, float most, float lo = 0, float hi = 1) { const float v = i.synth.get(p); i.synth.set(p, std::clamp(v + most * size * d.bi(), std::min(lo, v), std::max(hi, v))); };
    by(Cutoff, .06f, .3f); by(Reso, .08f, 0, .6f); by(FDrive, .1f); by(FEnv, .06f, .3f, .85f); by(FDec, .05f); by(FSus, .12f); by(VelFilter, .1f, 0, .7f); by(ADec, .05f); if (real(i, ASus) > .05f) by(ASus, .1f); by(ARel, .04f, 0, .75f); if (real(i, AAtt) > 8) by(AAtt, .04f);
    for (auto& o : kOsc) { if (i.synth.get(o.level) <= 0) continue; by(o.detune, .1f, .03f, .62f); by(o.mix, .12f); by(o.width, .15f); by(o.level, .1f, .12f); if (o.pw >= 0) by(o.pw, .08f, .1f, .9f); if (real(i, o.sep) > 0) by(o.sep, .2f); }
    if (real(i, SubLevel) > 0) by(SubLevel, .12f); if (real(i, LowEnd) > 0) by(LowEnd, .08f, .2f, .8f); by(Drift, .1f, 0, .5f);
    for (int m : {DistMix, PhMix, ChMix, DlMix, RvMix}) if (i.synth.get(m) > 0) by(m, .1f, .05f, .7f); by(DistDrive, .12f); by(PhRate, .08f); by(ChRate, .05f); by(ChDepth, .12f); by(DlFeed, .1f, 0, .7f); by(RvSize, .12f); by(RvDecay, .07f); by(RvDamp, .12f);
    if (i.synth.get(LFilter) > 0) by(LFilter, .08f); if (!real(i, LSync)) by(LRate, .06f); if (real(i, MMode) > 0) { by(MAmount, .12f, .25f); by(MGrain, .15f); by(MSpeed, .08f); }
}
inline const char* const kCharacters[] = {"Any", "Warm", "Bright", "Dark", "Soft", "Punchy", "Dirty", "Huge", "Moving", "Organic"};
constexpr int kNumCharacters = 10; enum { CAny, CWarm, CBright, CDark, CSoft, CPunchy, CDirty, CHuge, CMoving, COrganic };

// Two words, so a new sound can be found again after it is saved.
inline void christen(Instrument& i, Dice& d) {
    static const char* a[] = {"Velvet", "Rusty", "Silver", "Frozen", "Amber", "Quiet", "Electric", "Broken", "Golden", "Northern", "Paper", "Hollow", "Crystal", "Midnight", "Solar", "Copper", "Misty", "Neon", "Distant", "Iron", "Coral", "Slow", "Wild", "Polar", "Dusty", "Bright", "Secret", "Marble", "Autumn", "Liquid"};
    static const char* b[] = {"Harbor", "Engine", "Signal", "Garden", "Mirror", "Circuit", "River", "Lantern", "Tower", "Orbit", "Forest", "Parade", "Window", "Current", "Comet", "Factory", "Island", "Letter", "Meadow", "Rapids", "Arcade", "Canyon", "Station", "Feather", "Voltage", "Horizon", "Carousel", "Machine", "Tide", "Beacon"};
    std::snprintf(i.name, sizeof i.name, "%s %s", a[d.pick(30)], b[d.pick(30)]);
}
inline void character(Instrument& i, int c, Dice& d) {
    auto set = [&](int p, float v) { put(i, p, std::clamp(v + .12f * d.bi(), -1.f, 1.f)); };
    switch (c) {
        case CWarm: set(XTone, -.35f); set(XGrit, .18f); set(XWeight, .2f); break; case CBright: set(XTone, .4f); break; case CDark: set(XTone, -.75f); set(XSpace, .15f); break;
        case CSoft: set(XAttack, -.5f); set(XTone, -.25f); set(XGrit, -.5f); break; case CPunchy: set(XAttack, .7f); set(XLength, -.2f); break; case CDirty: set(XGrit, .65f); break;
        case CHuge: set(XWidth, .65f); set(XWeight, .25f); set(XSpace, .25f); for (auto& o : kOsc) if (i.synth.get(o.level) > 0 && real(i, o.voices) < 7) { put(i, o.voices, 9); if (real(i, o.mix) < .6f) put(i, o.mix, .75f); if (real(i, o.detune) < .2f) put(i, o.detune, .28f); } break;
        case CMoving: set(XMotion, .7f); break; default: break;
    }
}
void fitMorph(Instrument& i, float amount);

// A new sound: the bones of one factory preset, with the oscillators, movement or effects of others of its kind. The best of several is finished.
inline void breed(Instrument& i, int kind, bool sequence, int nature, uint32_t seed) {
    Dice d(seed); std::vector<int> pool; for (int p = 1; p < kNumPresets; ++p) if (kPresets[p].category == kind && kPresets[p].sequence == sequence && lickNamed(kPresets[p].name) < 0) pool.push_back(p); // a guitar with a lick of its own has no steps to give
    if (pool.empty()) for (int p = 1; p < kNumPresets; ++p) if (kPresets[p].category == kind) pool.push_back(p); // no sequences of that kind: its played sounds
    auto any = [&] { return pool[(size_t)d.pick((int)pool.size())]; };
    const float bend = i.synth.get(BendRange), wheel = i.synth.get(ModWheel), vary = i.synth.get(Variance); std::vector<uint8_t> best; float least = 1e9f;
    for (int attempt = 0; attempt < 5; ++attempt) {
        const int a = any(), b = any(), c = any(), m = any(); const bool osc = d.chance(.65f), fx = d.chance(.6f), move = d.chance(.4f), amp = d.chance(.25f); i.loadPreset(a);
        auto take = [&](int from, Part what) { applyPreset(from, [&](int p, float v) { if (partOf(p) == what) i.synth.set(p, v); }); };
        if (osc) { take(b, POsc); if (kPresets[b].wave) for (int o = 0; o < 2; ++o) i.synth.waves[o].set(presetWave(kPresets[b].wave)); }
        if (fx) { take(c, PFx); Instrument* q = &i; const Preset& p = kPresets[c]; uint8_t some[kNumFx]; int n = 0; static const char* letters = "DPCERXQ"; if (p.order) for (const char* t = p.order; *t && n < kNumFx; ++t) if (const char* at = std::strchr(letters, *t)) some[n++] = (uint8_t)(at - letters); q->synth.setFxOrder(n ? fillOrder(some, n) : kFxDefault); }
        if (move) take(m, PMove); if (amp && !sequence) take(b, PAmp);
        if (nature == COrganic) { /* not the orchestra hits (1.24), which are whole chords */ i.synth.imprint.set(builtInImprint(d.pick(54))); fitMorph(i, .45f + .5f * d.one()); }
        nudge(i, d, 1); character(i, nature, d); const Heard h = listen(i, kind); const float t = trouble(i, h, kind) + (nature == CBright ? std::max(0.f, -18 - h.octave[6]) : nature == CDark || nature == CWarm ? std::max(0.f, h.octave[6] + 16) : 0);
        if (t < least) { least = t; best = i.save(); } if (t < .5f) break;
    }
    i.load(best.data(), best.size()); polish(i, kind); i.synth.home = i.synth.get(Cutoff); i.synth.set(BendRange, bend); i.synth.set(ModWheel, wheel); i.synth.set(Variance, vary); christen(i, d);
}
// A relative of the sound that is there now.
inline void vary(Instrument& i, int kind, uint32_t seed) {
    Dice d(seed); const auto was = i.save(); std::vector<uint8_t> best; float least = 1e9f;
    for (int attempt = 0; attempt < 3; ++attempt) { i.load(was.data(), was.size()); nudge(i, d, 1.5f); const float t = trouble(i, listen(i, kind), kind); if (t < least) { least = t; best = i.save(); } if (t < .5f) break; }
    i.load(best.data(), best.size()); polish(i, kind, false);
}
// What kind of sound this looks like, when nothing says so.
inline int guessKind(Instrument& i) {
    if (const int p = presetNamed(i.name)) return kPresets[p].category;
    if (real(i, VMode) > 0) return real(i, SubLevel) > .15f || real(i, Cutoff) < 1200 ? KBass : KLead; if (real(i, AAtt) > 120) return KPad; return real(i, ASus) < .15f ? KPluck : KSynth;
}

// ---------- a new line ----------
// One bar for the Sequencer from the key that is held (1.17), put together from beats that have been heard, each in the place it had there. With one voice they come out of the acid lines the owner
// took: the key, its octave, a colour or two, accents, slides and rests. Whatever plays chords gets the key and its octave alone, which fit any chord.
// How the four beats go together is looked at too. All twelve of those lines have the most of their notes on the key, an accent now and then but never two in a row, and pauses that are one step long.
inline bool goodLine(const Step (&s)[kSeqSteps], bool chords) {
    int rests = 0, accents = 0, keys = 0, octaves = 0, colours = 0, slides = 0, beats = 0; bool seen[12] = {}, same = true, twice = false;
    for (int i = 0; i < kSeqSteps; ++i) {
        const Step &x = s[i], &y = s[(i + 1) % kSeqSteps], &z = s[(i + 2) % kSeqSteps]; const bool hard = x.vel > .9f;
        if (!x.on) { ++rests; if (y.on ? y.slide : !chords || !z.on) return false; continue; } // a slide needs a note to come from
        if (hard && y.on && y.vel > .9f && i + 1 < kSeqSteps) return false;
        accents += hard; keys += x.semi == 0; octaves += x.semi == 12; slides += x.slide; beats += i % 4 == 0; if (x.semi % 12) { ++colours; seen[(x.semi + 24) % 12] = true; }
    }
    for (int b = 0, run = 1; b < 3; ++b) { same = true; for (int i = 4 * b; i < 4 * b + 4; ++i) same &= s[i].pack() == s[i + 4].pack(); run = same ? run + 1 : 1; twice |= run > (chords ? 2 : 1); }
    if (twice || accents < 3 || beats < (chords ? 3 : 2)) return false; // most beats sound: lines that hop beside the kick were sent back
    if (chords) return rests >= 3 && rests <= 8 && accents <= 6 && octaves <= 4;
    return rests >= 3 && rests <= 5 && accents <= 5 && keys >= 7 && keys <= 10 && octaves >= 1 && octaves <= 3 && colours <= 3 && std::count(seen, seen + 12, true) <= 2 && slides >= 1 && slides <= 4;
}
inline void newLine(Step (&line)[kSeqSteps], bool chords, uint32_t seed) {
    static const char* const kBeats[2][4][12] = {
        {{"0! 0 . 12!", "0 0! 0 12", "0! 0 0 12!", "0! . 0 0", "0! 0 . 0", "0! . 0 .", "0! 0 12~ 0~", "0! 0~ . 0", "0 . 12! 0", "0! . 0 0!", "0! 0 0 0"},
         {"0~ . 0 3!", "0! . 13 12~", "0 0~ 1! 0", ". 0 12 0~", "0! 0 . 0", "0! . 0 .", ". 0 3! 0", "12! 0~ . 0", ". 0 12! 0~", "0 . 12! 0~", ". 0 12~ 0~", "0! 0 0 0"},
         {". 0 12 10~", "0 0! . 0", "0 0! 13 12~", "0! . 0 .", "0! 0 . 0", ". 0 12! 10~", "0! 3~ 0 .", "0 . 0 3~", "0 . 12! 0", ". 0! 0 .", "0! 0 0 0"},
         {"0! . -2 0", "3! 0~ . 10!", "0! 0 -2 0!", "0! . 10 0~", "0! 0 12 0~", "0! 7 12 7~", "0~ . 0! 7", "12! 10~ 0 .", ". 0 10! 7~", "0! 3 12!~ 10", "3! 0~ . 0"}},
        {{"0! . 0 0", "0! . . 0", "0! 0 . 0", "0! 0 . 0!", "0! . 0 0-", "0! . 0 .", "0! 0 12 0", "0! 12- 0 12", "0! 0- . 0", "0! 0 . 12!"},
         {"0! . 0 0", ". 0 0! .", ". . 0! .", ". 0! . 0", "0! . 0 0-", "0 0! . 0", "0! 0- 12 0-", "0! 0 12 0", ". . 0 .", ". 0! 0 ."},
         {"0! . 0 0", "0! 0 . 0", "0! . 0 0!", ". 0 0! .", "0! . . 0", "0! 0 12 0", "0! . 12 0", "0! 12- 0 12", "0! 0- . 0", "0 . 0! 0"},
         {"0! . 0 0", "0! . 0 .", "0 . 0 .", ". 0 0! .", "0! 0 12 0", "0! 12 0- 12", ". 0! 0 12-", "0! 0- 0 0", ". 0! 0- .", "0 . 0! 0"}}};
    Dice d(seed); Step next[kSeqSteps];
    for (int attempt = 0; attempt < 500; ++attempt) { // about one in three will do
        std::string t; for (auto& beat : kBeats[chords]) { t += beat[d.pick((int)std::count_if(beat, beat + 12, [](const char* b) { return b != nullptr; }))]; t += ' '; }
        parsePattern(t.c_str(), next); int other = 0; for (int i = 0; i < kSeqSteps; ++i) other += next[i].pack() != line[i].pack();
        if (other >= 5 && goodLine(next, chords)) break; // and it is another one than before
    }
    std::copy(next, next + kSeqSteps, line);
}

// ---------- sounds from a recording ----------
struct Nature { bool rings = false, held = false, restless = false; float seconds = 0; };
inline Nature natureOf(const Imprint& im) {
    Nature n; const BodyModel* b = im.body.get(); n.rings = b && b->modes; n.held = b && b->held > .5f; n.seconds = im.frames / kFrameRate; double move = 0; int c = 0;
    for (int f = 0; f + 8 < im.frames; f += 4) { double e = 0, d = 0; for (int q = 0; q < kBands; ++q) { const int x = im.level[(size_t)f * kBands + q], y = im.level[(size_t)(f + 8) * kBands + q]; e = std::max(e, (double)x); d += std::abs(x - y) * .25 / kBands; } if (e > 190) { move += d; ++c; } }
    n.restless = n.held && c && move / c > 3.2; return n; // speech, growls, phrases: the tone never settles
}
// Sets every Morph control to suit the recording in use. Only the amount is for the player.
inline void fitMorph(Instrument& i, float amount) {
    const Nature n = natureOf(i.synth.imprint.get()); put(i, MMode, n.held ? 2.f : 1.f); put(i, MAmount, amount); put(i, MShift, 0);
    put(i, MBody, n.restless ? .6f : 1.f); put(i, MStrike, n.held ? .25f : .9f); put(i, MGrain, n.restless ? .2f : .35f); put(i, MSpeed, n.restless ? 1.f : n.held ? .6f : 1.f); put(i, MSmooth, n.restless ? 12.f : n.held ? 45.f : 14.f);
}
enum Role { RBass, RKeys, RPluck, RLead, RPad, RDrone, kNumRoles };
inline const char* const kRoles[kNumRoles] = {"Bass", "Keys", "Pluck", "Lead", "Pad", "Drone"};
inline constexpr int kRoleKind[kNumRoles] = {KBass, KSynth, KPluck, KLead, KPad, KPad};
// Builds a whole sound of the wanted role around the recording in use.
inline void turnInto(Instrument& i, int role) {
    struct Set { int p; float v; }; static const std::vector<Set> base[kNumRoles] = {
        {{O1Voices, 3}, {O1Detune, .1f}, {O1Mix, .22f}, {O1Width, .2f}, {O1Level, .7f}, {SubLevel, .35f}, {FType, 4}, {Cutoff, 1500}, {FDrive, .3f}, {FEnv, .22f}, {FDec, 260}, {FSus, .15f}, {VelFilter, .35f}, {AAtt, 2}, {ADec, 700}, {ASus, .75f}, {ARel, 130}, {VMode, 2}, {Glide, 30}, {BassMono, 1}, {DistMix, .25f}, {DistDrive, .3f}, {DistType, 4}, {LowEnd, .45f}, {LowNote, 1}},
        {{O1Voices, 5}, {O1Detune, .16f}, {O1Mix, .5f}, {O1Level, .6f}, {Cutoff, 6500}, {FEnv, .12f}, {VelFilter, .45f}, {AAtt, 1}, {ADec, 1400}, {ASus, .45f}, {ARel, 260}, {HiPass, 90}, {ChMix, .3f}, {ChType, 1}, {RvMix, .16f}, {RvDecay, 1.8f}, {RvAir, .5f}},
        {{O1Voices, 3}, {O1Detune, .12f}, {O1Mix, .45f}, {O1Level, .55f}, {Cutoff, 5000}, {FEnv, .25f}, {FDec, 160}, {FSus, 0}, {VelFilter, .45f}, {AAtt, 0}, {ADec, 420}, {ASus, .06f}, {ARel, 420}, {HiPass, 110}, {DlMix, .18f}, {DlFeed, .35f}, {RvMix, .2f}, {RvDecay, 2.2f}, {RvAir, .5f}},
        {{O1Voices, 5}, {O1Detune, .2f}, {O1Mix, .6f}, {O1Width, .5f}, {Cutoff, 9000}, {FEnv, .05f}, {VelFilter, .35f}, {AAtt, 6}, {ASus, .9f}, {ARel, 160}, {VMode, 2}, {Glide, 45}, {HiPass, 140}, {DlMix, .2f}, {RvMix, .16f}, {RvAir, .5f}},
        {{O1Voices, 9}, {O1Detune, .3f}, {O1Mix, .8f}, {O1Width, 1}, {O2Wave, 0}, {O2Oct, 1}, {O2Level, .25f}, {O2Voices, 3}, {O2Detune, .25f}, {Cutoff, 5500}, {FEnv, 0}, {VelFilter, .2f}, {AAtt, 420}, {ADec, 1200}, {ASus, .9f}, {ARel, 1100}, {HiPass, 140}, {ChMix, .4f}, {ChType, 5}, {RvMix, .32f}, {RvDecay, 4}, {RvAir, .55f}, {UDrift, .35f}, {L2To, TCutoff}, {L2Amt, .2f}, {L2Rate, .12f}},
        {{O1Oct, 1}, {O1Voices, 7}, {O1Detune, .35f}, {O1Width, 1}, {O2Wave, 0}, {O2Semi, 7}, {O2Level, .3f}, {O2Voices, 3}, {SubLevel, .2f}, {Cutoff, 2400}, {Reso, .25f}, {FEnv, 0}, {AAtt, 1600}, {ASus, 1}, {ARel, 2800}, {HiPass, 60}, {PhMix, .3f}, {PhRate, .07f}, {RvMix, .42f}, {RvDecay, 8}, {RvSize, .9f}, {RvAir, .4f}, {L2To, TMorph}, {L2Amt, .25f}, {L2Rate, .07f}, {L3To, TCutoff}, {L3Amt, .3f}, {L3Rate, .05f}}};
    static const float amount[kNumRoles] = {.6f, .85f, .95f, .75f, .75f, .85f}; const float bend = i.synth.get(BendRange), wheel = i.synth.get(ModWheel), vary = i.synth.get(Variance); const Nature n = natureOf(i.synth.imprint.get());
    for (int p = 0; p < NumParams; ++p) i.synth.set(p, defaultNorm(p)); i.synth.set(BendRange, bend); i.synth.set(ModWheel, wheel); i.synth.set(Variance, vary); for (int k = 0; k < kSeqSteps; ++k) i.synth.setStep(k, Step{}); i.synth.setFxOrder(kFxDefault); i.synth.leaning = false;
    for (auto& s : base[role]) put(i, s.p, s.v); fitMorph(i, amount[role]);
    if (!n.held && role == RBass) put(i, ASus, .4f); if (role == RPluck) put(i, MStrike, n.held ? .6f : 1.f); if (role == RLead && !n.held) put(i, MStrike, .45f);
    if (role == RPad) { put(i, MMode, 2); put(i, MStrike, n.held ? .08f : .3f); put(i, MGrain, .5f); put(i, MSpeed, .35f); put(i, MSmooth, 90); } if (role == RDrone) { put(i, MMode, 2); put(i, MStrike, .1f); put(i, MGrain, .85f); put(i, MSpeed, .15f); put(i, MSmooth, 160); }
    polish(i, kRoleKind[role]); i.synth.home = i.synth.get(Cutoff); const Imprint im = i.synth.imprint.get(); std::snprintf(i.name, sizeof i.name, "%s %s", wholeText(im.name, 22).c_str(), kRoles[role]);
}

} // namespace engine
