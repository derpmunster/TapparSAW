// The groove reel's segments (1.0.10, kept as a tool in 1.0.11: dev/reel.sh builds and runs it, groovereel.py mixes them; the list is reel.txt).
// usage: groovereel out_prefix seg...  seg = k:num:state:bars:flags[:k2:num2:state2]; flags 1 crash first, 2 no Flair, 4 one more beat to land on,
// 8 FX state Dry, Mix, Room, Big (the space grows), a quarter of the bars each, 16 AGGRO 0 to 100 over the bars, 32 soft to hard (velocities x .25 to 1), 64 the TOUCH page's
// Ghost notes 0 to 100 %, 128 the tuning knobs in four steps (1.0.13): as made, Snares +4, Hats +4, Kick and bass and Toms -3. num may be a song (1.0.13):
// num/bars,num/bars,... played with no gaps; "!" after the bars plays the groove's last bars, its fill.
// Each segment is mastered like a finished track (master.h) and written as <prefix><i>.raw (stereo float 48 kHz): its bars, then 2 s of tail; tempo = first groove's.
// The main groove has Flair set to a half-bar fill at the end of every 4 bars (nothing else); a second kit plays along as written.
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "master.h"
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
static std::string segment(const char* prefix, int index, const char* spec) {
    int k, st, bars, crash, k2 = -1, num2 = -1, st2 = 0; char nums[128] = "";
    const int got = sscanf(spec, "%d:%127[^:]:%d:%d:%d:%d:%d:%d", &k, nums, &st, &bars, &crash, &k2, &num2, &st2);
    struct Part { int num, bars; bool last; }; std::vector<Part> song; int next = 0; // one groove, or the sections of a song
    for (char *more = nullptr, *w = nums; *w; w = more) { more = w + strcspn(w, ","); if (*more) *more++ = 0; Part q{0, bars, strchr(w, '!') != nullptr}; sscanf(w, "%d/%d", &q.num, &q.bars); song.push_back(q); }
    if (song.size() > 1) { bars = 0; for (auto& q : song) bars += q.bars; }
    auto d = make(k, song[0].num, st, 0, !(crash & 2), 9 + index); const double bpm = d->groove.bpm, bar = 48000 * 240.0 / bpm; double turn = 0; // where the next section starts
    std::unique_ptr<Drums> e; if (got == 8) e = make(k2, num2, st2, bpm, false, 1);
    const int total = (int)std::lround(bar * (bars + (crash & 4 ? .25 : 0))), tail = 48000 * 2; float L[480], R[480], L2[480], R2[480]; float* o[2] = {L, R}; float* o2[2] = {L2, R2};
    if (crash & 1) d->trigger(13, .75f);
    std::vector<float> vel0; for (int i = 0; i < d->groove.count; ++i) vel0.push_back(d->groove.hit[i].vel);
    master::Stereo x; x.reserve(2 * (total + tail + 480));
    for (int at = 0, n = 480; at < total + tail; at += n) {
        if (at >= total) { d->grooveOn = false; if (e) e->grooveOn = false; }
        else if (song.size() > 1 && next < (int)song.size() && at >= (int)std::lround(turn)) {
            const Part q = song[next++]; std::lock_guard<std::mutex> g(d->edit); d->setGroove(q.num);
            if (q.last && d->groove.steps > 16 * q.bars) { Pattern& pt = d->groove; const int from = pt.steps - 16 * q.bars; int m = 0;
                for (int i = 0; i < pt.count; ++i) if (pt.hit[i].at >= from - .5f) { GrooveHit h = pt.hit[i]; h.at = std::max(0.f, h.at - from); h.step = (uint8_t)std::max(0, h.step - from); pt.hit[m++] = h; }
                pt.count = m; pt.steps = 16 * q.bars; }
            turn += bar * q.bars; }
        n = song.size() > 1 && next < (int)song.size() ? std::clamp((int)std::lround(turn) - at, 1, 480) : 480;
        const double through = std::min(1.0, at / (bar * bars)); const int step = std::min(3, (int)(through * 4 + 1e-6)); // how far along, and which quarter
        if (crash & 32) { std::lock_guard<std::mutex> g(d->edit); for (int i = 0; i < d->groove.count && i < (int)vel0.size(); ++i) d->groove.hit[i].vel = vel0[i] * (.25f + .75f * (float)through); }
        if (crash & 64) d->kit.touch[TGhosts] = (float)through;
        if (crash & 128) { float* t = d->kit.tuning; t[TuneSnare] = step >= 1 ? 4.f : 0.f; t[TuneHats] = step >= 2 ? 4.f : 0.f; t[TuneKick] = t[TuneToms] = step >= 3 ? -3.f : 0.f; }
        static constexpr int kGrow[4] = {0, 2, 1, 3}; // from no space to the most: Dry, Mix, Room, Big
        if (crash & 8 && kGrow[step] != d->kit.fxIndex()) d->set(kFxParam, toNorm(kFxField, (float)kGrow[step]));
        if (crash & 16) d->kit.aggro = (float)through;
        d->render(o, 1, n); if (e) { e->render(o2, 1, n); for (int i = 0; i < n; ++i) { L[i] += L2[i]; R[i] += R2[i]; } }
        for (int i = 0; i < n; ++i) { x.push_back(L[i]); x.push_back(R[i]); }
    }
    master::Settings s; if (got != 8 && k >= 12 && k <= 19) s.to -= 3, s.squash = .25; // a percussion kit alone stays an accompaniment, and keeps the hands' own dynamics
    const master::Report r = master::run(x, total, s);
    char path[256]; snprintf(path, sizeof path, "%s%02d.raw", prefix, index); FILE* f = fopen(path, "wb"); for (double v : x) { const float y = (float)v; fwrite(&y, 4, 1, f); } fclose(f);
    char line[400]; snprintf(line, sizeof line, "%d %.4f %s%s%s | %.1f to %.1f LUFS, hits %.1f, parallel %.0f, glue %.1f, clip at most %.2f ms in 10, limiter %.1f dB, lows %+.1f, highs %+.1f", index, total / 48000.0, d->groove.name, e ? " + " : "", e ? e->groove.name : "", r.in, r.out, r.hits, r.squeezed, r.glued, r.over, r.limited, r.low, r.high);
    return line;
}
int main(int argc, char** argv) {
    std::vector<std::string> out(std::max(0, argc - 2)); std::atomic<int> next{0}; std::vector<std::thread> hands;
    for (unsigned t = 0; t < std::max(1u, std::min(8u, std::thread::hardware_concurrency())); ++t) hands.emplace_back([&] { for (int i; (i = next++) < (int)out.size();) out[i] = segment(argv[1], i, argv[i + 2]); });
    for (auto& h : hands) h.join(); for (auto& l : out) puts(l.c_str());
}
