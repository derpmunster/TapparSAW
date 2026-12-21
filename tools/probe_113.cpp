// The fixed probe set of the 1.13 guitar run (dev/LEDGER-113.md): the same clips rendered from every commit so the numbers compare.
//   g++ -std=c++17 -O2 -w tools/probe_113.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/probe && /tmp/probe <dir> [notes|chords|parts]
// notes:  four presets x three velocities, E4 held 1 s then let go (reverb and delay off): n_<preset>_<vel>.wav
// chords: six presets, an open E chord strummed at 12 ms a string, held 1.5 s then let go: c_<preset>.wav
// parts:  the ten styles x four roles, each phrase alone for 8 bars on the reel's preset, as the reel plays it: p_<style>_<role>.wav
// tools/probe_113.py measures the files. Every clip is written 6 dB down so that nothing clips in the 16-bit file (the peaks read 0.5 for 1.0).
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "../engine/Instrument.h"
using namespace engine;
static int preset(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::printf("no preset %s\n", n); return 0; }
static int chop(const std::string& n) { for (int i = 0; i < kNumChops; ++i) if (n == kChops[i].name) return i; std::printf("no phrase %s\n", n.c_str()); return 0; }
static void wav(const std::string& f, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(f.c_str(), "wb"); const uint32_t n = (uint32_t)L.size(), bytes = n * 4, sr = 48000, br = sr * 4; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, o); const uint32_t sz = 36 + bytes; std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); const uint32_t fl = 16; std::fwrite(&fl, 4, 1, o);
    std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&sr, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i] * .5f, R[i] * .5f}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
