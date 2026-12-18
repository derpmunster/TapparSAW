#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include <fstream>
#include <unistd.h>
#include "engine/Instrument.h"
using namespace engine;
static int find(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!strcmp(kPresets[i].name, n)) return i; return 0; }
static long rss() { long a, b; std::ifstream("/proc/self/statm") >> a >> b; return b * 4; }
static VoiceInput note(float st) { VoiceInput v; v.pitchCents = st * 100; v.gainL = v.gainR = .3f; return v; }
static double cpu(int notes, std::initializer_list<std::pair<int, float>> set, int pre = 0) {
    auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(48000); i->loadPreset(pre); for (auto& p : set) i->synth.set(p.first, toNorm(p.first, p.second)); i->synth.setMulticore(false);
    for (int n = 0; n < notes; ++n) i->synth.noteOn(note(40 + n * 2)); float L[256], R[256]; for (int k = 0; k < 200; ++k) i->synth.render(L, R, 256);
    double best = 1e9; for (int t = 0; t < 5; ++t) { auto a = std::chrono::steady_clock::now(); for (int k = 0; k < 375; ++k) i->synth.render(L, R, 256); best = std::min(best, std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count()); } return best * 50; }
int main(int c, char** v) {
    printf("sizeof Synth %zu KB, Voice %zu B, Patch %zu B\n", sizeof(Synth) / 1024, sizeof(Voice), sizeof(Patch));
    { long a = rss(); std::vector<std::unique_ptr<Instrument>> q; for (int i = 0; i < 20; ++i) { q.push_back(std::make_unique<Instrument>()); q.back()->synth.setSampleRate(48000); } long b = rss(); std::vector<float> L(48000), R(L); for (auto& i : q) { i->synth.noteOn(note(60)); i->synth.render(L.data(), R.data(), 48000); } printf("memory per plugin: %.2f MB loaded, %.2f MB after playing\n", (b - a) / 20480., (rss() - a) / 20480.); }
    printf("%% of one core, 8 notes: saw %.2f  square %.2f  triangle %.2f  drawn %.2f  saw+osc2 %.2f  no stack %.2f\n", cpu(8, {}), cpu(8, {{O1Wave, 1}}), cpu(8, {{O1Wave, 2}}), cpu(8, {{O1Wave, 3}}), cpu(8, {{O2Level, .8f}}), cpu(8, {{O1Level, 0}}));
    printf("1 note %.2f, 0 notes after tail start %.2f, Stadium Lead 8 notes %.2f, ladder %.2f, state %.2f\n", cpu(1, {}), cpu(0, {}), cpu(8, {}, find("Stadium Lead")), cpu(8, {{FType, 4}}), cpu(8, {{FType, 8}}));
    if (c > 1) { std::ofstream f(v[1], std::ios::binary); std::vector<float> L(48000), R(L); for (int p = 0; p < kNumPresets; ++p) { auto i = std::make_unique<Instrument>(); i->synth.setSampleRate(48000); i->loadPreset(p); int a = i->synth.noteOn(note(kPresets[p].category ? 60 : 36)), b = i->synth.noteOn(note(kPresets[p].category ? 67 : 43)); i->synth.render(L.data(), R.data(), 36000); i->synth.noteOff(a); i->synth.noteOff(b); i->synth.render(L.data() + 36000, R.data() + 36000, 12000); f.write((char*)L.data(), 192000); f.write((char*)R.data(), 192000); } }
}
