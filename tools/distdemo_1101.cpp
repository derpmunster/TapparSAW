// The 1.10.1 distortion demo: ten presets, each as 1.10.0 had it and then as 1.10.1 has it, at 124 BPM in A minor.
// Built twice: once against the 1.10.0 presets (a copy of engine/ with the old Presets.h) and once against today's; each build
// writes its takes as raw 32-bit float stereo plus takes.txt (each take's distortion settings), and tools/distdemo_1101.py puts
// them in pairs. No level change between the two takes: both are as the library levels them. Nobody listened to it where it was made.
//   g++ -std=c++17 -O2 -w tools/distdemo_1101.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/dd && /tmp/dd /tmp/dd_after
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "../engine/Instrument.h"
using namespace engine;
static constexpr double kRate = 48000, k16 = 60. / 124 / 4;
struct Note { int at, len, key; };  // in sixteenths
static int preset(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::printf("no preset %s\n", n); return 0; }
static const char* kSounds[] = {"Night Drive", "Halftime Wobble", "Yapper", "Distorted 808", "Laser Edge", "Tape Lead", "French Touch", "Paper Planes", "Future Pluck", "Tape Cathedral"};
static std::vector<Note> notesFor(const Preset& p) {
    if (p.sequence) return {{0, 32, 33}};
    switch (p.category) {
        case 0: { std::vector<Note> v; for (int bar = 0; bar < 2; ++bar) { const int o = bar * 16; for (Note n : {Note{0, 3, 33}, {4, 2, 33}, {6, 2, 45}, {8, 3, 33}, {12, 2, bar ? 40 : 36}, {14, 2, bar ? 43 : 38}}) v.push_back({n.at + o, n.len, n.key}); } return v; }
        case 2: return {{0, 4, 76}, {4, 2, 74}, {6, 2, 72}, {8, 4, 74}, {12, 4, 76}, {16, 4, 79}, {20, 4, 76}, {24, 4, 74}, {28, 4, 72}};
        case 3: return {{0, 32, 57}, {0, 32, 60}, {0, 32, 64}, {0, 32, 69}};
        default: { std::vector<Note> v; for (int bar = 0; bar < 2; ++bar) for (int at : {0, 3, 6, 10}) for (int k : bar ? std::vector<int>{53, 57, 60} : std::vector<int>{57, 60, 64}) v.push_back({bar * 16 + at, 2, k}); return v; }
    }
}
int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "/tmp/dd";
    FILE* takes = std::fopen((dir + "/takes.txt").c_str(), "w");
    for (int s = 0; s < (int)(sizeof kSounds / sizeof *kSounds); ++s) {
        auto ins = std::make_unique<Instrument>(); auto& syn = ins->synth; syn.setSampleRate(kRate); syn.setTempo(124); const int p = preset(kSounds[s]); ins->loadPreset(p);
        const auto notes = notesFor(kPresets[p]); const size_t total = (size_t)((32 * k16 + 1.2) * kRate); std::vector<float> out; out.reserve(total * 2);
        std::vector<int> held(notes.size(), -1); float l[64], r[64];
        for (size_t t = 0; t < total; t += 64) {
            for (size_t i = 0; i < notes.size(); ++i) {
                const size_t on = (size_t)(notes[i].at * k16 * kRate), off = (size_t)((notes[i].at + notes[i].len) * k16 * kRate) - 480;
                if (on >= t && on < t + 64) { VoiceInput v; v.pitchCents = notes[i].key * 100.f; v.gainL = v.gainR = .7f; v.velocity = .8f; held[i] = syn.noteOn(v); }
                if (off >= t && off < t + 64 && held[i] >= 0) { syn.noteOff(held[i]); held[i] = -1; }
            }
            syn.render(l, r, 64); for (int k = 0; k < 64; ++k) { out.push_back(l[k]); out.push_back(r[k]); }
        }
        FILE* f = std::fopen((dir + "/" + std::to_string(s) + ".f32").c_str(), "wb"); std::fwrite(out.data(), sizeof(float), out.size(), f); std::fclose(f);
        const Preset& q = kPresets[p]; auto val = [&](int k) { for (auto& [pp, v] : q.set) if (pp == k) return v; return kParams[k].def; };
        std::fprintf(takes, "%s|%s|%.2f|%.2f|%.2f|%s\n", kSounds[s], kDist[(int)val(DistType)], val(DistMix), val(DistDrive), val(FDrive), kDriveTypes[(int)val(FDriveType)]);
        std::printf("%d|%s\n", s, kSounds[s]);
    }
    std::fclose(takes);
}
