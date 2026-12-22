// A real player's line played again by our guitar model: the same picks at the same moments, just as loud, along the same pitch
// curve (bends, vibrato and slides included), so what still differs is the sound of the string and not what is played.
//   g++ -std=c++17 -O2 -w -DTAPPARSAW_BENCH -I. dev/bench/replay.cpp -o /tmp/replay
//   /tmp/replay <line.txt from realsolo.py write> <out.f32> [model] [pick pickup mute tone human]      raw mono float32, 44.1 kHz
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>
#include "engine/Models.h"
using namespace engine;
int main(int argc, char** argv) {
    if (argc < 3) return 1; const char* name = argc > 3 ? argv[3] : "Humbucker Guitar"; int m = -1; for (int i = 0; i < kNumInstruments; ++i) if (!std::strcmp(kInstruments[i], name)) m = i; if (m < 0) return 2;
    float k[6] = {.7f, .8f, .3f, .3f, .5f, 0}; for (int i = 0; i < 5 && 4 + i < argc; ++i) k[i] = (float)std::atof(argv[4 + i]);
    struct Ev { double a, b; float level; std::vector<float> note; int s = -1; }; std::vector<Ev> E; FILE* f = std::fopen(argv[1], "r"); if (!f) return 3;
    { double a, b; float l; int n; while (std::fscanf(f, "%lf %lf %f %d", &a, &b, &l, &n) == 4) { Ev e{a, b, l}; for (int i = 0; i < n; ++i) { float v; if (std::fscanf(f, "%f", &v) == 1) e.note.push_back(v); } E.push_back(e); } std::fclose(f); }
    const double sr = 44100; const auto& K = GuitarKind::kind(m); double end = 0; for (auto& e : E) end = std::max(end, e.b); const long total = (long)((end + .5) * sr) / 16 * 16; std::vector<float> x(total + 64, 0.f), y;
    int was = -1; float wasNote = 0; for (auto& e : E) if (!e.note.empty()) { const float q = e.note[std::min<size_t>(e.note.size() - 1, 6)]; int s = GuitarKind::leadString(K, q); if (was >= 0 && std::fabs(q - wasNote) < 3.5f && q - K.open[was] > -.4f && q - K.open[was] < 20) s = was; e.s = was = s; wasNote = q; } // the hand stays on a string while the line moves by small steps
    std::vector<std::unique_ptr<Guitar>> g; for (int s = 0; s < 6; ++s) g.push_back(std::make_unique<Guitar>()); FretHand hand; int on[6]; std::fill(on, on + 6, -1); size_t next = 0; GuitarChamber room;
    for (long i = 0; i < total; i += 16) { const double t = i / sr; hand.now = i;
        while (next < E.size() && E[next].a <= t) { const Ev& e = E[next]; if (e.s >= 0) { ModelIn in{}; in.sr = sr; in.hz = 440 * std::exp2((e.note[0] - 69) / 12); in.vel = std::clamp((std::pow(std::pow(10.f, e.level / 20), .8f) - .1f) / .9f, .08f, 1.f); std::copy(k, k + 6, in.k); in.string = e.s; in.hand = &hand; g[e.s]->strike(m, in, 7 + (uint32_t)next, on[e.s] >= 0); on[e.s] = (int)next; } ++next; }
        for (int s = 0; s < 6; ++s) if (on[s] >= 0) { const Ev& e = E[on[s]]; const double u = (t - e.a) / .005; const int j = std::min((int)u, (int)e.note.size() - 1), j2 = std::min(j + 1, (int)e.note.size() - 1); const float q = e.note[j] + (e.note[j2] - e.note[j]) * (float)std::clamp(u - j, 0., 1.);
            ModelIn in{}; in.sr = sr; in.hz = 440 * std::exp2((q - 69) / 12); in.vel = .8f; std::copy(k, k + 6, in.k); in.string = s; in.hand = &hand; in.up = t >= e.b || (next < E.size() && E[next - 1].s != s && t > E[next - 1].a); in.stop = 2.2f; g[s]->render(&x[i], 16, in, 1.f); }
        float R[16]; std::copy(&x[i], &x[i] + 16, R); room.process(&x[i], R, 16, m, k[3], k[2], sr, &hand); for (int j = 0; j < 16; ++j) x[i + j] = .5f * (x[i + j] + R[j]); }
    FILE* o = std::fopen(argv[2], "wb"); if (!o) return 4; std::fwrite(x.data(), 4, total, o); std::fclose(o); std::printf("%zu picks, %.1f s\n", E.size(), end);
}
