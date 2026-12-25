// The groove reel's examples (1.0.10, kept as a tool in 1.0.11: dev/reel.sh builds and runs it, groovereel.py joins them; the list is reel.txt).
// usage: groovereel out_prefix example...  example = kit:groove:state:bars:flags[:kit2:groove2:state2][@seed]
// flags: 1 a crash on the first beat, 2 no Flair fill, 4 one more hit to land on, 8 FX state Dry, Mix, Room, Big (the space grows), a quarter of the bars each,
// 16 AGGRO 0 to 100 over the bars, 32 soft to hard (velocities x .25 to 1), 64 the TOUCH page's Ghost notes 0 to 100 %, 128 the tuning knobs in four steps (1.0.13):
// as made, Snares +4, Hats +4, Kick and bass and Toms -3; 1.0.14: 256 no crash before the last hit, 512 none on it, 1024 one on it whatever the groove has there.
// groove may be a song (1.0.13): num/bars,num/bars,... played with no gaps; "!" after the bars plays the groove's last bars, its fill.
// The main groove has Flair set to a half-bar fill at the end of every 4 bars, a song at its very end (nothing else); seed picks the fill. A second kit plays along as written.
// Each example is mastered like a finished track (master.h) and written as <prefix><i>.raw (stereo float 48 kHz): its bars, the hit it lands on, and kTail seconds of ringing out.
// 1.0.14 (the reel starts dry): many grooves have a crash on the one, and Flair plays one after its fill. An example starts on a drum, so its first beat goes without; and the
// crash it ends on is a pad held down, so that it rings out as it does under a finger.
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include "master.h"
#include "niilbongo/engine/Drums.h"
#include "niilbongo/engine/Factory.h"
using namespace nb;
enum { FirstCrash = 1, NoFill = 2, Land = 4, Spaces = 8, Aggro = 16, Rise = 32, GhostKnob = 64, TuneKnobs = 128, NoCrash = 256, LandDry = 512, LandCrash = 1024 };
constexpr int kSilent = 255; // the crash is pad 13, but in a cinematic kit (1.1.0), where that is a drum and the crashes belong to the groove
constexpr int kDrumsCrash = 13; // // a hit on a pad that is not there plays nothing
constexpr double kTail = 5;
struct Part { int num, bars; bool last; };
static const FactoryGroove& written(int num) { const int at = grooveIndex(num); if (at < 0) { fprintf(stderr, "no groove %d\n", num); exit(1); } return kFactoryGrooves[at]; }
static std::unique_ptr<Drums> make(int kit, int state, double bpm) {
    auto d = std::make_unique<Drums>(); d->setSampleRate(48000); d->kit = factoryKit(kit); d->kit.applyFx(state, false); d->setTempo(bpm); return d;
}
static void setGroove(Drums& d, const Part& q, int fillEvery, uint32_t seed) { // fillEvery: bars, 0 no fill
    std::lock_guard<std::mutex> g(d.edit);
    d.flair.on = fillEvery > 0; d.flair.seed = seed; d.flair.part[FFill] = {fillEvery, 8, 2, .5f}; d.flair.part[FVary] = {0, 16, 0, 0}; d.flair.part[FHits] = {0, 16, 0, 0}; d.flair.part[FPause] = {0, 4, 2, 0};
    d.setGroove(q.num); Pattern& p = d.groove; if (!q.last || p.steps <= 16 * q.bars) return;
    const int from = p.steps - 16 * q.bars; int m = 0; // its last bars only
    for (int i = 0; i < p.count; ++i) if (p.hit[i].at >= from - .5f) { GrooveHit h = p.hit[i]; h.at = std::max(0.f, h.at - from); h.step = (uint8_t)std::max(0, h.step - from); p.hit[m++] = h; }
    p.count = m; p.steps = 16 * q.bars;
}
static std::string example(const char* prefix, int index, const char* spec) {
    int k, state, bars, flags, k2 = -1, num2 = -1, state2 = 0; char nums[128] = ""; uint32_t seed = 9 + index; if (const char* at = strchr(spec, '@')) seed = (uint32_t)atoi(at + 1);
    const bool pair = sscanf(spec, "%d:%127[^:]:%d:%d:%d:%d:%d:%d", &k, nums, &state, &bars, &flags, &k2, &num2, &state2) == 8;
    std::vector<Part> song; // one groove, or the sections of a song
    for (char *more = nullptr, *w = nums; *w; w = more) { more = w + strcspn(w, ","); if (*more) *more++ = 0; Part q{0, bars, strchr(w, '!') != nullptr}; sscanf(w, "%d/%d", &q.num, &q.bars); song.push_back(q); }
    if (song.size() > 1) { bars = 0; for (auto& q : song) bars += q.bars; }
    const double bpm = written(song[0].num).bpm, bar = 48000 * 240 / bpm; auto d = make(k, state, bpm); std::unique_ptr<Drums> e; const int kCrash = k < kFirstCinema ? kDrumsCrash : kSilent;
    if (pair) { e = make(k2, state2, bpm); setGroove(*e, {num2, bars, false}, 0, 0); e->grooveOn = true; }
    std::vector<int> crashes; std::vector<float> vel0; double from = 0, to = 0; size_t next = 0; // the section playing: its crashes, its velocities as written, its first and last sample
    auto section = [&] { const Part& q = song[next++]; const bool end = next == song.size(), even = q.bars == 1 || q.bars == 2 || q.bars == 4 || q.bars == 8;
        setGroove(*d, q, flags & NoFill || !end ? 0 : song.size() == 1 ? 4 : even ? q.bars : 0, seed); from = to; to += bar * q.bars; crashes.clear(); vel0.clear();
        for (int i = 0; i < d->groove.count; ++i) { if (d->groove.hit[i].pad == kCrash) crashes.push_back(i); vel0.push_back(d->groove.hit[i].vel); } };
    section(); d->grooveOn = true; if (flags & FirstCrash) d->trigger(kCrash, .75f);
    // it lands on the groove's next beat, and stops before the sixteenth after it
    const int music = (int)std::lround(bar * bars), land = flags & Land ? music : 1 << 30, stop = music + (flags & Land ? (int)(bar / 16 * .6) : 0), end = stop + (int)(48000 * kTail), half = (int)(bar / 32);
    float L[480], R[480], L2[480], R2[480], *o[2] = {L, R}, *o2[2] = {L2, R2}; master::Stereo x; x.reserve(2 * (size_t)(end + 480));
    for (int at = 0, n = 480; at < end; at += n) {
        if (at >= stop) { d->grooveOn = false; if (e) e->grooveOn = false; }
        if (next < song.size() && at >= (int)std::lround(to)) section();
        n = std::min(480, end - at); for (int edge : {half, next < song.size() ? (int)std::lround(to) : end, land - half, land, stop}) if (edge > at) n = std::min(n, edge - at); // a block ends where something changes
        { std::lock_guard<std::mutex> g(d->edit); const bool quiet = at < half || at >= land - half || flags & NoCrash; for (int i : crashes) d->groove.hit[i].pad = quiet ? kSilent : kCrash; }
        if (at == land && !(flags & LandDry)) { const Pattern& p = d->groove; const double pos = std::fmod((land - from) / bar * 16, p.steps); bool due = (flags & LandCrash) != 0;
            for (int i : crashes) due |= std::fabs(std::remainder(p.hit[i].at - pos, (double)p.steps)) < .6;
            if (due) d->trigger(kCrash, .9f); }
        const double through = std::min(1.0, at / (bar * bars)); const int step = std::min(3, (int)(through * 4 + 1e-6)); // how far along, and which quarter
        if (flags & Rise) { std::lock_guard<std::mutex> g(d->edit); for (int i = 0; i < d->groove.count && i < (int)vel0.size(); ++i) d->groove.hit[i].vel = vel0[i] * (.25f + .75f * (float)through); }
        if (flags & GhostKnob) d->kit.touch[TGhosts] = (float)through;
        if (flags & TuneKnobs) { float* t = d->kit.tuning; t[TuneSnare] = step >= 1 ? 4.f : 0.f; t[TuneHats] = step >= 2 ? 4.f : 0.f; t[TuneKick] = t[TuneToms] = step >= 3 ? -3.f : 0.f; }
        static constexpr int kGrow[4] = {0, 2, 1, 3}; // from no space to the most: Dry, Mix, Room, Big
        if (flags & Spaces && kGrow[step] != d->kit.fxIndex()) d->set(kFxParam, toNorm(kFxField, (float)kGrow[step]));
        if (flags & Aggro) d->kit.aggro = (float)through;
        d->render(o, 1, n); if (e) { e->render(o2, 1, n); for (int i = 0; i < n; ++i) { L[i] += L2[i]; R[i] += R2[i]; } }
        for (int i = 0; i < n; ++i) { x.push_back(L[i]); x.push_back(R[i]); }
    }
    master::Settings s; const bool alone = !pair && k >= 12 && k <= 19; if (alone) s.to -= 3; // a percussion kit alone stays an accompaniment
    s.squash = k <= 10 || k == 19 || k == 21 || k >= 23 ? .15 : alone ? .25 : s.squash; // the squeezed copy brings up what is between the hits: less of it where nothing should be (the dry electronic kits, 1.0.14), under a jazz ride, and for the hands' own dynamics
    const master::Report r = master::run(x, music, s);
    char path[256]; snprintf(path, sizeof path, "%s%02d.raw", prefix, index); FILE* f = fopen(path, "wb"); for (double v : x) { const float y = (float)v; fwrite(&y, 4, 1, f); } fclose(f);
    char line[400]; snprintf(line, sizeof line, "%d %.4f %s%s%s | %.1f to %.1f LUFS, hits %.1f, parallel %.0f, glue %.1f, clip at most %.2f ms in 10, limiter %.1f dB, lows %+.1f, highs %+.1f", index, music / 48000.0, written(song[0].num).name, e ? " + " : "", e ? e->groove.name : "", r.in, r.out, r.hits, r.squeezed, r.glued, r.over, r.limited, r.low, r.high);
    return line;
}
int main(int argc, char** argv) {
    std::vector<std::string> out(std::max(0, argc - 2)); std::atomic<int> next{0}; std::vector<std::thread> hands;
    for (unsigned t = 0; t < std::max(1u, std::min(8u, std::thread::hardware_concurrency())); ++t) hands.emplace_back([&] { for (int i; (i = next++) < (int)out.size();) out[i] = example(argv[1], i, argv[i + 2]); });
    for (auto& h : hands) h.join(); for (auto& l : out) puts(l.c_str());
}
