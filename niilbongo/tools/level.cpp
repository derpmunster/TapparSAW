// Measures every factory pad, for kits.py: "kit pad loudness", the loudest 10 ms in dB with the pad's level at 0 dB.
// Also checks that every pad sounds, stays finite and ends. 1.0.13: the hit without its round-robin difference (Vary), which can be 1 dB either way. Report lines start with '#'.
// 1.0.14: a pad with a Character is measured without it, then "c" and what the character adds to the ear, over 32 hits, since no two are alike: kits.py takes that off again.
// With a file of "kit pad" lines only those pads are measured. A new cymbal (Bronze) gets a third number, how loud its loudest 0.4 s are to an ear (K-weighted, left and right). Its loudest 10 ms are the stick; kits.py sets it by this instead (CYM_LOUD).
#include <cstdio>
#include <memory>
#include <set>
#include "../engine/Drums.h"
#include "../engine/Factory.h"
using namespace nb;
static double ear(const std::vector<float>& L, const std::vector<float>& R, size_t w = 20) { // w: how many steps of 20 ms
    std::vector<double> e(L.size() / 960);
    for (const auto* ch : {&L, &R}) { double a1 = 0, a2 = 0, b1 = 0, b2 = 0; // the K weighting of BS.1770: a high shelf, then a high pass
        for (size_t i = 0; i < e.size() * 960; ++i) { const double x = (*ch)[i], v = x + 1.69065929318241 * a1 - .73248077421585 * a2, y = 1.53512485958697 * v - 2.69169618940638 * a1 + 1.19839281085285 * a2; a2 = a1; a1 = v;
            const double w = y + 1.99004745483398 * b1 - .99007225036621 * b2, z = w - 2 * b1 + b2; b2 = b1; b1 = w; e[i / 960] += z * z; } }
    double top = 0; for (size_t a = 0; a + w <= e.size(); ++a) { double s = 0; for (size_t i = a; i < a + w; ++i) s += e[i]; top = std::max(top, s); } return -.691 + 10 * std::log10(top / (960. * w) + 1e-15);
}
struct Hits { double loud = 0, peak = 0; };
static Hits hits(Drums& d, const Pad& own, int pad, float character) { // the mean of 32 hits with their own Vary: their loudest 100 ms to the ear, their peaks
    { std::lock_guard<std::mutex> g(d.edit); for (int l = 0; l < kLayers; ++l) d.kit.pad[pad].layer[l].vary = own.layer[l].vary; d.kit.pad[pad].fx.character = character; } d.flush(); Hits sum; const int n = 4800 * 5; std::vector<float> L(n), R(n), none(n); float* o[2] = {L.data(), R.data()};
    for (int h = 0; h < 32; ++h) {
        d.trigger(pad, 1); for (int at = 0; at < n; at += 480) { o[0] = L.data() + at; o[1] = R.data() + at; d.render(o, 1, 480); }
        float peak = 0; for (float x : L) peak = std::max(peak, std::fabs(x)); sum.peak += 20 * std::log10(peak + 1e-9) / 32; sum.loud += ear(L, none, 5) / 32;
        d.allOff(); for (int k = 0; k < 3; ++k) { o[0] = L.data(); o[1] = R.data(); d.render(o, 1, 480); }
    }
    return sum;
}
int main(int argc, char** argv) {
    std::set<std::pair<int, int>> only; if (argc > 1) if (FILE* f = std::fopen(argv[1], "r")) { int a, b; while (std::fscanf(f, "%d %d", &a, &b) == 2) only.insert({a, b}); std::fclose(f); }
    auto fresh = [] { auto p = std::make_unique<Drums>(); p->setSampleRate(48000); return p; }; std::unique_ptr<Drums> dp = fresh(); /* a fresh engine for each pad: its hit does not depend on what was measured before it */
    for (int k = 0; k < kNumFactoryKits; ++k) {
        Kit kit = factoryKit(k);
        for (int i = 0; i < kPads; ++i) {
            if (kit.pad[i].empty() || (argc > 1 && !only.count({k, i}))) continue;
            dp = fresh(); Drums& d = *dp;
            { std::lock_guard<std::mutex> g(d.edit); d.kit = kit; float* m = d.kit.master; m[MRevLevel] = m[MDlyLevel] = m[MComp] = m[MGlue] = m[MTape] = m[MLimit] = 0; m[MVolume] = 0;
              for (auto& p : d.kit.pad) { p.fx.level = 0; p.fx.reverb = p.fx.delay = 0; p.fx.pan = 0; for (auto& l : p.layer) l.vary = 0; } for (auto& f : d.kit.fxs) f.trim = 0; } /* 1.0.8: the FX state's loudness trim is not the pad's */
            bool bronze = false; for (const auto& l : kit.pad[i].layer) bronze |= l.on > .5f && (int)std::lround(l.model) == Bronze;
            const float character = bronze ? 0 : kit.pad[i].fx.character; double more = 0, high = 0; { std::lock_guard<std::mutex> g(d.edit); d.kit.pad[i].fx.character = 0; }
            if (character != 0) { auto h = fresh(); { std::lock_guard<std::mutex> g(h->edit); h->kit = d.kit; } const Hits a = hits(*h, kit.pad[i], i, character), b = hits(*h, kit.pad[i], i, 0); more = a.loud - b.loud; high = a.peak - b.peak - more; }
            d.flush(); d.trigger(i, 1);
            const int n = 48000 * 10; std::vector<float> L(n), R(n);
            for (int at = 0; at < n; at += 480) { float* o[2] = {L.data() + at, R.data() + at}; d.render(o, 1, 480); }
            double best = 0, sum = 0; int last = 0; bool fine = true; float peak = 0;
            for (int s = 0; s < n; ++s) { const float x = L[s]; fine &= std::isfinite(x); sum += x * x; if (s >= 480) sum -= L[s - 480] * L[s - 480]; best = std::max(best, sum / 480); if (std::fabs(x) > 1e-4f) last = s; peak = std::max(peak, std::fabs(x)); }
            const double db = 10 * std::log10(best + 1e-12), top = 20 * std::log10(peak + 1e-9);
            std::printf("%d %d %.2f %.2f", k, i, db, top); if (bronze) std::printf(" %.2f", ear(L, R)); if (character != 0) std::printf(" c%.2f", more); std::printf("\n");
            std::printf("# %-16s %-20s loud %6.1f peak %6.1f len %.2f%s%s\n", kit.name, kit.pad[i].name, db, top, last / 48000., fine ? "" : " NOT FINITE", db < -60 ? " SILENT" : ""); if (character != 0) std::printf("#   character %.2f: %+.1f dB to the ear, its peaks %+.1f over that\n", character, more, high);
        }
    }
}
