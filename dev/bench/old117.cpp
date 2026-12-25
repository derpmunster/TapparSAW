// Projects made with an older version, played by that version and by this one, compared sample by sample. Both engines are in this one program: the older one's namespace is renamed.
//   bash dev/old.sh v1.15.0        (built and run by it; the tag's engine is taken from git)
// Every preset: the older version loads it and saves a project, both open that project and play the same thing: a note, three short ones, a chord, a bend, the mod wheel, the pedal, then
// a second project with a phrase of the Sequencer tab, its key a little before a beat of the song (SONG=1) or with the song standing still. Prints what is not the same to the sample, by how much in
// level and how loud the difference is against the sound.
//   [SONG=1] old117 <lane> <lanes> [names...]
//   WILD=<seed> old117 …        instead: a careless player for 2 seconds. Keys that overlap or come together, bend, wheel, pedal, volume, pan and pitch of single notes, knobs and lists turned
//                               by the song, blocks of any length. Prints where the two first differ. KINDS=<sum of 1 notes, 2 bend, 4 wheel, 8 pedal, 16 a note's own volume, pan and pitch, 32 knobs, 64 the
//                               song's place, 128 blocks of any length (else 256), 256 keys let go, 512 another instrument picked by the song> leaves the others out, to find a cause. Against a version from
//                               before 1.16 take 511: guitars, basses and acoustic pianos were changed on purpose, and the song may pick one.
//   LIST=1 old117 …             instead: the presets as each version has them in its own list. The owner's approved sounds have to stay what they are: every name is loaded in both, and after a first
//                               note they play a held one, six short ones and a chord. Prints who differs by more than .3 dB in level or tone (thirds of an octave, the loud ones count most, the
//                               level taken off), and whether the preset has new settings. The same settings and another tone: something in the engine has changed it.
#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <string>
#include <vector>
#ifdef OLD
#define engine before
#include OLD
#undef engine
#include "engine/Instrument.h"
#else // read without dev/old.sh (dev/toolcheck.sh does): this version against itself
#include "engine/Instrument.h"
namespace before = engine;
#endif

