// The whole instrument. Plugin wrappers start and stop voices and call render().
#pragma once
#include <atomic>
#include <chrono>
#include <climits>
#include <cstddef>
#include <cstring>
#include <vector>
#include "Chops.h"
#include "Effects.h"
#include "Imprint.h"
#include "LowTone.h"
#include "Workers.h"

namespace engine {

class Synth {
public:
    static constexpr int kVoices = 48;      // the host's notes: wrappers use these slots
    static constexpr int kChopVoices = 16, kChopEnd = kVoices + kChopVoices, kGhosts = 12, kSounding = kChopEnd + kGhosts, kLeaving = 6, kAll = kSounding + kLeaving; // Axechops plays its own notes in voices no host knows of, a strummed chord's other strings (1.12) in a few more, and notes whose place is taken fade out in the last (1.17)

    Synth() { ChipNoise::loop(); WaveStack::punch(); /* made here, not while it plays */ for (int i = 0; i < kAll; ++i) arpGain[i] = arpVel[i] = 1; for (auto& s : seq) s = Step{}.pack(); for (int i = 0; i < NumParams; ++i) { norm[i] = defaultNorm(i); smooth[i] = norm[i]; cached[i] = -1; } setSampleRate(44100); }

    WaveSlot waves[kOscs]; // the drawn wave of each oscillator

    ImprintSlot imprint; // the recording's tone map for Morph
    float morphPosition() const { return bank.position(); }

    Step step(int i) const { return Step::unpack(seq[i]); }
    void setStep(int i, const Step& s) { seq[i] = s.pack(); }

    std::atomic<bool> leaning{false}; // see Patch: set for projects from before 1.4, saved with them
    // Where Cutoff stood when the sound was loaded, 0 to 1. Below it the filter closes on Morph's body too, which rings on its own behind the filter: until 1.20 Cutoff hardly reached it. As loaded nothing changes.
    // -1 in projects from before, whose body stays as it was. Saved with the project.
    std::atomic<float> home{-1};
    std::atomic<bool> taps{true};     // see noteOff(), and Patch::clean: off for projects from before 1.17, saved with them
    FxOrder fxOrder() const { return unpackOrder(fx.order); }
    void setFxOrder(const FxOrder& o) { if (validOrder(o)) fx.order = packOrder(o); }
    Compressor& compressor() { return fx.comp; } // solo and meters

    // any thread
    void set(int p, float n) { if (p >= 0 && p < NumParams && n == n) { norm[p] = std::clamp(n, 0.f, 1.f); turns.fetch_add(1, std::memory_order_release); } } // what is no number changes nothing: it would never leave the sound again
    float get(int p) const { return norm[p]; }

    static inline std::atomic<int> rescued{0}; // how often startOver() was needed, in all synths: the tests want none
    // audio thread
    void setSampleRate(double s) { if (s < 8000 || s > 400000) return; patch.sr = s; patch.hand = &fretHand; shaped = false; fx.prepare(s); bank.prepare(s); low.reset(); lowUp.reset(); pianoCase.prepare(s); guitarChamber.prepare(s); drop(); }
    // Everything that sounds ends without a fade, and no key is held: for when nobody hears it, because the host switches the plugin off or changes the sample rate. Nothing of it is left when it is on again: until 1.16
    // the first moment of an export could begin with a click of up to -21 dB. A phrase on Play goes on, so a song that is exported at another rate than it is played at has it too (1.17).
    void drop() {
        flush(); rested = true; sounds = waits = false; dark = 0; fretHand.clear(); std::fill(late, late + kAll, false); for (auto& v : voices) v.active = false; for (int i = 0; i < kVoices; ++i) isKey[i] = keyDown[i] = early[i] = false;
        arp = Arp{}; const int deck = chop.deck; const double kept = chop.kept; chop = ChopRun{}; chop.deck = deck; chop.kept = kept; hearOns = 0;
    }
    double sampleRate() const { return patch.sr; }
    void setTempo(double b) { if (b > 1 && b < 1e4) bpm = b; }
    void setBend(float amount) { if (std::isfinite(amount)) bend = amount; } // -1..1 of the bend range. Any thread: the window's wheels move them too
    void setWheel(float w) { if (std::isfinite(w)) wheel = w; } // 0..1, adds vibrato
    // Breath (CC 2) and expression (CC 11), 0..1: they play the held instruments softer and louder (1.11). Both are full until a controller sends them.
    void setExpression(int cc, float x) { if (x == x) (cc == 2 ? breath : expression).store(std::clamp(x, 0.f, 1.f), std::memory_order_relaxed); }
    void setPedal(bool down) { pedalDown.store(down, std::memory_order_relaxed); } // the sustain pedal, for the pianos' string resonance
    void resetControllers() { breath.store(1); expression.store(1); }
    float bendNow() const { return bend; }
    float wheelNow() const { return wheel; }
    bool asleep() const { return quietFor > 5 * patch.sr && !anyActive() && pedalDown.load(std::memory_order_relaxed) == (patch.pedal > .5f); } // a pedal moved: a piano's is heard (1.16)
    float takePeak(int c) { return peak[c].exchange(0); } // loudest sample since the last call, for the meter
    static constexpr int kScope = 4096; uint32_t scopeAt() const { return scopeW.load(std::memory_order_acquire); } // the last samples that left the synth, for the picture behind the equalizer
    void readScope(float* to) const { const uint32_t w = scopeAt(); for (int i = 0; i < kScope; ++i) to[i] = scope[(w + (uint32_t)i) & (kScope - 1)].load(std::memory_order_relaxed); }
    void flush() { fx.flush(); bank.reset(); low.reset(); lowUp.reset(); pianoCase.clear(); guitarChamber.clear(); over = 1; for (int c = 0; c < 2; ++c) lowS[c] = rest[c] = tilt[c][0] = tilt[c][1] = 0; } // every stage after the voices, the last ones too since 1.17

    // A whole new sound while the old one still rings (1.17): a preset, a project or an undo step. It comes from another thread, knob by knob, and the old sound's filters, echoes and loudness under the new knobs
    // could burst or click for a moment. Whoever brings one holds a Change until all of it is there. Meanwhile the old knobs stay and the old sound fades out, within 5 ms; then the audio thread takes
    // everything at once, with empty effects, and plays the held keys in the new sound (take()). Where nothing sounds, nothing waits.
    struct Change {
        std::atomic<int>& c; explicit Change(Synth& s) : c(s.change) { int was = c.load(std::memory_order_relaxed); while (!c.compare_exchange_weak(was, (was + 2) | 1, std::memory_order_acq_rel)) {} }
        ~Change() { c.fetch_sub(2, std::memory_order_release); }
        Change(const Change&) = delete; Change& operator=(const Change&) = delete;
    };

    // Axechops (since 1.9). The window and project loading set the choices from any thread; the audio thread takes them
    // at its next block. The host's song position comes in before render(): playing, and the beat at the block's start.
    void setChops(const ChopSettings& c) { while (chopBusy.exchange(true, std::memory_order_acquire)) {} chopShared = c; chopVersion.fetch_add(1, std::memory_order_relaxed); chopBusy.store(false, std::memory_order_release); }
    ChopSettings chops() const { while (chopBusy.exchange(true, std::memory_order_acquire)) {} const ChopSettings c = chopShared; chopBusy.store(false, std::memory_order_release); return c; }
    void setTransport(bool playing, double beat) {
        if (!(std::fabs(beat) < 1e8)) { playing = false; beat = 0; } // a place no song has: as if it stood still
        const double back = transBeat - beat, bars = 4 * std::round(back / 4); if (!playing || !transPlaying || back < -1) songLoops = 0; else if (back > .05) songLoops = bars > 0 && std::fabs(back - bars) < .3 ? songLoops + bars : 0; // a pattern that loops: a wave longer than it goes on
        if (playing) songEnds = 0; else if (transPlaying && taps.load(std::memory_order_relaxed)) songEnds = (int)(.25 * patch.sr); // the song was stopped (1.17): an arpeggio or a phrase that only Hold keeps going ends with it, and Hold keeps none of the keys the host lets go in the next quarter of a second
        if (playing) hostEnds = 0; else if (transPlaying) hostEnds = 1;
        transBeat = beat; transPlaying = playing; transFresh = true; songFresh = true;
    }
    // Stop in the host also stops what plays by itself (1.22): a phrase on Play, the browser's phrase, and what only Hold keeps going. When the song was playing, setTransport() sees it. When it stood still the
    // host may only say so, or only empty the plugins, and it does that before a song or an export starts too: so this waits a quarter of a second for a song that begins. Any thread.
    uint32_t hostStopCount() const { return hostStops.load(std::memory_order_relaxed); } // how often that was: the window then lets go of the phrase it plays for a click in the list, a key like any other here
    void dropHold() { songEnds = (int)(.25 * patch.sr); } // Hold keeps none of the keys that are let go in the next quarter of a second
    void hostStopped() { if (!transPlaying && !hostEnds) hostEnds = std::max(1, (int)(.25 * patch.sr)); }
    int stepNow() const { return stepAt.load(std::memory_order_relaxed); } // the step of the Sequencer that plays now, for the light in the window (1.17), or -1
    float filterNow() const { return filterAt.load(std::memory_order_relaxed); } // where the newest key's filter is, in Hz, with all that moves it: for the light on the Cutoff's ring (1.17). 0 while nothing sounds
    float chopPosition() const { return chopAt.load(std::memory_order_relaxed); } // beats into the pass that plays now, or -1
    long chopRoundNow() const { return chopRound.load(std::memory_order_relaxed); } // which time round that pass is
    void restartChops() { chopAgain = true; } // the next key starts the phrase from its first note, unless the song is playing
    // Play, Pause and Stop on the Axechops page (1.9.3): the phrase plays with no key held, in the chosen key or A. A key you
    // hold leads while it is down. Pause keeps the place in the phrase for the next Play; Stop goes back to the start. With the
    // song playing the phrase keeps to the song. Switching Axechops off stops it.
    enum { kDeckStop = 0, kDeckPlay = 1, kDeckPause = 2 };
    void chopDeck(int d) { while (chopBusy.exchange(true, std::memory_order_acquire)) {} chopAsk = 1 + std::clamp(d, 0, 2); chopVersion.fetch_add(1, std::memory_order_relaxed); chopBusy.store(false, std::memory_order_release); }
    int chopDeckState() const { return chopDeckNow.load(std::memory_order_relaxed); }
    void setDeckInput(const VoiceInput& in) { deckIn = in; } // what a Play note sounds like in this host: its velocity and gain (call before playing)
    double tempo() const { return bpm; }
    // Hearing a preset from the browser (since 1.11): a few bars of notes the window hands over, played in time the way a player
    // would play them, and never saved. Any other note stops them at once. An empty list stops them too.
    struct HearNote { double at, len; int note; float vel; }; // beats, MIDI note, 0..1
    void hear(const std::vector<HearNote>& notes) { while (hearBusy.exchange(true, std::memory_order_acquire)) {} hearAsk = notes; hearNew.store(true, std::memory_order_relaxed); hearBusy.store(false, std::memory_order_release); }
    bool songPlaying() const { return transPlaying.load(std::memory_order_relaxed); }
    bool hearing() const { return hearNow.load(std::memory_order_relaxed); }

