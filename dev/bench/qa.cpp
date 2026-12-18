#define main bmain
#include "b.cpp"
#undef main
#include <algorithm>
#include <complex>
int main() { struct R { std::string n; std::vector<float> f; double mono, cpu; }; std::vector<R> all;
 for (int p = 1; p < kNumPresets; ++p) { auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(48000); s.setTempo(124); i->loadPreset(p); s.setMulticore(false); const bool b = !kPresets[p].category; s.noteOn(note(b ? 36 : 60)); std::vector<float> L(96000), Q(L); s.render(L.data(), Q.data(), 96000);
  R r; r.n = kPresets[p].name; double a = 0, m = 0; for (size_t k = 0; k < L.size(); ++k) { a += (L[k] * L[k] + Q[k] * Q[k]) / 2; m += (L[k] + Q[k]) * (L[k] + Q[k]) / 4; } r.mono = 10 * log10(m / a);
  for (int t = 0; t < 16; ++t) { float z[5] = {}, lo[5] = {}; static const float co[5] = {.01f, .04f, .12f, .3f, .7f}; for (int k = 0; k < 6000; ++k) { const float x = L[t * 6000 + k]; float prev = 0; for (int j = 0; j < 5; ++j) { lo[j] += (x - lo[j]) * co[j]; const float y = lo[j] - prev; prev = lo[j]; z[j] += y * y; } } for (float e : z) r.f.push_back(10 * log10(e / 6000 + 1e-7f)); }
  for (int n = 1; n < 6; ++n) s.noteOn(note((b ? 36 : 60) + n * 2)); float l[256], q[256]; auto t0 = std::chrono::steady_clock::now(); for (int k = 0; k < 375; ++k) s.render(l, q, 256); r.cpu = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() * 50; all.push_back(r); }
 std::vector<std::tuple<double, std::string, std::string>> d; for (size_t a = 0; a < all.size(); ++a) for (size_t b = a + 1; b < all.size(); ++b) { double e = 0; for (size_t k = 0; k < all[a].f.size(); ++k) { const double x = all[a].f[k] - all[b].f[k]; e += x * x; } d.push_back({sqrt(e / all[a].f.size()), all[a].n, all[b].n}); } std::sort(d.begin(), d.end());
 printf("closest pairs:"); for (int k = 0; k < 12; ++k) printf(" %s/%s %.1f dB;", std::get<1>(d[k]).c_str(), std::get<2>(d[k]).c_str(), std::get<0>(d[k])); 
 std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.cpu > b.cpu; }); printf("\nheaviest (6 notes):"); for (int k = 0; k < 5; ++k) printf(" %s %.1f%%;", all[k].n.c_str(), all[k].cpu); printf(" median %.1f%%", all[all.size() / 2].cpu); std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.mono < b.mono; }); printf("\nmost lost in mono:"); for (int k = 0; k < 6; ++k) printf(" %s %.1f;", all[k].n.c_str(), all[k].mono); puts(""); }
