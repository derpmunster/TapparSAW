// Reads WAV or MP3 into mono samples for Morph.
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_FLOAT_OUTPUT
#include "../third_party/minimp3/minimp3.h"
#include <memory>
#include "Imprint.h"

namespace engine {
static bool readMp3(const uint8_t* d, size_t size, std::vector<float>& mono, double& rate) {
    if (size > 10 && !std::memcmp(d, "ID3", 3)) { // step over tags and cover art
        const size_t tag = 10 + ((size_t)(d[6] & 127) << 21 | (size_t)(d[7] & 127) << 14 | (size_t)(d[8] & 127) << 7 | (d[9] & 127)); if (tag < size) { d += tag; size -= tag; }
    }
    auto dec = std::make_unique<mp3dec_t>(); mp3dec_init(dec.get()); auto pcm = std::make_unique<float[]>(MINIMP3_MAX_SAMPLES_PER_FRAME);
    mono.clear(); rate = 0; size_t frames = 0, skipped = 0;
    for (size_t at = 0; at < size;) {
        mp3dec_frame_info_t i{}; const int n = mp3dec_decode_frame(dec.get(), d + at, (int)std::min<size_t>(size - at, 1 << 20), pcm.get(), &i);
        if (i.frame_bytes <= 0) break;
        at += i.frame_bytes; skipped += i.frame_offset;
        if (n <= 0) continue;
        if (!rate) rate = i.hz; else if (i.hz != rate) continue;
        ++frames; for (int k = 0; k < n; ++k) { float s = 0; for (int c = 0; c < i.channels; ++c) s += pcm[k * i.channels + c]; mono.push_back(s / i.channels); }
        if (mono.size() > rate * kMaxSourceSeconds) break;
    }
    return frames >= 4 && skipped < size / 2; // a few lucky frames in some other kind of file do not count
}
bool readAudio(const uint8_t* d, size_t size, std::vector<float>& mono, double& rate) {
    if (!readWav(d, size, mono, rate) && !readMp3(d, size, mono, rate)) return false;
    for (float& x : mono) x = std::isfinite(x) ? std::clamp(x, -8.f, 8.f) : 0; // a float file may hold anything; Morph must only ever see numbers
    return true;
}
} // namespace engine
