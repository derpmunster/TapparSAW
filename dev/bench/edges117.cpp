// Is a sound too sharp or too muddy for its kind, and are its lows in the middle (1.17)? What Polish looks at in the window (engine/Maker.h), for presets and drafts.
// Until 1.16 every preset went through Polish at the end. In 1.17 they don't, because the owner has heard them as they are: so look here before a new sound goes to their ear.
//   edges117 [names...]  ->  name | kind | sides against the middle under 150 Hz (dB; over -9 wants BassMono=1) | nine octaves (to 90, 180, 360, 720, 1440, 2880, 5760, 11520 Hz and above): dB over what sounds of that kind stay under
// Without names: every synth, lead, pad, pluck and bass. Drafts as everywhere: SYNTHS117=<changes file> edges117 "Name@new" "Init@Name".
// What the owner took goes up to 3 dB over between 1.4 and 6 kHz, an acid line's squelch up to 11, a lead's lower octave up to 9 (90 to 180 Hz).
//   g++ -std=c++17 -O2 -w -I. dev/bench/edges117.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/edges117
#include <atomic>
#include <cstdio>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "dev/bench/versions117.h"
#include "engine/Maker.h"
using namespace engine;
int main(int argc, char** argv) {
    std::vector<std::string> todo(argv + 1, argv + argc); if (todo.empty()) for (int p = 1; p < kNumPresets; ++p) if (kPresets[p].category <= KPluck) todo.push_back(kPresets[p].name);
    std::vector<std::string> out(todo.size()); std::atomic<size_t> next{0}; std::vector<std::thread> crew;
    for (unsigned t = 0; t < std::max(1u, std::thread::hardware_concurrency()); ++t) crew.emplace_back([&] { for (size_t k; (k = next++) < todo.size();) {
        auto i = std::make_unique<Instrument>(); i->loadPreset(versions::preset(todo[k])); versions::put(i->synth, todo[k]); const int kind = versions::kind(todo[k]); const Heard h = listen(*i, kind);
        char line[240]; int n = snprintf(line, sizeof line, "%s|%d|%.1f|", todo[k].c_str(), kind, i->synth.get(BassMono) > .5f ? -60.f : h.lowSide); for (int o = 0; o < kOctaves9; ++o) n += snprintf(line + n, sizeof line - n, " %.1f", excess(h, kind, o)); out[k] = line; } });
    for (auto& t : crew) t.join(); for (const auto& l : out) puts(l.c_str());
}
