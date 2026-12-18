#define main bmain
#include "b.cpp"
#undef main
int main() { auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); i->loadPreset(find("Wobble Eighth")); for (int k = 0; k < 24; ++k) s.set(CPush + k, toNorm(CPush + k, kCompStyles[2].v[k])); s.set(SeqOn, 1);
 for (int mm = 0; mm < 3; ++mm) { s.set(MMode, mm / 2.f); s.noteOn(note(57)); float L[256], R[256]; for (int k = 0; k < 140; ++k) { s.render(L, R, 256); if (k % 35 == 34) { float m = 0; for (float x : L) m = std::max(m, fabsf(x)); printf("morph %d out %.3f level %.1f %.1f %.1f change %.1f\n", mm, m, (float)s.compressor().level[0], (float)s.compressor().level[1], (float)s.compressor().level[2], (float)s.compressor().moved[1]); } } } }
