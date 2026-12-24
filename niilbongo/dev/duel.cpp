// Two engines side by side: is every sample the same, and which one needs less of the processor? See duel.sh, which builds this file for each
// of them (DOOR: a library that makes a synth and plays it; PRINT: a program that prints a number for all the samples of every groove) and the judge.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(DOOR) || defined(PRINT)
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/KitSwitch.h"
using namespace nb;
#define OUT extern "C" __attribute__((visibility("default")))
OUT void* begin(int kit, int groove, float rate) { // a main groove of a kit, or nothing where the kit has no such groove. The FX state and AGGRO change from groove to groove, so that every part of the engine plays
    auto* d = new Drums; d->setSampleRate(rate); switchKit(*d, factoryKit(kit)); { std::lock_guard<std::mutex> l(d->edit); d->setGroove(kit * 16 + groove); } if (!d->groove.count) { delete d; return nullptr; }
    if (groove & 3) d->set(kFxParam, (groove % 4) / 3.f); if (groove % 3) d->set(kAggroParam, groove % 3 == 1 ? 1.f : .1f); d->setTempo(d->groove.bpm); d->follow = false; d->grooveOn = true; return d;
}
OUT void play(void* d, float** out, int n) { ((Drums*)d)->render(out, 1, n); }
OUT void end(void* d) { delete (Drums*)d; }
OUT int kits() { return kNumFactoryKits; }
#endif
#if defined(PRINT)
int main(int, char** v) { // the kit
    const engine::FlushDenormals quick; const int k = std::atoi(v[1]); if (k >= kits()) return 0; float L[512], R[512]; float* o[2] = {L, R};
    for (int g = 0; g < 16; ++g) { void* d = begin(k, g, 48000); if (!d) continue; uint64_t h = 1469598103934665603ull;
        for (int b = 0; b < 32; ++b) { play(d, o, 512); for (auto* x : o) for (int i = 0; i < 512; ++i) { uint32_t u = 0; if (x[i] != 0) std::memcpy(&u, x + i, 4); h = (h ^ u) * 1099511628211ull; } } // (0 and -0 are the same silence)
        std::printf("%2d %2d %016llx\n", k, g, (unsigned long long)h); end(d); }
}
#elif !defined(DOOR)
#include <algorithm>
#include <ctime>
#include <dlfcn.h>
#include <vector>
#include <xmmintrin.h>
struct Engine { void* (*begin)(int, int, float); void (*play)(void*, float**, int); void (*end)(void*); int (*kits)();
    explicit Engine(const char* file) { void* h = dlopen(file, RTLD_NOW | RTLD_LOCAL); if (!h) { std::puts(dlerror()); std::exit(1); } find(h, "begin", begin); find(h, "play", play); find(h, "end", end); find(h, "kits", kits); }
    template <class F> static void find(void* h, const char* name, F& f) { f = (F)dlsym(h, name); } };
static double now() { timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(int, char** v) { // the two libraries, the kit, seconds of each groove, sample rate, block. Prints: kit, grooves, how many differ, seconds each engine took, seconds of sound
    _mm_setcsr(_mm_getcsr() | 0x8040); const Engine e[2] = {Engine(v[1]), Engine(v[2])}; const int k = std::atoi(v[3]), n = std::atoi(v[6]); const float sec = (float)std::atof(v[4]), rate = (float)std::atof(v[5]);
    std::vector<float> b[4]; for (auto& x : b) x.resize(n); double took[2] = {}; int grooves = 0, differ = 0; if (k >= e[0].kits() || k >= e[1].kits()) return 0;
    for (int g = 0; g < 16; ++g) { void* d[2] = {e[0].begin(k, g, rate), e[1].begin(k, g, rate)}; if (!d[0] || !d[1]) continue; ++grooves; bool same = true; const int first = (int)(.4f * rate / n), blocks = first + (int)(sec * rate / n);
        for (int i = 0; i < blocks; ++i) { for (int q = 0; q < 2; ++q) { const int w = (q + i) & 1; float* o[2] = {b[w * 2].data(), b[w * 2 + 1].data()}; const double t = now(); e[w].play(d[w], o, n); if (i >= first) took[w] += now() - t; } // block by block in turn: whatever slows the computer down slows both
            for (int s = 0; s < 2; ++s) for (int j = 0; j < n; ++j) same &= !std::memcmp(&b[s][j], &b[2 + s][j], 4) || (b[s][j] == 0 && b[2 + s][j] == 0); }
        differ += !same; e[0].end(d[0]); e[1].end(d[1]); }
    std::printf("%2d %d %d %.6f %.6f %.2f\n", k, grooves, differ, took[0], took[1], grooves * sec);
}
#endif
