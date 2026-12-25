// The standalone app's player, without Windows: MIDI in, sound out. Exit code = number of failed checks.
#include <atomic>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <new>
#include <thread>
#include <vector>
#include "../app/Player.h"
using namespace engine;

// What the controller code asks of the operating system: nothing is connected and nothing is remembered
namespace platform {
int setting(const char*, int otherwise) { return otherwise; }
void remember(const char*, int) {}
std::vector<std::string> midiInputs() { return {}; }
std::vector<std::string> flMidiInputs() { return {}; }
}

// While a thread makes sound it may not ask the system for memory: on a busy PC the answer can take too long, and that crackles. Requests are counted here
static thread_local bool sounding = false; static std::atomic<int> asked{0};
static void* have(size_t n) { if (sounding) ++asked; if (void* p = std::malloc(n ? n : 1)) return p; throw std::bad_alloc(); }
void* operator new(size_t n) { return have(n); }
void* operator new[](size_t n) { return have(n); }
void operator delete(void* p) noexcept { std::free(p); }
void operator delete[](void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }
void operator delete[](void* p, size_t) noexcept { std::free(p); }

static int bad = 0;
static void check(bool c, const char* s) { if (engine::Synth::rescued.exchange(0)) { printf("      a sample that is no number\n"); c = false; } printf("%s  %s\n", c ? "PASS" : "FAIL", s); if (!c) ++bad; }
using Buf = std::vector<float>;
static double level(const Buf& b, double hz, size_t from, size_t n, int step = 2) { // one channel of interleaved stereo at 48 kHz
    std::complex<double> s = 0; for (size_t i = 0; i < n; ++i) { const double w = .5 - .5 * std::cos(2 * M_PI * i / n); s += (double)b[(from + i) * step] * w * std::polar(1., -2 * M_PI * hz * i / 48000); } return 4 * std::abs(s) / n; }
static double rms(const Buf& b, size_t from, size_t n) { double e = 0; for (size_t i = from * 2; i < (from + n) * 2; ++i) e += b[i] * b[i]; return std::sqrt(e / (2 * n)); }
static uint32_t msg(int status, int a, int b = 0) { return (uint32_t)(status | a << 8 | b << 16); }

struct Rig {
    std::unique_ptr<Player> p = std::make_unique<Player>(); Buf out;
    Rig() { p->start(48000); for (int k : {O1Mix, O1Detune, O1Width, Drift, FEnv, FKey, Reso, FDrive}) p->ins.synth.set(k, k == FEnv ? .5f : 0); p->ins.synth.set(Cutoff, toNorm(Cutoff, 20000)); p->ins.synth.set(ASus, 1); }
    void run(int frames, int block = 480) { const size_t o = out.size() / 2; out.resize(out.size() + (size_t)frames * 2); for (int i = 0; i < frames; i += block) p->render(&out[(o + i) * 2], std::min(block, frames - i), 2); }
    size_t at() const { return out.size() / 2; }
};

