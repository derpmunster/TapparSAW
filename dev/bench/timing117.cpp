// Do patterns and arpeggios keep time (1.17)? Each step of 64 bars at 126.37 beats a minute, against where it should sound.
//   timing117 <block> <rate>   ->   how many steps were heard, the first one's place, the worst one's and the last one's (a drift), in ms. The sound's own rise is in it: about half a millisecond
#include "dev/bench/versions117.h"
#include <cmath>
#include <memory>
using namespace engine;
int main(int c, char** a) { const int block = std::atoi(a[1]); const double sr = std::atof(a[2]), bpm = 126.37;
    for (int mode = 0; mode < 4; ++mode) { auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(sr); s.setMulticore(false); s.setTempo(bpm); in->loadPreset(0);
        auto set = [&](int p, float v) { s.set(p, toNorm(p, v)); }; set(O1Voices, 1); set(O1Mix, 0); set(UPhase, 1); set(Cutoff, 20000); set(Reso, 0); set(FEnv, 0); set(AAtt, 0); set(ADec, 40); set(ASus, 0); set(ARel, 1); set(RvMix, 0); set(DlMix, 0); set(ChMix, 0); set(DistMix, 0); set(CMix, 0); set(FDrive, 0); set(SeqOn, 1); set(SeqGate, 50); set(SeqSwing, 0); set(SeqRate, mode & 1 ? 5 : 3); set(SeqMode, mode > 1 ? 1 : 0); set(SeqSteps, 16);
        Step st[kSeqSteps]; parsePattern("0! 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0", st); for (int i = 0; i < kSeqSteps; ++i) s.setStep(i, st[i]);
        std::vector<float> L(block), R(block); s.setTransport(true, 0); double beat = 0; auto run = [&] { s.setTransport(true, beat); s.render(L.data(), R.data(), block); beat += block / sr * bpm / 60; };
        const int lead = 7; for (int i = 0; i < lead; ++i) run(); const double startAt = lead * (double)block; // the key comes at a block's start
        for (int key : mode > 1 ? std::vector<int>{57, 60, 64} : std::vector<int>{57}) { VoiceInput n; n.pitchCents = key * 100; n.velocity = .9f; n.gainL = n.gainR = .4f; s.noteOn(n); }
        std::vector<double> at; double e = 0; bool open = true; long pos = (long)startAt; const double step = (mode & 1 ? .125 : .25) * 60 / bpm * sr; const long end = pos + (long)(256 * 60 / bpm * sr); double level = 0, peak = 0; const double fall = std::exp(-1 / (.004 * sr));
        while (pos < end) { run(); for (int i = 0; i < block; ++i, ++pos) { const double x = std::fabs(L[i] + R[i]); peak = std::max(peak, x); if (open && x > .02) { at.push_back(pos - startAt); open = false; } level = std::max(x, level * fall); if (level < .004) open = true; } }
        double worst = 0, last = 0, first = at.empty() ? 0 : at[0]; for (size_t k = 0; k < at.size(); ++k) { const double off = (at[k] - std::round(at[k] / step) * step) / sr * 1000; worst = std::max(worst, std::fabs(off)); last = off; }
        std::printf("peak %.3f block %4d at %.0f, %s %s: %zu steps heard (%.0f due), first %.2f ms after its time, worst %.2f, the last one %.2f\n", peak, block, sr, mode > 1 ? "arpeggio" : "pattern ", mode & 1 ? "1/32" : "1/16", at.size(), (end - startAt) / step, first / sr * 1000, worst, last); } }
