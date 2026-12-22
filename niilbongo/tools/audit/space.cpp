// space (1.0.13): every kit's main groove (or the numbers given) in Room, Mix and Big: how far the reverb and delay alone sit under the drums, and how wide the whole is
// usage, from the repository root: g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/space.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o space && ./space [groove numbers]
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <thread>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "niilbongo/tools/audit/measure.h"
using namespace nb;
static void go(const Kit& kit, int num, double bpm, std::vector<double>& L, std::vector<double>& R) {
    auto d = std::make_unique<Drums>(); d->setSampleRate(48000); { std::lock_guard<std::mutex> g(d->edit); d->kit = kit; d->setGroove(num); }
    d->setTempo(bpm); d->grooveOn = true; const size_t total = (size_t)(48000 * 60.0 / bpm * 16) / 480 * 480; float l[480], r[480]; float* o[2] = {l, r};
    for (size_t at = 0; at < total; at += 480) { d->render(o, 1, 480); for (int i = 0; i < 480; ++i) L.push_back(l[i]), R.push_back(r[i]); }
}
static double width(const std::vector<double>& L, const std::vector<double>& R) { double m = 0, s = 0; for (size_t i = 0; i < L.size(); ++i) { const double a = (L[i] + R[i]) / 2, b = (L[i] - R[i]) / 2; m += a * a; s += b * b; } return 10 * std::log10(s / (m + 1e-15) + 1e-9); }
int main(int argc, char** argv) {
    std::vector<int> nums; for (int a = 1; a < argc; ++a) nums.push_back(std::atoi(argv[a])); if (nums.empty()) for (int k = 0; k < kNumFactoryKits; ++k) nums.push_back(kFactoryGrooves[firstGrooveOf(k)].number);
    std::vector<std::string> out(nums.size()); std::atomic<size_t> next{0}; std::vector<std::thread> ts;
    for (int t = 0; t < 4; ++t) ts.emplace_back([&] { for (size_t q; (q = next++) < nums.size();) {
        const FactoryGroove& fg = kFactoryGrooves[grooveIndex(nums[q])]; char line[400]; int n = std::snprintf(line, sizeof line, "%-16s %-26s", kFactoryKits[fg.kit].name, fg.name);
        for (int st = 0; st < 4; ++st) {
            Kit kit = factoryKit(fg.kit); kit.applyFx(st, false); std::vector<double> l0, r0, l1, r1, l2, r2; go(kit, fg.number, fg.bpm, l2, r2); double all = width(l2, r2);
            if (!st) { n += std::snprintf(line + n, sizeof line - n, " | Dry wide %5.1f", all); continue; }
            kit.master[MComp] = kit.master[MTape] = kit.master[MGlue] = 0; kit.master[MLimit] = 0; kit.master[MVolume] -= 12; go(kit, fg.number, fg.bpm, l1, r1); for (auto& p : kit.pad) p.fx.reverb = p.fx.delay = 0; go(kit, fg.number, fg.bpm, l0, r0);
            for (size_t i = 0; i < l0.size(); ++i) l1[i] = (l1[i] - l0[i]) * 100, r1[i] = (r1[i] - r0[i]) * 100; // 40 dB up, so the loudness gate at -70 does not drop a faint room
            double a, b, x; loud(l0, r0, a, x); loud(l1, r1, b, x); b -= 40;
            n += std::snprintf(line + n, sizeof line - n, " | %s wet %5.1f wide %5.1f", kFxNames[st], b - a, all); }
        out[q] = line; } });
    for (auto& t : ts) t.join(); for (auto& s : out) puts(s.c_str());
}
