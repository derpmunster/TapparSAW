// A player's own time and breath (1.16, dev/LEDGER-116.md). The owner, 2026-12-23: what bass guitars, guitars and pianos play "should take the human effect into use much more dramatically".
// Everything before this puts each stroke close to where it was written, 3 to 7 ms from the beat. Six recorded guitarists are 17 to 30 ms from it, and of that 10 to 16 ms come slowly, from bar to
// bar: a player doesn't miss the beat, a player carries it. So the finished pass is bent here as a whole. All that sounds at one stroke moves as one, a string still stops where the next stroke begins,
// and no stroke overtakes another. The loud and the soft strokes move further apart, and four bars rise and fall like a breath.
// Everything comes from the seed, the phrase and the time round, so a song plays the same way every time.
#pragma once
// (included by Chops.h, inside namespace engine, after ChopPiano.h)

// How a style is played by hand, in ms: `quick` from stroke to stroke, `slow` from bar to bar, `behind` the beat as a whole, `back` the second and the fourth beat after that.
struct ChopTime { float quick, slow, behind, back; };
inline ChopTime chopTimeOf(const ChopInfo& info) {
    switch (chopStyle(info)) { case 'h': return {6, 5.5f, 1, -1}; case 'm': return {8.5f, 7.5f, 3, 1}; case 'g': return {10, 9, 5, 4}; case 'j': return {12, 10, 7, 0}; case 'l': return {11, 10, 9, 6}; default: return {12, 11, 5, 2}; }
}

// On the finished pass, in beats, sorted by start: `beats` its length, `u` a beat as written. `human`: the Human knob (a pianist has none: .35). `even`: a driven guitar, where recorded players keep their strokes within 2 dB of each other.
inline void chopSway(ChopNote* out, int n, float beats, float u, long pass, const ChopInfo& info, uint32_t seed, int index, float human, float vary, bool even = false) {
    const float much = vary < .5f ? 2 * vary : 1 + 1.4f * (vary - .5f); if (n < 2 || much < .01f) return;
    const ChopTime t = chopTimeOf(info); const float ms = info.bpm / 60000.f, sung = info.role == 2 ? 1.25f : 1.f, wide = much * std::min(1.4f, (.35f + 1.5f * human) / .875f), bar = chopMeter(info) * u, half = .5f * bar;
    ChopDice d{chopHash(seed, (uint32_t)index, (uint32_t)pass, 1301)}; d.next(); auto dice = [&] { return d.next() + d.next() - 1; };
    // The strokes: what starts within 50 ms belongs together, and so does a note the left hand adds to one that was just picked.
    static thread_local float on[kChopMost + 1], last[kChopMost + 1], by[kChopMost + 1], loud[kChopMost + 1]; static thread_local int of[kChopMost]; int m = 0;
    for (int i = 0; i < n; ++i) { const ChopNote& x = out[i]; of[i] = -1; if (x.str == kChopFoot) continue; const int k = x.str ? chopKind(x) : kPlayPick; const bool tied = k == kPlayHammer || k == kPlaySlide;
        if (!m || x.at - on[m - 1] > (tied ? 95 : 50) * ms) { on[m] = x.at; loud[m] = 0; ++m; } of[i] = m - 1; last[m - 1] = x.at; if (k != kPlayChk) loud[m - 1] = std::max(loud[m - 1], x.vel); }
    if (m < 2) return;
    float mean = 0, peak = 0; int heard = 0; for (int k = 0; k < m; ++k) if (loud[k] > 0) { mean += loud[k]; peak = std::max(peak, loud[k]); ++heard; } mean = heard ? mean / heard : .7f;
    // where the beat is, for this player, at each half bar, and how loud the bar is
    float walk[130] = {}, swell[66]; const int halves = std::min(129, (int)std::ceil(beats / half) + 1), whole = std::clamp((int)std::lround(beats / bar), 1, 64); for (int k = 1; k < halves; ++k) walk[k] = .72f * walk[k - 1] + 1.7f * dice() * t.slow * sung;
    static const float rise[8] = {-.03f, .01f, .05f, .01f, -.05f, .02f, .07f, .03f}; for (int b = 0; b <= whole; ++b) swell[b] = 1 + (rise[(pass * whole + b) & 7] + .06f * dice()) * much * (even ? .6f : 1.f);
    auto along = [](const float* v, float x, int most) { const int k = std::clamp((int)x, 0, most - 1); return v[k] + (v[k + 1] - v[k]) * std::clamp(x - k, 0.f, 1.f); };
    for (int k = 0; k < m; ++k) { const float q = on[k] / u; const int beat = (int)std::lround(q); const bool upon = std::fabs(q - beat) < .1f, two = upon && chopMeter(info) == 4 && (beat & 1); // an accent sits closer to its beat than what is only touched
        const float stray = (along(walk, on[k] / half, halves) + 2.45f * t.quick * sung * dice() * (loud[k] > .85f * peak ? .75f : 1.1f)) * wide, most = 30 * std::max(1.f, wide) * sung; // never so far that it sounds like a mistake
        by[k] = ((t.behind + (two ? t.back : 0)) * std::min(1.f, much) + most * std::tanh(stray / most)) * ms; }
    if (on[0] < .04f * u) by[0] = 0; else by[0] = std::max(by[0], -.5f * on[0]); on[m] = beats + on[0]; by[m] = by[0]; // the first stroke is where the key was pressed, and where the last time round ends
    auto near2 = [&](int k) { return .3f * std::max(0.f, on[k + 1] - last[k]); }; // two strokes come at most a third closer together, or further apart
    for (int k = 1; k < m; ++k) by[k] = std::clamp(by[k], by[k - 1] - near2(k - 1), by[k - 1] + near2(k - 1)); for (int k = m - 1; k > 0; --k) by[k] = std::clamp(by[k], by[k + 1] - near2(k), by[k + 1] + near2(k));
    const float apart = even ? .12f : .3f; int k = 0;
    for (int i = 0; i < n; ++i) { ChopNote& x = out[i]; const float at = x.at, end = at + x.len; while (k > 0 && on[k] > at) --k; while (k + 1 < m && on[k + 1] <= at) ++k; int j = of[i] < 0 ? k : of[i]; // the pedal moves with the hands
        auto bent = [&](float when) { while (j < m && on[j + 1] <= when) ++j; if (j >= m) return by[m]; const float a = std::max(on[j], std::min(last[j], when)), w = std::clamp((when - a) / std::max(1e-4f, on[j + 1] - a), 0.f, 1.f); return by[j] + (by[j + 1] - by[j]) * w; };
        const float s0 = of[i] < 0 ? bent(at) : by[j], s1 = bent(end); x.at = std::clamp(at + s0, 0.f, std::max(at, beats - .01f * u)); x.len = std::max(.02f * u, end + s1 - x.at); if (x.str == kChopFoot) continue;
        const bool dead = x.str && chopKind(x) == kPlayChk; // a dead stroke is soft enough as it is, and what is soft already is only a little softer
        const float v = x.vel * (dead ? 1.f : std::pow(std::max(.7f, loud[of[i]] / mean), apart * much)) * along(swell, at / bar, whole); x.vel = std::clamp(v, .05f, 1.f); }
    std::stable_sort(out, out + n, [](const ChopNote& a, const ChopNote& b) { return a.at < b.at; });
}
