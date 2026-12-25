// Kits as files (.niilbongo) and as text for the clipboard. A file is exactly what a project saves.
#pragma once
#include <filesystem>
#include <fstream>
#include <memory>
#include "Kit.h"

namespace nb {
namespace fs = std::filesystem;

// 1.0.8: a kit with its four FX states after it. Versions before 1.0.8 read the kit and leave the rest.
inline std::vector<uint8_t> saveKitAll(const Kit& k) { auto o = saveKit(k); putRest(o, k); putKey(o, k); return o; } // 1.0.11: and the Touch knobs, 1.0.13: and the tuning knobs and AGGRO's levels
inline bool loadKitAll(Kit& out, const uint8_t* d, size_t size, int* newer = nullptr) { size_t used = 0; Kit k; if (!loadKit(k, d, size, &used, newer)) return false; getRest(k, d + used, size - used); if (size - used > kRestChunks) getKey(k, d + used + kRestChunks, size - used - kRestChunks); out = k; return true; }
// A whole file, or what was there before (1.0.15): it is written beside the old one and then takes its place. Until then a
// disk that was full emptied the kit that was being saved again, and the last bytes could be missing without a word
inline bool writeFile(const fs::path& path, const std::vector<uint8_t>& d) {
    auto put = [&](const fs::path& p) { std::ofstream f(p, std::ios::binary); if (!f) return false; f.write((const char*)d.data(), (std::streamsize)d.size()); f.close(); return !f.fail(); };
    std::error_code ec, no; fs::path fresh = path; fresh += ".new"; if (!put(fresh)) { fs::remove(fresh, no); return false; }
    fs::rename(fresh, path, ec); if (!ec) return true;
    fs::remove(fresh, no); return put(path); // another program holds the old file and lets nobody put a new one in its place
}
inline bool saveKitFile(const std::string& path, const Kit& k) {
    std::error_code ec; fs::create_directories(fs::u8path(path).parent_path(), ec); return writeFile(fs::u8path(path), saveKitAll(k));
}
inline std::string safeName(const char* s) { // a name that every system takes for a file: whole letters, none that has a meaning in a path, and none of the names Windows keeps for its devices
    std::string r; while (*s) { const int n = letterAt(s); if (n < 1 || (n == 1 && (std::strchr("\\/:*?\"<>|", *s) || *s < 32))) { r += '_'; ++s; } else { r.append(s, n); s += n; } }
    while (!r.empty() && (r.back() == ' ' || r.back() == '.')) r.pop_back(); if (r.empty()) return "Kit";
    const std::string stem = r.substr(0, r.find('.')); for (const char* d : {"con", "prn", "aux", "nul"}) if (same(stem.c_str(), d)) return "_" + r;
    if (stem.size() == 4 && stem[3] >= '1' && stem[3] <= '9' && (says(stem.c_str(), "com") || says(stem.c_str(), "lpt"))) return "_" + r;
    return r;
}
inline std::string textOf(const fs::path& p) { try { const std::string s = p.u8string(); return isText(s.c_str()) ? s : ""; } catch (const std::exception&) { return ""; } } // a file can have a name that is no text, and Windows' u8string() throws at one
inline std::vector<std::string> kitFiles(const std::string& folder) { // sorted by name
    std::vector<std::string> v; std::error_code ec;
    for (fs::directory_iterator it(fs::u8path(folder), ec), end; !ec && it != end; it.increment(ec)) if (it->path().extension() == ".niilbongo") if (const auto name = textOf(it->path()); !name.empty()) v.push_back(name);
    std::sort(v.begin(), v.end()); return v;
}

// "NIILBONGO:" and the kit in base64, runs of zero bytes packed first so the text stays short
inline std::string kitToText(const Kit& k) {
    const auto d = saveKitAll(k); std::vector<uint8_t> z;
    for (size_t i = 0; i < d.size();) { if (d[i] == 0) { size_t n = 0; while (i + n < d.size() && d[i + n] == 0 && n < 255) ++n; z.push_back(0); z.push_back((uint8_t)n); i += n; } else z.push_back(d[i++]); }
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s = "NIILBONGO:";
    for (size_t i = 0; i < z.size(); i += 3) { const uint32_t v = z[i] << 16 | (i + 1 < z.size() ? z[i + 1] << 8 : 0) | (i + 2 < z.size() ? z[i + 2] : 0); s += t[v >> 18]; s += t[v >> 12 & 63]; s += i + 1 < z.size() ? t[v >> 6 & 63] : '='; s += i + 2 < z.size() ? t[v & 63] : '='; }
    return s;
}
inline bool kitFromText(const std::string& text, Kit& out, int* newer = nullptr) {
    const size_t at = text.find("NIILBONGO:"); if (at == std::string::npos) return false;
    std::vector<uint8_t> z; uint32_t v = 0; int bits = 0;
    for (size_t i = at + 10; i < text.size(); ++i) { const char c = text[i]; int x; if (c >= 'A' && c <= 'Z') x = c - 'A'; else if (c >= 'a' && c <= 'z') x = c - 'a' + 26; else if (c >= '0' && c <= '9') x = c - '0' + 52; else if (c == '+') x = 62; else if (c == '/') x = 63; else if (c == '=' ) break; else continue;
        v = v << 6 | (uint32_t)x; bits += 6; if (bits >= 8) { bits -= 8; z.push_back((uint8_t)(v >> bits)); } }
    std::vector<uint8_t> d; for (size_t i = 0; i < z.size(); ++i) { if (z[i] == 0) { if (++i >= z.size()) return false; d.insert(d.end(), z[i], (uint8_t)0); } else d.push_back(z[i]); if (d.size() > (1u << 22)) return false; }
    return loadKitAll(out, d.data(), d.size(), newer);
}

// Interleaved stereo as a 24-bit WAV
inline std::vector<uint8_t> wavOf(const std::vector<float>& stereo, int rate) {
    const uint32_t frames = (uint32_t)stereo.size() / 2, bytes = frames * 6; std::vector<uint8_t> o; o.reserve(44 + bytes);
    auto put = [&](const void* p, size_t n) { auto* b = (const uint8_t*)p; o.insert(o.end(), b, b + n); }; auto u32 = [&](uint32_t v) { put(&v, 4); }; auto u16 = [&](uint16_t v) { put(&v, 2); };
    put("RIFF", 4); u32(36 + bytes); put("WAVEfmt ", 8); u32(16); u16(1); u16(2); u32((uint32_t)rate); u32((uint32_t)rate * 6); u16(6); u16(24); put("data", 4); u32(bytes);
    for (float x : stereo) { const int32_t v = (int32_t)std::lround(std::clamp(x, -1.f, 1.f) * 8388607); const uint8_t b[3] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16)}; put(b, 3); }
    return o;
}
inline bool writeWav(const std::string& path, const std::vector<float>& stereo, int rate) { return writeFile(fs::u8path(path), wavOf(stereo, rate)); }

