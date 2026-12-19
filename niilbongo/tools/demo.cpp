// Renders one factory kit playing the events read from stdin ("seconds pad velocity" per line, "tempo bpm" first).
// usage: demo <kit index> <out.wav> < events
#include <cstdio>
#include <iostream>
#include <string>
#include "../engine/Drums.h"
#include "../engine/Factory.h"
using namespace nb;
static void wav(const char* path, const std::vector<float>& L, const std::vector<float>& R, int sr) {
    FILE* f = std::fopen(path, "wb"); const int n = (int)L.size(); const int bytes = n * 4;
    auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); }; auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + bytes); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32(sr); u32(sr * 4); u16(4); u16(16); std::fwrite("data", 1, 4, f); u32(bytes);
    const float trim = .794f; // 2 dB down: the limiter holds the samples at -1 dB, and what lies between them stays under full scale as well
    for (int i = 0; i < n; ++i) { int16_t s[2] = {(int16_t)std::lround(std::clamp(L[i] * trim, -1.f, 1.f) * 32767), (int16_t)std::lround(std::clamp(R[i] * trim, -1.f, 1.f) * 32767)}; std::fwrite(s, 2, 2, f); }
    std::fclose(f);
}
int main(int argc, char** argv) {
    const int sr = 48000; static Drums d; d.setSampleRate(sr);
    { std::lock_guard<std::mutex> g(d.edit); d.kit = factoryKit(std::atoi(argv[1])); }
    std::string word; double bpm = 120; std::cin >> word >> bpm; d.setTempo(bpm);
    struct Ev { double t; int pad; float vel; }; std::vector<Ev> ev; Ev e; while (std::cin >> e.t >> e.pad >> e.vel) ev.push_back(e);
    double end = 0; for (auto& x : ev) end = std::max(end, x.t);
    const int n = (int)((end + 5) * sr); /* room for the last cymbal, faded over the final second and a half */ std::vector<float> L(n), R(n); size_t next = 0;
    for (int at = 0; at < n; at += 32) {
        while (next < ev.size() && ev[next].t * sr < at + 32) { d.trigger(ev[next].pad, ev[next].vel); ++next; }
        float* o[2] = {L.data() + at, R.data() + at}; d.render(o, 1, std::min(32, n - at));
    }
    for (int i = 0, tail = (int)(1.5 * sr); i < tail; ++i) { const float g = (float)i / tail; L[n - 1 - i] *= g; R[n - 1 - i] *= g; }
    wav(argv[2], L, R, sr);
}
