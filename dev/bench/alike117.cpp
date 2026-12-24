// How many different sounds do the presets really hold (1.17)? Each one plays two keys for a second with its pattern off, four times with other starting phases; what is heard is
// kept as 26 bands over 2.6 s, loudest = 0 dB. Two presets are as far apart as those pictures differ on average, in dB, the louder parts counting more.
//   alike117                      about a minute: each group of the browser with its number of presets, how near the nearest neighbour is (the middle one), and how many different sounds there are
//                                 when all within 3 dB, and within 4.5 dB, count as one; then the biggest heaps. Chance alone puts the same preset 1.4 dB from itself
//   alike117 "Name@new" ...       after that: the four presets nearest to a draft (versions117.h), among plucks, synths and leads or in its own category
// g++ -std=c++17 -O2 -w -I. dev/bench/alike117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/alike117
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
#include "dev/bench/versions117.h"
using namespace engine;
constexpr int SR = 48000, N = 2048, HOP = 4096, FRAMES = 30, BANDS = 26, TAKES = 4;
using Look = std::vector<float>;
static const char* const kStore = "/tmp/alike117.bin";
static VoiceInput note(float key) { VoiceInput v; v.pitchCents = 100 * key; v.velocity = .8f; v.gainL = v.gainR = .5f; return v; }
static void add(Look& sum, const std::string& name, int take) {
    const int p = versions::preset(name), late = take * 37; auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(SR); s.setTempo(120); s.setMulticore(false);
    in->loadPreset(p); versions::put(s, name); s.set(SeqOn, 0); std::vector<float> L(FRAMES * HOP + N), R(L.size());
    if (late) { s.noteOn(note(50)); for (int i = 0; i < late + 1000; ++i) { if (i == late) s.silence(); s.render(L.data(), R.data(), 480); } } // another moment for everything that runs freely
    std::vector<int> on; for (int k : versions::kind(name) == 0 ? std::vector<int>{33, 45} : std::vector<int>{57, 64}) on.push_back(s.noteOn(note(k)));
    for (size_t i = 0; i < L.size(); i += 512) { if (i == 48128) for (int v : on) s.noteOff(v); s.render(&L[i], &R[i], (int)std::min<size_t>(512, L.size() - i)); }
    Look f(FRAMES * BANDS); std::vector<bodyscan::Cx> x(N); float top = -200;
    for (int t = 0; t < FRAMES; ++t) {
        for (int i = 0; i < N; ++i) x[i] = .5 * (L[t * HOP + i] + R[t * HOP + i]) * (.5 - .5 * std::cos(6.2831853 * i / N));
        fft(x, false);
        for (int b = 0; b < BANDS; ++b) {
            const int lo = std::max(1, (int)(55 * std::exp2(b * 8. / BANDS) * N / SR)), hi = std::max(lo, (int)(55 * std::exp2((b + 1) * 8. / BANDS) * N / SR)); double e = 1e-12;
            for (int k = lo; k <= hi; ++k) e += std::norm(x[k]);
            top = std::max(top, f[t * BANDS + b] = (float)(10 * std::log10(e)));
        }
    }
    sum.resize(f.size()); for (size_t i = 0; i < f.size(); ++i) sum[i] += std::max(f[i] - top, -50.f) / TAKES;
}
static std::vector<Look> looks(const std::vector<std::string>& names) {
    std::vector<Look> out(names.size()); std::vector<std::thread> t;
    for (int q = 0; q < 4; ++q) t.emplace_back([&, q] { for (size_t i = q; i < names.size(); i += 4) for (int k = 0; k < TAKES; ++k) add(out[i], names[i], k); });
    for (auto& x : t) x.join();
    return out;
}
static float apart(const Look& a, const Look& b) {
    double s = 0, w = 0; for (size_t i = 0; i < a.size(); ++i) { const double m = std::max(a[i], b[i]) + 50, d = a[i] - b[i]; if (m > 0) s += m * d * d, w += m; }
    return (float)std::sqrt(s / std::max(w, 1e-9));
}
using Heaps = std::vector<std::vector<int>>;
static Heaps heaps(const std::vector<std::vector<float>>& d, float within) { // the nearest two join until no two heaps fit into `within`
    Heaps h; for (size_t i = 0; i < d.size(); ++i) h.push_back({(int)i});
    for (;;) {
        float best = within; size_t x = 0, y = 0;
        for (size_t a = 0; a < h.size(); ++a) for (size_t b = a + 1; b < h.size(); ++b) { float far = 0; for (int i : h[a]) for (int j : h[b]) far = std::max(far, d[i][j]); if (far <= best) best = far, x = a, y = b; }
        if (!y) break;
        h[x].insert(h[x].end(), h[y].begin(), h[y].end()); h.erase(h.begin() + y);
    }
    std::sort(h.begin(), h.end(), [](auto& a, auto& b) { return a.size() > b.size(); }); return h;
}
int main(int n, char** a) {
    const size_t W = FRAMES * BANDS; std::vector<Look> all;
    if (n == 1) {
        std::vector<std::string> names; for (int p = 0; p < kNumPresets; ++p) names.push_back(kPresets[p].name);
        all = looks(names); if (std::FILE* f = std::fopen(kStore, "wb")) { for (auto& l : all) std::fwrite(l.data(), 4, W, f); std::fclose(f); }
        const char* const kinds[] = {"Bass", "Synth", "Lead", "Pad", "Plucks", "FX", "Voices", "Keys"}; std::map<std::string, std::vector<int>> groups;
        for (int p = 1; p < kNumPresets; ++p) groups[std::string(kinds[kPresets[p].category]) + (kPresets[p].sub ? std::string(" > ") + kPresets[p].sub : "")].push_back(p);
        std::printf("%-24s presets | nearest | sounds at 3 dB, at 4.5 dB | the biggest heaps at 3 dB\n", "");
        for (auto& g : groups) {
            const auto& id = g.second; std::vector<std::vector<float>> d(id.size(), std::vector<float>(id.size())); std::vector<float> near(id.size(), 99);
            for (size_t i = 0; i < id.size(); ++i) for (size_t j = 0; j < id.size(); ++j) if (i != j) near[i] = std::min(near[i], d[i][j] = apart(all[id[i]], all[id[j]]));
            std::sort(near.begin(), near.end()); const Heaps h = heaps(d, 3), wide = heaps(d, 4.5f);
            std::printf("%-24s %7zu | %7.1f | %5zu %5zu | ", g.first.c_str(), id.size(), near[near.size() / 2], h.size(), wide.size());
            for (size_t i = 0; i < std::min<size_t>(3, h.size()); ++i) if (h[i].size() > 2) { std::printf("%zu:", h[i].size()); for (size_t j = 0; j < std::min<size_t>(4, h[i].size()); ++j) std::printf(" %s,", kPresets[id[h[i][j]]].name); std::printf(" "); }
            std::puts("");
        }
        return 0;
    }
    std::FILE* f = std::fopen(kStore, "rb"); if (!f) { std::fputs("run it without names first\n", stderr); return 1; }
    all.assign(kNumPresets, Look(W)); size_t got = 0; for (auto& l : all) got += std::fread(l.data(), 4, W, f); std::fclose(f); if (got != W * kNumPresets) { std::fputs("other presets than now: run it without names again\n", stderr); return 1; }
    const std::vector<std::string> names(a + 1, a + n); const std::vector<Look> mine = looks(names);
    for (size_t i = 0; i < names.size(); ++i) {
        const int self = versions::preset(names[i]), kind = versions::kind(names[i]); std::vector<std::pair<float, std::string>> d; auto fits = [&](int c) { const auto tone = [](int k) { return k == 1 || k == 2 || k == 4; }; return c == kind || (tone(c) && tone(kind)); };
        for (int p = 1; p < kNumPresets; ++p) if (p != self && fits(kPresets[p].category)) d.push_back({apart(mine[i], all[p]), kPresets[p].name});
        for (size_t j = 0; j < names.size(); ++j) if (names[j] != names[i] && names[j].find('@') != std::string::npos) d.push_back({apart(mine[i], mine[j]), names[j]});
        std::sort(d.begin(), d.end()); std::printf("%-24s", names[i].c_str()); if (self) std::printf(" %4.1f dB from what it is now;", apart(mine[i], all[self]));
        std::printf(" nearest"); for (size_t k = 0; k < std::min<size_t>(4, d.size()); ++k) std::printf(" %.1f %s%s", d[k].first, d[k].second.c_str(), k < 3 ? "," : "\n");
    }
}
