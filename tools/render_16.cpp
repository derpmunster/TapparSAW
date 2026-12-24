// Plays a song written by tools/demo_16.py through TapparSAW and writes a WAV: every sound, drums included, is TapparSAW,
// and so is every effect on a track. This program only moves knobs, rides faders and masters the sum.
// The song file has one item per line:
//   song <bpm> <beats> <loudness LUFS>
//   track <id> <gain dB> <pan -1..1> <preset name or Init>|<param index>=<real value>|...
//   note <track> <beat> <length in beats> <midi note> <velocity 0..1>
//   ramp <track> <beat from> <beat to> <param> <real from> <real to> <shape>   knob automation. Shape 0 a straight line, 1 even in ratio
//                                                                              (for cutoff and times), 2 eased at both ends.
//                                                                              Param -1 is the pitch wheel (-1..1), -2 the mod wheel (0..1),
//                                                                              -3 the expression pedal (CC 11, 0..1: the held real instruments, 1.11).
//   pedal <track> <beat> <1 down, 0 up>                                        the sustain pedal: while it is down, keys let go keep sounding, as FL Studio
//                                                                              holds them, and the pianos' strings hear it (1.11)
//   vol <track> <beat from> <beat to> <dB from> <dB to>                        the track's fader; it stays where the last one left it
//   duck <track> <beat> <depth 0..1> <length in beats>                         the fader dips and comes back: side-chain pumping
//   bus <id 40..63> <gain dB> <wet 0|1> |<param index>=<real value>|...          a mixer bus: TapparSAW's own effects section (distortion, phaser, chorus,
//                                                                              delay, EQ, reverb, compressor) with these settings. Wet 1 gives back
//                                                                              only what the effects add, for reverb and delay sends. vol and duck work on a bus too.
//   send <track or bus> <bus> <dB>                                             a copy after the fader into a bus with a higher id
//   sendvol <track or bus> <bus> <beat from> <beat to> <dB from> <dB to>       rides that send (a delay throw)
//   out <track or bus> <bus>                                                   its output goes to that bus instead of the master
//   width <times>   the side signal above 250 Hz times this (1 leaves the mix as it is)
//   clean           before the tracks: every track 9 dB softer, so that no chord reaches the synth's own ceiling, and no master: the mix goes out as raw 32-bit floats L R, for a reel that levels its own parts (tools/site_116.py)
//   Bus 63, when there is one, is the master bus: the whole mix runs through it before the mastering below. A ramp on a bus moves that bus's knob (real values).
//   balance <most dB> <nine dB values>                                         the tonal balance the master is brought towards: the level of the octaves at 63 Hz to 16 kHz
//                                                                              against the average of 250 Hz to 2 kHz; no octave is moved by more than the first number
// Usage: render_16 song.txt out.wav [stem folder]. With a stem folder each track is also written there as raw float L R pairs
// (<id>.f32, after its fader and pan, before the master), for checking the balance.
// The master: a slow 1.6:1 glue compressor, the loudness asked for (ITU BS.1770), a soft clip for the drum peaks and a look-ahead limiter to -1 dBFS.
// Kept with the demo reel as a record.
#include <algorithm>
#include <cmath>
#include <complex>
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
struct Send { int to; float db; std::vector<Vol> vols; };
struct Track { float gain = 1, pan = 0; std::vector<std::pair<double, int>> pedals; std::unique_ptr<Instrument> ins; std::unique_ptr<Effects> fx; Patch patch; bool wet = false; int out = -1; std::vector<Send> sends; std::vector<Note> notes; std::vector<Ramp> ramps; std::vector<Vol> vols; std::vector<Duck> ducks; std::vector<float> l, r; };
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
    std::ifstream in(argv[1]); std::string line; double bpm = 120, beats = 0, target = -14; std::vector<Track> tracks(64); float most = 0, aim[9] = {}, wide = 1; bool matching = false, clean = false;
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
            if (clean) t.ins->synth.set(Volume, toNorm(Volume, toReal(Volume, t.ins->synth.get(Volume)) - 9)); // clear of the synth's own ceiling, whatever is played
        } else if (what == "note") { int id; Note n; s >> id >> n.beat >> n.len >> n.key >> n.vel; tracks[id].notes.push_back(n); }
        else if (what == "ramp") { int id; Ramp m; s >> id >> m.b0 >> m.b1 >> m.p >> m.v0 >> m.v1 >> m.shape; tracks[id].ramps.push_back(m); }
        else if (what == "pedal") { int id, down; double b; s >> id >> b >> down; tracks[id].pedals.push_back({b, down}); }
        else if (what == "vol") { int id; Vol v; s >> id >> v.b0 >> v.b1 >> v.d0 >> v.d1; tracks[id].vols.push_back(v); }
        else if (what == "bus") {
            int id, wet; float db; s >> id >> db >> wet; std::string rest; std::getline(s, rest); Track& t = tracks[id]; t.gain = std::pow(10.f, db / 20); t.wet = wet != 0; t.fx = std::make_unique<Effects>(); t.fx->prepare(sr);
            for (int i = 0; i < NumParams; ++i) t.patch.v[i] = kParams[i].def; for (int i : {DistMix, PhMix, ChMix, DlMix, RvMix, CMix}) t.patch.v[i] = 0; t.patch.sr = sr; t.patch.bpm = bpm;
            std::stringstream r(rest); std::string part; while (std::getline(r, part, '|')) if (part.find('=') != std::string::npos) t.patch.v[std::atoi(part.c_str())] = (float)std::atof(part.c_str() + part.find('=') + 1);
        }
        else if (what == "send") { int id; Send x; s >> id >> x.to >> x.db; if (x.to <= id || x.to < 40) { std::fprintf(stderr, "send %d to %d: a send goes to a bus with a higher id\n", id, x.to); return 1; } tracks[id].sends.push_back(x); }
        else if (what == "sendvol") { int id, to; Vol v; s >> id >> to >> v.b0 >> v.b1 >> v.d0 >> v.d1; for (Send& x : tracks[id].sends) if (x.to == to) x.vols.push_back(v); }
        else if (what == "width") s >> wide;
        else if (what == "clean") clean = true;
        else if (what == "balance") { s >> most; for (float& x : aim) s >> x; matching = true; }
        else if (what == "out") { int id, to; s >> id >> to; tracks[id].out = to; }
        else if (what == "duck") { int id; Duck d; s >> id >> d.beat >> d.depth >> d.len; tracks[id].ducks.push_back(d); }
    }
    const double spb = sr * 60 / bpm; const size_t N = (size_t)((beats + 12) * spb); std::vector<float> L(N), R(N); // 12 beats for the tails
    auto curve = [&](std::vector<Vol>& vols, std::vector<float>& g, float start) { // a fader line over the whole song
        std::stable_sort(vols.begin(), vols.end(), [](const Vol& a, const Vol& b) { return a.b0 < b.b0; });
        size_t k = 0; float db = vols.empty() ? start : vols[0].d0 + (start - 0); for (size_t i = 0; i < N; ++i) { if (!vols.empty()) { const double beat = i / spb; while (k + 1 < vols.size() && beat >= vols[k + 1].b0) ++k; const Vol& v = vols[k];
            if (beat >= v.b0) db = (float)(v.d0 + (v.d1 - v.d0) * std::clamp((beat - v.b0) / std::max(1e-9, v.b1 - v.b0), 0., 1.)); } g[i] = db <= -80 ? 0 : std::pow(10.f, db / 20); }
    };
    auto fade = [&](Track& t) { // the fader: its automation, then the ducks, then pan
        std::vector<float> g(N, 1); if (!t.vols.empty()) curve(t.vols, g, 0);
        for (const Duck& d : t.ducks) { const size_t a = (size_t)(d.beat * spb), n = (size_t)(d.len * spb), att = 240; // 5 ms down, then back up along a curve
            for (size_t i = 0; i < n && a + i < N; ++i) { const float u = (float)i / n; const float dip = i < att ? (float)i / att : (1 - u) * (1 - u); g[a + i] *= 1 - d.depth * std::min(1.f, dip); } }
        const float gl = t.gain * std::sqrt(.5f * (1 - t.pan)) * 1.41421f, gr = t.gain * std::sqrt(.5f * (1 + t.pan)) * 1.41421f;
        for (size_t i = 0; i < N; ++i) { t.l[i] *= gl * g[i]; t.r[i] *= gr * g[i]; }
    };
    auto play = [&](Track& t) {
        Synth& y = t.ins->synth; t.l.assign(N, 0); t.r.assign(N, 0);
        struct Ev { size_t at; int what; int note; }; std::vector<Ev> ev; // what: 0 key up, 1 pedal up, 2 pedal down, 3 key down, in that order at the same time
        for (size_t i = 0; i < t.notes.size(); ++i) { ev.push_back({(size_t)(t.notes[i].beat * spb), 3, (int)i}); ev.push_back({(size_t)((t.notes[i].beat + t.notes[i].len) * spb), 0, (int)i}); }
        for (auto [b, down] : t.pedals) ev.push_back({(size_t)(b * spb), down ? 2 : 1, -1});
        std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.at != b.at ? a.at < b.at : a.what < b.what; });
        std::stable_sort(t.ramps.begin(), t.ramps.end(), [](const Ramp& a, const Ramp& b) { return a.b0 < b.b0; });
        std::vector<int> ids(t.notes.size(), -1); std::vector<std::pair<int, int>> held; bool pedal = false; size_t e = 0; // held: key and voice of the notes the pedal keeps
        for (size_t pos = 0; pos < N;) {
            while (e < ev.size() && ev[e].at <= pos) {
                const int w = ev[e].what; const size_t i = (size_t)ev[e].note;
                if (w == 3) {
                    const Note& n = t.notes[i];
                    for (size_t k = 0; k < held.size(); ++k) if (held[k].first == n.key) { y.noteOff(held[k].second); held.erase(held.begin() + (long)k); break; } // the same string struck again
                    VoiceInput v; v.velocity = n.vel; v.pitchCents = 100.f * n.key; v.gainL = v.gainR = .15f + .65f * n.vel * n.vel; int id = y.noteOn(v);
                    if (id < 0) { id = y.quietest(); y.kill(id); for (int& x : ids) if (x == id) x = -1; for (size_t k = 0; k < held.size(); ++k) if (held[k].second == id) { held.erase(held.begin() + (long)k); break; } id = y.noteOn(v); } // every voice busy: the oldest goes, as in the plugin
                    ids[i] = id;
                } else if (w == 0) { if (ids[i] >= 0) { if (pedal) held.push_back({t.notes[i].key, ids[i]}); else y.noteOff(ids[i]); ids[i] = -1; } }
                else if (w == 2) { pedal = true; y.setPedal(true); }
                else { pedal = false; y.setPedal(false); for (auto [k, id] : held) y.noteOff(id); held.clear(); }
                ++e;
            }
            size_t m = std::min<size_t>(64, N - pos); if (e < ev.size()) m = std::min(m, ev[e].at - pos); if (m == 0) m = 1;
            const double beat = pos / spb;
            for (const Ramp& q : t.ramps) if (beat >= q.b0 && beat <= q.b1 + .02) {
                double u = std::clamp((beat - q.b0) / std::max(1e-9, q.b1 - q.b0), 0., 1.); if (q.shape == 2) u = u * u * (3 - 2 * u);
                const float v = q.shape == 1 && q.v0 > 0 && q.v1 > 0 ? (float)(q.v0 * std::pow((double)q.v1 / q.v0, u)) : (float)(q.v0 + (q.v1 - q.v0) * u);
                if (q.p == -1) y.setBend(v); else if (q.p == -2) y.setWheel(v); else if (q.p == -3) y.setExpression(11, v); else y.set(q.p, toNorm(q.p, v));
            }
            y.render(&t.l[pos], &t.r[pos], (int)m); pos += m;
        }
        fade(t);
    };
    std::vector<std::vector<float>> inL(64), inR(64); for (int i = 40; i < 64; ++i) if (tracks[i].fx) { inL[i].assign(N, 0); inR[i].assign(N, 0); }
    std::mutex mu;
    auto deliver = [&](Track& t) { // to the master or its bus, and to its sends; then the track's sound is let go
        const int id = (int)(&t - &tracks[0]); std::lock_guard<std::mutex> k(mu);
        std::vector<float>& dl = t.out >= 0 ? inL[t.out] : L; std::vector<float>& dr = t.out >= 0 ? inR[t.out] : R; for (size_t i = 0; i < N; ++i) { dl[i] += t.l[i]; dr[i] += t.r[i]; }
        for (Send& x : t.sends) { std::vector<float> g(N); curve(x.vols, g, x.db); if (x.vols.empty()) std::fill(g.begin(), g.end(), std::pow(10.f, x.db / 20)); for (size_t i = 0; i < N; ++i) { inL[x.to][i] += t.l[i] * g[i]; inR[x.to][i] += t.r[i] * g[i]; } }
        if (argc > 3) { FILE* st = std::fopen((std::string(argv[3]) + "/" + std::to_string(id) + ".f32").c_str(), "wb");
            if (st) { for (size_t i = 0; i < N; ++i) { const float x[2] = {t.l[i], t.r[i]}; std::fwrite(x, 4, 2, st); } std::fclose(st); } }
        std::vector<float>().swap(t.l); std::vector<float>().swap(t.r);
    };
    auto through = [&](Track& t, std::vector<float>& l, std::vector<float>& r) { // a bus: the effects section over what came in
        float k = 0;
        if (t.wet) { Effects probe; probe.prepare(sr); std::vector<float> a(16), b(16); for (int w = 0; w < 640; ++w) { std::fill(a.begin(), a.end(), 0.f); std::fill(b.begin(), b.end(), 0.f); if (w == 639) a[0] = b[0] = 1; probe.process(a.data(), b.data(), 16, t.patch, bpm); if (w == 639) k = a[0]; } /* the effects section takes 16 samples at a time, as the synth feeds it */ }
        std::vector<float> dryL, dryR; if (t.wet) { dryL = l; dryR = r; }
        for (size_t pos = 0; pos < N; pos += 16) {
            const double beat = pos / spb; for (const Ramp& q : t.ramps) if (q.p >= 0 && beat >= q.b0 && beat <= q.b1 + .02) { double u = std::clamp((beat - q.b0) / std::max(1e-9, q.b1 - q.b0), 0., 1.); if (q.shape == 2) u = u * u * (3 - 2 * u);
                t.patch.v[q.p] = q.shape == 1 && q.v0 > 0 && q.v1 > 0 ? (float)(q.v0 * std::pow((double)q.v1 / q.v0, u)) : (float)(q.v0 + (q.v1 - q.v0) * u); }
            t.fx->process(&l[pos], &r[pos], (int)std::min<size_t>(16, N - pos), t.patch, bpm);
        }
        if (t.wet) for (size_t i = 0; i < N; ++i) { l[i] -= k * dryL[i]; r[i] -= k * dryR[i]; }
    };
    std::vector<Track*> todo; for (int i = 0; i < 40; ++i) if (tracks[i].ins) todo.push_back(&tracks[i]);
    size_t next = 0; std::mutex pick; std::vector<std::thread> pool;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency()); ++w) pool.emplace_back([&] { for (;;) { Track* t; { std::lock_guard<std::mutex> k(pick); if (next >= todo.size()) return; t = todo[next++]; } play(*t); deliver(*t); } });
    for (auto& th : pool) th.join();
    for (int i = 40; i < 63; ++i) if (tracks[i].fx) { Track& t = tracks[i]; t.l.swap(inL[i]); t.r.swap(inR[i]); through(t, t.l, t.r); fade(t); deliver(t); }
    if (tracks[63].fx) through(tracks[63], L, R);
    { // the bass in the middle: below 120 Hz the difference between left and right is taken out
        const float g = std::tan(3.14159265f * 120 / (float)sr), a1 = 1 / (1 + g * (g + 1.4142f)), a2 = g * a1, a3 = g * a2; float z1 = 0, z2 = 0;
        for (size_t i = 0; i < N; ++i) { const float side = .5f * (L[i] - R[i]), v3 = side - z2, v1 = a1 * z1 + a2 * v3, v2 = z2 + a2 * z1 + a3 * v3; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; L[i] -= v2; R[i] += v2; }
    }
    if (wide != 1) { // width: what differs between left and right above 250 Hz is turned up, the low end stays where it is
        const float c = (float)std::exp(-2 * 3.14159265 * 250 / sr); float z = 0;
        for (size_t i = 0; i < N; ++i) { const float side = .5f * (L[i] - R[i]); z = side + (z - side) * c; const float add = (wide - 1) * (side - z); L[i] += add; R[i] -= add; }
    }
    if (matching) { // tonal balance: measure the octaves of the whole song, then bend it towards the balance asked for with a smooth curve that leaves the timing alone
        size_t M = 1; while (M < N) M <<= 1; typedef std::complex<float> C;
        auto fft = [&](std::vector<C>& a, bool back) { const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
            for (size_t len = 2; len <= n; len <<= 1) { const double ang = 2 * 3.14159265358979 / len * (back ? 1 : -1); const std::complex<double> wl(std::cos(ang), std::sin(ang)); std::vector<C> w(len / 2); std::complex<double> x(1, 0); for (size_t k = 0; k < len / 2; ++k) { w[k] = C((float)x.real(), (float)x.imag()); x *= wl; }
                for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { const C u = a[i + k], v = a[i + k + len / 2] * w[k]; a[i + k] = u + v; a[i + k + len / 2] = u - v; } } };
        std::vector<C> A(M), B(M); for (size_t i = 0; i < N; ++i) { A[i] = L[i]; B[i] = R[i]; } fft(A, false); fft(B, false);
        double e[9] = {}; const double hz = sr / M; for (size_t k = 1; k < M / 2; ++k) { const double f = k * hz; const int b = (int)std::floor(std::log2(f / 63) + .5); if (b >= 0 && b < 9) e[b] += std::norm(A[k]) + std::norm(B[k]); }
        double db[9], mid = 0; for (int b = 0; b < 9; ++b) db[b] = 10 * std::log10(e[b] + 1e-30); for (int b = 2; b <= 5; ++b) mid += db[b] / 4;
        float fix[9]; std::printf("balance, octaves 63 Hz to 16 kHz, was:"); for (int b = 0; b < 9; ++b) { std::printf(" %.1f", db[b] - mid); fix[b] = std::clamp(aim[b] - (float)(db[b] - mid), -most, most); } std::printf("\n         moved by:"); for (float x : fix) std::printf(" %+.1f", x); std::printf("\n");
        for (size_t k = 0; k <= M / 2; ++k) { const double f = std::max(k * hz, 1.); double pos = std::log2(f / 63); float g; if (pos <= -1) g = 0; else if (pos < 0) g = fix[0] * (float)(pos + 1); else if (pos >= 8) g = fix[8]; else { const int b = (int)pos; const double u = pos - b, v = u * u * (3 - 2 * u); g = (float)(fix[b] + (fix[b + 1] - fix[b]) * v); }
            const float m = std::pow(10.f, g / 20); A[k] *= m; B[k] *= m; if (k && k < M / 2) { A[M - k] *= m; B[M - k] *= m; } }
        fft(A, true); fft(B, true); for (size_t i = 0; i < N; ++i) { L[i] = A[i].real() / M; R[i] = B[i].real() / M; }
    }
    if (clean) { size_t last = N; while (last > 0 && std::fabs(L[last - 1]) < 1e-5f && std::fabs(R[last - 1]) < 1e-5f) --last; FILE* f = std::fopen(argv[2], "wb"); if (!f) return 1; for (size_t i = 0; i < last; ++i) { const float x[2] = {L[i], R[i]}; std::fwrite(x, 4, 2, f); } std::fclose(f); return 0; }
    // master. First to the loudness asked for, so that the settings below mean the same for every song
    auto lift = [&](double to) { const float k = (float)std::pow(10., (to - loudness(L, R)) / 20); for (size_t i = 0; i < N; ++i) { L[i] *= k; R[i] *= k; } };
    lift(target);
    { // glue: 1.6:1 above 6 dB under the song's loudness, 30 ms attack, 250 ms release, both sides together
        const float thr = (float)std::pow(10., (target - 6) / 20), a = (float)std::exp(-1 / (.03 * sr)), r = (float)std::exp(-1 / (.25 * sr)); float env = 0;
        for (size_t i = 0; i < N; ++i) { const float p = std::sqrt(.5f * (L[i] * L[i] + R[i] * R[i])); env = p > env ? p + (env - p) * a : p + (env - p) * r; const float g = env > thr ? std::pow(env / thr, 1 / 1.6f - 1) : 1; L[i] *= g; R[i] *= g; }
    }
    float clipped = 0; // the highest peak the soft clip meets, to see how hard it works on a sound with sharp attacks (a piano)
    for (int pass = 0; pass < 2; ++pass) { // twice, since the clip and the limiter take a little loudness away again
        lift(target); if (!pass) for (size_t i = 0; i < N; ++i) clipped = std::max({clipped, std::fabs(L[i]), std::fabs(R[i])});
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
    std::fclose(f); std::printf("%s: %.1f s, %.1f LUFS, peak into the clip %+.1f dBFS\n", argv[2], n / sr, loudness(L, R), 20 * std::log10(clipped + 1e-9)); return 0;
}