    // Returns a voice index. When all are busy, returns -1: ask quietest() and free one.
    int noteOn(const VoiceInput& in) {
        if (!inHear && hearNow.load(std::memory_order_relaxed)) hearStop();
        for (int i = 0; i < kVoices; ++i) if (!voices[i].active) { noteOnAt(i, in); return i; }
        return -1;
    }
    void noteOnAt(int i, const VoiceInput& in) {
        early[i] = late[i] = false; downAt[i] = clock; if (asleep()) { fx.wake(); rested = true; }
        if (int all = 1; !sounds) change.compare_exchange_strong(all, 0, std::memory_order_acq_rel);
        const bool soon = sounds && change.load(std::memory_order_acquire) != 0; // the old sound is about to fade out: the note starts right after it, in the new one
        const bool quiet = !sounding(); const int mode = (int)toReal(VMode, norm[VMode]); bent = false; for (int k = 0; k < kShapes; ++k) { const float x = 2 * norm[XTone + k] - 1; shape[k] = std::fabs(x) < .004f ? 0 : x; bent |= shape[k] != 0; }
        if (quiet) { if (!soon) jump(); auto anew = [&](int p) { const int s = (int)toReal(p, norm[p]); return s > 0 && !withTheSong(s); }; if (anew(LSync)) lfoPos = 0; if (anew(L2Sync)) lfoPos2[0] = 0; if (anew(L3Sync)) lfoPos2[1] = 0; } // silent: jump straight to the new patch
        if (auto rises = [&](int p) { return (int)toReal(p, norm[p]) == kRise; }; rises(LWave) || rises(L2Wave) || rises(L3Wave)) { // the first key after all were up starts a rise (1.17), whatever still rings
            bool down = false; for (const Voice& v : voices) down |= v.active && !v.releasing();
            auto start = [&](int p, double& pos, float& now) { if (!down && rises(p)) { pos = 0; if (quiet) now = -1; } }; start(LWave, lfoPos, patch.lfo); start(L2Wave, lfoPos2[0], patch.lfo2); start(L3Wave, lfoPos2[1], patch.lfo3); }
        ++counter; target[i] = in;
        int prev = -1; const float lock = bent ? shapeKnob(UPhase, norm[UPhase], shape, 0) : norm[UPhase].load(); if (quiet) { for (int o = 0; o < kOscs; ++o) { blend[o] = 0; keys[o] = 0; } fresh = true; }
        arpCents[i] = 0; arpGain[i] = arpVel[i] = 1; if (chopsOn()) { chopKey(i); return; } if (arpOn()) { arpKey(i); return; } if (arp.was) arpOff();
        if (mode) for (int k = 0; k < kVoices; ++k) if (k != i && voices[k].active && !voices[k].parked && (prev < 0 || voices[k].age > voices[prev].age)) prev = k;
        if (prev >= 0 && !voices[prev].releasing() && chords()) { voices[i].wait(counter); lastPitch = in.pitchCents; return; } // joins the running pattern; settle() sorts out the rest
        if (norm[MMode] < .75f || quiet) bank.trigger(); // a loop keeps rolling under legato chords
        const bool apart = prev < 0 || voices[prev].releasing();
        if (prev >= 0) {
            voices[i].takeOver(voices[prev], in, counter, mode == 1, lock); carry(i, prev);
            for (int k = 0; k < kVoices; ++k) if (k != i && voices[k].active && !voices[k].parked) { if (voices[k].releasing() || voices[k].orphan) voices[k].active = false; else voices[k].parked = true; }
        } else { voices[i].start(in, counter, haveLast ? lastPitch : in.pitchCents, lock); voices[i].age = counter; late[i] = soon; }
        if (apart && slidesOnly()) voices[i].arrive();
        own(i); lastPitch = in.pitchCents; haveLast = true;
        strumPending[i] = prev < 0 && strums(); // a guitar with Strum up: settle() places it in the chord
    }
    // The guitars' strum (1.12, dev/GUITAR.md). Notes that arrive within 45 ms are one chord. With Strum up the chord is played as a
    // guitarist would: the notes go on the strings a guitarist would use, the chord is voiced out over the guitar's other strings
    // in the same hand position (the chord's pitch classes, the bass string only on the root, open strings where the hand is low),
    // those extra strings sound in voices of their own that follow and end with the chord, and the hand sweeps across them: a down
    // stroke low to high, fuller and louder; when chords follow each other quickly, up and down in turn, an up stroke softer,
    // brighter and leaving the lowest strings alone. Strum sets the sweep (8 to 100 ms over six strings, quicker the harder), Human
    // adds slop per string and keeps any two strokes from being alike. At Strum 0 the notes play as they come, on their strings.
    struct StrumState { int64_t at = -((int64_t)1 << 50); int n = 0; bool up = false; } strum; int64_t clock = 0; bool strumPending[kAll] = {}; // the keys' voices and Axechops' own
    struct Ghost { int owner = -1; uint32_t age = 0; float base = 0, ownerBase = 0; } ghost[kGhosts]; // a voiced string: which chord note it follows, and its pitch against that note's
    void strumAssign() {
        int idx[kAll], c = 0; for (int i = 0; i < kAll; ++i) if (strumPending[i]) { strumPending[i] = false; if (voices[i].active && !voices[i].parked) idx[c++] = i; }
        if (!c) return;
        const int model = modelNow(); if (familyOf(model) != FamGuitar || model == MBass) return;
        const Guitar::Kind& K = Guitar::kind(model, toReal(O1Oct, norm[O1Oct]) < 1.5f); const float sr = (float)patch.sr, oct = 12 * (toReal(O1Oct, norm[O1Oct]) - 2), amount = norm[Ins6], humanAmt = norm[Ins5]; const int tn = tuningNow(); auto openS = [&](int s) { return Guitar::openOf(K, s, tn); };
        if (clock - strum.at > (int64_t)(.045f * sr)) { strum.up = clock - strum.at < (int64_t)(.8f * sr) ? !strum.up : false; strum.at = clock; strum.n = 0; }
        std::sort(idx, idx + c, [&](int a, int b) { return target[a].pitchCents < target[b].pitchCents; });
        float vel = 0; for (int j = 0; j < c; ++j) vel += target[idx[j]].velocity; vel /= c;
        // the chord's notes on their strings
        int onString[6]; for (int s = 0; s < 6; ++s) onString[s] = -1; int strOf[kAll]; float pos = 0; int fretted = 0, lowS = 6;
        for (int j = 0, from = 0; j < c; ++j) { const int s = Guitar::stringFor(K, target[idx[j]].pitchCents * .01f + oct, from, c - 1 - j, tn); strOf[j] = s; from = s + 1;
            if (onString[s] < 0) { onString[s] = idx[j]; const float fret = target[idx[j]].pitchCents * .01f + oct - openS(s); if (fret > .5f) { pos += fret; ++fretted; } lowS = std::min(lowS, s); } }
        pos = fretted ? pos / fretted : 0;
        // the other strings, voiced: with Strum up and two notes or more, each free string gets a chord tone within reach of the hand
        int order[6 + kAll], n = 0; float gvel[6 + kAll]; // what the hand sweeps over, low to high
        if (amount > .005f && c >= 2 && K.strings > c) {
            bool pcs[12] = {}; for (int j = 0; j < c; ++j) pcs[((int)std::lround(target[idx[j]].pitchCents * .01f + oct) % 12 + 12) % 12] = true;
            const int bassPc = ((int)std::lround(target[idx[0]].pitchCents * .01f + oct) % 12 + 12) % 12; const float lock = norm[UPhase];
            auto reach = [&](int f) { return f == 0 ? (pos <= 4 ? 0.f : pos) : std::fabs(f - pos); }; // open strings where the hand is low, else within three frets
            int bassS = -1; float bassD = 3.5f; for (int s = 0; s < lowS; ++s) for (int f = 0; f <= 12; ++f) if (((int)openS(s) + f) % 12 == bassPc && reach(f) < bassD) { bassD = reach(f); bassS = s; } // the lowest string played carries the root, an open one if it can
            int taken[12], nt = 0; for (int j = 0; j < c; ++j) taken[nt++] = (int)std::lround(target[idx[j]].pitchCents * .01f + oct);
            for (int s = std::max(bassS, 0); s < K.strings; ++s) { if (onString[s] >= 0 || (bassS < 0 && s < lowS)) continue;
                int bestF = -1; float bestD = 99;
                for (int f = 0; f <= 12; ++f) { const int note = (int)openS(s) + f, pc = note % 12; if (!pcs[pc] || (s == bassS && pc != bassPc)) continue;
                    bool dup = false; for (int t = 0; t < nt; ++t) dup |= taken[t] == note; if (dup) continue; // no string doubles a note already there
                    const float d = reach(f); if (d > 3.5f) continue; if (d < bestD) { bestD = d; bestF = f; } }
                if (bestF < 0) continue;
                taken[nt++] = (int)openS(s) + bestF; const int v = room(kChopEnd, kSounding);
                const int owner = idx[0]; VoiceInput in = target[owner]; in.pitchCents = 100.f * (openS(s) + bestF - oct) + (in.pitchCents - 100.f * std::round(in.pitchCents * .01f)); in.velocity = vel;
                ++counter; voices[v].start(in, counter, in.pitchCents, lock); target[v] = in; from[v] = in; arpCents[v] = 0; arpGain[v] = arpVel[v] = 1; voices[v].age = counter; own(v); seen[v] = counter;
                ghost[v - kChopEnd] = {owner, voices[owner].age, in.pitchCents, target[owner].pitchCents}; onString[s] = v; }
        }
        for (int s = 0; s < 6; ++s) if (onString[s] >= 0) { order[n] = s; gvel[n++] = 0; }
        for (int j = 0; j < c; ++j) if (onString[strOf[j]] != idx[j]) { order[n] = 6 + j; gvel[n++] = 0; } // a note with no string of its own plays last, as high as it is
        // the sweep: the hand crosses the strings low to high on a down stroke, high to low on an up stroke, which leaves the lowest strings alone
        const float sweep = (6 + 100 * amount * std::sqrt(amount)) * .001f * sr * (1.3f - .6f * std::clamp(vel, 0.f, 1.f)) * (strum.up ? .85f : 1.f) * (1 + .15f * humanAmt * dice.bi()), space = n > 1 ? sweep / (n - 1) : 0;
        const float strokeVel = (strum.up ? .78f : 1.f) * (1 + .06f * humanAmt * dice.bi());
        int skip = strum.up && n >= 5 ? 2 : strum.up && n == 4 ? 1 : 0;
        for (int j = 0; j < n; ++j) { const int s = order[j], v = s < 6 ? onString[s] : idx[s - 6]; const bool ghostV = v >= kChopEnd;
            if (skip > 0 && ghostV) { --skip; voices[v].active = false; continue; } // an up stroke misses the bottom strings (never a played note)
            const int place = strum.up ? n - 1 - j : j; const float along = n > 1 ? (float)j / (n - 1) : 0;
            const float vs = strokeVel * (strum.up ? 1.f : .94f + .08f * along) * (1 + .04f * humanAmt * dice.bi()); // a down stroke lands harder on the way up the strings
            const float u = n > 1 ? (float)(strum.n + place) / (strum.n + n - 1) : 0; // the hand gets faster across the strings: the first gaps are the widest
            const int at = std::max(1, (int)(strum.at + (1 - std::pow(1 - u, 1.5f)) * space * (strum.n + n - 1) - clock) + Humanizer::slop(dice, humanAmt, patch.sr));
            voices[v].strumAt(at, s < 6 ? s : -1, vs, (strum.up ? -1.f : 1.f) * sweep * 1000 / (float)patch.sr); // the stroke's sweep in ms, for the pick scrape (1.13)
            if (s < 6) for (int k = 0; k < kAll; ++k) if (k != v && voices[k].active && !voices[k].parked && voices[k].onString() == s) voices[k].chokeIn(at); } // the string it lands on stops ringing its old note
        strum.n += n;
    }
    // Each voiced string follows the chord note it came from (its bend, loudness) and ends with it.
    void ghostFollow() {
        for (int g = 0; g < kGhosts; ++g) { const int v = kChopEnd + g; if (!voices[v].active) continue; const Ghost& t = ghost[g];
            const bool gone = t.owner < 0 || !voices[t.owner].active || voices[t.owner].age != t.age || voices[t.owner].parked;
            if (gone || voices[t.owner].releasing()) { if (!voices[v].releasing()) voices[v].release(); continue; }
            VoiceInput in = target[t.owner]; in.pitchCents = t.base + in.pitchCents - t.ownerBase; in.velocity = target[v].velocity; target[v] = in; }
    }
    // Which note makes room when all voices are in use: the softest, a held one counting twice, and none that is still on its way up. So under a pedal the bass rings on and what goes is what nobody
    // hears any more. In a project from before 1.17 it is the oldest, those let go first.
    int quietest() const { return least(0, kVoices); }
    int least(int from, int to) const {
        int best = -1; float low = 0; if (taps.load(std::memory_order_relaxed)) for (int i = from; i < to; ++i) { const Voice& v = voices[i]; if (!v.active || v.parked || v.young()) continue; const float x = v.loud * (v.releasing() ? 1 : 2); if (best < 0 || x < low) { low = x; best = i; } }
        if (best < 0) { uint64_t score = ~0ull; for (int i = from; i < to; ++i) if (voices[i].active) { const uint64_t s = voices[i].age + (voices[i].releasing() ? 0 : 1ull << 33); if (s < score) { score = s; best = i; } } }
        return std::max(best, from);
    }
    // A voice for a note the host knows nothing of: a free one, or else one whose note is missed least.
    int room(int from, int to) { for (int k = from; k < to; ++k) if (!voices[k].active) return k; const int v = least(from, to); lay(v); return v; }
    // A note whose place is taken, or that the host cuts off, goes on in a voice of its own and fades out in 10 ms, instead of stopping dead with a click (1.17).
    void lay(int i) {
        Voice& v = voices[i]; if (v.active && !v.parked && v.loud > 1e-4f && taps.load(std::memory_order_relaxed)) {
            int to = kSounding; for (int k = kSounding; k < kAll; ++k) { if (!voices[k].active) { to = k; break; } if (voices[k].loud < voices[to].loud) to = k; }
            voices[to] = v; voices[to].leave((int)(.01 * patch.sr)); own(to); from[to] = target[to] = from[i]; arpCents[to] = 0; arpGain[to] = arpVel[to] = 1; seen[to] = v.age; }
        v.active = false;
    }
    void noteOff(int i) {
        if (clock - downAt[i] < (int64_t)(.001 * patch.sr) && (fingers() || taps.load(std::memory_order_relaxed))) { early[i] = anyEarly = true; return; }
        if (arp.was && !arpOn()) arpOff();
        if (isKey[i]) { // Hold keeps it in the arpeggio or the phrase
            const bool hold = chopsOn() ? chopLive.hold != 0 : norm[ArpHold] > .5f; keyDown[i] = false; if (!hold || songEnds.load(std::memory_order_relaxed)) arpForget(i);
            if (taps.load(std::memory_order_relaxed)) chordGone(i, hold); return; }
        if (!voices[i].active) return;
        if (voices[i].parked) { voices[i].active = false; alone(); return; }
        if (chords() && waiting(i)) { voices[i].orphan = true; return; }
        if (!giveBack(i)) voices[i].release();
    }
    // A quick tap can go down and up inside one audio block, with nothing rendered in between: the note was over before it had begun, and silent. It is as long as the shortest tap a finger makes, 20 ms:
    // on pianos, guitars and basses since 1.16, on every sound since 1.17. A project from before that stays silent there, so it plays as it did, until a preset is picked in it.
    bool fingers() const { const int f = familyOf(modelNow()); return f == FamPiano || f == FamGuitar; }
    void earlyOff() { anyEarly = false; for (int i = 0; i < kVoices; ++i) if (early[i]) { if (clock - downAt[i] < (int64_t)(.02 * patch.sr)) anyEarly = true; else { early[i] = false; noteOff(i); } } }
    void kill(int i) {
        early[i] = false; if (isKey[i] || arpSounds(i)) { isKey[i] = keyDown[i] = false; lay(i); arpTidy(); return; }
        if (voices[i].active && !voices[i].parked && !voices[i].releasing()) { if (chords() || voices[i].orphan) handOver(i); else giveBack(i); }
        lay(i); alone();
    }
    // MIDI's "all sound off", controller 120, which a panic button sends. Audio thread only. Every key, a strum, an arpeggio on Hold, a phrase, also one on Play, and what still echoes fades out within 5 ms, the way one
    // sound makes room for the next (see Change), and a key pressed after it plays (1.17).
    void silence() {
        hearStop(); chop = ChopRun{}; arp = Arp{}; for (int i = 0; i < kVoices; ++i) isKey[i] = keyDown[i] = early[i] = false;
        for (auto& v : voices) { if (!sounds || v.parked) v.active = false; else if (v.active) v.release(); }
        if (sounds) change.fetch_or(1, std::memory_order_acq_rel); else flush();
    }
    bool active(int i) const { return voices[i].active; }
    bool anyActive() const { for (auto& v : voices) if (v.active) return true; return false; }
    bool sounding() const { for (int i = 0; i < kSounding; ++i) if (voices[i].active) return true; return false; } // but for those that fade out because their place was taken
    bool ringing() const { return ringingNow.load(std::memory_order_relaxed); } // the same as of the last block, for the window's thread (1.18)
    bool played() const { return playedNow.load(std::memory_order_relaxed); } // somebody plays as of the last block: a key that is down, an arpeggio or a phrase on Hold, a phrase on Play. Not what only rings out, nor the browser's own notes (1.23)
    int performedStrings(int* out) const { int n = 0; for (int j = 0; j < kChopVoices; ++j) if (voices[kVoices + j].active && !voices[kVoices + j].releasing() && chopStr[j] > 0) out[n++] = chopStr[j]; return n; } // a performance's strings sounding now, 1 to 6 (1.12, tests)
    int phraseKeys(int* key, int* from) const { int n = 0; for (int j = 0; j < kChopVoices; ++j) if (voices[kVoices + j].active && !voices[kVoices + j].releasing()) { key[n] = (int)std::lround(chopTie[j].base / 100); from[n++] = chopTie[j].note; } return n; } // the keys a phrase sounds now, and which of yours each one follows (1.16, tests)
    long phraseStrokes() const { return chop.struck; } // how many a phrase has played since it was switched on (1.16, tests)
    bool footDown() const { return patch.pedal > .5f; } // yours, or a pianist's in a phrase (1.16)
    int voicedStrings() const { int n = 0; for (int g = 0; g < kGhosts; ++g) n += voices[kChopEnd + g].active && !voices[kChopEnd + g].releasing(); return n; } // the strummed chord's strings beyond the keys (1.12)
    void setInput(int i, const VoiceInput& in) { target[i] = in; }

    // Spread voices over several cores. Call from the window or host thread, never while rendering.
    void setMulticore(bool on) { if (on) workers.start(); else workers.stop(); multicore = on; }
    bool isMulticore() const { return multicore; }
    uint32_t sharedPieces() const { return shared; } // how many pieces of sound several cores have made together, for the tests

    // Overwrites L and R. Host values in setInput() are reached at the end of the call.
    void render(float* L, float* R, int n) {
        if (asleep() && chop.deck != kDeckPlay && chopVersion.load(std::memory_order_relaxed) == chopSeen && !hearNew.load(std::memory_order_relaxed) && !hearList.size()) { if (hostEnds.exchange(0)) hostStops.fetch_add(1, std::memory_order_relaxed); /* nothing to stop, and what starts next plays */ stepAt.store(-1, std::memory_order_relaxed); filterAt.store(0, std::memory_order_relaxed); ringingNow.store(false, std::memory_order_relaxed); playedNow.store(false, std::memory_order_relaxed); std::memset(L, 0, n * sizeof(float)); std::memset(R, 0, n * sizeof(float)); return; } // asleep: nothing playing, every tail finished
        const FlushDenormals guard;
        if (!waiting()) { chopTake(); hearTake(); }
        if (songFresh.exchange(false)) { const double off = transBeat - songAt; songOn = transPlaying; if (songOn) songAt += std::fabs(off) > .05 ? off : .1 * off; } // hosts round the position, so small differences are only leaned on
        if (const int left = hostEnds.load(std::memory_order_relaxed)) { if (left > n) hostEnds = left - n; else { hostEnds = 0; hostStops.fetch_add(1, std::memory_order_relaxed); if (chop.deck == kDeckPlay) { chop.deck = kDeckStop; chop.kept = -1; } hearStop(); if (taps.load(std::memory_order_relaxed)) for (int k = 0; k < kVoices; ++k) if (isKey[k] && !keyDown[k]) arpForget(k); } }
        if (const int left = songEnds.load(std::memory_order_relaxed)) { for (int k = 0; k < kVoices; ++k) if (isKey[k] && !keyDown[k]) arpForget(k); songEnds = std::max(0, left - n); }
        for (int pos = 0; pos < n;) { // the arpeggiator's steps and the phrases' notes fall on block edges, to the sample
            int m = turn(std::min(kBlock, n - pos)); if (!hearList.empty() && !waits) { hearDue(); m = std::min(m, hearWait()); }
            if ((arp.was || arpOn()) && !waits) { arpDue(); m = std::min(m, arpWait()); }
            if ((chop.was || chopsOn()) && !waits) { chopDue(); if (chop.was) chopFollow(); m = std::min(m, chopWait()); }
            block(L + pos, R + pos, m, n - pos); if (anyEarly) earlyOff(); if (arp.was) { arpMove(m); arpTidy(); }
            if (chop.was) chopMove(m);
            if (!hearList.empty()) hearPos += m * bpm / 60 / patch.sr;
            pos += m;
        }
        chopDeckNow.store(chop.deck, std::memory_order_relaxed); stepAt.store(stepOf(), std::memory_order_relaxed); filterAt.store(filterOf(), std::memory_order_relaxed); ringingNow.store(sounding(), std::memory_order_relaxed); playedNow.store(chop.deck == kDeckPlay || inHand(), std::memory_order_relaxed);
    }
    bool guitar() const { return guitarNow(); } // the sound is one of the guitars: phrases play as guitar performances
    // The note of a sequence or an arpeggio that voice i plays now, and which one it is (1.22): engine/PatternNotes.h listens to a pattern and writes it down.
    struct PatternNote { uint32_t age, plays; float cents, gain; bool tied; };
    bool patternNote(int i, PatternNote& n) const { const bool on = voices[i].patternNow(n.cents, n.gain, n.tied); n.age = voices[i].age; n.plays = voices[i].plays; if (arp.was) { n.gain = arpGain[i]; n.tied = arp.step.slide; } return on; }
    int tuning() const { return tuningNow(); } // 0 standard, 1 drop D, 2 DADGAD
    // The strings a phrase is played on (1.16): the instrument's own, as keys, so that a phrase stays where it has notes. The keys you play yourself always sound as pressed.
    ChopNeck neck() const {
        ChopNeck k; const int model = modelNow(); k.piano = pianoNow(); if (familyOf(model) != FamGuitar) return k;
        const int oct = std::min((int)std::lround(toReal(O1Oct, norm[O1Oct])), 2); const GuitarKind::Kind& K = GuitarKind::kind(model, oct < 2); k.bass = model == MBass; k.strings = k.bass ? 4 : K.strings; k.frets = GuitarKind::frets(model); k.six = K.strings == 6; // a phrase stays on a bass's four strings; the low B is for your own keys
        k.tuning = tuningNow();
        for (int s = 0; s < k.strings; ++s) { k.std[s] = (int)std::lround(K.open[s]) + 12 * (2 - oct); k.open[s] = (int)std::lround(Guitar::openOf(K, s, k.tuning)) + 12 * (2 - oct); } // an octave up (Osc 1's Octave at 3 or 4) the guitarist's hands stay where they are
        k.shape = k.six ? ((40 - (int)std::lround(K.open[0])) % 12 + 12) % 12 : 0;
        const int dist = (int)std::lround(toReal(DistType, norm[DistType])); const bool mild = dist == 0 || dist == 3 || dist == 4 || dist == 12 || dist == 13 || dist == 14 || dist == 18; k.hot = !k.bass && !mild && toReal(DistMix, norm[DistMix]) > .4f && toReal(DistDrive, norm[DistDrive]) > (dist == 19 ? .42f : .28f); // warmth, tape, a desk and a clean amp keep a chord clear
        k.low = k.hot && taps.load(std::memory_order_relaxed); // a project from before 1.17 keeps its riffs where they were
        return k;
    }

private:
    bool inHand() const { // see played(). The browser's notes are keys of its own; under one of them the player's come first (noteOn ends them)
        for (int i = 0; i < kVoices; ++i) { if (!isKey[i] && !(voices[i].active && !voices[i].releasing() && !voices[i].orphan)) continue; bool own = false; for (int k = 0; k < hearOns; ++k) own |= hearOn[k].voice == i; if (!own) return true; }
        return false;
    }
    int stepOf() const { // the arpeggiator has one place in the pattern; in Sequence every key has its own, and the newest one's counts
        if (norm[SeqOn] < .5f || chopsOn()) return -1; const int len = std::clamp((int)std::lround(toReal(SeqSteps, norm[SeqSteps])), 1, kSeqSteps); if (arpOn()) return arp.running && arp.at >= 0 ? (int)(arp.at % len) : -1;
        int k = -1; for (int i = 0; i < kVoices; ++i) if (voices[i].stepNow(len) >= 0 && (k < 0 || (int32_t)(voices[i].age - voices[k].age) > 0)) k = i; return k < 0 ? -1 : voices[k].stepNow(len);
    }
    float filterOf() const { // a key's or a phrase's; what is held comes before what only rings on
        int k = -1; for (int i = 0; i < kChopEnd; ++i) if (const Voice& v = voices[i]; v.filterNow() > 0) if (k < 0 || (v.releasing() == voices[k].releasing() ? (int32_t)(v.age - voices[k].age) > 0 : !v.releasing())) k = i;
        return k < 0 ? 0 : voices[k].filterNow();
    }
    // the newest key that is still held underneath gets the sound back
    bool giveBack(int i) {
        int under = -1; for (int k = 0; k < kVoices; ++k) if (k != i && voices[k].active && voices[k].parked && !isKey[k] && (under < 0 || voices[k].age > voices[under].age)) under = k;
        if (under < 0) return false;
        voices[under].takeOver(voices[i], target[under], ++counter, (int)toReal(VMode, norm[VMode]) == 1, norm[UPhase]); carry(under, i); own(under);
        lastPitch = target[under].pitchCents; voices[i].active = false; return true;
    }
    // What a voice last sounded with. One that began in this very block has not sounded yet and has only what it was asked for (1.17): until then two keys struck together in Mono faded in over the host's whole block, from the loudness of whatever that voice had played before.
    VoiceInput had(int i) const { if (seen[i] == voices[i].age || !taps.load(std::memory_order_relaxed)) return from[i]; return heard(i); }
    void carry(int to, int was) { const VoiceInput h = had(was); from[to] = target[to]; from[to].gainL = h.gainL; from[to].gainR = h.gainR; seen[to] = voices[to].age; brisk[to] = briskly(); }
    int briskly() const { return taps.load(std::memory_order_relaxed) ? (int)(.002 * patch.sr) : 0; } // how soon a note that takes over in Mono or Legato has its own loudness, in samples (1.17)


