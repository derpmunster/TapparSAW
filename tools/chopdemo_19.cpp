// The Axechops demos (1.9): per genre, one set of phrases (bass, chords, lead, arp) on factory presets, played as written
// and then with Flair, in time like a song. Levels are set by measurement: each part to its own loudness, then a limiter.
//   g++ -std=c++17 -O2 -w tools/chopdemo_19.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/chopdemo && /tmp/chopdemo /tmp/cd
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
        {"Trance", "Aurora", 9, {{"Bass", "Night Drive", -15}, {"Chords", "Arctic Supersaw", -19}, {"Lead", "Classic Trance", -17}, {"Arp", "Trance Pluck", -22}}},
        {"House", "Saffron", 5, {{"Bass", "Deep Tech", -15}, {"Chords", "Detroit Chord", -18}, {"Lead", "Afterhours Solo", -19}, {"Arp", "House Pluck", -23}}},
        {"Hip-Hop", "Cobalt", 1, {{"Bass", "Clean 808", -14}, {"Chords", "Lo-Fi Chord", -19}, {"Lead", "Bell Lead", -19}, {"Arp", "Music Box", -24}}},
        {"Jazzy", "Espresso", 2, {{"Bass", "Fretless Night", -15}, {"Chords", "Neo Soul Seven", -18}, {"Lead", "Flute Lead", -18}, {"Arp", "Kalimba", -24}}},
    };
    for (const Song& s : songs) {
        const int first = chop(std::string(s.set) + " Bass"); const ChopInfo& info = kChops[first]; const double bpm = info.bpm, sr = 48000;
        const int passes = std::max(1, 8 / info.bars), bars = info.bars * passes * 2; const long half = std::lround(info.bars * passes * 4 * 60 / bpm * sr), total = 2 * half + (long)(3 * sr);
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
