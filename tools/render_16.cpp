// Plays a song written by tools/demo_16.py through TapparSAW and writes a WAV: every sound, drums included, is TapparSAW,
// and so is every effect on a track. This program only moves knobs, rides faders and masters the sum.
// The song file has one item per line:
//   song <bpm> <beats> <loudness LUFS>
//   track <id> <gain dB> <pan -1..1> <preset name or Init>|<param index>=<real value>|...
//   note <track> <beat> <length in beats> <midi note> <velocity 0..1>
//   ramp <track> <beat from> <beat to> <param> <real from> <real to> <shape>   knob automation. Shape 0 a straight line, 1 even in ratio
//                                                                              (for cutoff and times), 2 eased at both ends.
//                                                                              Param -1 is the pitch wheel (-1..1), -2 the mod wheel (0..1).
//   vol <track> <beat from> <beat to> <dB from> <dB to>                        the track's fader; it stays where the last one left it
//   duck <track> <beat> <depth 0..1> <length in beats>                         the fader dips and comes back: side-chain pumping
// Usage: render_16 song.txt out.wav [stem folder]. With a stem folder each track is also written there as raw float L R pairs
// (<id>.f32, after its fader and pan, before the master), for checking the balance.
// The master: a slow 1.6:1 glue compressor, the loudness asked for (ITU BS.1770), a soft clip for the drum peaks and a look-ahead limiter to -1 dBFS.
// Kept with the demo reel as a record.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include "../engine/Instrument.h"
using namespace engine;

struct Note { double beat, len; int key; float vel; };
struct Ramp { double b0, b1; int p; float v0, v1; int shape; };
struct Vol { double b0, b1; float d0, d1; };
struct Duck { double beat; float depth; double len; };
struct Track { float gain = 1, pan = 0; std::unique_ptr<Instrument> ins; std::vector<Note> notes; std::vector<Ramp> ramps; std::vector<Vol> vols; std::vector<Duck> ducks; std::vector<float> l, r; };
static const double sr = 48000;

