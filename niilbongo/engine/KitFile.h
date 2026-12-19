// Kits as files (.niilbongo) and as text for the clipboard. A file is exactly what a project saves.
#pragma once
#include <filesystem>
#include <fstream>
#include <iterator>
#include "Kit.h"

namespace nb {
namespace fs = std::filesystem;

inline bool saveKitFile(const std::string& path, const Kit& k) {
    std::error_code ec; fs::create_directories(fs::u8path(path).parent_path(), ec);
    std::ofstream f(fs::u8path(path), std::ios::binary); if (!f) return false;
    const auto d = saveKit(k); f.write((const char*)d.data(), (std::streamsize)d.size()); return f.good();
}
inline std::string safeName(const char* s) { std::string r; for (; *s; ++s) r += std::strchr("\\/:*?\"<>|", *s) || (unsigned char)*s < 32 ? '_' : *s; while (!r.empty() && (r.back() == ' ' || r.back() == '.')) r.pop_back(); return r.empty() ? "Kit" : r; }
inline std::vector<std::string> kitFiles(const std::string& folder) { // sorted by name
    std::vector<std::string> v; std::error_code ec;
    for (fs::directory_iterator it(fs::u8path(folder), ec), end; !ec && it != end; it.increment(ec)) if (it->path().extension() == ".niilbongo") v.push_back(it->path().u8string());
    std::sort(v.begin(), v.end()); return v;
}

// "NIILBONGO:" and the kit in base64, runs of zero bytes packed first so the text stays short
inline std::string kitToText(const Kit& k) {
    const auto d = saveKit(k); std::vector<uint8_t> z;
    for (size_t i = 0; i < d.size();) { if (d[i] == 0) { size_t n = 0; while (i + n < d.size() && d[i + n] == 0 && n < 255) ++n; z.push_back(0); z.push_back((uint8_t)n); i += n; } else z.push_back(d[i++]); }
    static const char* t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string s = "NIILBONGO:";
    for (size_t i = 0; i < z.size(); i += 3) { const uint32_t v = z[i] << 16 | (i + 1 < z.size() ? z[i + 1] << 8 : 0) | (i + 2 < z.size() ? z[i + 2] : 0); s += t[v >> 18]; s += t[v >> 12 & 63]; s += i + 1 < z.size() ? t[v >> 6 & 63] : '='; s += i + 2 < z.size() ? t[v & 63] : '='; }
    return s;
}
inline bool kitFromText(const std::string& text, Kit& out) {
    const size_t at = text.find("NIILBONGO:"); if (at == std::string::npos) return false;
    std::vector<uint8_t> z; uint32_t v = 0; int bits = 0;
    for (size_t i = at + 10; i < text.size(); ++i) { const char c = text[i]; int x; if (c >= 'A' && c <= 'Z') x = c - 'A'; else if (c >= 'a' && c <= 'z') x = c - 'a' + 26; else if (c >= '0' && c <= '9') x = c - '0' + 52; else if (c == '+') x = 62; else if (c == '/') x = 63; else if (c == '=' ) break; else continue;
        v = v << 6 | (uint32_t)x; bits += 6; if (bits >= 8) { bits -= 8; z.push_back((uint8_t)(v >> bits)); } }
    std::vector<uint8_t> d; for (size_t i = 0; i < z.size(); ++i) { if (z[i] == 0) { if (++i >= z.size()) return false; d.insert(d.end(), z[i], (uint8_t)0); } else d.push_back(z[i]); if (d.size() > (1u << 22)) return false; }
    return loadKit(out, d.data(), d.size());
}

// Interleaved stereo as a 24-bit WAV
inline bool writeWav(const std::string& path, const std::vector<float>& stereo, int rate) {
    std::ofstream f(fs::u8path(path), std::ios::binary); if (!f) return false;
    const uint32_t frames = (uint32_t)stereo.size() / 2, bytes = frames * 6; std::vector<uint8_t> o; o.reserve(44 + bytes);
    auto put = [&](const void* p, size_t n) { auto* b = (const uint8_t*)p; o.insert(o.end(), b, b + n); }; auto u32 = [&](uint32_t v) { put(&v, 4); }; auto u16 = [&](uint16_t v) { put(&v, 2); };
    put("RIFF", 4); u32(36 + bytes); put("WAVEfmt ", 8); u32(16); u16(1); u16(2); u32((uint32_t)rate); u32((uint32_t)rate * 6); u16(6); u16(24); put("data", 4); u32(bytes);
    for (float x : stereo) { const int32_t v = (int32_t)std::lround(std::clamp(x, -1.f, 1.f) * 8388607); const uint8_t b[3] = {(uint8_t)v, (uint8_t)(v >> 8), (uint8_t)(v >> 16)}; put(b, 3); }
    f.write((const char*)o.data(), (std::streamsize)o.size()); return f.good();
}

inline bool loadKitFile(const std::string& path, Kit& out) {
    std::ifstream f(fs::u8path(path), std::ios::binary); if (!f) return false;
    std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    if (d.size() > 10 && !std::memcmp(d.data(), "NIILBONGO:", 10)) { return kitFromText(std::string(d.begin(), d.end()), out); }
    return loadKit(out, d.data(), d.size());
}

} // namespace nb