    // ---- Arpeggiator: the held keys take turns, one at a time, with the sequencer's steps as the rhythm. A step that is off
    // is a rest, its loudness is an accent, a slide ties it to the note before, and its pitch moves the note. Each key keeps
    // its own voice, silent (parked) while it waits; in Mono and Legato one note sounds and passes from key to key.
    bool arpOn() const { return !chopsOn() && norm[SeqOn] > .5f && norm[SeqMode] > .5f; }
    struct Arp { int solo = -1; bool was = false, running = false; double pos = 0, offAt = -1; long at = -1; int turn = 0, rep = 0, last = -1, lastSlot = -1, lastOct = 0, sounding[kVoices] = {}, sounds = 0; uint32_t sig = 0;
                 int rolls = 1, part = 0, lasts = 0, key[kVoices] = {}; float cents[kVoices] = {}; Step step; bool open = false; }; // rolls (1.17): how often this step is struck (0: the LFO has yet to say), which of its strokes sounds, and what it strikes; open: the next step slides out of it
    VoiceInput heard(int i) const { VoiceInput x = target[i]; x.pitchCents += arpCents[i]; x.gainL *= arpGain[i]; x.gainR *= arpGain[i]; x.velocity = std::min(1.f, x.velocity * arpVel[i]); if (arpOn()) x.step = 8 * (arpVel[i] - 1); return x; }
    bool arpSounds(int i) const { for (int j = 0; j < arp.sounds; ++j) if (arp.sounding[j] == i) return true; return false; }
    void arpKey(int i) {
        bool held3 = false; for (int k = 0; k < kVoices; ++k) held3 |= isKey[k] && keyDown[k];
        if (!held3 && (norm[ArpHold] > .5f || taps.load(std::memory_order_relaxed))) { for (int k = 0; k < kVoices; ++k) if (isKey[k]) arpForget(k); arpAnew(); } // a new chord replaces the held one, and since 1.17 also begins on its own first note without Hold
        if (!arp.running) { const Arp keep = arp; arp = Arp{}; arp.was = keep.was; arp.offAt = keep.offAt; arp.sounds = keep.sounds; std::copy(keep.sounding, keep.sounding + kVoices, arp.sounding); arp.running = true; } // the first key starts the pattern
        songEnds = 0; arp.was = true; isKey[i] = keyDown[i] = true; pressed[i] = counter; voices[i].wait(counter); own(i);
    }
    // The rhythm goes on, the turns begin with the new chord's own first note. A chord that comes a moment after the beat, up to 30 ms, takes the step that has just begun (1.17): until then a note of the old chord sounded through it.
    void arpAnew() {
        arp.turn = arp.rep = 0; arp.last = arp.lastSlot = -1; if (!taps.load(std::memory_order_relaxed) || arp.at < 0) return;
        if (arp.pos - arpStart(arp.at, toReal(SeqSwing, norm[SeqSwing]) * .01) < std::min(.5, .03 * patch.sr * arpRate())) --arp.at;
    }
    // Chords without a gap: a host may press the next one's keys before it lets the last one's go, both at the same moment, and a hand lets go a little later. With the last of the old keys the new chord is there alone (1.17).
    // On Hold only the same moment counts, because a key that is pressed while others are down joins them there.
    void chordGone(int i, bool hold) {
        const int64_t moment = hold ? 0 : (int64_t)(.03 * patch.sr); if (clock - downAt[i] <= moment) return;
        bool any = false; for (int k = 0; k < kVoices; ++k) if (isKey[k] && keyDown[k]) { if (clock - downAt[k] > moment) return; any = true; }
        if (!any) return;
        if (hold) for (int k = 0; k < kVoices; ++k) if (isKey[k] && !keyDown[k]) arpForget(k);
        if (arpOn() && arp.running && !(arp.lastSlot >= 0 && isKey[arp.lastSlot])) arpAnew();
    }
    void arpForget(int k) { isKey[k] = keyDown[k] = false; if (voices[k].active && voices[k].parked) voices[k].active = false; } // a sounding note still ends with its step
    static double arpStart(long k, double late) { return (double)k + ((k & 1) ? late : 0); } // swing holds back every second step
    double arpRate() const { return bpm / 60 * kPerBeat[std::clamp((int)toReal(SeqRate, norm[SeqRate]), 0, lastOf(SeqRate))] / patch.sr; } // steps per sample
    int arpWait() const {
        double t = 1e30; const double late = toReal(SeqSwing, norm[SeqSwing]) * .01; if (arp.running) t = arpStart(arp.at + 1, late); if (arp.offAt >= 0) t = std::min(t, arp.offAt);
        if (arp.running && arp.part + 1 < arp.rolls) t = std::min(t, arpRoll(arp.part + 1, late));
        const int wait = t > 1e29 ? kBlock : std::max(1, (int)std::min<double>(kBlock, std::ceil((t - arp.pos) / arpRate() - 1e-6))); return arp.running && !arp.rolls ? std::min(wait, kStep) : wait;
    }
    double arpRoll(int part, double late) const { return arpStart(arp.at, late) + ((arp.at & 1) ? 1 - late : 1 + late) * part / arp.rolls; } // when a stroke of this step begins
    bool rolling() const { for (int p : {L2To, L2To2, L3To, L3To2}) if ((int)toReal(p, norm[p]) == TRoll && toReal(p + 1, norm[p + 1]) != 0) return true; return false; }
    void arpGate(double late) { // when the stroke that sounds now ends
        const double gate = toReal(SeqGate, norm[SeqGate]) * .01, length = (arp.at & 1) ? 1 - late : 1 + late; const int rolls = std::max(1, arp.rolls);
        arp.offAt = (arp.open && arp.part == rolls - 1) || gate >= .999 ? -1 : arpStart(arp.at, late) + length * (arp.part + gate) / rolls;
    }
    void arpAgain(double late) { // a roll: what this step struck is struck again
        const bool mono = (int)toReal(VMode, norm[VMode]) != 0; if (!mono) arpRelease();
        for (int j = 0; j < arp.lasts; ++j) if (isKey[arp.key[j]] && voices[arp.key[j]].active) arpPlay(arp.key[j], arp.cents[j], arp.step, false, mono);
        arpGate(late);
    }
    void arpMove(int n) { if (arp.running || arp.offAt >= 0) arp.pos += n * arpRate(); }
    void arpRelease() { for (int j = 0; j < arp.sounds; ++j) { Voice& v = voices[arp.sounding[j]]; if (v.active && !v.parked && !v.releasing()) v.release(); } arp.sounds = 0; }
    void arpTidy() { // a key's voice waits silently once its note has faded
        for (int i = 0; i < kVoices; ++i) if (isKey[i] && !voices[i].active) voices[i].wait(voices[i].age);
        int k = 0; for (int j = 0; j < arp.sounds; ++j) { const int i = arp.sounding[j]; if (voices[i].active && !voices[i].parked) arp.sounding[k++] = i; } arp.sounds = k;
    }
    void join() { // keys already down join the arpeggio or the phrase, and their own notes fade out; a note whose key is already up ends
        for (int k = 0; k < kVoices; ++k) if (voices[k].active && !isKey[k]) {
            if (voices[k].orphan) { if (voices[k].parked) voices[k].active = false; else voices[k].release(); }
            else if (voices[k].parked || !voices[k].releasing()) { const uint32_t age = voices[k].age; lay(k); isKey[k] = keyDown[k] = true; pressed[k] = age; voices[k].wait(age); } }
    }
    void arpDue() {
        if (!arpOn()) { if (arp.was) arpOff(); return; }
        if (!arp.was && taps.load(std::memory_order_relaxed)) { join(); for (int k = 0; k < kVoices; ++k) arp.running |= isKey[k]; } // switched on under a chord (1.17): until then the chord droned on and the arpeggio waited for new keys
        arp.was = true; if (norm[ArpHold] < .5f) for (int k = 0; k < kVoices; ++k) if (isKey[k] && !keyDown[k]) arpForget(k); // Hold was switched off
        const double late = toReal(SeqSwing, norm[SeqSwing]) * .01;
        if (arp.offAt >= 0 && arp.pos >= arp.offAt - 1e-9) { arpRelease(); arp.offAt = -1; }
        if (arp.running && !arp.rolls && arp.pos > arpStart(arp.at, late)) { arp.rolls = patch.strokes(); arpGate(late); } // the LFOs have come to this step
        if (arp.running && arp.part + 1 < arp.rolls && arp.pos >= arpRoll(arp.part + 1, late) - 1e-9) { ++arp.part; arpAgain(late); }
        if (arp.running && arp.pos >= arpStart(arp.at + 1, late) - 1e-9) { ++arp.at; arpStep(late); }
    }
    void arpOff() { // back to the sequence, or off: keys still held play as plain notes
        const bool mono = (int)toReal(VMode, norm[VMode]) != 0; int newest = -1; for (int k = 0; k < kVoices; ++k) if (isKey[k] && keyDown[k] && (newest < 0 || pressed[k] > pressed[newest])) newest = k;
        for (int j = 0; j < arp.sounds; ++j) { const int k = arp.sounding[j]; if (!(isKey[k] && keyDown[k]) && voices[k].active && !voices[k].parked) voices[k].release(); } // notes of keys already let go
        for (int k = 0; k < kVoices; ++k) {
            arpCents[k] = 0; arpGain[k] = arpVel[k] = 1; if (!isKey[k]) continue; voices[k].solo = -1; const bool down2 = keyDown[k]; isKey[k] = keyDown[k] = false;
            if (!down2) { if (voices[k].parked) voices[k].active = false; else voices[k].release(); continue; }
            if (mono && k != newest) { lay(k); voices[k].wait(pressed[k]); continue; }
            if (taps.load(std::memory_order_relaxed) && (!voices[k].active || voices[k].releasing())) { lay(k); voices[k].parked = true; } // its note in the pattern is over, but the key is still down (1.17): it stayed silent
            if (voices[k].parked) { voices[k].start(target[k], ++counter, target[k].pitchCents, norm[UPhase]); voices[k].age = counter; own(k); }
        }
        arp = Arp{};
    }
    void arpStep(double late) {
        int key[kVoices], n = 0; const int order = (int)toReal(ArpOrder, norm[ArpOrder]);
        for (int k = 0; k < kVoices; ++k) if (isKey[k] && voices[k].active) { int j = n++; for (; j > 0 && (order == ArpPlayed ? pressed[key[j - 1]] > pressed[k] : target[key[j - 1]].pitchCents > target[k].pitchCents || (target[key[j - 1]].pitchCents == target[k].pitchCents && pressed[key[j - 1]] > pressed[k])); --j) key[j] = key[j - 1]; key[j] = k; }
        if (!n) { arpRelease(); arp.running = false; arp.offAt = -1; return; } // nothing held: the next key starts over
        const int len = std::clamp((int)std::lround(toReal(SeqSteps, norm[SeqSteps])), 1, kSeqSteps), octs = std::clamp((int)std::lround(toReal(ArpOctaves, norm[ArpOctaves])), 1, 4), reps = std::clamp((int)std::lround(toReal(ArpRepeat, norm[ArpRepeat])), 1, 4);
        Step s = step((int)(arp.at % len)), next = step((int)((arp.at + 1) % len));
        if (const int every = kFillBars[(int)toReal(SeqFill, norm[SeqFill])]) { // 1.17: the same fills as in a sequence
            const int per = kPerBeat[std::clamp((int)toReal(SeqRate, norm[SeqRate]), 0, lastOf(SeqRate))]; Step all[kSeqSteps]; for (int i = 0; i < kSeqSteps; ++i) all[i] = step(i);
            const long g = songOn ? std::lround((songAt + songLoops) * per - (arp.pos - arp.at)) : arp.at; s = filled(all, len, arp.at, g, per, every); next = filled(all, len, arp.at + 1, g + 1, per, every);
        }
        arp.solo = !s.on || s.same ? arp.solo : nextSolo();
        arp.part = 0; arp.rolls = s.on && !s.same && rolling() ? 0 : 1; arp.open = next.on && next.slide;
        if (!s.on) { arpRelease(); arp.offAt = -1; return; }
        if (s.same && arp.sounds > 0) { arpGate(late); return; } // the second half of a fill's note: it goes on, and the next key waits for the next note
        arp.step = s; arp.lasts = 0;
        const bool mono = (int)toReal(VMode, norm[VMode]) != 0, tie = s.slide && arp.sounds > 0;
        const float cents = 100.f * s.semi;
        uint32_t sig = 2166136261u; for (int j = 0; j < n; ++j) sig = (sig ^ (uint32_t)key[j]) * 16777619u;
        if (order == ArpChord) { // every key at once, an octave higher on each pass
            const int o = arp.turn % octs; if (++arp.rep >= reps) { arp.rep = 0; ++arp.turn; }
            if (!mono && !tie) arpRelease();
            for (int j = 0; j < (mono ? 1 : n); ++j) { arp.key[j] = key[j]; arp.cents[j] = cents + 1200.f * o; arp.lasts = j + 1; arpPlay(key[j], arp.cents[j], s, tie, mono); }
        } else {
            const int m = n * octs, period = order == ArpUpDown || order == ArpDownUp ? std::max(1, 2 * m - 2) : m;
            auto element = [&](int j) { j %= period; switch (order) {
                case ArpDown: return m - 1 - j;
                case ArpUpDown: return j < m ? j : 2 * m - 2 - j;
                case ArpDownUp: return j < m ? m - 1 - j : j - m + 1;
                case ArpIn: return j & 1 ? m - 1 - j / 2 : j / 2;
                case ArpOut: { const int r = m - 1 - j; return r & 1 ? m - 1 - r / 2 : r / 2; }
                default: return j; } };
            int e;
            if (arp.rep > 0 && arp.lastSlot >= 0 && isKey[arp.lastSlot] && arp.lastOct < octs) { e = -1; for (int j = 0; j < n; ++j) if (key[j] == arp.lastSlot) e = arp.lastOct * n + j; if (e < 0) arp.rep = 0; } else e = -1, arp.rep = 0;
            if (e < 0) {
                if (order == ArpRandom) { e = (int)((.5f + .4999f * dice.bi()) * m); if (m > 1 && e == arp.lastOct * n + std::max(0, (int)(std::find(key, key + n, arp.lastSlot) - key)) && arp.lastSlot >= 0) e = (e + 1 + (int)((.5f + .4999f * dice.bi()) * (m - 1))) % m; }
                else {
                    int j = arp.last + 1;
                    if (sig != arp.sig && arp.lastSlot >= 0) for (int t = 0; t < period; ++t) { const int x = element(t); if (key[x % n] == arp.lastSlot && x / n == arp.lastOct) { j = t + 1; break; } } // keys changed: go on from the note just played
                    arp.last = j % period; e = element(arp.last);
                }
            }
            if (++arp.rep >= reps) arp.rep = 0;
            arp.lastSlot = key[e % n]; arp.lastOct = e / n;
            if (!mono && !tie) arpRelease();
            arp.key[0] = key[e % n]; arp.cents[0] = cents + 1200.f * (e / n); arp.lasts = 1; arpPlay(key[e % n], arp.cents[0], s, tie, mono);
        }
        arp.sig = sig; arpGate(late);
    }
    // Rotate (1.23): whose turn it is, of the oscillators and the sub that have a level. An instrument in place of Osc 1 plays every note, so it takes no turn. -1: all of them.
    int nextSolo() const {
        if (norm[ArpRotate] < .5f) return -1; int there[kOscs + 1], n = 0; for (int o = 0; o < kOscs; ++o) if (toReal(kOsc[o].level, norm[kOsc[o].level]) > 0 && !(o == 0 && toReal(InsModel, norm[InsModel]) >= .5f)) there[n++] = o; if (toReal(SubLevel, norm[SubLevel]) > 0) there[n++] = kOscs;
        if (n < 2) return -1; for (int i = 0; i < n; ++i) if (there[i] > arp.solo) return there[i]; return there[0];
    }
    void arpPlay(int k, float cents, const Step& s, bool tie, bool mono) {
        int prev = -1; for (int j = 0; j < kVoices; ++j) if (voices[j].active && !voices[j].parked && (prev < 0 || voices[j].age > voices[prev].age)) prev = j;
        arpCents[k] = cents; arpGain[k] = .25f + .9375f * s.vel; arpVel[k] = .5f + .625f * s.vel; ++counter;
        const VoiceInput in = heard(k); const float lock = norm[UPhase];
        if (prev >= 0 && (mono || tie)) { // the sounding note carries on in this key's voice
            const float was = voices[prev].pitchNow(); const Voice old = voices[prev];
            voices[k].takeOver(old, in, counter, mono && !tie && (int)toReal(VMode, norm[VMode]) == 1, lock);
            if (tie) { voices[k].slideFrom(was - in.pitchCents); from[k] = in; from[k].gainL = from[prev].gainL; from[k].gainR = from[prev].gainR; seen[k] = counter; brisk[k] = briskly(); }
            if (prev != k) { if (isKey[prev]) voices[prev].wait(voices[prev].age); else voices[prev].active = false; }
        } else if (voices[k].active && !voices[k].parked) { const Voice old = voices[k]; voices[k].takeOver(old, in, counter, true, lock); } // still ringing: struck again
        else voices[k].start(in, counter, haveLast ? lastPitch : in.pitchCents, lock);
        voices[k].solo = (int8_t)arp.solo; if (!tie && slidesOnly()) voices[k].arrive();
        voices[k].age = counter; own(k); lastPitch = in.pitchCents; haveLast = true;
        if (norm[MMode] < .75f) bank.trigger();
        if (!arpSounds(k)) arp.sounding[arp.sounds++] = k;
    }

