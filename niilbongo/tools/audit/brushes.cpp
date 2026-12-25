// The Jazz kit's brush grooves as the synth plays them (1.1.0). One line a groove: how loud all of it, the brush that stays on the head (bed),
// the strokes and the feet are, how far the loud strokes stand over the bed, the highest peak, left against right, clicks in the bed (a
// millisecond over 6 kHz that stands 14 dB over the 20 around it, where no stroke of it begins), and the part of one core it takes. From the
// repository root:
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/brushes.cpp -lpthread -o /tmp/brushes && /tmp/brushes [groove numbers]
// The bed belongs 12 to 17 dB under the middle stroke, and a whole groove under the same kit with sticks, which comes first (Jazz Swing).
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "niilbongo/engine/KitSwitch.h"
using namespace nb;
struct Bq { double b0, b1, b2, a1, a2, z1 = 0, z2 = 0; double run(double x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; } };
static constexpr int kSr = 48000;
struct Take { std::vector<float> l, r; std::vector<double> power; double seconds = 0; // K-weighted power of both sides, sample by sample (BS.1770)
    double loud() const { double e = 0; for (double x : power) e += x; return 10 * std::log10(e / power.size() + 1e-16); } };
static Take play(int number, int part) { // 0 all, 1 bed, 2 strokes, 3 feet
    Take t; auto d = std::make_unique<Drums>(); d->setSampleRate(kSr); switchKit(*d, factoryKit(kFactoryGrooves[grooveIndex(number)].kit));
    { std::lock_guard<std::mutex> lock(d->edit); if (part) for (int p = 0; p < kPads; ++p) if ((brush::foot(p) ? 3 : brush::glides(p) ? 1 : 2) != part) d->kit.pad[p].fx.mute = 1; d->setGroove(number); }
    d->setTempo(d->groove.bpm); d->follow = false; d->grooveOn = true; Bq f[2][2]; for (auto& c : f) { c[0] = {1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, .73248077421585}; c[1] = {1, -2, 1, -1.99004745483398, .99007225036621}; }
    float L[256], R[256]; float* o[2] = {L, R}; timespec a, b; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &a);
    for (int n = (int)(d->groove.steps * 15 / d->groove.bpm * kSr / 256); n > 0; --n) { d->render(o, 1, 256); t.l.insert(t.l.end(), L, L + 256); t.r.insert(t.r.end(), R, R + 256); }
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &b); t.seconds = b.tv_sec - a.tv_sec + 1e-9 * (b.tv_nsec - a.tv_nsec);
    for (size_t i = 0; i < t.l.size(); ++i) { const double l = f[0][1].run(f[0][0].run(t.l[i])), r = f[1][1].run(f[1][0].run(t.r[i])); t.power.push_back(l * l + r * r); } return t;
}
static double side(const std::vector<float>& x) { double e = 1e-16; for (float v : x) e += (double)v * v; return 10 * std::log10(e); }
static int clicks(const Take& t, int number) {
    std::vector<double> ms(t.l.size() / 48); double was[2] = {}, now[2] = {}; for (size_t i = 0; i < ms.size() * 48; ++i) { const double x = t.l[i] + t.r[i]; const double y = .4 * (now[0] + x - was[0]), z = .4 * (now[1] + y - was[1]); was[0] = x; now[0] = y; was[1] = y; now[1] = z; ms[i / 48] += z * z; } // two gentle high passes at about 5 kHz
    for (double& e : ms) e = 10 * std::log10(e + 1e-13); const double most = *std::max_element(ms.begin(), ms.end()); auto p = std::make_unique<Pattern>(); readGroove(number, *p); int n = 0;
    for (size_t i = 10; i + 10 < ms.size(); ++i) { std::vector<double> w(ms.begin() + i - 10, ms.begin() + i + 11); std::nth_element(w.begin(), w.begin() + 10, w.end()); if (ms[i] < w[10] + 14 || ms[i] < most - 40) continue;
        bool begins = false; for (int k = 0; k < p->count; ++k) begins |= brush::glides(p->hit[k].pad) && std::fabs(p->hit[k].at * 15000 / p->bpm + 8 - i) < 28; n += !begins; }
    return n;
}
int main(int argc, char** argv) {
    std::vector<int> numbers{336}; for (int i = 1; i < argc; ++i) numbers.push_back(atoi(argv[i])); if (argc < 2) for (const auto& g : kFactoryGrooves) if (g.number >= kBrushGrooves) numbers.push_back(g.number);
    std::vector<std::string> line(numbers.size()); std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for (unsigned w = 0; w < std::max(1u, std::thread::hardware_concurrency()); ++w) crew.emplace_back([&] { for (size_t j; (j = next++) < numbers.size();) {
        const int n = numbers[j]; const Take all = play(n, 0), bed = play(n, 1), taps = play(n, 2), feet = play(n, 3); std::vector<double> loud; for (size_t i = 0; i + 1440 <= taps.power.size(); i += 1440) { double e = 0; for (int k = 0; k < 1440; ++k) e += taps.power[i + k] / 1440; loud.push_back(e); }
        std::sort(loud.rbegin(), loud.rend()); double top = 1e-16; const size_t m = std::max<size_t>(4, loud.size() / 60); for (size_t i = 0; i < m; ++i) top += loud[i] / m; double peak = 0; for (size_t i = 0; i < all.l.size(); ++i) peak = std::max({peak, (double)std::fabs(all.l[i]), (double)std::fabs(all.r[i])});
        char s[300]; std::snprintf(s, sizeof s, "%5d %-36s all %.1f  bed %.1f  strokes %.1f  feet %.1f | loud strokes over the bed %+.1f | peak %.1f dBFS, L-R %+.1f, clicks %d, %.2f %% of a core", n, kFactoryGrooves[grooveIndex(n)].name, all.loud(), bed.loud(), taps.loud(), feet.loud(),
            10 * std::log10(top) - bed.loud(), 20 * std::log10(peak + 1e-9), side(all.l) - side(all.r), clicks(bed, n), 100 * all.seconds * kSr / all.l.size()); line[j] = s; } });
    for (auto& t : crew) t.join(); for (const auto& s : line) std::puts(s.c_str());
}
