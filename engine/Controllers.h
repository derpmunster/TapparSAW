// Knobs and faders of common MIDI controllers, and what each of them does on this synth.
// The numbers are the controllers' factory settings. A control that sends something else can be taught (see Learn in the window).
#pragma once
#include <atomic>
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "Params.h"

namespace engine {

struct ControllerProfile {
    const char *maker, *name;
    const char* names;          // parts of the device name, "|" between them; "=" wants the whole name
    const char *knobs, *faders; // control change numbers from left to right, top row first; "41/53" accepts either
    int perRow;                 // knobs in a row, for the picture
};

inline const ControllerProfile kControllers[] = {
    {"Akai", "APC Key 25", "APC Key 25", "48 49 50 51 52 53 54 55", "", 4},
    {"Akai", "LPD8", "LPD8", "1/70 2/71 3/72 4/73 5/74 6/75 7/76 8/77", "", 4},
    {"Akai", "MIDImix", "MIDI Mix|MIDImix", "16 20 24 28 46 50 54 58 17 21 25 29 47 51 55 59 18 22 26 30 48 52 56 60", "19 23 27 31 49 53 57 61 62", 8},
    {"Akai", "MPK Mini mk1, mk2", "MPKmini2|MPK mini mk|MPK mini 2|=MPK mini", "1 2 3 4 5 6 7 8", "", 4},
    {"Akai", "MPK Mini mk3, Plus, IV", "MPK mini 3|MPK mini Plus|MPK mini IV|MPK mini 4|MPKmini3", "70/24 71/25 72/26 73/27 74/28 75/29 76/30 77/31", "", 4},
    {"Akai", "MPK225", "MPK225", "22 23 24 25 26 27 28 29", "", 4},
    {"Akai", "MPK249, MPK261", "MPK249|MPK261", "22 23 24 25 26 27 28 29", "12 13 14 15 16 17 18 19", 8},
    {"Alesis", "V25, V49, V61", "=V25|=V49|=V61|Alesis V", "20 21 22 23", "", 4},
    {"Arturia", "BeatStep", "BeatStep", "10 74 71 76 77 93 73 75 114 18 19 16 17 91 79 72", "", 8},
    {"Arturia", "KeyLab, KeyLab Essential", "KeyLab|KL Essential", "74 71 76 77 93 18 19 16 17", "73 75 79 72 80 81 82 83 85", 9},
    {"Arturia", "MiniLab mkII", "MiniLab mkII|Arturia MiniLab", "74 71 76 77 93 73 75 18 19 16 17 91 79 72", "", 7},
    {"Arturia", "MiniLab 3", "MiniLab3|MiniLab 3|Minilab 3", "74/86 71/87 76/89 77/90 93/110 18/111 19/116 16/117", "82/14 83/15 85/30 17/31", 4},
    {"Behringer", "X-Touch Mini", "X-TOUCH MINI", "1 2 3 4 5 6 7 8 11 12 13 14 15 16 17 18", "9/10", 8},
    {"Korg", "nanoKONTROL", "=nanoKONTROL|nanoKONTROL SLIDER", "14 15 16 17 18 19 20 21 22", "2 3 4 5 6 8 9 12 13", 9},
    {"Korg", "nanoKONTROL2", "nanoKONTROL2", "16 17 18 19 20 21 22 23", "0 1 2 3 4 5 6 7", 8},
    {"Korg", "nanoKONTROL Studio", "nanoKONTROL Studio", "13 14 15 16 17 18 19 20", "2 3 4 5 6 8 9 12", 8},
    {"M-Audio", "Axiom 49, 61", "Axiom", "75 76 92 95 10 77 78 79", "74 71 91 93 73 72 5 84 7", 8},
    {"M-Audio", "Oxygen 25", "Oxygen 25", "74 71 91 93 73 72 5 84", "7", 8},
    {"M-Audio", "Oxygen 49, 61", "Oxygen 49|Oxygen 61|Oxygen49|Oxygen61", "75 76 92 95 10 77 78 79", "74 71 91 93 73 72 5 84 7", 8},
    {"M-Audio", "Oxygen Pro", "Oxygen Pro", "22 23 24 25 26 27 28 29", "12 13 14 15 16 17 18 19 41", 8},
    {"Native Instruments", "Komplete Kontrol, Kontrol S", "Komplete Kontrol|KONTROL S", "14 15 16 17 18 19 20 21", "", 8},
    {"Nektar", "Impact LX25, GX, SE25", "Impact LX25|Impact GX|SE25", "74 71 5 84 78 76 77 10", "7", 4},
    {"Nektar", "Impact LX49, LX61, LX88", "Impact LX|LX49|LX61|LX88|SE49|SE61", "74 71 5 84 78 76 77 10", "73 75 72 91 92 93 94 95 7", 8},
    {"Novation", "FLkey 37, 49, 61", "FLkey 37|FLkey 49|FLkey 61", "21 22 23 24 25 26 27 28", "41/53 42/54 43/55 44/56 45/57 46/58 47/59 48/60 7/61", 8},
    {"Novation", "FLkey Mini, Launchkey Mini, Launchkey 25", "FLkey Mini|Launchkey Mini|Launchkey 25|LK Mini|Launchkey MK2 25|Launchkey MK3 25|Launchkey MK4 25", "21 22 23 24 25 26 27 28", "", 8},
    {"Novation", "Impulse, SL MkIII", "Impulse|SL MkIII", "21 22 23 24 25 26 27 28", "41 42 43 44 45 46 47 48 49", 8},
    {"Novation", "Launch Control XL", "Launch Control XL", "13 14 15 16 17 18 19 20 29 30 31 32 33 34 35 36 49 50 51 52 53 54 55 56", "77 78 79 80 81 82 83 84", 8},
    {"Novation", "Launchkey 49, 61", "Launchkey", "21 22 23 24 25 26 27 28", "41/53 42/54 43/55 44/56 45/57 46/58 47/59 48/60 7/61", 8},
    {"Roland / Cakewalk", "A-300PRO, A-500PRO, A-800PRO", "A-PRO|A-300PRO|A-500PRO|A-800PRO", "74 71 65 2 5 76 77 78 10", "73 75 72 91 92 93 94 95 7", 9},
};
inline constexpr int kNumControllers = (int)(sizeof kControllers / sizeof kControllers[0]);

// Standard MIDI: for controllers without a profile. These numbers have an agreed meaning, so each goes where it belongs.
struct StandardCC { uint8_t cc; int param; };
inline constexpr StandardCC kStandardCCs[] = {{74, Cutoff}, {71, Reso}, {5, Glide}, {94, O1Detune}, {95, PhMix}, {93, ChMix}, {91, RvMix}, {73, AAtt}, {75, ADec}, {70, ASus}, {72, ARel}, {7, Volume}};

struct ControllerLayout {
    struct Control { int param = -1; int cc[2] = {-1, -1}; };
    std::vector<Control> knobs, faders; int perRow = 8;
    int at(int cc) const { for (auto* v : {&knobs, &faders}) for (auto& c : *v) if (c.cc[0] == cc || c.cc[1] == cc) return c.param; return -1; }
};

namespace detail {
inline std::vector<ControllerLayout::Control> controlsOf(const char* s) {
    std::vector<ControllerLayout::Control> v; char* e;
    while (*s) { ControllerLayout::Control c; c.cc[0] = (int)std::strtol(s, &e, 10); if (e == s) break; s = e; if (*s == '/') { c.cc[1] = (int)std::strtol(s + 1, &e, 10); s = e; } while (*s == ' ') ++s; v.push_back(c); }
    return v;
}
inline void give(std::vector<ControllerLayout::Control>& v, std::initializer_list<int> params) { size_t i = 0; for (int p : params) if (i < v.size()) v[i++].param = p; }
}

// Who gets what. Faders are the two envelopes in the order the window shows them, then Volume, as on the big analogue polys.
// Knobs start with the filter, then the super saw's own two, then the effects. Without faders the most wanted envelope times move to knobs.
inline ControllerLayout controllerLayout(int index) {
    ControllerLayout l; using detail::give;
    if (index < 0 || index >= kNumControllers) return l;
    const ControllerProfile& c = kControllers[index]; l.knobs = detail::controlsOf(c.knobs); l.faders = detail::controlsOf(c.faders); l.perRow = c.perRow;
    const size_t k = l.knobs.size(), f = l.faders.size();
    if (f >= 8) give(l.faders, {FAtt, FDec, FSus, FRel, AAtt, ADec, ASus, ARel, Volume}); else if (f == 4) give(l.faders, {AAtt, ADec, ASus, ARel}); else if (f == 1) give(l.faders, {Volume});
    if (k >= 24) give(l.knobs, {O1Level, O1Detune, O1Mix, O1Width, O2Level, O3Level, SubLevel, NoiseLevel, Cutoff, Reso, FEnv, FDrive, HiPass, LRate, LFilter, LPitch, DistMix, PhMix, ChMix, DlMix, DlFeed, RvMix, RvDecay, Glide});
    else if (k == 16) give(l.knobs, {Cutoff, Reso, FEnv, FDrive, O1Detune, O1Mix, DlMix, RvMix, FAtt, FDec, FSus, FRel, AAtt, ADec, ASus, ARel});
    else if (k == 14) give(l.knobs, {Cutoff, Reso, FEnv, FDrive, O1Detune, DlMix, RvMix, FAtt, FDec, FSus, AAtt, ADec, ASus, ARel});
    else if (k == 9) give(l.knobs, {Cutoff, Reso, FEnv, FDrive, O1Detune, O1Mix, ChMix, DlMix, RvMix});
    else if (k == 8 && f >= 4) give(l.knobs, {Cutoff, Reso, FEnv, FDrive, O1Detune, O1Mix, DlMix, RvMix});
    else if (k == 8) give(l.knobs, {Cutoff, Reso, FEnv, O1Detune, AAtt, FDec, ARel, RvMix});
    else give(l.knobs, {Cutoff, Reso, O1Detune, RvMix});
    return l;
}
// For a controller without a profile: the same eight controls, each waiting for a knob. Turning the knobs one at a time fills them in order.
inline ControllerLayout anyLayout() { ControllerLayout l; l.knobs.resize(8); l.perRow = 8; detail::give(l.knobs, {Cutoff, Reso, FEnv, O1Detune, AAtt, FDec, ARel, RvMix}); return l; }
// Numbers a knob can take: not the wheel, pedals, bank and data entry, or the channel messages, which mean something else while playing.
inline bool learnable(int cc) { return cc >= 2 && cc < 120 && cc != 6 && cc != 11 && cc != 32 && cc != 38 && !(cc >= 64 && cc <= 69) && !(cc >= 96 && cc <= 101); }
inline ControllerLayout standardLayout() { ControllerLayout l; l.perRow = 6; for (auto& s : kStandardCCs) { ControllerLayout::Control c; c.param = s.param; c.cc[0] = s.cc; l.knobs.push_back(c); } return l; }

// The profile for a device name, or -1. The longest match wins, so "Launchkey Mini" is not taken for a Launchkey.
inline int controllerFor(const std::string& device) {
    auto low = [](std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; };
    const std::string d = low(device); int best = -1; size_t size = 0;
    for (int i = 0; i < kNumControllers; ++i) {
        const std::string all = low(kControllers[i].names); size_t a = 0;
        while (a <= all.size()) { size_t b = all.find('|', a); if (b == std::string::npos) b = all.size(); std::string part = all.substr(a, b - a); a = b + 1;
            const bool whole = !part.empty() && part[0] == '='; if (whole) part.erase(0, 1); if (part.empty()) continue;
            if ((whole ? d == part : d.find(part) != std::string::npos) && part.size() >= size) { size = part.size() + (whole ? 1 : 0); best = i; } }
    }
    return best;
}

// The MIDI inputs switched on in FL Studio, from the settings file it keeps on a Mac (reg.xml). Of several versions, the newest counts.
inline std::vector<std::string> flInputs(const std::string& xml) {
    std::vector<std::string> path, found; int newest = -1; std::string value; size_t p = 0;
    auto attribute = [](const std::string& tag) { const size_t a = tag.find("Name=\""); if (a == std::string::npos) return std::string(); const size_t b = tag.find('"', a + 6); std::string s = tag.substr(a + 6, b == std::string::npos ? 0 : b - a - 6), o; for (size_t i = 0; i < s.size(); ++i) { if (s[i] == '&') { const size_t e = s.find(';', i); const std::string n = e == std::string::npos ? "" : s.substr(i + 1, e - i - 1); const char c = n == "amp" ? '&' : n == "lt" ? '<' : n == "gt" ? '>' : n == "quot" ? '"' : n == "apos" ? '\'' : 0; if (c) { o += c; i = e; continue; } } o += s[i]; } return o; };
    while ((p = xml.find('<', p)) != std::string::npos) {
        const size_t e = xml.find('>', p); if (e == std::string::npos) break; const std::string tag = xml.substr(p + 1, e - p - 1); p = e + 1;
        if (!tag.compare(0, 4, "Key ") || tag == "Key") { if (tag.back() != '/') path.push_back(attribute(tag)); }
        else if (tag == "/Key") { if (!path.empty()) path.pop_back(); }
        else if (!tag.compare(0, 6, "Value ") && attribute(tag) == "Enabled" && path.size() >= 4) {
            const size_t n = path.size(), b = xml.find('<', p); const std::string& version = path[n - 4];
            if (path[n - 2] == "MIDI input" && path[n - 3] == "Devices" && !version.compare(0, 10, "FL Studio ") && b != std::string::npos && xml.substr(p, b - p) == "1") { const int v = std::atoi(version.c_str() + 10); if (v > newest) { newest = v; found.clear(); } if (v == newest) found.push_back(path[n - 1]); } }
    }
    return found;
}

// MIDI program change as Next and Previous: keyboards send the next higher or lower number from their up and down buttons, so a higher number
// than the last one is a step forward and a lower one a step back (127 to 0 and 0 to 127 wrap around). The number itself picks nothing.
struct ProgramSteps {
    int last = 0;
    int turn(int n) { const int was = last; last = n; if (n == was) return 0; if (was == 127 && n == 0) return 1; if (was == 0 && n == 127) return -1; return n > was ? 1 : -1; }
};

// Turns knob movements into values: a mapped knob sets its control at once, the way a knob in FL Studio does.
class KnobPickup {
public:
    void reset() {}
    // `now` and the result are 0..1. False: nothing to change.
    bool turn(int, float now, int, float value, float& out) { out = now; return now != value; }
};

} // namespace engine
