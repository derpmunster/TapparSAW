// The sources of the Morph instruments added in 1.5, made here and nowhere else: TapparSAW playing its own patches for
// the Drum & Bass group, and plain signal processing for the Textures group (tape, vinyl, grains, tubes, air, drift).
// No recording goes in, so they are as free as the code. tools/bodies_15.sh turns them into instruments.
//   g++ -std=c++17 -O2 -w -I. tools/renders_15.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/renders && /tmp/renders <folder>
#include <cstdio>
#include <fstream>
#include <functional>
#include <memory>
#include <string>
#include <vector>
#include "engine/Synth.h"
using namespace engine;

constexpr double kRate = 44100;
using Buf = std::vector<float>;

static void writeWav(const std::string& path, const Buf& x) {
    float peak = 1e-9f; for (float v : x) peak = std::max(peak, std::fabs(v));
    std::ofstream f(path, std::ios::binary); auto u32 = [&](uint32_t v) { f.write((const char*)&v, 4); }; auto u16 = [&](uint16_t v) { f.write((const char*)&v, 2); };
    f.write("RIFF", 4); u32(36 + (uint32_t)x.size() * 2); f.write("WAVEfmt ", 8); u32(16); u16(1); u16(1); u32((uint32_t)kRate); u32((uint32_t)kRate * 2); u16(2); u16(16); f.write("data", 4); u32((uint32_t)x.size() * 2);
    for (float v : x) u16((uint16_t)(int16_t)std::lround(v / peak * .89f * 32767));
}

struct Noise { uint32_t s = 22222; float bi() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t)s / 2147483648.f; } float uni() { return .5f + .5f * bi(); } };
struct OnePole { float z = 0; float low(float x, float hz) { z += (x - z) * (1 - std::exp(-6.2831853f * hz / (float)kRate)); return z; } };
static double hzOf(int note) { return 440 * std::pow(2., (note - 69) / 12.); }

// TapparSAW playing one note; `move` runs every 256 samples, with the time in seconds, to turn knobs while it plays.
static Buf play(std::initializer_list<std::pair<int, float>> patch, int note, double secs, const std::function<void(Synth&, double)>& move = nullptr) {
    auto s = std::make_unique<Synth>(); s->setSampleRate(kRate); s->setTempo(174);
    for (auto& p : patch) s->set(p.first, toNorm(p.first, p.second));
    VoiceInput v; v.pitchCents = note * 100.f; v.gainL = v.gainR = .7f; v.velocity = .85f; s->noteOn(v);
    const int n = (int)(secs * kRate); Buf L(n), R(n), out(n);
    for (int i = 0; i < n; i += 256) { if (move) move(*s, i / kRate); s->render(&L[i], &R[i], std::min(256, n - i)); }
    for (int i = 0; i < n; ++i) out[i] = .5f * (L[i] + R[i]);
    return out;
}
static float saw(double& ph, double inc) { ph += inc; ph -= std::floor(ph); return (float)(2 * ph - 1); }

