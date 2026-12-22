// The 1.14 reel's sections: ten of the new guitar solos, each alone and then with its band, and the riffs (tools/reel_114.py puts
// them in order, levels them and writes the timings; dev/reel.sh runs both).
//   g++ -std=c++17 -O2 -w tools/reel_114.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/reel114
//   /tmp/reel114 <directory>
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
struct Part { std::string phrase; const char* sound; float db; }; // the phrase's full name, the preset and its loudness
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
        if (!kChops[c].play) std::printf("!! %s has no performance\n", p.phrase.c_str());
        auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(pr); ins->synth.setTempo(bpm); ins->synth.set(SeqOn, 0);
        ChopSettings cs; cs.on = 1; cs.chop = c; cs.seed = 19; ins->synth.setChops(cs); ins->synth.setTransport(true, 0);
        VoiceInput v; v.pitchCents = 100.f * (48 + s.key); v.gainL = v.gainR = .7f; v.velocity = .8f; const int k = ins->synth.noteOn(v);
        std::vector<float> L(total), R(total);
        for (long i = 0; i < total; i += 512) { const int n = (int)std::min<long>(512, total - i); if (i >= body && i - 512 < body) ins->synth.noteOff(k); ins->synth.setTransport(true, i / sr * bpm / 60); ins->synth.render(&L[i], &R[i], n); }
        double e = 0; for (long i = 0; i < body; ++i) e += .5 * (L[i] * L[i] + R[i] * R[i]);
        const float g = (float)std::pow(10., (p.db - 10 * std::log10(e / body + 1e-12)) / 20);
        for (long i = 0; i < total; ++i) { mixL[i] += g * L[i]; mixR[i] += g * R[i]; }
    }
    for (long i = body; i < total; ++i) { const float f = (float)(total - i) / (float)(total - body); mixL[i] *= f; mixR[i] *= f; }
    wav(dir + "/" + s.file + ".wav", mixL, mixR);
}
struct Style { const char* name; const char* set; int key; const char *lead, *chords, *bass; float under; }; // one word for a style's phrases; how far the chords and the bass sit under the solo, in dB
int main(int argc, char** argv) {
    if (argc < 2) return 1;
    const std::string dir = argv[1]; std::vector<Section> all;
    const Style styles[] = {
        {"Heavy metal", "Granite", 4, "Overdriven Lead", "Metal Rhythm", "Fingered Electric Bass", 4},
        {"Hard rock", "Saddle", 9, "Singing Lead", "Crunch Rhythm", "Fingered Electric Bass", 4},
        {"Punk", "Rattler", 9, "Overdriven Lead", "Punk Downstrokes", "Fingered Electric Bass", 4},
        {"Blues", "Fable", 9, "Blues Lead", "Clean Single Coil", "Flatwound Bass", 4},
        {"Country", "Grimoire", 7, "Country Bender", "Campfire Strum", "Pick Electric Bass", 4},
        {"Soul", "Levee", 2, "Neo Soul Clean", "Compressed Clean", "Fingered Electric Bass", 4},
        {"Jazz", "Brookside", 5, "Jazz Lead", "Jazz Comping", "Flatwound Bass", 5},
        {"House", "Hollow", 9, "Midnight Guitar", "Funk Single Coil", "Octave Bass Guitar", 4},
        {"Pop", "Skyway", 0, "Clean Dotted Echo", "Steel Guitar", "Pick Electric Bass", 4},
        {"Ambient", "Stillness", 2, "Ambient Clean", "Steel Fingerpicked", "Fretless Guitar Bass", 5}};
    int n = 0;
    for (const Style& s : styles) {
        const std::string w = s.set; char id[8]; std::snprintf(id, sizeof id, "s%02d", ++n);
        all.push_back({std::string(id) + "a", std::string(s.name) + " solo, alone (" + w + " Lead, preset " + s.lead + ")", 8, s.key, {{w + " Lead", s.lead, -18}}});
        all.push_back({std::string(id) + "b", "The same solo with its chords and bass", 8, s.key, {{w + " Lead", s.lead, -16}, {w + " Chords", s.chords, -16 - s.under - 1}, {w + " Bass", s.bass, -16 - s.under + 1}}});
    }
    struct { const char* what; const char* phrase; int key; const char* sound; } riffs[] = {
        {"Heavy metal riff on the low string", "Cinderblock Lead", 4, "Metal Rhythm"}, {"Heavy metal chords, palm mutes and stops", "Granite Chords", 4, "Metal Rhythm"},
        {"Hard rock chords", "Renegade Chords", 9, "Crunch Rhythm"}, {"Punk downstrokes", "Backroad Chords", 4, "Punk Downstrokes"}};
    n = 0; for (const auto& r : riffs) { char id[8]; std::snprintf(id, sizeof id, "r%02d", ++n); all.push_back({id, std::string(r.what) + " (" + r.phrase + ", preset " + r.sound + ")", 4, r.key, {{r.phrase, r.sound, -18}}}); }
    for (const Section& s : all) for (const Part& p : s.parts) if (chop(p.phrase) < 0 || preset(p.sound) < 0) return 1;
    std::atomic<int> next{0}; std::vector<std::thread> crew; for (int t = 0; t < 3; ++t) crew.emplace_back([&] { for (int i; (i = next++) < (int)all.size();) render(dir, all[i]); }); for (auto& t : crew) t.join();
    FILE* f = std::fopen((dir + "/reel.txt").c_str(), "w"); if (!f) return 1;
    for (const Section& s : all) std::fprintf(f, "%s\t%s\n", s.file.c_str(), s.label.c_str());
    std::fclose(f); std::printf("%d sections\n", (int)all.size());
}
