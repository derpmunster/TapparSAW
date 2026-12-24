// Projects made with an older version, played by that version and by this one, compared sample by sample. Both engines are in this one program: the older one's namespace is renamed.
//   bash dev/old.sh v1.15.0        (built and run by it; the tag's engine is taken from git)
// Every preset: the older version loads it and saves a project, both open that project and play the same thing: a note, three short ones, a chord, a bend, the mod wheel, the pedal, then
// a second project with a phrase of the Sequencer tab, its key a little before a beat of the song (SONG=1) or with the song standing still. Prints what is not the same to the sample, by how much in
// level and how loud the difference is against the sound.
//   [SONG=1] old117 <lane> <lanes> [names...]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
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
int main(int argc, char** argv) {
    const int lane = argc > 1 ? atoi(argv[1]) : 0, lanes = argc > 2 ? atoi(argv[2]) : 1; std::vector<std::string> only(argv + std::min(argc, 3), argv + argc); int same = 0, other = 0, silent = 0;
    for (int p = 0; p < before::kNumPresets; ++p) {
        const auto& q = before::kPresets[p]; if (!only.empty() ? std::find(only.begin(), only.end(), q.name) == only.end() : p % lanes != lane) continue;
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
        const Heard a = play<before::Instrument, before::VoiceInput>(*was, base, was2.get(), song), b = play<engine::Instrument, engine::VoiceInput>(*now, base, now2.get(), song);
        // the parts: note with bend and wheel, short notes, chord with pedal, phrase
        size_t first = a.L.size(); double e[4][3] = {}; const size_t cut[5] = {0, 25000, 25000 + 3500 * 3 + 170 * 3 + 900, 0, a.L.size()}; const size_t c3 = a.L.size() - 66000;
        for (size_t i = 0; i < a.L.size(); ++i) { const int k = i < cut[1] ? 0 : i < cut[2] ? 1 : i < c3 ? 2 : 3; if (first == a.L.size() && (a.L[i] != b.L[i] || a.R[i] != b.R[i])) first = i; e[k][0] += (double)a.L[i] * a.L[i] + (double)a.R[i] * a.R[i]; e[k][1] += (double)b.L[i] * b.L[i] + (double)b.R[i] * b.R[i]; e[k][2] += std::pow((double)a.L[i] - b.L[i], 2) + std::pow((double)a.R[i] - b.R[i], 2); }
        if (first == a.L.size()) { ++same; if (e[0][0] + e[2][0] < 1e-9) ++silent; continue; }
        ++other; std::printf("%-26s model %2.0f  first at %6zu ", q.name, model, first); for (auto& k : e) std::printf(k[2] == 0 ? "       same      " : " %+5.1f (%6.1f dB) ", 10 * std::log10((k[1] + 1e-12) / (k[0] + 1e-12)), 10 * std::log10((k[2] + 1e-12) / (k[0] + 1e-12))); std::printf(" phrase %d\n", phrase);
    }
    std::printf("== %d the same to the sample (%d of them silent), %d not\n", same, silent, other); return 0;
}