// A whole file, or nothing if it is larger than any of ours: a film dropped on the window by mistake would fill the memory
inline std::vector<uint8_t> readFile(const std::string& path, uintmax_t most) {
    std::error_code ec; const fs::path p = fs::u8path(path); const uintmax_t size = fs::file_size(p, ec); if (ec || size > most) return {};
    std::vector<uint8_t> d((size_t)size); std::ifstream f(p, std::ios::binary); f.read((char*)d.data(), (std::streamsize)size); d.resize((size_t)f.gcount()); return d;
}
// 1.0.14: sounds for songs to use. FL Studio and others don't copy a sound into the song, they note where it lies. So a file that is there stays as it is: the same
// sound again is that file, and another one of its name gets a number ("House - Kick (2).wav").
struct SoundFile { std::string name; std::vector<uint8_t> data; };
inline std::string numbered(const std::string& name, int n) { return n > 1 ? name + " (" + std::to_string(n) + ")" : name; }
inline int fileHolds(const fs::path& p, const std::vector<uint8_t>& data) { std::error_code ec; return !fs::exists(fs::symlink_status(p, ec)) ? 0 : readFile(textOf(p), data.size()) == data ? 1 : -1; } // no such file, just this, something else
inline std::string keepSound(const fs::path& in, const std::string& name, const std::vector<uint8_t>& data) { // the file, or "" if it can't be written
    std::error_code ec; fs::create_directories(in, ec);
    for (int n = 1; n < 1000; ++n) { const fs::path p = in / fs::u8path(numbered(name, n) + ".wav"); const int is = fileHolds(p, data); if (is >= 0) return is || writeFile(p, data) ? textOf(p) : ""; }
    return "";
}
// The same for all the sounds of a kit, in a folder of their own: here the folder has the number ("House (2)"). The folder, or "" if none of them could be written; `missed`: how many could not.
inline std::string keepSounds(const fs::path& in, const std::string& name, const std::vector<SoundFile>& all, int* missed = nullptr) {
    if (missed) *missed = (int)all.size();
    for (int n = 1; n < 1000; ++n) {
        const fs::path dir = in / fs::u8path(numbered(name, n)); auto is = [&](const SoundFile& s) { return fileHolds(dir / fs::u8path(s.name), s.data); }; if (std::any_of(all.begin(), all.end(), [&](const SoundFile& s) { return is(s) < 0; })) continue;
        std::error_code ec; fs::create_directories(dir, ec); int good = 0; for (const auto& s : all) good += is(s) || writeFile(dir / fs::u8path(s.name), s.data); if (missed) *missed -= good; return good ? textOf(dir) : "";
    }
    return "";
}
inline bool loadKitFile(const std::string& path, Kit& out, int* newer = nullptr) { // newer: see loadKit
    const std::vector<uint8_t> d = readFile(path, 1u << 23);
    if (d.size() > 10 && !std::memcmp(d.data(), "NIILBONGO:", 10)) { return kitFromText(std::string(d.begin(), d.end()), out, newer); }
    return loadKitAll(out, d.data(), d.size(), newer);
}

