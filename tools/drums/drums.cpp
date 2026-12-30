// The drums under 1.24's reel: loops of four bars from NiilBongo 1.5.0, the drum synth beside TapparSAW, with its own kits and grooves (the owner, 2026-12-29: "let's showcase the more modern
// sounds more. Focus on Trance, House, and Drum and Bass"). Kept as a record: the loops lie in tools/drums/, and the reel only reads them. NiilBongo's sounds are all synthesized, no recordings.
// Built from a checkout of the tag niilbongo-v1.5.0 (its folder is N here):
//   (cd N && g++ -std=c++17 -O2 -w -I. <this file> engine/Imprints.cpp engine/Bodies.cpp engine/AudioFile.cpp -lpthread -o /tmp/drums124)
//   /tmp/drums124 <out.f32> <kit> <groove> <bpm> <bars> <seed of the fill>        48 kHz stereo floats: that many bars, whose end goes on into their beginning, and then a second and a half that ring out
// 1.25's techno loops the same way: kit 1, 134 BPM, 4 bars, seed 5; grooves 17 (techno-drive), 24 (techno-acid), 31 (techno-loop) and 25 (techno-peak); then ffmpeg -c:a libvorbis -q:a 6.
// The kit's Mix setting, mastered as in NiilBongo's own reel (niilbongo/tools/reel/master.h), and Flair plays a fill of half a bar at the end of every fourth bar.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <mutex>
#include "niilbongo/tools/reel/master.h"
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
int main(int argc, char** argv) {
    if (argc < 7) return 1;
    const int kit = atoi(argv[2]), num = atoi(argv[3]), bars = atoi(argv[5]); const double bpm = atof(argv[4]); auto d = std::make_unique<Drums>();
    d->setSampleRate(48000); d->kit = factoryKit(kit); d->kit.applyFx(2, false); d->setTempo(bpm);
    { std::lock_guard<std::mutex> g(d->edit); d->flair.on = true; d->flair.seed = (uint32_t)atoi(argv[6]); d->flair.part[FFill] = {4, 8, 2, .5f}; d->flair.part[FVary] = {0, 16, 0, 0}; d->flair.part[FHits] = {0, 16, 0, 0}; d->flair.part[FPause] = {0, 4, 2, 0}; d->setGroove(num); }
    d->grooveOn = true; const int one = (int)std::lround(48000 * 240 / bpm * bars), two = 2 * one, all = two + 72000; float L[480], R[480], *o[2] = {L, R}; master::Stereo x; // twice round: the second time is the loop
    for (int at = 0, n; at < all; at += n) { if (at >= two) d->grooveOn = false; n = std::min(480, (at < two ? two : all) - at); d->render(o, 1, n); for (int i = 0; i < n; ++i) { x.push_back(L[i]); x.push_back(R[i]); } }
    master::Settings s; s.squash = .15; const master::Report r = master::run(x, two, s);
    FILE* f = fopen(argv[1], "wb"); for (int i = 2 * one; i < 2 * all; ++i) { const float y = (float)x[i]; fwrite(&y, 4, 1, f); } fclose(f);
    printf("%s at %g: %.1f to %.1f LUFS, limiter %.1f dB\n", kFactoryGrooves[grooveIndex(num)].name, bpm, r.in, r.out, r.limited);
}
