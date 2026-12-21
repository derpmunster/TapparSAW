// The groove reel's segments (1.0.10, kept as a tool in 1.0.11: dev/reel.sh builds and runs it, groovereel.py mixes them; the list is reel.txt).
// usage: groovereel out_prefix seg...  seg = k:num:state:bars:flags[:k2:num2:state2]; flags 1 crash first, 2 no Flair, 4 one more beat to land on,
// 8 FX state Dry, Room, Mix, Big one a bar, 16 AGGRO 0 to 100 over 4 bars, 32 soft to hard (velocities x .25 to 1), 64 the TOUCH page's Ghost notes 0 to 100 %
// Each segment is written as <prefix><i>.raw (stereo int16 48 kHz): its bars, then 2 s of tail; tempo = first groove's.
// The main groove has Flair set to a half-bar fill at the end of every 4 bars (nothing else); a second kit plays along as written.
#include <cstdio>
#include <cmath>
#include <memory>
#include <string>
#include <vector>
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
static std::unique_ptr<Drums> make(int k, int num, int st, double bpm, bool flair, uint32_t seed) {
    auto d = std::make_unique<Drums>(); d->setSampleRate(48000);
    { std::lock_guard<std::mutex> g(d->edit); Kit kit = factoryKit(k); kit.applyFx(st, false); d->kit = kit;
      if (flair) { d->flair.on = 1; d->flair.seed = seed; d->flair.part[FFill] = {4, 8, 2, .5f}; d->flair.part[FVary] = {0, 16, 0, 0}; d->flair.part[FHits] = {0, 16, 0, 0}; d->flair.part[FPause] = {0, 4, 2, 0}; }
      d->setGroove(num); }
    d->setTempo(bpm > 0 ? bpm : d->groove.bpm); d->grooveOn = true; return d;
}
int main(int argc, char** argv) {
    for (int a = 2; a < argc; ++a) {
        int k, num, st, bars, crash, k2 = -1, num2 = -1, st2 = 0;
        const int got = sscanf(argv[a], "%d:%d:%d:%d:%d:%d:%d:%d", &k, &num, &st, &bars, &crash, &k2, &num2, &st2);
        auto d = make(k, num, st, 0, !(crash & 2), 7 + a); const double bpm = d->groove.bpm;
        std::unique_ptr<Drums> e; if (got == 8) e = make(k2, num2, st2, bpm, false, 1);
        const int total = (int)std::lround(48000 * 60.0 / bpm * (4 * bars + (crash & 4 ? 1 : 0))), tail = 48000 * 2; /* crash: 1 a crash, 2 no Flair, 4 one more beat (the landing on the one) */
        char path[256]; snprintf(path, sizeof path, "%s%02d.raw", argv[1], a - 2); FILE* f = fopen(path, "wb");
        float L[480], R[480], L2[480], R2[480]; float* o[2] = {L, R}; float* o2[2] = {L2, R2};
        if (crash & 1) d->trigger(13, .75f);
        std::vector<float> vel0; for (int i = 0; i < d->groove.count; ++i) vel0.push_back(d->groove.hit[i].vel); /* 32: the groove builds from a quarter of its velocities to full */
        for (int at = 0; at < total + tail; at += 480) {
            if (at >= total) { d->grooveOn = false; if (e) e->grooveOn = false; }
            if (crash & 32) { const float f = .25f + .75f * (float)std::min(1.0, at / (double)total); std::lock_guard<std::mutex> g(d->edit); for (int i = 0; i < d->groove.count && i < (int)vel0.size(); ++i) d->groove.hit[i].vel = vel0[i] * f; }
            if (crash & 64) d->kit.touch[TGhosts] = (float)std::clamp(at / (48000 * 240.0 / bpm * 4), 0.0, 1.0); /* 64: 1.0.11 TOUCH Ghost notes 0 to 100 % over 4 bars */
            if (crash & 24) { const double bar = 48000 * 240.0 / bpm; /* 8: FX state Dry, Room, Mix, Big one a bar; 16: AGGRO 0 to 100 over 4 bars */
                if (crash & 8) { const int st = std::min(3, (int)(at / bar)); if (st != d->kit.fxIndex()) d->set(kFxParam, toNorm(kFxField, (float)st)); }
                if (crash & 16) d->kit.aggro = (float)std::clamp(at / (bar * 4), 0.0, 1.0); }
            d->render(o, 1, 480); if (e) { e->render(o2, 1, 480); for (int i = 0; i < 480; ++i) { L[i] += L2[i]; R[i] += R2[i]; } }
            for (int i = 0; i < 480; ++i) { int16_t s[2] = {(int16_t)std::lround(std::clamp(L[i] * .5f, -1.f, 1.f) * 32767), (int16_t)std::lround(std::clamp(R[i] * .5f, -1.f, 1.f) * 32767)}; fwrite(s, 2, 2, f); }
        }
        fclose(f); fprintf(stdout, "%d %.4f %s%s%s\n", a - 2, total / 48000.0, d->groove.name, e ? " + " : "", e ? e->groove.name : "");
    }
}
