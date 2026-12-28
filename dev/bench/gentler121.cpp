// Pads that Cutoff closes too far (after 1.20.0): which can have the 12 dB sibling of their 24 dB filter, with a Cutoff that loads them as they are?
// For every pad with a Poly 24 or a Ladder 24 LP that loses over 12 dB two fifths down the knob: the Cutoff of the gentler filter whose third octaves come closest, how far off they are (dB), the loudness change as loaded, and the loss before and after.
#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "engine/Instrument.h"
using namespace engine;
struct Heard { float band[24]; double level; };
static Heard hear(int p, int type, float hz, float down) {
    auto in = std::make_unique<Instrument>(); Synth& s = in->synth; s.setSampleRate(48000); s.setMulticore(false); s.setTempo(120); in->loadPreset(p); s.set(DlMix, 0); s.set(RvMix, 0);
    if (type >= 0) { s.set(FType, toNorm(FType, (float)type)); s.set(Cutoff, toNorm(Cutoff, hz)); s.home = s.get(Cutoff); } s.set(Cutoff, std::max(0.f, s.get(Cutoff) - down));
    const int len = 144000; std::vector<float> L(len), R(len); int v[3], n = 0; for (int k : {57, 60, 64}) { VoiceInput x; x.velocity = .8f; x.gainL = x.gainR = .45f; x.pitchCents = 100.f * k; v[n++] = s.noteOn(x); } s.render(L.data(), R.data(), 96000); for (int h : v) if (h >= 0) s.noteOff(h); s.render(&L[96000], &R[96000], 48000);
    Heard h{}; double e = 0; for (int i = 0; i < len; ++i) e += L[i] * L[i] + R[i] * R[i]; h.level = 10 * std::log10(e / len + 1e-12);
    for (int b = 0; b < 24; ++b) { const double f = 63 * std::exp2(b / 3.), w = 6.2831853 * f / 48000, al = std::sin(w) / 6, b0 = al / (1 + al), a1 = -2 * std::cos(w) / (1 + al), a2 = (1 - al) / (1 + al); double sum = 0; if (w > 3) { h.band[b] = -120; continue; }
        for (int c = 0; c < 2; ++c) { double z[3][4] = {}; for (float x : c ? R : L) { double y = x; for (auto& q : z) { const double o = b0 * (y - q[1]) - a1 * q[2] - a2 * q[3]; q[1] = q[0]; q[0] = y; q[3] = q[2]; q[2] = o; y = o; } sum += y * y; } } h.band[b] = (float)(10 * std::log10(sum / len + 1e-12)); }
    return h;
}
static double apart(const Heard& a, const Heard& b) { float top = -200; for (float x : a.band) top = std::max(top, x); double s = 0, w = 0; for (int i = 0; i < 24; ++i) { const double k = std::max(0., 1 - (top - std::max(a.band[i], b.band[i])) / 40.); s += k * std::fabs(a.band[i] - b.band[i]); w += k; } return s / w; } // the louder a band, the more it counts
int main() {
    std::vector<int> all; for (int i = 1; i < kNumPresets; ++i) if (kPresets[i].category == 3 && !kPresets[i].sequence) { float v[NumParams]; applyPreset(i, [&](int p, float x) { v[p] = x; }); const int t = (int)toReal(FType, v[FType]); if (t == 0 || t == 4) all.push_back(i); }
    std::vector<std::string> out(all.size()); std::atomic<size_t> next{0}; std::vector<std::thread> th;
    for (unsigned k = 0; k < std::max(1u, std::thread::hardware_concurrency()); ++k) th.emplace_back([&] { for (size_t n; (n = next++) < all.size();) {
        const int p = all[n]; float v[NumParams]; applyPreset(p, [&](int i, float x) { v[i] = x; }); const float hz = toReal(Cutoff, v[Cutoff]); const int t = (int)toReal(FType, v[FType]); const Heard was = hear(p, -1, 0, 0); const double loss = hear(p, -1, 0, .4f).level - was.level; if (loss > -12) continue;
        double best = 1e9; float at = hz; Heard now{}; for (float r : {.5f, .6f, .7f, .8f, .9f, 1.f}) { const Heard h = hear(p, t + 1, hz * r, 0); if (const double d = apart(was, h); d < best) { best = d; at = hz * r; now = h; } }
        char l[200]; std::snprintf(l, 200, "%.2f|%s|%d|%.0f|%.0f|%.1f|%.1f|%.1f", best, kPresets[p].name, t, hz, at, now.level - was.level, loss, hear(p, t + 1, at, .4f).level - now.level); out[n] = l; } });
    for (auto& x : th) x.join(); for (auto& l : out) if (!l.empty()) puts(l.c_str());
}
