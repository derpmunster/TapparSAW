// pn "<preset>" <morph+1 or -1 keep> <note> <vel> <secs> out.wav [Param=value ...]   (key up 1 s before the end)
#include <cstdio>
#include <cstring>
#include <cmath>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
int main(int argc, char** argv) {
  int pi = 0; for (int p = 0; p < kNumPresets; ++p) if (!std::strcmp(kPresets[p].name, argv[1])) pi = p;
  auto ins = std::make_unique<Instrument>(); auto& s = ins->synth; s.setSampleRate(48000); s.setTempo(120); ins->loadPreset(pi);
  const int morph = atoi(argv[2]); if (morph > 0) s.imprint.set(builtInImprint(morph - 1));
  for (int a = 7; a < argc; ++a) { std::string t = argv[a]; auto e = t.find('='); std::string k = t.substr(0, e); float val = std::stof(t.substr(e + 1));
    for (int p = 0; p < NumParams; ++p) if (k == std::to_string(p)) s.set(p, toNorm(p, val)); }
  const float secs = std::stof(argv[5]); const int N = (int)(secs * 48000);
  std::vector<float> L(N), R(N); VoiceInput v; v.pitchCents = 100.f * std::stof(argv[3]); v.gainL = v.gainR = 1; v.velocity = std::stof(argv[4]);
  s.render(L.data(), R.data(), 960); const int id = s.noteOn(v); const int up = std::max(0, N - 48000);
  s.render(L.data(), R.data(), up); s.noteOff(id); s.render(L.data() + up, R.data() + up, N - up);
  FILE* f = fopen(argv[6], "wb"); auto w32 = [&](uint32_t x) { fwrite(&x, 4, 1, f); }; auto w16 = [&](uint16_t x) { fwrite(&x, 2, 1, f); };
  fwrite("RIFF", 1, 4, f); w32(36 + N * 4); fwrite("WAVEfmt ", 1, 8, f); w32(16); w16(1); w16(2); w32(48000); w32(48000 * 4); w16(4); w16(16); fwrite("data", 1, 4, f); w32(N * 4);
  for (int i = 0; i < N; ++i) for (float x : {L[i], R[i]}) { int q = (int)std::lround(std::clamp(x, -1.f, 1.f) * 32767); w16((uint16_t)(int16_t)q); }
  fclose(f);
}
