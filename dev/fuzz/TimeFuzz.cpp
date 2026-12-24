// The edges of time: tempos no song has, places before a song's first bar and days after it, jumps and loops, sample rates from 8 to 384 kHz, blocks of one sample and of 8,192. Patterns, arpeggios, phrases,
// licks and waves that follow the song must stay finite and inside the output's limit, and never read what isn't theirs (ASan and UBSan see that).
//   TimeFuzz <seconds> <seed>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include "engine/Instrument.h"
using namespace engine;
struct Dice { uint32_t s; uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } bool one(int n) { return u() % n == 0; } float f() { return (u() >> 8) / 16777216.f; } template <size_t N> double of(const double (&v)[N]) { return v[u() % N]; } };
int main(int argc, char** argv) {
    const int seconds = argc > 1 ? atoi(argv[1]) : 20; Dice d{(uint32_t)(argc > 2 ? atoi(argv[2]) : 1) * 2654435761u | 1}; const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
    const double rates[] = {8000, 11025, 16000, 22050, 32000, 44100, 44100, 48000, 48000, 88200, 96000, 176400, 192000, 352800, 384000}, tempos[] = {1.5, 10, 20, 60, 90, 128, 140, 174, 300, 522, 960, 5000, 0, -120, nan, inf, 1e30};
    const double places[] = {-1e6, -1000.37, -64, -8, -4.01, -.5, -1e-9, 0, 0, .25, 3.9999999, 127.5, 1e3, 1e6, 1e9, 1e12, nan, inf, -inf}; const int blocks[] = {1, 3, 16, 64, 255, 256, 441, 512, 1024, 4096, 8192};
    std::vector<float> L(8192), R(8192); const auto t0 = std::chrono::steady_clock::now(); int sessions = 0, bad = 0; float loudest = 0; double sound = 0;
    while (std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() < seconds) {
        auto ins = std::make_unique<Instrument>(); Synth& s = ins->synth; const double sr = d.of(rates); s.setSampleRate(sr); s.setMulticore(d.one(8)); const int preset = d.u() % kNumPresets; ins->loadPreset(preset);
        auto choose = [&](int p, int n) { s.set(p, toNorm(p, (float)(d.u() % n))); };
        if (d.one(3)) { choose(SeqMode, 3); choose(SeqRate, 6); choose(SeqFill, 4); choose(SeqSteps, 16); for (int i = 0; i < kSeqSteps; ++i) { Step st = s.step(i); st.on = !d.one(4); st.slide = d.one(5); s.setStep(i, st); } if (d.one(2)) s.set(ArpHold, 1); }
        if (d.one(2)) { ChopSettings c; c.on = 1; c.chop = (int)(d.u() % kNumChops); c.speed = (int)(d.u() % 3); c.key = d.one(2) ? -1 : (int)(d.u() % 12); s.setChops(c); if (d.one(4)) s.chopDeck(Synth::kDeckPlay); }
        for (int p : {LSync, L2Sync, L3Sync}) if (d.one(2)) choose(p, 16); for (int p : {LWave, L2Wave, L3Wave}) if (d.one(3)) choose(p, 6); for (int p : {L2To, L3To}) if (d.one(3)) choose(p, 26);
        double bpm = d.of(tempos), at = d.of(places); bool playing = !d.one(4); int held[8], n = 0; s.setTempo(bpm); const double length = sr * (.3 + d.f()); if (!(bpm > 1 && bpm < 1e4)) bpm = 120;
        for (double done = 0; done < length;) {
            if (d.one(25)) { bpm = d.of(tempos); s.setTempo(bpm); if (!(bpm > 1 && bpm < 1e4)) bpm = 120; } if (d.one(30)) at = d.of(places); else if (d.one(30)) at -= 4 * (1 + d.u() % 8); if (d.one(40)) playing = !playing;
            s.setTransport(playing, at); if (n < 8 && d.one(6)) { VoiceInput v; v.pitchCents = 2400.f + 100 * (d.u() % 72); v.velocity = d.f(); v.gainL = v.gainR = .5f; const int k = s.noteOn(v); if (k >= 0) held[n++] = k; } if (n && d.one(9)) { const int k = d.u() % n; s.noteOff(held[k]); held[k] = held[--n]; } if (d.one(40)) s.setPedal(d.one(2));
            const int b = std::min(blocks[d.u() % 11], (int)std::ceil(length)); std::fill(L.begin(), L.begin() + b, 0.f); std::fill(R.begin(), R.begin() + b, 0.f); s.render(L.data(), R.data(), b); done += b; at += b * bpm / 60 / sr;
            for (int i = 0; i < b; ++i) { const float x = std::max(std::fabs(L[i]), std::fabs(R[i])); if (!(x <= 2.01f)) { ++bad; printf("FAIL  %s at %g Hz, %g beats a minute, beat %g: a sample of %g\n", kPresets[preset].name, sr, bpm, at, x); done = 1e30; break; } loudest = std::max(loudest, x); sound += x > .01f; }
        }
        if (Synth::rescued.exchange(0)) { ++bad; printf("FAIL  %s at %g Hz: a sample that is no number\n", kPresets[preset].name, sr); }
        ++sessions; if (bad > 5) break;
    }
    printf("%d sessions, loudest %.2f, %.0f %% of the last buffers' samples heard, %d failed\n", sessions, loudest, sessions ? 100 * std::min(1., sound / (sessions * 30000.)) : 0, bad); return bad;
}
