// Plays every preset the way it is used and measures what makes a sound hard to mix. One CSV line per preset.
#include <cstdio>
#include <memory>
#include <algorithm>
#include <complex>
#include <string>
#include <vector>
#include "engine/Instrument.h"
using namespace engine; using Buf = std::vector<float>; using Cx = std::complex<double>;
constexpr int SR = 48000;
struct St { Buf L, R; size_t off = 0; };
static VoiceInput note(float key, float gain, float vel) { VoiceInput v; v.pitchCents = key * 100; v.gainL = v.gainR = gain; v.velocity = vel; return v; }
static St play(int p, std::vector<int> keys, float gain, float vel, double hold, double tail, int repeats = 1, double gap = 0) {
    auto i = std::make_unique<Instrument>(); auto& s = i->synth; s.setSampleRate(SR); s.setTempo(124); i->loadPreset(p); s.setMulticore(false);
    const size_t h = (size_t)(hold * SR), t = (size_t)(tail * SR), g = (size_t)(gap * SR); St o; o.off = h; o.L.reserve(repeats * (h + g) + t); Buf l(512), r(512);
    auto run = [&](size_t n) { while (n) { const int m = (int)std::min<size_t>(n, 256); s.render(l.data(), r.data(), m); o.L.insert(o.L.end(), l.begin(), l.begin() + m); o.R.insert(o.R.end(), r.begin(), r.begin() + m); n -= m; } };
    for (int k = 0; k < repeats; ++k) { std::vector<int> v; for (int q : keys) v.push_back(s.noteOn(note((float)q, gain, vel))); run(h); for (int q : v) if (q >= 0) s.noteOff(q); run(g); }
    run(t); return o;
}
static std::vector<double> kw(const St& a) { // K-weighted power per sample, both sides
    std::vector<double> w(a.L.size()); for (auto* b : {&a.L, &a.R}) { double h = 0, sl = 0; for (size_t k = 0; k < w.size(); ++k) { const double x = (*b)[k]; h += (x - h) * .0049; const double y = x - h; sl += (y - sl) * .18; const double z = y + .6 * (y - sl); w[k] += z * z * .5; } } return w; }
static double db(double p) { return 10 * std::log10(p + 1e-12); }
static double mean(const std::vector<double>& w, size_t a, size_t b) { b = std::min(b, w.size()); double s = 0; for (size_t i = a; i < b; ++i) s += w[i]; return s / std::max<size_t>(1, b - a); }
static double momentary(const std::vector<double>& w, size_t win, size_t from = 0, size_t to = ~0ull) { to = std::min(to, w.size()); double e = 0, best = 0; for (size_t i = from; i < to; ++i) { e += w[i]; if (i >= from + win) e -= w[i - win]; best = std::max(best, e); } return best / win; }
// power spectrum, averaged over frames; for L+R powers
static std::vector<double> spectrum(const St& a, size_t from, size_t to, int N = 8192) {
    std::vector<double> o(N / 2); std::vector<Cx> f(N); int c = 0; for (size_t t = from; t + N <= to && t + N <= a.L.size(); t += N / 2) { for (int i = 0; i < N; ++i) { const double w = .5 - .5 * std::cos(6.283185307 * i / N); f[i] = Cx(a.L[t + i] * w, a.R[t + i] * w); } fft(f, false);
        for (int k = 1; k < N / 2; ++k) o[k] += .5 * (std::norm(f[k]) + std::norm(f[N - k])); ++c; }
    const double norm = 1. / std::max(1, c) / (N * .375 * N / 2) ; for (double& x : o) x *= norm; return o; } // sums to mean power (L2+R2)/2
