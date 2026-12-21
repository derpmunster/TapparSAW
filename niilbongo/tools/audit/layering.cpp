// Stage 0 audit (long-run prompt, 2026-12-21): a percussion kit's groove played along with a drum kit's groove, at the drum groove's tempo, Dry, no Flair.
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/layering.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nblayer
//   /tmp/nblayer <drum groove>:<percussion groove> ...
// Prints: drum perc | LUFS drum, percussion, both | percussion against the drums (LU) | what the percussion adds at 2-6 kHz and at 7-12 kHz (dB) | percussion side (dB under mid)
#include <cstdio>
#include <cstdlib>
#include <memory>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "measure.h"
using namespace nb;
static void render(int num, double bpm, size_t total, std::vector<double>& L, std::vector<double>& R) {
    const FactoryGroove& fg = kFactoryGrooves[grooveIndex(num)]; auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
    { std::lock_guard<std::mutex> g(d->edit); Kit kit = factoryKit(fg.kit); kit.applyFx(0, false); d->kit = kit; d->setGroove(num); }
    d->setTempo(bpm); d->grooveOn = true; float l[480], r[480]; float* o[2] = {l, r};
    for (size_t at = 0; at < total; at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480 && at + i < total; ++i) { L.push_back(l[i]); R.push_back(r[i]); } } }
int main(int argc, char** argv) {
    const double sr = 48000;
    for (int a = 1; a < argc; ++a) {
        int dn, pn; if (std::sscanf(argv[a], "%d:%d", &dn, &pn) != 2) continue; const FactoryGroove& fd = kFactoryGrooves[grooveIndex(dn)];
        const size_t total = (size_t)std::lround(sr * 60.0 / fd.bpm * 16); std::vector<double> dL, dR, pL, pR; render(dn, fd.bpm, total, dL, dR); render(pn, fd.bpm, total, pL, pR);
        std::vector<double> sL(total), sR(total), dM(total), pM(total), sM(total), pS(total);
        for (size_t i = 0; i < total; ++i) { sL[i] = dL[i] + pL[i]; sR[i] = dR[i] + pR[i]; dM[i] = (dL[i] + dR[i]) / 2; pM[i] = (pL[i] + pR[i]) / 2; sM[i] = (sL[i] + sR[i]) / 2; pS[i] = (pL[i] - pR[i]) / 2; }
        double ld, lp, ls, x; loud(dL, dR, ld, x); loud(pL, pR, lp, x); loud(sL, sR, ls, x);
        const double add26 = 10 * std::log10(energy(filt(sM, 2000, 6000, sr)) / (energy(filt(dM, 2000, 6000, sr)) + 1e-15)), add712 = 10 * std::log10(energy(filt(sM, 7000, 12000, sr)) / (energy(filt(dM, 7000, 12000, sr)) + 1e-15));
        std::printf("%d %d | %.1f %.1f %.1f | %+.1f | %+.1f %+.1f | %.1f |%s + %s\n", dn, pn, ld, lp, ls, lp - ld, add26, add712, 10 * std::log10(energy(pS) / (energy(pM) + 1e-15) + 1e-12), fd.name, kFactoryGrooves[grooveIndex(pn)].name);
    }
}
