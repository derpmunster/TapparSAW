// The standalone app's player: notes and controls from MIDI and the computer keyboard, played by one Instrument.
// Messages come from any thread. They wait in a queue and are played at the start of the next block, on the audio thread.
// Nothing here knows about Windows, so tests/PlayerTest.cpp runs it anywhere.
#pragma once
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include "../engine/Fingers.h"
#include "../engine/Instrument.h"
#include "../ui/Controls.h"

class Player {
public:
    engine::Instrument ins;
    std::atomic<double> tempo{120}; // the user's own; a MIDI clock overrides it while it runs

    static constexpr uint32_t kWindow = 1u << 24; // on a note's message: from the window's keyboard, on a channel past MIDI's 16
    // status | first data byte << 8 | second << 16, as Windows hands MIDI over. `seconds`: when it arrived, for the clock and for notes that waited too long
    void midi(uint32_t m, double seconds = now()) {
        const uint32_t status = m & 0xFF;
        if (status >= 0xF0) { if (status == 0xF8) tick(seconds); return; } // the clock, 24 times a beat; other system messages are not for us
        Spin s(lock);
        const uint32_t w = wr.load(std::memory_order_relaxed);
        if (w - rd.load(std::memory_order_acquire) < kQueue) { q[w % kQueue] = m; came[w % kQueue] = seconds; wr.store(w + 1, std::memory_order_release); } else spilled = true;
    }
    // The tempo a MIDI clock is sending, or 0 when none has been heard for a second
    double clockTempo(double at = now()) const { const double b = clockBpm.load(); return b > 0 && at - lastTick.load() < 1 ? b : 0; }
    double tempoNow(double at = now()) const { const double c = clockTempo(at); return c > 0 ? c : tempo.load(); }

    // Audio thread only, before the first block and whenever the device changes
    void start(double sampleRate) { ins.synth.setSampleRate(sampleRate); for (auto& n : notes) n = {}; pedalDown = false; ins.synth.setPedal(false); ins.synth.setBend(0); ins.synth.setWheel(0); ins.unlight(); }
    // Interleaved, `channels` wide: the synth goes to the first two, the rest stay silent. A one-channel device gets both sides mixed.
    void render(float* out, int frames, int channels, double at = now()) {
        drain(at);
        if (!ins.window) if (const int s = ins.steps.exchange(0)) ins.step(s); // no window (a test, or the app closing): the presets step here
        ins.synth.setTempo(tempoNow(at));
        for (int pos = 0; pos < frames;) {
            const int n = std::min(kChunk, frames - pos);
            ins.synth.render(L, R, n);
            float* o = out + (size_t)pos * channels;
            for (int i = 0; i < n; ++i, o += channels) {
                if (channels == 1) { o[0] = .5f * (L[i] + R[i]); continue; }
                o[0] = L[i]; o[1] = R[i]; for (int c = 2; c < channels; ++c) o[c] = 0;
            }
            pos += n;
        }
    }
    static double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

private:
    static constexpr int kChunk = 512;
    static constexpr uint32_t kQueue = 1024;
    struct Spin { std::atomic_flag& f; explicit Spin(std::atomic_flag& x) : f(x) { while (f.test_and_set(std::memory_order_acquire)) {} } ~Spin() { f.clear(std::memory_order_release); } };
    struct Note { int channel = -1, pitch = 0; bool held = false, sustained = false; engine::VoiceInput base, in; uint32_t order = 0; };