struct Heard { std::vector<float> L, R; };
template <class S> static auto pedal(S& s, bool on, int) -> decltype(s.setPedal(on)) { return s.setPedal(on); }   // since 1.11
template <class S> static void pedal(S&, bool, long) {}
template <class I, class V> static Heard play(I& ins, float base, I* with, bool song) {
    auto& s = ins.synth; Heard h; auto run = [&](int n) { const size_t at = h.L.size(); h.L.resize(at + n); h.R.resize(at + n); for (int i = 0; i < n; i += 256) s.render(&h.L[at + i], &h.R[at + i], std::min(256, n - i)); };
    auto on = [&](float st, float vel) { V v; v.pitchCents = st * 100; v.velocity = vel; v.gainL = v.gainR = .15f + .65f * vel * vel; return s.noteOn(v); };
    s.setTempo(126); s.setTransport(song, 0);
    int a = on(base, .8f); run(14000); s.setBend(.5f); run(3000); s.setBend(0); s.setWheel(.7f); run(3000); s.setWheel(0); s.noteOff(a); run(5000);
    for (int j = 0; j < 3; ++j) { a = on(base + 3 * j, .45f + .25f * j); run(3500 + 170 * j); s.noteOff(a); if (j & 1) run(900); }
    pedal(s, true, 0); int v[4]; for (int j = 0; j < 4; ++j) v[j] = on(48.f + 4 * j, .5f + .1f * j); run(16000); for (int j = 0; j < 4; ++j) { s.noteOff(v[j]); run(700); } run(3000); pedal(s, false, 0); run(9000);
    { auto& t = with->synth; t.setTempo(126); t.setTransport(song, 0); V v; v.pitchCents = base == 36 ? 4000 : 5700; v.velocity = .8f; v.gainL = v.gainR = .15f + .65f * .64f; auto more = [&](int n) { const size_t at = h.L.size(); h.L.resize(at + n); h.R.resize(at + n); for (int i = 0; i < n; i += 256) t.render(&h.L[at + i], &h.R[at + i], std::min(256, n - i)); };
      if (song) more(22000); a = t.noteOn(v); more(song ? 38000 : 60000); t.noteOff(a); more(6000); }
    return h;
}
template <class S> static auto spare(S& s, int) -> decltype(s.quietest()) { return s.quietest(); }   // all voices taken: which one goes, as the plugins ask (since 1.17)
template <class S> static int spare(S& s, long) { return s.oldest(); }
template <class I, class V, class K> static Heard wild(I& ins, unsigned seed, float base, K turn) {
    auto& s = ins.synth; Heard h; std::mt19937 r(seed); auto pick = [&](int n) { return (int)(r() % n); }; auto one = [&] { return (float)(r() % 1001) / 1000; };
    struct Key { int slot; float st; V in; }; std::vector<Key> held; bool down = false; double beat = 0; const int kinds = std::getenv("KINDS") ? atoi(std::getenv("KINDS")) : 1023; const bool knobs = pick(3) == 0; const int most = pick(4) ? 1024 : 4096;
    s.setTempo(126); s.setTransport(false, 0);
    while (h.L.size() < 2 * 48000) {
        for (int e = pick(4); e > 0; --e) switch (pick(14)) {
            case 0: case 1: case 2: case 3: { if (held.size() > 8 || !(kinds & 1)) break; const float st = base + pick(25) - 6, vel = .05f + .95f * one(); V v; v.pitchCents = st * 100; v.velocity = vel; v.gainL = v.gainR = .15f + .65f * vel * vel; int slot = s.noteOn(v); if (slot < 0) { const int o = spare(s, 0); for (size_t k = 0; k < held.size(); ++k) if (held[k].slot == o) held.erase(held.begin() + k--); s.kill(o); slot = s.noteOn(v); } if (slot < 0) break; for (size_t k = 0; k < held.size(); ++k) if (held[k].slot == slot) held.erase(held.begin() + k--); held.push_back({slot, st, v}); break; }
            case 4: case 5: case 6: case 7: if (!held.empty() && (kinds & 256)) { const int k = pick((int)held.size()); s.noteOff(held[k].slot); held.erase(held.begin() + k); } break;
            case 8: { const float x = pick(2) ? 2 * one() - 1 : 0; if (kinds & 2) s.setBend(x); break; }
            case 9: { const float x = pick(2) ? one() : 0; if (kinds & 4) s.setWheel(x); break; }
            case 10: if (kinds & 8) pedal(s, down = !down, 0); break;
            case 11: case 12: if (!held.empty()) { Key& k = held[pick((int)held.size())]; k.in.pitchCents = k.st * 100 + (pick(2) ? 0.f : 400 * one() - 200); k.in.gainL = one(); k.in.gainR = one(); k.in.modX = pick(3) ? 0 : 2 * one() - 1; if (kinds & 16) s.setInput(k.slot, k.in); else k.in.modX = 0; } break;
            default: if (knobs) { const int p = pick(1 << 20); const float x = one(); if (kinds & 32) turn(s, p, x, kinds & 512); } else if (!pick(4)) { const bool goes = pick(3) != 0; beat = pick(64) * .25; if (kinds & 64) s.setTransport(goes, beat); } }
        int n = 1 + pick(pick(3) ? most : 64); if (!(kinds & 128)) n = 256; n = std::min<int>(n, 2 * 48000 - (int)h.L.size()); const size_t at = h.L.size(); h.L.resize(at + n); h.R.resize(at + n); s.render(&h.L[at], &h.R[at], n);
    }
    for (auto& k : held) s.noteOff(k.slot); pedal(s, false, 0); s.setBend(0); s.setWheel(0); const size_t at = h.L.size(); h.L.resize(at + 12288); h.R.resize(at + 12288); for (int i = 0; i < 12288; i += 512) s.render(&h.L[at + i], &h.R[at + i], 512); // and lets go
    return h;
}
template <class I, class V> static Heard listed(I& ins, bool bass, size_t (&cut)[4]) {
    auto& s = ins.synth; Heard h; const float base = bass ? 36.f : 60.f; auto run = [&](int n) { const size_t at = h.L.size(); h.L.resize(at + n); h.R.resize(at + n); for (int i = 0; i < n; i += 256) s.render(&h.L[at + i], &h.R[at + i], std::min(256, n - i)); };
    auto on = [&](float st, float vel) { V v; v.pitchCents = st * 100; v.velocity = vel; v.gainL = v.gainR = .15f + .65f * vel * vel; return s.noteOn(v); };
    s.setTempo(126); s.setTransport(false, 0); int a = on(base + 2, .8f); run(4800); s.noteOff(a); run(28800); cut[0] = h.L.size(); // the first note after a change of preset had no effects yet until 1.16
    a = on(base, .8f); run(48000); s.noteOff(a); run(14400); cut[1] = h.L.size();
    for (int j = 0; j < 6; ++j) { a = on(base + (j % 3) * 5 - (j == 4 ? 12 : 0), .4f + .1f * j); run(6000); s.noteOff(a); run(3000); } run(9600); cut[2] = h.L.size();
    if (!bass) { int v[4]; static const float chord[4] = {48, 55, 60, 64}; for (int j = 0; j < 4; ++j) v[j] = on(chord[j], .8f); run(48000); for (int j = 0; j < 4; ++j) s.noteOff(v[j]); run(14400); } cut[3] = h.L.size();
    return h;
}
static std::vector<double> thirds(const Heard& h, size_t from, size_t to) { // energy from 40 Hz to 20 kHz, both sides
    using Cx = std::complex<double>; std::vector<double> e(27, 1e-12); const size_t N = 4096;
    for (size_t t = from; t + N <= to; t += N / 2) { std::vector<Cx> a(N); for (size_t i = 0; i < N; ++i) { const double w = .5 - .5 * std::cos(6.283185307179586 * i / N); a[i] = {h.L[t + i] * w, h.R[t + i] * w}; } engine::fft(a, false);
        for (size_t k = 2; k < N / 2; ++k) if (const int b = (int)std::floor(3 * std::log2(k * 48000. / N / 40)); b >= 0 && b < 27) e[b] += std::norm(a[k]) + std::norm(a[N - k]); }
    return e;
}
int main(int argc, char** argv) {
    const int lane = argc > 1 ? atoi(argv[1]) : 0, lanes = argc > 2 ? atoi(argv[2]) : 1; std::vector<std::string> only(argv + std::min(argc, 3), argv + argc); int same = 0, other = 0, silent = 0;
    for (int p = 0; p < before::kNumPresets; ++p) {
        const auto& q = before::kPresets[p]; if (!only.empty() ? std::find(only.begin(), only.end(), q.name) == only.end() : p % lanes != lane) continue;
        if (std::getenv("LIST")) {
            int k = -1; for (int i = 0; i < engine::kNumPresets; ++i) if (!std::strcmp(engine::kPresets[i].name, q.name)) k = i; if (k < 0) { ++other; std::printf("%-26s is gone\n", q.name); continue; }
            auto was = std::make_unique<before::Instrument>(); auto now = std::make_unique<engine::Instrument>(); was->synth.setSampleRate(48000); now->synth.setSampleRate(48000); was->synth.setMulticore(false); now->synth.setMulticore(false); was->loadPreset(p); now->loadPreset(k);
            size_t cut[4]; const Heard a = listed<before::Instrument, before::VoiceInput>(*was, !q.category, cut), b = listed<engine::Instrument, engine::VoiceInput>(*now, !q.category, cut); double loud[2] = {1e-12, 1e-12}, tone = 0; int part = 0;
            for (size_t i = cut[0]; i < cut[3]; ++i) { loud[0] += (double)a.L[i] * a.L[i] + (double)a.R[i] * a.R[i]; loud[1] += (double)b.L[i] * b.L[i] + (double)b.R[i] * b.R[i]; } const double level = 10 * std::log10(loud[1] / loud[0]);
            for (int c = 0; c < 3; ++c) if (cut[c + 1] > cut[c]) { const auto x = thirds(a, cut[c], cut[c + 1]), y = thirds(b, cut[c], cut[c + 1]); const double top = *std::max_element(x.begin(), x.end()); double sum = 0, all = 1e-9;
                for (int i = 0; i < 27; ++i) { const double w = std::sqrt(std::max(x[i], y[i]) / top); if (w > .01) { sum += w * std::pow(10 * std::log10(y[i] / x[i]) - level, 2); all += w; } } if (std::sqrt(sum / all) > tone) tone = std::sqrt(sum / all), part = c; }
            const auto& r = engine::kPresets[k]; bool changed = q.set.size() != r.set.size() || q.trimDb != r.trimDb || std::strcmp(q.pattern, r.pattern) || q.wave != r.wave || q.morph != r.morph; for (auto x = q.set.begin(), z = q.set.end(); !changed && x != z; ++x) { const auto y = r.set.begin() + (x - q.set.begin()); changed = x->first != y->first || x->second != y->second; }
            if (tone < .3 && std::fabs(level) < .3) { ++same; continue; }
            static const char* const where[] = {"held note", "short notes", "chord"}; ++other; std::printf("%s  %-26s level %+5.1f dB, tone %4.1f dB (%s)\n", changed ? "new settings " : "SAME SETTINGS", q.name, level, tone, where[part]); continue;
        }
        float model = 0;
#ifndef NO_INSTRUMENTS                                                                                              // before 1.11
        for (auto& x : q.set) if (x.first == before::InsModel) model = (float)x.second;
#endif
        std::vector<uint8_t> d, d2; const int phrase = p * 7 % (int)std::size(before::kChops);
        { auto i = std::make_unique<before::Instrument>(); i->synth.setSampleRate(48000); i->loadPreset(p); d = i->save(); auto c = i->synth.chops(); c.on = 1; c.chop = phrase; c.key = -1; i->synth.setChops(c); d2 = i->save(); }
        auto was = std::make_unique<before::Instrument>(), was2 = std::make_unique<before::Instrument>(); auto now = std::make_unique<engine::Instrument>(), now2 = std::make_unique<engine::Instrument>(); bool ok = true;
        for (auto* x : {was.get(), was2.get()}) { x->synth.setSampleRate(48000); x->synth.setMulticore(false); ok &= x->load(x == was.get() ? d.data() : d2.data(), x == was.get() ? d.size() : d2.size()); }
        for (auto* x : {now.get(), now2.get()}) { x->synth.setSampleRate(48000); x->synth.setMulticore(false); ok &= x->load(x == now.get() ? d.data() : d2.data(), x == now.get() ? d.size() : d2.size()); }
        if (!ok) { std::printf("NO LOAD  %s\n", q.name); ++other; continue; }
        const float base = q.category ? 60.f : 36.f; static const bool song = std::getenv("SONG") != nullptr;
        if (const char* w = std::getenv("WILD")) {
            const unsigned seed = (unsigned)atoi(w) * 7919u + (unsigned)p; int turned = -1; auto value = [](int p, float x) { return before::toReal(p, x); };
#ifndef NO_INSTRUMENTS
            auto instrument = [](int p) { return p == before::InsModel; };
#else
            auto instrument = [](int) { return false; };
#endif
            const Heard a = wild<before::Instrument, before::VoiceInput>(*was, seed, base, [&](auto& s, int k, float x, bool any) { const int q = k % before::NumParams; if (any || !instrument(q)) s.set(q, before::toNorm(q, value(q, x))); });
            const Heard b = wild<engine::Instrument, engine::VoiceInput>(*now, seed, base, [&](auto& s, int k, float x, bool any) { const int q = k % before::NumParams; if (any || !instrument(q)) turned = q, s.set(q, engine::toNorm(q, value(q, x))); });
            size_t first = 0; while (first < a.L.size() && a.L[first] == b.L[first] && a.R[first] == b.R[first]) ++first; if (first == a.L.size()) { ++same; double e = 0; for (float x : a.L) e += x * x; silent += e < 1e-9; continue; }
            double top = 0, far = 0; for (size_t i = 0; i < a.L.size(); ++i) { top = std::max<double>(top, std::fabs(a.L[i])); far = std::max<double>(far, std::fabs(a.L[i] - b.L[i])); }
            ++other; std::printf("%-26s model %2.0f  voices %d  first at %6zu of %zu, %6.1f dB apart at most%s\n", q.name, model, (int)before::toReal(before::VMode, was->synth.get(before::VMode)), first, a.L.size(), 20 * std::log10((far + 1e-12) / (top + 1e-12)), turned >= 0 ? ", knobs turned" : ""); continue;
        }
        const Heard a = play<before::Instrument, before::VoiceInput>(*was, base, was2.get(), song), b = play<engine::Instrument, engine::VoiceInput>(*now, base, now2.get(), song);
        // the parts: note with bend and wheel, short notes, chord with pedal, phrase
        size_t first = a.L.size(); double e[4][3] = {}; const size_t cut[5] = {0, 25000, 25000 + 3500 * 3 + 170 * 3 + 900, 0, a.L.size()}; const size_t c3 = a.L.size() - 66000;
        for (size_t i = 0; i < a.L.size(); ++i) { const int k = i < cut[1] ? 0 : i < cut[2] ? 1 : i < c3 ? 2 : 3; if (first == a.L.size() && (a.L[i] != b.L[i] || a.R[i] != b.R[i])) first = i; e[k][0] += (double)a.L[i] * a.L[i] + (double)a.R[i] * a.R[i]; e[k][1] += (double)b.L[i] * b.L[i] + (double)b.R[i] * b.R[i]; e[k][2] += std::pow((double)a.L[i] - b.L[i], 2) + std::pow((double)a.R[i] - b.R[i], 2); }
        if (first == a.L.size()) { ++same; if (e[0][0] + e[2][0] < 1e-9) ++silent; continue; }
        ++other; std::printf("%-26s model %2.0f  first at %6zu ", q.name, model, first); for (auto& k : e) std::printf(k[2] == 0 ? "       same      " : " %+5.1f (%6.1f dB) ", 10 * std::log10((k[1] + 1e-12) / (k[0] + 1e-12)), 10 * std::log10((k[2] + 1e-12) / (k[0] + 1e-12))); std::printf(" phrase %d\n", phrase);
    }
    if (std::getenv("LIST")) { std::printf("== %d as they were, %d not\n", same, other); return 0; }
    std::printf("== %d the same to the sample (%d of them silent), %d not\n", same, silent, other); return 0;
}
