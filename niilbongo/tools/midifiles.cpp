// Writes every factory groove as a MIDI file, as dragging it out of the window does (feel included), sorted by kit:
//   g++ -std=c++17 -O2 -w -I. niilbongo/tools/midifiles.cpp engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/nbmidi && /tmp/nbmidi <folder>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
#include <filesystem>
using namespace nb;
int main(int argc, char** argv) {
    if (argc < 2) return 1;
    int notes[kPads]; for (int i = 0; i < kPads; ++i) notes[i] = kFirstNote + i;
    auto p = std::make_unique<Pattern>(); int n = 0;
    for (int i = 0; i < kNumFactoryGrooves; ++i) {
        const FactoryGroove& g = kFactoryGrooves[i]; if (g.hidden) continue; readGroove(writtenAnew(g.number), *p); p->number = g.number; oneHat(*p, factoryKit(g.kit)); timeHand(*p, 1); twoHands(*p); realHats(*p); playRolls(*p, 1); // 1.0.12: as the engine plays it
        const std::filesystem::path dir = std::filesystem::path(argv[1]) / kFactoryKits[g.kit].name; std::filesystem::create_directories(dir);
        char name[96]; std::snprintf(name, sizeof name, "%s %d bpm.mid", g.name, (int)g.bpm);
        const std::vector<uint8_t> m = grooveMidi(*p, notes, g.bpm);
        if (FILE* f = std::fopen((dir / name).string().c_str(), "wb")) { std::fwrite(m.data(), 1, m.size(), f); std::fclose(f); ++n; }
    }
    std::printf("%d files\n", n);
}
