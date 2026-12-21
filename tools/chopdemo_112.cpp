// The Axechops demos for the guitars and the pianos (1.12): per style of the three new genres, one set of phrases (bass, chords,
// lead, arp) on guitar and piano presets, four bars as written and then four with Flair, in time like a song. Levels are set by
// measurement: each part to its own loudness, then a limiter. Built on tools/chopdemo_19.cpp.
//   g++ -std=c++17 -O2 -w tools/chopdemo_112.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/chopdemo112 && /tmp/chopdemo112 /tmp/cd112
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
struct Part { const char* role; const char* sound; float db; };
struct Song { const char* file; const char* set; int key; std::vector<Part> parts; };
static void wav(const std::string& f, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(f.c_str(), "wb"); const uint32_t n = (uint32_t)L.size(), bytes = n * 4, sr = 48000, br = sr * 4; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, o); const uint32_t sz = 36 + bytes; std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); const uint32_t fl = 16; std::fwrite(&fl, 4, 1, o);
    std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&sr, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "/tmp/cd";
    const std::vector<Song> songs = {
        {"Rock - Heavy metal", "Granite", 4, {{"Bass", "Driven Bass Guitar", -15}, {"Chords", "Metal Rhythm", -17}, {"Lead", "Overdriven Lead", -18}, {"Arp", "Palm Mute Chug", -21}}},
        {"Rock - Hard rock", "Renegade", 9, {{"Bass", "Fingered Electric Bass", -15}, {"Chords", "Crunch Rhythm", -17}, {"Lead", "Overdriven Single Coil", -18}, {"Arp", "Humbucker Clean", -21}}},
        {"Rock - Country", "Steelwork", 7, {{"Bass", "Pick Bass", -15}, {"Chords", "Campfire Strum", -18}, {"Lead", "Country Twang", -18}, {"Arp", "Steel Fingerpicked", -21}}},
        {"Rock - Punk", "Backroad", 4, {{"Bass", "Bright Pick Bass", -15}, {"Chords", "Punk Downstrokes", -17}, {"Lead", "Garage Fuzz", -18}, {"Arp", "Palm Muted Clean", -21}}},
        {"Acoustic - Jazz", "Smokehouse", 5, {{"Bass", "Walking Upright", -15}, {"Chords", "Jazz Comping", -18}, {"Lead", "Jazz Lead", -18}, {"Arp", "Grand Close Mics", -21}}},
        {"Acoustic - Soul", "Tallow", 2, {{"Bass", "Finger Bass", -15}, {"Chords", "Soul Reed", -18}, {"Lead", "Neo Soul Clean", -18}, {"Arp", "Ballad Grand", -21}}},
        {"Acoustic - Blues", "Pebble", 9, {{"Bass", "Flatwound Bass", -15}, {"Chords", "Parlour Blues", -18}, {"Lead", "Blues Lead", -18}, {"Arp", "Upright Piano", -21}}},
        {"Acoustic - House", "Creole", 9, {{"Bass", "Hybrid Pluck Bass", -15}, {"Chords", "House Grand", -18}, {"Lead", "Deep House Guitar", -18}, {"Arp", "Nylon Guitar", -21}}},
        {"Electronic - Synthwave", "Hyperdrive", 9, {{"Bass", "Synthwave Fretless", -15}, {"Chords", "Eighties FM Keys", -18}, {"Lead", "Eighties Chorus Clean", -18}, {"Arp", "Twelve String", -21}}},
        {"Electronic - Techno", "Switchback", 0, {{"Bass", "Plucked Bass", -15}, {"Chords", "Techno Chord Piano", -18}, {"Lead", "Clean Delay Lead", -18}, {"Arp", "Electric Harmonics", -21}}},
        {"Electronic - Drum & Bass", "Vector", 5, {{"Bass", "Dub Bass Guitar", -15}, {"Chords", "Ambient Clean", -18}, {"Lead", "DNB Guitar Stab", -18}, {"Arp", "Jungle Piano", -21}}},
        {"Electronic - Ambient", "Freefall", 2, {{"Bass", "Fretless Guitar Bass", -16}, {"Chords", "Guitar Swell Pad", -18}, {"Lead", "Ambient Clean", -18}, {"Arp", "Felt Piano", -21}}},
        {"Electronic - Pop", "Ultraviolet", 0, {{"Bass", "Pick Electric Bass", -15}, {"Chords", "Pop Grand", -18}, {"Lead", "Indie Jangle", -18}, {"Arp", "Steel Guitar", -21}}},
        {"Electronic - Breakbeat", "Quantum", 7, {{"Bass", "Jungle Upright", -15}, {"Chords", "Lo-fi Electric", -18}, {"Lead", "Jazz Box Bright", -18}, {"Arp", "Steel Palm Muted", -21}}},
    };
    for (const Song& s : songs) {
        const int first = chop(std::string(s.set) + " Bass"); const ChopInfo& info = kChops[first]; const double bpm = info.bpm, sr = 48000;
        const int passes = std::max(1, 4 / info.bars), bars = info.bars * passes * 2; const long half = std::lround(info.bars * passes * 4 * 60 / bpm * sr), total = 2 * half + (long)(3 * sr);
        std::vector<float> mixL(total), mixR(total);
        for (const Part& p : s.parts) {
            auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(preset(p.sound)); ins->synth.setTempo(bpm);
            ChopSettings c; c.on = 1; c.chop = chop(std::string(s.set) + " " + p.role); c.seed = 19; ins->synth.setChops(c); ins->synth.setTransport(true, 0);
            VoiceInput v; v.pitchCents = 100.f * (48 + s.key); v.gainL = v.gainR = .7f; v.velocity = .8f; const int k = ins->synth.noteOn(v);
            std::vector<float> L(total), R(total);
            auto run = [&](long from, long to) { for (long i = from; i < to; i += 512) { const int n = (int)std::min<long>(512, to - i); ins->synth.setTransport(true, i / sr * bpm / 60); ins->synth.render(&L[i], &R[i], n); } };
            run(0, half); c.flair = 1; ins->synth.setChops(c); run(half, 2 * half); ins->synth.noteOff(k); run(2 * half, total);
            double e = 0; for (long i = 0; i < 2 * half; ++i) e += .5 * (L[i] * L[i] + R[i] * R[i]); const double rms = 10 * std::log10(e / (2 * half) + 1e-20), g = std::pow(10, (p.db - rms) / 20);
            std::printf("  %-8s %-6s %-16s %-22s %.1f dB -> %+.1f dB\n", s.file, p.role, kChops[c.chop].name, p.sound, rms, 20 * std::log10(g));
            for (long i = 0; i < total; ++i) { mixL[i] += (float)(L[i] * g); mixR[i] += (float)(R[i] * g); }
        }
        // a slow limiter: never over -1 dBFS, and a fade at the end of the tail
        float env = 1; const float ceil = .89f, back = (float)std::exp(-1 / (.25 * sr)); double e = 0;
        for (long i = 0; i < total; ++i) { const float a = std::max(std::fabs(mixL[i]), std::fabs(mixR[i])); const float want = a > ceil ? ceil / a : 1; env = want < env ? want : 1 - (1 - env) * back; env = std::min(env, want); mixL[i] *= env; mixR[i] *= env; e += .5 * (mixL[i] * mixL[i] + mixR[i] * mixR[i]); }
        for (long i = total - (long)sr; i < total; ++i) { const float f = (float)(total - i) / (float)sr; mixL[i] *= f; mixR[i] *= f; }
        std::printf("%s: %d bars at %.0f BPM (%d as written, %d with Flair), %.1f s, mix %.1f dB RMS\n", s.file, bars, bpm, bars / 2, bars / 2, total / sr, 10 * std::log10(e / total));
        wav(dir + "/" + s.file + ".wav", mixL, mixR);
    }
}
