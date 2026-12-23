// 1.16, the acoustic pianos: one stroke measured, ours or a recorded one, by the same yardstick. What it prints per stroke:
//   swimP  how far the first twelve overtones wander in pitch while the note rings, in cents (the chorus; .25 to 2.6 s), each counted as loud as it is (swimA: all alike)        swimL  the same in level, dB, after the fade is taken out        swimX  how far left and right wander apart, dB
//   beat1..5  the strongest beat of the first five overtones, Hz                noise0  what lies between the overtones in the first moment (50 ms, ten periods in the bass) against all of it, dB
//   q62..q7936  the same in octaves, r62..r7936 a moment later (50 to 150 ms)
//   lev1..10  the overtones' levels against the strongest, fade1..10  how fast each fades, dB a second        cents  the key's tuning        loud  dB over .4 s        cen  the centre of its spectrum, Hz        bal  right against left, dB        alike  how alike both channels are
//   both  as loud, but of both channels together: what a listener gets
//   strike, release  what the Noise knob adds at the stroke and when the key comes up, dB under the note (ours only)
//   g++ -std=c++17 -O3 -march=native -ffast-math -w dev/bench/pianos116.cpp engine/{Imprints,Bodies,AudioFile}.cpp -lpthread -o /tmp/p116
//   /tmp/p116 keys "<preset>" <vel,vel..> [from to step]      every key; SET="53=0 54=.8" tries settings on (by their place in the list)
//   /tmp/p116 strokes "<preset>" <vel,vel..> <how many> [from to step]      the same key again and again: how much two strokes differ
//   /tmp/p116 pedal "<preset>" [out.f32]                       the pedal's own sounds against a normal middle C
//   /tmp/p116 presets <vel> <key,key..> [name part]           every acoustic piano preset at these keys
//   /tmp/p116 takes < list                                    recordings: lines "<raw float stereo file> <sample rate> <key> <name>"
//   /tmp/p116 loud [name part]                                the loudness of every acoustic piano preset over the same few bars, and its peak, dB
//   /tmp/p116 wav "<preset>" <key> <vel> <held s> <all s> <out.f32>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <complex>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>
#include <iostream>
#define private public
#include "../../engine/Instrument.h"
#undef private
using namespace engine;
using cd = std::complex<double>;
static void fft(std::vector<cd>& a) { const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t bit = n >> 1; for (; j & bit; bit >>= 1) j ^= bit; j ^= bit; if (i < j) std::swap(a[i], a[j]); }
    for (size_t len = 2; len <= n; len <<= 1) { std::vector<cd> w(len / 2); for (size_t k = 0; k < len / 2; ++k) w[k] = std::polar(1., -2 * M_PI * k / len); for (size_t i = 0; i < n; i += len) for (size_t k = 0; k < len / 2; ++k) { const cd x = a[i + k], y = a[i + k + len / 2] * w[k]; a[i + k] = x + y; a[i + k + len / 2] = x - y; } } }
