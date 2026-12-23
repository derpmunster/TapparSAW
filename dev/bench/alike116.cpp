// 1.16: which guitar and bass presets are the same sound under two names? Every preset plays the same six notes and a chord with its own lick or steps left out; what counts is the balance of 20 bands
// (thirds of the ear's scale) in the stroke, in the note, after half a second and after the key is up, against the preset's own loudness, and how wide it is.
//   g++ -std=c++17 -O2 -w dev/bench/alike116.cpp engine/{Imprints,Bodies,AudioFile}.cpp -lpthread -o /tmp/alike116 && /tmp/alike116 [N pairs]
// SHOW="<preset>" prints one preset's bands; TRY=<file> tries settings on (see below).
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#define private public
#include "../../engine/Instrument.h"
#undef private
using namespace engine;
static const int SR = 48000;
static VoiceInput note(float st, float vel) { VoiceInput v; v.pitchCents = st * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
static void fft(std::vector<std::complex<float>>& a) { const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { const std::complex<float> w = std::polar(1.f, -6.2831853f / len); for (size_t i = 0; i < n; i += len) { std::complex<float> u(1); for (size_t k = 0; k < len / 2; ++k) { const auto x = a[i + k], y = a[i + k + len / 2] * u; a[i + k] = x + y; a[i + k + len / 2] = x - y; u *= w; } } } }
struct Print { std::string name; int model = 0, cat = 0; std::vector<float> v; };
static Print take(int p, const char* sets = nullptr) {
    Print out; out.name = kPresets[p].name; auto ins = std::make_unique<Instrument>(); ins->loadPreset(p); Synth& s = ins->synth; s.setSampleRate(SR); out.model = (int)std::lround(toReal(InsModel, s.norm[InsModel])); out.cat = kPresets[p].category; if (out.model != 7 && out.model != 8 && !(out.model >= 25 && out.model <= 33)) return out; // nylon, steel, and parlour to the bass
    if (sets) { int q, k; float v; while (std::sscanf(sets, " %d=%f%n", &q, &v, &k) == 2) { s.set(q, toNorm(q, v)); sets += k; } }
    s.set(SeqOn, 0); ChopSettings none; none.on = 0; s.setChops(none); std::vector<float> L, R; auto run = [&](double t) { int n = (int)(t * SR); float l[256], r[256]; while (n > 0) { const int k = std::min(n, 256); std::memset(l, 0, sizeof l); std::memset(r, 0, sizeof r); s.render(l, r, k); L.insert(L.end(), l, l + k); R.insert(R.end(), r, r + k); n -= k; } };
    const bool bass = out.model == MBass || kPresets[p].category == 0; const int low = bass ? 28 : out.model == MUkulele ? 60 : out.model == MMandolin ? 55 : out.model == MBanjo ? 50 : 40; std::vector<std::vector<int>> plays; for (int k : {0, 5, 12, 17, 24, 29}) plays.push_back({low + k + (bass ? 0 : 0)}); if (!bass) plays.push_back({low + 5, low + 12, low + 17, low + 21});
    run(.05);
    for (auto& c : plays) { const size_t at = L.size(); std::vector<int> v; for (int k : c) v.push_back(s.noteOn(note((float)k, .75f))); run(1.1); for (int k : v) s.noteOff(k); run(.9);
        const double from[4] = {0, .06, .55, 1.15}, len[4] = {.0427, .1707, .3413, .3413}; for (int w = 0; w < 4; ++w) { const int n = (int)std::lround(len[w] * SR) >= 16384 ? 16384 : (int)std::lround(len[w] * SR) >= 8192 ? 8192 : 2048; std::vector<std::complex<float>> f(n); double side = 0, all = 1e-12; for (int i = 0; i < n; ++i) { const size_t q = at + (size_t)(from[w] * SR) + i; const float m = q < L.size() ? .5f * (L[q] + R[q]) : 0, d = q < L.size() ? .5f * (L[q] - R[q]) : 0; f[i] = m * (.5f - .5f * std::cos(6.2831853f * i / n)); side += d * d; all += m * m + d * d; } fft(f);
            float band[20] = {}; for (int b = 0; b < 20; ++b) { const double lo = 60 * std::pow(2., b * .4), hi = 60 * std::pow(2., (b + 1) * .4); double e = 1e-12; for (int i = std::max(1, (int)(lo * n / SR)); i < std::min(n / 2, (int)(hi * n / SR) + 1); ++i) e += std::norm(f[i]) / n / n; band[b] = (float)(10 * std::log10(e)); } for (float b : band) out.v.push_back(b); out.v.push_back((float)(20 * std::sqrt(side / all))); } }
    float top = -200; for (size_t i = 0; i < out.v.size(); ++i) if (i % 21 != 20) top = std::max(top, out.v[i]); for (size_t i = 0; i < out.v.size(); ++i) if (i % 21 != 20) out.v[i] = std::max(out.v[i] - top, -55.f); // against its own loudest, and what lies 55 dB under it nobody hears
    return out;
}
int main(int argc, char** argv) {
    std::vector<Print> all(kNumPresets); std::vector<std::thread> t; for (int q = 0; q < 4; ++q) t.emplace_back([&, q] { for (int i = q; i < kNumPresets; i += 4) all[i] = take(i); }); for (auto& x : t) x.join();
    if (const char* one = std::getenv("SHOW")) { for (auto& x : all) if (x.name == one) for (size_t i = 0; i < x.v.size(); ++i) std::printf("%5.0f%s", x.v[i], i % 21 == 20 ? "\n" : ""); return 0; }
    auto apart = [](const Print& x, const Print& y) { double sum = 0; for (size_t i = 0; i < x.v.size(); ++i) sum += std::fabs(x.v[i] - y.v[i]); return (float)(sum / x.v.size()); };
    if (const char* file = std::getenv("TRY")) { // a file of lines "preset|what|186=.5 187=.3": how far each trial lies from its nearest three neighbours
        std::vector<std::array<std::string, 3>> jobs; char line[600]; std::FILE* f = std::fopen(file, "r"); while (f && std::fgets(line, sizeof line, f)) { std::string l(line); while (!l.empty() && (l.back() == '\n' || l.back() == '\r')) l.pop_back(); const size_t a = l.find('|'), b = l.find('|', a + 1); if (a != l.npos && b != l.npos) jobs.push_back({l.substr(0, a), l.substr(a + 1, b - a - 1), l.substr(b + 1)}); } if (f) std::fclose(f);
        std::vector<std::string> said(jobs.size()); std::vector<std::thread> w; for (size_t q = 0; q < 4; ++q) w.emplace_back([&, q] { for (size_t j = q; j < jobs.size(); j += 4) { int p = -1; for (int i = 0; i < kNumPresets; ++i) if (jobs[j][0] == kPresets[i].name) p = i; if (p < 0) { said[j] = "no such preset"; continue; }
            const Print x = take(p, jobs[j][2].c_str()); std::vector<std::pair<float, std::string>> near3; for (int i = 0; i < kNumPresets; ++i) if (i != p && all[i].model == x.model && all[i].v.size() == x.v.size() && !x.v.empty() && lickNamed(all[i].name.c_str()) < 0) near3.push_back({apart(x, all[i]), all[i].name}); std::sort(near3.begin(), near3.end());
            char s[60]; std::snprintf(s, sizeof s, "from itself %4.2f |", apart(x, all[p])); said[j] = s; for (size_t i = 0; i < std::min<size_t>(3, near3.size()); ++i) { char b[80]; std::snprintf(b, sizeof b, " %4.2f %s ", near3[i].first, near3[i].second.c_str()); said[j] += b; } } });
        for (auto& x : w) x.join(); for (size_t j = 0; j < jobs.size(); ++j) std::printf("%-24s %-26s %s\n", jobs[j][0].substr(0, 24).c_str(), jobs[j][1].substr(0, 26).c_str(), said[j].c_str()); return 0; }
    struct Pair { float d; int a, b; }; std::vector<Pair> pairs; for (int a = 0; a < kNumPresets; ++a) for (int b = a + 1; b < kNumPresets; ++b) if (!all[a].v.empty() && all[a].v.size() == all[b].v.size() && all[a].model == all[b].model && lickNamed(all[a].name.c_str()) < 0 && lickNamed(all[b].name.c_str()) < 0) pairs.push_back({apart(all[a], all[b]), a, b});
    std::sort(pairs.begin(), pairs.end(), [](const Pair& x, const Pair& y) { return x.d < y.d; }); const int n = argc > 1 ? std::atoi(argv[1]) : 40; for (int i = 0; i < std::min(n, (int)pairs.size()); ++i) std::printf("%5.2f dB  %-26s %s\n", pairs[i].d, all[pairs[i].a].name.c_str(), all[pairs[i].b].name.c_str());
    std::vector<float> d; for (auto& p : pairs) d.push_back(p.d); std::printf("%d pairs on the same guitar, middle %.2f dB apart\n", (int)pairs.size(), d[d.size() / 2]);
}