// ---- the library (1.0.3, Eetu: file-based presets, easy to collect and share) --------------------------------
// A library folder holds files and one level of folders, its categories. Kits live in Documents/NiilBongo/Kits as
// .niilbongo, pad sounds in Documents/NiilBongo/Sounds as .niilpad.
struct LibraryFile { std::string path, name, category; };
inline std::vector<LibraryFile> libraryFiles(const std::string& folder, const char* extension) { // loose files first, then category by category
    std::vector<LibraryFile> v; std::error_code ec; std::vector<fs::path> dirs;
    auto scan = [&](const fs::path& dir, const std::string& category) {
        std::vector<LibraryFile> f; std::error_code e, no;
        for (fs::directory_iterator it(dir, e), end; !e && it != end; it.increment(e)) { if (it->path().extension() == extension) { if (const auto name = textOf(it->path()); !name.empty()) f.push_back({name, textOf(it->path().stem()), category}); } else if (category.empty() && it->is_directory(no) && !textOf(it->path()).empty()) dirs.push_back(it->path()); }
        std::sort(f.begin(), f.end(), [](const LibraryFile& a, const LibraryFile& b) { return a.name < b.name; }); v.insert(v.end(), f.begin(), f.end()); };
    scan(fs::u8path(folder), ""); std::sort(dirs.begin(), dirs.end()); const auto found = dirs;
    for (const fs::path& d : found) scan(d, textOf(d.filename()));
    return v;
}
inline std::vector<std::string> libraryCategories(const std::string& folder) {
    std::vector<std::string> v; std::error_code ec, no;
    for (fs::directory_iterator it(fs::u8path(folder), ec), end; !ec && it != end; it.increment(ec)) if (it->is_directory(no)) if (const auto name = textOf(it->path().filename()); !name.empty()) v.push_back(name);
    std::sort(v.begin(), v.end()); return v;
}
// "Category/Name" as typed: the part before the last slash is the category
inline void splitCategory(const std::string& typed, std::string& category, std::string& name) {
    const size_t at = typed.find_last_of("/\\"); category = at == std::string::npos ? "" : typed.substr(0, at); name = at == std::string::npos ? typed : typed.substr(at + 1);
    auto trim = [](std::string& t) { while (!t.empty() && t.back() == ' ') t.pop_back(); while (!t.empty() && t.front() == ' ') t.erase(t.begin()); }; trim(category); trim(name);
    for (char& c : category) if (c == '/' || c == '\\') c = ' ';
}

