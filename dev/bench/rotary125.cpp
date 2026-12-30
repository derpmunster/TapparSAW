// The rotary speaker by itself (1.25), one sine at a time: how the level and the way to each microphone swing, how the motors get to speed, how loud and how dark it is, and what it costs.
//   g++ -std=c++17 -O2 -w dev/bench/rotary125.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/rotary125 && /tmp/rotary125 [swing|motor|tone|cpu]
#include "../../engine/Synth.h"
#include <chrono>
#include <complex>
#include <cstdio>
#include <random>
#include <vector>
using namespace engine;
static constexpr float SR = 44100;
struct Box { Line a, b; Rotary r; Box() { a.size(4000); b.size(4000); }
    void run(std::vector<float>& L, std::vector<float>& R, float rate, float depth, float push = 0, float mix = 1) { for (size_t i = 0; i < L.size(); i += 16) r.process(&L[i], &R[i], (int)std::min<size_t>(16, L.size() - i), SR, rate, depth, push, mix, mix, a, b); } };
static float pc(std::vector<float> v, float p) { std::sort(v.begin(), v.end()); return v[(size_t)(p * (v.size() - 1))]; }
int main(int argc, char** argv) {
    const std::string only = argc > 1 ? argv[1] : ""; auto want = [&](const char* s) { return only.empty() || only == s; };
    if (want("swing")) for (float rate : {.8f, 6.8f}) for (float depth : {.5f, 1.f}) {
        printf("rate %.1f depth %.1f   Hz: level swing dB / way ms (left mic, 5 to 95 %%)\n  ", rate, depth);
        for (float f : {60.f, 110.f, 180.f, 260.f, 380.f, 520.f, 700.f, 900.f, 1300.f, 2000.f, 3500.f, 5000.f, 8000.f}) {
            const int n = (int)(SR * (rate < 2 ? 5 : 2)); std::vector<float> L(n), R(n); for (int i = 0; i < n; ++i) L[i] = R[i] = .3f * std::sin(6.2831853 * f * i / SR); Box b; b.run(L, R, rate, depth);
            std::vector<float> lev, way; std::complex<double> z = 0; double last = 0, turns = 0; const double a = 1 - std::exp(-6.2831853 * std::min(60.f, .4f * f) / SR); std::complex<double> z2 = 0, z3 = 0;
            for (int i = 0; i < n; ++i) { z += (std::polar(1., -6.283185307179586 * f * i / SR) * (double)L[i] - z) * a; z2 += (z - z2) * a; z3 += (z2 - z3) * a; if (i > SR * .7f && i % 64 == 0) { double p = std::arg(z3); if (!way.empty()) { while (p - last > 3.14159265) p -= 6.2831853; while (p - last < -3.14159265) p += 6.2831853; } last = p; lev.push_back((float)(20 * std::log10(std::abs(z3) / .15 + 1e-9))); way.push_back((float)(-p / 6.2831853 / f * 1000)); } }
            printf("%.0f: %.1f/%.2f  ", f, pc(lev, .95f) - pc(lev, .05f), pc(way, .95f) - pc(way, .05f)); }
        printf("\n"); }
    if (want("motor")) { Box b; std::vector<float> L(16), R(16); float h = 0, d = 0; printf("wheel up: horn / drum turns a second at .1 s steps: ");
        for (int k = 0; k < (int)(1 * SR / 16); ++k) b.run(L, R, .8f, .5f); for (int k = 0; k < (int)(8 * SR / 16); ++k) { b.run(L, R, .8f, .5f, 1); if (k % (int)(.5f * SR / 16) == 0) printf("%.1f/%.1f ", b.r.speed[0], b.r.speed[1]); }
        printf("\nwheel down: "); for (int k = 0; k < (int)(8 * SR / 16); ++k) { b.run(L, R, .8f, .5f, 0); if (k % (int)(.5f * SR / 16) == 0) printf("%.1f/%.1f ", b.r.speed[0], b.r.speed[1]); } printf("\n"); }
    if (want("tone")) for (float depth : {0.f, .5f, 1.f}) { std::mt19937 g(3); std::normal_distribution<float> q; const int n = (int)SR * 8; std::vector<float> L(n), R(n), x(n); float p[3] = {}; for (int i = 0; i < n; ++i) { const float w = q(g); p[0] = .997f * p[0] + .03f * w; p[1] = .96f * p[1] + .05f * w; p[2] = .6f * p[2] + .1f * w; x[i] = L[i] = R[i] = .2f * (p[0] + p[1] + p[2]); }
        Box b; b.run(L, R, .8f, depth); printf("depth %.1f, dB against the sound that goes in (left, right): ", depth);
        for (float f = 50; f < 13000; f *= 1.5f) { double e[3] = {}; for (int c = 0; c < 3; ++c) { const auto& y = c == 0 ? x : c == 1 ? L : R; double s1 = 0, s2 = 0; const double w = 6.2831853 * f / SR, bw = std::exp(-6.2831853 * .1 * f / SR); for (int i = 0; i < n; ++i) { const double s = y[i] + 2 * bw * std::cos(w) * s1 - bw * bw * s2; const double o = s - s2 * bw * bw; s2 = s1; s1 = s; if (i > SR) e[c] += o * o; } } printf("%.0f:%+.1f/%+.1f ", f, 10 * std::log10(e[1] / e[0]), 10 * std::log10(e[2] / e[0])); }
        double a = 0, c = 0, d = 0, m = 0; for (int i = (int)SR; i < n; ++i) { a += x[i] * x[i]; c += L[i] * L[i]; d += R[i] * R[i]; m += .25f * (L[i] + R[i]) * (L[i] + R[i]); } printf("\n   all: left %+.1f right %+.1f in mono %+.1f dB\n", 10 * std::log10(c / a), 10 * std::log10(d / a), 10 * std::log10(m / a)); }
    if (want("cpu")) { Box b; const int n = (int)SR * 10; std::vector<float> L(n), R(n); for (int i = 0; i < n; ++i) L[i] = R[i] = .3f * std::sin(.03f * i); auto t = std::chrono::steady_clock::now(); b.run(L, R, 6.8f, .7f); printf("speaker: %.2f %% of a core\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 10);
        OrganAmp q; for (int i = 0; i < n; ++i) L[i] = R[i] = .3f * std::sin(.03f * i); t = std::chrono::steady_clock::now(); for (int i = 0; i + 16 <= n; i += 16) q.process(&L[i], &R[i], 16, .5f, SR); printf("amplifier: %.2f %% of a core\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() * 10); }
    return 0;
}
