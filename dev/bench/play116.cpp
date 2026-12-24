// 1.16: plays an event file (tools/pieces_116.py) on a preset, as a player would have it: a key let go under the pedal rings until the pedal comes up, and with no voice free the oldest note makes room, as in the plugins.
//   g++ -std=c++17 -O3 -march=native -ffast-math -w dev/bench/play116.cpp engine/{Imprints,Bodies,AudioFile}.cpp -lpthread -o /tmp/play116
//   [SET="53=0"] [PATTERN=1: what the preset plays by itself] /tmp/play116 "<preset>" <events.txt> <out.wav> [seconds after the last event, 3]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "../../engine/Instrument.h"
using namespace engine;
struct Event { double at; std::string what; int key; float vel; };
int main(int argc, char** argv) {
    if (argc < 4) { std::puts("play116 <preset> <events.txt> <out.wav> [seconds after the last event]"); return 1; }
    int p = 0; while (p < kNumPresets && std::strcmp(kPresets[p].name, argv[1])) ++p; if (p == kNumPresets) { std::printf("no preset %s\n", argv[1]); return 1; }
    std::vector<Event> ev; { std::FILE* f = std::fopen(argv[2], "r"); if (!f) return 1; double t; char w[16]; int k; float v; while (std::fscanf(f, "%lf %15s %d %f", &t, w, &k, &v) == 4) ev.push_back({t, w, k, v}); std::fclose(f); }
    auto ins = std::make_unique<Instrument>(); ins->loadPreset(p); Synth& s = ins->synth; const double sr = 48000; s.setSampleRate(sr); if (!std::getenv("PATTERN")) { s.set(SeqOn, 0); ChopSettings none; none.on = 0; s.setChops(none); } else if (s.chops().on) s.setTempo(kChops[s.chops().chop].bpm); // its own lick or piano part, at the tempo it was written in
    if (const char* set = std::getenv("SET")) { std::stringstream q(set); std::string one; while (q >> one) { const size_t e = one.find('='); if (e != std::string::npos) { const int id = std::atoi(one.c_str()); s.set(id, toNorm(id, (float)std::atof(one.c_str() + e + 1))); } } }
    const long total = (long)((ev.empty() ? 0 : ev.back().at) * sr + (argc > 4 ? std::atof(argv[4]) : 3) * sr); std::vector<float> L(total + 64), R(total + 64); { std::vector<float> a(4800), b(4800); s.render(a.data(), b.data(), 4800); }
    struct Key { int key; bool held, hung; }; std::vector<Key> keys(Synth::kVoices, Key{-1, false, false}); bool pedal = false; size_t at = 0;
    for (long i = 0; i < total;) {
        for (; at < ev.size() && (long)(ev[at].at * sr) <= i; ++at) { const Event& e = ev[at];
            if (e.what == "on") { VoiceInput v; v.pitchCents = e.key * 100.f; v.gainL = v.gainR = .15f + .65f * e.vel * e.vel; v.velocity = e.vel; int id = s.noteOn(v); if (id < 0) { s.kill(s.quietest()); id = s.noteOn(v); } if (id >= 0) keys[id] = {e.key, true, false}; }
            else if (e.what == "off") { for (int id = 0; id < Synth::kVoices; ++id) if (keys[id].held && keys[id].key == e.key) { keys[id].held = false; if (pedal) keys[id].hung = true; else s.noteOff(id); break; } }
            else if (e.what == "pedal") { pedal = e.key != 0; s.setPedal(pedal); if (!pedal) for (int id = 0; id < Synth::kVoices; ++id) if (keys[id].hung) { keys[id].hung = false; s.noteOff(id); } } }
        const long next = at < ev.size() ? std::min(total, std::max(i + 1, (long)(ev[at].at * sr) + 1)) : total; const int n = (int)std::min<long>(64, next - i); s.render(&L[i], &R[i], n); i += n;
    }
    std::FILE* o = std::fopen(argv[3], "wb"); if (!o) return 1; const uint32_t n = (uint32_t)total, bytes = n * 8, rate = 48000, br = rate * 8, sz = 36 + bytes, fl = 16; const uint16_t fmt = 3, ch = 2, al = 8, bits = 32;
    std::fwrite("RIFF", 1, 4, o); std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); std::fwrite(&fl, 4, 1, o); std::fwrite(&fmt, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&rate, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) { std::fwrite(&L[i], 4, 1, o); std::fwrite(&R[i], 4, 1, o); } std::fclose(o); return 0;
}