// A pad's sound as a file: a kit whose first pad is the sound, so it is saved and versioned exactly as kits are
inline Kit padAsKit(const Pad& p) { Kit k; k.pad[0] = p; k.pad[0].fx.note = (float)kFirstNote; setName(k.name, p.name[0] ? p.name : "Sound"); return k; }
inline bool savePadFile(const std::string& path, const Pad& p) { return saveKitFile(path, padAsKit(p)); }
inline bool loadPadFile(const std::string& path, Pad& out, int* newer = nullptr) { Kit k; if (!loadKitFile(path, k, newer) || k.pad[0].layers() == 0) return false; out = k.pad[0]; return true; }
inline std::string padToText(const Pad& p) { return "NIILPAD:" + kitToText(padAsKit(p)).substr(10); }
inline bool padFromText(const std::string& text, Pad& out, int* newer = nullptr) {
    const size_t at = text.find("NIILPAD:"); if (at == std::string::npos) return false;
    Kit k; if (!kitFromText("NIILBONGO:" + text.substr(at + 8), k, newer) || k.pad[0].layers() == 0) return false; out = k.pad[0]; return true;
}
// ---- a file of yours is never replaced by accident (1.0.15) ----
// Until 1.0.15 a kit or a sound that was saved, shared or dropped on the window took the place of any other that had its name, without a word: every kit has a pad called Kick.
// Does another kit, or another sound (as padAsKit makes it), have this path?
inline bool taken(const std::string& path, const Kit& k) { std::error_code ec; if (!fs::exists(fs::u8path(path), ec)) return false; const auto old = std::make_unique<Kit>(); return !loadKitFile(path, *old) || saveKitAll(*old) != saveKitAll(k); }
// The first of "House", "House (2)", "House (3)"... that is not taken, in at most `most` bytes; "" if there is none
template <class Taken> inline std::string freeName(const std::string& name, size_t most, Taken taken) {
    if (!taken(name)) return name;
    std::string base = name; const size_t at = base.rfind(" ("); // a number that stands there already is counted on
    if (at != std::string::npos && at > 0 && at + 3 < base.size() && base.size() - at < 6 && base.find_first_not_of("0123456789", at + 2) == base.size() - 1 && base.back() == ')') base.resize(at);
    for (int n = 2; n < 1000; ++n) {
        const std::string tail = " (" + std::to_string(n) + ")"; std::string s;
        for (const char* c = base.c_str(); *c;) { const int l = letterAt(c); if (!l) { ++c; continue; } if (s.size() + l + tail.size() > most) break; s.append(c, l); c += l; }
        while (!s.empty() && s.back() == ' ') s.pop_back(); s += tail; if (!taken(s)) return s;
    }
    return "";
}
// A sound goes onto a pad: the pad keeps its own note and output, which belong to the kit
inline void putSound(Pad& to, const Pad& sound) { const float note = to.fx.note, output = to.fx.output; to = sound; to.fx.note = note; to.fx.output = output; }

// A whole category in one file: "NBPACK1", the category's name, then each kit as its length and its bytes
inline bool savePackFile(const std::string& path, const std::string& category, const std::vector<std::string>& kitPaths) {
    std::vector<uint8_t> o = {'N', 'B', 'P', 'A', 'C', 'K', '1', '\n'}; auto u32 = [&](uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back((uint8_t)(v >> (8 * i))); };
    u32((uint32_t)category.size()); o.insert(o.end(), category.begin(), category.end()); uint32_t n = 0; const size_t count = o.size(); u32(0);
    for (const std::string& f : kitPaths) { Kit k; if (!loadKitFile(f, k)) continue; const auto d = saveKitAll(k); u32((uint32_t)d.size()); o.insert(o.end(), d.begin(), d.end()); ++n; }
    if (!n) return false; for (int i = 0; i < 4; ++i) o[count + i] = (uint8_t)(n >> (8 * i));
    std::error_code ec; fs::create_directories(fs::u8path(path).parent_path(), ec);
    return writeFile(fs::u8path(path), o);
}
inline bool loadPackFile(const std::string& path, std::string& category, std::vector<Kit>& kits, int* newer = nullptr) {
    const std::vector<uint8_t> d = readFile(path, 1u << 28); size_t at = 8;
    if (d.size() < 16 || std::memcmp(d.data(), "NBPACK1\n", 8)) return false;
    auto u32 = [&](uint32_t& v) { if (at + 4 > d.size()) return false; v = d[at] | d[at + 1] << 8 | d[at + 2] << 16 | (uint32_t)d[at + 3] << 24; at += 4; return true; };
    uint32_t len, n; if (!u32(len) || len > 200 || at + len > d.size()) return false; category.assign((const char*)d.data() + at, len); at += len; if (!u32(n) || n > 2000) return false;
    category = safeName(category.c_str());
    for (uint32_t i = 0; i < n; ++i) { if (!u32(len) || at + len > d.size()) return false; Kit k; if (loadKitAll(k, d.data() + at, len, newer)) kits.push_back(k); at += len; }
    return !kits.empty();
}

} // namespace nb