static double band(const std::vector<double>& s, double lo, double hi) { const double b = SR / 2. / s.size(); double e = 0; for (size_t k = std::max<size_t>(1, (size_t)(lo / b)); k < s.size() && k * b < hi; ++k) e += s[k]; return e; }
static std::vector<double> hp(const Buf& L, const Buf& R, double hz) { std::vector<double> o(L.size()); const double a = 1 - std::exp(-6.2832 * hz / SR); for (auto* b : {&L, &R}) { double z[4] = {}; for (size_t i = 0; i < L.size(); ++i) { double x = (*b)[i]; for (double& q : z) { q += (x - q) * a; x -= q; } o[i] += x * x; } } return o; }
int main(int argc, char** argv) {
    printf("name,cat,seq,loud1,loudC,peak1,peakC,overC,sharp,harsh,fizz,low,mud,reso,resoHz,onclick,offclick,attack,tail40,wet,side,lowside,mono,hits,keys,vel,tune,flutter,rough,crest,dc\n");
    const int only = argc == 2 ? atoi(argv[1]) : -1, lane = argc == 3 ? atoi(argv[1]) : 0, lanes = argc == 3 ? atoi(argv[2]) : 1;
    for (int p = 1; p < kNumPresets; ++p) { if ((only >= 0 && p != only) || p % lanes != lane) continue;
        const Preset& q = kPresets[p]; const int cat = q.category; const bool bass = cat == 0, lead = cat == 2, seq = q.sequence; const int home = bass ? 36 : lead ? 67 : 60; const double hold = seq ? 4 : 2;
        const St a = play(p, {home}, .7f, .78f, hold, 2.5); const auto wa = kw(a); const size_t H = a.off;
        const St c = bass ? play(p, {home, home + 12}, .7f, .9f, hold, .5) : lead ? play(p, {home, home + 7}, .7f, .9f, hold, .5) : play(p, {home - 12, home, home + 3, home + 7, home + 10}, .6f, .85f, hold, .5); const auto wc = kw(c);
        float pk1 = 0, pkC = 0; size_t over = 0; for (size_t i = 0; i < a.L.size(); ++i) pk1 = std::max({pk1, std::fabs(a.L[i]), std::fabs(a.R[i])}); for (size_t i = 0; i < c.L.size(); ++i) { const float m = std::max(std::fabs(c.L[i]), std::fabs(c.R[i])); pkC = std::max(pkC, m); over += m > 1; }
        const double loud1 = db(momentary(wa, SR * 4 / 10)), loudC = db(momentary(wc, SR * 4 / 10));
        // spectrum while held
        const auto s = spectrum(a, 1024, H), sc = spectrum(c, 1024, c.off); const double tot = band(s, 20, 20000), totC = band(sc, 20, 20000);
        // sharpness after DIN 45692 from third-octave levels, for the sound at 70 dB
        double N = 0, S = 0; { const double cal = 70 - loudC; for (double z = .5; z < 24; z += .5) { const double f1 = 600 * std::sinh((z - .5) / 6), f2 = 600 * std::sinh((z + .5) / 6), L = db(band(sc, f1, f2)) + cal; const double hear = 3.64 * std::pow((f1 + f2) / 2000, -.8) - 6.5 * std::exp(-.6 * std::pow((f1 + f2) / 2000 - 3.3, 2)) + 1e-3 * std::pow((f1 + f2) / 2000, 4); const double n = std::pow(10, .025 * hear) * (std::pow(1 + .25 * std::pow(10, (L - hear) / 10), .25) - 1); if (n > 0 && L > hear) { N += n * .5; S += n * .5 * z * (z < 15.8 ? 1 : .15 * std::exp(.42 * (z - 15.8)) + .85); } } }
        const double sharp = N > 0 ? .11 * S / N * 1.0 : 0;
        const double harsh = db(band(sc, 2200, 5600)) - db(band(sc, 200, 1600)), fizz = db(band(sc, 8000, 18000)) - db(totC), low = db(band(sc, 20, bass ? 32 : 90)) - db(totC), mud = db(band(sc, 180, 420)) - db(totC);
        // resonance: how far one harmonic sticks out of its neighbours, worst frame
        const double f0 = 440 * std::exp2((home - 69) / 12.); double reso = 0, rhz = 0; { const int F = 8192; for (size_t t = 1024; t + F < H; t += F * 2) { const auto u = spectrum(a, t, t + F + 1, F); const double all = db(band(u, 20, 20000)); if (all < db(tot) - 20) continue; std::vector<double> A; for (int k = 1; k * f0 < 12000; ++k) A.push_back(db(band(u, k * f0 * .972, k * f0 * 1.028)));
                for (int k = 0; k < (int)A.size(); ++k) { const double hz = (k + 1) * f0; if (hz < 900 || A[k] < all - 22) continue; std::vector<double> m; for (int j = std::max(0, k - 5); j <= std::min((int)A.size() - 1, k + 5); ++j) if (std::abs(j - k) > 1) m.push_back(A[j]); if (m.size() < 4) continue; std::nth_element(m.begin(), m.begin() + m.size() / 2, m.end()); const double d = A[k] - m[m.size() / 2]; if (d > reso) { reso = d; rhz = hz; } } } }
        // clicks: the top end in the first milliseconds against what follows
        const auto h = hp(a.L, a.R, 6000); auto ms = [&](double t0, double t1) { double best = 0; for (double t = t0; t < t1; t += .5) { const size_t i = (size_t)(t * SR / 1000); best = std::max(best, mean(h, i, i + SR / 1000)); } return best; };
        const double onc = db(ms(0, 4)) - db(ms(12, 80)), hm = H * 1000. / SR, offc = seq ? 0 : db(ms(hm, hm + 12)) - std::max(db(ms(hm - 40, hm - 2)), db(mean(wa, H - 4800, H)) - 45);
        // attack, tail, wet
        std::vector<double> e5; for (size_t i = 0; i + 240 < wa.size(); i += 240) e5.push_back(db(mean(wa, i, i + 240))); const double top = *std::max_element(e5.begin(), e5.end()); double att = 0; for (size_t i = 0; i < e5.size(); ++i) if (e5[i] > top - 4) { att = i * 5; break; }
        const double before = db(mean(wa, H - 4800, H)); double tail = 0; for (size_t i = H / 240; i < e5.size(); ++i) if (e5[i] > std::max(top, before) - 40) tail = (i - H / 240.) * 5; const double wet = db(mean(wa, H + SR * 3 / 10, H + SR * 6 / 10)) - loud1;
        // stereo
        double m2 = 0, s2 = 0, lm = 0, ls = 0, zl = 0, zr = 0; for (size_t i = 0; i < c.L.size(); ++i) { const double m = .5 * (c.L[i] + c.R[i]), d = .5 * (c.L[i] - c.R[i]); m2 += m * m; s2 += d * d; zl += (m - zl) * .0163; zr += (d - zr) * .0163; lm += zl * zl; ls += zr * zr; }
        const double side = db(s2 / c.L.size()) - db(m2 / c.L.size()), lows = db(ls / c.L.size()) - db(lm / c.L.size()), mono = db(m2) - db(m2 + s2);
        // evenness: eight equal hits, five keys, three velocities
        double hits = 0, keys = 0, vel = 0; if (!seq) { std::vector<double> x; for (int k = 0; k < 1; ++k) { const St r = play(p, {home}, .7f, .78f, .25, .1, 8, .25); const auto w = kw(r); for (int j = 0; j < 8; ++j) x.push_back(db(momentary(w, 2400, (size_t)(j * .5 * SR), (size_t)((j * .5 + .25) * SR)))); } hits = *std::max_element(x.begin(), x.end()) - *std::min_element(x.begin(), x.end()); }
        { std::vector<double> x; for (int k : {-12, -5, 0, 7, 12}) { const St r = play(p, {home + k}, .7f, .78f, seq ? 1 : .6, .01); x.push_back(db(momentary(kw(r), 9600))); } keys = *std::max_element(x.begin(), x.end()) - *std::min_element(x.begin(), x.end()); }
        { const St r = play(p, {home}, .7f, .4f, seq ? 1 : .6, .01), u = play(p, {home}, .7f, 1.f, seq ? 1 : .6, .01); vel = db(momentary(kw(u), 9600)) - db(momentary(kw(r), 9600)); }
        // tuning: centre of the energy near the fundamental (or the second harmonic when that is stronger)
        double tune = 0; { const int F = 32768; const auto u = spectrum(a, 4800, std::min(H, (size_t)(4800 + F * 2)), F); const double b = SR / 2. / u.size(); double best = -200; for (int k : {1, 2, 4}) { const double f = f0 * k; double e = 0, w = 0; for (size_t i = (size_t)(f * .965 / b); i * b < f * 1.035; ++i) { e += u[i]; w += u[i] * i * b; } if (db(e) > best + 3) { best = db(e); tune = 1200 * std::log2(w / e / f); } } }
        // flutter: slow loudness wobble while held, after the attack; rough: modulation at 20 to 150 Hz
        double flut = 0, rough = 0; if (!seq && H > 0) { const size_t f = (size_t)(std::min(att + 300, 1000.) * SR / 1000); std::vector<double> x; for (size_t i = f; i + 2400 < H; i += 1200) x.push_back(db(mean(wa, i, i + 2400))); if (x.size() > 6) { // remove the slope
                double sx = 0, sy = 0, sxx = 0, sxy = 0; const int n = (int)x.size(); for (int i = 0; i < n; ++i) { sx += i; sy += x[i]; sxx += (double)i * i; sxy += i * x[i]; } const double sl = (n * sxy - sx * sy) / (n * sxx - sx * sx), ic = (sy - sl * sx) / n; double v = 0; for (int i = 0; i < n; ++i) { const double d = x[i] - ic - sl * i; v += d * d; } flut = std::sqrt(v / n); }
            double bsum = 0, rsum = 0; for (double fc : {500., 900., 1500., 2400., 3600., 5200.}) { const double g = std::tan(3.14159 * fc / SR), k = .35, a1 = 1 / (1 + g * (g + k)); double z1 = 0, z2 = 0, env = 0, dc = 0, ac = 0, slow = 0, f20 = 0; size_t cnt = 0; const double al = 1 - std::exp(-6.2832 * 150 / SR), ah = 1 - std::exp(-6.2832 * 20 / SR);
                for (size_t i = 0; i < H; ++i) { const double v3 = a.L[i] - z2, v1 = a1 * (z1 + g * v3), v2 = z2 + g * v1; z1 = 2 * v1 - z1; z2 = 2 * v2 - z2; env += (std::fabs(k * v1) - env) * al; slow += (env - slow) * ah; if (i > f) { f20 = env - slow; ac += f20 * f20; dc += slow * slow; ++cnt; } } const double w = std::pow(dc / std::max<size_t>(1, cnt), .25); bsum += w; rsum += w * std::sqrt(ac / std::max(dc, 1e-15)); } rough = rsum / std::max(bsum, 1e-9); }
        double dc = 0; for (size_t i = 0; i < H; ++i) dc += a.L[i]; dc = std::fabs(dc / H);
        printf("%s,%d,%d,%.1f,%.1f,%.2f,%.2f,%.2f,%.2f,%.1f,%.1f,%.1f,%.1f,%.1f,%.0f,%.1f,%.1f,%.0f,%.0f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.0f,%.2f,%.3f,%.1f,%.4f\n", q.name, cat, (int)seq, loud1, loudC, pk1, pkC, 100. * over / c.L.size(), sharp, harsh, fizz, low, mud, reso, rhz, onc, offc, att, tail, wet, side, lows, mono, hits, keys, vel, tune, flut, rough, 20 * std::log10(pkC + 1e-9) - loudC, dc);
        fflush(stdout);
    }
}
