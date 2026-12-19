// Renders one pad of a factory kit as the window's drag-out does. usage: hit <kit index> <pad index> <out.wav> [velocity]
#include <cstdio>
#include <cstdlib>
#include "../engine/Drums.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
int main(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "usage: hit <kit> <pad> <out.wav> [velocity]\n"); return 1; }
    const int kit = std::atoi(argv[1]), pad = std::atoi(argv[2]); if (kit < 0 || kit >= nb::kNumFactoryKits || pad < 0 || pad >= nb::kPads) return 1;
    nb::Kit k = nb::factoryKit(kit); k.master[nb::MLimit] = 0; k.pad[pad].fx.reverb = 0; k.pad[pad].fx.delay = 0; // the sound itself
    std::printf("%s / %s\n", k.name, k.pad[pad].name);
    return nb::writeWav(argv[3], nb::renderPad(k, pad, argc > 4 ? (float)std::atof(argv[4]) : 1.f, 48000), 48000) ? 0 : 1;
}
