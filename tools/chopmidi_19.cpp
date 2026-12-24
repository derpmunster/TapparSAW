// Writes every Axechops phrase, lick and piano part as a MIDI file, for the zip: <folder>/<genre>/<style>/<name> (A <scale>).mid, one pass as written,
// in A and the phrase's own scale (named as Save as MIDI in the window names it), at the tempo it was written for.
//   g++ -std=c++17 -O2 tools/chopmidi_19.cpp -o /tmp/chopmidi && /tmp/chopmidi "/tmp/Axechops MIDI"
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include "../engine/ChopMidi.h"
using namespace engine; namespace fs = std::filesystem;
int main(int argc, char** argv) {
    const fs::path root = argc > 1 ? argv[1] : "Axechops MIDI"; int n = 0;
    for (int i = 0; i < kNumChops; ++i) {
        const ChopInfo& c = kChops[i]; ChopSettings s; s.player = 0; /* as written */ s.chop = i;
        const fs::path dir = root / kChopGenreNames[c.genre] / kChopSubNames[c.genre][c.sub]; fs::create_directories(dir);
        const auto f = chopMidiFile(chopNotes(s, 9), c.bpm, c.name, chopBeats(s, false, 1)); std::string scale = kChopScaleNames[c.scale]; for (auto& ch : scale) ch = (char)std::tolower((unsigned char)ch);
        std::ofstream o(dir / (std::string(c.name) + " (A " + scale + ").mid"), std::ios::binary); o.write((const char*)f.data(), (std::streamsize)f.size()); ++n;
    }
    std::ofstream r(root / "Read me.txt"); r << "Axechops: " << n << " phrases, licks and piano parts from TapparSAW as MIDI files, by genre and style.\n"
        "Each is one pass as written, in A and in the scale named in brackets, at the tempo it was written for (the file says it).\n"
        "Phrases with the same first word belong together: bass, chords, lead and arp over the same chords.\n"
        "The folder Licks has the licks and riffs for guitars and basses and the piano parts for two hands, 4 to 8 bars each.\n"
        "Inside TapparSAW they play in any key and scale, at the song's tempo, with Flair. Free to use in your music.\n";
    std::printf("%d MIDI files in %s\n", n, root.string().c_str());
}