struct Take { std::vector<float> L, R; double sr = 48000; };
struct M { bool ok = false; double f0 = 0, B = 0, cents = 0, swimP = 0, swimL = 0, swimX = 0, beat[5] = {}, noise0 = 0, noise1 = 0, lev[10] = {}, fade[10] = {}, loud = 0, cen = 0, bal = 0, alike = 0, strike = 0, release = 0, t20 = 0, swimA = 0, nb[2][8] = {}, both = 0; };
static double keyHz(double key) { return 440 * std::exp2((key - 69) / 12); }
// the windowed level and phase of one frequency every `hop` samples
static std::vector<cd> demod(const std::vector<float>& x, int n, double sr, double f, double win, int hop) {
    const int W = (int)(win * sr); std::vector<float> re(n), im(n), w(W); double ws = 0; for (int i = 0; i < W; ++i) { const double u = 2 * M_PI * (i + .5) / W; ws += w[i] = (float)(.35875 - .48829 * std::cos(u) + .14128 * std::cos(2 * u) - .01168 * std::cos(3 * u)); } /* a window whose skirts lie 92 dB down: the next overtone, 20 dB stronger, must not be read as wander */ cd r(1), s = std::polar(1., -2 * M_PI * f / sr); for (int i = 0; i < n; ++i) { re[i] = (float)(x[i] * r.real()); im[i] = (float)(x[i] * r.imag()); r *= s; if (!(i & 1023)) r /= std::abs(r); }
    std::vector<cd> out; for (int c = 0; c < n; c += hop) { const int a = std::max(0, W / 2 - c), b = std::min(W, n - c + W / 2); const float *p = re.data() + c - W / 2, *q = im.data() + c - W / 2; float sr_ = 0, si = 0; for (int k = a; k < b; ++k) { sr_ += w[k] * p[k]; si += w[k] * q[k]; } out.push_back(cd(sr_, si) / ws); }
    return out;
}
static void quad(const std::vector<double>& y, std::vector<double>& rest) { // a parabola taken out by least squares
    const int n = (int)y.size(); double S[5] = {}, T[3] = {}; for (int i = 0; i < n; ++i) { const double t = 2. * i / (n - 1) - 1; double p = 1; for (int k = 0; k < 5; ++k) { S[k] += p; if (k < 3) T[k] += p * y[i]; p *= t; } } double A[3][4] = {{S[0], S[1], S[2], T[0]}, {S[1], S[2], S[3], T[1]}, {S[2], S[3], S[4], T[2]}};
    for (int c = 0; c < 3; ++c) for (int r = 0; r < 3; ++r) if (r != c) { const double m = A[r][c] / A[c][c]; for (int k = 0; k < 4; ++k) A[r][k] -= m * A[c][k]; } const double c0 = A[0][3] / A[0][0], c1 = A[1][3] / A[1][1], c2 = A[2][3] / A[2][2]; rest.resize(n); for (int i = 0; i < n; ++i) { const double t = 2. * i / (n - 1) - 1; rest[i] = y[i] - c0 - c1 * t - c2 * t * t; } }