    // ---- Axechops: held keys wait silently as with the arpeggiator; the phrase plays in voices of its own, from the lowest
    // held key (or the chosen key), on the song's beat while the host plays and from its first note otherwise.
    bool chopsOn() const { return chopLive.on != 0; }
    // ---- the browser's phrase (see hear())
    void hearTake() {
        if (!hearNew.load(std::memory_order_relaxed) || hearBusy.exchange(true, std::memory_order_acquire)) return;
        hearList.swap(hearAsk); hearNew.store(false, std::memory_order_relaxed); hearBusy.store(false, std::memory_order_release); // the old list is freed by the window's thread
        hearStop(); hearPos = 0; hearNext = 0; hearNow.store(!hearList.empty(), std::memory_order_relaxed);
    }
    void hearOff(int v) { noteOff(v); if (isKey[v] && !keyDown[v]) arpForget(v); } // Hold is for the player's keys: until 1.23 it kept a browser's note, too, which played on for good and silenced the clicks after it
    void hearStop() { inHear = true; for (int k = 0; k < hearOns; ++k) hearOff(hearOn[k].voice); inHear = false; hearOns = 0; if (hearNext < hearList.size()) hearNext = hearList.size(); }
    void hearDue() {
        constexpr double e = 1e-9; inHear = true;
        for (int k = 0; k < hearOns;) if (hearOn[k].end <= hearPos + e) { hearOff(hearOn[k].voice); hearOn[k] = hearOn[--hearOns]; } else ++k;
        for (; hearNext < hearList.size() && hearList[hearNext].at <= hearPos + e; ++hearNext) {
            const HearNote& h = hearList[hearNext]; VoiceInput in = deckIn; const float vel = std::clamp(h.vel, .05f, 1.f), d = deckIn.velocity, g = (.15f + .65f * vel * vel) / (.15f + .65f * d * d); in.pitchCents = 100.f * h.note; in.velocity = vel; in.gainL *= g; in.gainR *= g; // as loud as this host plays that velocity
            int v = noteOn(in); if (v < 0) { kill(quietest()); v = noteOn(in); } if (v < 0) continue;
            if (hearOns < kHearMost) hearOn[hearOns++] = {v, h.at + std::max(h.len, 1 / 96.)}; else hearOff(v);
        }
        inHear = false;
        if (hearNext >= hearList.size() && !hearOns) { hearList.clear(); hearNow.store(false, std::memory_order_relaxed); }
    }
    int hearWait() const {
        double t = 1e30; if (hearNext < hearList.size()) t = hearList[hearNext].at; for (int k = 0; k < hearOns; ++k) t = std::min(t, hearOn[k].end);
        const double rate = bpm / 60 / patch.sr; return t > 1e29 ? kBlock : std::max(1, (int)std::min<double>(kBlock, std::ceil((t - hearPos) / rate - 1e-6)));
    }
    static constexpr int kHearMost = 32; struct HearOn { int voice; double end; };
    std::vector<HearNote> hearAsk, hearList; std::atomic<bool> hearBusy{false}, hearNew{false}, hearNow{false}; bool inHear = false; double hearPos = 0; size_t hearNext = 0; HearOn hearOn[kHearMost] = {}; int hearOns = 0;

    void chopTake() { // the window's choices, and the song position
        if (chopVersion.load(std::memory_order_relaxed) != chopSeen && !chopBusy.exchange(true, std::memory_order_acquire)) {
            const ChopSettings was = chopLive; chopLive = chopShared; const int ask = chopAsk; chopAsk = 0; chopSeen = chopVersion.load(std::memory_order_relaxed); chopBusy.store(false, std::memory_order_release);
            if (std::memcmp(&was, &chopLive, offsetof(ChopSettings, genre))) { // anything that changes the notes: the pass is built again where it is
                chop.loop = LONG_MIN;
                if (was.chop != chopLive.chop || was.speed != chopLive.speed) { chop.done = -1; if (chop.synced) chopJump(chop.beat + chop.origin); else chopRestart(); chop.kept = -1; } // another phrase starts from its beginning, unless the song says where
            }
            if (ask == 1 + kDeckPlay) { chop.deck = kDeckPlay; hostEnds = 0; } else if (ask == 1 + kDeckPause) { if (chop.deck == kDeckPlay) chop.deck = kDeckPause; } else if (ask) { chop.deck = kDeckStop; chop.kept = -1; }
        }
        if (chopAgain.exchange(false) && !chop.synced) { chop.done = -1; chopRestart(); }
        if (transFresh.exchange(false)) {
            if (!transPlaying) chop.synced = false;
            else { const double b = transBeat - chop.origin; if (!chop.synced || std::fabs(b - chop.beat) > .25) chopJump(transBeat); else chop.beat = b; chop.synced = true; }
        }
    }
    // A phrase keeps to the song. A lick (1.16) starts where its key was pressed, on the nearest sixteenth, as a sung line would; chords played back to back carry it on.
    bool lickNow() const { return chopIsLick(chopLive.chop); }
    bool pianoNow() const { const int f = familyOf(modelNow()); return f == FamPiano || f == FamEPiano; }
    bool pianistNow() const { return !guitarNow() && (chopByPiano(chopLive.chop) || chopOnPiano(chopLive, pianoNow(), norm[Variance])); } // two hands and the pedal: a piano part, or any phrase on a piano (1.16)
    bool bassNow() const { return !guitarNow() && kChops[std::clamp((int)chopLive.chop, 0, kNumChops - 1)].role == 0; } // a bass phrase on a synth sound,
    bool bassistNow() const { return bassNow() && !pianistNow() && chopOnKeys(chopLive, norm[Variance]); } // and a player on the keys (1.16)
    bool handsNow() const { return lickNow() || (!kChops[std::clamp((int)chopLive.chop, 0, kNumChops - 1)].play && !chop.neck.bass); } // a lick, or a phrase that got a guitarist's hands (1.16)
    void chopJump(double song) { chopRelease(); chopFrom(song); chop.left = -1e9; }
    void chopFrom(double song) { chop.origin = lickNow() ? std::round(song * 4) / 4 : 0; chop.take = std::max(0l, std::lround(chop.origin / 4)); /* the same place in a song is always played the same */ chop.beat = song - chop.origin; chop.loop = LONG_MIN; chop.fresh = lickNow(); }
    // Without a song to follow, a phrase starts at its first note, so a key sounds at once even when the phrase opens with a rest.
    // Builds the first pass and leaves it ready to play from that note.
    void chopBuild(long loop) { chop.vary = norm[Variance]; chop.player = bassistNow(); chop.pianist = pianistNow(); chop.hand = chop.player ? std::min(1.f, 2 * chopKeysVary(chopLive, chop.vary)) : 0; chop.loose = chop.vary == .5f ? 1.f : .35f + 1.3f * chop.vary; chop.neck = neck(); chop.builtPc = chop.rootPc; chop.builtMinor = chop.minor; chop.builtHeld = lickNow() ? chop.held : 1; const bool g = chop.neck.strings > 0; const long pass = loop + (g || pianistNow() || chop.player ? chop.take * (lickNow() ? 1 : 8) : 0); /* eight, so that a phrase starts on the first of its four bars and Flair keeps its count */ chop.count = buildChopPass(chopLive, pass, chopPass, kChopMost, g, chop.rootPc, norm[Ins5], norm[Ins1] < .5f, chop.neck.tuning, &chop.neck, chop.minor, chop.builtHeld, chop.vary); chop.usual = chopUsual(chopPass, chop.count); chopRound.store((int)pass, std::memory_order_relaxed); chop.throws = false; if (lickNow()) for (int i = 0; i < chop.count; ++i) chop.throws |= chopPass[i].how >> 7 != 0; if (!chop.throws) fx.sendTo = 1; }
    double chopFirst() { chop.take = chop.done + 1; chopBuild(0); chop.loop = 0; chop.next = 0; int i = 0; while (i + 1 < chop.count && chopPass[i].str == kChopFoot) ++i; /* a key sounds at once, whatever the pedal does before it */ return chop.count ? chopPass[i].at : 0; }
    void chopRestart() { chopRelease(); chop.beat = chopFirst(); chop.kept = -1; }
    void chopKey(int i) {
        if (chopLive.hold) { bool down2 = false; for (int k = 0; k < kVoices; ++k) down2 |= isKey[k] && keyDown[k]; if (!down2) for (int k = 0; k < kVoices; ++k) if (isKey[k]) arpForget(k); } // a new chord replaces the held one
        songEnds = 0; isKey[i] = keyDown[i] = true; pressed[i] = counter; voices[i].wait(counter); own(i);
    }
    void chopRelease() { chop.foot = -1; for (int j = 0; j < chop.sounds; ++j) { Voice& v = voices[chop.sound[j]]; if (v.active && !v.parked && !v.releasing()) v.release(); } chop.sounds = 0; chop.line = -1; }
    void chopOff() { chopRelease(); chop = ChopRun{}; chopAt = -1; fx.sendTo = 1; if (!arpOn()) { arp.was = true; arpOff(); } } // keys still held play as plain notes, or go to the arpeggiator
    void chopDue() {
        if (!chopsOn()) { if (chop.was) chopOff(); return; }
        if (!chop.was) join();
        chop.was = true;
        if (!chopLive.hold) for (int k = 0; k < kVoices; ++k) if (isKey[k] && !keyDown[k]) arpForget(k); // Hold was switched off
        int low = -1, n = 0; for (int k = 0; k < kVoices; ++k) if (isKey[k] && voices[k].active) { // each key counts by the note it was pressed as, so a slide or a bend moves the phrase instead of changing its key
            if (keyNoteAge[k] != voices[k].age) { keyNote[k] = (int)std::lround(target[k].pitchCents / 100); keyNoteAge[k] = voices[k].age; }
            ++n; if (low < 0 || keyNote[k] < keyNote[low]) low = k; }
        { int k = 0; for (int j = 0; j < chop.sounds; ++j) { const int v = chop.sound[j]; if (voices[v].active && !voices[v].parked) { chop.sound[k] = v; chop.ends[k++] = chop.ends[j]; } } chop.sounds = k; if (chop.line >= 0 && !voices[chop.line].active) chop.line = -1; }
        const double len = chopPassBeats(chopLive, guitarNow());
        if (!n && chop.deck != kDeckPlay) { // nothing holds it: it stops, and after Pause remembers where
            if (chop.running && chop.deck == kDeckPause && !chop.synced) chop.kept = chop.beat;
            if (chop.running && chop.synced) chop.left = chop.beat + chop.origin;
            chopRelease(); chop.running = false; chopAt = chop.deck == kDeckPause && chop.kept >= 0 ? (float)(chop.kept - std::floor(chop.kept / len) * len) : -1.f; return; }
        const int lowNote = n ? keyNote[low] : 60; chop.keyVoice = low; chop.keyNote = lowNote; // Play with no key: the chosen key, or A, and a lick the key it was written in, as a click on it does (1.16)
        chop.rootPc = chopLive.key >= 0 ? chopLive.key : n ? ((lowNote % 12) + 12) % 12 : lickNow() ? kChops[std::clamp((int)chopLive.chop, 0, kNumChops - 1)].root : 9;
        chop.minor = -1; chop.held = 1; const bool finds = lickNow() && chopLive.key < 0; // a lick finds the chord you hold, whichever way up you play it (1.16)
        for (int k = 0; k < kVoices; ++k) if (isKey[k] && voices[k].active && k != low) { const int d = ((keyNote[k] - lowNote) % 12 + 12) % 12; chop.held |= 1u << d; if (d == 3) chop.minor = 1; else if (d == 4 && chop.minor < 0) chop.minor = 0; }
        if (finds) { const int up = chopChordRoot(chop.held); if (up) { chop.held = chopFrom12(chop.held, up); chop.rootPc = (chop.rootPc + up) % 12; } chop.minor = chop.held >> 4 & 1 ? 0 : chop.held >> 3 & 1 ? 1 : -1; }
        if (!chop.running) { chop.running = true; chop.loop = LONG_MIN; if (chop.synced && lickNow()) { const double song = chop.beat + chop.origin; if (song < chop.left || song > chop.left + .13) chopFrom(song); else chop.back = true; }
            if (!chop.synced) chop.beat = !n && chop.kept >= 0 ? chop.kept : chopFirst(); chop.kept = -1; } // a key always starts at the first note; Play goes on where Pause left it
        for (int j = 0; j < chop.sounds;) if (chop.ends[j] <= chop.beat + 1e-6) { Voice& v = voices[chop.sound[j]]; if (!v.releasing()) v.release(); if (chop.sound[j] == chop.line) chop.line = -1; chop.sound[j] = chop.sound[chop.sounds - 1]; chop.ends[j] = chop.ends[--chop.sounds]; } else ++j;
        for (int guard = 0; guard < 4 * kChopMost; ++guard) {
            long L = (long)std::floor((chop.beat + 1e-6) / len); if (L < 0 && lickNow()) L = 0; // a lick whose key came early waits for its sixteenth
            const bool begun = chop.loop != LONG_MIN; if (begun && L == chop.loop - 1 && chop.beat > chop.loop * len - .02) L = chop.loop; const double pos = chop.beat - L * len; // the host's clock a hair behind ours: the round that has begun goes on
            const bool hands = guitarNow() || pianistNow(), moved = hands && (chop.builtPc != chop.rootPc || chop.builtMinor != chop.minor || chop.builtHeld != (lickNow() ? chop.held : 1));
            if (L != chop.loop || moved || (hands && !(chop.neck == neck())) || (chop.vary != norm[Variance] && (hands || bassNow() || pianoNow()) && chopBetween(pos, len))) { const double late = chop.back ? .14 : .06 * bpm / 60; const bool turn = hands && (chop.back || (moved && L == chop.loop)); chop.back = false; const bool on = begun && L == chop.loop + 1 && pos < .02; /* the phrase starts over: the line falls between two samples, and until 1.15 its first note was lost there in every other round */ chopBuild(L); chop.loop = L; chop.next = 0; while (!chop.fresh && !on && chop.next < chop.count && chopPass[chop.next].at < pos - 1e-6) ++chop.next; chop.fresh = false; if (turn) chopTurn(pos, L * len, late); } // on a guitar the hands follow the key, the held chord and the instrument as they change
            if (chop.next < chop.count && chopPass[chop.next].at <= pos + 1e-6) { chopPlay(chopPass[chop.next], L * len); ++chop.next; ++chop.struck; continue; }
            break;
        }
        if (!chop.synced) chop.done = chop.take + chop.loop;
        strumAssign(); chopExpress(); // a guitar's chord in the phrase gets its strings one after the other before the voices play; bends and vibrato move (1.12)
        chopAt.store((float)(chop.beat - chop.loop * len), std::memory_order_relaxed);
    }
    // Each phrase note follows the key it came from while the host changes that key: its bend (FL's slides and per-note pitch,
    // VST3 tuning), Mod X and Y, volume and pan. A note whose key has gone keeps what it had.
    void chopFollow() {
        for (int j = 0; j < kChopVoices; ++j) {
            const int v = kVoices + j; const ChopTie& t = chopTie[j];
            if (!voices[v].active || t.key < 0 || !voices[t.key].active || voices[t.key].age != t.age) continue;
            VoiceInput in = target[t.key]; in.pitchCents = t.base + in.pitchCents - 100.f * t.note; in.velocity = t.vel; in.step = t.step; in.modX += t.touch; in.gainL *= t.gain; in.gainR *= t.gain; target[v] = in;
        }
    }
    double chopRate() const { return bpm / 60 / patch.sr; } // beats per sample
    // Well between two strokes: the Variance knob moves every stroke a little, and none may be lost or played twice for it.
    bool chopBetween(double pos, double len) const { const double a = chop.next > 0 && chop.next <= chop.count ? chopPass[chop.next - 1].at : 0, b = chop.next < chop.count ? chopPass[chop.next].at : len, g = .3 * (b - a); return pos - a > g && b - pos > g; }
    int chopWait() const {
        if (!chop.running || chop.loop == LONG_MIN) return kBlock;
        const double len = chopPassBeats(chopLive, guitarNow()); double t = chop.next < chop.count ? chop.loop * len + chopPass[chop.next].at : (chop.loop + 1) * len;
        for (int j = 0; j < chop.sounds; ++j) t = std::min(t, chop.ends[j]);
        return std::max(1, (int)std::min<double>(kBlock, std::ceil((t - chop.beat) / chopRate() - 1e-6)));
    }
    void chopMove(int n) { chop.beat += n * chopRate(); }
    // The chord changes in the middle of a phrase (1.16). A hand that changes it a little after the beat gets that beat's stroke in the new chord, and where the next stroke is far off the last one comes again: until 1.15 the old chord rang on, for up to a bar.
    // What both chords have in common goes on sounding, so the keys of a chord, which no hand presses at one instant, make one stroke. A pianist lifts the pedal, and strikes the bass again too. `late`: how far back a stroke was only just missed, in beats.
    void chopTurn(double pos, double passStart, double late) {
        const bool piano = pianistNow(); int last = -1, bass = -1; auto silent = [](const ChopNote& x) { return x.str == kChopFoot || (x.str && chopKind(x) == kPlayChk); };
        for (int i = 0; i < chop.next; ++i) { const ChopNote& x = chopPass[i]; if (silent(x)) continue; if (last < 0 || x.at >= chopPass[last].at) last = i; if (piano && x.how == kLeftHand && x.at + x.len > pos + .5 && (bass < 0 || x.key < chopPass[bass].key)) bass = i; }
        if (last < 0) { if (piano) chopRelease(); return; }
        const double at = chopPass[last].at, stop = at + chopPass[last].len, ahead = (chop.next < chop.count ? (double)chopPass[chop.next].at : chopPassBeats(chopLive, guitarNow())) - pos, from = at - .05 * bpm / 60; const bool again = pos - at < late || (ahead > .5 && stop > pos + .5); if (!again && !piano) return;
        auto wanted = [&](int i) { const ChopNote& x = chopPass[i]; return !silent(x) && x.key >= 0 && x.at + x.len > pos && (i == bass || (again && x.at > from)); }; auto sung = [&](int j) { return (int)std::lround(chopTie[chop.sound[j] - kVoices].base / 100); }; const int sounds = chop.sounds; bool held[kChopVoices] = {}; int strike[kChopVoices], count = 0;
        for (int j = 0; j < sounds; ++j) { Voice& v = voices[chop.sound[j]]; for (int i = 0; i < chop.next && !held[j]; ++i) held[j] = wanted(i) && chopPass[i].key == sung(j) && v.active && !v.releasing(); if (held[j]) chop.ends[j] = 0; else if (v.active && !v.parked && !v.releasing()) v.release(); }
        for (int i = 0; i < chop.next; ++i) { const ChopNote& x = chopPass[i]; if (x.str == kChopFoot && x.at + x.len > pos) chop.foot = passStart + x.at + x.len; if (!wanted(i)) continue; const double end = passStart + x.at + x.len; bool on = false; for (int j = 0; j < sounds; ++j) if (held[j] && sung(j) == x.key) { on = true; chop.ends[j] = std::max(chop.ends[j], end); ChopTie& t = chopTie[chop.sound[j] - kVoices]; t.key = chop.keyVoice; t.note = chop.keyNote; t.age = t.key >= 0 ? voices[t.key].age : 0; if (!piano) chopStr[chop.sound[j] - kVoices] = x.str; } // it follows the new key's bends now, and rings on the string where the new chord has it
            if (!on && count < kChopVoices) strike[count++] = i; }
        for (int k = 0; k < count; ++k) { ChopNote x = chopPass[strike[k]]; x.len = (float)(x.at + x.len - pos); x.at = (float)pos; chopPlay(x, passStart); }
    }
    void chopPlay(const ChopNote& x, double passStart) {
        if (x.str == kChopFoot) { chop.foot = passStart + x.at + x.len; return; } // the sustain pedal, for as long
        if (x.str && (chopKind(x) != kPlayPick || (int)toReal(VMode, norm[VMode]) == 0 || !chop.neck.bass)) { chopPerform(x, passStart); return; } // a bass line's notes too (1.16), except on a bass that glides from one to the next
        const ChopInfo& info = kChops[std::clamp((int)chopLive.chop, 0, kNumChops - 1)]; const int mode = (int)toReal(VMode, norm[VMode]);
        const int note = x.key >= 0 ? x.key : std::clamp(chopRootNote(info.role, chop.rootPc) + 12 * chopLive.octave + chopSemis(x.deg, chopScaleFor(chopLive, info.scale, chop.minor), x.alt), 12, 120);
        const int key = chop.keyVoice; VoiceInput in = key >= 0 ? (VoiceInput)target[key] : deckIn; const float g = .4f + .6f * x.vel + chop.hand * (.26f * x.vel - .16f); // no key: Play's own; a hand on a synth's keys is heard in how loud each one is
        in.pitchCents = 100.f * note + (key >= 0 ? in.pitchCents - 100.f * chop.keyNote : 0); in.velocity = x.vel; in.gainL *= g; in.gainR *= g; // the key's bend (a slide, fine pitch) comes along
        const float touch = chop.player ? x.reach / 256.f : 0; in.modX += touch; // a synth bass under a hand: no two notes equally bright (1.16)
        in.step = std::clamp((x.vel - chop.usual) / .13f, 0.f, 1.f); // the Acid filter's accents (1.17): the notes that are louder than most of the phrase. Phrases are written loud, so by velocity alone most of their notes would be accents
        const double end = passStart + x.at + x.len; const float lock = norm[UPhase]; ++counter;
        const int prev = chop.line >= 0 && voices[chop.line].active && !voices[chop.line].parked ? chop.line : -1; const bool overlap = prev >= 0 && !voices[prev].releasing();
        int v = -1;
        const bool line = (chopLine(info.role) && !chop.pianist) || mode != 0; /* every key a pianist plays is struck */
        if (line && prev >= 0 && (overlap || mode != 0)) { // one line: the note before carries on, gliding or slurred
            v = prev; const Voice old = voices[v]; voices[v].takeOver(old, in, counter, mode == 1 && !overlap, lock);
            for (int j = 0; j < chop.sounds; ++j) if (chop.sound[j] == v) { chop.sound[j] = chop.sound[--chop.sounds]; chop.ends[j] = chop.ends[chop.sounds]; break; }
        } else {
            v = room(kVoices, kChopEnd);
            for (int j = 0; j < chop.sounds; ++j) if (chop.sound[j] == v) { chop.sound[j] = chop.sound[--chop.sounds]; chop.ends[j] = chop.ends[chop.sounds]; break; }
            voices[v].start(in, counter, haveLast ? lastPitch : in.pitchCents, lock);
            strumPending[v] = strums(); // a guitar's chord in a phrase is strummed too (1.12)
        }
        if (!overlap && slidesOnly()) voices[v].arrive();
        target[v] = in; from[v] = in; arpCents[v] = 0; arpGain[v] = arpVel[v] = 1; voices[v].age = counter; own(v); lastPitch = in.pitchCents; haveLast = true;
        chopTie[v - kVoices] = {key, chop.keyNote, key >= 0 ? voices[key].age : 0, 100.f * note, g, x.vel, touch, in.step};
        if (norm[MMode] < .75f) bank.trigger();
        if (chop.sounds < kChopVoices) { chop.sound[chop.sounds] = v; chop.ends[chop.sounds++] = end; }
        if (line) chop.line = v;
    }

