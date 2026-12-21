// One note on a preset through its effects (1.12 round 5, kept for the 1.13 ledger): the electric chain against amped recordings.
//   g++ -std=c++17 -O2 -w -I. dev/bench/ampnote.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/ampnote
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
static int preset(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::printf("no preset %s\n", n); return 0; }
static void wav(const char* path, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(path, "wb"); const uint32_t n = L.size(), sr = 48000, bytes = n * 4; const uint16_t pcm = 1, ch = 2, bits = 16, al = 4; const uint32_t br = sr * 4, fl = 16, size = 36 + bytes;
    std::fwrite("RIFF", 1, 4, o); std::fwrite(&size, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); std::fwrite(&fl, 4, 1, o); std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&sr, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
// ampnote "<preset>" <note> <seconds> out.wav [fx] [Param=value ...]: one note on a preset through its effects (reverb and delay off unless "fx");
// DistType=20 DistDrive=.6 DistTone=.7 DistMix=1 Cutoff=11000 override the preset (real values, the type as its index).
int main(int argc, char** argv) {
    const double sr = 48000; const char* nm = argv[1]; const int note = atoi(argv[2]); const double secs = atof(argv[3]); const bool fx = argc > 5 && !std::strcmp(argv[5], "fx");
    auto param = [](const char* n) { static const std::pair<const char*, int> names[] = {{"DistType", DistType}, {"DistDrive", DistDrive}, {"DistTone", DistTone}, {"DistMix", DistMix}, {"Cutoff", Cutoff}, {"O1Oct", O1Oct}, {"Ins1", Ins1}, {"Ins2", Ins2}, {"Ins3", Ins3}, {"Ins4", Ins4}, {"Ins5", Ins5}, {"Ins6", Ins6}}; for (auto& x : names) if (!std::strcmp(x.first, n)) return x.second; return -1; };
    auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(preset(nm)); ins->synth.set(SeqOn, 0); if (!fx) { ins->synth.set(RvMix, 0); ins->synth.set(DlMix, 0); ins->synth.set(ChMix, 0); }
    for (int i = 5; i < argc; ++i) { char nm[32]; float val; if (std::sscanf(argv[i], "%31[^=]=%f", nm, &val) == 2) { const int p = param(nm); if (p >= 0) ins->synth.set(p, toNorm(p, val)); else std::printf("no parameter %s\n", nm); } }
    const long total = (long)(secs * sr), hold = total - (long)sr; std::vector<float> L(total), R(total);
    VoiceInput v; v.pitchCents = 100.f * note; v.gainL = v.gainR = .7f; v.velocity = .7f; const int k = ins->synth.noteOn(v);
    for (long i = 0; i < total; i += 256) { if (i >= hold && i < hold + 256) ins->synth.noteOff(k); const int n = (int)std::min<long>(256, total - i); ins->synth.render(&L[i], &R[i], n); }
    wav(argv[4], L, R);
}
