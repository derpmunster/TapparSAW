// 1.0.14: the numbers of every cymbal in the factory kits, for the table in niilbongo/dev/CYMBALS.md and to see where a test's limits can stand.
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/audit/cymbals.cpp -lpthread -o /tmp/nbcymbals && /tmp/nbcymbals
// Prints one line a pad, parted by |: kit, pad number, name, the strongest note half a second in (dB over the middle of its surroundings: a
// drone) and its pitch, the middle (500 to 3000 Hz) half a second in against its loudest moment, how many times brighter a hard stroke is than
// one at 30 % (centre of its spectrum), what is lost when left and right are added up (dB), the loudest .4 s to the ear (K-weighted, dB)
#include <cstdio>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include "measure.h"
using namespace nb;
static const int N = 8192, sr = 48000;
using Spec = std::vector<double>; using Wave = std::vector<float>; // left and right in turn
static Spec spectrum(const Wave& x, double from, double seconds) { // power, both sides, mean of Hann frames that overlap by half
    static const Fft fft(N); Spec p(N / 2, 0.); std::vector<float> re(N), im(N); const int w = std::min(N, (int)(seconds * sr)); int frames = 0;
    for (int at = (int)(from * sr); at + w <= (int)(x.size() / 2) && at + w <= (from + seconds) * sr + 1; at += w / 2, ++frames)
        for (int c = 0; c < 2; ++c) { std::fill(re.begin(), re.end(), 0.f); std::fill(im.begin(), im.end(), 0.f); for (int i = 0; i < w; ++i) re[i] = x[2 * (at + i) + c] * (.5f - .5f * std::cos(2 * (float)M_PI * i / w));
            fft.inverse(re.data(), im.data()); for (int b = 0; b < N / 2; ++b) p[b] += (double)re[b] * re[b] + (double)im[b] * im[b]; }
    for (double& v : p) v /= std::max(1, frames) * .375 * w; return p; } // a noise reads the same whatever the length
static double band(const Spec& p, double lo, double hi) { double e = 1e-20; for (int b = (int)(lo * N / sr); b < hi * N / sr; ++b) e += p[b]; return 10 * std::log10(e); }
static double centre(const Spec& p) { double a = 0, b = 1e-20; for (int j = 200 * N / sr; j < N / 2; ++j) a += p[j] * j, b += p[j]; return a / b; }
int main() {
    for (int k = 0; k < kNumFactoryKits; ++k) { std::string roles[kPads]; const Kit kit = factoryKit(k, roles);
        for (int i = 0; i < kPads; ++i) if (roles[i] == "cym" || roles[i] == "ride") {
            Kit dry = kit; for (auto& l : dry.pad[i].layer) l.vary = 0; PadFx& fx = dry.pad[i].fx; fx.pan = fx.reverb = fx.delay = 0;
            const Wave x = renderPad(dry, i, 1, sr), y = renderPad(dry, i, .3f, sr);
            float top = 0; for (float v : x) top = std::max(top, std::fabs(v)); size_t start = 0; while (start < x.size() && std::fabs(x[start]) < .02f * top) ++start; const double t0 = start / 2. / sr;
            const Spec p = spectrum(x, t0 + .5, .8); double note = 0, hz = 0;
            for (int b = 200 * N / sr; b < 12000 * N / sr; ++b) { std::vector<double> m(p.begin() + b - 10, p.begin() + b + 11); std::nth_element(m.begin(), m.begin() + 10, m.end()); const double d = 10 * std::log10((p[b] + 1e-20) / (m[10] + 1e-20)); if (d > note) note = d, hz = (double)b * sr / N; }
            double loudest = -200; for (int s = 0; s < 20; ++s) loudest = std::max(loudest, band(spectrum(x, t0 + s * .02, .02), 500, 3000));
            double l2 = 1e-20, r2 = 1e-20, mono = 1e-20; std::vector<double> ear[2]; for (size_t j = 0; j + 1 < x.size(); j += 2) { l2 += x[j] * x[j]; r2 += x[j + 1] * x[j + 1]; const double s = x[j] + x[j + 1]; mono += s * s / 4; ear[0].push_back(x[j]); ear[1].push_back(x[j + 1]); }
            double loud = 1e-15, sum = 0; const size_t w = 19200; for (auto& e : ear) kweight(e); for (size_t j = 0; j < ear[0].size(); ++j) { sum += ear[0][j] * ear[0][j] + ear[1][j] * ear[1][j]; if (j >= w) sum -= ear[0][j - w] * ear[0][j - w] + ear[1][j - w] * ear[1][j - w]; loud = std::max(loud, sum / w); }
            std::printf("%s|%d|%s|%.0f|%.0f|%.0f|%.2f|%.1f|%.1f\n", kit.name, i, kit.pad[i].name, note, hz, std::max(-99., band(spectrum(x, t0 + .5, .2), 500, 3000) - loudest), centre(spectrum(x, t0 + .02, .38)) / centre(spectrum(y, t0 + .02, .38)), 10 * std::log10(mono / ((l2 + r2) / 2)), 10 * std::log10(loud));
        } }
}
