// The 1.16 reel: plays every line of tools/reel_116.txt (tools/reel_116.py puts them in order, levels them and writes the timings; dev/reel.sh runs both).
//   g++ -std=c++17 -O2 -w tools/reel_116.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/reel116
//   /tmp/reel116 <directory> [another list like reel_116.txt]      (from the repository's root; the pianist's pieces come from tools/pieces_116.py)
// Every sound is a preset as it opens, no Flair.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include "../engine/Instrument.h"
using namespace engine;
static const double sr = 48000;
struct Part { std::string sound, plays; float db; int from = 0; bool opens = false; }; // `from`: the bar it joins the band in; `opens`: its cutoff rises slowly from bar to bar
struct Section { std::string label, file; int bars; bool fades; std::vector<Part> parts; };
struct Sound { std::vector<float> L, R; };
static std::string trim(const std::string& s) { const size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' '); return a == std::string::npos ? "" : s.substr(a, b - a + 1); }
static std::vector<std::string> split(const std::string& s, const std::string& by) { std::vector<std::string> o; size_t a = 0, b; while ((b = s.find(by, a)) != std::string::npos) { o.push_back(trim(s.substr(a, b - a))); a = b + by.size(); } o.push_back(trim(s.substr(a))); return o; }
static int preset(const std::string& n) { for (int i = 0; i < kNumPresets; ++i) if (n == kPresets[i].name) return i; return -1; }
static int chop(const std::string& n) { for (int i = 0; i < kNumChops; ++i) if (n == kChops[i].name) return i; return -1; }
static int phraseOf(const Part& p) { return chop(p.plays == "own" ? p.sound : p.plays); } // -1: the preset's own pattern of steps
static bool isPiece(const Part& p) { return !p.plays.compare(0, 6, "piece "); }