    bool guitarNow() const { return familyOf(modelNow()) == FamGuitar; }
    bool strums() const { return norm[Ins6] > .005f && guitarNow() && modelNow() != MBass; } // the bass has Low where the guitars have Strum
    int tuningNow() const { return std::clamp((int)std::lround(toReal(Tuning, norm[Tuning])), 0, 2); } // the six-string guitars' tuning (1.13)
    int modelNow() const { return (int)std::lround(norm[InsModel] * (kNumInstruments - 1)); }
    // A guitar performance's note (1.12, dev/GUITAR.md): the string and the fret as written, the capo for the key, the stroke's own
    // timing, loudness and palm; a hammer-on, pull-off or slide changes the note that rings on the string; a bend and a held note's
    // vibrato go through chopExpress() every block.
    void chopPerform(const ChopNote& x, double passStart) {
        const int model = modelNow(); if (familyOf(model) != FamGuitar) return;
        const ChopInfo& info = kChops[std::clamp((int)chopLive.chop, 0, kNumChops - 1)]; const GuitarKind::Kind& K = GuitarKind::kind(model, toReal(O1Oct, norm[O1Oct]) < 1.5f);
        const int s = x.str - 1, kind = chopKind(x), bits = x.how >> 3 & 3, stagger = x.how >> 5 & 3; if (s < 0 || s > 5 || x.key < 0) return;
        const bool six = s < K.strings; const int note = std::clamp((int)x.key, 12, 120); // the pass has put the note on the instrument's strings (chopOnNeck)
        const int key = chop.keyVoice; VoiceInput in = key >= 0 ? (VoiceInput)target[key] : deckIn; const float g = .4f + .6f * x.vel; // no key: Play's own
        in.pitchCents = 100.f * note + (key >= 0 ? in.pitchCents - 100.f * chop.keyNote : 0); in.velocity = x.vel; in.gainL *= g; in.gainR *= g;
        const double end = passStart + x.at + x.len; const float lock = norm[UPhase], human = norm[Ins5] * 2 * chop.vary; ++counter; const float dice = rng.bi(), dice2 = rng.bi();
        auto drop = [&](int c) { for (int j = 0; j < chop.sounds; ++j) if (chop.sound[j] == c) { chop.sound[j] = chop.sound[--chop.sounds]; chop.ends[j] = chop.ends[chop.sounds]; break; } };
        int v = -1;
        if (kind == kPlayHammer || kind == kPlaySlide) for (int j = 0; j < chop.sounds; ++j) { const int c = chop.sound[j]; if (chopStr[c - kVoices] == x.str && voices[c].active && !voices[c].parked && !voices[c].releasing() && (v < 0 || voices[c].age > voices[v].age)) v = c; }
        if (v >= 0) { // the note changes under the hand: a hammer-on or pull-off jumps, a slide takes its time and squeaks along a wound string
            const Voice old = voices[v]; const float frets = std::fabs(in.pitchCents - old.pitchNow()) / 100; drop(v);
            voices[v].takeOver(old, in, counter, false, lock); voices[v].playAs(-1, false, kind == kPlaySlide ? 40 + 18 * std::min(frets, 7.f) : 3);
        } else {
            v = room(kVoices, kChopEnd);
            drop(v); voices[v].start(in, counter, in.pitchCents, lock); strumPending[v] = false; chopStr[v - kVoices] = x.str;
            if (chop.throws) fx.sendTo = x.how >> 7 ? 1.f : 0.f;
            float delay = 0, velMul = kind == kPlayPick && (stagger & 2) && handsNow() ? .93f : 1 /* the pick on its way back */, sweepMs = 0, palm = kind == kPlayChk ? 1.f : kind == kPlayBend || !bits ? -1.f : .45f + .13f * bits; // the palm: light, firm, heavy; a muted hit is dead
            if (chopStrummed(x)) { // the stroke reaches the strings one after the other, down from the low string, up from the high one, never quite the same (six strings: 7 ms punk and funk, 42 ms the acoustic styles' 26 to 62 ms, 70 ms ambient, all times .5 + Strum)
                static const float kMs[4] = {0, 9, 42, 90}; /* the fast class 7 -> 9 ms in 1.13 cycle 24: a real fast downstroke across six strings (punk 5 to 12 ms, house 7 to 15 at Strum .35); the slow class 70 -> 90 in cycle 36: an ambient brush of 60 to 100 ms at the presets' Strum */ const float sweep = stagger ? (stagger == 1 && handsNow() ? 20 : kMs[stagger]) * (.5f + norm[Ins6]) * std::exp2(-x.quick / 32.f) : 6 + 100 * std::pow(norm[Ins6], 1.5f); /* a lick's fast stroke: 14 to 30 ms, as funk and ska players take (1.16) */ const int order = kind == kPlayUp ? 5 - s : s;
                delay = sweep * (1 - std::pow(1 - order / 5.f, 1.5f)) * (1 + .3f * human * dice) * (float)patch.sr / 1000; velMul = 1 + .08f * (order / 5.f - .5f) + .05f * human * dice2; sweepMs = kind == kPlayUp ? -sweep : sweep; // the hand gets faster across the strings; the sweep goes to the string for the pick scrape (1.13)
            }
            voices[v].strumAt((int)delay, six ? s : -1, velMul, sweepMs); voices[v].playAs(palm, kind == kPlayHarmonic, -1, x.endBy == 1 && (info.role == 2 || (info.role == 1 && info.genre == 4) || handsNow()) ? 2.2f : 1.f);
            voices[v].handAt(x.reach / 64.f, chop.loose);
            if (chopScrapes(x) && lickNow()) voices[v].scrapeFor((float)(x.len * 60 / bpm));
            for (int j = 0; j < chop.sounds; ++j) { const int c = chop.sound[j]; if (c != v && chopStr[c - kVoices] == x.str && voices[c].active && !voices[c].parked) voices[c].chokeIn((int)delay); } // the pick lands on a string that still rings: it stops
        }
        target[v] = in; from[v] = in; arpCents[v] = 0; arpGain[v] = arpVel[v] = 1; voices[v].age = counter; own(v); lastPitch = in.pitchCents; haveLast = true;
        chopTie[v - kVoices] = {key, chop.keyNote, key >= 0 ? voices[key].age : 0, 100.f * note, g, x.vel};
        ChopBend& b = chopBend[v - kVoices]; b = ChopBend{}; const float seconds = (float)(x.len * 60 / bpm);
        if (kind == kPlayBend) { b.on = true; b.age = counter; b.at = clock; b.to = bits == 1 ? 100 : bits == 0 ? 50 : 200; b.rise = stagger & 1 ? .1f : K.loss > 0 ? .26f : .4f; b.release = bits == 3; b.hold = std::max(b.rise, seconds * .6f); } // a quarter, a half, a whole tone, up and back
        if ((info.role == 2 || handsNow()) && !chopStrummed(x) && seconds >= .4f && (kind == kPlayBend ? !(stagger & 2) : (stagger & 1))) { // vibrato is the player's decision (round 4): only where the performance asks, never twice the same
            b.on = true; b.age = counter; b.at = clock; const float settle = kind == kPlayBend ? b.rise : 0;
            if (K.loss > 0) { b.vibHz = 4.7f + .5f * (1 + dice); b.vibDepth = (seconds >= .7f ? 52 : 34) + 16 * (1 + dice2); b.vibAfter = settle + .08f + .04f * (1 + dice2); } // 1.14: a rock player's, as measured: about five a second, 50 to 110 cents up from the note, the first swell a fifth of a second after the pick
            else { b.vibHz = 4 + 1.2f * (1 + dice); b.vibDepth = (seconds >= 1 ? 16 : 10) + 7 * (1 + dice2); b.vibAfter = settle + .2f + .15f * (1 + dice); } } // an acoustic's and a jazz box's: narrow, once the note has settled
        if (norm[MMode] < .75f) bank.trigger();
        if (chop.sounds < kChopVoices) { chop.sound[chop.sounds] = v; chop.ends[chop.sounds++] = end; }
    }
    void chopExpress() {
        for (int j = 0; j < kChopVoices; ++j) {
            const int v = kVoices + j; ChopBend& b = chopBend[j]; if (!b.on || !voices[v].active || voices[v].age != b.age) continue;
            const float t = (float)(clock - b.at) / (float)patch.sr; float c = 0;
            if (b.to != 0) { const float u = std::min(1.f, t / b.rise); c = b.to * (.5f - .5f * std::cos(3.14159f * u)); if (b.release && t > b.hold) { const float d = std::min(1.f, (t - b.hold) / b.rise); c *= .5f + .5f * std::cos(3.14159f * d); } }
            if (b.vibHz > 0 && t > b.vibAfter) { const float at = b.vibHz * (t - b.vibAfter), ramp = std::min(1.f, (t - b.vibAfter) / .15f); // a guitarist's vibrato bends up from the note, no two swings alike, and tires on a long one
                c += b.vibDepth * ramp * (1 + (b.vibDepth > 30 ? .16f * std::sin(2.1f * std::floor(at) + (float)(b.age & 7)) - .05f * std::max(0.f, std::min(at, 9.f) - 4) : 0)) * (.5f - .5f * std::cos(6.2832f * at)); }
            arpCents[v] = c;
        }
    }

