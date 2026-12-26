// The multitrack kits (1.1.0): which of eight mixer tracks (or outputs) after the first each pad of a kit plays on, and what the track is called.
// The numbers and the names of a factory kit's tracks are what mixer presets are made for: once released they stay as they are.
#pragma once
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include "Factory.h"

namespace nb {

constexpr int kTracks = 8;
struct TrackPlan { const char* kit; const char* name[kTracks]; const char* pads[kTracks]; }; // pads by their number, 0 is A1, 16 is B1

inline const char* const kDrumTracks[kTracks] = {"Kicks and subs", "Snares", "Claps and snaps", "Toms", "Hats", "Cymbals", "Percussion", "Hits and effects"}; // every drum kit but Jazz, and the user's own
// A percussion kit has no kick and snare: the low drums are on 1, open strokes on 2, slaps on 3, wood on 4, shakers on 5, bells on 6, and what is the kit's own on 7 and 8
inline const TrackPlan kTrackPlans[] = {
    {"Jazz", {"Kicks", "Snares", "Snaps", "Toms", "Hats", "Cymbals", "Percussion", "Brushes"}, // a drum kit, but its brushes on the snare are quiet, and want a track of their own
        {"0 24", "1 2 20 21", "27", "5 7 9 11 12 14 25 42 43 48 49 50", "6 8 10 26 44", "13 15 16 17 22 23 45 46 47", "28 29", "3 4 18 19 32 33 34 35 36 37 38 39 40 41"}},
    {"Latin", {"Surdos", "Congas and bongos", "Slaps and touches", "Wood", "Shakers and scrapers", "Bells", "Timbales", "Cuicas and whistle"},
        {"18 19", "0 3 4 5 6 32", "1 2 33 34 35 36 37", "12 25 30", "13 14 15 24 26 27", "10 11 16 17", "7 8 9 23", "20 21 22 28 29"}},
    {"Afro", {"Low drums", "Djembes and drums", "Slaps and touches", "Wood and claps", "Shakers", "Bells", "Balafons and log drums", "Talking drums and udus"},
        {"0 3 24", "1 4 5 21 25 29", "2 26 30 32 34 35", "18 19", "9 20 23 31", "6 16 17", "12 13 14 15 22", "7 8 10 11 27 28 33"}},
    {"Middle Eastern", {"Low drums", "Frame drums and naqqaras", "Slaps and touches", "Wood and claps", "Shakers", "Bells and zills", "Riq", "Davul and rolls"},
        {"0 7 22 23", "8 12 13 16 17", "1 2 3 24 26 27 32 33 34 35", "14 15 25", "20 28 29", "11 18 19", "4 5 6", "9 10 21"}},
    {"Indian", {"Low drums", "Tablas and drums", "Slaps and touches", "Clay and wood", "Shakers", "Bells and manjiras", "Mridangam", "Kanjira and damru"},
        {"4 5 7 19 26", "0 1 3 8 21 27", "2 6 20 32 33", "12 13 24", "17 22 29", "15 16 18 23", "9 10 11 34", "14 25 28"}},
    {"Orchestral", {"Bass drums", "Timpani and concert toms", "Snares", "Wood", "Shakers", "Cymbals and gongs", "Tuned bars and bells", "Hits and effects"},
        {"0 1", "2 3 23 32 33 34", "4 5", "15 16 24 25 26", "17 18 27 29", "6 7 8 9 10", "11 12 13 14 22", "19 20 21 28"}},
    {"Foley", {"Low thumps", "Knocks and taps", "Claps and snaps", "Wood and sticks", "Rustles and shakes", "Metal and glass", "Bottle and rubber notes", "Effects"},
        {"0 2 13 18", "1 23", "8 9 22", "12 25 26", "6 7 19 24", "3 4 10 11 14 20", "5 21", "15 16 17"}},
    {"Metal and Bells", {"Low booms", "Big metal hits", "Small metal hits", "Cowbells and triangles", "Chimes and jingles", "Gongs and sheets", "Bells", "Springs and chains"},
        {"5 6", "10 17 18", "0 9 15", "3 4 11 12", "13 20", "7 16", "1 2 8 19 22", "14 21 23"}},
    {"Synthetic", {"Kicks and subs", "Snare and noise", "Zaps", "Clicks and blips", "Toms", "Shakers", "Tuned percussion", "Effects"},
        {"10 11 19", "13 18", "0 1 2 3", "4 5 14 15", "7 32 33 34", "20 21", "6 8 9 16 17", "22 23 31"}},
    {"Cinematic Acoustic", {"Giant and bass drums", "Taikos, toms, frame drums", "Timpani", "Sticks and wood", "Steel and doors", "Cymbals and tam-tam", "Piano, strings and bell", "Bowed metal"},
        {"4 5 6 7 8 9 10 11", "0 1 2 3 12 13 14 15 20 21 22 23", "16 17 18 19", "24 25 26 27 28 29 30 31", "36 37 38 39 60 61 62 63", "32 33 34 35 40 41 42 43", "48 49 50 51 52 53 54 55 56 57 58 59", "44 45 46 47"}},
    {"Cinematic Synthetic", {"Pulse booms and drops", "Crushed booms and rumbles", "Brass and voices", "Slams and implosions", "Glitches and sparks", "Risers", "Downlifters", "Fly-bys and sucks"},
        {"0 1 2 3 4 5 6 7", "8 9 10 11 12 13 14 15", "16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31", "32 33 34 35 44 45 46 47", "36 37 38 39 40 41 42 43", "48 49 50 51", "52 53 54 55", "56 57 58 59 60 61 62 63"}},
    {"Cinematic Fantasy", {"Deep drums and giants", "Forge and drum circle", "Dragons and demon", "Metal, screams and light", "Horn", "Organ and ice", "Voices", "Storms and heartbeats"},
        {"0 1 2 3 52 53 54 55", "8 9 10 11 56 57 58 59", "4 5 6 7 20 21 22 23 24 25 26 27", "12 13 14 15 16 17 18 19 44 45 46 47", "32 33 34 35", "28 29 30 31 36 37 38 39", "60 61 62 63", "40 41 42 43 48 49 50 51"}},
};
inline const TrackPlan* trackPlan(const Kit& k) { if (k.kind != UserKit) for (const TrackPlan& t : kTrackPlans) if (!std::strcmp(t.kit, k.name)) return &t; return nullptr; }

// Where a pad belongs by the words of its name: all drum kits, and a kit of the user's own
inline int trackOfName(const char* name) {
    std::string w = " "; for (const char* c = name; *c; ++c) w += std::isalnum((unsigned char)*c) ? (char)std::tolower((unsigned char)*c) : ' '; w += ' ';
    auto has = [&](std::initializer_list<const char*> l) { for (const char* a : l) if (w.find(" " + std::string(a) + " ") != std::string::npos) return true; return false; };
    if (has({"tom", "toms"})) return 4;
    if (has({"clap", "claps", "snap", "snaps"})) return 3;
    if (has({"kick", "kicks", "sub", "bd"}) || w.rfind(" 808 ", 0) == 0) return 1;
    if (has({"hat", "hats", "hihat", "hh"})) return 5;
    if (has({"crash", "ride", "splash", "china", "chinese", "cymbal", "cymbals", "stack"})) return 6;
    if (has({"snare", "snares", "sd", "rim", "rimshot", "brush", "swish"}) || (has({"stick"}) && !has({"click"}))) return 2;
    if (has({"hit", "hits", "impact", "stab", "zap", "blip", "laser", "clank", "robot", "siren", "horn", "gunshot", "scratch", "vinyl", "noise", "riser", "sweep", "swell", "downlifter", "uplifter", "drop", "boom", "glitch", "fx"})) return 8;
    return 7;
}
inline int trackOf(const Kit& k, int pad) { // 1 to 8
    if (const TrackPlan* t = trackPlan(k)) for (int n = 0; n < kTracks; ++n) for (const char* a = t->pads[n]; *a;) { char* b; if ((int)std::strtol(a, &b, 10) == pad) return n + 1; if (b == a) break; a = b; }
    return trackOfName(k.pad[pad].name);
}
inline const char* trackName(const Kit& k, int track) { const TrackPlan* t = trackPlan(k); return track < 1 || track > kTracks ? "" : t ? t->name[track - 1] : kDrumTracks[track - 1]; }

// A kit on its eight tracks. An empty pad gets one too, so that a sound put there later doesn't end up on the main output
inline void spread(Kit& k) { k.multi = true; for (int i = 0; i < kPads; ++i) k.pad[i].fx.output = (float)trackOf(k, i); }

} // namespace nb
