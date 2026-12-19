// Sung vowels (1.10): one table of formants for the Vowel filters, the vowel waves and the Morph voices.
#pragma once
#include <cmath>
#include "WaveTable.h"

namespace engine {

enum VowelVoice { kBass, kTenor, kAlto, kSoprano };
enum Vowel { kU, kO, kA, kE, kI }; // dark to bright, the order the Vowel filters' Cutoff sweeps them
constexpr int kFormants = 5;

// The five formants of each vowel as a bass, tenor, alto and soprano sing it: frequency in Hz, level in dB, width in Hz. The
// classic measured table of singers' formants (as in the Csound manual's appendix), which formant synthesis has used for decades.
inline constexpr float kVowelFormants[4][5][kFormants][3] = {
    {{{350, 0, 40}, {600, -20, 80}, {2400, -32, 100}, {2675, -28, 120}, {2950, -36, 120}}, {{400, 0, 40}, {750, -11, 80}, {2400, -21, 100}, {2600, -20, 120}, {2900, -40, 120}}, // bass
     {{600, 0, 60}, {1040, -7, 70}, {2250, -9, 110}, {2450, -9, 120}, {2750, -20, 130}}, {{400, 0, 40}, {1620, -12, 80}, {2400, -9, 100}, {2800, -12, 120}, {3100, -18, 120}}, {{250, 0, 60}, {1750, -30, 90}, {2600, -16, 100}, {3050, -22, 120}, {3340, -28, 120}}},
    {{{350, 0, 40}, {600, -20, 60}, {2700, -17, 100}, {2900, -14, 120}, {3300, -26, 120}}, {{400, 0, 40}, {800, -10, 80}, {2600, -12, 100}, {2800, -12, 120}, {3000, -26, 120}}, // tenor
     {{650, 0, 80}, {1080, -6, 90}, {2650, -7, 120}, {2900, -8, 130}, {3250, -22, 140}}, {{400, 0, 70}, {1700, -14, 80}, {2600, -12, 100}, {3200, -14, 120}, {3580, -20, 120}}, {{290, 0, 40}, {1870, -15, 90}, {2800, -18, 100}, {3250, -20, 120}, {3540, -30, 120}}},
    {{{325, 0, 50}, {700, -12, 60}, {2530, -30, 170}, {3500, -40, 180}, {4950, -64, 200}}, {{450, 0, 70}, {800, -9, 80}, {2830, -16, 100}, {3500, -28, 130}, {4950, -55, 135}}, // alto
     {{800, 0, 80}, {1150, -4, 90}, {2800, -20, 120}, {3500, -36, 130}, {4950, -60, 140}}, {{400, 0, 60}, {1600, -24, 80}, {2700, -30, 120}, {3300, -35, 150}, {4950, -60, 200}}, {{350, 0, 50}, {1700, -20, 100}, {2700, -30, 120}, {3700, -36, 150}, {4950, -60, 200}}},
    {{{325, 0, 50}, {700, -16, 60}, {2700, -35, 170}, {3800, -40, 180}, {4950, -60, 200}}, {{450, 0, 70}, {800, -11, 80}, {2830, -22, 100}, {3800, -22, 130}, {4950, -50, 135}}, // soprano
     {{800, 0, 80}, {1150, -6, 90}, {2900, -32, 120}, {3900, -20, 130}, {4950, -50, 140}}, {{350, 0, 60}, {2000, -20, 100}, {2800, -15, 120}, {3600, -40, 150}, {4950, -56, 200}}, {{270, 0, 60}, {2140, -12, 90}, {2950, -26, 100}, {3900, -26, 120}, {4950, -44, 120}}}};

// One cycle of a sung vowel, made for notes near `hz`: the harmonics of a saw through the vowel's formants, each formant at
// least as wide as the gap between harmonics, so the vowel does not hang on where they fall. Played far from `hz` the formants
// move with the note, as single-cycle waves do: the low voice is made at C3, the high voice at C4.
inline Wave vowelWave(int voice, int vowel, float hz) {
    const auto& t = kVowelFormants[voice][vowel]; float amp[kPoints / 2] = {}, phase[kPoints / 2] = {};
    for (int h = 1; h < kPoints / 2 && h * hz < 9000; ++h) {
        const double f = h * hz; std::complex<double> s = 0;
        for (int k = 0; k < kFormants; ++k) { // a two-pole band-pass with its peak of 1 at the formant
            const double fk = t[k][0], bk = std::hypot((double)t[k][2], .7 * hz), level = std::pow(10., t[k][1] / 20.) * fk / t[0][0];
            s += level * std::complex<double>(0, f * bk) / std::complex<double>(fk * fk - f * f, f * bk);
        }
        amp[h] = (float)(std::abs(s) / h); phase[h] = (float)std::arg(s);
    }
    Wave w; float peak = 1e-6f;
    for (int i = 0; i < kPoints; ++i) { double x = 0; for (int h = 1; h < kPoints / 2; ++h) if (amp[h] > 0) x += amp[h] * std::sin(6.283185307179586 * h * (i + .5) / kPoints + phase[h]); w[i] = (float)x; peak = std::max(peak, std::fabs(w[i])); }
    for (float& x : w) x /= peak;
    return w;
}
// The vowel waves offered in the wave menus and to presets: the low voice (tenor, made at C3) and the high voice (soprano, at C4), A E I O U each.
constexpr int kVowelWaves = 10;
inline const wchar_t* const kVowelNames[5] = {L"A", L"E", L"I", L"O", L"U"};
inline Wave vowelWaveAt(int i) { static const int order[5] = {kA, kE, kI, kO, kU}; const bool high = i >= 5; return vowelWave(high ? kSoprano : kTenor, order[i % 5], high ? 261.63f : 130.81f); }

} // namespace engine
