// A short note on what a sound is and does, in plain words, for the Presets page (1.17). It is read off the settings, so every built-in preset
// has one, and so do your own sounds and one that has just been changed: nobody has to write it, and it is never out of date.
#pragma once
#include <cmath>
#include <string>
#include <vector>
#include "Models.h"
#include "Params.h"

namespace engine {
namespace note {
struct Osc { int wave, oct, level, voices, detune, mix, stack; };
inline constexpr Osc kThree[3] = {{O1Wave, O1Oct, O1Level, O1Voices, O1Detune, O1Mix, O1Stack}, {O2Wave, O2Oct, O2Level, O2Voices, O2Detune, O2Mix, O2Stack}, {O3Wave, O3Oct, O3Level, O3Voices, O3Detune, O3Mix, O3Stack}};
inline std::string joined(const std::vector<std::string>& v, const char* last = " and ") { std::string s; for (size_t i = 0; i < v.size(); ++i) s += (!i ? "" : i + 1 == v.size() ? last : ", ") + v[i]; return s; }
inline std::string number(int n) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return n >= 0 && n <= 12 ? w[n] : std::to_string(n); }
inline std::string article(const std::string& s) { return (s.find_first_of("AEIOUaeiou") == 0 && s.compare(0, 3, "Uku") ? "an " : "a ") + s; }
inline std::string sentence(std::string s) { if (s.empty()) return s; if (s[0] >= 'a' && s[0] <= 'z') s[0] = (char)(s[0] - 'a' + 'A'); return s + ". "; }
// how long one turn of a synced wave is, in words
inline std::string span(int sync) { const double b = kSyncBeats[sync]; if (b >= 8) return number((int)(b / 4)) + " bars"; return b == 4 ? "a bar" : b == 2 ? "half a bar" : b == 1 ? "a beat" : "less than a beat"; }
}
template <class Get> std::string soundNote(Get&& at) { // at(p): the setting as the window shows it
    using namespace note; std::vector<std::string> parts; const int m = (int)std::lround(at(InsModel)); bool chord = false;
    // what sounds
    for (int o = 0; o < 3; ++o) {
        const Osc& q = kThree[o]; const float level = at(q.level); if (level < (o ? .12f : .05f)) continue;
        if (!o && m) { const std::string n = kInstruments[m]; parts.push_back((n == "Strings" || n == "Pizzicato" ? "modeled " : "a modeled ") + n); continue; }
        static const char* const first[] = {"saw", "square", "triangle", "drawn wave", "punchy saw", "moving wavetable"}; static const char* const other[] = {"saw", "pulse", "triangle", "sine", "drawn wave", "punchy saw", "moving wavetable"};
        const std::string w = o ? other[(int)at(q.wave)] : first[(int)at(q.wave)]; const int n = (int)std::lround(at(q.voices)); const bool many = n > 1 && at(q.mix) > .05f; chord |= many && at(q.stack) > .5f;
        std::string s = many ? number(n) + (at(q.detune) > .03f ? " detuned " : " ") + w + "s" : article(w); const int oct = (int)std::lround(at(q.oct)) - 2;
        if (oct) s += std::abs(oct) > 1 ? oct < 0 ? " two octaves down" : " two octaves up" : oct < 0 ? " an octave down" : " an octave up";
        if (o == 1) { static const char* const cross[] = {"", " in sync", " ringing with Osc 1's pitch", " bent by Osc 1's pitch"}; s += cross[(int)at(CrossMode)]; } // 1.23
        parts.push_back(s);
    }
    static const char* const attacks[] = {"a breath of air at its start", "a blown bottle at its start", "a plucked string at its start", "a small bell at its start", "a wooden bar at its start", "a glass at its start"}; // 1.24
    if (at(SubLevel) > .15f) parts.push_back("a sub"); if (at(NoiseLevel) > .12f) parts.push_back(at(NoiseKind) > 2.5f ? attacks[(int)at(NoiseKind) - 3] : at(NoiseKind) > .5f ? at(NoiseHit) > .5f ? "a burst of chip noise" : "chip noise" : at(NoiseHit) > .5f ? "a burst of noise" : "some noise"); if (at(MMode) > .5f && at(MAmount) > .1f) parts.push_back("a Morph texture");
    std::string out = sentence(joined(parts));
    // what moves
    std::vector<std::string> moves; const int type = (int)std::lround(at(FType)); const bool vowel = type >= 15 && type <= 18; const std::string filter = vowel ? "the vowel" : type == 3 || type == 7 ? "the high-pass filter" : type == 2 || type == 9 ? "the band-pass filter" : type == 10 ? "the notch" : type == 19 ? "the acid filter" : "the filter";
    int sync = -1; float rate = 0; bool wave = false, rise = false; const int pick = (int)std::lround(at(FLfo)); const int kinds[3] = {LWave, L2Wave, L3Wave}, syncs[3] = {LSync, L2Sync, L3Sync}, rates[3] = {LRate, L2Rate, L3Rate};
    auto turn = [&](int l) { if (wave) return; wave = true; sync = (int)std::lround(at(syncs[l])); rate = at(rates[l]); rise = (int)std::lround(at(kinds[l])) == kRise; };
    if (at(LFilter) > .05f) turn(pick);
    bool pumps = false; for (int l = 1; l < 3; ++l) { const int to[2] = {l == 1 ? L2To : L3To, l == 1 ? L2To2 : L3To2}, much[2] = {l == 1 ? L2Amt : L3Amt, l == 1 ? L2Amt2 : L3Amt2};
        for (int k = 0; k < 2; ++k) { const int t = (int)std::lround(at(to[k])); const float a = at(much[k]); if ((t == TCutoff || t == THiPass) && std::fabs(a) > .05f) turn(l); const int y = (int)std::lround(at(syncs[l])); if ((t == TOutput || t == TVolume) && std::fabs(a) > .3f && y && kSyncBeats[y] == 1) pumps = true; } }
    if (wave) moves.push_back(filter + (rise ? " opens over " + (sync ? span(sync) : std::string("a held note")) : sync ? kSyncBeats[sync] >= 4 ? " sinks and rises over " + span(sync) : std::string(" moves with the beat") : rate < .4f ? " drifts slowly" : rate < 2.5f ? " sways" : " wobbles"));
    else if (at(FEnv) > .12f && at(FAtt) > 250) moves.push_back(filter + " opens slowly with each note"); else if (at(FEnv) > .25f && at(FDec) < 900 && at(FSus) < .6f) moves.push_back(filter + " snaps shut after each note"); else if (at(FEnv) < -.12f) moves.push_back(filter + " opens as a note goes on");
    else if (vowel || type == 3 || type == 7 || type == 2 || type == 9 || type == 10 || type == 19) moves.push_back("through " + filter);
    if (pumps) moves.push_back("it pumps on the beat"); if (!m && at(AAtt) > 250) moves.push_back("notes swell in"); else if (!m && at(ASus) < .12f && at(ADec) < 900) moves.push_back("notes are short"); if (at(ARel) > 1800) moves.push_back("a long tail");
    out += sentence(joined(moves));
    // how it is played
    std::vector<std::string> plays; if (at(SeqOn) > .5f) plays.push_back(at(SeqMode) > .5f ? "arpeggiates the held keys" : "plays a pattern of its own"); if (chord) plays.push_back("one key plays a chord or an interval");
    if (at(VMode) > .5f) plays.push_back(at(Glide) > 30 ? "one note at a time, gliding" : "one note at a time"); out += sentence(joined(plays, "; "));
    // the room and the dirt
    std::vector<std::string> room; if (at(DistMix) > .12f) room.push_back((at(DistMix) * at(DistDrive) > .25f ? "plenty of " : "some ") + std::string(kDist[(int)std::lround(at(DistType))]) + " distortion");
    const float hall = at(RvMix), echo = at(DlMix); if (hall >= .28f) room.push_back(at(RvDecay) > 4 ? "a long, big hall" : "a big hall"); else if (hall >= .07f) room.push_back("a light hall"); if (echo >= .2f) room.push_back("clear echoes"); else if (echo >= .05f) room.push_back("a light echo"); if (hall < .07f && echo < .05f) room.push_back("no reverb or echo");
    out += sentence(joined(room)); while (!out.empty() && out.back() == ' ') out.pop_back(); return out;
}
} // namespace engine
