// Measures every factory pad, for kits.py: "kit pad loudness", the loudest 10 ms in dB with the pad's level at 0 dB.
// Also checks that every pad sounds, stays finite and ends. 1.0.13: the hit without its round-robin difference (Vary), which can be 1 dB either way. Report lines start with '#'.
// 1.0.14: a new cymbal (Bronze) gets a third number, how loud its loudest 0.4 s are to an ear (K-weighted, left and right). Its loudest 10 ms are the stick; kits.py sets it by this instead (CYM_LOUD).
#include <cstdio>
#include <memory>
#include "../engine/Drums.h"
#include "../engine/Factory.h"
using namespace nb;
static double ear(const std::vector<float>& L, const std::vector<float>& R) {
    std::vector<double> e(L.size() / 960);
    for (const auto* ch : {&L, &R}) { double a1 = 0, a2 = 0, b1 = 0, b2 = 0; // the K weighting of BS.1770: a high shelf, then a high pass
        for (size_t i = 0; i < e.size() * 960; ++i) { const double x = (*ch)[i], v = x + 1.69065929318241 * a1 - .73248077421585 * a2, y = 1.53512485958697 * v - 2.69169618940638 * a1 + 1.19839281085285 * a2; a2 = a1; a1 = v;
            const double w = y + 1.99004745483398 * b1 - .99007225036621 * b2, z = w - 2 * b1 + b2; b2 = b1; b1 = w; e[i / 960] += z * z; } }
    double top = 0; for (size_t a = 0; a + 20 <= e.size(); ++a) { double s = 0; for (size_t i = a; i < a + 20; ++i) s += e[i]; top = std::max(top, s); } return -.691 + 10 * std::log10(top / 19200 + 1e-15);
}
int main() {
    auto fresh = [] { auto p = std::make_unique<Drums>(); p->setSampleRate(48000); return p; }; std::unique_ptr<Drums> dp = fresh(); /* a fresh engine for each pad: its hit does not depend on what was measured before it */
    for (int k = 0; k < kNumFactoryKits; ++k) {
        Kit kit = factoryKit(k);
        for (int i = 0; i < kPads; ++i) {
            if (kit.pad[i].empty()) continue;
            dp = fresh(); Drums& d = *dp;
            { std::lock_guard<std::mutex> g(d.edit); d.kit = kit; float* m = d.kit.master; m[MRevLevel] = m[MDlyLevel] = m[MComp] = m[MGlue] = m[MTape] = m[MLimit] = 0; m[MVolume] = 0;
              for (auto& p : d.kit.pad) { p.fx.level = 0; p.fx.reverb = p.fx.delay = 0; p.fx.pan = 0; for (auto& l : p.layer) l.vary = 0; } for (auto& f : d.kit.fxs) f.trim = 0; } /* 1.0.8: the FX state's loudness trim is not the pad's */
            d.flush(); d.trigger(i, 1);
            const int n = 48000 * 10; std::vector<float> L(n), R(n);
            for (int at = 0; at < n; at += 480) { float* o[2] = {L.data() + at, R.data() + at}; d.render(o, 1, 480); }
            double best = 0, sum = 0; int last = 0; bool fine = true; float peak = 0;
            for (int s = 0; s < n; ++s) { const float x = L[s]; fine &= std::isfinite(x); sum += x * x; if (s >= 480) sum -= L[s - 480] * L[s - 480]; best = std::max(best, sum / 480); if (std::fabs(x) > 1e-4f) last = s; peak = std::max(peak, std::fabs(x)); }
            const double db = 10 * std::log10(best + 1e-12);
            std::printf("%d %d %.2f %.2f", k, i, db, 20 * std::log10(peak + 1e-9)); for (const auto& l : kit.pad[i].layer) if (l.on > .5f && (int)std::lround(l.model) == Bronze) { std::printf(" %.2f", ear(L, R)); break; } std::printf("\n");
            std::printf("# %-16s %-20s loud %6.1f peak %6.1f len %.2f%s%s\n", kit.name, kit.pad[i].name, db, 20 * std::log10(peak + 1e-9), last / 48000., fine ? "" : " NOT FINITE", db < -60 ? " SILENT" : "");
        }
    }
}
