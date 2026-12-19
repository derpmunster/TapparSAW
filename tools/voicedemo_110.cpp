// The Voices demo (1.10): seventeen of the new sounds in a row, A minor at 100 BPM, each brought to the same loudness by
// measurement, then a limiter. One part shows the Vowel filter itself: a held chord while Cutoff walks from U to I.
// Nobody listened to it where it was made: the levels are measured, not heard.
//   g++ -std=c++17 -O2 -w tools/voicedemo_110.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/voicedemo && /tmp/voicedemo /tmp/vd
//   then: ffmpeg -i /tmp/vd/voices.wav -codec:a libmp3lame -b:a 192k "TapparSAW 1.10 - Voices demo.mp3"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "../engine/Instrument.h"
using namespace engine;
static constexpr double kRate = 48000, kBeat = 60. / 100; // 100 BPM
struct Note { double at, len; int key; };
struct Part { const char* sound; const char* what; double beats; std::vector<Note> notes; bool sweep = false; };
static int preset(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::printf("no preset %s\n", n); return 0; }
static std::vector<Note> chords(std::initializer_list<std::vector<int>> cs, double each, double hold = 1) { std::vector<Note> v; double t = 0; for (const auto& c : cs) { for (int k : c) v.push_back({t, each * hold, k}); t += each; } return v; }
static std::vector<Note> line(std::initializer_list<std::pair<int, double>> ns, double gap = 0) { std::vector<Note> v; double t = 0; for (auto [k, d] : ns) { if (k > 0) v.push_back({t, d - gap, k}); t += d; } return v; }
static void wav(const std::string& f, const std::vector<float>& L, const std::vector<float>& R) {
    FILE* o = std::fopen(f.c_str(), "wb"); const uint32_t n = (uint32_t)L.size(), bytes = n * 4, sr = 48000, br = sr * 4; const uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, o); const uint32_t sz = 36 + bytes; std::fwrite(&sz, 4, 1, o); std::fwrite("WAVEfmt ", 1, 8, o); const uint32_t fl = 16; std::fwrite(&fl, 4, 1, o);
    std::fwrite(&pcm, 2, 1, o); std::fwrite(&ch, 2, 1, o); std::fwrite(&sr, 4, 1, o); std::fwrite(&br, 4, 1, o); std::fwrite(&al, 2, 1, o); std::fwrite(&bits, 2, 1, o); std::fwrite("data", 1, 4, o); std::fwrite(&bytes, 4, 1, o);
    for (uint32_t i = 0; i < n; ++i) for (float x : {L[i], R[i]}) { const int16_t q = (int16_t)std::lround(std::clamp(x, -1.f, 1.f) * 32767); std::fwrite(&q, 2, 1, o); }
    std::fclose(o);
}
static double loudness(const std::vector<float>& L, const std::vector<float>& R) { // as the preset levelling measures it: the loudest half second, lows eased
    const size_t n = L.size(), win = 24000; std::vector<double> w(n); for (auto* b : {&L, &R}) { double q = 0, z = 0; for (size_t i = 0; i < n; ++i) { const double x = (*b)[i]; q += (x - q) * .0095; const double y = x - q; z += (y - z) * .18; const double u = y + .6 * (y - z); w[i] += u * u; } }
    double e = 0, best = 0; for (size_t i = 0; i < n; ++i) { e += w[i]; if (i >= win) e -= w[i - win]; best = std::max(best, e); } return 10 * std::log10(best / (2 * win) + 1e-12);
}
int main(int argc, char** argv) {
    const std::string dir = argc > 1 ? argv[1] : "/tmp/vd";
    const std::vector<int> Am{57, 60, 64}, F{53, 57, 60}, G{55, 59, 62}, Dm{50, 57, 62}, C{48, 55, 64}, Em{52, 59, 64};
    std::vector<Part> parts = {
        {"Cathedral Aahs", "choir", 12, chords({Am, F, G}, 4)},
        {"Saw Choir", "the Vowel filter: Cutoff walks from U through O, A and E to I", 12, chords({Am}, 12), true},
        {"Heaven Gate", "choir", 12, chords({Dm, C, Am}, 4)},
        {"Diva Lead", "solo voice", 12, line({{76, 2}, {74, 1}, {72, 1}, {71, 2}, {69, 2}, {72, 1}, {71, 1}, {69, 2}})},
        {"Tenor Lead", "solo voice", 12, line({{57, 2}, {60, 1}, {62, 1}, {64, 3}, {62, 1}, {60, 2}, {57, 2}})},
        {"Talking Synth", "talking synth", 12, line({{57, 4}, {55, 2}, {60, 2}, {57, 4}})},
        {"Yoi Bass", "vowel bass", 8, line({{45, .5}, {0, .5}, {45, .5}, {48, .5}, {0, .5}, {45, .5}, {43, 1}, {45, .5}, {0, .5}, {45, .5}, {52, .5}, {0, .5}, {50, .5}, {48, 1}}, .1)},
        {"Vowel Sweep", "vowels a bar at a time", 12, chords({Am}, 12)},
        {"Vox Chop", "vocal chop", 8, [] { std::vector<Note> v; for (double t : {0., .75, 1.5, 2.5, 3., 4., 4.75, 5.5, 6.5, 7.}) for (int k : {57, 60, 64}) v.push_back({t, .4, k}); return v; }()},
        {"Hey Pluck", "vocal pluck", 8, line({{69, .5}, {72, .5}, {76, .5}, {74, .5}, {72, .5}, {69, .5}, {67, .5}, {69, .5}, {69, .5}, {72, .5}, {76, .5}, {79, .5}, {76, 1}, {74, 1}}, .1)},
        {"Choir Hit", "choir hit", 8, chords({Am, F, G, Am}, 2, .25)},
        {"Ooh Bass", "choir bass", 8, line({{33, 2}, {29, 2}, {31, 2}, {33, 2}}, .2)},
        {"Choir Gate", "a trance gate on a choir (sequence)", 8, chords({Am}, 8)},
        {"Vowel Run", "a new vowel every step (sequence)", 8, chords({Am}, 8)},
        {"Whisper Wind", "breath and air", 8, chords({Am}, 8)},
        {"Hum Drone", "low hum", 8, chords({{45, 52}}, 8)},
        {"Requiem", "choir", 12, chords({Am, Em, Am}, 4)},
    };
    std::vector<float> L, R; double at = 0; std::string times; const double target = -17;
    for (const Part& p : parts) {
        auto own = std::make_unique<Instrument>(); Instrument& ins = *own; Synth& s = ins.synth; s.setSampleRate(kRate); s.setTempo(100); ins.loadPreset(preset(p.sound)); s.setMulticore(false);
        const bool one = p.notes.size() && std::all_of(p.notes.begin(), p.notes.end(), [&](const Note& n) { return std::none_of(p.notes.begin(), p.notes.end(), [&](const Note& m) { return &m != &n && m.at == n.at; }); });
        const double play = p.beats * kBeat, tail = 3.5; const size_t n = (size_t)((play + tail) * kRate) / 256 * 256; std::vector<float> a(n), b(n);
        struct Ev { size_t at; bool on; int note; int held; }; std::vector<Ev> ev; for (const Note& x : p.notes) { ev.push_back({(size_t)(x.at * kBeat * kRate), true, x.key, -1}); ev.push_back({(size_t)((x.at + x.len) * kBeat * kRate), false, x.key, -1}); }
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& x, const Ev& y) { return x.at < y.at || (x.at == y.at && !x.on && y.on); });
        std::vector<std::pair<int, int>> down; size_t e = 0;
        for (size_t i = 0; i < n; i += 256) {
            if (p.sweep) { const double u = std::min(1., (double)i / (play * kRate)); s.set(Cutoff, toNorm(Cutoff, (float)(200 * std::exp2(4 * u)))); } // U at 200 Hz to I at 3.2 kHz
            for (; e < ev.size() && ev[e].at < i + 256; ++e) {
                if (ev[e].on) { VoiceInput v; v.pitchCents = 100.f * ev[e].note; v.velocity = .78f; v.gainL = v.gainR = one ? .7f : .45f; down.push_back({ev[e].note, s.noteOn(v)}); }
                else for (size_t k = 0; k < down.size(); ++k) if (down[k].first == ev[e].note) { s.noteOff(down[k].second); down.erase(down.begin() + (long)k); break; }
            }
            s.render(&a[i], &b[i], 256);
        }
        const double loud = loudness(a, b), g = std::pow(10., (target - loud) / 20); const size_t from = (size_t)(at * kRate);
        if (L.size() < from + n) { L.resize(from + n); R.resize(from + n); }
        for (size_t i = 0; i < n; ++i) { L[from + i] += (float)(a[i] * g); R[from + i] += (float)(b[i] * g); }
        const long d = std::lround(at * 10); char t[200]; std::snprintf(t, sizeof t, "%ld:%02ld.%ld  %s (%s)\n", d / 600, d % 600 / 10, d % 10, p.sound, p.what); times += t; std::printf("%s", t);
        std::printf("        measured %.1f dB, gain %+.1f dB\n", loud, 20 * std::log10(g));
        at += play + .6; // the next sound starts as this one lets go; the tail rings out under it
    }
    double peak = 0; for (size_t i = 0; i < L.size(); ++i) peak = std::max({peak, (double)std::fabs(L[i]), (double)std::fabs(R[i])});
    float env = 1; const float ceil = .89f; // a look-ahead-free limiter: fast down, slow up, then -1 dBFS at most
    std::vector<float> want(L.size()); for (size_t i = 0; i < L.size(); ++i) { const float m = std::max(std::fabs(L[i]), std::fabs(R[i])); want[i] = m > ceil ? ceil / m : 1; }
    for (size_t i = L.size(); i-- > 0;) { const float w = want[i]; float lo = w; for (size_t k = i; k < std::min(L.size(), i + 240); k += 24) lo = std::min(lo, want[k]); want[i] = lo; }
    for (size_t i = 0; i < L.size(); ++i) { const float w = want[i]; env = w < env ? w : env + (w - env) * .0002f; L[i] *= env; R[i] *= env; }
    const size_t fade = (size_t)(2 * kRate); for (size_t i = 0; i < fade && i < L.size(); ++i) { const float f = (float)i / fade; L[L.size() - 1 - i] *= f; R[R.size() - 1 - i] *= f; }
    std::printf("%.0f s, peak before the limiter %.2f\n", L.size() / kRate, peak);
    wav(dir + "/voices.wav", L, R); FILE* f = std::fopen((dir + "/timings.txt").c_str(), "w"); std::fputs(times.c_str(), f); std::fclose(f);
}
