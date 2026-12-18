#include <algorithm>
#include <complex>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; using Buf = std::vector<float>;
static double level(const Buf& b, double hz, double sr, size_t from, size_t n) { std::complex<double> s = 0; for (size_t i = 0; i < n; ++i) { double w = .5 - .5 * cos(2 * M_PI * i / n); s += b[from + i] * w * std::polar(1., -2 * M_PI * hz * i / sr); } return 4 * std::abs(s) / n; }
static const char* nm(int m) { static char t[8][8]; static int k = 0; static const char* n[] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"}; k = (k + 1) % 8; snprintf(t[k], 8, "%s%d", n[(m + 120) % 12], m / 12 - 1); return t[k]; }
struct Rig {
    std::unique_ptr<Synth> sp = std::make_unique<Synth>(); Synth& s = *sp; Buf L, R; std::vector<int> v;
    Rig(const char* pattern, int steps, int mode = 1, int keys = 0, int fit = 1) {
        s.setSampleRate(48000); s.setMulticore(false); for (int p : {O1Mix, O1Detune, O1Width, Drift, FEnv, FKey, Reso, FDrive}) s.set(p, p == FEnv ? .5f : 0); set(Cutoff, 20000); set(ASus, 1);
        set(O1Level, 0); set(O2Level, 1); set(O2Wave, 3); // a sine: one partial per note
        set(SeqOn, 1); set(SeqGate, 100); set(SeqSteps, (float)steps); set(VMode, (float)mode); set(SeqKeys, (float)keys); set(SeqFit, (float)fit); s.setTempo(120);
        Step st[kSeqSteps]; parsePattern(pattern, st); for (int i = 0; i < 16; ++i) s.setStep(i, st[i]);
    }
    void set(int p, float r) { s.set(p, toNorm(p, r)); }
    int on(int key, float vel = .8f) { VoiceInput in; in.pitchCents = key * 100.f; in.gainL = in.gainR = .15f + .65f * vel * vel; in.velocity = vel; v.push_back(s.noteOn(in)); return v.back(); }
    void run(int n, int block = 250) { size_t o = L.size(); L.resize(o + n); R.resize(o + n); for (int i = 0; i < n; i += block) s.render(&L[o + i], &R[o + i], std::min(block, n - i)); }
    int at(int step, double* lev = nullptr) const { double best = 0; int who = 0; for (int m = 30; m < 100; ++m) { double l = level(L, 440 * exp2((m - 69) / 12.), 48000, 6000 * step + 1500, 4400); if (l > best) best = l, who = m; } if (lev) *lev = best; return best < .01 ? 0 : who; }
    std::string heard(int from, int n) const { std::string o; for (int k = from; k < from + n; ++k) { const int m = at(k); o += m ? nm(m) : "."; o += " "; } return o; }
};
int main() {
    static const char* order[] = {"Up", "Down", "Up+down", "As played", "Random", "Last key"};
    for (int k = 0; k < 6; ++k) { Rig r("0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0", 16, 1, k); r.on(67); r.on(60); r.on(64); r.run(6000 * 20); printf("%-10s G4 C4 E4 flat:  %s\n", order[k], r.heard(0, 20).c_str()); }
    for (int k = 0; k < 3; ++k) { Rig r("0 3 7 10 0 12 5 -2", 8, 1, k); r.on(60); r.on(64); r.on(67); r.run(6000 * 16); printf("%-10s fit, 0 3 7 10 0 12 5 -2:  %s\n", order[k], r.heard(0, 16).c_str()); }
    { Rig r("0 3 7 10 0 12 5 -2", 8, 1, 0, 0); r.on(60); r.on(64); r.on(67); r.run(6000 * 16); printf("no fit, 0 3 7 10 0 12 5 -2:  %s\n", r.heard(0, 16).c_str()); }
    { Rig r("0 3 7 10 0 12 5 -2", 8, 1, 0, 1); r.on(60); r.run(6000 * 16); printf("one key:                     %s\n", r.heard(0, 16).c_str()); }
    { Rig r("0 3 7 10 0 12 5 -2", 8, 1, 0, 1); r.on(60); r.on(48); r.run(6000 * 16); printf("C4+C3 fit:                   %s\n", r.heard(0, 16).c_str()); }
    for (int len : {1, 2, 3, 4}) { Rig r("0 0 0 0", len); r.on(60); r.on(64); r.on(67); r.run(6000 * 12); printf("length %d: %s\n", len, r.heard(0, 12).c_str()); }
    { Rig r("0 . 0 0 . 0 12 .", 8); r.on(60); r.on(64); r.on(67); r.run(6000 * 16); printf("rests, 0 . 0 0 . 0 12 .: %s\n", r.heard(0, 16).c_str()); }
    for (int gap : {0, 100, 400, 1000, 1400, 2500}) { Rig r("0 0 0 0 0 0 0 0", 8); r.on(67); if (gap) r.run(gap, 64); r.on(64); if (gap) r.run(gap, 64); r.on(60); r.run(6000 * 12 - 2 * gap); printf("strum down, %4.1f ms apart: %s\n", gap / 48., r.heard(0, 12).c_str()); }
    { Rig r("0 0 0 0", 4, 2); int a = r.on(60); r.run(11700); int b = r.on(62); r.run(600); r.s.noteOff(a); r.run(11400); int c = r.on(64); r.run(600); r.s.noteOff(b); r.run(12000); r.s.noteOff(c); r.run(12000); printf("overlapping line C D E, legato: %s\n", r.heard(0, 8).c_str()); }
    { Rig r("0 0 0 0", 4, 1); int a = r.on(60); r.run(11700); int b = r.on(62); r.run(600); r.s.noteOff(a); r.run(11400); int c = r.on(64); r.run(600); r.s.noteOff(b); r.run(12000); r.s.noteOff(c); r.run(12000); printf("overlapping line C D E, mono:   %s\n", r.heard(0, 8).c_str()); }
    for (int mode : {1, 2}) { Rig r("0 3 5 7 0 3 5 7", 8, mode); int a = r.on(60), b = r.on(64), c = r.on(67); r.run(24000); int d = r.on(65), e = r.on(69); r.s.noteOff(b); r.s.noteOff(c); r.run(24000); (void)a; (void)d; (void)e; r.run(24000); printf("C-E-G then C-F-A on beat 5, %s: %s\n", mode == 1 ? "mono  " : "legato", r.heard(0, 12).c_str()); }
    for (int mode : {1, 2}) { Rig r("0 3 5 7 0 3 5 7", 8, mode); int a = r.on(60), b = r.on(64), c = r.on(67); r.run(18000); r.on(62); r.on(65); r.on(69); r.s.noteOff(a); r.s.noteOff(b); r.s.noteOff(c); r.run(36000); printf("all keys change at step 3 (new before old), %s: %s\n", mode == 1 ? "mono  " : "legato", r.heard(0, 9).c_str()); }
    for (int mode : {1, 2}) { Rig r("0 3 5 7 0 3 5 7", 8, mode); int a = r.on(60), b = r.on(64), c = r.on(67); r.run(18000); r.s.noteOff(a); r.s.noteOff(b); r.s.noteOff(c); r.on(62); r.on(65); r.on(69); r.run(36000); printf("all keys change at step 3 (old before new), %s: %s\n", mode == 1 ? "mono  " : "legato", r.heard(0, 9).c_str()); }
    { Rig r("0 0 0 0 0 0 0 0", 8); int a = r.on(60, .3f); r.on(64, 1.f); r.on(67, .6f); (void)a; r.run(6000 * 6); printf("velocities .3 1 .6:"); for (int k = 0; k < 6; ++k) { double l; int m = r.at(k, &l); printf("  %s %.3f", nm(m), l); } puts(""); }
    { Rig r("0 0~ 0~ 0~", 4); r.on(60); r.on(72); r.run(24000); printf("slide between keys (cents every 5 ms from step 2): "); for (int t = 5900; t < 12400; t += 480) { double best = 0, at = 0; for (double c = 5800; c < 7400; c += 25) { double l = level(r.L, 440 * exp2((c - 6900) / 1200), 48000, t, 900); if (l > best) best = l, at = c; } printf("%.0f ", at); } puts(""); }
    { Rig r("0 0 0 0", 4); int a = r.on(60), b = r.on(64), c = r.on(67); r.run(12000); r.s.noteOff(a); r.run(12000); r.s.noteOff(b); r.run(12000); r.s.noteOff(c); r.run(24000); printf("let go one by one: %s | still playing: %d\n", r.heard(0, 9).c_str(), r.s.anyActive()); }
}
