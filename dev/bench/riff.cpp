// One guitar phrase through one preset, dry (no delay, no reverb), and optionally the guitar's own output before the amp and the
// speaker, for comparing with recordings of a real player (dev/bench/riffcmp.py).
//   g++ -std=c++17 -O2 -w -DTAPPARSAW_BENCH -I. dev/bench/riff.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/riff
//   [GUITAR_DI=1] /tmp/riff <out.wav> "<phrase>" "<preset>" [bars] [key] [Parameter=value ...]     mono, 44.1 kHz, float
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
int main(int argc, char** argv) {
    if (argc < 4) return 1;
    int c = -1, pr = -1; for (int i = 0; i < kNumChops; ++i) if (!std::strcmp(kChops[i].name, argv[2])) c = i; for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, argv[3])) pr = i;
    if (c < 0 || pr < 0) { std::printf("no such phrase or preset\n"); return 1; }
    const int bars = argc > 4 ? std::atoi(argv[4]) : 4, key = argc > 5 ? std::atoi(argv[5]) : 4; const bool di = std::getenv("GUITAR_DI"); const double sr = 44100, bpm = kChops[c].bpm;
    auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(pr); ins->synth.setTempo(bpm); ins->synth.set(SeqOn, 0);
    for (int p : {(int)RvMix, (int)DlMix}) ins->synth.set((Param)p, 0); if (di) for (int p : {(int)DistMix, (int)EOn, (int)CMix}) ins->synth.set((Param)p, 0);
    for (int a = 6; a < argc; ++a) { const char* q = std::strchr(argv[a], '='); if (!q) continue; const std::string nm(argv[a], q - argv[a]); int hit = -1; for (int i = 0; i < NumParams; ++i) if (nm == kParams[i].id) hit = i; if (hit < 0) std::printf("no parameter %s\n", nm.c_str()); else ins->synth.set((Param)hit, toNorm((Param)hit, (float)std::atof(q + 1))); }
    ChopSettings cs; cs.on = 1; cs.chop = c; cs.seed = 19; ins->synth.setChops(cs); ins->synth.setTransport(true, 0);
    VoiceInput v; v.pitchCents = 100.f * (48 + key); v.gainL = v.gainR = .7f; v.velocity = .8f; const int k = ins->synth.noteOn(v);
    const long total = (long)(bars * 240 / bpm * sr); std::vector<float> L(total + 256), R(total + 256);
    for (long i = 0; i < total; i += 256) { ins->synth.setTransport(true, i / sr * bpm / 60); ins->synth.render(&L[i], &R[i], 256); } (void)k;
    std::vector<float> m(total); for (long i = 0; i < total; ++i) m[i] = .5f * (L[i] + R[i]);
    FILE* o = std::fopen(argv[1], "wb"); if (!o) return 1; const uint32_t bytes = total * 4, rate = 44100, br = rate * 4, sz = 36 + bytes, fl = 16; const uint16_t fmt = 3, ch = 1, al = 4, bits = 32;
    std::fwrite("RIFF", 1, 4, o); std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); std::fwrite(&fl, 4, 1, o); std::fwrite(&fmt, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&rate, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o); std::fwrite(m.data(), 4, total, o); std::fclose(o);
}
