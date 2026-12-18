// Where each voice of a unison stack sits: pitch, detune, loudness and stereo position.
// The sound engine and the picture in the window both use this.
#pragma once
#include <algorithm>
#include <cmath>

namespace engine {

constexpr int kMaxUnison = 16;
enum class Spread { Classic, Even, Tight, Random };
inline const char* const kSpreads[] = {"Classic", "Even", "Tight", "Random"};
inline const char* const kStacks[] = {"Unison", "Octave", "Wide octaves", "Fifth", "Power", "Major", "Minor", "Sus 4", "Minor 7"};
struct ChordNotes { int count; int semi[4]; };
inline const ChordNotes kChords[] = {{1, {0}}, {2, {0, 12}}, {3, {0, 12, -12}}, {2, {0, 7}}, {3, {0, 7, 12}}, {3, {0, 4, 7}}, {3, {0, 3, 7}}, {3, {0, 5, 7}}, {4, {0, 3, 7, 10}}};

struct alignas(16) Stack {
    int n = 0; bool random = false;
    float semi[kMaxUnison] = {};                                                // chord note
    alignas(16) float ratio[kMaxUnison] = {};                                   // the same as a frequency ratio
    alignas(16) float spread[kMaxUnison] = {};                                  // detune at full Detune, as a fraction of the pitch
    alignas(16) float gl[kMaxUnison] = {}, gr[kMaxUnison] = {};                 // zero beyond n
};

// Voices are numbered centre first (odd counts), then lower side from the outside in, then upper side from the inside out.
// Loudness is the same for every count. With `single` it equals one plain oscillator, else the original seven-voice stack.
inline void layoutStack(Stack& s, int n, Spread shape, int chord, float mix, float width, float level, bool single) {
    n = std::clamp(n, 1, kMaxUnison); s.n = n; s.random = shape == Spread::Random;
    const ChordNotes& c = kChords[chord]; if (c.count > 1) mix = .45f + .55f * mix; // a chord is never left with only its root
    const int odd = n & 1, pairs = n / 2; const bool wholePairs = n >= 2 * c.count - odd; // enough voices to detune each chord note both ways
    float centre = 1 - .62f * mix, side = mix * (1.15f - .5f * mix); const float power = centre * centre + 6 * side * side;
    const int inner = odd ? 1 : 2, outer = n - inner;
    if (outer) { centre /= std::sqrt((float)inner); side *= std::sqrt(6.f / outer); } else centre = std::sqrt(power / inner);
    if (single) { const float k = 1 / std::sqrt(power); centre *= k; side *= k; }
    auto put = [&](int i, int note, float spread, float pan, float gain) {
        s.semi[i] = (float)c.semi[note % c.count]; s.ratio[i] = std::exp2(s.semi[i] / 12); s.spread[i] = spread; const float w = pan * width;
        s.gl[i] = gain * level * std::sqrt(1 - w); s.gr[i] = gain * level * std::sqrt(1 + w);
    };
    if (odd) put(0, 0, 0, 0, centre);
    static const float seven[2][3] = {{-.0195f, -.0629f, -.1100f}, {.0199f, .0622f, .1075f}}; // the original spacing
    for (int r = 0; r < pairs; ++r) { // from the inside out
        const float u = odd ? (r + 1.f) / pairs : (2 * r + 1.f) / (2 * pairs - 1), at = u * 3; const int k = std::min(2, (int)at);
        static const float curve[4] = {0, .0195f, .0629f, .11f}; const float classic = curve[k] + (curve[k + 1] - curve[k]) * (at - k);
        float lo, hi;
        if (shape == Spread::Even || shape == Spread::Random) { hi = .11f * u; lo = -hi; }
        else if (shape == Spread::Tight) { hi = .11f * u * u * u; lo = -hi; }
        else if (n == 7) { lo = seven[0][r]; hi = seven[1][r]; }
        else { lo = -classic * (1 + .011f * (r % 3)); hi = classic * (1 - .013f * (r % 2)); } // slightly uneven, so the beating never lines up
        float pan = pairs == 1 ? .9f : n == 7 ? (r == 0 ? .35f : r == 1 ? .65f : .9f) : .35f + .55f * r / (pairs - 1); if ((pairs - 1 - r) % 2 == 0) pan = -pan; // neighbours on opposite sides
        const float g = !odd && r == 0 ? centre : side; const int a = wholePairs ? r + odd : 2 * r + odd, b = wholePairs ? a : a + 1;
        put(odd + pairs - 1 - r, a, lo, pan, g); put(odd + pairs + r, b, hi, -pan, g);
    }
    for (int i = n; i < kMaxUnison; ++i) { s.semi[i] = s.spread[i] = s.gl[i] = s.gr[i] = 0; s.ratio[i] = 1; }
}
inline float detuneCurve(float d) { return .12f * d + .25f * d * d + .63f * d * d * d * d; } // gentle for most of the knob

} // namespace engine