    // ---- Mono and Legato while the sequencer runs: one note sounds, and its pattern takes turns through every held key.
    // The other keys wait as parked voices. A pattern keeps going as long as one key carries over to the next chord.
    bool slidesOnly() const { return (int)toReal(FType, norm[FType]) == Filter::Acid24 && (int)toReal(VMode, norm[VMode]) != 0; } // as on a 303 (1.17): with its filter one voice glides only between notes that overlap
    bool chords() const { return !chopsOn() && (int)toReal(VMode, norm[VMode]) != 0 && norm[SeqOn] > .5f && norm[SeqMode] < .5f && (int)toReal(SeqKeys, norm[SeqKeys]) != kLastKey; }
    void own(int i) { voices[i].key = i; voices[i].keyAge = voices[i].age; voices[i].switched = false; }
    bool waiting(int but) const { for (int k = 0; k < kVoices; ++k) if (k != but && voices[k].active && voices[k].parked && !isKey[k]) return true; return false; } // arpeggio keys are the arpeggiator's
    void alone() { for (int i = 0; i < kVoices; ++i) if (voices[i].active && voices[i].orphan && !waiting(i)) voices[i].release(); } // the last key has gone
    // The key under the sound was let go: another held key takes the sound over.
    int handOver(int h) {
        int to = -1; bool kept = false; const int order = (int)toReal(SeqKeys, norm[SeqKeys]);
        for (int k = 0; k < kVoices; ++k) if (k != h && voices[k].active && voices[k].parked && !isKey[k]) {
            const bool old = voices[k].age <= rendered; if (kept && !old) continue;
            const float d = to < 0 ? 0 : target[k].pitchCents - target[to].pitchCents; const bool first = order == 1 ? d > 0 : order >= 3 ? voices[k].age < voices[to < 0 ? k : to].age : d < 0;
            if (to < 0 || (old && !kept) || first) to = k;
            kept |= old;
        }
        if (to < 0) return -1;
        const uint32_t age = voices[to].age;
        if (kept) { const VoiceInput was = had(h); voices[to] = voices[h]; voices[to].age = age; voices[to].parked = voices[to].orphan = false; from[to] = was; seen[to] = age; brisk[to] = briskly(); } // the pattern never notices
        else { // every key is new, so this is the next note of a line, not the same chord
            voices[to].takeOver(voices[h], target[to], age, (int)toReal(VMode, norm[VMode]) == 1, norm[UPhase]); carry(to, h); own(to);
            if (norm[MMode] < .75f) bank.trigger();
        }
        voices[h].active = false; return to;
    }
    // Before each block: who sounds, and which keys are held.
    void settle() {
        strumAssign(); ghostFollow();
        down.n = 0; host = -1; int sounding = 0; if (arp.was || chop.was) return;
        for (int i = 0; i < kVoices; ++i) if (voices[i].active && !voices[i].parked) { ++sounding; if (host < 0 || voices[i].age > voices[host].age) host = i; }
        if (host < 0) return;
        for (int i = 0; i < kVoices; ++i) if (i != host && voices[i].active && voices[i].orphan) voices[i].release(); // left over from Poly
        if (voices[host].orphan) { const int to = handOver(host); if (to < 0) voices[host].release(); else host = to; }
        if (voices[host].releasing()) return;
        if (!chords()) { // also right after the sequencer or this feature was switched off
            int top = host; if ((int)toReal(VMode, norm[VMode]) != 0) for (int k = 0; k < kVoices; ++k) if (voices[k].active && voices[k].parked && voices[k].age > voices[top].age) top = k;
            if (top != host) { const uint32_t age = voices[top].age; voices[top].takeOver(voices[host], target[top], age, false, 0); carry(top, host); own(top); voices[host].wait(voices[host].age); host = top; }
            else if (voices[host].key != host || (voices[host].keyAge != voices[host].age && taps.load(std::memory_order_relaxed))) { carry(host, host); own(host); }
            return;
        }
        if (sounding > 1) return;
        for (int i = 0; i < kVoices; ++i) if (voices[i].active) { // lowest first
            const HeldKeys::Key k{i, voices[i].age, target[i].pitchCents}; int j = down.n++;
            for (; j > 0 && (down.k[j - 1].cents > k.cents || (down.k[j - 1].cents == k.cents && down.k[j - 1].age > k.age)); --j) down.k[j] = down.k[j - 1];
            down.k[j] = k;
        }
    }

    // The organ's percussion is one bell for all keys: the first key after all were up strikes it, and keys that join while another is down get what is left of it (1.25).
    void firstKey() {
        bool strikes = false, held = false; for (int i = 0; i < kAll; ++i) if (const Voice& v = voices[i]; v.active && !v.parked && !late[i]) { if (v.striking()) strikes = true; else held |= !v.releasing(); }
        if (strikes && !held) struckAt = moment;
    }

    static constexpr int kBlock = 512, kSteps = kBlock / kStep;

    void block(float* L, float* R, int n, int remaining) {
        settle(); rendered = counter; clock += n; fretHand.rest = fretHand.rest + (float)(n / patch.sr); for (auto& w : waves) w.settle(); for (const OscParams& q : kOsc) if (toReal(q.level, norm[q.level]) > 0 && isTable(&q != kOsc, toReal(q.wave, norm[q.wave]))) Tables::ahead((int)toReal(q.table, norm[q.table]));
        const ImprintSlot::Play& map = imprint.use(!waits); patch.body = map.body.get();
        if ((int)std::lround(toReal(InsModel, norm[InsModel])) == MOrgan) firstKey(); // who strikes the organ's percussion (1.25)
        // 1. settings for every control step, shared by all voices
        const int count = (n + kStep - 1) / kStep;
        for (int o = 0; o < kOscs; ++o) if (at[o]) { pool[o][0] = pool[o][at[o]]; patch.stack[o] = &pool[o][0]; at[o] = 0; }
        for (int s = 0; s < count; ++s) { control(std::min(kStep, n - s * kStep)); steps[s] = patch; struck[s].store(false, std::memory_order_relaxed); }
        // 2. voices are independent, so they can run side by side
        jobs = 0;
        for (int i = 0; i < kAll; ++i) if (voices[i].active && !voices[i].parked && !late[i]) list[jobs++] = i;
        blockN = n; blockRemaining = remaining; if (steps[0].v[LowEnd] > 0 || steps[count - 1].v[LowEnd] > 0) for (int j = 0; j < jobs; ++j) std::fill(lowOf[j], lowOf[j] + count, LowNow{});
        const int lanes = workers.lanes();
        const bool parallel = lanes > 1 && jobs >= 4 && perNote * jobs * n > std::max(.00015f, .06f * n / (float)patch.sr); // several cores only when one alone would need 6 % of its time: for a small chord, waking the helpers takes all cores together a third more (1.17)
        if (parallel) ++shared;
        const int used = parallel ? lanes : 1;
        for (int l = 0; l < used; ++l) { std::memset(mixBuf[l], 0, sizeof(float) * kBlock * (bodies[l] ? 4 : 2)); bodies[l] = false; } // synth left and right, then the bodies
        together = parallel && jobs < 4 * lanes ? 2 : Voice::kTogether; // notes that go through the filter side by side; with few of them every helper gets some
        auto job = [](void* c, int index, int lane) { static_cast<Synth*>(c)->group(index, lane); };
        const int groups = (jobs + together - 1) / together; ownNotes = 0; ownTime = 0; if (parallel) workers.run(job, this, groups); else for (int j = 0; j < groups; ++j) group(j, 0);
        if (ownNotes) { const float took = ownTime / (ownNotes * n), calm = std::min(took, tookLast); tookLast = took; perNote = perNote > 0 ? perNote + .5f * (calm - perNote) : calm; } // a single long one is the system's doing: it gave the core to somebody else meanwhile
        if ((int)steps[0].v[FType] == Filter::Acid24 || patch.charge > 0) { patch.charge *= std::exp(-n / (.001f * (200 - 100 * Filter::acidPot(steps[0].v[Reso])) * (float)patch.sr)); if (patch.charge < 1e-4f) patch.charge = 0; for (int j = 0; j < jobs; ++j) patch.charge = std::max(patch.charge, voices[list[j]].charge()); } // what accents have left behind, for the next note
        for (int i = 0; i < n; ++i) { L[i] = mixBuf[0][0][i]; R[i] = mixBuf[0][1][i]; }
        for (int l = 1; l < used; ++l) for (int i = 0; i < n; ++i) { L[i] += mixBuf[l][0][i]; R[i] += mixBuf[l][1][i]; }
        bool body = false; for (int l = 0; l < used; ++l) body |= bodies[l];
        pianoCase.process(L, R, n, (int)steps[0].v[InsModel], steps[0].v[Ins2], patch.sr, steps[0].v[Ins6], (int)steps[0].v[Mics], steps[0].v[O1Level] * steps[0].v[Ins5] / Piano::kind((int)steps[0].v[InsModel]).noise, patch.pedal > .5f, steps[0].clean); // the piano's case, one for all its strings (1.11.2)
        guitarChamber.process(L, R, n, (int)steps[0].v[InsModel], steps[0].v[Ins4], steps[0].v[Ins3], patch.sr, &fretHand, steps[0].v[O1Oct] < 1.5f, steps[0].clean); // the guitar's box and its other strings ringing along, once for all its voices (1.12, round 5)
        // 3. effects and volume. After a rest nothing glides over from the sound before (1.17): a preset with a lower volume began with a tick
        const bool anew = rested && steps[0].clean; rested = false;
        for (int s = 0; s < count; ++s) {
            const int pos = s * kStep, m = std::min(kStep, n - pos); const float* v = steps[s].v;
            if (struck[s].load(std::memory_order_relaxed) && (int)v[MMode] == MorphBank::Stab) bank.trigger();
            bank.process(L + pos, R + pos, m, map, (int)v[MMode], v[MAmount], v[MSpeed], v[MShift], v[MSmooth], v[MGrain]);
            if (body) {
                const float shut = bodyShut(steps[s]);
                if (shut <= 0 && bodyLp.mix <= 0) { for (int l = 0; l < used; ++l) if (bodies[l]) for (int i = pos; i < pos + m; ++i) { L[i] += mixBuf[l][2][i]; R[i] += mixBuf[l][3][i]; } }
                else { float x[2][kStep] = {}; for (int l = 0; l < used; ++l) if (bodies[l]) for (int i = 0; i < m; ++i) { x[0][i] += mixBuf[l][2][pos + i]; x[1][i] += mixBuf[l][3][pos + i]; }
                    bodyLp.process(x[0], x[1], m, shut, v[Cutoff] * std::exp2(steps[s].wheelOct), bodyOver(), (float)patch.sr); for (int i = 0; i < m; ++i) { L[pos + i] += x[0][i]; R[pos + i] += x[1][i]; } }
            } else bodyLp = {};
            if (v[DistFollow] > 0) { float all = 0, oct = 0; for (int j = 0; j < jobs; ++j) { const LowNow& a = lowOf[j][s]; const float e = a.amp * a.amp; all += e; oct += e * std::log2(std::max(20.f, a.filterHz)); } if (all > 1e-12f) fx.followHz = std::exp2(oct / all); } // where the notes' filters stand, the loud ones above all
            fx.process(L + pos, R + pos, m, steps[s], bpm);
            if (v[LowEnd] > 0 || low.sounding() || lowUp.sounding()) lowEnd(L + pos, R + pos, m, s);
            const float vol = steps[s].v[Volume], g = vol <= -35.9f ? 0 : .6f * std::pow(10.f, vol / 20) * steps[s].pump;
            if (anew && s == 0) gain = g;
            for (int i = 0; i < m; ++i) { const float a = gain + (g - gain) * (i + 1) / m; L[pos + i] *= a; R[pos + i] *= a; }
            gain = g;
        }
        // 4. the shape knobs' share in the finished sound: a tilt around 1 kHz, the lowest octaves, and the sides
        const float goal[4] = {std::exp2(-.25f * shape[0]), std::exp2(.9f * shape[0]), std::exp2(.8f * shape[1]) - 1, shape[4] > 0 ? 1 + .35f * shape[4] : 1 + shape[4]}; if (anew) std::copy(goal, goal + 4, lean);
        if (bent || std::fabs(lean[0] - 1) + std::fabs(lean[1] - 1) + std::fabs(lean[2]) + std::fabs(lean[3] - 1) > 1e-4f) {
            const float mid2 = 1 - std::exp(-6.2832f * 1000 / (float)patch.sr), low2 = 1 - std::exp(-6.2832f * 130 / (float)patch.sr), ease = std::min(1.f, n / (.02f * (float)patch.sr)); float add[4]; for (int k = 0; k < 4; ++k) add[k] = (goal[k] - lean[k]) * ease / n;
            for (int i = 0; i < n; ++i) { for (int k = 0; k < 4; ++k) lean[k] += add[k]; for (int c = 0; c < 2; ++c) { float& x = c ? R[i] : L[i]; float* z = tilt[c]; z[0] += (x - z[0]) * mid2; z[1] += (x - z[1]) * low2; x = z[0] * lean[0] + (x - z[0]) * lean[1] + z[1] * lean[2]; }
                const float m = .5f * (L[i] + R[i]), s = .5f * (L[i] - R[i]) * lean[3]; L[i] = m + s; R[i] = m - s; }
        } else { lean[0] = lean[1] = lean[3] = 1; lean[2] = 0; }
        // 5. lows in the middle: the stereo difference loses everything under 120 Hz
        const float want = steps[count - 1].v[BassMono], hp = 1 - std::exp(-6.2832f * 120 / (float)patch.sr), dcK = 6.2832f * 3 / (float)patch.sr, back = std::exp(-1 / (.12f * (float)patch.sr)); float pk[2] = {0, 0}, loud = 0; if (anew) lowAmt = want;
        for (int i = 0; i < n; ++i) {
            lowAmt += (want - lowAmt) * .002f;
            if (lowAmt > 1e-4f) { const float mid = .5f * (L[i] + R[i]), side = .5f * (L[i] - R[i]); lowS[0] += (side - lowS[0]) * hp; const float h = side - lowS[0]; lowS[1] += (h - lowS[1]) * hp; const float s2 = side + (h - lowS[1] - side) * lowAmt; L[i] = mid + s2; R[i] = mid - s2; }
            for (int c = 0; c < 2; ++c) { float& x = c ? R[i] : L[i]; rest[c] += (x - rest[c]) * dcK; x -= rest[c]; } // nothing below hearing leaves the plugin
            hold(L[i], R[i], back); pk[0] = std::max(pk[0], std::fabs(L[i])); pk[1] = std::max(pk[1], std::fabs(R[i]));
        }
        if (!std::isfinite(rest[0] + rest[1])) { startOver(); std::memset(L, 0, n * sizeof(float)); std::memset(R, 0, n * sizeof(float)); pk[0] = pk[1] = 0; }
        if (waits || dark > 0) for (int i = 0, all = veil(); i < n; ++i) { dark = std::clamp(dark + (waits ? 1 : -1), 0, all); const float x = 1 - (float)dark / all, g = x * x * (3 - 2 * x); L[i] *= g; R[i] *= g; } // from one sound to the next
        { uint32_t w = scopeW.load(std::memory_order_relaxed); for (int i = 0; i < n; ++i) scope[w++ & (kScope - 1)].store(.5f * (L[i] + R[i]), std::memory_order_relaxed); scopeW.store(w, std::memory_order_release); }
        for (int c = 0; c < 2; ++c) { loud = std::max(loud, pk[c]); if (pk[c] > peak[c].load(std::memory_order_relaxed)) peak[c].store(pk[c], std::memory_order_relaxed); }
        quietFor = jobs == 0 && loud < 3e-6f ? quietFor + n : 0; sounds = quietFor == 0; for (bool l : late) sounds |= l;
    }
    // A sample that is no number stays in every filter it goes through, here and in the host's whole mixer. No way to one is known; should there be one, everything that sounds ends in that block, and the next key plays.
    void startOver() {
        ++rescued; flush(); fx.wake(); rested = true; lean[0] = lean[1] = lean[3] = 1; lean[2] = 0; lowAmt = gain = 0;
        fretHand.clear(); std::fill(late, late + kAll, false);
        for (auto& v : voices) v.active = false; for (int i = 0; i < kVoices; ++i) isKey[i] = keyDown[i] = early[i] = false; arp = Arp{}; chop = ChopRun{};
    }
    // From one sound to the next, see Change.
    std::atomic<int> change{0}; bool sounds = false, waits = false, late[kAll] = {}; int dark = 0; // change: 1 while a new sound is waiting, and 2 more for everyone who is still bringing one; dark: how far the old one has faded, in samples
    bool waiting() const { return sounds && change.load(std::memory_order_acquire) != 0; }
    int veil() const { return std::max(1, (int)(.005 * patch.sr)); }
    int turn(int m) { // before each block, and how long it may be
        const bool any = change.load(std::memory_order_acquire) != 0; waits = any && sounds; if (!any) return m;
        if (waits && dark < veil()) return std::min(m, veil() - dark);
        int all = 1; if (!change.compare_exchange_strong(all, 0, std::memory_order_acq_rel)) return waits ? std::min(m, 64) : m; // not all of it is there yet
        if (waits) { waits = false; take(); } return m;
    }
    void jump() { for (int i = 0; i < NumParams; ++i) { smooth[i] = hands[i].want = hands[i].goal = norm[i]; hands[i].left = 0; } atRest = false; } // every knob is where it should be, at once
    // Nothing is heard now, and from here on it is the new sound. The keys still down are played anew in the order they were pressed, so its pianos are struck, its arpeggio or its phrase begins and a lead keeps to one
    // note; but a synth's note starts from the loudness it had, so a slow pad is there at once. What was fading away, and what a strum or the arpeggiator had added, belonged to the old sound.
    void take() {
        const bool phrase = chop.was; chopTake(); hearTake(); const bool goesOn = phrase && chopsOn(); // a phrase of your own plays on, in time
        jump(); flush(); fx.wake(); bank.trigger(); fresh = rested = true; for (int o = 0; o < kOscs; ++o) { blend[o] = 0; keys[o] = 0; }
        const int model = modelNow(); const bool holds = arpOn() && norm[ArpHold] > .5f; struct Key { int slot; uint32_t age; bool up, tap; Voice::Level level; } key[kVoices]; int n = 0; bool sings = false;
        for (int i = 0; i < kAll; ++i) { Voice& v = voices[i]; late[i] = false; if (!v.active) continue;
            if (goesOn && i < kChopEnd && (i >= kVoices ? !v.releasing() : (bool)isKey[i])) { if (i >= kVoices) { v.renew(model); sings = true; } continue; }
            if (i < kVoices && (isKey[i] ? keyDown[i] || holds : !v.releasing() && !v.orphan)) { const Key k{i, isKey[i] ? pressed[i] : v.age, isKey[i] && !keyDown[i], early[i], v.level()}; int j = n++; for (; j > 0 && key[j - 1].age > k.age; --j) key[j] = key[j - 1]; key[j] = k; }
            v.active = false; }
        if (!goesOn) {
            arp = Arp{}; if (phrase) { chop = ChopRun{}; chopAt = -1; fx.sendTo = 1; }
            for (int i = 0; i < kVoices; ++i) { isKey[i] = keyDown[i] = false; arpCents[i] = 0; arpGain[i] = arpVel[i] = 1; }
            for (int j = 0; j < n; ++j) { const Key& k = key[j]; noteOnAt(k.slot, target[k.slot]); if (k.tap) early[k.slot] = anyEarly = true; }
            for (int j = 0; j < n; ++j) if (key[j].up) keyDown[key[j].slot] = false; // held by Hold alone
            if (!model) for (int j = 0; j < n; ++j) if (Voice& v = voices[key[j].slot]; v.active && !v.parked && key[j].level.amp > 1e-3f) { v.goOn(key[j].level); sings = true; }
        }
        if (!sings) dark = 0; // every note starts from nothing: its attack stays as crisp as it is
    }
    // The low end's tone follows one note: the lowest one held, or the loudest one fading when none is.
    void lowEnd(float* L, float* R, int n, int s) {
        const float* v = steps[s].v; LowNow now{lowHz, 0, false, false};
        if (v[LowEnd] > 0) { float top = 0; for (int j = 0; j < jobs; ++j) top = std::max(top, lowOf[j][s].amp); int at = -1;
            for (int j = 0; j < jobs; ++j) { const LowNow& a = lowOf[j][s]; if (a.amp <= .1f * top) continue; if (at < 0 || (a.held != lowOf[at][s].held ? a.held : a.held ? a.hz < lowOf[at][s].hz : a.amp > lowOf[at][s].amp)) at = j; }
            if (at >= 0) { now = lowOf[at][s]; if (patch.clean) now.hit = now.take != lowTake, lowTake = now.take; } } // 1.17: a start counts when its note is the one to follow. A string is silent in its very first step, so the start was missed and the tone stood against the string's own
        lowHz = now.hz; low.process(L, R, n, now.hz, LowTone::amount(v[LowEnd]) * LowTone::taper(now.hz) * now.amp * now.share, now.hit, (float)patch.sr);
        if (now.share < 1 || lowUp.sounding()) lowUp.process(L, R, n, 2 * now.hz, LowTone::amount(v[LowEnd]) * LowTone::taper(2 * now.hz) * now.amp * std::sqrt(1 - now.share * now.share), now.hit, (float)patch.sr), both = true; else if (both) lowUp.reset(), both = false; // its other half an octave higher, together as strong as one
    }
    void group(int index, int lane) { // a few notes, up to `together`
        using Clock = std::chrono::steady_clock; const auto start = lane ? Clock::time_point() : Clock::now(); constexpr int kMost = Voice::kTogether; const int first = index * together, count = std::min(together, jobs - first); VoiceInput now[kMost]; Voice::Work w[kMost];
        for (int q = 0; q < count; ++q) { const int i = list[first + q]; now[q] = from[i]; if (seen[i] != voices[i].age) { now[q] = heard(i); seen[i] = voices[i].age; } }
        for (int s = 0, pos = 0; pos < blockN; ++s, pos += kStep) {
            const int m = std::min(kStep, blockN - pos); const float t = (float)m / (blockRemaining - pos); int on[kMost], k = 0;
            for (int q = 0; q < count; ++q) if (voices[list[first + q]].active) on[k++] = q;
            if (!k) break;
            for (int j = 0; j < k; ++j) {
                const int i = list[first + on[j]]; VoiceInput& a = now[on[j]]; Voice& v = voices[i]; const bool many = i == host && down.n > 1; float g = t;
                v.advance(m, steps[s], i == host && down.n ? &down : nullptr);
                if (v.switched) { const VoiceInput& k = target[v.key]; v.shifted(a.pitchCents - k.pitchCents); a.pitchCents = k.pitchCents; a.modX = k.modX; a.modY = k.modY; a.velocity = k.velocity; brisk[i] = briskly(); }
                const VoiceInput to = (v.key == i && (v.keyAge == v.age || !steps[s].clean)) || (voices[v.key].active && voices[v.key].parked && voices[v.key].age == v.keyAge) ? heard(v.key) : a; // a key let go mid-step keeps its pitch until the next one, also when its place has gone to another key meanwhile (1.17)
                if (brisk[i] > 0) { g = std::min(1.f, (float)m / brisk[i]); brisk[i] -= m; } // a note that takes over in Mono or Legato, and a pattern's step on another key, have their own loudness after 2 ms, whatever the host's block (1.17). Until then an accent came at the end of the block, up to 40 ms late
                else if (many && !steps[s].clean) g = std::max(t, .35f); // each step has its own key's loudness from the start
                a.pitchCents += (to.pitchCents - a.pitchCents) * t; a.modX += (to.modX - a.modX) * t; a.modY += (to.modY - a.modY) * t;
                a.gainL += (to.gainL - a.gainL) * g; a.gainR += (to.gainR - a.gainR) * g;
                voices[i].begin(w[j], m, a, steps[s]); if (voices[i].struck) struck[s].store(true, std::memory_order_relaxed);
            }
            Filter::Note notes[kMost]; for (int j = 0; j < k; ++j) { Voice& v = voices[list[first + on[j]]]; v.change(w[j], m, steps[s]); notes[j] = Voice::filtered(v, w[j]); }
            Filter::run(notes, k, m, steps[s].hp);
            for (int j = 0; j < k; ++j) bodies[lane] |= voices[list[first + on[j]]].finish(w[j], mixBuf[lane][0] + pos, mixBuf[lane][1] + pos, mixBuf[lane][2] + pos, mixBuf[lane][3] + pos, m, now[on[j]], steps[s]);
            if (steps[s].v[LowEnd] > 0 || steps[s].v[DistFollow] > 0) for (int j = 0; j < k; ++j) { const Voice& v = voices[list[first + on[j]]]; lowOf[first + on[j]][s] = {v.lowHz, v.lowAmp, !v.releasing(), v.lowHit, (uint32_t)(list[first + on[j]] + 1) << 24 | (v.lowTake & 0xffffff), v.lowShare, v.filterHz}; }
        }
        for (int q = 0; q < count; ++q) from[list[first + q]] = now[q];
        if (!lane) { ownNotes += count; ownTime += std::chrono::duration<float>(Clock::now() - start).count(); }
    }

