// Stage 0 audit (long-run prompt, 2026-12-21): how every factory groove sits in a mix. Renders each groove (no Flair, AGGRO as the kit is made)
// in the FX states asked for and prints one line a groove and state:
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/mixaudit.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbmix
//   /tmp/nbmix <states: 0 = Dry only, 4 = all four> [groove numbers...] > mix.txt      (no numbers: every groove)
// Columns: number state LUFS(integrated) maxShortTerm truePeak(dBTP) crest | energy share (dB) of 20-50 50-120 120-300 300-700 700-2.5k 2.5-6k 6-16k Hz
//          | lowBusy (share of time the band under 120 Hz is within 12 dB of its loudest) vocalBusy (the same for 1-4 kHz) side(dB under mid) monoLoss(dB) phoneLoss(dB)
// Loudness after ITU-R BS.1770 (K-weighting, 400 ms blocks, gates at -70 LUFS and -10 LU); true peak from 4x oversampling.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
#include "measure.h"
int main(int argc, char** argv) {
    const int states = argc > 1 ? atoi(argv[1]) : 1; std::vector<int> nums;
    for (int a = 2; a < argc; ++a) nums.push_back(atoi(argv[a]));
    if (nums.empty()) for (int i = 0; i < kNumFactoryGrooves; ++i) nums.push_back(kFactoryGrooves[i].number);
    std::vector<std::pair<int, int>> jobs; for (int n : nums) for (int s = 0; s < std::max(1, states); ++s) jobs.push_back({n, s});
    std::atomic<size_t> next{0}; std::mutex out; const double sr = 48000;
    auto work = [&]() { for (size_t j; (j = next++) < jobs.size();) {
        const int num = jobs[j].first, st = jobs[j].second, gi = grooveIndex(num); if (gi < 0) continue; const FactoryGroove& fg = kFactoryGrooves[gi];
        auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
        { std::lock_guard<std::mutex> g(d->edit); Kit kit = factoryKit(fg.kit); kit.applyFx(st, false); d->kit = kit; d->setGroove(num); }
        d->setTempo(fg.bpm); d->grooveOn = true; const int bars = std::clamp(fg.steps / 16, 4, 8); const size_t total = (size_t)std::lround(sr * 60.0 / fg.bpm * 4 * bars);
        std::vector<double> L, R; L.reserve(total); R.reserve(total); float l[480], r[480]; float* o[2] = {l, r};
        for (size_t at = 0; at < total; at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480 && at + i < total; ++i) { L.push_back(l[i]); R.push_back(r[i]); } }
        std::vector<double> M(L.size()), S(L.size()); for (size_t i = 0; i < L.size(); ++i) { M[i] = (L[i] + R[i]) / 2; S[i] = (L[i] - R[i]) / 2; }
        double integ, stmax; loud(L, R, integ, stmax); const double tp = std::max(truePeak(L), truePeak(R));
        const double eM = energy(M), eLR = energy(L) + energy(R), rms = 10 * std::log10(eLR / (2 * L.size()) + 1e-15);
        static const double B[8] = {20, 50, 120, 300, 700, 2500, 6000, 16000}; double tot = energy(filt(M, 20, 16000, sr)), band[7];
        for (int b = 0; b < 7; ++b) band[b] = 10 * std::log10(energy(filt(M, B[b], B[b + 1], sr)) / (tot + 1e-15) + 1e-12);
        const double lowBusy = busy(filt(M, 0, 120, sr), 480), vocBusy = busy(filt(M, 1000, 4000, sr), 480);
        const double side = 10 * std::log10(energy(S) / (eM + 1e-15) + 1e-12), mono = 10 * std::log10(2 * eM / (eLR + 1e-15) * 2 / 2 + 1e-12);
        const double phone = 10 * std::log10(energy(filt(M, 150, 8000, sr)) / (eM + 1e-15) + 1e-12);
        std::lock_guard<std::mutex> g(out);
        std::printf("%d %d %.2f %.2f %.2f %.2f |", num, st, integ, stmax, tp, tp - rms); for (double b : band) std::printf(" %.1f", b);
        std::printf(" | %.3f %.3f %.1f %.2f %.2f\n", lowBusy, vocBusy, side, mono, phone); std::fflush(stdout); } };
    std::vector<std::thread> th; for (unsigned i = 0; i < std::max(1u, std::thread::hardware_concurrency()); ++i) th.emplace_back(work); for (auto& t : th) t.join();
}