    // Without an output nobody takes the messages away. When it is back, the notes played meanwhile would all come at once: a key struck too long ago is passed over, and a queue
    // that ran over, which may lack the end of a note or the pedal's way up, is thrown away whole (1.17).
    void drain(double at) {
        const bool all = spilled.exchange(false);
        for (uint32_t r = rd.load(std::memory_order_relaxed); r != wr.load(std::memory_order_acquire); rd.store(++r, std::memory_order_release)) { const uint32_t m = q[r % kQueue]; if (!all && ((m & 0xF0) != 0x90 || !(m >> 16 & 127) || at - came[r % kQueue] < .3)) play(m); }
        if (all) { play(0xB0 | 123 << 8); play(0xB0 | 121 << 8); }
    }
    void play(uint32_t m) {
        const int kind = m & 0xF0, ch = m & kWindow ? 16 : m & 0x0F, a = m >> 8 & 127, b = m >> 16 & 127; ++heard;
        if (kind == 0x90 && b > 0) noteOn(ch, a, b / 127.f);
        else if (kind == 0x80 || kind == 0x90) noteOff(ch, a);
        else if (kind == 0xE0) { const float x = std::clamp(((b << 7 | a) - 8192) / 8191.f, -1.f, 1.f); if (ins.mpe && fingers.has(ch)) { fingers.of[ch].bend = x; finger(ch); } else ins.synth.setBend(x); }
        else if (kind == 0xD0) { if (ins.mpe && fingers.has(ch)) { fingers.of[ch].press = a / 127.f; finger(ch); } } // pressure of the whole keyboard does nothing, as in the other versions
        else if (kind == 0xA0) press(ch, a, b / 127.f);
        else if (kind == 0xC0) ins.steps += programs.turn(a); // program change up or down: the next or the previous preset
        else if (kind == 0xB0) {
            if (const int is = fingers.says(a, b, heard); is >= 0) { ins.mpe = is > 0; return; } // some controllers say that they speak MPE when they are switched on
            if (ins.mpe && fingers.has(ch) && a == engine::Fingers::kSlide) { fingers.of[ch].slide = b / 127.f; finger(ch); return; }
            if (a == 64) pedal(b >= 64);
            else if (a == 1) { if (!knob(1, b / 127.f)) ins.synth.setWheel(b / 127.f); } // some small keyboards send the wheel's number from a knob
            else if (a == 120) { ins.synth.silence(); for (auto& n : notes) n = {}; ins.unlight(); } // all sound off, echoes too
            else if (a == 123) { for (int i = 0; i < engine::Synth::kVoices; ++i) if (notes[i].held || notes[i].sustained) { notes[i] = {}; ins.synth.noteOff(i); } ins.unlight(); } // all notes off
            else if (a == 121) { ins.synth.setBend(0); ins.synth.setWheel(0); ins.synth.resetControllers(); pedal(false); for (auto& f : fingers.of) f = {}; } // reset controllers
            else if (!knob(a, b / 127.f) && (a == 2 || a == 11)) ins.synth.setExpression(a, b / 127.f); // breath and expression play the real instruments softer and louder
        }
    }
    void noteOn(int ch, int pitch, float vel) { // the same as the VST3 version, so a sound plays the same in both
        engine::VoiceInput in; in.pitchCents = 100.f * pitch; in.gainL = in.gainR = .15f + .65f * vel * vel; in.velocity = vel;
        const engine::VoiceInput key = in; if (ins.mpe && fingers.has(ch)) { fingers.land(ch); in = fingers.hold(key, ch); }
        int v = ins.synth.noteOn(in);
        if (v < 0) { ins.synth.kill(ins.synth.quietest()); v = ins.synth.noteOn(in); }
        if (v >= 0) notes[v] = {ch, pitch, true, false, key, in, ++struck};
        ins.light(pitch, true); // for the window's keyboard
    }
    void noteOff(int ch, int pitch) {
        ins.light(pitch, false); int v = -1; // two notes of one key, from two keyboards or a sequencer: the older one ends first (1.17; it was the one in the lower voice)
        for (int i = 0; i < engine::Synth::kVoices; ++i) if (const Note& n = notes[i]; n.held && n.channel == ch && n.pitch == pitch && (v < 0 || (int32_t)(n.order - notes[v].order) < 0)) v = i;
        if (v < 0) return;
        notes[v].held = false; if (pedalDown) notes[v].sustained = true; else ins.synth.noteOff(v);
    }
    void pedal(bool down) {
        pedalDown = down; ins.synth.setPedal(down);
        if (!down) for (int i = 0; i < engine::Synth::kVoices; ++i) if (notes[i].sustained) { notes[i].sustained = false; ins.synth.noteOff(i); }
    }
    void finger(int ch) { // an MPE controller's finger moves its own note, as long as its key is down
        for (int i = 0; i < engine::Synth::kVoices; ++i) { Note& n = notes[i]; if (n.channel != ch || !n.held || !ins.synth.active(i)) continue; n.in = fingers.hold(n.base, ch); ins.synth.setInput(i, n.in); }
    }
    void press(int ch, int pitch, float amount) { // key pressure opens the filter, as in the VST3 version
        for (int i = 0; i < engine::Synth::kVoices; ++i) { Note& n = notes[i]; if (n.channel != ch || n.pitch != pitch || !ins.synth.active(i)) continue; n.in.modX = amount; ins.synth.setInput(i, n.in); }
    }
    bool knob(int cc, float v) { // true if the controller's layout has a use for this number
        if (const int step = controls::pressed(cc, v)) { ins.steps += step; return true; } // a button taught as Next or Previous preset
        controls::moved(ins.synth, pickup, cc, v, ins.knobs); const auto* l = controls::state().layout.load();
        return ins.knobs && l && l->at(cc) >= 0;
    }
    void tick(double t) { // a beat is 24 ticks: the time of the last 24 gives the tempo, steady to a tenth of a BPM
        Spin s(lock);
        if (t - ticks[(nTicks + 24) % 25] > .25) nTicks = 0; // a gap no tempo above 10 BPM leaves: the clock stopped and starts again
        ticks[nTicks % 25] = t; ++nTicks; lastTick = t;
        if (nTicks > 24) { const double span = t - ticks[(nTicks - 25) % 25]; if (span > 0) { const double b = std::round(600 / span) / 10; if (b >= 20 && b <= 400) clockBpm = b; } }
    }

    std::atomic_flag lock = ATOMIC_FLAG_INIT;
    uint32_t q[kQueue] = {}; double came[kQueue] = {}; std::atomic<uint32_t> wr{0}, rd{0}; std::atomic<bool> spilled{false};
    Note notes[engine::Synth::kVoices]; uint32_t struck = 0, heard = 0; bool pedalDown = false; engine::Fingers fingers; engine::KnobPickup pickup; engine::ProgramSteps programs;
    double ticks[25] = {}; int nTicks = 0; std::atomic<double> lastTick{-100}, clockBpm{0};
    float L[kChunk], R[kChunk];
};