static double stdev(const std::vector<double>& x) { double m = 0, s = 0; for (double v : x) m += v; m /= x.size(); for (double v : x) s += (v - m) * (v - m); return std::sqrt(s / x.size()); }
static M measure(Take t, double key, int onset = -1) {
    M o; const double sr = t.sr, g = keyHz(key); std::vector<float> m(t.L.size()); float top = 0; for (size_t i = 0; i < m.size(); ++i) { m[i] = .5f * (t.L[i] + t.R[i]); top = std::max(top, std::fabs(m[i])); } if (top <= 0) return o;
    int at = 0; while (at < (int)m.size() && std::fabs(m[at]) <= .05f * top) ++at; const int full = (int)m.size() - at; if (full < 1.2 * sr) return o; m.erase(m.begin(), m.begin() + at); t.L.erase(t.L.begin(), t.L.begin() + at); t.R.erase(t.R.begin(), t.R.begin() + at);
    { // tuning and stretch from the peaks of one second
        const size_t N = 1 << 18; const int a = (int)(.1 * sr), W = std::min((int)(1.0 * sr), full - a); std::vector<cd> S(N); for (int i = 0; i < W; ++i) S[i] = m[a + i] * (.5 - .5 * std::cos(2 * M_PI * i / W)); fft(S); std::vector<double> A(N / 2); double mx = 0; for (size_t i = 0; i < N / 2; ++i) { A[i] = std::abs(S[i]); if (i * sr / N > 25) mx = std::max(mx, A[i]); }
        double f0 = g, B = key < 48 ? 1.1e-4 : 3.5e-4 * std::exp2(1.75 * (key - 60) / 12); for (int round = 0; round < 2; ++round) { double sw = 0, sx = 0, sy = 0, sxx = 0, sxy = 0; int cnt = 0; for (int n = 1; n < 17; ++n) { const double c = n * f0 * std::sqrt(1 + B * n * n), w = round ? .12 * g : std::max(.25 * g, 4.); const long i0 = (long)((c - w) * N / sr), i1 = (long)((c + w) * N / sr); if (i1 >= (long)N / 2 || i0 < 1) break; long i = i0; for (long k = i0; k < i1; ++k) if (A[k] > A[i]) i = k; if (A[i] < mx * .001) continue;
                const double la = std::log(A[i - 1] + 1e-12), lb = std::log(A[i] + 1e-12), lc = std::log(A[i + 1] + 1e-12), d = std::clamp(.5 * (la - lc) / (la - 2 * lb + lc + 1e-12), -.5, .5), f = (i + d) * sr / N, w1 = std::sqrt(A[i]), x = n * n, y = (f / n) * (f / n); sw += w1; sx += w1 * x; sy += w1 * y; sxx += w1 * x * x; sxy += w1 * x * y; ++cnt; }
            if (cnt < 2) break; const double den = sw * sxx - sx * sx, sl = (sw * sxy - sx * sy) / den, ic = (sy - sl * sx) / sw; if (ic > 0) { f0 = std::sqrt(ic); B = std::clamp(sl / ic, 1e-6, 2e-2); } }
        o.f0 = f0; o.B = B; o.cents = 1200 * std::log2(f0 * std::sqrt(1 + B) / g); }
    const int hop = (int)(.01 * sr), n3 = std::min((int)(3.1 * sr), full); const double peak = [&] { float p = 0; for (int i = 0; i < std::min(full, (int)(.1 * sr)); ++i) p = std::max(p, std::fabs(m[i])); return (double)p + 1e-9; }();
    double sP = 0, sL = 0; int c = 0; std::vector<std::vector<cd>> P; struct One { double e, p, l, x; int n; }; std::vector<One> each;
    for (int n = 1; n <= 12; ++n) { const double f = n * o.f0 * std::sqrt(1 + o.B * n * n); if (f > 9000) break; const auto l = demod(t.L, n3, sr, f, std::max(.085, 4.2 / g), hop), r = demod(t.R, n3, sr, f, std::max(.085, 4.2 / g), hop); const int i0 = 25, i1 = std::min(260, (int)l.size() - 10); std::vector<cd> mid(l.size()); for (size_t i = 0; i < l.size(); ++i) mid[i] = .5 * (l[i] + r[i]); P.push_back(mid); if (i1 - i0 < 60) continue;
        std::vector<double> e, d; double em = -200; for (int i = i0; i < i1; ++i) { e.push_back(20 * std::log10(std::abs(mid[i]) + 1e-9)); em = std::max(em, e.back()); } if (em < 20 * std::log10(top) - 62) continue; quad(e, d); double ph = std::arg(mid[i0]); std::vector<double> u; for (int i = i0; i < i1; ++i) { double q = std::arg(mid[i]); while (q - ph > M_PI) q -= 2 * M_PI; while (q - ph < -M_PI) q += 2 * M_PI; u.push_back(q); ph = q; }
        double sw = 0, sf = 0, xs = 0, xw = 0; std::vector<double> fi(u.size()), w(u.size()), dl(u.size()); for (size_t i = 0; i < u.size(); ++i) { const size_t a = i ? i - 1 : 0, b = std::min(i + 1, u.size() - 1); fi[i] = (u[b] - u[a]) / ((b - a) * .01 * 2 * M_PI); w[i] = std::norm(mid[i0 + i]); sw += w[i]; sf += fi[i] * w[i]; dl[i] = 20 * std::log10((std::abs(l[i0 + i]) + 1e-7) / (std::abs(r[i0 + i]) + 1e-7)); xs += dl[i] * std::sqrt(w[i]); xw += std::sqrt(w[i]); }
        sf /= sw; xs /= xw; double vf = 0, vx = 0; for (size_t i = 0; i < u.size(); ++i) { vf += (fi[i] - sf) * (fi[i] - sf) * w[i]; vx += (dl[i] - xs) * (dl[i] - xs) * std::sqrt(w[i]); } each.push_back({em, 1200 / std::log(2.) * std::sqrt(vf / sw) / f, stdev(d), std::sqrt(vx / xw), n}); }
    { double mx = -300; for (auto& q : each) mx = std::max(mx, q.e); static const bool show = std::getenv("EACH"); for (auto& q : each) { if (show) std::fprintf(stderr, "%5.1f  overtone %2d  %6.1f dB  %5.2f cents  %5.2f dB  %5.2f dB\n", key, q.n, q.e - mx, q.p, q.l, q.x); const double w = std::pow(10., (q.e - mx) / 20); o.swimP += w * q.p; o.swimL += w * q.l; o.swimX += w * q.x; sL += w; sP += q.p; ++c; } } // each overtone counts as much as it is heard; swimA: all of them alike, as the prompt's first measurements had it
    if (c) { o.swimP /= sL; o.swimL /= sL; o.swimX /= sL; o.swimA = sP / c; }
    for (int k = 0; k < 10 && k < (int)P.size(); ++k) { std::vector<double> e; for (auto& v : P[k]) e.push_back(20 * std::log10(std::abs(v) + 1e-9)); double mx = -200; for (int i = 6; i < std::min(24, (int)e.size()); ++i) mx = std::max(mx, e[i]); o.lev[k] = mx; const int a = 20, b = std::min(240, (int)e.size() - 6); double st = 0, sy = 0, stt = 0, sty = 0; int n = 0; for (int i = a; i < b; ++i) { const double x = i * .01; st += x; sy += e[i]; stt += x * x; sty += x * e[i]; ++n; } o.fade[k] = n > 10 ? (n * sty - st * sy) / (n * stt - st * st) : 0;
        if (k < 5) { std::vector<double> q(e.begin() + std::min<size_t>(20, e.size()), e.begin() + std::min<size_t>(290, e.size())), d; if (q.size() > 60) { quad(q, d); double best = 0; for (double f = .3; f < 15; f += .05) { cd s = 0; for (size_t i = 0; i < d.size(); ++i) s += d[i] * (.5 - .5 * std::cos(2 * M_PI * i / d.size())) * std::polar(1., -2 * M_PI * f * i * .01); if (std::norm(s) > best) { best = std::norm(s); o.beat[k] = f; } } } } }
    { double mx = -300; for (int k = 0; k < std::min<int>(10, P.size()); ++k) mx = std::max(mx, o.lev[k]); for (int k = 0; k < 10; ++k) o.lev[k] = k < (int)P.size() ? std::max(o.lev[k] - mx, -60.) : -60; }
    for (int w = 0; w < 2; ++w) { const double from = w ? .05 : 0, len = std::max(w ? .1 : .05, 10 / g); const int a = (int)(from * sr), W = std::min((int)(len * sr), full - a); size_t N = 1; while ((int)N < 4 * W) N <<= 1; std::vector<cd> S(N); for (int i = 0; i < W; ++i) S[i] = m[a + i] * (.5 - .5 * std::cos(2 * M_PI * i / W)); fft(S); double all = 0, rest = 0, num = 0, den = 0; const double half = std::max(1.5 * sr / W, .03 * o.f0); for (size_t i = 1; i < N / 2; ++i) { const double f = i * sr / N, e = std::norm(S[i]); all += e; num += std::sqrt(e) * f; den += std::sqrt(e); const double q = f / o.f0; int n = std::max(1, (int)std::lround(q / std::sqrt(1 + o.B * std::min(q * q, 14400.)))); bool on = false; for (int k = std::max(1, n - 1); k <= n + 1; ++k) if (std::fabs(k * o.f0 * std::sqrt(1 + o.B * k * k) - f) < half) on = true; if (!on) { rest += e; const int q8 = (int)std::floor(std::log2(f / 44.2)); if (q8 >= 0 && q8 < 8) o.nb[w][q8] += e; } }
        for (double& q8 : o.nb[w]) q8 = 10 * std::log10(q8 / all + 1e-12);
        (w ? o.noise1 : o.noise0) = 10 * std::log10(rest / all + 1e-12); if (w) o.cen = num / den; }
    { double s = 0, l = 0, r = 0, x = 0; const int n = std::min(full, (int)(.4 * sr)); for (int i = 0; i < n; ++i) s += m[i] * m[i]; o.loud = 10 * std::log10(s / n + 1e-12); { double z = 0; for (int i = 0; i < n; ++i) z += t.L[i] * t.L[i] + t.R[i] * t.R[i]; o.both = 10 * std::log10(z / 2 / n + 1e-12); } const int q = std::min(full, (int)(1.5 * sr)); for (int i = 0; i < q; ++i) { l += t.L[i] * t.L[i]; r += t.R[i] * t.R[i]; x += t.L[i] * t.R[i]; } o.bal = 10 * std::log10((r + 1e-12) / (l + 1e-12)); o.alike = x / std::sqrt(l * r + 1e-20); }
    { const int h = (int)(.05 * sr); double mx = 0; o.t20 = full / sr; for (int i = 0; i + h < full; i += h / 2) { double e = 0; for (int k = 0; k < h; ++k) e += m[i + k] * m[i + k]; if (e > mx) mx = e; else if (e < .01 * mx) { o.t20 = i / sr; break; } } }
    o.ok = true; return o;
}
static VoiceInput hit(double key, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = .15f + .65f * vel * vel; v.velocity = vel; return v; }
static void apply(Synth& s, const char* e) { int q, k; float v; while (e && std::sscanf(e, " %d=%f%n", &q, &v, &k) == 2) { s.set(q, toNorm(q, v)); e += k; } }
static Take render(int preset, double key, float vel, double held, double total, const char* more = nullptr, int seed = 0) {
    auto ins = std::make_unique<Instrument>(); ins->loadPreset(preset); Synth& s = ins->synth; s.setSampleRate(48000); s.set(SeqOn, 0); ChopSettings none; none.on = 0; s.setChops(none); apply(s, std::getenv("SET")); apply(s, more); const int n = (int)(total * 48000), pre = 4800; Take t; t.L.assign(n, 0); t.R.assign(n, 0); std::vector<float> a(pre), b(pre); s.render(a.data(), b.data(), pre);
    for (int i = 0; i < seed; ++i) { const int id = s.noteOn(hit(key, .01f)); std::fill(a.begin(), a.end(), 0.f); std::fill(b.begin(), b.end(), 0.f); s.render(a.data(), b.data(), 64); s.noteOff(id); } const int id = s.noteOn(hit(key, vel)); const int off = (int)(held * 48000); for (int i = 0; i < n; i += 64) { if (i <= off && off < i + 64) s.noteOff(id); s.render(t.L.data() + i, t.R.data() + i, std::min(64, n - i)); } return t;
}
static double top(const Take& t, int a, int b) { float p = 0; for (int i = std::max(0, a); i < std::min(b, (int)t.L.size()); ++i) p = std::max(p, std::fabs(t.L[i] + t.R[i])); return 20 * std::log10(.5 * p + 1e-9); }
static void noises(int preset, double key, float vel, M& o) { // the same stroke with the Noise knob at rest: what is left is the noise
    char off[40]; std::snprintf(off, sizeof off, "%d=0", (int)Ins5); const Take a = render(preset, key, vel, .8, 1.4), b = render(preset, key, vel, .8, 1.4, off); Take d = a; for (size_t i = 0; i < d.L.size(); ++i) d.L[i] -= b.L[i], d.R[i] -= b.R[i]; const double t = top(a, 0, 9600); o.strike = top(d, 0, 4800) - t; o.release = top(d, (int)(.8 * 48000), (int)(1.1 * 48000)) - t; }
