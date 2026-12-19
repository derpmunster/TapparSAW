// Renders one sound from a list of "field=value" pairs (field numbers as in Sound), to try settings and measure them.
// usage: try <out.wav> <velocity> "0=10 1=340 2=4 ..." [more layers]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "../engine/Drums.h"
#include "../engine/Factory.h"
#include "../engine/KitFile.h"
int main(int argc, char** argv) {
    if (argc < 4) { std::fprintf(stderr, "usage: try <out.wav> <velocity> \"field=value ...\" [more layers]\n"); return 1; }
    auto k = std::make_unique<nb::Kit>(); k->master[nb::MLimit] = 0; std::snprintf(k->pad[0].name, sizeof k->pad[0].name, "Try");
    for (int l = 0; l + 3 < argc && l < nb::kLayers; ++l) { nb::Sound s; nb::readFields(argv[3 + l], argv[3 + l] + std::strlen(argv[3 + l]), s.f(), nb::Sound::kCount); s.on = 1; k->pad[0].layer[l] = s; }
    return nb::writeWav(argv[1], nb::renderPad(*k, 0, (float)std::atof(argv[2]), 48000, 14), 48000) ? 0 : 1;
}
