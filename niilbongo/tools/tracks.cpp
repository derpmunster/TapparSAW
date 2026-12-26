// Which pad of each kit goes to which of the eight tracks of its multitrack version (engine/Tracks.h), for people and for programs.
// g++ -std=c++17 -O1 -w -I. niilbongo/tools/tracks.cpp -o tracks && ./tracks <folder>
#include <cstdio>
#include <fstream>
#include "../engine/KitSwitch.h"
using namespace nb;
int main(int argc, char** argv) {
    const std::string folder = argc > 1 ? argv[1] : "."; std::ofstream md(folder + "/NiilBongo multitrack layout.md"), csv(folder + "/NiilBongo multitrack layout.csv");
    md << "# NiilBongo multitrack layout\n\nEvery kit on eight mixer tracks: +1 is the first mixer track after NiilBongo's own, +8 the eighth. In a VST3 host they are the outputs 1 to 8 after the main one. The drum kits have the same eight tracks, so a mixer made for one fits the others (Jazz has its brushes on +8); each percussion kit and the cinematic kit has tracks of its own.\n";
    csv << "kit,track,track name,pad,note,sound\n"; static const char* note[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    for (int place = 0; place < kNumFactoryKits; ++place) {
        const Kit k = factoryKit(kitAt(place)); md << "\n## " << k.name << "\n\n| Track | Name | Pads |\n| --- | --- | --- |\n";
        for (int t = 1; t <= kTracks; ++t) { std::string pads;
            for (int i = 0; i < kPads; ++i) if (!k.pad[i].empty() && trackOf(k, i) == t) { char at[8]; std::snprintf(at, sizeof at, "%c%d", 'A' + i / kPadsPerBank, i % kPadsPerBank + 1); const int n = kFirstNote + i;
                pads += (pads.empty() ? "" : ", ") + std::string(k.pad[i].name) + " (" + at + ")"; csv << k.name << ',' << t << ",\"" << trackName(k, t) << "\"," << at << ',' << note[n % 12] << n / 12 << ",\"" << k.pad[i].name << "\"\n"; }
            md << "| +" << t << " | " << trackName(k, t) << " | " << pads << " |\n"; }
    }
}
