// Preset files and preset text. A .tapparsaw file holds one sound or a whole category of them; the text is one sound,
// short enough to paste into a chat. Nothing here touches the disk: the window reads and writes the bytes.
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include "Instrument.h"

namespace engine {

struct PresetMeta { std::string category, author, note, tags; }; // tags since 1.5: see Browse.h

// One sound: the state exactly as a project saves it, then the meta, its length and a mark. Version 1.4 and older read
// the state and never look further, so they open these files too.
constexpr uint32_t kMetaMark = 0x544D5354; // "TSMT"
// A category: a mark, the meta, then each sound as a one-sound file.
constexpr uint32_t kPackMark = 0x4B505354; // "TSPK"
constexpr size_t kMostPresets = 2000, kMostFile = 64u << 20;

namespace pf {
inline void put32(std::vector<uint8_t>& o, uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back(uint8_t(v >> (8 * i))); }
inline uint32_t get32(const uint8_t* d) { return d[0] | d[1] << 8 | d[2] << 16 | (uint32_t)d[3] << 24; }
inline void putText(std::vector<uint8_t>& o, const std::string& s) { const size_t n = std::min<size_t>(s.size(), 4000); o.push_back(uint8_t(n)); o.push_back(uint8_t(n >> 8)); o.insert(o.end(), s.begin(), s.begin() + n); }
inline bool getText(const uint8_t* d, size_t size, size_t& at, std::string& s) {
    if (size - at < 2) return false; const size_t n = d[at] | d[at + 1] << 8; at += 2; if (size - at < n) return false;
    s.assign((const char*)d + at, n); at += n; return true;
}
inline uint32_t crc32(const uint8_t* d, size_t n) { uint32_t c = 0xFFFFFFFFu; for (size_t i = 0; i < n; ++i) { c ^= d[i]; for (int k = 0; k < 8; ++k) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1))); } return ~c; }
} // namespace pf

// A name that works as a file or folder name on Windows and macOS: whole letters, no path characters, no dots or spaces at the ends, and none of the names Windows keeps for its devices,
// whatever follows their first dot.
inline std::string cleanName(std::string s, size_t most = 40) {
    s = wholeText(s.c_str(), s.size());
    for (char& c : s) if (std::strchr("\\/:*?\"<>|", c) || (unsigned char)c < 32) c = ' ';
    while (!s.empty() && (s.back() == ' ' || s.back() == '.')) s.pop_back();
    size_t a = 0; while (a < s.size() && (s[a] == ' ' || s[a] == '.')) ++a; s.erase(0, a);
    const size_t dot = std::min(s.find('.'), s.size()); std::string first = s.substr(0, dot); while (!first.empty() && first.back() == ' ') first.pop_back(); for (char& c : first) if (c >= 'a' && c <= 'z') c -= 32;
    for (const char* d : {"CON", "PRN", "AUX", "NUL", "COM", "LPT"}) if (first.compare(0, 3, d) == 0) {
        const std::string n = first.substr(3); const bool port = d[0] == 'L' || d[2] == 'M'; // these two have numbers, also small raised ones
        if (port ? (n.size() == 1 && n[0] >= '0' && n[0] <= '9') || n == "\xC2\xB9" || n == "\xC2\xB2" || n == "\xC2\xB3" : n.empty()) { s.insert(dot, "_"); break; } }
    if (s.size() > most) { size_t k = most; while (k && ((unsigned char)s[k] & 0xC0) == 0x80) --k; s.resize(k); while (!s.empty() && (s.back() == ' ' || s.back() == '.')) s.pop_back(); }
    return s;
}

inline std::vector<uint8_t> presetFile(const std::vector<uint8_t>& state, const PresetMeta& m) {
    std::vector<uint8_t> o = state; const size_t from = o.size();
    pf::putText(o, m.category); pf::putText(o, m.author); pf::putText(o, m.note); pf::putText(o, m.tags);
    pf::put32(o, (uint32_t)(o.size() - from)); pf::put32(o, kMetaMark); return o;
}
// How much of a one-sound file is the state, and its meta. Files from 1.4 and older have no meta: all of it is state.
inline size_t splitPreset(const uint8_t* d, size_t size, PresetMeta& m) {
    m = PresetMeta();
    if (size < 8 || pf::get32(d + size - 4) != kMetaMark) return size;
    const size_t n = pf::get32(d + size - 8); if (n > size - 8) return size;
    const size_t from = size - 8 - n; size_t at = from; PresetMeta k;
    if (!pf::getText(d, size - 8, at, k.category) || !pf::getText(d, size - 8, at, k.author) || !pf::getText(d, size - 8, at, k.note)) return size;
    if (at < size - 8 && !pf::getText(d, size - 8, at, k.tags)) k.tags.clear(); // files written before tags end here
    m = k; return from;
}
inline bool isPack(const uint8_t* d, size_t size) { return size >= 8 && pf::get32(d) == kPackMark; }