    // Untouched below 1.0. Louder moments are turned down as a whole, left and right together, and come back within
    // an eighth of a second, so a full chord stays clean where bending the wave itself would roughen it. The ceiling is 1.5 (+3.5 dB).
    void hold(float& l, float& r, float back) {
        const float a = std::max(std::fabs(l), std::fabs(r)); over = std::max(a, 1 + (over - 1) * back); if (!(over < 1e6f)) over = 1; if (over <= 1.00001f) return;
        const float g = (1 + .5f * std::tanh((over - 1) * 2)) / over; l *= g; r *= g;
    }
    // LFO 2 and 3. Most targets are plain knobs: those are turned for this step only and fall back by themselves.
    void modulate(int n) {
        patch.modCents = patch.modOct = patch.modPw = patch.roll = 0; for (float& c : patch.modOsc) c = 0;
        const float* v = patch.v; float vol = 0, pan = 0, all = 0; int used = 0, which[12]; float sum[12];
        for (int k = 0; k < 2; ++k) {
            const int at = k ? L3Wave : L2Wave; const bool on = (v[at + 3] > 0 && v[at + 4] != 0) || (v[at + 5] > 0 && v[at + 6] != 0) || (int)v[FLfo] == k + 1; float& out = k ? patch.lfo3 : patch.lfo2;
            auto& pos = lfoPos2[k]; const int wave = (int)v[at], sync = (int)v[at + 1]; pos += (sync ? bpm / 60 / kSyncBeats[sync] : v[at + 2]) * n / patch.sr;
            if (withTheSong(sync)) withSong(pos, sync, songAt + songLoops);
            else if (songOn && sync && ((int)v[at + 3] == TOutput || (int)v[at + 5] == TOutput)) withSong(pos, sync, songAt); // a pump falls on the song's beat, wherever the first note came
            if (wave == kRise && !withTheSong(sync)) pos = std::min(pos, 1.); else if (pos >= 1) { pos -= std::floor(pos); held2[k] = dice.bi(); } if (!on) { out = 0; continue; }
            const float p = (float)pos, x = wave == 0 ? std::sin(6.2831853f * p) : wave == 1 ? (p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4) : wave == 2 ? 1 - 2 * p : wave == 3 ? (p < .5f ? 1.f : -1.f) : wave == 4 ? held2[k] : 2 * p - 1;
            out += (x - out) * std::min(1.f, n / (.001f * (float)patch.sr));
            for (int slot = 0; slot < 2; ++slot) {
                const int to = (int)v[at + 3 + 2 * slot]; const float m = v[at + 4 + 2 * slot] * out; if (!to || (m == 0 && to != TRoll)) continue;
                switch (to) { // musical units where a knob's travel would be too coarse
                    case TPitch: patch.modCents += 1200 * m * std::fabs(v[at + 4 + 2 * slot]); break; // squared: half an amount is three semitones
                    case TPitch2: patch.modOsc[1] += 1200 * m * std::fabs(v[at + 4 + 2 * slot]); break;
                    case TPitch3: patch.modOsc[2] += 1200 * m * std::fabs(v[at + 4 + 2 * slot]); break;
                    case TCutoff: patch.modOct += 4 * m; break; case TPulse: patch.modPw += .45f * m; break;
                    case TVolume: vol += m - std::fabs(v[at + 4 + 2 * slot]); break; case TPan: pan += m; break; case TOutput: all += m - std::fabs(v[at + 4 + 2 * slot]); break; case TRoll: patch.roll += v[at + 4 + 2 * slot] * x; break; // counted, not heard: without the millisecond that smooths the rest, or a square wave would miss its first step
                    default: for (int q : kTargets[to].param) if (q >= 0) { int i = 0; while (i < used && which[i] != q) ++i; if (i == used) { which[used] = q; sum[used++] = 0; } sum[i] += m * kTargets[to].depth; }
                }
            }
        }
        for (int i = 0; i < used; ++i) { const int q = which[i]; patch.v[q] = toReal(q, std::clamp(knob[q] + sum[i], 0.f, 1.f)); if (cached[q] != -1) { cached[q] = -1; lent[numLent++] = (uint16_t)q; } if (stacked(q)) fresh = true; if (q == HiPass) shaped = false; }
        if (const float m = shape[5]; m > 0) { // Motion: two slow tides that never line up
            tide[0] += .11 * n / patch.sr; tide[1] += .27 * n / patch.sr; for (double& t : tide) t -= std::floor(t); const float x = std::sin(6.2831853f * (float)tide[0]), y = std::sin(6.2831853f * (float)tide[1]);
            patch.modOct += 1.1f * m * (.65f * x + .35f * y); patch.modPw += .12f * m * y; pan += .28f * m * (.4f * x - .6f * y); }
        const float loud = std::max(0.f, 1 + .5f * vol); pan = std::clamp(pan, -1.f, 1.f); patch.pump = std::max(0.f, 1 + .5f * all); songAt += n * bpm / 60 / patch.sr;
        patch.swell[0][0] = patch.swell[0][1]; patch.swell[1][0] = patch.swell[1][1]; patch.swell[0][1] = loud * (1 - std::max(0.f, pan)); patch.swell[1][1] = loud * (1 + std::min(0.f, pan));
    }
    static void withSong(double& pos, int sync, double beat) { const double at = beat / kSyncBeats[sync], was = pos; pos = at - std::floor(at); if (pos < was - .5) pos += 1; } // where an LFO is at this beat of the song; past 1 it begins its next turn
    // A knob that keeps moving (a hand, a controller with its 127 steps, automation) comes as a row of small steps, and each would be a bump in a filter sweep. Since 1.17 the knob walks in a
    // straight line from step to step, for as long as they are apart (`least`: a wheel's messages come unevenly). A single large change, such as a drawn jump or a gate, still counts at once.
    // In a project from before 1.17 every step counts at once, as it did (`joins`).
    struct Hand {
        float want = 0, goal = 0; int left = 0; int64_t since = -(1 << 30);
        float at(float to, int n, int64_t moment, float sr, bool joins, float least = 0) {
            if (to != want) { const float gap = (float)(moment - since) / sr, step = std::fabs(to - want), time = step < .02f ? std::clamp(gap, least, .05f) : gap < .025f ? gap : 0; left = joins ? (int)(time * sr) : 0; want = to; since = moment; }
            if (left <= 0) return goal = to;
            goal += (to - goal) * std::min(1.f, (float)n / left); left -= n; return goal;
        }
    };
    void control(int n) {
        const float a = 1 - std::exp(-n / (.006f * (float)patch.sr)); const bool joins = taps.load(std::memory_order_relaxed); moment += n;
        const bool keep = waiting(); if (!keep) { // while a new sound comes in, the old one keeps its knobs until it has faded out
            bent = false; for (int k = 0; k < kShapes; ++k) { const float x = 2 * smooth[XTone + k] - 1; shape[k] = std::fabs(x) < .004f ? 0 : x; bent |= shape[k] != 0; }
            auto put = [&](int i, float e) { if (cached[i] != -1 && sewn(i)) ++patch.lists; if (stacked(i)) fresh = true; if ((i >= FAtt && i <= ARel) || i == HiPass || (i >= FAttC && i <= ADecC)) shaped = false; cached[i] = e; patch.v[i] = toReal(i, e); };
            // Nearly always every knob is at rest: they are gone through when one was turned, and again until a whole round has changed nothing. In between only those come back that an LFO had for the last step
            if (const uint32_t now = turns.load(std::memory_order_acquire); atRest && now == turnsSeen) { for (int k = 0; k < numLent; ++k) put(lent[k], knob[lent[k]]); }
            else {
                turnsSeen = now; atRest = true; const bool air = joins && shape[6] < 0 && smooth[O1Level] <= 0 && smooth[O2Level] <= 0 && smooth[O3Level] <= 0 && smooth[SubLevel] <= 0; // a sound of noise alone: Grit to the left takes noise away, but not all there is (1.17)
                for (int i = 0; i < NumParams; ++i) { // switches and counts jump, everything else glides
                    const float t = norm[i], was = smooth[i];
                    if (jumps(i)) smooth[i] = t; else if (smooth[i] != t) { smooth[i] += (hands[i].at(t, n, moment, (float)patch.sr, joins) - smooth[i]) * a; if (hands[i].left <= 0 && std::fabs(t - smooth[i]) < 1e-5f) smooth[i] = t; }
                    const float e = knob[i] = bent && !(air && i == NoiseLevel) ? shapeKnob(i, smooth[i], shape, (int)patch.v[FType], (int)std::lround(smooth[InsModel] * (kNumInstruments - 1))) : smooth[i];
                    if (e != cached[i]) { if (cached[i] != -1) atRest = false; put(i, e); } // one that an LFO had comes back and is no turn
                    if (smooth[i] != was || smooth[i] != t) atRest = false;
                }
            }
            numLent = 0;
            patch.v[SeqOn] = arpOn() || chopsOn() ? 0.f : toReal(SeqOn, knob[SeqOn]); // the arpeggiator plays the steps itself, and Axechops pauses them
            patch.punch = std::max(0.f, shape[2]) * .75f; patch.grit = joins && shape[6] > 0 && knob[DistMix] > 0 ? 1 - smooth[DistMix] / knob[DistMix] : 0;
            for (int i = 0; i < kSeqSteps; ++i) patch.seq[i] = Step::unpack(seq[i]);
        }
        modulate(n);
        if (!shaped) {
            const float* v = patch.v; const double sr = patch.sr; shaped = true; for (int k = 0; k < 4; ++k) patch.bends[k] = Adsr::bendOf(v[FAttC + k]);
            patch.fa = v[FAtt] < .02f ? 1 : Adsr::coef(v[FAtt], sr, 1.6f); patch.fd = Adsr::coef(std::max(v[FDec], .25f), sr, 3); patch.fr = Adsr::coef(std::max(v[FRel], .25f), sr, 4); patch.fdHard = Adsr::coef(205, sr, 3); // a 303's shortest decay: 1 uF through 68 kilo-ohms
            patch.aa = Adsr::coef(std::max(v[AAtt], .25f), sr, 1.6f); patch.ad = Adsr::coef(std::max(v[ADec], .25f), sr, 3); patch.ar = Adsr::coef(std::max(v[ARel], familyOf((int)v[InsModel]) == FamGuitar ? 300.f : 1.f), sr, 5); // at 0: instant to the ear, yet no tick; a guitar's string ends its own notes (1.12), the envelope never cuts them
            patch.hp = v[HiPass] <= 10.5f ? 0 : std::tan(3.14159265f * std::min(v[HiPass], .4f * (float)sr) / (float)sr);
        }
        patch.bpm = bpm; patch.songBeat = songOn ? songAt + songLoops : -1; if (!keep) { patch.leaning = leaning.load(std::memory_order_relaxed); patch.clean = taps.load(std::memory_order_relaxed); } patch.hiss = patch.clean ? std::sqrt((float)patch.sr / 48000) : 1; if (fresh || blend[0] > 0 || blend[1] > 0 || blend[2] > 0) for (int o = 0; o < kOscs; ++o) restack(o, a, n); fresh = false;
        if (!keep) for (int i = 0; i < kOscs; ++i) patch.wave[i] = waves[i].ref(rested && patch.clean ? 1 : n / (.008f * (float)patch.sr));
        auto turn = [&](double& pos, float& keep, int wave, int sync, float rate) {
            pos += (sync ? bpm / 60 / kSyncBeats[sync] : rate) * n / patch.sr; if (withTheSong(sync)) withSong(pos, sync, songAt + songLoops); if (wave == kRise && !withTheSong(sync)) pos = std::min(pos, 1.); else if (pos >= 1) { pos -= std::floor(pos); keep = rng.bi(); }
            const float p = (float)pos; switch (wave) { case 0: return std::sin(6.2831853f * p); case 1: return p < .25f ? 4 * p : p < .75f ? 2 - 4 * p : 4 * p - 4; case 2: return 1 - 2 * p; case 3: return p < .5f ? 1.f : -1.f; case 4: return keep; default: return 2 * p - 1; } };
        const float x = turn(lfoPos, held, (int)patch.v[LWave], (int)patch.v[LSync], patch.v[LRate]);
        patch.lfo += (x - patch.lfo) * std::min(1.f, n / (.001f * (float)patch.sr)); // 1 ms: rounds hard edges
        patch.filterLfo = patch.v[FLfo] < .5f ? patch.lfo : patch.v[FLfo] < 1.5f ? patch.lfo2 : patch.lfo3;
        const float pulled = bendHand.at(bend, n, moment, (float)patch.sr, joins), turned = wheelHand.at(wheel, n, moment, (float)patch.sr, joins, .015f); patch.bendCents += (pulled * 100 * std::round(patch.v[BendRange]) - patch.bendCents) * a;
        const int does = (int)patch.v[ModWheel]; const bool cutoff = does == WheelCutoff; // the mod wheel opens the filter (since 1.6), adds vibrato as it did before, or speeds up the rotary speaker (1.25)
        patch.vibratoCents += ((does == WheelVibrato ? turned * 50 : 0) - patch.vibratoCents) * a; patch.wheelOct += ((cutoff ? turned * 4 : 0) - patch.wheelOct) * a;
        // Where the filter stands open the wheel finds nothing left to open, so it brings vibrato: a little from 3 kHz on, all of it from 6 kHz on (1.17). A sine of its own, because LFO 1 may be a wave of four bars. Synths and guitars only
        const int kin = familyOf((int)patch.v[InsModel]); const float wide = cutoff && patch.clean ? std::clamp(std::log2(patch.v[Cutoff] / 3000), 0.f, 1.f) : 0, open = kin == FamOff || kin == FamGuitar ? wide : 0;
        patch.rotor += (turned * (does == WheelRotor ? 1 : kin == FamOrgan ? wide : 0) - patch.rotor) * a; // an organ's speaker speeds up instead (1.25)
        shiver += (turned * open * 50 - shiver) * a; shiverAt += 5.6 * n / patch.sr; shiverAt -= std::floor(shiverAt); patch.wheelCents = shiver > .01f ? shiver * std::sin(6.2831853f * (float)shiverAt) : 0;
        patch.now = (double)moment / patch.sr; patch.firstKey = (float)std::min((double)(moment - struckAt) / patch.sr, 60.); // the organ's wheels turn whether anybody plays or not
        patch.wheel += (turned - patch.wheel) * a; patch.expr += (breath.load(std::memory_order_relaxed) * expression.load(std::memory_order_relaxed) - patch.expr) * a; patch.pedal = pedalDown.load(std::memory_order_relaxed) || (chop.running && chop.foot > chop.beat) ? 1.f : 0.f;
    }

