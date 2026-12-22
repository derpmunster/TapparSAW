// tilt (1.0.13): how much duller than the drums each kit's reverb is, over two of its grooves: its level under the drums' from 8 kHz up less the same from 500 Hz to 2 kHz,
// then its loudness under the drums and its middle under theirs. First as the kit is, then through the reverb of 1.0.12, then at five Tones.
// usage, from the repository root: g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/tilt.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o tilt && ./tilt [state: 1 Room, 2 Mix, 3 Big]
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <thread>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "niilbongo/tools/audit/measure.h"
using namespace nb;
static void go(const Kit& kit, int num, double bpm, std::vector<double>& L, std::vector<double>& R) {
    auto d = std::make_unique<Drums>(); d->setSampleRate(48000); { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->setGroove(num); }
    d->setTempo(bpm); d->grooveOn = true; const size_t total = (size_t)(48000 * 60.0 / bpm * 16) / 480 * 480; float l[480], r[480]; float* o[2] = {l, r};
    for (size_t at = 0; at < total; at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480; ++i) L.push_back(l[i]), R.push_back(r[i]); }
}
static double band(const std::vector<double>& L, const std::vector<double>& R, double lo, double hi) { return 10 * std::log10(energy(filt(L, lo, hi, 48000)) + energy(filt(R, lo, hi, 48000)) + 1e-15); }
struct Look { double tilt, wet, mid; };
static Look look(Kit kit, int num, double bpm) {
    kit.master[MComp] = kit.master[MTape] = kit.master[MGlue] = 0; kit.master[MLimit] = 0; kit.master[MVolume] -= 12; std::vector<double> l0, r0, l1, r1; go(kit, num, bpm, l1, r1); for (auto& p : kit.pad) p.fx.reverb = p.fx.delay = 0; go(kit, num, bpm, l0, r0);
    for (size_t i = 0; i < l0.size(); ++i) l1[i] -= l0[i], r1[i] -= r0[i]; double a, b, x; loud(l0, r0, a, x); loud(l1, r1, b, x);
    const double mid = band(l1, r1, 500, 2000) - band(l0, r0, 500, 2000); return {band(l1, r1, 8000, 0) - band(l0, r0, 8000, 0) - mid, b - a, mid};
}
int main(int c, char** v) {
    const int st = c > 1 ? atoi(v[1]) : 2; const float tones[] = {-2, -1, .2f, .35f, .5f, .65f, .8f}; std::vector<std::string> out(kNumFactoryKits); std::atomic<int> next{0}; std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t) ts.emplace_back([&] { for (int k; (k = next++) < kNumFactoryKits;) {
        char line[700]; int n = snprintf(line, sizeof line, "%-16s", kFactoryKits[k].name); const int first = firstGrooveOf(k);
        for (float t2 : tones) { Look s{0, 0, 0}; for (int q : {0, 5}) { const FactoryGroove& g = kFactoryGrooves[first + q]; Kit kit = factoryKit(k); kit.applyFx(st, false); if (t2 == -1) kit.room = 0; else if (t2 >= 0) kit.master[MRevTone] = t2; const Look a = look(kit, g.number, g.bpm); s.tilt += a.tilt / 2; s.wet += a.wet / 2; s.mid += a.mid / 2; }
            n += snprintf(line + n, sizeof line - n, " | %5.1f %5.1f %5.1f", s.tilt, s.wet, s.mid); }
        out[k] = line; } });
    for (auto& t : ts) t.join(); printf("%-16s | %-17s | %-17s", "tilt wet mid", "as it is", "1.0.12's"); for (int i = 2; i < 7; ++i) printf(" | tone %.2f        ", tones[i]); puts(""); for (auto& s : out) puts(s.c_str());
}