struct PackEntry { std::vector<uint8_t> file; }; // a one-sound file, meta and all
inline std::vector<uint8_t> packFile(const std::vector<PackEntry>& sounds, const PresetMeta& m) {
    std::vector<uint8_t> o; pf::put32(o, kPackMark); pf::put32(o, 1);
    pf::putText(o, m.category); pf::putText(o, m.author); pf::putText(o, m.note); pf::put32(o, (uint32_t)sounds.size());
    for (const auto& s : sounds) { pf::put32(o, (uint32_t)s.file.size()); o.insert(o.end(), s.file.begin(), s.file.end()); }
    return o;
}
inline bool readPack(const uint8_t* d, size_t size, std::vector<PackEntry>& sounds, PresetMeta& m) {
    if (!isPack(d, size)) return false; size_t at = 8; PresetMeta k;
    if (!pf::getText(d, size, at, k.category) || !pf::getText(d, size, at, k.author) || !pf::getText(d, size, at, k.note) || size - at < 4) return false;
    const size_t n = pf::get32(d + at); at += 4; if (n > kMostPresets) return false;
    std::vector<PackEntry> v;
    for (size_t i = 0; i < n; ++i) {
        if (size - at < 4) return false; const size_t len = pf::get32(d + at); at += 4; if (size - at < len || len < 16) return false;
        v.push_back({std::vector<uint8_t>(d + at, d + at + len)}); at += len;
    }
    sounds = std::move(v); m = k; return true;
}

// ---- preset text: "TapparSAW:" and the sound in base64. Only what differs from a new sound goes in, and Morph
// instruments go in by number, so it stays a few hundred characters.
constexpr const char* kTextMark = "TapparSAW:";
namespace pf {
inline constexpr char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
inline std::string base64(const std::vector<uint8_t>& d) {
    std::string s; uint32_t acc = 0; int bits = 0;
    for (uint8_t b : d) { acc = acc << 8 | b; bits += 8; while (bits >= 6) { bits -= 6; s += kB64[acc >> bits & 63]; } }
    if (bits) s += kB64[acc << (6 - bits) & 63];
    return s;
}
inline bool unbase64(const std::string& s, std::vector<uint8_t>& d) {
    d.clear(); uint32_t acc = 0; int bits = 0;
    for (char c : s) { const char* at = std::strchr(kB64, c); if (!c || !at) return false; acc = acc << 6 | (uint32_t)(at - kB64); bits += 6; if (bits >= 8) { bits -= 8; d.push_back(uint8_t(acc >> bits)); } }
    return true;
}
} // namespace pf

namespace pf {
inline void putVar(std::vector<uint8_t>& o, int v) { uint32_t u = ((uint32_t)v << 1) ^ (uint32_t)(v >> 31); while (u >= 128) { o.push_back(uint8_t(u | 128)); u >>= 7; } o.push_back(uint8_t(u)); }
inline bool getVar(const uint8_t* d, size_t end, size_t& at, int& v) { uint32_t u = 0; for (int s = 0; s < 35; s += 7) { if (at >= end) return false; const uint8_t b = d[at++]; u |= (uint32_t)(b & 127) << s; if (!(b & 128)) { v = (int)(u >> 1) ^ -(int)(u & 1); return true; } } return false; }
inline std::array<int16_t, kPoints> quantize(const Wave& w) { std::array<int16_t, kPoints> q; for (int i = 0; i < kPoints; ++i) q[i] = (int16_t)std::lround(std::clamp(w[i], -1.f, 1.f) * 32767); return q; }
constexpr int kPresetWaves = 16; // presetWave(1) to (16)
} // namespace pf

