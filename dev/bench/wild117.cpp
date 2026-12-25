// Every preset under a careless hand: two seconds of overlapping keys, bend, wheel, pedal, and any knob or list turned by the song (the player of old117.cpp), then all keys let go. Does it burst
// over the limiter's ceiling (1.5), was the net at the engine's end needed, and does it fall silent again? Prints the presets that don't, and what was turned.
//   wild117 <lane> <lanes> [seed]        (four lanes side by side: 80 s)
//   g++ -std=c++17 -O2 -w -I. dev/bench/wild117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -march=native -lpthread -o /tmp/wild117
// One kind may stay: an echo whose Feedback stands near 100 % sings on, at a steady -20 dB or so. The guide says it does.
#define main oldMain
#include "dev/bench/old117.cpp"
#undef main

int main(int argc, char** argv) {
    using namespace engine;
    const int lane = atoi(argv[1]), lanes = atoi(argv[2]), seed = argc > 3 ? atoi(argv[3]) : 1; int n = 0, bad = 0;
    for (int p = lane; p < kNumPresets; p += lanes) {
        auto i = std::make_unique<Instrument>(); Synth& s = i->synth; s.setSampleRate(48000); s.setMulticore(false); i->loadPreset(p); ++n;
        std::string turned;
        const Heard h = wild<Instrument, VoiceInput>(*i, (unsigned)seed * 7919u + (unsigned)p, kPresets[p].category ? 60.f : 36.f, [&](auto& s, int k, float x, bool) {
            const int q = k % NumParams; if (q == ArpHold || q == Volume) return; // a held arpeggio goes on by itself, and louder is louder
            char v[64]; formatValue(q, x, v, sizeof v); s.set(q, x); turned += std::string(kParams[q].id) + " " + v + ", ";
        });
        float top = 0; for (auto* side : {&h.L, &h.R}) for (float x : *side) top = std::max(top, std::fabs(x));
        const float release = toReal(ARel, s.get(ARel)); const bool holds = s.get(ArpHold) > .5f;
        double t = 0, e[2] = {}; for (const double most = 40 + release * .003; !s.asleep() && t < most; t += 512 / 48000.) { // e: the last second of all, and the one 20 seconds before
            float L[512], R[512]; s.render(L, R, 512); if (const int k = t >= most - 1 ? 1 : t >= most - 21 && t < most - 20 ? 0 : -1; k >= 0) for (int j = 0; j < 512; ++j) e[k] += .5 / 48000 * (L[j] * L[j] + R[j] * R[j]); }
        const bool stays = !s.asleep() && !holds; const int caught = Synth::rescued.exchange(0);
        if (!stays && top <= 1.52f && !caught) continue;
        ++bad; std::printf("%-26s top %.2f, %s after %.0f s, release %.0f ms, caught %d  ", kPresets[p].name, top, stays ? "still sounds" : "silent", t, release, caught);
        if (stays) std::printf("%.0f dB, 20 s before %.0f; the echo's Mix %.0f %%, Feedback %.0f %%, Reso %.0f %%  ", 10 * std::log10(e[1] + 1e-15), 10 * std::log10(e[0] + 1e-15), 100 * toReal(DlMix, s.get(DlMix)), 100 * toReal(DlFeed, s.get(DlFeed)), 100 * toReal(DlRes, s.get(DlRes)));
        std::printf("%s\n", turned.substr(0, 600).c_str());
    }
    std::printf("== %d presets, %d to look at\n", n, bad); return 0;
}