static void clear(Synth& s) { s.set(Volume, toNorm(Volume, toReal(Volume, s.get(Volume)) - 9)); } // 9 dB softer, so that no stroke reaches the synth's own ceiling: tools/reel_116.py levels every sound anyway
// A phrase, a lick, a part or the preset's own pattern, from one held key. It goes on into the next bar: there it ends on that bar's first stroke, or fades out over the bar.
static Sound held(const Part& p, int bars, double bpm, bool fades) {
    const double beat = 60 / bpm * sr, line = bars * 4 * beat; const int c = phraseOf(p);
    auto play = [&](double off, double seconds, Sound* o) { // with no sound to fill: the moment before the second stroke after the line
        auto ins = std::make_unique<Instrument>(); Synth& s = ins->synth; s.setSampleRate(sr); ins->loadPreset(preset(p.sound)); clear(s); s.setTempo(bpm);
        if (p.plays != "own") { s.set(SeqOn, 0); ChopSettings cs; cs.on = 1; cs.chop = c; cs.seed = 19; s.setChops(cs); }
        const long end = (long)off, total = end + (long)(seconds * sr); std::vector<float> l(256), r(256); if (o) o->L.assign(total, 0), o->R.assign(total, 0); const long start = (long)(p.from * 4 * beat); const double cut = toReal(Cutoff, s.get(Cutoff)); s.setTransport(true, start / beat);
        VoiceInput v; v.pitchCents = 100.f * (c < 0 ? 36 : 48 + kChops[c].root); v.gainL = v.gainR = .7f; v.velocity = .8f; const int id = s.noteOn(v); bool on = true; double first = -1, last = 0; long had = 0;
        for (long i = start; i < total;) { if (p.opens) s.set(Cutoff, toNorm(Cutoff, (float)(cut * std::pow(2., -.3 + 1.6 * (1 - std::cos(3.14159 * std::min(1., i / line))))))); if (on && i >= end) { s.noteOff(id); on = false; } const int n = (int)std::min<long>(i > line - beat ? 48 : 256, (on ? end : total) - i); s.setTransport(true, i / beat); std::fill(l.begin(), l.end(), 0.f); std::fill(r.begin(), r.end(), 0.f); s.render(l.data(), r.data(), n);
            if (o) std::copy_n(l.begin(), n, o->L.begin() + i), std::copy_n(r.begin(), n, o->R.begin() + i); i += n; const long now = s.phraseStrokes(); if (now != had && i > line) { if (first < 0) first = i; else if (i > first + .045 * sr && !o) return (double)i - n; } had = now; last = i; }
        return last; };
    Sound o; if (fades) { play(line + 4 * beat, 0, &o); const long n = (long)o.L.size(), from = (long)line; for (long i = from; i < n; ++i) { const float g = (float)std::pow(10., -2.2 * (i - from) / (n - from)); o.L[i] *= g; o.R[i] *= g; } return o; }
    play(c < 0 ? line + .5 * beat : std::max(line + .08 * sr, play(line + beat, 0, nullptr) - .01 * sr), 1.8, &o); return o;
}
// a written piece, as dev/bench/play116.cpp plays it: a key let go under the pedal rings until the pedal comes up, and with no voice free the oldest note makes room, as in the plugins
static Sound piece(const Part& p, const std::string& dir) {
    struct Event { double at; std::string what; int key; float vel; }; std::vector<Event> ev; std::string name = p.plays.substr(6); std::replace(name.begin(), name.end(), ' ', '_');
    std::ifstream f(dir + "/" + name + ".txt"); for (Event e; f >> e.at >> e.what >> e.key >> e.vel;) ev.push_back(e);
    auto ins = std::make_unique<Instrument>(); Synth& s = ins->synth; s.setSampleRate(sr); ins->loadPreset(preset(p.sound)); clear(s); s.set(SeqOn, 0); ChopSettings none; none.on = 0; s.setChops(none);
    const long total = ev.empty() ? 0 : (long)((ev.back().at + 2.5) * sr); Sound o; o.L.resize(total + 64); o.R.resize(total + 64); struct Key { int key; bool held, hung; }; std::vector<Key> keys(Synth::kVoices, Key{-1, false, false}); bool pedal = false; size_t at = 0;
    for (long i = 0; i < total;) {
        for (; at < ev.size() && (long)(ev[at].at * sr) <= i; ++at) { const Event& e = ev[at];
            if (e.what == "on") { VoiceInput v; v.pitchCents = e.key * 100.f; v.gainL = v.gainR = .15f + .65f * e.vel * e.vel; v.velocity = e.vel; int id = s.noteOn(v); if (id < 0) { s.kill(s.quietest()); id = s.noteOn(v); } if (id >= 0) keys[id] = {e.key, true, false}; }
            else if (e.what == "off") { for (int id = 0; id < Synth::kVoices; ++id) if (keys[id].held && keys[id].key == e.key) { keys[id].held = false; if (pedal) keys[id].hung = true; else s.noteOff(id); break; } }
            else { pedal = e.key != 0; s.setPedal(pedal); if (!pedal) for (int id = 0; id < Synth::kVoices; ++id) if (keys[id].hung) { keys[id].hung = false; s.noteOff(id); } } }
        const long next = at < ev.size() ? std::min(total, std::max(i + 1, (long)(ev[at].at * sr) + 1)) : total; const int n = (int)std::min<long>(64, next - i); s.render(&o.L[i], &o.R[i], n); i += n;
    }
    return o;
}
static void render(const std::string& dir, const Section& s) {
    const int first = isPiece(s.parts[0]) ? -1 : phraseOf(s.parts[0]); const double bpm = first < 0 ? 126 : kChops[first].bpm; Sound mix;
    for (const Part& p : s.parts) {
        const Sound o = isPiece(p) ? piece(p, dir) : held(p, s.bars, bpm, s.fades); const size_t n = o.L.size(); mix.L.resize(std::max(mix.L.size(), n)); mix.R.resize(std::max(mix.R.size(), n)); double e = 0; for (size_t i = 0; i < n; ++i) e += .5 * (o.L[i] * o.L[i] + o.R[i] * o.R[i]);
        const float g = s.parts.size() < 2 ? 1.f : (float)std::pow(10., (p.db - 18 - 10 * std::log10(e / (n - p.from * 4 * 60 / bpm * sr) + 1e-12)) / 20); for (size_t i = 0; i < n; ++i) { mix.L[i] += g * o.L[i]; mix.R[i] += g * o.R[i]; }
    }
    const size_t n = mix.L.size(), fade = std::min(n, (size_t)(.9 * sr)); for (size_t i = n - fade; i < n; ++i) { const float g = (float)(n - i) / fade; mix.L[i] *= g; mix.R[i] *= g; }
    std::ofstream f(dir + "/" + s.file, std::ios::binary); for (size_t i = 0; i < n; ++i) { const float x[2] = {mix.L[i], mix.R[i]}; f.write((const char*)x, 8); }
}
int main(int argc, char** argv) {
    if (argc < 2) return 1;
    const std::string dir = argv[1]; if (std::system(("python3 tools/pieces_116.py \"" + dir + "\" > /dev/null").c_str())) { std::puts("!! no pieces"); return 1; }
    std::ifstream in(argc > 2 ? argv[2] : "tools/reel_116.txt"); std::ofstream list(dir + "/reel.txt"); std::vector<Section> all; std::string l; int bad = 0;
    while (std::getline(in, l)) {
        l = trim(l); if (l.empty() || l[0] == '#') continue;
        if (!l.compare(0, 3, "== ")) { list << "\t" << l.substr(3) << "\n"; continue; }
        const auto a = split(l, "|"); if (a.size() != 4) { std::printf("!! %s\n", l.c_str()); ++bad; continue; }
        Section s; s.label = a[0]; s.bars = std::atoi(a[3].c_str()); s.fades = a[3].find("fade") != std::string::npos; char id[16]; std::snprintf(id, sizeof id, "%02d.f32", (int)all.size() + 1); s.file = id;
        if (a[2].empty()) for (const auto& b : split(a[1], " + ")) { const auto c = split(b, ","); if (c.size() >= 3) s.parts.push_back({c[0], c[1], (float)std::atof(c[2].c_str()), c.size() > 3 ? std::atoi(c[3].c_str()) : 0, c.size() > 4 && c[4] == "opens"}); }
        else s.parts.push_back({a[1], a[2], 0});
        for (const Part& p : s.parts) if (preset(p.sound) < 0 || (!isPiece(p) && p.plays != "own" && chop(p.plays) < 0)) { std::printf("!! %s: %s\n", p.sound.c_str(), p.plays.c_str()); ++bad; }
        list << s.file << "\t" << s.label << "\n"; all.push_back(s);
    }
    list.close(); if (bad || all.empty()) return 1;
    std::atomic<int> next{0}; std::vector<std::thread> crew; for (int t = 0; t < 3; ++t) crew.emplace_back([&] { for (int i; (i = next++) < (int)all.size();) render(dir, all[i]); }); for (auto& t : crew) t.join();
    std::printf("%d sections\n", (int)all.size());
}
