// The 1.13 guitar reel's sections (tools/reel_113.py puts them in order, levels them and writes the timings).
//   g++ -std=c++17 -O2 -w tools/reel_113.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/reel113
//   /tmp/reel113 <directory> sounds|styles|pairs
// "pairs" also builds and runs in a 1.12.0 checkout: the same phrases and presets there are the "before".
// Every sound is a preset as it opens, no Flair, nothing added but the levels between the parts.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "../engine/Instrument.h"
using namespace engine;
struct Part { const char* phrase; const char* sound; float db; int from = 0, to = 99; int amp = -1; }; // the phrase's full name, the preset, its loudness, the bars it plays in, a Distortion Type of its own
struct Section { std::string file, label; int bars, key; std::vector<Part> parts; };
static int preset(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::printf("!! no preset %s\n", n); return -1; }
static int chop(const std::string& n) { for (int i = 0; i < kNumChops; ++i) if (n == kChops[i].name) return i; std::printf("!! no phrase %s\n", n.c_str()); return -1; }
static const double sr = 48000, tail = .8; // seconds a section rings on, fading
static void wav(const std::string& f, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(f.c_str(), "wb"); if (!o) return; const uint32_t n = (uint32_t)L.size(), bytes = n * 4, rate = 48000, br = rate * 4, sz = 36 + bytes, fl = 16; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, o); std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); std::fwrite(&fl, 4, 1, o); std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&rate, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { const int16_t q = (int16_t)std::lround(std::clamp(.5f * x /* half, so no peak is cut before the levelling */, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
static void render(const std::string& dir, const Section& s) {
    const double bpm = kChops[chop(s.parts[0].phrase)].bpm, bar = 240 / bpm * sr; const long body = std::lround(s.bars * bar), total = body + (long)(tail * sr);
    std::vector<float> mixL(total), mixR(total);
    for (const Part& p : s.parts) {
        const int c = chop(p.phrase), pr = preset(p.sound); if (c < 0 || pr < 0) return;
        if (!kChops[c].play) std::printf("!! %s has no performance\n", p.phrase);
        auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(pr); ins->synth.setTempo(bpm); ins->synth.set(SeqOn, 0);
        if (p.amp >= 0) { ins->synth.set(DistType, toNorm(DistType, (float)p.amp)); ins->synth.set(DistMix, 1); }
        ChopSettings cs; cs.on = 1; cs.chop = c; cs.seed = 19; ins->synth.setChops(cs); ins->synth.setTransport(true, 0);
        VoiceInput v; v.pitchCents = 100.f * (48 + s.key); v.gainL = v.gainR = .7f; v.velocity = .8f; const int k = ins->synth.noteOn(v);
        const long a = std::lround(p.from * bar), z = std::min(total, std::lround(std::min(p.to, s.bars) * bar) + (long)(tail * sr)), fade = (long)(.02 * sr);
        std::vector<float> L(total), R(total);
        for (long i = 0; i < total; i += 512) { const int n = (int)std::min<long>(512, total - i); if (i >= body && i - 512 < body) ins->synth.noteOff(k); ins->synth.setTransport(true, i / sr * bpm / 60); ins->synth.render(&L[i], &R[i], n); }
        double e = 0; long on = 0;
        for (long i = 0; i < total; ++i) {
            const float g = i < a ? 0 : i < a + fade && a ? (float)(i - a) / fade : i > z ? 0 : z < total && i > z - (long)(tail * sr) ? (float)(z - i) / (float)(tail * sr) : 1; L[i] *= g; R[i] *= g;
            if (i < body && (L[i] != 0 || R[i] != 0)) { ++on; e += .5 * (L[i] * L[i] + R[i] * R[i]); }
        }
        const float g = (float)std::pow(10., (p.db - 10 * std::log10(e / std::max(1L, on) + 1e-12)) / 20);
        for (long i = 0; i < total; ++i) { mixL[i] += g * L[i]; mixR[i] += g * R[i]; }
    }
    for (long i = body; i < total; ++i) { const float f = (float)(total - i) / (float)(total - body); mixL[i] *= f; mixR[i] *= f; }
    wav(dir + "/" + s.file + ".wav", mixL, mixR);
}
struct Style { const char* name; const char* set; int key, alone; const char* sound[4]; }; // the sounds of the chords, the picking, the lead and the bass
int main(int argc, char** argv) {
    if (argc < 3) return 1;
    const std::string dir = argv[1], what = argv[2]; std::vector<Section> all;
    if (what == "sounds") all = {
        {"s01", "Clean Single Coil", 6, 2, {{"Tallow Chords", "Clean Single Coil", -18}}},
        {"s02", "Compressed Country", 6, 7, {{"Steelwork Lead", "Compressed Country", -18}}},
        {"s03", "British Crunch", 6, 9, {{"Renegade Chords", "British Crunch", -18}}},
        {"s04", "Stacked Lead", 6, 4, {{"Granite Lead", "Stacked Lead", -18}}},
        {"s05", "Jazz Hollow Body", 6, 5, {{"Smokehouse Chords", "Jazz Hollow Body", -18}}},
        {"s06", "Twelve-String Chime", 6, 0, {{"Ultraviolet Arp", "Twelve-String Chime", -18}}},
        {"s07", "Fingerstyle Steel", 6, 7, {{"Steelwork Arp", "Fingerstyle Steel", -18}}},
        {"s08", "Studio Nylon", 5, 9, {{"Pebble Arp", "Studio Nylon", -18}}},
        {"s09", "The amps: Clean Amp", 2, 9, {{"Renegade Chords", "Crunch Rhythm", -18, 0, 99, 18}}},
        {"s10", "The amps: Crunch Amp", 2, 9, {{"Renegade Chords", "Crunch Rhythm", -18, 0, 99, 19}}},
        {"s11", "The amps: Lead Amp", 2, 9, {{"Renegade Chords", "Crunch Rhythm", -18, 0, 99, 20}}},
        {"s12", "The amps: Bass Amp", 2, 9, {{"Renegade Bass", "Driven Bass Guitar", -18, 0, 99, 21}}}};
    else if (what == "pairs") all = {
        {"b1", "Blues bass, the wrong notes corrected", 4, 9, {{"Pebble Bass", "Flatwound Bass", -18}}},
        {"b2", "Hard rock chords, Crunch Rhythm", 4, 9, {{"Renegade Chords", "Crunch Rhythm", -18}}},
        {"b3", "Country strums, Campfire Strum", 4, 7, {{"Steelwork Chords", "Campfire Strum", -18}}},
        {"b4", "Fingerpicking, Nylon Guitar", 3, 2, {{"Tallow Arp", "Nylon Guitar", -18}}},
        {"b5", "Ambient picking, Steel Fingerpicked", 3, 2, {{"Freefall Arp", "Steel Fingerpicked", -18}}}};
    else {
        const Style styles[] = { // the slow ones play two bars alone, the rest four
            {"Heavy metal", "Granite", 4, 4, {"Metal Rhythm", "Palm Mute Chug", "Overdriven Lead", "Driven Bass Guitar"}},
            {"Hard rock", "Renegade", 9, 4, {"Crunch Rhythm", "Humbucker Clean", "Overdriven Single Coil", "Fingered Electric Bass"}},
            {"Punk", "Backroad", 4, 4, {"Punk Downstrokes", "Palm Muted Clean", "Garage Fuzz", "Bright Pick Bass"}},
            {"Country", "Steelwork", 7, 2, {"Campfire Strum", "Steel Fingerpicked", "Country Twang", "Pick Electric Bass"}},
            {"Jazz", "Smokehouse", 5, 4, {"Jazz Comping", "Jazz Box Ballad", "Jazz Lead", "Flatwound Bass"}},
            {"Soul", "Tallow", 2, 2, {"Neo Soul Clean", "Nylon Guitar", "Compressed Clean", "Fingered Electric Bass"}},
            {"Blues", "Pebble", 9, 2, {"Parlour Blues", "Parlour Fingerstyle", "Blues Lead", "Flatwound Bass"}},
            {"House", "Creole", 9, 4, {"Funk Single Coil", "Nylon Guitar", "Deep House Guitar", "Octave Bass Guitar"}},
            {"Pop", "Ultraviolet", 0, 4, {"Steel Guitar", "Twelve String", "Indie Jangle", "Pick Electric Bass"}},
            {"Ambient", "Freefall", 2, 2, {"Ambient Clean", "Steel Fingerpicked", "Clean Delay Lead", "Fretless Guitar Bass"}}};
        static std::vector<std::string> names; names.reserve(100); const char* roles[] = {"Chords", "Arp", "Lead", "Bass"}; int n = 0;
        for (const Style& s : styles) {
            const char* ph[4]; for (int r = 0; r < 4; ++r) { names.push_back(std::string(s.set) + " " + roles[r]); ph[r] = names.back().c_str(); }
            char id[8]; std::snprintf(id, sizeof id, "t%02d", ++n); const char* say[] = {"chords", "picking", "lead", "bass"};
            for (int r = 0; r < 4; ++r) all.push_back({std::string(id) + (char)('a' + r), std::string(s.name) + ", " + say[r] + ": " + s.sound[r], s.alone, s.key, {{ph[r], s.sound[r], -18}}});
            all.push_back({std::string(id) + "e", std::string(s.name) + ", all four", 8, s.key, {{ph[0], s.sound[0], -18}, {ph[1], s.sound[1], -21, 0, 4}, {ph[2], s.sound[2], -16, 4, 8}, {ph[3], s.sound[3], -21}}}); // the picking gives way to the lead
        }
    }
    for (const Section& s : all) for (const Part& p : s.parts) if (chop(p.phrase) < 0 || preset(p.sound) < 0) return 1;
    std::atomic<int> next{0}; std::vector<std::thread> crew; for (int t = 0; t < 3; ++t) crew.emplace_back([&] { for (int i; (i = next++) < (int)all.size();) render(dir, all[i]); }); for (auto& t : crew) t.join();
    FILE* f = std::fopen((dir + "/" + what + ".txt").c_str(), "w"); if (!f) return 1;
    for (const Section& s : all) std::fprintf(f, "%s\t%s\t%d bars at %.0f BPM\n", s.file.c_str(), s.label.c_str(), s.bars, (double)kChops[chop(s.parts[0].phrase)].bpm);
    std::fclose(f); std::printf("%d sections\n", (int)all.size());
}