int main(int argc, char** argv) {
    if (argc < 2) { fprintf(stderr, "renders <folder>\n"); return 1; }
    const std::string dir = argv[1]; const double secs = 4;
    const int n = (int)(secs * kRate);

    // ---- Drum & Bass: basses the way the genre bends them, all at C3 so the bodies know their pitch
    const int c3 = 48;
    auto setReal = [](Synth& s, int p, float v) { s.set(p, toNorm(p, v)); };
    writeWav(dir + "/reese.wav", play({{O1Voices, 3}, {O1Detune, .42f}, {O1Mix, .9f}, {O1Width, .2f}, {O2Wave, 0}, {O2Level, .6f}, {O2Fine, -14}, {FType, 4}, {Cutoff, 1400}, {Reso, .15f}, {FEnv, 0}, {AAtt, 4}, {ASus, 1}, {ARel, 200}, {PhMix, .45f}, {PhRate, .18f}, {PhDepth, .8f}, {PhFeed, .5f}, {DistMix, .3f}, {DistDrive, .35f}, {DistType, 4}}, c3, secs));
    writeWav(dir + "/neuro.wav", play({{O1Voices, 3}, {O1Detune, .2f}, {O1Mix, .7f}, {O2Wave, 1}, {O2Level, .7f}, {O2PW, 25}, {FType, 9}, {Cutoff, 600}, {Reso, .6f}, {FEnv, 0}, {AAtt, 2}, {ASus, 1}, {ARel, 150}, {DistMix, .7f}, {DistDrive, .6f}, {DistType, 2}},
        c3, secs, [&](Synth& s, double t) { setReal(s, Cutoff, (float)(300 * std::pow(10., .5 + .5 * std::sin(6.2832 * t * 1.45)))); }));
    writeWav(dir + "/hoover.wav", play({{O1Voices, 7}, {O1Detune, .5f}, {O1Mix, .85f}, {O1Wave, 1}, {O2Wave, 1}, {O2Level, .5f}, {O2Oct, 1}, {FType, 0}, {Cutoff, 3000}, {Reso, .1f}, {FEnv, 0}, {AAtt, 3}, {ASus, 1}, {ARel, 200}, {LWave, 0}, {LRate, 1.3f}, {LPwm, .7f}, {PEnv, -4}, {ChMix, .4f}, {ChType, 3}}, c3, secs));
    writeWav(dir + "/talking.wav", play({{O1Voices, 2}, {O1Detune, .12f}, {O1Mix, .6f}, {O2Wave, 0}, {O2Level, .5f}, {FType, 9}, {Cutoff, 500}, {Reso, .7f}, {FEnv, 0}, {AAtt, 2}, {ASus, 1}, {ARel, 120}, {DistMix, .35f}, {DistDrive, .4f}, {DistType, 3}},
        c3, secs, [&](Synth& s, double t) { const double ph = std::fmod(t * .9, 1.); setReal(s, Cutoff, (float)(ph < .5 ? 350 * std::pow(6., ph * 2) : 2100 * std::pow(1 / 6., (ph - .5) * 2))); })); // "yoi, yoi"
    writeWav(dir + "/metal.wav", play({{O1Level, .5f}, {O1Voices, 1}, {O1Detune, 0}, {O1Mix, 0}, {O2Wave, 0}, {O2Level, .8f}, {O2Semi, 7}, {O2Fine, 23}, {O3Wave, 1}, {O3Level, .5f}, {O3Oct, 3}, {O3Semi, 1}, {FType, 6}, {Cutoff, 2500}, {Reso, .4f}, {FEnv, .2f}, {FDec, 400}, {FSus, .3f}, {ASus, 1}, {ARel, 150}, {DistMix, .8f}, {DistDrive, .55f}, {DistType, 9}, {PhMix, .5f}, {PhRate, .3f}, {PhFeed, .7f}}, c3, secs));
    writeWav(dir + "/liquid.wav", play({{O1Level, .25f}, {O1Voices, 1}, {O1Detune, 0}, {O1Mix, 0}, {O1Wave, 2}, {O2Wave, 3}, {O2Level, .9f}, {FType, 13}, {Cutoff, 900}, {Reso, .15f}, {FEnv, .25f}, {FDec, 500}, {FSus, .4f}, {AAtt, 6}, {ASus, 1}, {ARel, 250}, {ChMix, .25f}, {ChType, 1}}, c3, secs));
    writeWav(dir + "/foghorn.wav", play({{O1Voices, 2}, {O1Detune, .08f}, {O1Mix, .5f}, {O1Wave, 1}, {O2Wave, 1}, {O2Level, .7f}, {O2Oct, 1}, {O2PW, 40}, {FType, 14}, {Cutoff, 250}, {Reso, .35f}, {FDrive, .6f}, {FEnv, 0}, {AAtt, 20}, {ASus, 1}, {ARel, 300}, {DistMix, .4f}, {DistDrive, .5f}, {DistType, 13}},
        c3, secs, [&](Synth& s, double t) { setReal(s, Cutoff, (float)(220 * std::pow(9., std::min(1., t / 2.5)))); }));

    // ---- Textures: warmth and grain, at C4
    const double f0 = hzOf(60); Noise rng;
    { // tape: a soft chord through tape, with wow, flutter and hiss
        Buf x(n); double ph[3] = {}; OnePole tone, tone2, body, hiss; float wow = 0;
        for (int i = 0; i < n; ++i) { const double t = i / kRate; wow = (float)(.0045 * std::sin(6.2832 * .55 * t) + .0012 * std::sin(6.2832 * 6.8 * t)); float v = 0; const double r[3] = {1, 1.4983, 2.0}; for (int k = 0; k < 3; ++k) v += saw(ph[k], f0 * r[k] * (1 + wow) / kRate) * (k ? .5f : .8f);
            v = tone2.low(tone.low(std::tanh(1.8f * v) * .8f, 2000), 2600); v += .6f * body.low(v, 220); x[i] = v + hiss.low(rng.bi(), 6000) * .012f; }
        writeWav(dir + "/tape.wav", x);
    }
    { // vinyl: a mellow tone, crackle and surface noise
        Buf x(n); double ph = 0; OnePole surf, tone; float pop = 0;
        for (int i = 0; i < n; ++i) { const double t = i / kRate; ph += f0 * (1 + .003 * std::sin(6.2832 * .56 * t)) / kRate; const float s = (float)(std::sin(6.2832 * ph) + .35 * std::sin(12.566 * ph) + .12 * std::sin(18.85 * ph));
            if (rng.uni() < 22 / kRate) pop = rng.bi() * (rng.uni() < .2f ? .9f : .3f); pop *= .82f;
            x[i] = tone.low(s, 2500) * .6f + pop + surf.low(rng.bi(), 1800) * .035f; }
        writeWav(dir + "/vinyl.wav", x);
    }
    { // grain cloud: short windowed grains of a saw pad, scattered in time, some an octave up
        Buf src = play({{O1Voices, 5}, {O1Detune, .3f}, {O1Mix, .7f}, {FType, 13}, {Cutoff, 2400}, {AAtt, 50}, {ASus, 1}, {ARel, 300}, {ChMix, .3f}, {ChType, 4}}, 60, secs + 1), x(n);
        for (int g = 0; g < (int)(secs * 90); ++g) { const int at = (int)(rng.uni() * (n - 6000)), len = 1300 + (int)(rng.uni() * 2200), from = (int)(kRate * .3 + rng.uni() * (src.size() - kRate * .3 - 2 * len)); const double speed = rng.uni() < .25f ? 2 : 1; const float a = .2f + .25f * rng.uni();
            for (int k = 0; k < len && at + k < n; ++k) { const float w = .5f - .5f * std::cos(6.2832f * k / len); const double p = from + k * speed; const int i0 = (int)p; x[at + k] += a * w * (src[i0] + (float)(p - i0) * (src[i0 + 1] - src[i0])); } }
        writeWav(dir + "/grains.wav", x);
    }
    { // tube glow: a pure tone through a tube that drifts in its bias
        Buf x(n); double ph = 0; OnePole tone;
        for (int i = 0; i < n; ++i) { const double t = i / kRate; ph += f0 / kRate; const float bias = .35f + .15f * (float)std::sin(6.2832 * .3 * t), v = (float)std::sin(6.2832 * ph) * 1.6f;
            x[i] = tone.low(std::tanh(v + bias) - std::tanh(bias), 5000); }
        writeWav(dir + "/tube.wav", x);
    }
    { // air: breath through a row of resonances on the harmonics, and a faint tone under it
        Buf x(n); double ph = 0; struct Res { float a1, a2, b, y1 = 0, y2 = 0; } r[8];
        for (int k = 0; k < 8; ++k) { const double w = 6.2832 * f0 * (k + 1) / kRate, rr = 1 - 7 * std::sqrt(k + 1.) * 6.2832 / kRate; r[k].a1 = (float)(2 * rr * std::cos(w)); r[k].a2 = (float)(-rr * rr); r[k].b = (float)((1 - rr) * 2 / (k + 1)); }
        OnePole breath;
        for (int i = 0; i < n; ++i) { const double t = i / kRate; const float e = rng.bi() * (.8f + .2f * (float)std::sin(6.2832 * 4.7 * t)); float v = 0; for (auto& q : r) { const float y = q.b * e + q.a1 * q.y1 + q.a2 * q.y2; q.y2 = q.y1; q.y1 = y; v += y; }
            ph += f0 / kRate; x[i] = v * 4 + .2f * (float)std::sin(6.2832 * ph) + .03f * (rng.bi() - breath.low(rng.bi(), 400)); }
        writeWav(dir + "/air.wav", x);
    }
    { // analog drift: three saws that wander apart and back, a filter that breathes with them
        Buf x(n); double ph[3] = {}; float drift[3] = {}; OnePole f1, f2, f3, f4;
        for (int i = 0; i < n; ++i) { const double t = i / kRate; float v = 0;
            for (int k = 0; k < 3; ++k) { drift[k] += (rng.bi() * .012f - drift[k]) * (float)(3 / kRate) + rng.bi() * 2e-5f; v += saw(ph[k], f0 * (1 + drift[k] + .002 * (k - 1)) / kRate) * .4f; }
            const float hz = (float)(900 * std::pow(2., .8 * std::sin(6.2832 * .21 * t))); x[i] = f4.low(f3.low(f2.low(f1.low(v, hz), hz), hz), hz) * 1.6f; }
        writeWav(dir + "/drift.wav", x);
    }
    return 0;
}