static double loudness(const std::vector<float>& L, const std::vector<float>& R) { // ITU BS.1770: K-weighting, 400 ms blocks, gated
    const size_t N = L.size(); std::vector<double> kw(N);
    for (int c = 0; c < 2; ++c) {
        const std::vector<float>& x = c ? R : L; double s1[2] = {}, s2[2] = {};
        for (size_t i = 0; i < N; ++i) { // the two K filters for 48 kHz, as given in the standard
            const double y1 = 1.53512485958697 * x[i] + s1[0]; s1[0] = -2.69169618940638 * x[i] + 1.69065929318241 * y1 + s1[1]; s1[1] = 1.19839281085285 * x[i] - .73248077421585 * y1;
            const double y2 = y1 + s2[0]; s2[0] = -2 * y1 + 1.99004745483398 * y2 + s2[1]; s2[1] = y1 - .99007225036621 * y2; kw[i] += y2 * y2;
        }
    }
    std::vector<double> blocks; const size_t B = (size_t)(.4 * sr), hop = B / 4;
    for (size_t i = 0; i + B <= N; i += hop) { double e = 0; for (size_t k = i; k < i + B; ++k) e += kw[k]; e /= B; if (-.691 + 10 * std::log10(e + 1e-20) > -70) blocks.push_back(e); }
    auto mean = [&](double gate) { double e = 0; int n = 0; for (double b : blocks) if (-.691 + 10 * std::log10(b) > gate) { e += b; ++n; } return n ? e / n : 1e-12; };
    return -.691 + 10 * std::log10(mean(-.691 + 10 * std::log10(mean(-70)) - 10));
}

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: render_16 song.txt out.wav [stems]\n"); return 1; }
    std::ifstream in(argv[1]); std::string line; double bpm = 120, beats = 0, target = -14; std::vector<Track> tracks(64);
    while (std::getline(in, line)) {
        std::istringstream s(line); std::string what; s >> what;
        if (what == "song") s >> bpm >> beats >> target;
        else if (what == "track") {
            int id; float db, pan; s >> id >> db >> pan; std::string rest; std::getline(s, rest); rest.erase(0, rest.find_first_not_of(' '));
            Track& t = tracks[id]; t.gain = std::pow(10.f, db / 20); t.pan = pan; t.ins = std::make_unique<Instrument>();
            std::vector<std::string> parts; std::stringstream r(rest); std::string part; while (std::getline(r, part, '|')) parts.push_back(part);
            int at = 0; for (int i = 0; i < kNumPresets; ++i) if (parts[0] == kPresets[i].name) at = i;
            if (!at && parts[0] != "Init") { std::fprintf(stderr, "no preset %s\n", parts[0].c_str()); return 1; }
            t.ins->loadPreset(at); Synth& y = t.ins->synth; y.setMulticore(false); y.setSampleRate(sr); y.setTempo(bpm);
            for (size_t k = 1; k < parts.size(); ++k) { const int p = std::atoi(parts[k].c_str()); const float v = (float)std::atof(parts[k].c_str() + parts[k].find('=') + 1); y.set(p, toNorm(p, v)); }
        } else if (what == "note") { int id; Note n; s >> id >> n.beat >> n.len >> n.key >> n.vel; tracks[id].notes.push_back(n); }
        else if (what == "ramp") { int id; Ramp m; s >> id >> m.b0 >> m.b1 >> m.p >> m.v0 >> m.v1 >> m.shape; tracks[id].ramps.push_back(m); }
        else if (what == "vol") { int id; Vol v; s >> id >> v.b0 >> v.b1 >> v.d0 >> v.d1; tracks[id].vols.push_back(v); }
        else if (what == "duck") { int id; Duck d; s >> id >> d.beat >> d.depth >> d.len; tracks[id].ducks.push_back(d); }
    }
    const double spb = sr * 60 / bpm; const size_t N = (size_t)((beats + 12) * spb); std::vector<float> L(N), R(N); // 12 beats for the tails
    auto play = [&](Track& t) {
        Synth& y = t.ins->synth; t.l.assign(N, 0); t.r.assign(N, 0);
        struct Ev { size_t at; bool on; int note; }; std::vector<Ev> ev;
        for (size_t i = 0; i < t.notes.size(); ++i) { ev.push_back({(size_t)(t.notes[i].beat * spb), true, (int)i}); ev.push_back({(size_t)((t.notes[i].beat + t.notes[i].len) * spb), false, (int)i}); }
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.at != b.at ? a.at < b.at : !a.on && b.on; }); // offs before ons at the same time
        std::stable_sort(t.ramps.begin(), t.ramps.end(), [](const Ramp& a, const Ramp& b) { return a.b0 < b.b0; });
        std::vector<int> ids(t.notes.size(), -1); size_t e = 0;
        for (size_t pos = 0; pos < N;) {
            while (e < ev.size() && ev[e].at <= pos) {
                const Note& n = t.notes[(size_t)ev[e].note];
                if (ev[e].on) { VoiceInput v; v.velocity = n.vel; v.pitchCents = 100.f * n.key; v.gainL = v.gainR = .15f + .65f * n.vel * n.vel; ids[(size_t)ev[e].note] = y.noteOn(v); }
                else if (ids[(size_t)ev[e].note] >= 0) { y.noteOff(ids[(size_t)ev[e].note]); ids[(size_t)ev[e].note] = -1; }
                ++e;
            }
            size_t m = std::min<size_t>(64, N - pos); if (e < ev.size()) m = std::min(m, ev[e].at - pos); if (m == 0) m = 1;
            const double beat = pos / spb;
            for (const Ramp& q : t.ramps) if (beat >= q.b0 && beat <= q.b1 + .02) {
                double u = std::clamp((beat - q.b0) / std::max(1e-9, q.b1 - q.b0), 0., 1.); if (q.shape == 2) u = u * u * (3 - 2 * u);
                const float v = q.shape == 1 && q.v0 > 0 && q.v1 > 0 ? (float)(q.v0 * std::pow((double)q.v1 / q.v0, u)) : (float)(q.v0 + (q.v1 - q.v0) * u);
                if (q.p == -1) y.setBend(v); else if (q.p == -2) y.setWheel(v); else y.set(q.p, toNorm(q.p, v));
            }
            y.render(&t.l[pos], &t.r[pos], (int)m); pos += m;
        }
        // the fader: its automation, then the ducks
        std::vector<float> g(N, 1);
        std::stable_sort(t.vols.begin(), t.vols.end(), [](const Vol& a, const Vol& b) { return a.b0 < b.b0; });
        if (!t.vols.empty()) { size_t k = 0; float db = t.vols[0].d0; for (size_t i = 0; i < N; ++i) { const double beat = i / spb; while (k + 1 < t.vols.size() && beat >= t.vols[k + 1].b0) ++k; const Vol& v = t.vols[k];
            if (beat >= v.b0) db = (float)(v.d0 + (v.d1 - v.d0) * std::clamp((beat - v.b0) / std::max(1e-9, v.b1 - v.b0), 0., 1.)); g[i] = db <= -80 ? 0 : std::pow(10.f, db / 20); } }
        for (const Duck& d : t.ducks) { const size_t a = (size_t)(d.beat * spb), n = (size_t)(d.len * spb), att = 240; // 5 ms down, then back up along a curve
            for (size_t i = 0; i < n && a + i < N; ++i) { const float u = (float)i / n; const float dip = i < att ? (float)i / att : (1 - u) * (1 - u); g[a + i] *= 1 - d.depth * std::min(1.f, dip); } }
        const float gl = t.gain * std::sqrt(.5f * (1 - t.pan)) * 1.41421f, gr = t.gain * std::sqrt(.5f * (1 + t.pan)) * 1.41421f;
        for (size_t i = 0; i < N; ++i) { t.l[i] *= gl * g[i]; t.r[i] *= gr * g[i]; }
    };
    std::vector<Track*> todo; for (Track& t : tracks) if (t.ins) todo.push_back(&t);
    size_t next = 0; std::mutex mu; std::vector<std::thread> pool;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency()); ++w) pool.emplace_back([&] { for (;;) { Track* t; { std::lock_guard<std::mutex> k(mu); if (next >= todo.size()) return; t = todo[next++]; } play(*t); } });
    for (auto& th : pool) th.join();
    for (Track* t : todo) {
        for (size_t i = 0; i < N; ++i) { L[i] += t->l[i]; R[i] += t->r[i]; }
        if (argc > 3) { FILE* st = std::fopen((std::string(argv[3]) + "/" + std::to_string(t - &tracks[0]) + ".f32").c_str(), "wb");
            if (st) { for (size_t i = 0; i < N; ++i) { const float x[2] = {t->l[i], t->r[i]}; std::fwrite(x, 4, 2, st); } std::fclose(st); } }
        std::vector<float>().swap(t->l); std::vector<float>().swap(t->r);
    }
    // master. First to the loudness asked for, so that the settings below mean the same for every song
    auto lift = [&](double to) { const float k = (float)std::pow(10., (to - loudness(L, R)) / 20); for (size_t i = 0; i < N; ++i) { L[i] *= k; R[i] *= k; } };
    lift(target);
    { // glue: 1.6:1 above 6 dB under the song's loudness, 30 ms attack, 250 ms release, both sides together
        const float thr = (float)std::pow(10., (target - 6) / 20), a = (float)std::exp(-1 / (.03 * sr)), r = (float)std::exp(-1 / (.25 * sr)); float env = 0;
        for (size_t i = 0; i < N; ++i) { const float p = std::sqrt(.5f * (L[i] * L[i] + R[i] * R[i])); env = p > env ? p + (env - p) * a : p + (env - p) * r; const float g = env > thr ? std::pow(env / thr, 1 / 1.6f - 1) : 1; L[i] *= g; R[i] *= g; }
    }
    for (int pass = 0; pass < 2; ++pass) { // twice, since the clip and the limiter take a little loudness away again
        lift(target);
        const float knee = .6f, top = .891f; // soft clip: straight up to -4.4 dBFS, then bending towards -1
        for (size_t i = 0; i < N; ++i) for (float* x : {&L[i], &R[i]}) { const float m = std::fabs(*x); if (m > knee) *x = std::copysign(knee + (top - knee) * std::tanh((m - knee) / (top - knee)), *x); }
    }
    const size_t ahead = 96; const float ceil = .891f, rel = (float)std::exp(-1 / (.08 * sr)); std::vector<float> want(N, 1), mins(N, 1);
    for (size_t i = 0; i < N; ++i) { const float p = std::max(std::fabs(L[i]), std::fabs(R[i])); want[i] = p > ceil ? ceil / p : 1; }
    for (size_t i = 0; i < N; ++i) { float m = 1; for (size_t k = i; k < std::min(N, i + 2 * ahead); ++k) m = std::min(m, want[k]); mins[i] = m; }
    { float g = 1; for (size_t i = 0; i < N; ++i) { g = mins[i] < g ? mins[i] : mins[i] + (g - mins[i]) * rel; want[i] = g; } }
    { double sum = 0; for (size_t i = 0; i < N; ++i) { sum += want[i]; if (i >= ahead) sum -= want[i - ahead]; const float g = (float)(sum / std::min(i + 1, ahead)); L[i] *= g; R[i] *= g; } } // the box average gives the gain a 2 ms slope instead of a step
    size_t last = N; while (last > 0 && std::fabs(L[last - 1]) < 1e-4f && std::fabs(R[last - 1]) < 1e-4f) --last; const size_t n = std::min(N, last + (size_t)(.2 * sr));
    FILE* f = std::fopen(argv[2], "wb"); if (!f) return 1; auto u32 = [&](uint32_t x) { std::fwrite(&x, 4, 1, f); }; auto u16 = [&](uint16_t x) { std::fwrite(&x, 2, 1, f); };
    std::fwrite("RIFF", 1, 4, f); u32(36 + (uint32_t)n * 4); std::fwrite("WAVEfmt ", 1, 8, f); u32(16); u16(1); u16(2); u32((uint32_t)sr); u32((uint32_t)sr * 4); u16(4); u16(16); std::fwrite("data", 1, 4, f); u32((uint32_t)n * 4);
    for (size_t i = 0; i < n; ++i) { const float fade = i + 4800 > n ? (n - i) / 4800.f : 1; for (float x : {L[i], R[i]}) u16((uint16_t)(int16_t)std::lrint(std::clamp(x * fade, -1.f, 1.f) * 32767)); }
    std::fclose(f); std::printf("%s: %.1f s, %.1f LUFS\n", argv[2], n / sr, loudness(L, R)); return 0;
}
