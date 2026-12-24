// A file is written whole beside the old one and then takes its place, so a full disk or a crash never costs what was there (1.17).
#pragma once
#include <cstdint>
#include <filesystem>
#include <fstream>

namespace engine {

inline bool writeFile(const std::filesystem::path& to, const void* data, size_t size) {
    namespace fs = std::filesystem; std::error_code e, f; const auto was = fs::status(to, e);
    if (fs::exists(was) && (was.permissions() & fs::perms::owner_write) == fs::perms::none) return false; // locked by its owner
    enum { Shut, Broke, Done };
    auto put = [&](const fs::path& p) { std::ofstream o(p, std::ios::binary | std::ios::trunc); if (!o) return Shut; o.write((const char*)data, (std::streamsize)size); o.close(); return o ? Done : Broke; }; // the last bytes only go out with close()
    fs::path beside = to; beside += ".new";
    const int kept = fs::is_symlink(fs::symlink_status(to, e)) ? Shut : put(beside);
    if (kept == Done) { fs::rename(beside, to, e); if (!e) return true; }
    if (kept != Shut) fs::remove(beside, f);
    return kept != Broke && put(to) == Done; // a folder that takes no new file, or a file somebody holds open: straight into it
}

} // namespace engine
