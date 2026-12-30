// Plays short phrases on presets for the listening page (1.17), dry of any mixing: just the synth. The score comes on stdin:
//   clip <out.f32> <bpm> <preset, or preset@version>      a version's changes come from the file in SYNTHS117, see dev/bench/versions117.h
//   n <beat> <beats long> <velocity> <key>                a note
//   k <from beat> <to beat> <Setting> <value> <value>     a knob that moves (evenly on the knob itself), values plain as in Presets.h; `Cutoff*` with 1 and 2: from where the sound has it to twice that
//   end <beat> <seconds after it>
//                                                         `Wheel` is the mod wheel, 0 to 1 (1.25)
// 48 kHz stereo floats, on as many cores as there are clips and cores.
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
struct Note { double at, len; float vel, key; }; struct Move { double a, b; int p; float x, y; bool times = false; };
struct Clip { std::string out, preset; double bpm = 128, end = 16, tail = 1.5; std::vector<Note> notes; std::vector<Move> moves; };
static void (*gWatch)(Instrument& i, int64_t at) = nullptr; // tools/film.cpp looks on while a clip plays: after every block, `at` samples in. Nothing it sees changes the sound
static void play(const Clip& c) {
    constexpr int SR = 48000; const int p = versions::preset(c.preset);
    auto ins = std::make_unique<Instrument>(); Synth& s = ins->synth; s.setSampleRate(SR); s.setTempo(c.bpm); s.setMulticore(false); ins->loadPreset(p); versions::put(s, c.preset); std::vector<float> start(NumParams); for (int i = 0; i < NumParams; ++i) start[i] = toReal(i, s.get(i));
    struct Ev { int64_t at; bool on; int n; }; std::vector<Ev> ev; const double beat = 60 / c.bpm * SR, lead = .05 * SR; for (int i = 0; i < (int)c.notes.size(); ++i) { ev.push_back({(int64_t)(lead + c.notes[i].at * beat), true, i}); ev.push_back({(int64_t)(lead + (c.notes[i].at + c.notes[i].len) * beat), false, i}); }
    std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.at != b.at ? a.at < b.at : a.on < b.on; }); const int64_t all = (int64_t)(lead + c.end * beat + c.tail * SR); std::vector<int> voice(c.notes.size(), -1); std::vector<float> o(2 * all), L(64), R(64); size_t e = 0;
    for (int64_t t = 0; t < all;) {
        for (; e < ev.size() && ev[e].at <= t; ++e) { const Note& n = c.notes[ev[e].n]; int& v = voice[ev[e].n]; if (!ev[e].on) { if (v >= 0) s.noteOff(v); continue; } VoiceInput in; in.pitchCents = n.key * 100; in.gainL = in.gainR = .15f + .65f * n.vel * n.vel; in.velocity = n.vel; v = s.noteOn(in); if (v < 0) { s.kill(s.quietest()); v = s.noteOn(in); } }
        for (auto& m : c.moves) { const double b = (t - lead) / beat; if (b < m.a - .001 || b > m.b + .05) continue; const float u = (float)std::clamp((b - m.a) / std::max(1e-6, m.b - m.a), 0., 1.); if (m.p < 0) { s.setWheel(m.x + (m.y - m.x) * u); continue; } const float own = m.times ? start[m.p] : 1, x = toNorm(m.p, m.x * own), y = toNorm(m.p, m.y * own); s.set(m.p, x + (y - x) * u); }
        int n = (int)std::min<int64_t>(64, all - t); if (e < ev.size()) n = (int)std::min<int64_t>(n, std::max<int64_t>(1, ev[e].at - t)); s.setTransport(true, (t - lead) / beat); s.render(L.data(), R.data(), n); for (int i = 0; i < n; ++i) { o[2 * (t + i)] = L[i]; o[2 * (t + i) + 1] = R[i]; } t += n; if (gWatch) gWatch(*ins, t);
    }
    FILE* f = fopen(c.out.c_str(), "wb"); fwrite(o.data(), 4, o.size(), f); fclose(f);
}
int main() {
    std::vector<Clip> clips; std::string l; while (std::getline(std::cin, l)) { std::stringstream s(l); std::string w; s >> w; if (w == "clip") { Clip c; s >> c.out >> c.bpm; std::getline(s >> std::ws, c.preset); clips.push_back(c); } else if (clips.empty()) continue; else if (w == "n") { Note n; s >> n.at >> n.len >> n.vel >> n.key; clips.back().notes.push_back(n); } else if (w == "k") { Move m; std::string p; s >> m.a >> m.b >> p >> m.x >> m.y; if (p.back() == '*') { m.times = true; p.pop_back(); } m.p = p == "Wheel" ? -1 : versions::setting(p); clips.back().moves.push_back(m); } else if (w == "end") s >> clips.back().end >> clips.back().tail; }
    std::atomic<int> next{0}; std::vector<std::thread> th; for (int i = 0; i < std::max(1, (int)std::min<size_t>(std::thread::hardware_concurrency(), clips.size())); ++i) th.emplace_back([&] { for (int k; (k = next++) < (int)clips.size();) play(clips[k]); }); for (auto& t : th) t.join();
}
