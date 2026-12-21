// Finishes every factory preset for 1.4: plays it, then sets what makes a sound sit in a mix. Prints the settings that changed,
// tools/finish_14.py writes them into engine/Presets.h. A record of how the library was made, not part of the plugins.
#include <cstdio>
#include <cstring>
#include <memory>
#include "../engine/Maker.h"
using namespace engine;

static double level(Instrument& i, int key, float velocity = .78f, double seconds = .45) { // loudness of one note, without what rang before
    Synth& s = i.synth; s.setSampleRate(48000); s.setTempo(124); VoiceInput v; v.pitchCents = key * 100.f; v.velocity = velocity; v.gainL = v.gainR = .6f; s.noteOn(v); const int n = (int)(seconds * 48000), win = 9600; std::vector<float> L(n), R(n); std::vector<double> w(n);
    for (int p = 0; p < n; p += 240) s.render(&L[p], &R[p], std::min(240, n - p)); for (auto* b : {&L, &R}) { double q = 0, z = 0; for (int k = 0; k < n; ++k) { const double x = (*b)[k]; q += (x - q) * .0095; const double y = x - q; z += (y - z) * .18; const double u = y + .6 * (y - z); w[k] += u * u; } }
    double e = 0, best = 0; for (int k = 0; k < n; ++k) { e += w[k]; if (k >= win) e -= w[k - win]; best = std::max(best, e); } return 10 * std::log10(best / (2 * win) + 1e-12);
}
static double unevenness(Instrument& i, int home) { double lo = 99, hi = -99; const bool slow = real(i, AAtt) > 60; for (int k : {-12, -5, 0, 7, 12}) { const double l = level(i, home + k, .78f, slow ? 1 : .4); lo = std::min(lo, l); hi = std::max(hi, l); } return hi - lo; }

int main(int argc, char** argv) {
    const bool levelOnly = argc > 1 && (!std::strcmp(argv[1], "--level") || !std::strcmp(argv[1], "--polish")), eq = levelOnly && argv[1][2] == 'p'; if (levelOnly) --argc, ++argv; // loudness and mono lows (and the equalizer), safe to run again
    const int lane = argc > 2 ? atoi(argv[1]) : 0, lanes = argc > 2 ? atoi(argv[2]) : 1; const char* only = argc == 2 ? argv[1] : nullptr;
    for (int p = 1; p < kNumPresets; ++p) {
        const Preset& q = kPresets[p]; if (p % lanes != lane || (only && std::strcmp(only, q.name))) continue;
        auto own = std::make_unique<Instrument>(); Instrument& i = *own; i.loadPreset(p); i.synth.setMulticore(false); float before[NumParams]; for (int k = 0; k < NumParams; ++k) before[k] = i.synth.get(k); const int kind = q.category, home = kind == KBass ? 36 : 60;
        if (levelOnly) { const Heard h = polish(i, kind, eq); printf("%s|%.2f|%.1f|0", q.name, trouble(i, h, kind), h.loud); for (int o = 0; o < kOctaves9; ++o) printf("%c%.1f", o ? ' ' : '|', excess(h, kind, o)); for (int k = 0; k < NumParams; ++k) if (std::fabs(i.synth.get(k) - before[k]) >= 1e-5f && k != BendRange) printf("|%d=%.2f", k, real(i, k)); puts(""); fflush(stdout); continue; }
        auto soft = [&](int k, float cap, float bend) { const float v = real(i, k); if (v > cap) put(i, k, cap * std::pow(v / cap, bend)); }; // past the cap a setting still grows, only slower

        // room: the reverb stays out of the lows, tails end before they smear the next chord
        static const float mix[] = {.15f, .3f, .26f, .36f, .3f, .3f, .34f, .3f}, decay[] = {1.6f, 3, 2.8f, 5, 3.2f, 3.5f, 4, 3.2f}, release[] = {260, 600, 380, 1300, 1300, 1300, 1100, 2000}, air[] = {.7f, .5f, .5f, .5f, .5f, .6f, .55f, .5f}, touch[] = {.3f, .3f, .25f, .15f, .4f, .2f, .15f, .25f}; // then Voices (1.10) and Keys (1.11): a piano's own dampers end its notes
        if (real(i, RvMix) > 0) { if (real(i, RvAir) < air[kind]) put(i, RvAir, air[kind]); soft(RvMix, mix[kind], .45f); soft(RvDecay, decay[kind], .45f); }
        soft(ARel, release[kind], .45f); soft(AAtt, 600, .5f);
        // touch: how hard a key is played opens the filter
        const int type = (int)real(i, FType); const bool low = type == 0 || type == 1 || type == 4 || type == 5 || type == 6 || type == 8; if (real(i, VelFilter) == 0 && low && real(i, Cutoff) < 16000) put(i, VelFilter, touch[kind]);
        // even from key to key: the filter follows the keyboard more where that helps, with the same tone at the home key
        double least = unevenness(i, home); if (least > 3.5 && type < Filter::VowelBass) { /* a Vowel filter keeps its vowel on every key */ const float key = real(i, FKey), cut = real(i, Cutoff); float best = key; for (float k : {.45f, .6f, .8f, 1.f}) { if (k <= key + .05f) continue; put(i, FKey, k); put(i, Cutoff, cut * std::exp2((key - k) * (home - 60) / 12.f)); const double u = unevenness(i, home); if (u < least - .7) least = u, best = k; } put(i, FKey, best); put(i, Cutoff, cut * std::exp2((key - best) * (home - 60) / 12.f)); }
        const Heard h = polish(i, kind);

        printf("%s|%.2f|%.1f|%.1f", q.name, trouble(i, h, kind), h.loud, least); for (int o = 0; o < kOctaves9; ++o) printf("%c%.1f", o ? ' ' : '|', excess(h, kind, o));
        for (int k = 0; k < NumParams; ++k) { if (std::fabs(i.synth.get(k) - before[k]) < 1e-5f || k == BendRange) continue; char t[32]; const float v = real(i, k); const Kind kd = kParams[k].kind; std::snprintf(t, sizeof t, kd == Kind::Choice ? "%.0f" : kd == Kind::Linear ? "%.1f" : kd == Kind::Percent || kd == Kind::Bipolar ? "%.2f" : v >= 100 ? "%.0f" : "%.3g", v); printf("|%d=%s", k, t); }
        puts(""); fflush(stdout);
    }
}
