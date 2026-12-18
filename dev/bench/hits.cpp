#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include <algorithm>
#include "engine/Instrument.h"
using namespace engine;
int main(int c, char** a) { // the same note twelve times: loudness of its first 60 ms and first 250 ms
    auto run = [&](const char* what, float key, std::initializer_list<std::pair<int, float>> set) { double m60 = 0, m250 = 0, lo = 99, hi = -99, s1 = 0, s2 = 0, q1 = 0, q2 = 0; const int N = 60; auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); for (auto& p : set) s.set(p.first, toNorm(p.first, p.second)); s.set(ARel, toNorm(ARel, 30)); double us = 0;
        for (int k = 0; k < N; ++k) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = .5f; const int id = s.noteOn(v); std::vector<float> L(12000), R(12000); auto t = std::chrono::steady_clock::now(); s.render(L.data(), R.data(), 16); us += std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t).count(); s.render(&L[16], &R[16], 11984); double e = 0, f = 0; for (int j = 0; j < 12000; ++j) { const double x = L[j] * L[j] + R[j] * R[j]; f += x; if (j < 2880) e += x; } const double d = 10 * log10(e / 2880), g = 10 * log10(f / 12000); s1 += d; q1 += d * d; s2 += g; q2 += g * g; lo = std::min(lo, d); hi = std::max(hi, d); s.noteOff(id); std::vector<float> x(9600), y(9600); s.render(x.data(), y.data(), 9600); }
        printf("%-30s first 60 ms: sd %.2f dB, range %.1f dB | first 250 ms: sd %.2f dB | note start %.0f us\n", what, sqrt(std::max(0., q1 / N - s1 * s1 / N / N)), hi - lo, sqrt(std::max(0., q2 / N - s2 * s2 / N / N)), us / N); };
    run("default super saw", 60, {}); run("super saw, low", 40, {}); run("16 voices", 60, {{O1Voices, 16}}); run("narrow, 3 voices", 55, {{O1Voices, 3}, {O1Detune, .1f}}); run("saw + pulse, same octave", 60, {{O2Level, .7f}}); run("saw + saw an octave up", 60, {{O2Level, .7f}, {O2Wave, 0}, {O2Oct, 3}}); run("three oscillators, 1 voice each", 48, {{O1Voices, 1}, {O2Level, .7f}, {O2Wave, 0}, {O3Level, .7f}, {O2Fine, 4}});
    run("separated, 3 x 7 voices", 60, {{O1Sep, .8f}, {O2Level, .6f}, {O2Voices, 7}, {O2Sep, 1}, {O3Level, .5f}, {O3Voices, 7}, {O3Oct, 3}, {O3Sep, 1}}); run("minor chord stack", 60, {{O1Stack, 6}, {O1Voices, 9}}); }
