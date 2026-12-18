#include <cstdio>
#include <memory>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
static int find(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!strcmp(kPresets[i].name, n)) return i; return 0; }
static VoiceInput note(float st) { VoiceInput v; v.pitchCents = st * 100; v.gainL = v.gainR = .3f; return v; }
static double rms(const std::vector<float>& b, size_t f, size_t n) { double e = 0; for (size_t i = 0; i < n; ++i) e += b[f + i] * b[f + i]; return 20 * log10(sqrt(e / n) + 1e-9); }
int main() { for (const char* p : {"Glide Hook", "Broken Sub", "Slap Groove", "Octave Disco"}) { printf("%-14s", p); for (int keys = 1; keys <= 3; ++keys) { auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(48000); i->loadPreset(find(p)); const float base = kPresets[find(p)].category ? 60 : 36; const float add[3] = {0, 4, 7}; for (int k = 0; k < keys; ++k) i->synth.noteOn(note(base + add[k])); std::vector<float> L(96000), R(L); for (int n = 0; n < 96000; n += 480) i->synth.render(&L[n], &R[n], 480); printf("  %d keys: %6.1f dB (", keys, rms(L, 0, 96000)); for (int q = 0; q < 8; ++q) printf("%.0f ", rms(L, q * 12000, 12000)); printf(")"); } puts(""); } }