static void head() { std::printf("name\tkey\tvel\tcents\tB\tswimP\tswimL\tswimX\tnoise0\tnoise1\tloud\tcen\tbal\talike\tt20\tstrike\trelease"); for (int i = 1; i <= 5; ++i) std::printf("\tbeat%d", i); for (int i = 1; i <= 10; ++i) std::printf("\tlev%d", i); for (int i = 1; i <= 10; ++i) std::printf("\tfade%d", i); std::printf("\tswimA"); for (int w = 0; w < 2; ++w) for (int i = 0; i < 8; ++i) std::printf("\t%c%d", w ? 'r' : 'q', 62 << i); std::puts("\tboth"); }
static std::string row(const std::string& n, double key, double vel, const M& m) { char b[200]; std::string s; std::snprintf(b, sizeof b, "%s\t%g\t%g\t%.2f\t%.2e\t%.3f\t%.2f\t%.2f\t%.1f\t%.1f\t%.2f\t%.0f\t%.1f\t%.2f\t%.2f\t%.1f\t%.1f", n.c_str(), key, vel, m.cents, m.B, m.swimP, m.swimL, m.swimX, m.noise0, m.noise1, m.loud, m.cen, m.bal, m.alike, m.t20, m.strike, m.release); s = b; for (double v : m.beat) { std::snprintf(b, sizeof b, "\t%.2f", v); s += b; } for (double v : m.lev) { std::snprintf(b, sizeof b, "\t%.1f", v); s += b; } for (double v : m.fade) { std::snprintf(b, sizeof b, "\t%.1f", v); s += b; } std::snprintf(b, sizeof b, "\t%.3f", m.swimA); s += b; for (auto& w : m.nb) for (double v : w) { std::snprintf(b, sizeof b, "\t%.1f", v); s += b; } std::snprintf(b, sizeof b, "\t%.2f", m.both); return s + b; }
// The loudness of a preset over the same few bars: low fifths, chords in the middle soft to loud, and a chord high up (K-weighted, as streaming services weigh it, dB), and its highest peak.
struct Hit { double at, until; int key; float vel; };
static std::pair<double, double> loudness(int preset) {
    static const Hit H[] = {{0, 1.15, 36, .7f}, {0, 1.15, 43, .7f}, {0, 1.15, 60, .7f}, {0, 1.15, 64, .7f}, {0, 1.15, 67, .7f}, {1.2, 2.35, 41, .5f}, {1.2, 2.35, 57, .5f}, {1.2, 2.35, 60, .5f}, {1.2, 2.35, 65, .5f}, {2.4, 3.55, 43, .88f}, {2.4, 3.55, 59, .88f}, {2.4, 3.55, 62, .88f}, {2.4, 3.55, 67, .88f}, {3.6, 4.75, 72, .7f}, {3.6, 4.75, 76, .7f}, {3.6, 4.75, 79, .7f}, {3.6, 4.75, 84, .7f}};
    auto ins = std::make_unique<Instrument>(); ins->loadPreset(preset); Synth& s = ins->synth; s.setSampleRate(48000); s.set(SeqOn, 0); ChopSettings none; none.on = 0; s.setChops(none); apply(s, std::getenv("SET")); const int n = 5 * 48000; std::vector<float> L(n + 64), R(n + 64); std::map<int, int> id;
    for (int i = 0; i < n; i += 64) { for (int k = 0; k < (int)(sizeof H / sizeof *H); ++k) { const int on = (int)(H[k].at * 48000), off = (int)(H[k].until * 48000); if (on >= i && on < i + 64) id[k] = s.noteOn(hit(H[k].key, H[k].vel)); if (off >= i && off < i + 64) s.noteOff(id[k]); } s.render(L.data() + i, R.data() + i, 64); }
    double e = 0, peak = 0; for (auto* c : {&L, &R}) { double x1 = 0, x2 = 0, y1 = 0, y2 = 0, u1 = 0, u2 = 0, v1 = 0, v2 = 0; for (int i = 0; i < n; ++i) { const double x = (*c)[i]; peak = std::max(peak, std::fabs(x)); const double y = 1.53512485958697 * x - 2.69169618940638 * x1 + 1.19839281085285 * x2 + 1.69065929318241 * y1 - .73248077421585 * y2; x2 = x1; x1 = x; y2 = y1; y1 = y; const double z = y - 2 * u1 + u2 + 1.99004745483398 * v1 - .99007225036621 * v2; u2 = u1; u1 = y; v2 = v1; v1 = z; e += z * z; } }
    return {-.691 + 10 * std::log10(e / n + 1e-12), 20 * std::log10(peak + 1e-9)};
}
struct Job { int preset; double key, vel; std::string file, name; double sr; int seed = 0; };
static std::vector<double> list(const char* s) { std::vector<double> v; std::stringstream q(s); std::string x; while (std::getline(q, x, ',')) v.push_back(std::atof(x.c_str())); return v; }
static int find(const char* n) { for (int i = 0; i < kNumPresets; ++i) if (!std::strcmp(kPresets[i].name, n)) return i; std::fprintf(stderr, "no preset %s\n", n); std::exit(1); }
int main(int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : ""; std::vector<Job> J; const bool noise = !std::getenv("NONOISE");
    if (mode == "wav") { const Take t = render(find(argv[2]), std::atof(argv[3]), (float)std::atof(argv[4]), std::atof(argv[5]), std::atof(argv[6])); std::FILE* f = std::fopen(argv[7], "wb"); for (size_t i = 0; i < t.L.size(); ++i) { std::fwrite(&t.L[i], 4, 1, f); std::fwrite(&t.R[i], 4, 1, f); } std::fclose(f); return 0; }
    if (mode == "pedal") { // the sustain pedal pressed at .2 s and let go at 1.7 s, no note; then a normal middle C at 3 s to set it against
        auto ins = std::make_unique<Instrument>(); ins->loadPreset(find(argv[2])); Synth& s = ins->synth; s.setSampleRate(48000); s.set(SeqOn, 0); apply(s, std::getenv("SET")); const int n = 4 * 48000; std::vector<float> L(n + 64), R(n + 64); int id = -1;
        for (int i = 0; i < n; i += 64) { if (i == 9600) s.setPedal(true); if (i == 81600) s.setPedal(false); if (i == 144000) id = s.noteOn(hit(60, .7f)); if (i == 172800) s.noteOff(id); s.render(L.data() + i, R.data() + i, 64); }
        Take t; t.L.assign(L.begin(), L.begin() + n); t.R.assign(R.begin(), R.begin() + n); const double note = top(t, 144000, 168000); std::printf("%-20s pedal down %6.1f dB under a note, up %6.1f dB\n", argv[2], top(t, 9600, 48000) - note, top(t, 81600, 120000) - note);
        if (argc > 3) { std::FILE* f = std::fopen(argv[3], "wb"); for (int i = 0; i < n; ++i) { std::fwrite(&t.L[i], 4, 1, f); std::fwrite(&t.R[i], 4, 1, f); } std::fclose(f); } return 0; }
    if (mode == "loud") { std::vector<int> P; for (int i = 0; i < kNumPresets; ++i) { auto s = std::make_unique<Instrument>(); s->loadPreset(i); if (familyOf((int)std::lround(toReal(InsModel, s->synth.norm[InsModel]))) == FamPiano && (argc < 3 || std::strstr(kPresets[i].name, argv[2]))) P.push_back(i); }
        std::vector<std::pair<double, double>> o(P.size()); std::atomic<int> next{0}; std::vector<std::thread> w; for (int q = 0; q < 4; ++q) w.emplace_back([&] { for (int i; (i = next++) < (int)P.size();) o[i] = loudness(P[i]); }); for (auto& x : w) x.join(); for (size_t i = 0; i < P.size(); ++i) std::printf("%s\t%.2f\t%.2f\n", kPresets[P[i]].name, o[i].first, o[i].second); return 0; }
    if (mode == "keys") { const int p = find(argv[2]); const double from = argc > 4 ? std::atof(argv[4]) : 21, to = argc > 5 ? std::atof(argv[5]) : 108, step = argc > 6 ? std::atof(argv[6]) : 1; for (double v : list(argv[3])) for (double k = from; k <= to; k += step) J.push_back({p, k, v, "", argv[2], 48000}); }
    else if (mode == "strokes") { const int p = find(argv[2]), many = argc > 4 ? std::atoi(argv[4]) : 6; const double from = argc > 5 ? std::atof(argv[5]) : 21, to = argc > 6 ? std::atof(argv[6]) : 108, step = argc > 7 ? std::atof(argv[7]) : 1; for (double v : list(argv[3])) for (double k = from; k <= to; k += step) for (int i = 0; i < many; ++i) J.push_back({p, k, v, "", argv[2], 48000, i}); }
    else if (mode == "presets") { const double v = std::atof(argv[2]); for (int i = 0; i < kNumPresets; ++i) { auto s = std::make_unique<Instrument>(); s->loadPreset(i); const int m = (int)std::lround(toReal(InsModel, s->synth.norm[InsModel])); if (familyOf(m) == FamPiano && (argc < 5 || std::strstr(kPresets[i].name, argv[4]))) for (double k : list(argv[3])) J.push_back({i, k, v, "", kPresets[i].name, 48000}); } }
    else if (mode == "takes") { std::string l; while (std::getline(std::cin, l)) { std::stringstream q(l); Job j{-1, 0, 0, "", "", 48000}; q >> j.file >> j.sr >> j.key >> j.vel; std::getline(q, j.name); while (!j.name.empty() && j.name[0] == ' ') j.name.erase(0, 1); if (!j.file.empty()) J.push_back(j); } }
    else { std::puts("keys, presets, takes or wav: see the top of dev/bench/pianos116.cpp"); return 1; }
    std::vector<std::string> out(J.size()); std::atomic<int> next{0}; std::vector<std::thread> w; for (int q = 0; q < 4; ++q) w.emplace_back([&] { for (int i; (i = next++) < (int)J.size();) { const Job& j = J[i]; Take t; if (j.preset >= 0) t = render(j.preset, j.key, (float)j.vel, 3.4, 3.4, nullptr, j.seed); else { std::FILE* f = std::fopen(j.file.c_str(), "rb"); if (!f) continue; float s[2]; while (std::fread(s, 4, 2, f) == 2) { t.L.push_back(s[0]); t.R.push_back(s[1]); } std::fclose(f); t.sr = j.sr; } M m = measure(std::move(t), j.key); if (j.preset >= 0 && noise) noises(j.preset, j.key, (float)j.vel, m); if (m.ok) out[i] = row(j.name, j.key, j.vel, m); } });
    for (auto& x : w) x.join(); head(); for (auto& s : out) if (!s.empty()) std::puts(s.c_str());
}
