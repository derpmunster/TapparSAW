#include <chrono>
#include <cstdio>
#include <complex>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; using Buf = std::vector<float>;
static double rms(const Buf& b, size_t f, size_t n) { double e = 0; for (size_t i = 0; i < n; ++i) e += b[f + i] * b[f + i]; return 20 * log10(sqrt(e / n) + 1e-9); }
static double level(const Buf& b, double hz, double sr, size_t from, size_t n) { std::complex<double> s = 0; for (size_t i = 0; i < n; ++i) { double w = .5 - .5 * cos(2 * M_PI * i / n); s += b[from + i] * w * std::polar(1., -2 * M_PI * hz * i / sr); } return 4 * std::abs(s) / n; }
static VoiceInput note(float st, float vel = .8f) { VoiceInput v; v.pitchCents = st * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
struct Out { Buf L, R; double cpu; };
static Out play(int src, float body, float strike, float grain, float amount, float key, double on, double off, float vel = .8f, bool oscs = true, int notes = 1) {
    auto i = std::make_unique<Instrument>(); Synth& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); auto set = [&](int p, float r) { s.set(p, toNorm(p, r)); };
    if (src >= 0) s.imprint.set(builtInImprint(src)); set(MMode, src >= 0 ? 1.f : 0.f); set(MAmount, amount); set(MBody, body); set(MStrike, strike); set(MGrain, grain); set(Cutoff, 9000); set(FEnv, 0); set(ASus, .8f); set(ADec, 800); set(ARel, 200); if (!oscs) { set(O1Level, 0); }
    Out o; const size_t a = (size_t)(on * 48000), b = (size_t)(off * 48000); o.L.resize(a + b); o.R.resize(a + b); std::vector<int> v; for (int k = 0; k < notes; ++k) v.push_back(s.noteOn(note(key + 3 * k, vel)));
    auto t = std::chrono::steady_clock::now(); for (size_t p = 0; p < a; p += 256) s.render(&o.L[p], &o.R[p], (int)std::min<size_t>(256, a - p)); o.cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / on * 100;
    for (int q : v) s.noteOff(q); for (size_t p = a; p < a + b; p += 256) s.render(&o.L[p], &o.R[p], (int)std::min<size_t>(256, a + b - p)); return o; }
int main() {
    printf("sizeof Voice %zu, Synth %zu KB\n", sizeof(Voice), sizeof(Synth) / 1024);
    const Out dry = play(-1, 0, 0, 0, 0, 57, 1.5, 1); printf("dry: first 200 ms %.1f dB, 0.5-1.5 s %.1f dB, 300 ms after release %.1f dB, cpu %.2f %%\n", rms(dry.L, 0, 9600), rms(dry.L, 24000, 48000), rms(dry.L, 72000 + 14400, 9600), dry.cpu);
    printf("%-15s |  body only, amount 0: attack sustain after-release peak cpu | oscillators off (strike alone): attack, 1 s later | body 50 %%: attack sustain\n", "source");
    for (int s = 0; s < kNumBuiltIns; ++s) { const Out a = play(s, 1, .5f, .3f, 0, 57, 1.5, 1), b = play(s, 1, .5f, 0, 0, 57, 1.5, .5, .8f, false), c = play(s, .5f, .5f, .3f, 0, 57, 1.5, .5), d = play(s, 1, .5f, .3f, 0, 45, 1, .1, .8f, true, 8), e = play(s, 0, 0, 0, 0, 45, 1, .1, .8f, true, 8); float pk = 0; for (float x : a.L) pk = std::max(pk, fabsf(x));
        printf("%-15s | %6.1f %6.1f %6.1f  %.2f  %.2f%%  8 notes %.2f%% (off %.2f%%) | %6.1f %6.1f | %6.1f %6.1f\n", kBuiltIns[s].name, rms(a.L, 0, 9600), rms(a.L, 24000, 48000), rms(a.L, 86400, 9600), pk, a.cpu, d.cpu, e.cpu, rms(b.L, 0, 9600), rms(b.L, 48000, 9600), rms(c.L, 0, 9600), rms(c.L, 24000, 48000)); }
}