static std::string slug(std::string s) { for (char& c : s) if (c == ' ' || c == '/') c = '_'; return s; }
struct Ev { double t; int note; float vel; bool on; };
static void play(Instrument& ins, const std::vector<Ev>& ev, double total, std::vector<float>& L, std::vector<float>& R) {
    const double sr = 48000; const long N = (long)(total * sr); L.assign(N, 0); R.assign(N, 0); std::vector<std::pair<int, int>> held;
    for (long i = 0; i < N; i += 128) { const double t = i / sr;
        for (const Ev& e : ev) if (e.t >= t && e.t < t + 128 / sr) { if (e.on) { VoiceInput v; v.pitchCents = 100.f * e.note; v.gainL = v.gainR = .7f; v.velocity = e.vel; held.push_back({e.note, ins.synth.noteOn(v)}); } else for (auto it = held.begin(); it != held.end(); ++it) if (it->first == e.note) { ins.synth.noteOff(it->second); held.erase(it); break; } }
        ins.synth.render(&L[i], &R[i], (int)std::min<long>(128, N - i)); }
}
int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "/tmp/probe"; const std::string what = argc > 2 ? argv[2] : "all"; const double sr = 48000; std::vector<float> L, R;
    if (what == "all" || what == "notes") for (const char* nm : {"Nylon Guitar", "Steel Guitar", "Humbucker Clean", "Overdriven Lead"}) for (float vel : {.3f, .6f, .9f}) {
        auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(preset(nm)); ins->synth.set(SeqOn, 0); ins->synth.set(RvMix, 0); ins->synth.set(DlMix, 0); ins->synth.setTempo(100);
        play(*ins, {{.05, 64, vel, true}, {1.05, 64, vel, false}}, 2.5, L, R); char f[64]; std::snprintf(f, sizeof f, "n_%s_%.0f.wav", slug(nm).c_str(), vel * 10); wav(dir + "/" + f, L, R); }
    if (what == "all" || what == "chords") for (const char* nm : {"Nylon Guitar", "Steel Guitar", "Campfire Strum", "Humbucker Clean", "Crunch Rhythm", "Jazz Box Ballad"}) {
        auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(preset(nm)); ins->synth.set(SeqOn, 0); ins->synth.set(RvMix, 0); ins->synth.set(DlMix, 0); ins->synth.setTempo(100);
        std::vector<Ev> ev; const int E[6] = {40, 47, 52, 56, 59, 64}; for (int s = 0; s < 6; ++s) { ev.push_back({.05 + .012 * s, E[s], .8f - .03f * s, true}); ev.push_back({1.55 + .012 * s, E[s], 0, false}); }
        play(*ins, ev, 3.0, L, R); wav(dir + "/c_" + slug(nm) + ".wav", L, R); }
    if (what == "all" || what == "parts") {
        struct Part { const char* role; const char* sound; }; struct Song { const char* style; const char* set; int key; std::vector<Part> parts; };
        const std::vector<Song> songs = {
            {"Heavy metal", "Granite", 4, {{"Chords", "Metal Rhythm"}, {"Arp", "Palm Mute Chug"}, {"Lead", "Overdriven Lead"}, {"Bass", "Driven Bass Guitar"}}},
            {"Hard rock", "Renegade", 9, {{"Chords", "Crunch Rhythm"}, {"Arp", "Humbucker Clean"}, {"Lead", "Overdriven Single Coil"}, {"Bass", "Fingered Electric Bass"}}},
            {"Country", "Steelwork", 7, {{"Chords", "Campfire Strum"}, {"Arp", "Steel Fingerpicked"}, {"Lead", "Country Twang"}, {"Bass", "Pick Electric Bass"}}},
            {"Punk", "Backroad", 4, {{"Chords", "Punk Downstrokes"}, {"Arp", "Palm Muted Clean"}, {"Lead", "Garage Fuzz"}, {"Bass", "Bright Pick Bass"}}},
            {"Jazz", "Smokehouse", 5, {{"Chords", "Jazz Comping"}, {"Arp", "Jazz Box Ballad"}, {"Lead", "Jazz Lead"}, {"Bass", "Flatwound Bass"}}},
            {"Soul", "Tallow", 2, {{"Chords", "Neo Soul Clean"}, {"Arp", "Nylon Guitar"}, {"Lead", "Compressed Clean"}, {"Bass", "Fingered Electric Bass"}}},
            {"Blues", "Pebble", 9, {{"Chords", "Parlour Blues"}, {"Arp", "Parlour Fingerstyle"}, {"Lead", "Blues Lead"}, {"Bass", "Flatwound Bass"}}},
            {"House", "Creole", 9, {{"Chords", "Funk Single Coil"}, {"Arp", "Nylon Guitar"}, {"Lead", "Deep House Guitar"}, {"Bass", "Octave Bass Guitar"}}},
            {"Pop", "Ultraviolet", 0, {{"Chords", "Steel Guitar"}, {"Arp", "Twelve String"}, {"Lead", "Indie Jangle"}, {"Bass", "Pick Electric Bass"}}},
            {"Ambient", "Freefall", 2, {{"Chords", "Ambient Clean"}, {"Arp", "Steel Fingerpicked"}, {"Lead", "Clean Delay Lead"}, {"Bass", "Fretless Guitar Bass"}}},
        };
        for (const Song& s : songs) for (const Part& p : s.parts) {
            const int c = chop(std::string(s.set) + " " + p.role); const ChopInfo& info = kChops[c]; const double bpm = info.bpm; const int bars = info.bars * std::max(1, 8 / info.bars);
            const long body = std::lround(bars * 4 * 60 / bpm * sr), total = body + (long)(2.0 * sr); L.assign(total, 0); R.assign(total, 0);
            auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(preset(p.sound)); ins->synth.setTempo(bpm); ins->synth.set(SeqOn, 0);
            ChopSettings cs; cs.on = 1; cs.chop = c; cs.seed = 19; ins->synth.setChops(cs); ins->synth.setTransport(true, 0);
            VoiceInput v; v.pitchCents = 100.f * (48 + s.key); v.gainL = v.gainR = .7f; v.velocity = .8f; const int k = ins->synth.noteOn(v);
            auto run = [&](long from, long to) { for (long i = from; i < to; i += 512) { const int n = (int)std::min<long>(512, to - i); ins->synth.setTransport(true, i / sr * bpm / 60); ins->synth.render(&L[i], &R[i], n); } };
            run(0, body); ins->synth.noteOff(k); run(body, total);
            wav(dir + "/p_" + slug(s.style) + "_" + p.role + ".wav", L, R); std::printf("%s %s: %s on %s, %d bars at %.0f BPM\n", s.style, p.role, info.name, p.sound, bars, bpm);
        }
    }
}
