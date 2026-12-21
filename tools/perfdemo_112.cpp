// The guitar performance demos (1.12): per style, each role's phrase alone on a guitar preset (the strums, the picking, the riff or
// the solo), then the four together, in time like a song. Nothing but guitars, no Flair. Levels are set by measurement: each part to
// its own loudness, then a limiter. Built on tools/chopdemo_112.cpp.
//   g++ -std=c++17 -O2 -w tools/perfdemo_112.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/perfdemo && /tmp/perfdemo /tmp/pd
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
struct Part { const char* role; const char* sound; float db; int from = 0, to = 99; }; // from/to: the bars (of the section) the part plays (round 4: parts give way)
struct Song { const char* file; const char* set; int key; std::vector<Part> parts; };
static void wav(const std::string& f, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(f.c_str(), "wb"); const uint32_t n = (uint32_t)L.size(), bytes = n * 4, sr = 48000, br = sr * 4; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, o); const uint32_t sz = 36 + bytes; std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); const uint32_t fl = 16; std::fwrite(&fl, 4, 1, o);
    std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&sr, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "/tmp/pd";
    const std::vector<Song> songs = { // levels follow density (round 4): the sparse lead on top, the strums under it, the picking under the strums, the bass under all
        {"Rock - Heavy metal", "Granite", 4, {{"Chords", "Metal Rhythm", -18}, {"Arp", "Palm Mute Chug", -21, 0, 4}, {"Lead", "Overdriven Lead", -16, 4, 8}, {"Bass", "Driven Bass Guitar", -21}}},
        {"Rock - Hard rock", "Renegade", 9, {{"Chords", "Crunch Rhythm", -18}, {"Arp", "Humbucker Clean", -21, 0, 4}, {"Lead", "Overdriven Single Coil", -16, 4, 8}, {"Bass", "Fingered Electric Bass", -21}}},
        {"Rock - Country", "Steelwork", 7, {{"Chords", "Campfire Strum", -18}, {"Arp", "Steel Fingerpicked", -21, 0, 4}, {"Lead", "Country Twang", -16, 4, 8}, {"Bass", "Pick Electric Bass", -21}}},
        {"Rock - Punk", "Backroad", 4, {{"Chords", "Punk Downstrokes", -18}, {"Arp", "Palm Muted Clean", -21, 0, 4}, {"Lead", "Garage Fuzz", -16, 4, 8}, {"Bass", "Bright Pick Bass", -21}}},
        {"Acoustic - Jazz", "Smokehouse", 5, {{"Chords", "Jazz Comping", -18}, {"Arp", "Jazz Box Ballad", -21, 0, 4}, {"Lead", "Jazz Lead", -16, 4, 8}, {"Bass", "Flatwound Bass", -21}}},
        {"Acoustic - Soul", "Tallow", 2, {{"Chords", "Neo Soul Clean", -18}, {"Arp", "Nylon Guitar", -21, 0, 4}, {"Lead", "Compressed Clean", -16, 4, 8}, {"Bass", "Fingered Electric Bass", -21}}},
        {"Acoustic - Blues", "Pebble", 9, {{"Chords", "Parlour Blues", -18}, {"Arp", "Parlour Fingerstyle", -21, 0, 4}, {"Lead", "Blues Lead", -16, 4, 8}, {"Bass", "Flatwound Bass", -21}}},
        {"Acoustic - House", "Creole", 9, {{"Chords", "Funk Single Coil", -18}, {"Arp", "Nylon Guitar", -21, 0, 4}, {"Lead", "Deep House Guitar", -16, 4, 8}, {"Bass", "Octave Bass Guitar", -21}}},
        {"Electronic - Pop", "Ultraviolet", 0, {{"Chords", "Steel Guitar", -18}, {"Arp", "Twelve String", -21, 0, 4}, {"Lead", "Indie Jangle", -16, 4, 8}, {"Bass", "Pick Electric Bass", -21}}},
        {"Electronic - Ambient", "Freefall", 2, {{"Chords", "Ambient Clean", -18}, {"Arp", "Steel Fingerpicked", -21, 0, 4}, {"Lead", "Clean Delay Lead", -16, 4, 8}, {"Bass", "Fretless Guitar Bass", -22}}},
    };
    const double sr = 48000; int section = 0;
    auto render = [&](const Song& s, const std::vector<Part>& parts, const std::string& label) {
        const int first = chop(std::string(s.set) + " " + parts[0].role); const ChopInfo& info = kChops[first]; const double bpm = info.bpm;
        const int want = parts.size() > 1 ? 8 : 4, passes = std::max(1, want / info.bars), bars = info.bars * passes; const long body = std::lround(bars * 4 * 60 / bpm * sr), total = body + (long)(2.5 * sr); // all four: eight bars, a band that gives way
        std::vector<float> mixL(total), mixR(total);
        for (const Part& p : parts) {
            auto ins = std::make_unique<Instrument>(); ins->synth.setSampleRate(sr); ins->loadPreset(preset(p.sound)); ins->synth.setTempo(bpm); ins->synth.set(SeqOn, 0);
            const int model = (int)std::lround(ins->synth.get(InsModel) * (kNumInstruments - 1)); if (familyOf(model) != FamGuitar) std::printf("  !! %s is not a guitar (model %d)\n", p.sound, model);
            ChopSettings c; c.on = 1; c.chop = chop(std::string(s.set) + " " + p.role); c.seed = 19; ins->synth.setChops(c); ins->synth.setTransport(true, 0);
            if (!kChops[c.chop].play) std::printf("  !! %s has no performance\n", kChops[c.chop].name);
            VoiceInput v; v.pitchCents = 100.f * (48 + s.key); v.gainL = v.gainR = .7f; v.velocity = .8f; const int k = ins->synth.noteOn(v);
            std::vector<float> L(total), R(total);
            auto run = [&](long from, long to) { for (long i = from; i < to; i += 512) { const int n = (int)std::min<long>(512, to - i); ins->synth.setTransport(true, i / sr * bpm / 60); ins->synth.render(&L[i], &R[i], n); } };
            run(0, body); ins->synth.noteOff(k); run(body, total);
            if (parts.size() > 1) { const long a = std::lround(p.from * 4 * 60 / bpm * sr), z = std::min(total, (long)std::lround(p.to * 4 * 60 / bpm * sr) + (long)(1.5 * sr)); const long fade = (long)(.02 * sr); for (long i = 0; i < total; ++i) { float g = i < a ? 0.f : i < a + fade ? (float)(i - a) / fade : i > z ? 0.f : i > z - fade ? (float)(z - i) / fade : 1.f; L[i] *= g; R[i] *= g; } } // the part's bars in the band
            double e = 0; float pk = 0; long on = 0; for (long i = 0; i < body; ++i) { if (L[i] == 0 && R[i] == 0) continue; ++on; e += .5 * (L[i] * L[i] + R[i] * R[i]); pk = std::max(pk, std::max(std::fabs(L[i]), std::fabs(R[i]))); } const double rms = 10 * std::log10(e / std::max(1L, on) + 1e-20), g = std::pow(10, ((parts.size() == 1 ? -16.f : p.db) - rms) / 20);
            std::printf("  %-22s %-6s %-18s %-22s %.1f dB RMS, peak %.2f -> %+.1f dB\n", label.c_str(), p.role, kChops[c.chop].name, p.sound, rms, pk, 20 * std::log10(g));
            for (long i = 0; i < total; ++i) { mixL[i] += (float)(L[i] * g); mixR[i] += (float)(R[i] * g); }
        }
        float env = 1; const float ceil = .89f, back = (float)std::exp(-1 / (.25 * sr)); double e = 0;
        for (long i = 0; i < total; ++i) { const float a = std::max(std::fabs(mixL[i]), std::fabs(mixR[i])); const float want = a > ceil ? ceil / a : 1; env = std::min(want < env ? want : 1 - (1 - env) * back, want); mixL[i] *= env; mixR[i] *= env; e += .5 * (mixL[i] * mixL[i] + mixR[i] * mixR[i]); }
        for (long i = total - (long)sr; i < total; ++i) { const float f = (float)(total - i) / (float)sr; mixL[i] *= f; mixR[i] *= f; }
        char name[256]; std::snprintf(name, sizeof name, "%s/p%02d - %s - %s.wav", dir.c_str(), ++section, s.file, label.c_str()); wav(name, mixL, mixR);
        std::printf("%s: %d bars at %.0f BPM, %.1f s, %.1f dB RMS\n", name, bars, bpm, total / sr, 10 * std::log10(e / total));
    };
    for (const Song& s : songs) {
        for (const Part& p : s.parts) if (std::strcmp(p.role, "Bass")) render(s, {p}, std::string(p.role) + " alone, " + p.sound);
        render(s, s.parts, "all four");
    }
}