// Empty when the sound cannot go as text: a Morph instrument made from the user's own recording is too big for it.
inline std::string presetText(const Instrument& ins) {
    const Imprint im = ins.synth.imprint.get(); int morph = 0; // 0: none, 1 + n: built-in n
    if (im.frames) {
        for (int i = 0; i < kNumBuiltIns && !morph; ++i) if (!std::strcmp(im.name, kBuiltIns[i].name) && im.body.get() == builtInBody(i).get()) { const Imprint b = builtInImprint(i); if (b.frames == im.frames && b.level == im.level) morph = 1 + i; }
        if (!morph) return "";
    }
    std::vector<uint8_t> o; o.push_back(1); o.push_back(uint8_t(NumParams)); o.push_back(uint8_t(NumParams >> 8));
    const std::string name = ins.name; const size_t nl = std::min<size_t>(name.size(), 31); o.push_back(uint8_t(nl)); o.insert(o.end(), name.begin(), name.begin() + nl);
    std::vector<uint8_t> mask((NumParams + 7) / 8); for (int i = 0; i < NumParams; ++i) if (ins.synth.get(i) != defaultNorm(i)) mask[i / 8] |= uint8_t(1 << (i % 8));
    o.insert(o.end(), mask.begin(), mask.end());
    for (int i = 0; i < NumParams; ++i) if (mask[i / 8] >> (i % 8) & 1) { // a choice by its number, which never changes meaning; anything else exactly
        const float v = ins.synth.get(i);
        if (kParams[i].kind == Kind::Choice) o.push_back(uint8_t(std::clamp(toReal(i, v), 0.f, kParams[i].hi))); else { uint32_t u; std::memcpy(&u, &v, 4); pf::put32(o, u); }
    }
    bool varied = false; for (int i = 1; i < kSeqSteps; ++i) varied |= ins.synth.step(i).pack() != ins.synth.step(0).pack();
    o.push_back(uint8_t((varied ? 1 : 0) | (ins.synth.leaning ? 2 : 0)));
    for (int i = 0; i < (varied ? kSeqSteps : 1); ++i) pf::put32(o, ins.synth.step(i).pack());
    for (int w = 0; w < 3; ++w) { // drawn waves: not drawn, one of the presets' own by number, or drawn by hand, as how much each step bends
        if (!ins.synth.waves[w].edited) { o.push_back(0); continue; }
        const auto q = pf::quantize(ins.synth.waves[w].get()); int known = 0; for (int k = 1; k <= pf::kPresetWaves && !known; ++k) if (pf::quantize(presetWave(k)) == q) known = k;
        if (known) { o.push_back(uint8_t(known)); continue; }
        o.push_back(255); for (int i = 0; i < kPoints; ++i) pf::putVar(o, q[i] - (i ? 2 * q[i - 1] - (i > 1 ? q[i - 2] : q[i - 1]) : 0));
    }
    const FxOrder fx = ins.synth.fxOrder(); o.push_back(uint8_t(kNumFx)); o.insert(o.end(), fx.begin(), fx.end());
    o.push_back(uint8_t(morph));
    const ChopSettings c = ins.synth.chops(); const bool lent = c.on && c.lent && chopIsLick(c.chop); const float home = ins.synth.home; const bool moved = home >= 0 && std::lround(home * 65535) != std::lround(ins.synth.get(Cutoff) * 65535);
    if (lent || moved) { const int lick = lent ? c.chop - kNumPhrases + 1 : 0; o.push_back(uint8_t(lick)); o.push_back(uint8_t(lick >> 8)); } // the lick it opened with (1.16), at the end, where older versions don't look
    if (moved) { const int at = (int)std::lround(home * 65535); o.push_back(uint8_t(at)); o.push_back(uint8_t(at >> 8)); } // and where Cutoff stood, if it is elsewhere now: Morph's body is as closed as it was
    pf::put32(o, pf::crc32(o.data(), o.size()));
    return kTextMark + pf::base64(o);
}
namespace pf {
inline bool decodeText(const std::string& code, std::vector<uint8_t>& state) {
    std::vector<uint8_t> d; if (!unbase64(code, d) || d.size() < 16 || d[0] != 1) return false;
    const size_t body = d.size() - 4; if (crc32(d.data(), body) != get32(d.data() + body)) return false;
    size_t at = 3; auto need = [&](size_t n) { return body - at >= n; };
    auto ins = std::make_unique<Instrument>(); const int count = d[1] | d[2] << 8;
    if (!need(1)) return false; const size_t nl = d[at++]; if (nl > 31 || !need(nl)) return false; std::snprintf(ins->name, sizeof ins->name, "%.*s", (int)nl, (const char*)d.data() + at); at += nl;
    const size_t bytes = ((size_t)count + 7) / 8; if (!need(bytes)) return false; const size_t mask = at; at += bytes;
    for (int i = 0; i < count; ++i) if (d[mask + i / 8] >> (i % 8) & 1) {
        if (i >= NumParams) return false; // made by a newer version
        if (kParams[i].kind == Kind::Choice) { if (!need(1) || d[at] > lastOf(i)) return false; ins->synth.set(i, toNorm(i, d[at++])); continue; } // the same: a filter or a tempo that this version doesn't know
        if (!need(4)) return false; const uint32_t u = get32(d.data() + at); at += 4; float v; std::memcpy(&v, &u, 4);
        if (std::isfinite(v)) ins->synth.set(i, upgrade(count, i, std::clamp(v, 0.f, 1.f)));
    }
    if (!need(1)) return false; const uint8_t flags = d[at++]; const int steps = flags & 1 ? kSeqSteps : 1; if (!need(4 * (size_t)steps)) return false;
    for (int i = 0; i < kSeqSteps; ++i) ins->synth.setStep(i, Step::unpack(get32(d.data() + at + 4 * (size_t)std::min(i, steps - 1)))); at += 4 * (size_t)steps;
    for (int w = 0; w < 3; ++w) {
        if (!need(1)) return false; const int how = d[at++]; if (!how) continue;
        Wave wave; if (how <= kPresetWaves) wave = presetWave(how);
        else if (how == 255) { int q[kPoints]; for (int i = 0; i < kPoints; ++i) { int e; if (!getVar(d.data(), body, at, e)) return false; q[i] = e + (i ? 2 * q[i - 1] - (i > 1 ? q[i - 2] : q[i - 1]) : 0); if (q[i] < -32768 || q[i] > 32767) return false; wave[i] = q[i] / 32767.f; } }
        else return false;
        ins->synth.waves[w].set(wave);
    }
    if (!need(1)) return false; const size_t nf = d[at++]; if (!need(nf + 1)) return false;
    { uint8_t some[16]; const size_t k = std::min<size_t>(nf, 16); std::memcpy(some, d.data() + at, k); ins->synth.setFxOrder(fillOrder(some, (int)k)); at += nf; }
    const int morph = d[at++]; if (morph > kNumBuiltIns) return false;
    ins->synth.imprint.set(morph ? builtInImprint(morph - 1) : Imprint());
    if (need(2)) { if (const int lick = d[at] | d[at + 1] << 8; lick > 0 && kNumPhrases + lick <= kNumChops) ins->lend(kNumPhrases + lick - 1, ChopSettings()); at += 2; }
    ins->synth.home = need(2) ? (d[at] | d[at + 1] << 8) / 65535.f : ins->synth.get(Cutoff);
    ins->synth.leaning = flags & 2; ins->synth.taps = true; ins->velocities = true;
    state = ins->save(); return true;
}
} // namespace pf
// Finds preset text in what was pasted: line breaks, quote marks and words around it are fine.
inline bool fromPresetText(const std::string& pasted, std::vector<uint8_t>& state) {
    const size_t start = pasted.find(kTextMark); if (start == std::string::npos) return false;
    std::vector<std::string> parts(1);
    for (size_t i = start + std::strlen(kTextMark); i < pasted.size(); ++i) {
        const char c = pasted[i];
        if (c && std::strchr(pf::kB64, c)) parts.back() += c;
        else if (std::strchr(" \t\r\n`>\"'", c)) { if (!parts.back().empty()) parts.emplace_back(); }
        else break;
    }
    for (size_t k = parts.size(); k > 0; --k) { std::string code; for (size_t j = 0; j < k; ++j) code += parts[j]; if (!code.empty() && pf::decodeText(code, state)) return true; } // the words after it fail the check
    return false;
}

} // namespace engine