int main() {
    { Rig r; r.p->midi(msg(0x90, 69, 100)); r.run(24000); const size_t from = r.at() - 8192; const double a = level(r.out, 440, from, 8192), b = level(r.out, 466.16, from, 8192);
      printf("      440 Hz %.3f, next semitone %.4f\n", a, b); check(a > .02 && a > 20 * b, "a MIDI note plays at its pitch");
      r.p->midi(msg(0x80, 69, 0)); r.run(96000); check(rms(r.out, r.at() - 4800, 4800) < 1e-4, "and stops when the key is let go"); }

    { Rig r; r.p->midi(msg(0x90, 60, 127)); r.run(9600); const double loud = rms(r.out, 4800, 4800); r.p->midi(msg(0x80, 60, 0)); r.run(96000);
      r.p->midi(msg(0x90, 60, 30)); r.run(9600); const double soft = rms(r.out, r.at() - 4800, 4800);
      printf("      velocity 127 %.3f, velocity 30 %.3f\n", loud, soft); check(loud > 2.5 * soft, "velocity sets how loud a note is, as in the VST3 version"); }

    { Rig r; r.p->midi(msg(0x90, 69, 100)); r.p->midi(msg(0xB0, 64, 127)); r.p->midi(msg(0x80, 69, 0)); r.run(48000); const double held = rms(r.out, r.at() - 4800, 4800);
      r.p->midi(msg(0xB0, 64, 0)); r.run(96000); const double after = rms(r.out, r.at() - 4800, 4800);
      printf("      with the pedal down %.3f, after it is lifted %.5f\n", held, after); check(held > .02 && after < 1e-4, "the sustain pedal holds notes until it is lifted"); }

    { Rig r; r.p->midi(msg(0x90, 40, 100)); r.p->midi(msg(0x90, 69, 100)); r.run(4800); r.p->midi(msg(0x80, 40, 0)); r.run(96000); r.p->midi(msg(0x90, 69, 20)); r.run(9600); const double both = rms(r.out, r.at() - 4800, 4800); // one key twice, the second time softly, and in the lower voice, which another note has left
      r.p->midi(msg(0x80, 69, 0)); r.run(48000); const double left = rms(r.out, r.at() - 4800, 4800); r.p->midi(msg(0x80, 69, 0)); r.run(96000); const double none = rms(r.out, r.at() - 4800, 4800);
      printf("      a loud and a soft note of one key %.3f, after the first end %.3f, after the second %.5f\n", both, left, none); check(left > 1e-3 && left < .4 * both && none < 1e-4, "of two notes of one key the older one ends first"); }

    { Rig r; r.p->midi(msg(0xE0, 127, 127)); r.p->midi(msg(0x90, 69, 100)); r.run(24000); const size_t from = r.at() - 8192; const double up = level(r.out, 493.88, from, 8192), a = level(r.out, 440, from, 8192);
      printf("      bent up: 494 Hz %.3f, 440 Hz %.4f\n", up, a); check(up > 10 * a, "pitch bend bends by the bend range");
      r.p->midi(msg(0xE0, 0, 64)); r.run(24000); check(level(r.out, 440, r.at() - 8192, 8192) > 10 * level(r.out, 493.88, r.at() - 8192, 8192), "and the middle is no bend"); }

    { // MPE (1.17): a controller that gives each finger's note a channel of its own, 2 to 16 (0x91 to 0x9F here). A bend of 1/16 of the way is three of the 48 semitones
      Rig r; auto tone = [&](double hz) { return level(r.out, hz, r.at() - 8192, 8192); }; auto bend = [&](int ch, double semis) { const int x = 8192 + (int)std::lround(semis / 48 * 8191); r.p->midi(msg(0xE0 | ch, x & 127, x >> 7)); };
      r.p->midi(msg(0x91, 57, 100)); r.p->midi(msg(0x92, 64, 100)); r.p->midi(msg(0xE2, 127, 127)); r.run(24000); const bool all = tone(369.99) > 10 * tone(329.63) && tone(246.94) > 10 * tone(220); bend(2, 0); r.run(24000); // without MPE a bend on any channel moves every note, by the bend range
      r.p->midi(msg(0xB0, 100, 6)); r.p->midi(msg(0xB0, 101, 0)); r.p->midi(msg(0xB0, 6, 15)); r.run(480); const bool on = r.p->ins.mpe; // the controller says that it speaks MPE
      bend(2, 3); r.run(24000); printf("      A3 and E4, the finger on E4 bends three semitones: A3 %.3f, C4 %.4f, G4 %.3f, E4 %.4f\n", tone(220), tone(261.63), tone(392), tone(329.63)); const bool one = on && tone(220) > 20 * tone(261.63) && tone(392) > 20 * tone(329.63);
      r.p->midi(msg(0xE0, 127, 127)); r.run(24000); const bool wheel = tone(246.94) > 20 * tone(220) && tone(440) > 20 * tone(392); r.p->midi(msg(0xE0, 0, 64)); // channel 1 speaks for all: two semitones on top
      r.p->midi(msg(0x82, 64, 0)); r.p->midi(msg(0x81, 57, 0)); r.run(96000); bend(3, -5); r.p->midi(msg(0x93, 69, 100)); r.run(24000); const bool before = tone(329.63) > 20 * tone(440); // a bend that came before its note
      r.p->midi(msg(0xB0, 64, 127)); r.p->midi(msg(0x83, 69, 0)); bend(3, 0); r.run(24000); const bool after = tone(329.63) > 20 * tone(440); r.p->midi(msg(0xB0, 64, 0)); r.run(96000); // the pedal holds it, the finger has left it
      printf("      every note %d, one alone %d, the wheel for all %d, before the note %d, after its end %d\n", (int)all, (int)one, (int)wheel, (int)before, (int)after); check(all && one && wheel && before && after, "with an MPE controller each finger bends its own note, without one every note as before");
      auto bright = [&](int ch) { r.p->midi(msg(0x90 | ch, 45, 100)); r.run(12000); return [&r, ch](double seconds) { r.run((int)(48000 * seconds)); double hi = 0; for (int k = 12; k < 40; ++k) hi += level(r.out, 110. * k, r.at() - 8192, 8192); return hi; }; };
      r.p->ins.synth.set(Cutoff, toNorm(Cutoff, 1000)); r.run(24000); auto look = bright(4); const double start = look(.1); r.p->midi(msg(0xD4, 64)); const double pressed = look(.3); r.p->midi(msg(0xD4, 0)); r.p->midi(msg(0xB4, 74, 100)); const double up = look(.3); r.p->midi(msg(0xB4, 74, 20)); const double down = look(.3); r.p->midi(msg(0xB4, 74, 64)); const double back = look(.3);
      r.p->midi(msg(0xD5, 127)); r.p->midi(msg(0xB5, 74, 127)); const double other = look(.3); r.p->midi(msg(0x84, 45, 0)); r.run(96000); r.p->midi(msg(0xB4, 74, 127)); r.p->midi(msg(0x94, 45, 100)); r.run(12000); const double high = look(.1);
      printf("      overtones: at first %.5f, pressed %.5f, slid up %.5f, down %.5f, back %.5f, another finger %.5f, landed high on the key %.5f\n", start, pressed, up, down, back, other, high);
      check(pressed > 3 * start && up > 3 * start && down < .5 * start && std::fabs(back / start - 1) < .05 && std::fabs(other / start - 1) < .05 && std::fabs(high / start - 1) < .1, "pressure and a slide along the key open its filter, from where the finger landed");
      std::vector<uint8_t> d = r.p->ins.save(); auto to = std::make_unique<Instrument>(); int mc = 0; bool knobs = false; const bool kept = to->load(d.data(), d.size(), &mc, &knobs) && to->mpe; to->mpe = false; const bool preset = to->load(d.data(), d.size()) && !to->mpe;
      r.p->midi(msg(0xB0, 100, 6)); r.p->midi(msg(0xB0, 101, 0)); r.p->midi(msg(0xB0, 6, 0)); r.run(480); const bool off = !r.p->ins.mpe; r.p->midi(msg(0xB0, 6, 90)); r.run(480); check(kept && preset && off && !r.p->ins.mpe, "a project keeps it, a preset leaves it, and a knob that sends the same number doesn't touch it"); }

    { Rig r; std::thread a([&] { for (int i = 0; i < 2000; ++i) r.p->midi(msg(i % 2 ? 0x80 : 0x90, 40 + i % 40, 90)); }), b([&] { for (int i = 0; i < 2000; ++i) r.p->midi(msg(i % 2 ? 0x81 : 0x91, 50 + i % 30, 90)); });
      for (int k = 0; k < 40; ++k) r.run(480); a.join(); b.join(); r.run(4800); r.p->midi(msg(0xB0, 120, 0)); r.run(24000); // the synth fades a cut note out over a few milliseconds, so it never clicks
      bool finite = true; for (float x : r.out) finite &= std::isfinite(x); printf("      finite %d, after All sound off %.6f\n", (int)finite, rms(r.out, r.at() - 2400, 2400)); check(finite && rms(r.out, r.at() - 2400, 2400) < 1e-5, "notes from two threads at once play safely, and All sound off silences them"); }

    { Rig r; r.p->midi(msg(0x90, 69, 100)); r.p->midi(msg(0x91, 76, 100)); r.run(4800); r.p->midi(msg(0xB0, 123, 0)); r.run(96000);
      check(rms(r.out, r.at() - 4800, 4800) < 1e-4, "All notes off lets every note go"); }

    { // a panic button ends everything at once, what needs no key too: a phrase on Play, an arpeggio on Hold, a pedal's notes, a strum (1.17)
      bool ok = true; for (int mode = 0; mode < 4; ++mode) { Rig r; Synth& s = r.p->ins.synth; if (mode == 0) { ChopSettings c; c.on = 1; c.chop = 3; s.setChops(c); s.chopDeck(Synth::kDeckPlay); } if (mode == 1) for (int k : {SeqOn, SeqMode, ArpHold}) s.set(k, 1); if (mode == 2) s.set(ARel, 1);
          if (mode == 3) for (int k = 0; k < kNumPresets; ++k) if (!std::strcmp(kPresets[k].name, "Campfire Strum")) r.p->ins.loadPreset(k);
          if (mode == 2) r.p->midi(msg(0xB0, 64, 127)); if (mode) for (int k : {45, 52, 57}) r.p->midi(msg(0x90, k, 100)); r.run(12000); if (mode < 3) for (int k : {45, 52, 57}) r.p->midi(msg(0x80, k)); r.run(12000); const double before = rms(r.out, r.at() - 9600, 9600);
          r.p->midi(msg(0xB0, 120)); r.run(480); r.run(48000); const double after = rms(r.out, r.at() - 48000, 48000); r.p->midi(msg(0xB0, 64, 0)); if (mode != 1) { r.p->midi(msg(0xB0, 120)); r.p->midi(msg(0x90, 57, 100)); r.run(4800); ok &= rms(r.out, r.at() - 2400, 2400) > .002; } printf("      %s: %.4f, from a hundredth of a second after All sound off %.7f\n", mode == 0 ? "a phrase on Play" : mode == 1 ? "an arpeggio on Hold" : mode == 2 ? "notes on the pedal" : r.p->ins.name, before, after); ok &= before > .003 && after < 1e-9; }
      check(ok, "All sound off ends a phrase on Play, an arpeggio on Hold, notes on the pedal and a strum, and a key pressed with it plays"); }

    { Rig r; r.p->midi(msg(0xB0, 64, 127)); r.run(960); const bool down = r.p->ins.synth.footDown(); r.p->start(44100); r.run(960); check(down && !r.p->ins.synth.footDown(), "a new output finds the pedal up, for the pianos' strings too"); }

    { Rig r; const double then = Player::now() - 2; for (int k = 40; k < 64; ++k) { r.p->midi(msg(0x90, k, 110), then); r.p->midi(msg(0x80, k), then); } r.p->midi(msg(0xE0, 127, 127), then); r.p->midi(msg(0x90, 69, 110), then); r.run(9600); const double late = rms(r.out, 0, 9600);
      r.p->midi(msg(0x90, 69, 100)); r.run(24000); const size_t from = r.at() - 8192; printf("      after two seconds without an output: old notes %.5f, a new one bent up %.3f, unbent %.4f\n", late, level(r.out, 493.88, from, 8192), level(r.out, 440, from, 8192));
      check(late < 1e-6 && level(r.out, 493.88, from, 8192) > 10 * level(r.out, 440, from, 8192), "notes that waited for an output stay silent, the bend that came with them counts");
      r.p->midi(msg(0xB0, 64, 127)); for (int i = 0; i < 3000; ++i) r.p->midi(msg(0x90, 40 + i % 40, 90)); r.p->midi(msg(0xB0, 64, 0)); r.run(96000); const double left = rms(r.out, r.at() - 4800, 4800); printf("      after a queue that ran over %.6f\n", left); check(left < 1e-4, "and a queue that ran over leaves no note and no pedal hanging"); }

    { Rig r; const double t0 = 1000; r.p->tempo = 100;
      for (int i = 0; i < 96; ++i) r.p->midi(0xF8, t0 + i * 60. / 128 / 24);
      const double heard = r.p->clockTempo(t0 + 96 * 60. / 128 / 24), later = r.p->tempoNow(t0 + 10);
      printf("      clock at 128 BPM heard as %.1f; ten seconds after it stops %.1f\n", heard, later); check(heard == 128 && later == 100, "a MIDI clock sets the tempo while it runs");
      for (int i = 0; i < 48; ++i) r.p->midi(0xF8, t0 + 20 + i * 60. / 174 / 24);
      check(r.p->clockTempo(t0 + 20 + 48 * 60. / 174 / 24) == 174, "and a clock that starts again at another tempo is followed at once"); }

    { Rig r; controls::choose(controls::Standard); const float before = r.p->ins.synth.get(Cutoff);
      r.p->ins.knobs = false; r.p->midi(msg(0xB0, 74, 10)); r.run(480); const float unmapped = r.p->ins.synth.get(Cutoff);
      r.p->ins.knobs = true; r.p->midi(msg(0xB0, 74, 10)); r.run(480); const float mapped = r.p->ins.synth.get(Cutoff);
      check(unmapped == before && std::fabs(mapped - 10 / 127.f) < .01f, "a controller knob moves the cutoff only once the knobs are mapped");
      r.p->midi(msg(0xB0, 1, 127)); r.p->midi(msg(0x90, 69, 100)); r.run(4800); check(r.p->ins.synth.get(Cutoff) == mapped, "the mod wheel stays the mod wheel"); }

    { Rig r; r.p->midi(msg(0x90, 69, 100)); Buf four(4 * 4800), one(4800); r.p->render(four.data(), 4800, 4); r.p->render(one.data(), 4800, 1);
      double extra = 0, front = 0, mono = 0; for (int i = 0; i < 4800; ++i) { extra += std::fabs(four[4 * i + 2]) + std::fabs(four[4 * i + 3]); front += std::fabs(four[4 * i]); mono += std::fabs(one[i]); }
      check(extra == 0 && front > 1 && mono > 1, "on a device with more channels the synth uses the first two, and a one-channel device gets both sides"); }
    { Rig r; const auto order = engine::Instrument::presetOrder(); r.run(480); auto cur = [&] { for (int i = 1; i < engine::kNumPresets; ++i) if (!std::strcmp(r.p->ins.name, engine::kPresets[i].name)) return i; return 0; }; r.p->midi(msg(0xC0, 9, 0)); r.run(480); /* from Init: the first preset of the menu */ const int at0 = cur(); int pos = -1; for (int i = 0; i < (int)order.size(); ++i) if (order[i] == at0) pos = i;
      const int n = (int)order.size(); r.p->midi(msg(0xC0, 10, 0)); r.run(480); const int up = cur(); r.p->midi(msg(0xC0, 11, 0)); r.run(480); const int up2 = cur();
      r.p->midi(msg(0xC0, 10, 0)); r.run(480); const int down = cur(); r.p->midi(msg(0xC0, 10, 0)); r.run(480);
      printf("      presets %d: from %d to %d, %d, back to %d\n", n, at0, up, up2, down);
      check(n > 600 && pos == 0 && up == order[(pos + 1) % n] && up2 == order[(pos + 2) % n] && down == up && cur() == up, "program change up and down steps to the next and the previous preset of the menu");
      controls::button(1, 22); controls::button(0, 21); r.p->midi(msg(0xB0, 22, 127)); r.run(480); const int next = cur(); r.p->midi(msg(0xB0, 22, 0)); r.run(480); const int let = cur();
      r.p->midi(msg(0xB0, 21, 127)); r.p->midi(msg(0xB0, 21, 0)); r.run(480);
      check(next == up2 && let == up2 && cur() == up, "a button taught as Next or Previous preset steps once for each press");
      controls::button(0, 22); r.p->midi(msg(0xB0, 21, 127)); r.run(480); check(cur() == up && controls::state().jump[1] == -1, "and a button taught again for the other direction leaves only that one");
      controls::button(0, -1); controls::button(1, -1); }

    { // every third preset and every phrase, held for a moment, at a tempo at which a phrase starts over soon (1.17)
      std::atomic<int> next{0}; std::vector<std::thread> t; for (unsigned c = 0; c < std::max(1u, std::thread::hardware_concurrency()); ++c) t.emplace_back([&] {
          auto p = std::make_unique<Player>(); p->start(24000); Synth& s = p->ins.synth; Buf out(960); auto run = [&](int blocks) { for (int b = 0; b < blocks; ++b) { sounding = true; p->render(out.data(), 480, 2); sounding = false; } };
          for (int k; (k = next++) < kNumPresets + kNumChops;) { if (k < kNumPresets) { if (k % 3) continue; p->ins.loadPreset(k); } else { ChopSettings a; a.on = 1; a.chop = k - kNumPresets; a.flair = k & 1; s.set(SeqOn, 0); s.setChops(a); }
              s.setTempo(300); p->midi(msg(0x90, 45, 100)); p->midi(msg(0x90, 57, 80)); run(15); p->midi(msg(0xB0, 1, k & 127)); run(30); p->midi(msg(0x80, 45, 0)); p->midi(msg(0x80, 57, 0)); run(5); if (k & 1) { p->midi(msg(0xB0, 120, 0)); run(1); } } });
      for (auto& x : t) x.join(); printf("      %d presets and %d phrases: %d requests for memory\n", kNumPresets / 3, kNumChops, asked.load()); check(asked == 0, "making sound never asks the system for memory"); }

    return bad;
}