    // The eight shape knobs each turn a group of settings together: s is a knob's own position, m the shapes from -1 to 1.
    // Every move ends where things still sound good, and in the middle nothing changes.
    static float shapeKnob(int i, float s, const float* m, int filter, int model = 0) {
        const float tone = m[0], weight = m[1], attack = m[2], length = m[3], width = m[4], motion = m[5], grit = m[6], space = m[7];
        if (i >= Ins1 && i <= Ins6) { // a real instrument's knobs, by what each one does (1.11)
            float to = s;
            switch (kModels[std::clamp(model, 0, kNumInstruments - 1)].role[i - Ins1]) {
                case RTone: to = s + .18f * tone + (grit > 0 ? .08f * grit : 0); break;
                case RBody: to = s + .2f * weight; break;
                case RDecay: to = s + .25f * length; break;
                case RRelease: to = s + .2f * length; break;
                case RAttack: to = s + .3f * attack; break;
                case RVibrato: to = motion > 0 ? s + (1 - s) * .5f * motion : s * (1 + motion); break;
                case RTremolo: to = motion > 0 ? s + (1 - s) * .3f * motion : s * (1 + motion); break;
                case RNoise: to = s + .25f * grit; break;
                case RGrowl: to = grit > 0 ? s + (1 - s) * .4f * grit : s * (1 + grit); break;
                case RPlayers: case RShimmer: to = s + .3f * width; break;
                case RBell: case RPosition: to = s + .15f * tone; break;
                case RScoop: to = s + .2f * motion; break;
                case RResonance: to = s + .3f * space; break;
                case RMute: to = s - .2f * length; break; case RStrum: to = s + .25f * motion; break; case RPickup: to = s + .2f * tone; break; // the guitars (1.12)
                case RLow: to = s + .35f * weight; break;
            }
            return std::clamp(to, 0.f, 1.f);
        }
        auto up = [&](float to, float by) { return by > 0 && s < to ? s + (to - s) * by : s; }; // towards a place above, never down
        auto off = [&](float by) { return by < 0 ? s * (1 + by) : s; };                        // towards zero
        auto still = [&](float by) { return by < 0 ? .5f + (s - .5f) * (1 + by) : s; };        // the same for knobs that are off in the middle
        switch (i) {
            case Cutoff: return filter == 3 || filter == 7 ? s : std::clamp(s + tone * (filter == 2 || filter == 9 || filter == 10 ? .08f : tone < 0 ? .2f : .13f), .1f, 1.f);
            case SubLevel: return weight > 0 ? up(.45f, weight * .7f) : off(weight);
            case LowEnd: return weight > 0 && s > 0 ? up(.9f, weight * .5f) : off(weight); // where there is some (1.16)
            case HiPass: return weight > 0 ? s * (1 - .8f * weight) : up(.654f, -weight); // 320 Hz
            case AAtt: case FAtt: return attack > 0 ? s * (1 - attack) : up(.513f, -attack); // 290 ms
            case UPhase: return attack > 0 ? s + (1 - s) * .8f * attack : s;
            case FEnv: return attack > 0 && s >= .5f ? std::min(1.f, s + .05f * attack) : s;
            case MStrike: return attack > 0 ? s + (1 - s) * .5f * attack : s * (1 + .7f * attack);
            case ADec: return length > 0 ? std::min(1.f, s + .12f * length) : s * (1 + .33f * length);
            case FDec: return length > 0 ? std::min(1.f, s + .1f * length) : s * (1 + .28f * length);
            case ARel: case FRel: return length > 0 ? std::max(s, std::min(.82f, s + .16f * length)) : s * (1 + .42f * length);
            case ASus: return length > 0 ? s + (1 - s) * .5f * length : s * (1 + .9f * length);
            case SeqGate: return length > 0 ? s + (1 - s) * length : s * (1 + .6f * length);
            case RvDecay: return std::clamp(s + (length > 0 ? .1f : .22f) * length + (space > 0 ? .06f * space : 0), 0.f, 1.f);
            case O1Width: case O2Width: case O3Width: return width > 0 ? s + (1 - s) * width : off(width);
            case O1Sep: case O2Sep: case O3Sep: return width > 0 ? up(.7f, width * .7f) : off(width);
            case LFilter: case LPitch: case LPwm: return motion > 0 ? std::min(1.f, s * (1 + .5f * motion)) : off(motion);
            case UDrift: return motion > 0 ? up(.6f, motion) : off(motion);
            case Drift: case PhMix: return off(motion);
            case L2Amt: case L2Amt2: case L3Amt: case L3Amt2: return still(motion);
            case ChMix: return motion > 0 ? up(.35f, motion * .7f) : space < 0 ? s * (1 + .4f * space) : s;
            case DistMix: return grit > 0 ? up(.8f, grit) : off(grit);
            case DistDrive: return grit > 0 ? s + (1 - s) * .25f * grit : s * (1 + .4f * grit);
            case FDrive: return grit > 0 ? s + (1 - s) * .35f * grit : off(grit);
            case NoiseLevel: return off(grit);
            case RvMix: return space > 0 ? up(.5f, space) : off(space);
            case DlMix: return space > 0 ? up(.26f, space * .7f) : off(space);
            case RvAir: return space > 0 ? up(.7f, space) : s;
            default: return s;
        }
    }

    static bool sewn(int i) { if (!jumps(i)) return false; for (auto& q : kOsc) if (i == q.wave || i == q.oct || i == q.voices || i == q.stack || i == q.invert) return true; return i == O1Oct || i == FType || i == FDriveType || i == InsModel; } // a list that a held note's sound jumps with
    static bool stacked(int i) { for (auto& q : kOsc) if (i == q.mix || i == q.width || i == q.level || i == q.voices || i == q.shape || i == q.stack || i == q.pan) return true; return false; }
    // Places the unison stacks. Only runs when one of their settings moves, and notes share the result.
    void restack(int o, float a, int n) {
        const float* v = patch.v; const OscParams& q = kOsc[o]; const int count = (int)std::lround(v[q.voices]), shape = (int)v[q.shape], chord = (int)v[q.stack], key = count | shape << 8 | chord << 16;
        const Stack& was = pool[o][at[o]]; Stack& s = scratch; layoutStack(s, count, (Spread)shape, chord, v[q.mix], v[q.width], v[q.level] * (o ? .55f : .42f), o > 0);
        if (const float pan = v[q.pan]; pan != 0) for (int i = 0; i < s.n; ++i) { s.gl[i] *= std::min(1.f, 1 - pan); s.gr[i] *= std::min(1.f, 1 + pan); }
        if (key != keys[o]) { blend[o] = keys[o] && anyActive() ? .04f : 0; keys[o] = key; } // voices fade in and out instead of clicking
        if (blend[o] > 0 && (blend[o] -= n / (float)patch.sr) > 0) {
            for (int i = 0; i < kMaxUnison; ++i) { if (i >= s.n && i < was.n) { s.ratio[i] = was.ratio[i]; s.spread[i] = was.spread[i]; } s.gl[i] = was.gl[i] + (s.gl[i] - was.gl[i]) * a; s.gr[i] = was.gr[i] + (s.gr[i] - was.gr[i]) * a; }
            s.n = std::max(s.n, was.n);
        }
        pool[o][++at[o]] = s; patch.stack[o] = &pool[o][at[o]];
    }

    Stack pool[kOscs][kSteps + 1], scratch; int at[kOscs] = {}, keys[kOscs] = {}; float blend[kOscs] = {}; bool fresh = true, shaped = false;
    std::atomic<uint32_t> seq[kSeqSteps];
    std::atomic<float> norm[NumParams];
    static constexpr int kShapes = XSpace - XTone + 1; float shape[kShapes] = {}; bool bent = false; double tide[2] = {.2, .6}; float tilt[2][2] = {}, lean[4] = {1, 1, 0, 1}; // the shape knobs, and what they do to the finished sound: lows, highs, weight, sides
    std::atomic<uint32_t> turns{0}; uint32_t turnsSeen = 0; bool atRest = false; uint16_t lent[NumParams]; int numLent = 0; // how often a knob was turned, and what an LFO has for this step
    float smooth[NumParams] = {}, knob[NumParams] = {}, cached[NumParams]; Hand hands[NumParams], bendHand, wheelHand; int64_t moment = 0, struckAt = -4000000; // struckAt: when the organ's percussion was struck
    Patch patch{};
    FretHand fretHand;       // the guitars' fret hand (1.12): patch.hand points here
    Voice voices[kAll];
    Patch steps[kSteps];
    alignas(64) float mixBuf[Workers::kMax + 1][4][kBlock] = {}; bool bodies[Workers::kMax + 1] = {};
    int list[kAll] = {}, jobs = 0, together = 1, blockN = 0, blockRemaining = 0;
    bool multicore = false; float perNote = 0, tookLast = 0, ownTime = 0; int ownNotes = 0; uint32_t shared = 0; // how long a note takes, in seconds for each sample, as the audio thread has measured it lately on its own share
    struct alignas(64) Input : VoiceInput { Input& operator=(const VoiceInput& v) { VoiceInput::operator=(v); return *this; } };
    Input from[kAll], target[kAll]; int brisk[kAll] = {}; // brisk: samples left for a note that takes over to come to its own loudness
    uint32_t seen[kAll] = {}; alignas(64) uint32_t counter = 0; uint32_t rendered = 0; HeldKeys down; int host = -1;
    Effects fx;
    MorphBank bank;
    // Cutoff on Morph's bodies, once for all notes: 12 dB an octave. Its corner comes down from above hearing and has caught up with the knob, an octave or two over it, when that is an octave and a half under where it stood.
    struct BodyLowpass {
        float a[2] = {}, b[2] = {}, mix = 0;
        void process(float* L, float* R, int n, float shut, float hz, float over, float sr) {
            const float t = std::min(1.f, shut / 1.5f), s = t * t * (3 - 2 * t), top = .45f * sr, corner = std::clamp(top * std::pow(over * hz / top, s), 20.f, top);
            const float g = std::tan(3.14159265f * corner / sr), k = 1.4142f, c = 1 / (1 + g * (g + k)), to = std::min(1.f, shut / .1f), add = (to - mix) / n;
            for (int i = 0; i < n; ++i) { mix += add; for (int e = 0; e < 2; ++e) { float& x = (e ? R : L)[i]; const float v3 = x - b[e], v1 = c * (a[e] + g * v3), v2 = b[e] + g * v1; a[e] = 2 * v1 - a[e]; b[e] = 2 * v2 - b[e]; x += (v2 - x) * mix; } }
            mix = to; if (mix <= 0) *this = {};
        }
    } bodyLp;
    // How far over the knob the body's corner stays, as a factor: an octave, and up to two where the sound itself begins dark, so that a low bass keeps some of its body with Cutoff all the way down (the owner's ear).
    float bodyOver() const { return 2 * std::clamp(1400 / toReal(Cutoff, std::max(0.f, home.load(std::memory_order_relaxed))), 1.f, 2.f); }
    // How many octaves Cutoff is under where the sound had it, the mod wheel's opening taken off. Only where a filter takes the top away: not on high-passes, notches and vowels.
    float bodyShut(const Patch& p) const {
        const float at = home.load(std::memory_order_relaxed); if (at < 0) return 0; const int type = (int)p.v[FType];
        if (type == Filter::Off || type == 3 || type == 7 || type == 10 || (type >= 15 && type <= 18)) return 0;
        const float d = std::log2(toReal(Cutoff, at) / p.v[Cutoff]) - p.wheelOct; return d < .02f ? 0 : d;
    }
    PianoCase pianoCase; GuitarChamber guitarChamber;
    LowTone low, lowUp; bool both = false; float lowHz = 55; struct LowNow { float hz = 55, amp = 0; bool held = false, hit = false; uint32_t take = 0; float share = 1, filterHz = 20000; } lowOf[kAll][kSteps]; uint32_t lowTake = 0; // the low end (1.16): what each sounding note asks of it, step by step
    std::atomic<bool> struck[kSteps] = {};
    Rng rng{12345};
    double lfoPos = 0; double lfoPos2[2] = {}; float held2[2] = {}; Rng dice{991}; std::atomic<double> bpm{120};
    float shiver = 0; double shiverAt = 0; // the mod wheel's own vibrato, in cents, and where it is
    float held = 0, lastPitch = 6000, gain = 0; bool rested = true; std::atomic<float> bend{0}, wheel{0}, breath{1}, expression{1}; std::atomic<bool> pedalDown{false};
    bool haveLast = false;
    int64_t downAt[kVoices] = {}; bool early[kVoices] = {}, anyEarly = false; // see earlyOff()
    Arp arp; bool isKey[kVoices] = {}, keyDown[kVoices] = {}; uint32_t pressed[kVoices] = {}; float arpCents[kAll] = {}, arpGain[kAll], arpVel[kAll];
    std::atomic<float> scope[kScope] = {}; std::atomic<uint32_t> scopeW{0}; std::atomic<float> peak[2] = {}; float lowS[2] = {}, lowAmt = 0, rest[2] = {}, over = 1; double quietFor = 0;
    struct ChopRun { bool was = false, running = false, synced = false; int deck = kDeckStop; double beat = 0, kept = -1, foot = -1; /* until when the pianist's pedal is down */ float usual = .8f; /* how loud most of its notes are */ bool back = false; /* a new key took over from one just let go */ long loop = LONG_MIN; int next = 0, count = 0, sounds = 0, line = -1, rootPc = 9, minor = -1, keyVoice = -1, keyNote = 60; int sound[kChopVoices] = {}; double ends[kChopVoices] = {}; int builtPc = 9, builtMinor = -1; uint32_t held = 1, builtHeld = 1; ChopNeck neck; double origin = 0, left = -1e9; bool fresh = false, throws = false; long take = 0, done = -1, struck = 0; float vary = .5f, loose = 1, hand = 0; bool player = false, pianist = false; }; // held: the chord under the hand, a bit for each semitone over its root; origin: the song's beat a lick started on; left: where its last key was let go; fresh: its first stroke still sounds if the key came a little late; throws: one of its strokes goes into the echo and the rest stay out; take: how often it has been played before this start, so that a guitarist never starts it quite the same; done: the last time round that sounded; vary: the Variance it was built with; loose: what that leaves each stroke to stray; player: a bass phrase on a synth sound has one; struck: strokes played so far
    struct ChopBend { bool on = false, release = false; uint32_t age = 0; int64_t at = 0; float to = 0, rise = .4f, hold = 0, vibHz = 0, vibDepth = 0, vibAfter = 0; }; // a performance note's bend and vibrato (1.12)
    ChopBend chopBend[kChopVoices]; int8_t chopStr[kChopVoices] = {}; // and which string each phrase voice plays
    struct ChopTie { int key = -1, note = 60; uint32_t age = 0; float base = 6000, gain = 1, vel = .8f, touch = 0, step = -1; }; // the key a phrase note follows, and the note's own pitch, loudness, velocity, brightness and accent
    ChopTie chopTie[kChopVoices]; int keyNote[kVoices] = {}; uint32_t keyNoteAge[kVoices] = {}; // the note each held key was pressed as
    ChopRun chop; ChopSettings chopLive, chopShared; ChopNote chopPass[kChopMost]; mutable std::atomic<bool> chopBusy{false}; std::atomic<uint32_t> chopVersion{0}; uint32_t chopSeen = 0;
    int chopAsk = 0; std::atomic<int> chopDeckNow{0}; VoiceInput deckIn = [] { VoiceInput i; i.velocity = .8f; i.gainL = i.gainR = .15f + .65f * .64f; return i; }(); // Play's own key: a velocity of .8, as the window's keyboard plays it
    std::atomic<double> transBeat{0}; std::atomic<bool> transPlaying{false}, transFresh{false}, songFresh{false}, chopAgain{false}; double songAt = 0; bool songOn = false; std::atomic<double> songLoops{0}; std::atomic<int> songEnds{0}, hostEnds{0}; std::atomic<uint32_t> hostStops{0}; // the song's beat now, for a pump and the LFOs that follow the song, and how far a looping pattern has gone round
    std::atomic<float> chopAt{-1}; std::atomic<bool> ringingNow{false}, playedNow{false}; std::atomic<int> chopRound{0}, stepAt{-1}; std::atomic<float> filterAt{0};
    Workers workers; // last member: stops before anything it uses is destroyed
};

} // namespace engine
