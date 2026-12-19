// Writes every Axechops phrase as a MIDI file, for the zip: <folder>/<genre>/<style>/<name>.mid, one pass as written,
// in A (the phrase's own scale), at the tempo it was written for.
//   g++ -std=c++17 -O2 tools/chopmidi_19.cpp -o /tmp/chopmidi && /tmp/chopmidi "/tmp/Axechops MIDI"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "../engine/ChopMidi.h"
using namespace engine; namespace fs = std::filesystem;
int main(int argc, char** argv) {
    const fs::path root = argc > 1 ? argv[1] : "Axechops MIDI"; int n = 0;
    for (int i = 0; i < kNumChops; ++i) {
        const ChopInfo& c = kChops[i]; ChopSettings s; s.chop = i;
        const fs::path dir = root / kChopGenreNames[c.genre] / kChopSubNames[c.genre][c.sub]; fs::create_directories(dir);
        const auto f = chopMidiFile(chopNotes(s, 9), c.bpm, c.name); std::ofstream o(dir / (std::string(c.name) + ".mid"), std::ios::binary); o.write((const char*)f.data(), (std::streamsize)f.size()); ++n;
    }
    std::ofstream r(root / "Read me.txt"); r << "Axechops: " << n << " phrases from TapparSAW 1.9 as MIDI files, by genre and style.\n"
        "Each is one pass as written, in A (minor or major as the phrase was written), at the tempo it was written for.\n"
        "Inside TapparSAW they play in any key and scale, at the song's tempo, with Flair. Free to use in your music.\n";
    std::printf("%d MIDI files in %s\n", n, root.string().c_str());
}
