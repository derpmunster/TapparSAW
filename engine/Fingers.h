// MPE: a controller whose keys feel each finger by itself gives every note a MIDI channel of its own, 2 to 16, and sends what that finger does on it. Channel 1 speaks for all notes, as any keyboard does.
// Some hosts pass that on channel by channel (Ableton Live in its MPE mode), so the VST3 and the standalone app both need this (1.17). Hosts that turn it into VST3's note expression, as Cubase does, need nothing here.
// Without MPE every channel speaks for all notes, as it always did.
#pragma once
#include <algorithm>
#include "Voice.h"

namespace engine {

struct Fingers {
    static constexpr float kBend = 4800;   // cents: the standard's 48 semitones up or down for a single note
    static constexpr int kSlide = 74;      // the controller number of a finger that moves along its key
    struct Finger { float bend = 0, slide = 64 / 127.f, landed = 64 / 127.f, press = 0; } of[16]; // -1 to 1, then 0 to 1

    static bool has(int channel) { return channel > 0 && channel < 16; }
    // The note as its finger holds it now. The slide counts from where the finger landed: some controllers start each note in the middle, others where the key is touched, and a host's own notes may have none
    void land(int channel) { of[channel].landed = of[channel].slide; }
    VoiceInput hold(VoiceInput in, int channel) const { const Finger& f = of[channel]; in.pitchCents += kBend * f.bend; in.modX = std::clamp(2 * (f.slide - f.landed) + f.press, -1.f, 1.f); return in; }

    // How a host or a controller says that it speaks MPE: CC 100 = 6 and CC 101 = 0, then the number of channels as CC 6. Returns 1 for that, 0 when it stops, -1 for anything else.
    // A VST3 host sends the three in one block, in any order. `now` counts blocks, or messages
    int says(int cc, int value, uint32_t now) {
        if (cc == 100) low = value; else if (cc == 101) high = value; else if (cc == 6) { count = value; came = now; } else return -1;
        if (low != 6 || high != 0 || count < 0 || came != now) return -1;
        const int is = count > 0; *this = {}; return is; // everything starts from its middle again
    }
private:
    int low = -1, high = -1, count = -1; uint32_t came = 0;
};

} // namespace engine
